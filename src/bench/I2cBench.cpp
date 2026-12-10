// Temporary bus comparison firmware. Never opens the latch or changes NVS.
#include "Config.h"
#include <Wire.h>

namespace {
uint32_t started, lastSample, lastDisplay, good, bad, longest;
uint8_t phase = 8;
const char* names[] = {"quiet/restart", "quiet/stop", "OLED/restart", "OLED/stop",
                       "buzzer/restart", "buzzer/stop", "both/restart", "both/stop",
                       "quiet/recovery", "PWM-detached/restart", "PWM-attached/restart",
                       "quiet/after-buzzer"};
bool writeReg(uint8_t reg, uint8_t value) {
    Wire.beginTransmission(cfg::mpu);
    Wire.write(reg);
    Wire.write(value);
    uint8_t error = Wire.endTransmission();
    Serial.printf("[BENCH WRITE] reg=0x%02X value=0x%02X error=%u\n", reg, value, error);
    return error == 0;
}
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
void displayTraffic() {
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
}
}
void setup() {
    Serial.begin(115200);
    ledcSetup(cfg::servoChannel, 50, 16);
    ledcAttachPin(cfg::servo, cfg::servoChannel);
    ledcWrite(cfg::servoChannel, cfg::lockUs * 65535UL / 20000UL);
    ledcSetup(cfg::buzzerChannel, 2000, 10);
    ledcAttachPin(cfg::buzzer, cfg::buzzerChannel);
    Wire.begin(cfg::sda, cfg::scl, 100000);
    Wire.setTimeOut(20);
    started = millis();
    Serial.println("[BENCH] LOCK ONLY; NVS untouched; waiting for sensor power settling");
}
void loop() {
    uint32_t now = millis();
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
    if (phase >= 12) {
        delay(1);
        return;
    }
    bool oled = phase == 2 || phase == 3 || phase == 6 || phase == 7;
    bool buzzer = (phase >= 4 && phase < 8) || phase == 9 || phase == 10;
    ledcWriteTone(cfg::buzzerChannel, buzzer && (now - started) % 1000 < 150 ? 1600 : 0);
    if (oled && now - lastDisplay >= 15) {
        lastDisplay = now;
        displayTraffic();
    }
    if (now - lastSample >= 50) {
        lastSample = now;
        uint8_t data[14];
        uint32_t before = millis();
        bool ok = readReg(0x3B, data, sizeof(data), phase < 8 && (phase & 1));
        uint32_t duration = millis() - before;
        longest = max(longest, duration);
        if (ok)
            ++good;
        else
            ++bad;
    }
    if (millis() - started >= 6000) {
        Serial.printf("[BENCH RESULT] %s good=%lu bad=%lu max=%lums\n", names[phase],
                      (unsigned long)good, (unsigned long)bad, (unsigned long)longest);
        good = bad = longest = 0;
        started = millis();
        if (++phase < 12) {
            if (phase == 9)
                ledcDetachPin(cfg::buzzer);
            if (phase == 10)
                ledcAttachPin(cfg::buzzer, cfg::buzzerChannel);
            Serial.printf("[BENCH PHASE] %s\n", names[phase]);
        } else {
            ledcWriteTone(cfg::buzzerChannel, 0);
            Serial.println("[BENCH DONE] latch remains locked; restore production firmware");
        }
    }
    delay(1);
}
