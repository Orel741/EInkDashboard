#pragma once
#include <Adafruit_GFX.h>
#include "model.h"

static const int SCREEN_W = 800;
static const int SCREEN_H = 480;

// The dashboard: clock and current weather on top, forecast on the left,
// departure boards on the right.
void drawScreen(GFXcanvas1& g, const Screen& s);  // needs a canvas: the grey card reads pixels back

// A full-screen notice (setup instructions, errors). Up to 8 lines.
void drawNotice(Adafruit_GFX& g, const char* title, const char* const* lines, int n);

// Status page shown by the D2 button: label/value pairs. Up to 10 rows.
void drawInfo(Adafruit_GFX& g, const char* title, const char* const* labels, const char* const* values, int n);
