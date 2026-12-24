# Native OV3660 clock diagnostics

## Purpose

Distinguish network degradation associated with ESP32-S3 host capture, sensor clock activity and frame transfer mode on the USB bench.

## ADDED Requirements

### Requirement: Isolated reference diagnostic

The diagnostic SHALL use native ESP-IDF 5.4.2, the existing pinned SoftAP and simple HTTP examples, and the reference board configuration. It SHALL preserve the original builds and protect local credentials.

#### Scenario: Run an isolated image
- **WHEN** the diagnostic starts with valid settings
- **THEN** it reports its boot and build identity, driver version and selected profile over USB and serves /hello on channel 11 without streaming video

#### Scenario: Invalid credentials
- **WHEN** local settings are missing or invalid
- **THEN** the radio remains off and the diagnostic reports the error without revealing credentials

### Requirement: Observable capture and clock transitions

The diagnostic SHALL maintain one AP instance through baseline, camera initialization, host capture shutdown, clock shutdown and repeat initialization. It SHALL distinguish requested states, verified transitions and unavailable evidence.

#### Scenario: Distinct states are available
- **WHEN** the pinned driver leaves the clock running after host capture ends
- **THEN** the diagnostic records separate settled 60-second windows for all four states and repeat initialization, with successful frame acquisition and return before each initialized window

#### Scenario: Shutdown operations overlap or cannot be confirmed
- **WHEN** host teardown also stops the clock or continued clock operation cannot be established
- **THEN** the record identifies a combined or unverified state and marks the isolated clock effect inconclusive

#### Scenario: Loss of access or transition failure
- **WHEN** Wi-Fi is unavailable during a run
- **THEN** local timing and USB reporting continue and failed joins remain distinct from lost pings
- **WHEN** a required driver transition fails
- **THEN** dependent measurements are invalidated and bounded cleanup reports whether a fresh boot is necessary

### Requirement: Correlated network and CPU evidence

Each trial SHALL record per-core wake lateness and missed deadlines alongside time-aligned netbook ping and HTTP results, preserving missing or ambiguous observations.

#### Scenario: Evaluate repeated runs
- **WHEN** three cold-boot trials are attempted
- **THEN** the record lists per-boot state evidence, sampling boundaries, client coverage, association events, loss, latency, HTTP outcomes, per-core summaries and whether the effect recurs after reinitialization

### Requirement: Separate version and DMA comparisons

The experiment SHALL compare 2.1.4 and 2.2.0 with direct PSRAM DMA disabled before evaluating direct DMA off and on under 2.2.0, keeping other workloads fixed.

#### Scenario: Compare active capture
- **WHEN** both transfer modes are available
- **THEN** the report compares runtime modes, valid VGA JPEG throughput, capture errors, network performance and both CPU cores over matched sustained capture windows

#### Scenario: Unavailable or invalid profile
- **WHEN** a build cannot run, the selected mode is unverified or frames fail validation
- **THEN** the affected comparison is recorded as blocked or inconclusive without claiming a performance improvement
