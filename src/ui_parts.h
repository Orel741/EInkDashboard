// Drawing helpers shared by the dashboard looks (ui.cpp, ui_func.cpp).
#pragma once
#include <Adafruit_GFX.h>
#include <stddef.h>
#include "font.h"
#include "icons.h"
#include "model.h"

extern const char* DAYS[];        // "Pondělí", index tm_wday
extern const char* DAYS_SHORT[];  // "Po"
extern const char* MONTHS[];      // "listopadu" (genitive)

enum Align { LEFT, CENTER, RIGHT };
// UTF-8 text with its baseline at y. Returns the width.
int text(Adafruit_GFX& g, int x, int y, const BitFont& f, const char* s, Align a = LEFT,
         uint16_t color = C_BLACK);
// Shortens a UTF-8 string with "…" until it fits maxW.
void fit(const BitFont& f, const char* s, int maxW, char* out, size_t size);
int roundTemp(float t);
// "Svátek má Ondřej" (or a holiday name). Returns the width.
// Falls back to the names alone, then "…", when it is wider than maxW.
int namedayLine(Adafruit_GFX& g, int x, int y, const char* name, uint16_t color = C_BLACK, int maxW = 10000);
// Departure time including the delay.
time_t realTime(const Departure& d);

// "Widgety" look, src/ui_widgets.cpp. widgetRadius: corner radius (0 = square).
void drawWidgets(GFXcanvas1& g, const Screen& s);
extern int widgetRadius;
// "Hodiny" look, src/ui_clock.cpp.
void drawClockLook(GFXcanvas1& g, const Screen& s);
