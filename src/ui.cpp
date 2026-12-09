// Screen layout, 800x480, 1 bit.
//
//  ┌───────────────────────────────────────────────────────────────┐
//  │ ██ ██ : ██ ██  Pondělí                         ☁  -1°          │  now
//  │ (dot clock)    30. listopadu          Zataženo  0° / -3°       │
//  ├───────────────────┬───────────────────────────────────────────┤
//  │ DNES              │ Vlhká → Vozovna Komín                      │
//  │ 23:00 2:00 ...    │ [67] 20:36           [67] 20:56            │
//  │ DALŠÍ DNY         │                                            │
//  │ Út  ☁  -1° -4°    │ Autobusové nádraží → Areál Slatina         │
//  └───────────────────┴───────────────────────────────────────────┘
#include "ui.h"
#include "font.h"
#include "icons.h"
#include "weather.h"
#include "namedays.h"
#include "ui_parts.h"
#include "cat.h"
#include <stdio.h>
#include <string.h>
#include <math.h>

const char* DAYS[] = {"Neděle", "Pondělí", "Úterý", "Středa", "Čtvrtek", "Pátek", "Sobota"};
const char* DAYS_SHORT[] = {"Ne", "Po", "Út", "St", "Čt", "Pá", "So"};
const char* MONTHS[] = {"ledna", "února", "března", "dubna", "května", "června",
                               "července", "srpna", "září", "října", "listopadu", "prosince"};

// Grid
static const int M = 24;               // outer margin
static const int TOP_H = 136;          // "now" band
static const int SPLIT = SCREEN_W / 2;  // forecast | departures, half and half
static const int DEP_X = SPLIT + M;
static const int DEP_R = SCREEN_W - M;
static const int BODY_TOP = TOP_H + 20;
static const int BODY_BOTTOM = SCREEN_H - 20;  // same white space as above the clock

int text(Adafruit_GFX& g, int x, int y, const BitFont& f, const char* s, Align a, uint16_t color) {
  int w = fontWidth(f, s);
  if (a == CENTER) x -= w / 2;
  if (a == RIGHT) x -= w;
  fontDraw(g, f, x, y, s, color);
  return w;
}

