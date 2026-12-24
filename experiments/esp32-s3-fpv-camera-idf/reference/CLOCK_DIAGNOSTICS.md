# OV3660 clock and Wi-Fi diagnostics

## Task 1.1 · Control audit · 2026-12-24

Reviewed the saved local builds and prior USB logs. No new flash, live readback or waveform measurement was performed. The last recorded restore is the Wi-Fi-first viewer.

### Identity and settings

Re-ran [extract.py](extract.py) against the pinned SoftAP, simple HTTP and JPEG Stream inputs. All three source hashes passed and the generated include matched the saved build byte for byte. The [lock](dependencies.lock) records ESP-IDF 5.4.2, esp32-camera 2.1.4 and esp_jpeg 1.3.2. The shared build directory currently contains stage 4 and passed `python verify.py fixed`. Use the separate saved directories for each control.

Each saved application matched its full SHA-256 in [RESULTS.md](RESULTS.md). Each ELF matched the prefix printed at boot. All five flash sets had the same offsets and partition table hash.

| Saved directory | App SHA-256 prefix | ELF prefix | USB boot | Recorded behavior |
|---|---|---|---|---|
| build-ap | 478db8cfd6a7 | f4930ade5 | 3aeb837e | AP only |
| build-http | dd7822ef7f03 | cb3e88be5 | 064a4e34 | HTTP without camera |
| build-camera | 017d5f289279 | 9432e4d5e | 9d55bdb2, a845835b, b583333c | Live and idle OV3660 trials |
| build-fixed | 5feea18038ac | 614a3ac85 | 54bbb15f | Camera off, 17,649 bytes, target 10 FPS |
| ../build-viewer | 6d2341e2ddfb | 30aa24a6a | c1e301e5 | Version 0.4.3, Wi-Fi first, camera initially off |

The reference configuration selects WPA2, one station, RAM-backed credentials and channel 11. USB banners confirm channel 11. The three camera boots reported PID 0x3660, one 61,440-byte PSRAM allocation, direct PSRAM DMA disabled and calculated PCLK of 10 MHz. The viewer banner reported VGA JPEG quality 12 and a passing network check. These are historical observations. The driver-calculated PCLK and configured XCLK are separate signals.

### Clock evidence for the diagnostic

[Reference wiring](main/reference.c) agrees with [the viewer](../main/main.c). Both request 20 MHz XCLK on GPIO15, VGA JPEG quality 12 and one PSRAM buffer in WHEN_EMPTY mode. VSYNC uses GPIO6, HREF GPIO7, PCLK GPIO13, SCCB data/clock GPIO4/5 and D0–D7 GPIO11/9/8/10/12/18/17/16. PWDN and RESET are unassigned. Do not use either as a control.

