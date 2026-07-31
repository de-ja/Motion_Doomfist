#pragma once

#include <Arduino.h>
#include <SPI.h>

struct ImuSample {
  uint32_t timestampUs;
  float temperatureC;
  float accelXG;
  float accelYG;
  float accelZG;
  float gyroXDps;
  float gyroYDps;
  float gyroZDps;
};

struct Icm42688Pins {
  int sclk;
  int miso;
  int mosi;
  int chipSelect;
};

class Icm42688 {
 public:
  Icm42688(SPIClass& spi, Icm42688Pins pins, uint32_t spiFrequencyHz);

  bool begin();
  bool dataReady();
  bool readSample(ImuSample& sample);
  uint8_t identity();

 private:
  void beginTransfer();
  void endTransfer();
  uint8_t readRegister(uint8_t address);
  void readRegisters(uint8_t startAddress, uint8_t* destination, size_t count);
  void writeRegister(uint8_t address, uint8_t value);
  static int16_t readBigEndianInt16(const uint8_t* bytes);

  SPIClass* spi_;
  Icm42688Pins pins_;
  SPISettings spiSettings_;
};
