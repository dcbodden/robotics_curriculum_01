# Native VGA viewer

## Start a bench session

Use [the verified build and TTL USB procedure](README.md#usb-bench-procedure-for-task-23) with private Wi-Fi settings, rover power disconnected and OTG empty. On 0.4.3, wait for the [Wi-Fi-first viewer](#wi-fi-first-troubleshooting) to start automatically. For the camera-first comparison below, select lowercase `v` within five seconds of the serial prompt at 115200 baud. Save the firmware version, application hash, boot ID, reset reason and startup log.

1. Require 16 MB flash, 8 MB PSRAM, OV3660 PID 0x3660, a passing decoded VGA frame and channel 11 network checks. The viewer keeps the camera initialized after returning that frame. An invalid configuration, camera check failure or AP startup failure prevents viewer startup.
2. Join **Rover-FPV-01** from the sole netbook and stay connected without internet. Open [the offline viewer](http://192.168.4.1/) over HTTP. Confirm the boot ID and channel. The page loads locally without requesting video.
3. Choose **Start video** and check motion. Use **Fullscreen** and Esc. Choose **Stop video** to end the stream. Wait for `stream=closed` before restarting. If the display freezes, record the failure before stopping it manually.
4. During a separate controls check, open [a competing stream](http://192.168.4.1/stream?test=second) on the same netbook. Expect HTTP 409 and “Stream already in use” while the original image keeps moving. Test explicit stop, abrupt tab closure and Wi-Fi loss separately. After each, verify a new stream starts on the same boot. These are task 4.2 checks.

## Wi-Fi-first troubleshooting

On 0.4.3 leave the serial input idle for five seconds or press `w`. On 0.4.2 press `w` explicitly. Confirm `mode=wifi_first`, `camera=off` and `PASS stage=network` before opening the page. Record association and page access before choosing **Start video**. The first accepted request triggers the memory, camera and VGA decode checks before sending video. Record startup delay including these checks. The camera stays initialized across later stops and restarts. A failed camera check requires a new boot. Use `v` for the camera-first matched comparison.

## What the firmware measures

The camera uses direct 640×480 sensor JPEG, quality 12, 20 MHz XCLK and one PSRAM buffer with WHEN_EMPTY. Startup decodes one image. The streaming loop checks the buffer, dimensions and JPEG markers and sends its original bytes without scaling, transcoding or drawing overlays.

One HTTP server on port 80 serves the page and hands an accepted `GET /stream` to an asynchronous worker. The Arduino control redirects to port 81. Native uses a close-delimited multipart response with a per-image Content-Length. The page uses a per-view ID for `POST /stop` so a failed second tab cannot accidentally stop the first. The ID coordinates tabs. Access is controlled by the one-station WPA2 AP.

The sender retries short nonblocking writes, yielding under backpressure. The HTTP header has a three-second budget. Each complete part gets its own three-second budget. A part shares its deadline across the MIME header, JPEG and final CRLF. A stalled send, malformed frame, camera acquisition failure, explicit stop or station loss ends the session. A stop during a driver read waits for that read to return. The driver buffer is returned before releasing ownership.

USB counters are cumulative per stream. Capture `stream=started`, `first`, periodic `running`, the terminal reason and `closed`. Successive snapshots give rates using 1000 × change in count / change in elapsed milliseconds. Use the actual elapsed time. Record the nearest snapshot boundaries and their offset from the filmed interval.

- `fresh` counts valid VGA frames with increasing driver timestamps after stream start. An older queued frame may be sent and counted as `stale`.
- `sent` and `jpeg_bytes` advance only after all bytes of the part have been accepted by the local socket. A captured frame can therefore count as fresh even if its write fails. Only the film establishes display delivery.
- `max_write_us` includes time spent retrying a part. `errors` and the terminal reason identify interruption. A peer closing a socket can appear as a send failure. Record deliberate stops separately.

## Measure visible motion

Use this procedure on both implementations for task 4.3. Keep diagnostic polling, competing tabs and disconnect tests out of the timed runs.

1. Keep the board, USB supply, lighting, scene, timer brightness, marked obstacles and distances fixed. Record the netbook, browser version, Wi-Fi power saving, placement, run order and boot identity. Use AN, NA, AN across cold boots. Tie the Arduino serial log to the run ID if it lacks a boot ID.
2. Aim the rover camera at a continuously changing millisecond stopwatch and the obstacles. Use a separate fixed-rate recording camera to film the physical stopwatch and the netbook view together. Prefer 60 FPS or faster. Check readability and the actual recording rate. Avoid timer wrap, variable recording rates and dropped recording frames. If evidence is unreadable, mark it incomplete.
3. Start filming before clicking **Start video**. Record page access, click-to-first-image and click-to-first-motion separately. Preserve failed starts. Set film frame zero to the first visibly changed timer image after the initial image. Observe 60 continuous seconds from there, including freezes. Record any stream loss, reset or unrecognizable obstacle.
4. Review frame by frame. Log every newly displayed timer reading, plus any repeated observations needed for delay samples. Include a final observation at or just after 60 seconds to confirm coverage. Use elapsed timer milliseconds on the same scale in both columns. Sample the physical timer in the same film frame at regular intervals, including during stalls. Leave unsampled source values blank.
5. Use the CSV header and units below. This short example illustrates an extended freeze on a 60 Hz recording.

```csv
frame,display_ms,source_ms
0,1000,1100
6,1100,
12,1100,1300
60,2000,2300
3600,61000,
```

```bash
python3 scripts/motion.py runs/01A.csv --rate 60
python3 -B test/test_motion.py
```

The calculator accepts rates such as `60000/1001`. It counts the first change and subsequent distinct updates before 60 seconds, divides by 60 and includes the final unchanged interval. The endpoint is excluded from the count. Delay equals physical timer minus displayed timer. For the example, expect three updates, 0.05 displayed FPS, 59 seconds unchanged, median delay 200 ms and worst delay 300 ms. Record the sampling schedule, film frame period (16.7 ms at 60 Hz), timer resolution and reading uncertainty. The calculator cannot detect omitted changes.

Require at least 600 visible updates, no unchanged interval of one second or longer, no reset or stream loss and recognizable obstacles on each of three native boots. Report 15 displayed FPS and delays below 200 ms as exploratory goals. Flag latency misses for teacher review. Preserve unsuccessful runs and report unavailable counters explicitly.
