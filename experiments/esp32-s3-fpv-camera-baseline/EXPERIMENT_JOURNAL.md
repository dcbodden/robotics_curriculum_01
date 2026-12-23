# ESP32-S3 camera experiment journal

## Resume here

**2026-12-22 · [OV3660 interference investigation](../../openspec/changes/investigate-ov3660-interference-and-fpv-reliability/tasks.md).**
The [bench inventory](#ov3660-bench-inventory) covers task 1.1.
The [paired diagnostic](#paired-sensor-diagnostic) is built for task 1.2.
Next extend both collectors through recovery in 1.3. Live sensor standby
and recovery remain untested until the USB runs in 2.1.

**2026-12-22 · Investigation handoff · Unresolved.** No VGA profile
qualified. [FPV baseline task 4.1](../../openspec/changes/add-esp32-s3-fpv-camera-baseline/tasks.md#4-video-and-browser-controls)
remains open. The first recurring failure was delayed network responses
after sensor initialization, before streaming. Start with the
[paused capture versus sensor standby comparison](#next-test) below.

### OV3660 bench inventory

**Driver evidence.** Both builds at `8f36029` used
`platformio/espressif32@7.1.3`, Arduino-ESP32 2.0.17
(`framework-arduinoespressif32@4.20017.260907+sha.dcc1105b`) and
ESP-IDF 4.4.7. Both maps link the bundled ESP32-S3
`libesp32-camera.a(ov3660.c.obj)` with `qio_opi`. The archive SHA-256 is
`3d33f69109171788fcec92148499bb5766e348dbdbe79aa50bfb19180cbde716`.

The installed `sensor.h` exposes masked `get_reg` and `set_reg` callbacks
without dedicated standby or wake calls. Following the
[binary inspection procedure](#ov3660-driver-check), the viewer's
OV3660 table at `0x3fc985b6` writes `0x82`, then `0x42`, then `0x02`
to `0x3008` during initialization. Espressif's
[register definitions](https://github.com/espressif/esp32-camera/blob/master/sensors/private_include/ov3660_regs.h)
identify bit 7 as reset and bit 6 as software power down. The
[upstream sequence](https://github.com/espressif/esp32-camera/blob/master/sensors/private_include/ov3660_settings.h)
agrees. The linked setter at `0x42032bcc` performs a masked read-modify-write.

For task 1.2, confirm OV3660 identity and a valid awake read first.
After all frames return, pause the receiver in both arms. Keep XCLK
running. In B alone, set bit 6 (mask `0x40`) and restore its saved clear
state to wake. Preserve the other bits and never replay reset. Bound
each transition, check return codes and read back the register. Verify
output activity separately and require fresh valid JPEGs with advancing
post-resume timestamps. A failed or unverifiable transition leaves the
comparison inconclusive. The [link diagnostic](src/diagnostics.cpp)
calls the private `cam_stop()` after draining frames. Its pause establishes
neither sensor standby nor wake.

**Bench access.** [Camera configuration](include/camera_config.h) leaves
PWDN and RESET at `-1`. No hardware control pin is assigned for either.
SCCB uses GPIO4/5 (SDA/SCL), XCLK GPIO15 at 20 MHz, VSYNC GPIO6,
PCLK GPIO13 and HREF GPIO7. These are signal assignments only.
The teacher confirmed the following equipment. Physical test points,
probe connections and analyzer input compatibility still need verification.

| Instrument | Planned use | Limits |
| --- | --- | --- |
| Generic 8-channel USB logic analyzer, rated 24 MHz | Record VSYNC on GPIO6 before pause, throughout both pause conditions and after wake. Add HREF on GPIO7 if accessible. | First confirm pulses during active capture. A flat trace without a working control is inconclusive. Avoid inferring PCLK inactivity from undersampling or measuring 20 MHz XCLK with this analyzer. |
| [JYE Tech DSO 062](https://jyetech.com/Products/LcdScope/e062C.php), one channel | Look for dips on the local 3.3 V rail, then repeat on the USB input with the same setup. | 1 MHz bandwidth and up to 2 MSa/s in real time. The 20 MSa/s equivalent-time rating applies to repetitive signals. Fast dips can escape detection, and separate runs cannot establish simultaneous rail behavior. |
| Agilent U3401A dual-display bench multimeter | Record steady input and local rail voltages by phase. | A steady reading cannot exclude brief dips. |

**Netbook.** The Linux netbook ran Python 3 and ping. R13 boot
`055f382c` returned 241 successful `iw` station samples with
[`collect.py collect <new-file.jsonl> --link`](COLLECTION.md#link-and-capture-pause). Zero
reported client retries have uncertain coverage. AP retries were unavailable.
The teacher has full administrator access. The current power saving
state and adapter support for changing it remain unverified. Before a client
comparison, identify the associated interface with `iw dev`, save
`iw dev <interface> get power_save` after joining and verify each change
after reassociation. Restore and recheck the saved state with
`sudo iw dev <interface> set power_save <on|off>` and the same query.
Skip changes if the original state cannot be read or restored.
See the [Linux iw guide](https://wireless.docs.kernel.org/en/latest/en/users/documentation/iw.html).

**Independent builds and rollback.** Both commands passed from this
directory with private local Wi-Fi settings and separate build trees.

```sh
env PLATFORMIO_BUILD_DIR=.pio/verify11-goouuu-s3-n16r8 pio run -e goouuu-s3-n16r8
env PLATFORMIO_BUILD_DIR=.pio/verify11-camera-link pio run -e camera-link
```

The viewer ELF identified 0.4.1-r7 with project objects `main.cpp` and
`network.cpp`. The link ELF identified `camera-link` v2 with only
`diagnostics.cpp`. No upload or client change was made. The last confirmed
installation remains the R14 viewer. After a diagnostic, stop the logger,
keep rover power disconnected and follow the
[viewer rollback](#upload-and-restore-the-default-viewer) on the verified
TTL USB port. Check the startup banner, OV3660 VGA JPEG, channel 11 and
viewer page. Log any failed recovery separately.

### Paired sensor diagnostic

**2026-12-22 · Task 1.2 · Host and build verification only.**
Build `camera-sensor` v1 separately. The last confirmed installation is
still the R14 viewer. No upload, probe connection or netbook change
was made. Use the [viewer rollback](#upload-and-restore-the-default-viewer)
after bench testing.

Select `A` (receiver stopped, sensor running) or `B` (receiver stopped,
sensor in software standby) over TTL USB at 115200 with a newline before
the AP starts. Selection lasts one boot. Keep the [fixed conditions](#next-test)
for AB, BA, AB. Both arms use the link target's channel 1 single-client
WPA2 AP, VGA sensor JPEG 12, one PSRAM buffer, WHEN_EMPTY and 20 MHz XCLK.
One POST to `/start` starts the board clock. The waiting page identifies
`sensor_trial=A` or `sensor_trial=B`. The old link collector deadline
does not cover recovery.

Each of off, idle, active, paused and recovery lasts 60 seconds.
Draining, waking and finishing are separate transitions. Both arms allow
500 ms from the start of each register transition to readback. Only B
writes bit 6. USB records decimal register values (2 awake, 66 standby),
write status and cumulative rising VSYNC edges on GPIO6 via the
[ESP32-S3 pulse counter](https://docs.espressif.com/projects/esp-idf/en/v4.4.7/esp32s3/api-reference/peripherals/pcnt.html).
The counter runs independently of camera receiver interrupts. Cross-check
the signal with the analyzer where accessible. The pause count brackets
the measured window, including worker notification latency. Require zero
additional edges for B and at least 60 for A. This checks activity only,
without measuring supply or radio interference.

Active and recovery each require advancing VSYNC and at least two fresh
VGA JPEGs. The worker decodes the first two accepted frames in each window
and checks JPEG format, dimensions and boundary markers throughout.
Decode time is included. USB reports one-second gaps and errors even
during blocked acquisition. `result=recovered` only establishes the
transition checks. Review all windows for stalls separately.
Treat missing terminal logs, resets, `result=inconclusive`, or conflicting
probe evidence as incomplete. Preserve the log and cold boot before
retrying, since a failed write or readback can leave sensor state unknown.

From this directory the following checks passed, along with the other
five C++ host programs and ten Python tests.

```sh
pio run -e camera-sensor -e camera-link -e goouuu-s3-n16r8
g++ -std=c++11 -Wall -Wextra -Werror -Iinclude test/test_sensor_trial.cpp -o .pio/test_sensor_trial
.pio/test_sensor_trial
```

The [host tests](test/test_sensor_trial.cpp) simulate both arms, absent
controls, failed writes and readbacks, missing pulses, timeouts, rejected
JPEGs, stale timestamps, frame returns and recovery. They use a simulated
decoder. Actual SCCB, pulse counting and JPEG decoding need board evidence.

### Return to the FPV baseline

The [VGA review](#vga-screening-review) matched 14 complete channel 1
boots to netbook logs. Camera-off HTTP p95 was 11.06–26.84 ms with no
lost pings. Initialized idle p95 was 106.38–1,958.56 ms. All 14 missed
the 100 ms target and 12 had idle ping loss. Active capture missed
the latency target on 13 boots. The exception, R13 `055f382c`, captured
10.10 FPS with a 1.261 s gap despite active HTTP p95 of 78.39 ms.
See the [live test limitations](#live-vga-assessment) and
[sender decision](#sender-review). We have no qualified stream,
displayed rate or glass-to-glass latency.

**Last verified installation** following R14 was the default
`goouuu-s3-n16r8` viewer 0.4.1-r7 on the replacement board. USB startup
confirmed OV3660 VGA JPEG, channel 11 and the viewer URL. Use the
[rollback procedure](#upload-and-restore-the-default-viewer) after any
diagnostic. No firmware was changed during this review.

Before recommending a remedy, repeat the same candidate and control
under the [investigation criteria](../../openspec/changes/investigate-esp32-s3-camera-network-performance/design.md#separate-the-clocks-and-workloads).
Require three complete passing cold boots and repeat on channel 11.
Then check 60 seconds of live VGA motion, fullscreen, second-request
rejection without interrupting motion, stop and reconnect. Leave profile
selection, ten-minute qualification and the
[representative power workload](../../openspec/changes/add-esp32-s3-fpv-camera-baseline/tasks.md#6-profile-qualification-and-handoff)
pending. Continue on TTL USB only.

### Next test

**Does network response recover when the OV3660 stops producing
output while ESP32 capture remains paused?** R04's clock-only test
stayed responsive. R13 stopped the receiver with `cam_stop()` but
left the sensor configured. No camera task ticks were sampled during
pause, yet both boots had paused HTTP timeouts. That leaves sensor
output, local supply behavior and link conditions unresolved.

This is a proposed extension to [camera-link](COLLECTION.md#link-and-capture-pause).
The R13 link build provides the control only. R13 proposed full sensor
power removal. Software standby is a narrower first test that keeps
the USB wiring and board supply unchanged.

1. Use the [fixed bench setup](#repeatable-conditions-for-new-runs).
   Keep direct VGA, sensor JPEG 12, 20 MHz XCLK, one PSRAM buffer,
   WHEN_EMPTY, channel 1, netbook power mode, lighting and cable
   placement fixed. Retain the 60 s off, idle and active phases.
2. After all frames return, stop capture on both arms. In A leave
   the configured sensor running. In B request verified OV3660 software
   standby. Keep the driver allocated and XCLK unchanged. Compare
   equal 60 s paused windows. Run three cold-boot pairs in AB, BA, AB
   order to distinguish a repeatable effect from drift.
3. Verify standby support and recovery for the pinned driver before
   implementing B. PWDN and RESET are unassigned in
   [cameraConfig](include/camera_config.h). Confirm the sensor state
   by readback and check VSYNC or PCLK activity in both arms. A quiet
   bus is distinct from removing sensor power. If the states cannot be
   distinguished, record an inconclusive comparison. Resume capture
   and verify advancing timestamps separately after the timed pause.
4. Record boot IDs, HTTP failures, slow counts and p95, ping loss,
   signal on both ends, retry counter coverage, disconnects, wake gaps
   and task samples. Compare each pair's paused HTTP p95, timeout
   count and ping loss against its own camera-off baseline. Keep
   incomplete pairs separate. Where instrumentation permits, correlate local
   3.3 V rail transients with phase changes and stalls. Changing USB
   cables and supplies in R05 left this rail unmeasured.
5. If A repeatedly stalls and B recovers, investigate sensor activity
   and rail noise separately before assigning a cause. If both stall,
   compare netbook power saving on and off with the same firmware and
   verify the client setting after each reconnect. If neither stalls,
   reproduce the original failure first. Standby cannot deliver video
   and is useful only for diagnosis.

### CameraPerformanceNotes review

Rechecked [CameraPerformanceNotes.txt](CameraPerformanceNotes.txt)
against the installed SDK and R01–R14. The notes combine several
changes in each proposed baseline. Keep the following comparisons
independent.

| Idea | Evidence and remaining test |
| --- | --- |
| PSRAM bandwidth, DMA and cache | R11 verified actual frame location. Moving QVGA to internal DRAM preserved about 13.85 FPS but failed the network screen. The 20 MHz driver used separate DMA storage. PSRAM is already 80 MHz. Bus traffic and cache misses are unmeasured. If traces implicate memory, compare 32 and 64 byte cache lines in isolated SDK builds with verified configuration. |
| Clock and PLL | R01 still stalled at 10 MHz. R12 at 16 MHz switched the DMA path and returned zero fresh QVGA frames with 12 acquisition errors. Check PCLK, VSYNC and driver overflow reporting before revisiting PLL settings. A clock-only conclusion would require holding the DMA path fixed. |
| Buffer count and grab policy | R10's two-buffer LATEST reference achieved about 27.7 capture FPS but failed networking. It also changed initialization, JPEG setting and sensor adjustments. The [controlled buffer comparison](PERFORMANCE_PLAN.md#2-change-one-setting-per-comparison) remains untested. Once networking is stable, compare one and two WHEN_EMPTY buffers, then two at LATEST. |
| Task placement and interrupts | The diagnostic consumer already runs on core 1. R13 confirmed camera, Wi-Fi and TCP/IP samples on core 0 with over 95% idle samples. Short interrupt bursts remain possible. Trace timing before changing camera affinity. |
| Image format, size and integrity | Direct VGA uses sensor JPEG. R11 reduced bytes at QVGA without fixing stalls. R12 JPEG 15 saved 9% with little rate change. JPEG 20 averaged 46,676 bytes and just 1.22 FPS. Check JPEG boundaries, decoded dimensions and first decode failure on sampled frames in a separate run. A fresh timestamp alone cannot establish a valid image. Defer SVGA/XGA until VGA is reliable. |
| Exposure and gain | R14 dim capture slowed mainly in the final 20 seconds. Both room and display brightness changed. Repeat with fixed display brightness and vary only ambient light, logging exposure, gain and frame timing before applying overrides. See the driver check below. |
| Power and radio | Local rail droop remains open. R13 saw a signal dip on both devices while paused. The client retry count stayed zero even with a transmit failure. AP retries were unavailable. The [ESP-IDF 4.4.7 Wi-Fi guide](https://docs.espressif.com/projects/esp-idf/en/v4.4.7/esp32s3/api-guides/wifi.html#station-sleep) describes modem sleep for station mode. The ESP32 is AP-only, so test client power saving separately. |
| TCP buffers, timeouts and frame ownership | Idle ICMP loss occurs without MJPEG writes. Larger socket buffers cannot explain that observation. The diagnostic returns buffers immediately. The viewer retains a buffer through its final write. Revisit queueing or socket tuning only with measured send delays and frame age. |

#### OV3660 driver check

The suggested `set_aec2(0)` may simply repeat the startup setting.
The pinned OV3660 default table contains `0x3A00 = 0x3A`, which
already clears the `0x04` night-mode bit. The gain-ceiling setter
splits its argument across `0x3A18` and `0x3A19`. Passing `4` encodes
`0x0004`, below the table's `0x00F8`. Treating it as a gain boost
would be unjustified. These are compiled defaults. Read the registers
after initialization and frame-size selection to establish live values.

To reproduce the check, build the default viewer, use its `firmware.map`
to identify the `ov3660.c.obj` sections, then inspect `firmware.elf`
with `xtensa-esp32s3-elf-objdump -s` and `-d`. In the R14 rollback
build the default table starts at `0x3fc985b6`, `set_aec2` at
`0x420336c0` and `set_gainceiling` at `0x42033160`. Addresses can
change on rebuild. Espressif's [OV3660 settings](https://github.com/espressif/esp32-camera/blob/master/sensors/private_include/ov3660_settings.h)
and [sensor implementation](https://github.com/espressif/esp32-camera/blob/master/sensors/ov3660.c)
provide source context. The local binary determines the pinned behavior.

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

These are compile-time settings. Interrupt placement and bus load remain
unverified. R11 checks the DMA path in the linked memory trial build.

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

## R11 · 2026-12-22 · Resolution and framebuffer location

[Three cold boots](COLLECTION.md#resolution-and-framebuffer-trials) of
`camera-memory` v1 on the replacement GOOUUU v1.5 N16R8 / OV3660.
Use A as the fresh VGA control for B, then B as the QVGA control for C.
Same requested bench conditions as R10, TTL USB only, netbook, WPA2
channel 1 and moving timer. No video sent. Direct sensor JPEG 12,
20 MHz XCLK, one WHEN_EMPTY buffer. The logger reset each board boot
after USB enumeration. Each initialization returned ESP_OK and the first
nonempty frame confirmed dimensions and memory location.

| Trial | Boot | Private log under `.pio/runs/` | Netbook | Off / idle / active ms |
| --- | --- | --- | --- | --- |
| A VGA PSRAM | `52c00cbf` | `memory-1-vga-psram-oyno3sng` | mem01.jsonl | 60003 / 60004 / 60000 |
| B QVGA PSRAM | `cadd65ff` | `memory-2-qvga-psram-t4bq4spd` | mem02.jsonl | 60003 / 60003 / 60003 |
| C QVGA DRAM | `16db84fb` | `memory-3-qvga-dram-bhrktu6r` | mem03.jsonl | 60001 / 60002 / 60002 |

### Capture and allocation

| Trial | Fresh | FPS | Max gap ms | JPEG bytes min / mean / max | Active max wake ms core 0 / 1 | Active minimum free / largest internal bytes |
| --- | ---: | ---: | ---: | --- | --- | --- |
| A | 831 | 13.85 | 108.043 | 7418 / 7434 / 7450 | 13 / 12 | 240556 / 225268 |
| B | 832 | 13.87 | 108.053 | 2473 / 2485 / 2498 | 14 / 11 | 235584 / 225268 |
| C | 831 | 13.85 | 108.052 | 2495 / 2539 / 2566 | 13 / 11 | 222372 / 212980 |

Every active window had 13–14 fresh frames. Each boot had one stale
timestamp in its first active window and zero capture errors. All
three completed without a reset or reported allocation failure.

| Trial | Internal free before → after init | PSRAM free before → after | Largest DMA block before → after |
| --- | --- | --- | --- |
| A | 266288 → 246064 | 8369915 → 8308299 | 253940 → 237556 |
| B | 266272 → 246096 | 8369915 → 8354379 | 253940 → 237556 |
| C | 266284 → 230708 | 8369915 → 8369755 | 253940 → 221172 |

The SDK DMA maximum was 32,768 bytes throughout. Checked the linked
`camera-memory/firmware.elf` with `xtensa-esp32s3-elf-objdump -d` and
`-s`. In this build `cam_config` sets the flag at offset 81 when XCLK
equals 16 MHz (literal 0xff0bdc00 at 0x42002658 adds −16,000,000).
At 20 MHz the branch at 0x42031717 skips per-frame DMA descriptors.
All three use the separate DMA buffer path. The buffer pointer check
verifies where the returned JPEG resides. No bus traffic was measured.
A future 16 MHz trial may change both clock and driver behavior.

### Netbook evidence

Every file matched its serial boot, covered all phases and ended in done.
HTTP times in ms include successful replies only. All failures were
timeouts. Slow counts successful requests lasting at least one second.
No ping command errors occurred. Keep uncertain samples separate.
Wi-Fi association events were not independently logged.

| Trial | Phase | HTTP attempts | Timeouts | Slow | Median / p95 / max ms | Pings lost / sent | Loss % |
| --- | --- | ---: | ---: | ---: | --- | --- | ---: |
| A | off | 239 | 0 | 0 | 9.54 / 11.39 / 14.78 | 0 / 59 | 0.0 |
| A | idle | 136 | 9 | 5 | 107.11 / 764.41 / 1491.39 | 8 / 51 | 15.69 |
| A | active | 206 | 3 | 0 | 26.95 / 126.23 / 591.83 | 2 / 56 | 3.57 |
| A | transition | 4 | 0 | 0 | 22.81 / 41.17 / 41.17 | 0 / 1 | 0.0 |
| A | uncertain | 1 | 1 | 0 | — | 1 / 2 | 50.0 |
| B | off | 239 | 0 | 0 | 9.48 / 11.07 / 13.37 | 0 / 59 | 0.0 |
| B | idle | 82 | 7 | 2 | 161.5 / 784.15 / 1181.57 | 5 / 31 | 16.13 |
| B | active | 164 | 4 | 1 | 56.72 / 373.73 / 1831.14 | 3 / 47 | 6.38 |
| B | transition | 4 | 0 | 0 | 12.85 / 54.02 / 54.02 | 0 / 1 | 0.0 |
| B | uncertain | 14 | 14 | 0 | — | 11 / 21 | 52.38 |
| C | off | 239 | 0 | 0 | 9.62 / 11.66 / 13.72 | 0 / 59 | 0.0 |
| C | idle | 76 | 17 | 3 | 291.73 / 1307.7 / 1496.72 | 11 / 43 | 25.58 |
| C | active | 46 | 20 | 3 | 456.51 / 1162.03 / 1515.01 | 17 / 35 | 48.57 |
| C | transition | 3 | 0 | 1 | 17.31 / 1771.29 / 1771.29 | 0 / 0 | — |
| C | uncertain | 4 | 4 | 0 | — | 5 / 13 | 38.46 |

### Decision

All three passed the measured off checks and failed first in initialized
idle. All failed again during active capture. A → B cut mean JPEG size
by 67% with virtually unchanged frame cadence. B → C moved the buffer
into internal memory and reduced internal headroom. Active p95 rose
from 374 to 1162 ms with 20 timeouts in C. One boot per setting suffices
to reject these runs under the screening criteria. The fixed order and
run variability prevent attributing the worsening to DRAM itself.

Neither change resolved the stalls. No candidate advances to video.
For task 3.3 compare B with 16 MHz and check the DMA path again.
USB rollback verified viewer 0.4.1-r7, OV3660 JPEG 640×480 PASS,
channel 11 and the viewer URL. Streaming and power remain unqualified.

## R12 · 2026-12-22 · Clock and JPEG settings

[Five cold boots](COLLECTION.md#clock-and-jpeg-quality-trials) on the
replacement GOOUUU v1.5 N16R8 / OV3660 with `camera-memory` v2,
TTL USB only, netbook on WPA2 channel 1, one PSRAM buffer and WHEN_EMPTY.
Requested a fixed moving timer, placement and lighting. No video sent.
Compare within this session because B's mean frame size was 6,014 bytes
versus 2,485 in R11. Scene equivalence across sessions is uncertain.

- **Clock** — QVGA JPEG 12 at 20 MHz (B) versus 16 MHz (D).
- **Quality** — VGA 20 MHz at JPEG 12 (A), 15 (E15) and 20 (E20).
  The second step tests whether the smaller payload at 15 continues
  to shrink and whether that helps network response.

All five reported ESP_OK and reached done without a reset.
The driver returned the expected dimensions and PSRAM pointer on
the first nonempty buffer for B, A, E15 and E20. D returned none.

| Trial | Boot | USB log in `.pio/runs/` | Netbook | Off / idle / active ms |
| --- | --- | --- | --- | --- |
| B | 4f7a4469 | tuning-1-qvga-psram-ef1c8760 | tune01.jsonl | 60003 / 60003 / 60002 |
| D | b2138919 | tuning-2-qvga-16mhz-_2vk14fp | tune02.jsonl | 60004 / 60002 / 60000 |
| A | 71df0c8f | tuning-3-vga-psram-tre54be3 | tune03.jsonl | 60004 / 60004 / 60002 |
| E15 | 8201c007 | tuning-4-vga-jpeg15-rls7b6kx | tune04.jsonl | 60001 / 60000 / 60000 |
| E20 | 0002503f | tuning-5-vga-jpeg20-x9jtj6ri | tune05.jsonl | 60002 / 60000 / 60003 |

### Active capture

Each run has 60 one-second windows per phase. Wake and heap extrema
below cover active capture. JPEG lengths describe nonempty buffers with
advancing timestamps. No decoder checked image integrity or obstacle
detail. Those checks require image samples and remain pending.

| Trial | Fresh | FPS | Fresh per window | Max gap ms | JPEG bytes min / mean / max | Stale / errors | Max wake ms cores 0 / 1 | Min free / largest internal bytes |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| B | 832 | 13.866 | 13–14 | 108.033 | 5970 / 6014 / 6059 | 1 / 0 | 12 / 11 | 241944 / 229364 |
| D | 0 | 0.0 | 0–0 | 60000.0 | — | 0 / 12 | 13 / 11 | 257364 / 245748 |
| A | 826 | 13.766 | 13–14 | 136.699 | 16014 / 17168 / 17295 | 1 / 0 | 12 / 11 | 240856 / 229364 |
| E15 | 823 | 13.717 | 12–14 | 144.084 | 15477 / 15623 / 32984 | 1 / 0 | 13 / 11 | 230996 / 221172 |
| E20 | 73 | 1.217 | 0–4 | 10711.991 | 13154 / 46676 / 59352 | 1 / 1 | 13 / 11 | 241108 / 229364 |

**Clock and DMA.** The v2 linked ELF confirms the same clock-dependent
driver behavior as R11. In `cam_config`, XCLK plus the −16,000,000
literal at 0x4200267c controls the flag stored at 0x42031658.
At 16 MHz the branch at 0x42031807 falls through to per-frame DMA
descriptors at 0x42031823. At 20 MHz it skips them and uses separate
DMA storage. The largest DMA block stayed at 253,940 bytes across D
initialization and fell from 253,940 to 237,556 for B. D logged 12
capture errors across a full minute without fresh frames. Clock and
DMA effects cannot be separated here. No direct bus measurement or
specific driver failure diagnosis is available.

**Quality.** E15 reduced mean bytes by 9% relative to A while losing
0.05 FPS. The third active window had a 32,984-byte outlier. E20
reversed the size trend with reported buffers averaging 46,676 bytes,
24 empty windows, a 10.712 s maximum gap and a 3.236 s drain.
Treat these lengths as a diagnostic anomaly until JPEG boundaries
and decoding can be checked.

### Netbook evidence

Every file matched the expected boot and reached done with all phases
covered. HTTP timings include successful replies only. Slow counts
successful requests taking at least one second. Timeouts are included
in failures. Uncertain samples stay separate. Association changes
were not independently logged.

| Trial | Phase | HTTP | Failed / timeout / slow | Median / p95 / max ms | Pings lost / sent | Loss % | Ping errors |
| --- | --- | --- | --- | --- | --- | --- | --- |
| B | off | 239 | 0 / 0 / 0 | 9.58 / 12.64 / 101.83 | 0 / 59 | 0.0 | 0 |
| B | idle | 217 | 2 / 2 / 0 | 68.17 / 320.82 / 565.34 | 1 / 58 | 1.72 | 0 |
| B | active | 239 | 0 / 0 / 0 | 47.01 / 117.07 / 325.03 | 0 / 59 | 0.0 | 0 |
| B | transition | 3 | 0 / 0 / 0 | 24.06 / 28.81 / 28.81 | 0 / 1 | 0.0 | 0 |
| B | uncertain | 0 | 0 / 0 / 0 | — | 0 / 3 | 0.0 | 0 |
| D | off | 239 | 0 / 0 / 0 | 9.66 / 12.04 / 17.09 | 0 / 59 | 0.0 | 0 |
| D | idle | 64 | 22 / 22 / 0 | 187.48 / 763.75 / 897.86 | 17 / 39 | 43.59 | 0 |
| D | active | 178 | 7 / 7 / 2 | 117.9 / 307.7 / 1462.34 | 5 / 53 | 9.43 | 0 |
| D | transition | 5 | 0 / 0 / 0 | 128.26 / 216.03 / 216.03 | 0 / 0 | — | 0 |
| D | uncertain | 0 | 0 / 0 / 0 | — | 0 / 4 | 0.0 | 0 |
| A | off | 239 | 0 / 0 / 0 | 9.62 / 12.49 / 19.8 | 0 / 59 | 0.0 | 0 |
| A | idle | 145 | 8 / 8 / 2 | 175.52 / 506.76 / 1500.53 | 5 / 52 | 9.62 | 0 |
| A | active | 131 | 12 / 12 / 2 | 124.38 / 664.32 / 1651.87 | 8 / 47 | 17.02 | 0 |
| A | transition | 4 | 0 / 0 / 0 | 59.54 / 93.12 / 93.12 | 0 / 0 | — | 0 |
| A | uncertain | 1 | 1 / 1 / 0 | — | 1 / 6 | 16.67 | 0 |
| E15 | off | 239 | 0 / 0 / 0 | 9.77 / 12.59 / 19.25 | 0 / 59 | 0.0 | 0 |
| E15 | idle | 67 | 14 / 14 / 3 | 249.34 / 1361.9 / 1711.38 | 8 / 34 | 23.53 | 0 |
| E15 | active | 34 | 22 / 22 / 6 | 934.86 / 1664.69 / 1664.69 | 18 / 30 | 60.0 | 0 |
| E15 | transition | 3 | 0 / 0 / 1 | 111.49 / 1405.92 / 1405.92 | 0 / 0 | — | 0 |
| E15 | uncertain | 15 | 15 / 15 / 0 | — | 15 / 27 | 55.56 | 0 |
| E20 | off | 239 | 0 / 0 / 0 | 9.62 / 11.88 / 19.55 | 0 / 59 | 0.0 | 0 |
| E20 | idle | 100 | 9 / 9 / 2 | 197.5 / 940.93 / 1625.04 | 6 / 41 | 14.63 | 0 |
| E20 | active | 115 | 9 / 9 / 4 | 126.01 / 701.46 / 1941.47 | 8 / 42 | 19.05 | 0 |
| E20 | transition | 15 | 0 / 0 / 0 | 116.84 / 290.15 / 290.15 | 0 / 3 | 0.0 | 0 |
| E20 | uncertain | 9 | 9 / 9 / 0 | — | 6 / 15 | 40.0 | 0 |

### Decision

All five passed the measured off checks and first failed at initialized
idle. Active HTTP p95 rose from 117 to 308 ms in B → D while fresh
capture stopped. In A → E15 → E20 it was 664 → 1665 → 701 ms.
E15 lost 60% of active pings despite advancing frames every second.
The smaller average payload did not restore network reliability.
One cold boot per profile is enough to reject these runs for screening.
Fixed order and variability between boots limit causal conclusions.

**F deferred.** The [performance plan](PERFORMANCE_PLAN.md) calls for
stable operation before comparing one versus two WHEN_EMPTY buffers
and then two at LATEST. No profile met that prerequisite. R10 also
changed initialization and quality, so it cannot isolate buffer count.
No profile advances to video. Next, task 3.4 examines link loss,
available retry evidence, driver errors and runtime during stalls.
Viewer 0.4.1-r7 restored over TTL USB and verified by OV3660 VGA JPEG
PASS, channel 11 and viewer URL. Live FPV and power remain unqualified.

## R13 · 2026-12-22 · Link loss and task sampling

**Prior evidence.** Matched the 15 completed R09–R12 USB boots with
their netbook files, excluding the interrupted pair. Counts below pool
assigned observations across different settings. They describe recurrence,
not independent estimates of the effect of a particular setting.
All 15 boots exceeded the HTTP p95 limit in both idle and active phases.

| Phase | HTTP failures / attempts | Successful requests ≥1 s | Ping lost / sent |
| --- | --- | --- | --- |
| Off | 0 / 3585 | 0 | 0 / 885 |
| Idle | 193 / 1359 | 39 | 142 / 587 |
| Active | 144 / 1860 | 34 | 110 / 639 |

**New test.** [Link and capture pause](COLLECTION.md#link-and-capture-pause),
`camera-link` v1, boot `8cc39213`, private USB log
`.pio/runs/link-1-pause-4kbtff70`. Replacement GOOUUU v1.5 N16R8,
OV3660, TTL USB only, WPA2 channel 1, single netbook, same requested
placement and moving timer. Direct VGA JPEG 12 at 20 MHz with one
WHEN_EMPTY PSRAM buffer. No video sent. Compare initialized idle
and active with the following pause on the same boot. After the last
buffer return, cam_stop completed during a 37 ms drain. The sensor
remained initialized. Phase order is fixed.

### Board results

The pinned SDK disables full FreeRTOS runtime accounting. Sampled
interrupted task handles at 1 kHz per core. All named handles were found.
Each phase had 60 windows. One station was present at every sample,
zero disconnect events were recorded and the board reached done.
RSSI is the AP's reading of the client. Tick shares are percentages.

| Phase | Elapsed ms | RSSI min / median / max dBm | Idle task core 0 / 1 | Wi-Fi / TCP/IP / camera on core 0 | Max wake gap core 0 / 1 ms |
| --- | ---: | --- | --- | --- | --- |
| Off | 60002 | −57 / −51.5 / −47 | 96.05 / 98.33 | 2.122 / 1.768 / 0 | 12 / 11 |
| Idle | 60004 | −51 / −48 / −47 | 98.74 / 99.55 | 0.722 / 0.473 / 0.013 | 12 / 11 |
| Active | 60002 | −50 / −47 / −45 | 98.26 / 99.00 | 0.708 / 0.378 / 0.615 | 12 / 11 |
| Paused | 60004 | −48 / −47 / −43 | 99.40 / 99.87 | 0.408 / 0.145 / 0 | 11 / 11 |

All observed camera, Wi-Fi and TCP/IP task samples were on core 0.
Camera samples fell from 369 active to zero paused. Periodic sampling
can miss short work or align with periodic tasks. It cannot measure
interrupt duration, prove hardware inactivity or establish exact CPU time.

Capture yielded 595 fresh frames (9.92 FPS), one stale timestamp and
zero counted acquisition errors. Five windows in the first seven seconds
had no fresh frame. Maximum gap was 4,646.637 ms. Mean reported length
was 20,855 bytes and maximum 56,472. No explicit camera overflow or
driver error messages appeared in the retained USB logs. Error-level
logging can omit warnings. R12 reported acquisition failures in D and
E20, yet R11 had network failures with fresh frames every second.

### First netbook file (partial)

`link01.jsonl` matched 8cc39213 but ended at 210.064 s during the pause,
without a terminal response or any link rows. Keep the observed failures
and exclude this run from passes. For both tables the median, p95 and
maximum cover successful responses only. Slow means at least one second.
Uncertain samples remain separate.

| Phase | HTTP | Failed / timeouts / slow | Median / p95 / max ms | Lost / sent | Loss % | Ping errors |
| --- | --- | --- | --- | --- | --- | --- |
| off | 239 | 0 / 0 / 0 | 12.89 / 20.58 / 67.19 | 0 / 59 | 0.0 | 0 |
| idle | 68 | 19 / 19 / 1 | 289.07 / 876.36 / 1992.77 | 15 / 41 | 36.59 | 0 |
| active | 55 | 13 / 13 / 3 | 254.09 / 1124.56 / 1877.06 | 10 / 31 | 32.26 | 0 |
| paused | 18 | 9 / 9 / 1 | 62.64 / 1576.18 / 1576.18 | 6 / 14 | 42.86 | 0 |
| transition | 1 | 0 / 0 / 0 | 187.68 / 187.68 / 187.68 | 0 / 0 | — | 0 |
| uncertain | 13 | 13 / 13 / 0 | — | 12 / 19 | 63.16 | 0 |

### Repeat

`camera-link` v2 adds a waiting-page marker for automatic link sampling
and a 280 s netbook deadline with the updated collector. Boot
`055f382c` in `.pio/runs/link-1-pause-fr55ekd6` used the same firmware
settings and phase sequence. It reached done after a 72 ms drain and
the full pause. No resets, driver overflow messages or disconnect events.
One station was present in all 240 samples.

| Phase | Elapsed ms | RSSI min / median / max dBm | Idle task core 0 / 1 | Wi-Fi / TCP/IP / camera on core 0 | Max wake gap core 0 / 1 ms |
| --- | ---: | --- | --- | --- | --- |
| Off | 60000 | −55 / −53 / −51 | 95.73 / 98.34 | 2.322 / 1.885 / 0 | 14 / 11 |
| Idle | 60002 | −55 / −50 / −50 | 96.17 / 98.33 | 2.102 / 1.642 / 0.003 | 12 / 11 |
| Active | 60004 | −51 / −51 / −50 | 95.54 / 97.69 | 2.017 / 1.708 / 0.658 | 12 / 11 |
| Paused | 60001 | −67 / −50 / −50 | 96.54 / 98.52 | 1.953 / 1.457 / 0 | 13 / 11 |

Active capture produced 606 fresh frames (10.10 FPS), 1–14 per second,
one stale timestamp and no acquisition errors. Reported lengths ranged
from 17,552 to 56,512 bytes with a 21,840-byte mean. A 1,260.632 ms
maximum gap occurred despite fresh timestamps in each window. All
395 active camera samples occurred on core 0. None
appeared during pause.

`link02.jsonl` matched the repeat and reached done with full coverage.

| Phase | HTTP | Failed / timeouts / slow | Median / p95 / max ms | Lost / sent | Loss % | Ping errors |
| --- | --- | --- | --- | --- | --- | --- |
| off | 239 | 0 / 0 / 0 | 14.05 / 22.99 / 80.51 | 0 / 59 | 0.0 | 0 |
| idle | 238 | 0 / 0 / 0 | 38.67 / 106.38 / 227.75 | 0 / 60 | 0.0 | 0 |
| active | 239 | 0 / 0 / 0 | 32.94 / 78.39 / 155.09 | 0 / 59 | 0.0 | 0 |
| paused | 209 | 1 / 1 / 2 | 41.79 / 411.37 / 1511.26 | 2 / 57 | 3.51 | 0 |
| transition | 3 | 0 / 0 / 0 | 14.12 / 21.03 / 21.03 | 0 / 0 | — | 0 |
| uncertain | 0 | 0 / 0 / 0 | — | 0 / 4 | 0.0 | 0 |

| Phase | Client signal median dBm | Bracketed samples / intervals | Client TX packets / reported retries / failed |
| --- | ---: | --- | --- |
| Off | −49 | 59 / 58 | 2022 / 0 / 0 |
| Idle | −46 | 60 / 59 | 1760 / 0 / 0 |
| Active | −46 | 59 / 58 | 1746 / 0 / 0 |
| Paused | −46 | 59 / 58 | 1625 / 0 / 1 |

All 241 station reads succeeded. The retry counter stayed at zero.
Its driver coverage is unknown and AP retry counts are unavailable.
Roughly 33 seconds into pause both signal readings weakened, reaching
−67 dBm minima. Relative to the netbook start request, the HTTP timeout
began at 213.95 s and lost pings at 214.26 and 231.29 s. The client
TX failure count first advanced at 221.27 s. The teacher reported no
movement. The timing supports a link disturbance in this interval.
It cannot explain all stalls, especially the earlier boot's severe
loss with steady AP signal. The first file has no client retry evidence.

### Decision

The repeat passed active network thresholds and had fresh frames each
second. Idle p95 still exceeded 100 ms and the pause had loss and long
requests. The partial first run had failures even before pausing.
No remedy qualifies. Pausing does not reliably clear stalls and the
sensor remains powered. These tests cannot distinguish local interference,
sensor activity, power quality and short interrupt effects.

Stop before isolated affinity builds. Shared core placement is confirmed
by sampling, but high idle shares, bounded wake gaps, no logged overflow
and stalls with zero paused camera task samples argue against sustained
task contention. Revisit affinity if runtime or interrupt tracing shows
contention correlated with stalls. Keep cache settings unchanged.
Next assess task 3.5 against the repeat's slow capture and responsive
active network. To investigate the link further, compare repeated
fixed-position runs with capture paused versus sensor fully powered
down, recording both ends' signal and loss.

Restored the unmodified viewer 0.4.1-r7 after each trial and verified
OV3660 VGA JPEG PASS, channel 11 and viewer URL over USB. Streaming,
viewer acceptance and power qualification remain pending.

## R14 · 2026-12-22 · Bright and dim scenes

R13 captured only 10.10 FPS while the active network passed. Does
lower illumination lengthen intervals between fresh frames?
[Two cold boots](COLLECTION.md#bright-and-dim-comparison) of
`camera-light` v1 used the replacement GOOUUU v1.5 N16R8 / OV3660,
TTL USB only, one netbook on WPA2 channel 1 and a stopwatch video.
Direct VGA JPEG 12, 20 MHz XCLK, one PSRAM buffer and WHEN_EMPTY
stayed fixed. No exposure register changes or video transmission.

| Scene | Boot | USB log under `.pio/runs/` | Netbook | Off / idle / active ms |
| --- | --- | --- | --- | --- |
| Bright | `ebbaf88c` | `light-1-bright-qm_b87in` | bright.jsonl | 60002 / 60003 / 60000 |
| Dim | `10eac46b` | `light-2-dim-y5de6jfq` | dim.jsonl | 60001 / 60003 / 60003 |

### Capture

| Scene | Fresh | FPS | Intervals | Min / mean / max interval ms | Max gap ms | JPEG bytes min / mean / max | Max wake ms core 0 / 1 | Min free / largest internal bytes |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| Bright | 828 | 13.80 | 827 | 71.777 / 72.428 / 108.055 | 108.508 | 13544 / 13632 / 13704 | 12 / 12 | 236520 / 221172 |
| Dim | 767 | 12.78 | 766 | 71.816 / 78.196 / 288.215 | 288.215 | 14459 / 16326 / 56168 | 13 / 11 | 242064 / 233460 |

Both USB logs reached done with no reset. All 60 active windows on
each boot contained fresh frames. Each had one stale timestamp in the
first window and zero acquisition errors. The interval totals were
59,898,109 µs and 59,897,921 µs respectively. Counts exclude the
initial wait and open gaps at window boundaries.

The teacher turned off the room lights and dimmed the stopwatch
display between runs. These changes are combined in the dim condition.
Illuminance, integration time and gain were not measured.

Across the first 40 active windows, bright and dim produced 552 and
550 fresh frames with mean intervals of 72.43 and 72.63 ms. In the last
20, bright produced 276 at 72.43 ms and dim produced 217 at 92.29 ms.
Mean dim JPEG length rose from 14,828 to 20,121 bytes across the same
split. The split was chosen after inspecting the logs.

### Netbook results

Successful HTTP response times exclude failures. Slow counts successful
requests taking at least one second. Uncertain samples stay separate.
Association events were not independently logged.

| Scene | Phase | HTTP | Failed / timeouts / slow | Median / p95 / max ms | Lost / sent | Loss % | Ping errors |
| --- | --- | --- | --- | --- | --- | --- | --- |
| bright | off | 239 | 0 / 0 / 0 | 12.97 / 21.46 / 98.86 | 0 / 59 | 0.0 | 0 |
| bright | idle | 137 | 10 / 10 / 1 | 135.74 / 362.8 / 1128.51 | 7 / 47 | 14.89 | 0 |
| bright | active | 130 | 1 / 1 / 1 | 66.99 / 242.18 / 1648.28 | 1 / 34 | 2.94 | 0 |
| bright | transition | 3 | 0 / 0 / 0 | 22.84 / 27.06 / 27.06 | 0 / 0 | — | 0 |
| bright | uncertain | 14 | 14 / 14 / 0 | — / — / — | 8 / 19 | 42.11 | 0 |
| dim | off | 239 | 0 / 0 / 0 | 14.49 / 26.84 / 192.23 | 0 / 59 | 0.0 | 0 |
| dim | idle | 239 | 0 / 0 / 0 | 69.06 / 171.04 / 242.66 | 0 / 59 | 0.0 | 0 |
| dim | active | 239 | 0 / 0 / 0 | 50.09 / 143.39 / 195.6 | 0 / 59 | 0.0 | 0 |
| dim | transition | 3 | 0 / 0 / 0 | 20.55 / 52.9 / 52.9 | 0 / 0 | — | 0 |
| dim | uncertain | 0 | 0 / 0 / 0 | — / — / — | 0 / 4 | 0.0 | 0 |

### Decision

Both netbook files matched the USB boots and reached done with all
phases covered. Both passed the measured off checks and exceeded the
100 ms HTTP p95 limit in idle and active. Dim had no failed HTTP
requests or lost pings. For probes entirely within 161–180 seconds
of the netbook start request, approximately the last 20 active seconds,
all 76 dim HTTP probes succeeded (p95 149.65 ms) and all 19 pings
returned. The board and netbook clocks were not synchronized.

The dim run averaged 7.4% fewer fresh frames per second. The difference
was concentrated late in the run as JPEG lengths increased. A single
fixed-order pair with both room and display brightness changed cannot
attribute this to integration time. Bright capture stayed steady even
with network loss. Leave automatic exposure unchanged. Neither run
qualifies as a remedy. Task 4.1 should review the available VGA profiles
against the full screen before any channel 11 comparison.

Restored viewer 0.4.1-r7 over TTL USB. Verified OV3660 VGA JPEG PASS,
channel 11 and the viewer URL. Displayed FPS, live video delay and power
qualification remain open.

## VGA screening review

**2026-12-22 · Investigation task 4.1.** No VGA profile advanced to
three new cold boots or the channel 11 repeat. The
[design](../../openspec/changes/investigate-esp32-s3-camera-network-performance/design.md)
allows early stopping. Each complete channel 1 boot failed the
initialized idle requirement of HTTP p95 below 100 ms. No tested
profile passed all three phases even once.

### Evidence from R09–R14

Matched the USB logs in `.pio/runs/` to the netbook files by boot ID.
Reproduce each network summary with `python3 scripts/collect.py report <name>.jsonl`.
Included boots reached done on both sides with phase coverage and 60
serial windows each for off, idle and active. Excluded the interrupted
`pair02_partial` and the incomplete netbook record `link01`, plus four
QVGA trials. Each row represents one boot. Different configurations
and lighting conditions remain separate.

All camera-off phases had zero HTTP failures, slow replies and lost
pings. Idle and active cells give **p95 ms / HTTP failures / slow
successes / lost pings**. Percentiles cover successful replies only.
Slow means at least one second. R09–R14 retain denominators, uncertain
samples and additional diagnostic phases. Empty counts active windows
without fresh frames. Maximum gaps include open intervals.

| Name | Boot | Off p95 ms | Idle | Active | Empty | Max gap ms |
| --- | --- | ---: | --- | --- | ---: | ---: |
| bright | ebbaf88c | 21.46 | 362.80 / 10 / 1 / 7 | 242.18 / 1 / 1 / 1 | 0 | 108.508 |
| dim | 10eac46b | 26.84 | 171.04 / 0 / 0 / 0 | 143.39 / 0 / 0 / 0 | 0 | 288.215 |
| link02 | 055f382c | 22.99 | 106.38 / 0 / 0 / 0 | 78.39 / 0 / 0 / 0 | 0 | 1260.632 |
| mem01 | 52c00cbf | 11.39 | 764.41 / 9 / 5 / 8 | 126.23 / 3 / 0 / 2 | 0 | 108.043 |
| pair01 | 14967199 | 11.66 | 438.71 / 8 / 3 / 7 | 391.66 / 4 / 1 / 2 | 0 | 91.475 |
| pair02 | 892b7441 | 11.56 | 1846.63 / 26 / 3 / 23 | 1513.19 / 17 / 6 / 13 | 0 | 72.610 |
| pair03 | 67db3184 | 11.28 | 1958.56 / 19 / 4 / 12 | 1652.57 / 23 / 2 / 15 | 0 | 72.321 |
| pair04 | 4f042fb8 | 11.30 | 1611.46 / 10 / 2 / 7 | 359.96 / 2 / 2 / 2 | 0 | 101.536 |
| pair05 | 3ac8f539 | 11.06 | 1849.76 / 23 / 5 / 17 | 573.39 / 15 / 2 / 13 | 0 | 72.218 |
| pair06 | cfd958b0 | 12.76 | 408.07 / 5 / 2 / 4 | 122.36 / 0 / 0 / 0 | 0 | 72.220 |
| run01 | ec25f9a2 | 11.34 | 1598.13 / 14 / 3 / 11 | 1915.92 / 6 / 3 / 4 | 0 | 141.118 |
| tune03 | 71df0c8f | 12.49 | 506.76 / 8 / 2 / 5 | 664.32 / 12 / 2 / 8 | 0 | 136.699 |
| tune04 | 8201c007 | 12.59 | 1361.90 / 14 / 3 / 8 | 1664.69 / 22 / 6 / 18 | 0 | 144.084 |
| tune05 | 0002503f | 11.88 | 940.93 / 9 / 2 / 6 | 701.46 / 9 / 4 / 8 | 24 | 10711.991 |

### Decision

The closest result was R13 `link02` at VGA JPEG 12, 20 MHz, one PSRAM
buffer and WHEN_EMPTY. Its active phase passed with 78.39 ms p95,
no HTTP failures or slow replies, no ping loss and fresh frames in all
60 windows. Idle p95 was 106.38 ms. Its 1,260.632 ms frame gap also
shows how a visible delay could span parts of two populated windows.
The extra pause phase had a timeout and two lost pings. R14 `dim`
had no losses or failures but exceeded the p95 limit in idle and active.
The faster two-buffer R10 runs all failed both latency checks.

No board changes were made for this review. The channel 11 viewer
startup check after R14 establishes only that the restored build booted.
Channel 11 performance and live FPV acceptance remain unverified.

## Live VGA assessment

**2026-12-22 · Investigation task 4.2 · Blocked before streaming.**
No new video run or firmware change. The first recurring failure was
network response with the camera initialized and no frame consumer.
All 14 complete channel 1 VGA boots exceeded the 100 ms idle HTTP p95
target in the [screening review](#vga-screening-review). No setting
demonstrated repeatable responsiveness across cold boots and on channel 11.

The strongest active result, R13 boot `055f382c`, had 78.39 ms active
HTTP p95 and no active ping loss. Idle p95 was 106.38 ms. The
[earlier live tests](README.md#task-41-bench-notes) also recorded a
stalled reference stream at 20 MHz and incomplete frames at 10 MHz.
Those observations cannot supply a timed delivery comparison.

| Measurement | Available evidence | Missing from a 60-second moving VGA run |
| --- | --- | --- |
| Capture | R13 acquired 606 fresh frames in 60.004 s (10.10 FPS) with a 1.261 s maximum gap and no video traffic. | Fresh FPS, gaps and frame age while sending |
| Transmission | The diagnostic sent only probe responses. | Completed JPEG sends per second, payload bytes per second and per-frame write duration |
| Netbook display | Earlier observations describe intermittent motion. | Independently counted displayed updates per second, freeze count and longest freeze |
| Latency | HTTP probes timed small requests. | Glass-to-glass delay distribution and worst delay from a visible moving timer |

The missing measurements remain unknown. To resume, identify a VGA
profile with repeatable no-video results, recheck it on channel 11,
then use the [netbook procedure](PERFORMANCE_PLAN.md#4-verify-on-the-netbook)
to record capture, completed writes and displayed timer changes over the
same minute. Viewer acceptance and power qualification remain pending.

## Sender review

**2026-12-22 · Investigation task 4.3.** Keep the current sender.
The [performance plan](PERFORMANCE_PLAN.md#3-follow-the-failure) calls
for comparing a bounded latest-frame handoff when stalls occur only
during video writes. The [VGA screening review](#vga-screening-review)
shows failures even with no frame consumer. In R09 (`run01.jsonl`,
boot `ec25f9a2`), camera-off probes had zero timeouts and zero lost
pings. Initialized idle had 14 timeouts in 24 HTTP requests and lost
11 of 20 pings. Active capture without video also had six timeouts
in 11 requests. A handoff cannot address the idle failure.

[sendVideo](src/network.cpp) holds the single camera buffer while
[sendJpeg](include/mjpeg.h) writes the multipart header, JPEG and
trailer. It returns each acquired buffer once before continuing or
exiting on a failed send, then clears the streaming flag on exit.
The [native MJPEG test](test/test_mjpeg.cpp) passed for two successive
parts and simulated failure at each write. This checks formatting and
error propagation. Live disconnect recovery and frame age remain
unverified.

Slow writes could still add delay while streaming. Revisit the comparison
if matched no-video trials stay responsive and [live measurements](#live-vga-assessment)
isolate stalls to writes. Compare acquisition time, frame age, write
duration and copy overhead. Drop superseded pending frames, retain each
in-flight buffer through its final read and verify recovery on reconnect.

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
