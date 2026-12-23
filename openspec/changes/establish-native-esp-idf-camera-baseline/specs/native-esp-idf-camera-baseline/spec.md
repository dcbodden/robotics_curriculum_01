# Native ESP-IDF camera baseline

## Purpose

Give the rover team a repeatable way to compare native ESP32-S3 camera behavior with the existing Arduino experiment before tuning or migration.

## ADDED Requirements

### Requirement: Independent native reference

The experiment SHALL provide a reproducible native ESP-IDF build independent of Arduino and preserve independently buildable Arduino controls and a documented return to the viewer.

#### Scenario: Reproduce the native build
- **WHEN** a contributor follows the clean build instructions
- **THEN** the resulting image identifies its build and the record shows pinned dependencies, effective configuration, absence of Arduino linkage and known differences from the controls

#### Scenario: Verify the USB bench
- **WHEN** the camera is checked on TTL USB with rover power disconnected
- **THEN** the record identifies the boot, 16 MB flash, 8 MB PSRAM, OV3660 and a decoded 640×480 JPEG or reports the failing stage without claiming camera readiness

### Requirement: Offline single-client operation

The native experiment SHALL provide a local WPA2 SoftAP with one associated station, one concurrent MJPEG stream and private credentials.

#### Scenario: Missing or invalid local settings
- **WHEN** credentials are unavailable or invalid
- **THEN** the network remains off and the error discloses no secret

#### Scenario: Protect and release the active stream
- **WHEN** the netbook views moving VGA video at the offline viewer
- **THEN** fullscreen is available, a second station cannot join and a competing stream request is rejected while the first continues
- **AND** stopping or disconnecting releases the stream so a new request succeeds without reset

### Requirement: Comparable network and capture measurements

The experiment SHALL compare the two builds under matched USB-only conditions using channel 1, sensor JPEG quality 12, VGA, 20 MHz XCLK, one PSRAM buffer and capture when empty.

#### Scenario: Run without video transmission
- **WHEN** the netbook starts a diagnostic boot
- **THEN** the board independently times 60 seconds each of camera off, initialized idle, active capture and receiver pause where supported
- **AND** matched USB and client records distinguish phases, transitions, response latency, request failures, packet loss, available link evidence, fresh frame progression, gaps and driver errors

#### Scenario: Preserve incomplete evidence
- **WHEN** pause cannot be verified, logs disagree, a boot resets or a measurement is missing
- **THEN** the report preserves partial evidence, excludes affected samples from matched conclusions and identifies the limitation

### Requirement: Live VGA comparison and handoff

The experiment SHALL compare paired cold boots of both channel 11 viewers on the same netbook before tuning and distinguish visible motion from capture and transmission rates.

#### Scenario: Assess useful motion
- **WHEN** the viewer is reachable even if a diagnostic target was missed
- **THEN** the operator attempts live VGA and records startup, distinct displayed updates over 60 continuous seconds, stalls, delay samples, obstacle visibility and available capture and send rates
- **AND** a recommendation for native VGA requires three complete native boots each with at least 600 visible updates, no freeze lasting one second or more, no reset or stream loss and identifiable obstacles

#### Scenario: Report the decision
- **WHEN** the comparison finishes or is blocked
- **THEN** the report includes per-boot evidence, configuration differences, failures, the last verified installed image and a recommendation to pursue a viable stack, resume interference testing or resolve missing evidence
- **AND** it keeps framework attribution, longer qualification and rover power authorization separate from this baseline
