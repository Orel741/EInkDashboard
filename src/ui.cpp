// Screen layout, 800x480, 1 bit. No rules or boxes: groups are separated by
// whitespace, and the forecast sits on a light dotted "card".
//
//   ██ ██ : ██ ██                                     Pondělí
//   (big dot-matrix clock)                       30. listopadu
//
//   ░░░░░░░░░░░░░░░░░░   Vlhká → Vozovna Komín
//   ░ ☁         -1° ░   [67] 20:36     [67] 20:56
//   ░ Slabý déšť 0°/-3° ░
//   ░ 23  2  5  8       ░   Autobusové nádraží → Areál Slatina
//   ░ Út ☁   -1° -4°    ░   [77] 20:34     [77] 21:23 +4
//   ░░░░░░░░░░░░░░░░░░
#include "ui.h"
#include "font.h"
#include "icons.h"
#include "weather.h"
#include <stdio.h>
#include <string.h>
#include <math.h>

static const char* DAYS[] = {"Neděle", "Pondělí", "Úterý", "Středa", "Čtvrtek", "Pátek", "Sobota"};
static const char* DAYS_SHORT[] = {"Ne", "Po", "Út", "St", "Čt", "Pá", "So"};
static const char* MONTHS[] = {"ledna", "února", "března", "dubna", "května", "června",
                               "července", "srpna", "září", "října", "listopadu", "prosince"};

// Grid
static const int M = 24;               // outer margin
static const int BODY_TOP = 140;       // below the clock
static const int BODY_BOTTOM = SCREEN_H - 16;
static const int CARD_X = 16, CARD_W = 258, CARD_PAD = 16;
static const int DEP_X = CARD_X + CARD_W + 30;
static const int DEP_R = SCREEN_W - M;

enum Align { LEFT, CENTER, RIGHT };

static int text(Adafruit_GFX& g, int x, int y, const BitFont& f, const char* s, Align a = LEFT,
                uint16_t color = C_BLACK) {
  int w = fontWidth(f, s);
  if (a == CENTER) x -= w / 2;
  if (a == RIGHT) x -= w;
  fontDraw(g, f, x, y, s, color);
  return w;
}

// Shortens a UTF-8 string until it fits maxW.
static void fit(const BitFont& f, const char* s, int maxW, char* out, size_t size) {
  strncpy(out, s, size - 1);
  out[size - 1] = 0;
  if (fontWidth(f, out) <= maxW) return;
  size_t len = strlen(out);
  while (len > 0) {
    do { len--; } while (len > 0 && (out[len] & 0xC0) == 0x80);  // one UTF-8 char back
    while (len > 0 && out[len - 1] == ' ') len--;
    if (len + 4 >= size) continue;
    memcpy(out + len, "\xE2\x80\xA6", 4);  // …
    if (fontWidth(f, out) <= maxW) return;
  }
}

static int roundTemp(float t) {
  int r = (int)lroundf(t);
  return r == 0 ? 0 : r;  // avoid "-0"
}

// Light grey for a 1-bit panel: one black dot in every 4x4 block, offset on
// alternate rows (about 6 % ink), clipped to a rounded rectangle. Applied after
// the card's content is drawn, and kept 2 px away from it, so text and icons
// sit on a clean white halo instead of the dots.
static void shade(GFXcanvas1& g, int x, int y, int w, int h, int r) {
  for (int yy = y + 1; yy < y + h; yy += 4) {
    int phase = ((yy - y) / 4) % 2 ? 2 : 0;
    for (int xx = x + phase; xx < x + w; xx += 4) {
      int cx = xx < x + r ? x + r : (xx >= x + w - r ? x + w - r - 1 : xx);
      int cy = yy < y + r ? y + r : (yy >= y + h - r ? y + h - r - 1 : yy);
      int dx = xx - cx, dy = yy - cy;
      if (dx * dx + dy * dy > r * r) continue;
      bool clear = true;
      for (int ny = yy - 2; ny <= yy + 2 && clear; ny++)
        for (int nx = xx - 2; nx <= xx + 2; nx++)
          if (!g.getPixel(nx, ny)) { clear = false; break; }  // 0 = black
      if (clear) g.drawPixel(xx, yy, C_BLACK);
    }
  }
}

// ---------------------------------------------------------------- dot-matrix clock
static const uint8_t DOT_DIGITS[10][7] = {
    {0x0E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E}, {0x04, 0x0C, 0x04, 0x04, 0x04, 0x04, 0x0E},
    {0x0E, 0x11, 0x01, 0x02, 0x04, 0x08, 0x1F}, {0x1F, 0x02, 0x04, 0x02, 0x01, 0x11, 0x0E},
    {0x02, 0x06, 0x0A, 0x12, 0x1F, 0x02, 0x02}, {0x1F, 0x10, 0x1E, 0x01, 0x01, 0x11, 0x0E},
    {0x06, 0x08, 0x10, 0x1E, 0x11, 0x11, 0x0E}, {0x1F, 0x01, 0x02, 0x04, 0x08, 0x08, 0x08},
    {0x0E, 0x11, 0x11, 0x0E, 0x11, 0x11, 0x0E}, {0x0E, 0x11, 0x11, 0x0F, 0x01, 0x02, 0x0C},
};

