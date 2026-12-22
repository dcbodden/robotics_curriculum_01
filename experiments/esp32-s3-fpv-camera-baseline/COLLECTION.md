# Collect a camera diagnostic run

Use two computers. The USB host records the board. The Linux netbook
measures the SoftAP using [collect.py](scripts/collect.py). The collector
needs Python 3.8+ and Linux iputils ping. Copy just that script to the
netbook before joining the offline AP. No Python packages or Wi-Fi
credentials go in the collector.

## 1. Start the USB log

Use [camera-diagnostics v2](README.md#board-timed-diagnostic) and the
[journal controls](EXPERIMENT_JOURNAL.md#repeatable-conditions-for-new-runs).
Leave rover power disconnected. Close other monitors. From the experiment
directory on the USB host, identify the TTL port and substitute it below.

```sh
pio device list
mkdir -p .pio/runs
log=$(mktemp .pio/runs/serial-XXXXXX)
echo "$log"
pio device monitor --port /dev/ttyUSB0 --baud 115200 2>&1 | tee "$log"
```

If the banner is missing, press RST once before connecting the netbook.
Record the v2 banner, boot ID, settings and matching `phase=waiting`.
Keep the monitor open through `phase=done` or `phase=failed`, including
driver messages. Press Ctrl+C only afterward. A new banner ends an
unfinished record. Keep the original file and separate each boot by its
banner, even if several appear in one log. For another run use a fresh
file and boot. Never combine counts across resets.

## 2. Run on the netbook

Close viewer tabs. Join the camera AP as the only station, stay connected
without internet and confirm the gateway is 192.168.4.1. From the directory
containing the copied script, run

```sh
python3 --version
ping -n -c 1 -W 2 127.0.0.1
python3 collect.py collect run01.jsonl
```

Check that loopback works first. Resolve any ping permission or installation
error before testing. Use a new filename each run. The collector checks
the waiting board and ping utility, then sends **one** start request.
Leave the browser closed. Compare the printed boot ID with the USB log.
A lost start acknowledgement triggers observation without a second POST.

The board times off, idle and active independently. Expect about three
minutes. The collector stops on done, failed, a different boot, a return
to waiting or a 210-second observation limit plus any in-flight probes.
If interrupted, retain the partial file and continue watching serial.
To regenerate the table offline, run `python3 collect.py report run01.jsonl`.

## 3. Interpret and preserve the evidence

- Each JSON line is a completed attempt with monotonic start and end
  milliseconds relative to the netbook process. Setup checks and POST
  are excluded from measurement totals. GET /probe starts at most four
  times per second, one request at a time, with a two-second deadline.
  Ping runs independently at up to one per second. Its RTT comes from
  iputils, with an upper-bound flag for replies such as `time<1 ms`.
- HTTP counts include failures. Timeouts are a subset of bad requests.
  The slow count, median, nearest-rank p95 and maximum use successful
  replies only. Ping loss includes unanswered attempts and timeouts.
  Utility errors appear separately and invalidate the affected evidence.
  A dash means no usable sample.
- Successful replies carry the board phase at handling time. Ping and
  unsuccessful HTTP attempts inherit a phase only when fully bracketed by
  replies in the same phase and boot. Check uncertain samples and transition
  rows separately. Totals retain them. A new boot never contributes to the
  old boot's phase rows. Preserve the reset as an interruption.
- Match boot IDs and ordered phase markers against serial. Compare
  durations using each device's own clock. Do not subtract host timestamps
  from netbook timestamps. Flag long gaps, boundary uncertainty, missing
  phases, errors and incomplete logs in the [journal](EXPERIMENT_JOURNAL.md#append-one-record-per-boot).
  Keep the raw files privately with the run ID. A done marker alone cannot
  establish continuous capture or passing network performance.
- Review the [screening criteria](../../openspec/changes/investigate-esp32-s3-camera-network-performance/design.md#separate-the-clocks-and-workloads).
  Preserve a timeout as a failure even when the board reached done.

## Offline verification

From the experiment directory, run

```sh
python3 -B test/test_collect.py
mkdir -p .pio
g++ -std=c++11 -Wall -Wextra -Werror -Iinclude test/test_diagnostic_run.cpp -o .pio/test_diagnostic_run
.pio/test_diagnostic_run
```

The host simulation advances the firmware phase logic after one accepted
start with no subsequent client activity. The collector tests use synthetic
responses including stalled HTTP, loss and resets. For a separate physical
independence check, start from a fresh boot using the browser button and
immediately close the tab. Check all three 60-second spans and the terminal
marker over USB. Record this separately from measured network trials.

## Matched restart trials

Task 3.1 uses `reference-camera-pairs` and the same netbook script.
Do not open a second serial monitor. Keep the USB-only setup, cable,
host port, scene, lighting, netbook position and power mode fixed.

From the project directory on the USB host, substitute the verified TTL
port. The logger uses pySerial from the PlatformIO Python environment.

```sh
pio run -e reference-camera-pairs -t upload --upload-port /dev/ttyUSB0
~/.platformio/penv/bin/python -u scripts/pair_log.py /dev/ttyUSB0
```

The AP waits for a USB selection on every boot. The logger tracks the
adapter by USB location, vendor and product. For **each** row below,
unplug TTL USB for three seconds and reconnect it to the same port.
After enumeration the logger pulses reset to capture the full banner,
selects the arm once, then logs through done. Rejoin the AP on the
netbook and run `python3 collect.py collect pair01.jsonl` with the
listed filename. Wait for the table and serial completion before the
next power cycle. Leave the last run connected for review.

| Run | Pair | Arm | Netbook file |
| --- | --- | --- | --- |
| 1 | 1 | Control | `pair01.jsonl` |
| 2 | 1 | Restart | `pair02.jsonl` |
| 3 | 2 | Restart | `pair03.jsonl` |
| 4 | 2 | Control | `pair04.jsonl` |
| 5 | 3 | Control | `pair05.jsonl` |
| 6 | 3 | Restart | `pair06.jsonl` |

Both arms use the original reference configuration, including UXGA
initialization followed by VGA, JPEG 10, two PSRAM buffers, LATEST,
20 MHz XCLK and channel 1. The off and idle phases each last 60 seconds.
The worker then acquires both buffers before starting a 10,000 ms hold.
Only the restart arm calls the internal stop hook at 5,000 ms and the
start hook after returning both buffers. Both arms consume frames for
60 seconds after release. No video is sent. The collector groups
`holding` with transitions. Its duration includes acquisition, so use
the serial `held_ms` marker to check actual hold times.

Match `.pio/runs/pair-*` to netbook logs by boot ID. Check the arm,
hold time, all 60 active windows, gaps and terminal marker. Retain
timeouts and uncertain samples. A missing netbook terminal marker or
absent active responses limits the comparison even if serial reached
done. If interrupted, save the partial files and rerun the logger with
`--first N` for the next needed run and use a fresh netbook filename.
Follow the [rollback instructions](EXPERIMENT_JOURNAL.md#upload-and-restore-the-default-viewer)
when finished. The paired build needs an arm selection on each boot.
