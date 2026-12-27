#include <Arduino.h>
#include "actuator_output.h"
#include "control_config.h"
#include <assert.h>
#include <stdio.h>
#include <initializer_list>
using namespace control;
static int level[40]{};
static uint32_t duty[40]{};
static bool attached[40]{};
static int failPin=-1;
static bool sleepWentHighBeforeZero=false;
void pinMode(uint8_t, int) {}
void digitalWrite(uint8_t pin, int value) {
    if (pin==kDriverSleepPin && value==HIGH) {
        for (uint8_t input : {kMotorAin1Pin,kMotorAin2Pin,kMotorBin3Pin,kMotorBin4Pin})
            if (!attached[input] || duty[input]!=0) sleepWentHighBeforeZero=true;
    }
    level[pin]=value;
}
bool ledcAttachChannel(uint8_t pin, uint32_t, uint8_t, uint8_t) { attached[pin]=true; return true; }
bool ledcWrite(uint8_t pin, uint32_t value) {
    if (pin==failPin) return false;
    duty[pin]=value;
    return true;
}
bool ledcDetach(uint8_t pin) { attached[pin]=false; return true; }
int main() {
    ActuatorOutput out;
    assert(out.begin());
    assert(!sleepWentHighBeforeZero);
    assert(level[kDriverSleepPin]==HIGH);
    ControlOutput command{};
    command.left.applied=80;
    command.right.applied=-40;
    assert(out.apply(command));
    assert(duty[kMotorAin1Pin]==80 && duty[kMotorAin2Pin]==0);
    assert(duty[kMotorBin3Pin]==0 && duty[kMotorBin4Pin]==40);
    command.right.applied=80;
    assert(out.apply(command));
    assert(duty[kMotorAin1Pin]==80 && duty[kMotorAin2Pin]==0);
    assert(duty[kMotorBin3Pin]==80 && duty[kMotorBin4Pin]==0);
    command.right.applied=-40;
    assert(out.apply(command));
    command.left.reversalInterlock=true;
    assert(out.apply(command));
    assert(duty[kMotorAin1Pin]==0 && duty[kMotorBin4Pin]==40);
    assert(out.safeStop());
    for (uint8_t input : {kMotorAin1Pin,kMotorAin2Pin,kMotorBin3Pin,kMotorBin4Pin}) assert(duty[input]==0);
    command.left.reversalInterlock=false;
    failPin=kMotorBin4Pin;
    assert(!out.apply(command));
    assert(!out.initialized());
    assert(level[kDriverSleepPin]==LOW);
    for (uint8_t input : {kMotorAin1Pin,kMotorAin2Pin,kMotorBin3Pin,kMotorBin4Pin}) assert(level[input]==LOW);
    puts("Actuator startup, independent output and failure checks passed.");
}
