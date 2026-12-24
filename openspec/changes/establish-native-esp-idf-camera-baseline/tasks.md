# Tasks

## 1. Establish independent builds

- [x] 1.1 Inventory the installed tools and Arduino controls. Verify independent builds of camera-link v2 and viewer 0.4.1-r7. Record image identities, settings, partitions, rollback commands and the selected compatible native SDK, toolchain and camera versions with their sources.
- [x] 1.2 Create the standalone ESP-IDF project and setup guide under `experiments/esp32-s3-fpv-camera-idf/`. Reproduce a clean ESP32-S3 build from pinned inputs. Check the dependency graph and link map for Arduino linkage and publish the effective configuration comparison.
- [x] 1.3 Add local credential loading, ignored generated files and a safe example. Test missing and malformed inputs, radio suppression and redaction with synthetic credentials. Verify Git excludes private files.

## 2. Verify camera and network bring-up

- [x] 2.1 Implement boot identification, N16R8 checks, OV3660 detection and a standalone VGA JPEG decode check. Test wrong hardware, failed acquisition, invalid JPEG and buffer return paths. Document the bench procedure.
- [x] 2.2 Implement one-station WPA2 AP-only operation with an offline status page. Test configuration errors and verify channel, station limit and authentication readback for both workloads.
- [x] 2.3 On TTL USB only, confirm the intended board and record cold-boot memory, sensor and decoded VGA evidence. Verify offline netbook access and second-station rejection. Exercise the documented Arduino viewer rollback and record the installed image.
  - [Bench outcome](../../../experiments/esp32-s3-fpv-camera-idf/BASELINE.md#arduino-rollback) — Native checks passed. Arduino 0.4.1-r7 was restored. Netbook viewer access failed and remains pending.

## 3. Compare network and capture before tuning

- [x] 3.1 Implement the channel 1 diagnostic using the existing link protocol. Test single start, board-timed windows, stalled clients, stale timestamps, buffer returns, drain and pause. Verify unsupported receiver control is reported as unavailable.
- [x] 3.2 Verify USB and netbook collection against both builds. Document commands and fixed conditions. Test boot matching, boundary uncertainty, timeouts, missing counters, resets and frame-gap calculations with fixtures.
- [ ] 3.3 Run three matched diagnostic pairs in AN, NA, AN order with the same board and netbook. Publish per-boot phase results, failed attempts, differences from camera-off performance and diagnostic threshold misses.

## 4. Compare live VGA and decide

- [x] 4.1 Implement the channel 11 offline viewer and single MJPEG stream. Test framing, complete-write accounting, bounded failure handling, stream ownership and frame release. Document the moving-timer procedure and check displayed-rate and delay calculations with known samples.
- [x] 4.2 Verify fullscreen, concurrent request rejection, stop, abrupt disconnect and restart on the netbook. Record any blocked checks and confirm the original stream continues during a competing request.
  - [Netbook results](../../../experiments/esp32-s3-fpv-camera-idf/BASELINE.md#task-42-netbook-controls-2026-12-23) — On the Wi-Fi-first test, fullscreen, competing request rejection and deliberate restart passed. Rejoining after Wi-Fi loss did not restore page access. Tab-close recovery was blocked.
- [ ] 4.3 Attempt three live AN, NA, AN pairs independently of diagnostic scores. Publish 60-second displayed counts, longest freezes, delay samples, visibility, available capture and send rates, failed starts and instrumentation limits for each boot.
- [ ] 4.4 Compare both stacks against the documented decision criteria. State the remaining uncertainties and next investigation or qualification step. Restore the Arduino viewer and verify its banner, channel and page, recording any recovery failure and the last confirmed image.
