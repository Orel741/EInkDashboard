// Sleeping cat pixel art for the night pause.
#pragma once
#include <Adafruit_GFX.h>

// Top-left at (x, y); every art pixel becomes a scale x scale black square.
void drawSleepingCat(Adafruit_GFX& g, int x, int y, int scale);
int sleepingCatWidth(int scale);
int sleepingCatHeight(int scale);
