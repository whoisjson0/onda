// marsh.c: what stands on the marsh: rows of reed and bushes, palms, the launch pad, reeds near the
// camera, birds. Places are on the pad's map: x south, y over the sea, z east.
#include "story.h"
#include "map.h"

static V eye(const Frame *f) { // the camera on that map
  return add(f->cam.o, v3(fly.over.x, fly.over.y + PROBE_UP, fly.over.z));
}

// Thin things are drawn at least a pixel wide, so from high above all of them together would be a
// pale dot on the land, or on a cloud over it. They fade on the way up, while the pad lies behind
// the camera.
#define PAD_GONE 30000.f // metres; from here on nothing is drawn
static float faded(void) { return lerp(1, .01f, smooth(PAD_GONE, 15000, fly.high)); }

// ---- rows of reed and bushes -----------------------------------------------------
static void banks(Frame *f, float share) {
  for (int i = 0; i < REED_BANKS && share > 0; i++) {
    const Reed_bank *b = &reed_bank[i];
    V from = v3(b->x0, 0, b->z0), way = v3(b->x1 - b->x0, 0, b->z1 - b->z0);
    float all = len(way), step = (b->z0 + 440) * .0012f, y = 0;
    way = mul(way, 1 / all);
    V n = v3(way.z, 0, -way.x);
    for (float s = 0; s < all; s += step) {
      float y1 = bank_top(i, s + step) * share;
      V a = mad(from, way, s), c = mad(from, way, s + step);
      V p[4] = {on_map(v3(a.x, -.3f, a.z)), on_map(v3(c.x, -.3f, c.z)), on_map(v3(c.x, y1, c.z)),
                on_map(v3(a.x, y, a.z))};
      Part q = {LAUNCH_LAND, 0, i * 16, 0};
      V l[4] = {{s, -y, y}, {s + step, -y1, y1}, {s + step, 0, y1}, {s, 0, y}};
      tri(f, p[0], p[1], p[2], n, n, n, l[0], l[1], l[2], q);
      tri(f, p[0], p[2], p[3], n, n, n, l[0], l[2], l[3], q);
      y = y1;
    }
  }
}

V bank_paint(const Frame *f, Spot *s) { // local.y: metres below its upper edge, local.z: its height
  s->glow = 1;
  int i = s->id / 16, ink = INK_FAR + reed_bank[i].ink;
  float rim = .0017f * (reed_bank[i].z0 + 440), lump = noise(s->local.x / (rim * 5), i, 837);
  if (-s->local.y < rim * (.3f + 1.1f * lump) && s->local.z > reed_bank[i].grass * .9f)
    return f->ink[ink][0];
  return f->ink[ink][-s->local.y < rim * (3 + 3 * lump) ? 1 : 2];
}

// ---- palms -----------------------------------------------------------------------
V reed_paint(const Frame *f, Spot *s) { // palms too
  s->glow = 1;
  return f->ink[INK_REED][s->id / 16];
}

// A cabbage palm: a thin stem and a ball of fans that droop.
static void palm(Frame *f, V foot, float high, float lean, int seed) {
  enum { FANS = 26, PARTS = 5 };
  V last = foot, x = v3(1, 0, 0), up = v3(0, 1, 0);
  for (int i = 1; i <= PARTS; i++) {
    float k = (float)i / PARTS;
    V p = mad(mad(foot, up, high * k), x, lean * high * k * k);
    line(f, on_map(last), on_map(p), .042f * high * (1.2f - .4f * k), f->ink[INK_REED][2],
         (Pen){.min = .8f, .fade = faded()});
    last = p;
  }
  for (int i = 0; i < FANS; i++) {
    float a = 2.4f * i + rnd(seed, i, 872), lift = 1.35f - 1.9f * i / FANS;
    float r = high * (.17f + .06f * rnd(seed, i, 873));
    V way = v3(cosf(a) * cosf(lift), sinf(lift), sinf(a) * cosf(lift));
    V side = norm(cross(way, fabsf(way.y) > .9f ? x : up));
    V mid = mad(last, way, .6f * r), tip = add(mad(last, way, r), v3(0, -.30f * r, 0));
    V p[4] = {on_map(last), on_map(mad(mid, side, .20f * r)), on_map(tip),
              on_map(mad(mid, side, -.20f * r))};
    V n = v3(0, 0, -1), l[4] = {{0, 0, 0}, {.1f, .1f, 0}, {0, .2f, 0}, {-.1f, .1f, 0}};
    // those on the side of the sun, at the edge of the ball, catch its light
    int ink = way.x < -.45f && lift > -.3f && i % 3 == 0 ? 0 : i & 1 ? 1 : 2;
    Part part = {LAUNCH_PALM, 0, ink * 16 + (seed & 15), 0};
    tri(f, p[0], p[1], p[2], n, n, n, l[0], l[1], l[2], part);
    tri(f, p[0], p[2], p[3], n, n, n, l[0], l[2], l[3], part);
  }
}

