"""Join one USB diagnostic log with one netbook collect.py JSONL record."""
import argparse
import json
import re
from pathlib import Path
from statistics import median
import sys

from link_usb import BANNERS

CONTROL = Path(__file__).resolve().parents[2] / "esp32-s3-fpv-camera-baseline"
sys.path.insert(0, str(CONTROL / "scripts"))
import collect

PHASES = ("off", "idle", "active", "paused")
ORDER = ("requested", "off", "initializing", "idle", "active", "draining", "paused", "done")
PROFILE = "jpeg=640x480 quality=12 xclk_hz=20000000 buffers=1 memory=psram grab=when_empty"


def fields(line):
    return dict(token.split("=", 1) for token in line.split() if "=" in token)


def metrics(windows, links, found):
    out = {"windows": len(windows), "link_windows": len(links)}
    for key in ("fresh", "stale", "errors", "jpeg_bytes", "max_gap_us", "core0_ms", "core1_ms"):
        values = [int(w[key]) for w in windows if key in w]
        op = max if key in ("max_gap_us", "core0_ms", "core1_ms") else sum
        out[key] = op(values) if values and len(values) == len(windows) else None
    if windows and windows[0]["phase"] == "active":
        out["empty_windows"] = (sum(w.get("fresh") == "0" for w in windows)
                                if out["fresh"] is not None else None)
    out["mean_jpeg_bytes"] = (round(out["jpeg_bytes"] / out["fresh"], 2)
                              if out["fresh"] and out["jpeg_bytes"] is not None else None)
    rssi = [int(w["rssi"]) for w in links if w.get("stations") == "1" and int(w.get("rssi", 0))]
    out["ap_rssi_dbm"] = median(rssi) if rssi else None
    out["rssi_samples"] = len(rssi)
    out["disconnects_cumulative"] = int(links[-1]["disconnects"]) if links and "disconnects" in links[-1] else None
    for core in ("ticks0", "ticks1"):
        rows = [list(map(int, w.get(core, "").split(","))) for w in links if core in w]
        out[core] = None
        if rows and len(rows) == len(windows) and all(len(row) == 5 for row in rows):
            names = ("idle", "wifi", "tcpip", "camera", "other")
            out[core] = {name: sum(col) if name in ("idle", "other") or found.get(name + "_found") == "1" else None
                         for name, col in zip(names, zip(*rows))}
    return out


