#include "weather.h"
#include <ArduinoJson.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

void weatherPath(float lat, float lon, char* out, size_t outSize) {
  snprintf(out, outSize,
           "/v1/forecast?latitude=%.4f&longitude=%.4f"
           "&current=temperature_2m,apparent_temperature,weather_code,wind_speed_10m,relative_humidity_2m,is_day"
           "&hourly=temperature_2m,precipitation_probability,weather_code"
           "&daily=weather_code,temperature_2m_max,temperature_2m_min,precipitation_probability_max"
           "&timezone=Europe%%2FPrague&forecast_days=4&forecast_hours=24&wind_speed_unit=kmh",
           lat, lon);
}

static int weekdayOf(const char* date) {  // "2026-12-01" -> 0 = Sunday
  int y, m, d;
  if (sscanf(date, "%4d-%2d-%2d", &y, &m, &d) != 3) return 0;
  y -= m <= 2;
  long era = (y >= 0 ? y : y - 399) / 400;
  long yoe = y - era * 400;
  long doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
  long days = era * 146097 + yoe * 365 + yoe / 4 - yoe / 100 + doy - 719468;
  return (int)(((days % 7) + 11) % 7);  // 1970-01-01 was a Thursday (4)
}

static int hourOf(const char* t) {  // "2026-12-01T09:00" -> 9
  const char* T = strchr(t, 'T');
  return T ? atoi(T + 1) : 0;
}

bool parseWeather(const char* json, Weather& w) {
  memset(&w, 0, sizeof(w));
  JsonDocument doc;
  if (deserializeJson(doc, json)) return false;
  JsonObjectConst cur = doc["current"];
  if (cur.isNull()) return false;
  w.temp = cur["temperature_2m"] | 0.0f;
  w.feelsLike = cur["apparent_temperature"] | 0.0f;
  w.code = cur["weather_code"] | 0;
  w.isDay = (cur["is_day"] | 1) != 0;
  w.wind = cur["wind_speed_10m"] | 0.0f;
  w.humidity = cur["relative_humidity_2m"] | 0;

  JsonObjectConst h = doc["hourly"];
  JsonArrayConst ht = h["time"];
  for (int i = 0; i < HOURLY_SLOTS; i++) {
    int idx = 3 * (i + 1);  // +3 h, +6 h, +9 h, +12 h
    if (idx >= (int)ht.size()) break;
    w.hourly[i].hour = hourOf(ht[idx] | "");
    w.hourly[i].temp = h["temperature_2m"][idx] | 0.0f;
    w.hourly[i].code = h["weather_code"][idx] | 0;
    w.hourly[i].precipProb = h["precipitation_probability"][idx] | 0;
  }

  JsonObjectConst d = doc["daily"];
  JsonArrayConst dt = d["time"];
  w.todayMax = d["temperature_2m_max"][0] | w.temp;
  w.todayMin = d["temperature_2m_min"][0] | w.temp;
  for (int i = 0; i < DAILY_SLOTS; i++) {
    int idx = i + 1;  // tomorrow onwards
    if (idx >= (int)dt.size()) break;
    w.daily[i].hour = weekdayOf(dt[idx] | "");
    w.daily[i].temp = d["temperature_2m_max"][idx] | 0.0f;
    w.daily[i].tempMin = d["temperature_2m_min"][idx] | 0.0f;
    w.daily[i].code = d["weather_code"][idx] | 0;
    w.daily[i].precipProb = d["precipitation_probability_max"][idx] | 0;
  }
  w.ok = true;
  return true;
}

const char* weatherText(int c) {
  switch (c) {
    case 0: return "Jasno";
    case 1: return "Skoro jasno";
    case 2: return "Polojasno";
    case 3: return "Zataženo";
    case 45: case 48: return "Mlha";
    case 51: case 53: case 55: return "Mrholení";
    case 56: case 57: return "Mrznoucí mrholení";
    case 61: return "Slabý déšť";
    case 63: return "Déšť";
    case 65: return "Silný déšť";
    case 66: case 67: return "Mrznoucí déšť";
    case 71: return "Slabé sněžení";
    case 73: return "Sněžení";
    case 75: return "Silné sněžení";
    case 77: return "Sněhová zrna";
    case 80: case 81: return "Přeháňky";
    case 82: return "Silné přeháňky";
    case 85: case 86: return "Sněhové přeháňky";
    case 95: return "Bouřka";
    case 96: case 99: return "Bouřka s kroupami";
    default: return "";
  }
}
