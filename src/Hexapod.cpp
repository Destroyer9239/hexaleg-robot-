#include "Hexapod.h"
#include <cmath>
#include "Gait.h"
Hexapod::Hexapod()
    : frontLeft_(RobotConfig::legs[0]), middleLeft_(RobotConfig::legs[1]),
      rearLeft_(RobotConfig::legs[2]), frontRight_(RobotConfig::legs[3]),
      middleRight_(RobotConfig::legs[4]), rearRight_(RobotConfig::legs[5]),
      legs_{{&frontLeft_, &middleLeft_, &rearLeft_, &frontRight_, &middleRight_, &rearRight_}} {}
bool Hexapod::begin() {
    if (ready_) return true;
    bool used[49] = {};
    for (size_t i = 0; i < legCount; ++i) {
        if (!legs_[i]->valid()) return false;
        for (const auto& c : RobotConfig::legs[i]) {
            if (used[c.pin] || c.pin == RobotConfig::forwardButtonPin) return false;
            used[c.pin] = true;
        }
    }
    for (auto leg : legs_) {
        if (!leg->begin()) { ServoOutput::stop(); return false; }
    }
    ready_ = ServoOutput::start();
    if (!ready_) ServoOutput::stop();
    return ready_;
}
RobotPose Hexapod::offsetPose(const LegPose& offset) const {
    RobotPose pose{};
    for (size_t i = 0; i < legCount; ++i)
        for (size_t j = 0; j < 3; ++j)
            pose[i][j] = RobotConfig::legs[i][j].neutralAngle + offset[j];
    return pose;
}
void Hexapod::cancelTest() {
    if (testing_) Serial.println("Diagnostic cancelled; applying new command.");
    testing_ = false;
    walking_ = false;
    settling_ = false;
}
void Hexapod::movePose(const RobotPose& pose, uint32_t durationMs) {
    if (!ready_) return;
    // Reject invalid input as one command rather than moving a partial robot.
    for (const auto& leg : pose)
        for (float angle : leg) if (!std::isfinite(angle)) return;
    cancelTest();
    const uint32_t now = millis();
    applyPose(pose, durationMs, now);
}
void Hexapod::applyPose(const RobotPose& pose, uint32_t durationMs, uint32_t now) {
    for (size_t i = 0; i < legCount; ++i) legs_[i]->moveAt(pose[i], durationMs, now);
    ServoOutput::commit();
}
void Hexapod::stand() { movePose(offsetPose(RobotConfig::standOffset), RobotConfig::moveDurationMs); }
void Hexapod::center() { movePose(offsetPose({0,0,0}), RobotConfig::moveDurationMs); }
void Hexapod::crouch() { movePose(offsetPose(RobotConfig::crouchOffset), RobotConfig::moveDurationMs); }
void Hexapod::bodyUp() { movePose(offsetPose(RobotConfig::upOffset), RobotConfig::moveDurationMs); }
void Hexapod::bodyDown() { movePose(offsetPose(RobotConfig::downOffset), RobotConfig::moveDurationMs); }
void Hexapod::moveLeg(LegID id, const LegPose& pose, uint32_t durationMs) {
    const size_t i = static_cast<size_t>(id);
    if (!ready_ || i >= legCount) return;
    cancelTest(); legs_[i]->moveAt(pose, durationMs, millis()); ServoOutput::commit();
}
bool Hexapod::isMoving() const {
    for (const auto leg : legs_) if (leg->isMoving()) return true;
    return false;
}
void Hexapod::testLeg(LegID id) {
    if (!ready_ || static_cast<size_t>(id) >= legCount) return;
    center(); // Known stance before isolating one leg.
    testIndex_ = static_cast<size_t>(id);
    testStep_ = 0; testing_ = true; testAll_ = false; holding_ = false;
    Serial.printf("Diagnostic queued: %s (centering first)\r\n", legName(id));
}
void Hexapod::testAll() {
    testLeg(LegID::FrontLeft); testAll_ = true;
    Serial.println("Testing order: FL ML RL FR MR RR");
}
void Hexapod::diagnosticStep(uint32_t now) {
    constexpr LegPose offsets[] = {{0,-15,15}, {15,-15,15}, {-15,-15,15}, {0,0,0}};
    constexpr const char* labels[] = {"LIFT", "FORWARD", "BACKWARD", "NEUTRAL"};
    if (testStep_ == 4) {
        Serial.printf("Test %s complete.\r\n", legName(static_cast<LegID>(testIndex_)));
        if (!testAll_ || ++testIndex_ == legCount) {
            testing_ = false; Serial.println("Diagnostic complete. READY"); return;
        }
        testStep_ = 0;
    }
    const auto pose = offsetPose(offsets[testStep_]);
    legs_[testIndex_]->moveAt(pose[testIndex_], RobotConfig::moveDurationMs, now);
    Serial.printf("Test %s: %s\r\n", legName(static_cast<LegID>(testIndex_)), labels[testStep_]);
    ++testStep_; holding_ = false;
}
void Hexapod::update(uint32_t now) {
    if (!ready_) return;
    for (auto leg : legs_) leg->update(now);
    if (!isMoving()) {
        if (settling_) {
            settling_ = false;
            applyPose(offsetPose(RobotConfig::standOffset), RobotConfig::moveDurationMs, now);
            Serial.println("Returning to STAND.");
        } else if (walking_) gaitStep(now);
    }
    if (testing_ && !isMoving()) {
        if (!holding_) { holding_ = true; holdAt_ = now; }
        if (now - holdAt_ >= RobotConfig::poseHoldMs) diagnosticStep(now);
    }
    ServoOutput::commit();
}
void Hexapod::status() const {
    Serial.printf("Walking: %s | settling: %s\r\n", walking_ ? "YES" : "NO", settling_ ? "YES" : "NO");
    Serial.printf("18 joints | %s | diagnostic %s | logical degrees C/F/T\r\n",
                  isMoving() ? "MOVING" : "IDLE", testing_ ? "ACTIVE" : "OFF");
    for (size_t i = 0; i < legCount; ++i) {
        const auto& p = legs_[i]->positions(); const auto& t = legs_[i]->target();
        Serial.printf("%s current %.1f/%.1f/%.1f -> %.1f/%.1f/%.1f\r\n",
                      legName(static_cast<LegID>(i)), p[0],p[1],p[2],t[0],t[1],t[2]);
    }
}

