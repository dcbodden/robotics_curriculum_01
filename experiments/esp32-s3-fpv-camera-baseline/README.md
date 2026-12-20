# ESP32-S3 FPV camera baseline

## Clean build

Open this directory as its own PlatformIO project. At boot the firmware
checks memory, probes the camera and decodes one VGA JPEG. Wi-Fi remains
off. No board or rover hardware is needed to build.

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
messages. A successful run should look like this (JPEG size varies).

```text
firmware=esp32-s3-fpv-camera-baseline version=0.2.1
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
