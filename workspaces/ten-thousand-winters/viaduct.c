// viaduct.c: forty-two arches in brick and pale stone, set from east to west, six on a beat
#include "steam.h"
#include "build.h"
#include "folk.h"

// arch k lies between x = 410 - 20 k and 20 m west of it; arch 20 has x = 0 in its middle
#define ARCHES 42
#define KING(k) ((k) % 6 == 5) // each sixth pier is a thick one, its edge runs up to the parapet
static const V ALONG = {.97014f, 0, .24254f}, NORTH = {-.24254f, 0, .97014f};

static float arch_born(int k) { return at(29, 1) + BEAT / 6 * k; }
static float arch_east(int k) { return .5f * SPAN + SPAN * (20 - k); }
static float arch_falls(int k) { return k == 17 ? at(45, 1) : k == 23 ? at(45, 3) : 1e9f; }

// a square shaft that grows thinner; Spot.local: x from the middle of the face, y above the water,
// z half the width of the face there
static void shaft(Frame *f, V o, float x0, float z0, float x1, float z1, float h, Part p) {
  V up = v3(0, h, 0);
  for (int e = -1; e <= 1; e += 2) {
    V a = mad(mad(o, ALONG, -x0), NORTH, e * z0), b = mad(a, ALONG, 2 * x0);
    V d = add(mad(mad(o, ALONG, -x1), NORTH, e * z1), up), c = mad(d, ALONG, 2 * x1),
      n = mul(NORTH, (float)e);
    float y0 = o.y, y1 = o.y + h;
    tri(f, a, b, c, n, n, n, v3(-x0, y0, x0), v3(x0, y0, x0), v3(x1, y1, x1), p);
    tri(f, a, c, d, n, n, n, v3(-x0, y0, x0), v3(x1, y1, x1), v3(-x1, y1, x1), p);
    a = mad(mad(o, ALONG, e * x0), NORTH, -z0), b = mad(a, NORTH, 2 * z0);
    d = add(mad(mad(o, ALONG, e * x1), NORTH, -z1), up), c = mad(d, NORTH, 2 * z1),
    n = mul(ALONG, (float)e);
    tri(f, a, b, c, n, n, n, v3(-z0, y0, z0), v3(z0, y0, z0), v3(z1, y1, z1), p);
    tri(f, a, c, d, n, n, n, v3(-z0, y0, z0), v3(z1, y1, z1), v3(-z1, y1, z1), p);
  }
}
// a band of pale stone round a pier
static void ledge(Frame *f, V o, float x, float z, float h, Part p) {
  box(f, add(o, v3(0, .5f * h, 0)), mul(ALONG, x), v3(0, .5f * h, 0), mul(NORTH, z), p);
}

static void pier(Frame *f, int k, float up) {
  if (up <= .01f)
    return;
  float x = arch_east(k), w = KING(k) ? 2.6f : .5f * SPAN - RIM;
  V o = steam_deck(x, 0, 0);
  o.y = ground_at(o.x, o.z) - 2;
  if (o.y > SPRING - 3)
    return;
  float h = (SPRING - o.y) * up, foot = fminf(6.2f, .3f * h);
  Part p = part(STEAM_ARCH, GRAIN_X, k), stone = part(STEAM_DECK, GRAIN_X, k);
  shaft(f, o, w + 1.0f, HALF_WIDE + 1.1f, w + .85f, HALF_WIDE + .95f, foot, p);
  ledge(f, add(o, v3(0, foot, 0)), w + 1.0f, HALF_WIDE + 1.1f, .45f, stone);
  shaft(f, add(o, v3(0, foot, 0)), w + .55f, HALF_WIDE + .65f, w, HALF_WIDE + (KING(k) ? .5f : 0),
      h - foot, p);
  ledge(f, add(o, v3(0, h - .55f, 0)), w + .32f, HALF_WIDE + (KING(k) ? .8f : .32f), .6f, stone);
}

