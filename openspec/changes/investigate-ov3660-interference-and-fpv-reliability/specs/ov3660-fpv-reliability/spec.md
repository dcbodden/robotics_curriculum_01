# OV3660 FPV reliability

## Purpose

Help the rover team isolate camera-related network stalls and determine whether a lower-resolution stream can deliver usable motion on the netbook.

## ADDED Requirements

### Requirement: Distinguishable sensor states
The USB-only experiment SHALL compare paused capture with verified sensor output against paused capture with verified sensor standby under matched conditions. It SHALL preserve one-client WPA2 SoftAP operation and keep credentials private.

#### Scenario: Compare sensor activity
- **WHEN** the operator completes a pair
- **THEN** each boot records its identity, settings, sensor state evidence, phase durations, HTTP latency and failures, ping loss and fresh frame progression after resuming

#### Scenario: State or recovery is uncertain
- **WHEN** the sensor states cannot be distinguished, a boot resets or fresh capture fails to resume
- **THEN** the record preserves partial results and excludes the pair from evidence of a working remedy

### Requirement: Electrical and wireless evidence
The investigation SHALL record signal, available retries, disconnects and local supply observations alongside network results. It SHALL distinguish measured disturbances from hypotheses and identify missing measurements.

#### Scenario: A pause improves Wi-Fi
- **WHEN** responsiveness improves in standby
- **THEN** the report distinguishes sensor activity from any independently measured rail or radio effects and requires a repeated active-camera comparison before recommending a change

#### Scenario: Limited instrumentation
- **WHEN** rail measurements or retry counters are unavailable
- **THEN** the remaining trials can proceed with those fields marked unavailable and the corresponding cause unresolved

### Requirement: VGA first with a lower-resolution fallback
The investigation SHALL prefer live 640×480 video. If the sensor, electrical and Wi-Fi comparisons leave VGA unusable or below 10 displayed FPS, it SHALL attempt an explicitly selected native 320×240 stream on the same netbook when reachable and record any blocker.

#### Scenario: VGA succeeds
- **WHEN** VGA delivers at least 10 displayed FPS with usable detail and continuity
- **THEN** VGA remains preferred and the fallback can be skipped with the measured reason

#### Scenario: VGA falls short
- **WHEN** VGA cannot sustain the required motion or repeatedly fails to deliver a stream
- **THEN** the operator can select the fallback before starting VGA video and verify decoded 320×240 dimensions
- **AND** the record includes matched conditions, the VGA failure and the fallback result

### Requirement: Independent displayed rate and continuity
A fallback recommendation SHALL require at least 600 distinct displayed updates per 60-second trial on the netbook with continuous motion, usable obstacle detail and measured end-to-end delay. The record SHALL separate capture, completed transmission and displayed rates.

#### Scenario: Frames arrive unevenly
- **WHEN** the mean reaches 10 FPS but the view freezes for at least one second, drops the connection, resets or obscures a marked obstacle
- **THEN** the trial fails and retains its rate, longest freeze, latency and visibility observations

#### Scenario: Display evidence is missing
- **WHEN** only capture or completed send counts are available
- **THEN** displayed FPS remains unknown and no fallback is recommended

### Requirement: Reproducible handoff
The experiment SHALL report a repeatable profile or an unresolved blocker, preserve rollback instructions and leave VGA acceptance and electrical qualification to their respective changes.

#### Scenario: Only the fallback works
- **WHEN** repeated lower-resolution trials meet the display criteria while VGA remains unreliable
- **THEN** the handoff labels the result as a fallback, records remaining baseline checks and leaves the power workload pending
