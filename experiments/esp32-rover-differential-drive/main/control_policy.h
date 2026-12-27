// SPDX-License-Identifier: Apache-2.0
#pragma once
#include <stdint.h>
#include "control_config.h"
#include "control_mapping.h"
namespace control {
constexpr int kNoController = -1;
enum class ControlState { Disconnected, Disarmed, Armed, Failsafe };
enum class TransitionReason {
    Reset, ControllerSelected, NeutralObserved, Armed, Disarmed,
    ControllerDisconnected, InvalidController, WatchdogExpired, OutputFailure
};
struct ControllerReport {
    int controllerIndex;
    uint32_t receivedAtMs;
    int axisX, axisY, axisRX, axisRY;
    bool validGamepad, optionsPressed, circlePressed;
};
struct MotorOutput { int target = 0; int applied = 0; bool reversalInterlock = false; };
struct ControlOutput { MotorOutput left, right; };
class ControlPolicy {
public:
    bool controllerConnected(int index, bool validGamepad) {
        if (index < 0 || !validGamepad || activeController_ != kNoController) return false;
        activeController_ = index;
        state_ = ControlState::Disarmed;
        resetSession();
        lastTransition_ = TransitionReason::ControllerSelected;
        return true;
    }
    void controllerDisconnected(int index) {
        if (index != activeController_) return;
        activeController_ = kNoController;
        enterSafetyState(ControlState::Disconnected, TransitionReason::ControllerDisconnected);
    }
    void outputFailed() {
        outputFaultLatched_ = true;
        enterSafetyState(ControlState::Failsafe, TransitionReason::OutputFailure);
    }
    bool submitReport(const ControllerReport& report) {
        if (report.controllerIndex != activeController_) return false;
        if (!report.validGamepad) {
            enterSafetyState(ControlState::Failsafe, TransitionReason::InvalidController);
            return true;
        }
        const bool optionsEdge = report.optionsPressed && !previousOptionsPressed_;
        const bool circleEdge = report.circlePressed && !previousCirclePressed_;
        previousOptionsPressed_ = report.optionsPressed;
        previousCirclePressed_ = report.circlePressed;
        hasFreshReport_ = true;
        lastFreshReportAtMs_ = report.receivedAtMs;
        if (report.circlePressed) {
            if (circleEdge) {
                enterSafetyState(ControlState::Disarmed, TransitionReason::Disarmed);
                previousOptionsPressed_ = report.optionsPressed;
                previousCirclePressed_ = true;
            }
            return true;
        }
        const bool neutralNow = bothSticksNeutral(report.axisX, report.axisY,
                                                  report.axisRX, report.axisRY);
        if (state_ == ControlState::Armed) {
            output_.left.target = motorCommandFromAxisY(report.axisY);
            output_.right.target = motorCommandFromAxisY(report.axisRY);
            beginReversal(output_.left);
            beginReversal(output_.right);
            return true;
        }
        const bool wasNeutralReady = neutralReady_;
        if (neutralNow && !neutralReady_) {
            neutralReady_ = true;
            lastTransition_ = TransitionReason::NeutralObserved;
        }
        if (optionsEdge && wasNeutralReady && neutralNow && !outputFaultLatched_) {
            state_ = ControlState::Armed;
            output_ = {};
            updateClockInitialized_ = true;
            lastControlUpdateAtMs_ = report.receivedAtMs;
            lastTransition_ = TransitionReason::Armed;
        }
        return true;
    }
    void update(uint32_t nowMs) {
        if (state_ == ControlState::Armed &&
            (!hasFreshReport_ || nowMs - lastFreshReportAtMs_ >= kFreshReportWatchdogMs)) {
            enterSafetyState(ControlState::Failsafe, TransitionReason::WatchdogExpired);
            return;
        }
        if (state_ != ControlState::Armed) return;
        if (!updateClockInitialized_) {
            updateClockInitialized_ = true;
            lastControlUpdateAtMs_ = nowMs;
            return;
        }
        if (nowMs - lastControlUpdateAtMs_ < kControlUpdateIntervalMs) return;
        lastControlUpdateAtMs_ = nowMs;
        stepMotor(output_.left);
        stepMotor(output_.right);
    }
    int activeController() const { return activeController_; }
    ControlState state() const { return state_; }
    TransitionReason lastTransition() const { return lastTransition_; }
    bool neutralReady() const { return neutralReady_; }
    bool armed() const { return state_ == ControlState::Armed; }
    bool hasFreshReport() const { return hasFreshReport_; }
    uint32_t lastFreshReportAtMs() const { return lastFreshReportAtMs_; }
    uint32_t freshnessAgeMs(uint32_t nowMs) const {
        return hasFreshReport_ ? nowMs - lastFreshReportAtMs_ : UINT32_MAX;
    }
    ControlOutput output() const { return output_; }
private:
    static int sign(int v) { return (v > 0) - (v < 0); }
    static void stepMotor(MotorOutput& motor) {
        if (motor.reversalInterlock) { motor.reversalInterlock = false; return; }
        if (motor.applied < motor.target) {
            motor.applied += kMotorSlewPerUpdate;
            if (motor.applied > motor.target) motor.applied = motor.target;
        } else if (motor.applied > motor.target) {
            motor.applied -= kMotorSlewPerUpdate;
            if (motor.applied < motor.target) motor.applied = motor.target;
        }
    }
    void beginReversal(MotorOutput& motor) {
        if (sign(motor.applied) == 0 || sign(motor.target) == 0 ||
            sign(motor.applied) == sign(motor.target)) return;
        motor.applied = 0;
        motor.reversalInterlock = true;
    }
    void resetSession() {
        neutralReady_ = false;
        hasFreshReport_ = false;
        lastFreshReportAtMs_ = 0;
        previousOptionsPressed_ = false;
        previousCirclePressed_ = false;
        output_ = {};
        updateClockInitialized_ = false;
        lastControlUpdateAtMs_ = 0;
    }
    void enterSafetyState(ControlState state, TransitionReason reason) {
        state_ = state;
        resetSession();
        lastTransition_ = reason;
    }
    int activeController_ = kNoController;
    ControlState state_ = ControlState::Disconnected;
    TransitionReason lastTransition_ = TransitionReason::Reset;
    bool neutralReady_ = false, hasFreshReport_ = false;
    uint32_t lastFreshReportAtMs_ = 0;
    bool previousOptionsPressed_ = false, previousCirclePressed_ = false;
    ControlOutput output_{};
    bool updateClockInitialized_ = false;
    uint32_t lastControlUpdateAtMs_ = 0;
    bool outputFaultLatched_ = false;
};
}
