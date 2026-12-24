## Why

On the GOOUUU v1.5 ESP32-S3, the netbook lost 78% of pings with the OV3660 initialized and no video traffic. With the camera disabled it received 600 fixed VGA JPEGs in 60 seconds with zero reported ping loss. [Bench results](../../../experiments/esp32-s3-fpv-camera-idf/reference/RESULTS.md) implicate camera activation. Ad-hoc shielding gave no observable improvement.

[Espressif issue #869](https://github.com/espressif/esp32-camera/issues/869) reports similar degradation persisting after camera deinitialization. Test whether stopping host capture or removing the external sensor clock restores our network, while checking for delayed scheduling on either CPU.

## What Changes

- Add an opt-in native diagnostic beside the existing reference stages. Preserve the pinned SoftAP and simple HTTP examples, board settings and rollback images.
- Measure four states within one AP session, then repeat camera initialization to check reversibility. Keep video traffic out of the sequence.
- Correlate netbook loss and latency with driver state, clock evidence and per-core timing. Compare the pinned shutdown behavior with the upstream remedy before recommending a change.
- Test camera 2.2.0 in an isolated build with direct PSRAM DMA off, then on. Check valid capture and network behavior under load.

## Capabilities

### New Capabilities
- `native-ov3660-clock-diagnostics` provides reproducible capture and clock isolation on the USB bench.

### Modified Capabilities

None.

## Impact

Limit implementation to experiments/esp32-s3-fpv-camera-idf/reference and its bench records. Inform the existing OV3660 interference investigation. Leave Arduino, the default native viewer, dependency pins, live FPV acceptance and rover power authorization unchanged.
