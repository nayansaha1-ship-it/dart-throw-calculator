// Dart angle calculator for the M5StickC Plus2. Works on its own: no phone, Wi-Fi or login.
//
// Aim screen:   Front button = settings, B = set target direction, hold C = switch off
// Settings:     Front button = next page, hold it = back to aiming, B / C = more / less
#include <M5Unified.h>
#include <Preferences.h>
#include "dart.h"
#include "menu.h"
#include "tilt.h"
#include "ui.h"

static Settings S;
static Aim A;
static Tilt T;
static Preferences store;
static M5Canvas screen(&M5.Display);
static float levelOff = 0, farthest = 0, dirZero = 0;
static bool dirSet = false, wasHit = false, sensorOk = false;
static int page = -1;  // -1 is the aim screen
static uint32_t lastUs = 0, lastDraw = 0, lastUse = 0, lastStep = 0, bootMs = 0;
static float idleEl = 0;

constexpr uint32_t VERSION = 1, IDLE_MS = 4 * 60 * 1000;

static float wrap(float a) { return fmodf(a + 540, 360) - 180; }
static float elevation() { return (S.noseTop ? 1 : -1) * (T.elevation() - levelOff); }
static void show() { screen.pushSprite(0, 0); }
static void say(const char* a, const char* b, int ms) { ui::message(screen, a, b); show(); delay(ms); lastUs = micros(); }

static void load() {
  store.begin("dart", false);
  Settings t;
  if (store.getUInt("ver", 0) == VERSION && store.getBytesLength("set") == sizeof t && store.getBytes("set", &t, sizeof t) == sizeof t) {
    const bool good = t.dist >= .5f && t.dist <= 60 && t.speed >= 3 && t.speed <= 40 && t.grams >= 2 && t.grams <= 200 && t.barrel >= 2 && t.barrel <= 30 &&
                      t.h0 >= .2f && t.h0 <= 3 && t.ht >= -5 && t.ht <= 5 && t.wind >= 0 && t.wind <= 60 && t.flights >= 0 && t.flights < 3 && t.windFrom >= 0 && t.windFrom < 8;
    if (good) S = t;
  }
  levelOff = store.getFloat("level", 0);
  if (!(fabsf(levelOff) <= 10)) levelOff = 0;
}
static void save() { store.putBytes("set", &S, sizeof S); store.putUInt("ver", VERSION); }

static bool readSensor(float a[3], float g[3]) {
  if (!M5.Imu.update()) return false;
  const auto d = M5.Imu.getImuData();
  a[0] = d.accel.x; a[1] = d.accel.y; a[2] = d.accel.z;
  g[0] = d.gyro.x; g[1] = d.gyro.y; g[2] = d.gyro.z;
  return true;
}

// Averages the sensor while it lies still. False if it moved.
static bool measureStill(int ms, float bias[3], float& el) {
  float a[3], g[3], sum[3] = {0, 0, 0}, lo[3], hi[3], as[3] = {0, 0, 0};
  int n = 0;
  for (const uint32_t t0 = millis(); millis() - t0 < uint32_t(ms);) {
    if (readSensor(a, g)) {
      for (int i = 0; i < 3; i++) {
        if (!n || g[i] < lo[i]) lo[i] = g[i];
        if (!n || g[i] > hi[i]) hi[i] = g[i];
        sum[i] += g[i]; as[i] += a[i];
      }
      n++;
    }
    delay(2);
  }
  if (n < 20) return false;
  for (int i = 0; i < 3; i++) if (hi[i] - lo[i] > 6 || fabsf(sum[i] / n) > 25) return false;
  for (int i = 0; i < 3; i++) bias[i] = sum[i] / n;
  const float len = sqrtf(as[0] * as[0] + as[1] * as[1] + as[2] * as[2]);
  if (len < 1e-3f) return false;
  el = asinf(fmaxf(-1, fminf(1, as[1] / len))) / dart::RAD;
  return true;
}

static void setLevel() {
  delay(400);  // let the press settle
  say("Keep it still", "Measuring...", 300);
  float b[3], el;
  if (!measureStill(1200, b, el)) return say("It moved", "Lay it down, press B again", 1500);
  if (fabsf(el) > 10) return say("Not flat", "Use a level table, screen up", 1800);
  for (int i = 0; i < 3; i++) T.bias[i] = b[i];
  levelOff = el;
  store.putFloat("level", levelOff);
  T.ready = false;
  say("Level set", "", 900);
}

static void toAim() {
  ui::message(screen, "Working it out", ""); show();
  save();
  A = dart::solve(S);
  page = -1; dirSet = false; wasHit = false; lastUs = micros();
}

