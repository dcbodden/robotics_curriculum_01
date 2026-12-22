# Design

## Context

Start with the [bench log](../../../experiments/esp32-s3-fpv-camera-baseline/README.md#capture-pause-comparison) and [performance plan](../../../experiments/esp32-s3-fpv-camera-baseline/PERFORMANCE_PLAN.md). Treat [CameraPerformanceNotes.txt](../../../experiments/esp32-s3-fpv-camera-baseline/CameraPerformanceNotes.txt) as hypotheses. The GOOUUU v1.5 N16R8 uses an OV3660. The installed Arduino qio_opi configuration selects 80 MHz PSRAM, 32-byte data cache lines and core 0 for camera, Wi-Fi and lwIP tasks. Arduino runs on core 1. Shared affinity alone cannot establish starvation.

### Evidence to carry forward

| Observation | Consequence for the next run |
| --- | --- |
| AP alone gave 1–3 ms ping. All 20 clock-on HTTP samples were at most 30 ms. | Separate ping, HTTP and video latency. Clock alone did not reproduce the stalls. |
| After initialization, 6/30 and 7/30 HTTP requests exceeded one second on two boards. Both showed at most 12 ms scheduling gaps while active. | Look beyond a single defective board or a prolonged whole-core pause. Short interrupts remain possible. |
| Different clients, channels, lower transmit power, USB supplies, cables, removing foam and the 10 MHz reference build did not resolve stalls. | Repeat these only with a new discriminating measurement. Local rail quality remains unknown. |
| Held buffers gave a 6,879 ms median and 42,360 ms maximum. Paused gave 39.5 ms and 8,502 ms. Released gave 34 ms and 51 ms. | A fresh frame preceded Released. The serial log ended early across a reset. Sustained capture and a causal restart effect remain unverified. |

## Goals / Non-Goals

Identify the first failing stage and a reproducible route to live VGA on the 720p netbook. Keep trials independent of the rover supply. The [baseline](../add-esp32-s3-fpv-camera-baseline/tasks.md) owns viewer controls, four-resolution benchmarking, the exploratory 15 displayed FPS and under 200 ms delay targets, ten-minute qualification and reconnect. No power authorization changes.

## Decisions

### Keep evidence across sessions

Create a journal in the experiment directory. Seed it with the observations above and links to raw rows. Give each run a date, ID, build revision and environment, hardware and sensor identifiers, settings, client and scene, hypothesis, control, changed variable, results, missing data, interpretation and next action. Preserve negative results. Record every reboot separately and log through an explicit completion marker rather than stopping at a fixed total request count.

### Separate the clocks and workloads

Use an opt-in PlatformIO target with native JPEG, the existing local credentials and one client. Start board-timed phases after client association and a start signal. Keep phase timing independent of both blocking capture calls and browser progress. Run 60 seconds each with camera off, initialized without a consumer, then actively acquiring and returning frames without video. A yielding consumer on core 1 counts advancing timestamps, stale frames, capture failures, JPEG sizes and maximum gap. Return buffers immediately. Emit one-second summaries with phase, elapsed time, boot ID, free internal memory, largest block, scheduling gaps and driver errors.

Record netbook ping and sequential HTTP requests at up to four per second with monotonic timing and a two-second timeout. Correlate by phase markers, flag uncertain boundaries and preserve timeouts separately from successful median, p95 and maximum. Exclude incomplete phases from passes. Proposed no-video screening criteria per phase are zero failed or one-second-plus requests, p95 below 100 ms, ping loss below 1%, no resets or disconnects, and a fresh frame each active second. Require three complete cold boots for a candidate. Early failures can stop screening. These thresholds guide investigation only.

### Compare one factor at a time

1. Start with the rover's direct VGA, quality 12, 20 MHz, one PSRAM buffer and WHEN_EMPTY. Hold channel 1, board position, client, moving timer, lighting and power fixed. If healthy, test streaming first.
2. If stalls recur, replay the original two-buffer reference configuration in three matched cold-boot pairs, alternating order. Quiesce the consumer, hold both buffers for the same interval, then release and consume for 60 seconds. Only the treatment stops and restarts capture while buffers are held or returned. Check advancing timestamps throughout. Keep private driver hooks isolated.
3. If unresolved, follow trials B–F in the performance plan. Compare QVGA in PSRAM and internal DRAM, then test 16 MHz separately. Compare JPEG quality and buffering independently. Confirm actual DMA mode before attributing a difference to it.
4. If stalls persist under light load, compare signal, retries where available and loss with capture paused. Check task runtime and overflow logs. If supported by evidence, compare matched SDK builds changing only camera affinity, verify actual placement and defer cache changes to a separate trial. For healthy networking with slow capture, compare bright and dim scenes before altering exposure.
5. Recheck promising VGA settings on viewer channel 11. Use a moving timer for 60 seconds. Compare frame age, capture FPS, completed sends, write durations, displayed updates, freezes and end-to-end latency. If only sending stalls, test a bounded latest-frame handoff against the existing sender. Never reuse a buffer still being transmitted.

## Risks / Trade-offs

- Logging distorts timing → aggregate counters and repeat with reduced logging.
- DRAM allocation fails → record heap evidence and classify the trial as unavailable.
- Apparent recovery hides dropped frames → require fresh timestamps and visible motion.
- The control also passes → report a working configuration without claiming a causal fix.

## Migration Plan

Keep the default viewer and prior controls independently buildable. Isolate any SDK variant from shared packages. Record exact build, upload and rollback commands. Restore the unmodified default build after trials unless a candidate is explicitly selected for follow-up. Hand the evidence to baseline task 4.1 and leave it open until its own checks pass.
