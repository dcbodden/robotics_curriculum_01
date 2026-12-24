"""Check the native build products without connecting to a board."""
import hashlib
import json
import subprocess
import sys
from pathlib import Path

import yaml


def require(condition, message):
    if not condition:
        raise SystemExit(f"FAIL {message}")


def verify(build):
    project = json.loads((build / "project_description.json").read_text())
    config = json.loads((build / "config/sdkconfig.json").read_text())
    lock = yaml.safe_load(Path(__file__).with_name("dependencies.lock").read_text())
    versions = {key: item["version"] for key, item in lock["dependencies"].items()}
    require(versions == {"idf": "5.4.2", "espressif/esp32-camera": "2.1.4",
                         "espressif/esp_jpeg": "1.3.2"}, versions)
    require(project["target"] == lock["target"] == "esp32s3", "target")
    require(project["git_revision"].lstrip("v") == versions["idf"], "SDK version")
    compiler = Path(project["c_compiler"])
    banner = subprocess.check_output([compiler, "--version"], text=True).splitlines()[0]
    require("esp-14.2.0_20241119" in banner, banner)
    components = set(project["build_components"])
    expected = {"esp_psram", "esp_wifi", "esp_http_server",
                "espressif__esp32-camera", "espressif__esp_jpeg"}
    require(expected <= components, f"missing {expected - components}")
    name = project["project_name"]
    link = (build / f"{name}.map").read_text()
    for label, data in (("graph", json.dumps(project["build_component_info"])),
                        ("link map", link)):
        require("arduino" not in data.lower(), f"Arduino reference in {label}")
    require("ov3660.c.obj" in link, "OV3660 object")
    nm = compiler.with_name(compiler.name.removesuffix("gcc") + "nm")
    symbols = subprocess.check_output([nm, "--defined-only", build / project["app_elf"]],
                                      text=True)
    for symbol in ("app_main", "camera_bringup", "esp_flash_get_physical_size",
                   "esp_camera_init", "esp32_camera_ov3660_init", "esp_camera_fb_return",
                   "esp_jpeg_decode", "start_camera_network", "esp_wifi_start",
                   "esp_wifi_get_mode", "esp_wifi_get_channel", "esp_wifi_get_config",
                   "httpd_start", "viewer_routes", "stream_frame", "httpd_req_async_handler_begin",
                   "httpd_req_async_handler_complete", "diagnostic_routes", "advance", "record_sample",
                   "esp_wifi_ap_get_sta_list"):
        require(any(line.endswith(" T " + symbol) for line in symbols.splitlines()), symbol)
    settings = {
        "ESP_DEFAULT_CPU_FREQ_MHZ": 240, "FREERTOS_HZ": 1000,
        "SPIRAM_IGNORE_NOTFOUND": True, "ESP_MAIN_TASK_STACK_SIZE": 8192,
        "SPIRAM": True, "SPIRAM_MODE_OCT": True, "SPIRAM_SPEED": 80,
        "ESP32S3_DATA_CACHE_LINE_SIZE": 32, "OV3660_SUPPORT": True,
        "CAMERA_CORE0": True, "CAMERA_TASK_STACK_SIZE": 2048,
        "CAMERA_DMA_BUFFER_SIZE_MAX": 32768, "CAMERA_PSRAM_DMA": False,
        "HTTPD_MAX_REQ_HDR_LEN": 1024,
        "ESP_WIFI_SOFTAP_SUPPORT": True, "LWIP_DHCPS": True,
        "ESP_WIFI_TASK_PINNED_TO_CORE_0": True, "LWIP_TCPIP_TASK_AFFINITY": 0,
    }
    for key, expected_value in settings.items():
        require(config.get(key) == expected_value, f"{key}={config.get(key)}")
    flash = json.loads((build / "flasher_args.json").read_text())
    require(flash["flash_settings"] == {"flash_mode": "dio", "flash_size": "16MB",
                                        "flash_freq": "80m"}, "flash settings")
    require(flash["flash_files"] == {"0x0": "bootloader/bootloader.bin",
                                    "0x8000": "partition_table/partition-table.bin",
                                    "0xe000": "ota_data_initial.bin",
                                    "0x10000": project["app_bin"]}, "flash layout")
    table = (build / flash["partition-table"]["file"]).read_bytes()
    # Both Arduino controls have this exact table, recorded in BASELINE.md.
    require(hashlib.sha256(table).hexdigest() ==
            "bd0f7954aca2ef7d925ee21aaa1f3dc8822d1d6ce5cbbd26a135e5886bfff6ce", "partition table")
    image = (build / project["app_bin"]).read_bytes()
    require(0 < len(image) <= 0x640000, "app0 capacity")
    print(f"PASS {name} {project['project_version']} {len(components)} components")
    print(f"app bytes={len(image)} sha256={hashlib.sha256(image).hexdigest()}")


if __name__ == "__main__":
    verify(Path(sys.argv[1] if len(sys.argv) > 1 else "build"))
