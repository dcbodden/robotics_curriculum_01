"""Generate private C data without passing credentials to the compiler CLI."""
import json
from pathlib import Path
import sys
from tempfile import NamedTemporaryFile


def unique_fields(pairs):
    fields = dict(pairs)
    if len(fields) != len(pairs):
        raise ValueError("duplicate field")
    return fields


def load(path):
    try:
        data = json.loads(path.read_text(encoding="utf-8"), object_pairs_hook=unique_fields)
    except (OSError, ValueError, RecursionError):
        return None
    if not isinstance(data, dict) or set(data) != {"ssid", "passphrase"}:
        return None
    for key, minimum, maximum in (("ssid", 1, 32), ("passphrase", 8, 63)):
        value = data[key]
        if not (isinstance(value, str) and minimum <= len(value) <= maximum
                and value.isascii() and value.isprintable() and value.strip()):
            return None
    return data


def array(value):
    return "{" + ", ".join(str(c) for c in value.encode("ascii") + bytes(1)) + "}"


def generate(source, output):
    data = load(source)
    if data is None:
        print("SoftAP disabled (missing or invalid local settings)")
        content = "static const wifi_credentials_t credentials = {0};\n"
    else:
        content = ("static const wifi_credentials_t credentials = {\n"
                   f"    .ssid = {array(data['ssid'])},\n"
                   f"    .passphrase = {array(data['passphrase'])},\n"
                   "};\n")
    # Avoid a needless rebuild on unchanged settings. Replace stale data atomically.
    if output.is_file() and output.read_bytes() == content.encode("ascii"):
        output.chmod(0o600)
        return
    with NamedTemporaryFile(mode="w", dir=output.parent, delete=False) as tmp:
        tmp.write(content)
    Path(tmp.name).replace(output)


if __name__ == "__main__":
    generate(Path(sys.argv[1]), Path(sys.argv[2]))
