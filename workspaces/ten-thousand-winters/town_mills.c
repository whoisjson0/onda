// town_mills.c: windmills, one a beat from 26.1: five on the skyline of the western spur, three at
// the water.
#include "town.h"
#include "build.h"

static const V UP = {0, 1, 0};
typedef struct { V foot; float size, born, gone; } Mill;
enum { MILLS = 8 };
static Mill mills[MILLS];

// stand on the spur where the camera of T 65 sees its edge against the sky
void town_mills_scenery(Frame *f) {
  (void)f;
  static const float aim[5] = {277.5f, 281.5f, 285.5f, 288.6f, 292.5f};
  V eye = eye_at(65.6f);
  for (int i = 0; i < 5; i++) {
    float a = aim[i] * .0174533f, best = -1;
    V at_ = eye;
    for (float d = 560; d < 1050; d += 8) {
      float x = eye.x + d * sinf(a), z = eye.z + d * cosf(a), y = ground_at(x, z),
            up = (y - eye.y) / d;
      if (up > best)
        best = up, at_ = v3(x, y, z);
    }
    mills[i] = (Mill){at_, 1.6f + .15f * rnd(i, 1, 95), at(26, 1) + i * BEAT, 86 + i * BEAT};
  }
  mills[5] = (Mill){v3(52, ground_at(52, -368), -368), 1.f, at(25, 1), 70.5f};
  mills[6] = (Mill){v3(36, ground_at(36, -560), -560), 1.08f, at(25, 3), 71};
  // passes before the sun at T 67.3
  mills[7] =
      (Mill){v3(TOWN_NEAR_MILL_X, ground_at(TOWN_NEAR_MILL_X, TOWN_NEAR_MILL_Z), TOWN_NEAR_MILL_Z),
          1.5f, MERE_COMES, 71};
}

