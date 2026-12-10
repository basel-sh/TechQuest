#pragma once
#include "Model.h"
bool oledBegin();
bool oledDraw(const Snapshot& s, uint32_t now);
void telemetryBegin();
void telemetryUpdate(const Snapshot& s);
bool telemetryOnline();
bool telemetryWifiConnected();
const char* telemetryStatus();
