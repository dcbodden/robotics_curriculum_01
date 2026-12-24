# Design

## Context

Native 0.4.3 sometimes fails before video begins. The Arduino reference runs used a different SDK. The installed ESP-IDF 5.4.2 and esp32-camera 2.1.4 include the example sources.

## Goals / Non-Goals

Find the first observable failure with stock handlers. Keep tuning, power modifications, UI controls and FPV qualification out of the trials.

## Decisions

Build three native images from the same checked sources. Use ESP-IDF's SoftAP startup throughout with private WPA2 settings, one client, channel 11 and no credential logging or automatic NVS erase. Add the simple HTTP server's /hello handler for the second and third images. Add the component README's synchronous JPEG HTTP Stream handler at /stream in the third. Use the GOOUUU OV3660 pin mapping, VGA, 20 MHz XCLK, JPEG quality 12, one PSRAM buffer and WHEN_EMPTY. Initialize the camera before starting HTTP in this image. Keep the original viewer out of the link.

## Risks / Trade-offs

Each stage replaces flash. Preserve the complete verified 0.4.3 build for rollback, use the same partition layout and disconnect external power before TTL USB. Keep the netbook and placement fixed. The blocking handler occupies the HTTP server while streaming. Judge motion on the client and record USB errors separately. A short success cannot qualify the rover or establish a unique cause.

## Follow-up controls

Reuse stage 3 without opening /stream. Stage 4 substitutes a fixed VGA JPEG in PSRAM for camera acquisition and release, targeting 10 FPS. Retain the same HTTP chunk handler and AP. Record client and board observations separately.
