#pragma once
#include <stddef.h>
#include "model.h"

// Factory defaults: Brno weather and Jan's stops.
void settingsDefaults(Settings& s);

// JSON round trip. Used for NVS storage and by the settings web page.
// includePassword=false leaves the Wi-Fi password out (for the web form).
size_t settingsToJson(const Settings& s, char* out, size_t outSize, bool includePassword);
// Fields missing from the JSON keep their current value in s.
// An empty "wifiPass" keeps the stored password.
bool settingsFromJson(const char* json, Settings& s);

// Which board set applies at a local time (weekday 0 = Sunday).
bool isMorningMode(const Settings& s, const struct tm& local);
bool isNight(const Settings& s, const struct tm& local);
