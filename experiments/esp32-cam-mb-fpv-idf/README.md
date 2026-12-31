# ESP32-CAM MB OV2640 FPV viewer

This independent native ESP-IDF experiment targets the 16-pin Aideepen ESP32-CAM MB with an OV2640 module, using the common AI-Thinker camera wiring. It retains the GOOUUU experiment's offline button-click workflow on **Rover-FPV-01** at `http://192.168.4.1/`. The board creates a WPA2 SoftAP on channel 11 for one client. The page loads with the camera off; Start video initializes the camera and streams its JPEG frames. Stop video releases the stream for a later restart. Fullscreen and Esc control the netbook display.

This is a separate ESP32 build. Do not upload the ESP32-S3 binary to this board. The external antenna route depends on the physical selector link beside the antenna connector; firmware cannot select it. Verify that link against the board marking before comparing radio performance. The MB adapter powers the module from USB for the bench test. Keep rover power disconnected during upload and initial checks.

## Build

The project pins ESP-IDF 5.4.2 and Espressif `esp32-camera` 2.1.4 in `dependencies.lock`. Its script reuses only the installed native tool environment from `../esp32-s3-fpv-camera-idf/`. It never imports S3 firmware source or build products. From this directory in Bash:

```bash
source scripts/use-local-idf.sh
idf.py -B build -DSDKCONFIG=build/sdkconfig build
```

The ignored `wifi.local.json` has `ssid` and `passphrase` fields. It is copied from the GOOUUU experiment for this bench build so the netbook can use the existing network. Do not commit it or any generated image, which contains the passphrase. Missing or invalid settings produce an image with its radio disabled. The camera component is the standard Espressif driver; the sensor provides JPEG data directly. The viewer validates JPEG markers and sends those bytes as MJPEG without per-frame JPEG decode or re-encode. Version 0.1.3 tests QVGA with one warm-up frame after each clock restart, copies the next JPEG to a temporary PSRAM buffer, and pauses the sensor's LEDC XCLK while sending it. The prior, minimally usable VGA image is retained privately in `runs/`.

## Bench upload and check

The first USB identity check on this specific module reported ESP32-D0WD-V3 and 4 MB flash. Confirm the MB is on USB power only and that the OV2640 ribbon and antenna selection are correct. Replace the port if enumeration changes. Upload the entire IDF flash set without a whole-chip erase:

```bash
source scripts/use-local-idf.sh
idf.py -B build -DSDKCONFIG=build/sdkconfig -p /dev/ttyUSB0 -b 115200 flash
idf.py -B build -p /dev/ttyUSB0 monitor
```

At boot, require 4 MB flash, initialized PSRAM, `mode=wifi_first`, channel 11 and `PASS stage=network`. Join Rover-FPV-01 from the sole netbook and open `http://192.168.4.1/` over HTTP. Click **Start video**; the first request must log OV2640 PID `0x0026`, a valid 320×240 JPEG frame in PSRAM and `PASS camera=OV2640`. Check visibly moving video, **Fullscreen**, Esc, **Stop video**, and a restart. A second `/stream` request while the first is active should report `Stream already in use` without ending the first. Record any stalls, reconnection failures or board resets separately from successful build and boot checks.

## Board profile

The common 16-pin ESP32-CAM wiring uses PWDN 32; XCLK 0; SCCB SDA/SCL 26/27; data D0–D7 5/18/19/21/36/39/34/35; VSYNC 25; HREF 23; PCLK 22. Version 0.1.3 uses QVGA (320×240), JPEG quality 12, 20 MHz XCLK, one PSRAM frame buffer and `CAMERA_GRAB_WHEN_EMPTY`. GPIO4 flash lamp and microSD are unused. The 4 MB flash layout is in `partitions.csv` and uses a factory app at `0x10000`. If sensor detection or capture fails, verify the module uses this wiring before changing software.

The pin map and OV2640 JPEG setup follow [Espressif's camera driver](https://github.com/espressif/esp32-camera) and the [AI-Thinker ESP32-CAM board reference](https://www.espboards.dev/esp32/esp32cam/). Aideepen uses the same board class; the live sensor probe is the final compatibility check.

## Clock comparison builds

The saved 0.1.3 image is the working QVGA control. Version 0.1.4 adds build-time clock profiles without changing the sensor JPEG path, resolution, quality, frame-buffer count, SoftAP channel or viewer. The default remains 20 MHz with XCLK paused between captures. The two continuous-clock trial images are built separately:

```bash
source scripts/use-local-idf.sh
idf.py -B build-clock20 -DSDKCONFIG=build-clock20/sdkconfig -DFPV_XCLK_GATE=0 -DFPV_XCLK_HZ=20000000 build
idf.py -B build-clock16 -DSDKCONFIG=build-clock16/sdkconfig -DFPV_XCLK_GATE=0 -DFPV_XCLK_HZ=16000000 build
python3 verify_build.py build-clock20
python3 verify_build.py build-clock16
```

Each boot prints `profile=qvga`, `xclk_hz` and `gate_xclk` so results can be assigned to the correct image. Keep the same board, scene, antenna, client, cable and power arrangement during comparisons. Record any newly added capacitors before repeating the 0.1.3 control. Observe both delivered FPS and ping loss/latency; a faster stream with an unreliable link does not meet the viewer goal. Changing transmit power is a separate native ESP-IDF trial and is not part of these images. `WiFi.begin()`, `WiFi.setTxPower()` and `WiFi.setSleep()` are Arduino APIs, not calls used by this project.