static void palms(Frame *f) {
  static const struct { float x, z, high, lean; } at[] = {
      {-104, -104, 11.5f, .10f}, {-97, -98, 8.6f, -.08f}, {-90, -108, 9.8f, .16f},
      {-250, -46, 10.5f, -.12f}, {-262, -44, 8, .1f}};
  for (int i = 0; i < COUNT(at); i++)
    palm(f, v3(at[i].x, .3f, at[i].z), at[i].high, at[i].lean, i);
}

// ---- the pad ---------------------------------------------------------------------
enum { STEEL, CONCRETE, WHITE, DARK };

V pad_paint(const Frame *f, Spot *s) {
  static const V c[4][3] = { // towards the sun, across it, away from it
      [STEEL] = {{1, .58f, .40f}, {.40f, .20f, .49f}, {.25f, .13f, .43f}},
      [CONCRETE] = {{1, .76f, .60f}, {.66f, .42f, .64f}, {.33f, .20f, .51f}},
      [WHITE] = {{1, .94f, .80f}, {.93f, .62f, .64f}, {.42f, .28f, .62f}},
      [DARK] = {{.42f, .20f, .44f}, {.26f, .13f, .40f}, {.17f, .085f, .33f}}};
  (void)f;
  s->glow = 1;
  return c[s->id / 16][s->nl > .14f ? 0 : s->nl > -.25f ? 1 : 2];
}

// A block on the pad: its middle on the map and half its sizes.
static void block(Frame *f, V at, float x, float y, float z, int kind) {
  box(f, on_map(at), v3(x, 0, 0), v3(0, y, 0), v3(0, 0, z), (Part){LAUNCH_TOWER, 0, kind * 16, 0});
}

static void rod(Frame *f, V a, V b, float wide, float least) {
  line(f, on_map(a), on_map(b), wide, f->ink[INK_TOWER][1], (Pen){.min = least, .fade = faded()});
}

static void deck(Frame *f) {
  block(f, v3(0, .8f, 0), 34, .8f, 25, CONCRETE);
  block(f, v3(0, 2, 0), 24, 3, 17, CONCRETE);
  for (int i = 0; i < 7; i++) // rooms in its side
    block(f, v3(-19.5f + 6.5f * i, 2.7f, -17), 2.3f, 1.3f, .15f, DARK);
  for (int s = -1; s <= 1; s += 2) {
    block(f, v3(24 * s, 2.2f, 0), .3f, 2.2f, 7, DARK); // where the trench for the flames ends
    for (int i = -1; i <= 1; i += 2)                   // what the rocket stands on
      block(f, v3(3.1f * s + 1.6f * i, 5.4f, 0), .4f, .6f, 1.8f, DARK);
  }
}

static void tower(Frame *f) {
  V at = v3(TOWER_SOUTH, 0, TOWER_EAST);
  const float top = TOWER_HIGH - 8, half = 3.6f, deep = 3.1f;
  for (int s = -1; s <= 1; s += 2)
    for (int i = -1; i <= 1; i += 2)
      block(f, add(at, v3(s * half, .5f * (top + 5), i * deep)), .42f, .5f * (top - 5), .42f,
            STEEL);
  block(f, add(at, v3(1.2f, .5f * (top + 4), .6f)), 1.5f, .5f * (top - 4), 1.1f, STEEL); // the lift
  enum { FLOORS = 9 };
  float step = (top - 5) / (FLOORS - 1);
  for (int i = 0; i < FLOORS; i++) {
    float y = 5 + i * step;
    block(f, add(at, v3(0, y, 0)), TOWER_HALF, .3f, deep + .6f, STEEL);
    for (int side = -1; i + 1 < FLOORS && side <= 1; side += 2) {
      float a = (i & 1 ? 1 : -1) * half;
      rod(f, add(at, v3(-a, y, side * deep)), add(at, v3(a, y + step, side * deep)), .5f, 1);
    }
  }
  // the crane on top and the mast that takes the lightning
  block(f, add(at, v3(0, top + 2.5f, 0)), .6f, 2.5f, .6f, STEEL);
  block(f, add(at, v3(-3.2f, TOWER_HIGH - 3, 0)), 9.5f, .45f, .5f, STEEL);
  block(f, add(at, v3(5, TOWER_HIGH - 3.8f, 0)), 1.3f, .9f, .8f, STEEL);
  V tip = add(at, v3(0, TOWER_HIGH, 0));
  rod(f, add(at, v3(0, top + 5, 0)), tip, .5f, 1);
  rod(f, tip, add(at, v3(-12, TOWER_HIGH - 2.6f, 0)), .25f, .8f);
  rod(f, tip, add(at, v3(6, TOWER_HIGH - 2.6f, 0)), .25f, .8f);
  rod(f, add(at, v3(2.2f, top, 1)), add(at, v3(2.2f, TOWER_HIGH + 10, 1)), .3f, 1);
}

