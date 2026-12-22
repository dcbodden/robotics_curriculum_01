# FPV network and frame rate test plan

This is a proposed diagnostic sequence for task 4.1. Keep the rover disconnected and use USB power. Preserve the current firmware profiles as controls. Record runs separately from the later profile qualification trials.

## Evidence and priorities

The [bench log](README.md#capture-pause-comparison) shows stalls without video traffic. The clock-only test stayed responsive. Holding both buffers still produced a 42.36 s request. Pausing capture improved the median, but one request took 8.502 s. After restart, all ten requests took 29–51 ms. The firmware acquired one new frame. Continuous capture during that final interval remains unverified.

The installed Arduino ESP32-S3 `qio_opi/include/sdkconfig.h` selects 80 MHz PSRAM, 32-byte data cache lines, camera, Wi-Fi and lwIP tasks on core 0, and Arduino on core 1. This makes contention plausible. Neither the scheduler probes nor the choice of framebuffer memory establishes bus saturation or interrupt starvation. Verify the actual driver and DMA mode before drawing conclusions about direct PSRAM DMA.

[Espressif's driver notes](https://github.com/espressif/esp32-camera#important-to-remember) describe the extra load of continuous capture with multiple buffers. The installed header excludes single-buffer operation from the latest-frame queue behavior. The two-buffer reference already uses LATEST. Keep native OV3660 JPEG. Skip station modem-sleep tuning for this AP-only board per the [ESP32-S3 Wi-Fi guide](https://docs.espressif.com/projects/esp-idf/en/v4.4.7/esp32s3/api-guides/wifi.html). Defer TCP changes until a problem appears specifically under transmission load.

## 1. Measure capture and networking independently

Use a separate diagnostic target. Keep the same netbook, board, orientation, cable, distance, channel, moving timer, lighting and scene. Log firmware ID, settings and boot ID. Use channel 1 for comparisons with the probe and repeat the winning case on the rover viewer's channel 11.

- Run a small HTTP endpoint independently of capture. Use a separate yielding capture task on core 1 to acquire frames, count advancing frame timestamps, accumulate JPEG lengths and immediately return buffers. Send no images. Record capture failures, stale timestamps, maximum frame gap and driver errors. Keep identical instrumentation across runs.
- Collect one-second serial summaries and phase markers through the end of each boot. Record free internal memory, largest free block, core scheduling gaps and resets. Preserve partial runs separately. Avoid per-frame logging.
- Run continuous netbook ping and small sequential HTTP probes about four times a second. Log monotonic times, counts, loss, median, p95, maximum and timeouts. Abort and count requests at 2 s. Keep timed-out probes in the failure count. Use board-timed phases so a stalled browser cannot postpone transitions.
- Compare 60 s camera off, 60 s camera initialized with no frame consumer, then 60 s acquiring and returning frames. Record actual elapsed time. Run each candidate from three cold boots before accepting it. Stop screening a failing setting early if a multi-second stall recurs and record the failure.

Proposed screening criteria for each no-video phase are zero HTTP failures or requests reaching 1 s, p95 under 100 ms, ping loss below 1% and no resets or disconnects. During active capture also require advancing frame timestamps every second. Report the actual distributions. These are diagnostic thresholds, separate from the FPV targets.

## 2. Change one setting per comparison

| Trial | Change | Decision |
| --- | --- | --- |
| A | Start at the rover's direct VGA, JPEG 12, 20 MHz, one PSRAM buffer, WHEN_EMPTY. | Establish whether the simple profile fails under the same measurement method. |
| B | From A change only resolution to QVGA. | If B passes, test VGA again to confirm a size-sensitive failure. |
| C | From B change only framebuffer location to internal DRAM. | Record allocation failure separately. If only C passes, investigate memory traffic and internal heap headroom. DMA descriptors and other allocations may still differ. |
| D | From B change only XCLK to 16 MHz. | Compare measured FPS and latency. The earlier 10 MHz reference run still stalled. |
| E | From A change only JPEG quality to 15, then 20 if useful. | Compare actual bytes per frame, capture rate and obstacle detail. |
| F | Once stable, compare one versus two buffers at WHEN_EMPTY, then two at LATEST. | Keep a second buffer only if it improves delivered freshness without reintroducing stalls. |

If A passes, proceed directly to VGA streaming and reserve B–E for a recurring failure or low capture rate. If A fails, prioritize the restart comparison below before expanding the matrix. Avoid combining the settings from different successful trials without retesting.

## 3. Follow the failure

- **Restart effect.** Repeat the earlier two-buffer reference profile with matched elapsed time and buffer handling in two runs. In both, hold both buffers, wait the same fixed interval, release them and consume frames for 60 s. Only one run calls cam_stop and cam_start around that interval. Stop the consumer before taking ownership of buffers. Alternate run order across three pairs. Require sustained fresh frames and reproducible recovery before considering a restart workaround. Keep private driver hooks out of the rover firmware.
- **Stalls persist with low memory traffic.** Compare link retries, signal and loss on the netbook with the configured sensor active and capture paused. Inspect task runtime and driver overflow logs. If core contention remains plausible, build a matched SDK pair changing only the camera task affinity to core 1. Verify affinity at runtime. Moving the Arduino loop alone leaves the camera task unchanged. Defer a cache-line rebuild until measurements justify it.
- **Network healthy but capture slow.** Compare bright and dim lighting at fixed settings. Check capture intervals and JPEG sizes before experimenting with exposure. Verify any OV3660 register behavior against the pinned driver.
- **Stalls only while sending.** Measure frame acquisition time, frame age and HTTP write duration separately. The current sender retains its only buffer through the write. Compare a bounded latest-frame handoff if writes block. Return each buffer after its final read, drop stale frames and measure any copy overhead. Avoid an accumulating queue.

## 4. Verify on the netbook

Restore the rover viewer and test moving VGA video, fullscreen, second-request rejection with uninterrupted motion, stop, disconnect and reconnect. Record capture FPS, completely transmitted FPS, payload bytes/s and independently measured displayed FPS and glass-to-glass delay. Count freezes and report worst delay. Follow the [OpenSpec design](../../openspec/changes/add-esp32-s3-fpv-camera-baseline/design.md) for the fixed-quality 60 s resolution sweep, exploratory 15 displayed FPS and under 200 ms latency goals, then the ten-minute stability and reconnect checks. Leave the power workload pending until qualification.