static void arch(Frame *f, int k, float grown) { // from its eastern pier over to the western one
  float x0 = arch_east(k), mid = x0 - .5f * SPAN;
  int pieces = nearest(mid, 30, viaduct_z(mid)) < 70 ? 28 : 16;
  Part p = part(STEAM_ARCH, GRAIN_X, 100 + k), d = part(STEAM_DECK, GRAIN_X, k);
  const float top = DECK_Y - 1.2f;
  for (int i = 0; i < pieces && i < grown * pieces; i++) {
    // round the head, evenly
    float t0 = 3.14159265f * i / pieces, t1 = 3.14159265f * (i + 1) / pieces;
    float q0 = RIM * cosf(t0), q1 = RIM * cosf(t1), y0 = SPRING + RIM * sinf(t0),
          y1 = SPRING + RIM * sinf(t1);
    for (int e = -1; e <= 1; e += 2) {
      float s = HALF_WIDE * e;
      V n = mul(NORTH, (float)e), a = steam_deck(mid + q0, y0, s), b = steam_deck(mid + q1, y1, s),
        c = steam_deck(mid + q1, top, s), g = steam_deck(mid + q0, top, s);
      V la = v3(q0, y0 - SPRING, 2), lb = v3(q1, y1 - SPRING, 2), lc = v3(q1, top - SPRING, 2),
        lg = v3(q0, top - SPRING, 2);
      tri(f, a, b, c, n, n, n, la, lb, lc, p);
      tri(f, a, c, g, n, n, n, la, lc, lg, p);
    }
    V n0 = add(mul(ALONG, -cosf(t0)), v3(0, -sinf(t0), 0)),
      n1 = add(mul(ALONG, -cosf(t1)), v3(0, -sinf(t1), 0));
    V a = steam_deck(mid + q0, y0, -HALF_WIDE), b = steam_deck(mid + q1, y1, -HALF_WIDE),
      c = steam_deck(mid + q1, y1, HALF_WIDE), g = steam_deck(mid + q0, y0, HALF_WIDE);
    V la = v3(-HALF_WIDE, RIM * t0, 3), lb = v3(-HALF_WIDE, RIM * t1, 3),
      lc = v3(HALF_WIDE, RIM * t1, 3), lg = v3(HALF_WIDE, RIM * t0, 3);
    tri(f, a, b, c, n0, n1, n1, la, lb, lc, p);
    tri(f, a, c, g, n0, n1, n0, la, lc, lg, p);
  }
  float reach = SPAN * clamp(grown, 0, 1), a1 = x0 - reach;
  for (int e = 0; e < 2; e++) // the wall over the two halves of the piers
    if (reach > (e ? SPAN - .1f : 0)) // the first half carries the parapet from its first stone on
      for (int side = -1; side <= 1; side += 2) {
        float u0 = e ? mid - RIM : x0, u1 = e ? x0 - SPAN : mid + RIM, s = HALF_WIDE * side;
        V n = mul(NORTH, (float)side);
        face(f, steam_deck(u0, SPRING, s), steam_deck(u1, SPRING, s), steam_deck(u1, top, s),
            steam_deck(u0, top, s), n, u0 - mid, u1 - mid, 0, top - SPRING, 2, p);
      }
  if (grown > 0 && grown < 1) { // the raw end of the wall while it goes over
    // and its other end, till the arch before it is closed
    quad(f, steam_deck(x0, SPRING, -HALF_WIDE), steam_deck(x0, SPRING, HALF_WIDE),
        steam_deck(x0, top, HALF_WIDE), steam_deck(x0, top, -HALF_WIDE), ALONG,
        part(STEAM_ARCH, GRAIN_X, 91));
    int i = (int)ceilf(grown * pieces);
    float t = 3.14159265f * i / pieces, q = mid + RIM * cosf(t), y = SPRING + RIM * sinf(t);
    quad(f, steam_deck(q, y, -HALF_WIDE), steam_deck(q, y, HALF_WIDE),
        steam_deck(q, top, HALF_WIDE), steam_deck(q, top, -HALF_WIDE), mul(ALONG, -1),
        part(STEAM_ARCH, GRAIN_X, 91));
    a1 = q, reach = x0 - a1; // deck and parapet go as far as the wall stands
  }
  if (reach < .5f)
    return;
  V m = steam_deck(.5f * (x0 + a1), 0, 0),
    X = mul(sub(steam_deck(x0, 0, 0), steam_deck(a1, 0, 0)), .5f);
  for (int e = -1; e <= 1; e += 2) {
    V s = mad(m, NORTH, HALF_WIDE * e), out = mul(NORTH, (float)e);
    // cornice
    box(f, add(mad(s, out, .25f), v3(0, DECK_Y - 1.0f, 0)), X, v3(0, .3f, 0), mul(out, .45f), d);
    // parapet
    box(f, add(mad(s, out, .02f), v3(0, DECK_Y + .1f, 0)), X, v3(0, .8f, 0), mul(out, .28f),
        part(STEAM_ARCH, GRAIN_X, 90));
    // its coping
    box(f, add(mad(s, out, .02f), v3(0, DECK_Y + 1.0f, 0)), X, v3(0, .13f, 0), mul(out, .42f), d);
    if (nearest(mid, 30, viaduct_z(mid)) < 110)
      for (int i = 0; i < 12; i++) // the small stones that carry the cornice
        if (reach > (i + 1) * SPAN / 12)
          box(f,
              add(mad(steam_deck(x0 - (i + .5f) * SPAN / 12, 0, HALF_WIDE * e), out, .18f),
                  v3(0, DECK_Y - 1.6f, 0)),
              mul(ALONG, .28f), v3(0, .32f, 0), mul(out, .3f), d);
  }
  // bed
  box(f, add(m, v3(0, DECK_Y - .75f, 0)), X, v3(0, .35f, 0), mul(NORTH, HALF_WIDE - .3f),
      part(STEAM_ARCH, GRAIN_X, 91));
  if (KING(k)) { // the thick pier goes up through the wall and carries a small refuge
    V o = steam_deck(x0, SPRING, 0);
    shaft(f, o, 2.1f, HALF_WIDE + .55f, 2.0f, HALF_WIDE + .5f, DECK_Y + 1.1f - SPRING,
        part(STEAM_ARCH, GRAIN_X, k));
    ledge(f, add(o, v3(0, DECK_Y + 1.1f - SPRING, 0)), 2.35f, HALF_WIDE + .85f, .4f, d);
  }
}