RobotPose Hexapod::currentPose() const {
    RobotPose result{};
    for (size_t i = 0; i < legCount; ++i) result[i] = legs_[i]->positions();
    return result;
}

void Hexapod::walkForward() {
    if (!ready_ || walking_) return;
    // Start from a known neutral pose, including after a diagnostic/crouch.
    center();
    walking_ = true;
    gaitPhase_ = 0;
    Serial.println("WALK FORWARD: alternating tripod angle simulation.");
    if (!isMoving()) gaitStep(millis());
    else Serial.println("Centering before first gait phase; keep W held.");
}

void Hexapod::gaitStep(uint32_t now) {
    const auto pose = Gait::target(gaitPhase_, currentPose(), offsetPose({0,0,0}),
                                  RobotConfig::strideAngle, RobotConfig::liftAngle);
    const uint32_t durations[] = {RobotConfig::gaitLiftMs, RobotConfig::gaitSwingMs, RobotConfig::gaitLowerMs};
    applyPose(pose, durations[gaitPhase_ % 3], now);
    Serial.printf("Gait: %s\r\n", Gait::phaseName(gaitPhase_));
    gaitPhase_ = (gaitPhase_ + 1) % Gait::phaseCount;
}

void Hexapod::stopWalking() {
    if (!ready_ || !walking_) return;
    const uint32_t now = millis();
    for (auto leg : legs_) leg->update(now);
    auto lower = offsetPose({0,0,0});
    const auto current = currentPose();
    for (size_t i = 0; i < legCount; ++i) lower[i][0] = current[i][0];
    walking_ = false;
    settling_ = true;
    applyPose(lower, RobotConfig::gaitStopLowerMs, now);
    Serial.println("WALK STOP: lowering legs before centering.");
}
