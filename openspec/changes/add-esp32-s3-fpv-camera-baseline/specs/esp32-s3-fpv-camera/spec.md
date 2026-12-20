# ESP32-S3 FPV camera

## Purpose

Establish a repeatable bench video stream for the rover and identify a usable workload on the student's netbook before power integration.

## ADDED Requirements

### Requirement: Independent camera bring-up
The repository SHALL provide an independently buildable PlatformIO experiment under `experiments/esp32-s3-fpv-camera-baseline/` for the GOOUUU ESP32-S3-CAM v1.5. Its USB-only bench procedure SHALL keep the rover supply disconnected and require no motor controller.

#### Scenario: Verify a cold boot
- **WHEN** the student uploads and cold boots the camera
- **THEN** serial output identifies the firmware, detected flash and PSRAM, sensor ID and first valid JPEG dimensions so the student can check N16R8 and OV3660 expectations

#### Scenario: Initialization fails
- **WHEN** required memory, camera detection or initial capture fails
- **THEN** diagnostics identify the failing stage and the device does not claim stream readiness

### Requirement: Standalone camera network
The camera SHALL operate in WPA2-protected SoftAP-only mode with one associated viewer device, a predictable local address and locally supplied credentials. It SHALL keep passwords out of tracked files and diagnostic output.

#### Scenario: Connect without infrastructure
- **WHEN** the netbook joins the advertised SSID using the configured passphrase without a router or internet access
- **THEN** the browser can load the viewer at the URL reported on serial

#### Scenario: Missing or invalid credentials
- **WHEN** the local passphrase is missing or invalid
- **THEN** configuration or startup reports the problem without starting an open access point

### Requirement: Browser video and controls
The camera SHALL serve a single live HTTP MJPEG stream and a self-contained browser viewer with fullscreen, start, stop, resolution and JPEG quality controls. It SHALL expose the active settings and transmitted frame rate.

#### Scenario: View and adjust video
- **WHEN** the student starts viewing after boot
- **THEN** the browser shows live VGA video and the student can select 320×240, 640×480, 800×600 or 1280×720 and adjust quality without reflashing
- **AND** the viewer preserves aspect ratio and reports any failed setting change

#### Scenario: Stop and recover
- **WHEN** the viewer stops streaming or loses its connection
- **THEN** the camera releases the stream, returns to zero video transmission and allows the viewer to reconnect and restart without rebooting

#### Scenario: Competing stream
- **WHEN** a second stream is requested while one is active
- **THEN** the camera rejects the additional stream and preserves the first

### Requirement: Student performance evidence
The experiment SHALL provide a reproducible comparison of all four resolutions on the 720p netbook using one viewer, fixed JPEG quality and comparable scene, motion, lighting and distance.

#### Scenario: Compare profiles
- **WHEN** the student attempts each 60-second trial
- **THEN** the worksheet records settings, transmitted FPS, displayed FPS, JPEG size, payload throughput, CPU load, repeated end-to-end latency observations, freezes, field of view and obstacle visibility
- **AND** failed trials and unavailable measurements are labeled with reasons, with displayed FPS measured independently of transmitted FPS

### Requirement: Phase 2 workload handoff
The experiment SHALL document the measured basis for selecting a repeatable profile, prioritizing latency, continuity and usable detail. It SHALL distinguish USB functional evidence from camera-branch electrical evidence.

#### Scenario: Qualify a profile
- **WHEN** a usable profile streams continuously for ten minutes without reset or stream loss and passes a separate reconnect test
- **THEN** the record includes firmware version, camera settings, viewer, test conditions, results and steps to reproduce boot, association, disconnected idle, connected idle with video stopped, active streaming and reconnection for Phase 2

#### Scenario: No usable profile
- **WHEN** no profile qualifies or the hardware trials remain outstanding
- **THEN** the record identifies the unresolved evidence and leaves the representative power workload unselected
