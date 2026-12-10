// One startup report from observed hardware checks. Manual limitations are explicit;
// this reporter never drives actuators, changes security state, or clears NVS.
#include "Diagnostics.h"
#include "Config.h"
#include "Services.h"

namespace {
uint32_t started = 0;
// Print the report in small steps, one section per loop call.
uint8_t row = 0;
bool reporting = false, done = false;
// Keep one copy so all report lines describe the same moment.
StartupHealth captured;
Snapshot capturedState;
const char* capturedNetwork = "NOT STARTED";
// Turn a yes/no check into a short readable result.
const char* result(bool ok) { return ok ? "OK" : "FAIL"; }
// Check whether both the Wi-Fi name and team number are provided.
bool configured() { return cfg::ssid[0] && cfg::team[0]; }
} // namespace

// Start a new startup report timer.
void startupDiagnosticsBegin(uint32_t now) {
    started = now;
    row = 0;
    reporting = done = false;
    Serial.println("Startup checks running; keep still, uncover LDR and release buttons.");
}

// Wait for initial checks, copy their results, then print the report gradually.
void startupDiagnosticsUpdate(const StartupHealth& health, const Snapshot& s, uint32_t now) {
    if (done)
        return;
    // Observe the existing samplers. Never delay control or perform a servo unlock test.
    if (!reporting) {
        uint32_t elapsed = now - started;
        if (elapsed < 1500 || (!health.imuStartupDone && elapsed < cfg::bootTimeout) ||
            (configured() && !s.online && elapsed < 12000))
            return;
        captured = health;
        capturedState = s;
        capturedNetwork = telemetryStatus();
        reporting = true;
    }
    const auto& h = captured;
    const auto& v = capturedState;
    // One bounded line per control-loop turn keeps ADC and fault supervision running.
    switch (row++) {
    case 0:
        Serial.println("\n========== SENTINEL VAULT STARTUP REPORT ==========");
        break;
    case 1:
        Serial.printf("[INFO] Target esp32dev / Arduino; I2C SDA=%u SCL=%u 100kHz: %s\n", cfg::sda,
                      cfg::scl, result(h.i2c));
        break;
    case 2:
        Serial.printf("[%s] MPU GPIO%u/%u address=0x%02X WHO_AM_I=0x%02X data=%s\n",
                      result(h.imu && h.imuSample), cfg::sda, cfg::scl, h.imuAddress, h.imuId,
                      h.imuSample ? "plausible" : "missing/invalid");
        break;
    case 3:
        Serial.printf("[INFO] MPU acceleration=%.2fg rotation=%.1fdeg/s baseline=%s\n",
                      h.accelerationG, h.rotationDps, h.imuBaseline ? "READY" : "PENDING/BLOCKED");
        Serial.printf("[MPU DETAIL] probe68=%u probe69=%u last-error=%u config=%s %s\n",
                      h.imuProbe68, h.imuProbe69, h.i2cLastError,
                      h.imuConfigVerified ? "VERIFIED" : "UNVERIFIED", h.imuStatus);
        Serial.printf(
            "[MPU READ] last=%lums incomplete=%lu; valid motion data required before READY\n",
            (unsigned long)h.imuReadMs, (unsigned long)h.imuReadFailures);
        break;
    case 4:
        Serial.printf(
            "[%s] OLED GPIO%u/%u address=0x%02X init/page-writes; image requires visual check\n",
            result(h.oled), cfg::sda, cfg::scl, cfg::oled);
        break;
    case 5:
        Serial.printf("[%s] LDR GPIO%u ADC=%u min=%u max=%u samples=%lu rail-faults=%lu\n",
                      result(h.adcSamples && !h.adcFaults), cfg::ldr, v.adc, h.adcMin, h.adcMax,
                      (unsigned long)h.adcSamples, (unsigned long)h.adcFaults);
        break;
    case 6:
        Serial.printf("[LDR CONFIG] exposed=%u covered=%u cover>=%u release<=%u alpha=%.2f\n",
                      cfg::ldrExposedReference, cfg::ldrCoveredReference, cfg::ldrCoverThreshold,
                      cfg::ldrReleaseThreshold, cfg::ldrFilterAlpha);
        Serial.printf(
            "[%s] LDR bright calibration; polarity/cover response and wire cuts need bench test\n",
            v.baselineReady ? "OK" : "PENDING/BLOCKED");
        break;
    case 7:
        Serial.printf("[MANUAL] Buttons A=%u B=%u C=%u INPUT_PULLUP; boot LOW mask=0x%02X\n",
                      cfg::buttons[0], cfg::buttons[1], cfg::buttons[2], h.buttonsLow);
        break;
    case 8:
        Serial.println("[MANUAL] LOW may mean held/shorted; HIGH cannot prove a button is "
                       "connected. Test A/B/C.");
        break;
    case 9:
        Serial.printf(
            "[%s] Servo GPIO%u PWM 50Hz lock=%uus; current command=%u deg, movement UNVERIFIED\n",
            result(h.servoPwm), cfg::servo, cfg::lockUs, v.angle);
        break;
    case 10:
        Serial.println("[INFO] Silent build: OLED/serial/MQTT alerts; GPIO19 unused.");
        break;
    case 11:
        Serial.printf("[%s] NVS open/read; saved attempts=%u saved alarm=%s; write test NOT RUN\n",
                      result(h.storage && h.savedDataValid), h.savedAttempts,
                      h.savedAlarm ? "YES" : "NO");
        break;
    case 12:
        Serial.printf("[STATE] %u %s; safe_state=%s tamper_alert=%s attempts=%u reason=%s\n",
                      unsigned(v.state), stateName(v.state), safeStateName(v.state),
                      v.state == State::Alarm ? "true" : "false", v.attempts,
                      v.state == State::Alarm ? v.reason : "none");
        break;
    case 13:
        Serial.printf("[%s] WiFi=%s MQTT=%s\n",
                      v.online       ? "TX ONLY"
                      : configured() ? "PENDING/FAIL"
                                     : "DISABLED",
                      v.wifiConnected ? "CONNECTED" : "OFFLINE", capturedNetwork);
        break;
    case 14:
        if (cfg::team[0])
            Serial.printf("[INFO] Broker=%s:1883 topic=techquest2026/smartsafe/team-%s/status\n",
                          cfg::broker, cfg::team);
        else
            Serial.println(
                "[CONFIG] Set actual WiFi SSID/password and assigned team in include/Config.h.");
        break;
    case 15:
        Serial.println(
            "[MANUAL] Confirm the portal receives this exact team topic and matching live fields.");
        break;
    case 16:
        Serial.println("[MANUAL] USB 5V/3V3 rails, power budget and physical latch security are "
                       "not measurable here.");
        break;
    case 17: {
        bool failure = !h.i2c || !h.imu || !h.imuSample || !h.oled || !h.adcSamples ||
                       h.adcFaults || !h.storage || !h.savedDataValid || !h.servoPwm;
        bool blocked = v.state == State::Alarm || v.state == State::Lockout || !v.baselineReady ||
                       !h.imuBaseline;
        Serial.printf("[SUMMARY] %s; manual checks remain. Security state was not cleared.\n",
                      failure   ? "AUTOMATIC CHECK FAILED"
                      : blocked ? "SECURITY/CALIBRATION BLOCKED"
                                : "AUTOMATIC LOCAL CHECKS OK");
        break;
    }
    default:
        Serial.println("========== END STARTUP REPORT ==========\n");
        done = true;
    }
}

// Tell the main program whether the one-time report has finished.
bool startupDiagnosticsDone() { return done; }
