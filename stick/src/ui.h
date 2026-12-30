// Everything drawn on the 240 x 135 screen.
#pragma once
#include <M5GFX.h>
#include <stdio.h>
#include "dart.h"

namespace ui {
constexpr uint32_t BLACK = 0x17181AU, CREAM = 0xF7E7C4U, GREEN = 0x0D6A45U, RED = 0xE0384AU, DIM = 0xA89F8AU;

// Text with a degree ring, since the fonts have no degree sign. Returns the end x.
inline int degText(M5Canvas& c, const char* t, int x, int y, int r) {
  x += c.drawString(t, x, y);
  c.fillArc(x + r + 2, y + r + r / 2 + 1, r, r > 4 ? r - 3 : r - 1, 0, 360);
  return x + 2 * r + 6;
}

inline void aim(M5Canvas& c, const Settings& s, const Aim& a, float el, bool dirSet, float turn, int battery) {
  char t[40];
  const float d = el - a.angle;
  const bool hit = a.ok && fabsf(d) <= 1;
  const bool dirOk = !dirSet || fabsf(turn) <= 1.5f, good = hit && dirOk;
  const uint32_t bg = good ? GREEN : BLACK;
  c.fillScreen(bg);
  c.setTextColor(CREAM);
  c.setTextDatum(textdatum_t::top_left);
  // gauge: dot in the middle band means the angle is right
  c.fillRoundRect(6, 6, 34, 123, 17, CREAM);
  c.fillRoundRect(8, 8, 30, 119, 15, bg);
  if (a.ok) {
    if (!good) c.fillRect(8, 60, 30, 15, GREEN);
    c.fillCircle(23, 67 - int(fmaxf(-46, fminf(46, d * 5))), 11, hit ? CREAM : RED);
  }
  snprintf(t, sizeof t, "%.1f", fabsf(el) < 0.05f ? 0.0f : el);
  c.setFont(&fonts::DejaVu56);
  c.setColor(CREAM);
  degText(c, t, 50, 4, 7);
  c.setFont(&fonts::DejaVu24);
  if (!a.ok) {
    c.drawString("Too far", 52, 66);
    c.setFont(&fonts::DejaVu18);
    snprintf(t, sizeof t, "Gets about %.1f m", a.reach);
    c.drawString(t, 52, 102);
    return;
  }
  if (good) c.drawString("Hold it there", 52, 64);
  else if (hit) c.drawString(turn > 0 ? "Now turn right" : "Now turn left", 52, 64);
  else { snprintf(t, sizeof t, "%s %.0f", d < 0 ? "Raise" : "Lower", fabsf(d)); degText(c, t, 52, 64, 4); }
  c.setFont(&fonts::DejaVu18);
  snprintf(t, sizeof t, "Aim %.1f", a.angle);
  int x = degText(c, t, 52, 92, 3);
  snprintf(t, sizeof t, "%.*f m", s.dist < 10 ? 2 : 1, s.dist);
  c.drawString(t, x + 10, 92);
  c.setFont(&fonts::DejaVu12);
  if (dirSet) {
    if (dirOk) c.drawString("Direction is good", 52, 116);
    else { snprintf(t, sizeof t, "Turn %s %.0f", turn > 0 ? "right" : "left", fabsf(turn)); degText(c, t, 52, 116, 2); }
  } else if (fabsf(a.side) >= 0.3f) c.drawString("At target: press B", 52, 116);
  if (battery >= 0 && battery <= 20) {
    snprintf(t, sizeof t, "%d%%", battery);
    c.setTextDatum(textdatum_t::bottom_right);
    c.drawString(t, 236, 131);
  }
}

inline void item(M5Canvas& c, const char* name, const char* value, const char* note, int i, int n, const char* change) {
  char t[16];
  c.fillScreen(CREAM);
  c.setTextColor(BLACK);
  c.setTextDatum(textdatum_t::top_left);
  c.setFont(&fonts::DejaVu18);
  c.drawString(name, 10, 10);
  c.setTextDatum(textdatum_t::top_right);
  c.setFont(&fonts::DejaVu12);
  snprintf(t, sizeof t, "%d/%d", i + 1, n);
  c.drawString(t, 232, 13);
  c.setTextDatum(textdatum_t::top_left);
  c.setFont(&fonts::DejaVu40);
  if (c.textWidth(value) > 222) c.setFont(&fonts::DejaVu24);
  c.drawString(value, 10, c.fontHeight() > 35 ? 38 : 44);
  c.setFont(&fonts::DejaVu12);
  c.drawString(note, 10, 84);
  c.fillRect(0, 106, 240, 29, BLACK);
  c.setTextColor(CREAM);
  c.drawString("Front: next", 10, 114);
  c.setTextDatum(textdatum_t::top_right);
  c.drawString(change, 230, 114);
}

inline void message(M5Canvas& c, const char* a, const char* b) {
  c.fillScreen(BLACK);
  c.setTextColor(CREAM);
  c.setTextDatum(textdatum_t::top_left);
  c.setFont(&fonts::DejaVu24);
  c.drawString(a, 12, 32);
  c.setFont(&fonts::DejaVu12);
  c.drawString(b, 12, 76);
}
}  // namespace ui
