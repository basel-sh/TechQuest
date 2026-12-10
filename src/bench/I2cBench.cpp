// Explicit bench firmware, never changes NVS. Component mode tests servo travel.
#include "Config.h"
#include <Wire.h>
#ifdef SENTINEL_COMPONENT_BENCH
#include "Services.h"
#include <Preferences.h>
#endif

namespace {
// Timers and counters measure each test phase without long waits.
uint32_t started, lastSample, lastDisplay, good, bad, longest;
uint8_t phase = 0;
uint8_t servoStep = 0;
uint32_t servoSince = 0;
#ifdef SENTINEL_COMPONENT_BENCH
bool displayReady = false, savedAlarm = false;
uint8_t savedAttempts = 0;
uint16_t adcMin = 4095, adcMax = 0;
uint32_t lastInputs = 0, lastStatus = 0;
bool lastKeys[3] = {true, true, true};
uint32_t pressed[3] = {};
// Sample buttons and light, then print their readings during the component test.
void componentInputs(uint32_t now) {
    if (now - lastInputs < 25)
        return;
    lastInputs = now;
    uint16_t adc = analogRead(cfg::ldr);
    adcMin = min(adcMin, adc);
    adcMax = max(adcMax, adc);
    for (uint8_t i = 0; i < 3; ++i) {
        bool high = digitalRead(cfg::buttons[i]) == HIGH;
        if (high != lastKeys[i]) {
            if (!high)
                ++pressed[i];
            Serial.printf("[BUTTON] %c %s\n", 'A' + i, high ? "released" : "pressed");
            lastKeys[i] = high;
        }
    }
    if (now - lastStatus >= 2000) {
        lastStatus = now;
        Serial.printf("[COMPONENT] LDR=%u range=%u..%u presses=%lu/%lu/%lu WiFi=%s MQTT=%s\n", adc,
                      adcMin, adcMax, (unsigned long)pressed[0], (unsigned long)pressed[1],
                      (unsigned long)pressed[2], telemetryWifiConnected() ? "ON" : "OFF",
                      telemetryStatus());
        Snapshot s{};
        s.state = savedAlarm ? State::Alarm : State::Locked;
        s.attempts = savedAttempts;
        s.adc = adc;
        s.angle = 0;
        s.wifiConnected = telemetryWifiConnected();
        s.online = telemetryOnline();
        telemetryUpdate(s);
    }
}
#endif
// Compare sensor reads with and without OLED traffic, then verify recovery.
const char* names[] = {"quiet/restart", "quiet/stop", "OLED/restart", "OLED/stop",
                       "quiet/recovery"};
constexpr uint8_t phaseCount = sizeof(names) / sizeof(names[0]);
// Write a motion-sensor setting and print any communication error.
bool writeReg(uint8_t reg, uint8_t value) {
    Wire.beginTransmission(cfg::mpu);
    Wire.write(reg);
    Wire.write(value);
    uint8_t error = Wire.endTransmission();
    Serial.printf("[BENCH WRITE] reg=0x%02X value=0x%02X error=%u\n", reg, value, error);
    return error == 0;
}
// Read exactly the requested bytes; fail if any bytes are missing.
bool readReg(uint8_t reg, uint8_t* data, size_t count, bool stop) {
    Wire.beginTransmission(cfg::mpu);
    Wire.write(reg);
    if (Wire.endTransmission(stop) != 0)
        return false;
    if (Wire.requestFrom(cfg::mpu, count, true) != count)
        return false;
    for (size_t i = 0; i < count; ++i)
        data[i] = Wire.read();
    return true;
}
// Generate OLED bus traffic to check whether it affects sensor reads.
void displayTraffic() {
#ifdef SENTINEL_COMPONENT_BENCH
    Snapshot s{};
    s.state = State::Boot;
    s.progress = (phase + 1) * 100 / phaseCount;
    if (displayReady && !oledDraw(s, millis())) {
        displayReady = false;
        Serial.println("[OLED FAIL] page write failed");
    }
#else
    const uint8_t commands[] = {0, 0xB0, 0, 0x10};
    Wire.beginTransmission(cfg::oled);
    Wire.write(commands, sizeof(commands));
    Wire.endTransmission();
    uint8_t data[32] = {0x40};
    for (int i = 0; i < 5; ++i) {
        Wire.beginTransmission(cfg::oled);
        Wire.write(data, i == 4 ? 5 : sizeof(data));
        Wire.endTransmission();
    }
#endif
}
} // namespace
// Prepare serial, servo, and I2C. Start with the servo commanded locked.
void setup() {
    Serial.begin(115200);
    ledcSetup(cfg::servoChannel, 50, 16);
    ledcAttachPin(cfg::servo, cfg::servoChannel);
    ledcWrite(cfg::servoChannel, cfg::lockUs * 65535UL / 20000UL);
    Wire.begin(cfg::sda, cfg::scl, 100000);
    Wire.setTimeOut(20);
    started = millis();
#ifdef SENTINEL_COMPONENT_BENCH
    servoSince = started;
    analogReadResolution(12);
    analogSetPinAttenuation(cfg::ldr, ADC_11db);
    for (uint8_t i = 0; i < 3; ++i)
        pinMode(cfg::buttons[i], INPUT_PULLUP);
    Preferences prefs;
    if (prefs.begin("sentinel", true)) {
        uint32_t saved = prefs.getUInt("security", 0);
        savedAlarm = saved & 0x100;
        savedAttempts = saved & 0xFF;
        prefs.end();
    }
    Serial.println("[BENCH] COMPONENT TEST ONLY; NVS untouched; servo test starts in 1 second");
    Serial.println(
        "[MANUAL] Watch servo open for 2 seconds then return; press A/B/C and cover/uncover LDR");
#else
    Serial.println("[BENCH] LOCK ONLY; NVS untouched; waiting for sensor power settling");
#endif
}
// Advance the selected hardware test a little on each call.
void loop() {
    uint32_t now = millis();
#ifdef SENTINEL_COMPONENT_BENCH
    // No I2C/network work can extend the two-second servo command interval.
    if (servoStep < 2) {
        if (servoStep == 0 && now - servoSince >= 1000) {
            ledcWrite(cfg::servoChannel, cfg::unlockUs * 65535UL / 20000UL);
            servoSince = now;
            servoStep = 1;
            Serial.println(
                "[SERVO] OPEN command 1500us; holding 2000ms (movement needs observation)");
        } else if (servoStep == 1 && now - servoSince >= 2000) {
            ledcWrite(cfg::servoChannel, cfg::lockUs * 65535UL / 20000UL);
            servoStep = 2;
            started = now;
            Serial.println("[SERVO] LOCK command 1000us; automatic movement test complete");
            displayReady = oledBegin();
            Serial.printf("[OLED] initialization=%s; image needs observation\n",
                          displayReady ? "OK" : "FAIL");
            telemetryBegin();
        }
        delay(1);
        return;
    }
    componentInputs(now);
#endif
    // Reset and wake the motion sensor with scheduled settling time between steps.
    static uint8_t step = 0;
    if (step < 5) {
        if (now - started < (step == 0 ? 500U : 200U))
            return;
        started = now;
        if (step == 0)
            writeReg(0x6B, 0x80);
        else if (step == 1)
            writeReg(0x68, 7);
        else if (step == 2)
            writeReg(0x6B, 1);
        else if (step == 3) {
            writeReg(0x1B, 8);
            writeReg(0x1C, 8);
        } else {
            uint8_t id = 0;
            bool ok = readReg(0x75, &id, 1, false);
            Serial.printf("[BENCH ID] success=%u id=0x%02X\n", ok, id);
            Serial.printf("[BENCH PHASE] %s\n", names[phase]);
        }
        ++step;
        return;
    }
    if (phase >= phaseCount) {
        delay(1);
        return;
    }
    bool oled = phase == 2 || phase == 3;
    if (oled && now - lastDisplay >= 15) {
        lastDisplay = now;
        displayTraffic();
    }
    // Read the sensor every 50 ms and count successes, failures, and longest duration.
    if (now - lastSample >= 50) {
        lastSample = now;
        uint8_t data[14];
        uint32_t before = millis();
        bool ok = readReg(0x3B, data, sizeof(data), phase < 4 && (phase & 1));
        uint32_t duration = millis() - before;
        longest = max(longest, duration);
        if (ok)
            ++good;
        else
            ++bad;
    }
    // Print results after six seconds, then move to the next comparison phase.
    if (millis() - started >= 6000) {
        Serial.printf("[BENCH RESULT] %s good=%lu bad=%lu max=%lums\n", names[phase],
                      (unsigned long)good, (unsigned long)bad, (unsigned long)longest);
        good = bad = longest = 0;
        started = millis();
        if (++phase < phaseCount) {
            Serial.printf("[BENCH PHASE] %s\n", names[phase]);
        } else {
            Serial.println("[BENCH DONE] latch commanded locked; inputs/network remain monitored; "
                           "restore production firmware");
        }
    }
    delay(1);
}
