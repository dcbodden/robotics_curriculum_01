"""Check the binary selected for this trial before saving it."""
import hashlib
import json
from pathlib import Path
import subprocess
import sys

stage = sys.argv[1]
build = Path("build-clock" if stage == "clock" else "build")


def check(ok, name):
    if not ok:
        raise SystemExit(f"Failed {stage} check for {name}")


project = json.loads((build / "project_description.json").read_text())
config = json.loads((build / "config/sdkconfig.json").read_text())
check(project["git_revision"].lstrip("v") == "5.4.2", "ESP-IDF")
check(project["target"] == "esp32s3", "target")
check("arduino" not in (build / "rover_reference.map").read_text().lower(), "native link")
for key, value in {"SPIRAM_MODE_OCT": True, "SPIRAM_SPEED": 80, "OV3660_SUPPORT": True,
                   "HTTPD_MAX_REQ_HDR_LEN": 1024, "ESP_DEFAULT_CPU_FREQ_MHZ": 240}.items():
    check(config.get(key) == value, key)
table = (build / "partition_table/partition-table.bin").read_bytes()
check(hashlib.sha256(table).hexdigest() ==
      "bd0f7954aca2ef7d925ee21aaa1f3dc8822d1d6ce5cbbd26a135e5886bfff6ce", "partition table")
flash = json.loads((build / "flasher_args.json").read_text())
check(flash["flash_files"] == {"0x0": "bootloader/bootloader.bin",
      "0x8000": "partition_table/partition-table.bin", "0xe000": "ota_data_initial.bin",
      "0x10000": "rover_reference.bin"}, "flash offsets")
compiler = Path(project["c_compiler"])
nm = compiler.with_name(compiler.name.removesuffix("gcc") + "nm")
symbols = subprocess.check_output([nm, "--defined-only", build / project["app_elf"]], text=True)
names = {line.split()[-1] for line in symbols.splitlines() if line.strip()}
if stage == "clock":
    import yaml

    lock = yaml.safe_load(Path("dependencies.lock").read_text())
    driver = lock["dependencies"]["espressif/esp32-camera"]["version"]
    check(driver == "2.1.4", "camera driver pin")
    image = (build / project["app_bin"]).read_bytes()
    check(f"driver={driver} stage=5".encode() in image, "USB driver identity")
    check(b"select=k profile=clock radio=off" in image, "USB selector")
    check(config["ESP_CONSOLE_UART_NUM"] == 0 and config["ESP_CONSOLE_UART_BAUDRATE"] == 115200,
          "TTL USB console")
    check(not config["CAMERA_PSRAM_DMA"] and config["CAMERA_CORE0"], "camera defaults")
streaming = stage in ("camera", "fixed")
for symbol, expected in {
    "start_clock_network": stage == "clock", "with_wifi_credentials": True,
    "esp_wifi_start": True, "httpd_start": stage != "ap", "hello_get_handler": stage != "ap",
    "jpg_stream_httpd_handler": streaming, "esp_camera_init": stage == "camera",
    "esp_camera_fb_get": stage == "camera", "_binary_fixed_jpg_start": stage == "fixed",
    "httpd_resp_send_chunk": streaming, "viewer_routes": False, "stream_frame": False,
    "start_camera_network": False, "diagnostic_routes": False,
}.items():
    check((symbol in names) == expected, symbol)
print(f"Verified {stage} native link, profile and flash layout")
