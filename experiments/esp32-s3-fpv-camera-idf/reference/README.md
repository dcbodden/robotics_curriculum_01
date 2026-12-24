# Native Espressif reference trials

See the [USB bench record](RESULTS.md) for image hashes and observations.
For the separate USB-selected clock investigation, see [stage 5](CLOCK_DIAGNOSTICS.md#task-12--usb-selected-network-control).

Use the same GOOUUU v1.5 N16R8 with OV3660, TTL USB only, external supply disconnected. Leave the netbook, Wi-Fi power saving, cable, placement, scene and lighting unchanged. Keep other devices off the AP.

## Sources and adaptations

[extract.py](extract.py) checks the SHA-256 of each installed source before generating `build/esp-idf/main/examples.inc`. A mismatch stops the build. The three images use the same ESP-IDF project and the parent flash layout and SDK defaults. The link check in [verify.py](verify.py) distinguishes which handlers made it into each ELF.

1. [ESP-IDF 5.4.2 SoftAP](https://github.com/espressif/esp-idf/blob/v5.4.2/examples/wifi/getting_started/softAP/main/softap_example_main.c) supplies the default network interface, event logging and AP startup. Use RAM storage, channel 11, one station and WPA2 with optional protected management frames. Use the parent credential validation. Omit the open fallback, password log and automatic NVS erase. Each boot prints the stage number and a random boot ID.
2. [ESP-IDF 5.4.2 simple HTTP](https://github.com/espressif/esp-idf/blob/v5.4.2/examples/protocols/http_server/simple/main/main.c) adds the default server with LRU purge and GET /hello. Omit query decoding, unrelated routes and the client network example. The parent SDK defaults allow 1024 bytes of request headers.
3. [esp32-camera 2.1.4 JPEG HTTP Stream](https://github.com/espressif/esp32-camera/tree/v2.1.4#jpeg-http-stream) supplies the complete synchronous handler verbatim. After starting the AP, initialize the camera with the board pins in [reference.c](main/reference.c), verify the sensor ID, then start HTTP. Use VGA JPEG, quality 12, 20 MHz XCLK and one PSRAM buffer with WHEN_EMPTY. JPEG frames bypass the example's software conversion branch.

## Build and run

From the parent experiment directory, follow the [bench environment and private settings instructions](../README.md). The script uses the local SDK cache. The first build needs the component registry or a copy of the matching parent managed_components directory under reference. Run the following from the parent directory.

```bash
bash reference/build.sh
source scripts/use-local-idf.sh
port=/dev/ttyUSB0
stage=ap
(cd "reference/build-$stage" && python -m esptool --chip esp32s3 --port "$port" --baud 460800 write_flash @flash_args)
```

Repeat the last command with stage set to http and then camera, only after recording each trial. Monitor TTL USB at 115200 baud and close the monitor before the next flash. Rebuild after changes to private settings. The ignored binaries contain recoverable credentials. Missing or invalid settings leave the radio off. Keep generated files and raw logs private.

| Stage | Netbook check after joining Rover-FPV-01 | Record |
|---|---|---|
| ap | Run `ping -c 30 -W 2 192.168.4.1` | Association, DHCP, packet loss and round-trip range. No HTTP service. |
| http | Load http://192.168.4.1/hello and reload five times | Expect Hello World! each time. Record slow requests and failures. |
| camera | Check /hello first. Open http://192.168.4.1/stream directly, watch motion for 60 seconds, close, wait five seconds and reopen. | Time to motion, stalls, recovery and USB errors. |

There is no root page. The stream occupies the HTTP server, so close it before probing /hello again. The MJPG log reflects writes on the board. Evaluate motion at the netbook separately. A disconnect can produce a socket error on intentional close.

## Rollback

Preserve the parent's original build-viewer directory. From the same parent shell with the port set and serial monitor closed, verify the saved 0.4.3 image and restore the complete flash set.

```bash
python verify_build.py build-viewer &&
(cd build-viewer && python -m esptool --chip esp32s3 --port "$port" --baud 460800 write_flash @flash_args)
```

Leave the serial selector idle for five seconds to start the Wi-Fi-first viewer. Check the boot identity and http://192.168.4.1/ again.

## Separate sensor activity from network load

Keep the same USB power, netbook and channel. On the camera image, reset with all stream tabs closed. Run `ping -c 60 -W 2 192.168.4.1` and visit /hello five times during the minute. Record any failure to discover or join the AP before interpreting ping. One buffer can fill while idle. This measures an initialized sensor without sustained application capture.

From the parent directory run `bash reference/build.sh fixed`, then flash with stage set to fixed as above. Stage 4 substitutes [a fixed frame provider](main/fixed.h) for camera acquisition and release. It copies a single 17,649-byte [VGA checkerboard](main/fixed.jpg) to PSRAM and spaces frame starts at least 100 ticks apart at 1 kHz. It skips sensor initialization. It uses the same Espressif multipart handler and /stream URL. The fixture was generated using `convert -size 640x480 pattern:checkerboard -strip -quality 20 main/fixed.jpg` in this directory.

Run the same ping alongside this command on the netbook. Leave browsers closed.

```bash
curl -s -m 60 http://192.168.4.1/stream | python3 -c 'import sys; print(sys.stdin.buffer.read().count(b"\xff\xd9"))'
```

The planned 60-second cutoff ends the connection. The number counts complete JPEG end markers after curl removes HTTP chunk framing. Expect about 600 in a healthy minute. Record early exit, ping loss and any pauses separately. The count measures reception, not display refresh. The fixed image looks static even when delivery is healthy. To restore the live reference, flash the preserved build-camera set.
