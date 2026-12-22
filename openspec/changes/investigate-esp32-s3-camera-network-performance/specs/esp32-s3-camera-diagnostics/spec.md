# ESP32-S3 camera diagnostics

## Purpose

Help students isolate camera-related network stalls and verify sustained frame delivery before selecting a rover video profile.

## ADDED Requirements

### Requirement: Independent bench measurements
The experiment SHALL provide a selectable USB-only diagnostic that measures network responsiveness with the camera off, initialized without a consumer, and actively acquiring frames without transmitting video. It SHALL preserve single-client WPA2 SoftAP operation and exclude credentials from reports.

#### Scenario: Compare camera states
- **WHEN** the netbook runs a diagnostic session
- **THEN** each phase reports its boot identifier, settings, elapsed duration, HTTP counts, failures, latency distribution and ping loss
- **AND** the active phase reports fresh capture rate, JPEG sizes, frame gaps and capture errors independently of network traffic

#### Scenario: Network stalls
- **WHEN** the client stops receiving replies
- **THEN** the board continues timed phase transitions and local reporting independently of the browser
- **AND** missing client data and timed-out requests remain visible in the results

### Requirement: Reproducible evidence
The investigation SHALL maintain a journal linking each trial to its hypothesis, control, configuration, measurements, conclusion, limitations and next decision. It SHALL distinguish interrupted runs from complete runs.

#### Scenario: Reset during a comparison
- **WHEN** the board resets during a trial
- **THEN** the partial measurements retain their boot identifier and incomplete status and the next boot starts a separate record

#### Scenario: Resume work
- **WHEN** a contributor opens the journal after a session
- **THEN** they can identify the last tested build, reproduce its conditions and find the next unresolved comparison without chat history

### Requirement: Evidence for a remedy
A remedy recommendation SHALL require a matched comparison, repeatable responsive networking during sustained fresh capture across cold boots and a live VGA streaming check. The report SHALL separate capture, completed transmission and observed display performance.

#### Scenario: Fast responses with frozen capture
- **WHEN** latency improves but frame timestamps stop advancing or capture evidence is missing
- **THEN** the result remains unverified and the report identifies the missing evidence

#### Scenario: Candidate evaluated
- **WHEN** comparison and streaming results are reviewed
- **THEN** the report identifies a reproducible candidate with its measured limitations or the remaining blocker and next test
- **AND** the diagnostic result leaves viewer acceptance and power workload qualification to the camera baseline
