# Tasks

## 1. Hardware and development environment

- [x] 1.1 Compare the physical GOOUUU v1.5 markings, module, sensor ribbon, USB ports and candidate GPIO map with available references. Record sources and remaining uncertainties in the experiment README.
- [x] 1.2 Create `experiments/esp32-s3-fpv-camera-baseline/` with a versioned PlatformIO environment and USB-only instructions. Verify a clean independent build using the documented command.

## 2. Camera bring-up

- [x] 2.1 Implement serial identification, memory checks, sensor probing and initial JPEG capture. Exercise simulated failure paths and verify stage-specific errors suppress readiness.
- [ ] 2.2 With rover power disconnected, upload and cold boot over USB. Record firmware ID, flash, PSRAM, sensor ID and VGA JPEG dimensions. Resolve discrepancies with N16R8 and OV3660 before benchmarking.

## 3. Standalone network

- [ ] 3.1 Add local credential setup, an ignored secrets file and a tracked example. Verify missing or invalid credentials fail closed and the actual password stays out of Git and logs.
- [ ] 3.2 Implement WPA2 SoftAP-only operation and a fixed viewer URL. Follow the documented netbook join procedure offline and confirm that a second station cannot join.

## 4. Video and browser controls

- [ ] 4.1 Serve one HTTP MJPEG stream and a local fullscreen viewer. Check a moving target at VGA on the netbook and verify a second stream request leaves the first running.
- [ ] 4.2 Add start, stop, resolution and quality controls. Verify all four decoded sizes, aspect ratio, quality changes and invalid-setting feedback without reflashing.
- [ ] 4.3 Report active settings, transmitted FPS, JPEG sizes and payload rate. Test calculations with known frame counts, byte totals and idle intervals.
- [ ] 4.4 Document idle capture behavior. Check that Stop and abrupt disconnection release the stream, video transmission ceases and a fresh request succeeds without reset.

## 5. Netbook characterization

- [ ] 5.1 Create BENCHMARKS.md with a student worksheet, controlled conditions and stopwatch procedure. Check that a sample calculation distinguishes transmitted FPS, displayed FPS and latency.
- [ ] 5.2 Attempt 60-second trials at 320×240, 640×480, 800×600 and 1280×720 on the 720p netbook. Record fixed quality, scene, hardware, browser, radio conditions, performance, CPU use, stalls, cropping and obstacle visibility. Explain failed trials and missing readings.
- [ ] 5.3 Compare repeated latency samples and displayed rates with the exploratory targets. Document the candidate selection or unresolved limitations and record any retests separately.

## 6. Profile qualification and handoff

- [ ] 6.1 Run the candidate for ten continuous minutes and separately test viewer reconnection. Record stream continuity, resets and recovery. Leave selection pending if no profile qualifies.
- [ ] 6.2 Publish the qualified workload and replay it from cold boot without serial commands. Verify the recipe identifies build, settings, viewer, scene, durations, both idle states, association, streaming and reconnect for power tasks 6.2 and 6.3. Leave electrical results to the power change.
