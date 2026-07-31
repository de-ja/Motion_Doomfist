#pragma once

#include <Arduino.h>
#include <Wire.h>

struct ImuSample {
  uint32_t timestampUs;
  float accelXG;
  float accelYG;
  float accelZG;
  float gyroXDps;
  float gyroYDps;
  float gyroZDps;
  float temperatureC;
};

class Mpu9250 {
 public:
  static constexpr uint8_t kDefaultAddress = 0x68;
  static constexpr uint8_t kMpu6500WhoAmI = 0x70;
  static constexpr uint8_t kMpu9250WhoAmI = 0x71;

  bool begin(TwoWire& wire, uint8_t address = kDefaultAddress);
  bool readSample(ImuSample& sample);
  uint8_t whoAmI();

 private:
  static bool isSupportedIdentity(uint8_t identity);
  bool writeRegister(uint8_t registerAddress, uint8_t value);
  bool readRegisters(uint8_t startRegister, uint8_t* destination,
                     size_t length);

  TwoWire* wire_ = nullptr;
  uint8_t address_ = kDefaultAddress;
};
