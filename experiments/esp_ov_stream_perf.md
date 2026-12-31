# ESP32 OV camera streaming performance

## Bench evidence

| Board | Reproducible starting point | Outstanding |
| --- | --- | --- |
| Aideepen ESP32-CAM with MB USB carrier, classic ESP32, OV2640 | Native viewer 0.1.3. QVGA (320×240), 20 MHz XCLK paused during sends, one discarded frame after each restart. USB counted 1,298 fresh completed sends in 117.205 s (11.1 transmitted FPS), with no send errors. The teacher found motion usable and visibly smoother than VGA. | Displayed FPS, repeat with the added capacitors, UI checks and post-stop ping. VGA 0.1.2 looked better than the first gated trial but delivered about 5.6 FPS. [Bench record](esp32-cam-mb-fpv-idf/BENCH.md) |
| GOOUUU ESP32-S3-CAM v1.5 **N16R8**, OV3660 | Camera off delivered 600 fixed VGA JPEGs in 60 s over native HTTP. The ping sample reported zero loss, with uncertain coverage of the full minute. Camera initialized with streaming stopped produced 78% ping loss on a separate trial. Live reference video froze. | Whether clock, sensor bus activity, power or driver behavior drives the failure. The module was confirmed as N16R8 (16 MB flash, 8 MB PSRAM). Verify markings before using this profile on a different revision. [Reference results](esp32-s3-fpv-camera-idf/reference/RESULTS.md) |

## Firmware settings

| Setting | Aideepen OV2640 | GOOUUU OV3660 |
| --- | --- | --- |
| XCLK | GPIO0, LEDC. Preserve gated 20 MHz QVGA as the control. Continuous 20 and 16 MHz profiles are built and awaiting bench data. Try 10 MHz if justified by the 16 MHz result. | GPIO15, LCD_CAM. Use the pinned reference's requested 20 MHz as the diagnostic starting point. Compare clock off/on in one AP session, then try continuous 16 or 10 MHz. Verify actual XCLK independently of PCLK and log the divider. A driver estimate of PCLK is a different quantity. |
| Pad drive | Read the existing GPIO0 setting. Use drive levels 0 through 3 as valid options and start with the existing setting versus level 0. | Same API on GPIO15. Read back after LCD_CAM pin routing and after each clock reroute. |
| Frame path | QVGA, sensor JPEG quality 12, one PSRAM frame buffer, `CAMERA_GRAB_WHEN_EMPTY`. Keep the gated warm-up frame. | Match QVGA and JPEG settings for transport comparisons. Keep the reference's VGA profile for reproducing earlier results. Start with direct PSRAM DMA off and test it as a separate S3-only variable. |
| Network | Start the SoftAP and page before camera initialization. Use channel 11 as the control, WPA2, one client and the same scene, placement and power setup for each pair. | Same. Verify camera-off HTTP, fixed JPEG and camera-on/no-stream separately before treating live transport comparisons as informative. |

