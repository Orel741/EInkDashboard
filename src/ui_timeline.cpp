// "Časová osa" look: departures drawn on a time axis from now onwards, so gaps
// and bunches are visible at a glance; big clock and today on top, forecast
// strip at the bottom.
//
//  ┌──────────────────────────────────────────────────────────────┐
//  │ 20:18 (112 px)   Pondělí 30. listopadu         ☁ -1°          │
//  │                  Svátek má Ondřej              Zataženo 0°/-3°│
//  ├──────────────────────────────────────────────────────────────┤
//  │ Vlhká → Hlavní nádraží                    8 za 2 min · 20:20  │
//  │    [49]  [9]          [67]                                   │
//  │ [8] [21]   [8][33]  [9]  [31] [49]                           │
//  │ ─┴───┴──┴────┴──┴─────┴───┴───┴────────────────────────────── │
//  │ teď      20:30          20:40           20:50                │
//  ├──────────────────────────────────────────────────────────────┤
//  │ 23:00  2:00  5:00  8:00 │ Út   St   Čt   Pá                   │
//  └──────────────────────────────────────────────────────────────┘
#include "ui.h"
#include "ui_parts.h"
#include "namedays.h"
#include "weather.h"
#include <stdio.h>
#include <string.h>

static const int M = 24;
static const int R = SCREEN_W - M;
static const int TOP_H = 128;
static const int FORECAST_Y = 368;  // top rule of the forecast strip

static void hhmm(time_t t, char* buf, size_t n) {
  struct tm lt;
  localtime_r(&t, &lt);
  snprintf(buf, n, "%d:%02d", lt.tm_hour, lt.tm_min);
}

// ---------------------------------------------------------------- top
static void drawTop(Adafruit_GFX& g, const Screen& s) {
  char buf[64];
  struct tm t;
  localtime_r(&s.now, &t);
  const int base = 106;
  int x = M;
  if (s.showClock && !s.night) {
    snprintf(buf, sizeof(buf), "%d:%02d", t.tm_hour, t.tm_min);
    text(g, M - 4, base, FONT_CLOCK, buf);
  }
  x = M + 290;  // fixed, so the date never moves when the clock width changes

  text(g, x, base - 60, FONT_DATE, DAYS[t.tm_wday]);
  snprintf(buf, sizeof(buf), "%d. %s", t.tm_mday, MONTHS[t.tm_mon]);
  text(g, x, base - 32, FONT_BODY, buf);
  const char* msg = s.message[0] ? s.message : nullptr;
  if (!msg && !s.night && s.now - s.fetchedAt > 15 * 60) {
    struct tm f;
    localtime_r(&s.fetchedAt, &f);
    snprintf(buf, sizeof(buf), "Bez připojení od %d:%02d", f.tm_hour, f.tm_min);
    msg = buf;
  }
  if (msg) {
    char m[64];
    fit(FONT_SMALL, msg, 250, m, sizeof(m));
    g.fillRect(x - 6, base - 18, fontWidth(FONT_SMALL, m) + 12, 24, C_BLACK);
    text(g, x, base, FONT_SMALL, m, LEFT, C_WHITE);
  } else {
    namedayLine(g, x, base, namedayFor(t.tm_mon + 1, t.tm_mday));
  }

  // Weather now, right aligned.
  const Weather& w = s.weather;
  if (w.ok) {
    snprintf(buf, sizeof(buf), "%d°", roundTemp(w.temp));
    int tw = text(g, R, base - 34, FONT_TEMP, buf, RIGHT);
    drawWeatherIcon(g, R - tw - 36, base - 60, 52, w.code, w.isDay);
    snprintf(buf, sizeof(buf), "%d° / %d°", roundTemp(w.todayMax), roundTemp(w.todayMin));
    int rw = text(g, R, base, FONT_BODY, buf, RIGHT);
    char cond[40];
    fit(FONT_BODY_BOLD, weatherText(w.code), 150, cond, sizeof(cond));
    text(g, R - rw - 10, base, FONT_BODY_BOLD, cond, RIGHT);
  }
  g.fillRect(0, TOP_H, SCREEN_W, 3, C_BLACK);
}

