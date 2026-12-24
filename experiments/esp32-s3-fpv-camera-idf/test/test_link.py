"""Offline USB replay and netbook protocol tests. Optional pinned binary checks."""
import asyncio
import io
import os
from pathlib import Path
import sys
import unittest
from contextlib import redirect_stdout
from unittest.mock import AsyncMock, Mock, patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))
import link_usb
from link_report import collect, report, ORDER, PHASES, PROFILE

BOOT = "12ab34cd"
BANNER = {"A": f"firmware=camera-link version=2 boot={BOOT}",
          "N": f"firmware=rover_camera_idf version=0.3.1 idf=5.4.2 boot={BOOT} reset_reason=1"}


def usb(stack="N", unavailable=False):
    lines = ["rst:0x1 (POWERON),boot:0x8", BANNER[stack]]
    if stack == "N":
        lines.append(link_usb.PROMPT)

    def emit(body):
        lines.append(f"boot={BOOT} {body}")

    emit("sample_hz=1000 wifi_found=1 tcpip_found=1")
    emit(PROFILE)
    emit("phase=waiting channel=1 auth=WPA2 stations_max=1 url=http://192.168.4.1/")
    previous, ms, elapsed = "requested", 12000, 0
    for phase in ORDER[1:]:
        if phase == "paused" and unavailable:
            continue
        emit(f"ms={ms} phase={phase} previous={previous} elapsed_ms={elapsed}")
        previous = phase
        if phase == "initializing":
            emit("camera_found=1 init_rc=0 sensor_pid=0x3660" if stack == "N" else "camera_found=1")
            elapsed = 350
            ms += elapsed
        elif phase == "draining":
            emit("capture=unverified pause=unavailable" if unavailable else
                 "capture=stopped pause=verified" if stack == "N" else "capture=stopped")
            elapsed = 50
            ms += elapsed
        elif phase in PHASES:
            for second in range(1, 61):
                ms += 1000
                elapsed = second * 1000
                prefix = f"ms={ms} phase={phase} "
                emit(prefix + "stations=1 rssi=-52 disconnects=0 ticks0=950,30,10,5,5 ticks1=990,0,0,0,10")
                active = phase == "active"
                fresh = 10 if active and second != 2 else 0
                gap = {1: 200000, 2: 1200000, 3: 1400000}.get(second, 100000) if active else 0
                emit(prefix + f"elapsed_ms={elapsed} window_ms=1000 fresh={fresh} stale=0 errors=0 "
                     f"jpeg_bytes={fresh*2000} max_gap_us={gap} core0_ms=10 core1_ms=11")
    return lines


def net(phases=PHASES):
    rows = []

    def add(kind, start, result="ok", duration=10, **kwargs):
        rows.append(dict(kind=kind, start_ms=start, end_ms=start+duration, result=result, **kwargs))

    add("check", 0, boot=BOOT, phase="waiting")
    add("start", 15)
    for i, phase in enumerate(phases):
        base = 50 + i*60000
        add("http", base, boot=BOOT, phase=phase)
        add("ping", base+50)
        add("http", base+100, "timeout", 2000)
        add("http", base+2200, boot=BOOT, phase=phase, duration=1000)
        add("http", base+4000, "timeout", 2000)
        add("ping", base+6100, "loss")
    add("http", base+60000, boot=BOOT, phase="done")
    return rows


class Port(io.BytesIO):
    def __init__(self, lines):
        super().__init__("\n".join(lines).encode())
        self.sent = []

    def write(self, data):
        self.sent.append(data)

    def readline(self):
        data = super().readline()
        if not data:
            raise EOFError()
        return data


def replay(lines, stack):
    port = Port(lines)
    log = io.StringIO()
    with redirect_stdout(io.StringIO()):
        link_usb.record(port, stack, log)
    return port.sent, log.getvalue().splitlines()


