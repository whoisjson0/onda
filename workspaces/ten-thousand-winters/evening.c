// evening.c: who is out in the street of gas lamps, T 80 to 87: people with hats and bonnets, cabs,
// the lamplighters, a crowd at the tram's stop, boys with a hoop, shops; umbrellas when the rain
// begins
#include "steam.h"
#include "city.h"
#include "evening.h"
#include "build.h"

// colours of steam_paint_iron
enum { NIGHT = 10, WINE, BLUE, TAN, LINEN, SKIN, BAY, FAWN, MOSS, STRAW };
static Part stuff(int id) { return part(STEAM_IRON, GRAIN_Y, id); }
// the last arches of the viaduct close before the street: all are there, whole, and from then on
// only move
#define OUT_FROM 72.12f
#define OUT_TO 86.4f // the cars come
#define RAIN 84.8f

// ---- colours ------------------------------------------------------------------------------------
// where a figure keeps the lamp's light off the road
V evening_paint_shade(const Frame *f, Spot *s) {
  s->tone = 2;
  return mul(coat(f, s, v3(.40f, .36f, .46f)), .80f);
}
static float shop_lit(int id);
// local: metres along the window, metres up, number of the shop
V evening_paint_shop(const Frame *f, Spot *s) {
  int id = (int)(s->local.z + .5f), col = floori(s->local.x / .34f),
      row = floori(s->local.y / .62f);
  float a = s->local.x / .34f - col, b = s->local.y / .62f - row, k = rnd(col, row, id),
        pane = s->local.x / 1.1f - floorf(s->local.x / 1.1f);
  // dark still, only its bars are seen
  if (now.T < shop_lit(id) + .2f * rnd(floori(s->local.x / 1.1f), id, 83))
    return coat(f, s, pane < .07f || b < .10f ? v3(.38f, .18f, .13f) : v3(.24f, .22f, .34f));
  s->glow = 1;
  if (pane < .07f || b < .10f)
    return v3(.38f, .18f, .13f); // bars and shelves
  // what is for sale
  if (row < 3 && k > .25f && b < .35f + .5f * rnd(col, row, id + 7) && a > .12f && a < .88f) {
    static const V goods[6] = {{.82f, .26f, .16f}, {.92f, .56f, .20f}, {.40f, .46f, .40f},
        {.62f, .20f, .22f}, {.96f, .88f, .66f}, {.44f, .30f, .24f}};
    return goods[(int)(5.99f * rnd(col, row, id + 13))];
  }
  return s->jn > .1f ? v3(1, .88f, .54f) : v3(1, .76f, .38f);
}
V evening_paint_silk(const Frame *f, Spot *s) { // an umbrella: wet, with the lamps on it
  static const V silk[6] = {{.20f, .17f, .30f}, {.60f, .16f, .22f}, {.20f, .36f, .52f},
      {.24f, .20f, .34f}, {.86f, .60f, .26f}, {.22f, .42f, .38f}};
  V c = silk[s->id % 6];
  float g = steam_gaslight(s->p, s->n) + .06f * s->jn;
  V got = add(coat(f, s, c), mul(f->lit[1], s->n.y > .8f && s->jn > .1f ? .10f : .03f));
  return g < .2f ? got : mix(got, mulv(c, v3(1.7f, 1.15f, .62f)), g > .45f ? .9f : .55f);
}

