# Proposal

## Why

Phase 2 of the rover power work requires a representative streaming workload. A USB bench experiment will let the student establish which video settings deliver a timely, usable view on the 720p netbook before measuring the camera branch.

## What Changes

- Add an independent PlatformIO experiment for the GOOUUU ESP32-S3-CAM v1.5 and verify the expected N16R8 memory and OV3660 sensor at bring-up.
- Serve a single browser viewer over a password-protected, standalone SoftAP using HTTP MJPEG. Start at VGA and expose stream and image controls.
- Provide a student worksheet comparing four resolutions, measured frame rates, latency, stability and netbook load.
- Publish a reproducible profile and idle states for the power experiment, or record what prevented selection.

## Capabilities

### New Capabilities

- `esp32-s3-fpv-camera` covers standalone streaming, viewer operation, performance evidence and the workload supplied to Phase 2.

### Modified Capabilities

None.

## Impact

The new project lives in `experiments/esp32-s3-fpv-camera-baseline/` and uses PlatformIO, Arduino-ESP32 and Espressif camera support. The Bluetooth controller, motor lesson and OV7670 template remain independent. The active `add-rover-power-architecture` change owns regulator wiring, electrical measurements and simultaneous operation. Its Phase 1 sign-off remains in place.
