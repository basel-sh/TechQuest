// Fake Arduino hardware for PC tests; these functions do not drive real pins.
#pragma once
#include <algorithm>
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
using std::max;
using std::min;
constexpr int HIGH = 1, LOW = 0, INPUT_PULLUP = 2, ADC_11db = 3;
// Tests control time and input values so results are repeatable.
inline uint32_t clockMs = 0;
inline int adcValue = 1140;
inline int pins[40];
inline uint32_t millis() { return clockMs; }
inline void delay(unsigned n) { clockMs += n; }
inline void pinMode(int, int) {}
inline int digitalRead(int p) { return pins[p]; }
inline int analogRead(int) { return adcValue; }
inline void analogReadResolution(int) {}
inline void analogSetPinAttenuation(int, int) {}
inline uint32_t ledcSetup(int channel, int frequency, int bits) {
    assert(channel == 0 && frequency == 50 && bits == 16);
    return frequency;
}
inline void ledcAttachPin(int pin, int channel) { assert(pin == 18 && channel == 0); }
inline uint32_t pwmDuty[16] = {};
inline void ledcWrite(int channel, uint32_t duty) { pwmDuty[channel] = duty; }
// Keep serial messages in memory so tests can check them.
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
