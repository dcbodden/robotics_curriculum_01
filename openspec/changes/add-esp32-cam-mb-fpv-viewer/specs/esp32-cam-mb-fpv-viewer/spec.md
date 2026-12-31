## ADDED Requirements

### Requirement: Independent native ESP32-CAM build
The experiment SHALL build independently for an ESP32-CAM MB with an OV2640 using pinned native ESP-IDF and camera component versions, a 4 MB flash layout, and a documented AI-Thinker pin map.

#### Scenario: Board identification
- **WHEN** the target board is connected for upload
- **THEN** the operator verifies the ESP32 chip, flash size, camera sensor, power path and antenna selection before treating the image as a validated board baseline

### Requirement: On-demand local video
The experiment SHALL serve an offline, single-client SoftAP viewer with Start video, Stop video, restart and fullscreen controls, and SHALL stream the sensor's JPEG frames without per-frame decode or re-encode.

#### Scenario: Stopped viewer
- **WHEN** the client opens the page before selecting Start video
- **THEN** the camera is inactive and no video frames are sent

#### Scenario: Explicit restart
- **WHEN** the client stops and restarts the video
- **THEN** the prior stream is released and a new stream can begin without resetting the board

#### Scenario: Competing stream
- **WHEN** a second stream is requested while one is active
- **THEN** the second request is rejected without interrupting the original stream

### Requirement: Honest bench record
The experiment SHALL distinguish successful build, flash, boot, Wi-Fi association and moving video, and record any failed or untested stage separately.

#### Scenario: Initial bench trial
- **WHEN** the new firmware is uploaded
- **THEN** the recorded result includes the image identity, hardware identity, startup result and the separately observed netbook video outcome
