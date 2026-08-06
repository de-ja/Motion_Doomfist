#pragma once

#include <Arduino.h>
#include <SPI.h>

/// @brief One timestamped ICM-42688-P sample in physical units.
struct ImuSample {
  uint32_t timestampUs; ///< Local sample timestamp from `micros()`.
  float temperatureC;   ///< Sensor temperature in degrees Celsius.
  float accelXG;        ///< Physical X-axis acceleration in g.
  float accelYG;        ///< Physical Y-axis acceleration in g.
  float accelZG;        ///< Physical Z-axis acceleration in g.
  float gyroXDps;       ///< Physical X-axis angular rate in degrees/second.
  float gyroYDps;       ///< Physical Y-axis angular rate in degrees/second.
  float gyroZDps;       ///< Physical Z-axis angular rate in degrees/second.
};

/// @brief ESP32 GPIO assignments for the dedicated IMU SPI bus.
struct Icm42688Pins {
  int sclk;       ///< Controller SPI clock output.
  int miso;       ///< Controller SPI data input.
  int mosi;       ///< Controller SPI data output.
  int chipSelect; ///< Active-low sensor chip select.
};

/// @brief Minimal SPI driver for the ICM-42688-P motion sensor.
class Icm42688 {
 public:
  /// @brief Creates a driver that borrows an existing Arduino SPI bus.
  ///
  /// @param spi SPI object that must outlive this driver.
  /// @param pins Dedicated SPI GPIO assignments.
  /// @param spiFrequencyHz SPI clock frequency in hertz.
  Icm42688(SPIClass& spi, Icm42688Pins pins, uint32_t spiFrequencyHz);

  /// @brief Resets, identifies, and configures the sensor.
  ///
  /// @return true when WHO_AM_I and final configuration checks succeed.
  bool begin();

  /// @brief Checks the sensor's data-ready status bit.
  ///
  /// @return true when a new complete sensor sample is available.
  bool dataReady();

  /// @brief Reads acceleration, angular rate, and temperature in one burst.
  ///
  /// @param[out] sample Destination populated with converted physical units.
  /// @return false when the sensor returns its invalid-data sentinel.
  bool readSample(ImuSample& sample);

  /// @brief Reads the sensor WHO_AM_I register.
  ///
  /// @return Raw identity byte reported by the sensor.
  uint8_t identity();

 private:
  /// @brief Begins one mode-3 SPI register transaction.
  void beginTransfer();
  /// @brief Ends the current SPI transaction and releases chip select.
  void endTransfer();
  /// @brief Reads one register from the active user bank.
  ///
  /// @param address Register address without the SPI read bit.
  /// @return Byte read from the sensor.
  uint8_t readRegister(uint8_t address);
  /// @brief Reads consecutive registers during one chip-select assertion.
  ///
  /// @param startAddress First register address without the SPI read bit.
  /// @param[out] destination Caller-owned output buffer.
  /// @param count Number of bytes to read.
  void readRegisters(uint8_t startAddress, uint8_t* destination, size_t count);
  /// @brief Writes one register in the active user bank.
  ///
  /// @param address Register address without the SPI read bit.
  /// @param value Byte written to the register.
  void writeRegister(uint8_t address, uint8_t value);
  /// @brief Converts two sensor-order bytes to a signed 16-bit value.
  ///
  /// @param bytes Pointer to at least two big-endian bytes.
  /// @return Signed two's-complement measurement.
  static int16_t readBigEndianInt16(const uint8_t* bytes);

  SPIClass* spi_;
  Icm42688Pins pins_;
  SPISettings spiSettings_;
};
