# ESP32-S3 FPV camera • native ESP-IDF

This independent build targets the GOOUUU v1.5 N16R8 and OV3660. Version 0.2.1 runs a single camera check on each boot. It reports memory, probes the sensor, captures and decodes a VGA JPEG, then releases the camera. Wi-Fi stays off. Building and running the host tests require no board or local credentials.

## Setup

Use Bash on Linux. Start in a fresh shell. Choose one SDK setup. The [baseline record](BASELINE.md) lists the exact versions and Arduino rollback procedure.

### Upstream installation

Follow the [ESP-IDF 5.4.2 Linux prerequisites](https://docs.espressif.com/projects/esp-idf/en/v5.4.2/esp32s3/get-started/linux-macos-setup.html). Use Python 3.12 as on the bench. From the repository root, install into an unused location outside the repository.

```bash
export IDF_TOOLS_PATH="$HOME/.espressif-rover-5.4.2"
git clone --recursive --branch v5.4.2 https://github.com/espressif/esp-idf.git "$HOME/esp/rover-idf-5.4.2"
"$HOME/esp/rover-idf-5.4.2/install.sh" esp32s3
source "$HOME/esp/rover-idf-5.4.2/export.sh"
cd experiments/esp32-s3-fpv-camera-idf
```

On subsequent sessions set the same IDF_TOOLS_PATH and source the export script again.

### Existing bench cache

The verified local route uses ESP-IDF 5.4.2 and Xtensa GCC 14.2.0 from the package cache in [the inventory](BASELINE.md#host-readiness). It invokes native CMake via `idf.py` and installs the missing Python tools in an isolated project environment. From the repository root run once with network access.

```bash
cd experiments/esp32-s3-fpv-camera-idf
mkdir -p .tools
python3 -m venv .venv
source scripts/use-local-idf.sh
curl --fail --location https://dl.espressif.com/dl/esp-idf/espidf.constraints.v5.4.txt -o .tools/espidf.constraints.v5.4.txt
python -m pip install -c .tools/espidf.constraints.v5.4.txt -r "$IDF_PATH/tools/requirements/requirements.core.txt"
python -m pip check
```

On subsequent sessions source `scripts/use-local-idf.sh` from this directory. The packaged SDK lacks Git metadata. A Git warning followed by the source version 5.4.2 is expected.

## Private Wi-Fi settings

The optional file `wifi.local.json` lives next to this README. It uses the same two JSON fields as the Arduino control. The native build reads only its own copy. To create a new private file without overwriting an existing one, run from this directory and edit the copy locally.

```bash
(umask 077 && cp -n wifi.example.json wifi.local.json)
git check-ignore -v wifi.local.json
```

For matched trials use the same SSID and passphrase as the control. Use exactly one string each for `ssid` (1–32 characters) and `passphrase` (8–63). Use printable ASCII with at least one non-space character per field. The example leaves the passphrase empty so it cannot enable the AP.

Each build regenerates private settings as needed, including after deletion. Missing, unreadable or invalid JSON, duplicate or unexpected keys and invalid values produce a disabled image. The firmware reports `stage=credentials status=invalid radio=off` and skips the network callback. Valid settings produce `stage=credentials status=valid radio=off` in this build. Actual AP startup belongs to task 2.2.

Rebuild after changing or removing the file. A configured image contains recoverable credentials. Keep the local file, generated header, build directories and binaries private. Deleting the JSON alone does not remove credentials from previous images or a flashed board.

Run `python3 test/test_credentials.py` with a host C compiler (`cc`) to test the generator and firmware callback with synthetic inputs. The tests use temporary directories and do not touch local settings.

## Clean build and verification

Run in the experiment directory after either setup. The first dependency fetch needs access to Espressif's component registry. Keep [dependencies.lock](dependencies.lock) under version control. Use a fresh build directory with its own generated sdkconfig to prevent an older configuration from overriding [sdkconfig.defaults](sdkconfig.defaults).

```bash
idf.py --version
xtensa-esp32s3-elf-gcc --version
out=$(mktemp -d "$PWD/build-XXXXXX")
idf.py -B "$out" -DSDKCONFIG="$out/sdkconfig" build
python verify_build.py "$out"
```

For an incremental build reuse the same `out` and both commands. The verifier checks the resolved component versions, compiler, target, configuration, partition hash, flash offsets and app size. It inspects the component graph and link map for Arduino references and the ELF for the camera and sensor symbols. A failed check exits nonzero. Keep the output directory private. The build embeds timestamps, so use the printed SHA-256 to identify a specific run.

## Standalone camera check

This is a dedicated bring-up boot. Do not include it in off, idle, capture or streaming measurements. A missing Wi-Fi file produces an expected credentials warning and does not block the camera check.

### Host tests

From the experiment directory with a C11 compiler, run the simulated board tests and the credential regression tests.

```bash
mkdir -p .tools
cc -std=c11 -Wall -Wextra -Werror -Imain test/test_bringup.c main/bringup.c -o .tools/test_bringup
.tools/test_bringup
python3 test/test_credentials.py
```

Expect one simulated PASS and 19 deliberate FAIL lines. The program exits zero only if the observed outcomes, acquisition, return and teardown counts match the test cases. These tests simulate decoder results. The ESP32-S3 runs the real decoder.

### USB bench procedure for task 2.3

1. Keep the rover supply and other wiring disconnected. Use the replacement GOOUUU v1.5 N16R8 with OV3660, powered only by the TTL USB data connector. Leave OTG empty. Identify the port by comparing `python -m serial.tools.list_ports -v` with the board unplugged and connected. Close any open monitor.
2. Complete the clean build and verification above. Record the image hash and confirm the [flash layout and rollback](BASELINE.md#flash-layout-and-rollback). Preserve needed board data before writing. The command below replaces the firmware. Set `port` to the verified camera port and reuse the verified build directory in `out`.

```bash
port=/dev/ttyUSB0
idf.py -B "$out" -DSDKCONFIG="$out/sdkconfig" -p "$port" -b 115200 flash
```

3. For cold-boot evidence start the USB logger before reconnecting power, unplug TTL USB for three seconds and reconnect to the same port. Capture UART at 115200 baud from startup. If the port or logger misses the banner, repeat with a reconnecting logger. For a separate reset check use `idf.py -B "$out" -p "$port" monitor` and press RST. Label resets separately.
4. Save the firmware and SDK versions, eight-digit hexadecimal boot ID, numeric reset reason and all results for that boot. Require the following observations together.

| Stage | Expected evidence |
| --- | --- |
| Identity | `firmware=rover_camera_idf`, `mode=bringup`, radio off |
| Memory | Physical flash 16777216 bytes, initialized PSRAM 8388608 bytes |
| Camera | Initialization returns zero, PID 0x3660, JPEG frame 640×480, external buffer |
| Decode | Zero decoder status, 640×480 output, 614400 RGB565 bytes |
| Cleanup | Frame returned, `camera_stop_rc=0` and final `PASS camera=OV3660 jpeg=640x480` |

Retain the first failing stage and numeric codes. A sensor mismatch, missing frame, bad JPEG, decode failure or failed teardown disqualifies the boot. If startup stops before the banner, preserve the bootloader log as incomplete evidence. A successful single image establishes no streaming rate or Wi-Fi behavior.
