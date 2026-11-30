#pragma once
#include <stddef.h>
#include "model.h"

// Weather comes from Open-Meteo (https://open-meteo.com): free, no API key.
void weatherPath(float lat, float lon, char* out, size_t outSize);
bool parseWeather(const char* json, Weather& w);

// Czech description of a WMO weather code.
const char* weatherText(int code);
