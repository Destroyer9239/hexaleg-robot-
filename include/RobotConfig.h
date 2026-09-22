#pragma once
#include "Pose.h"
namespace RobotConfig {
// Joint order: coxa, femur, tibia. Simulation-only calibration.
constexpr std::array<LegConfig, legCount> legs = {{
    {{{4,65,115,90,0,500,2500,false}, {5,65,115,90,0,500,2500,false}, {6,65,115,90,0,500,2500,false}}}, // FL
    {{{7,65,115,90,0,500,2500,false}, {8,65,115,90,0,500,2500,false}, {9,65,115,90,0,500,2500,false}}}, // ML
    {{{10,65,115,90,0,500,2500,false}, {11,65,115,90,0,500,2500,false}, {12,65,115,90,0,500,2500,false}}}, // RL
    {{{13,65,115,90,0,500,2500,true}, {14,65,115,90,0,500,2500,true}, {15,65,115,90,0,500,2500,true}}}, // FR
    {{{16,65,115,90,0,500,2500,true}, {17,65,115,90,0,500,2500,true}, {18,65,115,90,0,500,2500,true}}}, // MR
    {{{21,65,115,90,0,500,2500,true}, {1,65,115,90,0,500,2500,true}, {2,65,115,90,0,500,2500,true}}} // RR
}};
// Logical offsets from calibrated neutral; no physical geometry implied.
constexpr LegPose standOffset = {{0,0,0}};
constexpr LegPose crouchOffset = {{0,20,-20}};
constexpr LegPose upOffset = {{0,-15,15}};
constexpr LegPose downOffset = {{0,12,-12}};
constexpr uint32_t moveDurationMs = 1400;
constexpr uint32_t poseHoldMs = 400;
constexpr int forwardButtonPin = 39;
constexpr uint32_t buttonDebounceMs = 25;
constexpr float strideAngle = 18;
constexpr float liftAngle = 15;
constexpr uint32_t gaitLiftMs = 350;
constexpr uint32_t gaitSwingMs = 800;
constexpr uint32_t gaitLowerMs = 350;
constexpr uint32_t gaitStopLowerMs = 450;
}
