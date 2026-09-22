#pragma once
#include <Arduino.h>
// Shared 50 Hz software PWM for Wokwi architecture tests only.
namespace ServoOutput {
constexpr size_t capacity = 18;
constexpr uint16_t tickUs = 20;
bool validPin(int pin);
int attach(int pin);
void write(int channel, int pulseUs);
void commit();
bool start();
void stop();
}
