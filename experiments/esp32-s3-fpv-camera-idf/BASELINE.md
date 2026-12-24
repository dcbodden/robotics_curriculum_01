# Native ESP-IDF camera baseline

## Task 1.1 • Control inventory • 2026-12-22

Both Arduino images built independently from commit `74216631b05995c410ea456b5a8d86254915a755`. This was a host check only. No flash, reset, netbook or power changes. The [last confirmed installation](../esp32-s3-fpv-camera-baseline/EXPERIMENT_JOURNAL.md#return-to-the-fpv-baseline) was the R14 viewer. New hashes identify the local rebuilds, not the contents of the board.

## Native version selection

Use the following exact inputs for the first independent build in [task 1.2](../../openspec/changes/establish-native-esp-idf-camera-baseline/tasks.md). Compatibility here is based on published requirements. The native build and hardware checks are pending.

| Input | Selection and evidence |
| --- | --- |
| SDK | [Espressif ESP-IDF v5.4.2](https://github.com/espressif/esp-idf/releases/tag/v5.4.2) for target `esp32s3`. Use the upstream release with submodules and native CMake tooling. This matches the locally available SDK version. |
| Compiler | [Espressif's v5.4.2 tool manifest](https://github.com/espressif/esp-idf/blob/v5.4.2/tools/tools.json) selects `xtensa-esp-elf` release `esp-14.2.0_20241119`. The cached compiler reports that crosstool-NG build and GCC 14.2.0. |
| Camera | Pin [espressif/esp32-camera 2.1.4](https://components.espressif.com/components/espressif/esp32-camera/versions/2.1.4/readme). Its [build definition](https://github.com/espressif/esp32-camera/blob/v2.1.4/CMakeLists.txt) includes the S3 and OV3660. Its [manifest](https://github.com/espressif/esp32-camera/blob/v2.1.4/idf_component.yml) requires IDF >=5.1 and declares `esp_jpeg ^1.3.1`. Lock the resolved dependency tree in 1.2. |

The selection gives a fixed SDK and compiler pair with documented camera support. Both the SDK and camera library can differ from Arduino. Compare complete stacks before attributing any result to the framework.

### Host readiness

- Linux x86-64, Git 2.43.0, Python 3.12.3 and system CMake 3.28.3. The shell did not expose `pio`, `idf.py` or `ninja` on PATH.
- PlatformIO Core 6.2.0 runs from `~/.platformio/penv/bin/pio`. Its package cache includes `framework-espidf` 3.50402 (5.4.2), `toolchain-xtensa-esp-elf` 14.2.0+20241119, CMake 3.30.2 and Ninja 1.10.2.
- The PlatformIO Python environment `~/.platformio/penv/.espidf-5.4.2` contains component manager 2.0.4. Running the cached SDK's `tools/idf.py --version` with that interpreter failed on missing `esp_idf_monitor`. No standalone installation was found in `~/esp` or `~/.espressif`. In 1.2 follow the [versioned S3 setup guide](https://docs.espressif.com/projects/esp-idf/en/v5.4.2/esp32s3/get-started/linux-macos-setup.html) in an isolated environment. Verify the active SDK, compiler, component lock and link map before accepting a native build.

## Arduino controls

| Environment | ELF banner | Project objects | Workload | App bytes |
| --- | --- | --- | --- | ---: |
| `camera-link` | `firmware=camera-link version=2` plus boot ID | diagnostics.cpp | Channel 1, 60 s each off, idle, capture without video, receiver paused | 777504 |
| `goouuu-s3-n16r8` | `firmware=esp32-s3-fpv-camera-baseline version=0.4.1-r7` | main.cpp, network.cpp | Channel 11, local browser and single MJPEG stream | 783968 |

Use the same replacement GOOUUU v1.5 N16R8 and sole Linux netbook on WPA2 SoftAP at `http://192.168.4.1/`. Keep the [bench conditions](../esp32-s3-fpv-camera-baseline/EXPERIMENT_JOURNAL.md#repeatable-conditions-for-new-runs) fixed. Use [cameraConfig](../esp32-s3-fpv-camera-baseline/include/camera_config.h) for the GPIO map, unassigned reset and PWDN, 20 MHz XCLK, direct 640×480 sensor JPEG quality 12, one PSRAM frame buffer and WHEN_EMPTY. The link pause stops the receiver and leaves sensor output unverified. Keep the newer standby diagnostic separate.

The [PlatformIO project](../esp32-s3-fpv-camera-baseline/platformio.ini) uses espressif32 7.1.3, Arduino-ESP32 2.0.17 (package `4.20017.260907+sha.dcc1105b`, IDF 4.4.7), Xtensa ESP32-S3 GCC 8.4.0+2021r2-patch5 and esptool 4.11.0. Both maps include `qio_opi` and `libesp32-camera.a(ov3660.c.obj)`. The SDK configuration selects 240 MHz CPU, 1 kHz tick, 80 MHz octal PSRAM, 32-byte data cache lines, camera/Wi-Fi/lwIP tasks on core 0 and Arduino loop on core 1. Camera task stack is 2048 bytes and maximum DMA buffer is 32768 bytes. Runtime placement and actual memory require bench confirmation.

### Rebuild without uploading

From the repository root with the existing private local Wi-Fi configuration, run in Bash. Preserve the generated directory locally. Firmware and generated headers may contain credentials.

```bash
cd experiments/esp32-s3-fpv-camera-baseline
pio_bin="$HOME/.platformio/penv/bin/pio"
mkdir -p .pio
base=$(mktemp -d .pio/native-control-XXXXXX)
for e in camera-link goouuu-s3-n16r8; do
  env PLATFORMIO_BUILD_DIR="$base/$e-build" "$pio_bin" run -e "$e" || break
  dir="$base/$e-build/$e"
  sha256sum "$dir"/{firmware.bin,firmware.elf,bootloader.bin,partitions.bin}
  strings "$dir/firmware.elf" | grep '^firmware='
  "$HOME/.platformio/penv/bin/python" "$HOME/.platformio/packages/tool-esptoolpy/esptool.py" --chip esp32s3 image_info --version 2 "$dir/firmware.bin"
done
```

This run used `.pio/native-control-97JPrv`. Both app checksums and validation hashes passed, and each embedded ELF hash matched its ELF. Both image headers report ESP32-S3, 16 MB flash, DIO, 80 MHz. The generic board name in the build log mentions 8 MB and no PSRAM. Use the image metadata, SDK configuration and boot checks to verify the overrides.

### SHA-256 evidence

| Artifact | SHA-256 |
| --- | --- |
| camera-link / firmware.bin | `9aff9731685e6e48cd11e418605163f01a54d99594856be31714575d4f6edd70` |
| camera-link / firmware.elf | `3133841d436d586597b956290139c4378928ec8ce38fca6aec2a658c67f3d75f` |
| goouuu-s3-n16r8 / firmware.bin | `d8203b23eeaa2ccb7e30d97d7ba21f8bfd10c539a9e36d222526daf0ff58c595` |
| goouuu-s3-n16r8 / firmware.elf | `033f8ec0a532aa41dc28594fe2d344f5f08699122b57e5ac9ea1095c244a4457` |
| framework-arduinoespressif32 / boot_app0.bin | `f94c5d786a7a8fab06ac5d10e33bf37711a6697636dc037559ea19cc410a17f0` |
| framework-arduinoespressif32 / libesp32-camera.a | `3d33f69109171788fcec92148499bb5766e348dbdbe79aa50bfb19180cbde716` |
| Both / bootloader.bin | `2a71d69b471e20c2bac7fb469f3c6a807b3ebee780e348e5889db0da849ca363` |
| Both / partitions.bin | `bd0f7954aca2ef7d925ee21aaa1f3dc8822d1d6ce5cbbd26a135e5886bfff6ce` |

## Flash layout and rollback

The Arduino builder's `tools/platformio-build.py` selects the S3 bootloader at `0x0000`, partition table at `0x8000` and `boot_app0.bin` at `0xe000`. Both 15104-byte bootloaders and both 3072-byte tables were identical across builds. Decoding the shared table with the Arduino package's `tools/gen_esp32part.py` confirmed `default_16MB.csv`.

| Region | Offset | Size (KiB) | Arduino upload |
| --- | --- | ---: | --- |
| nvs | 0x9000 | 20 | No image |
| otadata | 0xe000 | 8 | boot_app0.bin |
| app0 (ota_0) | 0x10000 | 6400 | firmware.bin |
| app1 (ota_1) | 0x650000 | 6400 | No image |
| spiffs | 0xc90000 | 3456 | No image |
| coredump | 0xff0000 | 64 | No image |

Both applications fit app0. Before the first native upload compare the generated native partition table and flash arguments with this layout. Preserve local credentials and back up any needed flash data privately before overlapping writes. Restoring firmware cannot reconstruct overwritten NVS or files. Keep the full Arduino upload procedure available even if the native app offset differs.

For a future rollback, disconnect rover power and use TTL USB only. From the Arduino experiment directory identify the camera port by comparing device lists with the board disconnected and connected. Close the USB logger or monitor. Replace the example port with the confirmed port. Use the standard full upload without a whole-chip erase.

```bash
pio_bin="$HOME/.platformio/penv/bin/pio"
"$pio_bin" device list
port=/dev/ttyUSB0
"$pio_bin" run -e goouuu-s3-n16r8 -t upload --upload-port "$port"
"$pio_bin" device monitor --port "$port" --baud 115200
```

Verify the upload log includes all four image offsets. Check the viewer banner above, `PASS camera=OV3660 jpeg=640x480`, channel 11 and the viewer URL. Rejoin from the netbook and confirm Start video is present. Record the actual uploaded image identity and last verified boot separately, since a new build can change hashes. If verification fails, retain the output and mark recovery pending. See the [control rollback procedure](../esp32-s3-fpv-camera-baseline/EXPERIMENT_JOURNAL.md#upload-and-restore-the-default-viewer).

## Task 1.2 • Native configuration comparison • 2026-12-22

The [local setup](README.md#existing-bench-cache) worked with the cached 5.4.2 SDK, the pinned compiler and a new Python 3.12 environment. The installed component manager was 2.5.3, Kconfig 2.6.0, monitor 1.11.0 and esptool 4.14.0. The [lock](dependencies.lock) resolved camera 2.1.4 and JPEG 1.3.2. No PlatformIO build or Arduino framework was used for the native target.

The first configuration omitted the ESP-IDF PSRAM component and warned that the memory options were unknown. That image was rejected. After adding the explicit dependency and setting the ROM ELF directory, a fresh `build-native` directory and separate generated sdkconfig completed 871 build steps. The initial online resolution supplied the managed components. The clean build used those cached inputs with the same lock while the registry was unreachable.

| Setting | Arduino controls | Native build 0.1.2 |
| --- | --- | --- |
| SDK and compiler | IDF 4.4.7, GCC 8.4.0 | IDF 5.4.2, GCC 14.2.0 |
| Sensor driver | Bundled archive identified above | esp32-camera 2.1.4, OV3660 enabled |
| CPU and FreeRTOS tick | 240 MHz, 1000 Hz | Same |
| Flash header | 16 MB DIO, 80 MHz | Same |
| PSRAM and data cache line | Octal 80 MHz, 32 bytes | Same |
| Camera task, Wi-Fi task, lwIP task | All core 0 | All core 0 |
| Entry task | Arduino loop on core 1 | IDF main on core 0, no capture worker yet |
| Camera stack and max DMA buffer | 2048 and 32768 bytes | Same |
| Direct camera PSRAM DMA | Separate DMA storage observed at 20 MHz in R11 | Disabled in sdkconfig |
| Wi-Fi static / dynamic RX buffers | 8 / 32 | 10 / 32 |
| Wi-Fi TX buffer policy | 8 static, 16 cached | 32 dynamic |
| Wi-Fi RX / TX block acknowledgment windows | 16 / 6 | 6 / 6 |
| TCP send buffer / receive window | 5760 / 5760 bytes | Same |

These are compiled settings from the Arduino qio_opi SDK header and native generated configuration. Keep the Wi-Fi differences visible when interpreting later trials. AP settings, JPEG quality, XCLK and actual frame placement require runtime checks. This image only reports build identity.

[Verification](verify_build.py) passed for `rover_camera_idf` version 0.1.2. Both the 68-component project description and linker map had zero Arduino matches. The ELF defined `app_main`, `esp_camera_init` and `esp32_camera_ov3660_init`. The checker also rejected simulated Arduino references in the graph and map and disabled PSRAM. Esptool verified the app checksum and validation hash. This run produced a 316080-byte app with SHA-256 `17c4cd19554b75492d0fda3a64c18f6dd241c6f9e1ee17965d03d1d188ee0b66`.

Generated flash arguments place the native bootloader at 0x0, identical partition table at 0x8000, initial OTA data at 0xe000 and app at 0x10000. The bootloader and OTA data images differ from the controls. Keep each build's files together and use the [complete viewer rollback](#flash-layout-and-rollback). No image was uploaded.

## Task 1.3 • Local credentials • 2026-12-22

Version 0.1.3 adds a build-time JSON loader and a firmware callback guarded by validated settings. [Setup and tests](README.md#private-wi-fi-settings) cover a disabled example, invalid inputs, exact valid byte delivery, redacted output and zero calls to a simulated radio start on rejection. All four host test groups passed.

The native build passed with missing settings. An incremental build with synthetic values embedded both strings in the image and neither in the captured build output. After removing the temporary JSON, rebuilding in the same directory removed both strings from the image. The final disabled build passed the 68-component verifier. Git ignored the local JSON, generated header and build products. No real Wi-Fi configuration was copied, and no firmware was flashed.

## Task 2.1 • Standalone camera check • 2026-12-23

Native 0.2.1 built in a separate `build-bringup` directory using fresh SDK defaults. The 320656-byte application had SHA-256 `8ee99755402c8602056860800265345bd072a72e1cbedda74e764cb872ce25db`. The ELF contains the physical flash query, camera initialization, OV3660 driver, frame return and JPEG decoder through actual application calls. The linker retention workaround was removed.

Two settings changed for bring-up. The main stack is 8192 bytes for initialization and decoding. Missing PSRAM may reach the application so it can report a stage-specific failure. The program still requires exactly 8 MiB before camera initialization. It uses the control pin map, 20 MHz XCLK, VGA sensor JPEG quality 12, one PSRAM frame and WHEN_EMPTY. The separate 614400-byte decode allocation exists only during the standalone check.

Host checks passed one simulated success and 19 failures, including wrong hardware, acquisition failure, malformed markers, decoder rejection, wrong decoded output and teardown failure. Every acquired buffer was returned once. The four credential test groups passed. No board was flashed. Actual camera output, memory and USB boot evidence remain pending under the [bench procedure](README.md#usb-bench-procedure-for-task-23).

## Task 2.2 • Offline access point • 2026-12-23

Native 0.2.2 uses [one image with three boot choices](README.md#select-a-boot-mode). The default camera check keeps the radio off. Diagnostic and viewer status boots keep the camera off and request channels 1 and 11 respectively. The HTTP page is available only after the SDK reports the requested AP-only mode, WPA2-PSK/CCMP, one permitted station, matching configured and active channels and 192.168.4.1.

Host tests passed both simulated profiles and 21 rejection paths. These cover invalid profile, startup failure, read errors, each mismatched field and HTTP startup failure. The simulated page and logs excluded the synthetic credentials. Camera and credential regression tests passed. Native verification found the Wi-Fi startup, mode, channel, configuration and HTTP symbols in the 68-component build.

The configured synthetic test image was 902416 bytes. After removal and rebuild, both test strings were absent from the final 902352-byte image, SHA-256 `24fb6b4dc1d054addff8e3d39e55e4867c0f4602f13324238e7eb1c33647a326`. Both builds passed verification. The final image has networking disabled until rebuilt with local credentials. No board upload or live radio readback was performed. Task 2.3 still requires USB logs, offline page access and rejection of a second station on hardware.

## Task 2.3 • USB bench evidence • 2026-12-23

The teacher confirmed the replacement GOOUUU v1.5 N16R8/OV3660 on TTL USB alone with all rover wiring disconnected. Host enumeration found the USB serial adapter (1A86:7523) on `/dev/ttyUSB0`. Esptool identified ESP32-S3 revision 0.2, a 40 MHz crystal, 16 MB quad flash and 8 MB embedded PSRAM. Both apps used the same private settings. The native copy is ignored by Git with permissions 0600.

The native 0.2.2 build passed the 68-component verifier. Its configured 902416-byte app had SHA-256 `0f611f2a325a41bde712b19237b6c1d36a7505b465e1a924c1a515123b0bb604`. The native and control partition binaries matched. Esptool 4.14.0 wrote the native bootloader, table, OTA data and application at the recorded offsets over TTL at 115200 baud and verified the upload.

### Camera-only cold boot

The logger observed physical USB removal and reconnection after the requested three-second power break. No key was sent. Capture these results separately from subsequent RTS resets, which can also report reset reason 1.

```text
firmware=rover_camera_idf version=0.2.2 idf=5.4.2 boot=9a686807 reset_reason=1
boot=9a686807 mode=bringup radio=off
boot=9a686807 flash_rc=0 flash_bytes=16777216 psram_bytes=8388608
boot=9a686807 camera_init_rc=0
boot=9a686807 sensor_pid=0x3660
boot=9a686807 frame=640x480 bytes=12181 jpeg=1 external=1
boot=9a686807 decode_rc=0 decoded=640x480 rgb565_bytes=614400
boot=9a686807 camera_stop_rc=0
boot=9a686807 PASS camera=OV3660 jpeg=640x480
```

### Network-only boots

The diagnostic boot `c6cfa73d` reported a failed RF calibration data load (0xffffffff) and fell back to full calibration. DHCP started at 192.168.4.1. Serial readback confirmed AP-only mode, configured and active channel 1, one station, WPA2-PSK and CCMP. The HTTP server reported PASS.

The USB log recorded a station joining and receiving 192.168.4.2 via DHCP. The teacher confirmed the netbook joined the AP and displayed the matching boot ID `c6cfa73d`. With the netbook connected, the second device failed to join. The netbook reloaded the offline page successfully afterward. Channel 1 passed the client checks.

After an RTS reset and USB selection of `v`, boot `a4930eb9` reported the camera off, AP-only mode, configured and active channel 11, one station, WPA2-PSK and CCMP. DHCP started at 192.168.4.1 and the HTTP server reported PASS. One station joined and received 192.168.4.2.

The teacher reloaded the netbook page, confirmed boot ID `a4930eb9` and reported the second device could not join. Both status profiles passed offline access and second-station rejection. The camera was off in both cases. These observations establish admission and page access only. They do not measure response under capture or streaming.

### Arduino rollback

After the channel 11 check, the USB logger was closed and the documented PlatformIO upload ran from the Arduino directory on `/dev/ttyUSB0`. Esptool verified all four writes at 0x0000, 0x8000, 0xe000 and 0x10000. The bootloader and partition hashes matched the inventory. The installed 783968-byte application came from the normal PlatformIO build directory. Its SHA-256 was `8e7e33ca2028b86f25deb88281da540774c384ce5a99d05fd08ee3318b27e13f`, distinct from the isolated task 1.1 rebuild.

The post-upload RTS reset confirmed the installed viewer over UART at 115200 baud.

```text
firmware=esp32-s3-fpv-camera-baseline version=0.4.1-r7
flash_bytes=16777216 psram_bytes=8388608
sensor_pid=0x3660
PASS camera=OV3660 jpeg=640x480
channel=11 beacon_interval=100
viewer=http://192.168.4.1/
```

**Rollback outcome — firmware restored, viewer access failed.** The teacher initially reported no visible AP. After physical USB removal and reconnection the logger again captured PID 0x3660, a passing VGA check, channel 11 and the viewer URL. A development-host scan found `Rover-FPV-01` on channel 11 with WPA2. The teacher then saw the SSID on the netbook but reported unstable connectivity and could not load the page at http://192.168.4.1/. The Start video control was never verified. No streaming trial was attempted.

The board remains on Arduino viewer 0.4.1-r7. Network recovery is pending. Task 2.3 exercised the rollback and recorded its failure at the client. Retain this failed attempt separately from later matched trials and recheck page access at the final rollback in task 4.4. The native status checks had the camera off and the Arduino viewer initialized the camera. This difference prevents attributing the outcome to the framework. The next matched comparison should measure the change from camera off to initialized idle on each stack.

## Task 3.1 diagnostic build, 2026-12-23

Native 0.3.1 passed the build verifier with 68 components and a 907840-byte application. Local application SHA-256 was `324784be2864077bb312799ff8dc82e40f04a0c4e0d3c81432c27308dfac69e8`. The pinned camera component linked `cam_stop`. Receiver state still needs a physical readback during each run.

The host [diagnostic tests](test/test_diagnostic.c) simulated a single accepted start followed by no more client calls, four 60-second windows with separate initialization and drain, delayed reporting, stale and late frames, buffer returns, timeouts and unavailable or lost pause. All passed, as did the bring-up, network and credential tests. The netbook collector status expression parsed all ten generated phase bodies. These checks used simulated timing and frame metadata. No board flash or paired trial occurred. The last recorded installation remains the Arduino viewer above.

## Task 3.2 collection verification, 2026-12-23

The [collection guide](COLLECTION.md) covers the shared cold-boot logger, unchanged netbook collector, matched report, bench conditions and failure handling. Eight offline tests passed with the [task 1.1 camera-link v2 image](#sha-256-evidence) and [task 3.1 native image](#task-31-diagnostic-build-2026-12-23). The binary fixture used embedded format strings with synthetic values, simulated serial input and in-memory HTTP replies. The logger sent one diagnostic selection on native and no selection on Arduino. Tests covered timeouts, uncertain boundaries, counter resets and missing fields, conflicting boots and phases, incomplete logs, unavailable pause and a gap spanning reporting windows.

As a separate regression check, the historical Arduino USB log for boot `055f382c` matched `link02.jsonl` across four phases. The 60 active reports contained 606 fresh frames, one stale frame, zero acquisition errors and a maximum gap of 1,260,632 µs. This historical run is excluded from the new pairs.

The sandbox hid the host serial device during offline verification. Physical reconnection, native serial selection and live netbook traffic with the new logger remain to be observed during task 3.3.

## Rollback flash verification, 2026-12-23

The host exposed the TTL adapter at `/dev/ttyUSB0` (1A86:7523, location 3-4). Esptool 4.14.0 verified the installed Arduino bootloader, partition table, OTA selection data and viewer application against all four rollback images at 0x0000, 0x8000, 0xe000 and 0x10000. All digests matched. The native and Arduino partition table binaries also matched each other.

Espressif's NVS integrity check on 20 KiB at 0x9000 reported two valid page CRCs, three empty pages, one unused namespace and zero undefined namespace indices. This checks structure only. No pre-rollback NVS snapshot was compared. Temporary copies were removed.

After reset the Arduino 0.4.1-r7 banner, 16 MB flash, 8 MB PSRAM, PID 0x3660, passing VGA check, channel 11 and viewer URL were confirmed over UART. No firmware upload or erase was performed. Netbook page recovery remains unverified.

## Native VGA capture spot check, 2026-12-23

The teacher switched to a single native FPS check. Task 3.3 remains open. The Arduino 01A logger attached after the banner and captured only the task sampling line for boot `ff2e41b8`. The retry was cancelled before reconnecting. No matched pair was recorded. The paired logger now follows the original Arduino procedure on both stacks, pulsing RTS after a physical USB reconnection to capture the full banner.

The task 3.1 image was flashed and verified on the replacement board. This separate run used an RTS reset with USB connected. Boot `7f2bc183` reported native 0.3.1, IDF 5.4.2, reset reason 1, channel 1, one-station WPA2 and OV3660 PID 0x3660. The radio fell back to full calibration at startup and saved new calibration data. The Evolve-III Maestro-eBook11 had Wi-Fi power saving on. Room lighting was medium and there was no moving timer.

At VGA, JPEG quality 12, 20 MHz XCLK and one PSRAM buffer, the board recorded **824 fresh frames in 60.000 s (13.73 FPS)**. All 60 windows had 13 or 14 fresh frames. One stale timestamp was excluded. There were zero acquisition errors. The maximum reported gap was 108.120 ms and mean JPEG length was 15,671 bytes. No video was transmitted or decoded. This measures capture timestamps only.

The [historical Arduino measurements](../esp32-s3-fpv-camera-baseline/EXPERIMENT_JOURNAL.md) include 10.10 FPS with a 1,260.632 ms maximum gap on camera-link v2 boot `055f382c` and 13.80 FPS with a 108.508 ms maximum gap on bright boot `ebbaf88c`. Scene and JPEG sizes differed. This result alone cannot attribute the difference to the framework.

The USB log `runs/native01.usb` reached done after 60.003 s off, 0.414 s initialization, 60.001 s idle, 60.000 s active, 0.052 s drain and 60.001 s verified receiver pause. All 240 station samples reported one client and zero cumulative disconnects. The board remains on the native diagnostic, which requires a new boot to run again.

## Task 4.1 native viewer implementation, 2026-12-23

Native 0.4.1 in `build-viewer` passed the 68-component build verifier. The 913552-byte application SHA-256 is `2d18ef014aace9aa7843bba6cd427fb51a9e3f382cd05fd84248b9f9396cc36e`. The [viewer guide](VIEWER.md) describes the channel 11 startup, port 80 asynchronous sender, telemetry and moving-timer analysis. The channel 1 capture settings are unchanged. Both network modes inherit the 1024-byte HTTP request header limit.

C host tests passed for camera startup, AP checks, diagnostic timing and streaming. Streaming tests covered exact binary framing, partial writes, failure at every byte of a part, a shared deadline, cancellation, ownership, disconnect and frame returns. The four timer tests and four credential tests passed. The eight link tests passed with each native version paired with the pinned Arduino diagnostic image.

A loopback fixture served the embedded page with host-compiled sender output and alternating red and green VGA JPEGs. Headless Chrome detected both colors on two starts and issued both stops. Observed request header sizes were 534–634 bytes, motivating the increase from 512 bytes. This test used a local HTTP adapter. The physical ESP32 server, netbook controls and live rates remain unverified. No upload was performed. The last installed image remains native 0.3.1.

## Task 4.2 netbook controls, 2026-12-23

The verified native 0.4.1 image from task 4.1 was flashed over TTL USB. Each viewer selection below used an RTS reset and lowercase `v`. All three boots reported 16 MB flash, 8 MB PSRAM, OV3660 PID 0x3660, decoded VGA, channel 11 AP-only WPA2/CCMP and one station maximum. These are functional attempts outside the timed comparisons.

| Private USB log | Boot | Access observations |
| --- | --- | --- |
| `runs/viewer01.usb` | `e17a8a39` | Unsuccessful authentication or association at 54.3 s. USB disconnected before any stream started. |
| `runs/viewer02.usb` | `eca659e1` | Unsuccessful authentication or association at 49.2 s. Two development-host scans missed the SSID. No stream started. |
| `runs/viewer03.usb` | `5c33ebf9` | The first development-host scan missed the AP. Three subsequent scans saw it on channel 11. DHCP assigned 192.168.4.2 at 41.5 s and the first stream started at 46.9 s. |

The teacher reported intermittent visibility and difficulty joining from the netbook. The scan results above describe the development host. The firmware passed its AP configuration checks even on the unsuccessful attempts.

On `5c33ebf9` the teacher saw moving video at an initially good rate followed by a freeze. The first stream completed 384 JPEG writes in 46.125 seconds before closing on a 3,000,785 µs write timeout. The next request on the same boot started a worker but closed after 3.002 seconds with zero complete frames. No competing request was logged. Fullscreen, uninterrupted motion during rejection, controlled stop, abrupt disconnect and visible restart remained unconfirmed on this build.

### Wi-Fi-first control

The teacher authorized a startup-order test. Native 0.4.2 added mode `w` alongside the original `v`. The 913696-byte application passed the 68-component verifier with SHA-256 `8dd7cde2d12e6c7ebf9748b31e6bd7746e1374aa1c916079413c57aab0178f34`. The flash verified. Boot `f89c5c2c` in `runs/wifi01.usb` started the same channel 11 AP with the camera off. DHCP assigned 192.168.4.2 before camera initialization. The teacher reported prompt page access.

The first request triggered the memory, OV3660 and decoded VGA checks successfully. The first JPEG write timed out before completion. A second request 52.941 seconds after the first start reached 385 complete JPEG writes in 35.652 seconds and then stalled at 390 writes. The worker closed at 39.974 seconds after a 3,000,499 µs write. The teacher saw motion return after using the controls and saw another stall. These counts measure writes accepted by the local socket. No displayed FPS was measured.

On the same boot the third attempt completed 119 JPEG writes in 17.670 seconds before another timeout. During the fourth attempt a second tab received “Stream already in use” while the teacher saw motion continue in the original tab. USB logged HTTP 409 between the 54th and 67th completed writes at 4.108 and 5.209 seconds. The original stream continued to 97 complete writes and subsequently hit its write limit at 13.001 seconds. The concurrent request check passed. Sustained delivery remained unreliable.

The teacher confirmed fullscreen, Esc, deliberate stop and visible restart. Attempt five stopped cleanly after 135 completed writes in 12.683 seconds. Attempt six started 4.767 seconds later on the same boot, completed 23 writes and then timed out. During attempt seven the teacher disabled netbook Wi-Fi while video was moving. USB logged the station disconnect, a stop with 72 completed writes and zero errors, and session closure.

**Recovery failed.** The first rejoin ended with reason 15 (four-way handshake timeout in the pinned ESP-IDF headers). The same station rejoined and received 192.168.4.2 about 26.5 seconds after disconnect. The teacher still could not load the viewer on retry. No subsequent stream request was logged. Rejoining and receiving an IP address did not restore page access. The separate tab-close and reopen check was blocked.

| Task 4.2 check | Observed outcome on Wi-Fi-first boot `f89c5c2c` |
| --- | --- |
| Fullscreen and Esc | Passed |
| Competing request and original motion | Passed, HTTP 409 and continued motion |
| Explicit stop and restart | Passed without a board reset |
| Abrupt Wi-Fi loss | Worker stopped and released the stream |
| Page and motion after Wi-Fi rejoin | Failed at page access |
| Tab closure and restart | Blocked by loss of page access |

The controls exercise is complete with a failed recovery check. Reliable live operation remains unproven. Wi-Fi-first allowed initial page access on this boot but did not resolve repeated stalls. Keep this troubleshooting result separate from the camera-first comparison. The board was left on native 0.4.2 in `w` mode. Resetting without a key selects camera-only bring-up.

## Wi-Fi-first default, 2026-12-23

Native 0.4.3 was flashed and verified on TTL USB alone. Application SHA-256 was `6d2341e2ddfbe485b78568d536676c9796caaf89bf410dd749cb9294542382cc`. With no key sent after an RTS reset, boot `fc101dc0` selected `wifi_first` after the five-second prompt and passed the channel 11 AP checks 6.17 seconds after reset. The host scan saw Rover-FPV-01 on channel 11 with WPA2. External supply operation and live video were outside this check. Use `c` for camera-only, `d` for diagnostics and `v` for the camera-first comparison.