Use `gpio_set_drive_capability()` with `GPIO_DRIVE_CAP_0` (weakest) through `GPIO_DRIVE_CAP_3` (strongest). Record `gpio_get_drive_capability()` after camera initialization and any resume that reconfigures the pin. Lower drive can reduce edge-induced ringing and emissions and can also reduce timing margin at the sensor. Clock frequency and drive strength are independent. On the S3, verify physical clock stop and recovery for the pinned driver before adopting gating. The two SoCs need different clock backends. [ESP32 GPIO](https://docs.espressif.com/projects/esp-idf/en/latest/esp32/api-reference/peripherals/gpio.html), [ESP32-S3 GPIO](https://docs.espressif.com/projects/esp-idf/en/latest/esp32s3/api-reference/peripherals/gpio.html), [camera driver](https://github.com/espressif/esp32-camera), [S3 XCLK issue](https://github.com/espressif/esp32-camera/issues/869).

Slower XCLK can shift emissions and reduce switching activity, but sensor dividers, exposure and capture timing can reduce FPS or change image quality. A clock setting alone cannot predict channel interference or savings at the supply. Gating gives Wi-Fi a quieter send window at the cost of sensor settling time, extra frame capture and possible exposure or color variation. Lower resolution or more JPEG compression reduces bytes per frame at the cost of obstacle detail. Compare power measured at the board supply during idle and streaming.

**Power saving.** For latency trials, record the netbook's original setting with `iw dev <interface> get power_save`, then compare against `sudo iw dev <interface> set power_save off`. Verify after rejoining and restore the original setting afterward. Leaving it off can increase client power use. If the ESP32 is tested in station mode, `esp_wifi_set_ps(WIFI_PS_NONE)` is the corresponding low-latency setting. The current camera runs SoftAP only. Keep AP transmit power at the existing setting initially. A separate 15 dBm cap trial can request `esp_wifi_set_max_tx_power(60)` after Wi-Fi starts and log the readback. Lowering the cap may reduce current peaks but can also reduce link margin. [Espressif Wi-Fi power saving](https://docs.espressif.com/projects/esp-idf/en/v5.1.2/esp32s3/api-guides/wifi.html), [ESP-IDF Wi-Fi API](https://docs.espressif.com/projects/esp-idf/en/release-v5.4/esp32/api-reference/network/esp_wifi.html).

## Streaming transport

| Candidate | Expected behavior under loss | Bench use |
| --- | --- | --- |
| HTTP multipart MJPEG over TCP | TCP retransmission holds up later bytes when earlier bytes are missing. Large queues make old video arrive late. Stop a stalled connection on a bounded deadline and keep frame queues short. | Use the current browser viewer as the control. Try the same `/stream` in FFplay to isolate the browser as a variable. |
| RTSP with RTP/JPEG over UDP | A missing fragment can spoil its JPEG. Independent later frames can resume without waiting for retransmission. Small client buffers favor low delay and tolerate less jitter. | First alternative. Packetize existing sensor JPEGs with RFC 2435, check each sensor's JPEG headers and sampling against the packetizer, and stay below path MTU. Use VLC or FFplay, logging client and buffer settings. Micro-RTSP is an ESP32 reference to evaluate for a native port. |
| RTSP with interleaved TCP | Reliable ordered transport has the same loss-induced waiting as HTTP. | Optional control with the same RTSP client to separate client buffering from UDP behavior. |
| Encoded video via WebRTC or a gateway | Lower bitrate may help on a working link. Encoding, packet recovery and client buffering change latency and resource demands. | Defer until JPEG transport is measured. Espressif documents software H.264 on S3. A gateway can move encoding to a faster device but cannot fix loss on the camera's first hop. |

Use the same netbook and compare at least one matched 60-second moving-scene run in each mode, then repeat the candidates worth retaining across three cold boots. Keep source settings and clock timing fixed. Report captured, sent and displayed FPS separately, percent loss, longest freeze, time to first picture, delay samples, reconnect behavior and visibility. Record client caching. Give dropped frames and delayed frames separate counts where possible. Judge the 10 FPS target on displayed motion. A transport change cannot recover footage when the camera's AP cannot be reached. [RFC 2435](https://www.rfc-editor.org/rfc/rfc2435), [Micro-RTSP](https://github.com/geeksville/Micro-RTSP), [FFmpeg transports](https://ffmpeg.org/ffmpeg-protocols.html), [Espressif H.264 support](https://github.com/espressif/esp-h264-component).

## Power, ribbon and antenna

| Board | Capacitors and measurement | Ribbon and antenna |
| --- | --- | --- |
| Aideepen | Use the camera board's labeled `5V` and its adjacent verified `GND`. Fit a 0.1 µF ceramic across these pins close to the board with short leads. Evaluate 470 µF bulk in parallel, or the available 1,000 µF on regulated 5 V if the source starts cleanly with the extra inrush. Use correct polarity. Leave `VCC` out of the power path. Probe `3V3` to verified GND if testing regulator output. The reference already decouples 3.3 V locally. Confirm the regulator before adding output bulk. Capacitors were reported added. Record exact values and rail placement before the repeat. | The external 2.4 GHz antenna and selector were confirmed. Keep its position fixed during firmware tests. Keep the ribbon away from the antenna and feedline. |
| GOOUUU v1.5 | The available board drawing labels `5V0` and `GND` at the USB end of the headers and `3V3`/`GND` on the I²C connector. Check the markings and verify those nets on the physical revision first. Place the input ceramic and any trial bulk across the verified `5V0`/`GND` pair close to the board. Use `3V3` and `GND` as a measurement point after verification. Keep output bulk off until the regulator is identified. Confirm USB isolation before combining supplies. | Start with the existing antenna and a repeatable ribbon route. An external antenna is a separate comparison only if the actual board has a compatible connector and the RF path can be verified. Ad-hoc shielding showed no observed improvement. |

Try ribbon routing before adding any shield. If retesting shielding, use an insulated shield with a short connection to verified board ground. Keep conductive material clear of exposed contacts and the antenna, then reverse the change and rerun the control. For rail comparison use the DSO062 with a short ground connection at the board and the U3401A for steady DC. Record what each instrument can resolve. The 24 MHz logic analyzer can check slower control or frame signals within its sampling limits. Use a probe with adequate bandwidth to claim clock edge shape or measure XCLK accurately. For the standalone 5 V test use one supply. [Ai-Thinker minimum circuit](https://static.distyparts.com/disty-files/datasheets/80/65/09/8065092-1597-1687-ND.pdf#page=4), [Ai-Thinker schematic](https://ua.allelcoelec.com/datasheets.30/ai-thinker-esp32-cam-wifi-bt-ble.pdf#page=2), [GOOUUU community board drawing](https://github.com/bbhpy/docs/blob/main/GOOUUU_ESP32-S3-CAM.md), [Espressif layout guidance](https://docs.espressif.com/projects/esp-hardware-design-guidelines/en/latest/esp32/pcb-layout-design.html).

## Build and upload

### Available now

Run from `experiments/esp32-cam-mb-fpv-idf` in Bash. This example builds the 16 MHz continuous trial. Use a separate `build-clock20` directory and change the setting to `20000000` for the matching control. Preserve the saved 0.1.3 image and use local Wi-Fi credentials per the project README. Set `port` to the actual serial device for the verified Aideepen board.

```bash
source scripts/use-local-idf.sh
out=build-clock16
idf.py -B "$out" -DSDKCONFIG="$out/sdkconfig" -DFPV_XCLK_HZ=16000000 -DFPV_XCLK_GATE=0 build
python3 verify_build.py "$out"
port=/dev/ttyUSB0
idf.py -B "$out" -DSDKCONFIG="$out/sdkconfig" -p "$port" -b 115200 flash
idf.py -B "$out" -p "$port" monitor
```

For GOOUUU use the [native ESP32-S3 build and verified flash procedure](esp32-s3-fpv-camera-idf/README.md#clean-build-and-verification) or the [pinned reference builds](esp32-s3-fpv-camera-idf/reference/README.md) for AP, HTTP, camera-on and fixed JPEG checks. Use the TTL data USB port, matching ESP32-S3 binary and local settings. The existing Aideepen flags apply to the Aideepen experiment only.

### Proposed unified project

Use separate CMake board profiles `aideepen-ov2640` (`esp32`) and `goouuu-n16r8-ov3660` (`esp32s3`). Share Wi-Fi, credentials, camera lifecycle, viewer, sender and telemetry. Keep clock routing, pin maps, sensor identity, memory defaults and flash layout in board-specific code. Use the pinned native ESP-IDF 5.4.2 and camera 2.1.4 as reference points. Evaluate a driver update independently if needed to implement verified S3 clock stop. Build each board or scenario in its own output directory and keep credentials and generated images private.

Proposed CLI settings include `FPV_BOARD`, existing `FPV_XCLK_HZ` and `FPV_XCLK_GATE`, `FPV_XCLK_DRIVE` (`default`, `0`–`3`), `FPV_WIFI_TX_DBM` (`default` or explicit cap), `FPV_WIFI_CHANNEL`, `FPV_FRAME_SIZE`, `FPV_JPEG_QUALITY`, `FPV_TRANSPORT` (`http`, `rtp-jpeg`), and `FPV_SOURCE` (`camera-off`, `camera-idle`, `fixed-jpeg`, `live`). Keep one buffer as the control. Expose direct PSRAM DMA only for compatible S3 builds. Reject incompatible configurations and log requested and effective settings, image hash, boot ID, sensor, capture/send counts and failures. The unified options are a design contract for the new test firmware. Use the existing projects above for actual builds today.

## Closeout proposal

| Change | Proposed disposition |
| --- | --- |
| `add-esp32-cam-mb-fpv-viewer` | Preserve the usable 0.1.3 result, original logs and rollback image. Carry the capacitor-equipped baseline, pending viewer checks and continuous clock/drive comparisons into the new change. |
| `diagnose-native-ov3660-clock-and-wifi` and `investigate-ov3660-interference-and-fpv-reliability` | Supersede the broader matrices with a minimum verified clock-off/on test, rail and link evidence where available, and one justified next comparison. Record the older driver-version, DMA and scheduling trials as deferred unless evidence calls for them. |
| `establish-native-esp-idf-camera-baseline` | Preserve native build, flash, sensor and Wi-Fi evidence. Close the full Arduino/native comparison as superseded, with failed live checks and unrun pairs recorded. |
| `test-native-esp-idf-reference-examples` and `investigate-esp32-s3-camera-network-performance` | Reference the completed investigations as evidence. Review their delta specs independently before routine archival. |
| `add-esp32-s3-fpv-camera-baseline` and `add-rover-power-architecture` | Track deployment and power acceptance separately. If the Aideepen is selected, update the camera workload and wiring requirements explicitly before qualifying rover power. |

Before archival, write a closeout note for each superseded change with passed, failed, deferred and superseded items, links to logs and the successor change, and the last verified images. Preserve original checkboxes as evidence and sync only accepted requirements. Treat the Aideepen result as usable bench video with measured transmit rate. Displayed FPS, long-run reliability and rover streaming power remain separate qualifications.
