#pragma once
#include <Arduino.h>
enum class State : uint8_t { Boot, Locked, Pin, Factor, Unlocked, Denied, Lockout, Alarm };
struct Snapshot {
    State state;
    uint8_t attempts, pinCount, candidate, progress, angle;
    uint16_t adc;
    uint8_t seconds;
    bool online, wifiConnected, baselineReady;
    char reason[20];
};
