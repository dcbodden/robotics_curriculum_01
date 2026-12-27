# ESP32 rover differential drive

## Purpose

Provide independently commanded left and right motors from the PS4-compatible controller's two vertical sticks while retaining the proven Bluetooth safety behavior.

## ADDED Requirements

### Requirement: Independent motor mapping

The rover firmware SHALL map left-stick Y to one H-bridge motor and right-stick Y to the other using documented dead zones, bounds, and direction calibration. Neither horizontal stick axis SHALL change motor speed.

#### Scenario: Command one side
- **WHEN** only one vertical stick leaves neutral while armed
- **THEN** only its assigned motor receives a nonzero proportional command and the other bridge coasts

#### Scenario: Command both sides
- **WHEN** both vertical sticks leave neutral while armed
- **THEN** each motor follows its own signed command, including opposite directions and unequal magnitudes

#### Scenario: Release or exceed an axis boundary
- **WHEN** a stick returns to neutral or reports an extreme value
- **THEN** its motor coasts at neutral and its command stays within configured bounds at the extreme

### Requirement: Two-channel safe output

The firmware SHALL configure four distinct bridge input GPIOs and nSLEEP so both channels start low and each direction reversal passes through a coast interval. A safety transition SHALL coast both channels.

#### Scenario: Reverse one motor
- **WHEN** one active motor command changes sign
- **THEN** that channel reaches zero for at least one control update before opposite PWM starts, while the other channel follows its own valid command

#### Scenario: Lose controller authority
- **WHEN** the controller disconnects, an invalid report arrives, disarm is requested, or a fresh report is absent for at most 500 ms
- **THEN** both motors coast and neither resumes until both sticks have reported neutral and the controller is explicitly armed again

### Requirement: Reproducible rover target and bench evidence

The repository SHALL provide a distinct build target, wiring instructions, telemetry for both channels, automated command tests, and a staged unloaded two-motor bench procedure.

#### Scenario: Verify the rover target
- **WHEN** an operator builds and tests the rover target
- **THEN** its firmware identity, pin assignments, independent command behavior, safety transitions, and both bridge outputs can be checked without modifying the existing lesson
