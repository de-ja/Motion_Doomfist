---
paths:
  - "firmware/doomfist_left/**/*"
  - "firmware/doomfist_hid_receiver/**/*"
  - "firmware/doomfist_torso/**/*"
  - "firmware/common/motion_protocol/**/*"
---

# ESP32 motion and radio rules

## Left-arm hardware

- Target: ESP32-C3 DevKitM-1 compatible board using Arduino through PlatformIO.
- ICM-42688-P SPI wiring: GPIO4 SCLK, GPIO5 MISO, GPIO6 MOSI, GPIO7 CS.
- SPI is mode 3 at 4 MHz. Sensor configuration is 200 Hz, accelerometer
  +/-4 g, gyroscope +/-1000 dps.
- Startup processing uses a 2-second warmup, 1000 stationary calibration
  samples with motion rejection, bias subtraction, and a 50 Hz software gyro
  low-pass filter. Calibration orientation is arbitrary, but the sensor must
  remain still.

## ESP-NOW

- All nodes currently use channel 6 from `DoomfistRadioConfig.h`.
- Current left-arm mode is broadcast. The MAC printed as receiver `source` is
  the sender's MAC, not the desk receiver's station MAC.
- `MotionPacketV1` is a packed 28-byte, little-endian packet. It carries magic,
  version, node ID, sequence, sender timestamp, accel in milli-g, gyro in
  centi-dps, temperature in centi-C, and flags.
- Node IDs are left arm 1, right arm 2, torso 3.
- `esp_now_send()` returning `ESP_OK` means the driver accepted the frame; it
  does not prove that the receiver application processed it.
- Keep sequence, invalid-packet, queue-drop, rate, jitter, and missing-packet
  counters visible in low-rate diagnostics.
- Judge radio changes by receiver-side rate/loss/jitter plus sender status.
  Before a prior pacing experiment the bench link was about 193-195 Hz with
  roughly 1.5% window loss; the one-in-flight broadcast gate reduced reception
  to roughly 85-106 Hz with very high loss and was reverted.

## Receiver-to-STM32 placeholder

- Reserved wiring: receiver GPIO5 TX -> STM32 D9/PD9 USART3_RX; receiver GPIO4
  RX <- STM32 D8/PD8 USART3_TX; shared ground; 3.3 V logic.
- Planned link is 921600 8N1. `Stm32UartBridge` currently counts offered packets
  but deliberately transmits no bytes until framing and CRC exist.
