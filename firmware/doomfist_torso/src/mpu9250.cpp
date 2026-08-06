#include "mpu9250.h"

namespace {

constexpr uint8_t kRegisterSampleRateDivider = 0x19;
constexpr uint8_t kRegisterConfig = 0x1A;
constexpr uint8_t kRegisterGyroConfig = 0x1B;
constexpr uint8_t kRegisterAccelConfig = 0x1C;
constexpr uint8_t kRegisterAccelConfig2 = 0x1D;
constexpr uint8_t kRegisterAccelXoutHigh = 0x3B;
constexpr uint8_t kRegisterPowerManagement1 = 0x6B;
constexpr uint8_t kRegisterPowerManagement2 = 0x6C;
constexpr uint8_t kRegisterWhoAmI = 0x75;

constexpr float kAccelCountsPerG = 16384.0F;  // +/- 2 g range.
constexpr float kGyroCountsPerDps = 131.0F;  // +/- 250 degrees/s range.
constexpr float kTemperatureCountsPerC = 333.87F;
constexpr float kTemperatureOffsetC = 21.0F;

/// @brief Combines sensor-order bytes into one signed sample value.
///
/// @param highByte Most-significant byte read first from the MPU register map.
/// @param lowByte Least-significant byte.
/// @return Signed two's-complement measurement.
int16_t combineBytes(uint8_t highByte, uint8_t lowByte) {
  const uint16_t value =
      (static_cast<uint16_t>(highByte) << 8U) | lowByte;
  return static_cast<int16_t>(value);
}

}  // namespace

bool Mpu9250::begin(TwoWire& wire, uint8_t address) {
  // Store a pointer to the caller-owned bus rather than copying TwoWire, which
  // represents one shared hardware I2C controller.
  wire_ = &wire;
  address_ = address;

  if (!isSupportedIdentity(whoAmI())) {
    return false;
  }

  // Reset all registers, then allow the device to complete its reset.
  if (!writeRegister(kRegisterPowerManagement1, 0x80)) {
    return false;
  }
  delay(100);

  // Wake the device and select the X-axis gyro PLL as the clock source.
  if (!writeRegister(kRegisterPowerManagement1, 0x01)) {
    return false;
  }
  delay(10);

  // Enable all accelerometer and gyroscope axes.
  if (!writeRegister(kRegisterPowerManagement2, 0x00)) {
    return false;
  }

  // With the digital low-pass filters enabled, the internal sample rate is
  // 1 kHz. A divider of 9 produces a 100 Hz output rate.
  if (!writeRegister(kRegisterSampleRateDivider, 9)) {
    return false;
  }

  // DLPF setting 3 gives roughly 41 Hz gyro and 45 Hz accelerometer
  // bandwidth, a useful starting point for deliberate torso movement.
  if (!writeRegister(kRegisterConfig, 0x03) ||
      !writeRegister(kRegisterAccelConfig2, 0x03)) {
    return false;
  }

  // Full-scale ranges: accelerometer +/- 2 g, gyroscope +/- 250 degrees/s.
  if (!writeRegister(kRegisterGyroConfig, 0x00) ||
      !writeRegister(kRegisterAccelConfig, 0x00)) {
    return false;
  }

  delay(10);
  return isSupportedIdentity(whoAmI());
}

bool Mpu9250::isSupportedIdentity(uint8_t identity) {
  return identity == kMpu6500WhoAmI || identity == kMpu9250WhoAmI;
}

bool Mpu9250::readSample(ImuSample& sample) {
  // One burst keeps the accelerometer, temperature, and gyro values from the
  // same sensor update together.
  uint8_t bytes[14];
  if (!readRegisters(kRegisterAccelXoutHigh, bytes, sizeof(bytes))) {
    return false;
  }

  const int16_t rawAccelX = combineBytes(bytes[0], bytes[1]);
  const int16_t rawAccelY = combineBytes(bytes[2], bytes[3]);
  const int16_t rawAccelZ = combineBytes(bytes[4], bytes[5]);
  const int16_t rawTemperature = combineBytes(bytes[6], bytes[7]);
  const int16_t rawGyroX = combineBytes(bytes[8], bytes[9]);
  const int16_t rawGyroY = combineBytes(bytes[10], bytes[11]);
  const int16_t rawGyroZ = combineBytes(bytes[12], bytes[13]);

  sample.timestampUs = micros();
  // The torso mounting aligns the sensor axes with the torso frame:
  // +X is up, +Y is the wearer's right, and +Z is forward. Keep the same
  // identity transform for both accelerometer and gyroscope measurements.
  sample.accelXG = rawAccelX / kAccelCountsPerG;
  sample.accelYG = rawAccelY / kAccelCountsPerG;
  sample.accelZG = rawAccelZ / kAccelCountsPerG;
  sample.gyroXDps = rawGyroX / kGyroCountsPerDps;
  sample.gyroYDps = rawGyroY / kGyroCountsPerDps;
  sample.gyroZDps = rawGyroZ / kGyroCountsPerDps;
  sample.temperatureC =
      rawTemperature / kTemperatureCountsPerC + kTemperatureOffsetC;

  return true;
}

uint8_t Mpu9250::whoAmI() {
  uint8_t identity = 0;
  if (!readRegisters(kRegisterWhoAmI, &identity, 1)) {
    return 0;
  }
  return identity;
}

bool Mpu9250::writeRegister(uint8_t registerAddress, uint8_t value) {
  if (wire_ == nullptr) {
    return false;
  }

  wire_->beginTransmission(address_);
  wire_->write(registerAddress);
  wire_->write(value);
  return wire_->endTransmission(true) == 0;
}

bool Mpu9250::readRegisters(uint8_t startRegister, uint8_t* destination,
                            size_t length) {
  if (wire_ == nullptr || destination == nullptr || length == 0) {
    return false;
  }

  wire_->beginTransmission(address_);
  wire_->write(startRegister);
  // A repeated start keeps ownership of the bus between selecting the first
  // register and requesting its data bytes.
  if (wire_->endTransmission(false) != 0) {
    return false;
  }

  const size_t received = wire_->requestFrom(
      static_cast<uint8_t>(address_), length, static_cast<bool>(true));
  if (received != length) {
    // Drain a short response so stale bytes cannot contaminate the next I2C
    // transaction after an interrupted read.
    while (wire_->available() > 0) {
      wire_->read();
    }
    return false;
  }

  for (size_t index = 0; index < length; ++index) {
    if (wire_->available() <= 0) {
      return false;
    }
    destination[index] = static_cast<uint8_t>(wire_->read());
  }

  return true;
}
