#include "departures.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <ctype.h>

void idosPath(const char* stop, char* out, size_t outSize) {
  static const char* hex = "0123456789ABCDEF";
  size_t n = snprintf(out, outSize, "/idsjmk/odjezdy/vysledky/?f=");
  for (const unsigned char* p = (const unsigned char*)stop; *p && n + 4 < outSize; p++) {
    if (isalnum(*p) || *p == '-' || *p == '.' || *p == '_') {
      out[n++] = *p;
    } else {
      out[n++] = '%';
      out[n++] = hex[*p >> 4];
      out[n++] = hex[*p & 15];
    }
  }
  out[n] = '\0';
}

// Days since 1970-01-01 for a civil date (Howard Hinnant's algorithm).
static long daysFromCivil(int y, int m, int d) {
  y -= m <= 2;
  long era = (y >= 0 ? y : y - 399) / 400;
  long yoe = y - era * 400;
  long doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
  long doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  return era * 146097 + doe - 719468;
}

time_t parseIsoTime(const char* s) {
  int y, mo, d, h, mi, sec = 0;
  if (sscanf(s, "%4d-%2d-%2dT%2d:%2d:%2d", &y, &mo, &d, &h, &mi, &sec) < 5) return 0;
  long offset = 0;
  const char* tz = s + 19;  // after "YYYY-MM-DDTHH:MM:SS"
  if (*tz == '+' || *tz == '-') {
    int oh = 0, om = 0;
    sscanf(tz + 1, "%2d:%2d", &oh, &om);
    offset = (oh * 60L + om) * 60L * (*tz == '-' ? -1 : 1);
  }
  return (time_t)(daysFromCivil(y, mo, d) * 86400L + h * 3600L + mi * 60L + sec - offset);
}

// Copies a JSON string body starting at p (just after the opening quote),
// decoding the escapes IDOS may use. Stops at the closing quote or `end`.
static void readJsonString(const char* p, const char* end, char* out, size_t outSize) {
  size_t n = 0;
  while (p < end && *p != '"' && n + 4 < outSize) {
    if (*p == '\\' && p + 1 < end) {
      p++;
      if (*p == 'u' && p + 4 < end) {
        char hex[5] = {p[1], p[2], p[3], p[4], 0};
        unsigned cp = strtoul(hex, nullptr, 16);
        p += 5;
        if (cp < 0x80) out[n++] = cp;
        else if (cp < 0x800) { out[n++] = 0xC0 | (cp >> 6); out[n++] = 0x80 | (cp & 0x3F); }
        else { out[n++] = 0xE0 | (cp >> 12); out[n++] = 0x80 | ((cp >> 6) & 0x3F); out[n++] = 0x80 | (cp & 0x3F); }
        continue;
      }
      out[n++] = (*p == 'n' || *p == 't') ? ' ' : *p;  // \" \\ \/ and friends
      p++;
      continue;
    }
    out[n++] = *p++;
  }
  out[n] = '\0';
}

// Finds `key` (e.g. "\"iKey\":") in [from, to). Returns pointer just past it.
static const char* findKey(const char* from, const char* to, const char* key) {
  size_t kl = strlen(key);
  for (const char* p = from; p + kl <= to; p++) {
    if (*p == *key && memcmp(p, key, kl) == 0) return p + kl;
  }
  return nullptr;
}

static bool lineAllowed(const char* lines, const char* line) {
  if (!lines || !lines[0]) return true;
  const char* p = lines;
  while (*p) {
    while (*p == ',' || *p == ' ' || *p == ';') p++;
    const char* start = p;
    while (*p && *p != ',' && *p != ' ' && *p != ';') p++;
    size_t len = p - start;
    if (len && len == strlen(line) && strncasecmp(start, line, len) == 0) return true;
  }
  return false;
}

static time_t realTime(const Departure& d) {
  return d.scheduled + (d.delayMin > 0 ? d.delayMin * 60 : 0);
}

int parseIdos(const char* page, size_t len, const BoardConfig& cfg, time_t now, Board& out) {
  static const char* K_LINE = "\"sNum1\":\"";
  strncpy(out.title, cfg.title, sizeof(out.title) - 1);
  out.title[sizeof(out.title) - 1] = '\0';
  out.count = 0;
  const char* end = page + len;
  const char* cur = findKey(page, end, K_LINE);
  while (cur) {
    const char* next = findKey(cur, end, K_LINE);
    const char* segEnd = next ? next : end;

    Departure d;
    memset(&d, 0, sizeof(d));
    readJsonString(cur, segEnd, d.line, sizeof(d.line));
    const char* key = findKey(cur, segEnd, "\"iKey\":");
    const char* dest = findKey(cur, segEnd, "\"sDestination\":\"");
    const char* delay = findKey(cur, segEnd, "\"iDelay\":");
    const char* when = findKey(cur, segEnd, "\"dtDateTime\":\"");
    if (key && dest && when) {
      d.platform = (int)(strtol(key, nullptr, 10) % 10000);
      readJsonString(dest, segEnd, d.dest, sizeof(d.dest));
      d.delayMin = delay ? (int)strtol(delay, nullptr, 10) : -1;
      d.scheduled = parseIsoTime(when);
      bool platformOk = cfg.platform == 0 || d.platform == cfg.platform;
      if (d.scheduled && platformOk && lineAllowed(cfg.lines, d.line) && realTime(d) >= now - 30) {
        // Insertion sort by real departure time, keeping the earliest MAX_DEPARTURES.
        int i;
        if (out.count < MAX_DEPARTURES) {
          i = out.count++;
        } else if (realTime(d) < realTime(out.dep[MAX_DEPARTURES - 1])) {
          i = MAX_DEPARTURES - 1;  // overwrite the latest one
        } else {
          i = -1;                  // later than everything kept
        }
        if (i >= 0) {
          while (i > 0 && realTime(out.dep[i - 1]) > realTime(d)) {
            out.dep[i] = out.dep[i - 1];
            i--;
          }
          out.dep[i] = d;
        }
      }
    }
    cur = next;
  }
  out.ok = true;
  return out.count;
}
