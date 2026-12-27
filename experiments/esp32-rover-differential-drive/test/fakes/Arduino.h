#pragma once
#include <stdint.h>
constexpr int OUTPUT = 1;
constexpr int LOW = 0;
constexpr int HIGH = 1;
void pinMode(uint8_t pin, int mode);
void digitalWrite(uint8_t pin, int level);
bool ledcAttachChannel(uint8_t pin, uint32_t frequency, uint8_t resolution, uint8_t channel);
bool ledcWrite(uint8_t pin, uint32_t duty);
bool ledcDetach(uint8_t pin);
