#pragma once
#include "Pose.h"

// Angle-space tripod demonstration, not geometry-based locomotion.
namespace Gait {
constexpr size_t phaseCount = 6;
inline bool inTripodA(size_t leg) {
    for (auto id : tripodA) if (static_cast<size_t>(id) == leg) return true;
    return false;
}
inline const char* phaseName(size_t phase) {
    constexpr const char* names[] = {"A LIFT", "A SWING", "A LOWER", "B LIFT", "B SWING", "B LOWER"};
    return names[phase % phaseCount];
}
// Preserve coxa positions during lift/lower; sweep support legs backward
// while the lifted tripod swings forward. Inversion is handled by Leg.
inline RobotPose target(size_t phase, const RobotPose& current,
                        const RobotPose& neutral, float stride, float lift) {
    RobotPose result = neutral;
    phase %= phaseCount;
    for (size_t i = 0; i < legCount; ++i) {
        const bool swing = inTripodA(i) == (phase < 3);
        result[i][0] = current[i][0];
        if (phase % 3 == 1) result[i][0] = neutral[i][0] + (swing ? stride : -stride);
        if (phase % 3 != 2 && swing) {
            result[i][1] -= lift;
            result[i][2] += lift;
        }
    }
    return result;
}
}