| Driver | What to expect after successful public deinit |
|---|---|
| 2.1.4 | [esp_camera.c](https://github.com/espressif/esp32-camera/blob/v2.1.4/driver/esp_camera.c) calls [cam_deinit](https://github.com/espressif/esp32-camera/blob/v2.1.4/driver/cam_hal.c), has an empty S3 clock-disable macro and cleans up SCCB and sensor state. The [S3 teardown](https://github.com/espressif/esp32-camera/blob/v2.1.4/target/esp32s3/ll_cam.c) releases interrupts and DMA and resets capture without explicitly disconnecting GPIO15. Continued XCLK is plausible and needs verification. |
| 2.2.0 | The [tagged S3 implementation](https://github.com/espressif/esp32-camera/blob/v2.2.0/target/esp32s3/ll_cam.c) saves the configured XCLK pin, selects clock source zero, latches the update, routes the pin to GPIO output, drives it low and clears the saved pin. Expect a combined shutdown. This is a source review of [fix #873](https://github.com/espressif/esp32-camera/pull/873), pending a separate build and bench trial. |

Read the S3 LCD_CAM source selector, divider and GPIO15 output route, enable and level at each transition. The pinned [register definition](https://github.com/espressif/esp-idf/blob/v5.4.2/components/soc/esp32s3/register/soc/lcd_cam_struct.h) identifies selector 3 as PLL_F160M_CLK despite a contradictory driver comment. With integer divider 8 this requests 20 MHz. Selector 0 disables the source. The [signal map](https://github.com/espressif/esp-idf/blob/v5.4.2/components/soc/esp32s3/include/soc/gpio_sig_map.h) assigns CAM_CLK_IDX 149 and SIG_GPIO_OUT_IDX 256. Check both source and pad routing. A static register snapshot cannot establish actual pin activity.

Use the [bench instrument inventory](../../esp32-s3-fpv-camera-baseline/EXPERIMENT_JOURNAL.md) to plan observations. Check for accessible GPIO6 VSYNC and optionally GPIO7 HREF against an active positive control with the 24 MS/s analyzer. Confirm probe access on the physical board before relying on either. The analyzer cannot reliably resolve 20 MHz XCLK. The single-channel 1 MHz DSO 062 can screen for slower rail changes and the U3401A can check steady voltage. Neither excludes fast transients. If clock activity cannot be established, record C/D as inconclusive. Keep physical evidence separate from inferred state.

### Rollback rehearsal

From the parent experiment, `python verify_build.py build-viewer` passed for version 0.4.3. Esptool verified the bootloader and app checksums and validation hashes. An offline `merge_bin` using the saved `@flash_args` reproduced all four files byte for byte at their expected offsets. The temporary merged image was removed. Keep all flash files private.

| Offset | Saved viewer file | SHA-256 |
|---|---|---|
| 0x0 | bootloader/bootloader.bin | `0d03698f3d8993846240234b6e6b47792f4b39e16f2d697f320d621e58c8c2ed` |
| 0x8000 | partition_table/partition-table.bin | `bd0f7954aca2ef7d925ee21aaa1f3dc8822d1d6ce5cbbd26a135e5886bfff6ce` |
| 0xe000 | ota_data_initial.bin | `7d2c7ac4888bfd75cd5f56e8d61f69595121183afc81556c876732fd3782c62f` |
| 0x10000 | rover_camera_idf.bin | `6d2341e2ddfbe485b78568d536676c9796caaf89bf410dd749cb9294542382cc` |

For the eventual [restore](README.md#rollback), verify the saved hashes before writing. Confirm the GOOUUU board on TTL USB only, check the actual serial port and close the monitor. Use the complete DIO 80 MHz 16 MB flash set. Leave the selector untouched for five seconds. Record the new boot ID, version 0.4.3, Wi-Fi-first mode, camera off and network pass. Confirm Start video at the root URL with the netbook. The historical network pass does not verify a future restore.

## Task 1.2 · USB-selected network control

Stage 5 is an opt-in native ESP-IDF 5.4.2 image. It uses the same checked SoftAP and simple HTTP example sources as stage 2. The camera component stays pinned at 2.1.4. Only the network control is available at this step. Camera initialization, clock transitions and timing windows belong to later tasks.

From the [parent experiment](../README.md), set up the local SDK cache and private Wi-Fi settings, then run the following. Building does not flash a board.

```bash
bash reference/build.sh clock
source scripts/use-local-idf.sh
python reference/test_clock.py
python test/test_credentials.py
```

The clock target uses `reference/build-clock/` for its own generated configuration, application, ELF and flash arguments. Keep the entire directory private. The normal reference build still selects AP, HTTP and camera. Do not use a different stage's flash arguments.

### Bench selection

1. When ready for bench work, follow the [reference flash procedure](README.md#build-and-run) with `stage=clock` and the verified TTL USB port. Keep external power disconnected.
2. Open the TTL serial console at 115200 baud. Reset if needed to read the boot ID, application and SDK versions, pinned driver version and stage. Wait for `select=k profile=clock radio=off`. With no input the radio stays off indefinitely.
3. Send lowercase `k` once. Other bytes are ignored. This selects the network control. It does not start a timed trial. Missing or invalid settings produce `stage=credentials status=invalid radio=off`. Correct the parent settings and rebuild before retrying.
4. With valid settings, join the configured AP from one netbook. Expect channel 11, camera off and `Hello World!` at http://192.168.4.1/hello. No viewer or stream route is registered. Reset to return to the selector.

The host test uses the actual selector, settings generator and credential gate with simulated IDF services. It checks silent input, unrelated keys, repeated selection and missing or malformed settings. The build verifier inspects the native link, UART configuration, driver identity, partition layout and handler set. Hardware observations require a later bench run.

### Verification · 2026-12-24

The clock build and repeat build produced application SHA-256 `da04d379bd60cdad243bb39dd5436bc93e8a7d25cf4ceb5b5286d98b3392c7df`. Both passed native checks. The AP, HTTP, camera and fixed profiles also passed after individual scratch builds. All four archived app hashes still matched the bench record and the saved 0.4.3 viewer passed verification. The nine input/credential combinations in the selector test and four parent credential tests passed. This step did not flash hardware.
