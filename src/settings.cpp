#include "settings.h"
#include <ArduinoJson.h>
#include <string.h>
#include <stdio.h>

static void copyStr(char* dst, size_t size, const char* src) {
  if (!src) src = "";
  strncpy(dst, src, size - 1);
  dst[size - 1] = '\0';
}

static void setBoard(BoardConfig& b, const char* title, const char* stop, int platform, const char* lines) {
  copyStr(b.title, sizeof(b.title), title);
  copyStr(b.stop, sizeof(b.stop), stop);
  b.platform = platform;
  copyStr(b.lines, sizeof(b.lines), lines);
}

void settingsDefaults(Settings& s) {
  memset(&s, 0, sizeof(s));
  copyStr(s.place, sizeof(s.place), "Brno");
  s.lat = 49.1951f;
  s.lon = 16.6068f;
  s.refreshMin = 5;
  s.nightStartHour = 0;
  s.nightEndHour = 5;
  s.morningEndHour = 12;
  s.showClock = true;
  s.maxPartial = 5;
  s.look = LOOK_CLASSIC;

  // Weekday mornings.
  // Vlhká, platform 2 (> město): bus 67 goes on to Vozovna Komín.
  // Autobusové nádraží, platform 4 (> Tržní, Černovice): bus 77 stops at Areál Slatina.
  s.morningCount = 2;
  setBoard(s.morning[0], "Vlhká → Vozovna Komín", "Vlhká", 2, "67");
  setBoard(s.morning[1], "Autobusové nádraží → Areál Slatina", "Autobusové nádraží", 4, "77");

  // Afternoons and weekends: every line from Vlhká platform 2 passes Hlavní nádraží.
  s.otherCount = 1;
  setBoard(s.other[0], "Vlhká → Hlavní nádraží", "Vlhká", 2, "");
}

static void boardsToJson(JsonArray arr, const BoardConfig* boards, int count) {
  for (int i = 0; i < count; i++) {
    JsonObject o = arr.add<JsonObject>();
    o["title"] = boards[i].title;
    o["stop"] = boards[i].stop;
    o["platform"] = boards[i].platform;
    o["lines"] = boards[i].lines;
  }
}

size_t settingsToJson(const Settings& s, char* out, size_t outSize, bool includePassword) {
  JsonDocument doc;
  doc["wifiSsid"] = s.wifiSsid;
  if (includePassword) doc["wifiPass"] = s.wifiPass;
  else doc["wifiPassSet"] = s.wifiPass[0] != '\0';
  doc["place"] = s.place;
  doc["lat"] = s.lat;
  doc["lon"] = s.lon;
  doc["refreshMin"] = s.refreshMin;
  doc["nightStartHour"] = s.nightStartHour;
  doc["nightEndHour"] = s.nightEndHour;
  doc["morningEndHour"] = s.morningEndHour;
  doc["showClock"] = s.showClock;
  doc["maxPartial"] = s.maxPartial;
  doc["look"] = s.look;
  boardsToJson(doc["morning"].to<JsonArray>(), s.morning, s.morningCount);
  boardsToJson(doc["other"].to<JsonArray>(), s.other, s.otherCount);
  return serializeJson(doc, out, outSize);
}

static int clampInt(int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); }

static int boardsFromJson(JsonArrayConst arr, BoardConfig* boards) {
  int n = 0;
  for (JsonObjectConst o : arr) {
    if (n >= MAX_BOARDS) break;
    const char* stop = o["stop"] | "";
    if (!stop[0]) continue;  // empty rows in the form are dropped
    const char* title = o["title"] | "";
    setBoard(boards[n], title[0] ? title : stop, stop, clampInt(o["platform"] | 0, 0, 99), o["lines"] | "");
    n++;
  }
  return n;
}

bool settingsFromJson(const char* json, Settings& s) {
  JsonDocument doc;
  if (deserializeJson(doc, json)) return false;
  if (doc["wifiSsid"].is<const char*>()) copyStr(s.wifiSsid, sizeof(s.wifiSsid), doc["wifiSsid"]);
  const char* pass = doc["wifiPass"] | "";
  if (pass[0]) copyStr(s.wifiPass, sizeof(s.wifiPass), pass);
  if (doc["place"].is<const char*>()) copyStr(s.place, sizeof(s.place), doc["place"]);
  if (doc["lat"].is<float>()) s.lat = doc["lat"];
  if (doc["lon"].is<float>()) s.lon = doc["lon"];
  if (doc["refreshMin"].is<int>()) s.refreshMin = clampInt(doc["refreshMin"], 1, 120);
  if (doc["nightStartHour"].is<int>()) s.nightStartHour = clampInt(doc["nightStartHour"], 0, 23);
  if (doc["nightEndHour"].is<int>()) s.nightEndHour = clampInt(doc["nightEndHour"], 0, 23);
  if (doc["morningEndHour"].is<int>()) s.morningEndHour = clampInt(doc["morningEndHour"], 0, 24);
  if (doc["showClock"].is<bool>()) s.showClock = doc["showClock"];
  if (doc["maxPartial"].is<int>()) s.maxPartial = clampInt(doc["maxPartial"], 0, 60);
  if (doc["look"].is<int>()) s.look = clampInt(doc["look"], LOOK_CLASSIC, LOOK_COUNT - 1);
  if (doc["morning"].is<JsonArrayConst>()) s.morningCount = boardsFromJson(doc["morning"], s.morning);
  if (doc["other"].is<JsonArrayConst>()) s.otherCount = boardsFromJson(doc["other"], s.other);
  return true;
}

bool isNight(const Settings& s, const struct tm& t) {
  int a = s.nightStartHour, b = s.nightEndHour, h = t.tm_hour;
  if (a == b) return false;
  return a < b ? (h >= a && h < b) : (h >= a || h < b);
}

bool isMorningMode(const Settings& s, const struct tm& t) {
  bool weekday = t.tm_wday >= 1 && t.tm_wday <= 5;
  return weekday && t.tm_hour < s.morningEndHour && s.morningCount > 0;
}
