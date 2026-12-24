# Design

## Context

The [existing experiment](../../../experiments/esp32-s3-fpv-camera-baseline/EXPERIMENT_JOURNAL.md) uses Arduino-ESP32 2.0.17 over ESP-IDF 4.4.7. In R13, core 0 was about 95.5% idle during active capture on the repeat boot. Tick samples leave interrupt timing, driver behavior and electrical effects unresolved. See the [proposal](proposal.md) for the decision we need.

## Goals / Non-Goals

Establish whether a reproducible native build can sustain useful VGA motion and identify the first phase in which response deteriorates. Preserve the costs and limits of each measurement. Defer scheduler tuning, standby writes, rail experiments, resolution changes, classroom migration and rover power tests.

## Decisions

### Build an independent reference

Use an ESP-IDF CMake project with `idf.py`, `app_main`, Espressif's camera component, native Wi-Fi and HTTP server. Keeping Arduino as a component would retain the dependency under investigation. Pin a compatible supported SDK, toolchain and camera release during task 1.1. Commit reproducible configuration defaults, dependency lock and build instructions. Verify the dependency graph and linked image. Keep private credentials and generated outputs ignored.

Compare the resolved configuration against the Arduino build, including camera revision or archive digest, CPU and tick rates, task placement, Wi-Fi settings, memory layout, PSRAM speed, cache lines and DMA. Match the workload first. Record version and configuration differences before collecting data. Avoid forcing obsolete dependencies solely for version parity. A difference between stacks supports a practical choice. Attributing it to one component requires a later controlled comparison.

### Match two distinct workloads

Use the same replacement GOOUUU v1.5 N16R8, [GPIO map](../../../experiments/esp32-s3-fpv-camera-baseline/include/camera_config.h), OV3660, TTL USB only, fixed cable, placement, light, timer, obstacles and sole 720p Linux netbook. Record Wi-Fi power saving and browser version. Keep direct VGA 640×480, sensor JPEG quality 12, 20 MHz XCLK, one PSRAM buffer and WHEN_EMPTY. Keep PWDN and RESET unassigned. Check actual flash, PSRAM and PID before reporting camera readiness. Verify decoded VGA in bring-up on a separate boot so off and idle remain uncontaminated.

| Workload | Arduino control | Native comparison |
| --- | --- | --- |
| Network and capture, channel 1 | `camera-link` v2 | Match the [link trial](../../../experiments/esp32-s3-fpv-camera-baseline/COLLECTION.md#link-and-capture-pause) with the same client request cadence |
| Live view, channel 11 | `goouuu-s3-n16r8` 0.4.1-r7 | Match viewer startup, one MJPEG stream, HTTP admission and browser behavior |

Use separate builds or explicit boot modes. Keep AP-only WPA2, one station and offline `http://192.168.4.1/`. With invalid credentials keep the radio off. Reject a second stream without disturbing the first. Use bounded sends, release each acquired buffer exactly once and clear stream ownership on stop or disconnect. Send original JPEG bytes. Keep diagnostic polling out of live trials.

### Collect paired evidence

Use A for Arduino and N for native. For each workload schedule three cold-boot pairs AN, NA, AN to expose drift. Save build and boot identities, physical conditions, order and reset reasons. Preserve failures and incomplete runs. Keep historical observations separate. For the viewer, use an external run ID tied to the USB boot log if the existing image lacks a boot ID.

- Start diagnostics once from the netbook. Time four 60-second windows on the board. Leave the camera uninitialized, initialize without dequeuing, consume and return frames without transmitting, then drain and stop the receiver with the sensor configured. Keep transition times separate. If the pinned driver lacks equivalent receiver stop support, report pause unavailable and compare the first three windows. Stopping client requests alone cannot establish a receiver pause.
- Match USB and netbook logs by boot ID and phase. Preserve ambiguous boundaries. Report HTTP median, p95, maximum, failures, timeouts and replies of at least one second, ping loss, signal, retries where available, disconnects, task timing, fresh/stale frames, JPEG size, errors and maximum gap. Compare each boot to its off phase and paired control. Flag p95 ≥100 ms, loss ≥1%, any failure or slow reply, and active seconds without fresh frames. Keep live testing independent of these flags.
- Attempt VGA motion even after a diagnostic miss if reachable. Record startup separately. Film the source timer and display together at a known rate. From first motion measure 60 continuous seconds including freezes. Count distinct displayed updates, measure unchanged intervals, sample glass-to-glass delays and check obstacle recognition. Record capture and completed-send rates separately where observable. Mark missing counters unavailable. Exercise fullscreen, concurrent request rejection, stop and reconnect separately.

### Decide before tuning

Use the [existing usability criteria](../investigate-ov3660-interference-and-fpv-reliability/design.md#measure-useful-video). Require three complete native viewer boots each with at least 600 distinct updates in 60 seconds, no unchanged interval of one second or more, no reset or stream loss and recognizable obstacles. Report 15 FPS and under 200 ms as exploratory goals and flag latency for teacher review. Report diagnostic misses independently.

If native qualifies, recommend it for the [FPV follow-up](../add-esp32-s3-fpv-camera-baseline/tasks.md) and compare the control before claiming an advantage. If both qualify, report both options. If only Arduino qualifies, retain it. If stalls recur on both, resume the [sensor investigation at 1.3](../investigate-ov3660-interference-and-fpv-reliability/tasks.md). For mixed, unmatched or blocked results, identify the smallest repeat or single-variable test needed. Preserve the separate QVGA fallback, ten-minute qualification and power gates.

## Risks / Trade-offs

- Different SDKs and sender implementations can change multiple variables. Publish differences alongside results and avoid causal claims from a stack comparison alone.
- USB logging and extra polling can disturb timing. Use comparable aggregate reporting and record instrumentation differences.
- Reflashing can change partitions and stored settings. Check both flash layouts, preserve local settings and document recovery before the first upload.

## Migration Plan

Use the new experiment directory only. Verify independent builds and the [viewer rollback](../../../experiments/esp32-s3-fpv-camera-baseline/EXPERIMENT_JOURNAL.md#upload-and-restore-the-default-viewer) before bench trials. Restore the Arduino viewer after comparisons, verify its banner and page and record the last confirmed installed image. A later decision can promote the native build.

### Wi-Fi-first troubleshooting control

After the 0.4.1 camera-first viewer stalled during task 4.2, the teacher authorized an additional channel 11 mode. Bring up the AP and page first. Run the same camera check once on the first accepted stream request. Keep the sensor initialized for subsequent requests. Preserve the camera-first mode for matched runs. Report this startup-order test separately from the paired baseline.