// ---- light and shadow on the ground -------------------------------------------------------------
// just over the strokes of light of gas_lamps()
static float above(void) { return lerp(.24f, .44f, smooth(84, 85, now.T)); }
// away from the lamps on both sides of it: it turns and grows as one passes them
static void shadow(Frame *f, V o, float high, float wide) {
  int i = floori((o.z + 842) / GAS_STEP);
  for (int q = 0; q < 2; q++) {
    int n = i + q;
    float x = o.x < 0 ? -GAS_X : GAS_X,
          lit = n >= 0 && n < GAS_PAIRS ? smooth(gas_born(n), gas_born(n) + .3f, now.T) *
                                              (1 - smooth(gas_gone(n), gas_gone(n) + .3f, now.T))
                                        : 0;
    V d = v3(o.x - x, 0, o.z - gas_z(n));
    float r = len(d);
    if (lit < .1f || r > 12.5f || r < .15f)
      continue;
    d = mul(d, 1 / r);
    float l = fminf(high * r / fmaxf(.8f, 4.1f - high), 7) * lit * smooth(12.5f, 9, r);
    V s = beside(d), Y = v3(0, 1, 0), a = mad(o, d, .1f), b = mad(o, d, .72f * l), e = mad(o, d, l);
    a.y = ground_at(a.x, a.z) + above(), b.y = ground_at(b.x, b.z) + above(),
    e.y = ground_at(e.x, e.z) + above();
    Part p = part(EVENING_SHADE, GRAIN_Y, 0);
    quad(f, mad(a, s, .7f * wide), mad(b, s, 1.1f * wide), mad(b, s, -1.1f * wide),
        mad(a, s, -.7f * wide), Y, p);
    quad(f, mad(b, s, .5f * wide), mad(e, s, .6f * wide), mad(e, s, -.6f * wide),
        mad(b, s, -.5f * wide), Y, p);
  }
}
// light that falls on the ground from o on, towards d, in single strokes
static void spill(Frame *f, V o, V d, float wide, float reach, float k, int many, int id) {
  V s = beside(d), Y = v3(0, 1, 0);
  for (int i = 0; i < many; i++) {
    float u = rnd(i, id, 84), v = 2 * rnd(i, id, 85) - 1, half = (.35f + .5f * rnd(i, id, 86)) * k,
          w = .06f + .06f * rnd(i, id, 87);
    V m = mad(mad(o, d, reach * u * k), s, v * wide * (1 + .5f * u));
    m.y = ground_at(m.x, m.z) + above() - .06f;
    V l = v3(.6f + 5.2f * u, rnd(i, id, 88), 0), p0 = mad(m, d, -half), p1 = mad(m, d, half);
    tri(f, p0, mad(m, s, -w), mad(m, s, w), Y, Y, Y, l, l, l, part(STEAM_LAMP, GRAIN_X, 7));
    tri(f, p1, mad(m, s, -w), mad(m, s, w), Y, Y, Y, l, l, l, part(STEAM_LAMP, GRAIN_X, 7));
  }
}
// open: 0 a stick .. 1 a roof of eight fields
static void umbrella(Frame *f, V hand, float k, float open, int id) {
  if (open <= 0)
    return;
  V Y = v3(0, 1, 0), top = mad(hand, Y, .95f * k);
  float r = lerp(.08f, .74f, open) * k, low = lerp(.85f, .30f, open) * k;
  beam(f, mad(hand, Y, -.1f), mad(top, Y, .1f * k), .035f, stuff(NIGHT));
  for (int i = 0; i < 8; i++) {
    float a = i * .785398f + id, b = a + .785398f;
    V u = v3(cosf(a), 0, sinf(a)), v = v3(cosf(b), 0, sinf(b));
    V p = mad(mad(top, u, .58f * r), Y, -.28f * low),
      q = mad(mad(top, v, .58f * r), Y, -.28f * low), P = mad(mad(top, u, r), Y, -low),
      Q = mad(mad(top, v, r), Y, -low);
    V n0 = norm(add(mul(add(u, v), .25f), v3(0, 1, 0))), n1 = norm(add(add(u, v), v3(0, 1.2f, 0)));
    Part silk = part(EVENING_SILK, GRAIN_Y, id);
    tri(f, top, p, q, n0, n0, n0, top, p, q, silk);
    quad(f, p, P, Q, q, n1, silk);
  }
}

