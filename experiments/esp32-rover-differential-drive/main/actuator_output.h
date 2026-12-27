// SPDX-License-Identifier: Apache-2.0
#pragma once
#include "control_policy.h"
namespace control {
class ActuatorOutput {
public:
    bool begin();
    bool apply(const ControlOutput& output);
    bool safeStop();
    bool initialized() const { return initialized_; }
private:
    bool writeMotor(int command, uint8_t firstPin, uint8_t secondPin, bool inverted);
    void disableBridge();
    bool initialized_ = false;
    bool attached_[4]{};
};
}
