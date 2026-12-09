// "Funkcionalismus" look: Brno interwar functionalism on 1 bit. Solid black
// fields, thick structural bars, huge numerals, one asymmetric grid.
//
//  ┌──────────────────────────────────────────────────────────────┐
//  │██ 20:18 (white on black) ████████████│ Pondělí ███████████████│  band
//  │██████████████████████████████████████│ 30. listopadu / svátek │
//  ├──────────────────────────────┳───────────────────────────────┤
//  │ Vlhká → Hlavní nádraží        ┃  ☁   -1°                        │
//  │ [8]  za 3 min        20:20    ┃  Zataženo        0° / -3°       │
//  │ [9] 20:33 [49] 20:22 …        ┃  23:00 2:00 5:00 8:00           │
//  │                              ┃  Út ☁ -1° -4° …                 │
//  └──────────────────────────────┻───────────────────────────────┘
// Everything that changes every minute (clock, "za N min") sits in a fixed
// box, so partial refreshes stay clean.
#include "ui.h"
#include "ui_parts.h"
#include "namedays.h"
#include "weather.h"
#include <stdio.h>
#include <string.h>

static const int M = 24;
static const int BAND_H = 136;
static const int COL_X = 524;           // right column (date block, weather)
static const int BAR_X = 498, BAR_W = 5;  // vertical structural bar
static const int LEFT_R = BAR_X - 20;
static const int R = SCREEN_W - M;
static const int BODY_TOP = BAND_H + 18;
static const int FOOT_H = 30;           // black strip for warnings at the bottom

// ---------------------------------------------------------------- band
static void drawBand(Adafruit_GFX& g, const Screen& s) {
  char buf[48];
  struct tm t;
  localtime_r(&s.now, &t);
  g.fillRect(0, 0, SCREEN_W, BAND_H, C_BLACK);

  const int base = 110;  // shared baseline: clock digits and the name day
  if (s.showClock && !s.night) {
    snprintf(buf, sizeof(buf), "%d:%02d", t.tm_hour, t.tm_min);
    text(g, M - 4, base, FONT_CLOCK, buf, LEFT, C_WHITE);
  } else {
    text(g, M, base, FONT_DATE, s.night ? "Noční pauza" : "", LEFT, C_WHITE);
  }

  g.fillRect(BAR_X, 22, BAR_W, base - 22 + 4, C_WHITE);
  text(g, COL_X, 50, FONT_DATE, DAYS[t.tm_wday], LEFT, C_WHITE);
  snprintf(buf, sizeof(buf), "%d. %s", t.tm_mday, MONTHS[t.tm_mon]);
  text(g, COL_X, 80, FONT_BODY, buf, LEFT, C_WHITE);
  namedayLine(g, COL_X, base, namedayFor(t.tm_mon + 1, t.tm_mday), C_WHITE);
}

// ---------------------------------------------------------------- footer
// Returns the body bottom: the strip only appears when there is something to say.
static int drawFooter(Adafruit_GFX& g, const Screen& s) {
  char buf[64];
  const char* msg = s.message[0] ? s.message : nullptr;
  if (!msg && !s.night && s.now - s.fetchedAt > 15 * 60) {
    struct tm f;
    localtime_r(&s.fetchedAt, &f);
    snprintf(buf, sizeof(buf), "Bez připojení od %d:%02d", f.tm_hour, f.tm_min);
    msg = buf;
  }
  if (!msg) return SCREEN_H - 16;
  g.fillRect(0, SCREEN_H - FOOT_H, SCREEN_W, FOOT_H, C_BLACK);
  text(g, M, SCREEN_H - 9, FONT_BODY_BOLD, msg, LEFT, C_WHITE);
  return SCREEN_H - FOOT_H - 12;
}