static void falling(Frame *f, int k, float t) { // the pieces of an arch, t seconds after it broke
  for (int i = 0; i < 26; i++) {
    float x = arch_east(k) - 1 - 18 * rnd(k, i, 51), late = .25f * rnd(k, i, 52),
          g = fmaxf(0, t - late);
    V p = steam_deck(x, 34 + 8 * rnd(k, i, 53), 8 * (rnd(k, i, 54) - .5f));
    float floor = ground_at(p.x, p.z) + .8f, y = p.y - 4.9f * g * g;
    p.y = fmaxf(y, floor) - 3 * smooth(114, 116, now.T);
    float r = 1.2f + 1.7f * rnd(k, i, 55),
          turn = y > floor ? g * 2.2f : sqrtf((p.y - floor + 36) / 4.9f) * 2.2f;
    lump(f, p, r, .8f, .35f, k * 40 + i, turn,
        norm(v3(rnd(k, i, 56) - .5f, .3f, rnd(k, i, 57) - .5f)), 6, 4,
        part(STEAM_RUBBLE, GRAIN_X, i));
  }
  for (int i = 0; i < 14 && t > 1.6f && t < 6; i++) { // dust where they land
    float x = arch_east(k) - SPAN * rnd(k, i, 58), age = t - 1.6f - .4f * rnd(k, i, 59);
    if (age > 0)
      powder(f,
          add(steam_deck(x, 0, 14 * (rnd(k, i, 60) - .5f)),
              v3(0, ground_at(x, viaduct_z(x)) + 1 + 2 * age, 0)),
          3 + 3 * sqrtf(age), .35f * (1 - smooth(1.5f, 4, age)), k * 20 + i, 0);
  }
}

