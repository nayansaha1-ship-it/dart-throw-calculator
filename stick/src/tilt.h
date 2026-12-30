// Turns gyro + accelerometer readings into the tilt and heading of the device's long axis.
// Axes: x right, y towards the top edge, z out of the screen.
#pragma once
#include <math.h>

struct Tilt {
  float up[3] = {0, 0, 1};    // direction of "up", seen from the device
  float bias[3] = {0, 0, 0};  // gyro reading when still, deg/s
  float heading = 0;          // degrees, clockwise, drifts slowly
  bool ready = false;

  void update(const float a[3], const float gyro[3], float dt) {
    const float n = sqrtf(a[0] * a[0] + a[1] * a[1] + a[2] * a[2]);
    if (n < 0.01f) return;
    if (!ready) { for (int i = 0; i < 3; i++) up[i] = a[i] / n; ready = true; return; }
    const float R = 0.017453293f;
    const float w[3] = {(gyro[0] - bias[0]) * R, (gyro[1] - bias[1]) * R, (gyro[2] - bias[2]) * R};
    const float hor = 1 - up[1] * up[1];
    if (hor > 0.03f) heading -= (w[0] * up[0] + w[1] * up[1] + w[2] * up[2] - up[1] * w[1]) / hor * dt / R;
    heading = fmodf(heading + 540, 360) - 180;
    const float u[3] = {up[0], up[1], up[2]};
    up[0] += (u[1] * w[2] - u[2] * w[1]) * dt;
    up[1] += (u[2] * w[0] - u[0] * w[2]) * dt;
    up[2] += (u[0] * w[1] - u[1] * w[0]) * dt;
    if (fabsf(n - 1) < 0.15f) {  // trust gravity only when the hand is not accelerating
      const float k = fminf(1, dt / 0.4f);
      for (int i = 0; i < 3; i++) up[i] += (a[i] / n - up[i]) * k;
    }
    const float m = sqrtf(up[0] * up[0] + up[1] * up[1] + up[2] * up[2]);
    for (int i = 0; i < 3; i++) up[i] /= m;
  }
  float elevation() const { return asinf(fmaxf(-1, fminf(1, up[1]))) / 0.017453293f; }  // top edge, degrees
};
