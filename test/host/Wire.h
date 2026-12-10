#pragma once
#include "Arduino.h"
struct WireMock {
    uint8_t addr = 0, reg = 0;
    int pos = 0;
    bool first = true;
    bool imu = true, oled = true;
    void begin(int, int, int) {}
    void setTimeOut(int) {}
    void beginTransmission(uint8_t a) {
        addr = a;
        first = true;
    }
    size_t write(uint8_t v) {
        if (first) {
            reg = v;
            first = false;
        }
        return 1;
    }
    size_t write(const uint8_t*, size_t n) { return n; }
    int endTransmission(bool = true) { return (addr == 0x68 ? imu : oled) ? 0 : 2; }
    size_t requestFrom(uint8_t, size_t n, bool) {
        pos = 0;
        return n;
    }
    int read() {
        if (reg == 0x75)
            return 0x68;
        return pos++ == 4 ? 0x40 : 0;
    }
};
inline WireMock Wire;
