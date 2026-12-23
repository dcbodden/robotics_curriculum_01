"""Log restart, memory, tuning, lighting or link trials on one TTL adapter. Run from the project directory."""
import argparse
from pathlib import Path
import re
import tempfile
import time

import serial
from serial.tools import list_ports

ARMS = ("control", "restart", "restart", "control", "control", "restart")
MEMORY = ("vga-psram", "qvga-psram", "qvga-dram")
LIGHT = ("bright", "dim")
TUNING = ("qvga-psram", "qvga-16mhz", "vga-psram", "vga-jpeg15", "vga-jpeg20")
PROFILES = MEMORY + ("qvga-16mhz", "vga-jpeg15", "vga-jpeg20")


def trial(device, arm, log):
    firmware = "camera-memory version=2" if arm in PROFILES else "reference-camera-pairs version=1"
    if arm in LIGHT:
        firmware = "camera-light version=1"
    elif arm == "pause":
        firmware = "camera-link version=2"
    choices = "|".join(PROFILES) if arm in PROFILES else "control|restart"
    with serial.Serial(device, 115200, timeout=1, exclusive=True) as port:
        # Obtain a complete banner even when the adapter enumerates late.
        port.dtr = False
        port.rts = True
        time.sleep(.15)
        port.reset_input_buffer()
        port.rts = False
        boot = None
        selected = arm == "pause" or arm in LIGHT
        deadline = time.monotonic() + 900
        while time.monotonic() < deadline:
            line = port.readline().decode(errors="replace").strip()
            if not line:
                continue
            print(line, file=log, flush=True)
            if "window_ms=" not in line and "ticks0=" not in line:
                print(line, flush=True)
            if line.startswith("firmware="):
                match = re.fullmatch(rf"firmware={firmware} boot=([0-9a-f]{{8}})", line)
                if boot or not match:
                    raise RuntimeError("Reset or unexpected firmware")
                boot = match[1]
            if boot and line == f"boot={boot} select={choices}" and not selected:
                port.write((arm + "\n").encode())
                selected = True
            if boot and line.startswith(f"boot={boot} arm=") and line.split()[1] != f"arm={arm}":
                raise RuntimeError("Unexpected trial selection")
            if "FAIL stage=" in line or "phase=failed" in line:
                raise RuntimeError("Board reported failure")
            if boot and selected and line.startswith(f"boot={boot} ") and "phase=done " in line:
                return
        raise RuntimeError("Timed out before completion")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("port")
    parser.add_argument("--first", default=1, type=int, choices=range(1, 7))
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--light", action="store_true", help="Log bright then dim at fixed VGA settings")
    mode.add_argument("--link", action="store_true", help="Log one capture pause comparison")
    mode.add_argument("--tuning", action="store_true", help="Compare QVGA clock and VGA JPEG settings")
    mode.add_argument("--memory", action="store_true", help="Run the three single-buffer comparisons")
    args = parser.parse_args()
    if args.light:
        schedule, prefix = LIGHT, "light"
    elif args.link:
        schedule, prefix = ("pause",), "link"
    elif args.tuning:
        schedule, prefix = TUNING, "tuning"
    elif args.memory:
        schedule, prefix = MEMORY, "memory"
    else:
        schedule, prefix = ARMS, "pair"
    if args.first > len(schedule):
        parser.error("Invalid first run for this schedule")
    folder = Path(".pio/runs")
    folder.mkdir(parents=True, exist_ok=True)
    adapter = next(p for p in list_ports.comports() if p.device == args.port)
    identity = (adapter.vid, adapter.pid, adapter.location)
    if None in identity:
        parser.error("USB identity and location required")

    def attached():
        return next((p.device for p in list_ports.comports()
                     if (p.vid, p.pid, p.location) == identity), None)

    for index, arm in enumerate(schedule, 1):
        if index < args.first:
            continue
        print(f"Run {index} {arm}: waiting for USB removal and reconnection", flush=True)
        while attached():
            time.sleep(.2)
        while not attached():
            time.sleep(.2)
        time.sleep(1)
        with tempfile.NamedTemporaryFile(mode="w", dir=folder, delete=False,
                                         prefix=f"{prefix}-{index}-{arm}-") as log:
            print(log.name, flush=True)
            trial(attached(), arm, log)


if __name__ == "__main__":
    main()