static void leavePage() {
  if (page == menu::FAR && farthest > 0) {
    const float v = dart::speedFromThrow(S, farthest);
    if (v >= 3) { S.speed = roundf(v * 10) / 10; char t[32]; snprintf(t, sizeof t, "%.1f m/s", S.speed); say(t, "is now your throwing speed", 1500); }
    else say("Can't use that", v == 0 ? "Too far for this dart" : "Too short for a speed", 1500);
    farthest = 0;
  }
}

static void settingsButtons() {
  if (M5.BtnA.wasHold()) { leavePage(); return toAim(); }
  if (M5.BtnA.wasClicked()) {
    leavePage();
    page++;
    if (page == menu::WINDDIR && S.wind == 0) page++;
    if (page >= menu::COUNT) toAim();
    return;
  }
  if (page == menu::LEVEL) { if (M5.BtnB.wasPressed()) setLevel(); return; }
  const int dir = M5.BtnB.isPressed() ? 1 : M5.BtnPWR.isPressed() ? -1 : 0;
  if (!dir) return;
  auto& b = dir > 0 ? M5.BtnB : M5.BtnPWR;
  const uint32_t now = millis();
  if (b.wasPressed()) { menu::change(S, farthest, page, dir, 1); lastStep = now; return; }
  const bool number = page != menu::SETUP && page != menu::FLIGHTS && page != menu::WINDDIR && page != menu::NOSE && page != menu::SOUND;
  if (number && b.pressedFor(500) && now - lastStep > 90) {
    menu::change(S, farthest, page, dir, b.pressedFor(2500) ? 20 : b.pressedFor(1300) ? 5 : 1);
    lastStep = now;
  }
}

static void aimButtons() {
  if (M5.BtnA.wasClicked()) { page = 0; return; }
  if (M5.BtnB.wasClicked() && A.ok) { dirZero = T.heading; dirSet = true; }
  if (M5.BtnPWR.pressedFor(1500) && millis() - bootMs > 4000) { say("Bye", "Hold C to switch on again", 900); M5.Power.powerOff(); }
}

void setup() {
  auto cfg = M5.config();
  M5.begin(cfg);
  M5.Display.setRotation(1);
  M5.Display.setBrightness(110);
  M5.Speaker.setVolume(140);
  screen.setColorDepth(16);
  screen.createSprite(240, 135);
  load();
  sensorOk = M5.Imu.isEnabled();
  ui::message(screen, "Dart angle", sensorOk ? "Hold still for a moment" : "Motion sensor not found"); show();
  float b[3], el;
  if (sensorOk && measureStill(900, b, el)) for (int i = 0; i < 3; i++) T.bias[i] = b[i];
  if (!sensorOk) delay(2500);
  A = dart::solve(S);
  bootMs = lastUse = millis();
  lastUs = micros();
}

void loop() {
  M5.update();
  float a[3], g[3];
  if (sensorOk && readSensor(a, g)) {
    const uint32_t us = micros();
    T.update(a, g, fminf(.1f, (us - lastUs) * 1e-6f));
    lastUs = us;
  }
  const uint32_t now = millis();
  if (M5.BtnA.isPressed() || M5.BtnB.isPressed() || M5.BtnPWR.isPressed()) lastUse = now;
  page < 0 ? aimButtons() : settingsButtons();

  const float e = elevation();
  if (fabsf(e - idleEl) > 4) { idleEl = e; lastUse = millis(); }
  if (millis() - lastUse > IDLE_MS && lastUse < millis()) { if (page >= 0) save(); say("Switching off", "Hold C to switch on again", 1500); M5.Power.powerOff(); lastUse = millis(); }

  if (now - lastDraw < 40) { delay(1); return; }
  lastDraw = now;
  // Keep the text upright whichever side the device is held on.
  const int rot = M5.Display.getRotation();
  if (T.up[0] > .45f && rot != 1) M5.Display.setRotation(1);
  if (T.up[0] < -.45f && rot != 3) M5.Display.setRotation(3);
  if (page >= 0) {
    const auto p = menu::page(S, farthest, page);
    ui::item(screen, p.name, p.value, p.note, page, menu::COUNT, p.change);
  } else if (!sensorOk) {
    ui::message(screen, "No tilt sensor", "Restart it and try again");
  } else {
    const bool hit = A.ok && fabsf(e - A.angle) <= 1;
    if (hit && !wasHit && S.sound) M5.Speaker.tone(2600, 70);
    wasHit = A.ok && fabsf(e - A.angle) <= (wasHit ? 1.3f : 1);
    ui::aim(screen, S, A, e, dirSet, wrap(A.side - wrap(T.heading - dirZero)), M5.Power.getBatteryLevel());
  }
  show();
}
