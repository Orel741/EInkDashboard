// "Hodiny" look: one giant clock for reading across the room, and below it only
// the essentials: weather now and the next hours as icons, the next three
// departures.
//
//  ┌──────────────────────────────────────────────────────────────┐
//  │ Pondělí 30. listopadu                       Svátek má Ondřej │
//  │                                                              │
//  │                    2 0 : 1 8   (260 px)                      │
//  │                                                              │
//  ├──────────────────────────────┬───────────────────────────────┤
//  │ Teď   23:00  2:00  5:00      │ [8]  20:20         za 2 min   │
//  │  ☁     ☁     ☁     ☀         │ [49] 20:22 +3      za 4 min   │
//  │ -1°   -2°   -3°   -3°        │ [21] 20:23         za 5 min   │
//  └──────────────────────────────┴───────────────────────────────┘
#include "ui.h"
#include "ui_parts.h"
#include "cat.h"
#include "namedays.h"
#include "weather.h"
#include <stdio.h>
#include <string.h>

static const int M = 24;
static const int R = SCREEN_W - M;
static const int RULE_Y = 292;
static const int SPLIT = 392;

// ---------------------------------------------------------------- top
static void drawHead(Adafruit_GFX& g, const Screen& s) {
  char buf[64];
  struct tm t;
  localtime_r(&s.now, &t);
  int w = text(g, M, 46, FONT_DATE, DAYS[t.tm_wday]);
  snprintf(buf, sizeof(buf), "%d. %s", t.tm_mday, MONTHS[t.tm_mon]);
  text(g, M + w + 12, 46, FONT_DATE, buf);

  const char* msg = s.message[0] ? s.message : nullptr;
  if (!msg && !s.night && s.now - s.fetchedAt > 15 * 60) {
    struct tm f;
    localtime_r(&s.fetchedAt, &f);
    snprintf(buf, sizeof(buf), "Bez připojení od %d:%02d", f.tm_hour, f.tm_min);
    msg = buf;
  }
  if (msg) {
    char m[64];
    fit(FONT_BODY_BOLD, msg, 330, m, sizeof(m));
    int mw = fontWidth(FONT_BODY_BOLD, m);
    g.fillRect(R - mw - 12, 22, mw + 12, 32, C_BLACK);
    text(g, R - 6, 44, FONT_BODY_BOLD, m, RIGHT, C_WHITE);
    return;
  }
  const char* name = namedayFor(t.tm_mon + 1, t.tm_mday);
  if (name) {
    int nw = fontWidth(FONT_TITLE, name[0] == '*' ? name + 1 : name);
    text(g, R, 46, FONT_TITLE, name[0] == '*' ? name + 1 : name, RIGHT);
    if (name[0] != '*')
      text(g, R - nw - 8, 46, FONT_BODY, strstr(name, " a ") ? "Svátek mají" : "Svátek má", RIGHT);
  }
}

static void drawClock(Adafruit_GFX& g, const Screen& s) {
  char buf[16];
  struct tm t;
  localtime_r(&s.now, &t);
  const int base = 270;
  if (s.night || !s.showClock) {
    if (s.night) {
      drawSleepingCat(g, 90, 84, 4);
      text(g, 90 + sleepingCatWidth(4) + 40, 196, FONT_DATE, "Displej spinká");
    }
    return;
  }
  snprintf(buf, sizeof(buf), "%d:%02d", t.tm_hour, t.tm_min);
  text(g, SCREEN_W / 2, base, FONT_GIANT, buf, CENTER);
}

// ---------------------------------------------------------------- weather icons
static void weatherColumn(Adafruit_GFX& g, int cx, const char* label, bool bold, int code, bool isDay, float temp) {
  char a[16];
  const int y = RULE_Y + 3;
  text(g, cx, y + 30, bold ? FONT_BODY_BOLD : FONT_BODY, label, CENTER);
  drawWeatherIcon(g, cx, y + 82, 52, code, isDay);
  snprintf(a, sizeof(a), "%d°", roundTemp(temp));
  text(g, cx, y + 152, FONT_DATE, a, CENTER);
}

