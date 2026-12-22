# Proposal

## Why

The GOOUUU ESP32-S3 camera can take over 42 seconds to answer a small HTTP request with no video in transit. This blocks [FPV baseline task 4.1](../add-esp32-s3-fpv-camera-baseline/tasks.md) and leaves the rover without a representative streaming workload.

## What Changes

- Add an independently selectable diagnostic that measures network response alongside fresh frame capture and records failures across resets.
- Preserve prior bench evidence and each new comparison in a resumable experiment journal.
- Test the apparent benefit of restarting capture against a matched control. Investigate memory traffic, task placement, sensor activity and transmission costs as the measurements warrant.
- Return a reproducible VGA remedy to the baseline for verification or document the remaining blocker and next discriminating test.

## Capabilities

### New Capabilities

- `esp32-s3-camera-diagnostics` covers repeatable network and frame capture measurements, controlled comparisons and evidence for a remedy.

### Modified Capabilities

None.

## Impact

Work stays in `experiments/esp32-s3-fpv-camera-baseline/` using USB power, the OV3660, one WPA2 SoftAP client and the existing PlatformIO toolchain. Any SDK comparison uses an isolated build. The camera baseline retains viewer acceptance, profile qualification and handoff. The rover power change retains electrical testing. No motor firmware, wiring or stable curriculum requirements change.
