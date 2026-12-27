// folk.c: the first people: camp and fires, the wooden bridge, the palisade on the rock, the mill.
#include "folk.h"
#include "fluid.h"
#include "fields.h"
#include "mason.h"

// ---- colours ------------------------------------------------------------------------------------
V folk_paint_fire(const Frame *f, Spot *s) { // local.y: 0 at the embers, 1 at the tip
  (void)f;
  s->glow = 1;
  float up = s->local.y + .22f * s->jn;
  return up < .30f   ? v3(1, .93f, .56f)
         : up < .55f ? v3(1, .76f, .26f)
         : up < .80f ? v3(1, .52f, .14f)
                     : v3(.96f, .32f, .12f);
}
// local: x round the hut, 0..1; y 0 foot .. 1 top; z its number
V folk_paint_hide(const Frame *f, Spot *s) {
  int id = (int)(s->local.z + .5f), row = floori(s->local.y * 2.6f);
  float u = s->local.x * 6 + .5f * (row & 1) + .25f * id, seam = fabsf(u - floorf(u) - .5f);
  float luck = rnd(id * 9 + row, floori(u), 901);
  if (id >= 90) // on the rack: fish, split and red
    return coat(
        f, s, mul(luck < .5f ? v3(.90f, .46f, .32f) : v3(.96f, .66f, .46f), 1 + .2f * s->jn));
  V c = luck < .35f  ? v3(.90f, .74f, .52f)
        : luck < .7f ? v3(.78f, .56f, .37f)
                     : v3(.66f, .44f, .30f);
  if (seam > .465f)
    c = v3(.48f, .30f, .23f);
  float band = s->local.y + .015f * s->jn, teeth = s->local.x * 22;
  if (id % 3 == 1 && band > .30f && band < .30f + .16f * fabsf(teeth - floorf(teeth) - .5f) * 2)
    c = v3(.80f, .28f, .16f); // a painted row of teeth, in the ochre of the hand
  if (id % 3 == 2 && band > .22f && band < .27f)
    c = v3(.80f, .28f, .16f);
  if (band > .93f) // smoke has blackened it
    c = v3(.36f, .25f, .24f);
  return coat(f, s, mul(c, 1 + .14f * s->jn));
}
V folk_paint_wood(const Frame *f, Spot *s) { // odd numbers: fresh wood
  if (s->id >= BOARDS && s->id < BOARDS + 100) {
    float u = (s->local.x + s->local.z) / .42f, n = floorf(u);
    V b = mul(s->id & 1 ? v3(.80f, .56f, .37f) : v3(.62f, .42f, .31f),
        .86f + .26f * rnd((int)n, s->id, 905) + .16f * s->jn);
    return coat(f, s, u - n < .10f ? v3(.36f, .23f, .22f) : b);
  }
  V c = s->id & 1 ? v3(.74f, .52f, .34f) : v3(.56f, .37f, .27f);
  return coat(f, s, mul(c, .90f + .20f * rnd(s->id, 3, 901) + .30f * s->jn));
}
V folk_paint_straw(const Frame *f, Spot *s) {
  float age = rnd(s->id, 2, 901);
  V c = mix(v3(1.f, .86f, .46f), v3(.84f, .68f, .38f), age);
  float row = s->p.y / .85f + .3f * noise(s->p.x / 2, s->p.z / 2, 902);
  if (row - floorf(row) < .24f)
    c = mul(c, .84f); // its layers
  if (age > .5f && noise(s->p.x / 1.6f, s->p.z / 1.6f, 903) > .74f)
    c = v3(.70f, .70f, .36f); // moss on the old ones
  return coat(f, s, mul(c, 1 + .16f * s->jn));
}
V folk_paint_clay(const Frame *f, Spot *s) {
  V c = rnd(s->id, 4, 901) < .5f ? v3(.92f, .82f, .66f) : v3(.86f, .72f, .54f);
  return coat(f, s, mul(c, 1 + .1f * s->jn));
}
V folk_paint_dark(const Frame *f, Spot *s) { return coat(f, s, v3(.24f, .17f, .22f)); }
// rough blocks; dark and mossy where the river wets them
V folk_paint_rock(const Frame *f, Spot *s) {
  float row = floorf(s->p.y / .55f),
        u = (s->p.x * .76f - s->p.z * .65f + s->p.x * .65f * s->n.x) / .95f + .5f * row,
        n = floorf(u), wet = water_level(s->p.z) + 1.5f + .5f * noise(u, 3, 906);
  V c = mul(mix(v3(.66f, .58f, .56f), v3(.80f, .72f, .62f), rnd((int)n, (int)row, 907)),
      1 + .14f * s->jn);
  if (s->p.y < wet)
    c = s->jn > .15f ? v3(.36f, .48f, .30f) : v3(.36f, .34f, .42f);
  if (u - n < .07f || s->p.y / .55f - row < .12f)
    c = mul(c, .66f);
  return coat(f, s, c);
}
V folk_paint_water(const Frame *f, Spot *s) {
  V c = s->jn > .05f   ? v3(.92f, .98f, 1.f)
        : s->jn > -.3f ? v3(.70f, .90f, .98f)
                       : v3(.46f, .76f, .90f);
  return coat(f, s, c);
}
V folk_paint_corn(const Frame *f, Spot *s) { // local.y: 0 at the root, 1 at the ear
  if (s->id >= 1010) { // linen on the line
    int k = s->id - 1010;
    return coat(f, s,
        k < 2    ? v3(.98f, .95f, .88f)
        : k == 2 ? v3(.88f, .28f, .20f)
        : k == 3 ? v3(.30f, .42f, .74f)
                 : v3(.96f, .74f, .30f));
  }
  if (s->id >= 1000) { // the heads and herbs of the gardens
    int k = s->id - 1000;
    V g = k == 0   ? v3(.46f, .70f, .34f)
          : k == 1 ? v3(.62f, .82f, .36f)
          : k == 2 ? v3(.50f, .72f, .56f)
          : k == 3 ? v3(.92f, .52f, .52f)
                   : v3(.94f, .80f, .34f);
    return coat(f, s, mul(g, 1 + .3f * s->jn));
  }
  V c = fields_crop(s);
  return coat(f, s, mul(c, .74f + .34f * s->local.y));
}
// local.x: -1 at its left edge, 1 at its right; two ruts
V folk_paint_path(const Frame *f, Spot *s) {
  float rut = fabsf(fabsf(s->local.x) - .46f);
  V c = rut < .13f                                ? v3(.70f, .55f, .40f)
        : fabsf(s->local.x) < .2f && s->jn > .05f ? v3(.66f, .72f, .38f)
        : s->jn > .1f                             ? v3(.93f, .82f, .62f)
                                                  : v3(.86f, .73f, .54f);
  return coat(f, s, c);
}
V folk_paint_man(const Frame *f, Spot *s) {
  static const V cloth[16] = {{.80f, .30f, .20f}, {.94f, .84f, .64f}, {.34f, .38f, .60f},
      {.88f, .62f, .26f}, {.50f, .34f, .28f}, {.42f, .54f, .34f}, {.86f, .60f, .44f},
      {.28f, .18f, .18f},
      // hides, skin of the camp, dark fur
      {.80f, .55f, .28f}, {.56f, .27f, .17f}, {.64f, .52f, .42f}, {.40f, .26f, .20f},
      {.82f, .69f, .50f}, {.70f, .38f, .20f}, {.80f, .52f, .37f}, {.30f, .20f, .17f}};
  return coat(f, s, mul(cloth[s->id & 15], 1 + (s->id >= HIDES ? .26f : .16f) * s->jn));
}
// 0: sheep, 1: ox, 2: a dark sheep, 3: people's clothes
V folk_paint_beast(const Frame *f, Spot *s) {
  int kind = s->id & 3;
  return coat(f, s,
      kind == 0   ? v3(.97f, .94f, .86f)
      : kind == 1 ? v3(.62f, .36f, .24f)
      : kind == 2 ? v3(.34f, .26f, .28f)
                  : v3(.80f, .32f, .22f));
}

