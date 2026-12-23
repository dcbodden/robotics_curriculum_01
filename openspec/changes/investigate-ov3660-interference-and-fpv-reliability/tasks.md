# Tasks

## 1. Establish a controlled bench

- [x] 1.1 Record the pinned OV3660 driver, standby and wake support, unassigned pins, available probes and netbook controls in the journal. Verify the viewer and link diagnostic build independently and document rollback.
- [x] 1.2 Add an isolated paired diagnostic with equal pause windows, verified sensor states and timed recovery. Test transition failures, stale frames, buffer returns and fresh JPEG recovery. Verify unavailable controls produce an inconclusive result.
- [ ] 1.3 Extend USB and netbook collection through recovery. Test phase boundaries, counter resets, timeouts, unavailable measurements and mismatched boot IDs. Document commands, fixed scene, probe setup and credential redaction.

## 2. Separate sensor, electrical and radio effects

- [ ] 2.1 Confirm both sensor states and recovery on USB. Run three AB, BA, AB cold-boot pairs where supported. Match terminal logs and record any unverified states or incomplete pairs separately.
- [ ] 2.2 Compare paused response, link data and sensor activity against each boot's off phase. Correlate available rail measurements with stalls and record instrumentation limits. Publish a paired evidence table.
- [ ] 2.3 Test indicated supply and cable-routing changes independently. Reverse each change and record whether the effect repeats under active capture, or document missing equipment or evidence.
- [ ] 2.4 If stalls remain, compare netbook power saving on and off, verify readback after reconnect and restore the original value. Record matched results or why the comparison was unavailable or unnecessary.
- [ ] 2.5 Select the best active configuration and its control. Compare repeated measurements, including channel 11, and record unresolved causes and any remaining diagnostic misses before live testing.

## 3. Verify a useful netbook view

- [ ] 3.1 Instrument capture, completed JPEG sends and write durations. Document the independent display and delay measurement procedure. Test duplicate updates, failed writes, 599 versus 600 updates, one-second freezes and missing evidence.
- [ ] 3.2 Attempt a 60-second moving VGA stream on the 720p netbook. Verify decoded size and record displayed FPS, freezes, repeated delay samples and visibility of marked obstacles, or the exact startup failure.
- [ ] 3.3 If VGA remains unusable or below 10 displayed FPS, provide selectable native 320×240 before streaming. Verify decoded dimensions and aspect ratio and repeat the matched live trial. Otherwise cite the passing VGA evidence.
- [ ] 3.4 Verify the preferred usable profile across three cold boots. Record each minute separately and retain failed runs. If neither profile qualifies, document the blocker and next test.

## 4. Return results to the baseline

- [ ] 4.1 Publish the reproducible result or unresolved blocker with control evidence, limitations and baseline checks outstanding. Verify the default viewer startup and restored client settings. Keep fallback evidence distinct from VGA acceptance and power qualification.
