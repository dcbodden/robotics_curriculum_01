## Why

The phase-1 power bench drives both HW-627 bridges with one mirrored command. The rover needs independent left and right motor commands to turn under PS4-compatible controller control. This behavior was explicitly deferred by the power-architecture change.

## What Changes

- Add a separately buildable rover controller firmware target based on the proven ESP32 Bluetooth motor-control lesson.
- Map left-stick Y to one motor and right-stick Y to the other, with proportional forward, coast, and reverse commands.
- Preserve neutral-before-arm, explicit disarm, fresh-report watchdog, independent reversal protection, and bridge sleep behavior for both channels.
- Document the GPIO wiring, motor orientation, telemetry, host tests, and staged unloaded bench verification.

## Capabilities

### New Capabilities

- `esp32-rover-differential-drive` supplies independently commanded two-motor rover control.

### Modified Capabilities

None. The standalone Lesson 02 and phase-1 power test retain their current scope.

## Impact

Add a separate firmware project and bench guide under `experiments/`. Reuse the existing controller dependency and driver logic where practical. Do not change the camera firmware or treat this change as authorization for chassis motion before an appropriate mechanical and electrical check.
