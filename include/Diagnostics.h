#pragma once
#include "Model.h"

// Observations, not a blanket hardware pass. Flags separate init, readback, data and calibration.
struct StartupHealth {
    // Whether the shared sensor bus and output signals started successfully.
    bool i2c = false, servoPwm = false;
    // Whether saved security data was readable, valid, and already in alarm.
    bool storage = false, savedDataValid = false, savedAlarm = false;
    // Track motion-sensor checks and display communication separately.
    bool imu = false, imuSample = false, imuBaseline = false, oled = false;
    bool imuStartupDone = false;
    bool imuConfigVerified = false;
    // Record sensor read duration and the number of incomplete reads.
    uint32_t imuReadMs = 0, imuReadFailures = 0;
    // One bit per I2C address records which devices answered the scan.
    uint8_t i2cSeen[16] = {};
    uint8_t imuAddress = 0, i2cLastError = 0;
    uint8_t imuProbe68 = 0xFF, imuProbe69 = 0xFF;
    const char* imuStatus = "POWER SETTLING";
    uint8_t imuId = 0, savedAttempts = 0, buttonsLow = 0;
    // Smallest and largest light readings seen during startup.
    uint16_t adcMin = 4095, adcMax = 0;
    uint32_t adcSamples = 0, adcFaults = 0;
    float accelerationG = 0, rotationDps = 0;
};

// Start collecting the one-time serial startup report.
void startupDiagnosticsBegin(uint32_t now);
// Print the next report section when ready; call repeatedly from loop().
void startupDiagnosticsUpdate(const StartupHealth& health, const Snapshot& snapshot, uint32_t now);
// Return true once every startup report section has been printed.
bool startupDiagnosticsDone();
