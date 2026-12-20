"""Exercise the PlatformIO hook in a temporary directory with synthetic data."""
import io
import json
import runpy
import tempfile
from contextlib import redirect_stdout
from pathlib import Path
from unittest.mock import Mock

project = Path(__file__).resolve().parents[1]
with tempfile.TemporaryDirectory() as tmp:
    folder = Path(tmp)
    local = folder / "wifi.local.json"
    env = Mock()
    # Run the same generator as PlatformIO, isolating both inputs and outputs.
    prepare = runpy.run_path(str(project / "scripts/credentials.py"))["prepare"]
    env.subst.side_effect = {"$PROJECT_DIR": tmp, "$BUILD_DIR": tmp}.__getitem__

    def check(expected):
        log = io.StringIO()
        with redirect_stdout(log):
            prepare(env)
        header = (folder / "generated/wifi_settings.h").read_text()
        assert f'error[] = "{expected}"' in header
        assert (f"SoftAP disabled: wifi.local.json {expected}\n" if expected else "") == log.getvalue()
        assert ("passphrase[] = {0};" in header) == bool(expected)

    check("missing")
    local.write_text((project / "wifi.example.json").read_text())
    check("invalid_passphrase")
    local.write_text('{"passphrase": "never-log-this"')
    check("invalid_file")
    for password in (None, 12345678, "short", " " * 10, "x" * 64, "bad\0value", "bad\nvalue"):
        local.write_text(json.dumps(dict(ssid="FPV", passphrase=password)))
        check("invalid_passphrase")
    for ssid in ("", "x" * 33, "bad\0ssid"):
        local.write_text(json.dumps(dict(ssid=ssid, passphrase="never-log-this")))
        check("invalid_ssid")
    for size in (8, 63):
        local.write_text(json.dumps(dict(ssid="x" * 32, passphrase="y" * size)))
        check("")
    local.unlink()
    check("missing")

print("Credential checks passed")
