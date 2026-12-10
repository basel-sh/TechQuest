#pragma once
#include "Arduino.h"
struct Preferences {
    inline static uint32_t saved = 0;
    inline static bool writable = true;
    bool begin(const char*, bool) { return true; }
    bool isKey(const char*) { return saved != 0; }
    uint32_t getUInt(const char*, uint32_t) { return saved; }
    size_t putUInt(const char*, uint32_t v) {
        if (!writable)
            return 0;
        saved = v;
        return 4;
    }
};