static const Part timber = {FOLK_WOOD, GRAIN_Y, 0, 0}, fresh = {FOLK_WOOD, GRAIN_Y, 1, 0},
                  planks = {FOLK_WOOD, GRAIN_X, 3, 0}, dark_planks = {FOLK_WOOD, GRAIN_X, 2, 0},
                  dark = {FOLK_DARK, 0, 0, 0};

void folk_figure(Frame *f, V o, float k, int id) {
  V top = add(o, v3(0, 1.45f * k, 0));
  static const V clothes[4] = {
      {.72f, .26f, .18f}, {.30f, .26f, .38f}, {.88f, .78f, .60f}, {.34f, .44f, .30f}};
  V c = mulv(clothes[id & 3], f->lit[1]);
  line(f, o, top, .46f, c, (Pen){.min = 1.1f, .fade = .02f});
  line(f, top, add(top, v3(0, .32f * k, 0)), .30f, mulv(v3(.62f, .42f, .32f), f->lit[1]),
      (Pen){.min = .8f, .fade = .02f});
}

// earth thrown up where something heavy breaks through or falls: low, brown, soon over
void folk_clods(Frame *f, V at, float since, int seed) {
  if (since < 0 || since > .55f || !seen(f, at, 4))
    return;
  for (int i = 0; i < 16; i++) {
    float a = i * .3927f + rnd(i, seed, 931), fast = 1.6f + 2.6f * rnd(i, seed, 932),
          up = 1.4f + 1.9f * rnd(i, seed, 933),
          size = (.07f + .10f * rnd(i, seed, 934)) * (1 - smooth(.38f, .55f, since));
    V p = add(
        at, v3((.6f + fast * since) * cosf(a), fmaxf(up * since - 4.9f * since * since, 0) + .05f,
                (.6f + fast * since) * sinf(a)));
    lump(f, p, size, .8f, .5f, i, a, v3(0, 1, 0), 5, 4, (Part){FOLK_BEAST, 0, 1, 0});
  }
}

// ---- the fires and their light ------------------------------------------------------------------
enum { FIRES = 3 };
// x, z, size, from, to
static const float FIRE[FIRES][5] = {{4.5f, -424, 1.25f, 25, 40.6f}, {19, -406, .85f, 26.6f, 39.4f},
    {-19, -404, .85f, 28.75f, 38.8f}};

V folk_light(const Frame *f, const Spot *s, V c) {
  (void)f;
  if (now.T < 25 || now.T > 41.4f || s->glow)
    return c;
  for (int i = 0; i < FIRES; i++) {
    V d = sub(v3(FIRE[i][0], 3.9f, FIRE[i][1]), s->p);
    float reach = 15 * FIRE[i][2], r = sqrtf(dot(d, d));
    if (r > reach)
      continue;
    float k = life(FIRE[i][3], .5f, FIRE[i][4], .8f),
          beats = .90f + .20f * noise(now.T * 5.5f, i * 7.f, 904);
    float facing = clamp(.35f + .75f * dot(s->n, d) / (r + .1f), 0, 1), q = 1 - r / reach;
    float much = k * beats * facing * q * q * 1.5f;
    much = floorf(clamp(much, 0, 1) * 5 + .5f + .8f * s->jn) / 5; // in coats, like everything else
    if (much > 0) {
      V warm = v3(fmaxf(c.x, .30f) * 1.25f + .30f, c.y * 1.02f + .13f, c.z * .72f);
      c = mix(c, warm, fminf(much * 1.3f, 1));
    }
  }
  // the dancers' shadows, long and turning with them
  if (now.T > 28 && now.T < 36 && s->n.y > .7f) {
    float x = s->p.x - FIRE[0][0], z = s->p.z - FIRE[0][1], r = sqrtf(x * x + z * z);
    if (r > 4 && r < 19 && s->p.y < ground_at(s->p.x, s->p.z) + .4f) {
      float turn = (atan2f(x, z) - dance_turn(now.T)) * DANCERS / 6.28319f,
            a = turn - floorf(turn + .5f), wide = (.30f + .035f * (r - 4)) * DANCERS / 6.28319f / r;
      float legs = r < 7 ? fabsf(fabsf(a) - .5f * wide) < .28f * wide
                         : fabsf(a) < wide * (r > 15 ? .55f : 1);
      float k = legs * life(28.4f, .5f, 34.4f, .8f) *
                (1 - smooth(11 + 5 * noise(turn * .9f, 2, 905), 19, r));
      if (k > .25f + .2f * s->jn)
        c = mix(c, v3(c.x * .42f + .02f, c.y * .44f + .03f, c.z * .62f + .10f), .85f);
    }
  }
  return v3(clamp(c.x, 0, 1), clamp(c.y, 0, 1), clamp(c.z, 0, 1));
}

// one flame: round below, drawn to a point that licks aside
static void tongue(Frame *f, V o, float r, float h, V lean) {
  enum { SIDES = 6 };
  const Part p = {FOLK_FIRE, GRAIN_Y, 0, 0};
  const float ring[4] = {.62f, 1, .60f, 0}, up[4] = {0, .28f, .66f, 1};
  for (int j = 0; j < 3; j++)
    for (int i = 0; i < SIDES; i++) {
      float a = i * 1.0472f, b = a + 1.0472f;
      V u = v3(cosf(a), 0, sinf(a)), v = v3(cosf(b), 0, sinf(b));
      V lo = add(o, add(v3(0, h * up[j], 0), mul(lean, up[j] * up[j]))),
        hi = add(o, add(v3(0, h * up[j + 1], 0), mul(lean, up[j + 1] * up[j + 1])));
      V l0 = v3(0, up[j], 0), l1 = v3(0, up[j + 1], 0), A = mad(lo, u, r * ring[j]),
        B = mad(lo, v, r * ring[j]), C = mad(hi, v, r * ring[j + 1]),
        D = mad(hi, u, r * ring[j + 1]);
      tri(f, A, B, C, u, v, v, l0, l0, l1, p);
      if (j < 2)
        tri(f, A, C, D, u, v, u, l0, l1, l1, p);
    }
}

static void fire(Frame *f, int number) {
  const float *F = FIRE[number];
  V o = on_ground(F[0], F[1], 0);
  float size = F[2], k = life(F[3], .35f, F[4], .8f), T = now.T;
  if (k <= 0 || !seen(f, add(o, v3(0, 5, 0)), 9))
    return;
  for (int i = 0; i < 9; i++) { // a ring of stones
    float a = i * .698f + number, r = (1.35f + .14f * rnd(i, number, 912)) * size;
    lump(f, add(o, v3(r * cosf(a), .08f, r * sinf(a))), .30f * size * k, .75f, .3f, i, a,
        v3(0, 1, 0), 6, 4, (Part){FOLK_DARK, 0, i, 0});
  }
  for (int i = 0; i < 6; i++) { // logs
    float a = i * 1.047f + .3f;
    V d = v3(cosf(a), 0, sinf(a));
    spar(f, add(o, mul(d, 1.05f * size * k)), add(o, add(mul(d, -.12f), v3(0, .62f * size * k, 0))),
        .10f * size, dark_planks);
  }
  for (int i = 0; i < 7; i++) { // flames: each swells, stretches, sinks, at its own pace
    float a = i * 1.05f + number, r = i ? .42f * size : 0,
          own = T * (7.f + 2.3f * rnd(i, number, 913)) + i * 2.1f;
    float h =
        size * k * (i ? 1.25f : 2.25f) * (.80f + .22f * sinf(own) + .16f * sinf(own * 1.73f + 1));
    V lean = v3(.34f * size * sinf(own * .61f) + .16f, 0, .30f * size * cosf(own * .53f + i));
    tongue(f, add(o, v3(r * cosf(a), .10f, r * sinf(a))), (i ? .30f : .46f) * size * k, h, lean);
  }
  if (T > F[4])
    return;
  for (int i = 0; i < 22; i++) { // sparks rise and go out
    float takes = 1.5f + 1.3f * rnd(i, number, 914), clock = T / takes + rnd(i, number, 915),
          u = clock - floorf(clock);
    int id = (int)floorf(clock);
    if (T - u * takes < F[3])
      continue;
    float side = (rnd(id, i, 916) - .5f) * (1 + 3.4f * u),
          deep = (rnd(id, i, 917) - .5f) * (1 + 3.4f * u);
    V p = add(o, v3(side + .7f * sinf(5 * u + i), size * (1.2f + 6.8f * u), deep));
    line(f, p, add(p, v3(.05f, .16f, 0)), .085f * (1 - .5f * u),
        u < .5f ? v3(1, .80f, .34f) : v3(1, .48f, .14f), (Pen){.min = 1.5f, .fade = .02f});
  }
}

