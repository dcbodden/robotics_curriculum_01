"""Check the alternate camera image before it is offered to the bench."""
import hashlib
import json
import subprocess
import sys
from pathlib import Path

import yaml


def require(ok, reason):
    if not ok:
        raise SystemExit(f"FAIL {reason}")


def verify(build):
    project = json.loads((build / "project_description.json").read_text())
    config = json.loads((build / "config/sdkconfig.json").read_text())
    flash = json.loads((build / "flasher_args.json").read_text())
    lock = yaml.safe_load(Path(__file__).with_name("dependencies.lock").read_text())
    versions = {name: item["version"] for name, item in lock["dependencies"].items()}
    require(project["target"] == lock["target"] == config["IDF_TARGET"] == "esp32", "target")
    require(versions == {"idf": "5.4.2", "espressif/esp32-camera": "2.1.4",
                         "espressif/esp_jpeg": "1.3.2"}, "dependency versions")
    require(project["project_version"] == "0.1.4", "firmware version")
    require({"esp_psram", "esp_wifi", "esp_http_server", "espressif__esp32-camera"}
            <= set(project["build_components"]), "native components")
    require("arduino" not in json.dumps(project["build_component_info"]).lower(), "Arduino component")
    for name, expected in {"ESPTOOLPY_FLASHSIZE_4MB": True, "SPIRAM": True,
                           "OV2640_SUPPORT": True, "CAMERA_CORE0": True,
                           "HTTPD_MAX_REQ_HDR_LEN": 1024}.items():
        require(config.get(name) == expected, f"{name}={config.get(name)}")
    require(flash["flash_settings"] == {"flash_mode": "dio", "flash_size": "4MB",
                                        "flash_freq": "40m"}, "flash settings")
    require(flash["flash_files"] == {"0x1000": "bootloader/bootloader.bin",
                                    "0x8000": "partition_table/partition-table.bin",
                                    "0x10000": project["app_bin"]}, "flash offsets")
    compiler = Path(project["c_compiler"])
    nm = compiler.with_name(compiler.name.removesuffix("gcc") + "nm")
    symbols = subprocess.check_output([nm, "--defined-only", build / project["app_elf"]], text=True)
    for symbol in ("app_main", "viewer_camera_ready", "esp_camera_init", "esp_camera_fb_get",
                   "esp_camera_fb_return", "viewer_routes", "stream_frame", "esp_wifi_start"):
        require(any(line.endswith(" T " + symbol) for line in symbols.splitlines()), symbol)
    image = (build / project["app_bin"]).read_bytes()
    require(0 < len(image) < 0x300000, "factory partition fit")
    print(f"PASS {project['project_name']} {project['project_version']} target=esp32")
    print(f"app bytes={len(image)} sha256={hashlib.sha256(image).hexdigest()}")


if __name__ == "__main__":
    verify(Path(sys.argv[1] if len(sys.argv) > 1 else "build"))
