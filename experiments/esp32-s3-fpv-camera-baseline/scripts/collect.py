"""Offline Linux netbook collector for the camera-diagnostics SoftAP."""
import argparse
import asyncio
import bisect
import json
import math
import os
from pathlib import Path
import re
import shutil
import statistics
import time

HOST = "192.168.4.1"
TIMEOUT = 2.0
PHASES = ("off", "idle", "active")
STATUS = re.compile(rb"boot=([0-9a-f]{8}) phase=([a-z]+)")


async def request(start=False):
    reader, writer = await asyncio.open_connection(HOST, 80)
    try:
        route = "POST /start" if start else "GET /probe"
        writer.write((f"{route} HTTP/1.1\r\nHost: {HOST}\r\n"
                      "Connection: close\r\nContent-Length: 0\r\n\r\n").encode())
        await writer.drain()
        headers = await reader.readuntil(b"\r\n\r\n")
        length = re.search(rb"(?im)^content-length: *(\d+)\r?$", headers)
        if headers.split()[1:2] != [b"200"] or not length or int(length[1]) > 1024:
            raise ValueError("unexpected HTTP response")
        body = await reader.readexactly(int(length[1]))
        if start and body.startswith(b"Started."):
            return {}
        match = STATUS.search(body)
        if not match:
            raise ValueError("missing status")
        return dict(boot=match[1].decode(), phase=match[2].decode())
    finally:
        writer.close()


async def http(start=False):
    try:
        return dict(result="ok", **await asyncio.wait_for(request(start), TIMEOUT))
    except asyncio.TimeoutError:
        return dict(result="timeout")
    except (OSError, ValueError, asyncio.IncompleteReadError, asyncio.LimitOverrunError):
        return dict(result="error")


async def ping():
    proc = await asyncio.create_subprocess_exec(
        "ping", "-n", "-c", "1", "-W", "2", HOST, env=dict(os.environ, LC_ALL="C"),
        stdout=asyncio.subprocess.PIPE, stderr=asyncio.subprocess.DEVNULL)
    try:
        output, _ = await asyncio.wait_for(proc.communicate(), TIMEOUT + 0.25)
    except asyncio.TimeoutError:
        if proc.returncode is None:
            proc.kill()
        await proc.wait()
        return dict(result="timeout")
    return ping_result(proc.returncode, output)


def ping_result(code, output):
    if code == 1:
        return dict(result="loss")
    match = re.search(rb"time([=<])([0-9.]+) ms", output)
    if code or not match:
        return dict(result="error")
    return dict(result="ok", rtt_ms=float(match[2]), upper_bound=match[1] == b"<")


async def collect(log):
    origin = time.monotonic()
    stop = asyncio.Event()

    async def sample(kind, operation):
        before = time.monotonic()
        result = await operation()
        after = time.monotonic()
        row = dict(kind=kind, start_ms=(before-origin)*1000, end_ms=(after-origin)*1000,
                   **result)
        print(json.dumps(row), file=log, flush=True)
        return row

    initial = await sample("check", http)
    if initial.get("phase") != "waiting":
        raise SystemExit("Expected a waiting board. Check the AP, firmware and reset state.")
    if (await sample("ping_check", ping))["result"] == "error":
        raise SystemExit("Check Linux iputils ping and its permissions.")
    boot = initial["boot"]
    started = await sample("start", lambda: http(True))
    if started["result"] != "ok":
        print("Start unconfirmed. Observing without retrying.")
    print(f"Watching boot {boot}. Keep the USB log running through the terminal phase.", flush=True)
    deadline = time.monotonic() + 210

    async def poll(kind, operation, interval):
        while not stop.is_set() and time.monotonic() < deadline:
            before = time.monotonic()
            row = await sample(kind, operation)
            if kind == "http" and row["result"] == "ok":
                if row["boot"] != boot or row["phase"] in ("waiting", "done", "failed"):
                    stop.set()
            await asyncio.sleep(max(0, interval - (time.monotonic() - before)))

    await asyncio.gather(poll("http", http, 0.25), poll("ping", ping, 1.0))


