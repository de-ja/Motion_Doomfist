#include <Arduino.h>
#include <Wire.h>

#include "mpu9250.h"

namespace {

constexpr int kI2cSdaPin = 8;
constexpr int kI2cSclPin = 9;
constexpr uint32_t kI2cFrequencyHz = 400000;
constexpr uint32_t kSamplePeriodUs = 500000;  // Human-readable 2 Hz output.

Mpu9250 imu;
uint32_t nextSampleTimeUs = 0;

/// @brief Enumerates acknowledged seven-bit addresses on the torso I2C bus.
void printI2cScan() {
  Serial.println("# Scanning I2C bus...");
  uint8_t deviceCount = 0;

  for (uint8_t address = 1; address < 127; ++address) {
    Wire.beginTransmission(address);
    if (Wire.endTransmission(true) == 0) {
      Serial.printf("# Found I2C device at 0x%02X\n", address);
      ++deviceCount;
    }
  }

  if (deviceCount == 0) {
    Serial.println("# No I2C devices found. Check power, ground, SDA, and SCL.");
  }
}

/// @brief Converts a supported WHO_AM_I value into diagnostic model text.
///
/// @param identity Raw identity register value.
/// @return Static model name valid for program lifetime.
const char* modelName(uint8_t identity) {
  if (identity == Mpu9250::kMpu6500WhoAmI) {
    return "MPU-6500-compatible";
  }
  if (identity == Mpu9250::kMpu9250WhoAmI) {
    return "MPU-9250";
  }
  return "unknown";
}

/// @brief Reports an unrecoverable sensor initialization failure and stops.
[[noreturn]] void stopAfterInitializationFailure() {
  const uint8_t identity = imu.whoAmI();
  Serial.printf("# IMU initialization failed; WHO_AM_I = 0x%02X\n", identity);
  Serial.println("# Supported identities are 0x70 and 0x71 at address 0x68.");

  while (true) {
    delay(1000);
  }
}

}  // namespace

/// @brief Initializes serial diagnostics, I2C, and the torso 6-DoF sensor.
void setup() {
  Serial.begin(115200);
  delay(1200);  // Give native USB CDC time to appear after reset.

  Serial.println();
  Serial.println("# Doomfist torso 6-DoF IMU bring-up");
  Serial.printf("# I2C SDA=GPIO%d, SCL=GPIO%d, frequency=%lu Hz\n",
                kI2cSdaPin, kI2cSclPin,
                static_cast<unsigned long>(kI2cFrequencyHz));

  // Explicit pins avoid relying on board-variant I2C defaults that differ
  // across ESP32-C3 modules.
  Wire.begin(kI2cSdaPin, kI2cSclPin, kI2cFrequencyHz);
  Wire.setTimeOut(20);
  printI2cScan();

  if (!imu.begin(Wire)) {
    stopAfterInitializationFailure();
  }

  const uint8_t identity = imu.whoAmI();
  Serial.printf("# Detected %s; WHO_AM_I = 0x%02X\n", modelName(identity),
                identity);
  Serial.println("# Accelerometer and gyroscope initialized successfully.");
  Serial.println(
      "# Torso frame: +X=up, +Y=wearer's right, +Z=forward away from chest.");
  Serial.println(
      "timestamp_ms,torso_ax_g,torso_ay_g,torso_az_g,"
      "torso_gx_dps,torso_gy_dps,torso_gz_dps,temperature_c");

  nextSampleTimeUs = micros();
}

/// @brief Reads and prints one human-rate torso sample every 500 milliseconds.
void loop() {
  const uint32_t nowUs = micros();
  // Signed deadline comparison remains correct across micros() rollover as
  // long as the scheduled interval stays below half the uint32_t range.
  if (static_cast<int32_t>(nowUs - nextSampleTimeUs) < 0) {
    return;
  }

  // Advance from the prior deadline to avoid long-term drift caused by the
  // execution time of I2C and Serial calls.
  nextSampleTimeUs += kSamplePeriodUs;
  if (static_cast<int32_t>(nowUs - nextSampleTimeUs) >= 0) {
    // Do not emit a burst of stale samples if serial output or I2C stalls.
    nextSampleTimeUs = nowUs + kSamplePeriodUs;
  }

  ImuSample sample;
  if (!imu.readSample(sample)) {
    Serial.println("# ERROR: failed to read 6-DoF IMU sample");
    return;
  }

  Serial.printf("%lu,%.3f,%.3f,%.3f,%.1f,%.1f,%.1f,%.1f\n",
                static_cast<unsigned long>(sample.timestampUs / 1000U),
                sample.accelXG, sample.accelYG, sample.accelZG,
                sample.gyroXDps, sample.gyroYDps, sample.gyroZDps,
                sample.temperatureC);
}
