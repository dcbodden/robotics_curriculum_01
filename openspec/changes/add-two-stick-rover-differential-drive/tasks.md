# Tasks

## 1. Establish rover target

- [ ] 1.1 Confirm the exact ESP32 and HW-627 pin wiring, motor A/B physical placement, and output-capable GPIOs for IN3/IN4. Record the direction calibration and remove mirrored input wiring with power off.
- [ ] 1.2 Add a separately buildable rover firmware target with the existing pinned Bluetooth dependency and a distinct firmware identity. Preserve Lesson 02.

## 2. Implement differential control

- [ ] 2.1 Map left and right vertical axes independently with dead zones, signed limits, and per-side direction calibration.
- [ ] 2.2 Add two independent bridge outputs, slew and reversal interlocks. Initialize four inputs low before waking nSLEEP.
- [ ] 2.3 Apply arm, disarm, watchdog, disconnect, invalid-report, and output-failure safeguards to both channels. Include both sticks in neutral-before-arm checks.
- [ ] 2.4 Extend telemetry with both requested and applied motor commands, interlocks, and firmware identity.

## 3. Verify and document

- [ ] 3.1 Run host tests for one-sided, simultaneous, opposite, reversal, neutral, and all safety cases. Build the new target and re-run the existing Lesson 02 checks.
- [ ] 3.2 Document the final GPIO table, motor orientation, upload/rollback, and staged unloaded test at the verified 4 V motor rail.
- [ ] 3.3 Record separate motor A, motor B, and both-motor bench observations before describing any mobile use. Validate OpenSpec and document remaining loaded-drive limits.