// Shortens a UTF-8 string until it fits maxW.
void fit(const BitFont& f, const char* s, int maxW, char* out, size_t size) {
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

int roundTemp(float t) {
  int r = (int)lroundf(t);
  return r == 0 ? 0 : r;  // avoid "-0"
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
// "Svátek má Ondřej" ("mají" for two names); a holiday without a name is shown
// on its own. Returns the width.
int namedayLine(Adafruit_GFX& g, int x, int y, const char* name, uint16_t color, int maxW) {
  if (!name) return 0;
  char buf[64];
  if (name[0] == '*') {
    fit(FONT_BODY_BOLD, name + 1, maxW, buf, sizeof(buf));
    return text(g, x, y, FONT_BODY_BOLD, buf, LEFT, color);
  }
  const char* lead = strstr(name, " a ") ? "Svátek mají " : "Svátek má ";
  int lw = fontWidth(FONT_BODY, lead);
  if (lw + fontWidth(FONT_BODY_BOLD, name) <= maxW) {
    text(g, x, y, FONT_BODY, lead, LEFT, color);
    return lw + text(g, x + lw, y, FONT_BODY_BOLD, name, LEFT, color);
  }
  // Not enough room: just the names.
  fit(FONT_BODY_BOLD, name, maxW, buf, sizeof(buf));
  return text(g, x, y, FONT_BODY_BOLD, buf, LEFT, color);
}

static void drawTop(Adafruit_GFX& g, const Screen& s) {
  char buf[64];
  struct tm t;
  localtime_r(&s.now, &t);

  // Big dot-matrix clock; it only shrinks to make room for a warning below it.
  bool warn = s.message[0] != 0;
  const int clockY = 20;
  int cell = warn ? 10 : 13;
  int clockBottom = clockY + 7 * cell - 2;  // baseline shared by date and weather text
  int x = M;
  if (s.showClock && !s.night) {
    snprintf(buf, sizeof(buf), "%d:%02d", t.tm_hour, t.tm_min);
    x += dotClock(g, x, clockY, cell, buf) + 26;
  } else {
    clockBottom = 96;
  }
  if (warn) {
    int w = fontWidth(FONT_SMALL, s.message) + 24;
    g.fillRoundRect(M, 100, w, 26, 13, C_BLACK);
    text(g, M + 12, 118, FONT_SMALL, s.message, LEFT, C_WHITE);
  }

  // Day, date and name day right of the clock, the last line sitting on the
  // clock's bottom edge.
  snprintf(buf, sizeof(buf), "%d. %s", t.tm_mday, MONTHS[t.tm_mon]);
  // Always on the weather text's baseline, whatever the clock size.
  const int textBase = clockY + 7 * 13 - 2;
  text(g, x, textBase - 26, FONT_BODY, buf);
  text(g, x, textBase - 54, FONT_TITLE, DAYS[t.tm_wday]);
  int dateRight = x + fontWidth(FONT_BODY, buf);

  // Current weather on the right: icon and temperature on one line, condition
  // and today's range on the clock's baseline, all sharing the right edge.
  // The weather wins: the name day only gets the room it leaves.
  const Weather& w = s.weather;
  int nameRoom = DEP_R - x;
  if (w.ok) {
    snprintf(buf, sizeof(buf), "%d°", roundTemp(w.temp));
    const int weatherBase = clockY + 7 * 13 - 2;  // same baseline as the full-size clock
    int tempBase = weatherBase - 32;
    int tw = text(g, DEP_R, tempBase, FONT_TEMP, buf, RIGHT);
    drawWeatherIcon(g, DEP_R - tw - 44, tempBase - 25, 66, w.code, w.isDay);
    snprintf(buf, sizeof(buf), "%d° / %d°", roundTemp(w.todayMax), roundTemp(w.todayMin));
    int rw = text(g, DEP_R, weatherBase, FONT_BODY, buf, RIGHT);
    char cond[40];
    int room = DEP_R - rw - 12 - (dateRight + 24);
    fit(FONT_BODY_BOLD, weatherText(w.code), room, cond, sizeof(cond));
    int cw = text(g, DEP_R - rw - 12, weatherBase, FONT_BODY_BOLD, cond, RIGHT);
    nameRoom = DEP_R - rw - 12 - cw - 24 - x;
  }
  namedayLine(g, x, textBase, namedayFor(t.tm_mon + 1, t.tm_mday), C_BLACK, nameRoom);

  if (!warn && !s.night && s.now - s.fetchedAt > 15 * 60) {  // only when the data is stale
    struct tm f;
    localtime_r(&s.fetchedAt, &f);
    snprintf(buf, sizeof(buf), "bez připojení od %d:%02d", f.tm_hour, f.tm_min);
    text(g, M, 122, FONT_SMALL, buf);
  }
  g.drawFastHLine(M, TOP_H, SCREEN_W - 2 * M, C_BLACK);
}

// ---------------------------------------------------------------- forecast
// One forecast column: label, icon, temperature(s), centred on cx.
static void forecastColumn(Adafruit_GFX& g, int cx, int base, const char* label, int code, bool isDay,
                           const char* hi, const char* lo) {
  text(g, cx, base + 30, FONT_BODY, label, CENTER);
  drawWeatherIcon(g, cx, base + 68, 52, code, isDay);
  if (!lo) {
    text(g, cx, base + 124, FONT_TITLE, hi, CENTER);
    return;
  }
  // max bold, min regular, as one centred pair
  int wHi = fontWidth(FONT_BODY_BOLD, hi), wLo = fontWidth(FONT_BODY, lo), gap = 7;
  int x = cx - (wHi + gap + wLo) / 2;
  text(g, x, base + 124, FONT_BODY_BOLD, hi);
  text(g, x + wHi + gap, base + 124, FONT_BODY, lo);
}

static void drawForecast(Adafruit_GFX& g, const Screen& s) {
  const Weather& w = s.weather;
  if (!w.ok) {
    text(g, M, BODY_TOP + 24, FONT_BODY, "Počasí nedostupné");
    return;
  }
  char a[16], b[16];
  const int L = M, R = SPLIT - M;
  int colW = (R - L) / HOURLY_SLOTS;

  // Two identical blocks: today by hour on top, next days below, the lower one
  // ending on the bottom margin.
  int y = BODY_TOP + 14;
  text(g, L, y, FONT_SMALL, "DNES");
  for (int i = 0; i < HOURLY_SLOTS; i++) {
    const WeatherSlot& h = w.hourly[i];
    snprintf(a, sizeof(a), "%d:00", h.hour);
    snprintf(b, sizeof(b), "%d°", roundTemp(h.temp));
    forecastColumn(g, L + colW * i + colW / 2, y, a, h.code, h.hour >= 7 && h.hour < 17, b, nullptr);
  }

  y = BODY_BOTTOM - 2 - 124;
  text(g, L, y, FONT_SMALL, "DALŠÍ DNY");
  int dayW = (R - L) / DAILY_SLOTS;
  for (int i = 0; i < DAILY_SLOTS; i++) {
    const WeatherSlot& d = w.daily[i];
    snprintf(a, sizeof(a), "%d°", roundTemp(d.temp));
    snprintf(b, sizeof(b), "%d°", roundTemp(d.tempMin));
    forecastColumn(g, L + dayW * i + dayW / 2, y, DAYS_SHORT[d.hour % 7], d.code, true, a, b);
  }
}

// ---------------------------------------------------------------- departures
time_t realTime(const Departure& d) {
  return d.scheduled + (d.delayMin > 0 ? d.delayMin * 60 : 0);
}

// One departure: [67] 20:36 ⁺³   (the time already includes the delay)
static void departureCell(Adafruit_GFX& g, const Departure& d, int x, int y) {
  char buf[16];
  const int badgeW = 50, badgeH = 34;
  g.fillRoundRect(x, y, badgeW, badgeH, 8, C_BLACK);
  text(g, x + badgeW / 2, y + 25, FONT_TITLE, d.line, CENTER, C_WHITE);

  time_t real = realTime(d);
  struct tm lt;
  localtime_r(&real, &lt);
  snprintf(buf, sizeof(buf), "%d:%02d", lt.tm_hour, lt.tm_min);
  int tw = text(g, x + badgeW + 12, y + 29, FONT_TIME, buf);
  if (d.delayMin > 0) {
    snprintf(buf, sizeof(buf), "+%d", d.delayMin);
    text(g, x + badgeW + 12 + tw + 3, y + 11, FONT_SMALL, buf);
  }
}

static void drawBoard(Adafruit_GFX& g, const Screen& s, const Board& b, int x, int y, int w, int h) {
  char title[64];
  const BitFont& tf = fontWidth(FONT_TITLE, b.title) <= w ? FONT_TITLE : FONT_BODY_BOLD;  // long stop names
  fit(tf, b.title, w, title, sizeof(title));
  text(g, x, y + 16, tf, title);

  // Departures that left since the download (clock-only redraws) are skipped.
  int first = 0;
  while (first < b.count && realTime(b.dep[first]) < s.now - 30) first++;
  int left = b.count - first;
  int top = y + 28;
  if (!b.ok || left <= 0) {
    text(g, x, top + 26, FONT_BODY, b.ok ? "Žádné odjezdy" : "Odjezdy se nepodařilo načíst");
    return;
  }

  // Two columns, filled top to bottom like a timetable. Rows are spread so a
  // full board ends exactly on the bottom margin.
  const int minRowH = 42, maxRowH = 52, gap = 16, cellH = 34;
  int colW = (w - gap) / 2;
  int rowsFit = (y + h - top - cellH) / minRowH + 1;
  if (rowsFit < 1) rowsFit = 1;
  int rowH = rowsFit > 1 ? (y + h - top - cellH) / (rowsFit - 1) : minRowH;
  if (rowH > maxRowH) rowH = maxRowH;
  int shown = left < rowsFit * 2 ? left : rowsFit * 2;
  int rows = (shown + 1) / 2;
  for (int i = 0; i < shown; i++) {
    int col = i / rows, row = i % rows;
    departureCell(g, b.dep[first + i], x + col * (colW + gap), top + row * rowH);
  }
}

static void drawClassic(GFXcanvas1& g, const Screen& s) {
  g.fillScreen(C_WHITE);
  drawTop(g, s);
  drawForecast(g, s);
  g.drawFastVLine(SPLIT, BODY_TOP, BODY_BOTTOM - BODY_TOP, C_BLACK);

  const int x = DEP_X, w = DEP_R - DEP_X, top = BODY_TOP, bottom = BODY_BOTTOM, gap = 20;
  int cy = (top + bottom) / 2;
  if (s.night) {
    char buf[48];
    // Cat and two lines, centred as one block in the departures area.
    const int catH = sleepingCatHeight(2), blockH = catH + 36 + 28;
    int by = cy - blockH / 2;
    drawSleepingCat(g, x + (w - sleepingCatWidth(2)) / 2, by, 2);
    text(g, x + w / 2, by + catH + 36, FONT_DATE, "Displej spinká", CENTER);
    snprintf(buf, sizeof(buf), "odjezdy znovu od %d:00", s.nightEndHour);
    text(g, x + w / 2, by + catH + 64, FONT_BODY, buf, CENTER);
  } else if (s.boardCount > 0) {
    int h = (bottom - top - gap * (s.boardCount - 1)) / s.boardCount;
    for (int i = 0; i < s.boardCount; i++) {
      int by = top + i * (h + gap);
      if (i > 0) g.drawFastHLine(x, by - gap / 2 - 2, w, C_BLACK);
      drawBoard(g, s, s.boards[i], x, by, w, h);
    }
  } else {
    text(g, x + w / 2, cy, FONT_BODY, "Žádné zastávky v nastavení", CENTER);
  }
}

void drawScreen(GFXcanvas1& g, const Screen& s) {
  if (s.look == LOOK_WIDGETS) drawWidgets(g, s);
  else if (s.look == LOOK_CLOCK) drawClockLook(g, s);
  else drawClassic(g, s);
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
  g.drawFastHLine(M, 80, SCREEN_W - 2 * M, C_BLACK);
  int y = 124;
  for (int i = 0; i < n && i < 10; i++, y += 34) {
    text(g, M, y, FONT_BODY, labels[i]);
    text(g, 300, y, FONT_BODY_BOLD, values[i]);
  }
}
