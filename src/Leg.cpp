#include "Leg.h"
#include <cmath>

namespace {
constexpr uint32_t updateIntervalMs = 20;
float outputAngle(const JointConfig& c, float logical) {
    return c.neutralAngle + (c.inverted ? -1.0f : 1.0f) *
           (logical - c.neutralAngle) + c.offsetAngle;
}
}

bool Leg::valid() const {
    // Validate the entire configuration before enabling any output.
    for (size_t i = 0; i < config_.size(); ++i) {
        const auto& c = config_[i];
        if (!std::isfinite(c.minAngle) || !std::isfinite(c.maxAngle) ||
            !std::isfinite(c.neutralAngle) || !std::isfinite(c.offsetAngle) ||
            c.minAngle > c.maxAngle || c.neutralAngle < c.minAngle ||
            c.neutralAngle > c.maxAngle ||
            outputAngle(c, c.minAngle) < 0 || outputAngle(c, c.minAngle) > 180 ||
            outputAngle(c, c.maxAngle) < 0 || outputAngle(c, c.maxAngle) > 180 || c.minPulseUs < 500 ||
            c.maxPulseUs > 2500 || c.minPulseUs >= c.maxPulseUs ||
            !ServoOutput::validPin(c.pin)) return false;
        for (size_t j = 0; j < i; ++j) {
            if (c.pin == config_[j].pin) return false;
        }
    }
    return true;
}

bool Leg::begin() {
    if (ready_) return true;
    if (!valid()) return false;
    for (size_t i = 0; i < config_.size(); ++i) {
        channels_[i] = ServoOutput::attach(config_[i].pin);
        if (channels_[i] < 0) return false;
        current_[i] = config_[i].neutralAngle;
    }
    ready_ = true;
    target_ = start_ = current_;
    // Initial physical positions are unknown: first command establishes neutral.
    writePositions();
    return true;
}

float Leg::clampAngle(size_t joint, float angle) const {
    const auto& c = config_[joint];
    return fmaxf(c.minAngle, fminf(c.maxAngle, angle));
}

void Leg::writePositions() {
    for (size_t i = 0; i < config_.size(); ++i) {
        const auto& c = config_[i];
        const float angle = outputAngle(c, current_[i]);
        const float pulseUs = c.minPulseUs + (c.maxPulseUs - c.minPulseUs) * angle / 180.0f;
        ServoOutput::write(channels_[i], static_cast<int>(lroundf(pulseUs)));
    }
}

void Leg::center(uint32_t durationMs) {
    moveSmooth(config_[0].neutralAngle, config_[1].neutralAngle,
               config_[2].neutralAngle, durationMs);
}

void Leg::moveSmooth(float coxa, float femur, float tibia, uint32_t durationMs) {
    moveAt({coxa, femur, tibia}, durationMs, millis());
}

void Leg::moveAt(const JointAngles& angles, uint32_t durationMs, uint32_t now) {
    if (!ready_) return;
    for (float angle : angles) if (!std::isfinite(angle)) return;
    update(now); // A retarget starts from the most recent commanded position.
    start_ = current_;
    target_ = {clampAngle(0, angles[0]), clampAngle(1, angles[1]), clampAngle(2, angles[2])};
    startedAt_ = lastUpdate_ = now;
    duration_ = durationMs;
    // An unchanged pose must not delay the next gait phase.
    moving_ = durationMs != 0 && target_ != current_;
    if (!moving_) {
        current_ = target_;
        writePositions();
    }
}

void Leg::update(uint32_t now) {
    if (!ready_ || !moving_) return;
    const uint32_t elapsed = now - startedAt_; // Unsigned subtraction handles millis rollover.
    if (elapsed >= duration_) {
        current_ = target_;
        moving_ = false;
    } else {
        if (now - lastUpdate_ < updateIntervalMs) return;
        const float t = static_cast<float>(elapsed) / duration_;
        const float blend = t * t * (3.0f - 2.0f * t); // Gentle start and stop.
        for (size_t i = 0; i < current_.size(); ++i) {
            current_[i] = start_[i] + (target_[i] - start_[i]) * blend;
        }
    }
    lastUpdate_ = now;
    writePositions();
}
