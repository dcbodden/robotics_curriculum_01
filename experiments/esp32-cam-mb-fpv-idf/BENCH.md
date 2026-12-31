# ESP32-CAM MB initial bench result

The Aideepen 16-pin ESP32-CAM MB was confirmed on USB adapter power alone, with rover power and the earlier capacitor leads disconnected. The OV2640 ribbon marking and external antenna selector position were teacher-confirmed. Esptool read ESP32-D0WD-V3 revision 3.1, 4 MB flash and MAC `b0:3f:d3:70:8a:e4` from `/dev/ttyUSB0`.

Native ESP-IDF 5.4.2 / `esp32-camera` 2.1.4 image version 0.1.0 built and passed `verify_build.py`. Application SHA-256: `ac3e5913a95a02f00e814f6fcd4735e7993850f3db22c04f67cb16e272701ae6`. The bootloader, partition table and application were flashed and verified by esptool. Boot `4f90a64f` reported 8 MB physical PSRAM, 4 MB mapped, then passed channel 11 SoftAP checks with the camera off.

The netbook loaded the viewer page. The teacher reported one frame appearing and freezing. On boot `bcda1914`, USB logged OV2640 PID `0x0026`, a 12,310-byte 640×480 JPEG in PSRAM and `PASS camera=OV2640`. The first stream then logged `stream=send_failed elapsed_ms=3370 fresh=1 stale=0 sent=0 jpeg_bytes=0 max_write_us=3006621 errors=1`; the three-second network write limit was reached before one full frame was counted. A video stop/restart, fullscreen and competing request have not yet been confirmed. The camera-active idle ping test is pending.

With video stopped and the OV2640 still initialized, the teacher measured 80% loss and about 2,000 ms average ping latency over 30 probes. This establishes a working board, sensor and startup path, and points to camera activity affecting Wi-Fi before the sender can complete a frame. Live video is still failing at the transport stage; do not treat this build as a qualified FPV camera image. The next trial will gate the ESP32's LEDC XCLK between captures while sending a copied sensor JPEG.

## XCLK-pause trial · version 0.1.1

The native build passed `verify_build.py` with app SHA-256 `3af39baf4fcf12b3ccb029320ee62e3fe561572338ed7e7f8422afac012fcc02`. Esptool verified the three ESP32 flash regions. Boot `e7b07f36` passed channel 11 SoftAP startup with the camera off. The first stream detected OV2640 PID `0x0026` and passed the JPEG probe. After 38.760 seconds of streaming, USB reported 402 complete fresh frames, zero stale frames and zero sender errors: approximately 10.4 transmitted FPS. The largest logged write took 127,331 µs. Netbook-visible motion, stop/restart, fullscreen, competing request and idle ping after the clock pauses remain to be reported separately.

The teacher subsequently confirmed continuous moving video and a post-stop ping test with 0% packet loss, 30 ms average RTT and 75 ms maximum RTT. The image itself was dark and flashed, as if exposure were too short between clock restarts. The teacher reported that the page controls operated but did not change image quality. Competing-stream behavior remains pending. Version 0.1.2 discards one warm-up frame after each XCLK restart before retaining a JPEG.

## Warm-up trial · version 0.1.2

Build verification passed with app SHA-256 `6f5a52c8f8c33def9c4162234ba2a880b8f6b56ab02d39300281ad0efe91d7d9`; esptool verified upload. Boot `7437648c` passed SoftAP and OV2640 JPEG checks. USB logged 568 complete fresh frames in 101.8 seconds, no stale frames and no send errors: approximately 5.6 transmitted FPS. The teacher reported a significant improvement: steady, decipherable motion and much better exposure, with occasional color flashes and dimmer image edges. This is a minimally usable VGA control, not a final FPV quality result. The 0.1.2 application image is retained privately under `runs/` for comparison.

## QVGA fallback trial · version 0.1.3

Build verification passed with app SHA-256 `feaa7bc32a9a0d1e58e9affb68eee2eff4c27ff943bcc3ca5b4bb9b552cf6792`; esptool verified upload. Boot `8e04d3de` passed SoftAP and OV2640 320×240 JPEG checks. USB logged 1,298 complete fresh frames in 117.205 seconds, no stale frames and no sender errors: approximately 11.1 transmitted FPS. The teacher reported the QVGA display was usable and visibly smoother than the 0.1.2 VGA stream. The image is retained privately under `runs/` and remains installed. Stop/restart, fullscreen, second-stream rejection and post-stop ping on this version are pending.

## Continuous-clock comparison · version 0.1.4 preparation

The same QVGA camera and SoftAP settings were compiled into two native ESP-IDF images with continuous XCLK. The 20 MHz image passed `verify_build.py` with application SHA-256 `63564480b513e9e7ce74961d99832c99c3145b47986b7174f061d56240b45767`; the 16 MHz image passed with SHA-256 `177586a5021c2c8160b075d60ead046ec7e5566b3c4d8fc8b65c8e5ada782e21`. Both identify the selected clock at boot. OpenSpec strict validation passed. Neither trial image has been flashed or bench-tested. The board was absent from the development host's USB bus at the time of this check, and the physical capacitor state and remaining 0.1.3 viewer checks are pending confirmation.
