"""Offline collector checks. No board, radio or ICMP privileges needed."""
import asyncio
import io
import json
from pathlib import Path
import sys
import unittest
from unittest.mock import AsyncMock, Mock, patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))
import collect

BOOT = "abcdef01"


def probe(ms, phase="off", boot=BOOT, duration=20):
    return dict(kind="http", start_ms=ms, end_ms=ms+duration, result="ok",
                phase=phase, boot=boot)


def summary(*rows):
    return collect.summarize([dict(kind="check", boot=BOOT), *rows])


class Results(unittest.TestCase):
    def test_percentiles(self):
        rows = [probe(i*250, duration=i) for i in range(1, 20)]
        rows.append(probe(5000, duration=1000))
        rows.append(dict(kind="http", result="timeout", start_ms=6100, end_ms=8100))
        rows.append(dict(kind="http", result="error", start_ms=8200, end_ms=8250))
        stats = collect.stats(rows)
        self.assertEqual((stats["http"], stats["ok"], stats["failed"]), (22, 20, 2))
        self.assertEqual((stats["timeouts"], stats["slow"]), (1, 1))
        self.assertEqual((stats["median_ms"], stats["p95_ms"], stats["max_ms"]),
                         (10.5, 19, 1000))
        self.assertIsNone(collect.stats([])["p95_ms"])

    def test_icmp(self):
        self.assertEqual(collect.ping_result(0, b"icmp_seq=1 time=1.32 ms")["rtt_ms"], 1.32)
        self.assertTrue(collect.ping_result(0, b"time<1 ms")["upper_bound"])
        self.assertEqual(collect.ping_result(1, b"")["result"], "loss")
        self.assertEqual(collect.ping_result(2, b"")["result"], "error")
        stats = collect.stats([dict(kind="ping", result=r)
                               for r in ("ok", "ok", "loss", "timeout", "error")])
        self.assertEqual((stats["ping_sent"], stats["lost"], stats["ping_errors"]), (4, 2, 1))
        self.assertEqual(stats["loss_pct"], 50)
        self.assertIsNone(collect.stats([])["loss_pct"])

    def test_boundaries(self):
        timeout = dict(kind="http", result="timeout", start_ms=250, end_ms=2250)
        ping = dict(kind="ping", result="loss", start_ms=500, end_ms=2500)
        phases = summary(probe(0), timeout, ping, probe(2600), probe(2900, "idle"))["phases"]
        self.assertEqual(phases["off"]["timeouts"], 1)
        self.assertEqual(phases["off"]["lost"], 1)
        result = summary(probe(0), timeout, ping, probe(2600, "idle"))
        self.assertEqual(result["terminal"], "incomplete")
        self.assertEqual(result["phases"]["uncertain"]["lost"], 1)
        self.assertEqual(result["phases"]["uncertain"]["timeouts"], 1)

    def test_link(self):
        fields = collect.station_stats("Station hidden\n signal: -46 dBm\n tx retries: 34\n tx failed: 2")
        self.assertEqual(fields, dict(signal=-46, tx_retries=34, tx_failed=2))
        def sample(ms, n):
            return dict(kind="link", result="ok", start_ms=ms, end_ms=ms+5, tx_retries=n)
        data = summary(probe(0, "active"), sample(40, 1), probe(100, "active"),
                       sample(150, 30), probe(200, "paused"), sample(230, 42),
                       sample(240, 48), sample(250, 0), probe(300, "paused"))
        self.assertIsNone(data["links"]["active"]["tx_retries"])
        self.assertEqual(data["links"]["paused"]["tx_retries"], 6)
        self.assertIsNone(data["links"]["paused"]["signal_dbm"])
        self.assertEqual(data["links"]["paused"]["samples"], 3)

    def test_reset(self):
        result = summary(probe(0), probe(500, "waiting", "12345678"))
        self.assertEqual(result["terminal"], "reset")
        self.assertEqual(result["phases"]["off"]["http"], 1)
        self.assertEqual(result["phases"]["uncertain"]["http"], 1)
        self.assertEqual(summary(probe(500, "failed"))["terminal"], "failed")


class Transport(unittest.IsolatedAsyncioTestCase):
    async def test_missing_reply(self):
        async def stall(start):
            await asyncio.sleep(60)
        with patch.object(collect, "TIMEOUT", .01), patch.object(collect, "request", stall):
            self.assertEqual(await collect.http(), dict(result="timeout"))

    async def test_diagnostic_response(self):
        reader = asyncio.StreamReader()
        body = b"<h1>Camera diagnostics</h1>boot=abcdef01 phase=idle"
        reader.feed_data(b"HTTP/1.1 200 OK\r\nContent-Length: %d\r\n\r\n" % len(body) + body)
        writer = Mock(drain=AsyncMock())
        with patch.object(asyncio, "open_connection", return_value=(reader, writer)):
            self.assertEqual(await collect.http(), dict(result="ok", boot=BOOT, phase="idle"))
        writer.close.assert_called_once()

    async def test_auto_link(self):
        log = io.StringIO()
        responses = [dict(result="ok", phase="waiting", boot=BOOT, link_trial=True),
                     dict(result="ok"), dict(result="ok", phase="paused", boot=BOOT),
                     dict(result="ok", phase="done", boot=BOOT)]
        with patch.object(collect, "http", side_effect=responses), \
             patch.object(collect, "ping", return_value=dict(result="ok")), \
             patch.object(collect, "link", return_value=dict(result="unavailable")):
            await collect.collect(log)
        rows = list(map(json.loads, log.getvalue().splitlines()))
        self.assertTrue(any(r["kind"] == "link" for r in rows))
        self.assertEqual(collect.summarize(rows)["terminal"], "done")

    async def test_ping_during_http_stall(self):
        log = io.StringIO()
        waiting = asyncio.Event()
        ping_received = asyncio.Event()

        async def fake_http(start=False):
            if start:
                waiting.set()
                return dict(result="ok")
            if not waiting.is_set():
                return dict(result="ok", phase="waiting", boot=BOOT)
            await asyncio.wait_for(ping_received.wait(), .5)
            return dict(result="ok", phase="done", boot=BOOT)

        async def fake_ping():
            if waiting.is_set():
                ping_received.set()
            return dict(result="ok", rtt_ms=1)

        with patch.object(collect, "http", fake_http), patch.object(collect, "ping", fake_ping):
            await collect.collect(log)
        report = collect.summarize(list(map(json.loads, log.getvalue().splitlines())))
        self.assertEqual(report["total"]["ping_sent"], 1)
        self.assertEqual(report["terminal"], "done")
        self.assertEqual(report["missing_coverage"], list(collect.PHASES))

    async def test_start_once_and_stop_on_reset(self):
        log = io.StringIO()
        responses = [dict(result="ok", phase="waiting", boot=BOOT), dict(result="timeout"),
                     dict(result="ok", phase="off", boot=BOOT),
                     dict(result="ok", phase="waiting", boot="12345678")]
        with patch.object(collect, "http", side_effect=responses), \
             patch.object(collect, "ping", return_value=dict(result="ok", rtt_ms=1)):
            await collect.collect(log)
        rows = list(map(json.loads, log.getvalue().splitlines()))
        self.assertEqual(sum(r["kind"] == "start" for r in rows), 1)
        self.assertEqual(collect.summarize(rows)["terminal"], "reset")


if __name__ == "__main__":
    unittest.main()
