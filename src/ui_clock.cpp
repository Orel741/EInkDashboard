// "Hodiny" look: minimal. A giant clock and three lines of plain text under
// it: date, weather, next three departures.
//
//                         2 0 : 1 8          (260 px)
//
//                     Pondělí 30. listopadu
//       -1°  Zataženo   ·   dnes 0° / -3°   ·   zítra -1° / -4°
//          8 za 2 min   ·   49 za 4 min   ·   21 za 5 min
#include "ui.h"
#include "ui_parts.h"
#include "cat.h"
#include "weather.h"
#include <stdio.h>
#include <string.h>

// A line built from pieces in different fonts, drawn centred.
struct Piece {
  const BitFont* font;
  char text[48];
};

static void centredLine(Adafruit_GFX& g, int y, const Piece* p, int n) {
  int w = 0;
  for (int i = 0; i < n; i++) w += fontWidth(*p[i].font, p[i].text);
  int x = (SCREEN_W - w) / 2;
  for (int i = 0; i < n; i++) x += text(g, x, y, *p[i].font, p[i].text);
}

static const char* const SEP = "   ·   ";

void drawClockLook(GFXcanvas1& g, const Screen& s) {
  g.fillScreen(C_WHITE);
  struct tm t;
  localtime_r(&s.now, &t);
  char buf[48];

  // Clock, or the sleeping cat during the night pause.
  if (s.night) {
    drawSleepingCat(g, (SCREEN_W - sleepingCatWidth(4)) / 2, 30, 4);
    text(g, SCREEN_W / 2, 250, FONT_DATE, "Displej spinká", CENTER);
  } else if (s.showClock) {
    snprintf(buf, sizeof(buf), "%d:%02d", t.tm_hour, t.tm_min);
    text(g, SCREEN_W / 2, 250, FONT_GIANT, buf, CENTER);
  }

  // Date.
  Piece p[8];
  snprintf(buf, sizeof(buf), "%s %d. %s", DAYS[t.tm_wday], t.tm_mday, MONTHS[t.tm_mon]);
  text(g, SCREEN_W / 2, 330, FONT_DATE, buf, CENTER);

  // Weather in words: "-1°  Slabý déšť   ·   0° / -3°   ·   zítra 2° / -1°"
  const Weather& w = s.weather;
  int n = 0;
  if (w.ok) {
    p[n].font = &FONT_TITLE;
    snprintf(p[n++].text, 48, "%d°  %s", roundTemp(w.temp), weatherText(w.code));
    p[n].font = &FONT_TITLE;
    snprintf(p[n++].text, 48, "%sdnes %d° / %d°", SEP, roundTemp(w.todayMax), roundTemp(w.todayMin));
    p[n].font = &FONT_TITLE;
    snprintf(p[n++].text, 48, "%szítra %d° / %d°", SEP, roundTemp(w.daily[0].temp), roundTemp(w.daily[0].tempMin));
  } else {
    p[n].font = &FONT_BODY;
    snprintf(p[n++].text, 48, "Počasí nedostupné");
  }
  centredLine(g, 376, p, n);

  // Departures in words: "8 za 2 min   ·   49 za 4 min   ·   21 za 5 min"
  n = 0;
  if (s.night) {
    p[n].font = &FONT_TITLE;
    snprintf(p[n++].text, 48, "Odjezdy znovu od %d:00", s.nightEndHour);
  } else {
    const Departure* used[3] = {};
    for (int k = 0; k < 3; k++) {
      const Departure* best = nullptr;
      for (int b = 0; b < s.boardCount; b++)
        for (int i = 0; i < s.boards[b].count; i++) {
          const Departure* d = &s.boards[b].dep[i];
          if (realTime(*d) < s.now - 30 || d == used[0] || d == used[1]) continue;
          if (!best || realTime(*d) < realTime(*best)) best = d;
        }
      if (!best) break;
      used[k] = best;
      int mins = (int)((realTime(*best) - s.now) / 60);
      p[n].font = &FONT_DATE;
      snprintf(p[n++].text, 48, "%s%s", k ? SEP : "", best->line);
      p[n].font = &FONT_TITLE;
      if (mins <= 0) snprintf(p[n++].text, 48, " teď");
      else snprintf(p[n++].text, 48, " za %d min", mins);
    }
    if (n == 0) {
      p[n].font = &FONT_TITLE;
      snprintf(p[n++].text, 48, "%s", s.boardCount ? "Žádné odjezdy" : "Žádné zastávky v nastavení");
    }
  }
  centredLine(g, 428, p, n);

  // Warnings only when there is something wrong.
  const char* msg = s.message[0] ? s.message : nullptr;
  if (!msg && !s.night && s.now - s.fetchedAt > 15 * 60) {
    struct tm f;
    localtime_r(&s.fetchedAt, &f);
    snprintf(buf, sizeof(buf), "Bez připojení od %d:%02d", f.tm_hour, f.tm_min);
    msg = buf;
  }
  if (msg) text(g, SCREEN_W / 2, 466, FONT_BODY_BOLD, msg, CENTER);
}
