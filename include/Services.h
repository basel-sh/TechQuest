#pragma once
#include "Model.h"
// Display functions run in the main loop because the OLED shares I2C with the motion sensor.
// Initialize the display. false means communication failed.
bool oledBegin();
// Send part of the current screen. false means a display write failed.
bool oledDraw(const Snapshot& s, uint32_t now);
// Network functions pass status copies to a separate Wi-Fi task.
// Start the Wi-Fi task if network settings are available.
void telemetryBegin();
// Give the Wi-Fi task a fresh copy of the safe status.
void telemetryUpdate(const Snapshot& s);
// Check whether the latest MQTT publish was written successfully.
bool telemetryOnline();
// Check whether the ESP32 is connected to Wi-Fi.
bool telemetryWifiConnected();
// Read the current network status as a short message.
const char* telemetryStatus();
// Recovery events use a separate queue/topic, so later heartbeats cannot overwrite them.
void telemetryRecovery(const Snapshot& s);
uint32_t telemetryRecoveryAcknowledged();
