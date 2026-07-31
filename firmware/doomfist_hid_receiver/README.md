# Doomfist ESP-NOW HID receiver

This ESP32-C3 is the desk-side wireless receiver. It receives motion packets
from the wearable nodes over ESP-NOW and will later forward validated packets
to the STM32 HID bridge over UART.

## First left-arm link test

Both projects currently use ESP-NOW channel 6 and a 28-byte
`MotionPacketV1`. The left arm currently broadcasts while the receiver link is
tested. Its peer should be changed to the receiver's startup `station_mac`
before final use so unicast link-layer acknowledgement and retries are enabled.

1. Build and upload this receiver project.
2. Open its serial monitor at 460800 baud and note `station_mac`.
3. Build and upload `../doomfist_left`.
4. Keep the arm sensor still during its startup calibration.
5. Confirm that the receiver shows an `ONLINE` status line for node 1.

At 200 Hz, `rate_hz` should be near 200 and `interval_us` should average near
5000. `missing`, `duplicates`, `out_of_order`, `invalid_lengths`, and
`queue_drops` should normally remain zero during a short-range bench test.

The receiver prints only aggregate status every two seconds. `interval_us`
shows average/minimum/maximum packet-arrival spacing, `jitter_us` is its
standard deviation, and `queue_us` shows average/maximum time between the
ESP-NOW callback and main-loop processing. Every valid packet is still counted
and offered to the STM32 UART placeholder.

## STM32 UART placeholder

No UART bytes are transmitted yet. The reserved connection is:

| Receiver ESP32-C3 | STM32 HID bridge | Purpose |
| --- | --- | --- |
| GPIO5 TX | D9 / PD9 USART3_RX | Receiver to STM32 |
| GPIO4 RX | D8 / PD8 USART3_TX | STM32 to receiver |
| GND | GND | Shared reference |

The target is 921600 baud, 8N1. Before enabling it, the UART protocol still
needs a start marker, packet type, length, and CRC so a dropped byte cannot
silently corrupt HID input.

## Build

```sh
pio run
pio device monitor
```