// ---- the camp -----------------------------------------------------------------------------------
enum { HUTS = 8 };
// x, z, radius, height, beat
static const float HUT[HUTS][5] = {{17, -398, 3.2f, 4.9f, 25.625f}, {26, -411, 2.8f, 4.3f, 26.25f},
    {7, -391, 3.5f, 5.3f, 26.875f}, {-16, -394, 2.9f, 4.5f, 28.75f}, {29, -428, 3, 4.6f, 29.375f},
    {-26, -408, 2.7f, 4.2f, 30.f},
    // two near the lens' way
    {-12, -443, 3.1f, 4.8f, 28.125f}, {-22, -420, 2.9f, 4.6f, 29.0625f}};
#define HUT_GOES(i) (39.5f + (i) * .5f)

// three moves: the poles, the hides, the flaps of the smoke hole
static void hut(Frame *f, int number) {
  enum { SIDES = 14 };
  const float *H = HUT[number];
  float gone = HUT_GOES(number), poles = life(H[4], .3f, gone, .7f),
        hides = life(H[4] + .22f, .34f, gone, .6f), flaps = life(H[4] + .5f, .25f, gone, .4f);
  float r = H[2], h = H[3];
  V o = on_ground(H[0], H[1], -.1f);
  if (poles <= 0 || !seen(f, o, h * 1.6f))
    return;
  int id = number + 1;
  for (int i = 0; i < 8; i++) { // the poles cross above it
    float a = i * .7854f + id, out = .92f + .1f * rnd(i, id, 918);
    V d = v3(cosf(a), 0, sinf(a));
    spar(f, add(o, mul(d, .94f * r)),
        add(o, add(mul(d, -.27f * r * out * poles), v3(0, 1.24f * h * poles * out, 0))), .055f,
        i & 1 ? timber : fresh);
  }
  if (hides > 0) {
    float to_fire = atan2f(4.5f - H[0], -424 - H[1]); // the door looks at the fire
    V ring[2][SIDES + 1], n[SIDES + 1];
    float rise_ = .90f * hides, sl = r / h;
    for (int i = 0; i <= SIDES; i++) {
      float a = to_fire + (i - .5f) * 6.28319f / SIDES,
            wob = 1 + .07f * sinf(3 * a + id) + .04f * sinf(7 * a);
      V d = v3(sinf(a), 0, cosf(a));
      ring[0][i] = add(o, mul(d, r * wob));
      ring[1][i] = add(o, add(mul(d, r * lerp(wob, .15f, rise_)), v3(0, h * rise_, 0)));
      n[i] = norm(add(d, v3(0, sl, 0)));
    }
    const Part p = {FOLK_HIDE, GRAIN_Y, id, 0};
    for (int i = 1; i < SIDES; i++) { // the side between 0 and 1 is the door
      V A = ring[0][i], B = ring[0][i + 1], C = ring[1][i + 1], D = ring[1][i];
      V a = v3((float)i / SIDES, 0, id), b = v3((i + 1.f) / SIDES, 0, id),
        c = v3((i + 1.f) / SIDES, rise_ * 1.06f, id), d = v3((float)i / SIDES, rise_ * 1.06f, id);
      tri(f, A, B, C, n[i], n[i + 1], n[i + 1], a, b, c, p);
      tri(f, A, C, D, n[i], n[i + 1], n[i], a, c, d, p);
    }
    V A = ring[0][0], B = ring[0][1], C = ring[1][1], D = ring[1][0], m0 = mix(A, D, .56f),
      m1 = mix(B, C, .56f), l = v3(0, .6f, id);
    face4(f, mad(A, n[0], -.25f), mad(B, n[0], -.25f), m1, m0, o, dark);
    tri(f, m0, m1, C, n[0], n[0], n[0], l, l, l, p);
    tri(f, m0, C, D, n[0], n[0], n[0], l, l, l, p);
    if (flaps > 0) { // the door's hide thrown aside, and the two ears at the smoke hole
      V side = norm(sub(A, B)), l2 = v3(.3f, .1f, id);
      V q = add(mad(A, side, .9f * flaps), v3(0, .2f, 0));
      tri(f, A, m0, q, n[0], n[0], n[0], l2, l2, l2, p);
      for (int e = 0; e < 2; e++) { // an ear grows from the rim; a pole holds its tip
        V r0 = ring[1][e ? 1 : 0], r1 = ring[1][e ? 3 : SIDES - 2], back = v3(0, 0, 0);
        float best = 1e9f;
        for (int i = 0; i < 8; i++) { // the pole that comes out nearest to it
          float a = i * .7854f + id, out = .92f + .1f * rnd(i, id, 918);
          V d = v3(cosf(a), 0, sinf(a)), low = add(o, mul(d, .94f * r));
          V p = mix(low, add(o, add(mul(d, -.27f * r * out), v3(0, 1.24f * h * out, 0))), .90f);
          V m = sub(p, mix(r0, r1, .5f));
          float far_ = m.x * m.x + m.z * m.z;
          if (far_ < best)
            best = far_, back = p;
        }
        V tip = mix(mix(r0, r1, .5f), back, flaps), mid = ring[1][e ? 2 : SIDES - 1];
        V en = norm(add(n[e ? 2 : SIDES - 1], v3(0, .2f, 0)));
        tri(f, r0, mid, tip, en, en, en, l2, l2, l2, p);
        tri(f, mid, r1, tip, en, en, en, l2, l2, l2, p);
      }
    }
  }
}

// fish and strips of meat dry on it
static void rack(Frame *f, float x, float z, float turn, float born) {
  float k = life(born, .35f, 39.2f, .6f);
  V o = on_ground(x, z, -.05f), a = aside(turn), n = ahead(turn);
  if (k <= 0 || !seen(f, o, 4))
    return;
  V l = mad(o, a, -1.7f), r = mad(o, a, 1.7f), up = v3(0, 1.9f * k, 0);
  for (int e = 0; e < 2; e++) {
    V c = e ? r : l;
    spar(f, mad(c, n, .6f), add(c, v3(0, 2.15f * k, 0)), .05f, timber);
    spar(f, mad(c, n, -.6f), add(c, v3(0, 2.15f * k, 0)), .05f, timber);
  }
  spar(f, add(mad(l, a, -.3f), up), add(mad(r, a, .3f), up), .05f, fresh);
  for (int i = 0; i < 8; i++) {
    float sway = .05f * sinf(now.wind * 2 + i);
    V p = add(mad(l, a, .25f + i * .42f), v3(0, 1.88f * k, 0)),
      q = add(p, v3(sway, -(.65f + .25f * rnd(i, 1, 919)) * k, sway));
    V w = mul(a, .13f), at_ = v3(.1f + .16f * i, .1f, 0);
    tri(f, sub(p, w), add(p, w), add(q, w), n, n, n, at_, at_, at_,
        (Part){FOLK_HIDE, GRAIN_Y, 90, 0});
    tri(f, sub(p, w), add(q, w), sub(q, w), n, n, n, at_, at_, at_,
        (Part){FOLK_HIDE, GRAIN_Y, 90, 0});
  }
}