static void arms(Frame *f) { // they swing away from the rocket as it goes
  static const float high[] = {17, 28, 38, 47};
  float open = smooth(T_LIFT - .2f, T_LIFT + .9f, fly.T);
  for (int i = 0; i < COUNT(high); i++) {
    float turn = open * (1.9f + .12f * i), length = i < 2 ? 3.6f : 3.2f;
    V way = v3(-cosf(turn), 0, sinf(turn)), side = v3(way.z, 0, -way.x);
    V from = v3(TOWER_SOUTH - 3.7f, high[i], TOWER_EAST - 2.6f), mid = mad(from, way, length);
    box(f, on_map(mid), mul(way, length), v3(0, .75f, 0), mul(side, .55f),
        (Part){LAUNCH_TOWER, 0, STEEL * 16, 0});
    if (open < .1f) // the hoses that they hold to it
      rod(f, mad(mad(from, way, 2 * length), v3(0, 1, 0), .6f),
          mad(mad(from, way, 2 * length + .8f), v3(0, 1, 0), -1.4f), .3f, .8f);
  }
}

static void egg(Frame *f, V o, V x, V y, V z, int around, Part p) {
  enum { MOST = 16, DOWN = 7 };
  const V l = {0, 0, 0};
  V at[2][MOST + 1], n[2][MOST + 1];
  for (int j = 0; j <= DOWN; j++) {
    int to = j & 1;
    float w = j * TURN / 2 / DOWN;
    for (int i = 0; i <= around; i++) {
      float q = i * TURN / around;
      V d = add(add(mul(x, sinf(w) * cosf(q)), mul(y, sinf(w) * sinf(q))), mul(z, cosf(w)));
      at[to][i] = add(o, d);
      n[to][i] = norm(d);
    }
    for (int i = 0; j && i < around; i++) {
      V *a = at[!to], *b = at[to], *na = n[!to], *nb = n[to];
      tri(f, a[i], a[i + 1], b[i + 1], na[i], na[i + 1], nb[i + 1], l, l, l, p);
      tri(f, a[i], b[i + 1], b[i], na[i], nb[i + 1], nb[i], l, l, l, p);
    }
  }
}

static void tank(Frame *f, V at, float r) { // a ball on legs
  egg(f, on_map(at), v3(r, 0, 0), v3(0, 0, r), v3(0, r, 0), 16,
      (Part){LAUNCH_TOWER, 0, WHITE * 16, 0});
}

static void round_the_pad(Frame *f) {
  static const struct { float x, y, z, a, b, c; int kind; } shed[] = { // middle, half sizes
      {62, 3, 34, 10, 3, 6, CONCRETE},  {-70, 2.2f, -44, 6, 2.2f, 4, CONCRETE},
      {150, 5, 96, 17, 5, 9, CONCRETE}, {-46, 1.8f, 52, 5, 1.8f, 4, STEEL}};
  for (int i = 0; i < COUNT(shed); i++)
    block(f, v3(shed[i].x, shed[i].y, shed[i].z), shed[i].a, shed[i].b, shed[i].c, shed[i].kind);
  // the tower with the water that is let into the flames, and a tank
  block(f, v3(88, 14, 26), 1, 14, 1, STEEL);
  tank(f, v3(88, 30, 26), 4.2f);
  tank(f, v3(118, 7, 60), 5.5f);
  static const float lamp[][2] = {{-41, -28}, {47, -30}, {-44, 34}, {52, 40}};
  for (int i = 0; i < COUNT(lamp); i++) {
    V foot = v3(lamp[i][0], 0, lamp[i][1]), top = add(foot, v3(0, 33, 0));
    rod(f, foot, top, .7f, 1);
    block(f, top, 1.9f, .5f, .4f, STEEL);
    for (int k = -1; k <= 1; k++)
      line(f, on_map(add(top, v3(1.1f * k - .3f, .2f, -.6f))),
           on_map(add(top, v3(1.1f * k + .3f, .2f, -.6f))), .7f, PAPER_WHITE,
           (Pen){.min = 1.6f, .fade = faded()});
  }
}

