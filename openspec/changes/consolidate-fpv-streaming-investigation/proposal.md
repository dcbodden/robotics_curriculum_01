# Proposal

## Why

The Aideepen OV2640 delivers usable QVGA video by pausing XCLK during sends. The GOOUUU OV3660 still shows severe Wi-Fi degradation with the camera active, so one investigation should own the remaining comparisons and preserve the evidence from both boards.

## What Changes

- Maintain one [performance guide](../../../experiments/esp_ov_stream_perf.md) for board profiles, firmware controls, electrical mitigations, transport comparisons and reproducible bench procedures.
- Build a shared native ESP-IDF test project with separate Aideepen and GOOUUU images. Provide command-line settings for XCLK, GPIO drive, Wi-Fi transmit power and capture settings. Keep working images available for rollback.
- Compare HTTP MJPEG with RTP/JPEG over UDP using the same sensor output and capture settings. Use a common desktop client and keep HTTP as the browser control. Carry forward the camera-off and fixed-JPEG tests for the GOOUUU.
- Publish a closeout index with the disposition of each pending task, links to logs and images, and the remaining qualification work. Archive superseded investigations with unfinished tasks visible and sync stable requirements only for explicitly accepted behavior.

## Capabilities

### New Capabilities

- `esp-ov-fpv-bench` provides reproducible dual-board firmware profiles and comparable camera, link and display measurements.

### Modified Capabilities

None.

## Impact

The new experiment will reuse the native viewers and camera configuration from both board projects. Closeout covers the viewer, native baseline and OV3660 diagnostic changes, including the overlapping interference investigation. The original S3 baseline and rover power qualification need an explicit disposition if Aideepen becomes the deployment target.
