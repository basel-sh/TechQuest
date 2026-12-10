// Fake saved storage for PC tests; no real ESP32 flash is used.
#pragma once
#include "Arduino.h"
#include <vector>
struct Preferences {
    inline static uint32_t saved = 0;
    inline static bool writable = true;
    inline static bool readable = true, opened = true;
    inline static std::vector<uint8_t> blob;
    bool begin(const char*, bool) { return opened; }
    void end() {}
    bool isKey(const char* key) {
        return std::string(key) == "sec_v2" ? !blob.empty() : saved != 0;
    }
    size_t getBytesLength(const char*) { return blob.size(); }
    size_t getBytes(const char*, void* out, size_t length) {
        if (!readable || length < blob.size())
            return 0;
        memcpy(out, blob.data(), blob.size());
        return blob.size();
    }
    size_t putBytes(const char*, const void* in, size_t length) {
        if (!writable)
            return 0;
        const uint8_t* bytes = static_cast<const uint8_t*>(in);
        blob.assign(bytes, bytes + length);
        return length;
    }
    uint32_t getUInt(const char*, uint32_t) { return saved; }
    // Simulate saving data, or a write failure when writable is false.
    size_t putUInt(const char*, uint32_t v) {
        if (!writable)
            return 0;
        saved = v;
        return 4;
    }
};
