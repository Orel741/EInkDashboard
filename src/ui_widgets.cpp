// "Widgety" look: the screen as a grid of rounded widgets, like a phone home
// screen. Black tiles answer "what is it now" (time, weather now), outlined
// tiles hold lists (departures, forecast).
//
//  ┌────────────┐ ┌──────────────────────────────┐
//  │ PONDĚLÍ    │ │ Vlhká → Hlavní nádraží        │
//  │ 20:18      │ │ [8] za 2 min   [49] 20:22 …   │
//  │ 30. listop.│ │                               │
//  └────────────┘ └──────────────────────────────┘
//  ┌────────────┐ ┌──────────────────────────────┐
//  │ Brno  ☁    │ │ 23:00 2:00 … │ Út St Čt Pá    │
//  │ -1°        │ │              │                │
//  └────────────┘ └──────────────────────────────┘
#include "ui.h"
#include "ui_parts.h"
#include "cat.h"
#include "namedays.h"
#include "weather.h"
#include <stdio.h>
#include <string.h>

static const int OUT = 14;   // screen margin
static const int GAP = 12;   // between widgets
int widgetRadius = 20;       // corner radius, 0 = square corners
#define RAD widgetRadius
static const int PAD = 16;   // inside a widget
// Left column: two square widgets. Right: the rest of the width.
static const int ROW1_H = (SCREEN_H - 2 * OUT - GAP) / 2;
static const int ROW2_Y = OUT + ROW1_H + GAP;
static const int ROW2_H = SCREEN_H - OUT - ROW2_Y;
static const int LEFT_W = ROW1_H;
static const int RIGHT_X = OUT + LEFT_W + GAP;
static const int RIGHT_W = SCREEN_W - OUT - RIGHT_X;
static const int HALF_W = (RIGHT_W - GAP) / 2;

struct Tile {
  int x, y, w, h;
};

static Tile tile(int col, int span, int y, int h) {
  if (col == 0) return {OUT, y, LEFT_W, h};
  if (span == 2) return {RIGHT_X, y, RIGHT_W, h};
  return {col == 1 ? RIGHT_X : SCREEN_W - OUT - HALF_W, y, HALF_W, h};
}

static void darkTile(Adafruit_GFX& g, const Tile& t) { g.fillRoundRect(t.x, t.y, t.w, t.h, RAD, C_BLACK); }

static void lightTile(Adafruit_GFX& g, const Tile& t) {
  g.fillRoundRect(t.x, t.y, t.w, t.h, RAD, C_BLACK);
  g.fillRoundRect(t.x + 3, t.y + 3, t.w - 6, t.h - 6, RAD > 3 ? RAD - 3 : 0, C_WHITE);
}

// Widget heading, small and bold, top-left.
static void heading(Adafruit_GFX& g, const Tile& t, const char* s, uint16_t color) {
  char buf[64];
  fit(FONT_BODY_BOLD, s, t.w - 2 * PAD, buf, sizeof(buf));
  text(g, t.x + PAD, t.y + PAD + 16, FONT_BODY_BOLD, buf, LEFT, color);
}

static void lineBadge(Adafruit_GFX& g, int x, int y, int w, int h, int r, const BitFont& f, const char* line,
                      int base) {
  g.fillRoundRect(x, y, w, h, r, C_BLACK);
  text(g, x + w / 2, y + base, f, line, CENTER, C_WHITE);
}

static void hhmm(time_t t, char* buf, size_t n) {
  struct tm lt;
  localtime_r(&t, &lt);
  snprintf(buf, n, "%d:%02d", lt.tm_hour, lt.tm_min);
}

// ---------------------------------------------------------------- clock widget
static void namesOnly(Adafruit_GFX& g, int x, int y, const char* name, int maxW) {
  if (!name) return;
  char buf[64];
  fit(FONT_BODY_BOLD, name[0] == '*' ? name + 1 : name, maxW, buf, sizeof(buf));
  text(g, x, y, FONT_BODY_BOLD, buf, LEFT, C_WHITE);
}

