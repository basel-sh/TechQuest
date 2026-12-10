#include "Config.h"
#include "Diagnostics.h"
#include "Services.h"
#include <Preferences.h>
#include <Wire.h>
#include <math.h>

namespace {
State state = State::Boot;
StartupHealth startupHealth;
Preferences nvs;
bool storageOK = false, imuReady = false, oledReady = false, baselineReady = false;
uint8_t failures = 0, entered = 0, faultSamples = 0, motionSamples = 0, angle = 0;
uint8_t candidate = 0;
char input[sizeof(cfg::pin)] = {};
char reason[20] = "STARTING";
uint32_t since = 0, lastADC = 0, lastI2C = 0, lastUI = 0, lastReport = 0;
uint32_t stableSince = 0, beepUntil = 0;
uint32_t brightSince = 0;
bool brightTiming = false;
bool stable = false, freshBright = false;
uint16_t raw = 0;
float filtered = 0, bright = 0, baseX = 0, baseY = 0, baseZ = 0;
uint16_t baselineSamples = 0;
uint16_t lightSamples = 0;
struct Button {
    bool rawHigh = true, high = true;
    uint32_t changed = 0;
};
Button buttons[3];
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
    Ready,
    Failed
};
ImuPhase imuPhase = ImuPhase::PowerWait;
uint32_t imuSince = 0, scanSince = 0;
uint8_t scanAddress = 1, imuAddress = cfg::mpu, imuConfigIndex = 0, idAttempts = 0;
bool due(uint32_t now, uint32_t then, uint32_t ms) { return now - then >= ms; }
void servo(bool open) {
    angle = open ? 90 : 0;
    uint32_t us = open ? cfg::unlockUs : cfg::lockUs;
    ledcWrite(cfg::servoChannel, (us * 65535UL) / 20000UL);
}
void toneFor(uint16_t hz, uint32_t ms) {
    ledcWriteTone(cfg::buzzerChannel, hz);
    beepUntil = millis() + ms;
}
bool persist(bool alarm) {
    if (!storageOK)
        return false;
    uint32_t value = failures | (alarm ? 0x100U : 0U);
    return nvs.putUInt("security", value) == sizeof(value);
}
void enter(State next, uint32_t now) {
    state = next;
    since = now;
    lastReport = now - 2000;
}
void alarm(const char* why, uint32_t now) {
    servo(false);
    if (state == State::Alarm)
        return;
    snprintf(reason, sizeof(reason), "%s", why);
    entered = 0;
    enter(State::Alarm, now);
    toneFor(1600, 200);
    persist(true);
    Serial.printf("ALARM: %s\n", reason);
}
void fail(uint32_t now) {
    servo(false);
    entered = 0;
    if (failures < cfg::maxAttempts)
        ++failures;
    if (!persist(false)) {
        alarm("STORAGE FAIL", now);
        return;
    }
    enter(failures >= cfg::maxAttempts ? State::Lockout : State::Denied, now);
    toneFor(350, 180);
}
bool ack(uint8_t addr) {
    Wire.beginTransmission(addr);
    return Wire.endTransmission() == 0;
}
bool imuAcked(uint8_t address) {
    return startupHealth.i2cSeen[address / 8] & (1U << (address % 8));
}
bool regWrite(uint8_t reg, uint8_t value) {
    Wire.beginTransmission(imuAddress);
    Wire.write(reg);
    Wire.write(value);
    startupHealth.i2cLastError = Wire.endTransmission();
    return startupHealth.i2cLastError == 0;
}
bool readRegs(uint8_t reg, uint8_t* buf, uint8_t len) {
    Wire.beginTransmission(imuAddress);
    Wire.write(reg);
    startupHealth.i2cLastError = Wire.endTransmission(false);
    if (startupHealth.i2cLastError != 0)
        return false;
    if (Wire.requestFrom(imuAddress, size_t(len), true) != len) {
        startupHealth.i2cLastError = 0xFF; // Incomplete read, despite address ACK.
        return false;
    }
    for (uint8_t i = 0; i < len; ++i)
        buf[i] = Wire.read();
    return true;
}
int16_t word(const uint8_t* p) { return static_cast<int16_t>((uint16_t(p[0]) << 8) | p[1]); }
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
void imuPhaseEnter(ImuPhase next, const char* detail, uint32_t now) {
    imuPhase = next;
    imuSince = now;
    startupHealth.imuStatus = detail;
}
void updateIMUStartup(uint32_t now) {
    // Only startup can reset/retry. Runtime disconnects remain immediate latched faults.
    switch (imuPhase) {
    case ImuPhase::PowerWait:
        if (due(now, imuSince, 100))
            imuPhaseEnter(ImuPhase::Scan, "SCANNING I2C", now);
        break;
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
    case ImuPhase::Identify: {
        if (!due(now, imuSince, 20))
            break;
        imuSince = now;
        uint8_t id = 0;
        bool read = readRegs(0x75, &id, 1);
        startupHealth.imuId = id;
        Serial.printf("[MPU ID] bus-address=0x%02X register=0x75 WHO_AM_I=0x%02X read=%s try=%u\n",
                      imuAddress, id, read ? "OK" : "FAILED", ++idAttempts);
        if (read && id == 0x68) {
            imuPhaseEnter(ImuPhase::Configure, "CONFIGURE MPU6050", now);
            break;
        }
        if (idAttempts < 3)
            break;
        imuFailed(read && id == 0x70 ? "WHO_AM_I 0x70 suggests MPU6500, not MPU6050; verify module"
                  : read             ? "Unsupported WHO_AM_I; no sensor data accepted"
                                     : "WHO_AM_I read failed after wake/retries",
                  read ? "MPU ID MISMATCH" : "MPU ID READ FAIL", now);
        break;
    }
    case ImuPhase::Configure: {
        const uint8_t registers[] = {0x6C, 0x1B, 0x1C, 0x1A, 0x19};
        const uint8_t values[] = {0, 0, 0, 3, 4}; // All axes, +/-2g, +/-250dps, LPF, 200Hz.
        if (!regWrite(registers[imuConfigIndex], values[imuConfigIndex])) {
            imuFailed("MPU configuration write failed", "MPU CONFIG FAIL", now);
            break;
        }
        if (++imuConfigIndex == sizeof(registers))
            imuPhaseEnter(ImuPhase::Settle, "DATA SETTLING 100ms", now);
        break;
    }
    case ImuPhase::Settle:
        if (due(now, imuSince, 100)) {
            startupHealth.imu = imuReady = true;
            startupHealth.imuStartupDone = true;
            imuPhaseEnter(ImuPhase::Ready, "MPU6050 READY", now);
            Serial.printf("[MPU READY] bus-address=0x%02X WHO_AM_I=0x%02X\n", imuAddress,
                          startupHealth.imuId);
        }
        break;
    case ImuPhase::Ready:
    case ImuPhase::Failed:
        break;
    }
}
void sampleIMU(uint32_t now) {
    startupHealth.imuSample = false;
    uint8_t b[14];
    if (!imuReady || !readRegs(0x3B, b, 14)) {
        startupHealth.imuStatus = "Runtime MPU data read failed";
        alarm("MPU OFFLINE", now);
        return;
    }
    float x = word(b) / 16384.0f, y = word(b + 2) / 16384.0f, z = word(b + 4) / 16384.0f;
    float gx = word(b + 8) / 131.0f, gy = word(b + 10) / 131.0f, gz = word(b + 12) / 131.0f;
    float norm = sqrtf(x * x + y * y + z * z), g = sqrtf(gx * gx + gy * gy + gz * gz);
    if (norm < 0.05f || norm > 3.5f) {
        startupHealth.imuStatus = "Runtime MPU data is implausible";
        alarm("MPU DATA FAIL", now);
        return;
    }
    startupHealth.imuSample = true;
    startupHealth.accelerationG = norm;
    startupHealth.rotationDps = g;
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
    motionSamples = (d > cfg::accelDeltaG || g > cfg::gyroLimitDps) ? motionSamples + 1 : 0;
    if (motionSamples >= 2)
        alarm("MOTION TAMPER", now);
}
float lightChange() { return cfg::coverLowersAdc ? bright - filtered : filtered - bright; }
bool isBright() { return lightChange() < cfg::lightHysteresis; }
void sampleADC(uint32_t now) {
    raw = analogRead(cfg::ldr);
    if (!startupDiagnosticsDone()) {
        ++startupHealth.adcSamples;
        startupHealth.adcMin = min(startupHealth.adcMin, raw);
        startupHealth.adcMax = max(startupHealth.adcMax, raw);
    }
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
    filtered = filtered == 0 ? raw : filtered * 0.75f + raw * 0.25f;
    if (state == State::Boot && !baselineReady && due(now, since, 700)) {
        bright += raw;
        if (++lightSamples == 20) {
            bright /= lightSamples;
            baselineReady = true;
        }
    }
}
void buttonEvent(char symbol, uint32_t now) {
    if (state == State::Unlocked) {
        servo(false);
        enter(State::Locked, now);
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
    toneFor(1100, 45);
    if (symbol == 'A') {
        candidate = (candidate + 1) % 10;
        return;
    }
    if (symbol == 'C') {
        if (entered) {
            --entered;
            candidate = input[entered] - '0';
            input[entered] = 0;
        } else {
            candidate = 0;
            enter(State::Locked, now);
        }
        return;
    }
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
    if (pressed == 1 && held == 1)
        buttonEvent(symbol, now);
}
Snapshot snapshot(uint32_t now) {
    Snapshot s{};
    s.state = state;
    s.attempts = failures;
    s.pinCount = entered;
    s.candidate = candidate;
    s.angle = angle;
    s.adc = raw;
    s.online = telemetryOnline();
    s.wifiConnected = telemetryWifiConnected();
    s.baselineReady = baselineReady;
    s.progress = state == State::Boot
                     ? min(100UL, (now - since) * 100UL / 1200UL)
                     : (stable ? min(100UL, (now - stableSince) * 100UL / cfg::dwell) : 0);
    uint32_t limit = state == State::Unlocked ? cfg::unlockMs : cfg::authTimeout;
    s.seconds = now - since >= limit ? 0 : (limit - (now - since) + 999) / 1000;
    snprintf(s.reason, sizeof(s.reason), "%s", reason);
    return s;
}
} // namespace
void setup() {
    Serial.begin(115200);
    startupDiagnosticsBegin(millis());
    startupHealth.servoPwm = ledcSetup(cfg::servoChannel, 50, 16) != 0;
    ledcAttachPin(cfg::servo, cfg::servoChannel);
    servo(false);
    startupHealth.buzzerPwm = ledcSetup(cfg::buzzerChannel, 2000, 10) != 0;
    ledcAttachPin(cfg::buzzer, cfg::buzzerChannel);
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
    storageOK = nvs.begin("sentinel", false);
    uint32_t saved = storageOK && nvs.isKey("security") ? nvs.getUInt("security", UINT32_MAX) : 0;
    failures = min(uint32_t(cfg::maxAttempts), saved & 0xFFU);
    startupHealth.storage = storageOK;
    startupHealth.savedDataValid = !(saved & ~0x1FFU) && (saved & 0xFFU) <= cfg::maxAttempts;
    startupHealth.savedAttempts = saved & 0xFFU;
    startupHealth.savedAlarm = saved & 0x100U;
    if (!storageOK)
        alarm("STORAGE FAIL", millis());
    else if ((saved & ~0x1FFU) || (saved & 0xFFU) > cfg::maxAttempts)
        alarm("STORAGE DATA FAIL", millis());
    else if (saved & 0x100U)
        alarm("LATCHED ALARM", millis());
    else if (failures >= cfg::maxAttempts)
        enter(State::Lockout, millis());
    oledReady = oledBegin();
    if (!oledReady)
        alarm("OLED OFFLINE", millis());
    telemetryBegin();
    Serial.println("Sentinel Vault: keep still and LDR uncovered on boot.");
}
void loop() {
    uint32_t now = millis();
    updateIMUStartup(now);
    if (due(now, lastADC, 20)) {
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
    if (state == State::Boot && baselineReady && baselineSamples >= 10 && !faultSamples &&
        due(now, since, 1200)) {
        enter(State::Locked, now);
        Serial.printf("Ready. Bright ADC: %.0f\n", bright);
    }
    if ((state == State::Pin || state == State::Factor) && due(now, since, cfg::authTimeout))
        fail(now);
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
        if (freshBright && lightChange() >= cfg::lightDelta) {
            if (!stable) {
                stable = true;
                stableSince = now;
            }
            if (due(now, stableSince, cfg::dwell)) {
                failures = 0;
                if (!persist(false))
                    alarm("STORAGE FAIL", now);
                else {
                    servo(true);
                    enter(State::Unlocked, now);
                    toneFor(2200, 150);
                }
            }
        } else if (lightChange() < cfg::lightDelta - cfg::lightHysteresis)
            stable = false;
    }
    if (state == State::Unlocked && due(now, since, cfg::unlockMs)) {
        servo(false);
        enter(State::Locked, now);
    }
    pollButtons(now);
    if (beepUntil && int32_t(now - beepUntil) >= 0) {
        ledcWriteTone(cfg::buzzerChannel, 0);
        beepUntil = 0;
    }
    if (state == State::Alarm || state == State::Lockout) {
        uint32_t phase = (now - since) % 1000;
        if (!beepUntil && phase < 150)
            toneFor(state == State::Alarm ? 1600 : 450, 150 - phase);
    }
    Snapshot s = snapshot(now);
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
