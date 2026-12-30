// Dart flight maths. Same model as index.html: gravity, air drag and wind, 0.005 s steps.
#pragma once
#include <math.h>

struct Settings {
  float dist = 2.37f, speed = 14, h0 = 1.6f, ht = 1.73f;  // m, m/s, m, m
  float grams = 22, barrel = 7;                           // g, mm
  int flights = 1;                                        // 0 slim, 1 standard, 2 large
  float wind = 0;                                         // km/h
  int windFrom = 0;  // 0 behind, then clockwise in 45 degree steps: 2 right, 4 front, 6 left
  bool noseTop = true, sound = true;
};

struct Aim {
  bool ok = false;
  float angle = 0;  // degrees up from level
  float side = 0;   // degrees, + means aim right of the target
  float reach = 0;  // how far the dart gets when it cannot reach the target
};

namespace dart {
constexpr float RAD = 0.017453293f;
struct Env { float k, wx, wz, H, D; };
struct End { bool hit; float x, y, z, top; };

inline Env makeEnv(const Settings& s) {
  const float w = s.barrel / 1000, fins[] = {0.35e-4f, 0.5e-4f, 1.5e-4f};
  const float area = 0.6f * float(M_PI) * w * w / 4 + fins[s.flights];
  const float W = s.wind / 3.6f, a = s.windFrom * 45 * RAD;
  return {0.5f * 1.2f * area / (s.grams / 1000), W * cosf(a), -W * sinf(a), s.ht - s.h0, s.dist};
}

// x towards the target, y up, z right. Stops at x = D, or when it drops below H.
inline End fly(const Env& e, float v, float th, float ph, float D) {
  const float h = 0.005f;
  float x = 0, y = 0, z = 0, top = 0;
  float u = v * cosf(th) * cosf(ph), q = v * sinf(th), r = v * cosf(th) * sinf(ph);
  for (int n = 0; n < 8000; n++) {
    float a = u - e.wx, b = r - e.wz, s = e.k * sqrtf(a * a + q * q + b * b);
    const float um = u - s * a * h / 2, qm = q - (9.81f + s * q) * h / 2, rm = r - s * b * h / 2;
    a = um - e.wx; b = rm - e.wz; s = e.k * sqrtf(a * a + qm * qm + b * b);
    const float X = x + um * h, Y = y + qm * h, Z = z + rm * h;
    u -= s * a * h; q -= (9.81f + s * qm) * h; r -= s * b * h;
    if (X >= D) { const float f = (D - x) / (X - x); return {true, D, y + (Y - y) * f, z + (Z - z) * f, top}; }
    if (Y < e.H && qm < 0) { const float f = y > e.H ? (y - e.H) / (y - Y) : 0; return {false, x + (X - x) * f, e.H, z + (Z - z) * f, top}; }
    x = X; y = Y; z = Z;
    if (y > top) top = y;
  }
  return {false, x, y, z, top};
}

// Height above the target when passing it, with the sideways aim corrected for wind.
inline float passHeight(const Env& e, float v, float deg, float& ph) {
  ph = 0;
  End o{};
  for (int i = 0; i < 5; i++) {
    o = fly(e, v, deg * RAD, ph, e.D);
    if (!o.hit) return -1;
    if (fabsf(o.z) < 0.002f) break;
    ph -= atan2f(o.z, e.D);
  }
  return o.y - e.H;
}

// The flat throw: the lowest angle that hits.
inline Aim solve(const Settings& s) {
  const Env e = makeEnv(s);
  Aim r;
  float ph, first = 999, step = 1;
  for (float d = -85; d <= 85; d += 1) if (passHeight(e, s.speed, d, ph) >= 0) { first = d; break; }
  if (first > 900) {  // look closely around the angle that carries farthest
    float best = 0, bd = 0;
    for (float d = -85; d <= 85; d += 2) {
      const End o = fly(e, s.speed, d * RAD, 0, 1e9f);
      if (o.top >= e.H && o.x > best) { best = o.x; bd = d; }
    }
    step = 0.1f;
    for (float d = bd - 2; d <= bd + 2; d += step) if (passHeight(e, s.speed, d, ph) >= 0) { first = d; break; }
    if (first > 900) { r.reach = best; return r; }
  }
  float lo = first - step, hi = first;
  for (int i = 0; i < 14; i++) { const float m = (lo + hi) / 2; (passHeight(e, s.speed, m, ph) >= 0 ? hi : lo) = m; }
  passHeight(e, s.speed, hi, ph);
  r.ok = true; r.angle = hi; r.side = ph / RAD;
  return r;
}

// Throwing speed from the farthest throw on flat ground with no wind. 0 if not possible.
inline float speedFromThrow(const Settings& s, float metres) {
  Env e = makeEnv(s);
  e.wx = e.wz = 0; e.H = -s.h0;
  auto reach = [&](float v) { float m = 0; for (float d = 15; d <= 50; d += 5) m = fmaxf(m, fly(e, v, d * RAD, 0, 1e9f).x); return m; };
  float a = 1, b = 40;
  if (reach(b) < metres) return 0;
  for (int i = 0; i < 10; i++) { const float m = (a + b) / 2; (reach(m) < metres ? a : b) = m; }
  return b;
}
}  // namespace dart
