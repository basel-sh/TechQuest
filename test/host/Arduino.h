#pragma once
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
using std::max;
using std::min;
constexpr int HIGH = 1, LOW = 0, INPUT_PULLUP = 2, ADC_11db = 3;
inline uint32_t clockMs = 0;
inline int adcValue = 2000;
inline int pins[40];
inline uint32_t millis() { return clockMs; }
inline void delay(unsigned n) { clockMs += n; }
inline void pinMode(int, int) {}
inline int digitalRead(int p) { return pins[p]; }
inline int analogRead(int) { return adcValue; }
inline void analogReadResolution(int) {}
inline void analogSetPinAttenuation(int, int) {}
inline uint32_t ledcSetup(int, int frequency, int) { return frequency; }
inline void ledcAttachPin(int, int) {}
inline void ledcWrite(int, uint32_t) {}
inline void ledcWriteTone(int, int) {}
struct SerialMock {
    std::string output;
    void begin(int) {}
    void println(const char* text) { output += std::string(text) + "\n"; }
    template <class... T> void printf(const char* format, T... args) {
        char buffer[1024];
        std::snprintf(buffer, sizeof(buffer), format, args...);
        output += buffer;
    }
};
inline SerialMock Serial;