// ---------------------------------------------------------------- timeline
static const int BADGE_W = 50, BADGE_H = 34, LEVEL_H = 40;

static void drawTimeline(Adafruit_GFX& g, const Screen& s, const Board& b, int y, int h) {
  char buf[64];
  // Title left, next departure right: "8 za 2 min · 20:20"
  int first = 0;
  while (first < b.count && realTime(b.dep[first]) < s.now - 30) first++;
  const BitFont& tf = fontWidth(FONT_TITLE, b.title) <= 400 ? FONT_TITLE : FONT_BODY_BOLD;
  fit(tf, b.title, 400, buf, sizeof(buf));
  text(g, M, y + 22, tf, buf);
  if (!b.ok || first >= b.count) {
    text(g, R, y + 22, FONT_BODY, b.ok ? "Žádné odjezdy" : "Odjezdy se nepodařilo načíst", RIGHT);
    return;
  }
  const Departure& next = b.dep[first];
  time_t nt = realTime(next);
  int mins = (int)((nt - s.now) / 60);
  if (mins < 0) mins = 0;
  char at[8];
  hhmm(nt, at, sizeof(at));
  if (mins == 0) snprintf(buf, sizeof(buf), "odjíždí · %s", at);
  else snprintf(buf, sizeof(buf), "za %d min · %s", mins, at);
  int rx = R - text(g, R, y + 24, FONT_TITLE, buf, RIGHT) - 10;
  int lw = fontWidth(FONT_TITLE, next.line) + 16;
  g.fillRect(rx - lw, y + 2, lw, 28, C_BLACK);
  text(g, rx - lw / 2, y + 24, FONT_TITLE, next.line, CENTER, C_WHITE);

  // Axis: from now to the last departure, 30–90 min, whole 10 minutes.
  time_t last = realTime(b.dep[b.count - 1]);
  int span = (int)((last - s.now) / 60) + 4;
  span = (span + 9) / 10 * 10;
  if (span < 30) span = 30;
  if (span > 90) span = 90;
  const int ax0 = M + BADGE_W / 2, ax1 = R - BADGE_W / 2;
  const int axisY = y + h - 24;
  float pxMin = (float)(ax1 - ax0) / span;
  g.fillRect(M, axisY, R - M, 3, C_BLACK);

  // Tick labels on whole 10 minutes.
  text(g, ax0, axisY + 22, FONT_SMALL, "teď", CENTER);
  struct tm lt;
  localtime_r(&s.now, &lt);
  int firstTick = 10 - lt.tm_min % 10;
  for (int m = firstTick; m <= span; m += 10) {
    int tx = ax0 + (int)(m * pxMin);
    if (tx - ax0 < 50 || tx > ax1) continue;
    g.fillRect(tx - 1, axisY - 6, 3, 9, C_BLACK);
    time_t tt = s.now + m * 60;
    hhmm(tt, buf, sizeof(buf));
    buf[strlen(buf) - 1] = '0';  // whole ten minutes
    text(g, tx, axisY + 22, FONT_SMALL, buf, CENTER);
  }

  // Badges on stacked levels, so departures close together don't overlap.
  int levels = (axisY - 10 - BADGE_H - (y + 34)) / LEVEL_H + 1;
  if (levels < 1) levels = 1;
  if (levels > 4) levels = 4;
  int edge[4];
  for (int i = 0; i < 4; i++) edge[i] = -1000;
  for (int i = first; i < b.count; i++) {
    const Departure& d = b.dep[i];
    int m10 = (int)((realTime(d) - s.now) / 6);  // tenths of a minute
    if (m10 < 0) m10 = 0;
    if (m10 > span * 10) break;
    int cx = ax0 + (int)(m10 * pxMin / 10);
    int bx = cx - BADGE_W / 2;
    int lv = 0;
    while (lv < levels && edge[lv] > bx - 4) lv++;
    if (lv == levels) continue;  // no room: the title already names the next one
    edge[lv] = bx + BADGE_W;
    int by = axisY - 10 - BADGE_H - lv * LEVEL_H;
    g.fillRect(cx - 1, by + BADGE_H, 2, axisY - by - BADGE_H, C_BLACK);
    if (i == first) {
      g.fillRect(bx, by, BADGE_W, BADGE_H, C_BLACK);
      text(g, cx, by + 26, FONT_TITLE, d.line, CENTER, C_WHITE);
    } else {
      g.fillRect(bx, by, BADGE_W, BADGE_H, C_BLACK);
      g.fillRect(bx + 3, by + 3, BADGE_W - 6, BADGE_H - 6, C_WHITE);
      text(g, cx, by + 26, FONT_TITLE, d.line, CENTER);
    }
    if (d.delayMin > 0) {
      snprintf(buf, sizeof(buf), "+%d", d.delayMin);
      text(g, bx + BADGE_W + 1, by + 10, FONT_SMALL, buf);
    }
  }
}

