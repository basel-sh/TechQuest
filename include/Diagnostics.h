#pragma once
#include "Model.h"

// Observations, not a blanket hardware pass. Flags separate init, readback, data and calibration.
struct StartupHealth {
    bool i2c = false, servoPwm = false, buzzerPwm = false;
    bool storage = false, savedDataValid = false, savedAlarm = false;
    bool imu = false, imuSample = false, imuBaseline = false, oled = false;
    bool imuStartupDone = false;
    bool imuConfigVerified = false;
    uint32_t imuReadMs = 0, imuReadFailures = 0;
    uint8_t i2cSeen[16] = {};
    uint8_t imuAddress = 0, i2cLastError = 0;
    uint8_t imuProbe68 = 0xFF, imuProbe69 = 0xFF;
    const char* imuStatus = "POWER SETTLING";
    uint8_t imuId = 0, savedAttempts = 0, buttonsLow = 0;
    uint16_t adcMin = 4095, adcMax = 0;
    uint32_t adcSamples = 0, adcFaults = 0;
    float accelerationG = 0, rotationDps = 0;
};

void startupDiagnosticsBegin(uint32_t now);
void startupDiagnosticsUpdate(const StartupHealth& health, const Snapshot& snapshot, uint32_t now);
bool startupDiagnosticsDone();
