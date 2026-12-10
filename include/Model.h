#pragma once
#include <Arduino.h>
// Internal FSM states are richer than the three state strings allowed by portal telemetry.
enum class State : uint8_t { Boot, Locked, Pin, Factor, Unlocked, Denied, Lockout, Alarm };
// Shared by MQTT and serial: lockout/denial remain LOCKED unless a tamper alarm is latched.
inline const char* safeStateName(State state) {
    return state == State::Alarm      ? "TAMPER_ALARM"
           : state == State::Unlocked ? "UNLOCKED"
                                      : "LOCKED";
}
inline const char* stateName(State state) {
    switch (state) {
    case State::Boot:
        return "BOOT";
    case State::Locked:
        return "LOCKED";
    case State::Pin:
        return "PIN_ENTRY";
    case State::Factor:
        return "LIGHT_FACTOR";
    case State::Unlocked:
        return "UNLOCKED";
    case State::Denied:
        return "DENIED";
    case State::Lockout:
        return "LOCKOUT";
    case State::Alarm:
        return "ALARM";
    }
    return "UNKNOWN";
}
// Copyable frame shared by value; it contains neither PIN digits nor Wi-Fi credentials.
struct Snapshot {
    State state;
    uint8_t attempts, pinCount, candidate, progress, angle;
    uint16_t adc;
    uint8_t seconds;
    bool online, wifiConnected, baselineReady;
    char reason[20];
};
