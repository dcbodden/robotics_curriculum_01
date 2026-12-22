"""Log six cold boots on one TTL adapter. Run from the project directory."""
import argparse
from pathlib import Path
import re
import tempfile
import time

import serial
from serial.tools import list_ports

ARMS = ("control", "restart", "restart", "control", "control", "restart")


def trial(device, arm, log):
    with serial.Serial(device, 115200, timeout=1, exclusive=True) as port:
        # Obtain a complete banner even when the adapter enumerates late.
        port.dtr = False
        port.rts = True
        time.sleep(.15)
        port.reset_input_buffer()
        port.rts = False
        boot = None
        selected = False
        deadline = time.monotonic() + 900
        while time.monotonic() < deadline:
            line = port.readline().decode(errors="replace").strip()
            if not line:
                continue
            print(line, file=log, flush=True)
            if "window_ms=" not in line:
                print(line, flush=True)
            if line.startswith("firmware="):
                match = re.fullmatch(r"firmware=reference-camera-pairs version=1 boot=([0-9a-f]{8})", line)
                if boot or not match:
                    raise RuntimeError("Reset or unexpected firmware")
                boot = match[1]
            if boot and line == f"boot={boot} select=control|restart" and not selected:
                port.write((arm + "\n").encode())
                selected = True
            if "FAIL stage=" in line or "phase=failed" in line:
                raise RuntimeError("Board reported failure")
            if boot and selected and line.startswith(f"boot={boot} ") and "phase=done " in line:
                return
        raise RuntimeError("Timed out before completion")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("port")
    parser.add_argument("--first", default=1, type=int, choices=range(1, 7))
    args = parser.parse_args()
    folder = Path(".pio/runs")
    folder.mkdir(parents=True, exist_ok=True)
    adapter = next(p for p in list_ports.comports() if p.device == args.port)
    identity = (adapter.vid, adapter.pid, adapter.location)
    if None in identity:
        parser.error("USB identity and location required")

    def attached():
        return next((p.device for p in list_ports.comports()
                     if (p.vid, p.pid, p.location) == identity), None)

    for index, arm in enumerate(ARMS, 1):
        if index < args.first:
            continue
        print(f"Run {index} {arm}: waiting for USB removal and reconnection", flush=True)
        while attached():
            time.sleep(.2)
        while not attached():
            time.sleep(.2)
        time.sleep(1)
        with tempfile.NamedTemporaryFile(mode="w", dir=folder, delete=False,
                                         prefix=f"pair-{index}-{arm}-") as log:
            print(log.name, flush=True)
            trial(attached(), arm, log)


if __name__ == "__main__":
    main()
