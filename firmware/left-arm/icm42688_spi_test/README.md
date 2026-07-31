# Left-arm ICM-42688 SPI firmware

This PlatformIO project brings up the left-arm ICM-42688-P, performs stationary
gyroscope calibration, filters angular-rate samples, and contains the initial
ESP-NOW transmitter boundary.

## Source layout

```text
src/main.cpp                         application setup and sample loop
lib/icm42688/src/                    SPI sensor driver
lib/imu_processing/src/             gyro calibration and low-pass filter
lib/esp_now_transport/src/           ESP-NOW packet and transmitter placeholder
```

The project still uses the Arduino framework for GPIO, SPI, timing, USB serial,
Wi-Fi, and ESP-NOW APIs. PlatformIO provides the project structure, dependency
discovery, build, and upload workflow.

## ESP-NOW placeholder

ESP-NOW is disabled in `src/main.cpp`. Before enabling it, set:

- `peerMac` to the desk receiver ESP32-C3's Wi-Fi station MAC address.
- `channel` to the fixed channel shared by every Doomfist ESP-NOW node.
- `enabled` to `true`.

The current `MotionPacketV1` is a packed, little-endian, 28-byte binary packet:

| Field | Representation |
| --- | --- |
| Magic and version | Protocol identification |
| Node ID | `1` for the left arm |
| Sequence | 32-bit packet counter |
| Timestamp | ESP32 microseconds since boot |
| Acceleration XYZ | Signed 16-bit milli-g |
| Gyroscope XYZ | Signed 16-bit centi-degrees/second |
| Temperature | Signed 16-bit centi-degrees Celsius |
| Flags | Bit 0 indicates calibrated and filtered gyro data |

The placeholder initializes station mode, selects the configured channel, adds
one unencrypted peer, and sends one packet for each processed IMU sample. It
does not yet include delivery callbacks, receiver firmware, packet-loss
statistics, encryption, or the receiver-to-STM32 UART framing.

## Build and upload

```sh
pio run
pio run --target upload
```

On each boot, keep the sensor motionless at any orientation during the two
second warmup and approximately five second calibration window.
