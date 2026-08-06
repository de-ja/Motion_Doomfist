---
paths:
  - "firmware/doomfist_hid_bridge/**/*"
---

# STM32 HID bridge rules

- Target: WeAct STM32H750VBT6, PlatformIO `weact_mini_h750vbtx`, Arduino STM32
  framework, USB DFU upload, composite keyboard/mouse HID enabled.
- Limit the image to the STM32H750VB's real 128 KiB internal flash as configured
  in `platformio.ini`.
- Board labels D8 and D9 mean MCU pins PD8 and PD9, not generic Arduino digital
  pins. PD8 is USART3_TX and PD9 is USART3_RX.
- Initial UART wiring powers each board separately over USB and joins grounds;
  do not connect two 3.3 V outputs or tied 5 V rails.
- Current K1 is active-high on PC13 and the blue status LED is PE3. K1 currently
  alternates held `A` and `D` for HID testing.
- HID code can control the development computer. Require an explicit clutch or
  enable input during mouse bring-up, release held keys on faults, and make
  unplug/reset recovery straightforward.
- The installed STM32 Arduino `Mouse.move()` API accepts signed 8-bit X/Y
  deltas. Preserve fractional gyro-derived counts and split or defer values
  outside -127..127 rather than silently losing motion through clamping.
- Initial gyro mouse mapping should be linear:
  `delta_degrees = gyro_dps * dt_seconds`, then
  `mouse_counts = delta_degrees * counts_per_degree`.
- Start with tentative left-arm gyro Z -> mouse X and gyro Y -> mouse Y, but
  verify axes and signs on mounted hardware before treating them as final.
- Reject stale packets, cap unreasonable timestamp gaps, and emit neutral input
  when the radio/UART stream times out.
- Do not add more smoothing or a dynamic sensitivity curve until linear local-
  space aiming is measured. Player-space fusion using gyro plus gravity is a
  later response to demonstrated roll-dependent axis coupling.