// ---- reeds near the camera -------------------------------------------------------
// Seconds since the sound: they are thrown over in three pictures, swing back and settle.
static float bow(float since, int seed) {
  float t = since - .035f * rnd(seed, 1, 870);
  if (t <= 0)
    return 0;
  float swing = cosf((4.1f + 1.1f * rnd(seed, 2, 870)) * fmaxf(0, t - .13f));
  swing *= swing < 0 ? .42f : 1; // softer on the way back
  return smooth(-.02f, .13f, t) * swing * expf(-.85f * t);
}

typedef struct {
  V root;                        // on the pad's map
  float high, wide, lean, droop; // lean: to the right
  int head;                      // carries a dark seed head
  int seed;
} Reed;

// Where the water shows a point that stands so high over it: on the way down to its mirror image.
static V in_water(V p, V us) {
  V q = mix(us, v3(p.x, -p.y, p.z), us.y / (us.y + p.y));
  q.y = .02f;
  return q;
}

// A blade in two halves: a warm edge towards the sun and a dark face. below: draw what the water
// shows of it instead.
static void blade(Frame *f, Reed r, V us, float since, int below) {
  enum { STEPS = 14 };
  float hit = bow(since, r.seed), before = 0;
  float wind =
      .045f * sinf(fly.T * 1.5f + r.root.x * .8f + r.seed) + .03f * sinf(fly.T * 2.7f + r.seed);
  V last[3] = {{0}}, centre = r.root;
  for (int i = 0; i <= STEPS; i++) {
    float k = (float)i / STEPS;
    // the bend grows upwards: an angle at each step, so the blade keeps its length
    float to_side = r.lean + (r.droop + wind - .95f * hit) * k * (.5f + k),
          to_us = .35f * hit * k * (.5f + k);
    V way = norm(v3(sinf(to_side), cosf(to_side) * cosf(to_us), -sinf(to_us)));
    if (i)
      centre = mad(centre, way, r.high / STEPS);
    V side = norm(cross(way, v3(0, 0, 1)));
    if (side.x < 0)
      side = mul(side, -1);
    float w = r.wide * .5f * (r.head ? 1 - .5f * k : (.62f + 1.1f * k) * powf(1 - k, .72f) + .01f);
    if (r.head && k > .69f && k < .95f)
      w = r.wide * 1.9f;
    V p[3] = {mad(centre, side, -w), mad(centre, side, -w * (r.head ? .35f : .30f)),
              mad(centre, side, w)};
    for (int j = 0; below && j < 3; j++) {
      p[j].x +=
          .05f * sinf(p[j].y * 9 - fly.T * 5) * smooth(0, .5f, p[j].y) * (1 + 4 * fabsf(hit));
      p[j] = in_water(p[j], us);
    }
    for (int j = 0; i && j < 2; j++) {
      V n = v3(0, 0, -1), a = v3(j * .4f, before * r.high, 0),
        b = v3(j * .4f + .3f, before * r.high, 0), c = v3(j * .4f + .3f, k * r.high, 0),
        d = v3(j * .4f, k * r.high, 0);
      int ink = below ? 1 : j ? (r.seed % 3 ? 1 : 2) : 0;
      Part q = {LAUNCH_REED, 0, ink * 16 + (r.seed & 15), 0};
      V m[4] = {on_map(last[j]), on_map(last[j + 1]), on_map(p[j + 1]), on_map(p[j])};
      tri(f, m[0], m[1], m[2], n, n, n, a, b, c, q);
      tri(f, m[0], m[2], m[3], n, n, n, a, c, d, q);
    }
    for (int j = 0; j < 3; j++)
      last[j] = p[j];
    before = k;
  }
}