static void drawDepartures(Adafruit_GFX& g, const Screen& s) {
  const int top = TOP_H + 14, bottom = FORECAST_Y - 12;
  if (s.night) {
    char buf[48];
    drawWeatherIcon(g, M + 30, (top + bottom) / 2, 52, 0, false);
    snprintf(buf, sizeof(buf), "Noční pauza, odjezdy znovu od %d:00", s.nightEndHour);
    text(g, M + 76, (top + bottom) / 2 + 10, FONT_TITLE, buf);
    return;
  }
  if (s.boardCount <= 0) {
    text(g, M, top + 40, FONT_BODY, "Žádné zastávky v nastavení");
    return;
  }
  int n = s.boardCount > 2 ? 2 : s.boardCount;
  const int gap = 12;
  int h = (bottom - top - gap * (n - 1)) / n;
  for (int i = 0; i < n; i++) {
    int y = top + i * (h + gap);
    if (i > 0) g.drawFastHLine(M, y - gap / 2 - 1, R - M, C_BLACK);
    drawTimeline(g, s, s.boards[i], y, h);
  }
}

// ---------------------------------------------------------------- forecast strip
static void drawForecast(Adafruit_GFX& g, const Screen& s) {
  const Weather& w = s.weather;
  g.fillRect(0, FORECAST_Y, SCREEN_W, 3, C_BLACK);
  if (!w.ok) {
    text(g, M, FORECAST_Y + 40, FONT_BODY, "Počasí nedostupné");
    return;
  }
  char a[16], b[16];
  const int slots = HOURLY_SLOTS + DAILY_SLOTS;
  int colW = (R - M) / slots;
  int y = FORECAST_Y + 3;
  for (int i = 0; i < slots; i++) {
    int cx = M + colW * i + colW / 2;
    if (i < HOURLY_SLOTS) {
      const WeatherSlot& h = w.hourly[i];
      snprintf(a, sizeof(a), "%d:00", h.hour);
      text(g, cx, y + 22, FONT_BODY, a, CENTER);
      drawWeatherIcon(g, cx, y + 52, 40, h.code, h.hour >= 7 && h.hour < 17);
      snprintf(a, sizeof(a), "%d°", roundTemp(h.temp));
      text(g, cx, y + 96, FONT_TITLE, a, CENTER);
    } else {
      const WeatherSlot& d = w.daily[i - HOURLY_SLOTS];
      text(g, cx, y + 22, FONT_BODY_BOLD, DAYS_SHORT[d.hour % 7], CENTER);
      drawWeatherIcon(g, cx, y + 52, 40, d.code, true);
      snprintf(a, sizeof(a), "%d°", roundTemp(d.temp));
      snprintf(b, sizeof(b), "%d°", roundTemp(d.tempMin));
      int wa = fontWidth(FONT_TITLE, a), wb = fontWidth(FONT_BODY, b);
      int x = cx - (wa + 6 + wb) / 2;
      text(g, x, y + 96, FONT_TITLE, a);
      text(g, x + wa + 6, y + 96, FONT_BODY, b);
    }
  }
  int sx = M + colW * HOURLY_SLOTS;
  g.fillRect(sx - 1, y + 10, 3, SCREEN_H - y - 20, C_BLACK);
}

void drawTimelineLook(GFXcanvas1& g, const Screen& s) {
  g.fillScreen(C_WHITE);
  drawTop(g, s);
  drawDepartures(g, s);
  drawForecast(g, s);
}
