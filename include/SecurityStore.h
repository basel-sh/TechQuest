#pragma once
#include <Preferences.h>
#include <cstring>
#include <mutex>

enum class SavedState : uint8_t { Locked, Unlocked, Alarm };
enum class AlarmCause : uint8_t { None, Pin, Motion, Sensor, Storage, Legacy, Deadline };
struct SecurityRecord {
    SavedState state = SavedState::Locked;
    uint8_t attempts = 0, tier = 0;
    AlarmCause cause = AlarmCause::None;
    uint32_t duration = 0, sequence = 0;
    bool recoveryPending = false;
    SavedState recoveredState = SavedState::Locked;
};

// One explicitly encoded, checksummed NVS blob; never persist native struct padding.
// The mutex also serializes an emergency commit from the independent deadline task.
class SecurityStore {
    Preferences prefs;
    std::mutex mutex;
    SecurityRecord current;
    bool opened = false, emergency = false;
    static void put32(uint8_t* p, uint32_t n) {
        for (int i = 0; i < 4; ++i)
            p[i] = n >> (8 * i);
    }
    static uint32_t get32(const uint8_t* p) {
        return uint32_t(p[0]) | uint32_t(p[1]) << 8 | uint32_t(p[2]) << 16 | uint32_t(p[3]) << 24;
    }
    static uint32_t checksum(const uint8_t* p) {
        uint32_t hash = 2166136261UL;
        for (int i = 0; i < 20; ++i)
            hash = (hash ^ p[i]) * 16777619UL;
        return hash;
    }
    static bool valid(const SecurityRecord& r) {
        if (uint8_t(r.state) > 2 || r.attempts > 3 || r.tier > 2 ||
            uint8_t(r.cause) > uint8_t(AlarmCause::Deadline) || uint8_t(r.recoveredState) > 2)
            return false;
        if (r.state == SavedState::Alarm)
            return r.cause != AlarmCause::None &&
                   (r.duration == 30000 || r.duration == 60000 || r.duration == 600000);
        return r.duration == 0 && r.cause == AlarmCause::None && r.attempts < 3 &&
               (r.state != SavedState::Unlocked || (!r.attempts && !r.tier));
    }
    bool commit(const SecurityRecord& r) {
        if (!opened || !valid(r))
            return false;
        uint8_t bytes[24] = {'S',
                             'V',
                             2,
                             uint8_t(r.state),
                             r.attempts,
                             r.tier,
                             uint8_t(r.cause),
                             uint8_t(r.recoveryPending)};
        put32(bytes + 8, r.duration);
        put32(bytes + 12, r.sequence);
        bytes[16] = uint8_t(r.recoveredState);
        put32(bytes + 20, checksum(bytes));
        uint8_t verify[24] = {};
        if (prefs.putBytes("sec_v2", bytes, sizeof(bytes)) != sizeof(bytes) ||
            prefs.getBytesLength("sec_v2") != sizeof(bytes) ||
            prefs.getBytes("sec_v2", verify, sizeof(verify)) != sizeof(verify) ||
            memcmp(bytes, verify, sizeof(bytes)))
            return false;
        current = r;
        return true;
    }

  public:
    bool load() {
        std::lock_guard<std::mutex> lock(mutex);
        opened = prefs.begin("sentinel", false);
        if (!opened)
            return false;
        if (!prefs.isKey("sec_v2")) {
            uint32_t old = prefs.isKey("security") ? prefs.getUInt("security", UINT32_MAX) : 0;
            if ((old & ~0x1FFU) || (old & 0xFFU) > 3)
                return false;
            SecurityRecord migrated;
            migrated.attempts = old & 0xFF;
            if ((old & 0x100) || migrated.attempts >= 3) {
                migrated.state = SavedState::Alarm;
                migrated.cause = old & 0x100 ? AlarmCause::Legacy : AlarmCause::Pin;
                migrated.tier = migrated.attempts >= 3 ? 1 : 0;
                migrated.duration = migrated.tier ? 60000 : 30000;
            }
            return commit(migrated);
        }
        uint8_t bytes[24] = {};
        if (prefs.getBytesLength("sec_v2") != sizeof(bytes) ||
            prefs.getBytes("sec_v2", bytes, sizeof(bytes)) != sizeof(bytes) || bytes[0] != 'S' ||
            bytes[1] != 'V' || bytes[2] != 2 || bytes[7] > 1 || bytes[17] || bytes[18] ||
            bytes[19] || get32(bytes + 20) != checksum(bytes))
            return false;
        SecurityRecord r;
        r.state = SavedState(bytes[3]);
        r.attempts = bytes[4];
        r.tier = bytes[5];
        r.cause = AlarmCause(bytes[6]);
        r.recoveryPending = bytes[7];
        r.duration = get32(bytes + 8);
        r.sequence = get32(bytes + 12);
        r.recoveredState = SavedState(bytes[16]);
        if (!valid(r))
            return false;
        current = r;
        return true;
    }
    SecurityRecord snapshot() {
        std::lock_guard<std::mutex> lock(mutex);
        return current;
    }
    bool save(SecurityRecord r) {
        std::lock_guard<std::mutex> lock(mutex);
        if (emergency) {
            if (r.state != SavedState::Alarm)
                return false;
            r.duration = r.duration > current.duration ? r.duration : current.duration;
        }
        return commit(r);
    }
    bool emergencyAlarm() {
        std::lock_guard<std::mutex> lock(mutex);
        emergency = true;
        SecurityRecord r = current;
        r.state = SavedState::Alarm;
        r.cause = AlarmCause::Deadline;
        if (r.duration < 30000)
            r.duration = 30000;
        return commit(r);
    }
    void clearEmergency() {
        std::lock_guard<std::mutex> lock(mutex);
        emergency = false;
    }
};
