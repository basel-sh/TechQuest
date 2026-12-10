#pragma once
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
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
inline void ledcSetup(int, int, int) {}
inline void ledcAttachPin(int, int) {}
inline void ledcWrite(int, uint32_t) {}
inline void ledcWriteTone(int, int) {}
struct SerialMock {
    void begin(int) {}
    void println(const char*) {}
    template <class... T> void printf(const char*, T...) {}
};
inline SerialMock Serial;
