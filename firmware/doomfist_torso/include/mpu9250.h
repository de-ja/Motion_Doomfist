#pragma once

#include <Arduino.h>
#include <Wire.h>

/// @brief One timestamped MPU-6500/9250 6-DoF sample in physical units.
struct ImuSample {
  uint32_t timestampUs; ///< Local sample timestamp from `micros()`.
  float accelXG;        ///< Torso X-axis acceleration in g.
  float accelYG;        ///< Torso Y-axis acceleration in g.
  float accelZG;        ///< Torso Z-axis acceleration in g.
  float gyroXDps;       ///< Torso X-axis angular rate in degrees/second.
  float gyroYDps;       ///< Torso Y-axis angular rate in degrees/second.
  float gyroZDps;       ///< Torso Z-axis angular rate in degrees/second.
  float temperatureC;   ///< Sensor temperature in degrees Celsius.
};

/// @brief Six-degree-of-freedom driver for MPU-6500/9250-compatible silicon.
///
/// This driver intentionally does not expose magnetometer data because the
/// detected board reports WHO_AM_I 0x70 and no readable AK8963.
class Mpu9250 {
 public:
  /// @brief Default I2C address when AD0 is low.
  static constexpr uint8_t kDefaultAddress = 0x68;
  /// @brief WHO_AM_I value reported by MPU-6500-compatible devices.
  static constexpr uint8_t kMpu6500WhoAmI = 0x70;
  /// @brief WHO_AM_I value reported by a genuine MPU-9250.
  static constexpr uint8_t kMpu9250WhoAmI = 0x71;

  /// @brief Identifies and configures the accelerometer and gyroscope.
  ///
  /// @param wire I2C bus borrowed for the lifetime of this driver.
  /// @param address Seven-bit sensor address.
  /// @return true when identity and all required register writes succeed.
  bool begin(TwoWire& wire, uint8_t address = kDefaultAddress);

  /// @brief Reads acceleration, angular rate, and temperature in one burst.
  ///
  /// @param[out] sample Destination populated in torso-frame physical units.
  /// @return true when every requested register byte is received.
  bool readSample(ImuSample& sample);

  /// @brief Reads the sensor identity register.
  ///
  /// @return Identity byte, or zero when the I2C transaction fails.
  uint8_t whoAmI();

 private:
  /// @brief Accepts the two supported 6-DoF identity values.
  ///
  /// @param identity Raw WHO_AM_I register value.
  /// @return true for MPU-6500- or MPU-9250-compatible identities.
  static bool isSupportedIdentity(uint8_t identity);
  /// @brief Writes one sensor register and verifies I2C acknowledgement.
  ///
  /// @param registerAddress Register address in the MPU user bank.
  /// @param value Byte written to the register.
  /// @return true when the sensor acknowledges the transaction.
  bool writeRegister(uint8_t registerAddress, uint8_t value);
  /// @brief Reads consecutive registers using a repeated-start transaction.
  ///
  /// @param startRegister First register address to read.
  /// @param[out] destination Caller-owned output buffer.
  /// @param length Number of requested bytes.
  /// @return true when all bytes are received and copied.
  bool readRegisters(uint8_t startRegister, uint8_t* destination,
                     size_t length);

  TwoWire* wire_ = nullptr;
  uint8_t address_ = kDefaultAddress;
};
