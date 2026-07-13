# Project Doomfist — Design Timeline and Milestones

This roadmap translates the system described in [Architecture Proposal.md](Architecture%20Proposal.md) into a staged development plan. Dates are expressed as project weeks so the plan can begin whenever all required hardware is available.

## Planning assumptions

- One primary developer working part-time, with approximately 8–12 focused hours per week.
- All major components in the architecture proposal are available at the start of Week 1.
- Development begins on breadboards with USB power; batteries and wearable mounting are introduced only after the electronics work reliably.
- The initial functional target includes both forearm IMUs, the torso IMU, finger switches, ESP-NOW, the receiver UART link, and STM32 USB mouse/keyboard output.
- EMG inputs are integrated after the primary motion and button controls are stable because they are not latency-critical.
- Schedule ranges include debugging time but not shipping delays or replacement of defective hardware.

## Milestone summary

| Milestone | Target | Estimated window | Completion result |
| --- | --- | --- | --- |
| **M1 — Breadboard proof of concept** | Complete the full sensor-to-PC pipeline | Weeks 1–6 | Physical inputs produce mouse and keyboard events through the complete ESP32 → ESP-NOW → receiver ESP32 → STM32 → USB path |
| **M2 — Integrated wearable prototype** | Move proven circuits onto wearable nodes | Weeks 7–9 | Three battery-powered, body-mounted nodes operate safely and consistently |
| **M3 — Performance and control validation** | Tune controls and verify latency/reliability | Weeks 10–12 | Aiming, movement, clutching, and buttons are usable with measured performance |
| **M4 — Design freeze and final prototype** | Produce a repeatable finished prototype | Weeks 13–15 | Hardware, firmware, configuration, and assembly are documented and reproducible |

---

## Milestone 1 — Breadboard Proof of Concept

**Objective:** Prove every major hardware and firmware interface in the proposed architecture, first in isolation and then as one complete breadboard system.

**Estimated duration:** 6 weeks

### Task 1.1 — Prepare the development and test setup

**Target:** Week 1

- Inventory and visually inspect all MCU boards, sensors, switches, and power modules.
- Record the exact board revisions and pinouts.
- Install the ESP32-C3 and STM32 toolchains and create minimal firmware projects.
- Prepare a serial logging method and a consistent test checklist.
- Define a shared pin-assignment table before connecting modules.
- Keep LiPo batteries disconnected during early breadboard work.

**Done when:** Every MCU can be flashed repeatedly, produces a serial heartbeat, and recovers normally after reset and power cycling.

### Task 1.2 — Breadboard and sanity-check individual modules

**Target:** Week 1

- Test all four ESP32-C3 boards individually.
- Test the STM32H750 board, including its debug/programming interface and USB-capable connector.
- Verify stable 3.3 V and 5 V rails with a multimeter before attaching sensors.
- Confirm that each ICM-42688-P responds with the expected device identity over SPI.
- Confirm that the MPU6050 responds with the expected device identity over I2C.
- Verify each mechanical switch with GPIO input and debounce handling.
- Read each EMG module with an ESP32 ADC using a safe test signal or controlled muscle input.

**Done when:** Every board and module passes an individual power, communications, and basic data test; failures are identified before system integration begins.

### Task 1.3 — Connect sensors and controls to their wearable ESP32s

**Target:** Week 2

- Configure the left and right forearm ESP32s to sample one ICM-42688-P each over SPI.
- Confirm gyro direction, axis mapping, sample rate, range, and timestamp behavior.
- Configure the torso ESP32 to sample the MPU6050 over 400 kHz I2C.
- Calculate torso pitch and roll from the gravity vector and verify the sign of each direction.
- Add the clutch and primary-action switches to the appropriate forearm nodes.
- Add raw EMG ADC acquisition without mapping it to gameplay yet.
- Print structured sensor/control data over USB serial for inspection.

**Done when:** All three wearable ESP32s simultaneously produce stable, correctly oriented sensor readings and reliable button states for at least 30 minutes without resets or bus errors.

### Task 1.4 — Define the inter-processor data contract

**Target:** End of Week 2

- Define node IDs for left forearm, right forearm, and torso.
- Define fixed-size ESP-NOW packets containing a protocol version, node ID, sequence number, timestamp, sensor values, button bits, and integrity/error information as needed.
- Define the receiver-to-STM32 UART frame format.
- Decide how stale data, lost packets, out-of-order packets, and node disconnects are handled.
- Document byte order, units, scaling, and expected update rates.