// ---------------------------------------------------------------- departures
static int lineBox(Adafruit_GFX& g, int x, int y, int w, int h, const BitFont& f, const char* line, int baseOff) {
  g.fillRect(x, y, w, h, C_BLACK);
  text(g, x + w / 2, y + baseOff, f, line, CENTER, C_WHITE);
  return w;
}

static void drawBoard(Adafruit_GFX& g, const Screen& s, const Board& b, int x, int y, int w, int h) {
  char buf[64];
  const BitFont& tf = fontWidth(FONT_TITLE, b.title) <= w ? FONT_TITLE : FONT_BODY_BOLD;
  fit(tf, b.title, w, buf, sizeof(buf));
  text(g, x, y + 18, tf, buf);
  g.fillRect(x, y + 28, w, 3, C_BLACK);

  int first = 0;
  while (first < b.count && realTime(b.dep[first]) < s.now - 30) first++;
  int left = b.count - first;
  int top = y + 44;
  if (!b.ok || left <= 0) {
    text(g, x, top + 30, FONT_BODY, b.ok ? "Žádné odjezdy" : "Odjezdy se nepodařilo načíst");
    return;
  }

  // The next departure, big: [67]  za 14 min ............ 20:36 +3
  const Departure& d = b.dep[first];
  const int heroH = 58;
  lineBox(g, x, top, 76, heroH, FONT_DATE, d.line, 40);
  time_t real = realTime(d);
  int mins = (int)((real - s.now) / 60);
  if (mins < 0) mins = 0;
  int tx = x + 76 + 16, base = top + heroH - 2;
  if (mins == 0) {
    text(g, tx, base - 12, FONT_DATE, "odjíždí");
  } else if (mins < 100) {
    int pw = text(g, tx, base - 14, FONT_BODY, "za");
    snprintf(buf, sizeof(buf), "%d", mins);
    int nw = text(g, tx + pw + 8, base, FONT_TEMP, buf);
    text(g, tx + pw + 8 + nw + 8, base - 14, FONT_BODY, "min");
  }
  struct tm lt;
  localtime_r(&real, &lt);
  snprintf(buf, sizeof(buf), "%d:%02d", lt.tm_hour, lt.tm_min);
  int delayW = 0;
  char delay[8] = "";
  if (d.delayMin > 0) {
    snprintf(delay, sizeof(delay), "+%d", d.delayMin);
    delayW = fontWidth(FONT_SMALL, delay) + 3;
    text(g, x + w, base - 30, FONT_SMALL, delay, RIGHT);
  }
  text(g, x + w - delayW, base - 12, FONT_TIME, buf, RIGHT);

  // The following ones in fixed timetable cells, three columns, filled row by row.
  const int cols = 3, rowH = 38, cellW = w / cols;
  int gy = top + heroH + 14;
  int rows = (y + h - gy) / rowH;
  for (int i = 0, n = 0; i < rows * cols && first + 1 + i < b.count; i++) {
    const Departure& e = b.dep[first + 1 + i];
    int cx = x + (n % cols) * cellW, cy = gy + (n / cols) * rowH;
    n++;
    lineBox(g, cx, cy, 44, 28, FONT_BODY_BOLD, e.line, 21);
    time_t r = realTime(e);
    localtime_r(&r, &lt);
    snprintf(buf, sizeof(buf), "%d:%02d", lt.tm_hour, lt.tm_min);
    int tw = text(g, cx + 52, cy + 23, FONT_TITLE, buf);
    if (e.delayMin > 0) {
      snprintf(delay, sizeof(delay), "+%d", e.delayMin);
      text(g, cx + 52 + tw + 2, cy + 10, FONT_SMALL, delay);
    }
  }
}

