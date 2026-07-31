# Left-Arm Node

## ICM-42688-P SPI wiring

This node targets the current 7+3-pin vendor breakout shown in
`vendor/ICM42688/SCH42688new.pdf`. Its seven-pin `H3` header connects as
follows:

| `H3` pin | ICM-42688-P label | ESP32-C3 SuperMini | Purpose |
| --- | --- | --- | --- |
| 1 | `VCC` | `3.3` | Module power |
| 2 | `GND` | `G` | Common ground |
| 3 | `SA0/MISO` | `GPIO5` | SPI controller input |
| 4 | `SDA/MOSI` | `GPIO6` | SPI controller output |
| 5 | `SCL/SCLK` | `GPIO4` | SPI clock |
| 6 | `CS` | `GPIO7` | Active-low chip select |
| 7 | `INT1` | `GPIO10` (optional) | Future data-ready interrupt |

The separate three-pin `H2` header is:

| `H2` pin | Label | Bring-up connection |
| --- | --- | --- |
| 1 | `3V3` | Leave disconnected |
| 2 | `GND` | Leave disconnected; `H3-2` already supplies ground |
| 3 | `INT2` | Leave disconnected |

Do not connect `H2-1` while powering the module through `H3-1 VCC`. The
vendor module specification permits 3.3--5 V at `VCC`, but this project uses
the ESP32's 3.3 V rail so that all power and logic remain at 3.3 V. Never
connect the sensor signals to 5 V logic. The older one-piece eight-pin board
shown elsewhere in the vendor folder is not the revision used here.

The bring-up sketch uses SPI mode 3 at 4 MHz. Keep the four SPI signal wires
short and run a ground wire beside them when possible. The ICM-42688-P itself
supports up to 24 MHz, but 4 MHz is ample for the initial 200 Hz data stream
and is more forgiving of breadboard wiring.

### Firmware and status

Build the PlatformIO firmware from the repository root with:

```sh
platformio run -d firmware/doomfist_left
```

Open the serial monitor at 460800 baud. A successful start reports
`WHO_AM_I = 0x47`, completes stationary gyroscope calibration, and then prints
IMU health samples at 10 Hz plus one radio submission summary each second.
Every 200 Hz sensor sample is still offered to ESP-NOW; serial output is only
the slower diagnostic view.

The firmware polls the sensor's data-ready status, so `INT1` may remain
disconnected. It configures both sensing blocks for 200 Hz low-noise operation,
the accelerometer for +/-4 g, and the gyroscope for +/-1000 degrees/second.
The firmware currently uses a broadcast peer. Copy the desk receiver's startup
`station_mac` into `src/main.cpp` to switch the final link to acknowledged
unicast. Do not use the receiver's `source` field: that is this arm's MAC.

## IMU placement and orientation

Mount the ICM-42688-P rigidly on the dorsal (top) side of the left forearm, approximately halfway between the wrist and elbow. A position around 50–65% of the distance from the wrist toward the elbow is the initial target. Avoid mounting directly over a large muscle belly, and ensure the sensor cannot slide or rotate during fast movement.

Use this project coordinate frame while the forearm points forward in a neutral, approximately horizontal pose:

- **+X:** Along the forearm, pointing from the elbow toward the hand.
- **+Y:** Across the forearm, pointing toward the wearer's left.
- **+Z:** Perpendicular to the dorsal forearm, pointing away from the skin.

```text
                        +X
Left elbow  ─────────────────────────► left hand
                         IMU
                          ↑ +Z, away from skin

+Y points toward the wearer's left.
```

The breakout board does not have to be manufactured with axes matching this frame. Firmware must swap or negate its physical sensor axes so its reported values follow the project frame.

### Initial aiming-axis mapping

| Project gyro axis | Expected motion | Initial output |
| --- | --- | --- |
| `gyro_z` | Horizontal forearm sweep | Mouse X |
| `gyro_y` | Raise or lower forearm | Mouse Y |
| `gyro_x` | Forearm pronation/supination | Ignore initially |

### Orientation verification

Before enabling mouse output:

1. Hold the forearm forward and level.
2. Sweep it horizontally and verify that `gyro_z` is the dominant channel.
3. Raise and lower it and verify that `gyro_y` is the dominant channel.
4. Rotate the wrist/forearm and verify that `gyro_x` is the dominant channel.
5. Record the physical-to-project axis mapping and sign inversions in this README once measured.

### Verified left-arm transform

To be completed after the mounted hardware is tested:

```text
project +X = TBD physical axis/sign
project +Y = TBD physical axis/sign
project +Z = TBD physical axis/sign
```

## Planned responsibilities

- Sample the left ICM-42688-P over SPI.
- Read the left-arm clutch and action switches.
- Sample the left EMG channel when that feature is introduced.
- Timestamp and package input data.
- Transmit left-arm packets to the desk receiver through ESP-NOW.
- Enter a safe neutral state when sensor acquisition fails.
