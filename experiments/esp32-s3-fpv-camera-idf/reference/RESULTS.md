# USB bench record

GOOUUU v1.5 N16R8, TTL USB only. Native rover_reference 1.0.0, ESP-IDF 5.4.2, esp32-camera 2.1.4. See the [procedure and source adaptations](README.md).

| Image | Application SHA-256 |
|---|---|
| AP | `478db8cfd6a7068a9322b9b9b0f0aea263b29ac6f07d4d0245c0f4cf8fcaf040` |
| HTTP | `dd7822ef7f03f66fe61fe7667ca846806d33867f8ba61bbb8b19211266e0ca58` |
| Camera | `017d5f289279707f7f9f8cbb42c87c81521025a372534a8abd3ddd9dce155544` |
| Saved 0.4.3 viewer | `6d2341e2ddfbe485b78568d536676c9796caaf89bf410dd749cb9294542382cc` |

All three link and partition checks passed. The camera handler matched the upstream function byte for byte. A modified sample source failed extraction as expected. All four parent credential tests passed.

## SoftAP

Boot `3aeb837e` reported 8 MB PSRAM and started DHCP at 192.168.4.1 on channel 11 after a verified flash.
The netbook joined and received 192.168.4.2. The operator reported 2.06 ms average and zero loss in the ping trial. Minimum and maximum were not reported.

The AP log later recorded a station departure at 437 seconds (reason 3). The USB monitor subsequently lost the serial connection. The same adapter and ESP32-S3 were identified again before the HTTP trial.

## HTTP with camera off

Boot `064a4e34` started DHCP and registered the HTTP handlers after a verified flash.
The station joined, left once (reason 3) and rejoined within a second before the requests. DHCP assigned 192.168.4.2. The operator confirmed prompt repeated Hello World! responses. USB logged five /hello handler calls and an expected 404 for the separate / request. The example's “Request headers lost” message checks header disposal after sending a response.

## HTTP with camera active

The live trial used the camera reference, boot `9d55bdb2`. After the verified flash, USB showed DHCP startup at 1.121 s, OV3660 detection at 1.157 s, one 61,440-byte PSRAM buffer, 10 MHz calculated PCLK, and HTTP registration at 1.509 s. One station joined and received 192.168.4.2 at 2.595 s.

The /hello handler ran at 68.519 s. At 86.369 s USB recorded a socket send error 11 and handler failure before any completed MJPG log line. The next nine completed frames spanned 100.136–116.234 s of uptime. The first took 6.346 s and the next took 10.794 s. The first-to-last rate was 8 intervals / 16.098 s, about 0.50 FPS. The handler failed again with send error 11 at 126.869 s. No intervening station departure or reboot was logged.

The pinned toolchain defines errno 11 as EAGAIN. ESP-IDF maps that send error to a socket timeout in components/esp_http_server/src/httpd_txrx.c. The default send wait is five seconds per socket operation. The example measures an entire frame cycle including capture and multiple writes, so the frame interval can exceed five seconds. This short interval cannot establish displayed FPS or isolate capture time.

A third send timeout occurred at 159.869 s without another logged frame. The board handled /hello again at 205.485 s, then logged a fourth send timeout at 226.869 s. The netbook showed a slow initial image and a few moving frames before freezing. Restart failed while /hello remained accessible. The 60-second motion test failed.

## Interpretation

These failures reproduce the streaming problem with the upstream handler and no custom viewer code. The short AP and HTTP controls passed. The final stage changes both sensor activity and network load. A useful next control is the same /hello and ping trial with the camera initialized and no stream, followed by sending a fixed JPEG of comparable size with the camera off.

## Follow-up controls

The operator reported little improvement with an external adapter and the development host. Both client and power source changed, so that observation does not isolate either variable. The controls returned to TTL USB only.

On live reference boot `a845835b`, the sensor initialized and the server registered /hello. The driver reported two missing JPEG start markers. Two development host scans missed the AP. USB recorded unsuccessful authentication or association at 102.416 and 131.689 seconds without a successful join, DHCP lease or stream. No ping or HTTP measurement was possible on this boot.

On repeat boot `b583333c`, the host saw the AP on channel 11 at 100% reported signal. The netbook joined and received 192.168.4.2. The operator reported **78% packet loss over 60 seconds** with no stream open. USB showed seven /hello requests and no completed MJPG frames. The two replies refer to the same ping trial. No latency summary or browser timing was supplied.

### Fixed JPEG

Verified flash of stage 4, boot `54bbb15f`, application SHA-256 `5feea18038ac24e8250b4f71c98e8141d5aad7d4d362ee68d9b15d27e33abe44`. USB confirmed camera off and 17,649 bytes per frame at a target of 10 FPS. The ELF contains the reference stream handler and excludes esp_camera_init and esp_camera_fb_get. The checkerboard decoded locally at 640×480 and has exactly one JPEG end marker. The payload target is 176,490 bytes/s before HTTP overhead.

One station joined and left before streaming, then rejoined at 209.8 s. USB logged 600 complete frame writes from 214.481 to 274.385 s, or 599 intervals / 59.904 s = 10.00 FPS. The longest reported frame cycle was 109 ms. Send error 104 occurred at 274.472 s, consistent with the planned 60-second client cutoff. No send timeout or station departure occurred during those 600 frames.

The netbook counted **600 JPEG end markers in 60 seconds** (10.00 received FPS). Ping reported 60 transmitted, 60 received, 0% loss and min/avg/max/mdev of 1.556/2.340/5.286/0.860 ms. The operator transcribed ping elapsed time as 5908 ms. That duration does not establish a full minute of ping overlap. The 60-second stream is independently supported by USB timing. The installed firmware remains stage 4.

### Conclusion

With the sensor initialized, heavy packet loss occurred before any stream. With no camera initialization the same native HTTP handler delivered the target VGA-sized payload at 10 FPS. This makes camera activation the next variable to isolate. Neither JPEG bandwidth alone nor the custom sender is required for the observed failure. These trials cannot distinguish electrical interference, supply transients and driver activity. Repeat ping while toggling only the sensor clock or standby state, with the same AP and no stream, before changing resolution or sender settings.
