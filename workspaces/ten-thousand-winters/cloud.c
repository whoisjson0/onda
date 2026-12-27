// cloud.c: the snow that the glacier pushes before it when it comes back.
#include "ice.h"

// The snow that the ice pushes before it when it comes back: one low bank along its whole front,
// from the ground up, nowhere higher than a tenth of the ice
void ice_bank(Frame *f, float front) {
  enum { LONG = 150, DEEP = 7 };
  float T = now.T, grown = smooth(116.1f, 116.8f, T) * smooth(118.5f, 117.5f, T);
  float t = T + .3f * (now.run + SHOWN_SECONDS - T); // it goes on rolling while T lingers
  static V p[LONG + 1][DEEP + 1], n[LONG + 1][DEEP + 1];
  if (grown <= 0)
    return;
  for (int i = 0; i <= LONG; i++)
    for (int j = 0; j <= DEEP; j++) {
      float x = 8 * (i - LONG / 2), v = (float)j / DEEP; // v: 0 at its foot, 1 in the ice
      float rolls = noise(x / 34 + 40, 1.3f * v - .9f * t + 200, 457),
          fine = noise(x / 11 + 60, 3 * v - 1.6f * t + 300, 458);
      float far = 20 + 16 * noise(x / 50 + 40, .5f * t, 459),
          high = 2.4f + 8 * rolls + 2 * fine;
      float z = front + ice_bow(x) - 9 - (4 + far * grown) * (1 - v);
      p[i][j] = v3(x, fminf(ground_at(x, z), 7) - .6f + (.6f + high) * grown * sinf(1.5708f * v),
          z);
    }
  for (int i = 0; i <= LONG; i++)
    for (int j = 0; j <= DEEP; j++) {
      V m = cross(sub(p[i][j < DEEP ? j + 1 : j], p[i][j > 0 ? j - 1 : j]),
          sub(p[i < LONG ? i + 1 : i][j], p[i > 0 ? i - 1 : i][j]));
      n[i][j] = norm(m.y < 0 ? mul(m, -1) : m);
    }
  const Part part = {ICE_BANK, GRAIN_X, 7, 0};
  for (int i = 0; i < LONG; i++)
    for (int j = 0; j < DEEP; j++) {
      V a = p[i][j], b = p[i + 1][j], c = p[i + 1][j + 1], d = p[i][j + 1];
      if (!seen(f, a, 14))
        continue;
      tri(f, a, b, c, n[i][j], n[i + 1][j], n[i + 1][j + 1], a, b, c, part);
      tri(f, a, c, d, n[i][j], n[i + 1][j + 1], n[i][j + 1], a, c, d, part);
    }
}
V ice_paint_bank(const Frame *f, Spot *s) {
  float light = .66f + 1.0f * (ice_sky(s->n) - ice_sky(v3(0, 1, 0))) + .10f * s->jn;
  return ice_snow_light(f, light > .62f ? .92f : light > .44f ? .70f : .52f);
}