def stats(rows):
    http_rows = [r for r in rows if r["kind"] == "http"]
    times = sorted(r["end_ms"] - r["start_ms"] for r in http_rows if r["result"] == "ok")
    pings = [r["result"] for r in rows if r["kind"] == "ping"]
    lost = pings.count("loss") + pings.count("timeout")
    sent = len(pings) - pings.count("error")
    return dict(http=len(http_rows), ok=len(times), failed=len(http_rows)-len(times),
                timeouts=sum(r["result"] == "timeout" for r in http_rows),
                slow=sum(t >= 1000 for t in times),
                median_ms=round(statistics.median(times), 2) if times else None,
                p95_ms=round(times[math.ceil(.95*len(times))-1], 2) if times else None,
                max_ms=round(times[-1], 2) if times else None,
                ping_sent=sent, lost=lost, ping_errors=pings.count("error"),
                loss_pct=round(100*lost/sent, 2) if sent else None)


def summarize(rows):
    boot = rows[0].get("boot") if rows and rows[0]["kind"] == "check" else None
    probes = [r for r in rows if r["kind"] in ("http", "ping")]
    good = [r for r in probes if r["kind"] == "http" and r["result"] == "ok"]
    starts = [r["start_ms"] for r in good]
    ends = [r["end_ms"] for r in good]
    groups = {key: [] for key in (*PHASES, "transition", "uncertain")}
    for row in probes:
        # Successful HTTP replies identify their own server-side phase. Infer
        # other samples only between two complete replies from the same phase.
        key = "uncertain"
        if "phase" in row and row["boot"] == boot:
            key = row["phase"]
        elif "phase" not in row:
            i = bisect.bisect_right(ends, row["start_ms"]) - 1
            j = bisect.bisect_left(starts, row["end_ms"])
            if i >= 0 and j < len(good):
                left, right = good[i], good[j]
                if left["boot"] == right["boot"] == boot and left["phase"] == right["phase"]:
                    key = left["phase"]
        groups[key if key in groups else "transition"].append(row)
    state = "incomplete"
    if any(r["boot"] != boot or r["phase"] == "waiting" for r in good):
        state = "reset"
    elif good and good[-1]["phase"] in ("done", "failed"):
        state = good[-1]["phase"]
    phases = {key: stats(group) for key, group in groups.items()}
    missing = [key for key in PHASES if not phases[key]["ok"] or not phases[key]["ping_sent"]]
    return dict(boot=boot, terminal=state, missing_coverage=missing,
                total=stats(probes), phases=phases)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("mode", choices=["collect", "report"])
    parser.add_argument("file", type=Path)
    args = parser.parse_args()
    if args.mode == "collect":
        if not shutil.which("ping"):
            parser.error("Install Linux iputils ping first.")
        with args.file.open("x") as log:
            try:
                asyncio.run(collect(log))
            except KeyboardInterrupt:
                print("Interrupted. Retaining partial results.")
    with args.file.open() as log:
        report = summarize([json.loads(line) for line in log])
    print(f"Boot {report['boot']}  terminal {report['terminal']}  "
          f"missing coverage {report['missing_coverage']}")
    print("phase       HTTP  bad  timeout  >=1s   median    p95    max (ms)   ping lost/sent  loss%  errors")
    for name, s in [*report["phases"].items(), ("total", report["total"])]:
        values = [str(s[k]) if s[k] is not None else "-"
                  for k in ("median_ms", "p95_ms", "max_ms", "loss_pct")]
        print(f"{name:10} {s['http']:5} {s['failed']:4} {s['timeouts']:8} {s['slow']:5} "
              f"{values[0]:>8} {values[1]:>7} {values[2]:>9} "
              f"{s['lost']:9}/{s['ping_sent']:<5} {values[3]:>6} {s['ping_errors']:6}")


if __name__ == "__main__":
    main()
