#pragma once
#include <Adafruit_GFX.h>

static const uint16_t C_BLACK = 0x0000;
static const uint16_t C_WHITE = 0xFFFF;

// Weather Icons glyph for a WMO code, centred on (cx, cy). `size` picks the
// nearest pre-rendered size (about 30, 40, 52, 66 or 100 px wide).
void drawWeatherIcon(Adafruit_GFX& g, int cx, int cy, int size, int code, bool isDay);

// Small right-pointing arrow centred vertically on cy, starting at x.
// Returns its width.
int drawArrow(Adafruit_GFX& g, int x, int cy, int w);

void drawBattery(Adafruit_GFX& g, int x, int y, int pct);