// k: 1 grown up; lift: the right arm, 0 down, 1 up
static void somebody(Frame *f, V o, V d, float walk, int id, float k, float lift) {
  if (k < .05f || !seen(f, o, 3))
    return;
  float far = len(sub(o, f->cam.o)),
        wet = k > .8f && rnd(id, 8, 79) < .72f ? RAIN + .1f + 1.1f * rnd(id, 9, 79) : 1e9f,
        open = rise(wet, .22f);
  if (far < 130)
    shadow(f, o, (open > .5f ? 2.1f : 1.75f) * k, (open > .5f ? .5f : .26f) * k);
  if (open > 0)
    lift = fmaxf(lift, .45f * fminf(open, 1));
  V s = beside(d), Y = v3(0, 1, 0);
  static const int coats[8] = {NIGHT, WINE, NIGHT, TAN, BLUE, NIGHT, MOSS, BAY};
  int lady = id < 1800 && rnd(id, 1, 79) < .45f, coat_ = coats[(int)(7.99f * rnd(id, 2, 79))];
  float step = .24f * sinf(walk), bob = .03f * fabsf(cosf(walk));
  V hip = mad(o, Y, (.86f + bob) * k), neck = mad(mad(o, Y, (1.46f + bob) * k), d, .05f * k),
    head = mad(neck, Y, .17f * k);
  if (lady) { // a wide skirt, a shawl, a bonnet
    barrel(f, mad(o, Y, .04f * k), hip, .46f * k, .19f * k, 9, 0, 1,
        stuff(coat_ == NIGHT ? WINE : coat_));
    barrel(f, hip, neck, .19f * k, .15f * k, 8, 1, 1, stuff(coat_));
    barrel(f, mad(hip, Y, .25f * k), mad(neck, Y, .02f * k), .30f * k, .13f * k, 8, 0, 1,
        stuff(id & 1 ? LINEN : BLUE));
    barrel(f, mad(head, d, -.10f * k), mad(head, d, .10f * k), .13f * k, .19f * k, 8, 0, 1,
        stuff(id & 2 ? STRAW : LINEN));
  } else { // a long coat, a tall hat or a cap
    for (int e = -1; e <= 1; e += 2)
      beam(f, mad(hip, s, .09f * e * k), mad(mad(o, s, .09f * e * k), d, step * 1.3f * e * k),
          .15f * k, stuff(NIGHT));
    barrel(f, mad(o, Y, .42f * k), hip, .27f * k, .20f * k, 8, 0, 1, stuff(coat_));
    barrel(f, hip, neck, .20f * k, .21f * k, 8, 1, 1, stuff(coat_));
    float hat = rnd(id, 3, 79) < .6f ? .30f : .09f;
    barrel(f, mad(head, Y, .10f * k), mad(head, Y, .125f * k), .23f * k, .23f * k, 9, 1, 1,
        stuff(NIGHT));
    barrel(f, mad(head, Y, .12f * k), mad(head, Y, (.12f + hat) * k), .135f * k, .145f * k, 9, 1, 1,
        stuff(hat > .2f ? NIGHT : TAN));
  }
  box(f, head, mul(d, .10f * k), v3(0, .12f * k, 0), mul(s, .09f * k), stuff(SKIN));
  if (open > 0)
    umbrella(f, add(mad(mad(neck, s, .16f * k), d, .14f * k), v3(0, -.12f * k, 0)), k, open, id);
  for (int e = -1; far < 125 && e <= 1; e += 2) {
    V arm = mad(mad(neck, Y, -.08f * k), s, .23f * e * k),
      hand = add(mad(arm, d, -step * e * k), v3(0, -.52f * k, 0));
    if (e > 0 && lift > 0)
      hand = mix(hand, add(mad(arm, d, .22f * k), v3(0, .5f * k, 0)), lift);
    beam(f, arm, hand, .11f * k * smooth(125, 100, far), stuff(coat_));
  }
}
static void horse(Frame *f, V o, V d, float gait, int id) {
  V s = beside(d), Y = v3(0, 1, 0), c = mad(o, Y, 1.25f + .04f * sinf(2 * gait));
  Part hide = stuff(id % 3 == 0 ? NIGHT : id % 3 == 1 ? BAY : FAWN);
  barrel(f, mad(c, d, -.85f), mad(c, d, 0), .30f, .34f, 9, 1, 1, hide);
  barrel(f, mad(c, d, 0), mad(mad(c, d, .85f), Y, .05f), .34f, .27f, 9, 1, 1, hide);
  barrel(f, mad(c, d, -.6f), mad(c, d, -1.0f), .30f, .12f, 8, 1, 1, hide);
  V n = mad(mad(c, d, 1.35f), Y, .68f);
  barrel(f, mad(c, d, .68f), n, .24f, .14f, 8, 1, 1, hide);
  barrel(f, mad(n, d, -.08f), mad(mad(n, d, .46f), Y, -.24f), .15f, .09f, 7, 1, 1, hide);
  beam(f, mad(mad(c, d, .7f), Y, .32f), mad(n, Y, .14f), .1f, stuff(NIGHT)); // mane, tail
  beam(f, mad(mad(c, d, -.98f), Y, .1f), mad(mad(c, d, -1.2f), Y, -.7f), .12f, stuff(NIGHT));
  for (int i = 0; i < 4; i++) {
    float a = gait + (i == 1 || i == 2 ? 3.14f : 0), w = .32f * sinf(a),
          up = .16f * fmaxf(0, cosf(a));
    V top = mad(mad(mad(c, d, i < 2 ? .68f : -.72f), s, i & 1 ? .17f : -.17f), Y, -.1f),
      foot = mad(mad(mad(o, d, (i < 2 ? .68f : -.72f) + w), s, i & 1 ? .17f : -.17f), Y, up);
    V knee = mad(mix(top, foot, .5f), d, (i < 2 ? .5f : -.4f) * up);
    beam(f, top, knee, .15f, hide), beam(f, knee, foot, .1f, hide);
  }
}
// a closed carriage, its driver on the box; gone: metres it has come
static void cab(Frame *f, V o, V d, float gone, int id, float k) {
  if (k <= 0 || !seen(f, o, 7))
    return;
  V s = beside(d), Y = v3(0, 1, 0);
  o.y -= 3 * (1 - k);
  Part body = stuff(id & 1 ? WINE : NIGHT), iron_ = stuff(NIGHT),
       glass = part(STEAM_LAMP, GRAIN_X, 1);
  horse(f, mad(o, d, 3.1f), d, gone * 1.9f, id);
  shadow(f, o, 2.2f, .9f), shadow(f, mad(o, d, 3.1f), 1.7f, .4f);
  spill(f, mad(o, d, 2.2f), d, 1.1f, 5, k, 60, id + 900);
  box(f, mad(o, Y, 1.45f), mul(d, .95f), v3(0, .62f, 0), mul(s, .66f), body);
  box(f, mad(o, Y, .85f), mul(d, .7f), v3(0, .2f, 0), mul(s, .55f), iron_);
  box(f, mad(o, Y, 2.12f), mul(d, 1.05f), v3(0, .05f, 0), mul(s, .74f), iron_);
  for (int e = -1; e <= 1; e += 2) {
    box(f, mad(mad(o, Y, 1.68f), s, .665f * e), mul(d, .3f), v3(0, .24f, 0), mul(s, .01f), glass);
    beam(f, mad(mad(o, Y, .95f), s, .45f * e), mad(mad(mad(o, Y, 1.15f), s, .42f * e), d, 3.6f),
        .07f, iron_);
    box(f, mad(mad(mad(o, Y, 1.75f), s, .74f * e), d, 1.0f), mul(d, .12f), v3(0, .19f, 0),
        mul(s, .11f), glass);
    for (int w = 0; w < 2; w++) {
      float r = w ? .48f : .66f;
      V c = mad(mad(mad(o, Y, r), s, .78f * e), d, w ? 1.15f : -.85f);
      for (int i = 0; i < 12; i++) {
        float a = 6.2831853f * i / 12, b = a + 6.2831853f / 12;
        V p = add(mad(c, d, r * cosf(a)), v3(0, r * sinf(a), 0)),
          q = add(mad(c, d, r * cosf(b)), v3(0, r * sinf(b), 0));
        beam(f, p, q, .09f, iron_);
        if (i % 2 == 0)
          beam(f, c, add(mad(c, d, r * cosf(a - gone / r)), v3(0, r * sinf(a - gone / r), 0)), .05f,
              stuff(STRAW));
      }
    }
  }
  V seat = mad(mad(o, d, 1.15f), Y, 1.5f); // the driver sits
  box(f, mad(seat, Y, -.12f), mul(d, .35f), v3(0, .1f, 0), mul(s, .6f), body);
  barrel(f, seat, mad(seat, Y, .72f), .27f, .2f, 8, 1, 1, stuff(TAN));
  box(f, mad(seat, Y, .87f), mul(d, .1f), v3(0, .12f, 0), mul(s, .09f), stuff(SKIN));
  barrel(f, mad(seat, Y, .97f), mad(seat, Y, 1.24f), .15f, .14f, 8, 1, 1, iron_);
  // reins, whip
  beam(f, mad(mad(seat, Y, .45f), d, .35f), mad(mad(o, d, 4.2f), Y, 1.8f), .025f, iron_);
  beam(f, mad(mad(seat, Y, .5f), s, .3f), mad(mad(mad(seat, Y, 1.7f), s, .45f), d, .9f), .03f,
      iron_);
}
static V road(float x, float z) { return v3(x, ground_at(x, z) + .08f, z); }