// Before the arches come: along their line the ground is opened. Scaffolds of poles, blocks of
// stone, huts, navvies, a little railway. All of it goes under as the pier there shoots up
static V plot(int k, float along, float north) {
  V p = mad(mad(steam_deck(arch_east(k), 0, 0), ALONG, along), NORTH, north);
  p.y = ground_at(p.x, p.z);
  return p;
}
static void scaffold(Frame *f, int k, float up) {
  Part pole = part(STEAM_IRON, GRAIN_Y, 17), plank = part(STEAM_IRON, GRAIN_X, 19);
  float h = (13 + 9 * rnd(k, 1, 90)) * up;
  const int floors = 4;
  V c[4], Y = v3(0, 1, 0);
  for (int i = 0; i < 4; i++) {
    c[i] = plot(k, i == 1 || i == 2 ? 4.6f : -4.6f, i > 1 ? 6.2f : -6.2f);
    beam(f, c[i], mad(c[i], Y, h + 1.5f * rnd(k, 2 + i, 90)), .42f, pole);
  }
  for (int n = 1; n <= floors; n++)
    for (int i = 0; i < 4; i++) {
      V a = mad(c[i], Y, h * n / floors), b = mad(c[(i + 1) % 4], Y, h * n / floors);
      beam(f, a, b, .34f, pole);
      beam(f, mad(c[i], Y, h * (n - 1) / floors), b, .2f, pole);
    }
  for (int n = 2; n <= floors; n++) { // floors of planks, men on the top one
    V m = mix(c[0], c[2], .5f);
    box(f, v3(m.x, c[0].y + h * n / floors + .2f, m.z), mul(ALONG, 4.6f), v3(0, .1f, 0),
        mul(NORTH, n == floors ? 6 : 2.2f), plank);
  }
  // a boom with a block of stone on its rope
  V top = mad(mix(c[0], c[1], .5f), Y, h), tip = add(mad(top, NORTH, -5), v3(0, 5 * up, 0));
  beam(f, top, tip, .4f, pole);
  V load = add(tip, v3(0, -(4 + 5 * (.5f + .5f * sinf(1.3f * now.T + k))) * up, 0));
  beam(f, tip, load, .12f, part(STEAM_IRON, GRAIN_Y, 10));
  box(f, load, mul(ALONG, 1), v3(0, .6f, 0), mul(NORTH, .7f), part(STEAM_DECK, GRAIN_X, 3));
  if (up > .95f)
    for (int i = 0; i < 2; i++) {
      V m = mix(c[0], c[2], .3f + .4f * i);
      folk_person(f, v3(m.x, c[0].y + h + .3f, m.z), mul(NORTH, -1),
          (Pose){.size = 1.25f,
              .left = .2f, .right = .5f * sinf(3 * now.T + i + k), .ahead = .6f, .bow = .2f,
              .clothes = (k + i) % 6});
    }
}
static void building_site(Frame *f) {
  float T = now.T;
  if (T < at(28, 3) || T > at(31, 1))
    return;
  V Y = v3(0, 1, 0);
  for (int k = 17; k <= 33; k++) { // on the west bank
    V o = plot(k, 0, 0);
    float up = life(at(28, 3) + .0625f * (k - 17), .4f, arch_born(k) + .02f, .22f);
    if (up <= 0 || river_at(o.x, o.z) < 33 || !seen(f, mad(o, Y, 9), 34))
      continue;
    scaffold(f, k, up);
    Part stone = part(STEAM_DECK, GRAIN_X, 3), earth = part(STEAM_RUBBLE, GRAIN_X, 40 + k);
    for (int i = 0; i < 9; i++) { // blocks, set down in rows for the masons
      V b = plot(k, -7.5f + 2.9f * (i % 5) + .5f * rnd(k, 10 + i, 90), 11 + 2.2f * (i / 5));
      box(f, mad(b, Y, .75f * up), mul(ALONG, 1.15f), v3(0, .75f * up, 0), mul(NORTH, .85f), stone);
    }
    V m = plot(k, 5, -13); // what was dug out
    barrel(f, mad(m, Y, -.5f), mad(m, Y, 3.4f * up), 5.2f, .7f, 9, 1, 0, earth);
    if (k % 3 == 0) // huts
      for (int i = 0; i < 2; i++)
        house(f, plot(k, -4 + 13.f * i, 25), mul(ALONG, 4.4f), mul(NORTH, 2.8f), 3.2f * up, 2 * up,
            904, part(STEAM_IRON, GRAIN_Y, 17), part(STEAM_SLATE, GRAIN_Y, 990));
    for (int i = 0; i < 5; i++) { // navvies: some dig, some push barrows from pit to heap
      float go = (T * (1.5f + .5f * rnd(k, 30 + i, 90)) + 9 * rnd(k, 40 + i, 90)) / 18,
            in = go - floorf(go);
      int digs = i < 2, back = in > .5f;
      V p = digs ? plot(k, -3 + 5.f * i, -9)
                 : plot(k, -9 + 36 * (back ? 1 - in : in), i == 4 ? 8.6f : -17.5f),
        d = digs ? NORTH : mul(ALONG, back ? -1.f : 1.f);
      folk_person(f, p, d,
          (Pose){.size = 1.25f * up,
              .left = -.4f, .right = -.4f, .ahead = .8f, .step = digs ? 0 : T * 6 + i,
              .bow = digs ? .5f + .35f * sinf(4.5f * T + 2 * i + k) : .2f,
              .clothes = (k * 3 + i) % 6});
      if (!digs) {
        V b = mad(p, d, 1.5f);
        box(f, mad(b, Y, .75f), mul(d, .7f), v3(0, .3f, 0), mul(beside(d), .42f),
            part(STEAM_IRON, GRAIN_X, 17));
        beam(f, mad(b, Y, .25f), mad(mad(b, Y, .25f), d, .6f), .4f, part(STEAM_IRON, GRAIN_X, 9));
      }
    }
  }
}