static void clockWidget(Adafruit_GFX& g, const Screen& s, const Tile& t) {
  char buf[64];
  struct tm lt;
  localtime_r(&s.now, &lt);
  darkTile(g, t);
  int x = t.x + PAD + 2;
  text(g, x, t.y + PAD + 18, FONT_BODY_BOLD, DAYS[lt.tm_wday], LEFT, C_WHITE);
  snprintf(buf, sizeof(buf), "%d. %s", lt.tm_mday, MONTHS[lt.tm_mon]);
  text(g, x, t.y + PAD + 42, FONT_BODY, buf, LEFT, C_WHITE);
  if (s.showClock && !s.night) {
    snprintf(buf, sizeof(buf), "%d:%02d", lt.tm_hour, lt.tm_min);
    text(g, x - 2, t.y + 136, FONT_TEMP, buf, LEFT, C_WHITE);
  }

  // Bottom line: a warning when there is one, otherwise the name day.
  const char* msg = s.message[0] ? s.message : nullptr;
  if (!msg && !s.night && s.now - s.fetchedAt > 15 * 60) {
    struct tm f;
    localtime_r(&s.fetchedAt, &f);
    snprintf(buf, sizeof(buf), "Bez připojení od %d:%02d", f.tm_hour, f.tm_min);
    msg = buf;
  }
  int by = t.y + t.h - PAD - 4, maxW = t.w - 2 * PAD - 4;
  const char* name = namedayFor(lt.tm_mon + 1, lt.tm_mday);
  if (msg) {
    namesOnly(g, x, by - 34, name, maxW);  // above the warning
  } else if (name && name[0] != '*' && fontWidth(FONT_BODY, "Svátek mají ") + fontWidth(FONT_BODY_BOLD, name) > maxW) {
    // Too long for one line: "Svátek mají" above the names, or when even the
    // names don't fit, the names split after " a ".
    const char* and_ = strstr(name, " a ");
    if (fontWidth(FONT_BODY_BOLD, name) <= maxW || !and_) {
      text(g, x, by - 24, FONT_BODY, and_ ? "Svátek mají" : "Svátek má", LEFT, C_WHITE);
      namesOnly(g, x, by, name, maxW);
    } else {
      char first[48];
      size_t n = and_ - name + 2;  // keep " a" on the first line
      if (n >= sizeof(first)) n = sizeof(first) - 1;
      memcpy(first, name, n);
      first[n] = 0;
      namesOnly(g, x, by - 24, first, maxW);
      namesOnly(g, x, by, and_ + 3, maxW);
    }
  } else {
    namedayLine(g, x, by, name, C_WHITE, maxW);
  }
  if (msg) {
    char m[64];
    fit(FONT_SMALL, msg, t.w - 2 * PAD - 20, m, sizeof(m));
    int w = fontWidth(FONT_SMALL, m) + 20;
    g.fillRoundRect(x - 2, by - 20, w, 28, 14, C_WHITE);
    text(g, x + 8, by - 1, FONT_SMALL, m, LEFT, C_BLACK);
  }
}

// ---------------------------------------------------------------- departures widget
static int firstUpcoming(const Screen& s, const Board& b) {
  int i = 0;
  while (i < b.count && realTime(b.dep[i]) < s.now - 30) i++;
  return i;
}

// Big next departure: [67]  18 min / 20:36. Returns its height.
static int nextDeparture(Adafruit_GFX& g, const Screen& s, const Departure& d, int x, int y) {
  char buf[16];
  lineBadge(g, x, y, 64, 46, 12, FONT_DATE, d.line, 33);
  time_t real = realTime(d);
  int mins = (int)((real - s.now) / 60);
  if (mins < 0) mins = 0;
  int tx = x + 64 + 14;
  if (mins == 0) {
    text(g, tx, y + 34, FONT_DATE, "teď");
  } else if (mins < 100) {
    snprintf(buf, sizeof(buf), "%d", mins);
    int w = text(g, tx, y + 46, FONT_TEMP, buf);
    text(g, tx + w + 6, y + 46, FONT_TITLE, "min");
  }
  hhmm(real, buf, sizeof(buf));
  if (d.delayMin > 0) {
    char full[24];
    snprintf(full, sizeof(full), "%s  +%d", buf, d.delayMin);
    text(g, x, y + 76, FONT_BODY, full);
  } else {
    text(g, x, y + 76, FONT_BODY, buf);
  }
  return 80;
}