// a hide laced into a frame
static void stretched(Frame *f, float x, float z, float turn, float born, int id) {
  float k = life(born, .35f, 39.4f, .6f);
  V o = on_ground(x, z, -.05f), a = aside(turn), n = ahead(turn);
  if (k <= 0 || !seen(f, o, 4))
    return;
  V up = norm(add(v3(0, 1, 0), mul(n, -.22f))), l = mad(o, a, -1.05f), r = mad(o, a, 1.05f),
    mid = mad(o, up, 1.25f * k);
  spar(f, l, mad(l, up, 2.4f * k), .055f, fresh);
  spar(f, r, mad(r, up, 2.4f * k), .055f, fresh);
  spar(f, mad(mad(l, up, .3f * k), a, -.2f), mad(mad(r, up, .3f * k), a, .2f), .05f, timber);
  spar(f, mad(mad(l, up, 2.2f * k), a, -.2f), mad(mad(r, up, 2.2f * k), a, .2f), .05f, timber);
  spar(f, mad(mid, n, .03f), add(mad(o, n, -1.1f), v3(0, 0, 0)), .05f, timber);
  enum { EDGE = 10 };
  static const float out[EDGE][2] = {{0, .86f}, {.30f, .80f}, {.86f, .92f}, {.56f, .30f},
      {.60f, -.30f}, {.90f, -.92f}, {.24f, -.70f}, {0, -.98f}, {-.24f, -.70f}, {-.90f, -.92f}};
  V spot = v3(.1f + .2f * id, .1f, id);
  for (int i = 0; i < 14; i++) { // the shape is the same left and right
    int p = i % 7, q = p + 1, s_ = i < 7 ? 1 : -1;
    V A = add(mad(mid, a, s_ * fabsf(out[p][0])), mul(up, 1.0f * k * out[p][1])),
      B = add(mad(mid, a, s_ * fabsf(out[q][0])), mul(up, 1.0f * k * out[q][1]));
    tri(f, mid, A, B, n, n, n, spot, spot, spot, (Part){FOLK_HIDE, GRAIN_Y, id, 0});
  }
}

static void stumps(Frame *f) { // what is left of the birches of the clearing
  for (int i = 0; i < 26; i++) {
    float a = i * 2.4f, r = 20 + 13 * rnd(i, 1, 920), x = STONE_AT.x + r * sinf(a),
          z = STONE_AT.z + r * cosf(a);
    float k = life(24.1f + r * .02f, .3f, 40 + 4 * rnd(i, 2, 920), .8f);
    if (k <= 0 || fabsf(x) < 3)
      continue;
    V o = on_ground(x, z, -.1f);
    if (!seen(f, o, 1))
      continue;
    float w = .20f + .10f * rnd(i, 3, 920);
    drum(f, o, w * 1.25f, w, (.45f + .3f * rnd(i, 4, 920)) * k, 7, a, fresh);
  }
}

static void camp(Frame *f) {
  if (now.T < 21 || now.T > 56)
    return;
  for (int i = 0; i < HUTS; i++)
    hut(f, i);
  for (int i = 0; i < FIRES; i++)
    fire(f, i);
  fluid_column(f, on_ground(FIRE[0][0], FIRE[0][1], 2.2f), 2.6f, 18.3f, 31.7f, 201);
  fluid_thread(f, on_ground(FIRE[1][0], FIRE[1][1], 1.5f), 1.4f, FIRE[1][3], 31.7f, 202);
  fluid_thread(f, on_ground(FIRE[2][0], FIRE[2][1], 1.5f), 1.4f, FIRE[2][3], 31.7f, 203);
  rack(f, -5, -396, .3f, 27.2f);
  rack(f, 28, -419, 1.7f, 28.1f);
  rack(f, -25, -417, 1.2f, 29.7f);
  rack(f, -13, -432, 2.2f, 28.4f);
  stretched(f, -15, -413, .5f, 28.9f, 1);
  stretched(f, -4, -437, 2.6f, 28.f, 2);
  stretched(f, 20, -416, 1.9f, 27.6f, 3);
  stumps(f);
  folk_camp_people(f);
}

// ---- the wooden bridge, one span a beat from 15.1 -----------------------------------------------
static void trestle(Frame *f, float z, float y, float piles, float low) { // raking piles, a brace
  const float bed = -4.6f;
  for (int s = -1; s <= 1; s += 2) {
    spar(f, v3(s * 3.5f, bed + low, z), v3(s * 2.3f, bed + (y - bed) * piles, z), .26f, timber);
    spar(f, v3(s * 1.2f, bed + low, z), v3(s * .9f, bed + (y - bed) * piles, z), .22f, timber);
    spar(f, v3(s * 3.2f, -1.2f + low, z),
         v3(-s * 2.5f, -1.2f + (y + 1.2f) * piles + low * (1 - piles), z), .12f, timber);
  }
}

// A ramp of planks from the road (z = foot) to the deck (z = top), on beams and low posts. k: 0..1,
// it grows from the foot to the deck; end: 0 our side, 1 the far one
static void ramp(Frame *f, float foot, float top, float k, float low, int end) {
  enum { BOARDS_ = 16, POSTS = 4 };
  if (k <= 0)
    return;
  V at_[BOARDS_ + 1];
  for (int i = 0; i <= BOARDS_; i++) {
    float z = lerp(foot, top, (float)i / BOARDS_);
    at_[i] = v3(road_x(z), bridge_way(z) - .05f + low, z);
  }
  float reach = fminf(k, 1) * BOARDS_;
  for (int i = 0; i < POSTS; i++) { // the posts stand first
    int n = 3 + i * 4;
    float up = clamp((reach - n + 4) / 2, 0, 1), g = ground_at(at_[n].x, at_[n].z);
    if (up <= 0)
      continue;
    for (int s = -1; s <= 1; s += 2) {
      V p = add(at_[n], v3(s * 1.7f, -.25f, 0));
      spar(f, v3(p.x, g - .8f + low, p.z),
           v3(p.x, lerp(g - .8f + low, p.y, up), p.z), .17f, timber);
    }
  }
  for (int i = 0; i < BOARDS_ && i < reach; i++) {
    V a = at_[i], b = at_[i + 1], c = mix(a, b, .5f), d = mul(sub(b, a), .49f);
    float wide = lerp(1.8f, 2.5f, (float)i / BOARDS_);
    for (int s = -1; s <= 1; s += 2)
      spar(f, add(a, v3(s * 1.7f, -.24f, 0)), add(b, v3(s * 1.7f, -.24f, 0)), .17f, dark_planks);
    box(f, c, v3(wide, 0, 0), v3(0, .09f, 0), d,
        (Part){FOLK_WOOD, GRAIN_X, (70 + end * 20 + i) * 2 + (i * 7 % 3 == 0), 0});
  }
}

static void wooden_bridge(Frame *f) {
  float down = ease(at(19, 1) - .2f, at(19, 3)); // it sinks while the stone arches stand up
  if (now.T < at(15, 1) - .6f || down >= 1 || !seen(f, BRIDGE_AT, 40))
    return;
  const float span = 13, z0 = BRIDGE_AT.z - 26, deck = 2.9f, low = -8.5f * down;
  // first the end on our side, then span by span, last the way down on the other
  ramp(f, RAMP_NEAR, z0, clamp((now.T - at(15, 1) + .55f) / .5f, 0, 1), low, 0);
  float first = rise(at(15, 1) - .35f, .3f);
  if (first > 0)
    trestle(f, z0, deck + low, first, low);
  ramp(f, RAMP_FAR, z0 + 4 * span, clamp((now.T - at(15, 4) - .35f) / .5f, 0, 1), low, 1);
  for (int i = 0; i < 4; i++) {
    float born = at(15, 1 + i), piles = rise(born, .25f), way = rise(born + .15f, .35f),
          rail = rise(born + .4f, .25f);
    if (piles <= 0)
      continue;
    float a = z0 + i * span, b = a + span, y0 = deck + .5f * sinf(3.1416f * i / 4) + low,
          y1 = deck + .5f * sinf(3.1416f * (i + 1) / 4) + low;
    trestle(f, b, y1, piles, low);
    if (way <= 0)
      continue;
    float m = a + (b - a) * fminf(way, 1), ym = lerp(y0, y1, fminf(way, 1));
    for (int s = -1; s <= 1; s += 2)
      spar(f, v3(s * 2, y0 - .25f, a), v3(s * 2, ym - .25f, m), .22f, dark_planks);
    int boards = 14;
    for (int j = 0; j < boards; j++) { // the planks run ahead over the beams
      float u = (j + .5f) / boards;
      if (u > way)
        break;
      box(f, v3(.12f * (rnd(i, j, 921) - .5f), lerp(y0, y1, u), lerp(a, b, u)), v3(2.55f, 0, 0),
          v3(0, .09f, 0), v3(0, 0, .42f),
          (Part){FOLK_WOOD, GRAIN_X, (i * boards + j) * 2 + (rnd(i, j, 922) < .5f), 0});
    }
    for (int s = -1; s <= 1; s += 2) {
      for (int j = 0; j < 3; j++) {
        float u = j / 3.f, y = lerp(y0, y1, u), z = lerp(a, b, u);
        if (rail > 0)
          spar(f, v3(s * 2.4f, y - .3f, z), v3(s * 2.4f, y + 1.25f * rail, z), .10f, timber);
      }
      if (rail > 0)
        spar(f, v3(s * 2.4f, y0 + 1.2f * rail, a), v3(s * 2.4f, y1 + 1.2f * rail, b), .09f, fresh);
    }
  }
}

