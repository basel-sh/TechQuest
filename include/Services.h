#pragma once
#include "Model.h"
// OLED calls run on the control task because its Wire bus is shared with the MPU.
bool oledBegin();
bool oledDraw(const Snapshot& s, uint32_t now);
// Telemetry owns its networking task; these functions enqueue snapshots/read atomic status.
void telemetryBegin();
void telemetryUpdate(const Snapshot& s);
bool telemetryOnline();
bool telemetryWifiConnected();
const char* telemetryStatus();