static void drawDepartures(Adafruit_GFX& g, const Screen& s, int bottom) {
  const int x = M, w = LEFT_R - M;
  if (s.night) {
    char buf[48];
    drawWeatherIcon(g, x + 33, BODY_TOP + 40, 66, 0, false);
    snprintf(buf, sizeof(buf), "Odjezdy znovu od %d:00", s.nightEndHour);
    text(g, x, BODY_TOP + 110, FONT_DATE, buf);
    return;
  }
  if (s.boardCount <= 0) {
    text(g, x, BODY_TOP + 30, FONT_BODY, "Žádné zastávky v nastavení");
    return;
  }
  const int gap = 22;
  int h = (bottom - BODY_TOP - gap * (s.boardCount - 1)) / s.boardCount;
  for (int i = 0; i < s.boardCount; i++)
    drawBoard(g, s, s.boards[i], x, BODY_TOP + i * (h + gap), w, h);
}

// ---------------------------------------------------------------- weather
static void drawWeather(Adafruit_GFX& g, const Screen& s, int bottom) {
  const Weather& w = s.weather;
  const int x = COL_X, cw = R - COL_X;
  if (!w.ok) {
    text(g, x, BODY_TOP + 30, FONT_BODY, "Počasí nedostupné");
    return;
  }
  char a[40], b[16];

  // Now: icon and temperature, then condition and today's range.
  snprintf(a, sizeof(a), "%d°", roundTemp(w.temp));
  text(g, R, BODY_TOP + 58, FONT_TEMP, a, RIGHT);
  drawWeatherIcon(g, x + 33, BODY_TOP + 30, 66, w.code, w.isDay);
  snprintf(b, sizeof(b), "%d° / %d°", roundTemp(w.todayMax), roundTemp(w.todayMin));
  int rw = text(g, R, BODY_TOP + 90, FONT_BODY, b, RIGHT);
  fit(FONT_BODY_BOLD, weatherText(w.code), cw - rw - 10, a, sizeof(a));
  text(g, x, BODY_TOP + 90, FONT_BODY_BOLD, a);
  int y = BODY_TOP + 100;
  g.fillRect(x, y, cw, 3, C_BLACK);

  // Today by hour: four columns.
  int colW = cw / HOURLY_SLOTS;
  for (int i = 0; i < HOURLY_SLOTS; i++) {
    const WeatherSlot& hs = w.hourly[i];
    int cx = x + colW * i + colW / 2;
    snprintf(a, sizeof(a), "%d:00", hs.hour);
    text(g, cx, y + 22, FONT_SMALL, a, CENTER);
    drawWeatherIcon(g, cx, y + 42, 30, hs.code, hs.hour >= 7 && hs.hour < 17);
    snprintf(a, sizeof(a), "%d°", roundTemp(hs.temp));
    text(g, cx, y + 74, FONT_BODY_BOLD, a, CENTER);
  }
  y += 84;
  g.drawFastHLine(x, y, cw, C_BLACK);

  // Next days as timetable rows: day, icon, max, min.
  int rowH = (bottom - y) / DAILY_SLOTS;
  if (rowH > 34) rowH = 34;
  for (int i = 0; i < DAILY_SLOTS; i++) {
    const WeatherSlot& d = w.daily[i];
    int base = y + rowH * i + rowH / 2 + 7;
    text(g, x, base, FONT_BODY_BOLD, DAYS_SHORT[d.hour % 7]);
    drawWeatherIcon(g, x + 66, base - 7, 30, d.code, true);
    snprintf(a, sizeof(a), "%d°", roundTemp(d.tempMin));
    int lw = text(g, R, base, FONT_BODY, a, RIGHT);
    snprintf(a, sizeof(a), "%d°", roundTemp(d.temp));
    text(g, R - (lw > 40 ? lw : 40) - 14, base, FONT_BODY_BOLD, a, RIGHT);
  }
}

void drawFunc(GFXcanvas1& g, const Screen& s) {
  g.fillScreen(C_WHITE);
  drawBand(g, s);
  int bottom = drawFooter(g, s);
  g.fillRect(BAR_X, BAND_H, BAR_W, bottom - BAND_H, C_BLACK);
  drawDepartures(g, s, bottom);
  drawWeather(g, s, bottom);
}
