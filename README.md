# Motion_Doomfist

This is an embedded project aimed to build a motion controller for Doomfist in Overwatch 2. The ambitious goal is for it to be actually playable.

## Documentation

- [Architecture proposal](Architecture%20Proposal.md)
- [Design timeline and milestones](Design%20Timeline%20and%20Milestones.md)
- [ESP32-C3 SuperMini hardware notes](docs/hardware/esp32-c3-supermini.md)

## Firmware

- [Left-arm node](firmware/doomfist_left)
- [Torso node](firmware/doomfist_torso)
- [ESP-NOW desk receiver](firmware/doomfist_hid_receiver)
- [STM32 HID bridge](firmware/doomfist_hid_bridge)
- [Board sanity tests](firmware/tests)

Additional application firmware will be organized by deployable target as the project progresses.