// ---- on the rock --------------------------------------------------------------------------------
static void hall(Frame *f, V o, float hx, float wall, float roof, float hz, float turn, float born,
    float gone, int id) {
  float up = life(born, .3f, gone, .7f), hat = life(born + .25f, .35f, gone - .1f, .6f);
  if (up <= 0)
    return;
  V z = ahead(turn), x = aside(turn);
  block(f, o, hx, wall * up, hz, turn, (Part){FOLK_WOOD, GRAIN_Y, BOARDS + (id & 15) * 2, 0});
  if (hat > 0) {
    V r = add(o, v3(0, wall * up, 0));
    saddle(f, add(r, v3(0, -.9f, 0)), hx * 1.4f, roof * hat, hz * 1.1f, turn,
        (Part){FOLK_STRAW, GRAIN_Y, id, 0}, dark_planks);
    for (int e = -1; e <= 1; e += 2) { // the crossed boards on the gables
      V g = add(mad(r, z, e * hz * 1.11f), v3(0, (roof - 2.1f) * hat, 0));
      spar(f, mad(g, x, hat), add(mad(g, x, -hat), v3(0, 2.3f * hat, 0)), .16f * hat, fresh);
      spar(f, mad(g, x, -hat), add(mad(g, x, hat), v3(0, 2.3f * hat, 0)), .16f * hat, fresh);
    }
    block(f, mad(o, z, hz), 1.2f, fminf(2.8f, wall) * hat, .12f, turn, dark);
  }
}

// When the castle's wall begins to rise there, as begins() in castle.c. a: radians from north.
// west: when it begins in the west, 44.4 for the wall itself; 45 for the stakes, which go when
// the first courses stand
static float walls_come(float a, float west) {
  float d = a * 57.29578f - 360 * floorf(a * 57.29578f / 360);
  d = d < 200 ? d + 360 : d;
  return d < 400 ? lerp(west, 48.9f, smooth(225, 400, d) * .4f + .6f * clamp((d - 225) / 175, 0, 1))
                 : lerp(48.9f, 46.2f, smooth(430, 540, d));
}

static V rim(float a) { // the last firm place before the edge of the rock, in this direction
  float k = 1.12f;
  while (k > .93f && ground_at(56.5f * k * sinf(a), 39.5f * k * cosf(a)) < ROCK_TOP - 1.4f)
    k -= .02f;
  return on_ground(56.5f * (k - .02f) * sinf(a), 39.5f * (k - .02f) * cosf(a), -.6f);
}

// The walk goes before the masons come: the castle's walls as in begins(), its towers and gate as
// in castle.c. a: radians from north, reach: radians to both sides that must be free, too
static float walk_goes(float a, float reach) {
  static const float stone[9][2] = { // degrees from north, when its scaffold rises
      {92, 47.8f}, {134, 46.8f}, {178, 45.8f}, {222, 44.2f}, {266, 44.5f}, {308, 46.2f},
      {356, 47.3f}, {33, 48.4f}, {53, 48.7f}};
  float first = 1e6f;
  for (int e = -1; e <= 1; e++)
    first = fminf(first, walls_come(a + e * reach, 44.4f));
  for (int i = 0; i < 9; i++) {
    float d = a - stone[i][0] * .0174533f;
    d = fabsf(d - 6.28319f * floorf(d / 6.28319f + .5f));
    if (d < reach + .16f)
      first = fminf(first, stone[i][1]);
  }
  return first - .1f;
}

// A walk of boards behind the stakes: a post at every second stake, a joist from the stake to it,
// on them the boards. Each piece rests on what stands before it comes and after it has gone
static void stake_walk(Frame *f, const V *foot, int stakes, float from, float zip, float gate) {
  enum { MOST = 96 };
  static V post[MOST];
  static int known;
  const int n = stakes / 2;
  const float step = 6.28319f / n;
  for (int i = 0; i <= n && !known; i++) { // just inside the stakes, on the ground there
    V m = v3(0, 0, 0);
    for (int e = -1; e <= 1; e++)
      m = mad(m, foot[((2 * i + e) % stakes + stakes) % stakes], 1 / 3.f);
    V in = norm(v3(-m.x, 0, -m.z));
    post[i] = on_ground(m.x + 2 * in.x, m.z + 2 * in.z, 0);
  }
  known = 1;
  float goes[MOST], comes[MOST];
  for (int i = 0; i < n; i++) {
    float a = from + step * i;
    comes[i] = zip + 3.6f * BEAT * (i + 1.f) / n + .25f;
    // one piece after the other
    goes[i] = walk_goes(a + step * .5f, step * .5f) - .4f - .05f * (i % 5);
    if (fabsf(a + step * .5f - 6.28319f - gate) < .13f + step * .5f || goes[i] < comes[i] + .6f)
      goes[i] = comes[i] = 0; // the gate, and where the masons come at once
  }
  for (int i = 0; i <= n; i++) {
    float board = i < n ? life(comes[i], .2f, goes[i], .2f) : 0; // slides along from post to post
    float up = i < n && goes[i] > 0 ? life(comes[i] - .2f, .2f, goes[i] + .2f, .2f) : 0;
    if (i > 0 && goes[i - 1] > 0)
      up = fmaxf(up, life(comes[i - 1] - .2f, .2f, goes[i - 1] + .2f, .2f));
    if (up > 0) {
      const V top = add(post[i], v3(0, 2.9f * up, 0)), stake = foot[(2 * i) % stakes];
      spar(f, add(post[i], v3(0, -.6f, 0)), top, .16f, timber);
      spar(f, v3(stake.x, top.y - .1f, stake.z), add(top, v3(0, -.1f, 0)), .11f, timber);
    }
    if (board > 0) {
      const V high = v3(0, 3.05f, 0), a = add(post[i], high), b = add(post[i + 1], high);
      const V out = norm(v3(a.x + b.x, 0, a.z + b.z)), to = mix(a, b, board);
      const V l = mul(out, .55f), y = v3(0, .1f, 0), d = mul(sub(to, a), .5f);
      box(f, mad(mix(a, to, .5f), out, .45f), l, y, d, planks);
    }
  }
}

