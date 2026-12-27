# Differential drive unloaded bench record

This record separates teacher-reported wiring from measurements still needed. The motor rail was reported off and motors have no wheels during the GPIO32/33 wiring change.

| Check | Observation |
| --- | --- |
| Motor A physical location | Left, teacher reported |
| Motor B physical location | Right, teacher reported |
| GPIO32→IN3 and GPIO33→IN4 | Initial teacher report said these were connected as planned. Later power-off inspection found GPIO32 actually on IN4 and GPIO33 on IN3. Teacher reports correcting to GPIO32→IN3 and GPIO33→IN4 with power off and no cross-link; instrumented continuity readings not supplied. |
| GPIO26/27 fan-out to IN3/IN4 | Teacher reconfirmed no shared fan-out with driver power cut; continuity isolation unmeasured |
| Motor A lead colors and forward rotation | Teacher confirms left-stick-up produces physical rover-forward rotation; proportional control in both directions. Lead colors and absolute shaft rotation unknown. |
| Motor B lead colors and forward rotation | Teacher confirms right-stick-up produces physical rover-forward rotation; proportional control in both directions. Lead colors and absolute shaft rotation unknown. |
| Common ground and GPIO13→EEP continuity | Teacher later found the ESP32-to-driver logic ground unplugged and reports reconnecting it, resolving the stall. GPIO13→EEP continuity pending. |
| 4 V rail at idle and while both motors run | With the pack supplying HW-411 B and driver VCC disconnected, teacher reports 12 V at B input and 4 V at B output. After reconnecting the driver rail, teacher reports 4 V at driver VCC/GND at idle and with both sticks engaged. DMM may miss brief transients. Earlier 0.9 V and 3 V readings were taken without pack power. |
| Left-only motion and coast | Teacher confirms Motor A works alone with correct physical orientation and proportional motion in both directions; coast on release not explicitly reported. |
| Right-only motion and coast | Teacher confirms Motor B works alone with correct physical orientation and proportional motion in both directions; coast on release not explicitly reported. |
| Both-motor equal, unequal and opposite motion | After reconnecting the missing logic ground, teacher confirms both motors work together with proper orientation and proportional drive in both directions. Specific unequal-magnitude and simultaneous-opposite-direction observations were not reported. |
| Independent reversal and safety stops | Pending |
| GPIO zero state before motor rail connection | Pending |

## USB-only firmware check

On 2026-12-26, the development host identified the connected CP2102 at `/dev/ttyUSB0` as an ESP32-D0WD-V3 (revision v3.1). The `esp32-rover-differential-drive` image uploaded and verified successfully while the teacher reported the 4 V motor rail disconnected. Nine complete `CONTROL` records parsed from the running board; the latest reported `state: disconnected`, `actuator_ready: true`, both requested and applied commands at zero, and both bridge directions at `coast`. A subsequent serial check found ten more valid records with the same zero-output state. These are firmware reports; the actual GPIO levels have not yet been measured at the driver.

Phase-1 regulator and motor checks were healthy, but they used the earlier mirrored input wiring and firmware. They do not establish physical forward rotation or two-stick behavior. Loaded-drive current, heat, traction, and travel safety remain outside this unloaded check.

## Connection-window observation

After the 4 V driver-idle check, the teacher reported that the PS4-compatible controller would not pair. The rover firmware closes new Bluetooth connections 75 seconds after boot if no controller has connected, and the preceding power checks exceeded that window. This is a plausible cause, not yet confirmed by a captured `connection_timeout` record. Reopen the window only with motor power cut, then use HOME for a stored-bond reconnection or SHARE + HOME for a fresh pair as documented in Lesson 02.

## Simultaneous-drive diagnostic capture

The teacher subsequently connected the controller and confirmed each stick operates its assigned motor alone. An 80-second serial capture in `/tmp/rover_both_sticks.jsonl` contained 399 valid `CONTROL` status records, all in `armed` state. During multiple both-stick attempts, both requested and applied commands reached approximately 253/255 forward or 245–255/255 reverse. `actuator_ready` remained true. This supports that the firmware requested both bridge outputs; it does not establish voltage or current at the motor terminals. The teacher measured 4 V at driver VCC/GND while both sticks were engaged. These observations preceded discovery of the disconnected logic ground.

The teacher notes that both motors previously ran together with mirrored bridge inputs and continue to work individually. Combined with the 4 V driver reading, this makes a simple regulator capacity limit less likely. The local Arduino LEDC implementation assigns separate channels 0–3 to the four GPIOs and writes duty by pin; timer sharing at the same 20 kHz/8-bit configuration is expected. Firmware telemetry cannot prove the physical input levels, so check the IN pins and any unintended cross-connections before changing PWM architecture.

## Wiring discrepancy found

During the subsequent power-off inspection, the teacher found GPIO32 connected to IN4 and GPIO33 connected to IN3, opposite the firmware's GPIO32→IN3 and GPIO33→IN4 mapping. This reverses the commanded polarity of Motor B. It did not, by itself, resolve the reported both-motor struggle. The teacher reports correcting the two leads with pack and USB power off.

After the correction, the host still saw the rover CP2102 on `/dev/ttyUSB0`. A two-second serial read yielded nine valid `CONTROL` records; the latest reported `state:failsafe`, `actuator_ready:true`, and both requested and applied motor commands zero. Whether the pack cutoff was open during that read was not reconfirmed. In a later test before the ground repair, the teacher reported that either motor moved alone, but both stalled when the second stick was displaced; motion resumed when it returned to center.

In an attempted logic-input voltage check, the teacher reported about −0.6 V at idle and 1.3 V with both sticks engaged. The probed pin, reference ground, polarity, and separate IN1/IN3 readings were not specified, so this cannot yet establish a GPIO or driver-input fault. Both values differ from the expected approximately 0 V idle and near 3.3 V at nearly full positive duty if measured from an IN pin to the common driver ground.

## Cause found

The teacher later found the ground lead between the ESP32 and HW-627 unplugged and reports that reconnecting it solved the combined-motor stall. The missing common logic reference is consistent with the unstable input behavior while both PWM channels were active. This supersedes the earlier assumption that the ground was connected. The previously reported input voltages were taken in an unknown probe configuration and are not usable as calibrated input measurements.

## Post-fix unloaded acceptance and limits

The teacher confirms Motor A works independently from the left stick and Motor B independently from the right stick. Both motors also work together, with correct physical forward orientation, proportional response, and operation in both directions. This is teacher-observed unloaded bench evidence, not a measured speed or torque curve. The firmware and host tests separately cover neutral coast, independent reversal interlocks, disarm, watchdog, invalid report, disconnect, and output-failure behavior. A post-fix physical observation of each safety stop, specific unequal and simultaneous-opposite commands, and repeat rail/current measurements was not reported; no pass is claimed for those checks.

Wheels remain off for this acceptance. Loaded wheel current, stall current, regulator and driver temperature under sustained load, traction, chassis stability, and travel safety have not been established. The unloaded acceptance does not authorize or describe mobile operation. Tasks 1.1 and 3.3 are complete on the evidence and limits stated here.
