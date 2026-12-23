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