static void drawWeather(Adafruit_GFX& g, const Screen& s) {
  const Weather& w = s.weather;
  if (!w.ok) {
    text(g, M, RULE_Y + 60, FONT_BODY, "Počasí nedostupné");
    return;
  }
  char a[16];
  const int cols = 4, colW = (SPLIT - 16 - M) / cols;
  weatherColumn(g, M + colW / 2, "Teď", true, w.code, w.isDay, w.temp);
  for (int i = 0; i < cols - 1 && i < HOURLY_SLOTS; i++) {
    const WeatherSlot& h = w.hourly[i];
    snprintf(a, sizeof(a), "%d:00", h.hour);
    weatherColumn(g, M + colW * (i + 1) + colW / 2, a, false, h.code, h.hour >= 7 && h.hour < 17, h.temp);
  }
}

// ---------------------------------------------------------------- departures
static void drawDepartures(Adafruit_GFX& g, const Screen& s) {
  const int x = SPLIT + 20;
  if (s.night) {
    char buf[48];
    snprintf(buf, sizeof(buf), "Odjezdy znovu od %d:00", s.nightEndHour);
    text(g, x, RULE_Y + 80, FONT_TITLE, buf);
    return;
  }

  // The next three departures over all boards, by time.
  const Departure* next[3] = {};
  int n = 0;
  bool anyOk = false;
  for (int k = 0; k < 3; k++) {
    const Departure* best = nullptr;
    for (int b = 0; b < s.boardCount; b++) {
      const Board& bd = s.boards[b];
      anyOk |= bd.ok;
      for (int i = 0; i < bd.count; i++) {
        const Departure* d = &bd.dep[i];
        if (realTime(*d) < s.now - 30) continue;
        bool used = false;
        for (int j = 0; j < n; j++) used |= next[j] == d;
        if (used) continue;
        if (!best || realTime(*d) < realTime(*best)) best = d;
      }
    }
    if (!best) break;
    next[n++] = best;
  }
  if (n == 0) {
    text(g, x, RULE_Y + 66, FONT_BODY, s.boardCount == 0 ? "Žádné zastávky v nastavení"
                                       : anyOk          ? "Žádné odjezdy"
                                                        : "Odjezdy se nepodařilo načíst");
    return;
  }

  char buf[24];
  const int rowH = 56, top = RULE_Y + 22;
  for (int i = 0; i < n; i++) {
    const Departure& d = *next[i];
    int y = top + i * rowH;
    g.fillRect(x, y, 58, 42, C_BLACK);
    text(g, x + 29, y + 31, FONT_TITLE, d.line, CENTER, C_WHITE);
    time_t real = realTime(d);
    struct tm lt;
    localtime_r(&real, &lt);
    snprintf(buf, sizeof(buf), "%d:%02d", lt.tm_hour, lt.tm_min);
    int tw = text(g, x + 72, y + 37, FONT_TIME, buf);
    if (d.delayMin > 0) {
      snprintf(buf, sizeof(buf), "+%d", d.delayMin);
      text(g, x + 72 + tw + 3, y + 14, FONT_SMALL, buf);
    }
    int mins = (int)((real - s.now) / 60);
    if (mins <= 0) snprintf(buf, sizeof(buf), "teď");
    else snprintf(buf, sizeof(buf), "za %d min", mins);
    text(g, R, y + 33, i == 0 ? FONT_DATE : FONT_TITLE, buf, RIGHT);
  }
}

void drawClockLook(GFXcanvas1& g, const Screen& s) {
  g.fillScreen(C_WHITE);
  drawHead(g, s);
  drawClock(g, s);
  g.fillRect(M, RULE_Y, R - M, 3, C_BLACK);
  g.fillRect(SPLIT - 1, RULE_Y + 20, 3, SCREEN_H - RULE_Y - 40, C_BLACK);
  drawWeather(g, s);
  drawDepartures(g, s);
}
