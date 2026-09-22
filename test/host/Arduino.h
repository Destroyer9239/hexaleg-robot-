#pragma once
#include <cstdint>
#include <cstddef>
#include <cstdio>
#include <string>
#include <deque>
#define INPUT_PULLUP 2
#define LOW 0
#define HIGH 1
extern uint32_t fakeNow;
extern bool buttonDown;
inline uint32_t millis() { return fakeNow; }
inline void delay(uint32_t ms) { fakeNow += ms; }
inline void pinMode(int, int) {}
inline int digitalRead(int) { return buttonDown ? LOW : HIGH; }
struct FakeSerial {
    std::string output;
    std::deque<char> input;
    void begin(int) {}
    void println(const char* s) { output += s; output += "\r\n"; }
    template<typename... Args> void printf(const char* format, Args... args) {
        char buffer[1024]; std::snprintf(buffer,sizeof(buffer),format,args...); output += buffer;
    }
    int available() const { return static_cast<int>(input.size()); }
    int read() { char c=input.front(); input.pop_front(); return c; }
    void send(const std::string& s) { for(char c:s) input.push_back(c); }
};
extern FakeSerial Serial;
