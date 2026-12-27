// SPDX-License-Identifier: Apache-2.0
#pragma once
#include <stdint.h>
#include "control_config.h"
namespace control {
inline int clampAxis(int value) {
    if (value < kAxisMinimum) return kAxisMinimum;
    if (value > kAxisMaximum) return kAxisMaximum;
    return value;
}
inline bool axisIsNeutral(int value) {
    const int axis = clampAxis(value);
    return axis >= -kAxisDeadZone && axis <= kAxisDeadZone;
}
inline int scaleRounded(int magnitude, int inputSpan, int outputSpan) {
    return static_cast<int>((static_cast<int32_t>(magnitude) * outputSpan + inputSpan / 2) / inputSpan);
}
inline int motorCommandFromAxisY(int value) {
    const int axis = clampAxis(value);
    if (axisIsNeutral(axis)) return 0;
    // Bluepad32 stick-up is negative Y. Positive command means forward.
    if (axis < 0) return scaleRounded(-axis - kAxisDeadZone, -kAxisMinimum - kAxisDeadZone,
                                      kMotorCommandMaximum);
    return -scaleRounded(axis - kAxisDeadZone, kAxisMaximum - kAxisDeadZone,
                         kMotorCommandMaximum);
}
inline bool bothSticksNeutral(int leftX, int leftY, int rightX, int rightY) {
    return axisIsNeutral(leftX) && axisIsNeutral(leftY) &&
           axisIsNeutral(rightX) && axisIsNeutral(rightY);
}
}
