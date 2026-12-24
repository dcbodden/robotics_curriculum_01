# Design

## Context

### Evidence and possible remedies

- [Bench record](../../../experiments/esp32-s3-fpv-camera-idf/reference/RESULTS.md) shows that camera initialization alone coincided with severe loss. The fixed JPEG test establishes transport capacity for that sample. A full single buffer may stop host transfers even while the sensor drives its parallel bus.
- [Espressif #869](https://github.com/espressif/esp32-camera/issues/869) used an S3 with GPIO15 at 20 MHz, an OV2640 and Wi-Fi station mode. The reporter recovered all 100 replies after disconnecting XCLK. Our OV3660 and SoftAP differ. In our [2.1.4 driver](https://github.com/espressif/esp32-camera/blob/v2.1.4/driver/esp_camera.c) the S3 clock-disable macro is empty. The [S3 teardown](https://github.com/espressif/esp32-camera/blob/v2.1.4/target/esp32s3/ll_cam.c) frees interrupts and DMA resources without explicitly detaching the clock pin. Measure what happens on this board.
- [PR #873](https://github.com/espressif/esp32-camera/pull/873) shipped in [2.2.0](https://github.com/espressif/esp32-camera/releases/tag/v2.2.0). It stops the clock and holds the output low on deinit. It could restore idle connectivity. Continuous video still needs a running sensor.
- [An S3/OV3660 operator](https://github.com/jomjol/AI-on-the-edge-device/discussions/4002) reported lower loss at alternate XCLK settings. Our earlier 10 MHz trial still stalled. If clock sensitivity repeats, compare one supported alternate frequency under capture and verify actual clock, JPEG validity and throughput before adopting it.
- [Driver releases](https://github.com/espressif/esp32-camera/releases) since 2.1.4 include [SCCB read changes](https://github.com/espressif/esp32-camera/pull/847). Record sensor identity and read failures. [PR #871](https://github.com/espressif/esp32-camera/pull/871) fixes missed JPEG end markers with direct PSRAM DMA and OV3660 padding. Our direct mode was off and two warnings concerned start markers. [PR #868](https://github.com/espressif/esp32-camera/pull/868) concerns incomplete non-JPEG DMA frames. Neither explains the observed idle loss on current evidence.

## Goals / Non-Goals

Identify which state change restores netbook access and whether delayed task execution tracks the outages. Quantify the value of direct PSRAM DMA during sustained capture. Keep the driver comparison independent from live qualification, shielding changes, board modifications and power measurements.

## Decisions

### Preserve the reference

Add opt-in targets alongside the [native examples](../../../experiments/esp32-s3-fpv-camera-idf/reference/README.md). Reuse the hash-checked ESP-IDF 5.4.2 SoftAP and simple /hello code, WPA2 private settings, one station on channel 11, flash layout and GOOUUU v1.5 N16R8 pins. Use VGA JPEG quality 12, one WHEN_EMPTY PSRAM buffer, 20 MHz GPIO15 XCLK and 80 MHz octal PSRAM. Keep the camera task placement and default network settings. No Arduino, custom streaming code or dependency edits in the original project.

Use a separate component lock, generated configuration and build directory for 2.2.0. Verify SDK compatibility, actual source hashes, transitive changes and reference handler differences before running it. Preserve the original controls. If unavailable, finish the pinned sequence and document the blocker.

### Same-session sequence

Start the AP once. Start the sequence by USB after the netbook is ready. Advance locally even if Wi-Fi fails. Exclude transitions and five seconds of settling from each 60-second sampling window. Record actual monotonic boundaries over USB. Hold the scene, netbook, power saving, USB-only power, placement and lighting fixed.

| State | Action and evidence |
|---|---|
| A — baseline | Fresh boot before camera init. Record AP association and DHCP, confirm no clock configured. |
| B — initialized | Use stock initialization, check PID 0x3660, verify one valid VGA JPEG and return it before sampling. Leave the driver initialized with no application reads or video traffic. |
| C — host capture stopped | On 2.1.4 call public deinit once after all frames are returned. Check result, capture teardown and whether GPIO15 remains routed and active. Record all teardown effects. Label C as clock-running only if supported by evidence. |
| D — clock stopped | With host capture still stopped, use a small diagnostic-only S3 adapter following #873 to disconnect XCLK and hold GPIO15 low. Check routing, output state and available physical evidence. Do not touch other peripherals or rewrite managed sources. |
| B again — recovery | Reinitialize via the driver, confirm a newly acquired valid VGA JPEG, return it and repeat B. Record whether the problem returns. Finish with verified teardown. |

Public deinit removes other driver resources too. This avoids racing the private capture task. C is a host teardown comparison, not a pure DMA toggle. If the clock already stopped, merge C/D in the record and mark the separate effect inconclusive. With 2.2.0 use stock deinit and expect a combined C/D. Never undo its fix to manufacture C. Report failed transitions, skip dependent states, attempt bounded cleanup and require a fresh boot after an unsafe or unknown state.

Record S3 clock source, divider, GPIO matrix selection and output enable independently of sensor activity. Prefer physical XCLK verification where suitable probes exist. The available 24 MS/s analyzer cannot establish a 20 MHz waveform reliably. Use accessible VSYNC as supporting evidence of sensor output, document instrument limits and distinguish inferred from measured state. A quiet VSYNC alone cannot prove stopped XCLK.

### Measurement and comparison

Run identical low-priority periodic tasks pinned one per core with absolute 10 ms deadlines. Measure wake lateness with a monotonic microsecond timer, count skipped periods without catch-up bursts, summarize count, p95, maximum and missed deadlines per core per window. Buffer counters and emit summaries outside windows. Compare an instrumented A against the stock HTTP image to detect observer effects. Task latency cannot directly measure ISR occupancy.

Collect timestamped 1 Hz pings and five evenly spaced bounded /hello requests per window. Align actual client times to USB phase boundaries using a recorded start offset and uncertainty. Exclude ambiguous samples and preserve missing coverage. Record sent, received, loss, RTT median/p95/max, HTTP successes and latency, association changes and boot ID. Keep failed joins distinct from ping loss. Repeat across three USB cold boots per available profile. Require a consistent direction across paired repetitions and B recovery before attributing a pattern. Publish disagreements and raw counts.

### Separate DMA experiment

The [baseline](../../../experiments/esp32-s3-fpv-camera-idf/BASELINE.md) stores frames in PSRAM with separate DMA staging. Direct DMA may reduce copies and CPU work. Test 2.2.0 first with direct DMA disabled against pinned 2.1.4 disabled. Then compare 2.2.0 off/on with only CONFIG_CAMERA_PSRAM_DMA changed. Verify runtime mode and PSRAM placement. Alternate order across three matched cold-boot pairs. After the idle sequence, use a separate 60-second capture-and-return window without HTTP video for each mode. Record valid VGA JPEG counts, missing SOI/EOI, capture timeouts, drops where measurable, latency, per-core timing and network metrics. Validate decoded samples outside timed windows. Never compare a failed or starved camera with a working one as a performance win.

## Risks / Trade-offs

- Recovery in C implicates host-side activity or resources. Recovery only in D implicates clock-dependent sensor activity, including possible supply or RF effects. Scheduling spikes justify profiling. None alone proves physical interference.
- If both C and D remain poor, check state verification and repeat A on reset before changing power, channel or client settings. If only shutdown improves, keep active streaming unresolved.
- Preserve the saved Wi-Fi-first 0.4.3 viewer, verify its hash and restore it after testing. Return results to the existing OV3660 investigation without closing its live or electrical checks.
