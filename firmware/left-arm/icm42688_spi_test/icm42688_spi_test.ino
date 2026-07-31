#include <Arduino.h>
#include <SPI.h>

// ESP32-C3 SuperMini -> ICM-42688-P (4-wire SPI)
// GPIO4 -> SCL/SCLK, GPIO5 <- SA0/MISO, GPIO6 -> SDA/MOSI, GPIO7 -> CS.
// INT1 may be left disconnected: this sketch polls INT_STATUS instead.
namespace {

constexpr int kSpiSclkPin = 4;
constexpr int kSpiMisoPin = 5;
constexpr int kSpiMosiPin = 6;
constexpr int kSpiCsPin = 7;
constexpr uint32_t kSpiFrequencyHz = 4000000;

constexpr uint8_t kRegDeviceConfig = 0x11;
constexpr uint8_t kRegIntConfig = 0x14;
constexpr uint8_t kRegTempData1 = 0x1D;
constexpr uint8_t kRegIntStatus = 0x2D;
constexpr uint8_t kRegIntfConfig0 = 0x4C;
constexpr uint8_t kRegPwrMgmt0 = 0x4E;
constexpr uint8_t kRegGyroConfig0 = 0x4F;
constexpr uint8_t kRegAccelConfig0 = 0x50;
constexpr uint8_t kRegIntConfig1 = 0x64;
constexpr uint8_t kRegIntSource0 = 0x65;
constexpr uint8_t kRegWhoAmI = 0x75;
constexpr uint8_t kRegBankSelect = 0x76;

constexpr uint8_t kExpectedWhoAmI = 0x47;
constexpr uint8_t kReadBit = 0x80;
constexpr uint8_t kDataReadyBit = 0x08;

// Full-scale conversion factors selected in initializeImu().
constexpr float kAccelGPerCount = 4.0f / 32768.0f;
constexpr float kGyroDpsPerCount = 1000.0f / 32768.0f;

SPISettings spiSettings(kSpiFrequencyHz, MSBFIRST, SPI_MODE3);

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

void beginTransfer() {
  SPI.beginTransaction(spiSettings);
  digitalWrite(kSpiCsPin, LOW);
}

void endTransfer() {
  digitalWrite(kSpiCsPin, HIGH);
  SPI.endTransaction();
}

uint8_t readRegister(uint8_t address) {
  beginTransfer();
  SPI.transfer(address | kReadBit);
  const uint8_t value = SPI.transfer(0x00);
  endTransfer();
  return value;
}

void readRegisters(uint8_t startAddress, uint8_t* destination, size_t count) {
  beginTransfer();
  SPI.transfer(startAddress | kReadBit);
  for (size_t index = 0; index < count; ++index) {
    destination[index] = SPI.transfer(0x00);
  }
  endTransfer();
}

void writeRegister(uint8_t address, uint8_t value) {
  beginTransfer();
  SPI.transfer(address & ~kReadBit);
  SPI.transfer(value);
  endTransfer();
}

int16_t readBigEndianInt16(const uint8_t* bytes) {
  const uint16_t value =
      (static_cast<uint16_t>(bytes[0]) << 8) | bytes[1];
  return static_cast<int16_t>(value);
}

bool initializeImu() {
  // Register accesses are valid 1 ms after power-up; use a larger margin for
  // USB-powered breadboard supplies.
  delay(10);

  writeRegister(kRegBankSelect, 0x00);
  writeRegister(kRegDeviceConfig, 0x01);  // Software reset.
  delay(10);                              // Datasheet requires at least 1 ms.

  if (readRegister(kRegWhoAmI) != kExpectedWhoAmI) {
    return false;
  }

  writeRegister(kRegBankSelect, 0x00);
  // Preserve the default big-endian sensor data format and disable I2C on this
  // dedicated SPI bus (INTF_CONFIG0 reset value 0x30, UI_SIFS_CFG = 0b11).
  writeRegister(kRegIntfConfig0, 0x33);

  // Matching ODRs avoid invalid samples. 0x47 = +/-4 g at 200 Hz.
  // 0x27 = +/-1000 degrees/second at 200 Hz.
  writeRegister(kRegAccelConfig0, 0x47);
  writeRegister(kRegGyroConfig0, 0x27);

  // Generate the DATA_RDY status used by the polling loop. INT1 is configured
  // as a pulsed, push-pull, active-high output, but need not be physically
  // connected until the arm firmware moves from polling to an interrupt.
  writeRegister(kRegIntConfig, 0x03);
  writeRegister(kRegIntConfig1, 0x00);
  writeRegister(kRegIntSource0, kDataReadyBit);

  // Gyroscope and accelerometer in low-noise mode. No register access is
  // allowed for 200 us after this transition.
  writeRegister(kRegPwrMgmt0, 0x0F);
  delay(50);  // Also satisfies the gyro's minimum 45 ms on-time.

  return readRegister(kRegWhoAmI) == kExpectedWhoAmI;
}

bool dataReady() {
  // INT_STATUS is read-to-clear. DATA_RDY_INT is bit 3.
  return (readRegister(kRegIntStatus) & kDataReadyBit) != 0;
}

bool readSample(ImuSample& sample) {
  // One burst produces a coherent temperature + accel + gyro snapshot.
  uint8_t bytes[14];
  readRegisters(kRegTempData1, bytes, sizeof(bytes));

  const int16_t rawTemperature = readBigEndianInt16(&bytes[0]);
  const int16_t rawAccelX = readBigEndianInt16(&bytes[2]);
  const int16_t rawAccelY = readBigEndianInt16(&bytes[4]);
  const int16_t rawAccelZ = readBigEndianInt16(&bytes[6]);
  const int16_t rawGyroX = readBigEndianInt16(&bytes[8]);
  const int16_t rawGyroY = readBigEndianInt16(&bytes[10]);
  const int16_t rawGyroZ = readBigEndianInt16(&bytes[12]);

  // -32768 is the sensor's invalid-data marker before its first valid sample.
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

[[noreturn]] void stopWithError(uint8_t identity) {
  Serial.printf("# ERROR: expected WHO_AM_I 0x47, received 0x%02X\n",
                identity);
  Serial.println(
      "# Check 3.3V/GND, GPIO4=SCLK, GPIO5=MISO, GPIO6=MOSI, GPIO7=CS.");
  while (true) {
    delay(1000);
  }
}

}  // namespace

void setup() {
  Serial.begin(460800);
  delay(1200);  // Give native USB CDC time to connect after reset.

  pinMode(kSpiCsPin, OUTPUT);
  digitalWrite(kSpiCsPin, HIGH);  // CS must be inactive before SPI starts.
  SPI.begin(kSpiSclkPin, kSpiMisoPin, kSpiMosiPin, kSpiCsPin);

  Serial.println();
  Serial.println("# Doomfist left-arm ICM-42688-P SPI bring-up");
  Serial.printf("# SCLK=GPIO%d MISO=GPIO%d MOSI=GPIO%d CS=GPIO%d SPI=%lu Hz\n",
                kSpiSclkPin, kSpiMisoPin, kSpiMosiPin, kSpiCsPin,
                static_cast<unsigned long>(kSpiFrequencyHz));

  if (!initializeImu()) {
    stopWithError(readRegister(kRegWhoAmI));
  }

  Serial.println("# ICM-42688-P detected; WHO_AM_I = 0x47");
  Serial.println("# 200 Hz, accel +/-4 g, gyro +/-1000 dps, low-noise mode");
  Serial.println(
      "timestamp_us,physical_ax_g,physical_ay_g,physical_az_g,"
      "physical_gx_dps,physical_gy_dps,physical_gz_dps,temperature_c");
}

void loop() {
  if (!dataReady()) {
    delayMicroseconds(250);
    return;
  }

  ImuSample sample;
  if (!readSample(sample)) {
    Serial.println("# WARNING: sensor returned an invalid startup sample");
    return;
  }

  Serial.printf("%lu,%.4f,%.4f,%.4f,%.2f,%.2f,%.2f,%.2f\n",
                static_cast<unsigned long>(sample.timestampUs),
                sample.accelXG, sample.accelYG, sample.accelZG,
                sample.gyroXDps, sample.gyroYDps, sample.gyroZDps,
                sample.temperatureC);
}
