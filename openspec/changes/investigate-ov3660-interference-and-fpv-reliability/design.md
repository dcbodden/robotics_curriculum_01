# Design

## Context

The [previous handoff](../../../experiments/esp32-s3-fpv-camera-baseline/EXPERIMENT_JOURNAL.md#return-to-the-fpv-baseline) found stalls with no JPEG transmission. R13 paused the receiver but left the OV3660 configured. Signal fell on both devices during one pause. R11 captured about 13.9 FPS at both VGA and QVGA, while mean JPEG size fell from 7,434 to 2,485 bytes. Smaller payloads could help delivery even if capture speed stays unchanged.

## Goals / Non-Goals

Find out whether sensor output affects network response, distinguish electrical and radio evidence, and find a usable view on the 720p netbook. Keep the default viewer, motor firmware, credentials and rover power configuration unchanged. Do not introduce automatic quality switching, simultaneous sensor tuning or a new transport.

## Decisions

### Isolate the sensor

Extend the opt-in [link experiment](../../../experiments/esp32-s3-fpv-camera-baseline/COLLECTION.md#link-and-capture-pause). Use the replacement GOOUUU v1.5 N16R8, OV3660, TTL USB only, one WPA2 client, channel 1, direct VGA, JPEG 12, 20 MHz XCLK, one PSRAM buffer and WHEN_EMPTY. Fix the timer, obstacles, light, antenna orientation, cable and client position. Record build, boot, scene, client power mode and equipment.

Run three cold-boot pairs in AB, BA, AB order. Each boot has 60 seconds each of camera off, initialized idle, active capture without video and paused capture. After all buffers return, stop the receiver in both arms. Keep the driver allocated and XCLK fixed. Leave sensor output active in A and request software standby in B. Equalize transition waits. Resume for a separate 60 seconds and check advancing timestamps and JPEG validity.

Verify the pinned driver's standby and wake behavior before use. PWDN and RESET are unassigned. Check state readback and independently verify output activity using VSYNC or PCLK where accessible. Record limitations. Without credible evidence that output changed, label the comparison inconclusive. A power cycle changes the radio state too and cannot substitute for a sensor-only transition.

### Separate electrical and Wi-Fi effects

Align serial phase markers with netbook samples by boot ID. Keep ambiguous boundaries separate. Compare each arm to its own off phase and its paired control. Record HTTP median, p95, maximum, timeouts and successful requests of at least a second, ping loss, both signal readings, directional retry coverage, disconnects, driver errors and frame gaps. Use the original p95 below 100 ms, loss below 1%, zero failures or slow replies and fresh frames each active second as diagnostic benchmarks.

Where equipment permits, record board input and local 3.3 V rail minima and transients against sensor transitions and stalls. Document probe location, reference, bandwidth and timing uncertainty. A steady multimeter reading cannot resolve short transients. Repeat any observed effect with unchanged instrumentation.

- If verified standby consistently improves response, separate supply and coupling hypotheses. Compare a known stable USB source with the same cable and geometry if rail dips correlate. Separately vary cable routing near the antenna with fixed endpoints and supply. A routing effect alone cannot establish radiated interference.
- If both states stall or electrical results are inconclusive, compare netbook Wi-Fi power saving enabled and disabled. Verify actual state after association and restore the prior setting. Record unavailable client controls. Keep the ESP32 in AP mode.
- If both arms recover, repeat the failing control before assigning a cause. For each promising intervention reverse the change and repeat with fresh capture. Preserve negative and conflicting evidence. Standby is diagnostic only.

### Measure useful video

After applicable comparisons, test the best reversible active configuration on viewer channel 11. Record diagnostic misses separately. Attempt live VGA whenever the netbook can connect and request a stream. An idle HTTP threshold alone cannot predict displayed motion. If VGA fails, stalls, loses required detail or falls below 10 displayed FPS, explicitly select native QVGA before opening the stream. Use a separate bench target or profile selector so a failed VGA request cannot block fallback. Keep JPEG quality, buffers, radio, scene and client fixed. Verify actual decoded dimensions. Browser resizing cannot reduce the transmitted payload.

For each profile record one uninterrupted 60-second interval with a changing timer, including all stalls after the first frame. Record startup time and failed starts separately. Count fresh capture timestamps and complete JPEG writes, bytes, write durations and errors. Film the source timer and netbook together at a known rate sufficient to resolve updates. Count distinct new timer images displayed during the interval, excluding duplicates and refreshes. Divide by 60. Record measurement uncertainty, repeated glass-to-glass delay samples, median, worst, longest unchanged interval and visibility of the same marked obstacles at fixed distances.

Prefer usable VGA at or above 10 displayed FPS. For either profile require at least 600 visible updates per minute, no unchanged interval of one second or longer, no reset or stream loss and identifiable obstacles. Repeat the selected profile across three cold boots, requiring each run to pass. Keep the [baseline](../add-esp32-s3-fpv-camera-baseline/design.md) goals of 15 displayed FPS and under 200 ms exploratory. Flag latency misses and any stale or unusable motion for teacher review. If the comparison cannot run or neither profile works, report the blocker and missing evidence.

## Risks / Trade-offs

- Standby changes sensor current and output together. Separate these with rail measurements and reversible controls.
- A self-lit timer can mask lighting changes. Fix display brightness and include physical obstacles in the scene.
- Lower resolution may hide obstacles. Review the same marked targets at both sizes and preserve aspect ratio.
- A favorable average can hide freezes. Retain per-run gaps, failed boots and partial recordings.

## Migration Plan

Keep experimental builds isolated and record commands, settings, failed trials and installed image in the journal. Follow the [viewer rollback](../../../experiments/esp32-s3-fpv-camera-baseline/EXPERIMENT_JOURNAL.md#upload-and-restore-the-default-viewer) and restore netbook settings. Return evidence to the FPV baseline for its controls, resolution sweep, ten-minute stability and reconnect tests. A QVGA result cannot close the VGA requirement or authorize power integration.
