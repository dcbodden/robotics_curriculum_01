# ESP32-S3 FPV camera baseline

**FPV streaming remains unqualified.** The [investigation handoff](EXPERIMENT_JOURNAL.md#return-to-the-fpv-baseline)
records the network failure before streaming, the [performance notes review](EXPERIMENT_JOURNAL.md#cameraperformancenotes-review)
and the [next sensor standby test](EXPERIMENT_JOURNAL.md#next-test).

## Clean build

Open this directory as its own PlatformIO project. At boot the firmware
checks memory, probes the camera and decodes one VGA JPEG. With valid
local credentials it then starts a standalone Wi-Fi access point. No board or rover hardware is needed to build.

From the repository root in a PlatformIO terminal, run

```sh
cd experiments/esp32-s3-fpv-camera-baseline
pio run -t clean
pio run
```

If the VS Code extension installed PlatformIO on Linux and `pio` is missing
from your shell, use `~/.platformio/penv/bin/pio` in its place. The first
build may download toolchains. Look for `SUCCESS` and
`.pio/build/goouuu-s3-n16r8/firmware.bin`.

The `goouuu-s3-n16r8` environment pins Espressif32 7.1.3. It uses the
generic `esp32-s3-devkitc-1` profile with a 16 MB partition table, quad
flash and octal PSRAM (`qio_opi`). The reference build uses PlatformIO
Core 6.2.0 and Arduino-ESP32 2.0.17. The PlatformIO banner retains the
base profile name `N8 (8 MB QD, No PSRAM)` even with these overrides.
Look for `16MB Flash` on the hardware line. Actual memory detection
requires the USB boot check in task 2.2.

## Local Wi-Fi settings

Firmware 0.4.1-r7 starts Wi-Fi only after the camera and credential checks
pass. It uses WPA2-PSK with CCMP on channel 11 and accepts one device.

Open `wifi.local.json` in this directory privately. On a fresh checkout,
create it from [wifi.example.json](wifi.example.json) if it is absent.
Keep the example blank. Edit only the local file.

```sh
cp -n wifi.example.json wifi.local.json
chmod 600 wifi.local.json
git check-ignore -v wifi.local.json
```

Use a distinct SSID (1–32 printable ASCII characters) and a unique
passphrase (8–63 printable ASCII characters). Both must contain a
non-space character. A password manager can generate the passphrase.
Do not reuse a school or home Wi-Fi password.

Rebuild after any edit. PlatformIO reads the file at build time. Keep
the local file, generated headers under `.pio/` and firmware images
private. Never force-add them to Git.

Missing or malformed settings produce a `SoftAP disabled` build message.
The camera check still runs. After a camera pass, look for
`FAIL stage=credentials` with a reason or
the SoftAP name and viewer URL. Neither prints the password.
Run `python3 test/test_credentials.py` to test the generator with temporary
files, including a missing file after a valid configuration.

## USB-only bench setup

1. Disconnect the camera board from the rover, including the external
   5 V supply. Leave the motor controller disconnected.
2. Run `pio device list`, connect one USB data cable to the camera board's
   right-hand `TTL` port and run the command again. Leave `OTG` unused.
3. Identify the newly appearing serial port before uploading. If no new
   port appears, check the cable and USB connection before proceeding.
4. For an optional serial check, replace `/dev/ttyUSB0` below with the
   identified port. Uploading replaces the firmware on that board.

```sh
pio run -t upload --upload-port /dev/ttyUSB0
pio device monitor --port /dev/ttyUSB0 --baud 115200
```

Press RST with the monitor open to repeat the startup check. For task 2.2
also record a USB cold boot. Save the complete log, including any driver
messages. The camera portion should look like this (JPEG size varies).

```text
firmware=esp32-s3-fpv-camera-baseline version=0.4.1-r7
flash_bytes=16777216 psram_bytes=8388608
sensor_pid=0x3660
frame=640x480 bytes=<measured size>
PASS camera=OV3660 jpeg=640x480
```

The camera uses a 20 MHz clock, JPEG quality setting 12 and one frame
buffer in PSRAM. The check validates JPEG markers, decodes the image in
blocks and counts the pixels. It returns the buffer before reporting the
result. A pass covers initial capture only. Image quality and streaming
still require viewer tests.

| Failure stage | What to check |
| --- | --- |
| `memory` | Compare both byte counts with the expected N16R8 values above. |
| `camera_init` | Save the driver error code. Check the candidate pin map and inspect the ribbon with power disconnected. |
| `sensor` | Compare the reported PID with 0x3660. Zero indicates no usable ID. |
| `capture` | The driver returned no frame. Check its preceding messages. |
| `jpeg` | Check frame dimensions, byte count and data pin order. A malformed or incomplete decode also fails here. |

## Offline netbook check

1. With the board on TTL USB power only, check serial at 115200 baud for
   the camera pass, the configured SSID, `auth=WPA2 max_stations=1` and
   `viewer=http://192.168.4.1/`. A network error blocks the URL announcement.
2. On the netbook, join the displayed network (default `Rover-FPV-01`)
   with the local passphrase. Use automatic IP assignment and stay
   connected if the netbook reports no internet. The camera provides
   the local network without a router.
3. Open [http://192.168.4.1/](http://192.168.4.1/) using HTTP. Expect
   **Rover FPV** and **Camera check passed. Video stopped.** The serial
   log should show `station=connected` and `HTTP GET /`.
4. Leave the netbook connected. Try joining from a second device with
   the correct passphrase. Confirm it cannot associate and refresh the
   page on the netbook. A second tab on the same machine does not test
   the device limit.
5. If the second device's credentials are uncertain, disconnect the
   netbook, verify the second device can join alone, then disconnect it
   and rejoin from the netbook. Record the outcomes without the passphrase.

### Task 3.2 bench record

The USB upload of 0.3.2 passed flash verification. At reset the OV3660
decoded an 8,413-byte VGA JPEG. Serial reported the following network
settings and one association.

```text
SoftAP ssid=Rover-FPV-01 auth=WPA2 max_stations=1
viewer=http://192.168.4.1/
station=connected
```

The host independently detected WPA2 on channel 6. The teacher confirmed
that the netbook loaded the offline page and the access point rejected
a second device while the netbook was connected. Serial also logged
`HTTP GET /`. The log does not establish the timing of that request
relative to the rejected connection.

## Live VGA video check

1. Stay on the camera network and reload [Rover FPV](http://192.168.4.1/).
   Press **Start video**. Move a marked card across the camera view and
   confirm the image follows it. The viewer requests one MJPEG stream
   with 640 × 480 JPEG frames at quality setting 12.
2. Press **Fullscreen** and check the card keeps its shape. Black bars
   on the sides of a widescreen display preserve the 4:3 image. Press
   **Esc** to exit fullscreen.
3. Leave the first view running. On the **same netbook**, open
   [a second stream request](http://192.168.4.1/stream?test=second)
   in a new tab. Expect HTTP 409 and **Stream already in use**.
   Move the card again and confirm the original view still updates.
   Serial should show `stream=busy status=409` followed by another
   `stream=sent frame=640x480` without a new start.
4. Close the viewer tab to end the stream. If a browser keeps a stale
   picture after losing Wi-Fi, reconnect and reload before testing again.

The viewer uses only files served by the board. Each request for video
has a distinct URL to prevent browser reuse. The public `/stream` endpoint on port 80
rejects competing requests while the video handler is active. The browser
follows a redirect to port 81 for the video data. This leaves the page
server available while the camera sends frames. The video server uses a
three-second socket send timeout and returns each buffer after sending
or aborting the frame.

### Task 4.1 bench notes

The first sender timed out before completing a VGA frame. The split
HTTP server build on channel 6 also showed a network problem at idle.
The teacher observed 25–3,000 ms ping times with the viewer closed.
In 0.4.1-r3 the HTTP servers ran on core 1. While multi-second pings
persisted, the board reported station RSSI between −52 and −40 dBm
and a maximum 50 ms gap for a 50 ms probe on core 0 over repeated
five-second windows. The probe measures local scheduling delay. It
cannot measure radio retries or browser latency.

The host saw seven networks on channel 6 and one on channel 11.
Moving the SoftAP to channel 11 in 0.4.1-r4 did not improve the
reported latency. Revision 0.4.1-r5 retains channel 11 and releases the
camera driver after the boot check. It initializes the driver again on
a video request and releases it when the stream ends.

In the diagnostic builds r5 and r6, the serial probe reported five-second
windows. It samples the TCP/IP and viewer HTTP queues every 500 ms.
`tcpip_max_ms` and `http_max_ms` describe the largest observed delay
for each callback, including the age of pending samples. Compare these
with concurrent pings. They do not include the wireless round trip.

On 0.4.1-r5, the netbook still reported multi-second pings with the
camera driver idle. The board's five-second windows showed 50–51 ms
between 50 ms probe wakeups, 0 ms TCP/IP queue delay at millisecond
resolution and 1 ms viewer HTTP queue delay. These samples give no
evidence of prolonged stalls in those tasks. On driver shutdown the SDK
reported `gdma_disconnect(299): no peripheral is connected to the channel`
although the deinitialization call returned success.

The phone also had trouble reaching the viewer as the sole client.
Revision 0.4.1-r6 restores the original camera lifecycle, keeps the
queue probes and tests an 8.5 dBm transmit limit on channel 11.
Multi-second pings persisted at that setting.

### Reference comparison

Revision 0.4.1-r7 uses Espressif’s [Arduino WiFiAccessPoint example](https://github.com/espressif/arduino-esp32/blob/2.0.17/libraries/WiFi/examples/WiFiAccessPoint/WiFiAccessPoint.ino)
for AP startup. It restores the default transmit limit and removes the
temporary scheduling probes. The board checks AP-only mode, WPA2-PSK,
CCMP, the address and the single-device limit before reporting the URL.
The [Arduino Wi-Fi initialization](https://github.com/espressif/arduino-esp32/blob/2.0.17/libraries/WiFi/src/WiFiGeneric.cpp)
and [SoftAP setup](https://github.com/espressif/arduino-esp32/blob/2.0.17/libraries/WiFi/src/WiFiAP.cpp)
handle buffers and beacon timing.

Espressif’s [CameraWebServer](https://github.com/espressif/arduino-esp32/tree/2.0.17/libraries/ESP32/examples/Camera/CameraWebServer)
uses separate HTTP servers for the page and MJPEG. Its sketch joins
an existing network. The rover keeps the standalone AP and the bench
VGA settings. A slow ping before Start video is independent of MJPEG
delivery. Check network responsiveness separately from frame rate.

### Isolated reference builds

The netbook still reported multi-second pings with r7. Use these
independent PlatformIO targets to separate Wi-Fi from camera behavior.
Both use the local credentials, channel 1 and one station. Keep the same
client, physical placement and USB supply. Reconnect after each upload,
then record ping times and page behavior at `http://192.168.4.1/`.

| Environment | What runs |
| --- | --- |
| `reference-ap` | Adapted WiFiAccessPoint sketch with a small text response in place of the LED controls. No camera initialization. Expect `Rover reference AP - camera off`. |
| `reference-camera` | The installed CameraWebServer example's own HTTP handlers and UI. Uses the S3-EYE pin map, local SoftAP, OV3660 and VGA, two PSRAM buffers, quality 10 and no face processing. Select **Start Stream**. |
| `reference-camera-10mhz` | Same reference server and camera settings, changing only XCLK from 20 MHz to 10 MHz as in [Freenove's video example](https://github.com/Freenove/Freenove_ESP32_S3_WROOM_Board/blob/main/C/Sketches/Sketch_07.2_As_VideoWebServer/Sketch_07.2_As_VideoWebServer.ino). |
| `goouuu-s3-n16r8` | The default rover viewer with the competing-request check. |

Build with `pio run -e reference-ap` or `pio run -e reference-camera`.
To upload, add `-t upload --upload-port /dev/ttyUSB0` after checking
the serial port. Use the default environment to restore the rover
firmware. The reference UI and stream are diagnostic only. Verify the
fullscreen and competing-request requirements on the rover viewer.

The teacher measured **1–3 ms** pings with `reference-ap`. With
`reference-camera` on the same channel, idle pings were typically tens
to hundreds of milliseconds and occasionally exceeded 1,000 ms. The two
builds change both camera initialization and HTTP implementation. This
comparison alone cannot identify which change caused the delay.
The reference page loaded at 20 MHz, but the stream stalled. To bypass
the reference controls, close the previous video and open
[the direct reference stream](http://192.168.4.1:81/stream).

The 10 MHz reference booted and handled a stream request. The serial
log showed `Send frame failed` about 13 seconds after the stream handler
started. This also occurs when a viewer closes the socket. The example
tried to operate its optional flash LED on uninitialized LEDC channel 2.
Camera XCLK uses channel 0. The teacher observed high ping times,
unreliable motion and incomplete frames at 10 MHz. Neither log entry
establishes the cause.

### Camera initialization comparison

Upload `reference-camera-probe` using the same USB procedure. Close old
viewer tabs and open [the timing page](http://192.168.4.1/) once in a
foreground tab. It times ten small HTTP requests before and ten after
starting the 20 MHz reference camera. The same WiFiServer and association
remain active throughout. The camera can capture into its two buffers
but the test sends no images. Reset the board before repeating.

Compare the browser's HTTP times with concurrent pings. Serial
`gap_ms` gives the largest interval observed between wakeups of
low-priority tasks on cores 0 and 1 since the previous sample. The
requested interval is 10 ms. This detects long scheduling gaps but
does not measure individual interrupt durations or Wi-Fi retries.

The first netbook run produced the following HTTP response times.

| State | Samples (ms) | Median (ms) | Over 1 s | Largest core 0 / 1 gap (ms) |
| --- | --- | ---: | ---: | --- |
| Before camera initialization | 119, 20, 23, 17, 18, 17, 20, 21, 19, 22 | 20 | 0/10 | 16 / 11 |
| Camera on, no video sent | 6402, 25, 9061, 1457, 58, 74, 76, 23, 91, 2963 | 83.5 | 4/10 | 11 / 11 |

The spikes occurred with no MJPEG traffic. Neither scheduling probe
showed a comparable pause. The test does not distinguish sensor activity,
frame capture, power integrity and wireless interference.

Version 2 adds ten requests while the application holds both camera
buffers and ten after releasing them. The sensor stays configured.
Holding the buffers prevents their reuse for new images without
guaranteeing that every peripheral interrupt stops.

The second run logged all 40 requests and both buffer transitions. The
HTTP times come from the netbook photo `1000014433.jpg`. The last column
comes from the board's serial log.

| State | HTTP samples (ms) | Median (ms) | Maximum (ms) | Over 1 s | Largest core 0 / 1 gap (ms) |
| --- | --- | ---: | ---: | ---: | --- |
| Camera off | 83, 19, 17, 18, 20, 19, 17, 18, 26, 20 | 19 | 83 | 0/10 | 16 / 10 |
| Camera on | 22, 50, 6799, 1559, 62, 33, 50, 45, 96, 34 | 50 | 6,799 | 2/10 | 12 / 11 |
| Both buffers held | 41, 30, 63, 30, 32, 113, 27, 1405, 1921, 37 | 39 | 1,921 | 2/10 | 11 / 11 |
| Buffers released | 920, 63, 35, 33, 696, 22, 3537, 5490, 75, 108 | 91.5 | 5,490 | 2/10 | 11 / 11 |

Holding both buffers reduced the worst observed delay, but two requests
still exceeded one second in each camera-on phase. With ten samples per
phase in a fixed order, the apparent improvement needs replication.
Buffer reuse was unnecessary for stalls to occur. Neither core showed a
scheduling gap on the scale of the stalls. Short interrupt activity and
delays within the Wi-Fi path remain possible.

### Replacement board comparison

The replacement had a different chip ID and the same ESP32-S3 revision
v0.2, 16 MB flash and 8 MB PSRAM. The bench test reused the original
version 2 diagnostic binary, bootloader and partition layout. It ran on
channel 1 with a 20 MHz camera clock. The replacement initialized the
OV3660 and logged all 40 requests and both buffer transitions.

| Phase | Original maximum core 0 / 1 gap (ms) | Replacement maximum core 0 / 1 gap (ms) |
| --- | ---: | ---: |
| Camera off | 16 / 10 | 11 / 10 |
| Camera on | 12 / 11 | 11 / 11 |
| Both buffers held | 11 / 11 | 12 / 10 |
| Buffers released | 11 / 11 | 12 / 11 |

The gaps above measure local task scheduling. The netbook photo
`1000014434.jpg` shows these HTTP round trips for the replacement.

| State | HTTP samples (ms) | Median (ms) | Maximum (ms) | Over 1 s |
| --- | --- | ---: | ---: | ---: |
| Camera off | 127, 17, 18, 18, 16, 20, 21, 20, 17, 21 | 19 | 127 | 0/10 |
| Camera on | 20, 72, 80, 137, 30, 6323, 131, 91, 182, 2675 | 111 | 6,323 | 2/10 |
| Both buffers held | 7675, 182, 64, 203, 25, 126, 41, 137, 187, 208 | 159.5 | 7,675 | 1/10 |
| Buffers released | 2314, 278, 3481, 16, 90, 6905, 65, 117, 3500, 31 | 197.5 | 6,905 | 4/10 |

Both boards had a 19 ms median before camera initialization. Afterward,
6 of 30 requests on the original and 7 of 30 on the replacement took
over a second without video traffic. The replacement's longest stall
occurred with both buffers held. The apparent benefit of holding buffers
did not repeat. The swap makes a fault unique to the original board less
likely. These short runs cannot establish which board performs better.

Trying several USB cable and supply combinations produced no reported
improvement. This weakens the case for a single bad cable or supply.
The board's local supply rails were not measured in this test.

With the shipping foam removed, the replacement board still showed
multi-second HTTP delays in the version 2 test. One request took about
22 seconds. The phase and remaining samples were not reported. The
stalls can occur without the foam.

### Camera clock isolation

The separate `reference-camera-clock` target drives GPIO 15 with the
LEDC peripheral. It starts low, then alternates 20 MHz and low twice.
It leaves the sensor attached and skips camera driver initialization,
sensor configuration and frame capture. Start from a fresh power cycle
to avoid carrying over sensor settings from the previous firmware.

Connect one netbook to the same AP and open <http://192.168.4.1/> once.
Keep the tab in front until all five rows appear. Each row measures ten
HTTP requests. The clock transitions and 1.5 s settling periods are
outside the samples. Reset if interrupted.

If stalls follow both clock-on periods and clear when the clock stops,
the capture driver is unnecessary to reproduce them. The sensor can
still respond to the clock. If all rows stay fast, the next comparison
is with the initialized sensor and capture peripheral. A clean clock
test alone cannot identify an interrupt problem.

On the replacement board, only the first request in the initial
clock-off row exceeded 30 ms. All 20 clock-on requests and the other
29 clock-off requests finished within 30 ms. The clock alone did not
reproduce the stalls in this run. Exact sample values were not recorded.

### Capture pause comparison

The `reference-camera-capture` target adds a Paused row between Both
held and Released in the version 2 test. Open the root page once after
reset. Keep both buffers checked out across the two middle rows so
that the sensor configuration and buffer ownership stay the same.
The firmware calls the bundled driver's internal `cam_stop()` to
disable VSYNC interrupts and stop capture for Paused. It then returns
the buffers, calls `cam_start()` and checks for a new frame before
sampling Released. These internal hooks are specific to the diagnostic
build. Reset after an interrupted run.

Compare Both held with Paused. Recovery during Paused followed by
renewed stalls after release would implicate the capture path. This
test cannot distinguish interrupt handling from other capture activity.
Continued stalls during Paused would warrant checking the configured
sensor's output and the wireless link.

The netbook photo `1000014435.jpg` shows a completed run of
`reference-camera-capture` version 1 without video traffic.

| State | HTTP samples (ms) | Median (ms) | Maximum (ms) | Over 1 s |
| --- | --- | ---: | ---: | ---: |
| Camera off | 80, 20, 22, 20, 22, 23, 21, 23, 20, 46 | 22 | 80 | 0/10 |
| Camera on | 1915, 2189, 555, 173, 5330, 209, 3193, 3948, 6516, 265 | 2,052 | 6,516 | 6/10 |
| Both held | 7652, 31640, 42360, 366, 291, 11095, 156, 3674, 6106, 7733 | 6,879 | 42,360 | 7/10 |
| Paused | 35, 8502, 26, 36, 38, 919, 621, 41, 28, 49 | 39.5 | 8,502 | 1/10 |
| Released | 51, 34, 31, 48, 29, 48, 33, 34, 39, 29 | 34 | 51 | 0/10 |

The serial monitor counted 29 requests before a reset and 21 after it,
then reached its 50-request limit. It missed the pause and restart.
Reaching Released in the browser indicates that the firmware obtained
a frame after restart. The ten fast requests after restart do not
establish sustained capture or identify the cause of the earlier stalls.
Repeat with a longer post-restart interval and check advancing frame
timestamps alongside HTTP timing.

## Board-timed diagnostic

For a measured run follow the [netbook and serial collection procedure](COLLECTION.md).
The collector sends the start request. Use the browser button only for a
separate manual check.

The opt-in `camera-diagnostics` target shares the viewer's
[camera configuration](include/camera_config.h) and sends no images.
Follow [local Wi-Fi settings](#local-wi-fi-settings) and the
[USB-only setup](#usb-only-bench-setup). From the experiment directory,
substitute the verified TTL serial port before uploading.

```sh
pio run -e camera-diagnostics
pio run -e camera-diagnostics -t upload --upload-port /dev/ttyUSB0
pio device monitor --port /dev/ttyUSB0 --baud 115200
```

At 115200 baud look for `firmware=camera-diagnostics version=2` with a
new boot ID and a matching `phase=waiting` line. Missing or invalid
credentials produce `FAIL stage=credentials` before AP startup. A bench
startup failure also leaves the radio off. Never include the local
configuration or generated header in a report.

Join the channel 1 WPA2 AP with one netbook. GET `/` at
<http://192.168.4.1/> shows the boot ID and phase. **Start test** sends
an empty POST to `/start`. Only the first start per boot is accepted.
GET `/probe` reads status without starting or advancing a phase.
Reloading the status page is optional.

| Serial phase | Board behavior |
| --- | --- |
| `off` | Wait 60 seconds with the camera uninitialized. |
| `initializing` | Start the camera worker and check OV3660 identity. |
| `idle` | Wait 60 seconds with the driver initialized and no application frame requests. |
| `active` | For 60 seconds the core 1 worker acquires and returns JPEGs, yielding between calls. |
| `draining` | Allow an outstanding frame request to finish and return its buffer. |
| `done` | Phase sequence ended. The driver remains initialized. |
| `failed` | Record the preceding phase and any errors. Reset before retrying. |

Initialization and draining each have a 10-second timeout. Keep the log
through the terminal phase. Reset to repeat, assigning a separate journal
record to each boot. Completion alone gives no evidence of frame freshness.
See [viewer rollback](EXPERIMENT_JOURNAL.md#upload-and-restore-the-default-viewer).

### Reading one-second summaries

During off, idle and active phases, look for `window_ms=` on serial.
Group lines by boot ID and phase. The board uses phase-relative deadlines.
A late report covers the actual elapsed window and skips missed deadlines.
Keep the longer interval visible when evaluating continuity.

| Fields | Meaning |
| --- | --- |
| `ms`, `elapsed_ms`, `window_ms` | Board uptime, phase elapsed time and measured interval in milliseconds. |
| `fresh`, `stale`, `errors` | Advancing camera timestamps, queued pre-phase or nonadvancing timestamps, and missing or empty captures. |
| `fps` | Fresh captures × 1,000 divided by window milliseconds. No video is transmitted. |
| `jpeg_bytes`, `min_bytes`, `max_bytes` | Total and range for fresh frames only. All three are zero when there are none. |
| `max_gap_us` | Largest gap in camera timestamps, including the open interval to report time. Starts at active phase entry and spans windows without fresh frames. |
| `core0_ms`, `core1_ms` | Largest completed wake interval per core for a low-priority task sleeping 10 ms. Zero means no wake observed. These probes cannot measure individual interrupts. |
| `free_internal`, `largest_internal` | Free and largest contiguous internal byte-addressable heap in bytes at reporting time. Excludes external PSRAM. |

Off and idle have no application capture requests, so capture fields are
zero by design. The worker copies only timestamp and length and returns
each acquired buffer before updating statistics. Results arriving during
drain are released and excluded. Preserve camera driver messages alongside
the summaries. A null return counts as one error even if the driver
logged several warnings.

Run the host tests without hardware or real credentials.

```sh
mkdir -p .pio
python3 test/test_credentials.py
g++ -std=c++11 -Wall -Wextra -Werror -Iinclude test/test_diagnostic_run.cpp -o .pio/test_diagnostic_run
.pio/test_diagnostic_run
g++ -std=c++11 -Wall -Wextra -Werror -Iinclude test/test_diagnostic_metrics.cpp -o .pio/test_diagnostic_metrics
.pio/test_diagnostic_metrics
```

### Host framing test

From the project directory, check multipart boundaries, binary JPEG
lengths and interrupted writes with the following commands.

```sh
mkdir -p .pio
g++ -std=c++11 -Wall -Wextra -Werror -Iinclude test/test_mjpeg.cpp -o .pio/test_mjpeg
.pio/test_mjpeg
```

## Simulated startup tests

From this project directory on a computer with g++, run

```sh
mkdir -p .pio
g++ -std=c++11 -Wall -Wextra -Werror -Iinclude test/test_bringup.cpp -o .pio/test_bringup
.pio/test_bringup
```

The test substitutes a simulated board and decoder result. It checks
the serial messages, startup decision and buffer returns for one success
and ten failures. The actual driver and decoder run on the ESP32-S3.

## Hardware identification

The teacher identified the bench board as a **GOOUUU ESP32-S3-CAM v1.5**.
Use the [project reference image](../../syllabus-and-teacher-materials/Explorations/camera_module.png)
with the lens facing you and the USB connectors at the bottom. The
[rover hardware record](../../syllabus-and-teacher-materials/Explorations/RoverPowerHardwareRecord.md)
lists the expected memory and camera.

| Feature | Project reference image | Bench evidence |
| --- | --- | --- |
| Board | `ESP32-S3-CAM` on the front. The reverse has a microSD slot. | Manufacturer and revision supplied by the teacher. The image alone does not establish v1.5. |
| Module | Camera obscures the full shield marking. | The teacher confirmed `ESP32-S3-N16R8` on the board. Expect 16 MB flash and 8 MB PSRAM. |
| Sensor | Flex cable reads `OV3660`. | The teacher confirmed `OV3660` on the installed ribbon. |
| USB-C | Left `OTG` beside RST, right `TTL` beside BOOT. | The TTL port enumerated as `/dev/ttyUSB0` on the bench host. OTG remains untested. |

## Camera GPIO map tested at VGA

The [GOOUUU v1.5 wiring record](https://github.com/shiuhou/xiao-an-robot/blob/main/hardware/wiring/esp32_pinout.md)
and Espressif’s [CAMERA_MODEL_ESP32S3_EYE definitions](https://github.com/espressif/arduino-esp32/blob/master/libraries/ESP32/examples/Camera/CameraWebServer/camera_pins.h)
agree on every signal below. The [GOOUUU board overview](https://github.com/profharris/GOOUUU_ESP32-S3-CAM)
also identifies this mapping and the N16R8 configuration. The v1.5 wiring
record uses an OV2640. The USB test below confirmed capture and JPEG
decoding with the installed OV3660. These are onboard ribbon connections.
No camera jumpers are needed.

| Camera signal | ESP32-S3 GPIO |
| --- | --- |
| XCLK | 15 |
| SIOD / SDA | 4 |
| SIOC / SCL | 5 |
| D0 through D7 (Y2 through Y9), in order | 11, 9, 8, 10, 12, 18, 17, 16 |
| VSYNC | 6 |
| HREF | 7 |
| PCLK | 13 |
| PWDN and RESET | Both unassigned (`-1`) |

## Task 2.2 bench record

The teacher confirmed USB-only power with the rover disconnected.
The chip probe identified an ESP32-S3 revision v0.2 with 16 MB quad
flash and 8 MB PSRAM. PlatformIO verified the upload on the TTL port.

The 115200-baud reset log after upload showed the expected N16R8
capacities and OV3660 sensor ID.

```text
firmware=esp32-s3-fpv-camera-baseline version=0.2.1
flash_bytes=16777216 psram_bytes=8388608
sensor_pid=0x3660
frame=640x480 bytes=7906
PASS camera=OV3660 jpeg=640x480
```

After USB removal and reconnection, the serial port became readable
after the firmware and memory lines. The cold boot produced the following
output without a manual reset.

```text
sensor_pid=0x3660
frame=640x480 bytes=8043
PASS camera=OV3660 jpeg=640x480
```

Both runs passed the VGA decode check. Visual inspection, streaming and
rover power measurements remain separate tests.
