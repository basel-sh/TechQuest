// Main safe program: read inputs, choose the safe state, and control outputs.
// Wi-Fi runs separately. It only receives status and cannot open the safe.
#include "Config.h"
#include "Diagnostics.h"
#include "SecurityStore.h"
#include "Services.h"
#include <Preferences.h>
#include <Wire.h>
#include <atomic>
#include <math.h>
#include <mutex>
#ifdef ARDUINO_ARCH_ESP32
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#endif

namespace {
// These variables remember what the safe is doing right now.
State state = State::Boot;
StartupHealth startupHealth;
// NVS is ESP32 storage that keeps its data after power is removed.
SecurityStore securityStore;
uint8_t escalation = 0;
uint32_t alarmDuration = cfg::tamperMs, alarmStarted = 0, lastHazard = 0, healthySince = 0;
bool storageFault = false, restoreOpen = false, recoveredOpen = false, requireRelease = false;
std::mutex actuatorMutex;
std::atomic<uint32_t> controlHeartbeat{0};
std::atomic<uint16_t> guardAdc{0};
std::atomic<bool> guardEnabled{false}, deadlineTripped{false}, deadlinePending{false};
std::atomic<bool> deadlineCommitFailed{false};
bool storageOK = false, imuReady = false, oledReady = false, baselineReady = false;
uint8_t failures = 0, entered = 0, faultSamples = 0, motionSamples = 0, angle = 0;
// The digit currently selected on the PIN screen, from 0 to 9.
uint8_t candidate = 0;
char input[sizeof(cfg::pin)] = {};
char reason[20] = "STARTING";
// Saved clock times let us schedule work without waiting in place.
uint32_t since = 0, lastADC = 0, lastI2C = 0, lastUI = 0, lastReport = 0;
uint32_t stableSince = 0;
uint32_t brightSince = 0;
bool brightTiming = false;
bool stable = false, freshBright = false;
// raw is the latest light reading; filtered is its smoothed value.
uint16_t raw = 0;
float filtered = 0, bright = 0, baseX = 0, baseY = 0, baseZ = 0;
uint16_t baselineSamples = 0;
uint16_t lightSamples = 0;
// Remember the raw button level, accepted level, and last change time.
struct Button {
    bool rawHigh = true, high = true;
    uint32_t changed = 0;
};
Button buttons[3];
// Start the motion sensor in small steps so the rest of the safe keeps running.
enum class ImuPhase : uint8_t {
    PowerWait,
    Scan,
    Reset,
    ResetWait,
    SignalReset,
    SignalWait,
    Wake,
    WakeWait,
    Identify,
    Configure,
    Settle,
    Verify,
    DataCheck,
    Ready,
    Failed
};
ImuPhase imuPhase = ImuPhase::PowerWait;
uint32_t imuSince = 0, scanSince = 0;
uint32_t lastStartupRetry = 0;
uint8_t scanAddress = 1, imuAddress = cfg::mpu, imuConfigIndex = 0, idAttempts = 0;
// Match the team's proven sensor sketch: +/-4g, +/-500deg/s, 50Hz, 20Hz LPFs.
// Acceleration remains in g here; the test sketch converted its values to m/s^2.
constexpr float imuAccelLsbPerG = 8192.0f, imuGyroLsbPerDps = 65.5f;
// Each sensor setting has an address, a value, and bits to check afterward.
struct ImuSetting {
    uint8_t reg, value, mask;
};
constexpr ImuSetting imuSettings[] = {
    {0x6C, 0, 0x3F},  {0x1B, 8, 0xFB}, {0x1C, 8, 0xF8}, {0x1A, 4, 0x07},
    {0x19, 19, 0xFF}, {0x6B, 1, 0x7F}, {0x1D, 4, 0x0F} // Final setting is MPU6500-only.
};
// Turn the sensor ID into a readable model name.
const char* imuModel() { return startupHealth.imuId == 0x70 ? "MPU6500" : "MPU6050"; }
// The MPU6500 needs one more setting than the MPU6050.
uint8_t imuSettingCount() { return startupHealth.imuId == 0x70 ? 7 : 6; }
// Return true when enough milliseconds have passed, even when the clock wraps around.
bool due(uint32_t now, uint32_t then, uint32_t ms) { return now - then >= ms; }
// Send the servo an open or lock command using its configured pulse length.
void servo(bool open) {
    std::lock_guard<std::mutex> lock(actuatorMutex);
    if (open && deadlineTripped.load())
        return;
    angle = open ? 90 : 0;
    uint32_t us = open ? cfg::unlockUs : cfg::lockUs;
    ledcWrite(cfg::servoChannel, (us * 65535UL) / 20000UL);
}
// Called independently of the I2C-owning loop. A wedged HAL cannot hold the latch open.
void deadlinePoll(uint32_t now) {
    if (!guardEnabled.load() || now - controlHeartbeat.load() <= cfg::controlDeadlineMs ||
        deadlineTripped.load())
        return;
    {
        std::lock_guard<std::mutex> lock(actuatorMutex);
        deadlineTripped = true;
        ledcWrite(cfg::servoChannel, cfg::lockUs * 65535UL / 20000UL);
    }
    deadlineCommitFailed = !securityStore.emergencyAlarm();
    Snapshot s{};
    auto saved = securityStore.snapshot();
    s.state = State::Alarm;
    s.attempts = saved.attempts;
    s.adc = guardAdc.load();
    snprintf(s.reason, sizeof(s.reason), "CONTROL DEADLINE");
    telemetryUpdate(s);
    deadlinePending = true;
}
bool startDeadlineGuard() {
    controlHeartbeat = millis();
#ifdef ARDUINO_ARCH_ESP32
    if (xTaskCreatePinnedToCore(
            [](void*) {
                for (;;) {
                    deadlinePoll(millis());
                    vTaskDelay(pdMS_TO_TICKS(5));
                }
            },
            "latch-guard", 4096, nullptr, 3, nullptr, 0) != pdPASS)
        return false;
#endif
    guardEnabled = true;
    return true;
}
bool saveState(SavedState next, AlarmCause cause = AlarmCause::None) {
    if (!storageOK)
        return false;
    auto r = securityStore.snapshot();
    r.state = next;
    r.attempts = failures;
    r.tier = escalation;
    r.cause = cause;
    r.duration = next == SavedState::Alarm ? alarmDuration : 0;
    return securityStore.save(r);
}
// Change the safe state, restart its timer, and request a fresh status report.
void enter(State next, uint32_t now) {
    state = next;
    since = now;
    lastReport = now - 2000;
}
// Lock first, remember the alarm, then update saved data and serial output.
void alarm(const char* why, uint32_t now, AlarmCause cause = AlarmCause::Sensor,
           uint32_t duration = cfg::tamperMs) {
    servo(false);
    lastHazard = now;
    healthySince = 0;
    bool blockedRestore = restoreOpen;
    restoreOpen = false;
    if (blockedRestore) {
        auto r = securityStore.snapshot();
        if (r.recoveryPending) {
            r.recoveredState = SavedState::Alarm;
            securityStore.save(r);
        }
    }
    bool wasStorageFault = storageFault;
    if (cause == AlarmCause::Storage)
        storageFault = true;
    if (state == State::Alarm) {
        if (cause == AlarmCause::Sensor || cause == AlarmCause::Deadline)
            snprintf(reason, sizeof(reason), "%s", why);
        if (storageFault && !wasStorageFault)
            saveState(SavedState::Alarm, AlarmCause::Storage);
        return;
    }
    snprintf(reason, sizeof(reason), "%s", why);
    entered = 0;
    stable = freshBright = brightTiming = false;
    alarmDuration = duration;
    alarmStarted = now;
    enter(State::Alarm, now);

    if (!saveState(SavedState::Alarm, cause))
        storageFault = true;
    Serial.printf("ALARM: %s\n", reason);
}
// Count and save one failed try. Too many failures block further attempts.
void fail(uint32_t now, bool wrongPin = true) {
    servo(false);
    entered = 0;
    if (wrongPin && failures < cfg::maxAttempts)
        ++failures;
    if (failures >= cfg::maxAttempts) {
        // Keep the stored tier field for compatibility with previous firmware,
        // but every new challenge alarm uses the same mandatory 30-second timer.
        escalation = 0;
        alarm("PIN LOCKOUT", now, AlarmCause::Pin);
        return;
    }
    if (!saveState(SavedState::Locked)) {
        alarm("STORAGE FAIL", now, AlarmCause::Storage);
        return;
    }
    enter(State::Denied, now);
}
void relock(uint32_t now) {
    servo(false);
    recoveredOpen = false;
    if (!saveState(SavedState::Locked))
        alarm("STORAGE FAIL", now, AlarmCause::Storage);
    else
        enter(State::Locked, now);
}
// Check whether a device answers at this I2C address; this does not test its readings.
bool ack(uint8_t addr) {
    Wire.beginTransmission(addr);
    return Wire.endTransmission() == 0;
}
// Look up whether this address answered during the startup scan.
bool imuAcked(uint8_t address) {
    return startupHealth.i2cSeen[address / 8] & (1U << (address % 8));
}
// Write one setting to the motion sensor found during startup.
bool regWrite(uint8_t reg, uint8_t value) {
    Wire.beginTransmission(imuAddress);
    Wire.write(reg);
    Wire.write(value);
    startupHealth.i2cLastError = Wire.endTransmission();
    return startupHealth.i2cLastError == 0;
}
// One register-pointer write plus a repeated-start read, terminated by STOP.
// Never accept partial frames; elapsed time is logged because a HAL timeout may exceed its target.
bool readRegs(uint8_t reg, uint8_t* buf, uint8_t len) {
    Wire.beginTransmission(imuAddress);
    Wire.write(reg);
    startupHealth.i2cLastError = Wire.endTransmission(false);
    if (startupHealth.i2cLastError != 0)
        return false;
    uint32_t readStarted = millis();
    size_t received = Wire.requestFrom(imuAddress, size_t(len), true);
    startupHealth.imuReadMs = millis() - readStarted;
    if (received != len) {
        startupHealth.i2cLastError = 0xFF; // Incomplete read, despite address ACK.
        ++startupHealth.imuReadFailures;
        Serial.printf(
            "[MPU READ FAIL] address=0x%02X reg=0x%02X requested=%u received=%u elapsed=%lums\n",
            imuAddress, reg, len, unsigned(received), (unsigned long)startupHealth.imuReadMs);
        return false;
    }
    for (uint8_t i = 0; i < len; ++i)
        buf[i] = Wire.read();
    return true;
}
// Join two sensor bytes into one signed number, with the high byte first.
int16_t word(const uint8_t* p) { return static_cast<int16_t>((uint16_t(p[0]) << 8) | p[1]); }
// Distinguish startup/device faults from saved security state in the diagnostic report.
void imuFailed(const char* detail, const char* why, uint32_t now) {
    startupHealth.imuStatus = detail;
    startupHealth.imuStartupDone = true;
    startupHealth.imu = imuReady = false;
    imuPhase = ImuPhase::Failed;
    Serial.printf("[MPU FAIL] address=0x%02X WHO_AM_I=0x%02X I2C-error=%u %s\n",
                  startupHealth.imuAddress, startupHealth.imuId, startupHealth.i2cLastError,
                  detail);
    alarm(why, now);
}
// Move to the next sensor startup step and restart its waiting timer.
void imuPhaseEnter(ImuPhase next, const char* detail, uint32_t now) {
    imuPhase = next;
    imuSince = now;
    startupHealth.imuStatus = detail;
}
// Reset, identify, configure, and test the sensor one step at a time.
void updateIMUStartup(uint32_t now) {
    // Only startup can reset/retry. Runtime disconnects remain immediate latched faults.
    switch (imuPhase) {
    case ImuPhase::PowerWait:
        if (due(now, imuSince, 100))
            imuPhaseEnter(ImuPhase::Scan, "SCANNING I2C", now);
        break;
    // Try one bus address per turn and remember which devices answer.
    case ImuPhase::Scan:
        if (!due(now, scanSince, 2))
            break;
        scanSince = now;
        Wire.beginTransmission(scanAddress);
        {
            uint8_t probeError = Wire.endTransmission();
            if (scanAddress == 0x68)
                startupHealth.imuProbe68 = probeError;
            if (scanAddress == 0x69)
                startupHealth.imuProbe69 = probeError;
            if (probeError == 0) {
                startupHealth.i2cSeen[scanAddress / 8] |= 1U << (scanAddress % 8);
                Serial.printf("[I2C SCAN] ACK address=0x%02X\n", scanAddress);
            }
        }
        if (++scanAddress <= 126)
            break;
        if (imuAcked(0x68) && imuAcked(0x69)) {
            imuFailed("Both 0x68/0x69 ACK: verify devices/AD0/bus", "MPU ADDRESS AMBIG", now);
            break;
        }
        if (!imuAcked(0x68) && !imuAcked(0x69)) {
            startupHealth.i2cLastError = startupHealth.imuProbe68;
            imuFailed(imuAcked(0x70) ? "Unexpected 0x70 seen; not an MPU6050 bus address"
                                     : "No MPU ACK at 0x68/0x69; inspect power/SDA/SCL/AD0",
                      "MPU NO ADDRESS", now);
            break;
        }
        imuAddress = imuAcked(0x68) ? 0x68 : 0x69;
        startupHealth.imuAddress = imuAddress;
        Serial.printf("[MPU] Selected I2C address=0x%02X (expected wiring=0x%02X)\n", imuAddress,
                      cfg::mpu);
        imuPhaseEnter(ImuPhase::Reset, "RESET REQUEST", now);
        break;
    case ImuPhase::Reset:
        if (!regWrite(0x6B, 0x80)) {
            imuFailed("Device-reset write failed", "MPU RESET FAIL", now);
            break;
        }
        imuPhaseEnter(ImuPhase::ResetWait, "RESET SETTLING 100ms", now);
        break;
    case ImuPhase::ResetWait:
        if (due(now, imuSince, 100))
            imuPhaseEnter(ImuPhase::SignalReset, "SIGNAL-PATH RESET", now);
        break;
    case ImuPhase::SignalReset:
        if (!regWrite(0x68, 0x07)) {
            imuFailed("Signal reset write failed", "MPU RESET FAIL", now);
            break;
        }
        imuPhaseEnter(ImuPhase::SignalWait, "SIGNAL RESET SETTLING 100ms", now);
        break;
    case ImuPhase::SignalWait:
        if (due(now, imuSince, 100))
            imuPhaseEnter(ImuPhase::Wake, "WAKE REQUEST", now);
        break;
    case ImuPhase::Wake:
        if (!regWrite(0x6B, 0x01)) {
            imuFailed("Wake/clock write failed", "MPU WAKE FAIL", now);
            break;
        }
        imuPhaseEnter(ImuPhase::WakeWait, "WAKE SETTLING 100ms", now);
        break;
    case ImuPhase::WakeWait:
        if (due(now, imuSince, 100))
            imuPhaseEnter(ImuPhase::Identify, "READ WHO_AM_I", now);
        break;
    // Read the chip identity before choosing its settings.
    case ImuPhase::Identify: {
        if (!due(now, imuSince, 20))
            break;
        imuSince = now;
        uint8_t id = 0;
        bool read = readRegs(0x75, &id, 1);
        startupHealth.imuId = id;
        Serial.printf("[MPU ID] bus-address=0x%02X register=0x75 WHO_AM_I=0x%02X read=%s try=%u\n",
                      imuAddress, id, read ? "OK" : "FAILED", ++idAttempts);
        if (read && (id == 0x68 || id == 0x70)) {
            Serial.printf("[MPU MODEL] %s detected; ranges +/-4g and +/-500deg/s\n", imuModel());
            imuPhaseEnter(ImuPhase::Configure, "CONFIGURE SUPPORTED MPU", now);
            break;
        }
        if (idAttempts < 3)
            break;
        imuFailed(read ? "Unsupported WHO_AM_I; expected 0x68 (6050) or 0x70 (6500)"
                       : "WHO_AM_I read failed after wake/retries",
                  read ? "MPU ID MISMATCH" : "MPU ID READ FAIL", now);
        break;
    }
    case ImuPhase::Configure: {
        const auto& setting = imuSettings[imuConfigIndex];
        if (!regWrite(setting.reg, setting.value)) {
            imuFailed("MPU configuration write failed", "MPU CONFIG FAIL", now);
            break;
        }
        if (++imuConfigIndex == imuSettingCount())
            imuPhaseEnter(ImuPhase::Settle, "DATA SETTLING 200ms", now);
        break;
    }
    case ImuPhase::Settle:
        if (due(now, imuSince, 200)) {
            imuConfigIndex = 0;
            imuPhaseEnter(ImuPhase::Verify, "VERIFY REGISTER CONFIGURATION", now);
        }
        break;
    // Read settings back to check that the sensor accepted them.
    case ImuPhase::Verify: {
        const auto& setting = imuSettings[imuConfigIndex];
        uint8_t actual = 0;
        if (!readRegs(setting.reg, &actual, 1) ||
            (actual & setting.mask) != (setting.value & setting.mask)) {
            Serial.printf(
                "[MPU CONFIG FAIL] register=0x%02X expected=0x%02X actual=0x%02X mask=0x%02X\n",
                setting.reg, setting.value, actual, setting.mask);
            imuFailed("MPU configuration readback failed", "MPU CONFIG FAIL", now);
            break;
        }
        if (++imuConfigIndex == imuSettingCount()) {
            startupHealth.imuConfigVerified = true;
            imuPhaseEnter(ImuPhase::DataCheck, "VERIFY FIRST MOTION FRAME", now);
        }
        break;
    }
    // A valid ID is not enough: real movement readings must work too.
    case ImuPhase::DataCheck: {
        uint8_t sample[14];
        if (!readRegs(0x3B, sample, sizeof(sample))) {
            imuFailed("Configuration OK, but 14-byte motion read failed; inspect bus/power",
                      "MPU DATA READ FAIL", now);
            break;
        }
        float x = word(sample) / imuAccelLsbPerG, y = word(sample + 2) / imuAccelLsbPerG,
              z = word(sample + 4) / imuAccelLsbPerG;
        float norm = sqrtf(x * x + y * y + z * z);
        if (norm < 0.05f || norm > 7.0f) {
            imuFailed("First motion frame has implausible acceleration", "MPU DATA FAIL", now);
            break;
        }
        startupHealth.imu = imuReady = true;
        startupHealth.imuSample = true;
        startupHealth.accelerationG = norm;
        startupHealth.imuStartupDone = true;
        imuPhaseEnter(ImuPhase::Ready,
                      startupHealth.imuId == 0x70 ? "MPU6500 READY" : "MPU6050 READY", now);
        Serial.printf("[MPU READY] model=%s config=VERIFIED bus-address=0x%02X WHO_AM_I=0x%02X\n",
                      imuModel(), imuAddress, startupHealth.imuId);
        break;
    }
    case ImuPhase::Ready:
    case ImuPhase::Failed:
        break;
    }
}
// Read movement, learn the still position, and raise an alarm when movement is too large.
void sampleIMU(uint32_t now) {
    startupHealth.imuSample = false;
    uint8_t b[14];
    if (!imuReady || !readRegs(0x3B, b, 14)) {
        startupHealth.imuStatus = "Runtime MPU data read failed";
        alarm("MPU OFFLINE", now);
        // Keep the alarm latched and continue other supervision; do not hammer a
        // failed bus with burst reads or reset it behind the security state machine.
        startupHealth.imu = false;
        return;
    }
    float x = word(b) / imuAccelLsbPerG, y = word(b + 2) / imuAccelLsbPerG,
          z = word(b + 4) / imuAccelLsbPerG;
    float gx = word(b + 8) / imuGyroLsbPerDps, gy = word(b + 10) / imuGyroLsbPerDps,
          gz = word(b + 12) / imuGyroLsbPerDps;
    float norm = sqrtf(x * x + y * y + z * z), g = sqrtf(gx * gx + gy * gy + gz * gz);
    if (norm < 0.05f || norm > 7.0f) {
        startupHealth.imuStatus = "Runtime MPU data is implausible";
        alarm("MPU DATA FAIL", now);
        return;
    }
    startupHealth.imuSample = true;
    startupHealth.imu = true;
    startupHealth.accelerationG = norm;
    startupHealth.rotationDps = g;
    if (norm > cfg::shockG) {
        Serial.printf("[TAMPER] peak=%.2fg threshold=%.2fg\n", norm, cfg::shockG);
        alarm("SHOCK >1.85G", now, AlarmCause::Motion);
        return;
    }
    // Average ten still readings to learn the normal resting position.
    if (baselineSamples < 10) {
        if (g > 15 || norm < 0.8f || norm > 1.2f) {
            baselineSamples = 0;
            baseX = baseY = baseZ = 0;
            return;
        }
        baseX += x;
        baseY += y;
        baseZ += z;
        if (++baselineSamples == 10) {
            baseX /= 10;
            baseY /= 10;
            baseZ /= 10;
        }
        return;
    }
    startupHealth.imuBaseline = baselineSamples >= 10;
    float d =
        sqrtf((x - baseX) * (x - baseX) + (y - baseY) * (y - baseY) + (z - baseZ) * (z - baseZ));
    // Require two large movement readings in a row before declaring tamper.
    float baselineNorm = sqrtf(baseX * baseX + baseY * baseY + baseZ * baseZ);
    float cosine = (x * baseX + y * baseY + z * baseZ) / (norm * baselineNorm);
    cosine = max(-1.0f, min(1.0f, cosine));
    float tilt = acosf(cosine) * 57.2957795f;
    motionSamples = (tilt > cfg::tiltDegrees || d > cfg::accelDeltaG || g > cfg::gyroLimitDps)
                        ? min(uint8_t(2), uint8_t(motionSamples + 1))
                        : 0;
    if (motionSamples >= 2)
        alarm("MOTION TAMPER", now, AlarmCause::Motion);
}
// Separate light limits stop small reading changes from switching covered/uncovered repeatedly.
bool isBright() { return filtered <= cfg::ldrReleaseThreshold; }
// A high enough smoothed reading means the light sensor is covered.
bool isCovered() { return filtered >= cfg::ldrCoverThreshold; }
// Check the original light reading for faults before smoothing it.
void sampleADC(uint32_t now) {
    raw = analogRead(cfg::ldr);
    guardAdc = raw;
    if (!startupDiagnosticsDone()) {
        ++startupHealth.adcSamples;
        startupHealth.adcMin = min(startupHealth.adcMin, raw);
        startupHealth.adcMax = max(startupHealth.adcMax, raw);
    }
    // Readings near either end of the ADC range are treated as possible wire faults.
    bool bad = raw < cfg::faultLow || raw > cfg::faultHigh;
    if (bad) {
        if (!startupDiagnosticsDone())
            ++startupHealth.adcFaults;
        stable = false;
        brightTiming = false;
        if (faultSamples < 2)
            ++faultSamples;
        if (faultSamples >= 2)
            alarm("LDR WIRE FAULT", now);
        return;
    }
    faultSamples = 0;
    // Blend old and new readings to reduce light-sensor noise.
    filtered =
        filtered == 0 ? raw : filtered * (1.0f - cfg::ldrFilterAlpha) + raw * cfg::ldrFilterAlpha;
    // Learn normal light only during startup with the sensor uncovered.
    if ((state == State::Boot || state == State::Alarm) && !baselineReady && due(now, since, 700)) {
        if (raw > cfg::ldrReleaseThreshold) {
            bright = 0;
            lightSamples = 0;
            return; // Never calibrate a covered boot as exposed.
        }
        bright += raw;
        if (++lightSamples == 20) {
            bright /= lightSamples;
            baselineReady = true;
        }
    }
}
// Handle the buttons for the current screen. A correct PIN starts the light check.
void buttonEvent(char symbol, uint32_t now) {
    if (state == State::Unlocked) {
        relock(now);
        return;
    }
    if (state == State::Denied) {
        entered = 0;
        candidate = 0;
        memset(input, 0, sizeof(input));
        enter(symbol == 'C' ? State::Locked : State::Pin, now);
        return;
    }
    if (state == State::Factor && symbol == 'C') {
        stable = false;
        freshBright = false;
        enter(State::Locked, now);
        return;
    }
    if (state != State::Locked && state != State::Pin)
        return;
    if (state == State::Locked) {
        entered = 0;
        candidate = 0;
        memset(input, 0, sizeof(input));
        enter(State::Pin, now);
        return;
    }
    since = now;

    // A moves to the next digit; after 9 it returns to 0.
    if (symbol == 'A') {
        candidate = (candidate + 1) % 10;
        return;
    }
    // C removes the last digit, or returns home if no digits were entered.
    if (symbol == 'C') {
        if (entered) {
            --entered;
            candidate = 0;
            input[entered] = 0;
        } else {
            candidate = 0;
            enter(State::Locked, now);
        }
        return;
    }
    // B confirms the selected digit. Check the PIN after all four digits.
    input[entered++] = '0' + candidate;
    candidate = 0;
    if (entered != sizeof(cfg::pin) - 1)
        return;
    input[entered] = '\0';
    if (strcmp(input, cfg::pin) != 0) {
        fail(now);
        return;
    }
    memset(input, 0, sizeof(input));
    entered = 0;
    stable = false;
    freshBright = false;
    brightTiming = false;
    enter(State::Factor, now);
}
// Wait for each button to settle. Count one press and ignore buttons pressed together.
void pollButtons(uint32_t now) {
    uint8_t pressed = 0, held = 0;
    char symbol = 0;
    for (uint8_t i = 0; i < 3; ++i)
        if (digitalRead(cfg::buttons[i]) == LOW)
            ++held;
    for (uint8_t i = 0; i < 3; ++i) {
        auto& b = buttons[i];
        bool h = digitalRead(cfg::buttons[i]) == HIGH;
        if (h != b.rawHigh) {
            b.rawHigh = h;
            b.changed = now;
        }
        if (h != b.high && due(now, b.changed, cfg::debounce)) {
            b.high = h;
            if (!h) {
                ++pressed;
                symbol = 'A' + i;
            }
        }
    }
    // Ignore chords, including a second key pressed while another is held.
    if (requireRelease) {
        if (!held && buttons[0].high && buttons[1].high && buttons[2].high)
            requireRelease = false;
        return;
    }
    if (pressed == 1 && held == 1)
        buttonEvent(symbol, now);
}
// Make a status copy for the screen, startup report, and Wi-Fi task.
Snapshot snapshot(uint32_t now) {
    Snapshot s{};
    s.state = state;
    s.attempts = failures;
    s.pinCount = entered;
    s.candidate = candidate;
    s.angle = angle;
    s.recovered = recoveredOpen;
    s.adc = raw;
    s.online = telemetryOnline();
    s.wifiConnected = telemetryWifiConnected();
    s.baselineReady = baselineReady;
    s.progress = state == State::Boot
                     ? min(100UL, (now - since) * 100UL / 1200UL)
                     : (stable ? min(100UL, (now - stableSince) * 100UL / cfg::ldrDwellMs) : 0);
    uint32_t limit = state == State::Alarm      ? alarmDuration
                     : state == State::Unlocked ? cfg::unlockMs
                     : state == State::Factor   ? cfg::ldrTimeoutMs
                                                : cfg::authTimeout;
    uint32_t elapsed = now - (state == State::Alarm ? alarmStarted : since);
    s.seconds = elapsed >= limit ? 0 : (limit - elapsed + 999) / 1000;
    snprintf(s.reason, sizeof(s.reason), "%s", reason);
    return s;
}
} // namespace
// Runs once at power-on: lock, load saved security data, and start the devices.
void setup() {
    Serial.begin(115200);
    startupDiagnosticsBegin(millis());
    startupHealth.servoPwm = ledcSetup(cfg::servoChannel, 50, 16) != 0;
    // Do not attach/command the latch until the saved state has been validated.
    for (uint8_t i = 0; i < 3; ++i) {
        pinMode(cfg::buttons[i], INPUT_PULLUP);
        buttons[i].rawHigh = buttons[i].high = digitalRead(cfg::buttons[i]) == HIGH;
        if (!buttons[i].high)
            startupHealth.buttonsLow |= 1U << i;
    }
    analogReadResolution(12);
    analogSetPinAttenuation(cfg::ldr, ADC_11db);
    startupHealth.i2c = Wire.begin(cfg::sda, cfg::scl, 100000);
    Wire.setTimeOut(20);
    since = millis();
    imuSince = since;
    storageOK = securityStore.load();
    auto saved = securityStore.snapshot();
    failures = saved.attempts;
    escalation = saved.tier;
    startupHealth.storage = storageOK;
    startupHealth.savedDataValid = storageOK;
    startupHealth.savedAttempts = saved.attempts;
    startupHealth.savedAlarm = saved.state == SavedState::Alarm;
    // Loading failed must still permit a checked fail-closed alarm commit if NVS is writable.
    ledcAttachPin(cfg::servo, cfg::servoChannel);
    if (!storageOK) {
        servo(false);
        storageFault = true;
        storageOK = true;
        alarm("STORAGE DATA FAIL", millis(), AlarmCause::Storage);
    } else if (saved.state == SavedState::Alarm) {
        servo(false);
        alarmDuration = saved.duration;
        alarmStarted = lastHazard = millis();
        storageFault = saved.cause == AlarmCause::Storage;
        snprintf(reason, sizeof(reason), "RESTORED ALARM");
        enter(State::Alarm, millis());
        Serial.printf("[RECOVERY] ALARM restored; full duration=%lums tier=%u\n",
                      (unsigned long)alarmDuration, escalation);
    } else if (saved.state == SavedState::Unlocked) {
        restoreOpen = true;
        Serial.println("[RECOVERY] UNLOCKED saved; validating sensors before open command");
    } else
        servo(false);
    if (storageOK && saved.state != SavedState::Locked && !saved.recoveryPending) {
        auto event = securityStore.snapshot();
        event.sequence = event.sequence == UINT32_MAX ? 1 : event.sequence + 1;
        event.recoveryPending = true;
        event.recoveredState = saved.state;
        if (!securityStore.save(event))
            alarm("STORAGE FAIL", millis(), AlarmCause::Storage);
    }
    if (!startupHealth.servoPwm)
        alarm("PWM INIT FAIL", millis(), AlarmCause::Storage);
    if (!startDeadlineGuard())
        alarm("GUARD INIT FAIL", millis(), AlarmCause::Storage);
    oledReady = oledBegin();
    if (!oledReady)
        alarm("OLED OFFLINE", millis());
    telemetryBegin();
    Serial.println("Sentinel Vault: keep still and LDR uncovered on boot.");
}
// Runs repeatedly: check faults first, then handle access, buttons, and the screen.
void loop() {
    uint32_t now = millis();
    controlHeartbeat = now;
    if (deadlinePending.exchange(false)) {
        auto saved = securityStore.snapshot();
        failures = saved.attempts;
        escalation = saved.tier;
        alarm("CONTROL DEADLINE", now,
              deadlineCommitFailed.load() ? AlarmCause::Storage : AlarmCause::Deadline,
              saved.duration ? saved.duration : cfg::tamperMs);
        Serial.println("[GUARD] Independent latch-lock command issued during stalled control loop");
    }
    // A failed startup is not evidence of permanent disconnection. Revalidate in
    // bounded scheduled steps while the latch/alarm stay enforced. Never clear
    // NVS, accept authentication, or recalibrate an established runtime baseline.
    if (state == State::Alarm && !storageFault && imuPhase == ImuPhase::Failed &&
        due(now, lastStartupRetry, 2000)) {
        lastStartupRetry = now;
        imuReady = false;
        startupHealth.imu = startupHealth.imuSample = false;
        startupHealth.imuStartupDone = startupHealth.imuConfigVerified = false;
        memset(startupHealth.i2cSeen, 0, sizeof(startupHealth.i2cSeen));
        scanAddress = 1;
        imuConfigIndex = idAttempts = 0;
        imuPhaseEnter(ImuPhase::PowerWait, "LOCKED STARTUP REVALIDATION", now);
        Serial.println("[MPU RETRY] Revalidating failed startup; alarm and locked latch retained");
    }
    updateIMUStartup(now);
    if (due(now, lastADC, cfg::ldrSampleMs)) {
        lastADC = now;
        sampleADC(now);
    }
    if (due(now, lastI2C, 50)) {
        lastI2C = now;
        if (imuReady)
            sampleIMU(now);
        if (!ack(cfg::oled)) {
            oledReady = false;
            alarm("OLED OFFLINE", now);
        } else if (!oledReady)
            oledReady = oledBegin();
    }
    now = millis();
    if (state == State::Boot && due(now, since, cfg::bootTimeout))
        alarm("CALIBRATION FAIL", now);
    if (state == State::Boot && (baselineReady || restoreOpen) && baselineSamples >= 10 &&
        startupHealth.imuSample && oledReady && !faultSamples && due(now, since, 1200)) {
        if (restoreOpen && !deadlineTripped.load()) {
            servo(true);
            recoveredOpen = true;
            restoreOpen = false;
            enter(State::Unlocked, now);
            Serial.println("[RECOVERY] UNLOCKED restored; full 5-second window restarted");
        } else {
            enter(State::Locked, now);
            Serial.printf("Ready. Bright ADC: %.0f\n", bright);
        }
    }
    if ((state == State::Pin && due(now, since, cfg::authTimeout)) ||
        (state == State::Factor && due(now, since, cfg::ldrTimeoutMs)))
        fail(now, false);
    // Require uncovered light first, then a steady cover before opening.
    if (state == State::Factor && !faultSamples) {
        if (isBright()) {
            if (!brightTiming) {
                brightTiming = true;
                brightSince = now;
            }
            if (due(now, brightSince, cfg::brightDwell))
                freshBright = true;
            stable = false;
        } else
            brightTiming = false;
        if (freshBright && isCovered()) {
            if (!stable) {
                stable = true;
                stableSince = now;
            }
            if (due(now, stableSince, cfg::ldrDwellMs)) {
                failures = 0;
                escalation = 0;
                if (!saveState(SavedState::Unlocked))
                    alarm("STORAGE FAIL", now, AlarmCause::Storage);
                else {
                    servo(true);
                    if (deadlineTripped.load())
                        alarm("CONTROL DEADLINE", millis(), AlarmCause::Deadline);
                    else {
                        enter(State::Unlocked, now);
                    }
                }
            }
        } else
            stable = false;
    }
    // Automatically lock again when the open time ends.
    if (state == State::Unlocked && due(now, since, cfg::unlockMs)) {
        relock(now);
    }
    // Timed recovery never clears a still-active fault or a storage failure.
    bool healthy = startupHealth.imuSample && startupHealth.imuBaseline && oledReady &&
                   !faultSamples && baselineReady && due(now, lastHazard, cfg::sensorHealthyMs);
    if (!healthy)
        healthySince = 0;
    else if (!healthySince)
        healthySince = now;
    if (state == State::Alarm && !storageFault && healthySince &&
        due(now, healthySince, cfg::sensorHealthyMs) && due(now, alarmStarted, alarmDuration) &&
        due(now, lastHazard, cfg::tamperMs)) {
        securityStore.clearEmergency();
        deadlineTripped = false;
        failures = 0;
        if (!saveState(SavedState::Locked))
            alarm("STORAGE FAIL", now, AlarmCause::Storage);
        else {
            entered = candidate = 0;
            memset(input, 0, sizeof(input));
            stable = freshBright = brightTiming = false;
            requireRelease = true;
            enter(State::Locked, now);
            Serial.printf("[ALARM] Healthy timed recovery; locked; escalation=%u retained\n",
                          escalation);
        }
    }
    pollButtons(now);
    Snapshot s = snapshot(now);
    auto savedEvent = securityStore.snapshot();
    if (savedEvent.recoveryPending) {
        if (telemetryRecoveryAcknowledged() == savedEvent.sequence) {
            savedEvent.recoveryPending = false;
            if (!securityStore.save(savedEvent))
                alarm("STORAGE FAIL", now, AlarmCause::Storage);
        } else if (!restoreOpen && due(now, lastReport, 2000)) {
            Snapshot event = s;
            event.state =
                savedEvent.recoveredState == SavedState::Unlocked ? State::Unlocked : State::Alarm;
            event.angle = event.state == State::Unlocked ? 90 : 0;
            event.recoveryId = savedEvent.sequence;
            telemetryRecovery(event);
        }
    }
    if (due(now, lastReport, 2000)) {
        lastReport = now;
        telemetryUpdate(s);
        if (startupDiagnosticsDone())
            Serial.printf("State=%u(%s) safe_state=%s tamper_alert=%s ADC=%u attempts=%u angle=%u "
                          "WiFi=%s MQTT=%s reason=%s\n",
                          unsigned(state), stateName(state), safeStateName(state),
                          state == State::Alarm ? "true" : "false", raw, failures, angle,
                          s.wifiConnected ? "ON" : "OFF", telemetryStatus(),
                          state == State::Alarm ? reason : "none");
    }
    // Send a small part of the OLED image each time its update is due.
    if (oledReady && due(now, lastUI, 15)) {
        lastUI = now;
        if (!oledDraw(s, now)) {
            oledReady = false;
            alarm("OLED OFFLINE", millis());
        }
    }
    startupHealth.oled = oledReady;
    startupDiagnosticsUpdate(startupHealth, snapshot(millis()), millis());
    delay(1); // Yield to the scheduler, never wait for a UI or authentication deadline.
}
