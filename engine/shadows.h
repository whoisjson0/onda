// shadows.h: what a triangle does on a shadow map, in C for both engines. The chip takes it from
// here (cli/bridge.c), raster.onda by way of glue.c.
#pragma once
#include "internal.h"

// How far outside each side a triangle still casts, so that no light falls between two of them: a
// hundredth of its height over that side, but at most half a map point. In shares of the height;
// side i lies opposite corner i.
static inline void margins(const float *x, const float *y, float area, float *beyond) {
  for (int i = 0; i < 3; i++) {
    int j = (i + 1) % 3, k = (i + 2) % 3;
    float dx = x[k] - x[j], dy = y[k] - y[j];
    beyond[i] = film.early ? .01f : fminf(.01f, .5f * sqrtf(dx * dx + dy * dy) / fabsf(area));
  }
}

// Does a triangle cover the middle of a map point? x, y, d: its projected corners. If so, d_there
// is how far towards the sun it is there.
static inline int casts_on(const float *x, const float *y, const float *d, float area,
                           const float *beyond, int X, int Y, float *d_there) {
  float px = X + .5f, py = Y + .5f;
  float v = ((px - x[0]) * (y[2] - y[0]) - (x[2] - x[0]) * (py - y[0])) / area,
        w = ((x[1] - x[0]) * (py - y[0]) - (px - x[0]) * (y[1] - y[0])) / area;
  if (v < -beyond[1] || w < -beyond[2] || v + w > 1 + beyond[0])
    return 0;
  *d_there = d[0] + v * (d[1] - d[0]) + w * (d[2] - d[0]);
  return 1;
}

static inline int casts_now(const Frame *f, const Tri *t, int is_still) {
  int casts =
      is_still ? t->mat != GROUND : f->all_cast || (materials[t->mat].flags | t->bits) & CASTS;
  if (!casts || t->bits & HIDDEN || materials[t->mat].flags & FADES)
    return 0;
  // its first corner alone does not tell whether a triangle reaches the map
  return !film.early || !(fabsf(t->p[0].x - f->shadow_at.x) > f->shadow_size * 2.4f ||
                          fabsf(t->p[0].z - f->shadow_at.z) > f->shadow_size * 2);
}
