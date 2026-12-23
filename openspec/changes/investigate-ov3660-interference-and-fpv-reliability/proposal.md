# Proposal

## Why

All 14 complete VGA trials missed the initialized-idle latency target before video transmission. The [bench evidence](../../../experiments/esp32-s3-fpv-camera-baseline/EXPERIMENT_JOURNAL.md#return-to-the-fpv-baseline) leaves sensor output, electrical interference and Wi-Fi behavior unresolved, and the student still needs a usable live view.

## What Changes

- Compare the same paused ESP32 capture path with the OV3660 producing output and in verified standby. Check that capture resumes afterward.
- Correlate network stalls with sensor signals, local supply behavior and radio measurements. Test reversible changes one at a time and repeat any improvement with the camera active.
- Keep 640×480 as the first choice. Measure live VGA on the 720p netbook whenever feasible, including when small-request latency alone looks marginal.
- If the investigation yields no usable VGA stream at 10 displayed FPS, try native 320×240 MJPEG as an explicit fallback. Require at least 600 distinct displayed updates in 60 seconds and check continuity, delay and obstacle visibility before recommending it.
- Publish a reproducible profile or document the remaining blocker. Preserve the baseline's exploratory 15 FPS goal, VGA acceptance and separate stability, reconnect and power checks.

## Capabilities

### New Capabilities

- `ov3660-fpv-reliability` covers controlled sensor and interference comparisons and evidence for choosing a lower-resolution FPV profile.

### Modified Capabilities

None.

## Impact

Work stays in the existing ESP32-S3 camera experiment and its bench records. Use TTL USB power, the existing one-client WPA2 SoftAP and the Linux netbook. Keep the default viewer available for rollback. No motor, rover supply or automatic resolution switching changes.
