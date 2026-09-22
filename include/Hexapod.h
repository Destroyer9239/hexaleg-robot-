#pragma once
#include "RobotConfig.h"
class Hexapod {
public:
    Hexapod();
    bool begin();
    void update(uint32_t now);
    void stand();
    void center();
    void crouch();
    void bodyUp();
    void bodyDown();
    void movePose(const RobotPose& pose, uint32_t durationMs);
    void moveLeg(LegID id, const LegPose& pose, uint32_t durationMs);
    void testLeg(LegID id);
    void testAll();
    void walkForward();
    void stopWalking();
    bool isWalking() const { return walking_; }
    bool isMoving() const;
    bool isTesting() const { return testing_; }
    void status() const;
private:
    RobotPose offsetPose(const LegPose& offset) const;
    void cancelTest();
    void diagnosticStep(uint32_t now);
    void applyPose(const RobotPose& pose, uint32_t durationMs, uint32_t now);
    void gaitStep(uint32_t now);
    RobotPose currentPose() const;
    Leg frontLeft_, middleLeft_, rearLeft_, frontRight_, middleRight_, rearRight_;
    std::array<Leg*, legCount> legs_;
    bool ready_ = false;
    bool testing_ = false, testAll_ = false, holding_ = false;
    size_t testIndex_ = 0, testStep_ = 0;
    uint32_t holdAt_ = 0;
    bool walking_ = false, settling_ = false;
    size_t gaitPhase_ = 0;
};
