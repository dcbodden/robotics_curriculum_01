"""Prepare the private SoftAP settings without putting secrets on the compiler command line."""
import json
from pathlib import Path


def printable(value, minimum, maximum):
    return (isinstance(value, str) and minimum <= len(value) <= maximum
            and value.isascii() and value.isprintable() and bool(value.strip()))


def load_settings(path):
    try:
        settings = json.loads(path.read_text(encoding="utf-8"))
    except FileNotFoundError:
        return "missing", "", ""
    except (OSError, ValueError):
        return "invalid_file", "", ""

    if not isinstance(settings, dict) or not printable(settings.get("ssid"), 1, 32):
        return "invalid_ssid", "", ""
    if not printable(settings.get("passphrase"), 8, 63):
        return "invalid_passphrase", "", ""
    return "", settings["ssid"], settings["passphrase"]


def array(value):
    # Literal bytes avoid quoting rules and keep source diagnostics redacted.
    return "{" + ", ".join(str(ord(c)) for c in value + "\0") + "}"


def prepare(env):
    source = Path(env.subst("$PROJECT_DIR")) / "wifi.local.json"
    error, ssid, password = load_settings(source)
    if error:
        print("SoftAP disabled: wifi.local.json " + error)

    # Reevaluate every build, including after deleting a previously valid file.
    folder = Path(env.subst("$BUILD_DIR")) / "generated"
    folder.mkdir(parents=True, exist_ok=True)
    header = folder / "wifi_settings.h"
    content = (
        "#pragma once\nnamespace wifi_settings {\n"
        f'constexpr char error[] = "{error}";\n'
        f"constexpr char ssid[] = {array(ssid)};\n"
        f"constexpr char passphrase[] = {array(password)};\n"
        "}\n"
    )
    if not header.exists() or header.read_text() != content:
        header.touch(mode=0o600)
        header.chmod(0o600)
        header.write_text(content)
    env.Append(CPPPATH=[str(folder)])
