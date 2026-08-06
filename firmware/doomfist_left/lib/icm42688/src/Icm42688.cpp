#include "Icm42688.h"

#include <climits>

namespace {

constexpr uint8_t kRegDeviceConfig = 0x11;
constexpr uint8_t kRegIntConfig = 0x14;
constexpr uint8_t kRegTempData1 = 0x1D;
constexpr uint8_t kRegIntStatus = 0x2D;
constexpr uint8_t kRegIntfConfig0 = 0x4C;
constexpr uint8_t kRegPwrMgmt0 = 0x4E;
constexpr uint8_t kRegGyroConfig0 = 0x4F;
constexpr uint8_t kRegAccelConfig0 = 0x50;
constexpr uint8_t kRegGyroConfig1 = 0x51;
constexpr uint8_t kRegGyroAccelConfig0 = 0x52;
constexpr uint8_t kRegAccelConfig1 = 0x53;
constexpr uint8_t kRegIntConfig1 = 0x64;
constexpr uint8_t kRegIntSource0 = 0x65;
constexpr uint8_t kRegWhoAmI = 0x75;
constexpr uint8_t kRegBankSelect = 0x76;

constexpr uint8_t kExpectedWhoAmI = 0x47;
constexpr uint8_t kReadBit = 0x80;
constexpr uint8_t kDataReadyBit = 0x08;
constexpr float kAccelGPerCount = 4.0f / 32768.0f;
constexpr float kGyroDpsPerCount = 1000.0f / 32768.0f;

}  // namespace

Icm42688::Icm42688(SPIClass& spi, Icm42688Pins pins,
                   uint32_t spiFrequencyHz)
    : spi_(&spi),
      pins_(pins),
      spiSettings_(spiFrequencyHz, MSBFIRST, SPI_MODE3) {}

bool Icm42688::begin() {
  pinMode(pins_.chipSelect, OUTPUT);
  digitalWrite(pins_.chipSelect, HIGH);
  // Pass explicit pins because ESP32-C3 boards do not all route Arduino's
  // default SPI signals to the pins used by this wearable harness.
  spi_->begin(pins_.sclk, pins_.miso, pins_.mosi, pins_.chipSelect);

  // Register accesses are valid 1 ms after power-up. Use a larger margin for
  // USB-powered breadboard supplies.
  delay(10);
  writeRegister(kRegBankSelect, 0x00);
  writeRegister(kRegDeviceConfig, 0x01);
  delay(10);

  if (identity() != kExpectedWhoAmI) {
    return false;
  }

  writeRegister(kRegBankSelect, 0x00);
  // Keep big-endian sensor data and disable I2C on this dedicated SPI bus.
  writeRegister(kRegIntfConfig0, 0x33);

  // Matching 200 Hz ODRs, accelerometer +/-4 g, gyroscope +/-1000 dps.
  writeRegister(kRegAccelConfig0, 0x47);
  writeRegister(kRegGyroConfig0, 0x27);

  // Explicit second-order UI filters. At 200 Hz, code 1 is approximately
  // 92.3 Hz. Gyro notch and gyro/accelerometer anti-alias filters stay on.
  writeRegister(kRegGyroConfig1, 0x16);
  writeRegister(kRegGyroAccelConfig0, 0x11);
  writeRegister(kRegAccelConfig1, 0x0D);

  // DATA_RDY is polled for now. INT1 can be wired when the production arm
  // firmware moves to interrupt-driven sampling.
  writeRegister(kRegIntConfig, 0x03);
  writeRegister(kRegIntConfig1, 0x00);
  writeRegister(kRegIntSource0, kDataReadyBit);

  writeRegister(kRegPwrMgmt0, 0x0F);
  delay(50);

  return identity() == kExpectedWhoAmI;
}

bool Icm42688::dataReady() {
  return (readRegister(kRegIntStatus) & kDataReadyBit) != 0;
}

bool Icm42688::readSample(ImuSample& sample) {
  uint8_t bytes[14];
  readRegisters(kRegTempData1, bytes, sizeof(bytes));

  const int16_t rawTemperature = readBigEndianInt16(&bytes[0]);
  const int16_t rawAccelX = readBigEndianInt16(&bytes[2]);
  const int16_t rawAccelY = readBigEndianInt16(&bytes[4]);
  const int16_t rawAccelZ = readBigEndianInt16(&bytes[6]);
  const int16_t rawGyroX = readBigEndianInt16(&bytes[8]);
  const int16_t rawGyroY = readBigEndianInt16(&bytes[10]);
  const int16_t rawGyroZ = readBigEndianInt16(&bytes[12]);

  if (rawTemperature == INT16_MIN || rawAccelX == INT16_MIN ||
      rawAccelY == INT16_MIN || rawAccelZ == INT16_MIN ||
      rawGyroX == INT16_MIN || rawGyroY == INT16_MIN ||
      rawGyroZ == INT16_MIN) {
    return false;
  }

  sample.timestampUs = micros();
  sample.temperatureC = static_cast<float>(rawTemperature) / 132.48f + 25.0f;
  sample.accelXG = rawAccelX * kAccelGPerCount;
  sample.accelYG = rawAccelY * kAccelGPerCount;
  sample.accelZG = rawAccelZ * kAccelGPerCount;
  sample.gyroXDps = rawGyroX * kGyroDpsPerCount;
  sample.gyroYDps = rawGyroY * kGyroDpsPerCount;
  sample.gyroZDps = rawGyroZ * kGyroDpsPerCount;
  return true;
}

uint8_t Icm42688::identity() {
  return readRegister(kRegWhoAmI);
}

void Icm42688::beginTransfer() {
  // SPISettings applies mode, bit order, and frequency atomically for this
  // device, allowing the shared SPI object to support differently configured
  // peripherals later.
  spi_->beginTransaction(spiSettings_);
  digitalWrite(pins_.chipSelect, LOW);
}

void Icm42688::endTransfer() {
  digitalWrite(pins_.chipSelect, HIGH);
  spi_->endTransaction();
}

uint8_t Icm42688::readRegister(uint8_t address) {
  beginTransfer();
  spi_->transfer(address | kReadBit);
  const uint8_t value = spi_->transfer(0x00);
  endTransfer();
  return value;
}

void Icm42688::readRegisters(uint8_t startAddress, uint8_t* destination,
                             size_t count) {
  beginTransfer();
  spi_->transfer(startAddress | kReadBit);
  for (size_t index = 0; index < count; ++index) {
    destination[index] = spi_->transfer(0x00);
  }
  endTransfer();
}

void Icm42688::writeRegister(uint8_t address, uint8_t value) {
  beginTransfer();
  spi_->transfer(address & ~kReadBit);
  spi_->transfer(value);
  endTransfer();
}

int16_t Icm42688::readBigEndianInt16(const uint8_t* bytes) {
  const uint16_t value =
      (static_cast<uint16_t>(bytes[0]) << 8) | bytes[1];
  return static_cast<int16_t>(value);
}
