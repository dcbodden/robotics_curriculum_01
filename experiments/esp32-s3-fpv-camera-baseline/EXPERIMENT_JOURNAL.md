# ESP32-S3 camera experiment journal

## Resume here

**2026-12-21 · Historical evidence review.** The last observed build was
`reference-camera-capture` v1 on the replacement GOOUUU v1.5 N16R8 with
OV3660. The netbook saw fast HTTP replies after capture restarted. We
still need to show that the camera kept producing new frames. No remedy
has qualified. [FPV task 4.1](../../openspec/changes/add-esp32-s3-fpv-camera-baseline/tasks.md)
remains open.

**Next action** — [Investigation task 1.2](../../openspec/changes/investigate-esp32-s3-camera-network-performance/tasks.md)
records the setup and verifies independent builds and rollback. After
instrumentation, start with the rover's single PSRAM buffer, direct VGA,
JPEG 12, WHEN_EMPTY and 20 MHz. Compare camera off, initialized without
a consumer and active capture for 60 seconds each without sending video.
If stalls recur, compare restart with an equal wait and identical buffer
handling across three alternating cold-boot pairs. Check advancing frame
timestamps throughout the 60 seconds after release.

Use the [investigation design](../../openspec/changes/investigate-esp32-s3-camera-network-performance/design.md)
for screening criteria and the [performance plan](PERFORMANCE_PLAN.md)
for subsequent comparisons. The [performance notes](CameraPerformanceNotes.txt)
suggest hypotheses. Neither shared core placement nor PSRAM use establishes
the cause of the stalls.

## Historical runs

IDs below were assigned during review. Exact run times, source commits,
scene and lighting were not consistently recorded. The USB bench used
one netbook on the local SoftAP unless indicated. For the timing tests,
keep rover power disconnected, join the AP and open <http://192.168.4.1/>
once in the foreground after reset. Rows measure ten sequential HTTP
round trips each. These tests sent no images. Ping, browser HTTP time and
video delay measure different things.

### R01 · Does the network stall before video starts?

[Reference builds and observations](README.md#isolated-reference-builds).
On channel 1 the AP-only build gave 1–3 ms ping. With the reference
camera server, idle ping reached tens to hundreds of milliseconds and
occasionally exceeded one second. Streaming stalled at 20 MHz and
remained unreliable at 10 MHz. The server also changed between builds.

The [first same-server comparison](README.md#camera-initialization-comparison)
kept the association and HTTP handler in place. Requests over one second
rose from 0/10 to 4/10 after initialization. This justified isolating
capture before tuning the video sender.

### R02 and R03 · Does the failure follow one board?

Both boards ran the same `reference-camera-probe` v2 binary on channel 1.
The [reference camera setup](src/reference/camera_setup.h) starts at UXGA
and switches to VGA with JPEG 10, 20 MHz XCLK and two PSRAM buffers in
LATEST mode. Both 40-request runs completed. The 30 requests after
initialization include camera on, buffers held and buffers released.

| Run and raw HTTP rows | Photo | Off median | Over 1 s after initialization | Worst after initialization |
| --- | --- | ---: | ---: | ---: |
| [R02 original](README.md#camera-initialization-comparison) | `1000014433.jpg` | 19 ms | 6/30 | 6,799 ms |
| [R03 replacement](README.md#replacement-board-comparison) | `1000014434.jpg` | 19 ms | 7/30 | 7,675 ms |

The replacement had a different chip ID. Both showed at most 12 ms
between scheduling probe wakeups during camera-on phases. This weakens
the single-board fault hypothesis. Short interrupts and wireless delays
remain possible. Sensor replacement was not independently confirmed.

### R04 · Does the input clock alone reproduce the stalls?

[Clock-only procedure](README.md#camera-clock-isolation).
`reference-camera-clock` v1 alternated GPIO 15 between low and 20 MHz
twice without driver initialization. The teacher reported 49/50 HTTP
requests at or below 30 ms, including all 20 with the clock running.
Only the first clock-off sample exceeded 30 ms. Individual values are
unavailable. Continue with the configured sensor and capture peripheral.

### R05 · Did removing foam or changing USB power help?

[Replacement board notes](README.md#replacement-board-comparison).
Several cable and supply combinations gave no reported improvement.
With the foam removed, the replacement running the v2 probe still had
multi-second delays, including one of about 22 seconds. The report did
not specify the phase or full sample row for that delay. Foam was unnecessary
for stalls. Local rail behavior remains unmeasured. Earlier phone,
channel and reduced transmit power checks also failed to clear the
[viewer stalls](README.md#task-41-bench-notes).

### R06 · Does pausing capture restore responsiveness?

The replacement ran `reference-camera-capture` v1 using the R03 settings.
The [timing firmware](src/reference/probe.cpp) held both buffers through
the pause, then returned them, restarted capture and requested a frame.
[Raw browser rows](README.md#capture-pause-comparison) from
`1000014435.jpg` show the completed attempt.

| Phase | Median HTTP (ms) | Maximum (ms) | Over 1 s |
| --- | ---: | ---: | ---: |
| Camera off | 22 | 80 | 0/10 |
| Camera on | 2,052 | 6,516 | 6/10 |
| Both held | 6,879 | 42,360 | 7/10 |
| Paused | 39.5 | 8,502 | 1/10 |
| Released | 34 | 51 | 0/10 |

The serial monitor counted requests across a reset. Keep these records separate.

| Boot | Serial evidence | Coverage |
| --- | --- | --- |
| R06a | 10 off, 10 on, 9 held, then buffers released before reset | Interrupted after 29 probes. No pause marker. |
| R06b | New startup banner, 10 off, 10 on, 1 held | Monitor reached its cumulative 50-probe limit after 21 probes on this boot. |

Neither serial segment covers the photographed pause and restart.
The completed browser sequence implies one successful frame acquisition
after restart because the page stops on acquisition failure. The ten
fast final replies cannot distinguish sustained recovery from a transient
change or elapsed time. No capture FPS, transmitted FPS or displayed FPS
can be inferred from this run.

## Append one record per boot

Retain incomplete and negative results. Collect serial output through
the run's explicit completion marker. If the board resets, close the
partial record and start a new boot ID. Keep credentials out of logs.

| Field | Record |
| --- | --- |
| Identity | Date, run and boot IDs, build revision, PlatformIO environment, board and sensor identifiers |
| Comparison | Hypothesis, control run, single changed variable, expected distinguishing result |
| Conditions | Supply, camera settings, radio channel, client, browser, distance, orientation, scene, motion and lighting |
| Evidence | Phase markers, elapsed times, raw log links, sample counts, HTTP median/p95/max, failures, timeouts, ping loss, disconnects and resets |
| Capture | Fresh FPS, stale frames, maximum gap, JPEG sizes, errors, scheduling gaps and memory headroom |
| Streaming if enabled | Completed sends per second, write time, frame age, displayed FPS, visible freezes and end-to-end delay |
| Decision | Complete or interrupted, missing measurements and reasons, control comparison, limitations, next action and build left installed |
