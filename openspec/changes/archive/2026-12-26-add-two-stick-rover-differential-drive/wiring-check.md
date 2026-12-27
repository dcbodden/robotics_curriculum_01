# Task 1.1 wiring check

The existing [power architecture guide](../../../../syllabus-and-teacher-materials/Explorations/PowerArchitecture.md) establishes the phase-1 electrical connections below. They are a documented baseline for inspection, not confirmation of the current physical wiring.

| Connection | Documented phase-1 state | Differential-drive target |
| --- | --- | --- |
| GPIO26 | IN1 and IN3 | IN1 only |
| GPIO27 | IN2 and IN4 | IN2 only |
| GPIO13 | EEP/nSLEEP | Retain |
| OUT1/OUT2 | Motor A | Retain Motor A identity |
| OUT3/OUT4 | Motor B | Retain Motor B identity |
| ULT/nFAULT | Unconnected | Leave unconnected in this change |

The planned controller is the 30-pin DOIT ESP32-WROOM DevKit V1 used by Lesson 02. The [Espressif module datasheet](https://documentation.espressif.com/esp32-wroom-32_datasheet_en.pdf) lists GPIO32 and GPIO33 as input/output pins, and they appear on a [30-pin board pinout](https://pcbkit.io/parts/doit_esp32_devkit_v1). The teacher confirmed the recommended mapping of GPIO26 → IN1, GPIO27 → IN2, GPIO32 → IN3, and GPIO33 → IN4. GPIO13 continues to EEP/nSLEEP. Physical connection and isolation checks are recorded separately below. Avoid the module's flash pins and input-only pins.

## Power-off inspection record

- [x] The teacher reports the rover is powered off for this wiring change. A meter check at the board terminals was not reported.
- [x] GPIO32 and GPIO33 are available on the board. Later inspection found their IN3/IN4 connections reversed; the teacher reports correcting them with power off.
- [x] Identify which physical side Motor A occupies and which side Motor B occupies. Motor A is left and Motor B is right, as reported by the teacher. Keep the OUT1/OUT2 and OUT3/OUT4 identities attached to the specimens.
- [x] The teacher confirms each stick-up command turns its assigned motor in the rover-forward direction. Lead colors and clockwise/counterclockwise shaft direction from a specified viewing end were not reported and are recorded as unknown.
- [x] The teacher reports the GPIO26-to-IN3 and GPIO27-to-IN4 fan-out removed with power off. Continuity isolation was not reported.
- [x] The teacher reports correcting GPIO32 to IN3 and GPIO33 to IN4 with power off and no cross-link. Instrumented continuity readings were not supplied.
- [x] The teacher found the ESP32-to-driver logic ground unplugged during the combined-motor test and reports reconnecting it. Both motors now operate individually and together. GPIO13→EEP/nSLEEP was established in the prior phase-1 bench; post-fix instrumented continuity was not reported.

| Field | Observed value |
| --- | --- |
| Physical side of Motor A | Left, teacher reported |
| Physical side of Motor B | Right, teacher reported |
| Motor A forward-command shaft direction | Physical rover-forward orientation on left stick-up, teacher confirmed; absolute rotation/lead colors unknown |
| Motor B forward-command shaft direction | Physical rover-forward orientation on right stick-up, teacher confirmed; absolute rotation/lead colors unknown |
| Firmware direction calibration | `kMotorADirectionInverted=false`, `kMotorBDirectionInverted=false`; both physically forward on stick-up, teacher confirmed |
| GPIO to IN3 | GPIO32 after power-off correction, teacher reported |
| GPIO to IN4 | GPIO33 after power-off correction, teacher reported |
| Mirrored fan-out removed and isolated | Fan-out removed with power off, teacher reported. Continuity check unreported. |
| Power-off verification | Teacher reports power off and motors without wheels for rewiring. Driver VCC was later measured at 4 V at idle and with both sticks engaged. |

Task 1.1 is complete on the teacher's post-fix physical confirmation. The new rover firmware was uploaded and verified on the ESP32-D0WD-V3 at `/dev/ttyUSB0` with the 4 V motor rail disconnected. Serial telemetry reported `actuator_ready:true`, both commanded and applied outputs zero, and both bridges coasting. Initial combined motion stalled with the logic ground unplugged. After reconnecting it, the teacher confirmed Motor A and Motor B independently and together, in both directions, with correct physical orientation and proportional drive. Lead colors and post-fix instrumented continuity were not reported; these are recorded as unknown rather than inferred. Remaining bench safety observations belong to task 3.3.
