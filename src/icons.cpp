// Vector weather icons drawn with Adafruit GFX primitives: thick strokes with
// round ends, so they read well on e-ink at any size and need no bitmaps.
#include "icons.h"
#include <math.h>

static int strokeFor(int size) {
  int t = (size + 8) / 16 + 1;  // 30 px -> 3, 84 px -> 6
  return t < 2 ? 2 : t;
}

// Line with round caps, `t` px thick.
static void capsule(Adafruit_GFX& g, float x0, float y0, float x1, float y1, int t, uint16_t c = C_BLACK) {
  float dx = x1 - x0, dy = y1 - y0;
  int steps = (int)ceilf(sqrtf(dx * dx + dy * dy));
  if (steps < 1) steps = 1;
  float r = t / 2.0f;
  for (int i = 0; i <= steps; i++) {
    float x = x0 + dx * i / steps, y = y0 + dy * i / steps;
    if (r < 1.5f) g.fillRect((int)lroundf(x - r), (int)lroundf(y - r), t, t, c);
    else g.fillCircle((int)lroundf(x), (int)lroundf(y), (int)lroundf(r), c);
  }
}

static void ring(Adafruit_GFX& g, int cx, int cy, int r, int t) {
  g.fillCircle(cx, cy, r, C_BLACK);
  g.fillCircle(cx, cy, r - t, C_WHITE);
}

static void sun(Adafruit_GFX& g, int cx, int cy, int r, int t) {
  ring(g, cx, cy, r, t);
  for (int i = 0; i < 8; i++) {
    float a = i * (float)M_PI / 4;
    float c = cosf(a), s = sinf(a);
    float r0 = r + t * 1.6f, r1 = r * 1.55f + t;
    capsule(g, cx + c * r0, cy + s * r0, cx + c * r1, cy + s * r1, t);
  }
}

static void moon(Adafruit_GFX& g, int cx, int cy, int r, int t) {
  // Outlined crescent: points inside the disc but outside an offset "cutter" disc,
  // keeping only a band of width t along the edge.
  float ox = cx + r * 0.55f, oy = cy - r * 0.45f, rc = r * 0.82f;
  for (int y = cy - r; y <= cy + r; y++)
    for (int x = cx - r; x <= cx + r; x++) {
      float d1 = sqrtf((x - cx) * (x - cx) + (y - cy) * (y - cy));
      float d2 = sqrtf((x - ox) * (x - ox) + (y - oy) * (y - oy));
      bool in = d1 <= r && d2 > rc;
      bool inner = d1 <= r - t && d2 > rc + t;
      if (in && !inner) g.drawPixel(x, y, C_BLACK);
    }
}

// Outlined cloud of width w; its flat bottom sits at cy + w * 0.22.
// The inside is blanked, so it can sit on top of a sun.
static void cloud(Adafruit_GFX& g, int cx, int cy, int w, int t) {
  int bottom = cy + w * 0.22f;
  int rl = w * 0.20f, rr = w * 0.24f, rt = w * 0.27f;
  int xl = cx - w * 0.28f, xr = cx + w * 0.26f, xt = cx - w * 0.02f;
  int yl = bottom - rl, yr = bottom - rr, yt = bottom - rt - w * 0.13f;
  for (int pass = 0; pass < 2; pass++) {
    uint16_t col = pass ? C_WHITE : C_BLACK;
    int k = pass ? t : 0;
    g.fillCircle(xl, yl, rl - k, col);
    g.fillCircle(xr, yr, rr - k, col);
    g.fillCircle(xt, yt, rt - k, col);
    g.fillRect(xl, yt, xr - xl, bottom - yt - k + 1, col);
  }
}

static void drop(Adafruit_GFX& g, int x, int y, int r) {
  // teardrop: round bottom, pointed top
  g.fillCircle(x, y, r, C_BLACK);
  g.fillTriangle(x - r, y - 1, x + r, y - 1, x, y - r * 2.3f, C_BLACK);
}

static void flake(Adafruit_GFX& g, int x, int y, int r, int t) {
  for (int i = 0; i < 3; i++) {
    float a = i * (float)M_PI / 3 + (float)M_PI / 2;
    capsule(g, x - cosf(a) * r, y - sinf(a) * r, x + cosf(a) * r, y + sinf(a) * r, t);
  }
}

static void bolt(Adafruit_GFX& g, int cx, int top, int s) {
  g.fillTriangle(cx + s * 0.15f, top, cx - s * 0.35f, top + s * 0.62f, cx + s * 0.10f, top + s * 0.62f, C_BLACK);
  g.fillTriangle(cx - s * 0.12f, top + s * 0.48f, cx + s * 0.35f, top + s * 0.48f, cx - s * 0.20f, top + s * 1.15f,
                 C_BLACK);
}

void drawWeatherIcon(Adafruit_GFX& g, int cx, int cy, int size, int code, bool isDay) {
  int t = strokeFor(size);
  auto sky = [&](int x, int y, int r) { if (isDay) sun(g, x, y, r, t); else moon(g, x, y, r, t); };

  if (code == 0) { sky(cx, cy, size * 0.24f); return; }
  if (code == 45 || code == 48) {  // fog: rounded bars
    int n = size < 50 ? 3 : 4;
    float step = size * (n == 3 ? 0.24f : 0.16f);
    for (int i = 0; i < n; i++) {
      float y = cy - step * (n - 1) / 2 + i * step;
      float off = (i % 2) * size * 0.10f;
      capsule(g, cx - size * 0.38f + off, y, cx + size * 0.30f + off, y, t + (size < 50 ? 0 : 1));
    }
    return;
  }
  if (code == 1 || code == 2) {  // sun (or moon) peeking out from behind a cloud
    sky(cx - size * 0.16f, cy - size * 0.14f, size * 0.17f);
    cloud(g, cx + size * 0.08f, cy + size * 0.04f, size * 0.70f, t);
    return;
  }

  // Cloud on top, precipitation below.
  bool precip = !(code == 3);
  int cw = size * 0.86f;
  int ccy = precip ? cy - size * 0.16f : cy - size * 0.04f;
  cloud(g, cx, ccy, cw, t);
  if (!precip) return;

  int below = ccy + cw * 0.22f + t + size * 0.08f;
  int span = cw * 0.56f;
  if ((code >= 51 && code <= 67) || (code >= 80 && code <= 82)) {
    int n = (code == 65 || code == 67 || code == 82) ? 4 : 3;
    int r = size / 16 + 1;
    for (int i = 0; i < n; i++) {
      int x = cx - span / 2 + span * i / (n - 1);
      drop(g, x, below + r * 2 + (i % 2) * r * 2, r);
    }
  } else if ((code >= 71 && code <= 77) || code == 85 || code == 86) {
    int r = size / 12 + 1;
    for (int i = 0; i < 3; i++) flake(g, cx - span / 2 + span * i / 2, below + r + (i % 2) * r * 1.4f, r, t > 2 ? t - 1 : 2);
  } else if (code >= 95) {
    bolt(g, cx, below - size * 0.06f, size * 0.36f);
  }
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
