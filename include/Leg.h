#pragma once

#include <Arduino.h>
#include "ServoOutput.h"
#include <array>

struct JointConfig {
    int pin;
    float minAngle;
    float maxAngle;
    float neutralAngle;
    float offsetAngle;
    int minPulseUs; // Mapping endpoints at output angles 0 and 180 degrees.
    int maxPulseUs;
    bool inverted;
};

using JointAngles = std::array<float, 3>; // Coxa, femur, tibia.
using LegConfig = std::array<JointConfig, 3>;

class Leg {
public:
    explicit Leg(const LegConfig& config) : config_(config) {}
    Leg(const Leg&) = delete;
    Leg& operator=(const Leg&) = delete;
    bool begin();
    bool valid() const;
    void center(uint32_t durationMs = 1000);
    void moveSmooth(float coxa, float femur, float tibia, uint32_t durationMs);
    void moveAt(const JointAngles& angles, uint32_t durationMs, uint32_t now);
    void update(uint32_t now);
    bool isMoving() const { return moving_; }
    const JointAngles& positions() const { return current_; }
    const JointAngles& target() const { return target_; }

private:
    float clampAngle(size_t joint, float angle) const;
    void writePositions();
    LegConfig config_;
    int channels_[3] = {-1, -1, -1};
    JointAngles current_{};
    JointAngles start_{};
    JointAngles target_{};
    uint32_t startedAt_ = 0;
    uint32_t lastUpdate_ = 0;
    uint32_t duration_ = 0;
    bool ready_ = false;
    bool moving_ = false;
};