static void windmill(Frame *f, int i) {
  const Mill *m = &mills[i];
  float up = life(m->born, .5f, m->gone, 1.2f), S = m->size;
  if (up <= 0 || !seen(f, mad(m->foot, UP, 15 * S), 32 * S))
    return;
  V o = mad(m->foot, UP, -1), to_sun = v3(-.95f, 0, i == 7 ? .62f : .30f + .06f * (i - 3)),
    back = norm(to_sun), front = mul(back, -1), s = beside(front);
  Part wall = part(TOWN_MILL, GRAIN_Y, i * 4), wood = part(TOWN_MILL, GRAIN_X, i * 4 + 1),
       cap = part(TOWN_MILL, GRAIN_X, i * 4 + 2);
  float h = 17 * S * up, base = 2.9f * S * up; // the sails pass .6 S above the rail
  barrel(f, o, mad(o, UP, base), 5.6f * S, 5.2f * S, 8, 0, 1, wood);
  barrel(f, mad(o, UP, base), mad(o, UP, h), 4.9f * S, 3.1f * S, 8, 0, 0, wall);
  // the gallery
  barrel(f, mad(o, UP, base), mad(o, UP, base + .45f * S), 7.2f * S, 7.2f * S, 12, 1, 1, wood);
  for (int k = 0; k < 12; k++) {
    V a = mad(mad(o, UP, base + .4f * S), level(k * .5236f), 7 * S),
      b = mad(mad(o, UP, base + .4f * S), level((k + 1) * .5236f), 7 * S);
    line(f, a, mad(a, UP, 1.3f * S), .14f * S, v3(.22f, .16f, .26f), (Pen){.min = .6f});
    line(f, mad(a, UP, 1.3f * S), mad(b, UP, 1.3f * S), .14f * S, v3(.22f, .16f, .26f),
        (Pen){.min = .6f});
  }
  if (S > 1.3f && i == 7) // windows in the tower, a door above the gallery
    for (int k = 0; k < 8; k++) {
      V out = level(.3927f + k * .7854f), side = beside(out);
      for (int j = 0; j < 2; j++) {
        float y = base + (j ? 7.6f : 1.6f) * S,
              r = lerp(4.9f, 3.1f, (y - base) / (h - base)) * S * .93f;
        if ((k + j) & 1)
          box(f, mad(mad(o, UP, y), out, r), mul(side, .55f * S), mul(UP, (j ? .75f : 1.2f) * S),
              mul(out, .10f), part(TOWN_MILL, GRAIN_Y, i * 4 + 3));
      }
    }
  // the cap: a small boat upside down
  V c = mad(o, UP, h);
  house(f, mad(c, UP, -.3f), mul(front, 4.3f * S), mul(s, 3.0f * S), .8f * S * up, 3.6f * S * up, 0,
      cap, cap);
  // tail pole
  beam(f, mad(c, back, 4 * S), add(mad(o, back, 9.5f * S), mul(UP, base + 1)), .4f * S, wood);
  float turn = now.T * (i == 7 ? .9f : 1.15f) + i * 1.3f, sails = rise(m->born + .45f, .5f);
  V hub = mad(mad(c, UP, 1.6f * S * up), front, 5.4f * S);
  beam(f, mad(hub, front, -3 * S), hub, 1.0f * S, wood);
  if (sails <= 0)
    return;
  for (int k = 0; k < 4; k++) {
    float a = turn + k * 1.5707963f, R = 13.2f * S * sails;
    V arm = add(mul(s, cosf(a)), mul(UP, sinf(a))), side = add(mul(s, -sinf(a)), mul(UP, cosf(a)));
    beam(f, hub, mad(hub, arm, R), .42f * S, part(TOWN_VANE, GRAIN_X, 8));
    V p = mad(hub, arm, 2.6f * S * sails), q = mad(hub, arm, R),
      w = add(mul(side, 2.3f * S * sails), mul(front, .35f * S));
    face(f, p, q, add(q, w), add(p, w), front, 0, 10.6f, 0, 2.3f, 0,
        part(TOWN_VANE, GRAIN_X, 1 + (k & 1)));
  }
}
void town_mills_world(Frame *f) {
  if (now.T > MERE_COMES && now.T < 92)
    for (int i = 0; i < MILLS; i++)
      windmill(f, i);
}

V town_paint_mill(const Frame *f, Spot *s) {
  int kind = s->id & 3;
  if (kind == 3 && now.T > 62) { // somebody is at home
    s->glow = 1;
    return v3(1, .74f, .34f);
  }
  V c = kind == 0 ? v3(.72f, .60f, .52f) : kind == 1 ? v3(.44f, .28f, .26f) : v3(.36f, .24f, .28f);
  if (now.T > 62) // black against the low sun
    c = mul(c, lerp(1, .55f, smooth(62, 66, now.T)));
  return coat(f, s, mul(c, 1 + .10f * s->jn));
}
V town_paint_vane(const Frame *f, Spot *s) {
  V c = v3(.40f, .27f, .24f);
  if (s->id >= 8)
    return coat(f, s, c);
  // laths, and cloth between them
  float u = s->local.x, v = s->local.y, px = f->cam.f * 540 / f->cam.cy / s->dist;
  float bar = fabsf(u / .88f - floorf(u / .88f + .5f)) * .88f, rail = fabsf(v - 1.05f);
  if (bar < .10f || v > 2.12f || (rail < .06f && px > 7))
    return coat(f, s, mul(c, .7f));
  c = s->id == 1 ? v3(.95f, .82f, .62f) : v3(.88f, .66f, .46f);
  V to = norm(sub(s->p, f->cam.o));
  float behind = smooth(.6f, .98f, dot(to, f->sun)) * smooth(74, 70, now.T);
  Spot q = *s;
  q.tone = 0; // the low sun falls through the cloth
  return mix(coat(f, s, c), coat(f, &q, c), .75f * behind);
}
