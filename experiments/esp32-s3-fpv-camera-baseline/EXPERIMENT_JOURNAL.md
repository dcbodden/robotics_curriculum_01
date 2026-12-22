# ESP32-S3 camera experiment journal

## Resume here

**2026-12-21 · Task 2.1** — [Camera diagnostics v1](README.md#board-timed-diagnostic)
is installed and waiting for a start request. The prior R06 restart result
still needs verification with sustained fresh frames. No remedy has qualified.
[FPV task 4.1](../../openspec/changes/add-esp32-s3-fpv-camera-baseline/tasks.md)
remains open.

**Next action** — [Investigation task 2.2](../../openspec/changes/investigate-esp32-s3-camera-network-performance/tasks.md)
adds one-second capture, scheduling and memory summaries. After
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
