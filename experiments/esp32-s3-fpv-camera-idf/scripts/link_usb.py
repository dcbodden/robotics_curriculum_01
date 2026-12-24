"""Record one cold boot on the same TTL USB adapter, with the control logger’s startup reset."""
import argparse
from pathlib import Path
import re
import time

BANNERS = {
    "A": r"firmware=camera-link version=2 boot=([0-9a-f]{8})",
    "N": r"firmware=rover_camera_idf version=0\.(?:3\.1|4\.[123]) idf=\S+ boot=([0-9a-f]{8}) reset_reason=\d+",
}
PROMPT = "select=d|v|w|c timeout_ms=5000 default=w"
PROMPTS = (PROMPT, "select=d|v|c timeout_ms=5000 default=c",
           "select=d|v|w|c timeout_ms=5000 default=c")


def record(port, stack, log):
    boot = None
    selected = stack == "A"
    deadline = time.monotonic() + 30
    while time.monotonic() < deadline:
        line = port.readline().decode(errors="replace").strip()
        if not line:
            continue
        print(line, file=log, flush=True)
        if line.startswith("firmware="):
            match = re.fullmatch(BANNERS[stack], line)
            if boot or not match:
                raise RuntimeError("Unexpected firmware or reset")
            boot = match[1]
        if boot and line.startswith(("rst:", "ESP-ROM:")):
            raise RuntimeError("Reset during collection")
        if boot and not selected and line in PROMPTS:
            port.write(b"d")
            selected = True
        if "FAIL stage=" in line or "phase=failed" in line or "mode=bringup" in line:
            raise RuntimeError("Diagnostic failed or selection missed")
        if not line.startswith("boot="):
            continue
        if not boot or not selected or not line.startswith(f"boot={boot} "):
            raise RuntimeError("Missing banner, selection or mismatched boot")
        if "phase=waiting " in line:
            deadline = time.monotonic() + 900
        if "phase=waiting " in line or " previous=" in line:
            print(line, flush=True)
        if "phase=done previous=" in line:
            return
    raise TimeoutError("Missing waiting banner or terminal phase")


def main():
    import serial
    from serial.tools.list_ports import comports

    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("stack", choices=BANNERS)
    parser.add_argument("port")
    parser.add_argument("output", type=Path)
    args = parser.parse_args()

    def identity(p):
        return p.vid, p.pid, p.location

    target = next((identity(p) for p in comports() if p.device == args.port), None)
    if not target or None in target:
        parser.error("Connect the identified TTL USB adapter first")

    def attached():
        return next((p.device for p in comports() if identity(p) == target), None)

    with args.output.open("x") as log:
        print("Unplug TTL USB for three seconds, then reconnect to the same port.", flush=True)
        while attached():
            time.sleep(.1)
        device = None
        while not device:
            time.sleep(.03)
            device = attached()
        port = serial.Serial(baudrate=115200, timeout=.5, exclusive=True)
        port.dtr = port.rts = False
        port.port = device
        with port:
            # The CH341 can enumerate after the S3 prints its ROM and app banners.
            # Match the original Arduino link logger on both stacks.
            port.rts = True
            time.sleep(.15)
            port.reset_input_buffer()
            port.rts = False
            print("startup_reset=RTS after_usb_reconnect=1", file=log, flush=True)
            record(port, args.stack, log)


if __name__ == "__main__":
    main()