// like a zip round the edge from 18.1 on, while the lens climbs; the castle's walls take its place
static void palisade(Frame *f) {
  // it begins in the south and runs over the west; the gate is above the ramp
  const float zip = at(18, 1), from = 3.05f, gate = .75f;
  if (now.T < zip || now.T > 50.5f || !seen(f, v3(0, 78, 0), 74))
    return;
  enum { STAKES = 176 };
  static V foot[STAKES + 1];
  static int known;
  for (int i = 0; i <= STAKES && !known; i++)
    foot[i] = rim(from + 6.28319f * i / STAKES);
  known = 1;
  for (int i = 0; i < STAKES; i++) {
    float u = (float)i / STAKES, a = from + u * 6.28319f,
          k = life(zip + 3.6f * BEAT * u, .28f, walls_come(a, 45) + .25f, .5f);
    if (k <= 0 || fabsf(a - 6.28319f - gate) < .075f)
      continue;
    V o = foot[i], next = foot[i + 1];
    float h = (5.2f + 1.1f * rnd(i, 1, 930)) * k;
    drum(f, o, .92f, .84f, h, 6, i, (Part){FOLK_WOOD, GRAIN_Y, i, 0});
    drum(f, add(o, v3(0, h, 0)), .84f, 0, 1.5f * k, 6, i, (Part){FOLK_WOOD, GRAIN_Y, 1, 0});
    for (int e = 0; e < 2; e++) { // two rails bind them
      V out = v3(sinf(a), (1.6f + 2.4f * e) * k, cosf(a));
      spar(f, add(o, out), add(next, out), .13f, fresh);
    }
  }
  stake_walk(f, foot, STAKES, from, zip, gate);
  float k = life(zip + 1.2f, .4f, 46.4f, .5f);
  if (k <= 0)
    return;
  for (int e = -1; e <= 1; e += 2) { // the gate between two towers
    V o = v3(56 * sinf(gate + .085f * e), ROCK_TOP - .5f, 39 * cosf(gate + .085f * e));
    block(f, o, 1.7f, 9 * k, 1.7f, gate, timber);
    drum(f, add(o, v3(0, 9 * k, 0)), 3.1f, 0, 3.2f * k, 4, gate + .785f,
        (Part){FOLK_STRAW, GRAIN_Y, 62, 0});
  }
  spar(f, v3(56 * sinf(gate - .085f), ROCK_TOP + 6.4f * k, 39 * cosf(gate - .085f)),
      v3(56 * sinf(gate + .085f), ROCK_TOP + 6.4f * k, 39 * cosf(gate + .085f)), .5f, fresh);
  float top = ROCK_TOP - .4f;
  hall(f, v3(-10, top, 2), 5.6f, 4.4f, 8.6f, 14, 1.15f, zip + .5f, 46.3f, 60);
  hall(f, v3(16, top, 16), 3.4f, 2.8f, 4.8f, 6, .5f, zip + 1.1f, 46.0f, 63);
  hall(f, v3(-34, top, -12), 3.2f, 2.6f, 4.6f, 5.4f, -.5f, zip + .8f, 45.8f, 64);
  hall(f, v3(4, top, -20), 3.2f, 2.6f, 4.6f, 5.8f, 1.8f, zip + .2f, 45.6f, 65);
  V o = v3(33, top, -13); // the look-out
  for (int i = 0; i < 4; i++) {
    float sx = i & 1 ? 1 : -1, sz = i & 2 ? 1 : -1;
    spar(f, add(o, v3(3.4f * sx, 0, 3.4f * sz)), add(o, v3(2.4f * sx, 14 * k, 2.4f * sz)), .3f,
        timber);
    spar(f, add(o, v3(3.1f * sx, 4 * k, 3.1f * sz)),
        add(o, v3(-2.6f * sx * (sx == sz) + 2.6f * sx * (sx != sz), 11 * k,
                   2.6f * sz * (sx == sz) - 2.6f * sz * (sx != sz))),
        .16f, timber);
  }
  block(f, add(o, v3(0, 12.6f * k, 0)), 3.3f, 2.2f * k, 3.3f, 0, planks);
  for (int i = 0; i < 4; i++)
    spar(f, add(o, v3((i & 1 ? 2.8f : -2.8f), 14 * k, i & 2 ? 2.8f : -2.8f)),
        add(o, v3((i & 1 ? 2.8f : -2.8f), 17 * k, i & 2 ? 2.8f : -2.8f)), .2f, timber);
  drum(f, add(o, v3(0, 16.6f * k, 0)), 5.4f, 0, 4.4f * k, 4, .785f,
      (Part){FOLK_STRAW, GRAIN_Y, 61, 0});
  fluid_thread(f, v3(-10, ROCK_TOP + 13, 2), 1.6f, 43.4f, 45.4f, 204);
}

// ---- a boat: planked hull, open, with benches ---------------------------------------------------
void folk_boat(Frame *f, V o, V d, float length, float wide, int id) {
  enum { CUTS = 7 };
  static const float half[CUTS] = {.10f, .66f, .94f, 1, .92f, .62f, .04f},
                     sheer[CUTS] = {.62f, .40f, .30f, .28f, .32f, .46f, .80f};
  float rock = .10f * sinf(now.T * 1.9f + 2.1f * id); // it rocks
  V s = v3(-d.z, 0, d.x), up = norm(v3(s.x * rock, 1, s.z * rock)), in = add(o, v3(0, .2f, 0));
  s = cross(d, up);
  const Part hull = {FOLK_WOOD, GRAIN_X, 2 + (id & 1) * 2, 0}, floor = {FOLK_WOOD, GRAIN_X, 1, 0};
  for (int i = 0; i + 1 < CUTS; i++)
    for (int e = -1; e <= 1; e += 2) {
      V r[2], m[2], k[2], q[2];
      for (int g = 0; g < 2; g++) {
        V c = mad(o, d, length * ((i + g) / (CUTS - 1.f) - .5f));
        float w = wide * half[i + g] * e;
        r[g] = add(mad(c, s, w), mul(up, sheer[i + g] * 1.1f));
        m[g] = add(mad(c, s, w * .86f), mul(up, sheer[i + g] * .4f - .10f));
        k[g] = add(mad(c, s, w * .45f), mul(up, -.42f));
        q[g] = add(mad(c, s, w * .80f), mul(up, .02f));
      }
      face4(f, r[0], r[1], m[1], m[0], in, floor);
      face4(f, m[0], m[1], k[1], k[0], in, hull);
      face4(f, r[0], r[1], q[1], q[0], mad(in, s, 9 * e), hull); // seen from inside
      V c0 = mad(o, d, length * (i / (CUTS - 1.f) - .5f)),
        c1 = mad(o, d, length * ((i + 1) / (CUTS - 1.f) - .5f));
      face4(f, q[0], q[1], c1, c0, sub(o, v3(0, 5, 0)), floor);
    }
  for (int i = 0; i < 3; i++)
    box(f, add(mad(o, d, length * (-.24f + .22f * i)), v3(0, .24f, 0)), mul(s, wide * .86f),
        v3(0, .04f, 0), mul(d, .14f), hull);
}

