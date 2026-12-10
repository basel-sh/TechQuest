// Fake I2C devices for PC tests, including missing devices and failed reads.
#pragma once
#include "Arduino.h"
#include <cassert>
// Remember pretend sensor registers, chip identity, and injected faults.
struct WireMock {
    uint8_t addr = 0, reg = 0, value = 0, imuAddress = 0x68, whoAmI = 0x68;
    uint8_t bytesWritten = 0, temporaryBadIds = 0;
    uint8_t registers[128] = {};
    uint8_t badReadRegister = 0xFF;
    int16_t gyroXRaw = 0, accelXRaw = 0, accelZRaw = 8192;
    int pos = 0;
    bool first = true;
    bool imu = true, oled = true;
    bool unexpected70 = false, secondImu = false, failReset = false, shortRead = false;
    bool failBurst = false;
    bool resetSeen = false, signalResetSeen = false, wakeSeen = false;
    bool earlyIdRead = false, earlyDataRead = false;
    uint32_t resetAt = 0, signalResetAt = 0, wakeAt = 0;
    bool begin(int, int, int) { return true; }
    void setTimeOut(int) {}
    void beginTransmission(uint8_t a) {
        addr = a;
        first = true;
        bytesWritten = 0;
    }
    size_t write(uint8_t v) {
        if (first) {
            reg = v;
            first = false;
        } else
            value = v;
        ++bytesWritten;
        return 1;
    }
    size_t write(const uint8_t*, size_t n) { return n; }
    int endTransmission(bool = true) {
        bool isImu = imu && (addr == imuAddress || (secondImu && addr == 0x69));
        if (!isImu)
            return (addr == 0x3C && oled) || (addr == 0x70 && unexpected70) ? 0 : 2;
        if (bytesWritten >= 2 && reg == 0x1D)
            assert(whoAmI == 0x70);
        if (bytesWritten >= 2 && reg == 0x6B && value == 0x80) {
            if (failReset)
                return 2;
            resetAt = millis();
            resetSeen = true;
            wakeSeen = false;
        } else if (bytesWritten >= 2 && reg == 0x68 && value == 7) {
            assert(resetSeen && millis() - resetAt >= 100);
            signalResetSeen = true;
            signalResetAt = millis();
        } else if (bytesWritten >= 2 && reg == 0x6B && value == 1) {
            assert(signalResetSeen && millis() - signalResetAt >= 100);
            wakeSeen = true;
            wakeAt = millis();
        }
        if (bytesWritten >= 2)
            registers[reg] = value;
        return 0;
    }
    size_t requestFrom(uint8_t, size_t n, bool) {
        pos = 0;
        if (shortRead || (failBurst && reg == 0x3B))
            return 0;
        return n;
    }
    int read() {
        if (reg == 0x75) {
            earlyIdRead |= !wakeSeen || millis() - wakeAt < 100;
            if (temporaryBadIds) {
                --temporaryBadIds;
                return 0;
            }
            return whoAmI;
        }
        if (reg != 0x3B)
            return registers[reg] ^ (reg == badReadRegister ? 0x08 : 0);
        earlyDataRead |= !wakeSeen || millis() - wakeAt < 100;
        int index = pos++;
        if (index == 8)
            return uint16_t(gyroXRaw) >> 8;
        if (index == 9)
            return uint16_t(gyroXRaw) & 0xFF;
        if (index == 0)
            return uint16_t(accelXRaw) >> 8;
        if (index == 1)
            return uint16_t(accelXRaw) & 0xFF;
        if (index == 4)
            return uint16_t(accelZRaw) >> 8;
        return index == 5 ? uint16_t(accelZRaw) & 0xFF : 0;
    }
};
inline WireMock Wire;
