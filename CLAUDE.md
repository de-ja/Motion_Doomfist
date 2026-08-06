# Motion Doomfist project memory

## Project goal

- Build a low-latency wearable controller for Doomfist in Overwatch 2.
- Wearable ESP32-C3 nodes sample motion and switches, a desk ESP32-C3 receives
  ESP-NOW packets, and a WeAct STM32H750 exposes USB keyboard and mouse HID.
- Prefer measurable latency, predictable control, and safe failure behavior
  over speculative optimization.

## Architecture

```text
Wearable ESP32-C3 + IMU
        -> ESP-NOW
Desk ESP32-C3 receiver
        -> 921600-baud UART (planned; currently a placeholder)
WeAct STM32H750
        -> composite USB keyboard/mouse HID
PC
```

- `firmware/doomfist_left`: left-arm ESP32-C3 and ICM-42688-P.
- `firmware/doomfist_hid_receiver`: desk ESP32-C3 ESP-NOW receiver.
- `firmware/doomfist_hid_bridge`: STM32H750 USB HID controller.
- `firmware/doomfist_torso`: torso ESP32-C3 firmware.
- `firmware/common/motion_protocol`: shared radio packet and channel settings.
- `vendor/`: downloaded schematics and datasheets; intentionally gitignored.

Read the target's README and its path-scoped rules before changing firmware.
Treat source code and vendor documents as authoritative when prose is stale.

## Working rules

- Add concise comments where hardware calls, register values, callbacks,
  protocol behavior, timing, or non-obvious function calls need explanation.
  Explain why; do not narrate obvious syntax.
- Use Doxygen `///` API documentation in headers and focused `//` rationale
  comments in implementations, following `.claude/rules/embedded-cpp.md`.
- Preserve user changes in a dirty worktree. Do not delete, stage, commit, or
  push unrelated changes.
- Do not upload to a guessed serial port when multiple boards are connected.
  Prefer stable `/dev/serial/by-id/` or `/dev/serial/by-path/` paths.
- Keep wearable/receiver protocol changes backward-detectable by updating the
  packet version or validation. Preserve packed wire-layout assertions.
- Do not claim a hardware behavior is verified from compilation alone. Record
  firmware build results separately from bench-test results.
- Update the nearest README when pin assignments, wiring, protocol layout,
  build commands, or verified behavior changes.

## Build commands

Run from the repository root:

```sh
pio run -d firmware/doomfist_left
pio run -d firmware/doomfist_hid_receiver
pio run -d firmware/doomfist_hid_bridge
pio run -d firmware/doomfist_torso
```

Build every affected target. Shared protocol changes require rebuilding every
consumer. The ESP32 serial monitors use 460800 baud unless a target says
otherwise.

## Current verified state and next milestone

- Left-arm ICM-42688-P SPI acquisition and stationary gyro calibration work.
- ESP-NOW broadcast reception works; receiver status measures per-node rate,
  loss, arrival jitter, and queue delay every two seconds.
- A one-transmission-in-flight ESP-NOW gate caused a severe throughput
  regression in broadcast mode and was reverted. Do not reintroduce it without
  an isolated benchmark.
- The STM32 enumerates as composite keyboard/mouse HID. Its K1 button currently
  alternates held `A` and `D`; mouse motion is not implemented.
- Next: implement framed ESP32-to-STM32 UART with CRC and timeout, then a simple
  linear gyro-to-relative-mouse mapper with a clutch. Add player-space sensor
  fusion only if mounted-arm testing shows unacceptable axis coupling.