// ---- the mill: 17.1; it stays until the ice -----------------------------------------------------
static void mill(Frame *f) {
  float born = at(17, 1) - .3f, k = life(born, .4f, 115.6f, 1.2f),
        hat = life(born + .3f, .35f, 115.4f, 1), wheel = life(born + .45f, .4f, 115.3f, 1);
  if (k <= 0 || !seen(f, MILL_AT, 34))
    return;
  // away from the water; downstream
  const V in = v3(.653f, 0, .757f), along = v3(.757f, 0, -.653f), up = v3(0, 1, 0);
  float turn = atan2f(along.x, along.z), T = now.T < 102.5f ? now.T : 102.5f,
        water = water_level(MILL_AT.z);
  int runs = now.T < 102.5f; // it stands still when everything goes out
  // x points to the water or away from it: along is z
  V o = mad(MILL_AT, in, -1), x = aside(turn), z = ahead(turn);
  float off = dot(x, in) > 0 ? -1 : 1; // side of the house, in x, that looks at the water
  o.y = -3.4f;
  const float floor_ = 5.8f, wall = 5.2f, hx = 4.4f, hz = 7.4f; // stone up to y = 2.4, boards above
  block(f, o, hx + .25f, floor_ * k, hz + .25f, turn, (Part){FOLK_ROCK, GRAIN_X, 1, 0});
  V quay = mad(o, x, off * (hx + 1.3f));
  block(f, quay, 1.3f, 3.1f * k, hz + 2.6f, turn, (Part){FOLK_ROCK, GRAIN_X, 2, 0});
  if (now.T < 46.4f) { // the miller, a sack on the shoulder
    V m = add(mad(quay, z, -(hz + 1.4f)), v3(0, 3.1f * k, 0));
    folk_person(f, m, mul(x, off),
        (Pose){.size = 1.1f * k, .left = 1, .right = -.6f, .bow = .1f, .clothes = 1});
    lump(f, add(m, v3(0, 1.95f * k, 0)), .42f * k, .6f, .2f, 5, 0, v3(0, 1, 0), 8, 5,
        (Part){FOLK_STRAW, 0, 21, 0});
  }
  V sill = add(o, v3(0, floor_ * k, 0));
  block(f, sill, hx, wall * k, hz, turn, (Part){FOLK_WOOD, GRAIN_Y, BOARDS + 21, 0});
  for (int i = 0; i < 5; i++) // its frame of posts, a rail, braces, all in dark oak
    for (int s = -1; s <= 1; s += 2) {
      V p = mad(mad(sill, x, (hx + .06f) * s), z, -hz + hz * .5f * i), q = mad(p, z, hz * .5f);
      spar(f, p, add(p, v3(0, wall * k, 0)), .17f, timber);
      if (i < 4) {
        spar(f, add(p, v3(0, .15f, 0)), add(q, v3(0, .15f, 0)), .16f, timber);
        spar(f, add(p, v3(0, 2.7f * k, 0)), add(q, v3(0, 2.7f * k, 0)), .13f, timber);
        if (i == 0 || i == 3)
          spar(f, add(i ? q : p, v3(0, .2f, 0)), add(i ? p : q, v3(0, 2.7f * k, 0)), .12f, timber);
        else { // shutters, a dark opening between them
          V w = add(mad(mad(p, z, hz * .25f), x, .06f * s), v3(0, 3.2f * k, 0));
          block(f, w, .10f, 1.2f * k, .55f, turn, dark);
          block(f, mad(mad(w, z, .95f), x, .05f * s), .06f, 1.25f * k, .36f, turn, fresh);
          block(f, mad(mad(w, z, -.95f), x, .05f * s), .06f, 1.25f * k, .36f, turn, fresh);
        }
      }
    }
  for (int s = -1; s <= 1; s += 2)
    block(f, mad(sill, z, hz * s), .9f, 2.4f * k, .14f, turn, dark);
  if (hat > 0) { // thatch in two slopes, thick at the eaves
    V r = add(sill, v3(0, wall * k, 0)); // it grows on the walls and sinks with them
    const Part straw = {FOLK_STRAW, GRAIN_Y, 70, 0};
    for (int e = -1; e <= 1; e += 2) {
      V a = add(mad(mad(r, x, 6.2f * e), z, -hz - 1), v3(0, -1.5f, 0)),
        b = add(mad(mad(r, x, 6.2f * e), z, hz + 1), v3(0, -1.5f, 0));
      V c = add(mad(mad(r, x, 3.0f * e), z, hz + .7f), v3(0, 2.1f * hat, 0)),
        d = add(mad(mad(r, x, 3.0f * e), z, -hz - .7f), v3(0, 2.1f * hat, 0));
      V t0 = add(mad(r, z, -hz - .2f), v3(0, 6.6f * hat, 0)),
        t1 = add(mad(r, z, hz + .2f), v3(0, 6.6f * hat, 0));
      face4(f, a, b, c, d, r, straw);
      face4(f, d, c, t1, t0, r, straw);
      V drop = add(mul(x, -.5f * e), v3(0, -.45f, 0));
      face4(f, a, b, add(b, drop), add(a, drop), r, (Part){FOLK_STRAW, GRAIN_X, 71, 0});
      for (int g = 0; g < 2; g++) { // the gable, boarded
        V m = mad(r, z, g ? hz : -hz), h0 = add(m, v3(0, 6 * hat, 0)),
          h1 = mad(add(m, v3(0, 1.9f * hat, 0)), x, 2.8f * e), h2 = mad(m, x, hx * e);
        face4(f, m, h2, h1, h0, r, (Part){FOLK_WOOD, GRAIN_Y, 3, 0});
      }
      spar(f, mad(mad(t0, x, 1.1f * e), up, -.7f * hat),
           mad(mad(t0, x, -.8f * e), up, 1.3f * hat), .14f, fresh);
      spar(f, mad(mad(t1, x, 1.1f * e), up, -.7f * hat),
           mad(mad(t1, x, -.8f * e), up, 1.3f * hat), .14f, fresh);
    }
    for (int i = 0; i < 9; i++) { // rods that hold the ridge
      V m = add(mad(r, z, -hz + i * hz * .25f), v3(0, 6.75f * hat, 0));
      spar(f, mad(mad(m, x, -.9f), up, -1.1f), mad(mad(m, x, .5f), up, .35f), .08f, timber);
      spar(f, mad(mad(m, x, .9f), up, -1.1f), mad(mad(m, x, -.5f), up, .35f), .08f, timber);
    }
    if (runs && now.T < 80)
      fluid_thread(f, add(r, v3(0, 6.5f, 0)), 1.1f, born + 1, 80, 205);
  }
  if (wheel <= 0)
    return;
  // the wheel, its lower third in the river, which drives it from below
  const float R = 3.8f;
  V hub = mad(o, in, -8.3f), side = mul(in, -1);
  hub.y = water + 1.5f;
  float r = R * wheel, a0 = T * 1.25f;
  spar(f, mad(hub, side, 1.7f), mad(hub, side, -5), .30f, timber);
  enum { FLOATS = 20 };
  for (int i = 0; i < FLOATS; i++) {
    float a = a0 + i * 6.28319f / FLOATS, b = a + 6.28319f / FLOATS;
    V u = add(mul(along, cosf(a)), mul(up, sinf(a))),
      v = add(mul(along, cosf(b)), mul(up, sinf(b)));
    for (int s = -1; s <= 1; s += 2) {
      V c = mad(hub, side, 1.05f * s);
      spar(f, mad(c, u, r), mad(c, v, r), .20f, i & 1 ? fresh : planks);
      spar(f, mad(c, u, r * .82f), mad(c, v, r * .82f), .09f, timber);
      if (i % 5 == 0) { // spokes run in pairs past the axle
        V q = mul(v3(0, 0, 0), 0);
        q = mad(q, cross(side, u), .30f);
        spar(f, add(c, q), add(mad(c, u, r), q), .13f, timber);
        spar(f, sub(c, q), sub(mad(c, u, r), q), .13f, timber);
      }
    }
    box(f, mad(hub, u, r * .96f), mul(side, 1.05f), mul(u, .52f * wheel), mul(cross(side, u), .06f),
        (Part){FOLK_WOOD, GRAIN_X, sinf(a) < -.1f ? 2 : 3, 0});
  }
  // a wall of boards in the river leads the water to the wheel
  float runs_in = life(born + .8f, .4f, 102.5f, .1f);
  for (int i = 0; i < 6; i++) {
    float show = rise(born + .1f * i, .3f);
    if (show <= 0 || now.T > DARKEST)
      continue;
    V a = mad(mad(hub, along, 1 - 2.6f * i), side, 1.5f + .10f * i * i);
    V b = mad(mad(hub, along, -1.6f - 2.6f * i), side, 1.5f + .10f * (i + 1) * (i + 1));
    float top = water - 1.2f + 1.9f * show;
    a.y = b.y = top - .75f;
    V m = mix(a, b, .5f), h = mul(sub(b, a), .5f);
    box(f, m, h, v3(0, .75f, 0), mul(norm(cross(h, up)), .07f), i & 1 ? fresh : planks);
    spar(f, v3(b.x, water - 2.5f, b.z), v3(b.x, top + .35f, b.z), .15f, timber);
  }
  if (runs_in <= 0 || !runs)
    return;
  for (int i = 0; i < 9; i++) { // the race between it and the quay, fast and white
    float x0 = 2.2f - 1.7f * i, x1 = x0 - 1.7f, n0 = .6f * i, n1 = .6f * (i + 1);
    float w0 = 1.35f + .10f * n0 * n0, w1 = 1.35f + .10f * n1 * n1;
    V a = mad(hub, along, x0), b = mad(hub, along, x1);
    a.y = b.y = water + .07f;
    quad(f, mad(a, side, -1.3f), mad(a, side, w0), mad(b, side, w1), mad(b, side, -1.3f), up,
         (Part){FOLK_WATER, GRAIN_X, 2 + i, 0});
  }
  for (int i = 0; i < 150; i++) { // drops, thrown off the rim in the light
    float takes = .55f + .45f * rnd(i, 1, 924), clock = now.T / takes + rnd(i, 2, 924),
          u = (clock - floorf(clock)) * takes;
    int id = (int)floorf(clock);
    float a = .5f - 1.5f * rnd(id, i, 925), fast = 2.2f + 3.4f * rnd(id, i, 926);
    float sd = 2.3f * (rnd(id, i, 927) - .5f);
    V dir = v3(along.x * (.9f + .4f * cosf(a)), .25f + .9f * rnd(id, i, 928),
        along.z * (.9f + .4f * cosf(a)));
    V p = mad(mad(mad(hub, along, r * 1.08f * cosf(a)), up, r * 1.08f * sinf(a)), side, sd);
    p = mad(p, dir, fast * u), p = mad(p, side, sd * u), p.y -= 4.9f * u * u;
    if (p.y < water + .05f)
      continue;
    V v = add(mul(dir, fast), v3(0, -9.8f * u, 0));
    line(f, p, mad(p, v, .035f), .105f, i % 3 ? v3(1, 1, 1) : f->sky.band[1],
        (Pen){.min = 1.4f, .fade = .02f});
  }
  for (int i = 0; i < 12; i++) { // foam where it strikes the river, and downstream of it
    float clock = now.T * .8f + i * .37f, u = clock - floorf(clock);
    V p = mad(mad(hub, along, 1.2f + 7 * u + .5f * i * .3f), side,
        1.8f * (rnd(i, (int)floorf(clock), 929) - .5f));
    p.y = water + .05f;
    powder(f, p, (.55f + .5f * u), .38f * (1 - u) * smooth(0, .1f, u),
        (i * 17 + (int)floorf(clock) * 5) & 1023, now.T * .8f + i);
  }
}