// ---- the last hay harvest -----------------------------------------------------------------------
// Before the brick rows are built over them, the fields between works and viaduct are mown in lanes
// that run towards the sun
static const V LANE = {-.900f, 0, .436f}, ACROSS = {.436f, 0, .900f};
#define LANE_WIDE 11.f
static float hay_comes(float u, float w) {
  return at(28, 1) + .0045f * (u + 130) + .04f * rnd(floori(w / LANE_WIDE), 1, 97);
}
// when the row of houses comes here (steam.c)
static float hay_goes(float x, float z) {
  return at(28, 1) +
         BEAT * floorf(clamp((-440 - z) / 400, 0, 1) * 6.4f +
                       .6f * clamp((97 - fabsf(x)) / 21, 1.5f, 3) + .8f) -
         .1f;
}
static float hay_field(float x, float z) { // above 0: metres inside its border
  float in = fminf(fminf(x + 95, 122 - x), fminf(z + 852, -650 - z));
  in = fminf(in, fminf(river_at(x, z) - 38, z - viaduct_z(x) - 32));
  return in - 14 * noise(x / 17, z / 17, 96);
}
int steam_hay_lies(float x, float z) {
  return now.T > at(28, 1) && now.T < hay_goes(x, z) + .3f && hay_field(x, z) > 0 &&
         !steam_yard(x, z);
}
V steam_hay_floor(float x, float z, V c) {
  float T = now.T;
  if (!steam_hay_lies(x, z))
    return c;
  float u = (x - 60) * LANE.x + (z + 770) * LANE.z, w = (x - 60) * ACROSS.x + (z + 770) * ACROSS.z;
  if (T < hay_comes(u, w))
    return c;
  int lane = floori(w / LANE_WIDE);
  float a = w - LANE_WIDE * lane, wave = .8f * (noise(u / 9, lane, 95) - .5f);
  if (fabsf(a - .5f * LANE_WIDE + wave) < 1.1f) // the row of raked hay
    return mul(v3(.98f, .80f, .42f), .92f + .16f * rnd(floori(u / 2.5f), lane, 94));
  if (a < .5f)
    return v3(.40f, .42f, .22f);
  return mix(lane & 1 ? v3(.74f, .68f, .34f) : v3(.58f, .60f, .30f), v3(.86f, .66f, .36f),
      .5f * rnd(floori(u / 14), floori(w / 2.7f), 93));
}
static V hay_place(float u, float w) {
  V p = add(v3(60, 0, -770), add(mul(LANE, u), mul(ACROSS, w)));
  p.y = ground_at(p.x, p.z);
  return p;
}
void steam_hay(Frame *f) {
  float T = now.T;
  if (T < at(28, 1) || T > at(31, 1))
    return;
  const V Y = v3(0, 1, 0);
  // height, radius of a haycock
  static const float bell[5][2] = {
      {0, 2.3f}, {1.1f, 2.5f}, {2.4f, 1.8f}, {3.3f, .8f}, {3.7f, .05f}};
  for (int lane = -9; lane <= 13; lane++) {
    for (int i = -10; i <= 14 && lane & 1; i++) { // in each second lane
      int id = lane * 40 + i + 2000;
      float u = 13 * (i + .25f * (lane & 3)) + 3 * (rnd(id, 1, 92) - .5f),
            w = LANE_WIDE * (lane + .5f) + rnd(id, 2, 92) - .5f;
      V o = hay_place(u, w);
      float up = life(hay_comes(u, w) + .25f, .35f, hay_goes(o.x, o.z), .25f),
            size = (.8f + .35f * rnd(id, 3, 92)) * up;
      if (up <= 0 || rnd(id, 4, 92) < .2f || hay_field(o.x, o.z) < 4 || steam_yard(o.x, o.z) ||
          !seen(f, o, 5))
        continue;
      for (int k = 0; k < 4; k++)
        barrel(f, mad(o, Y, bell[k][0] * size), mad(o, Y, bell[k + 1][0] * size), bell[k][1] * size,
            bell[k + 1][1] * size, 9, 0, 0, part(STEAM_RUBBLE, GRAIN_Y, 211));
      if (rnd(id, 5, 92) < .3f && up > .9f) { // somebody rakes or pitches beside it
        float s = sinf(3.2f * T + id);
        V p = mad(mad(o, LANE, 3.6f), ACROSS, 1.2f);
        folk_person(f, p, mul(LANE, -1),
            (Pose){.size = 1.25f,
                .left = -.3f + .4f * s, .right = -.1f + .4f * s, .ahead = .8f,
                .bow = .25f + .2f * s, .clothes = id % 6});
        V hand = add(mad(p, LANE, -.8f), v3(0, 1.5f + .4f * s, 0));
        beam(f, hand, add(mad(p, LANE, -2.4f), v3(0, .4f + .9f * fmaxf(s, 0), 0)), .09f,
            part(STEAM_IRON, GRAIN_X, 17));
      }
    }
    if (lane % 4 == 0) { // a wagon goes up the lane and is loaded
      float u = -70 + 2.2f * (T - 68) + 9 * (lane & 7), w = LANE_WIDE * (lane + 1);
      V o = hay_place(u, w), ox = mad(o, LANE, 5.2f);
      float up = life(at(28, 1) + .1f, .3f, hay_goes(o.x, o.z), .25f);
      if (up <= 0 || hay_field(o.x, o.z) < 6 || steam_yard(o.x, o.z))
        continue;
      folk_cart(f, o, atan2f(LANE.x, LANE.z), 1.25f * up, 1);
      ox.y = ground_at(ox.x, ox.z);
      folk_beast(f, ox, LANE, 2.6f, up, 1, 4 * T);
      folk_person(f, mad(mad(ox, ACROSS, 1.8f), LANE, .6f), LANE,
          (Pose){
              .size = 1.25f * up, .left = -.6f, .right = .2f, .step = 5 * T, .clothes = lane & 3});
    }
  }
}