// Clumps: middle, half width, height, width of a blade and how it leans, and how many.
static const struct { float x, z, wide, high, blade, lean; int count; } clump[] = {
    {-82.6f, -431.4f, 1.5f, 4.5f, .135f, .03f, 26}, {-84.2f, -427, 1.6f, 4.0f, .13f, .05f, 22},
    {-86.4f, -420, 1.9f, 3.7f, .13f, .05f, 20},     {-89.3f, -410, 2.4f, 3.4f, .13f, .04f, 18},
    {-72.6f, -431, 1.2f, 3.9f, .13f, -.04f, 18},    {-70.4f, -425, 1.5f, 3.5f, .13f, -.05f, 16},
    {-67.6f, -416, 1.9f, 3.2f, .13f, -.05f, 16}};

static void reeds(Frame *f) {
  V us = eye(f);
  for (int c = 0; c < COUNT(clump); c++)
    for (int i = 0; i < clump[c].count; i++) {
      int seed = c * 40 + i;
      float u = (i + .5f + .8f * (rnd(seed, 1, 871) - .5f)) / clump[c].count * 2 - 1;
      float inward = clump[c].x < -77 ? u : -u; // they step down towards the middle
      float high =
          clump[c].high * (1 - .30f * smooth(-1, 1, inward) - .22f * smooth(.2f, 1, inward));
      Reed r = {.root = v3(clump[c].x + u * clump[c].wide, -.1f,
                           clump[c].z + (rnd(seed, 2, 871) - .5f) * clump[c].wide * 1.6f),
                .high = high * (.60f + .42f * rnd(seed, 3, 871)),
                .wide = clump[c].blade * (.45f + .85f * rnd(seed, 4, 871)),
                .lean = clump[c].lean + .22f * u + .16f * (rnd(seed, 5, 871) - .5f),
                .droop = (rnd(seed, 6, 871) - .42f) * 1.1f,
                .head = i % 5 == 2,
                .seed = seed};
      if (r.head) {
        r.wide *= .34f;
        r.high = high * (.86f + .16f * rnd(seed, 7, 871));
        r.droop *= .25f;
      }
      if (r.root.z < us.z + .5f) // behind the camera
        continue;
      float since = fly.T - T_FIRE - hypotf(r.root.x, r.root.z) / 343;
      blade(f, r, us, since, 0);
      blade(f, r, us, since, 1);
    }
}

// ---- birds -----------------------------------------------------------------------
enum { LONE_BIRD = 60 };
static const V start = {-77.6f, 0, -447}; // where the camera hangs in the first picture

V bird_paint(const Frame *f, Spot *s) { // white from above, else violet from below
  s->glow = 1;
  int above = s->id & 1;
  if (s->id / 2 == LONE_BIRD) // dark before the sun
    return f->ink[INK_REED][above ? 1 : 2];
  if (s->id >= 34) // on the right, before the violet sky: light all over
    return f->ink[s->nl > (above ? -.25f : .02f) ? INK_BIRD : INK_PALE][0];
  int tone = above ? s->nl <= -.25f : s->nl > .02f ? 0 : s->nl > -.35f ? 1 : 2;
  return f->ink[INK_BIRD][tone];
}

// size: metres from its body to the tip of a wing. bank: leans to its left. flap: how far up its
// wings are, bent: how far up their outer half is.
static void bird(Frame *f, V p, V way, float bank, float size, float flap, float bent, int seed) {
  if (!seen(f, p, size))
    return;
  V d = norm(way), level = norm(cross(v3(0, 1, 0), d)), lift = cross(d, level);
  V side = add(mul(level, cosf(bank)), mul(lift, sinf(bank))), rise = cross(d, side);
  V to_us = sub(f->cam.o, p);
  Part part[2] = {{LAUNCH_BIRD, 0, seed * 2, 0}, {LAUNCH_BIRD, 0, seed * 2 + 1, 0}}; // below, above
  Part body = part[dot(rise, to_us) > 0];
  egg(f, p, mul(side, size * .11f), mul(rise, size * .10f), mul(d, size * .34f), 8, body);
  egg(f, mad(p, d, size * .36f), mul(side, size * .06f), mul(rise, size * .06f),
      mul(d, size * .14f), 8, body);
  V rump = mad(p, d, -size * .22f), end = mad(rump, d, -size * .32f), l = {0, 0, 0};
  tri(f, rump, mad(end, side, size * .13f), mad(end, side, -size * .13f), rise, rise, rise, l, l, l,
      body);
  // half a wing: out along it in two parts, and ahead
  static const float plan[5][3] = {
      {0, 0, .20f}, {0, 0, -.18f}, {.44f, 0, .27f}, {.44f, 0, -.12f}, {.44f, .62f, -.10f}};
  static const int panel[3][3] = {{0, 2, 3}, {0, 3, 1}, {2, 4, 3}};
  for (int s = -1; s <= 1; s += 2) {
    V in = add(mul(side, s * cosf(flap)), mul(rise, sinf(flap)));
    V out = add(mul(side, s * cosf(bent)), mul(rise, sinf(bent)));
    V q[5], on[5];
    for (int i = 0; i < 5; i++) {
      const float *w = plan[i];
      q[i] = add(p, mul(add(add(mul(in, w[0]), mul(out, w[1])), mul(d, w[2])), size));
      on[i] = v3(s * (w[0] + w[1]) * size, w[2] * size, 0);
    }
    for (int i = 0; i < 3; i++) {
      const int *k = panel[i];
      V n = norm(cross(sub(q[k[1]], q[k[0]]), sub(q[k[2]], q[k[0]])));
      if (dot(n, rise) < 0)
        n = mul(n, -1);
      tri(f, q[k[0]], q[k[1]], q[k[2]], n, n, n, on[k[0]], on[k[1]], on[k[2]],
          part[dot(n, to_us) > 0]);
    }
  }
}

