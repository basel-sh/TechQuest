#pragma once
#include <Arduino.h>

namespace cfg {
constexpr uint8_t buttons[] = {25, 26, 27};
constexpr uint8_t sda = 21, scl = 22, ldr = 34, servo = 18, buzzer = 19;
constexpr uint8_t mpu = 0x68, oled = 0x3C;
constexpr uint8_t servoChannel = 0, buzzerChannel = 2;
constexpr uint16_t lockUs = 1000, unlockUs = 1500;
constexpr uint32_t debounce = 25, authTimeout = 10000, dwell = 300, unlockMs = 5000;
constexpr uint16_t faultLow = 10, faultHigh = 4085;
constexpr uint16_t lightDelta = 250, lightHysteresis = 100;
constexpr bool coverLowersAdc = true; // Verify on actual module; change if reversed.
constexpr float accelDeltaG = 0.35f, gyroLimitDps = 65.0f;
constexpr char pin[] = "1234"; // Local default: A cycles digits, B confirms, C deletes.
constexpr uint32_t bootTimeout = 8000;
constexpr uint32_t brightDwell = 150;
static_assert(sizeof(pin) == 5, "PIN must contain exactly four decimal digits");
static_assert(pin[0] >= '0' && pin[0] <= '9' && pin[1] >= '0' && pin[1] <= '9' && pin[2] >= '0' &&
                  pin[2] <= '9' && pin[3] >= '0' && pin[3] <= '9',
              "PIN must be decimal");
constexpr uint8_t maxAttempts = 3;
constexpr char ssid[] = ""; // Set actual competition Wi-Fi details locally.
constexpr char password[] = "";
constexpr char team[] = ""; // Assigned team suffix, e.g. 07; blank disables MQTT.
constexpr char broker[] = "broker.hivemq.com";
} // namespace cfg
