// Minimal Arduino shim so Adafruit GFX + U8g2_for_Adafruit_GFX build on a PC.
#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>
#include <string>
#include <algorithm>
#include "Print.h"
#define PROGMEM
#define pgm_read_byte(a) (*(const uint8_t*)(a))
#define pgm_read_word(a) (*(const uint16_t*)(a))
#define pgm_read_dword(a) (*(const uint32_t*)(a))
#define pgm_read_pointer(a) (*(void* const*)(a))
typedef bool boolean;
typedef uint8_t byte;
class __FlashStringHelper;
#define F(s) (s)
using std::min;
using std::max;
#ifndef _swap_int16_t
#define _swap_int16_t(a, b) { int16_t t = a; a = b; b = t; }
#endif
#define radians(d) ((d) * M_PI / 180.0)
inline void delay(unsigned long) {}
class String : public std::string {
 public:
  String() {}
  String(const char* s) : std::string(s ? s : "") {}
  const char* c_str() const { return std::string::c_str(); }
};
