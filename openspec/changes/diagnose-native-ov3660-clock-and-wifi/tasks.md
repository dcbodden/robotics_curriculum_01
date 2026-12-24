# Tasks

## 1. Preserve native controls

- [x] 1.1 Verify reference hashes, runtime settings, saved viewer and rollback procedure. Review 2.1.4 teardown and the 2.2.0 fix against the S3 pin map and available instrumentation. [Control audit](../../../experiments/esp32-s3-fpv-camera-idf/reference/CLOCK_DIAGNOSTICS.md)
- [x] 1.2 Add an isolated USB-selected diagnostic using the pinned SoftAP and /hello examples. Check native linkage, original targets and missing or invalid credentials.

## 2. Implement and test the diagnostic

- [ ] 2.1 Implement the timed A, B, C, D, B sequence with public teardown and a scoped GPIO15 clock stop. Record clock evidence, driver outcomes, buffer returns, fresh JPEG recovery and cleanup.
- [ ] 2.2 Add bounded per-core timing summaries and timestamped USB and netbook collection. Document phase alignment, probe limitations, fixed conditions and privacy.
- [ ] 2.3 Test combined shutdown, unverified clocks, stale frames, transition failures, network outages, missing probes, missed deadlines, mismatched boots and phase boundaries. Check instrumentation overhead against stock HTTP.

## 3. Separate shutdown and transfer effects

- [ ] 3.1 Run three USB-only cold boots with 2.1.4 and direct DMA off. Compare each phase and repeat initialization, retaining unsuccessful trials.
- [ ] 3.2 Verify an independent 2.2.0 build with direct DMA off. Repeat three boots with stock shutdown and record combined states or blockers. Compare driver versions before changing DMA.
- [ ] 3.3 Add the capture-and-return window and isolated 2.2.0 direct DMA profile. Verify effective settings, buffer location, frame validity and error handling in both modes.
- [ ] 3.4 Run three matched off/on pairs with alternating order. Compare valid frames, capture errors, scheduling, ping and HTTP. Record any unavailable comparisons.

## 4. Report and restore

- [ ] 4.1 Publish per-boot evidence and limitations. Recommend the next active-stream or electrical check in the OV3660 investigation. Keep live FPS and power acceptance open.
- [ ] 4.2 Restore and verify the saved Wi-Fi-first viewer and original client settings. Record installed firmware identity and any recovery issues.
