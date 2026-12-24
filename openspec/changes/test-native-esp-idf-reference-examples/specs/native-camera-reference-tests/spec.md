# Native camera reference tests

## Purpose

Isolate SoftAP, HTTP and MJPEG behavior using traceable native Espressif examples on the rover camera board.

## ADDED Requirements

### Requirement: Reproducible reference images

The experiment SHALL pin upstream sources, document adaptations and produce distinct native images without the custom viewer, sender or Arduino stack.

#### Scenario: Select a workload
- **WHEN** a contributor builds the reference set with private credentials
- **THEN** the AP image starts only Wi-Fi, the HTTP image adds the simple GET example and the camera image adds the Espressif JPEG chunk handler with the existing VGA settings

#### Scenario: Protect settings
- **WHEN** credentials are absent or invalid
- **THEN** no open AP is started and no secret is logged

### Requirement: Staged bench evidence

The experiment SHALL record firmware identity, AP access, HTTP response and video results separately, including any blocked checks.

#### Scenario: Compare stages
- **WHEN** the operator tests each image on the same USB-only board and netbook
- **THEN** the record distinguishes association, page access, visible motion, stalls and recovery from server-side writes and identifies the last installed firmware

#### Scenario: Separate sensor activity from transfer load
- **WHEN** live streaming stalls
- **THEN** compare ping and HTTP without streaming on the camera image with a fixed JPEG stream using the same handler and no camera initialization