// Draws "HH:MM" as 5x7 dots of `cell` px. Returns the width.
static int dotClock(Adafruit_GFX& g, int x, int y, int cell, const char* s) {
  int dot = cell - 2, x0 = x;
  for (const char* p = s; *p; p++) {
    if (*p == ':') {
      g.fillRect(x, y + cell * 2, dot, dot, C_BLACK);
      g.fillRect(x, y + cell * 4, dot, dot, C_BLACK);
      x += cell * 2;
      continue;
    }
    if (*p < '0' || *p > '9') continue;
    const uint8_t* rows = DOT_DIGITS[*p - '0'];
    for (int r = 0; r < 7; r++)
      for (int c = 0; c < 5; c++)
        if (rows[r] & (0x10 >> c)) g.fillRect(x + c * cell, y + r * cell, dot, dot, C_BLACK);
    x += cell * 6;
  }
  return x - x0 - cell;
}

// ---------------------------------------------------------------- top band
static void drawTop(Adafruit_GFX& g, const Screen& s) {
  char buf[64];
  struct tm t;
  localtime_r(&s.now, &t);

  // The clock gets the whole band; it only shrinks to make room for a warning.
  bool warn = s.message[0] != 0;
  if (s.showClock && !s.night) {
    snprintf(buf, sizeof(buf), "%d:%02d", t.tm_hour, t.tm_min);
    dotClock(g, M, 24, warn ? 9 : 13, buf);
  }
  if (warn) {
    int w = fontWidth(FONT_SMALL, s.message) + 24;
    g.fillRoundRect(M, 98, w, 28, 14, C_BLACK);
    text(g, M + 12, 117, FONT_SMALL, s.message, LEFT, C_WHITE);
  }

  text(g, DEP_R, 62, FONT_DATE, DAYS[t.tm_wday], RIGHT);
  snprintf(buf, sizeof(buf), "%d. %s", t.tm_mday, MONTHS[t.tm_mon]);
  text(g, DEP_R, 96, FONT_BODY, buf, RIGHT);
  if (!s.night && s.now - s.fetchedAt > 15 * 60) {  // only when the data is stale
    struct tm f;
    localtime_r(&s.fetchedAt, &f);
    snprintf(buf, sizeof(buf), "bez připojení od %d:%02d", f.tm_hour, f.tm_min);
    text(g, DEP_R, 122, FONT_SMALL, buf, RIGHT);
  }
}

// ---------------------------------------------------------------- weather card
static void drawWeather(GFXcanvas1& g, const Screen& s) {
  const Weather& w = s.weather;
  const int top = BODY_TOP, h = BODY_BOTTOM - BODY_TOP;
  const int L = CARD_X + CARD_PAD, R = CARD_X + CARD_W - CARD_PAD;
  if (!w.ok) {
    text(g, (L + R) / 2, top + h / 2, FONT_BODY, "Počasí nedostupné", CENTER);
    shade(g, CARD_X, top, CARD_W, h, 16);
    return;
  }
  char buf[48];

  // Now: icon and temperature on one line, condition and today's range below.
  drawWeatherIcon(g, L + 34, top + 50, 68, w.code, w.isDay);
  snprintf(buf, sizeof(buf), "%d°", roundTemp(w.temp));
  text(g, R, top + 76, FONT_TEMP, buf, RIGHT);
  int y = top + 114;
  char cond[40];
  snprintf(buf, sizeof(buf), "%d°/%d°", roundTemp(w.todayMax), roundTemp(w.todayMin));
  int rw = text(g, R, y, FONT_BODY, buf, RIGHT);
  fit(FONT_BODY_BOLD, weatherText(w.code), R - L - rw - 10, cond, sizeof(cond));
  text(g, L, y, FONT_BODY_BOLD, cond);

  // Today, every 3 hours.
  y += 26;
  int colW = (R - L) / HOURLY_SLOTS;
  for (int i = 0; i < HOURLY_SLOTS; i++) {
    const WeatherSlot& hs = w.hourly[i];
    int cx = L + colW * i + colW / 2;
    snprintf(buf, sizeof(buf), "%d:00", hs.hour);
    text(g, cx, y + 16, FONT_SMALL, buf, CENTER);
    drawWeatherIcon(g, cx, y + 40, 30, hs.code, hs.hour >= 7 && hs.hour < 17);
    snprintf(buf, sizeof(buf), "%d°", roundTemp(hs.temp));
    text(g, cx, y + 76, FONT_BODY_BOLD, buf, CENTER);
  }

  // Next days.
  y += 92;
  for (int i = 0; i < DAILY_SLOTS; i++) {
    const WeatherSlot& d = w.daily[i];
    int base = y + 22 + i * 32;
    text(g, L, base, FONT_BODY_BOLD, DAYS_SHORT[d.hour % 7]);
    drawWeatherIcon(g, L + 62, base - 7, 28, d.code, true);
    snprintf(buf, sizeof(buf), "%d°", roundTemp(d.tempMin));
    int wMin = text(g, R, base, FONT_BODY, buf, RIGHT);
    snprintf(buf, sizeof(buf), "%d°", roundTemp(d.temp));
    text(g, R - wMin - 12, base, FONT_BODY_BOLD, buf, RIGHT);
  }
  shade(g, CARD_X, top, CARD_W, h, 16);
}