**Done when:** The packet and UART formats are documented and can be encoded/decoded by automated host-side or firmware tests using known test vectors.

### Task 1.5 — Establish ESP-NOW communication

**Target:** Week 3

- Bring up one wearable ESP32 and the receiver ESP32 first.
- Verify sequence numbers, packet integrity, packet rate, and reconnect behavior.
- Add the remaining two wearable nodes.
- Measure packet loss and inter-arrival jitter with all three nodes transmitting.
- Test at the intended desk-to-body distance and in a normal 2.4 GHz Wi-Fi environment.
- Ensure a missing or restarted node cannot lock up the receiver.

**Done when:** The receiver obtains correctly identified data from all three nodes for at least one hour, reports packet statistics, and safely detects stale/disconnected nodes.

### Task 1.6 — Connect the ESP32 receiver to the STM32

**Target:** Week 4

- Wire a shared ground and the ESP32-to-STM32 UART connection at compatible logic levels.
- Configure the UART for 921,600 baud initially.
- Implement framing, parsing, validation, and timeout handling on the STM32.
- Send synthetic known-value frames before forwarding live sensor data.
- Stress-test the UART link at the maximum expected aggregate packet rate.

**Done when:** The STM32 correctly decodes both synthetic and live data from all three nodes for at least one hour with no framing failures that affect control state.

### Task 1.7 — Program STM32 mouse and keyboard behavior

**Target:** Weeks 5–6

- Configure the STM32 as a composite USB HID mouse and keyboard.
- Verify enumeration and basic mouse/keyboard reports on the PC.
- Integrate forearm gyro velocity over measured time to produce mouse `dx` and `dy`.
- Implement initial axis inversion, sensitivity, dead-zone, and output clamping settings.
- Implement clutch behavior so held clutch input suppresses aiming movement.
- Convert torso pitch/roll thresholds into W/A/S/D press and release events with hysteresis.
- Map mechanical switches to mouse buttons and initial keyboard actions.
- Add fail-safe release behavior so packet loss, node reset, or disconnect cannot leave a key or mouse button held.
- Keep EMG mapping disabled or conservative until its idle/noise thresholds are characterized.

**Done when:** Physical sensor and switch inputs travel through the complete production-intent signal path and generate the expected mouse and keyboard behavior on a PC.

### Milestone 1 acceptance test

Milestone 1 is reached only when all of the following pass in one integrated breadboard demonstration:

- Both forearm IMUs control mouse motion with correct axis directions.
- Either clutch input pauses the intended aiming input without causing a camera jump on release.
- Torso lean produces W/A/S/D press and release behavior with no rapid threshold chatter.
- Primary mechanical switches generate the intended mouse or keyboard events.
- All three sensor nodes transmit concurrently through ESP-NOW.
- The desk ESP32 forwards data to the STM32 over UART.
- The STM32 presents a working USB mouse and keyboard to the PC.
- Loss or reset of any wireless node returns its associated controls to a safe neutral state.
- The complete system operates continuously for at least one hour without a crash, stuck input, or manual reset.
- Basic packet-loss, update-rate, and end-to-end latency measurements are recorded as a baseline.

**Milestone 1 deliverables:** Firmware source for all four ESP32s and the STM32, wiring diagrams, pin assignments, protocol documentation, test results, known issues, and a video or log of the integrated demonstration.

---

## Milestone 2 — Integrated Wearable Prototype

**Objective:** Convert the proven breadboard system into safe, self-powered wearable hardware without changing core behavior.

**Estimated duration:** 3 weeks (Weeks 7–9)

### Tasks

- Validate each charging/boost module independently before connecting an ESP32.
- Measure idle, typical, and peak current draw for each node.
- Confirm expected battery runtime and charging behavior.
- Add power switches, strain relief, insulation, and protected connectors.
- Transfer each node from breadboard wiring to compact perfboard or an initial PCB.
- Route short SPI wiring to the forearm IMUs and flexible wiring to finger switches.
- Mount the forearm nodes and IMUs securely with repeatable orientation.
- Mount the torso IMU firmly to the chest harness.
- Package the desk receiver and STM32 so USB and UART connections are protected.
- Repeat the complete Milestone 1 acceptance test while worn.