// All of them leave the reeds with the sound, climb and come out over us. Those on the left keep
// to the left and those on the right to the right, so the launch between them stays free.
static void startled(Frame *f, float since) {
  static const struct { float x, z, spread; int count; } from[] = { // the first 17 on the left
      {-6.6f, 19, 1.6f, 6}, {-10.2f, 29, 3.2f, 7}, {-8.5f, 39, 5, 4}, {7.6f, 20, 1.2f, 4},
      {12.4f, 32, 2, 5}};
  int i = 0;
  for (int c = 0; c < COUNT(from); c++)
    for (int k = 0; k < from[c].count; k++, i++) {
      float t = since - .05f * rnd(i, 1, 880), side = from[c].x < 0 ? -1 : 1;
      if (t < 0)
        continue;
      V v = v3(side * (3.4f * rnd(i, 2, 880) - .8f), 0, -(1.2f + 4.2f * rnd(i, 3, 880)));
      V p = v3(from[c].x + from[c].spread * (2 * rnd(i, 5, 880) - 1), 1.0f + 1.7f * rnd(i, 6, 880),
               from[c].z + 2.5f * rnd(i, 7, 880));
      p = mad(add(start, p), v, t);
      float rise = 1.6f + 3.4f * rnd(i, 8, 880);
      p.y += rise * (1 - expf(-t / .45f)) + 1.6f * t + .10f * sinf(t * 5 + i);
      v.y = rise / .45f * expf(-t / .45f) * .6f + 1.6f;
      float beat = 6 * rnd(i, 9, 880) + 21 * t - 1.7f * t * t;
      bird(f, on_map(p), v, -.45f * side * smooth(.1f, .9f, t), .50f + .16f * rnd(i, 10, 880),
           .75f * sinf(beat), .75f * sinf(beat) + .65f * sinf(beat - 1.1f), i);
    }
}

// A heron crosses the sun about T .9. The sound turns it round before it comes to the rocket: it
// leaves over us on the left.
static void lone_bird(Frame *f) {
  static const V before = {5.8f, .36f, 2}, after = {-6.5f, 3.2f, -10.5f}; // metres a second
  const float turn = 1.4f;                                                // seconds
  float since = fmaxf(0, fly.T - T_SOUND), q = fminf(since / turn, 1);
  float turned = since < turn ? turn * q * q * q * (1 - .5f * q) : since - .5f * turn;
  V p = mad(add(start, v3(-20.6f, 5.2f, 55)), before, fly.T);
  p = mad(p, sub(after, before), turned);
  float beat = 7.2f * fly.T + 5 * turned, flap = .16f + .50f * sinf(beat);
  p.y += .12f * sinf(beat - 1.6f);
  bird(f, on_map(p), mix(before, after, smooth(0, 1, q)), .32f + .6f * sinf(TURN / 2 * q), 1.05f,
       flap, flap - .25f + .45f * sinf(beat - 1.0f), LONE_BIRD);
}

// ---- the whole -------------------------------------------------------------------
void marsh_scene(Frame *f) {
  if (fly.high > PAD_GONE)
    return;
  banks(f, bank_share(eye(f).y));
  palms(f);
  deck(f);
  tower(f);
  arms(f);
  round_the_pad(f);
  if (fly.T > 9) // all the rest lies behind the camera
    return;
  float heard = fly.T - T_SOUND;
  reeds(f);
  if (heard > 0)
    startled(f, heard);
  lone_bird(f);
}
