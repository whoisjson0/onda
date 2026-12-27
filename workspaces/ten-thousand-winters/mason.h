// mason.h: simple solids to build with: boxes, walls, roofs, towers, timbers, and walls that grow
// course by course. Plain C, not for paints.
#pragma once
#include "valley.h"

static inline V on_ground(float x, float z, float up) { return v3(x, ground_at(x, z) + up, z); }
static inline V aside(float turn) { return v3(cosf(turn), 0, -sinf(turn)); }  // a thing's own x
static inline V ahead(float turn) { return v3(sinf(turn), 0, cosf(turn)); }   // its own z

// A flat face, turned away from `inside`
static inline void face3(Frame *f, V a, V b, V c, V inside, Part p) {
  V n = cross(sub(b, a), sub(c, a));
  if (dot(n, n) < 1e-9f)
    return;
  n = norm(n);
  if (dot(n, sub(a, inside)) < 0)
    n = mul(n, -1);
  tri(f, a, b, c, n, n, n, a, b, c, p);
}
static inline void face4(Frame *f, V a, V b, V c, V d, V inside, Part p) {
  face3(f, a, b, c, inside, p);
  face3(f, a, c, d, inside, p);
}

// A box standing on foot: half widths hx, hz, height h
static inline void block(Frame *f, V foot, float hx, float h, float hz, float turn, Part p) {
  if (h > .01f)
    box(f, add(foot, v3(0, h / 2, 0)), mul(aside(turn), hx), v3(0, h / 2, 0), mul(ahead(turn), hz),
        p);
}

// A round body: r0 below, r1 above (0: a cone), standing on foot, closed on top
static inline void drum(
    Frame *f, V foot, float r0, float r1, float h, int sides, float turn, Part p) {
  if (h < .01f)
    return;
  V top = add(foot, v3(0, h, 0));
  float up = (r0 - r1) / h;
  p.grain = GRAIN_Y;
  for (int i = 0; i < sides; i++) {
    float a = turn + i * 6.28319f / sides, b = turn + (i + 1) * 6.28319f / sides;
    V u = v3(cosf(a), 0, sinf(a)), v = v3(cosf(b), 0, sinf(b));
    V nu = norm(add(u, v3(0, up, 0))), nv = norm(add(v, v3(0, up, 0)));
    V A = mad(foot, u, r0), B = mad(foot, v, r0), C = mad(top, v, r1), D = mad(top, u, r1);
    tri(f, A, B, C, nu, nv, nv, A, B, C, p);
    if (r1 > 0) {
      tri(f, A, C, D, nu, nv, nu, A, C, D, p);
      V n = v3(0, 1, 0);
      tri(f, D, C, top, n, n, n, D, C, top, p);
    }
  }
}

// A roof with its ridge along the thing's own z: eaves at the height of foot
static inline void saddle(
    Frame *f, V foot, float hx, float h, float hz, float turn, Part roof, Part gable) {
  if (h < .01f)
    return;
  V x = mul(aside(turn), hx), z = mul(ahead(turn), hz), up = v3(0, h, 0);
  V a = sub(sub(foot, x), z), b = sub(add(foot, x), z), c = add(add(foot, x), z),
    d = add(sub(foot, x), z);
  V r = add(sub(foot, z), up), s = add(add(foot, z), up), in = mad(foot, up, .3f);
  face4(f, a, d, s, r, in, roof);
  face4(f, b, c, s, r, in, roof);
  face3(f, a, b, r, in, gable);
  face3(f, d, c, s, in, gable);
}

// A house: walls, roof over them that stands out a little
static inline void house(
    Frame *f, V foot, float hx, float wall, float roof, float hz, float turn, Part w, Part r) {
  block(f, foot, hx, wall, hz, turn, w);
  saddle(f, add(foot, v3(0, wall, 0)), hx * 1.16f, roof, hz * 1.08f, turn, r, w);
}

// A square timber from a to b. w is HALF its width; beam() in build.h takes the whole width
static inline void spar(Frame *f, V a, V b, float w, Part p) {
  V d = sub(b, a);
  if (dot(d, d) < 1e-4f)
    return;
  V y = norm(d), x = norm(cross(y, fabsf(y.y) > .9f ? v3(1, 0, 0) : v3(0, 1, 0))), z = cross(x, y);
  box(f, mul(add(a, b), .5f), mul(x, w), mul(d, .5f), mul(z, w), p);
}


// Height reached by a wall that goes up course by course, k 0..1
static inline float courses(float h, float each, float k) {
  if (k >= 1)
    return h;
  if (k <= 0)
    return 0;
  float n = h * k / each, i = floorf(n);
  return fminf(h, each * (i + smooth(0, .45f, n - i)));
}
