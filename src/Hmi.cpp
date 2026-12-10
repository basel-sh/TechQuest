// Draw the safe screens on a 128 x 64 black-and-white SSD1306 OLED.
// This file only draws the current status. The main program controls the lock.
#include "Config.h"
#include "Services.h"
#include <Wire.h>
#include <ctype.h>

namespace {
// Store the image in RAM before sending it to the display.
uint8_t frame[1024];
// Track which group of eight pixel rows will be sent next.
uint8_t page = 0;
// Pixel patterns for the letters A-Z and digits 0-9.
const uint8_t glyphs[][5] = {{0x7e, 0x11, 0x11, 0x11, 0x7e}, {0x7f, 0x49, 0x49, 0x49, 0x36},
                             {0x3e, 0x41, 0x41, 0x41, 0x22}, {0x7f, 0x41, 0x41, 0x22, 0x1c},
                             {0x7f, 0x49, 0x49, 0x49, 0x41}, {0x7f, 0x09, 0x09, 0x09, 0x01},
                             {0x3e, 0x41, 0x49, 0x49, 0x7a}, {0x7f, 0x08, 0x08, 0x08, 0x7f},
                             {0, 0x41, 0x7f, 0x41, 0},       {0x20, 0x40, 0x41, 0x3f, 0x01},
                             {0x7f, 0x08, 0x14, 0x22, 0x41}, {0x7f, 0x40, 0x40, 0x40, 0x40},
                             {0x7f, 0x02, 0x0c, 0x02, 0x7f}, {0x7f, 0x04, 0x08, 0x10, 0x7f},
                             {0x3e, 0x41, 0x41, 0x41, 0x3e}, {0x7f, 0x09, 0x09, 0x09, 0x06},
                             {0x3e, 0x41, 0x51, 0x21, 0x5e}, {0x7f, 0x09, 0x19, 0x29, 0x46},
                             {0x46, 0x49, 0x49, 0x49, 0x31}, {0x01, 0x01, 0x7f, 0x01, 0x01},
                             {0x3f, 0x40, 0x40, 0x40, 0x3f}, {0x1f, 0x20, 0x40, 0x20, 0x1f},
                             {0x3f, 0x40, 0x38, 0x40, 0x3f}, {0x63, 0x14, 0x08, 0x14, 0x63},
                             {0x07, 0x08, 0x70, 0x08, 0x07}, {0x61, 0x51, 0x49, 0x45, 0x43},
                             {0x3e, 0x51, 0x49, 0x45, 0x3e}, {0, 0x42, 0x7f, 0x40, 0},
                             {0x42, 0x61, 0x51, 0x49, 0x46}, {0x21, 0x41, 0x45, 0x4b, 0x31},
                             {0x18, 0x14, 0x12, 0x7f, 0x10}, {0x27, 0x45, 0x45, 0x45, 0x39},
                             {0x3c, 0x4a, 0x49, 0x49, 0x30}, {1, 0x71, 9, 5, 3},
                             {0x36, 0x49, 0x49, 0x49, 0x36}, {6, 0x49, 0x49, 0x29, 0x1e}};
// true draws white pixels; false erases pixels to black.
bool ink = true;
// Set one screen pixel. Each buffer byte stores eight vertical pixels.
void pixel(int x, int y) {
    if (x >= 0 && x < 128 && y >= 0 && y < 64) {
        uint8_t& v = frame[x + (y / 8) * 128];
        if (ink)
            v |= 1 << (y % 8);
        else
            v &= ~(1 << (y % 8));
    }
}
// Draw a straight line between two points using whole-number coordinates.
void line(int x, int y, int x2, int y2) {
    int dx = abs(x2 - x), sx = x < x2 ? 1 : -1, dy = -abs(y2 - y), sy = y < y2 ? 1 : -1,
        e = dx + dy;
    for (;;) {
        pixel(x, y);
        if (x == x2 && y == y2)
            break;
        int e2 = 2 * e;
        if (e2 >= dy) {
            e += dy;
            x += sx;
        }
        if (e2 <= dx) {
            e += dx;
            y += sy;
        }
    }
}
// Draw a rectangle outline, or fill it when fill is true.
void rect(int x, int y, int w, int h, bool fill = false) {
    for (int i = 0; i < w; ++i)
        for (int j = 0; j < h; ++j)
            if (fill || i == 0 || j == 0 || i == w - 1 || j == h - 1)
                pixel(x + i, y + j);
}
// Draw text using the small built-in font. scale makes the letters larger.
void label(int x, int y, const char* t, int scale = 1) {
    while (*t) {
        char c = *t++;
        const uint8_t* g = nullptr;
        if (c >= 'A' && c <= 'Z')
            g = glyphs[c - 'A'];
        else if (c >= '0' && c <= '9')
            g = glyphs[26 + c - '0'];
        if (g)
            for (int i = 0; i < 5; ++i)
                for (int j = 0; j < 7; ++j)
                    if (g[i] & (1 << j))
                        rect(x + i * scale, y + j * scale, scale, scale, true);
        if (c == '-')
            rect(x + scale, y + 3 * scale, 3 * scale, scale, true);
        if (c == '.')
            rect(x + 2 * scale, y + 6 * scale, scale, scale, true);
        if (c == ':') {
            rect(x + 2 * scale, y + 2 * scale, scale, scale, true);
            rect(x + 2 * scale, y + 5 * scale, scale, scale, true);
        }
        if (c == '_')
            rect(x, y + 6 * scale, 5 * scale, scale, true);
        if (c == '/')
            for (int i = 0; i < 5; ++i)
                rect(x + i * scale, y + (5 - i) * scale, scale, scale, true);
        if (c == '[' || c == ']') {
            int q = c == '[' ? 0 : 4;
            rect(x + q * scale, y, scale, 7 * scale, true);
            rect(x, y, 5 * scale, scale, true);
            rect(x, y + 6 * scale, 5 * scale, scale, true);
        }
        if (c == '+' || c == '*') {
            rect(x, y + 3 * scale, 5 * scale, scale, true);
            rect(x + 2 * scale, y + scale, scale, 5 * scale, true);
        }
        if (c == '*') {
            rect(x + scale, y + 2 * scale, 3 * scale, 3 * scale, true);
        }
        if (c == '!') {
            rect(x + 2 * scale, y, scale, 5 * scale, true);
            rect(x + 2 * scale, y + 6 * scale, scale, scale, true);
        }
        x += 6 * scale;
    }
}
// Put a text label in the middle of the screen horizontally.
void center(int y, const char* t, int scale = 1) {
    label((128 - int(strlen(t)) * 6 * scale) / 2, y, t, scale);
}
// Draw a progress bar filled according to a percentage.
void bar(int x, int y, int w, int percent) {
    rect(x, y, w, 7);
    rect(x + 2, y + 2, (w - 4) * percent / 100, 3, true);
}
// Draw a padlock icon, either open or closed.
void lockIcon(int x, int y, bool open) {
    rect(x + 5 + (open ? 4 : 0), y, 12, 13);
    rect(x + 3, y + 11, 18, 16, true);
    ink = false;
    rect(x + 11, y + 16, 2, 6, true);
    ink = true;
}
// Draw a shield with a check mark or a small lock inside.
void shield(int x, int y, bool granted) {
    line(x + 12, y, x + 23, y + 5);
    line(x + 23, y + 5, x + 22, y + 20);
    line(x + 22, y + 20, x + 12, y + 30);
    line(x + 12, y + 30, x + 2, y + 20);
    line(x + 2, y + 20, x + 1, y + 5);
    line(x + 1, y + 5, x + 12, y);
    if (granted) {
        line(x + 6, y + 15, x + 10, y + 20);
        line(x + 10, y + 20, x + 18, y + 10);
    } else {
        rect(x + 8, y + 7, 8, 9);
        rect(x + 6, y + 14, 12, 10, true);
        ink = false;
        rect(x + 11, y + 17, 2, 4, true);
        ink = true;
    }
}
// Draw a warning triangle with an exclamation mark.
void warning(int x, int y) {
    line(x + 12, y, x + 24, y + 29);
    line(x + 24, y + 29, x, y + 29);
    line(x, y + 29, x + 12, y);
    rect(x + 11, y + 10, 3, 10, true);
    rect(x + 11, y + 23, 3, 3, true);
}
// Draw the bottom strip that explains the available button actions.
void footer(const char* text) {
    rect(0, 55, 128, 9, true);
    ink = false;
    center(56, text);
    ink = true;
}
// Build one complete screen from the latest safe status before sending it.
void compose(const Snapshot& s, uint32_t now) {
    (void)now;
    memset(frame, 0, sizeof(frame));
    ink = true;
    rect(0, 0, 128, 10, true);
    ink = false;
    label(2, 1, "RAB");
    // Choose the short status message shown in the top strip.
    const char* status = s.state == State::Boot                         ? "TECHQUEST 2026"
                         : s.state == State::Unlocked                   ? "UNLOCKED"
                         : s.state == State::Locked && !s.wifiConnected ? "OFFLINE"
                                                                        : "LOCKED";
    label(128 - int(strlen(status)) * 6, 1, status);
    if (s.state == State::Pin)
        label(26, 1, s.wifiConnected ? "WIFI ON" : "WIFI --");
    ink = true;
    char buf[24];
    switch (s.state) {
    // Startup: show the safe name and initialization progress.
    case State::Boot:
        shield(2, 16, false);
        label(33, 16, "RAB");
        label(33, 28, "SENTINEL VAULT");
        label(33, 39, "SMART IOT SAFE");
        bar(34, 48, 88, s.progress);
        footer("INITIALIZING...");
        break;
    // Home: show ready status, or explain that local access still works offline.
    case State::Locked:
        if (!s.wifiConnected) {
            line(3, 23, 13, 17);
            line(13, 17, 25, 23);
            line(7, 29, 13, 25);
            line(13, 25, 21, 29);
            line(4, 41, 25, 16);
            rect(12, 35, 3, 3, true);
            label(26, 17, "WIFI DISCONNECTED");
            label(26, 30, "LOCAL AUTH ACTIVE");
            label(26, 43, "SENSORS: OK");
        } else {
            lockIcon(4, 18, false);
            label(26, 17, "SENTINEL VAULT");
            label(26, 30, "READY TO UNLOCK");
            label(26, 43, "TAMPER: OK");
        }
        footer("--- START ---");
        break;
    // PIN: hide confirmed digits and highlight the digit being selected.
    case State::Pin:
        center(13, "ENTER 4-DIGIT PIN");
        for (uint8_t i = 0; i < 4; ++i) {
            int x = 13 + i * 27;
            bool selected = i == s.pinCount;
            rect(x, 25, 22, 20, selected);
            char digit[2] = {i < s.pinCount ? '*' : selected ? char('0' + s.candidate) : '_', 0};
            ink = !selected;
            label(x + 8, 31, digit);
            ink = true;
        }
        snprintf(buf, sizeof(buf), "%u/4 DIGITS CONFIRMED", s.pinCount);
        center(47, buf);
        footer("[+]   [OK]   [DEL]");
        break;
    // Second step: ask the user to uncover and then cover the light sensor.
    case State::Factor:
        center(15, "STEP 2: LIGHT KEY");
        center(28, "COVER LDR SENSOR");
        if (s.progress)
            bar(12, 40, 104, s.progress);
        else
            center(41, "UNCOVER THEN COVER");
        footer("--- --- CANCEL");
        break;
    // Open: show success and the number of seconds before automatic locking.
    case State::Unlocked:
        shield(2, 16, true);
        label(32, 17, s.recovered ? "UNLOCKED!" : "ACCESS GRANTED");
        label(32, 30, "SERVO: 90 DEG");
        snprintf(buf, sizeof(buf), "RELOCK IN: %uS", s.seconds);
        label(32, 43, buf);
        footer(s.recovered ? "POWER RECOVERY" : "--- LOCK NOW ---");
        break;
    // Failed try: show how many attempts remain.
    case State::Denied:
        warning(1, 17);
        label(26, 17, "WRONG PIN/TIMEOUT");
        snprintf(buf, sizeof(buf), "%u ATTEMPTS REMAIN", cfg::maxAttempts - s.attempts);
        label(26, 30, buf);
        label(26, 43, "ACCESS DENIED");
        footer("--- RETRY BACK");
        break;
    // Too many failed tries: buttons cannot start another attempt.
    case State::Lockout:
        lockIcon(3, 18, false);
        label(26, 17, "LOCKOUT ACTIVE");
        label(26, 30, "3/3 FAILED TRIES");
        snprintf(buf, sizeof(buf), "WAIT %02u:%02u", s.seconds / 60, s.seconds % 60);
        label(26, 43, buf);
        footer("BUTTONS DISABLED");
        break;
    // Fault or tamper: show the saved reason while the safe stays locked.
    case State::Alarm:
        warning(1, 12);
        label(26, 17, "TAMPER DETECTED");
        // Long diagnostic reasons use the full content width.
        center(42, s.reason);
        snprintf(buf, sizeof(buf), "WAIT %02u:%02u", s.seconds / 60, s.seconds % 60);
        label(26, 29, buf);
        footer("SAFE LOCKED");
        break;
    }
}
// Send OLED instructions; pixel data is sent separately.
bool command(const uint8_t* p, size_t n) {
    Wire.beginTransmission(cfg::oled);
    Wire.write(0);
    Wire.write(p, n);
    return Wire.endTransmission() == 0;
}
} // namespace
// Set up the SSD1306 display and turn it on.
bool oledBegin() {
    const uint8_t init[] = {0xae, 0xd5, 0x80, 0xa8, 0x3f, 0xd3, 0,    0x40, 0x8d,
                            0x14, 0x20, 0,    0xa1, 0xc8, 0xda, 0x12, 0x81, 0x8f,
                            0xd9, 0xf1, 0xdb, 0x40, 0xa4, 0xa6, 0xaf};
    page = 0;
    return command(init, sizeof(init));
}
// Send eight pixel rows per call so sensor checks can run between display updates.
bool oledDraw(const Snapshot& s, uint32_t now) {
    if (page == 0)
        compose(s, now);
    const uint8_t addr[] = {0x21, 0, 127, 0x22, page, page};
    if (!command(addr, sizeof(addr))) {
        page = 0;
        return false;
    }
    size_t start = size_t(page) * 128, end = start + 128;
    for (size_t i = start; i < end; i += 31) {
        Wire.beginTransmission(cfg::oled);
        Wire.write(0x40);
        Wire.write(frame + i, min(size_t(31), end - i));
        if (Wire.endTransmission() != 0) {
            page = 0;
            return false;
        }
    }
    page = (page + 1) % 8;
    return true;
}