// ---- the old road, near the lens a ribbon of its own; folk_floor paints the rest ----------------
#define RIBBON_ENDS 46.f

static void old_road(Frame *f) {
  if (now.T < 33 || now.T > RIBBON_ENDS)
    return;
  float reach = -404 + 260 * (now.T - 33), last[2] = {0, 0}, was = 0;
  for (int i = 0; i <= 200; i++) {
    float z = -404 + i, x = road_x(z);
    if (z > reach || z > -204)
      break;
    float wide = 1.55f + .35f * (noise(z / 3.1f, 1, 947) - .5f),
          w1 = 1.55f + .35f * (noise(z / 3.1f, 8, 947) - .5f);
    float now_[2] = {x - wide, x + w1};
    if (i && (z <= RAMP_NEAR || z > RAMP_FAR) && seen(f, v3(x, 3, z), 5)) {
      float z0 = z - 1;
      V a = on_ground(last[0], z0, .10f), b = on_ground(last[1], z0, .10f),
        c = on_ground(now_[1], z, .10f), d = on_ground(now_[0], z, .10f),
        m = on_ground(was, z0, .13f), n = on_ground(x, z, .13f), up = v3(0, 1, 0);
      const Part p = {FOLK_PATH, GRAIN_X, 0, 0};
      V l = v3(-1, 0, z), r = v3(1, 0, z), o = v3(0, 0, z);
      tri(f, a, m, n, up, up, up, l, o, o, p);
      tri(f, a, n, d, up, up, up, l, o, l, p);
      tri(f, m, b, c, up, up, up, o, r, r, p);
      tri(f, m, c, n, up, up, up, o, r, o, p);
    }
    last[0] = now_[0], last[1] = now_[1], was = x;
  }
}

void folk_scenery(Frame *f) {
  village_scenery(f);
  people_scenery(f);
}
void folk_world(Frame *f) {
  camp(f);
  old_road(f);
  wooden_bridge(f);
  palisade(f);
  mill(f);
  village_world(f);
  people_world(f);
  village_castle_road(f);
}

// ---- on the ground: the clearing, the old road, the fields --------------------------------------
static float off_segment(float x, float z, float ax, float az, float bx, float bz) {
  float ex = bx - ax, ez = bz - az,
        u = clamp(((x - ax) * ex + (z - az) * ez) / (ex * ex + ez * ez), 0, 1);
  float dx = x - ax - ex * u, dz = z - az - ez * u;
  return sqrtf(dx * dx + dz * dz);
}

V folk_floor(const Frame *f, const Spot *s, V c) {
  float T = now.T, x = s->p.x, z = s->p.z;
  if (T < 23.7f || T > 88)
    return c;
  float dx = x - STONE_AT.x, dz = z - STONE_AT.z, r = sqrtf(dx * dx + dz * dz);
  if (r < 44) { // the clearing
    float patch =
              .55f * noise(x / 9 + .2f * z / 9, z / 4, 943) + .45f * noise(x / 3.1f, z / 2.3f, 946),
          d = r + 9 * (patch - .5f) + 2 * s->jn;
    if (d < 38 * smooth(23.7f, 24.9f, T)) {
      c = patch > .62f   ? v3(.68f, .77f, .36f)
          : patch > .40f ? v3(.60f, .72f, .33f)
                         : v3(.50f, .65f, .30f);
    }
    // where feet go: round the fire and from door to door
    float trod = 1e9f, open = smooth(25, 27, T);
    for (int i = 0; i < HUTS; i++) { // each path runs out from the fire before its hut stands
      float come = smooth(HUT[i][4] - .8f, HUT[i][4], T);
      if (come <= 0)
        continue;
      float hx = lerp(4.5f, HUT[i][0], come), hz = lerp(-424, HUT[i][1], come);
      float dx = x - HUT[i][0], dz = z - HUT[i][1];
      float floor_ = 1.2f * smooth(7, 2, sqrtf(dx * dx + dz * dz) - 2) * smooth(.75f, 1, come);
      trod = fminf(trod, off_segment(x, z, 4.5f, -424, hx, hz) - .75f - floor_);
    }
    float own = sqrtf((x - 4.5f) * (x - 4.5f) + (z + 424) * (z + 424)) - 7.5f * open;
    trod = fminf(trod, own) + 1.7f * (noise(x / 2.3f, z / 2.3f, 945) - .5f) + .8f * s->jn;
    if (trod < 0 && T > 25)
      c = trod < -3 ? v3(.80f, .66f, .48f) : v3(.70f, .60f, .40f);
    for (int i = 0; i < FIRES; i++) { // ashes
      float ax = x - FIRE[i][0], az = z - FIRE[i][1];
      if (T > FIRE[i][3] && ax * ax + az * az < 3.2f * FIRE[i][2] * FIRE[i][2])
        c = v3(.36f, .29f, .31f);
    }
  }
  c = fields_floor(f, s, c);
  c = village_floor(f, s, c);
  int ribbon = T < RIBBON_ENDS && z > -404 && z < -205;
  // the old road, from the stone outwards
  if (T > 33 && !ribbon && z > -900 && z < -120 && r > 5 && fabsf(x) < 14) {
    float wide = fmaxf(T < 45 ? 1.5f : 2.6f, .0065f * s->dist) + .8f * s->jn, bend = road_x(z);
    float round_ = r < 12 ? 5.5f * sqrtf(fmaxf(0, 1 - r * r / 144)) : 0; // it goes round the stone
    if (fabsf(x - bend - round_) < wide && fabsf(z + 420) < 40 + 260 * (T - 33))
      c = s->jn > .1f ? v3(.90f, .78f, .58f) : v3(.82f, .69f, .51f);
  }
  return c;
}
