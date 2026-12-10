#define SENTINEL_COMPONENT_BENCH
#define SENTINEL_WIFI_SSID ""
#define SENTINEL_WIFI_PASSWORD ""
#include "../../src/bench/I2cBench.cpp"
#include <cassert>
int networkStarts = 0;
bool oledBegin() { return true; }
bool oledDraw(const Snapshot&, uint32_t) { return true; }
void telemetryBegin() { ++networkStarts; }
void telemetryUpdate(const Snapshot&) {}
void telemetryRecovery(const Snapshot&) {}
uint32_t telemetryRecoveryAcknowledged() { return 0; }
bool telemetryOnline() { return false; }
bool telemetryWifiConnected() { return false; }
const char* telemetryStatus() { return "HOST OFFLINE"; }
int main() {
    Preferences::saved = 0x100;
    for (int& pin : pins)
        pin = HIGH;
    setup();
    const uint32_t locked = cfg::lockUs * 65535UL / 20000UL;
    const uint32_t open = cfg::unlockUs * 65535UL / 20000UL;
    clockMs = 999;
    loop();
    assert(pwmDuty[cfg::servoChannel] == locked && networkStarts == 0);
    clockMs = 1000;
    loop();
    assert(pwmDuty[cfg::servoChannel] == open && networkStarts == 0);
    clockMs = 2999;
    loop();
    assert(pwmDuty[cfg::servoChannel] == open && networkStarts == 0);
    clockMs = 3000;
    loop();
    assert(pwmDuty[cfg::servoChannel] == locked && networkStarts == 1);
    assert(servoStep == 2 && Preferences::saved == 0x100);
    // Subsequent sampling cannot restart the servo sweep or clear the saved alarm.
    clockMs = 3100;
    loop();
    assert(pwmDuty[cfg::servoChannel] == locked && networkStarts == 1);
    assert(Preferences::saved == 0x100);
    // Exercise every sensor/display phase through completion with servo-only PWM.
    for (clockMs = 3200; clockMs < 40000; clockMs += 50)
        loop();
    assert(phase == phaseCount && Preferences::saved == 0x100);
    assert(Serial.output.find("[BENCH DONE]") != std::string::npos);
    puts("PASS component bench: exact 2000ms open command, relock before network, NVS preserved");
}
