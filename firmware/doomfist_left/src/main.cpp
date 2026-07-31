#include <Arduino.h>
#include <SPI.h>
#include <WiFi.h>

#include "DoomfistRadioConfig.h"
#include "EspNowTransmitter.h"
#include "GyroProcessor.h"
#include "Icm42688.h"

namespace {

constexpr Icm42688Pins kImuPins = {
    4,  // SCLK
    5,  // MISO
    6,  // MOSI
    7,  // CS
};
constexpr uint32_t kSpiFrequencyHz = 4000000;

// Keep the peer in broadcast mode until the desk receiver's station_mac is
// copied here. The MAC shown as "source" by the receiver belongs to this arm.
constexpr EspNowConfig kEspNowConfig = {
    true,
    {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF},
    kDoomfistEspNowChannel,
    static_cast<uint8_t>(MotionNodeId::LeftArm),
};

Icm42688 imu(SPI, kImuPins, kSpiFrequencyHz);
GyroProcessor gyroProcessor;
EspNowTransmitter espNow;
uint32_t lastSamplePrintMs = 0;
uint32_t lastRadioStatsMs = 0;
uint32_t previousAcceptedCount = 0;

[[noreturn]] void stopWithImuError() {
  Serial.printf("# ERROR: expected WHO_AM_I 0x47, received 0x%02X\n",
                imu.identity());
  Serial.println(
      "# Check 3.3V/GND, GPIO4=SCLK, GPIO5=MISO, GPIO6=MOSI, GPIO7=CS.");
  while (true) {
    delay(1000);
  }
}

void printSample(const ImuSample& sample) {
  Serial.printf("%lu,%.4f,%.4f,%.4f,%.2f,%.2f,%.2f,%.2f\n",
                static_cast<unsigned long>(sample.timestampUs),
                sample.accelXG, sample.accelYG, sample.accelZG,
                sample.gyroXDps, sample.gyroYDps, sample.gyroZDps,
                sample.temperatureC);
}

}  // namespace

void setup() {
  Serial.begin(460800);
  delay(1200);

  Serial.println();
  Serial.println("# Doomfist left-arm ICM-42688-P SPI bring-up");
  Serial.printf("# SCLK=GPIO%d MISO=GPIO%d MOSI=GPIO%d CS=GPIO%d SPI=%lu Hz\n",
                kImuPins.sclk, kImuPins.miso, kImuPins.mosi,
                kImuPins.chipSelect,
                static_cast<unsigned long>(kSpiFrequencyHz));

  if (!imu.begin()) {
    stopWithImuError();
  }

  Serial.println("# ICM-42688-P detected; WHO_AM_I = 0x47");
  Serial.println("# 200 Hz, accel +/-4 g, gyro +/-1000 dps, low-noise mode");
  gyroProcessor.calibrate(imu, Serial);

  espNow.begin(kEspNowConfig);
  const String localMac = WiFi.macAddress();
  Serial.printf(
      "# ESP-NOW: %s channel=%u local_mac=%s peer=broadcast\n",
      espNow.status(), kDoomfistEspNowChannel, localMac.c_str());
  Serial.println(
      "timestamp_us,physical_ax_g,physical_ay_g,physical_az_g,"
      "calibrated_filtered_gx_dps,calibrated_filtered_gy_dps,"
      "calibrated_filtered_gz_dps,temperature_c");
}

void loop() {
  if (!imu.dataReady()) {
    delayMicroseconds(250);
    return;
  }

  ImuSample sample;
  if (!imu.readSample(sample)) {
    Serial.println("# WARNING: sensor returned an invalid startup sample");
    return;
  }

  gyroProcessor.process(sample);
  if (espNow.ready()) {
    espNow.send(sample);
  }

  const uint32_t nowMs = millis();
  if (nowMs - lastSamplePrintMs >= 100) {
    lastSamplePrintMs = nowMs;
    printSample(sample);
  }
  if (nowMs - lastRadioStatsMs >= 1000) {
    const uint32_t acceptedThisSecond =
        espNow.sendAccepted() - previousAcceptedCount;
    previousAcceptedCount = espNow.sendAccepted();
    lastRadioStatsMs = nowMs;
    Serial.printf(
        "# TX: accepted_per_second=%lu attempts=%lu accepted=%lu rejected=%lu\n",
        static_cast<unsigned long>(acceptedThisSecond),
        static_cast<unsigned long>(espNow.sendAttempts()),
        static_cast<unsigned long>(espNow.sendAccepted()),
        static_cast<unsigned long>(espNow.sendRejected()));
  }
}
