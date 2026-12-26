# Task 1.1 wiring check

The existing [power architecture guide](../../../syllabus-and-teacher-materials/Explorations/PowerArchitecture.md) establishes the phase-1 electrical connections below. They are a documented baseline for inspection, not confirmation of the current physical wiring.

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
- [x] The teacher confirms GPIO32 and GPIO33 are available on the board and connected to IN3 and IN4 respectively.
- [x] Identify which physical side Motor A occupies and which side Motor B occupies. Motor A is left and Motor B is right, as reported by the teacher. Keep the OUT1/OUT2 and OUT3/OUT4 identities attached to the specimens.
- [ ] Record the lead colors at OUT1, OUT2, OUT3 and OUT4 and which shaft direction resulted from the earlier forward command, if known. Mark unknown if unobserved.
- [x] The teacher reports the GPIO26-to-IN3 and GPIO27-to-IN4 fan-out removed with power off. Continuity isolation was not reported.
- [x] The teacher reports GPIO32 wired to IN3 and GPIO33 wired to IN4.
- [ ] Check common logic ground and the existing nSLEEP connection. Leave the motor rail off for the first firmware output check.

| Field | Observed value |
| --- | --- |
| Physical side of Motor A | Left, teacher reported |
| Physical side of Motor B | Right, teacher reported |
| Motor A forward-command shaft direction | Pending observation |
| Motor B forward-command shaft direction | Pending observation |
| GPIO to IN3 | GPIO32, teacher reports physically connected |
| GPIO to IN4 | GPIO33, teacher reports physically connected |
| Mirrored fan-out removed and isolated | Fan-out removed with power off, teacher reported. Continuity check unreported. |
| Power-off verification | Teacher reports power off and motors without wheels. Terminal voltage measurement unreported. |

Task 1.1 remains open for direction calibration, lead-color recording, and any desired continuity or terminal-voltage checks. The existing motor current measurements establish that both bridges operated during phase 1. They do not establish forward rotation. The currently installed Lesson 02 firmware configures only GPIO26 and GPIO27 as motor inputs before waking nSLEEP. Keep the motor rail off until firmware for all four inputs has been installed and its initial zero-output state verified.
