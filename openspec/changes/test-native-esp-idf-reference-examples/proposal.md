# Proposal

## Why

The native 0.4.3 viewer combines custom AP setup, page handling and asynchronous socket writes. Intermittent page access and streaming stalls leave the failure stage unclear. Test Espressif's native examples before changing hardware or tuning the viewer.

## What Changes

- Build separate SoftAP, HTTP and VGA MJPEG images from pinned Espressif sources. Keep the existing camera firmware available for rollback.
- Run the same netbook on channel 11 through each stage, recording successes, failures and any blocked observations.
- Keep the existing live comparison at task 4.2 while isolating these workloads.

## Capabilities

### New Capabilities
- `native-camera-reference-tests` provides reproducible staged checks for network and camera operation.

### Modified Capabilities

None.

## Impact

Add an isolated reference project under the native camera experiment. Reuse its SDK, private settings and flash layout. No changes to Arduino, power authorization or the rover controller.

Follow up the live failure with camera-on idle requests and camera-off fixed JPEG streaming.
