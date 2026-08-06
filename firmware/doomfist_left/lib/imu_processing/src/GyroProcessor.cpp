#include "GyroProcessor.h"

#include <cmath>

namespace {

constexpr float kPi = 3.14159265358979323846f;

/// @brief Numerically stable online mean and sample-variance accumulator.
struct RunningStats {
  size_t count = 0;
  float mean = 0.0f;
  float sumSquaredDifference = 0.0f;

  /// @brief Incorporates one observation using Welford's online algorithm.
  void add(float value) {
    ++count;
    const float difference = value - mean;
    mean += difference / static_cast<float>(count);
    const float updatedDifference = value - mean;
    sumSquaredDifference += difference * updatedDifference;
  }

  /// @brief Returns sample standard deviation, or zero before two observations.
  float standardDeviation() const {
    if (count < 2) {
      return 0.0f;
    }
    return std::sqrt(sumSquaredDifference /
                     static_cast<float>(count - 1));
  }
};

}  // namespace

GyroProcessor::GyroProcessor(GyroProcessorConfig config) : config_(config) {}

void GyroProcessor::calibrate(Icm42688& imu, Print& log) {
  log.println(
      "# Gyro calibration: orientation does not matter; do not move the sensor.");
  log.printf("# Warming up for %lu ms...\n",
             static_cast<unsigned long>(config_.warmupMs));
  delay(config_.warmupMs);

  while (true) {
    const float seconds =
        config_.calibrationSamples * config_.expectedSamplePeriodSeconds;
    log.printf("# Collecting %u stationary samples (about %.1f seconds)...\n",
               static_cast<unsigned int>(config_.calibrationSamples), seconds);
    if (collectCalibration(imu, log, biasDps_)) {
      break;
    }
    log.println("# Retrying calibration in 2 seconds...");
    delay(2000);
  }

  filterInitialized_ = false;
  previousTimestampUs_ = 0;
  log.printf("# Gyro bias: X=%.4f Y=%.4f Z=%.4f dps\n", biasDps_.x,
             biasDps_.y, biasDps_.z);
  log.printf("# Gyro software low-pass filter: %.1f Hz\n",
             config_.filterCutoffHz);
}

void GyroProcessor::process(ImuSample& sample) {
  const Vec3 corrected = {
      sample.gyroXDps - biasDps_.x,
      sample.gyroYDps - biasDps_.y,
      sample.gyroZDps - biasDps_.z,
  };

  float periodSeconds = config_.expectedSamplePeriodSeconds;
  if (previousTimestampUs_ != 0) {
    periodSeconds =
        static_cast<float>(sample.timestampUs - previousTimestampUs_) * 1.0e-6f;
  }
  previousTimestampUs_ = sample.timestampUs;

  if (periodSeconds <= 0.0f || periodSeconds > 0.1f) {
    periodSeconds = config_.expectedSamplePeriodSeconds;
  }

  if (!filterInitialized_) {
    // Seed from the first corrected sample instead of ramping up from zero,
    // which would create a false motion transient after calibration.
    filteredDps_ = corrected;
    filterInitialized_ = true;
  } else {
    // Recompute alpha from the measured dt so moderate scheduling jitter does
    // not shift the low-pass cutoff frequency.
    const float alpha =
        1.0f - std::exp(-2.0f * kPi * config_.filterCutoffHz * periodSeconds);
    filteredDps_.x += alpha * (corrected.x - filteredDps_.x);
    filteredDps_.y += alpha * (corrected.y - filteredDps_.y);
    filteredDps_.z += alpha * (corrected.z - filteredDps_.z);
  }

  sample.gyroXDps = filteredDps_.x;
  sample.gyroYDps = filteredDps_.y;
  sample.gyroZDps = filteredDps_.z;
}

const Vec3& GyroProcessor::biasDps() const {
  return biasDps_;
}

bool GyroProcessor::collectCalibration(Icm42688& imu, Print& log,
                                       Vec3& measuredBias) {
  RunningStats gyroXStats;
  RunningStats gyroYStats;
  RunningStats gyroZStats;
  RunningStats accelMagnitudeStats;
  const uint32_t startedAtMs = millis();

  while (gyroXStats.count < config_.calibrationSamples) {
    if (millis() - startedAtMs >= config_.calibrationTimeoutMs) {
      log.println("# Calibration failed: timed out waiting for IMU data.");
      return false;
    }
    if (!imu.dataReady()) {
      // A short yield preserves calibration timing without busy-spinning while
      // the sensor waits for its next output-data-rate interval.
      delayMicroseconds(250);
      continue;
    }

    ImuSample sample;
    if (!imu.readSample(sample)) {
      continue;
    }

    gyroXStats.add(sample.gyroXDps);
    gyroYStats.add(sample.gyroYDps);
    gyroZStats.add(sample.gyroZDps);
    accelMagnitudeStats.add(accelerationMagnitudeG(sample));
  }

  const float gyroXStdDev = gyroXStats.standardDeviation();
  const float gyroYStdDev = gyroYStats.standardDeviation();
  const float gyroZStdDev = gyroZStats.standardDeviation();
  const float accelStdDev = accelMagnitudeStats.standardDeviation();
  const bool gyroWasStill =
      gyroXStdDev <= config_.maxGyroStdDevDps &&
      gyroYStdDev <= config_.maxGyroStdDevDps &&
      gyroZStdDev <= config_.maxGyroStdDevDps;
  const bool accelWasStill =
      accelStdDev <= config_.maxAccelStdDevG &&
      accelMagnitudeStats.mean >= config_.minAccelMagnitudeG &&
      accelMagnitudeStats.mean <= config_.maxAccelMagnitudeG;

  log.printf(
      "# Calibration motion check: gyro_stddev=%.3f,%.3f,%.3f dps "
      "accel_mean=%.4f g accel_stddev=%.4f g\n",
      gyroXStdDev, gyroYStdDev, gyroZStdDev, accelMagnitudeStats.mean,
      accelStdDev);

  if (!gyroWasStill || !accelWasStill) {
    log.println(
        "# Calibration rejected: keep the sensor and wires completely still.");
    return false;
  }

  measuredBias = {gyroXStats.mean, gyroYStats.mean, gyroZStats.mean};
  return true;
}

float GyroProcessor::accelerationMagnitudeG(const ImuSample& sample) {
  return std::sqrt(sample.accelXG * sample.accelXG +
                   sample.accelYG * sample.accelYG +
                   sample.accelZG * sample.accelZG);
}
