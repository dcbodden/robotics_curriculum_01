#include "control_policy.h"
#include "bridge_command.h"
#include <assert.h>
#include <stdio.h>
using namespace control;
static ControllerReport report(uint32_t t, int leftY=0, int rightY=0,
                               bool options=false, bool circle=false,
                               int leftX=0, int rightX=0, bool valid=true) {
    return {0,t,leftX,leftY,rightX,rightY,valid,options,circle};
}
int main() {
    assert(motorCommandFromAxisY(-512)==255);
    assert(motorCommandFromAxisY(511)==-255);
    assert(motorCommandFromAxisY(-40)==0);
    assert(motorCommandFromAxisY(40)==0);
    assert(motorCommandFromAxisY(-900)==255);
    assert(motorCommandFromAxisY(900)==-255);
    assert(bothSticksNeutral(0,0,0,0));
    assert(!bothSticksNeutral(0,0,0,41));
    assert(bridgeCommandFromMotor(300).firstDuty==255);
    assert(bridgeCommandFromMotor(-300).secondDuty==255);
    assert(bridgeCommandFromMotor(50,true).secondDuty==50);
    assert(bridgeCommandFromMotor(0).firstDuty==0);
    ControlPolicy p;
    assert(p.controllerConnected(0,true));
    assert(p.submitReport(report(1,0,41)));
    assert(!p.neutralReady());
    assert(p.submitReport(report(2,0,0,true)));
    assert(!p.armed()); // neutral must precede OPTIONS edge
    assert(p.submitReport(report(3)));
    assert(p.submitReport(report(4,0,0,true)));
    assert(p.armed());
    assert(p.submitReport(report(5,-512,0)));
    p.update(25);
    assert(p.output().left.applied==16 && p.output().right.applied==0);
    assert(p.submitReport(report(26,0,-512)));
    p.update(46);
    assert(p.output().left.applied==0 && p.output().right.applied==16);
    assert(p.submitReport(report(47,-512,-256)));
    p.update(67);
    assert(p.output().left.applied==16 && p.output().right.applied>16);
    assert(p.output().left.target==255 && p.output().right.target>0);
    assert(p.submitReport(report(68,-512,511)));
    assert(p.output().right.applied==0 && p.output().right.reversalInterlock);
    assert(!p.output().left.reversalInterlock);
    p.update(88);
    assert(!p.output().right.reversalInterlock);
    assert(p.output().right.applied==0 && p.output().left.applied>16);
    p.update(108);
    assert(p.output().right.applied<0);
    assert(p.submitReport(report(109,0,0,false,true)));
    assert(p.state()==ControlState::Disarmed);
    assert(p.output().left.applied==0 && p.output().right.applied==0);
    assert(p.submitReport(report(110,0,0,true,true)));
    assert(!p.armed());
    assert(p.submitReport(report(111)));
    assert(p.submitReport(report(112,0,0,true)));
    assert(p.armed());
    p.update(412);
    assert(p.state()==ControlState::Failsafe);
    assert(p.output().left.applied==0 && p.output().right.applied==0);
    assert(p.submitReport(report(413)));
    assert(p.submitReport(report(414,0,0,true)));
    assert(p.armed());
    assert(p.submitReport(report(415,0,0,false,false,0,0,false)));
    assert(p.state()==ControlState::Failsafe);
    assert(p.submitReport(report(416)));
    assert(p.submitReport(report(417,0,0,true)));
    assert(p.armed());
    p.outputFailed();
    assert(p.state()==ControlState::Failsafe);
    assert(p.lastTransition()==TransitionReason::OutputFailure);
    assert(p.output().left.target==0 && p.output().right.target==0);
    assert(p.submitReport(report(418)));
    assert(p.submitReport(report(419,0,0,true)));
    assert(!p.armed());
    p.controllerDisconnected(0);
    assert(p.state()==ControlState::Disconnected);
    assert(!p.submitReport(report(500,-512,-512)));
    puts("Rover mapping and policy checks passed.");
}