// One row of the list: [49] 20:22 +3
static void depRow(Adafruit_GFX& g, const Departure& d, int x, int y) {
  char buf[16];
  lineBadge(g, x, y, 42, 28, 8, FONT_BODY_BOLD, d.line, 21);
  hhmm(realTime(d), buf, sizeof(buf));
  int w = text(g, x + 50, y + 23, FONT_TITLE, buf);
  if (d.delayMin > 0) {
    snprintf(buf, sizeof(buf), "+%d", d.delayMin);
    text(g, x + 50 + w + 3, y + 11, FONT_SMALL, buf);
  }
}

static const int ROW_H = 37, ROW_W = 142;

static void departuresWidget(Adafruit_GFX& g, const Screen& s, const Board& b, const Tile& t) {
  lightTile(g, t);
  heading(g, t, b.title, C_BLACK);
  int first = firstUpcoming(s, b);
  int top = t.y + PAD + 34;
  if (!b.ok || first >= b.count) {
    text(g, t.x + PAD, top + 24, FONT_BODY, b.ok ? "Žádné odjezdy" : "Odjezdy se nepodařilo načíst");
    return;
  }
  int x = t.x + PAD;
  int h = nextDeparture(g, s, b.dep[first], x, top);

  // The rest: beside the big one on a wide widget, below it on a narrow one.
  int lx, ly, cols;
  if (t.w > 400) {
    lx = x + 196;
    ly = top - 4;
    cols = (t.x + t.w - PAD - lx + 10) / ROW_W;
  } else {
    lx = x;
    ly = top + h + 12;
    cols = (t.w - 2 * PAD + 10) / ROW_W;
  }
  int rows = (t.y + t.h - PAD - ly + 9) / ROW_H;
  if (cols < 1 || rows < 1) return;
  int shown = b.count - first - 1;
  if (shown > rows * cols) shown = rows * cols;
  int perCol = (shown + cols - 1) / cols;
  for (int i = 0; i < shown; i++)
    depRow(g, b.dep[first + 1 + i], lx + (i / perCol) * ROW_W, ly + (i % perCol) * ROW_H);
}

static void nightWidget(Adafruit_GFX& g, const Screen& s, const Tile& t) {
  char buf[48];
  lightTile(g, t);
  int ch = sleepingCatHeight(2);
  drawSleepingCat(g, t.x + PAD + 4, t.y + (t.h - ch) / 2, 2);
  int tx = t.x + PAD + sleepingCatWidth(2) + 24;
  text(g, tx, t.y + t.h / 2, FONT_DATE, "Displej spinká");
  snprintf(buf, sizeof(buf), "Odjezdy od %d:00", s.nightEndHour);
  text(g, tx, t.y + t.h / 2 + 30, FONT_BODY, buf);
}

