# Channel 1 collection for Arduino and native ESP-IDF

## Before collecting

Use the same replacement GOOUUU v1.5 N16R8 with OV3660, TTL USB cable, host port and supply. Disconnect all rover wiring and leave OTG empty. Fix board orientation, antenna clearance, scene, moving timer, obstacles, light, distance and netbook position. Keep the same sole 720p Linux netbook on the offline WPA2 AP. Disable auto-join on other clients. Close browsers, monitors and other probes during collection. Keep Wi-Fi power saving unchanged.

Record the date, operator, placement, lighting, timer, netbook model, OS, browser version, wireless interface and power saving, cable and port, board, stack, image SHA-256, run ID and exceptions. On Linux use `iw dev`, `iw dev INTERFACE get power_save` and the installed browser's version command. Keep identifiers and raw files private. Copy the current [collect.py](../esp32-s3-fpv-camera-baseline/scripts/collect.py) to the netbook. Check Python 3, iputils `ping`, and `iw`. Missing station counters reduce coverage.

For task 3.3 schedule **01A 02N / 03N 04A / 05A 06N**. Each ID gets a new cold boot, including adjacent repeats. Retain failed attempts and suffix retries. Both images use channel 1, one station, 640×480 direct sensor JPEG quality 12, 20 MHz XCLK and one PSRAM buffer with WHEN_EMPTY. The [standalone camera check](README.md#standalone-camera-check) belongs on its own boot.

## USB host

Start in this directory. Use the [verified build setup](README.md) and [flash layout](BASELINE.md#flash-layout-and-rollback). Substitute your confirmed port and actual private build directories. The following paths identify the local task 1.1 control and native viewer build.

```bash
source scripts/use-local-idf.sh
port=/dev/ttyUSB0
control=../esp32-s3-fpv-camera-baseline
base=.pio/native-control-97JPrv
out="$PWD/build-viewer"
export A_BIN="$control/$base/camera-link-build/camera-link/firmware.bin"
export N_BIN="$out/rover_camera_idf.bin"
mkdir -p runs
sha256sum "$A_BIN" "$N_BIN"
python -B test/test_link.py -v
```

The image replay test requires both variables. Without them the other fixtures still run. Close any monitor and run only the upload for the intended stack when switching images. These commands replace firmware. Compare the actual hashes again after upload and record any rebuild.

**A** uses the Arduino camera-link v2 control.

```bash
(cd "$control" && PLATFORMIO_BUILD_DIR="$base/camera-link-build" \
  "$HOME/.platformio/penv/bin/pio" run -e camera-link -t upload --upload-port "$port")
sha256sum "$A_BIN"
```

**N** uses the diagnostic mode of native 0.4.3. The logger also recognizes historical 0.3.1, 0.4.1 and 0.4.2 recordings. Keep each comparison on one native build and preserve the original 0.3.1 build directory.

```bash
idf.py -B "$out" -DSDKCONFIG="$out/sdkconfig" -p "$port" -b 115200 flash
python verify_build.py "$out"
```

For either build set the run ID and stack together, for example `run=02N` and `stack=N` for the second run.

```bash
run=01A
stack=A
python -B -u scripts/link_usb.py "$stack" "$port" "runs/$run.usb"
```

Wait for the unplug prompt. Unplug TTL USB for three seconds and reconnect to the same port. The logger follows the adapter by vendor, product and location at 115200 baud. After each physical power cycle it holds RTS for 150 ms with DTR deasserted, clears buffered startup bytes and releases reset. This matches the Arduino link logger and captures the complete banner even when USB enumerates late. Record that the measured boot follows this automatic reset on both stacks. It sends `d` only at the native selection prompt. Check the waiting line and boot ID. If enumeration misses startup, retain the log and repeat on a new cold boot. The logger allows 30 seconds to reach waiting and 15 minutes thereafter. Do not use a manual reset to complete an interrupted run.

## Netbook

Join Rover-FPV-01 and remain connected without internet. Run once using the same ID. Leave the browser closed.

```bash
python3 collect.py collect 01A.jsonl --link
```

Check the link fields and boot ID. The collector issues a single POST, then polls HTTP every 250 ms and ping and link counters every second when responsive. The HTTP timeout is two seconds. A lost start reply is never retried. Allow up to 280 seconds after start for observation. Wait for both the netbook table and the USB terminal phase before removing power. Keep both logs even on timeout. Copy the JSONL beside its USB log under `runs/`.

## Join and review on the USB host

```bash
python -B scripts/link_report.py "$stack" "runs/$run.usb" "runs/$run.jsonl" > "runs/$run.report.json"
```

Check `issues`, `matched`, reset cause, firmware, start result and transitions. Confirm a physical cold boot in the bench notes. Exit zero indicates matched coverage for four phases, or three with explicit native pause unavailability. It does not certify performance. A reset, incompatible firmware, boot mismatch, inconsistent order or missing terminal confirmation excludes the attempt. Review retained raw evidence and partial summaries. Use only the intersection of matched phases in each pair.

- HTTP successes use the phase reported by that boot. The shared collector assigns failures, ping and link observations only between complete HTTP replies from the same phase. Preserve transition and uncertain totals. Never align board and netbook clocks by subtracting their timestamps.
- Read median, nearest-rank p95, maximum, failures, timeouts, replies ≥1 s, ping loss and ping errors separately. Flag p95 ≥100 ms, loss ≥1%, failures, slow replies and empty active windows. Compare each phase with its own off result and its paired control. Keep live testing independent.
- USB `max_gap_us` is the maximum of the firmware's open and completed gaps across windows. A gap can span several windows. Empty windows count reports with zero fresh frames. Check actual durations and delayed reports. Mean JPEG bytes use fresh frames only.
- USB tick totals are sampled task occupancy. Check task discovery, sample rate, wake maxima and cumulative disconnects. RSSI 0 is unavailable. Client retry and packet deltas count only adjacent valid nondecreasing samples. Null means unavailable. Keep interval counts with the totals.
- Arduino reports the driver stop call. Native also checks receiver registers. Neither verifies sensor electrical inactivity. Skip the pause comparison when unavailable. Keep the raw run for the other phases.

Use the [viewer rollback](BASELINE.md#flash-layout-and-rollback) when returning to the Arduino viewer. Keep the installed image and any recovery failure in the bench record.
