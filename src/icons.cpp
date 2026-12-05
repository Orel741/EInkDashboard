// Weather icons from the Weather Icons font (Erik Flowers, SIL OFL 1.1), rendered
// to 1-bit bitmaps by tools/fontgen, plus a few small UI shapes.
#include "icons.h"
#include "font.h"

// Weather Icons glyph for a WMO weather code (Open-Meteo `weather_code`).
static uint16_t glyphFor(int code, bool isDay) {
  switch (code) {
    case 0: return isDay ? 0xf00d : 0xf02e;  // day-sunny / night-clear
    case 1: return isDay ? 0xf00c : 0xf081;  // day-sunny-overcast / night-alt-partly-cloudy
    case 2: return isDay ? 0xf002 : 0xf086;  // day-cloudy / night-alt-cloudy
    case 3: return 0xf013;                   // cloudy
    case 45: case 48: return 0xf014;         // fog
    case 51: case 53: case 55: return 0xf01c;  // drizzle: sprinkle
    case 56: case 57: case 66: case 67: return 0xf017;  // freezing drizzle/rain: rain-mix
    case 61: case 63: case 65: return 0xf019;  // rain
    case 80: case 81: case 82: return 0xf01a;  // showers
    case 71: case 73: case 75: case 77: case 85: case 86: return 0xf01b;  // snow
    case 95: case 96: case 99: return 0xf01e;  // thunderstorm
    default: return 0xf013;
  }
}

void drawWeatherIcon(Adafruit_GFX& g, int cx, int cy, int size, int code, bool isDay) {
  // Pre-rendered sizes (tools/fontgen): pick the one closest to the request.
  const BitFont* f = size >= 80 ? &ICON_XL : size >= 60 ? &ICON_L : size >= 48 ? &ICON_ML : size >= 38 ? &ICON_M : &ICON_S;
  uint16_t cp = glyphFor(code, isDay);
  const BitGlyph* gl = fontGlyph(*f, cp);
  if (!gl) return;
  char utf8[4] = {(char)(0xE0 | (cp >> 12)), (char)(0x80 | ((cp >> 6) & 0x3F)), (char)(0x80 | (cp & 0x3F)), 0};
  // Centre the glyph's ink box (not its advance box) on (cx, cy).
  fontDraw(g, *f, cx - gl->xo - gl->w / 2, cy - gl->yo - gl->h / 2, utf8, C_BLACK);
}

int drawArrow(Adafruit_GFX& g, int x, int cy, int w) {
  int h = w / 2;
  g.fillRect(x, cy - 1, w - h / 2, 3, C_BLACK);
  g.fillTriangle(x + w, cy, x + w - h, cy - h / 2 - 1, x + w - h, cy + h / 2 + 1, C_BLACK);
  return w;
}

void drawBattery(Adafruit_GFX& g, int x, int y, int pct) {
  g.fillRoundRect(x, y, 30, 15, 3, C_BLACK);
  g.fillRoundRect(x + 2, y + 2, 26, 11, 2, C_WHITE);
  g.fillRect(x + 30, y + 4, 3, 7, C_BLACK);
  if (pct < 0) return;
  int fill = (22 * (pct > 100 ? 100 : pct)) / 100;
  g.fillRect(x + 4, y + 4, fill, 7, C_BLACK);
}