// ---- shops, the stop, the boys ------------------------------------------------------------------
static float front_at(BrickPlace p) {
  return p.x < 0 ? p.x + p.deep + (p.gable ? .4f : 0) : p.x - p.deep - (p.gable ? .4f : 0);
}
// The pavement begins at 13.6. From 84.7 on, before the cars come, everybody is on it: who goes up
// the road near the kerb, who comes down nearer to the houses
#define KERB_WAY 14.45f
#define WALL_WAY 15.75f
#define PACE 1.7f
typedef struct { V p, d; } Step; // where somebody is, and where to
// from x across to `to`, then along the road
static Step round_corner(float x, float z, float to, float up, float gone) {
  float side = to < x ? -1 : 1, leg = fabsf(to - x) - 1, a = clamp(gone - leg, 0, 1.5708f),
      on_ = fmaxf(0, gone - leg - 1.5708f);
  return (Step){v3(x + side * (fminf(gone, leg) + sinf(a)), 0, z + up * (1 - cosf(a) + on_)),
      norm(v3(side * cosf(a), 0, up * sinf(a)))};
}
// Four cross the road. The last three come out of a house while we look on: its side and number
static const float over_at[4] = {-742, -705, -668, -631};
static const int home[7][2] = {{0}, {0}, {0}, {0}, {1, 20}, {-1, 24}, {1, 28}};
static Step crossing(int i) {
  float way = i & 1 ? 1 : -1;
  if (i < 4) {
    Step s = round_corner(-14 * way, over_at[i], KERB_WAY * way, 1,
        PACE * (now.T - 66.4f - .3f * i));
    return s.p = road(s.p.x, s.p.z), s;
  }
  BrickPlace house_ = steam_brick_place(home[i][0], 0, home[i][1]);
  // from the door on
  float front = fabsf(front_at(house_)), gone = PACE * (now.T - 78.2f - .45f * i) - 1;
  Step s = round_corner(-way * (front + 1), steam_door_z(house_), -way * WALL_WAY, -1, fmaxf(0,
      gone + 1));
  s.p = road(s.p.x, s.p.z);
  for (int k = 0; k < 3; k++) // down three steps
    s.p.y += .21f * (1 - smooth(.42f + .35f * k, .66f + .35f * k, gone));
  return s;
}
static float door_opens(int side, int j) { // for the one who comes out; -1: nobody does
  for (int i = 4; i < 7; i++)
    if (side == home[i][0] && j == home[i][1]) {
      float gone = PACE * (now.T - 78.2f - .45f * i) - 1;
      return smooth(-1, -.4f, gone) * (1 - smooth(1.5f, 2.6f, gone));
    }
  return -1;
}
static float shop_lit(int id) { return 80.6f + 1.8f * rnd(id, 1, 81); }
// down: 0 rolled up under its board .. 1 let down
static void awning(Frame *f, V o, V in, float w, float down, int id) {
  const V Z = {0, 0, 1}, Y = {0, 1, 0};
  V left = add(mad(mad(o, in, .42f), Z, -w), v3(0, 3.05f, 0));
  V fall = add(mul(in, .1f + 1.4f * down), v3(0, -.62f * down, 0)), hem = v3(0,
      -.08f - .18f * down, 0);
  V n = norm(add(in, v3(0, 2.4f, 0))), roll = mad(mad(left, in, .1f), Y, -.02f);
  if (down < 1)
    barrel(f, roll, mad(roll, Z, 2 * w), .15f * (1 - .7f * down), .15f * (1 - .7f * down), 7, 1,
        1, stuff(LINEN));
  for (int i = 0; i < 10; i++) {
    V p = mad(left, Z, i * w / 5), q = mad(p, Z, w / 5);
    Part cloth = stuff(i & 1 ? LINEN : id % 2 ? WINE : BLUE);
    quad(f, p, q, add(q, fall), add(p, fall), n, cloth);
    quad(f, add(p, fall), add(q, fall), add(add(q, fall), hem), add(add(p, fall), hem), in, cloth);
  }
}
// At street level: a window, a striped awning, a board; on some houses steps and a door. All stand
// there from the first, dark; at dusk the light goes on and the awning comes down
static void shops(Frame *f) {
  const V Z = {0, 0, 1}, Y = {0, 1, 0};
  for (int j = 0; j < 33; j++)
    for (int side = -1; side <= 1; side += 2) {
      const int id = 60 * (side + 1) + j;
      const BrickPlace house_ = steam_brick_place(side, 0, j);
      const float z = house_.z, w = steam_shop(side, j), lit = shop_lit(id);
      float gone = fminf(city_front_born(z) - 1.6f, OUT_TO + .8f), up = 1 - ease(gone,
          gone + .3f), k = ease(lit, lit + .25f) * up;
      if (j % 12 == 11 || up <= 0 || !seen(f, v3(side * 18.f, 2, z), 9))
        continue;
      V in = v3(-side, 0, 0), o = v3(front_at(house_), 0, z);
      o.y = ground_at(o.x, o.z) + .1f;
      if (w > 0) {
        V a = add(mad(mad(o, in, .45f), Z, -w), v3(0, .55f * up, 0)), b = mad(a, Z, 2 * w),
            high = v3(0, 2.05f * up, 0);
        box(f, mad(mad(o, in, .2f), Y, 1.5f * up), mul(in, .22f), v3(0, 1.5f * up, 0), mul(Z,
            w + .2f), stuff(id % 3 ? NIGHT : WINE));
        face(f, a, b, add(b, high), add(a, high), in, 0, 2 * w, 0, 2.05f, id, part(EVENING_SHOP,
            GRAIN_Y, id));
        if (up >= 1)
          awning(f, o, in, w, ease(lit + .1f, lit + .65f), id);
        if (k > 0)
          spill(f, mad(o, in, .9f), in, w, 4.6f, k, 70, id);
        // some look in; at the tram's stop nobody
        for (int i = 0; i < 3 && !(side > 0 && j == 7); i++)
          if (rnd(id, 10 + i, 81) < .55f) {
            V p = road(o.x + in.x * (1.05f + .2f * rnd(id, 20 + i, 81)), z + w * (.6f * i - .6f));
            somebody(f, p, v3(side, 0, .2f), 0, 900 + 3 * id + i, 1.08f * up * (i == 1 &&
                id & 1 ? .66f : 1), 0);
          }
        continue;
      }
      const float opens = fmaxf(0, now.T < 84 ? door_opens(side, j) : 0);
      const Part glass = part(STEAM_LAMP, GRAIN_X, 1);
      o.z = steam_door_z(house_);
      for (int i = 0; i < 3; i++) { // three steps
        float deep = .175f * (3 - i) + .1f;
        box(f, add(mad(o, in, deep), v3(0, (.1f + .2f * i) * up, 0)), mul(in, deep), v3(0,
            .1f * up, 0), mul(Z, .74f), stuff(LINEN));
      }
      if (opens > 0) // the light of the hall, while the door stands open inwards
        box(f, add(mad(o, in, .02f), v3(0, 1.75f, 0)), mul(in, .06f), v3(0, 1.13f, 0), mul(Z,
            .60f), glass);
      float leaf = .62f * (1 - .86f * opens);
      box(f, add(mad(o, in, .06f), v3(0, 1.75f * up, leaf - .62f)), mul(in, .08f), v3(0,
          1.15f * up, 0), mul(Z, leaf), stuff(id % 2 ? MOSS : WINE));
      // a lamp over it
      box(f, add(mad(o, in, .22f), v3(0, 3.2f * up, 0)), mul(in, .14f), v3(0, .2f * up, 0),
          mul(Z, .14f), k > .3f ? glass : stuff(NIGHT));
      if (k > 0)
        spill(f, mad(o, in, 1.2f), in, .8f, 2.2f, k, 16, id);
    }
}
// they wait for the tram that goes up the road; one after the other looks out for it
static void stop(Frame *f) {
  const float z = gas_z(4) - 6;
  V o = road(16.6f, z), Y = v3(0, 1, 0);
  float k = life(OUT_FROM - .5f, .3f, OUT_TO, .4f);
  if (k <= 0 || !seen(f, o, 10))
    return;
  beam(f, o, mad(o, Y, 3.1f * k), .12f, stuff(NIGHT));
  barrel(f, add(o, v3(0, 3.1f * k, -.05f)), add(o, v3(0, 3.1f * k, .05f)), .42f, .42f, 12, 1, 1,
      stuff(WINE));
  barrel(f, add(o, v3(0, 3.1f * k, .02f)), add(o, v3(0, 3.1f * k, -.08f)), .28f, .28f, 12, 1, 1,
      stuff(LINEN));
  for (int i = 0; i < 15; i++) {
    float back = .62f * (i % 3) + .25f * rnd(i, 1, 82),
        look = -.5f + .9f * sinf(now.T * .9f + i * 2.1f);
    V p = road(17 + back, z + 1 + .78f * i * .9f + .3f * rnd(i, 2, 82));
    int child = i == 4 || i == 11;
    somebody(f, p, norm(v3(-1, 0, look)), .25f * sinf(now.T * 2 + i), 1700 + i,
        k * (child ? .64f : 1.08f),
        i == 0 ? smooth(82.4f, 82.8f, now.T) * smooth(84, 83.6f, now.T) : 0);
  }
}
static void hoop(Frame *f) { // three boys after a hoop, a dog after the boys
  float T = now.T, run = 5.2f * (T - 81), k = life(OUT_FROM - .5f, .3f, 85.4f, .3f);
  V d = v3(0, 0, 1), Y = v3(0, 1, 0), o = road(-6.6f + .4f * sinf(.4f * run), -801 + run);
  if (k <= 0 || !seen(f, o, 9))
    return;
  float r = .52f * k, lean = .12f * sinf(.8f * run);
  V c = mad(o, Y, r + .05f), s = norm(v3(1, lean, 0)), u = norm(cross(s, d));
  for (int i = 0; i < 14; i++) {
    float a = i * .4488f, b = a + .4488f;
    beam(f, add(c, add(mul(d, r * cosf(a)), mul(u, r * sinf(a)))),
        add(c, add(mul(d, r * cosf(b)), mul(u, r * sinf(b)))), .07f, stuff(STRAW));
  }
  shadow(f, o, 1, .2f); // ids from 1800 on: boys
  static const float place[3][2] = {{.55f, -1.3f}, {-.7f, -2.6f}, {.3f, -4.2f}};
  for (int i = 0; i < 3; i++)
    somebody(f, road(o.x + place[i][0], o.z + place[i][1]), d, run * 2.4f + i, 1809 + 2 * i,
        .74f * k, i == 0 ? .5f + .3f * sinf(3 * run) : .2f);
  // the dog
  V p = road(o.x - .9f, o.z - 5.6f - .4f * sinf(T * 3)),
    body = add(p, v3(0, .42f + .06f * sinf(4 * run), 0));
  if (len(sub(p, f->cam.o)) > 90)
    return;
  barrel(
      f, mad(body, d, -.38f * k), mad(body, d, .30f * k), .12f * k, .16f * k, 7, 1, 1, stuff(FAWN));
  barrel(f, add(mad(body, d, .28f * k), v3(0, .12f, 0)),
      add(mad(body, d, .66f * k), v3(0, .16f, 0)), .13f * k, .06f * k, 6, 1, 1, stuff(BAY));
  beam(f, mad(body, d, -.36f * k), add(mad(body, d, -.62f * k), v3(.1f * sinf(T * 18), .26f, 0)),
      .05f, stuff(BAY));
  for (int i = 0; i < 4; i++) {
    float w = .22f * sinf(run * 3 + (i & 1 ? 1.2f : 0) + (i < 2 ? 0 : 3));
    V top = add(mad(body, d, i < 2 ? .24f : -.30f), v3(i & 1 ? .09f : -.09f, 0, 0));
    beam(f, top, v3(top.x, p.y, top.z + w), .06f, stuff(FAWN));
  }
}

