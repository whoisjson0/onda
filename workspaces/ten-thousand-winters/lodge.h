// lodge.h: the masons' lodge of minster.c and castle.c: solids that are cut off where they are not
// built yet, and that go down together. Plain C, not for paints, but for stone_shade(). Each of the
// two files has its own cut, sweep, base and sunk.
#pragma once
#include "city.h"
#include "mason.h"

// The power cut takes castle and cathedral in one moment, with the district between them: just
// before the avenue
static inline int floodlit(void) { return now.T < city_out_at(60, 60); }

// For paints, after coat(): pale stone in the shade keeps its planes apart. What looks north has
// the light of the sky, what looks east is deeper and warm; against the evening sun the lilac loses
// its red
static inline V stone_shade(const Spot *s, V c) {
  if (s->tone != 2 || now.T > 80)
    return c;
  float side = clamp(1.6f * fabsf(fabsf(s->n.z) - fabsf(s->n.x)), 0, 1) * (s->n.y < .5f ? 1 : 0),
        late = smooth(50, 54, now.T) * smooth(72, 66, now.T);
  c = mulv(c, mix(v3(1, 1, 1), v3(.97f, 1.15f, 1.06f), late));
  return mulv(c, mix(v3(1, 1, 1),
                     s->n.z > fabsf(s->n.x) ? v3(.98f, 1.10f, 1.16f) : v3(.98f, .88f, .86f), side));
}

static float base, sunk;     // height of the ground there; how far all has gone down
static float cut = 1e9f;     // only what lies below this height (over the ground) stands yet
static float sweep = -1e9f;  // only what lies east of this x

// axis 0: keep x > edge; 1: keep y < edge
static inline int clip(V *p, int n, int axis, float edge) {
  V q[8];
  int m = 0;
  for (int i = 0; i < n; i++) {
    V a = p[i], b = p[(i + 1) % n];
    float da = axis ? edge - a.y : a.x - edge, db = axis ? edge - b.y : b.x - edge;
    if (da >= 0)
      q[m++] = a;
    if ((da >= 0) != (db >= 0))
      q[m++] = mix(a, b, da / (da - db));
  }
  for (int i = 0; i < m; i++)
    p[i] = q[i];
  return m;
}
static inline void put(Frame *f, V a, V b, V c, V n, Part p) { // y counts from the ground here
  V q[8] = {a, b, c};
  int m = 3;
  if (a.y > cut || b.y > cut || c.y > cut)
    m = clip(q, m, 1, cut);
  if (m > 2 && (a.x < sweep || b.x < sweep || c.x < sweep))
    m = clip(q, m, 0, sweep);
  for (int i = 0; i < m; i++)
    q[i].y += base - sunk;
  for (int i = 2; i < m; i++)
    tri(f, q[0], q[i - 1], q[i], n, n, n, q[0], q[i - 1], q[i], p);
}
static inline void put4(Frame *f, V a, V b, V c, V d, V n, Part p) {
  put(f, a, b, c, n, p);
  put(f, a, c, d, n, p);
}
static inline V facing(V a, V b, V c, V in) { // normal of abc, away from in
  V n = norm(cross(sub(b, a), sub(c, a)));
  return dot(n, sub(a, in)) < 0 ? mul(n, -1) : n;
}
static inline void out3(Frame *f, V a, V b, V c, V in, Part p) {
  put(f, a, b, c, facing(a, b, c, in), p);
}
static inline void out4(Frame *f, V a, V b, V c, V d, V in, Part p) {
  put4(f, a, b, c, d, facing(a, b, c, in), p);
}

