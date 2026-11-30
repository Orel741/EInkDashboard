#include "font.h"

static uint32_t nextCodepoint(const char*& p) {
  const uint8_t* s = (const uint8_t*)p;
  uint32_t c = *s++;
  int extra = 0;
  if (c >= 0xF0) { c &= 0x07; extra = 3; }
  else if (c >= 0xE0) { c &= 0x0F; extra = 2; }
  else if (c >= 0xC0) { c &= 0x1F; extra = 1; }
  while (extra-- > 0 && (*s & 0xC0) == 0x80) c = (c << 6) | (*s++ & 0x3F);
  p = (const char*)s;
  return c;
}

static const BitGlyph* findGlyph(const BitFont& f, uint32_t cp) {
  int lo = 0, hi = f.count - 1;
  while (lo <= hi) {
    int mid = (lo + hi) / 2;
    uint16_t c = f.glyphs[mid].codepoint;
    if (c == cp) return &f.glyphs[mid];
    if (c < cp) lo = mid + 1; else hi = mid - 1;
  }
  return nullptr;
}

int fontWidth(const BitFont& f, const char* s) {
  int w = 0;
  while (*s) {
    const BitGlyph* gl = findGlyph(f, nextCodepoint(s));
    if (!gl) gl = findGlyph(f, '?');
    if (gl) w += gl->advance;
  }
  return w;
}

int fontDraw(Adafruit_GFX& g, const BitFont& f, int x, int y, const char* s, uint16_t color) {
  int x0 = x;
  while (*s) {
    const BitGlyph* gl = findGlyph(f, nextCodepoint(s));
    if (!gl) gl = findGlyph(f, '?');
    if (!gl) continue;
    const uint8_t* bits = f.bits + gl->offset;
    uint32_t bit = 0;
    for (int yy = 0; yy < gl->h; yy++) {
      int run = -1;  // draw horizontal runs instead of single pixels
      for (int xx = 0; xx <= gl->w; xx++, bit++) {
        bool on = xx < gl->w && (bits[bit >> 3] & (0x80 >> (bit & 7)));
        if (on && run < 0) run = xx;
        if (!on && run >= 0) {
          g.drawFastHLine(x + gl->xo + run, y + gl->yo + yy, xx - run, color);
          run = -1;
        }
      }
      bit--;  // the loop above counted one bit past the row end
    }
    x += gl->advance;
  }
  return x - x0;
}
