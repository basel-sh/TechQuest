#include <Arduino.h>

constexpr uint8_t LED_PIN = 2;
constexpr unsigned long INTERVAL_MS = 500;

unsigned long lastToggle = 0;
unsigned long count = 0;
bool ledOn = false;

void setup() {
    pinMode(LED_PIN, OUTPUT);
    digitalWrite(LED_PIN, LOW);
    Serial.begin(115200);
}

void loop() {
    const unsigned long now = millis();
    if (now - lastToggle >= INTERVAL_MS) {
        lastToggle = now;
        ledOn = !ledOn;
        digitalWrite(LED_PIN, ledOn);
        Serial.printf("Count: %lu | LED: %s\n", ++count, ledOn ? "ON" : "OFF");
    }
}
