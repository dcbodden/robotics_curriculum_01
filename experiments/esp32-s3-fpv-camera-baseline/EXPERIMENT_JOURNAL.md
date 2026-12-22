# ESP32-S3 camera experiment journal

## Resume here

**2026-12-22 · Task 3.1 results.** The six completed trials used
[reference-camera-pairs v1](COLLECTION.md#matched-restart-trials).
See the [paired trial log](#r10--2026-12-21--matched-restart-trials)
for matched boot IDs and netbook evidence. Restart failed the latency screen in all three pairs. Next, task 3.2 isolates resolution and memory placement. The original
[R09](#r09--2026-12-21--single-buffer-vga-control) first failed network
screening during initialized idle.
[FPV task 4.1](../../openspec/changes/add-esp32-s3-fpv-camera-baseline/tasks.md)
remains open.

Use the [investigation design](../../openspec/changes/investigate-esp32-s3-camera-network-performance/design.md)
for screening criteria and the [performance plan](PERFORMANCE_PLAN.md)
for subsequent comparisons. The [performance notes](CameraPerformanceNotes.txt)
suggest hypotheses. Neither shared core placement nor PSRAM use establishes
the cause of the stalls.

## Bench setup and rollback

### Build record · 2026-12-21

Task 1.2 was a host-only check on the working tree based on `fbf2b06`
with local changes. Both release builds succeeded in separate fresh
directories. Each linked the ESP32-S3 `qio_opi` SDK libraries and the
resulting image contained the expected firmware banner. No upload or
hardware rollback was performed.

| PlatformIO environment | Application sources | Firmware ID and version | Static RAM / flash used (bytes) |
| --- | --- | --- | ---: |
| `goouuu-s3-n16r8` (default) | `src/main.cpp`, `src/network.cpp` | `esp32-s3-fpv-camera-baseline` 0.4.1-r7 | 50,616 / 783,609 |
| `reference-camera-capture` | `src/reference/probe.cpp` with `CAPTURE_PROBE` | `reference-camera-capture` 1 | 48,816 / 766,093 |

These are PlatformIO size reports. Measure free memory during capture
separately. From the repository root, use a PlatformIO terminal and
follow [local Wi-Fi setup](README.md#local-wi-fi-settings) before building
for hardware. Keep generated headers and binaries private. Repeat the
builds with the following commands, choosing fresh output paths on reruns.

```sh
cd experiments/esp32-s3-fpv-camera-baseline
pio --version
env PLATFORMIO_BUILD_DIR=.pio/verify-12-goouuu-s3-n16r8 pio run -e goouuu-s3-n16r8
env PLATFORMIO_BUILD_DIR=.pio/verify-12-reference-camera-capture pio run -e reference-camera-capture
```

Check each command for SUCCESS and its own `firmware.bin` under
`<output path>/<environment>/`. On Linux the extension's executable
may be `~/.platformio/penv/bin/pio`.

### Effective SDK configuration

[platformio.ini](platformio.ini) selects Espressif32 7.1.3 and
`esp32-s3-devkitc-1` with 16 MB flash, `default_16MB.csv`, quad flash,
octal PSRAM and `BOARD_HAS_PSRAM`. The generic N8 banner persists.
The bench expects 16 MB flash, 8 MB PSRAM and sensor ID `0x3660`.

Verified with PlatformIO Core 6.2.0, framework package
`4.20017.260907+sha.dcc1105b` (Arduino-ESP32 2.0.17, ESP-IDF 4.4.7),
Xtensa ESP32-S3 toolchain `8.4.0+2021r2-patch5` and esptool 4.11.0.
Check each build's `firmware.map` for `esp32s3/qio_opi/` and inspect
`~/.platformio/packages/framework-arduinoespressif32/tools/sdk/esp32s3/qio_opi/include/sdkconfig.h`
after toolchain changes.

| Build setting | Value |
| --- | --- |
| CPU default / FreeRTOS tick | 240 MHz / 1,000 Hz |
| Octal PSRAM / data cache line | 80 MHz / 32 bytes |
| Camera task / Wi-Fi task / lwIP TCP/IP task | Core 0 / core 0 / core 0 |
| Arduino loop | Core 1 |
| Camera task stack / maximum DMA buffer | 2,048 / 32,768 bytes |

These are compile-time settings. Actual interrupt placement, bus load and
direct PSRAM DMA use remain unverified.

### Repeatable conditions for new runs

1. Disconnect all rover wiring including external 5 V and the motor
   controller. Use only the right-hand TTL USB-C data port for power and
   serial at 115200 baud. Leave OTG empty. Keep the same host port, cable
   and foam-free board on a nonconductive surface with antenna clear.
2. Mark the board and netbook positions, orientation and measured distance.
   Use the same moving stopwatch and marked obstacles at recorded distances.
   Fix framing, background and lighting. Record any change as a new trial.
3. Use the same 720p netbook as the sole client on the password-protected
   2.4 GHz SoftAP. Record OS, browser version, power mode, signal and channel
   where available. Stay connected without internet. Close other viewer
   tabs and background transfers. Open <http://192.168.4.1/> in the foreground.
4. Use channel 1 for the reference capture timing page. It initializes
   UXGA then selects VGA, JPEG 10, 20 MHz, two PSRAM buffers and LATEST.
   The viewer uses channel 11, direct VGA, JPEG 12, 20 MHz, one PSRAM
   buffer and WHEN_EMPTY. These builds differ in multiple ways. Keep
   channel and workload fixed within a matched pair.
5. Record the boot banner before each trial. Keep the full serial log
   through completion. For the reference page save all five rows through
   Done. Start a separate record on reset. Enter unknown historical
   conditions as unavailable rather than applying these controls retroactively.

### Upload and restore the default viewer

From the experiment directory, run `pio device list` before and after
connecting TTL USB. Replace the example port with the newly identified
camera port. Close any monitor before flashing. Each upload rebuilds the
selected environment in the normal build directory and replaces the
firmware on that board.

For the five-row capture diagnostic only, run

```sh
pio run -e reference-camera-capture -t upload --upload-port /dev/ttyUSB0
pio device monitor --port /dev/ttyUSB0 --baud 115200
```

Check for `firmware=reference-camera-capture version=1` and
`camera=off test=http://192.168.4.1/`. Exit the monitor with Ctrl+C.

To roll back, use the unchanged viewer sources and local settings from
the verified working tree. Recheck the port if the board was reconnected.

```sh
pio run -e goouuu-s3-n16r8 -t upload --upload-port /dev/ttyUSB0
pio device monitor --port /dev/ttyUSB0 --baud 115200
```

Press RST with the monitor open if the banner was missed. Confirm
`firmware=esp32-s3-fpv-camera-baseline version=0.4.1-r7`,
`PASS camera=OV3660 jpeg=640x480` and `viewer=http://192.168.4.1/`.
Rejoin the AP and check for the viewer's Start video control. Log any
failure and the last confirmed firmware separately. Restoring the viewer
does not establish streaming reliability.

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

## 2026-12-21 · Diagnostic startup checks

The [bench setup](#bench-setup-and-rollback) now also supports
`pio run -e camera-diagnostics` using `src/diagnostics.cpp` and the same
camera configuration as the viewer. The viewer and diagnostic built
successfully. The upload to TTL USB passed flash verification. These
checks used resets with no client action, scene or timed run required.

| Record | Boot ID | Serial result |
| --- | --- | --- |
| R07a | `195cbdd9` | v1 waiting, channel 1, WPA2, one-station limit |
| R07b | `e53b3d41` | Same settings, distinct ID, left waiting |

Both complete startup checks captured 369 bytes each over three seconds
at 115200 baud. Neither contained the configured SSID or passphrase.
Host tests covered rejected credentials, phase boundaries and worker
timeouts. Invalid configurations were simulated. No video, frame rate
or network timing measurements were taken.

## 2026-12-21 · One-second instrumentation

| Record | Boot ID | USB observation |
| --- | --- | --- |
| R08a | `97d307de` | Confirmed v1 waiting before upload. |
| R08b | `8bfbd104` | Flash verified. v2 waiting on channel 1, WPA2, one client. VGA JPEG 12, 20 MHz, one PSRAM buffer, WHEN_EMPTY. |

No client started the timed sequence during these checks. The [summary
fields and tests](README.md#reading-one-second-summaries) describe the
new serial format. Host tests counted two fresh frames totaling 400 bytes,
three stale frames and three errors in a synthetic second. A later
1,250 ms window yielded 0.8 FPS and a 3.6 s gap across windows.
The mock verified one return per acquired buffer, including late and
invalid results. These are simulated inputs. On-board timing, heap,
scheduling gaps and sustained capture remain unmeasured.

## 2026-12-21 · Collector verification

Task 2.3 was host-only. Eight offline collector tests covered HTTP timing,
ping accounting, deadlines, concurrent sampling, missing coverage and
resets. The firmware phase simulation reached Done at 180,420 simulated
milliseconds after one start without further browser input. This includes
400 ms initialization and 20 ms drain. The development environment denied
raw ICMP on loopback. Check ping on the Linux netbook before collecting.
No new board boot, physical network trial or hardware timing result was
recorded. Keep the USB log and netbook JSONL together by boot ID.

## R09 · 2026-12-21 · Single-buffer VGA control

**Boot `ec25f9a2` · camera-diagnostics v2 · USB serial complete.**
The replacement GOOUUU N16R8 with OV3660 ran on TTL USB at 115200 baud.
The board reported channel 1, WPA2 and one station maximum. The control
used direct VGA JPEG, quality 12, 20 MHz XCLK, one PSRAM buffer and
WHEN_EMPTY. No video was sent. Compare network behavior before camera
initialization, with the configured driver idle, and while the application
acquires and immediately returns frames. The earlier two-buffer trials
also changed quality and initialization, so this run alone cannot
isolate buffer count.

The private host log `.pio/runs/serial-8c9xtp06` contains 60 consecutive
windows per phase on one boot. The run started at uptime 45,668 ms.
Initialization took 386 ms and draining took 41 ms. The board reached
`done` at 226,100 ms without a reset or driver error message.

| Phase | Duration (ms) | Fresh / stale / errors | Max core 0 / 1 wake interval (ms) | Min free internal bytes | Min largest block (bytes) |
| --- | ---: | ---: | ---: | ---: | ---: |
| Off | 60,002 | 0 / 0 / 0 | 12 / 12 | 264,388 | 253,940 |
| Idle | 60,002 | 0 / 0 / 0 | 12 / 11 | 235,152 | 221,172 |
| Active | 60,001 | 816 / 1 / 0 | 11 / 11 | 237,544 | 225,268 |

**Capture continuity passed.** Every active window contained 13 or 14
fresh frames. One stale frame occurred in the first window. Fresh capture
averaged 13.60 FPS with a maximum reported gap of 141.118 ms. JPEGs
totaled 6,606,754 bytes, averaging 8,096.5 bytes (range 8,028–8,170).
The capture rate falls below the exploratory 15 displayed FPS target
even before transmission. Displayed FPS and video latency remain unmeasured.

### R09 netbook results

The [collector](COLLECTION.md) recorded the same boot from waiting to
done. Reproduce the table with `python3 scripts/collect.py report run01.jsonl`
from the experiment directory. The 462 records include three setup checks,
318 HTTP probes and 141 pings. No second boot appeared. Association events,
exact placement and lighting were not independently logged.

| Phase | HTTP attempts | Failed | Timeouts | Successful ≥1 s | Median ms | p95 ms | Max ms | Ping loss |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Off | 239 | 0 | 0 | 0 | 9.65 | 11.34 | 18.46 | 0/59 (0%) |
| Idle | 24 | 14 | 14 | 3 | 472.99 | 1,598.13 | 1,598.13 | 11/20 (55%) |
| Active | 11 | 6 | 6 | 3 | 1,011.16 | 1,915.92 | 1,915.92 | 4/10 (40%) |
| Transition | 3 | 0 | 0 | 0 | 104.87 | 792.92 | 792.92 | — |
| Uncertain | 41 | 41 | 40 | 0 | — | — | — | 35/52 (67.31%) |

Latency statistics cover successful HTTP replies only. Timeouts are a
subset of failures. The uncertain row retains attempts without matching
phase markers on both sides, including the only non-timeout HTTP error.
Across the full collection, 61/318 HTTP probes failed and 50/141 pings
were lost. Long intervals without replies straddled phase changes, so
the attributed loss rates cannot establish which phase was worse.

**First failing stage — initialized idle.** Off met the measured network
thresholds. The first timed-out HTTP request started 61.84 s into the
netbook log and the first lost ping started at 62.12 s. Both fell between
confirmed idle responses. Idle and active each failed all four network
checks (zero failures, zero successful requests taking at least one
second, p95 below 100 ms and ping loss below 1%). Neither a reset nor a
long CPU scheduling gap accompanied these stalls. Continuous association
could not be verified from the logs.

The stalls occurred before application frame consumption and without
video traffic. Sensor and driver activity can still occur in idle. This
does not establish a particular interrupt, memory or radio cause.
Proceed to the matched restart comparison before streaming.

## R10 · 2026-12-21 · Matched restart trials

Does stopping and restarting capture improve network reliability beyond
an equal wait? Compare each restart with its paired control using the
[matched procedure](COLLECTION.md#matched-restart-trials). The TTL logger
observes USB removal and re-enumeration, then resets the board for a
complete banner. Each boot uses the same reference-camera-pairs v1 image,
WPA2 channel 1, 20 MHz XCLK, JPEG 10, VGA after UXGA initialization,
two PSRAM buffers and LATEST. Only the restart arm stops capture at
the midpoint of the hold and resumes after buffer return. Camera off,
initialized idle and post-release capture each target 60 seconds. No
images are sent. Compare within pairs because R09 used a different
camera configuration.

### USB evidence

Files below are private under `.pio/runs/`. Each completed row covers
60 active windows. Count only boots that reached the hold and release.

| Pair / run | Arm | Boot | Serial file | Held ms | Active ms | Fresh | Fresh/s | Range per window | Max gap ms | Stale / errors |
| --- | --- | --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 1 / 01 | Control | `14967199` | `pair-1-control-drx2yorp` | 10000 | 60002 | 1657 | 27.62 | 26–28 | 91.475 | 0 / 0 |
| 1 / 02 | Restart | `892b7441` | `pair-2-restart-hfz661_h` | 10000 | 60003 | 1664 | 27.73 | 26–28 | 72.610 | 0 / 0 |
| 2 / 03 | Restart | `67db3184` | `pair-3-restart-petxdstl` | 10000 | 60000 | 1662 | 27.70 | 27–28 | 72.321 | 0 / 0 |
| 2 / 04 | Control | `4f042fb8` | `pair-4-control-rbd__46o` | 10000 | 60001 | 1663 | 27.72 | 26–28 | 101.536 | 0 / 0 |
| 3 / 05 | Control | `3ac8f539` | `pair-5-control-jseb59za` | 10000 | 60003 | 1657 | 27.62 | 26–28 | 72.218 | 0 / 0 |
| 3 / 06 | Restart | `cfd958b0` | `pair-6-restart-86b534d6` | 10000 | 60000 | 1660 | 27.67 | 27–28 | 72.220 | 0 / 0 |

All 360 post-release windows contained fresh frames. Controls captured
4,977 frames over 180.006 seconds (27.65 FPS). Restarts captured 4,986
over 180.003 seconds (27.70 FPS). Restart minus control was +7, −1
and +3 frames per pair. Neither arm stalled in capture. The longest
active scheduling probe interval was 13 ms across the six boots.
No video was sent and displayed FPS was not measured.

**Excluded boot** — The serial connection dropped during the first
attempt at run 02, boot `ec52b851` (`pair-2-restart-n_nmu6nf`).
Only 16 seconds of camera-off windows were recorded. Keep this attempt
separate from the retry. The matching `pair02_partial.jsonl` ended before idle.

### Matched HTTP and ping results

Each of `pair01.jsonl` through `pair06.jsonl` matched the corresponding
USB boot ID and reached done. Use `python3 scripts/collect.py report pair01.jsonl`
and repeat for the other files. Filenames reflect the final copies.
All off phases had 239 successful HTTP probes, p95 of 11.06–12.76 ms and
zero losses in 59 attributed pings each. **Idle failed before the hold
in all six runs.** Its variability matters when interpreting changes.

HTTP times in ms include successful replies only. The active timeout
column counts failed requests out of all phase-attributed attempts.
Slow counts successful replies taking at least one second. The last
column counts HTTP failures across the entire run that could not be
assigned to a phase. The collector keeps these separate from the arm
comparisons. See [collection rules](COLLECTION.md#3-interpret-and-preserve-the-evidence).

| Run | Idle failed | Idle p95 | Active timeout | Slow | Active median | Active p95 | Active max | Active ping lost | Unassigned failures |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 01 control | 8/153 | 438.71 | 4/189 | 1 | 66.89 | 391.66 | 1500.60 | 2/57 | 1 |
| 02 restart | 26/32 | 1846.63 | 17/62 | 6 | 223.94 | 1513.19 | 1605.89 | 13/39 | 8 |
| 03 restart | 19/33 | 1958.56 | 23/31 | 2 | 373.98 | 1652.57 | 1652.57 | 15/31 | 15 |
| 04 control | 10/16 | 1611.46 | 2/111 | 2 | 35.54 | 359.96 | 1993.09 | 2/32 | 35 |
| 05 control | 23/33 | 1849.76 | 15/113 | 2 | 44.72 | 573.39 | 1313.78 | 13/44 | 7 |
| 06 restart | 5/181 | 408.07 | 0/230 | 0 | 48.10 | 122.36 | 572.94 | 0/57 | 1 |

### Decision

**Do not adopt a capture restart as a network remedy.** Compared with
its paired control, restart increased active p95 in pairs 1 and 2 and
reduced it in pair 3. Even the best restart (06) exceeded the 100 ms
screen with 122.36 ms. It already had much lower idle p95 than control
05 before restart. Reported losses and timeouts can understate failures
near long gaps. For example, run 04 had 35 unassigned HTTP failures.
The small sample and variable initial network conditions cannot establish
that restarting causes harm. Association continuity was not independently
logged. The results rule out relying on restart for consistent recovery
in this setup.

Proceed to task 3.2 with the single-buffer control. Change VGA to QVGA
first, then compare PSRAM and internal DRAM at QVGA with the same
settings. No streaming profile qualifies from these no-video trials.

**Rollback verified on USB.** The default viewer 0.4.1-r7 was restored
and reported a passing OV3660 VGA JPEG check, channel 11 and the viewer
URL. Browser streaming was not retested.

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
