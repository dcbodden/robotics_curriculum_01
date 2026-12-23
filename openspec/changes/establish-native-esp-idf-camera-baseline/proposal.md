# Proposal

## Why

All 14 complete VGA trials missed the initialized-idle HTTP latency target before video transmission. The [Arduino control](../../../experiments/esp32-s3-fpv-camera-baseline/EXPERIMENT_JOURNAL.md#return-to-the-fpv-baseline) already uses Espressif camera and HTTP APIs, but we have no independent native ESP-IDF result to guide the next investigation.

## What Changes

- Add a separately buildable native ESP-IDF experiment for the same ESP32-S3 and OV3660. Preserve the Arduino diagnostic and viewer as controls and rollback images.
- Compare network response with the camera off, initialized, actively capturing and paused. Compare live VGA MJPEG on the same netbook in separate viewer runs.
- Record actual build differences, repeatability, failures and displayed motion before changing task affinity, DMA, cache settings or resolution.
- Decide whether to take native VGA into FPV qualification, revisit sensor activity and interference, or resolve an inconclusive comparison first.

## Capabilities

### New Capabilities

- `native-esp-idf-camera-baseline` covers reproducible native builds, matched USB bench measurements and the decision about which camera implementation to pursue.

### Modified Capabilities

None.

## Impact

Add `experiments/esp32-s3-fpv-camera-idf/` with pinned ESP-IDF tooling, Espressif camera component, local setup, tests and comparison records. Reuse existing collection protocols. Keep the [interference investigation](../investigate-ov3660-interference-and-fpv-reliability/tasks.md) at its task 1.2 checkpoint while establishing this baseline. No changes to lessons, Arduino sources, rover wiring, motor firmware or power authorization.
