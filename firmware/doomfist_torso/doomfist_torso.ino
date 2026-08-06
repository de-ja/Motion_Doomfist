// Arduino IDE reference sketch for the Doomfist torso MPU-9250.
//
// PlatformIO does not build this root-level file; its active firmware is under
// src/. This sketch is kept as a simpler bring-up and learning reference.

#include <Wire.h>

const int SDA_PIN = 8;
const int SCL_PIN = 9;
const uint8_t MPU9250_ADDRESS = 0x68;

const uint8_t WHO_AM_I = 0x75;
const uint8_t PWR_MGMT_1 = 0x6B;
const uint8_t PWR_MGMT_2 = 0x6C;
const uint8_t SMPLRT_DIV = 0x19;
const uint8_t CONFIG = 0x1A;
const uint8_t GYRO_CONFIG = 0x1B;
const uint8_t ACCEL_CONFIG = 0x1C;
const uint8_t ACCEL_CONFIG_2 = 0x1D;
const uint8_t ACCEL_XOUT_H = 0x3B;

/// @brief Writes one register to the fixed-address bring-up sensor.
///
/// @param registerAddress Register address from the MPU user bank.
/// @param value Byte written to that register.
void writeRegister(uint8_t registerAddress, uint8_t value) {
  Wire.beginTransmission(MPU9250_ADDRESS);
  Wire.write(registerAddress);
  Wire.write(value);
  Wire.endTransmission();
}

/// @brief Reads consecutive sensor registers using an I2C repeated start.
///
/// @param startRegister First register address to read.
/// @param[out] data Destination buffer.
/// @param length Number of requested bytes.
/// @return true when every requested byte is received.
bool readRegisters(uint8_t startRegister, uint8_t* data, uint8_t length) {
  Wire.beginTransmission(MPU9250_ADDRESS);
  Wire.write(startRegister);

  // `false` suppresses STOP so requestFrom() continues as one combined
  // register-select/read transaction.
  if (Wire.endTransmission(false) != 0) {
    return false;
  }

  if (Wire.requestFrom(MPU9250_ADDRESS, length) != length) {
    return false;
  }

  for (uint8_t index = 0; index < length; ++index) {
    data[index] = Wire.read();
  }

  return true;
}

/// @brief Reads one register, returning zero if the transaction fails.
uint8_t readRegister(uint8_t registerAddress) {
  uint8_t value = 0;
  readRegisters(registerAddress, &value, 1);
  return value;
}

/// @brief Combines big-endian sensor bytes into a signed value.
int16_t combineBytes(uint8_t highByte, uint8_t lowByte) {
  return static_cast<int16_t>((static_cast<uint16_t>(highByte) << 8) |
                              lowByte);
}

/// @brief Initializes the Arduino IDE reference sketch and 6-DoF sensor.
void setup() {
  Serial.begin(115200);
  delay(1200);

  // Use explicit ESP32-C3 pins rather than board-dependent Wire defaults.
  Wire.begin(SDA_PIN, SCL_PIN, 400000);
  Wire.setTimeOut(20);

  Serial.println();
  Serial.println("# Doomfist torso 6-DoF IMU Arduino bring-up");

  const uint8_t identity = readRegister(WHO_AM_I);
  Serial.printf("# WHO_AM_I = 0x%02X\n", identity);

  if (identity != 0x70 && identity != 0x71) {
    Serial.println("# Expected supported identity 0x70 or 0x71.");
    while (true) {
      delay(1000);
    }
  }

  // Reset and wake the MPU-6500/MPU-9250-compatible motion sensor.
  writeRegister(PWR_MGMT_1, 0x80);
  delay(100);
  writeRegister(PWR_MGMT_1, 0x01);
  writeRegister(PWR_MGMT_2, 0x00);
  delay(10);

  // Configure 100 Hz sampling and low-pass filtering.
  writeRegister(SMPLRT_DIV, 9);
  writeRegister(CONFIG, 0x03);
  writeRegister(ACCEL_CONFIG_2, 0x03);

  // Use +/- 2 g accelerometer and +/- 250 degrees/s gyroscope ranges.
  writeRegister(ACCEL_CONFIG, 0x00);
  writeRegister(GYRO_CONFIG, 0x00);

  Serial.println(
      "# Torso frame: +X=up, +Y=wearer's right, +Z=forward away from chest.");
  Serial.println(
      "timestamp_ms,torso_ax_g,torso_ay_g,torso_az_g,"
      "torso_gx_dps,torso_gy_dps,torso_gz_dps,temperature_c");
}

/// @brief Reads and prints the complete 6-DoF register block at 2 Hz.
void loop() {
  uint8_t bytes[14];
  if (!readRegisters(ACCEL_XOUT_H, bytes, sizeof(bytes))) {
    Serial.println("# ERROR: failed to read 6-DoF IMU");
    delay(100);
    return;
  }

  // The 14-byte burst preserves temporal alignment among acceleration,
  // temperature, and angular-rate channels.
  const int16_t rawAccelX = combineBytes(bytes[0], bytes[1]);
  const int16_t rawAccelY = combineBytes(bytes[2], bytes[3]);
  const int16_t rawAccelZ = combineBytes(bytes[4], bytes[5]);
  const int16_t rawTemperature = combineBytes(bytes[6], bytes[7]);
  const int16_t rawGyroX = combineBytes(bytes[8], bytes[9]);
  const int16_t rawGyroY = combineBytes(bytes[10], bytes[11]);
  const int16_t rawGyroZ = combineBytes(bytes[12], bytes[13]);

  // This mounting makes the sensor and torso frames identical:
  // +X is up, +Y is the wearer's right, and +Z is forward.
  const float accelXG = rawAccelX / 16384.0;
  const float accelYG = rawAccelY / 16384.0;
  const float accelZG = rawAccelZ / 16384.0;
  const float gyroXDps = rawGyroX / 131.0;
  const float gyroYDps = rawGyroY / 131.0;
  const float gyroZDps = rawGyroZ / 131.0;
  const float temperatureC = rawTemperature / 333.87 + 21.0;

  Serial.printf("%lu,%.3f,%.3f,%.3f,%.1f,%.1f,%.1f,%.1f\n",
                static_cast<unsigned long>(millis()), accelXG, accelYG,
                accelZG, gyroXDps, gyroYDps, gyroZDps, temperatureC);

  delay(500);
}
