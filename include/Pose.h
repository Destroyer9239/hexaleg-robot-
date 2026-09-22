#pragma once
#include "Leg.h"
enum class LegID { FrontLeft, MiddleLeft, RearLeft, FrontRight, MiddleRight, RearRight };
constexpr size_t legCount = 6;
using LegPose = JointAngles;
using RobotPose = std::array<LegPose, legCount>; // LegID order; coxa/femur/tibia.
constexpr std::array<LegID, 3> tripodA = {{LegID::FrontLeft, LegID::MiddleRight, LegID::RearLeft}};
constexpr std::array<LegID, 3> tripodB = {{LegID::FrontRight, LegID::MiddleLeft, LegID::RearRight}};
inline const char* legName(LegID id) {
    constexpr const char* names[] = {"FL", "ML", "RL", "FR", "MR", "RR"};
    const auto i = static_cast<size_t>(id);
    return i < legCount ? names[i] : "INVALID";
}