static float nudge(int g) { // metres along the road for those who would walk through somebody
  static const float by[][2] = {{0, -1.5f}, {4, -1.2f}, {25, -.9f}, {28, -.9f}, {48, -2.1f},
                               {68, -.6f}, {71, -.6f}, {73, -4.5f}, {91, 4.2f}, {96, -2.4f},
                               {106, -.3f}, {115, -1.2f}, {117, 3.6f}, {125, -2.7f}};
  for (int i = 0; i < COUNT(by); i++)
    if (g == (int)by[i][0])
      return by[i][1];
  return 0;
}
void steam_street_life(Frame *f) {
  float T = now.T;
  if (T < OUT_FROM || T > OUT_TO + 1.5f)
    return;
  for (int g = 0; g < 128; g++) { // on both pavements, alone, in twos and in threes
    int side = g & 1 ? 1 : -1, way = rnd(g, 1, 80) < .5f ? 1 : -1,
        luck = (int)(100 * rnd(g, 5, 80)),
        many = luck < 25   ? 1
               : luck < 74 ? 2
                           : 3;
    float speed = 1.15f + .6f * rnd(g, 2, 80), z = -852 + 3.05f * g + 3 * rnd(g, 3, 80);
    z += way * speed * (T - 82) + nudge(g);
    float from = 10.4f + 6.2f * rnd(g, 4, 80), to = way > 0 ? KERB_WAY : WALL_WAY;
    float u = clamp((T - 80) / 4.6f, 0, 1), aside = u * u * (3 - 2 * u);
    float x = side * lerp(from, to, aside); // off the road in time
    V d = norm(v3(side * (to - from) * 6 * u * (1 - u) / 4.6f, 0, way * speed));
    if (!seen(f, v3(x, 1, z), 4))
      continue;
    for (int i = 0; i < many; i++) { // there they go closer together, one a little behind the other
      int id = 400 + 3 * g + i, child = i == 2 || (i == 1 && luck > 64);
      float k = life(OUT_FROM - .5f, .3f, OUT_TO + .9f * rnd(id, 7, 80), .3f);
      float place = i - .5f * (many - 1), back = .3f * (rnd(id, 6,
          80) - .5f) + .62f * aside * place;
      V p = road(x + lerp(.78f, .42f, aside) * place, z + back);
      somebody(f, p, d, T * speed * (child ? 5.4f : 3.9f) + id, id,
               k * (child ? .68f : 1.08f), 0);
    }
  }
  shops(f);
  stop(f);
  hoop(f);
  for (int i = 0; i < 7; i++) { // and some that cross
    float k = 1.08f * life(OUT_FROM - .5f, .3f, OUT_TO, .3f);
    Step at_ = crossing(i);
    if (i < 4 || T > 78.2f + .45f * i) // before that they are in the house
      somebody(f, at_.p, at_.d, T * 6 + i, 480 + i, k, 0);
  }
  for (int i = 0; i < 10; i++) { // cabs: they drive on between the cars until we have passed them
    float way = i & 1 ? 1 : -1, gone = 4.6f * (T - 80) + 9 * i,
          z = way < 0 ? -776 + 33 * (i / 2) + 6 * rnd(i, 7, 80) - 4.6f * (T - 82.5f)
                      : -801 + 39 * (i / 2) + 6 * rnd(i, 7, 80) + 4.6f * (T - 82.5f);
    cab(f, road(way * 4.7f, z), v3(0, 0, way), gone, i, 1);
  }
  float past = 83.45f; // one comes towards the low lens and passes close at its left
  cab(f, road(-4.2f - 1.1f * smooth(81.8f, 83, T), -808 - 4.6f * (T - past)), v3(0, 0, -1),
      4.6f * (T - 80), 11, 1);
  // the lamplighters: each puts his pole to a lamp at the moment it begins to burn
  static const int lit[3] = {5, 6, 9};
  for (int i = 0; i < 3; i++) {
    float e = i & 1 ? 1 : -1, b = gas_born(lit[i]), after = fmaxf(0, T - b - .35f);
    float lift = smooth(b - .7f, b - .1f, T) * (1 - smooth(b + .2f, b + .6f, T));
    Step walks = round_corner(e * (GAS_X + 1.2f), gas_z(lit[i]) - 1.1f, e * KERB_WAY, 1,
                              2.6f * after); // off the road
    V o = road(walks.p.x, walks.p.z), d = after > 0 ? walks.d : norm(v3(-e, 0, .8f));
    float k = 1.1f * life(OUT_FROM - .5f, .3f, OUT_TO, .3f);
    if (k <= 0 || !seen(f, o, 5))
      continue;
    somebody(f, o, d, after * 9, 2 * i + 505, k, lerp(.25f, 1, lift));
    V hand = add(mad(mad(o, beside(d), .25f), d, .25f), v3(0, lerp(1.2f, 1.75f, lift), 0)),
      burner = v3(e * GAS_X, o.y + 3.7f, gas_z(lit[i]));
    V tip = mix(add(hand, v3(-.2f, 2.0f, .5f)), burner, lift);
    beam(f, mad(hand, sub(tip, hand), -.35f), tip, .05f, stuff(TAN));
    box(f, tip, v3(.07f, 0, 0), v3(0, .1f, 0), v3(0, 0, .07f), part(STEAM_LAMP, GRAIN_X, 1));
  }
}
