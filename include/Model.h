#pragma once
#include <Arduino.h>
// The safe moves between these steps during startup, access, and faults.
enum class State : uint8_t { Boot, Locked, Pin, Factor, Unlocked, Denied, Lockout, Alarm };
// Convert the current step to one of the three status names the portal accepts.
inline const char* safeStateName(State state) {
    return state == State::Alarm      ? "TAMPER_ALARM"
           : state == State::Unlocked ? "UNLOCKED"
                                      : "LOCKED";
}
// Return a readable name for every internal safe state.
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
// A small copy of current status for the display, serial report, and network.
struct Snapshot {
    // Current step, such as PIN entry, unlocked, or alarm.
    State state;
    // Failed tries, confirmed digits, selected digit, progress percent, and servo angle.
    uint8_t attempts, pinCount, candidate, progress, angle;
    // Latest raw light reading, from 0 to 4095.
    uint16_t adc;
    // Seconds left for the current access step.
    uint16_t seconds;
    bool recovered = false;
    uint32_t recoveryId = 0;
    // MQTT write status, Wi-Fi connection, and light calibration readiness.
    bool online, wifiConnected, baselineReady;
    // Short alarm message displayed on the screen.
    char reason[20];
};
