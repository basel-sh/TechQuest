#include "../../src/Hmi.cpp"
#include "../../src/main.cpp"
#include <cassert>
#include <fstream>
#include <string>
void telemetryBegin() {}
void telemetryUpdate(const Snapshot&) {}
bool telemetryOnline() { return false; }
bool telemetryWifiConnected() { return false; }
void run(unsigned ms) {
    uint32_t start = clockMs;
    while (clockMs - start < ms)
        loop();
}
void key(char c) { buttonEvent(c, clockMs); }
void pinEntry(const char* digits) {
    key('B');
    for (int i = 0; i < 4; ++i) {
        for (char j = '0'; j < digits[i]; ++j)
            key('A');
        key('B');
    }
}
void boot() {
    for (int& p : pins)
        p = HIGH;
    setup();
    run(1500);
    assert(state == State::Locked);
    assert(angle == 0);
}
int main(int argc, char** argv) {
    assert(argc == 2);
    std::string test = argv[1];
    if (test == "restore-lockout") {
        Preferences::saved = 3;
        for (int& p : pins)
            p = HIGH;
        setup();
        run(1500);
        assert(state == State::Lockout);
        key('B');
        assert(state == State::Lockout);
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
    boot();
    if (test == "unlock-relock") {
        pinEntry(cfg::pin);
        assert(state == State::Factor && angle == 0);
        run(200);
        adcValue = 1400;
        run(600);
        assert(state == State::Unlocked && angle == 90);
        run(5100);
        assert(state == State::Locked && angle == 0);
    } else if (test == "already-covered") {
        adcValue = 1400;
        run(600);
        pinEntry(cfg::pin);
        run(600);
        assert(state == State::Factor && angle == 0);
        adcValue = 2000;
        run(600);
        adcValue = 1400;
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
        assert(state == State::Lockout && Preferences::saved == 3);
        key('B');
        assert(state == State::Lockout);
    } else if (test == "delete") {
        key('B');
        key('A');
        key('B');
        key('A');
        key('A');
        key('C');
        assert(entered == 0 && candidate == 1);
        key('C');
        assert(state == State::Locked);
    } else if (test == "timeout") {
        key('B');
        run(10100);
        assert(state == State::Denied && failures == 1 && angle == 0);
    } else if (test == "wire-cut") {
        pinEntry(cfg::pin);
        run(200);
        adcValue = 1400;
        run(600);
        assert(angle == 90);
        adcValue = 0;
        run(45);
        assert(state == State::Alarm && angle == 0 && (Preferences::saved & 0x100));
        adcValue = 2000;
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
        adcValue = 1400;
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
        adcValue = 1400;
        run(600);
        assert(angle == 0);
    } else if (test == "wraparound") {
        clockMs = UINT32_MAX - 100;
        key('B');
        run(10100);
        assert(state == State::Denied && failures == 1 && angle == 0);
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
