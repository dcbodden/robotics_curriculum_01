// SPDX-License-Identifier: Apache-2.0
#pragma once
#include <stdint.h>

namespace control {
constexpr int kAxisMinimum = -512;
constexpr int kAxisMaximum = 511;
constexpr int kAxisDeadZone = 40;
constexpr int kMotorCommandMaximum = 255;
// Set each flag only after the unloaded forward rotation is observed.
constexpr bool kMotorADirectionInverted = false;
constexpr bool kMotorBDirectionInverted = false;
constexpr uint32_t kControlUpdateIntervalMs = 20;
constexpr int kMotorSlewPerUpdate = 16;
constexpr uint32_t kFreshReportWatchdogMs = 300;
constexpr uint8_t kMotorAin1Pin = 26;
constexpr uint8_t kMotorAin2Pin = 27;
constexpr uint8_t kMotorBin3Pin = 32;
constexpr uint8_t kMotorBin4Pin = 33;
constexpr uint8_t kDriverSleepPin = 13;
constexpr uint8_t kMotorAin1PwmChannel = 0;
constexpr uint8_t kMotorAin2PwmChannel = 1;
constexpr uint8_t kMotorBin3PwmChannel = 2;
constexpr uint8_t kMotorBin4PwmChannel = 3;
constexpr uint32_t kMotorPwmFrequencyHz = 20000;
constexpr uint8_t kMotorPwmResolutionBits = 8;
constexpr uint32_t kMotorPwmMaximumDuty = (1UL << kMotorPwmResolutionBits) - 1UL;
constexpr uint32_t kControlTelemetryIntervalMs = 200;
static_assert(kMotorCommandMaximum == static_cast<int>(kMotorPwmMaximumDuty), "PWM range mismatch");
static_assert(kMotorAin1Pin != kMotorAin2Pin && kMotorAin1Pin != kMotorBin3Pin &&
              kMotorAin1Pin != kMotorBin4Pin && kMotorAin1Pin != kDriverSleepPin &&
              kMotorAin2Pin != kMotorBin3Pin && kMotorAin2Pin != kMotorBin4Pin &&
              kMotorAin2Pin != kDriverSleepPin && kMotorBin3Pin != kMotorBin4Pin &&
              kMotorBin3Pin != kDriverSleepPin && kMotorBin4Pin != kDriverSleepPin,
              "GPIOs must be unique");
static_assert(kFreshReportWatchdogMs <= 500 && kFreshReportWatchdogMs > kControlUpdateIntervalMs,
              "Watchdog interval invalid");
}
