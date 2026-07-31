# Torso Node

The torso node uses the GY-9250 (MPU-9250) to turn deliberate torso lean into
W/A/S/D movement. The local ESP32-C3 reads the IMU over I2C, estimates pitch
and roll, and sends the movement state to the desk receiver through ESP-NOW.

## ESP32-C3 connection

Use I2C at 400 kHz. The GY-9250 schematic includes 10 kOhm pull-ups from `SDA`
and `SCL` to the board's 3.3 V rail, so no additional pull-ups are required for
the initial single-sensor bus.

| GY-9250 pin | ESP32-C3 SuperMini | Purpose |
| --- | --- | --- |
| `VCC` | `3.3` | Sensor-board power |
| `GND` | `G` | Common power and signal ground |
| `SDA` | `GPIO8` | I2C data |
| `SCL` | `GPIO9` | I2C clock |
| `INT` | Leave disconnected initially | Optional data-ready interrupt; `GPIO10` is reserved if this is added later |
| `ADO` | Leave disconnected | Onboard pull-down selects I2C address `0x68` |
| `NCS` | Leave disconnected | Onboard pull-up keeps the MPU-9250 in I2C mode |
| `EDA` | Leave disconnected | Auxiliary I2C data; not needed for the integrated magnetometer |
| `ECL` | Leave disconnected | Auxiliary I2C clock; not needed for the integrated magnetometer |
| `FSYNC` | Leave disconnected | External frame synchronization is not used |

All signals use 3.3 V logic. Do not connect a signal pin to 5 V. The full
breakout pin descriptions and schematic-derived pull-resistor details are in
the [GY-9250 vendor README](../../vendor/GY9250%20MPU9250/README.md).

`GPIO9` is also the ESP32-C3's `BOOT` strapping pin. The GY-9250's I2C pull-up
holds it high, which is the normal run state. If the ESP32 unexpectedly enters
the bootloader or becomes difficult to flash with the IMU attached, disconnect
`SCL` during flashing or move the I2C bus to two unused non-strapping GPIOs and
update this table and the firmware together.

### Connection checks

Before developing the movement controls:

1. Power the ESP32-C3 from USB and verify 3.3 V between the GY-9250 `VCC` and
   `GND` pins.
2. Scan the I2C bus and confirm a device responds at address `0x68`.
3. Read register `WHO_AM_I` (`0x75`) and confirm it returns `0x70` for an
   MPU-6500-compatible device or `0x71` for an MPU-9250. The torso's six-axis
   accelerometer/gyroscope firmware supports both identities.
4. Stream raw accelerometer and gyroscope values while moving the board by hand.
5. Only attach the battery/boost supply after the USB-powered setup is stable.

## Placement

Mount the IMU rigidly near the center of the upper chest, over or immediately
beside the sternum. The board should move with the rib cage rather than with a
loose shirt or dangling strap. Keep it away from a flexible harness joint, and
add strain relief so cable motion cannot rotate the sensor.

Place the component side of the board facing away from the body. Rotate the
board in its own plane so the MPU-9250's **physical +X axis points toward the
head**. In this preferred mounting orientation:

- **Physical +X:** Upward, toward the head.
- **Physical +Y:** Toward the wearer's right.
- **Physical +Z:** Forward, perpendicular to the chest and away from the body.

Use axis arrows printed on the board if present. The supplied GY-9250 schematic
does not show the PCB layout or relate the header edge to the sensor axes, so do
not infer an axis direction from the connector position. If the breakout has no
axis markings, determine the directions with the orientation test below before
finalizing the mount.

## Torso coordinate frame

Firmware and transmitted packets use this body-relative, right-handed
coordinate frame:

- **+X:** Vertically upward, toward the head.
- **+Y:** Horizontally toward the wearer's right.
- **+Z:** Forward, perpendicular to the chest and away from the body.

```text
                         +X (up, toward head)
                          ^
                          |
                   [ torso IMU ] ----> +Y (wearer's right)
                         /
                        / +Z (forward, away from chest)
```

With the preferred physical mounting above, the sensor and torso frames align,
so the firmware transform is the identity transform:

```text
torso +X = physical +X
torso +Y = physical +Y
torso +Z = physical +Z
```

Apply the same transform to accelerometer and gyroscope samples before angle
estimation or packet transmission.

## Movement mapping

| Torso motion | Main rotation axis | Output |
| --- | --- | --- |
| Lean forward | Torso Y | Hold `W` |
| Lean backward | Torso Y | Hold `S` |
| Lean left | Torso Z | Hold `A` |
| Lean right | Torso Z | Hold `D` |
| Turn around the vertical axis | Torso X | Ignore |

The table identifies the dominant axis, not the raw numeric sign. Confirm each
sign on the worn hardware before enabling keyboard output.

### Orientation verification

1. Wear the mount, stand upright, and record several seconds of stationary raw
   accelerometer and gyroscope data.
2. Lean forward and backward. Torso-Y gyroscope motion should dominate, and
   the estimated pitch sign should reverse between the two directions.
3. Lean left and right. Torso-Z gyroscope motion should dominate, and the
   estimated roll sign should reverse between the two directions.
4. Turn left and right without leaning. Torso-X gyroscope motion should
   dominate and must not generate W/A/S/D.
5. If any result differs, change the physical-to-torso axis swap/signs in
   firmware and record the verified transform below. Do not compensate by
   reversing W/A/S/D at several unrelated points in the pipeline.

### Configured torso transform

Verify this identity transform on the mounted breakout before enabling keyboard
output:

```text
torso +X = physical +X
torso +Y = physical +Y
torso +Z = physical +Z
```

## Drift-resistant angle estimation

Do not obtain torso angles by integrating the gyroscope alone. Gyroscope bias
would make that estimate drift even while the wearer stands still. Combine the
short-term gyroscope motion with the accelerometer's long-term gravity reference
using a complementary or six-axis attitude filter. Yaw is not needed for torso
W/A/S/D, so the magnetometer can remain disabled initially.

Initial targets:

- Sample the IMU at 100–200 Hz over 400 kHz I2C.
- At startup, require 1–2 seconds of stationary, upright data to estimate gyro
  bias and the neutral torso angle.
- Do not emit movement keys until calibration succeeds.
- Start with approximately 12–15 degrees of lean to press a key.
- Release it at a lower angle, approximately 6–10 degrees, to add hysteresis.
- Add a short time qualification so footsteps or strap bumps do not tap keys.
- Release all movement keys immediately when IMU data becomes invalid or stale.

Do not continuously redefine neutral while a direction is active, because that
would eventually cancel a deliberate sustained lean. Recalibrate only through
an explicit action or a carefully validated stationary-neutral detector.

## Planned responsibilities

- Initialize and validate the MPU-9250 over I2C.
- Calibrate gyroscope bias and the upright neutral orientation.
- Transform physical sensor axes into the torso frame.
- Estimate drift-resistant pitch and roll.
- Apply thresholds, hysteresis, and time qualification to produce W/A/S/D state.
- Timestamp and transmit torso packets through ESP-NOW.
- Enter a safe neutral state and release every movement key on sensor failure,
  stale data, node reset, or disconnect.
