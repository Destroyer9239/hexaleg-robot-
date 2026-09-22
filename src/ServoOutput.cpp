#include "ServoOutput.h"
#include <soc/gpio_struct.h>
namespace {
hw_timer_t* timer = nullptr;
portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;
int pins[ServoOutput::capacity];
uint16_t staged[ServoOutput::capacity];
volatile uint16_t pending[ServoOutput::capacity];
uint16_t active[ServoOutput::capacity];
size_t count = 0;
uint16_t tick = 0;
uint32_t highLow = 0, highUpper = 0;
void IRAM_ATTR onTick() {
    if (tick == 0) {
        portENTER_CRITICAL_ISR(&mux);
        for (size_t i = 0; i < count; ++i) active[i] = pending[i];
        portEXIT_CRITICAL_ISR(&mux);
        GPIO.out_w1ts = highLow;
        GPIO.out1_w1ts.val = highUpper;
    } else if (tick <= 125) {
        uint32_t low = 0, upper = 0;
        for (size_t i = 0; i < count; ++i) {
            if (active[i] == tick) {
                if (pins[i] < 32) low |= uint32_t(1) << pins[i];
                else upper |= uint32_t(1) << (pins[i] - 32);
            }
        }
        GPIO.out_w1tc = low;
        GPIO.out1_w1tc.val = upper;
    }
    if (++tick == 1000) tick = 0;
}
}
bool ServoOutput::validPin(int pin) {
    // Excludes straps, USB, flash/PSRAM, UART0 and onboard LED.
    return pin == 1 || pin == 2 || (pin >= 4 && pin <= 18) ||
           pin == 21 || (pin >= 39 && pin <= 42) || pin == 47;
}
int ServoOutput::attach(int pin) {
    if (timer || count >= capacity || !validPin(pin)) return -1;
    for (size_t i = 0; i < count; ++i) if (pins[i] == pin) return -1;
    pins[count] = pin;
    staged[count] = pending[count] = 1500 / tickUs;
    pinMode(pin, OUTPUT); digitalWrite(pin, LOW);
    if (pin < 32) highLow |= uint32_t(1) << pin;
    else highUpper |= uint32_t(1) << (pin - 32);
    return static_cast<int>(count++);
}
void ServoOutput::write(int channel, int pulseUs) {
    if (channel < 0 || static_cast<size_t>(channel) >= count) return;
    pulseUs = constrain(pulseUs, 500, 2500);
    staged[channel] = (pulseUs + tickUs / 2) / tickUs;
}
void ServoOutput::commit() {
    portENTER_CRITICAL(&mux);
    for (size_t i = 0; i < count; ++i) pending[i] = staged[i];
    portEXIT_CRITICAL(&mux);
}
bool ServoOutput::start() {
    if (timer) return true;
    if (count != capacity) return false;
    commit(); tick = 0;
    timer = timerBegin(0, 80, true); // Arduino core 2.x: 1 MHz timer.
    if (!timer) return false;
    timerAttachInterrupt(timer, &onTick, true);
    timerAlarmWrite(timer, tickUs, true); timerAlarmEnable(timer);
    return true;
}
void ServoOutput::stop() {
    if (timer) { timerAlarmDisable(timer); timerEnd(timer); timer = nullptr; }
    for (size_t i = 0; i < count; ++i) digitalWrite(pins[i], LOW);
    count = 0; highLow = highUpper = 0;
}
