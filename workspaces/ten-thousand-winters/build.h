// build.h: walls, roofs, round towers: the simple shapes town, steam and city are put together
// from. Spot.local of every wall: x metres along it, y metres above its foot, z the number of the
// house.
#pragma once
#include "valley.h"

static inline Part part(int mat, int grain, int id) {
  return (Part){.mat = mat, .grain = grain, .id = id & 65535};
}

// a wall of four corners, a and b below, c above b, d above a; u0..u1, y0..y1: its places along and
// up
static inline void face(
    Frame *f, V a, V b, V c, V d, V n, float u0, float u1, float y0, float y1, float k, Part p) {
  V la = v3(u0, y0, k), lb = v3(u1, y0, k), lc = v3(u1, y1, k), ld = v3(u0, y1, k);
  tri(f, a, b, c, n, n, n, la, lb, lc, p);
  tri(f, a, c, d, n, n, n, la, lc, ld, p);
}

// upright block on the middle of its foot; X, Z half sizes, level; y0: height of the foot above the
// house's own foot
static inline void block(
    Frame *f, V foot, V X, V Z, float h, float y0, float k, Part side, Part top) {
  V up = v3(0, h, 0), nx = norm(X), nz = norm(Z);
  V a = sub(sub(foot, X), Z), b = sub(add(foot, X), Z), c = add(add(foot, X), Z),
    d = add(sub(foot, X), Z);
  float wx = 2 * len(X), wz = 2 * len(Z);
  face(f, a, b, add(b, up), add(a, up), mul(nz, -1), 0, wx, y0, y0 + h, k, side);
  face(f, b, c, add(c, up), add(b, up), nx, wx, wx + wz, y0, y0 + h, k, side);
  face(f, c, d, add(d, up), add(c, up), nz, wx + wz, 2 * wx + wz, y0, y0 + h, k, side);
  face(f, d, a, add(a, up), add(d, up), mul(nx, -1), 2 * wx + wz, 2 * wx + 2 * wz, y0, y0 + h, k,
      side);
  face(f, add(a, up), add(b, up), add(c, up), add(d, up), v3(0, 1, 0), 0, wx, 0, wz, k, top);
}

// house with a saddle roof: X half along the ridge, Z half across it, walls h high, roof r high
static inline void house(
    Frame *f, V foot, V X, V Z, float h, float r, float k, Part wall, Part roof) {
  V up = v3(0, h, 0), nx = norm(X), nz = norm(Z), top = v3(0, h + r, 0);
  V a = sub(sub(foot, X), Z), b = sub(add(foot, X), Z), c = add(add(foot, X), Z),
    d = add(sub(foot, X), Z);
  float wx = 2 * len(X), wz = 2 * len(Z), hz = .5f * wz;
  face(f, a, b, add(b, up), add(a, up), mul(nz, -1), 0, wx, 0, h, k, wall);
  face(f, b, c, add(c, up), add(b, up), nx, 0, wz, 0, h, k, wall);
  face(f, c, d, add(d, up), add(c, up), nz, 0, wx, 0, h, k, wall);
  face(f, d, a, add(a, up), add(d, up), mul(nx, -1), 0, wz, 0, h, k, wall);
  V r0 = add(sub(foot, X), top), r1 = add(add(foot, X), top);
  tri(f, add(b, up), add(c, up), r1, nx, nx, nx, v3(0, h, k), v3(wz, h, k), v3(hz, h + r, k), wall);
  tri(f, add(d, up), add(a, up), r0, mul(nx, -1), mul(nx, -1), mul(nx, -1), v3(0, h, k),
      v3(wz, h, k), v3(hz, h + r, k), wall);
  V over = mul(nx, .5f), drop = mad(mul(nz, .12f * hz), v3(0, 1, 0), -.12f * r),
    n0 = norm(mad(mul(nz, -r), v3(0, 1, 0), hz)), n1 = norm(mad(mul(nz, r), v3(0, 1, 0), hz));
  V dr = v3(-drop.x, drop.y, -drop.z), lift = v3(0, .15f, 0);
  V q0 = add(sub(r0, over), lift), q1 = add(add(r1, over), lift);
  float sl = sqrtf(hz * hz + r * r) * 1.12f;
  face(f, add(add(sub(add(a, up), over), dr), lift), add(add(add(add(b, up), over), dr), lift), q1,
      q0, n0, 0, wx + 1, 0, sl, k, roof);
  face(f, add(add(add(add(c, up), over), drop), lift), add(add(sub(add(d, up), over), drop), lift),
      q0, q1, n1, 0, wx + 1, 0, sl, k, roof);
}

// a round thing that runs from a to b, half as wide as r0 and r1 say; closed at b if cap
static inline void barrel(
    Frame *f, V a, V b, float r0, float r1, int sides, int cap, float k, Part p) {
  V ax = norm(sub(b, a)),
    s = norm(fabsf(ax.y) > .9f ? cross(ax, v3(1, 0, 0)) : cross(ax, v3(0, 1, 0))), t = cross(ax, s);
  float L = len(sub(b, a));
  for (int i = 0; i < sides; i++) {
    float u0 = 6.2831853f * i / sides, u1 = 6.2831853f * (i + 1) / sides;
    V n0 = add(mul(s, cosf(u0)), mul(t, sinf(u0))), n1 = add(mul(s, cosf(u1)), mul(t, sinf(u1)));
    V a0 = mad(a, n0, r0), a1 = mad(a, n1, r0), b0 = mad(b, n0, r1), b1 = mad(b, n1, r1);
    V l0 = v3(u0 * r0, 0, k), l1 = v3(u1 * r0, 0, k), m0 = v3(u0 * r0, L, k),
      m1 = v3(u1 * r0, L, k);
    tri(f, a0, a1, b1, n0, n1, n1, l0, l1, m1, p);
    tri(f, a0, b1, b0, n0, n1, n0, l0, m1, m0, p);
    if (cap)
      tri(f, b, b0, b1, ax, ax, ax, m0, m0, m1, p);
  }
}
// a beam from a to b with a square section, w thick
static inline void beam(Frame *f, V a, V b, float w, Part p) {
  V d = mul(sub(b, a), .5f), ax = norm(d),
    s = norm(fabsf(ax.y) > .9f ? cross(ax, v3(1, 0, 0)) : cross(ax, v3(0, 1, 0)));
  box(f, mad(a, d, 1), d, mul(s, .5f * w), mul(cross(ax, s), .5f * w), p);
}
static inline int on(float T, float from, float to) { return T >= from && T < to; }
// a level direction, and the one across it
static inline V level(float turn) { return v3(cosf(turn), 0, sinf(turn)); }
static inline V beside(V d) { return v3(-d.z, 0, d.x); }