void steam_viaduct(Frame *f) {
  building_site(f);
  if (now.T < at(29, 1) || now.T > 117.4f)
    return;
  for (int k = 0; k < ARCHES; k++) {
    float b = arch_born(k), x = arch_east(k), dt = now.T - arch_falls(k);
    if (now.T < b || !seen(f, steam_deck(x - 10, 22, 0), 30))
      continue;
    float left = 1 - smooth(114 + 1.6f * rnd(k, 1, 61), 116.4f, now.T); // under the snow at last
    if (left <= 0)
      continue;
    pier(f, k, rise(b, .24f) * left);
    if (k == ARCHES - 1)
      pier(f, k + 1, rise(b + .1f, .24f) * left);
    if (dt >= 0)
      falling(f, k, dt);
    else if (left == 1)
      arch(f, k, clamp((now.T - b - .12f) / .26f, 0, 1));
  }
}

// id: 0 to 45 a pier, 90 the parapet, 91 the bed, 100 and up the wall over an arch (local.z 2) and
// the inside of its head (3)
V steam_paint_arch(const Frame *f, Spot *s) {
  const V pale = v3(.88f, .74f, .62f);
  float x = s->local.x, y = s->local.y;
  if (s->mat == STEAM_DECK)
    return coat(f, s, mul(pale, .9f + .14f * rnd(floori(s->p.x / 1.8f), 5, 64)));
  // hay: the low sun behind it comes through along the rim
  if (s->mat == STEAM_RUBBLE && s->id == 211) {
    float rim = 1 - fabsf(dot(s->n, norm(sub(f->cam.o, s->p)))) + .12f * s->jn;
    if (rim > .52f && dot(f->sun, f->cam.F) > 0) {
      s->glow = 1;
      return rim > .74f ? v3(1, .78f, .40f) : v3(.93f, .52f, .30f);
    }
    return coat(f, s, v3(1, .72f, .30f));
  }
  if (s->mat == STEAM_RUBBLE && s->id == 210)
    return coat(f, s, steam_works_floor(s, v3(.36f, .29f, .36f)));
  if (s->mat == STEAM_RUBBLE)
    return coat(f, s, s->id >= 200 ? v3(.34f, .28f, .36f) : v3(.68f, .46f, .40f));
  if (s->id >= 90 && s->id < 92)
    return coat(f, s, s->id == 91 ? v3(.42f, .36f, .38f) : v3(.66f, .40f, .34f));
  int near = s->dist < 60;
  float course = near ? .62f : 1.9f, brick = near ? 1.5f : 4.6f;
  int stone = 0;
  float a = x, b = y;
  if (s->id >= 100 && s->local.z < 2.5f) { // wedge stones round the head
    float r = sqrtf(x * x + y * y);
    if (y > 0 && r < RIM + 1.15f) {
      stone = 1;
      b = r * .3f, a = atan2f(y, x) * RIM;
      if (fabsf(x) < .62f)
        return coat(f, s, v3(.96f, .84f, .70f)); // the keystone
    }
  } else if (s->id >= 100) // inside of the head: courses run through
    a = x, b = y;
  else { // piers: long and short stones up the edges
    int j = floori(y / 1.15f);
    float edge = s->local.z - fabsf(x);
    stone = edge < (j & 1 ? .95f : .55f);
    if (stone)
      b = j * course + .1f, a = x > 0 ? 40 : -40;
  }
  int j = floori(b / course), i = floori(a / brick + .5f * (j & 1));
  float q = rnd(i, j, 64 + s->id * 7);
  V c = stone ? mul(pale, .88f + .16f * q) : mix(v3(.74f, .42f, .33f), v3(.56f, .30f, .30f), q);
  if (!stone && near && q > .93f)
    c = v3(.42f, .26f, .34f); // burnt bricks
  float damp = noise(x / 1.3f + s->id * 9, y / 9, 65); // soot and water have run down
  if (damp > .66f)
    c = mul(c, .78f);
  if (s->id < 90 && y < 3.5f + 5 * noise(x / 2 + s->id * 5, 1, 66)) // moss from the ground up
    c = mix(c, v3(.36f, .42f, .26f), .5f);
  return coat(f, s, c);
}
