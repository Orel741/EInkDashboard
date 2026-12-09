// Data shared between fetching, settings and drawing.
// Plain structs with fixed-size buffers so the same code builds on the
// ESP32 and on a PC (tools/preview).
#pragma once
#include <stdint.h>
#include <time.h>

static const int MAX_BOARDS = 3;         // boards (stop + filter) per mode
static const int MAX_DEPARTURES = 12;    // kept per board after filtering
static const int HOURLY_SLOTS = 4;
static const int DAILY_SLOTS = 4;

// ---------- settings ----------
struct BoardConfig {
  char title[48];   // shown above the board, e.g. "Vlhká → Hlavní nádraží"
  char stop[48];    // stop name as IDOS knows it, e.g. "Vlhká"
  int platform;     // sign number (1, 2, …); 0 = all platforms
  char lines[48];   // comma separated, e.g. "67,77"; empty = all lines
};

// Dashboard looks (Settings::look, Screen::look).
static const int LOOK_CLASSIC = 0;  // original layout, src/ui.cpp
static const int LOOK_WIDGETS = 1;  // "Widgety", src/ui_widgets.cpp
static const int LOOK_CLOCK = 2;    // "Hodiny", src/ui_clock.cpp
static const int LOOK_COUNT = 3;    // button D2 cycles through them

struct Settings {
  char wifiSsid[33];
  char wifiPass[65];
  char place[32];        // label shown with the weather
  float lat;
  float lon;
  int refreshMin;        // minutes between updates
  int nightStartHour;    // no updates from this hour …
  int nightEndHour;      // … until this hour
  int morningEndHour;    // weekday "morning" boards until this hour
  bool showClock;        // clock in the header, redrawn every minute
  int maxPartial;        // partial refreshes allowed before a full one
  int look;              // LOOK_*
  int morningCount;
  BoardConfig morning[MAX_BOARDS];    // Mon–Fri before morningEndHour
  int otherCount;
  BoardConfig other[MAX_BOARDS];      // afternoons, evenings and weekends
};

// ---------- departures ----------
struct Departure {
  char line[8];
  char dest[48];
  int platform;      // sign number (last 4 digits of the IDOS iKey)
  time_t scheduled;  // UTC epoch
  int delayMin;      // -1 = no live data
};

struct Board {
  char title[48];
  bool ok;           // fetch succeeded
  int count;
  Departure dep[MAX_DEPARTURES];
};

// ---------- weather ----------
struct WeatherSlot {
  int hour;          // local hour for hourly, weekday 0=Sun for daily
  float temp;        // hourly temp, or daily max
  float tempMin;     // daily min
  int code;          // WMO weather code
  int precipProb;    // %
};

struct Weather {
  bool ok;
  float temp;
  float feelsLike;
  int code;
  bool isDay;
  float wind;        // km/h
  int humidity;      // %
  float todayMax;
  float todayMin;
  WeatherSlot hourly[HOURLY_SLOTS];
  WeatherSlot daily[DAILY_SLOTS];
};

// ---------- whole screen ----------
// Everything needed to draw the screen. Kept in RTC memory across deep sleep
// so the clock can be redrawn every minute without Wi-Fi.
struct Screen {
  time_t now;              // moment shown (clock, "in N min")
  time_t fetchedAt;        // when the departures were downloaded
  bool showClock;
  int batteryPct;          // -1 = unknown
  bool morningMode;
  bool night;              // night pause: no departures, show when it resumes
  int nightEndHour;
  char place[32];
  char message[64];        // optional status line (errors)
  Weather weather;
  int boardCount;
  Board boards[MAX_BOARDS];
  int look;                // LOOK_*, copied from the settings at each download
};
