// Setup mode: the ESP32 opens its own Wi-Fi network "EInk-Dashboard" and
// serves a settings page (Wi-Fi, weather place, times, stops). Device only.
#pragma once
#include "model.h"

static const char* const PORTAL_SSID = "EInk-Dashboard";

bool loadSettings(Settings& s);   // false = nothing stored yet (defaults used)
void saveSettings(const Settings& s);

// Runs the settings page until it is saved (then restarts) or until
// `timeoutMs` passes without any request (then returns).
void runPortal(Settings& s, unsigned long timeoutMs);