### Acceptance criteria

- All three wearable nodes run from battery for the agreed minimum session length; use **2 hours** as the initial target.
- No exposed conductor, sharp edge, hot component, or unsupported battery is present on the wearable.
- Normal arm and torso movement does not disconnect wiring or reset a node.
- Sensor mounts do not shift enough to invalidate calibration during a session.
- The worn system completes a one-hour functional test without a stuck input or node reset.

**Deliverables:** Wearable prototype, updated wiring/assembly diagrams, measured power budget, battery-runtime results, and safety checklist.

---

## Milestone 3 — Performance and Control Validation

**Objective:** Turn the functioning prototype into a controller that is responsive, predictable, and measurable.

**Estimated duration:** 3 weeks (Weeks 10–12)

### Tasks

- Instrument timestamps at sensor sampling, ESP-NOW receipt, STM32 parsing, and USB report generation.
- Measure median, 95th-percentile, and worst-observed latency and jitter.
- Verify the actual USB report interval rather than assuming a 1000 Hz result.
- Tune IMU sample rates and filters to balance noise against latency.
- Tune mouse sensitivity, dynamic acceleration, dead zones, clamping, and axis transforms.
- Tune torso thresholds and hysteresis for intentional W/A/S/D control.
- Characterize EMG baseline noise per user, then add calibration, thresholds, and debounce/refractory timing.
- Test coexistence with nearby Wi-Fi and Bluetooth traffic.
- Conduct repeated play sessions and log resets, packet loss, false inputs, fatigue, and usability issues.

### Acceptance criteria

- Measured latency and update-rate results are documented for the full input path.
- No stuck HID state occurs during forced node loss, receiver reset, or low-battery testing.
- Aiming settings remain controllable during both slow tracking and fast arm sweeps.
- Torso controls do not chatter during neutral posture or ordinary arm movement.
- EMG actions meet an agreed false-trigger target, or are formally deferred from the final feature set.
- The system completes at least three representative play sessions without a critical fault.

**Deliverables:** Performance report, tuned default configuration, calibration procedure, test logs, and prioritized issue list.

---

## Milestone 4 — Design Freeze and Final Prototype

**Objective:** Resolve critical prototype issues and create a reproducible final design.

**Estimated duration:** 3 weeks (Weeks 13–15)

### Tasks

- Resolve all safety-critical and gameplay-blocking issues from Milestone 3.
- Freeze pin assignments, packet formats, report formats, and component choices.
- Replace remaining fragile interconnects and improve enclosures/mounts.
- Add configurable calibration values with sane defaults and a reset path.
- Add firmware version reporting and a repeatable flashing procedure.
- Perform a clean build and flash of every MCU from documented instructions.
- Run regression tests for sensors, ESP-NOW, UART, USB HID, disconnect safety, and battery operation.
- Finalize the bill of materials and assembly guide.

### Acceptance criteria

- A cleanly assembled system passes all regression and safety tests.
- Firmware can be built and installed from a fresh development environment using the documentation.
- A new user can perform neutral calibration and use the primary controls without firmware changes.
- No unresolved issue remains that can create unsafe battery behavior or persistent unintended PC input.

**Deliverables:** Final prototype, tagged firmware release, frozen protocol and pinout documents, final BOM, assembly guide, calibration/user guide, and final validation report.

---

## Schedule gates and contingency

- Do not begin wearable battery integration until Milestone 1 passes on USB-powered breadboards.
- Do not tune gameplay feel while packet loss, axis mapping, or stuck-state failures remain unresolved.
- Reserve approximately **2 additional weeks** beyond the 15-week baseline for component faults, PCB rework, USB descriptor problems, or ESP-NOW reliability issues.
- If schedule pressure develops, defer EMG gameplay mapping and custom enclosures before reducing disconnect safety, power safety, or core motion-control testing.
- A task that fails its acceptance criterion remains open; moving to the next task for parallel investigation does not make the earlier task complete.

## Expected project range

- **Baseline:** 15 project weeks
- **With contingency:** 17 project weeks
- **Milestone 1 demonstration:** End of Week 6
- **First wearable demonstration:** End of Week 9
- **Performance-validated prototype:** End of Week 12
- **Final documented prototype:** End of Week 15–17
