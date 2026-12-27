// SPDX-License-Identifier: Apache-2.0

#include "control_telemetry.h"

#include <Arduino.h>

#include <cstdio>

#include "bridge_command.h"
#include "shared_console.h"

namespace {

constexpr unsigned int kControlProtocolVersion = 1;

const char* stateName(control::ControlState state) {
    switch (state) {
        case control::ControlState::Disconnected:
            return "disconnected";
        case control::ControlState::Disarmed:
            return "disarmed";
        case control::ControlState::Armed:
            return "armed";
        case control::ControlState::Failsafe:
            return "failsafe";
    }
    return "unknown";
}

const char* transitionName(control::TransitionReason reason) {
    switch (reason) {
        case control::TransitionReason::Reset:
            return "reset";
        case control::TransitionReason::ControllerSelected:
            return "controller_selected";
        case control::TransitionReason::NeutralObserved:
            return "neutral_observed";
        case control::TransitionReason::Armed:
            return "armed";
        case control::TransitionReason::Disarmed:
            return "disarmed";
        case control::TransitionReason::ControllerDisconnected:
            return "controller_disconnected";
        case control::TransitionReason::InvalidController:
            return "invalid_controller";
        case control::TransitionReason::WatchdogExpired:
            return "watchdog_expired";
        case control::TransitionReason::OutputFailure:
            return "output_failure";
    }
    return "unknown";
}

}  // namespace

namespace control {

bool ControlTelemetryWriter::enqueue(const ControlTelemetrySnapshot& snapshot, bool significantTransition) {
    // Keep one queue slot available for an asynchronous safety transition.
    if ((!significantTransition && count_ >= kQueueCapacity - 1) || count_ >= kQueueCapacity) return false;

    LineSlot& slot = queue_[(head_ + count_) % kQueueCapacity];
    const BridgeCommand leftBridge = bridgeCommandFromMotor(
        snapshot.output.left.reversalInterlock ? 0 : snapshot.output.left.applied, kMotorADirectionInverted);
    const BridgeCommand rightBridge = bridgeCommandFromMotor(
        snapshot.output.right.reversalInterlock ? 0 : snapshot.output.right.applied, kMotorBDirectionInverted);
    const char* leftDirection = leftBridge.firstDuty ? "forward" : leftBridge.secondDuty ? "reverse" : "coast";
    const char* rightDirection = rightBridge.firstDuty ? "forward" : rightBridge.secondDuty ? "reverse" : "coast";

    char freshness[16];
    if (snapshot.freshnessAgeMs == UINT32_MAX) {
        snprintf(freshness, sizeof(freshness), "null");
    } else {
        snprintf(freshness, sizeof(freshness), "%lu", static_cast<unsigned long>(snapshot.freshnessAgeMs));
    }

    const int length = snprintf(
        slot.bytes, sizeof(slot.bytes),
        "CONTROL {\"protocol_version\":%u,\"elapsed_ms\":%lu,\"event\":\"%s\","
        "\"controller_index\":%d,\"state\":\"%s\",\"freshness_age_ms\":%s,"
        "\"axis_x\":%d,\"axis_y\":%d,\"axis_rx\":%d,\"axis_ry\":%d,"
        "\"target_left\":%d,\"applied_left\":%d,\"target_right\":%d,\"applied_right\":%d,"
        "\"left_direction\":\"%s\",\"right_direction\":\"%s\","
        "\"left_duty\":%u,\"right_duty\":%u,\"left_interlock\":%s,\"right_interlock\":%s,"
        "\"transition_reason\":\"%s\",\"actuator_ready\":%s}\n",
        kControlProtocolVersion, static_cast<unsigned long>(snapshot.elapsedMs),
        significantTransition ? "control_transition" : "control_status", snapshot.activeController,
        stateName(snapshot.state), freshness, snapshot.axisX, snapshot.axisY, snapshot.axisRX, snapshot.axisRY,
        snapshot.output.left.target, snapshot.output.left.applied,
        snapshot.output.right.target, snapshot.output.right.applied,
        leftDirection, rightDirection,
        static_cast<unsigned int>(leftBridge.firstDuty ? leftBridge.firstDuty : leftBridge.secondDuty),
        static_cast<unsigned int>(rightBridge.firstDuty ? rightBridge.firstDuty : rightBridge.secondDuty),
        snapshot.output.left.reversalInterlock ? "true" : "false",
        snapshot.output.right.reversalInterlock ? "true" : "false", transitionName(snapshot.transitionReason),
        snapshot.actuatorReady ? "true" : "false");

    if (length < 0 || static_cast<size_t>(length) >= sizeof(slot.bytes)) return false;

    slot.length = static_cast<uint16_t>(length);
    slot.offset = 0;
    ++count_;
    return true;
}

void ControlTelemetryWriter::service() {
    if (count_ == 0) return;

    LineSlot& slot = queue_[head_];
    const size_t remaining = slot.length - slot.offset;

    // Queue the complete line atomically through BTstack's existing TX ring.
    // Partial writes would allow a synchronous BTDIAG record to split this JSON
    // object between loop passes.
    const size_t written = shared_console::tryWrite(
        reinterpret_cast<const uint8_t*>(slot.bytes + slot.offset), remaining);
    if (written == 0) return;
    slot.offset = static_cast<uint16_t>(slot.offset + written);

    if (slot.offset == slot.length) {
        slot.length = 0;
        slot.offset = 0;
        head_ = static_cast<uint8_t>((head_ + 1) % kQueueCapacity);
        --count_;
    }
}

}  // namespace control
