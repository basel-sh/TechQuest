// Host fixtures model offline networking and must not import private bench credentials.
#define SENTINEL_WIFI_SSID ""
#define SENTINEL_WIFI_PASSWORD ""
#include "../../src/Diagnostics.cpp"
#include "../../src/Hmi.cpp"
#include "../../src/main.cpp"
#include <cassert>
#include <fstream>
#include <string>
void telemetryBegin() {}
void telemetryUpdate(const Snapshot&) {}
Snapshot lastRecovery{};
uint32_t recoveryAck = 0;
void telemetryRecovery(const Snapshot& s) { lastRecovery = s; }
uint32_t telemetryRecoveryAcknowledged() { return recoveryAck; }
bool telemetryOnline() { return false; }
bool telemetryWifiConnected() { return false; }
const char* telemetryStatus() { return "DISABLED: MISSING WIFI/TEAM CONFIG"; }
// Run the real main loop for a chosen amount of simulated time.
void run(unsigned ms) {
    uint32_t start = clockMs;
    while (clockMs - start < ms)
        loop();
}
// Send one button action directly to the real button handler.
void key(char c) { buttonEvent(c, clockMs); }
// Enter a four-digit PIN using the same actions as the physical buttons.
void pinEntry(const char* digits) {
    key('B');
    for (int i = 0; i < 4; ++i) {
        for (char j = '0'; j < digits[i]; ++j)
            key('A');
        key('B');
    }
}
// Start with released buttons and check that normal startup stays locked.
void boot() {
    for (int& p : pins)
        p = HIGH;
    setup();
    run(1500);
    assert(state == State::Locked);
    assert(angle == 0);
}
// Run the test case named on the command line and stop if an assertion fails.
int main(int argc, char** argv) {
    assert(argc == 2);
    std::string test = argv[1];
    // Separate processes model RAM loss; only the exact NVS bytes survive.
    if (test.compare(0, 12, "final-power-") == 0) {
        const bool restoring = test.find("restore") != std::string::npos;
        const bool open = test.find("open") != std::string::npos;
        const bool attemptsOnly = test.find("attempts") != std::string::npos;
        const char* path = ".pio/host-tests/power-cycle.bin";
        if (!restoring) {
            boot();
            if (open) {
                pinEntry(cfg::pin);
                run(200);
                adcValue = 3228;
                run(600);
                assert(state == State::Unlocked && angle == 90);
            } else {
                for (int i = 0; i < (attemptsOnly ? 2 : 3); ++i) {
                    pinEntry("0000");
                    if (state == State::Denied)
                        key('C');
                }
                assert(failures == (attemptsOnly ? 2 : 3));
                assert(state == (attemptsOnly ? State::Locked : State::Alarm));
                if (!attemptsOnly)
                    run(7000); // Cut power mid-alarm, rather than at entry.
            }
            std::ofstream file(path, std::ios::binary);
            file.write(reinterpret_cast<const char*>(Preferences::blob.data()),
                       Preferences::blob.size());
            assert(file.good());
        } else {
            std::ifstream file(path, std::ios::binary);
            assert(file.good());
            Preferences::blob.assign(std::istreambuf_iterator<char>(file),
                                     std::istreambuf_iterator<char>());
            for (int& p : pins)
                p = HIGH;
            if (open)
                adcValue = 3228; // LDR can still be covered after the power cut.
            setup();
            if (!open && !attemptsOnly) {
                assert(state == State::Alarm && angle == 0 && failures == 3);
                assert(snapshot(clockMs).seconds == 30); // Full timer restarts.
                assert(pwmDuty[cfg::servoChannel] == cfg::lockUs * 65535UL / 20000UL);
                for (char c : {'A', 'B', 'C'})
                    key(c);
                run(29999);
                assert(state == State::Alarm && angle == 0 && entered == 0);
                assert(lastRecovery.state == State::Alarm && lastRecovery.recoveryId);
                run(5);
                assert(state == State::Locked && failures == 0);
            } else {
                run(1800);
                if (open) {
                    assert(state == State::Unlocked && angle == 90 && recoveredOpen);
                    assert(snapshot(clockMs).recovered);
                    assert(pwmDuty[cfg::servoChannel] == cfg::unlockUs * 65535UL / 20000UL);
                    assert(lastRecovery.state == State::Unlocked && lastRecovery.recoveryId);
                    run(5100);
                    assert(state == State::Locked && angle == 0);
                } else {
                    assert(state == State::Locked && failures == 2);
                    pinEntry("0000");
                    assert(state == State::Alarm && failures == 3 && alarmDuration == 30000);
                }
            }
        }
        printf("PASS %s\n", argv[1]);
        return 0;
    }
    if (test.compare(0, 6, "final-") == 0) {
        if (test == "final-startup-retry") {
            Preferences::saved = 0x100;
            Wire.failReset = true;
            for (int& p : pins)
                p = HIGH;
            setup();
            run(1800);
            assert(state == State::Alarm && !imuReady && imuPhase == ImuPhase::Failed);
            assert(securityStore.snapshot().state == SavedState::Alarm && angle == 0);
            Wire.failReset = false;
            run(2500);
            assert(imuReady && startupHealth.imuSample && state == State::Alarm && angle == 0);
            assert(securityStore.snapshot().state == SavedState::Alarm);
            run(31000);
            assert(state == State::Locked && angle == 0);
            printf("PASS final-startup-retry: failed boot recovers only while locked; alarm timer "
                   "preserved\n");
            return 0;
        }
        if (test == "final-store" || test == "final-store-corrupt" ||
            test == "final-store-readback") {
            SecurityStore first;
            assert(first.load());
            auto r = first.snapshot();
            r.state = SavedState::Unlocked;
            assert(first.save(r));
            if (test == "final-store-corrupt")
                Preferences::blob[4] ^= 1;
            if (test == "final-store-readback")
                Preferences::readable = false;
            SecurityStore rebooted;
            if (test == "final-store")
                assert(rebooted.load() && rebooted.snapshot().state == SavedState::Unlocked);
            else
                assert(!rebooted.load());
            printf("PASS %s\n", argv[1]);
            return 0;
        }
        if (test == "final-recover-open" || test == "final-recover-fault" ||
            test == "final-recover-alarm" || test == "final-recover-ack") {
            SecurityStore seed;
            assert(seed.load());
            auto r = seed.snapshot();
            r.state = SavedState::Unlocked;
            if (test == "final-recover-alarm") {
                r.state = SavedState::Alarm;
                r.cause = AlarmCause::Pin;
                r.attempts = 3;
                r.tier = 2;
                r.duration = 600000;
            }
            assert(seed.save(r));
            if (test == "final-recover-fault")
                Wire.imu = false;
            for (int& p : pins)
                p = HIGH;
            setup();
            if (test == "final-recover-alarm")
                assert(state == State::Alarm && angle == 0 && snapshot(clockMs).seconds == 600);
            else
                assert(pwmDuty[cfg::servoChannel] ==
                       0); // No blind lock/open pulse before validation.
            run(1800);
            if (test == "final-recover-alarm") {
                assert(state == State::Alarm && alarmDuration == 600000 && escalation == 2);
                key('B');
                assert(state == State::Alarm && failures == 3);
            } else if (test == "final-recover-fault") {
                assert(state == State::Alarm && angle == 0);
                assert(securityStore.snapshot().state == SavedState::Alarm);
                assert(lastRecovery.state != State::Unlocked);
            } else {
                assert(state == State::Unlocked && recoveredOpen && angle == 90);
                assert(lastRecovery.recoveryId && lastRecovery.state == State::Unlocked);
                auto pending = securityStore.snapshot();
                assert(pending.recoveryPending);
                if (test == "final-recover-ack") {
                    recoveryAck = pending.sequence;
                    run(5);
                    assert(!securityStore.snapshot().recoveryPending);
                }
                run(5100);
                assert(state == State::Locked &&
                       securityStore.snapshot().state == SavedState::Locked);
                if (test == "final-recover-open")
                    assert(
                        securityStore.snapshot().recoveryPending); // Relock cannot overwrite event.
            }
            printf("PASS %s\n", argv[1]);
            return 0;
        }
        boot();
        if (test == "final-pin-lockout") {
            for (int batch = 0; batch < 3; ++batch) {
                for (int attempt = 0; attempt < 3; ++attempt) {
                    pinEntry("0000");
                    if (attempt < 2)
                        key('C');
                }
                uint32_t duration = 30000;
                assert(state == State::Alarm && alarmDuration == duration && escalation == 0);
                assert(snapshot(clockMs).seconds == duration / 1000);
                for (char c : {'A', 'B', 'C'})
                    key(c);
                assert(state == State::Alarm && failures == 3 && entered == 0);
                assert(securityStore.snapshot().duration == 30000);
                run(duration - 1);
                assert(state == State::Alarm);
                run(5);
                assert(state == State::Locked && failures == 0 && escalation == 0);
                run(30); // Keypad release gate.
            }
        } else if (test == "final-shock") {
            Wire.accelZRaw = 16000;
            run(55);
            assert(state == State::Alarm && angle == 0);
            assert(securityStore.snapshot().cause == AlarmCause::Motion);
        } else if (test == "final-tilt") {
            Wire.accelXRaw = 2802;
            Wire.accelZRaw = 7698;
            run(110);
            assert(state == State::Alarm && angle == 0);
        } else if (test == "final-deadline") {
            pinEntry(cfg::pin);
            run(200);
            adcValue = 3228;
            run(600);
            assert(state == State::Unlocked);
            uint32_t beat = controlHeartbeat.load();
            deadlinePoll(beat + cfg::controlDeadlineMs);
            assert(!deadlineTripped.load());
            deadlinePoll(beat + cfg::controlDeadlineMs + 1);
            assert(deadlineTripped.load());
            assert(pwmDuty[cfg::servoChannel] == cfg::lockUs * 65535UL / 20000UL);
            assert(securityStore.snapshot().state == SavedState::Alarm);
            servo(true);
            assert(pwmDuty[cfg::servoChannel] == cfg::lockUs * 65535UL / 20000UL);
            run(2);
            assert(state == State::Alarm && angle == 0);
        } else if (test == "final-fault-recovery") {
            Wire.imu = false;
            run(60);
            assert(state == State::Alarm);
            run(31000);
            assert(state == State::Alarm);
            Wire.imu = true;
            run(31000);
            assert(state == State::Locked && !storageFault);
        } else if (test == "final-success-resets-tier") {
            escalation = 2;
            pinEntry(cfg::pin);
            assert(escalation == 2);
            run(200);
            adcValue = 3228;
            run(600);
            assert(state == State::Unlocked && escalation == 0 && failures == 0);
            assert(securityStore.snapshot().state == SavedState::Unlocked);
        } else
            assert(false);
        printf("PASS %s\n", argv[1]);
        return 0;
    }
    if ((test.compare(0, 4, "imu-") == 0 || test.compare(0, 8, "imu6500-") == 0)) {
        if (test == "imu-address69")
            Wire.imuAddress = 0x69;
        else if (test == "imu-who70" || test == "imu6500-unlock-tamper" ||
                 test == "imu6500-saved-alarm" || test == "imu6500-filter-mismatch")
            Wire.whoAmI = 0x70;
        else if (test == "imu-unknown-id")
            Wire.whoAmI = 0x71;
        else if (test == "imu-config-mismatch")
            Wire.badReadRegister = 0x1B;
        else if (test == "imu-bus70") {
            Wire.imu = false;
            Wire.unexpected70 = true;
        } else if (test == "imu-short-read")
            Wire.shortRead = true;
        else if (test == "imu-reset-fail")
            Wire.failReset = true;
        else if (test == "imu-burst-read-fail") {
            Wire.whoAmI = 0x70;
            Wire.failBurst = true;
        } else if (test == "imu-transient-id")
            Wire.temporaryBadIds = 2;
        else if (test == "imu-ambiguous")
            Wire.secondImu = true;
        else
            assert(test == "imu-startup-timing" || test == "imu-runtime-cut");
        if (test == "imu6500-saved-alarm")
            Preferences::saved = 0x100;
        if (test == "imu6500-filter-mismatch")
            Wire.badReadRegister = 0x1D;
        for (int& p : pins)
            p = HIGH;
        setup();
        if (test == "imu-startup-timing") {
            run(700);
            assert(state == State::Boot && !imuReady && !Wire.earlyIdRead && !Wire.earlyDataRead);
            assert(Preferences::saved == 0 && angle == 0);
        }
        run(1800);
        if (test == "imu-unknown-id" || test == "imu-bus70" || test == "imu-short-read" ||
            test == "imu-reset-fail" || test == "imu-ambiguous" || test == "imu-config-mismatch" ||
            test == "imu6500-filter-mismatch" || test == "imu-burst-read-fail") {
            assert(state == State::Alarm && !imuReady && angle == 0 &&
                   (securityStore.snapshot().state == SavedState::Alarm));
            if (test == "imu-unknown-id") {
                assert(startupHealth.imuId == 0x71 && idAttempts == 3);
                assert(std::string(reason) == "MPU ID MISMATCH");
            }
            if (test == "imu-bus70") {
                assert(imuAcked(0x70) && !Wire.resetSeen);
                assert(std::string(reason) == "MPU NO ADDRESS");
            }
            if (test == "imu-short-read")
                assert(startupHealth.i2cLastError == 0xFF && idAttempts == 3);
            if (test == "imu-reset-fail")
                assert(startupHealth.i2cLastError == 2);
            if (test == "imu-ambiguous")
                assert(!Wire.resetSeen && std::string(reason) == "MPU ADDRESS AMBIG");
            if (test == "imu-config-mismatch" || test == "imu6500-filter-mismatch")
                assert(!startupHealth.imuConfigVerified &&
                       std::string(reason) == "MPU CONFIG FAIL");
            if (test == "imu-burst-read-fail") {
                assert(startupHealth.imuConfigVerified && startupHealth.imuReadFailures == 1);
                assert(std::string(reason) == "MPU DATA READ FAIL");
                assert(Serial.output.find("[MPU READY]") == std::string::npos);
                run(5000);
                assert(startupHealth.imuReadFailures >= 2 && startupHealth.imuReadFailures <= 4);
                assert(state == State::Alarm && !imuReady && angle == 0);
                assert(Serial.output.find("[MPU READY]") == std::string::npos);
            }
        } else {
            assert(imuReady && startupHealth.imuConfigVerified);
            if (test == "imu6500-saved-alarm")
                assert(state == State::Alarm && Preferences::saved == 0x100 && angle == 0);
            else
                assert(state == State::Locked && Preferences::saved == 0);
            assert(Wire.resetSeen && Wire.signalResetSeen && Wire.wakeSeen);
            assert(!Wire.earlyIdRead && !Wire.earlyDataRead);
            if (test == "imu-address69")
                assert(imuAddress == 0x69 && startupHealth.imuId == 0x68);
            if (test == "imu-transient-id")
                assert(idAttempts == 3);
            if (Wire.whoAmI == 0x70) {
                assert(std::string(imuModel()) == "MPU6500" && Wire.registers[0x1D] == 4);
                assert(startupHealth.accelerationG > 0.99f && startupHealth.accelerationG < 1.01f);
            }
            if (test == "imu6500-unlock-tamper") {
                pinEntry(cfg::pin);
                run(200);
                adcValue = 3228;
                run(600);
                assert(state == State::Unlocked && angle == 90);
                Wire.gyroXRaw = 6550;
                run(110);
                assert(state == State::Alarm && angle == 0 &&
                       (securityStore.snapshot().state == SavedState::Alarm));
                assert(startupHealth.rotationDps > 99 && startupHealth.rotationDps < 101);
            }
            if (test == "imu-runtime-cut") {
                uint32_t resetBefore = Wire.resetAt;
                Wire.imu = false;
                run(60);
                assert(state == State::Alarm && angle == 0 && Wire.resetAt == resetBefore);
                Wire.imu = true;
                run(500);
                assert(state == State::Alarm && Wire.resetAt == resetBefore);
            }
        }
        printf("PASS %s\n", argv[1]);
        return 0;
    }
    if (test == "diagnostics-alarm") {
        Preferences::saved = 0x100;
        for (int& p : pins)
            p = HIGH;
        setup();
        run(1800);
        assert(startupDiagnosticsDone());
        assert(Serial.output.find("saved alarm=YES") != std::string::npos);
        assert(Serial.output.find("SECURITY/CALIBRATION BLOCKED") != std::string::npos);
        assert(Serial.output.find("safe_state=TAMPER_ALARM tamper_alert=true") !=
               std::string::npos);
        assert(Preferences::saved == 0x100 && state == State::Alarm && angle == 0);
        printf("PASS diagnostics-alarm\n");
        return 0;
    }
    if (test == "diagnostics-missing-imu") {
        Wire.imu = false;
        for (int& p : pins)
            p = HIGH;
        setup();
        run(1800);
        assert(startupDiagnosticsDone());
        assert(Serial.output.find("[FAIL] MPU") != std::string::npos);
        assert(Serial.output.find("AUTOMATIC CHECK FAILED") != std::string::npos);
        assert(state == State::Alarm && angle == 0);
        printf("PASS diagnostics-missing-imu\n");
        return 0;
    }
    if (test == "diagnostics-rail") {
        adcValue = 4095;
        for (int& p : pins)
            p = HIGH;
        setup();
        run(1800);
        assert(Serial.output.find("[FAIL] LDR") != std::string::npos);
        assert(Serial.output.find("AUTOMATIC CHECK FAILED") != std::string::npos);
        assert(state == State::Alarm && angle == 0);
        printf("PASS diagnostics-rail\n");
        return 0;
    }
    if (test == "restore-lockout") {
        Preferences::saved = 3;
        for (int& p : pins)
            p = HIGH;
        setup();
        run(1500);
        assert(state == State::Alarm);
        key('B');
        assert(state == State::Alarm);
        return 0;
    }
    if (test == "restore-alarm") {
        Preferences::saved = 0x100;
        for (int& p : pins)
            p = HIGH;
        setup();
        run(1500);
        assert(state == State::Alarm && angle == 0);
        return 0;
    }
    if (test == "corrupt-storage") {
        Preferences::saved = 0x200;
        for (int& p : pins)
            p = HIGH;
        setup();
        run(1500);
        assert(state == State::Alarm && angle == 0);
        printf("PASS corrupt-storage\n");
        return 0;
    }
    if (test == "boot-rail-fault") {
        adcValue = 4095;
        for (int& p : pins)
            p = HIGH;
        setup();
        run(45);
        assert(state == State::Alarm && angle == 0);
        printf("PASS boot-rail-fault\n");
        return 0;
    }
    if (test == "ldr-boot-covered") {
        adcValue = 3228;
        for (int& p : pins)
            p = HIGH;
        setup();
        run(1800);
        assert(state == State::Boot && !baselineReady && angle == 0);
        adcValue = 1140;
        run(700);
        assert(state == State::Locked && baselineReady);
        printf("PASS ldr-boot-covered\n");
        return 0;
    }
    boot();
    if (test == "ldr-measured") {
        pinEntry(cfg::pin);
        run(200);
        adcValue = 3228;
        run(200);
        assert(state == State::Factor && angle == 0);
        run(400);
        assert(state == State::Unlocked && angle == 90);
    } else if (test == "ldr-midband") {
        pinEntry(cfg::pin);
        run(200);
        adcValue = 2200;
        run(800);
        assert(state == State::Factor && angle == 0);
        adcValue = 3228;
        run(600);
        assert(state == State::Unlocked);
    } else if (test == "ldr-release") {
        adcValue = 3228;
        run(600);
        pinEntry(cfg::pin);
        run(500);
        assert(state == State::Factor && !freshBright);
        adcValue = 1900;
        run(700);
        assert(freshBright && angle == 0);
        adcValue = 3228;
        run(600);
        assert(state == State::Unlocked);
    } else if (test == "ldr-fault-dwell") {
        pinEntry(cfg::pin);
        run(200);
        adcValue = 3228;
        run(200);
        assert(stable && state == State::Factor);
        adcValue = 0;
        run(45);
        assert(state == State::Alarm && angle == 0 && !stable);
    } else if (test == "diagnostics-once") {
        run(300);
        assert(startupDiagnosticsDone());
        assert(Serial.output.find("AUTOMATIC LOCAL CHECKS OK") != std::string::npos);
        assert(Serial.output.find("[MANUAL] Buttons") != std::string::npos);
        assert(Serial.output.find("movement UNVERIFIED") != std::string::npos);
        assert(Serial.output.find("DISABLED: MISSING WIFI/TEAM CONFIG") != std::string::npos);
        run(5000);
        const std::string marker = "SENTINEL VAULT STARTUP REPORT";
        size_t pos = Serial.output.find(marker);
        assert(pos != std::string::npos &&
               Serial.output.find(marker, pos + 1) == std::string::npos);
        assert(Preferences::saved == 0 && angle == 0 && state == State::Locked);
        printf("%s", Serial.output.c_str());
    } else if (test == "unlock-relock") {
        pinEntry(cfg::pin);
        assert(state == State::Factor && angle == 0);
        run(200);
        adcValue = 3228;
        run(600);
        assert(state == State::Unlocked && angle == 90);
        run(5100);
        assert(state == State::Locked && angle == 0);
    } else if (test == "already-covered") {
        adcValue = 3228;
        run(600);
        pinEntry(cfg::pin);
        run(600);
        assert(state == State::Factor && angle == 0);
        adcValue = 1140;
        run(600);
        adcValue = 3228;
        run(600);
        assert(state == State::Unlocked);
    } else if (test == "lockout") {
        for (int i = 0; i < 3; ++i) {
            pinEntry("0000");
            assert(failures == i + 1);
            if (i < 2) {
                assert(state == State::Denied);
                key('C');
            }
        }
        assert(state == State::Alarm && securityStore.snapshot().attempts == 3);
        key('B');
        assert(state == State::Alarm);
    } else if (test == "delete") {
        key('B');
        key('A');
        key('B');
        key('A');
        key('A');
        key('C');
        assert(entered == 0 && candidate == 0);
        key('C');
        assert(state == State::Locked);
    } else if (test == "timeout") {
        key('B');
        run(10100);
        assert(state == State::Denied && failures == 0 && angle == 0);
    } else if (test == "wire-cut") {
        pinEntry(cfg::pin);
        run(200);
        adcValue = 3228;
        run(600);
        assert(angle == 90);
        adcValue = 0;
        run(45);
        assert(state == State::Alarm && angle == 0 &&
               (securityStore.snapshot().state == SavedState::Alarm));
        adcValue = 1140;
        run(500);
        key('B');
        assert(state == State::Alarm);
    } else if (test == "i2c-cut") {
        Wire.imu = false;
        run(60);
        assert(state == State::Alarm && angle == 0);
    } else if (test == "oled-cut") {
        Wire.oled = false;
        run(60);
        assert(state == State::Alarm && angle == 0);
    } else if (test == "storage-fail") {
        Preferences::writable = false;
        pinEntry("0000");
        assert(state == State::Alarm && angle == 0);
    } else if (test == "debounce") {
        pins[25] = LOW;
        run(10);
        pins[25] = HIGH;
        run(30);
        assert(state == State::Locked);
        pins[25] = LOW;
        run(40);
        assert(state == State::Pin && entered == 0);
        run(100);
        assert(candidate == 0);
        pins[25] = HIGH;
        run(40);
        pins[25] = LOW;
        run(40);
        assert(candidate == 1);
    } else if (test == "manual-lock") {
        pinEntry(cfg::pin);
        run(200);
        adcValue = 3228;
        run(600);
        assert(state == State::Unlocked);
        key('B');
        assert(state == State::Locked && angle == 0);
    } else if (test == "chords") {
        pins[25] = LOW;
        pins[26] = LOW;
        run(40);
        assert(state == State::Locked);
        pins[25] = HIGH;
        pins[26] = HIGH;
        run(40);
        key('B');
        pins[25] = LOW;
        run(40);
        assert(candidate == 1);
        pins[26] = LOW;
        run(40);
        assert(entered == 0);
    } else if (test == "cancel-factor") {
        pinEntry(cfg::pin);
        assert(state == State::Factor);
        key('C');
        assert(state == State::Locked && angle == 0);
        adcValue = 3228;
        run(600);
        assert(angle == 0);
    } else if (test == "wraparound") {
        clockMs = UINT32_MAX - 100;
        key('B');
        run(10100);
        assert(state == State::Denied && failures == 0 && angle == 0);
    } else if (test == "preview") {
        for (int i = 0; i < 9; ++i) {
            Snapshot s{};
            s.state = i == 8 ? State::Locked : static_cast<State>(i);
            s.wifiConnected = i != 8;
            s.pinCount = 2;
            s.candidate = 3;
            s.attempts = s.state == State::Lockout ? 3 : 1;
            s.seconds = 5;
            s.progress = 65;
            snprintf(s.reason, sizeof(s.reason), "LDR WIRE FAULT");
            compose(s, 1500);
            std::ofstream f(".pio/host-tests/screen-" + std::to_string(i) + ".bin",
                            std::ios::binary);
            f.write(reinterpret_cast<char*>(frame), sizeof(frame));
        }
    } else
        assert(false);
    printf("PASS %s\n", argv[1]);
}
