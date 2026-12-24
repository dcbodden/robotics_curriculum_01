# Tasks

## 1. Reference builds

- [x] 1.1 Pin Espressif sources and implement independent SoftAP, HTTP and camera targets with private settings.
- [x] 1.2 Build and verify all three images, check handler provenance, partitions and credential protection, and document the procedure and rollback.

## 2. USB bench

- [x] 2.1 Flash SoftAP and check startup, association and ping on the netbook.
- [x] 2.2 Flash the simple HTTP reference and check repeated /hello requests with the camera off.
- [x] 2.3 Flash the camera reference, check /hello, direct /stream motion and restart, and record failures, interpretation and installed image.

[Bench evidence](../../../experiments/esp32-s3-fpv-camera-idf/reference/RESULTS.md) records the failed stream and restart. FPV qualification remains open.

## 3. Isolate sensor activity and network load

- [x] 3.1 Check ping and repeated /hello with the sensor initialized and no stream.
- [x] 3.2 Build and run a camera-disabled fixed VGA JPEG through the same handler, measure reception and compare with live results.
