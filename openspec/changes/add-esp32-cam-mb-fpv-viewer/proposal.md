# Proposal

## Why

The GOOUUU ESP32-S3/OV3660 viewer loses Wi-Fi reliability when its camera is active. Capacitors and ad hoc shielding did not resolve it. A different ESP32-CAM MB with an OV2640 and external antenna gives us an independent hardware baseline while retaining the same netbook workflow.

## What Changes

- Add a separate native ESP-IDF experiment for the ESP32-CAM MB and OV2640, using the AI-Thinker camera pin map only after the connected board is identified.
- Serve an offline SoftAP page with explicit Start video, Stop video, restart and fullscreen controls, and a single direct JPEG MJPEG stream.
- Keep the GOOUUU firmware and its measurements as a separate comparison control. Record the new board identity, firmware identity, boot result and live viewer outcome.

## Capabilities

### New Capabilities

- `esp32-cam-mb-fpv-viewer`: reproducible native build and bench validation for the alternate camera module.

## Impact

Add `experiments/esp32-cam-mb-fpv-idf/` and this change. No rover wiring, motor firmware, or power budget authorization changes.
