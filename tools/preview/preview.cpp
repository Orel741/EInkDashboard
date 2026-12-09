// Renders the dashboard on a PC from saved data, so the layout can be checked
// without flashing. Also runs a few parser checks.
//   make            -> builds, runs the checks, writes out/*.png
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <string>
#include <Adafruit_GFX.h>
#include "../../src/model.h"
#include "../../src/settings.h"
#include "../../src/departures.h"
#include "../../src/weather.h"
#include "../../src/ui.h"
#include "../../src/icons.h"
#include "../../src/ui_parts.h"

static std::string readFile(const char* path) {
  FILE* f = fopen(path, "rb");
  if (!f) { fprintf(stderr, "cannot open %s\n", path); exit(1); }
  std::string s;
  char buf[4096];
  size_t n;
  while ((n = fread(buf, 1, sizeof(buf), f)) > 0) s.append(buf, n);
  fclose(f);
  return s;
}

static void writePbm(GFXcanvas1& c, const char* path) {
  FILE* f = fopen(path, "wb");
  fprintf(f, "P4\n%d %d\n", c.width(), c.height());
  // canvas: bit set = white (C_WHITE). PBM: 1 = black.
  const uint8_t* b = c.getBuffer();
  size_t n = (size_t)((c.width() + 7) / 8) * c.height();
  for (size_t i = 0; i < n; i++) fputc(~b[i] & 0xFF, f);
  fclose(f);
}

static int failures = 0;
#define CHECK(cond) do { if (!(cond)) { fprintf(stderr, "CHECK failed: %s (line %d)\n", #cond, __LINE__); failures++; } } while (0)

static void checks(const std::string& vlhka, const std::string& an, time_t now) {
  Settings s;
  settingsDefaults(s);
  Board b;

  parseIdos(vlhka.data(), vlhka.size(), s.other[0], now, b);  // Vlhká platform 2, all lines
  CHECK(b.count == MAX_DEPARTURES);
  CHECK(strcmp(b.dep[0].line, "8") == 0);   // 20:20 on time beats 49 at 20:19 +3
  CHECK(strcmp(b.dep[1].line, "49") == 0);
  CHECK(b.dep[1].delayMin == 3);
  for (int i = 0; i < b.count; i++) CHECK(b.dep[i].platform == 2);

  parseIdos(vlhka.data(), vlhka.size(), s.morning[0], now, b);  // line 67 only
  CHECK(b.count == 2);
  CHECK(strcmp(b.dep[0].dest, "Jundrov") == 0);

  parseIdos(an.data(), an.size(), s.morning[1], now, b);  // 77, platform 4
  CHECK(b.count == 4);
  CHECK(strcmp(b.dep[3].dest, "Areál Slatina") == 0);

  CHECK(parseIsoTime("2026-11-30T20:12:00+01:00") == 1796065920);

  char path[128];
  idosPath("Autobusové nádraží", path, sizeof(path));
  CHECK(strcmp(path, "/idsjmk/odjezdy/vysledky/?f=Autobusov%C3%A9%20n%C3%A1dra%C5%BE%C3%AD") == 0);

  // settings JSON round trip
  char json[2048];
  strcpy(s.wifiSsid, "home");
  strcpy(s.wifiPass, "secret");
  settingsToJson(s, json, sizeof(json), false);
  CHECK(strstr(json, "secret") == nullptr);
  Settings t;
  settingsDefaults(t);
  strcpy(t.wifiPass, "keep");
  CHECK(settingsFromJson(json, t));
  CHECK(strcmp(t.wifiSsid, "home") == 0);
  CHECK(strcmp(t.wifiPass, "keep") == 0);  // empty password in the form keeps the stored one
  CHECK(t.morningCount == 2 && t.morning[1].platform == 4);

  struct tm mon = {};
  mon.tm_wday = 1; mon.tm_hour = 7;
  CHECK(isMorningMode(s, mon));
  mon.tm_hour = 13;
  CHECK(!isMorningMode(s, mon));
  struct tm sat = {};
  sat.tm_wday = 6; sat.tm_hour = 7;
  CHECK(!isMorningMode(s, sat));
  sat.tm_hour = 3;
  CHECK(isNight(s, sat));
}

