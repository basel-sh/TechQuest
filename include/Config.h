#pragma once
#include <Arduino.h>
// Load private Wi-Fi settings when the optional local file exists.
#if !defined(SENTINEL_WIFI_SSID) && __has_include("LocalConfig.h")
#include "LocalConfig.h"
#endif
#ifndef SENTINEL_WIFI_SSID
#define SENTINEL_WIFI_SSID ""
#define SENTINEL_WIFI_PASSWORD ""
#endif

// Wiring and timing contract for the assembled vault. ADC thresholds below are
// the team's measured LDR values; PIN/Wi-Fi/team settings are local configuration.
namespace cfg {
// Buttons are active LOW. GPIO34 is ADC1, so Wi-Fi does not disable LDR sampling.
constexpr uint8_t buttons[] = {25, 26, 27};
constexpr uint8_t sda = 21, scl = 22, ldr = 34, servo = 18;
// I2C addresses identify the motion sensor and OLED on the shared bus.
constexpr uint8_t mpu = 0x68, oled = 0x3C;
// Only the servo uses PWM; GPIO19 is unused.
constexpr uint8_t servoChannel = 0;
// Servo signal lengths in microseconds for locked and open positions.
constexpr uint16_t lockUs = 2000, unlockUs = 1000;
// Surprise challenge: every new three-failure batch has a 30-second lockout.
constexpr uint32_t tamperMs = 30000;
constexpr float shockG = 1.85f, tiltDegrees = 15.0f;
constexpr uint32_t controlDeadlineMs = 150, sensorHealthyMs = 500;
// Servo pulse values are commands only: this hardware has no position feedback.
// All times here are milliseconds: button settling, PIN timeout, and open duration.
constexpr uint32_t debounce = 25, authTimeout = 10000, unlockMs = 5000;
// Light readings outside these limits are treated as possible wiring faults.
constexpr uint16_t faultLow = 10, faultHigh = 4085;
// Measured module: exposure LOWERS the ADC; covering RAISES it. These are absolute
// 12-bit thresholds, not offsets from a drifting boot reading.
constexpr uint16_t ldrAdcMax = 4095, ldrExposedReference = 1140, ldrCoveredReference = 3228;
constexpr uint16_t ldrCoverThreshold = 2400, ldrReleaseThreshold = 1975;
// Give each new light reading 20% weight to smooth small fluctuations.
constexpr float ldrFilterAlpha = 0.20f;
// Light sampling interval, required cover duration, and second-step timeout.
constexpr uint32_t ldrSampleMs = 20, ldrDwellMs = 300, ldrTimeoutMs = 10000;
// Stop compilation if the light thresholds are in an invalid order.
static_assert(faultLow < ldrExposedReference && ldrExposedReference < ldrReleaseThreshold &&
                  ldrReleaseThreshold < ldrCoverThreshold &&
                  ldrCoverThreshold < ldrCoveredReference && ldrCoveredReference < faultHigh &&
                  faultHigh <= ldrAdcMax,
              "Invalid LDR calibration");
// Motion limits: change in acceleration (g) and rotation speed (degrees per second).
constexpr float accelDeltaG = 0.35f, gyroLimitDps = 65.0f;
constexpr char pin[] = "1234"; // Local default: A cycles digits, B confirms, C deletes.
// Maximum startup time allowed before calibration is declared failed.
constexpr uint32_t bootTimeout = 8000;
// Require uncovered light to remain stable this long before accepting a cover.
constexpr uint32_t brightDwell = 150;
static_assert(sizeof(pin) == 5, "PIN must contain exactly four decimal digits");
static_assert(pin[0] >= '0' && pin[0] <= '9' && pin[1] >= '0' && pin[1] <= '9' && pin[2] >= '0' &&
                  pin[2] <= '9' && pin[3] >= '0' && pin[3] <= '9',
              "PIN must be decimal");
// This many failed attempts blocks access, including after a restart.
constexpr uint8_t maxAttempts = 3;
// Blank credentials/team intentionally disable telemetry; never publish PIN/password.
constexpr char ssid[] = SENTINEL_WIFI_SSID;
constexpr char password[] = SENTINEL_WIFI_PASSWORD;
constexpr char team[] = "16"; // Assigned competition team; used in the MQTT status topic.
constexpr char broker[] = "broker.hivemq.com";
} // namespace cfg
