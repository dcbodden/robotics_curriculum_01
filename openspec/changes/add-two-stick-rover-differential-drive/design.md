# Design

## Context

Lesson 02 reads `axisY` and `axisRY` from Bluepad32, but currently maps only left-stick Y to one motor and left-stick X to a servo. The rover power bench fans GPIO26/27 to both HW-627 input pairs. Independent commands require a separate GPIO pair for IN3/IN4. The current regulator, driver, and two motor specimens passed the documented unloaded power checks.

## Goals / Non-Goals

Provide familiar tank-style control with one vertical stick per motor and independent safety behavior. Preserve the lesson and its servo exercise. This change does not add camera control, autonomous steering, speed feedback, or loaded driving validation.

## Decisions

### Separate firmware target

Create a standalone `experiments/esp32-rover-differential-drive/` PlatformIO target using the pinned Bluetooth dependency and validated lesson components as the starting point. Keep lesson source and tests intact. Name the new firmware distinctly in telemetry and build instructions so the operator can identify what is flashed.

### Two vertical axes

Map left Y to the motor connected to OUT1/OUT2 and right Y to the motor connected to OUT3/OUT4. Each uses the existing axis range, dead zone, sign convention, slew limit, PWM frequency, and command magnitude. Treat motor A/B as electrical identities until lead orientation is confirmed. Document per-side inversion flags after the physical left/right placement is known. Centering either stick coasts its motor. Horizontal axes do not steer. The rover target does not drive a servo.

### Driver wiring and safety

Keep GPIO26/27 for IN1/IN2 and GPIO13 for EEP/nSLEEP. Select two available output-capable GPIOs for IN3/IN4 after checking the exact DevKit pinout, boot strapping, and existing wiring. Make assignments unique at compile time and document them in the new wiring table. Remove signal fan-out before connecting independent outputs. Initialize all four inputs low before waking the bridge. A direction sign change inserts a coast interval independently for each motor. Disarm, invalid reports, disconnection, stale reports, or output errors coast both motors and require neutral on both sticks before a new arm action. Preserve the 300 ms watchdog and explicit OPTIONS/CIRCLE actions.

### Verification

Host tests cover independent axes, simultaneous same/opposite commands, neutral and limits, arm gating on both sticks, independent reversal, slew, disarm, disconnect, watchdog, and output failure. Telemetry reports both requested and applied commands and the safety state. Bench procedure starts with motor power disconnected, then tests each secured bare motor alone, then both at bounded duty using the previously verified 4 V rail. Check lead orientation and rail behavior before considering chassis integration.

## Risks / Trade-offs

The physical left/right mapping and direction flags need a power-off wiring check on the assembled rover. A bench-passing command does not establish loaded-wheel current, thermal margin, traction, or safe mobile operation. A separate target avoids altering the current Lesson 02 behavior.
