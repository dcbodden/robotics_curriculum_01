# Design

## Context

The rover uses a separate Bluetooth ESP32-WROOM for motor control. The existing FPV template targets WROOM and OV7670. The [hardware record](../../../syllabus-and-teacher-materials/Explorations/RoverPowerHardwareRecord.md) and teacher identification point to a GOOUUU v1.5 with expected 16 MB flash, 8 MB PSRAM and OV3660. Board markings and runtime detection still need confirmation.

## Goals / Non-Goals

**Goals**

Make boot, association, idle and video independently observable. Let the student choose a profile using the actual netbook and repeat it without a serial connection.

**Non-goals**

LAN mode, internet access, recording, motor commands, mobile driving and electrical qualification are outside this experiment.

## Decisions

### Verify the camera independently

Use a dedicated Arduino-ESP32 PlatformIO environment with recorded versions and [Espressif camera support](https://github.com/espressif/esp32-camera). Verify the USB port and board configuration before upload. Compare the [reported v1.5 map](https://github.com/shiuhou/xiao-an-robot/blob/main/hardware/wiring/esp32_pinout.md) with the [ESP32-S3-EYE definitions](https://github.com/espressif/arduino-esp32/blob/master/libraries/ESP32/examples/Camera/CameraWebServer/camera_pins.h). The reference uses an OV2640. Treat the map as provisional and check sensor identity, memory and a decoded image before benchmarking. Resolve mismatches before claiming the target passed.

### Keep one direct link

Use a locally configured SSID and ignored passphrase file with a tracked example. Limit association to one device, serve the viewer at a fixed address and print the URL. SoftAP avoids router setup and client isolation on school networks. HTTP relies on Wi-Fi access control. Keep the passphrase private and use a bench test scene.

### Keep controls responsive

Use sensor JPEG capture and a browser image element to minimize netbook processing. Serve controls independently of the long-running stream. Bound write time, release buffers on every exit and discard stale frames when the viewer falls behind. Validate settings, stop transmission before reconfiguration, then resume if previously active. Report actual settings and reject invalid input. Start in connected idle once the viewer joins, with camera initialized and no stream until Start. Document whether capture continues internally at idle.

### Measure what reaches the viewer

Begin at VGA without an artificial FPS cap. Hold quality, buffering and radio settings constant during the first sweep. Use the same moving target and marked obstacles at fixed distances. Record browser, netbook, lighting and distance to the AP.

- Divide completed frames and JPEG payload bytes by elapsed time for TX FPS and bytes per second. Divide bytes by completed frames for average JPEG size when frames were sent.
- Film the netbook showing a changing stopwatch at a known, sufficiently high recording rate. Count distinct displayed updates over a timed sample. Photograph the source timer and its displayed image together repeatedly to estimate latency. Report sampling limits, median and worst observed delay.
- Record CPU utilization, pauses, cropping and smallest identifiable obstacle. Mark unavailable evidence explicitly. Repeat on a faster viewer if needed to investigate a bottleneck.

Use 15 displayed FPS and latency below 200 ms as exploratory targets. Document deviations and prioritize fresh images with enough detail over pixel count. Retest any quality changes separately. Run the stability and reconnect checks before publishing a profile.

### Hand off a reproducible load

Record the build identifier, settings, test scene, time window and browser steps in BENCHMARKS.md. Use the same profile for [power tasks 6.2 and 6.3](../add-rover-power-architecture/tasks.md), including a comparison of video continuity during Bluetooth and bounded motor operation. Capture separate idle states before streaming. USB bench results provide no current or voltage readings for the rover budget. Leave regulator setup, input verification and USB removal to the existing Phase 2 procedure.

## Risks / Trade-offs

- MJPEG bandwidth and decode load grow with scene detail → record payload rate and compare motion at fixed quality.
- A netbook may leave a network without internet → document how to stay associated and repeat the reconnect test.
- A frozen image may look live → use a moving reference and record stalls even when average FPS looks healthy.
- Streaming may prevent controls from responding → test stop, abrupt disconnect and a competing request under load.