// ---------------------------------------------------------------- weather widgets
static void weatherNowWidget(Adafruit_GFX& g, const Screen& s, const Tile& t) {
  const Weather& w = s.weather;
  char a[40], b[24];
  darkTile(g, t);
  heading(g, t, s.place[0] ? s.place : "Počasí", C_WHITE);
  if (!w.ok) {
    text(g, t.x + PAD, t.y + 90, FONT_BODY, "Nedostupné", LEFT, C_WHITE);
    return;
  }
  // The icon font is drawn black; it needs a white disc on the dark tile.
  int icx = t.x + t.w - PAD - 30, icy = t.y + PAD + 30;
  g.fillCircle(icx, icy, 30, C_WHITE);
  drawWeatherIcon(g, icx, icy, 40, w.code, w.isDay);
  snprintf(a, sizeof(a), "%d°", roundTemp(w.temp));
  text(g, t.x + PAD - 2, t.y + 112, FONT_TEMP, a, LEFT, C_WHITE);
  fit(FONT_BODY_BOLD, weatherText(w.code), t.w - 2 * PAD, a, sizeof(a));
  text(g, t.x + PAD, t.y + t.h - PAD - 28, FONT_BODY_BOLD, a, LEFT, C_WHITE);
  snprintf(b, sizeof(b), "Max %d°  Min %d°", roundTemp(w.todayMax), roundTemp(w.todayMin));
  text(g, t.x + PAD, t.y + t.h - PAD - 4, FONT_BODY, b, LEFT, C_WHITE);
}

static void forecastWidget(Adafruit_GFX& g, const Screen& s, const Tile& t) {
  const Weather& w = s.weather;
  lightTile(g, t);
  if (!w.ok) return;
  char a[16], b[16];
  int half = t.w / 2;
  int top = t.y + PAD;

  Tile left = {t.x, t.y, half, t.h};
  heading(g, left, "Dnes", C_BLACK);
  int colW = (half - PAD) / HOURLY_SLOTS;
  for (int i = 0; i < HOURLY_SLOTS; i++) {
    const WeatherSlot& h = w.hourly[i];
    int cx = t.x + PAD / 2 + colW * i + colW / 2;
    snprintf(a, sizeof(a), "%d:00", h.hour);
    text(g, cx, top + 62, FONT_SMALL, a, CENTER);
    drawWeatherIcon(g, cx, top + 96, 40, h.code, h.hour >= 7 && h.hour < 17);
    snprintf(a, sizeof(a), "%d°", roundTemp(h.temp));
    text(g, cx, top + 146, FONT_TITLE, a, CENTER);
  }

  g.fillRect(t.x + half - 1, t.y + PAD, 2, t.h - 2 * PAD, C_BLACK);
  Tile right = {t.x + half, t.y, half, t.h};
  heading(g, right, "Další dny", C_BLACK);
  colW = (half - PAD) / DAILY_SLOTS;
  for (int i = 0; i < DAILY_SLOTS; i++) {
    const WeatherSlot& d = w.daily[i];
    int cx = t.x + half + PAD / 2 + colW * i + colW / 2;
    text(g, cx, top + 62, FONT_SMALL, DAYS_SHORT[d.hour % 7], CENTER);
    drawWeatherIcon(g, cx, top + 96, 40, d.code, true);
    snprintf(a, sizeof(a), "%d°", roundTemp(d.temp));
    snprintf(b, sizeof(b), "%d°", roundTemp(d.tempMin));
    text(g, cx, top + 146, FONT_BODY_BOLD, a, CENTER);
    text(g, cx, top + 168, FONT_BODY, b, CENTER);
  }
}

void drawWidgets(GFXcanvas1& g, const Screen& s) {
  g.fillScreen(C_WHITE);
  clockWidget(g, s, tile(0, 1, OUT, ROW1_H));
  if (s.night) {
    nightWidget(g, s, tile(1, 2, OUT, ROW1_H));
  } else if (s.boardCount >= 2) {
    departuresWidget(g, s, s.boards[0], tile(1, 1, OUT, ROW1_H));
    departuresWidget(g, s, s.boards[1], tile(2, 1, OUT, ROW1_H));
  } else if (s.boardCount == 1) {
    departuresWidget(g, s, s.boards[0], tile(1, 2, OUT, ROW1_H));
  } else {
    Tile t = tile(1, 2, OUT, ROW1_H);
    lightTile(g, t);
    text(g, t.x + PAD, t.y + 60, FONT_BODY, "Žádné zastávky v nastavení");
  }
  weatherNowWidget(g, s, tile(0, 1, ROW2_Y, ROW2_H));
  forecastWidget(g, s, tile(1, 2, ROW2_Y, ROW2_H));
}
