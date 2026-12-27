// SPDX-License-Identifier: Apache-2.0
#include "actuator_output.h"
#include <Arduino.h>
#include "bridge_command.h"
#include "control_config.h"
namespace control {
namespace {
constexpr uint8_t pins[] = {kMotorAin1Pin, kMotorAin2Pin, kMotorBin3Pin, kMotorBin4Pin};
constexpr uint8_t channels[] = {kMotorAin1PwmChannel, kMotorAin2PwmChannel,
                                kMotorBin3PwmChannel, kMotorBin4PwmChannel};
}
bool ActuatorOutput::begin() {
    if (initialized_) return true;
    pinMode(kDriverSleepPin, OUTPUT);
    digitalWrite(kDriverSleepPin, LOW);
    for (uint8_t pin : pins) {
        pinMode(pin, OUTPUT);
        digitalWrite(pin, LOW);
    }
    for (unsigned i = 0; i < 4; ++i) {
        attached_[i] = ledcAttachChannel(pins[i], kMotorPwmFrequencyHz,
                                         kMotorPwmResolutionBits, channels[i]);
        if (!attached_[i] || !ledcWrite(pins[i], 0)) {
            disableBridge();
            return false;
        }
    }
    digitalWrite(kDriverSleepPin, HIGH);
    initialized_ = true;
    return true;
}
bool ActuatorOutput::writeMotor(int command, uint8_t firstPin, uint8_t secondPin, bool inverted) {
    const BridgeCommand bridge = bridgeCommandFromMotor(command, inverted);
    // Never energize a direction before the opposing input has been cleared.
    if (bridge.firstDuty) return ledcWrite(secondPin, 0) && ledcWrite(firstPin, bridge.firstDuty);
    if (bridge.secondDuty) return ledcWrite(firstPin, 0) && ledcWrite(secondPin, bridge.secondDuty);
    const bool firstCleared = ledcWrite(firstPin, 0);
    const bool secondCleared = ledcWrite(secondPin, 0);
    return firstCleared && secondCleared;
}
bool ActuatorOutput::apply(const ControlOutput& output) {
    if (!initialized_) return false;
    const bool left = writeMotor(output.left.reversalInterlock ? 0 : output.left.applied,
                                 kMotorAin1Pin, kMotorAin2Pin, kMotorADirectionInverted);
    const bool right = writeMotor(output.right.reversalInterlock ? 0 : output.right.applied,
                                  kMotorBin3Pin, kMotorBin4Pin, kMotorBDirectionInverted);
    if (!left || !right) disableBridge();
    return left && right;
}
bool ActuatorOutput::safeStop() {
    if (!initialized_) return false;
    const bool left = writeMotor(0, kMotorAin1Pin, kMotorAin2Pin, false);
    const bool right = writeMotor(0, kMotorBin3Pin, kMotorBin4Pin, false);
    if (!left || !right) disableBridge();
    return left && right;
}
void ActuatorOutput::disableBridge() {
    digitalWrite(kDriverSleepPin, LOW);
    for (unsigned i = 0; i < 4; ++i) {
        if (attached_[i]) ledcDetach(pins[i]);
        attached_[i] = false;
        pinMode(pins[i], OUTPUT);
        digitalWrite(pins[i], LOW);
    }
    initialized_ = false;
}
}
