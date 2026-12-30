// The settings pages: names, limits, steps and how each value reads.
#pragma once
#include <stdio.h>
#include <string.h>
#include "dart.h"

namespace menu {
enum Id { SETUP, DIST, SPEED, FAR, RELEASE, TARGET, WEIGHT, BARREL, FLIGHTS, WIND, WINDDIR, NOSE, SOUND, LEVEL, COUNT };

struct Page { char name[28], value[24], note[44]; const char* change; };

inline float limit(float v, float lo, float hi) { return v < lo ? lo : v > hi ? hi : v; }
inline float tidy(float v, float step) { return roundf(v / step) * step; }
inline int preset(const Settings& s) {
  auto is = [&](float d, float a, float b) { return fabsf(s.dist - d) < .005f && fabsf(s.h0 - a) < .005f && fabsf(s.ht - b) < .005f; };
  return is(2.37f, 1.6f, 1.73f) ? 0 : is(20, 1.6f, 0) ? 1 : 2;
}

// dir is +1 or -1, fast is 1, 5 or 20 while a button is held
inline void change(Settings& s, float& farthest, int id, int dir, int fast) {
  const int f = dir * fast;
  switch (id) {
    case SETUP:
      if (preset(s) == 0) { s.dist = 20; s.speed = 18; s.h0 = 1.6f; s.ht = 0; }
      else { s.dist = 2.37f; s.speed = 14; s.h0 = 1.6f; s.ht = 1.73f; }
      break;
    case DIST: { const float st = s.dist + dir * .001f < 5 ? .01f : .1f; s.dist = limit(tidy(s.dist + f * st, st), .5f, 60); break; }
    case SPEED: s.speed = limit(tidy(s.speed + f * .1f, .1f), 3, 40); break;
    case FAR: farthest = limit(tidy(farthest + f * .5f, .5f), 0, 60); break;
    case RELEASE: s.h0 = limit(tidy(s.h0 + f * .01f, .01f), .2f, 3); break;
    case TARGET: s.ht = limit(tidy(s.ht + f * .01f, .01f), -5, 5); break;
    case WEIGHT: s.grams = limit(s.grams + f * .5f, 2, 200); break;
    case BARREL: s.barrel = limit(s.barrel + f * .5f, 2, 30); break;
    case FLIGHTS: s.flights = (s.flights + dir + 3) % 3; break;
    case WIND: s.wind = limit(s.wind + f, 0, 60); break;
    case WINDDIR: s.windFrom = (s.windFrom + dir + 8) % 8; break;
    case NOSE: s.noseTop = !s.noseTop; break;
    case SOUND: s.sound = !s.sound; break;
  }
}

inline Page page(const Settings& s, float farthest, int id) {
  static const char* const names[] = {"Setup", "Distance", "Throwing speed", "Farthest throw", "Release height", "Target height", "Dart weight",
                                      "Barrel width", "Flights", "Wind speed", "Wind from", "Pointing end", "Beep", "Set level"};
  static const char* const from[] = {"Behind", "Behind right", "Right", "Front right", "Front", "Front left", "Left", "Behind left"};
  Page p;
  p.change = "B: +    C: -";
  strcpy(p.name, names[id]); p.value[0] = p.note[0] = 0;
  auto val = [&](const char* f, float v) { snprintf(p.value, sizeof p.value, f, fabsf(v) < .005f ? 0.0f : v); };
  auto say = [&](const char* v) { snprintf(p.value, sizeof p.value, "%s", v); };
  auto note = [&](const char* v) { snprintf(p.note, sizeof p.note, "%s", v); };
  switch (id) {
    case SETUP: say(preset(s) == 0 ? "Dartboard" : preset(s) == 1 ? "Outdoor" : "My own"); note(preset(s) == 0 ? "2.37 m, bullseye at 1.73 m" : preset(s) == 1 ? "20 m, target on the ground" : "Uses the numbers you set"); p.change = "B: change"; break;
    case DIST: val("%.2f m", s.dist); note("Hold B or C to go faster"); break;
    case SPEED: val("%.1f m/s", s.speed); snprintf(p.note, sizeof p.note, "= %.0f km/h", s.speed * 3.6f); break;
    case FAR: if (farthest > 0) val("%.1f m", farthest); else say("Not used"); note("Flat ground. Sets your speed"); break;
    case RELEASE: val("%.2f m", s.h0); note("Your hand, above the ground"); break;
    case TARGET: val("%.2f m", s.ht); note("Ground 0, bullseye 1.73"); break;
    case WEIGHT: val("%.1f g", s.grams); break;
    case BARREL: val("%.1f mm", s.barrel); note("At its thickest"); break;
    case FLIGHTS: say(s.flights == 0 ? "Slim" : s.flights == 1 ? "Standard" : "Large"); note("The fins at the back"); break;
    case WIND: val("%.0f km/h", s.wind); break;
    case WINDDIR: say(from[s.windFrom]); note("As you face the target"); break;
    case NOSE: say(s.noseTop ? "Top" : "USB end"); note("The end that faces the target"); p.change = "B: change"; break;
    case SOUND: say(s.sound ? "On" : "Off"); note("When you reach the angle"); p.change = "B: change"; break;
    case LEVEL: say("Lay it flat"); note("Screen up, then press B"); p.change = "B: set"; break;
  }
  return p;
}
}  // namespace menu
