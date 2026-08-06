#pragma once

#include <Arduino.h>

#include "Icm42688.h"

/// @brief Startup calibration, stillness validation, and filter settings.
struct GyroProcessorConfig {
  uint32_t warmupMs = 2000; ///< Sensor settling time before biasing.
  size_t calibrationSamples = 1000; ///< Stationary samples per attempt.
  uint32_t calibrationTimeoutMs = 10000; ///< Maximum attempt duration.
  float maxGyroStdDevDps = 0.75f; ///< Per-axis stillness threshold.
  float maxAccelStdDevG = 0.03f; ///< Acceleration stillness threshold.
  float minAccelMagnitudeG = 0.75f; ///< Lowest accepted gravity magnitude.
  float maxAccelMagnitudeG = 1.25f; ///< Highest accepted gravity magnitude.
  float filterCutoffHz = 50.0f; ///< Software low-pass cutoff frequency.
  float expectedSamplePeriodSeconds = 1.0f / 200.0f; ///< Fallback sample dt.
};

/// @brief Three-component vector used for gyro bias and filter state.
struct Vec3 {
  float x; ///< X-axis component.
  float y; ///< Y-axis component.
  float z; ///< Z-axis component.
};

/// @brief Calibrates gyro bias and applies a time-aware low-pass filter.
class GyroProcessor {
 public:
  /// @brief Creates a processor with explicit or default tuning values.
  ///
  /// @param config Calibration and filtering configuration copied by value.
  explicit GyroProcessor(GyroProcessorConfig config = {});

  /// @brief Blocks until a stationary calibration attempt succeeds.
  ///
  /// @param imu Initialized sensor used to collect calibration samples.
  /// @param log Stream that receives human-readable progress and errors.
  void calibrate(Icm42688& imu, Print& log);

  /// @brief Replaces raw gyro fields with bias-corrected, filtered values.
  ///
  /// @param[in,out] sample Sample whose gyro fields are processed in place.
  void process(ImuSample& sample);

  /// @brief Returns the current per-axis gyro bias estimate.
  ///
  /// @return Reference to processor-owned bias values in degrees/second.
  const Vec3& biasDps() const;

 private:
  /// @brief Collects and validates one candidate stationary bias estimate.
  ///
  /// @param imu Initialized sensor used for the attempt.
  /// @param log Stream that receives stillness measurements and errors.
  /// @param[out] measuredBias Accepted per-axis mean angular rates.
  /// @return true when all gyro and acceleration stillness checks pass.
  bool collectCalibration(Icm42688& imu, Print& log, Vec3& measuredBias);
  /// @brief Calculates Euclidean acceleration magnitude in g.
  ///
  /// @param sample Physical-unit acceleration sample.
  /// @return Length of the three-axis acceleration vector in g.
  static float accelerationMagnitudeG(const ImuSample& sample);

  GyroProcessorConfig config_;
  Vec3 biasDps_ = {0.0f, 0.0f, 0.0f};
  Vec3 filteredDps_ = {0.0f, 0.0f, 0.0f};
  bool filterInitialized_ = false;
  uint32_t previousTimestampUs_ = 0;
};