// A block standing on o: half widths along x and along z of its own, turned
static inline void stand(Frame *f, V o, float hx, float h, float hz, float turn, Part p) {
  V x = mul(aside(turn), hx), z = mul(ahead(turn), hz), up = v3(0, h, 0);
  V a = sub(sub(o, x), z), b = sub(add(o, x), z), c = add(add(o, x), z), d = add(sub(o, x), z);
  put4(f, a, b, add(b, up), add(a, up), mul(norm(z), -1), p);
  put4(f, d, c, add(c, up), add(d, up), norm(z), p);
  put4(f, a, d, add(d, up), add(a, up), mul(norm(x), -1), p);
  put4(f, b, c, add(c, up), add(b, up), norm(x), p);
  put4(f, add(a, up), add(b, up), add(c, up), add(d, up), v3(0, 1, 0), p);
}
static inline void rod(Frame *f, V a, V b, float w, Part p) { // square, without ends
  V d = sub(b, a);
  if (dot(d, d) < 1e-4f)
    return;
  V y = norm(d), x = norm(cross(y, fabsf(y.y) > .9f ? v3(.6f, 0, .8f) : v3(0, 1, 0))),
    z = cross(x, y);
  V s[4] = {add(x, z), sub(z, x), mul(add(x, z), -1), sub(x, z)};
  for (int i = 0; i < 4; i++) {
    V u = mul(s[i], w), v = mul(s[(i + 1) & 3], w);
    put4(f, add(a, u), add(a, v), add(b, v), add(b, u), norm(add(u, v)), p);
  }
}
static inline void spike(Frame *f, V o, float r, float h, int sides, float turn, Part p) {
  V top = add(o, v3(0, h, 0));
  for (int i = 0; i < sides; i++) {
    float a = turn + i * 6.28319f / sides, b = turn + (i + 1) * 6.28319f / sides;
    out3(f, add(o, v3(r * cosf(a), 0, r * sinf(a))), add(o, v3(r * cosf(b), 0, r * sinf(b))), top,
        o, p);
  }
}
static inline void knob(Frame *f, V o, float r, Part p) {
  if (r < .02f)
    return;
  V q[6] = {add(o, v3(r, 0, 0)), add(o, v3(0, 0, r)), add(o, v3(-r, 0, 0)), add(o, v3(0, 0, -r)),
      add(o, v3(0, r, 0)), add(o, v3(0, -r, 0))};
  for (int i = 0; i < 4; i++)
    for (int k = 4; k < 6; k++)
      out3(f, q[i], q[(i + 1) & 3], q[k], o, p);
}
// One turn of a crane: a stone leaves its pile, rises, swings in, is set down on the pile behind
// the wall; then the empty hook goes back and, in the last part of the turn, down for the next one.
// No stone is lifted that would not arrive before `gone`: then the hook stays up. turn, reach: 0
// over the first pile .. 1 over the second; y: of the hook
typedef struct { float turn, reach, y; int load; } Haul;
// heights of the hook at the first pile, on the way, at the second
static inline Haul haul(float born, float gone, float takes, float from, float over, float to) {
  float c = fmaxf((now.T - born) / takes, -1), n = floorf(c), u = c - n;
  int on_way = n >= 0 && born + (n + .78f) * takes <= gone,
      next = born + (n + 1.78f) * takes <= gone;
  Haul h = {0, 0, over, on_way && u < .76f};
  if (on_way) {
    h.turn = smooth(.36f, .50f, u) * smooth(.96f, .84f, u),
    h.reach = smooth(.46f, .58f, u) * smooth(.92f, .82f, u);
    if (u < .4f)
      h.y = lerp(from, over, smooth(0, .4f, u));
    else if (u < .84f)
      h.y = lerp(over, to, smooth(.56f, .76f, u) * smooth(.84f, .76f, u));
  }
  if (u > .86f && next)
    h.y = lerp(over, from, smooth(.86f, 1, u));
  return h;
}
// a man in strokes: a stride, shoulders, arms at work; he bends and stands up again
static inline void mason(Frame *f, V o, int id) {
  static const V coats[4] = {
      {.78f, .24f, .20f}, {.26f, .38f, .62f}, {.86f, .70f, .36f}, {.36f, .46f, .30f}};
  o.y += base - sunk;
  float far = len(sub(o, f->cam.o));
  if (far > 190 || !seen(f, o, 2))
    return;
  float bend = .5f + .5f * sinf(now.T * 5 + id * 2.3f),
        stride = .16f + .26f * fabsf(sinf(now.T * 5.5f + id)), a = id * 1.7f;
  V d = ahead(a), side = aside(a), hip = add(o, v3(0, .88f, 0)),
    neck = add(hip, add(mul(d, .42f * bend), v3(0, .66f - .20f * bend, 0)));
  V coat_ = mulv(coats[id & 3], f->lit[1]), dark = mulv(coats[id & 3], f->lit[2]),
    legs = mulv(v3(.36f, .28f, .28f), f->lit[1]), skin = mulv(v3(.96f, .76f, .58f), f->lit[0]);
  Pen thin = {.min = 1, .fade = .02f}, thick = {.min = 1.5f, .fade = .02f};
  for (int s = -1; s <= 1; s += 2)
    line(f, add(mad(mad(o, d, s * stride), side, s * .10f), v3(0, .05f, 0)),
        mad(hip, side, s * .08f), .20f, legs, thin);
  line(f, hip, mad(neck, d, -.03f), .40f, coat_, thick);
  line(f, mad(neck, side, -.24f), mad(neck, side, .24f), .24f, coat_, thin); // shoulders
  if (far < 110)
    for (int s = -1; s <= 1; s += 2) { // arms, one of them with a hammer or a rope
      V hand = add(mad(mad(neck, side, s * .30f), d, .42f),
          v3(0, s * .30f * sinf(now.T * 5 + id * 2.3f) - .22f, 0));
      line(f, mad(neck, side, s * .28f), hand, .13f, s > 0 ? coat_ : dark, thin);
      if (s > 0 && id % 3)
        line(f, hand, add(mad(hand, d, .34f), v3(0, .22f, 0)), .10f, legs, thin);
    }
  V chin = add(neck, v3(0, .20f, 0));
  line(f, chin, add(chin, v3(0, .13f, 0)), .27f, skin, thin);
  if (id % 4 != 1) // a cap or a hood
    line(f, add(mad(chin, d, -.03f), v3(0, .24f, 0)), add(mad(chin, d, .05f), v3(0, .26f, 0)), .25f,
        id & 1 ? dark : mulv(v3(.92f, .84f, .62f), f->lit[1]), thin);
}