def report(stack, lines, client):
    problems = []
    banner = [line for line in lines if line.startswith("firmware=")]
    match = re.fullmatch(BANNERS[stack], banner[0]) if banner else None
    boot = match[1] if match else None
    net = collect.summarize(client)
    result = dict(stack=stack, boot=boot, netbook=net, issues=problems, usb={}, matched=[])
    if not boot or len(banner) != 1:
        problems.append("missing or unexpected firmware, or repeated banner")
        return result
    pos = lines.index(banner[0])
    result["firmware"] = banner[0]
    result["reset"] = fields(banner[0]).get("reset_reason") or next(
        (s.split(",")[0] for s in lines[:pos] if s.startswith("rst:")), None)
    rows = [fields(s) for s in lines if s.startswith("boot=")]
    if not result["reset"]:
        problems.append("missing reset evidence")
    if any(r["boot"] != boot for r in rows) or boot != net["boot"]:
        problems.append("boot mismatch")
    if any(s.startswith(("rst:", "ESP-ROM:")) or "FAIL stage=" in s for s in lines[pos+1:]):
        problems.append("USB reset or failure")
    if not client or client[0].get("phase") != "waiting" or client[0].get("result") != "ok":
        problems.append("missing waiting check")
    if net["terminal"] != "done" or sum(r["kind"] == "start" for r in client) != 1:
        problems.append("netbook reset, incomplete run or start count")
    if not any(s == f"boot={boot} {PROFILE}" for s in lines) or not any(
            r.get("phase") == "waiting" and r.get("channel") == "1" and
            r.get("auth") == "WPA2" and r.get("stations_max") == "1" for r in rows):
        problems.append("unverified diagnostic profile")
    if stack == "N" and not any(r.get("sensor_pid") == "0x3660" and r.get("init_rc") == "0" for r in rows):
        problems.append("missing native sensor confirmation")
    transitions = [r for r in rows if "previous" in r]
    result["transitions"] = transitions
    unavailable = stack == "N" and any(r.get("pause") == "unavailable" for r in rows)
    order = ORDER[:-2] + ("done",) if unavailable else ORDER
    if [(r["previous"], r["phase"]) for r in transitions] != list(zip(order, order[1:])):
        problems.append("USB phase sequence incomplete or inconsistent")
    replies = [r["phase"] for r in client if r["kind"] == "http" and r["result"] == "ok"]
    if any(p not in order for p in replies) or replies != sorted(replies, key=order.index):
        problems.append("netbook phases disagree with USB")
    if problems:
        return result

    found = {k: v for r in rows for k, v in r.items() if k.endswith("_found") or k == "sample_hz"}
    result["tasks"] = found
    result["start_result"] = next(r["result"] for r in client if r["kind"] == "start")
    for phase in PHASES:
        if phase == "paused" and unavailable:
            problems.append("paused unavailable")
            continue
        start = next(r for r in transitions if r["phase"] == phase)
        end = next(r for r in transitions if r["previous"] == phase)
        windows = [r for r in rows if r.get("phase") == phase and "window_ms" in r]
        links = [r for r in rows if r.get("phase") == phase and "stations" in r]
        data = metrics(windows, links, found)
        result["usb"][phase] = data
        elapsed = 0
        # Native snapshots truncate independently to milliseconds.
        valid = True
        for w in windows:
            now = int(w["elapsed_ms"])
            valid &= (now > elapsed and abs(now - elapsed - int(w["window_ms"])) <= 1
                      and abs(int(w["ms"]) - int(start["ms"]) - now) <= 1)
            elapsed = now
        data["duration_ms"] = elapsed
        if not valid or elapsed < 60000 or elapsed != int(end["elapsed_ms"]) or (
                abs(int(end["ms"]) - int(start["ms"]) - elapsed) > 1):
            problems.append(phase + " incomplete timing")
        elif phase in net["missing_coverage"]:
            problems.append(phase + " missing client coverage")
        elif [r["ms"] for r in links] != [r["ms"] for r in windows]:
            problems.append(phase + " missing link windows")
        elif phase == "active" and any(data[k] is None for k in ("fresh", "stale", "errors", "max_gap_us", "jpeg_bytes")):
            problems.append("active missing frame counters")
        elif phase == "paused" and not any(r.get("capture") == "stopped" and
                (stack == "A" or r.get("pause") == "verified") for r in rows):
            problems.append("paused stop unconfirmed")
        else:
            result["matched"].append(phase)
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("stack", choices=BANNERS)
    parser.add_argument("usb", type=Path)
    parser.add_argument("netbook", type=Path)
    args = parser.parse_args()
    rows = []
    truncated = False
    for line in args.netbook.read_text().splitlines():
        try:
            rows.append(json.loads(line))
        except json.JSONDecodeError:
            truncated = True
            break
    try:
        out = report(args.stack, args.usb.read_text(errors="replace").splitlines(), rows)
    except (IndexError, KeyError, TypeError, ValueError, AttributeError):
        out = dict(stack=args.stack, matched=[], issues=["malformed record, retain raw logs"])
    if truncated:
        out["matched"] = []
        out["issues"].append("invalid JSONL, only the prefix was read")
    print(json.dumps(out, indent=2))
    return 0 if out["matched"] == list(PHASES) or (
        out["matched"] == list(PHASES[:3]) and out["issues"] == ["paused unavailable"]) else 1


if __name__ == "__main__":
    sys.exit(main())