int main(int argc, char** argv) {
  const char* dir = argc > 1 ? argv[1] : "fixtures";
  const char* out = argc > 2 ? argv[2] : "out";
  setenv("TZ", "CET-1CEST,M3.5.0,M10.5.0/3", 1);
  tzset();

  std::string vlhka = readFile((std::string(dir) + "/vlhka.txt").c_str());
  std::string an = readFile((std::string(dir) + "/autobusove_nadrazi.txt").c_str());
  std::string wjson = readFile((std::string(dir) + "/weather.json").c_str());
  time_t now = parseIsoTime("2026-11-30T20:17:00+01:00");

  checks(vlhka, an, now);

  Settings cfg;
  settingsDefaults(cfg);
  GFXcanvas1 canvas(SCREEN_W, SCREEN_H);

  static Screen s;
  memset(&s, 0, sizeof(s));
  s.now = now + 60;  // one minute after the download
  s.fetchedAt = now;
  s.showClock = true;
  s.batteryPct = 78;
  strcpy(s.place, cfg.place);
  s.nightEndHour = cfg.nightEndHour;
  parseWeather(wjson.c_str(), s.weather);
  char path[256];

  // afternoon / weekend: one board
  s.boardCount = 1;
  parseIdos(vlhka.data(), vlhka.size(), cfg.other[0], now, s.boards[0]);
  drawScreen(canvas, s);
  snprintf(path, sizeof(path), "%s/odpoledne.pbm", out);
  writePbm(canvas, path);

  // weekday morning: two boards
  s.morningMode = true;
  s.boardCount = 2;
  parseIdos(vlhka.data(), vlhka.size(), cfg.morning[0], now, s.boards[0]);
  parseIdos(an.data(), an.size(), cfg.morning[1], now, s.boards[1]);
  s.weather.code = 61; s.weather.isDay = true;
  strcpy(s.message, "Slabá baterie (8 %) – nabij mě");
  s.weather.hourly[0].code = 71; s.weather.hourly[1].code = 95; s.weather.hourly[2].code = 45; s.weather.hourly[2].precipProb = 40;
  drawScreen(canvas, s);
  snprintf(path, sizeof(path), "%s/rano.pbm", out);
  writePbm(canvas, path);

  // night pause
  s.message[0] = 0;
  s.night = true;
  drawScreen(canvas, s);
  snprintf(path, sizeof(path), "%s/noc.pbm", out);
  writePbm(canvas, path);

  // "Widgety" look: the same three screens
  s.look = LOOK_WIDGETS;
  s.night = false;
  s.morningMode = false;
  s.boardCount = 1;
  parseWeather(wjson.c_str(), s.weather);
  parseIdos(vlhka.data(), vlhka.size(), cfg.other[0], now, s.boards[0]);
  drawScreen(canvas, s);
  snprintf(path, sizeof(path), "%s/widgety_odpoledne.pbm", out);
  writePbm(canvas, path);

  s.morningMode = true;
  s.boardCount = 2;
  parseIdos(vlhka.data(), vlhka.size(), cfg.morning[0], now, s.boards[0]);
  parseIdos(an.data(), an.size(), cfg.morning[1], now, s.boards[1]);
  s.weather.code = 61; s.weather.isDay = true;
  strcpy(s.message, "Slabá baterie (8 %) – nabij mě");
  s.weather.hourly[0].code = 71; s.weather.hourly[1].code = 95; s.weather.hourly[2].code = 45;
  drawScreen(canvas, s);
  snprintf(path, sizeof(path), "%s/widgety_rano.pbm", out);
  writePbm(canvas, path);

  s.message[0] = 0;
  s.night = true;
  drawScreen(canvas, s);
  snprintf(path, sizeof(path), "%s/widgety_noc.pbm", out);
  writePbm(canvas, path);

  // "Hodiny" look: the same three screens
  s.look = LOOK_CLOCK;
  s.night = false;
  s.morningMode = false;
  s.boardCount = 1;
  parseWeather(wjson.c_str(), s.weather);
  parseIdos(vlhka.data(), vlhka.size(), cfg.other[0], now, s.boards[0]);
  drawScreen(canvas, s);
  snprintf(path, sizeof(path), "%s/hodiny_odpoledne.pbm", out);
  writePbm(canvas, path);

  s.morningMode = true;
  s.boardCount = 2;
  parseIdos(vlhka.data(), vlhka.size(), cfg.morning[0], now, s.boards[0]);
  parseIdos(an.data(), an.size(), cfg.morning[1], now, s.boards[1]);
  s.weather.code = 61; s.weather.isDay = true;
  strcpy(s.message, "Slabá baterie (8 %) – nabij mě");
  s.weather.hourly[0].code = 71; s.weather.hourly[1].code = 95; s.weather.hourly[2].code = 45;
  drawScreen(canvas, s);
  snprintf(path, sizeof(path), "%s/hodiny_rano.pbm", out);
  writePbm(canvas, path);

  s.message[0] = 0;
  s.night = true;
  drawScreen(canvas, s);
  snprintf(path, sizeof(path), "%s/hodiny_noc.pbm", out);
  writePbm(canvas, path);

  s.look = LOOK_CLASSIC;

  // long name day (9 December): must not push the weather or overflow a widget
  {
    Screen d = s;
    d.night = false;
    d.message[0] = 0;
    d.now += 9 * 24 * 3600;
    d.fetchedAt = d.now - 60;
    d.boardCount = 1;
    parseIdos(vlhka.data(), vlhka.size(), cfg.other[0], now, d.boards[0]);
    const int looks[] = {LOOK_CLASSIC, LOOK_WIDGETS};
    const char* names[] = {"svatek_klasicky", "svatek_widgety"};
    for (int i = 0; i < 2; i++) {
      d.look = looks[i];
      drawScreen(canvas, d);
      snprintf(path, sizeof(path), "%s/%s.pbm", out, names[i]);
      writePbm(canvas, path);
    }
    d.now -= 97 * 24 * 3600;  // 3 September, Bronislav a Bronislava: the longest pair
    d.look = LOOK_WIDGETS;
    drawScreen(canvas, d);
    snprintf(path, sizeof(path), "%s/svatek_nejdelsi.pbm", out);
    writePbm(canvas, path);
  }

  // setup notice
  const char* lines[] = {"1. Připoj telefon k Wi-Fi síti  EInk-Dashboard",
                         "2. Otevře se stránka s nastavením (nebo jdi na 192.168.4.1)",
                         "3. Vyplň Wi-Fi a zastávky a ulož"};
  drawNotice(canvas, "Nastavení", lines, 3);
  snprintf(path, sizeof(path), "%s/nastaveni.pbm", out);
  writePbm(canvas, path);

  // status page (button D2)
  const char* labels[] = {"Baterie", "Wi-Fi", "Signál", "IP adresa", "Poslední data", "Další aktualizace", "Volná paměť", "Firmware"};
  const char* values[] = {"78 % (3,98 V)", "Domov", "-61 dBm (dobrý)", "192.168.1.42", "20:15", "20:20", "212 kB + 7,9 MB PSRAM", "1.0"};
  drawInfo(canvas, "Stav zařízení", labels, values, 8);
  snprintf(path, sizeof(path), "%s/stav.pbm", out);
  writePbm(canvas, path);

  // icon sheet
  canvas.fillScreen(C_WHITE);
  int codes[] = {0, 1, 2, 3, 45, 51, 61, 65, 71, 80, 95, 0};
  for (int i = 0; i < 12; i++) {
    int x = 70 + (i % 6) * 130, y = 110 + (i / 6) * 220;
    drawWeatherIcon(canvas, x, y, 100, codes[i], i != 11);
    drawWeatherIcon(canvas, x, y + 110, 40, codes[i], i != 11);
  }
  snprintf(path, sizeof(path), "%s/ikony.pbm", out);
  writePbm(canvas, path);

  if (failures) { fprintf(stderr, "%d check(s) failed\n", failures); return 1; }
  printf("all checks passed\n");
  return 0;
}
