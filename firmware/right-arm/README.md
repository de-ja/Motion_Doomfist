# Right-Arm Node

## IMU placement and orientation

Mount the ICM-42688-P rigidly on the dorsal (top) side of the right forearm, approximately halfway between the wrist and elbow. A position around 50–65% of the distance from the wrist toward the elbow is the initial target. Avoid mounting directly over a large muscle belly, and ensure the sensor cannot slide or rotate during fast movement.

Use this project coordinate frame while the forearm points forward in a neutral, approximately horizontal pose:

- **+X:** Along the forearm, pointing from the elbow toward the hand.
- **+Y:** Across the forearm, pointing toward the wearer's left.
- **+Z:** Perpendicular to the dorsal forearm, pointing away from the skin.

```text
                         +X
Right elbow  ─────────────────────────► right hand
                          IMU
                           ↑ +Z, away from skin

+Y points toward the wearer's left.
```

The breakout board does not have to be manufactured with axes matching this frame. Firmware must swap or negate its physical sensor axes so its reported values follow the project frame. Do not mirror the project frame merely because this is the right arm; keeping both arms in the same coordinate convention simplifies receiver and STM32 processing.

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

### Verified right-arm transform

To be completed after the mounted hardware is tested:

```text
project +X = TBD physical axis/sign
project +Y = TBD physical axis/sign
project +Z = TBD physical axis/sign
```

## Planned responsibilities

- Sample the right ICM-42688-P over SPI.
- Read the right-arm clutch and action switches.
- Sample the right EMG channel when that feature is introduced.
- Timestamp and package input data.
- Transmit right-arm packets to the desk receiver through ESP-NOW.
- Enter a safe neutral state when sensor acquisition fails.