class LinkTest(unittest.TestCase):
    def test_both(self):
        for stack in "AN":
            writes, lines = replay(usb(stack), stack)
            self.assertEqual(writes, [b"d"] if stack == "N" else [])
            result = report(stack, lines, net())
            self.assertEqual(result["matched"], list(PHASES))
            active = result["usb"]["active"]
            self.assertEqual(active["fresh"], 590)
            self.assertEqual(active["mean_jpeg_bytes"], 2000)
            self.assertEqual(active["empty_windows"], 1)
            self.assertEqual(active["max_gap_us"], 1400000)
            self.assertEqual(active["ticks0"]["idle"], 57000)

    def test_ambiguous_and_timeouts(self):
        summary = report("N", usb(), net())["netbook"]["phases"]
        self.assertEqual(summary["off"]["timeouts"], 1)
        self.assertEqual(summary["off"]["slow"], 1)
        self.assertEqual(summary["off"]["p95_ms"], 1000)
        self.assertEqual(summary["uncertain"]["timeouts"], 4)
        self.assertEqual(summary["uncertain"]["lost"], 4)
        self.assertEqual(summary["off"]["lost"], 0)

    def test_resets_mismatch_and_truncation(self):
        for lines in (usb()[:6]+usb(), usb()[:6]+["rst:0x8"]+usb()[6:], usb("A")):
            with self.assertRaises(RuntimeError):
                replay(lines, "N")
            self.assertFalse(report("N", lines, net())["matched"])
        rows = net()
        rows[0]["boot"] = "aa111111"
        self.assertFalse(report("N", usb(), rows)["matched"])
        rows = net()
        rows[-1]["boot"] = "deadbeef"
        self.assertEqual(report("N", usb(), rows)["netbook"]["terminal"], "reset")
        self.assertFalse(report("N", usb()[:-1], net())["matched"])
        self.assertFalse(report("N", usb(), net()[:-1])["matched"])

    def test_missing(self):
        rows = net()
        rows.extend(dict(kind="link", start_ms=t, end_ms=t+1, result="ok", **c)
                    for t, c in zip(range(110, 160, 10), [
                        {"tx_retries": 7}, {}, {"tx_retries": 13}, {"tx_retries": 1}, {"tx_retries": 3}]))
        stats = report("N", usb(), rows)["netbook"]["links"]["off"]
        self.assertEqual(stats["tx_retries"], 2)
        self.assertEqual(stats["tx_retries_intervals"], 1)
        self.assertIsNone(stats["tx_packets"])
        lines = [s.replace("max_gap_us=1400000 ", "") for s in usb()]
        result = report("N", lines, net())
        self.assertIsNone(result["usb"]["active"]["max_gap_us"])
        self.assertEqual(result["matched"], ["off", "idle", "paused"])
        self.assertNotIn("active", report("N", [s for s in usb() if "max_gap_us=1400000" not in s], net())["matched"])

    def test_pause_and_phase_disagreement(self):
        lines = usb(unavailable=True)
        self.assertEqual(report("N", lines, net(PHASES[:3]))["matched"], list(PHASES[:3]))
        self.assertFalse(report("N", lines, net())["matched"])
        lines = [s.replace("pause=verified", "pause=unknown") for s in usb()]
        self.assertNotIn("paused", report("N", lines, net())["matched"])

    def test_partial_jsonl(self):
        import json
        import tempfile
        import link_report

        with tempfile.TemporaryDirectory() as folder:
            board, client = Path(folder)/"usb", Path(folder)/"client"
            board.write_text("\n".join(usb()))
            client.write_text("\n".join(map(json.dumps, net()))+"\n{")
            output = io.StringIO()
            with patch.object(sys, "argv", ["report", "N", str(board), str(client)]), redirect_stdout(output):
                self.assertEqual(link_report.main(), 1)
            result = json.loads(output.getvalue())
            self.assertFalse(result["matched"])
            self.assertEqual(result["netbook"]["boot"], BOOT)

    def test_usb_timeout(self):
        with patch("link_usb.time.monotonic", side_effect=[0, 31]), self.assertRaises(TimeoutError):
            replay([], "A")

    @unittest.skipUnless(os.getenv("A_BIN") and os.getenv("N_BIN"), "provide both local firmware images")
    def test_built_protocols(self):
        async def request(body, start):
            reader = asyncio.StreamReader()
            reader.feed_data(f"HTTP/1.1 200 OK\r\nContent-Length: {len(body)}\r\n\r\n".encode()+body)
            reader.feed_eof()
            writer = Mock()
            writer.drain = AsyncMock()
            with patch.object(collect.asyncio, "open_connection", return_value=(reader, writer)):
                result = await collect.request(start)
            route = b"POST /start " if start else b"GET /probe "
            self.assertTrue(writer.write.call_args.args[0].startswith(route))
            return result

        for stack in "AN":
            image = Path(os.environ[stack+"_BIN"]).read_bytes()
            def fmt(prefix):
                pos = image.index(prefix)
                return image[pos:].split(b"\0", 1)[0].strip()
            self.assertTrue(b" link_trial=1" in image)
            for phase in ("waiting", *ORDER):
                body = fmt(b"<h1>Camera diagnostics" if stack == "A" else b"<h1>Diagnostic profile") % (int(BOOT, 16), phase.encode(), b" link_trial=1" if phase=="waiting" else b"")
                reply = asyncio.run(request(body, False))
                self.assertEqual((reply["boot"], reply["phase"]), (BOOT, phase))
                self.assertEqual(bool(reply.get("link_trial")), phase=="waiting")
            self.assertEqual(asyncio.run(request(fmt(b"Started."), True)), {})
            formats = [fmt(b"boot=%08x ms=%u phase=%s "+key) for key in (b"stations=", b"elapsed_ms=", b"previous=")]
            lines = usb(stack)
            banner = fmt(b"firmware=")
            # The native app descriptor starts at byte 32 with version at offset 16.
            args = ((int(BOOT, 16),) if stack == "A" else
                    (b"rover_camera_idf", image[48:80].split(b"\0", 1)[0], b"5.4.2", int(BOOT, 16), 1))
            lines[1] = (banner % args).decode()
            for i, s in enumerate(lines):
                if " ms=" not in s:
                    continue
                w = dict(pair.split("=") for pair in s.split())
                index = 0 if "stations" in w else 1 if "window_ms" in w else 2
                args = [int(BOOT, 16), int(w["ms"]), w["phase"].encode()]
                if index == 0:
                    args += [1, -52, 0, 950,30,10,5,5,990,0,0,0,10]
                elif index == 1:
                    args += [int(w["elapsed_ms"]),1000,int(w["fresh"]),0,0,float(w["fresh"]),
                             int(w["jpeg_bytes"]),0,0,int(w["max_gap_us"]),10,11,200000,150000]
                else:
                    args += [w["previous"].encode(),int(w["elapsed_ms"])]
                lines[i] = (formats[index].replace(b"%zu", b"%u") % tuple(args)).decode()
            self.assertEqual(report(stack, replay(lines, stack)[1], net())["matched"], list(PHASES))


if __name__ == "__main__":
    unittest.main()