// ---------------------------------------------------------------- departures
static time_t realTime(const Departure& d) {
  return d.scheduled + (d.delayMin > 0 ? d.delayMin * 60 : 0);
}

// One departure: [67] 20:36 ⁺³   (time already includes the delay)
static void departureCell(Adafruit_GFX& g, const Departure& d, int x, int y) {
  char buf[16];
  const int badgeW = 54, badgeH = 38;
  g.fillRoundRect(x, y, badgeW, badgeH, 10, C_BLACK);
  text(g, x + badgeW / 2, y + 27, FONT_TITLE, d.line, CENTER, C_WHITE);

  time_t real = realTime(d);
  struct tm lt;
  localtime_r(&real, &lt);
  snprintf(buf, sizeof(buf), "%d:%02d", lt.tm_hour, lt.tm_min);
  int tw = text(g, x + badgeW + 14, y + 32, FONT_TIME, buf);
  if (d.delayMin > 0) {
    snprintf(buf, sizeof(buf), "+%d", d.delayMin);
    text(g, x + badgeW + 14 + tw + 4, y + 13, FONT_SMALL, buf);
  }
}

static void drawBoard(Adafruit_GFX& g, const Screen& s, const Board& b, int x, int y, int w, int h) {
  char title[64];
  fit(FONT_TITLE, b.title, w, title, sizeof(title));
  text(g, x, y + 18, FONT_TITLE, title);

  // Departures that left since the download (clock-only redraws) are skipped.
  int first = 0;
  while (first < b.count && realTime(b.dep[first]) < s.now - 30) first++;
  int left = b.count - first;
  int top = y + 36;
  if (!b.ok || left <= 0) {
    text(g, x, top + 26, FONT_BODY, b.ok ? "Žádné odjezdy" : "Odjezdy se nepodařilo načíst");
    return;
  }

  // Two columns, filled top to bottom like a timetable.
  const int rowH = 52, cellH = 38;
  int colW = w / 2;
  int rowsFit = (y + h - top - cellH) / rowH + 1;
  if (rowsFit < 1) rowsFit = 1;
  int shown = left < rowsFit * 2 ? left : rowsFit * 2;
  int rows = (shown + 1) / 2;
  for (int i = 0; i < shown; i++) {
    int col = i / rows, row = i % rows;
    departureCell(g, b.dep[first + i], x + col * colW, top + row * rowH);
  }
}

void drawScreen(GFXcanvas1& g, const Screen& s) {
  g.fillScreen(C_WHITE);
  drawTop(g, s);
  drawWeather(g, s);

  const int x = DEP_X, w = DEP_R - DEP_X, top = BODY_TOP, bottom = BODY_BOTTOM, gap = 30;
  int cy = (top + bottom) / 2;
  if (s.night) {
    char buf[48];
    drawWeatherIcon(g, x + w / 2, cy - 50, 64, 0, false);
    text(g, x + w / 2, cy + 20, FONT_TITLE, "Noční pauza", CENTER);
    snprintf(buf, sizeof(buf), "odjezdy znovu od %d:00", s.nightEndHour);
    text(g, x + w / 2, cy + 48, FONT_BODY, buf, CENTER);
  } else if (s.boardCount > 0) {
    int h = (bottom - top - gap * (s.boardCount - 1)) / s.boardCount;
    for (int i = 0; i < s.boardCount; i++) drawBoard(g, s, s.boards[i], x, top + i * (h + gap), w, h);
  } else {
    text(g, x + w / 2, cy, FONT_BODY, "Žádné zastávky v nastavení", CENTER);
  }
}

void drawNotice(Adafruit_GFX& g, const char* title, const char* const* lines, int n) {
  g.fillScreen(C_WHITE);
  int y = 150;
  text(g, SCREEN_W / 2, y, FONT_DATE, title, CENTER);
  y += 56;
  for (int i = 0; i < n && i < 8; i++, y += 34) text(g, SCREEN_W / 2, y, FONT_BODY, lines[i], CENTER);
}

void drawInfo(Adafruit_GFX& g, const char* title, const char* const* labels, const char* const* values, int n) {
  g.fillScreen(C_WHITE);
  text(g, M, 60, FONT_DATE, title);
  int y = 124;
  for (int i = 0; i < n && i < 10; i++, y += 34) {
    text(g, M, y, FONT_BODY, labels[i]);
    text(g, 300, y, FONT_BODY_BOLD, values[i]);
  }
}
