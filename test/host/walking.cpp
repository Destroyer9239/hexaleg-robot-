#include <cassert>
#include <cmath>
#include <iostream>
#include "Arduino.h"
#include "Gait.h"
#include "WalkButton.h"
uint32_t fakeNow = 0;
bool buttonDown = false;
FakeSerial Serial;
int outputs[18] = {};
int attached = 0;
// Mock only GPIO/timer output; real Leg, Hexapod, parser, gait and debounce run.
namespace ServoOutput {
bool validPin(int p) { return p==1 || p==2 || (p>=4 && p<=18) || p==21 || p==39; }
int attach(int) { return attached < 18 ? attached++ : -1; }
void write(int channel,int pulse) { assert(channel>=0 && channel<18); outputs[channel]=pulse; }
void commit() {}
bool start() { return attached==18; }
void stop() { attached=0; }
}
#include "../../src/main.cpp"

void advance(uint32_t ms) {
    for(uint32_t i=0;i<ms;i+=10) { fakeNow+=9; loop(); }
}
void send(const std::string& text) { Serial.send(text+"\r\n"); advance(20); }
void assertNeutral() { for(int pulse:outputs) assert(pulse==1500); }

int main() {
    WalkButton debounce(25);
    assert(!debounce.update(true,100));
    assert(!debounce.update(false,110));
    assert(!debounce.update(true,115));
    assert(!debounce.update(true,139));
    assert(debounce.update(true,140) && debounce.pressed());
    assert(!debounce.update(false,0xfffffff0));
    assert(debounce.update(false,9) && !debounce.pressed());

    RobotPose neutral{};
    for(auto& p:neutral) p={90,90,90};
    RobotPose current=neutral;
    for(size_t phase=0;phase<12;++phase) {
        const auto next=Gait::target(phase,current,neutral,18,15);
        int raised=0;
        for(size_t i=0;i<6;++i) {
            for(float a:next[i]) assert(a>=65 && a<=115);
            if(next[i][1]<90) ++raised;
            if(phase%3!=1) assert(next[i][0]==current[i][0]);
        }
        assert(raised==(phase%3==2 ? 0 : 3));
        if(phase%3==1) {
            for(size_t i=0;i<6;++i) {
                bool swing=Gait::inTripodA(i)==(phase%6<3);
                assert(next[i][0]==(swing?108:72));
            }
        }
        current=next;
    }
    setup(); advance(1600);
    assert(initialized && !startup && attached==18);
    assert(Serial.output.find("READY")!=std::string::npos);
    assertNeutral();
    buttonDown=true; advance(50); assert(robot.isWalking());
    advance(150);
    assert(outputs[1]<1480 && outputs[2]>1520); // A short hold must already lift FL.
    advance(2700);
    assert(Serial.output.find("Gait: A SWING")!=std::string::npos);
    bool changed=false;
    for(int pulse:outputs) { assert(pulse>=1222 && pulse<=1778); changed |= pulse!=1500; }
    assert(changed);
    buttonDown=false; advance(50); assert(!robot.isWalking());
    advance(2100); assertNeutral(); assert(!robot.isMoving());

    send("walk"); assert(robot.isWalking()); advance(5000);
    assert(Serial.output.find("Gait: B SWING")!=std::string::npos);
    send("stop"); advance(2100); assertNeutral();
    buttonDown=true; advance(50); assert(robot.isWalking());
    send("center"); advance(1600); assert(!robot.isWalking()); assertNeutral();
    advance(1000); assert(!robot.isWalking()); // held key must not defeat serial override
    buttonDown=false; advance(50); buttonDown=true; advance(50); assert(robot.isWalking());
    buttonDown=false; advance(50); advance(2100);

    send("CROUCH"); advance(1600);
    assert(outputs[1]>1500 && outputs[10]<1500); // mirrored femurs
    send("up"); advance(1600); assert(outputs[1]<1500 && outputs[10]>1500);
    send("down"); advance(1600); assert(outputs[1]>1500 && outputs[10]<1500);
    send("stand"); advance(1600); assertNeutral();
    send("test"); advance(50000); assert(!robot.isTesting()); assertNeutral();
    for(const char* id:{"FL","ML","RL","FR","MR","RR"})
        assert(Serial.output.find(std::string("Test ")+id+" complete.")!=std::string::npos);
    send(std::string(60,'x')); assert(Serial.output.find("Command too long")!=std::string::npos);
    send("test XX"); assert(Serial.output.find("Unknown leg")!=std::string::npos);
    send("status"); send("help"); assert(!robot.isWalking());
    std::cout << "PASS: gait phases/support groups/bounds, debounce+rollover, real firmware hold/release, stop, overrides, inversion, poses, six-leg diagnostics and parser.\n";
}
