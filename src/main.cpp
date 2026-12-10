#include "Config.h"
#include "Services.h"
#include <Preferences.h>
#include <Wire.h>
#include <math.h>

namespace {
State state = State::Boot;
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
bool regWrite(uint8_t reg, uint8_t value) {
    Wire.beginTransmission(cfg::mpu);
    Wire.write(reg);
    Wire.write(value);
    return Wire.endTransmission() == 0;
}
bool readRegs(uint8_t reg, uint8_t* buf, uint8_t len) {
    Wire.beginTransmission(cfg::mpu);
    Wire.write(reg);
    if (Wire.endTransmission(false) != 0)
        return false;
    if (Wire.requestFrom(cfg::mpu, size_t(len), true) != len)
        return false;
    for (uint8_t i = 0; i < len; ++i)
        buf[i] = Wire.read();
    return true;
}
int16_t word(const uint8_t* p) { return static_cast<int16_t>((uint16_t(p[0]) << 8) | p[1]); }
bool initIMU() {
    uint8_t id = 0;
    return readRegs(0x75, &id, 1) && id == 0x68 && regWrite(0x6B, 1) && regWrite(0x1B, 0) &&
           regWrite(0x1C, 0) && regWrite(0x1A, 3);
}
void sampleIMU(uint32_t now) {
    uint8_t b[14];
    if (!imuReady || !readRegs(0x3B, b, 14)) {
        alarm("MPU OFFLINE", now);
        return;
    }
    float x = word(b) / 16384.0f, y = word(b + 2) / 16384.0f, z = word(b + 4) / 16384.0f;
    float gx = word(b + 8) / 131.0f, gy = word(b + 10) / 131.0f, gz = word(b + 12) / 131.0f;
    float norm = sqrtf(x * x + y * y + z * z), g = sqrtf(gx * gx + gy * gy + gz * gz);
    if (norm < 0.05f || norm > 3.5f) {
        alarm("MPU DATA FAIL", now);
        return;
    }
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
    bool bad = raw < cfg::faultLow || raw > cfg::faultHigh;
    if (bad) {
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
    ledcSetup(cfg::servoChannel, 50, 16);
    ledcAttachPin(cfg::servo, cfg::servoChannel);
    servo(false);
    ledcSetup(cfg::buzzerChannel, 2000, 10);
    ledcAttachPin(cfg::buzzer, cfg::buzzerChannel);
    for (uint8_t i = 0; i < 3; ++i) {
        pinMode(cfg::buttons[i], INPUT_PULLUP);
        buttons[i].rawHigh = buttons[i].high = digitalRead(cfg::buttons[i]) == HIGH;
    }
    analogReadResolution(12);
    analogSetPinAttenuation(cfg::ldr, ADC_11db);
    Wire.begin(cfg::sda, cfg::scl, 100000);
    Wire.setTimeOut(20);
    since = millis();
    storageOK = nvs.begin("sentinel", false);
    uint32_t saved = storageOK && nvs.isKey("security") ? nvs.getUInt("security", UINT32_MAX) : 0;
    failures = min(uint32_t(cfg::maxAttempts), saved & 0xFFU);
    if (!storageOK)
        alarm("STORAGE FAIL", millis());
    else if ((saved & ~0x1FFU) || (saved & 0xFFU) > cfg::maxAttempts)
        alarm("STORAGE DATA FAIL", millis());
    else if (saved & 0x100U)
        alarm("LATCHED ALARM", millis());
    else if (failures >= cfg::maxAttempts)
        enter(State::Lockout, millis());
    imuReady = initIMU();
    oledReady = oledBegin();
    if (!imuReady)
        alarm("MPU OFFLINE", millis());
    if (!oledReady)
        alarm("OLED OFFLINE", millis());
    telemetryBegin();
    Serial.println("Sentinel Vault: keep still and LDR uncovered on boot.");
}
void loop() {
    uint32_t now = millis();
    if (due(now, lastADC, 20)) {
        lastADC = now;
        sampleADC(now);
    }
    if (due(now, lastI2C, 50)) {
        lastI2C = now;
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
        Serial.printf("State=%u ADC=%u attempts=%u angle=%u WiFi=%s MQTT=%s\n", unsigned(state),
                      raw, failures, angle, s.wifiConnected ? "ON" : "OFF",
                      s.online ? "TX" : "OFF");
    }
    if (oledReady && due(now, lastUI, 15)) {
        lastUI = now;
        if (!oledDraw(s, now)) {
            oledReady = false;
            alarm("OLED OFFLINE", millis());
        }
    }
    delay(1); // Yield to the scheduler, never wait for a UI or authentication deadline.
}
