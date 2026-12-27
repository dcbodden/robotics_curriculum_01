// SPDX-License-Identifier: Apache-2.0
#pragma once
#include <stdint.h>
#include "control_config.h"
namespace control {
struct BridgeCommand { uint8_t firstDuty; uint8_t secondDuty; };
inline BridgeCommand bridgeCommandFromMotor(int command, bool inverted = false) {
    if (command > kMotorCommandMaximum) command = kMotorCommandMaximum;
    if (command < -kMotorCommandMaximum) command = -kMotorCommandMaximum;
    if (inverted) command = -command;
    if (command > 0) return {static_cast<uint8_t>(command), 0};
    if (command < 0) return {0, static_cast<uint8_t>(-command)};
    return {0, 0};
}
}
