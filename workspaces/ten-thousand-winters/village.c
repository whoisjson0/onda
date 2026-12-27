// village.c: the straw roofs in the river's bend, the church, gardens and fences; sheep, ox teams,
// sheaves, boats.
#include "folk.h"
#include "castle.h"
#include "fluid.h"
#include <stdio.h>
#include <stdlib.h>
#include "fields.h"
#include "land.h"
#include "mason.h"

static const Part timber = {FOLK_WOOD, GRAIN_Y, 0, 0}, fresh = {FOLK_WOOD, GRAIN_Y, 1, 0},
                  planks = {FOLK_WOOD, GRAIN_X, 3, 0}, shingle = {FOLK_WOOD, GRAIN_Y, 6, 0},
                  dark = {FOLK_DARK, 0, 0, 0};

// ---- where the houses stand: on both banks along the river, and round the green -----------------
enum { HOMES = 36, BY_RIVER = 25 };
// x, z, turn, half width, half length, the beat; first those by the river, left and right, as the
// lens comes by
static const float HOME[HOMES][6] = {
    {-129, -142, -0.43f, 3.7f, 6.4f, 43.125f},
    {-192, -168, -0.43f, 3.7f, 6.4f, 43.125f},
    {-105, -134, 0.87f, 3.7f, 6.4f, 42.9688f},
    {-140, -123, -0.51f, 3.7f, 6.4f, 43.4375f},
    {-13, -244, -1.38f, 3.6f, 6.0f, 37.5f},
    {-30, -305, -1.38f, 3.7f, 6.0f, 38.12f},
    {-34, -236, -1.11f, 3.4f, 6.4f, 38.75f},
    {-67, -296, -1.31f, 4.0f, 7.1f, 39.38f},
    {-95, -276, -0.90f, 3.9f, 6.2f, 40},
    {-123, -261, -1.01f, 3.8f, 6.2f, 40.62f},
    {-93, -195, -0.75f, 3.5f, 6.0f, 41.25f},
    {-141, -236, -0.65f, 3.6f, 7.3f, 41.56f},
    {-102, -178, -0.74f, 4.0f, 7.1f, 41.88f},
    {-161, -215, -0.64f, 4.0f, 6.1f, 42.19f},
    {-120, -160, -0.49f, 3.6f, 6.8f, 42.5f},
    {-178, -189, -0.63f, 3.9f, 7.2f, 42.81f},
    {-23, -217, 0.02f, 4.0f, 5.9f, 38.44f},
    {-60, -324, 0.29f, 3.8f, 6.9f, 39.06f},
    {-38, -216, 0.68f, 3.8f, 6.1f, 39.69f},
    {-101, -304, 0.28f, 3.7f, 5.9f, 40.31f},
    {-70, -182, 0.64f, 4.1f, 7.2f, 40.94f},
    {-133, -287, 0.59f, 3.8f, 6.3f, 40.94f},
    {-168, -246, 0.85f, 4.0f, 6.7f, 41.56f},
    {-189, -223, 0.76f, 4.0f, 7.2f, 42.19f},
    {-79, -166, -0.55f, 3.8f, 6.5f, 41.88f},
    {33, -134, 1.95f, 3.8f, 6.5f, 36.25f},
    {-13, -163, 0.10f, 3.5f, 6.3f, 36.56f},
    {52, -164, -0.15f, 4.0f, 5.9f, 36.88f},
    {13, -191, 1.45f, 3.4f, 6.8f, 37.19f},
    {3, -134, 1.30f, 3.6f, 6.7f, 37.5f},
    {42, -192, 1.05f, 3.7f, 6.3f, 37.81f},
    {78, -172, 0.30f, 4.1f, 6.1f, 38.12f},
    {60, -138, 1.20f, 3.7f, 6.1f, 38.44f},
    {-39, -148, 1.75f, 3.8f, 6.2f, 38.75f},
    {72, -200, 1.35f, 3.6f, 7.0f, 39.06f},
    {22, -226, 0.10f, 3.6f, 6.7f, 39.38f}};
static float home_born(int i) { return HOME[i][5]; }
static float home_goes(int i) { return village_goes(HOME[i][0], HOME[i][1]); }
#define CHURCH_X -198.f
#define CHURCH_Z -148.f
#define GARDEN 4.6f // half its width; it lies beside the house, a fence round it

// A hipped roof of straw, steeper towards the ridge. It is built before our eyes: rafters rise from
// the wall (0..1), the thatch climbs them row by row (0..1), the ridge is bound last (0..1)
static void straw_hat(Frame *f, V foot, float hx, float hz, float h, float turn, int id, int fine,
    float rafters, float thatch, float ridge) {
  enum { ROWS = 7, PAIRS = 7 };
  V x = aside(turn), z = ahead(turn);
  const Part p = {FOLK_STRAW, GRAIN_Y, id, 0};
  V low[4], mid[4], in = add(foot, v3(0, .4f * h, 0));
  for (int i = 0; i < 4; i++) {
    float sx = i == 1 || i == 2 ? 1 : -1, sz = i > 1 ? 1 : -1;
    low[i] = mad(mad(foot, x, sx * hx * 1.42f), z, sz * hz * 1.16f);
    mid[i] = add(mad(mad(foot, x, sx * hx * .82f), z, sz * hz * .86f), v3(0, h * .40f, 0));
  }
  float sag = .25f * rnd(id, 1, 970);
  V r0 = add(mad(foot, z, -hz * .60f), v3(0, h, 0)),
    r1 = add(mad(foot, z, hz * .60f), v3(0, h - sag, 0));
  if (thatch < 1)
    for (int i = 0; i < PAIRS; i++)
      for (int e = 0; e < 2; e++) {
        float t = (float)i / (PAIRS - 1);
        const V in_ = v3(0, -.22f, 0);
        V a = add(e ? mix(low[1], low[2], t) : mix(low[0], low[3], t), in_),
          b = add(e ? mix(mid[1], mid[2], t) : mix(mid[0], mid[3], t), in_),
          c = add(mix(r0, r1, t), in_);
        // it is laid on the wall and grows from there, down to the eaves and up
        V wall = mix(a, b, .70f);
        float grown = clamp(rafters * 2, 0, 1);
        spar(f, mix(wall, a, grown), mix(wall, b, grown), .11f, fresh);
        if (rafters > .5f)
          spar(f, b, mix(b, c, rafters * 2 - 1), .10f, fresh);
      }
  if (thatch <= 0)
    return;
  float rows = thatch * ROWS, done = floorf(rows),
        up = thatch < 1 ? (done + smooth(0, .8f, rows - done)) / ROWS : 1,
        lower = clamp(up / .45f, 0, 1), upper = clamp((up - .45f) / .55f, 0, 1);
  for (int i = 0; i < 4; i++) {
    int k = (i + 1) & 3;
    face4(f, low[i], low[k], mix(low[k], mid[k], lower), mix(low[i], mid[i], lower), in, p);
    if (fine) { // the cut edge of the thatch, a forearm thick
      float thick = -.38f * clamp(up * ROWS, 0, 1);
      V a = add(mix(low[i], foot, .06f), v3(0, thick, 0)),
        b = add(mix(low[k], foot, .06f), v3(0, thick, 0));
      face4(f, low[i], low[k], b, a, in, (Part){FOLK_STRAW, GRAIN_X, id + 40, 0});
    }
  }
  if (upper <= 0)
    return;
  if (upper < 1) {
    for (int i = 0; i < 4; i++) {
      int k = (i + 1) & 3;
      face4(f, mid[i], mid[k], mix(mid[k], k == 0 || k == 1 ? r0 : r1, upper),
          mix(mid[i], i < 2 ? r0 : r1, upper), in, p);
    }
    return;
  }
  face3(f, mid[0], mid[1], r0, in, p);
  face3(f, mid[2], mid[3], r1, in, p);
  face4(f, mid[1], mid[2], r1, r0, in, p);
  face4(f, mid[3], mid[0], r0, r1, in, p);
  if (ridge <= 0)
    return;
  // the ridge is bound with darker straw
  spar(f, mad(r0, z, -.3f), mix(mad(r0, z, -.3f), mad(r1, z, .3f), ridge), .30f,
      (Part){FOLK_STRAW, GRAIN_X, id + 40, 0});
  if (!fine)
    return;
  for (int i = 0; i < 6; i++) { // rods crossed over the ridge
    V m = mix(r0, r1, (i + .5f) / 6);
    float k = clamp(ridge * 6 - i, 0, 1);
    for (int s = -1; s <= 1 && k > 0; s += 2) {
      V a = add(mad(m, x, -.95f * s), v3(0, -.95f, 0)), b = add(mad(m, x, .5f * s), v3(0, .75f, 0));
      spar(f, a, k < 1 ? mix(a, b, k) : b, .075f, timber);
    }
  }
  for (int e = 0; e < 2; e++) { // the hole for the smoke under each end of the ridge
    V m = add(e ? r1 : r0, v3(0, -.75f, 0));
    m = mad(m, z, e ? .42f : -.42f);
    V a = add(mad(m, x, .5f * ridge), v3(0, -.55f * ridge, 0)),
      b = add(mad(m, x, -.5f * ridge), v3(0, -.55f * ridge, 0)), out = mul(z, e ? .32f : -.32f);
    face3(f, add(a, out), add(b, out), add(m, v3(0, .35f * ridge, 0)), in, dark);
  }
}

static void fence(Frame *f, V a, V b, float k, int fine) {
  V d = sub(b, a);
  int n = (int)(len(d) / (fine ? 1.5f : 2.6f)) + 1;
  for (int i = 0; i <= n; i++) {
    V p = mad(a, d, (float)i / n);
    spar(f, p, add(p, v3(0, (1.1f + .2f * rnd(i, n, 980)) * k, 0)), .08f, timber);
  }
  spar(f, add(a, v3(0, .95f * k, 0)), add(b, v3(0, .95f * k, 0)), .06f, fresh);
  if (fine)
    spar(f, add(a, v3(0, .50f * k, 0)), add(b, v3(0, .55f * k, 0)), .06f, fresh);
}

// posts, walls, rafters, thatch: .9 s from the first post to the ridge
static void home(Frame *f, int i) {
  const float *H = HOME[i];
  float born = home_born(i), gone = home_goes(i);
  float posts = life(born, .18f, gone, .4f), walls = life(born + .08f, .2f, gone, .4f),
        rafters = smooth(born + .18f, born + .40f, now.T),
        thatch = clamp((now.T - born - .34f) / .45f, 0, 1),
        ridge = clamp((now.T - born - .78f) / .16f, 0, 1);
  V o = on_ground(H[0], H[1], -.3f), x = aside(H[2]), z = ahead(H[2]);
  if (posts <= 0 || !seen(f, o, 18))
    return;
  int fine = i < BY_RIVER; // those by the river
  float hx = H[3] * 1.12f, hz = H[4] * 1.12f, wall = 2.9f, left = 1 - ease(gone, gone + .4f);
  for (int k = 0; k < 10; k++) {
    V p = mad(mad(o, x, (k & 1 ? 1.03f : -1.03f) * hx), z, (k / 2 - 2) * hz * .49f);
    spar(f, p, add(p, v3(0, (wall + .1f) * posts, 0)), .17f, timber);
    if (fine && walls > 0 && (k < 2 || k > 7)) // braces at the corners
      spar(f, add(p, v3(0, .3f, 0)),
          add(mad(p, z, (k < 2 ? .49f : -.49f) * hz), v3(0, 2.6f * walls, 0)), .11f, timber);
  }
  if (walls > 0) {
    block(f, o, hx, wall * walls, hz, H[2], (Part){FOLK_CLAY, GRAIN_X, i, 0});
    for (int s = -1; s <= 1; s += 2) {
      block(f, mad(mad(o, x, hx * s), z, .24f * hz), .16f, 2.3f * walls, .72f, H[2], dark);
      block(f, mad(o, z, hz * s), .8f, 2.2f * walls, .14f, H[2], dark);
      if (fine) {
        // its leaf stands open
        block(f, mad(mad(o, x, (hx + .22f) * s), z, .24f * hz + 1.2f), .06f, 2.3f * walls, .5f,
            H[2], (Part){FOLK_WOOD, GRAIN_Y, BOARDS + 1, 0});
        block(f, add(mad(mad(o, x, hx * s), z, -.25f * hz), v3(0, 1.4f, 0)), .16f, .7f * walls, .5f,
            H[2], dark);
      }
    }
  }
  if (rafters > 0) {
    V r = add(o, v3(0, (wall - .95f) * left, 0));
    straw_hat(
        f, r, hx, hz, (6.6f + 1.4f * rnd(i, 2, 970)) * left, H[2], i, fine, rafters, thatch, ridge);
  }
  float k = life(born + .5f, .3f, gone, .4f);
  if (fine && k > 0) { // wood stacked under the eaves on the garden's other side, a barrel
    for (int q = 0; q < 12; q++) {
      V p = add(mad(mad(o, x, -hx - .5f), z, -.75f * hz + .34f * (q % 5) + .17f * (q / 5)),
          v3(0, .5f + .30f * (q / 5), 0));
      spar(f, mad(p, x, -.45f), mad(p, x, .45f), .14f, q & 1 ? timber : fresh);
    }
    static const V cask[5] = {{0, 0, 0}, {.38f, 0, 0}, {.47f, .5f, 0}, {.38f, 1, 0}, {0, 1, 0}};
    lathe(f, add(mad(mad(o, x, hx + .7f), z, -.6f * hz), v3(0, .25f, 0)), v3(1, 0, 0), v3(0, k, 0),
        v3(0, 0, 1), cask, 5, 9, planks);
  }
  if (i % 3 != 2 && k > 0) { // the garden: a fence, and rows of green heads in it
    V a = mad(o, x, hx + .8f), g = mul(x, 2 * GARDEN), n = mul(z, -hz), m = mul(z, hz);
    fence(f, add(a, n), add(add(a, n), g), k, fine);
    fence(f, add(add(a, n), g), add(add(a, m), g), k, fine);
    fence(f, add(add(a, m), g), add(a, m), k, fine);
    if (fine)
      for (int b = 0; b * 1.7f < 2 * hz - 1; b++)
        for (int q = 0; q < 6; q++) {
          V p = add(mad(mad(a, z, -hz + 1.0f + 1.7f * b), x, 1.1f + 1.4f * q), v3(0, .5f, 0));
          lump(f, p, (.42f + .2f * rnd(b, q, 981)) * k, .8f, .3f, b * 8 + q, q, v3(0, 1, 0), 6, 4,
              (Part){FOLK_CORN, 0, 1000 + (int)(5 * rnd(i, b, 979)), 0});
        }
  }
  if (i % 2 == 0)
    fluid_thread(f, add(o, v3(0, 8.6f, 0)), 1.1f, born + 1, gone - .8f, 210 + i);
}

static void church(Frame *f) { // of wood: nave, choir, a tower with a pointed hat of shingles
  float born = at(17, 2), gone = 46.4f, k = life(born, .35f, gone, .45f),
        hat = life(born + .3f, .35f, gone, .4f), tip = life(born + .625f, .4f, gone, .35f);
  V o = on_ground(CHURCH_X, CHURCH_Z, -.3f);
  if (k <= 0 || !seen(f, add(o, v3(0, 10, 0)), 24))
    return;
  const Part boards = {FOLK_WOOD, GRAIN_Y, BOARDS + 31, 0};
  block(f, o, 8.5f, 5.4f * k, 4.0f, 0, boards);
  block(f, add(o, v3(10.4f, 0, 0)), 2.6f, 4.2f * k, 2.8f, 0, boards);
  V t = add(o, v3(-10.6f, 0, 0));
  block(f, t, 2.9f, 13.5f * k, 2.9f, 0, boards);
  for (int i = -1; i <= 1; i++)
    block(f, add(o, v3(4.6f * i, 1.8f, -4.0f)), .45f, 2.4f * k, .12f, 0, dark);
  block(f, add(t, v3(0, 9.6f * k, -2.9f)), .7f, 1.9f * k, .12f, 0, dark);
  block(f, add(t, v3(-2.9f, 9.6f * k, 0)), .12f, 1.9f * k, .7f, 0, dark);
  if (hat > 0) {
    saddle(f, add(o, v3(0, 5.1f, 0)), 4.8f, 6.6f * hat, 9.2f, 1.5708f, shingle, boards);
    saddle(f, add(o, v3(10.6f, 3.9f, 0)), 3.5f, 4.4f * hat, 3.2f, 1.5708f, shingle, boards);
  }
  if (tip > 0) {
    V r = add(t, v3(0, 13.3f, 0));
    drum(f, r, 4.6f, 2.4f, 2.6f * tip, 4, .785f, shingle);
    drum(f, add(r, v3(0, 2.6f * tip, 0)), 2.4f, 0, 11 * tip, 4, .785f, shingle);
    V c = add(r, v3(0, 13.4f * tip, 0));
    line(f, c, add(c, v3(0, 2.6f, 0)), .22f, mulv(v3(.36f, .24f, .24f), f->lit[1]),
        (Pen){.min = 1, .fade = .02f});
    line(f, add(c, v3(-.8f, 1.7f, 0)), add(c, v3(.8f, 1.7f, 0)), .22f,
        mulv(v3(.36f, .24f, .24f), f->lit[1]), (Pen){.min = 1, .fade = .02f});
  }
}

static void green(Frame *f) { // a well, stacks of hay, a few people far off
  float k = life(at(16, 3), .35f, at(19, 1) - .2f, .4f);
  if (k > 0) {
    V o = on_ground(6, -170, -.1f);
    drum(f, o, 1.3f, 1.3f, 1.1f * k, 8, 0, (Part){FOLK_CLAY, GRAIN_X, 3, 0});
    for (int s = -1; s <= 1; s += 2)
      spar(f, add(o, v3(1.2f * s, 0, 0)), add(o, v3(1.2f * s, 3 * k, 0)), .13f, timber);
    saddle(f, add(o, v3(0, 2.8f * k, 0)), 1.6f, 1.3f * k, 2, 1.5708f, shingle, timber);
  }
  static const float stack[9][2] = {{-28, -190}, {-24, -194}, {34, -206}, {62, -182}, {92, -214},
      {-54, -170}, {28, -230}, {66, -154}, {-58, -204}};
  for (int i = 0; i < 9; i++) {
    float up = life(at(17, 1) + i * BEAT / 2, .35f, village_goes(stack[i][0], stack[i][1]), .4f),
          r = 2.1f + .7f * rnd(i, 1, 971);
    if (up <= 0)
      continue;
    V o = on_ground(stack[i][0], stack[i][1], -.1f);
    drum(f, o, r, r * 1.12f, 1.9f * up, 8, i, (Part){FOLK_STRAW, 0, 80 + i, 0});
    drum(f, add(o, v3(0, 1.9f * up, 0)), r * 1.12f, 0, 2.7f * up, 8, i,
        (Part){FOLK_STRAW, 0, 80 + i, 0});
  }
  for (int i = 0; i < 26; i++) {
    float up = life(at(16, 2) + i * .2f, .3f, at(19, 1) + .1f * (i % 7), .4f), a = i * 2.4f,
          u = sinf(now.T * (.13f + .1f * rnd(i, 2, 972)) + i * 1.7f);
    if (up > 0) {
      int way = i % 3; // round the green, on the way to the bridge, on the way to the mill
      float x = way == 0   ? 20 + (17 + 6 * u) * cosf(a)
                : way == 1 ? 1.5f * cosf(a)
                           : -45 + 40 * u,
            z = way == 0   ? -163 + (12 + 4 * u) * sinf(a)
                : way == 1 ? -222 + 26 * u
                           : -192 - 18 * u;
      V p = on_ground(x, z, 0);
      if (seen(f, p, 2) && nearest(x, p.y, z) > 62)
        folk_figure(f, p, up, i);
    }
  }
}

// ---- beasts -------------------------------------------------------------------------------------
static void flocks(Frame *f) { // they graze their way round the foot of the rock
  static const float start[4] = {3.5f, 4.35f, 2.75f, 5.25f}; // where: radians round the rock
  for (int h = 0; h < 4; h++)
    for (int i = 0; i < 20; i++) {
      float k = life(at(15, 4) + h * BEAT / 2 + i * .05f, .3f, 47.5f + .1f * i, .5f);
      if (k <= 0)
        continue;
      float a = start[h] - .011f * (now.T - 38) + .13f * (rnd(i, h, 973) - .5f) +
                .01f * sinf(now.T * .7f + i),
            r = 1.06f + .16f * rnd(i, h, 974) + .006f * sinf(now.T * .9f + 2 * i);
      V o = on_ground(128 * r * sinf(a), 103 * r * cosf(a), 0);
      float t = a - 1.5708f + 1.6f * sinf(i * 2.f + now.T * .2f);
      if (seen(f, o, 2))
        {
        folk_beast(f, o, v3(sinf(t), 0, cosf(t)), 1.75f, k, i == 7 ? 2 : 0, 0);
      }
    }
}

// ---- on the river: boats that drift, boats at the jetties, nets, geese --------------------------
static V flat_way(float along, float side) { // downstream there
  V a = river_point(along - 2, side), b = river_point(along + 2, side);
  return norm(v3(b.x - a.x, 0, b.z - a.z));
}
static V bank(float along, float side) { // the ground beside the river
  V p = river_point(along, side);
  p.y = ground_at(p.x, p.z);
  return p;
}

static void boats(Frame *f) {
  // metres downstream, to the left, from, length
  static const float boat[7][4] = {{3700, -7, 36, 6.5f}, {3752, 8, 37, 8}, {4075, 9, 36.6f, 7},
      {3860, -8, 39, 7}, {3790, 9, 40, 9}, {3640, -6, 41, 8}, {4180, 5, 42, 7}};
  for (int i = 0; i < 7; i++) {
    const float *b = boat[i];
    float k = life(b[2], .4f, 48 + i * .4f, .7f), way = b[0] + 3.4f * (now.T - b[2]);
    if (k <= 0)
      continue;
    V o = river_point(way, b[1]), d = flat_way(way, b[1]);
    if (!seen(f, o, 8))
      continue;
    o.y += .22f - 1.2f * (1 - k) + .05f * sinf(now.T * 2 + i);
    folk_boat(f, o, d, b[3], .17f * b[3], i);
    if (b[3] > 6.8f && now.T < 47.5f) { // the ferryman pushes with a long pole
      float push = sinf(now.T * 2.6f + i);
      V side = v3(-d.z, 0, d.x), at_ = add(mad(o, d, .36f * b[3]), v3(0, .1f, 0)),
        grip = add(mad(at_, side, .35f), v3(0, 1.35f, 0));
      folk_person(f, at_, mul(d, -1),
          (Pose){.size = 1.05f * k,
              .left = .1f + .2f * push, .right = -.1f + .2f * push, .ahead = .9f,
              .bow = .16f + .14f * push, .clothes = i});
      spar(f, add(mad(mad(grip, d, .9f + .5f * push), side, .9f), v3(0, -3, 0)),
          add(mad(grip, d, -.5f - .2f * push), v3(0, 1.8f, 0)), .045f, timber);
    }
    if (i & 1) // hay, else baskets
      lump(f, add(o, v3(0, .8f, 0)), 1.1f, .7f, .3f, i, 0, v3(0, 1, 0), 9, 6,
          (Part){FOLK_STRAW, 0, 95, 0});
    else
      for (int q = 0; q < 3; q++)
        drum(f, add(mad(o, d, -1.2f + .8f * q), v3(0, .1f, 0)), .28f, .36f, .55f, 7, q, planks);
  }
}

static void jetty(Frame *f, float along, int left, float born, int id) {
  float gone = 47 + .3f * id, sd = left ? 1 : -1;
  if (now.T < born || now.T > gone + 1)
    return;
  V a = river_point(along, sd * 22), b = river_point(along, sd * 12.5f), d = norm(sub(b, a)),
    s = v3(-d.z, 0, d.x);
  a.y = b.y = a.y + 1.05f;
  if (!seen(f, b, 12))
    return;
  int n = 21;
  for (int i = 0; i < n; i++) { // board after board, out over the water
    float k = life(born + .02f * i, .2f, gone, .5f);
    if (k <= 0)
      continue;
    V p = mix(a, b, (i + .5f) / n);
    box(f, add(p, v3(0, -1.5f * (1 - k), 0)), mul(s, 1.05f + .12f * rnd(i, id, 982)),
        v3(0, .06f, 0), mul(d, .20f),
        (Part){FOLK_WOOD, GRAIN_X, i * 2 + (rnd(i, id, 983) < .6f), 0});
    if (i % 5 == 2 || i == n - 1)
      for (int e = -1; e <= 1; e += 2) {
        V q = mad(p, s, .95f * e);
        spar(f, add(q, v3(0, -2.6f, 0)), add(q, v3(0, (i == n - 1 ? 1.0f : .25f) * k, 0)), .13f,
            timber);
      }
  }
  float k = life(born + .4f, .35f, gone, .5f);
  for (int i = 0; i < 2 && k > 0; i++) { // boats tied up on both sides
    if (i && id % 2)
      break;
    V w = river_point(along + (i ? -3.2f : 3.2f), sd * (14.5f + i)), way = flat_way(along, sd * 14);
    w.y += .20f - (1 - k) + .04f * sinf(now.T * 1.8f + id + i);
    folk_boat(f, w, norm(add(way, mul(d, .25f + .3f * i))), 5.6f + i, 1.0f, id + i);
    line(f, add(w, v3(0, .6f, 0)), mad(b, d, -1), .06f, mulv(v3(.80f, .68f, .46f), f->lit[1]),
        (Pen){.min = 1, .fade = .02f});
  }
}

static void nets(Frame *f, float along, float side, float born) { // hung up on poles to dry
  V o = bank(along, side), w = flat_way(along, side);
  float k = life(born, .35f, 46.8f, .5f);
  if (k <= 0 || !seen(f, o, 8))
    return;
  V c = mulv(v3(.66f, .46f, .36f), f->lit[0]);
  for (int i = 0; i < 4; i++) {
    V p = mad(o, w, 2.4f * i - 3.6f);
    spar(f, p, add(p, v3(0, 2.7f * k, 0)), .08f, timber);
    if (i == 3)
      break;
    for (int q = 0; q <= 8; q++) { // meshes: two families of slanting threads between hanging edges
      float u = q / 8.f, v = fminf(u + .38f, 1), r = fmaxf(u - .38f, 0),
            wind = .16f * sinf(now.wind * 2.4f + i + 2 * u);
      V n = v3(-w.z * wind, 0, w.x * wind);
      float su = .5f * sinf(3.1416f * u), sv = .5f * sinf(3.1416f * v),
            sr = .5f * sinf(3.1416f * r);
      V top = add(mad(p, w, 2.4f * u), v3(0, (2.6f - su) * k, 0));
      line(f, top, add(add(mad(p, w, 2.4f * v), v3(0, (.9f - .5f * sv) * k, 0)), n), .035f, c,
          (Pen){.min = .8f, .fade = .15f});
      line(f, top, add(add(mad(p, w, 2.4f * r), v3(0, (.9f - .5f * sr) * k, 0)), n), .035f, c,
          (Pen){.min = .8f, .fade = .15f});
    }
  }
}

void folk_cart(Frame *f, V o, float turn, float k, int hay) {
  V x = aside(turn), z = ahead(turn);
  if (k <= 0 || !seen(f, o, 6))
    return;
  static const V tyre[5] = {
      {.66f, -.09f, 0}, {.80f, -.09f, 0}, {.80f, .09f, 0}, {.66f, .09f, 0}, {.66f, -.09f, 0}};
  V bed = add(o, v3(0, 1.05f * k, 0));
  box(f, bed, mul(x, .85f), v3(0, .07f, 0), mul(z, 1.7f), planks);
  for (int e = -1; e <= 1; e += 2) {
    box(f, add(mad(bed, x, .85f * e), v3(0, .35f, 0)), mul(x, .05f), v3(0, .32f, 0), mul(z, 1.7f),
        fresh);
    V hub = add(mad(o, x, 1.1f * e), v3(0, .8f * k, 0));
    lathe(f, hub, z, x, v3(0, 1, 0), tyre, 5, 16, timber);
    for (int i = 0; i < 4; i++) {
      V d = add(mul(z, .7f * cosf(i * .785f + .2f - 1.2f * (o.x + o.z))),
          v3(0, .7f * sinf(i * .785f + .2f - 1.2f * (o.x + o.z)), 0));
      spar(f, sub(hub, d), add(hub, d), .05f, fresh);
    }
    spar(f, mad(mad(bed, x, .4f * e), z, 1.7f),
        add(mad(mad(o, x, .45f * e), z, 4.2f), v3(0, .25f, 0)), .07f, timber);
  }
  if (hay)
    lump(f, add(bed, v3(0, .75f * k, 0)), 1.45f * k, .75f, .35f, 5, turn, v3(0, 1, 0), 10, 7,
        (Part){FOLK_STRAW, 0, 96, 0});
}

static void cart(Frame *f, float along, float side, float turn, float born, int hay) {
  folk_cart(f, bank(along, side), turn, life(born, .35f, 46.4f, .5f), hay);
}

static void geese(Frame *f) { // in two rows on the river, and a flock on the bank
  for (int i = 0; i < 26; i++) {
    int swims = i < 15;
    float k = life(37.8f + .05f * i, .3f, 45.5f + .05f * i, .4f),
          along = swims ? 3958 - 1.5f * (i % 8) - 1.6f * rnd(i, 1, 990) + .7f * (now.T - 38)
                        : 3905 + 1.3f * (i % 6) + .35f * sinf(now.T * .5f + i);
    float side = swims ? -9 - 3.4f * rnd(i, 2, 990) - .3f * (i % 8)
                       : 25.5f + 1.6f * ((i * 7) % 4) + .3f * sinf(now.T * .4f + 2 * i);
    if (i >= 8 && swims)
      along -= 46;
    if (k <= 0)
      continue;
    V o = swims ? river_point(along, side) : bank(along, side), d = flat_way(along, side);
    if (!seen(f, o, 2))
      continue;
    if (!swims)
      d = v3(sinf(i * 2.3f + .3f * sinf(now.T * .6f + i)), 0,
          cosf(i * 2.3f + .3f * sinf(now.T * .6f + i))),
      o.y += .28f;
    o.y += .03f * sinf(now.T * 2.6f + i);
    const Part white = {FOLK_BEAST, 0, 0, 0};
    lump(f, add(mad(o, d, -.06f), v3(0, .16f, 0)), .36f * k, .72f, .1f, i, 0, v3(0, 1, 0), 7, 5,
        white);
    V neck = add(mad(o, d, .24f), v3(0, .22f, 0)),
      head = add(mad(o, d, .38f), v3(0, (swims || i % 3 ? .72f : .20f) * k, 0));
    spar(f, neck, head, .065f, white);
    spar(f, mad(head, d, -.06f), mad(head, d, .22f), .05f, (Part){FOLK_BEAST, 0, 3, 0});
    tri(f, mad(o, d, -.30f), add(mad(o, d, -.62f), v3(0, .30f, 0)),
        add(mad(o, d, -.28f), v3(0, .30f, 0)), v3(-d.z, 0, d.x), v3(-d.z, 0, d.x), v3(-d.z, 0, d.x),
        o, o, o, white);
  }
}

static void ducks(Frame *f) { // they fly up before the lens and turn off over the banks
  // where, when, metres to the left
  static const float flight[3][3] = {{3984, 39.0f, 2}, {3938, 40.1f, -3}, {3890, 41.35f, 3}};
  for (int g = 0; g < 3; g++)
    for (int i = 0; i < 11; i++) {
      float up = flight[g][1] + .055f * i + .15f * rnd(i, g, 991), t = now.T - up,
            along = flight[g][0] - 9 * rnd(i, g, 992),
            side = flight[g][2] + 9 * (rnd(i, g, 993) - .5f);
      if (t > 5 || now.T < flight[g][1] - 2.6f)
        continue;
      V o = river_point(along, side), d = flat_way(along, side), left = v3(-d.z, 0, d.x);
      float turns = side > flight[g][2] ? 1 : -1;
      o.y += .06f + .03f * sinf(now.T * 3 + i) -
             1.2f * (1 - smooth(flight[g][1] - 2.6f, flight[g][1] - 2.2f, now.T));
      V way = mul(d, -1); // upstream, away from the lens
      if (t > 0) {
        float run = 13 * t + 5 * t * t, aside_ = 1.4f * t * t + 1.5f * t;
        o = add(mad(mad(o, d, -run), left, turns * aside_),
            v3(0, (4.6f + 1.4f * rnd(i, g, 997)) * (1 - expf(-.75f * t)), 0));
        way = norm(add(mul(d, -(13 + 10 * t)), mul(left, turns * (2.8f * t + 1.5f))));
      }
      folk_bird(f, o, way, 1, t > 0 ? t * 44 + i : 1e9f, 0);
      if (t > 0 && t < .7f) // the splash they leave
        for (int q = 0; q < 3; q++) {
          V p = river_point(along + 4.5f * t * q * .5f, side);
          powder(f, add(p, v3(.4f * q - .4f, .25f, 0)), .22f + .4f * t, .34f * (1 - t / .7f),
              i * 13 + q, t);
        }
    }
}

// on a line between two poles, in the wind
static void washing(Frame *f, float along, float side, float born, int id) {
  V o = bank(along, side), w = flat_way(along, side), n = v3(-w.z, 0, w.x);
  float k = life(born, .35f, 46.6f + .1f * id, .4f);
  if (k <= 0 || !seen(f, o, 8))
    return;
  V a = mad(o, w, -4), b = mad(o, w, 4);
  spar(f, a, add(a, v3(0, 2.7f * k, 0)), .08f, timber);
  spar(f, b, add(b, v3(0, 2.7f * k, 0)), .08f, timber);
  V l0 = add(a, v3(0, 2.6f * k, 0)), l1 = add(b, v3(0, 2.6f * k, 0));
  line(f, l0, l1, .05f, mulv(v3(.86f, .76f, .58f), f->lit[0]), (Pen){.min = 1, .fade = .02f});
  V who = mad(mad(o, w, 2.4f * sinf(now.T * .9f + id)), n, .8f); // somebody hangs it up
  float reach_ = .75f + .2f * sinf(now.T * 5 + id);
  folk_person(f, on_ground(who.x, who.z, 0), mul(n, -1),
      (Pose){.size = 1.02f * k,
          .left = reach_, .right = 1.4f - reach_, .ahead = .5f, .step = now.T * 5,
          .clothes = id + 1});
  for (int i = 0; i < 6; i++) {
    float u = (i + .55f) / 6.2f, wide = .42f + .16f * rnd(i, id, 994),
          high = (1.0f + .6f * rnd(i, id, 995)) * k;
    V top = mix(l0, l1, u), last = top;
    for (int q = 1; q <= 3; q++) {
      float gust = (.18f + .20f * sinf(now.T * 3.1f + i * .8f + id - q * .7f)) * q;
      V p = add(mad(top, n, gust), v3(0, -high * q / 3 + .06f * q * gust, 0)),
        nn = norm(add(n, v3(0, .3f * gust, 0)));
      quad(f, mad(last, w, -wide), mad(last, w, wide), mad(p, w, wide), mad(p, w, -wide), nn,
          (Part){FOLK_CORN, GRAIN_Y, 1010 + (int)(5 * rnd(i, id, 996)), 0});
      last = p;
    }
  }
}

static void hives(Frame *f, float along, float side, float born) { // straw hives on a bench
  V o = bank(along, side), w = flat_way(along, side);
  float k = life(born, .35f, 46.6f, .4f);
  if (k <= 0 || !seen(f, o, 6))
    return;
  box(f, add(o, v3(0, .6f * k, 0)), mul(w, 3), v3(0, .06f, 0), v3(-w.z * .45f, 0, w.x * .45f),
      planks);
  static const V hive[6] = {
      {0, 0, 0}, {.40f, 0, 0}, {.44f, .25f, 0}, {.36f, .55f, 0}, {.18f, .75f, 0}, {0, .80f, 0}};
  for (int i = 0; i < 5; i++) {
    lathe(f, add(mad(o, w, -2.4f + 1.2f * i), v3(0, .66f * k, 0)), v3(1, 0, 0), v3(0, k, 0),
        v3(0, 0, 1), hive, 6, 10, (Part){FOLK_STRAW, GRAIN_X, 40 + i, 0});
    if (i < 4)
      spar(f, mad(o, w, -2.4f + 1.6f * i), add(mad(o, w, -2.4f + 1.6f * i), v3(0, .6f * k, 0)),
          .07f, timber);
  }
}

static void pen(Frame *f, float along, float side, float born) { // sheep in a ring of hurdles
  V o = bank(along, side);
  float k = life(born, .35f, 46.6f, .4f);
  if (k <= 0 || !seen(f, o, 10))
    return;
  enum { POSTS = 11 };
  V last = {0, 0, 0};
  for (int i = 0; i <= POSTS; i++) {
    float a = i * 6.28319f / POSTS;
    V p = on_ground(o.x + 6.2f * sinf(a), o.z + 5 * cosf(a), 0);
    if (i)
      fence(f, last, p, k, 1);
    last = p;
  }
  for (int i = 0; i < 13; i++) {
    float a = i * 2.4f, r = .85f * sqrtf((i + .5f) / 13),
          t = i * 1.9f + .4f * sinf(now.T * .7f + i);
    folk_beast(f, on_ground(o.x + 5.6f * r * sinf(a), o.z + 4.4f * r * cosf(a), 0),
        v3(sinf(t), 0, cosf(t)), 1.6f, k, i == 4 ? 2 : 0, 0);
  }
}

// a great stack of hay with a ladder
static void rick(Frame *f, float along, float side, float born, int id) {
  V o = bank(along, side), w = flat_way(along, side);
  float k = life(born, .4f, 46.4f, .5f);
  if (k <= 0 || !seen(f, o, 8))
    return;
  static const V body[7] = {{0, -.2f, 0}, {2.5f, -.2f, 0}, {2.7f, 1.2f, 0}, {2.95f, 2.4f, 0},
      {2.1f, 3.7f, 0}, {.9f, 4.9f, 0}, {0, 5.4f, 0}};
  lathe(f, o, v3(1, 0, 0), v3(0, k, 0), v3(0, 0, 1), body, 7, 13,
      (Part){FOLK_STRAW, GRAIN_Y, 60 + id, 0});
  spar(f, add(o, v3(0, 5.2f * k, 0)), add(o, v3(0, 6.1f * k, 0)), .07f, timber);
  for (int e = 0; e < 2; e++)
    spar(f, mad(mad(o, w, 3.6f), v3(-w.z, 0, w.x), .5f * e),
        add(mad(mad(o, w, 1.9f), v3(-w.z, 0, w.x), .5f * e), v3(0, 4.3f * k, 0)), .05f, fresh);
}

static void riverside(Frame *f) {
  hives(f, 3868, 27, 41.4f);
  hives(f, 3835, -27.5f, 42);
  pen(f, 3846, 47, 41.8f);
  pen(f, 3868, -80, 41.6f);
  rick(f, 3829, 43, 42.2f, 0);
  rick(f, 3818, 45, 42.4f, 1);
  rick(f, 3843, -47, 41.7f, 2);
  rick(f, 3814, -29, 42.6f, 3);
  washing(f, 3822, 25, 42.5f, 5);
  washing(f, 3806, -25.5f, 42.8f, 6);
  nets(f, 3829, 25, 42.2f);
  jetty(f, 3842, 1, 42, 6);
  jetty(f, 3826, 0, 42.3f, 7);
  cart(f, 3808, 26, .2f, 42.7f, 1);
  ducks(f);
  washing(f, 3985, 26.5f, 38.6f, 0);
  washing(f, 3949, -27, 39.6f, 1);
  washing(f, 3890, -23, 41, 2);
  washing(f, 3872, 25.5f, 41.5f, 3);
  washing(f, 3842, -26, 42.2f, 4);
  boats(f);
  jetty(f, 3990, 1, at(16, 1) + .3f, 0);
  jetty(f, 3968, 0, at(16, 3), 1);
  jetty(f, 3943, 1, at(16, 4), 2);
  jetty(f, 3921, 0, at(17, 2) - .3f, 3);
  jetty(f, 3876, 1, at(17, 3), 4);
  jetty(f, 3862, 0, at(17, 4), 5);
  nets(f, 3978, 25, 38.9f);
  nets(f, 3946, -25, 39.9f);
  nets(f, 3866, -25.5f, 41.3f);
  cart(f, 3958, 27, -.7f, 39.2f, 1);
  cart(f, 3896, -26.5f, 2.3f, 40.6f, 0);
  cart(f, 3852, 27, .4f, 41.6f, 1);
  geese(f);
}

// ---- corn that stands: near the lens' way the fields have depth ---------------------------------
typedef struct { float x, y, z, a; Parcel p; } Tuft;
enum { MAX_TUFTS = 15000 };
static Tuft tufts[MAX_TUFTS];
static int n_tufts;

static void place_tufts(void) {
  n_tufts = 0;
  const float cell = 1.25f;
  V way[16];
  for (int i = 0; i < 16; i++)
    way[i] = eye_at(37 + .5f * i);
  for (int b = floori(-440 / cell); b < -60 / cell; b++)
    for (int a = floori(-240 / cell); a < 130 / cell; a++) {
      float x = (a + rnd(a, b, 984)) * cell, z = (b + rnd(a, b, 985)) * cell, near = 1e9f;
      for (int i = 0; i < 16; i++)
        near = fminf(near, (way[i].x - x) * (way[i].x - x) + (way[i].z - z) * (way[i].z - z));
      near = sqrtf(near);
      if (near > 88 || rnd(a, b, 986) < smooth(40, 95, near) || field_land(x, z) < .5f)
        continue;
      Parcel p = parcel_here(x, z);
      int free_ = p.edge > 2.4f && p.opens < 60 && n_tufts < MAX_TUFTS;
      for (int i = 0; i < HOMES && free_; i++)
        free_ = (x - HOME[i][0]) * (x - HOME[i][0]) + (z - HOME[i][1]) * (z - HOME[i][1]) > 17 * 17;
      free_ = free_ && (x - CHURCH_X) * (x - CHURCH_X) + (z - CHURCH_Z) * (z - CHURCH_Z) > 24 * 24;
      if (free_)
        tufts[n_tufts++] = (Tuft){x, ground_at(x, z), z, 6.283f * rnd(a, b, 987), p};
    }
}
static void standing_corn(Frame *f) {
  if (now.T < 32.5f || now.T > 47)
    return;
  for (int i = 0; i < n_tufts; i++) {
    const Tuft *t = &tufts[i];
    V o = v3(t->x, t->y - .05f, t->z);
    if (!seen(f, o, 1.5f))
      continue;
    if (bridge_way(o.z) > -50 && fabsf(o.x - road_x(o.z)) < 3.4f)
      continue; // the bridge's ramps stand here
    float h = fields_height(&t->p);
    if (in_old_town(o.x, o.z))
      h *= 1 - ease(village_goes(o.x, o.z) - .2f, village_goes(o.x, o.z) + .2f);
    if (h < .06f)
      continue;
    h *= .95f + .4f * rnd(i, 1, 988);
    // it bows in waves
    float wind = .30f * h * (.4f + sinf(now.T * 2.2f - o.x * .16f + o.z * .11f));
    V d = v3(cosf(t->a), 0, sinf(t->a)), top = add(o, v3(wind, h, .4f * wind)), up = v3(0, 1, 0),
      r = v3(0, 0, 0), e = v3(0, 1, 0);
    float w = .62f;
    tri(f, mad(o, d, -w), mad(o, d, w * .3f), mad(top, d, -.45f * w), up, up, up, r, r, e,
        (Part){FOLK_CORN, GRAIN_Y, i & 511, 0});
    tri(f, mad(o, d, -w * .3f), mad(o, d, w), mad(top, d, .55f * w), up, up, up, r, r, e,
        (Part){FOLK_CORN, GRAIN_Y, i & 511, 0});
  }
}

// ---- sheaves stand in rows while the stubble is pale --------------------------------------------
typedef struct { float x, y, z, born; } Sheaf;
enum { MAX_SHEAVES = 8000 };
static Sheaf sheaves[MAX_SHEAVES];
static int n_sheaves;

static void place_sheaves(void) {
  n_sheaves = 0;
  const float cell = 8.5f;
  for (int b = floori(-420 / cell); b < 560 / cell; b++)
    for (int a = floori(-560 / cell); a < 420 / cell; a++) {
      float x = (a + .5f) * cell, z = (b + .5f) * cell;
      if (field_land(x, z) < .6f)
        continue;
      Parcel p = parcel_here(x, z);
      if (p.opens > 60 || p.edge < 5 || rnd(p.id, 8, 950) > .86f || rnd(a, b, 975) < .12f )
        continue;
      if (n_sheaves == MAX_SHEAVES) {
        fprintf(stderr, "village.c: more than %d sheaves, make MAX_SHEAVES larger\n", MAX_SHEAVES);
        exit(1);
      }
      sheaves[n_sheaves++] =
          (Sheaf){x, ground_at(x, z), z, harvest_at(&p) + .1f + .25f * rnd(a, b, 976)};
    }
}
static void draw_sheaves(Frame *f) {
  if (now.T < 45 || now.T > 55.5f)
    return;
  for (int i = 0; i < n_sheaves; i++) {
    const Sheaf *q = &sheaves[i];
    float k = life(q->born, .22f, q->born + 1.9f, .3f);
    if (in_old_town(q->x, q->z))
      k *= 1 - ease(village_goes(q->x, q->z) - .1f, village_goes(q->x, q->z) + .3f);
    V o = v3(q->x, q->y - .1f, q->z);
    if (k < .05f || !seen(f, o, 3))
      continue;
    drum(f, o, 1.05f, .35f, 1.5f * k, 4, i, (Part){FOLK_STRAW, GRAIN_Y, i & 63, NEARSIZE});
    drum(f, add(o, v3(0, 1.5f * k, 0)), .35f, .75f, .6f * k, 4, i,
        (Part){FOLK_STRAW, GRAIN_Y, i & 63, NEARSIZE});
  }
}

// ---- the part -----------------------------------------------------------------------------------
void village_scenery(Frame *f) {
  (void)f;
  place_sheaves();
  place_tufts();
}
void village_world(Frame *f) {
  if (now.T < 33 || now.T > 58)
    return;
  for (int i = 0; i < HOMES; i++)
    home(f, i);
  church(f);
  green(f);
  flocks(f);
  riverside(f);
  standing_corn(f);
  draw_sheaves(f);
}

// ---- the castle's road: from the outer gate over the tail of the rock, along its east side up to
// a bend and back above itself to the pier on which the drawbridge comes down (castle.c).
// 15 degrees at most, on a wall of stone. It is worked out from the pier downwards
enum { UP = 28, BEND = 6, DOWN = 26, OVER = 14, ROAD = UP + BEND + DOWN + OVER };
#define ROAD_WIDE 1.7f // half
#define ROAD_FALL .268f
static V road_at[ROAD + 1], road_side[ROAD + 1]; // its middle; level, to the outer edge
static float road_foot[ROAD + 1][2];             // where its two walls stand: inner, outer

// how far from the middle of the rock a road at this height must keep, so that it lies in the open
static float road_clear(float a, float y) {
  float r = 40;
  for (float q = 40; q < 84; q += .5f)
    if (ground_at(q * sinf(a), q * cosf(a)) > y - .5f)
      r = q;
  return r + ROAD_WIDE + .5f;
}

static float road_ground(V p) { // the highest ground under it
  float y = ground_at(p.x, p.z), s = 1 / sqrtf(p.x * p.x + p.z * p.z);
  for (int e = -1; e <= 1; e += 2)
    y = fmaxf(y, ground_at(p.x * (1 + e * ROAD_WIDE * s), p.z * (1 + e * ROAD_WIDE * s)));
  return y + .35f;
}

static void find_road(void) {
  const float from = .7864f, bend = 1.44f, over = .95f; // radians from north
  const float pier = 60.76f; // how far its east side is from the middle of the rock
  static float a[ROAD + 1], far_[ROAD + 1], y[ROAD + 1];
  const int last = UP + BEND + DOWN;
  for (int i = 0; i <= ROAD; i++) {
    a[i] = i <= UP ? lerp(from, bend, (float)i / UP)
                   : lerp(bend, over, (i - UP - BEND) / (float)DOWN);
    far_[i] = pier, y[i] = 68.57f - .4f * i;
  }
  for (int turn = 0; turn < 12; turn++) {
    for (int i = 1; i <= last; i++) {
      if (i > UP && i < UP + BEND)
        continue;
      far_[i] = road_clear(a[i], y[i]);
      if (i > UP) { // below: beside the upper one
        int other = (int)clamp(UP * (a[i] - from) / (bend - from) + .5f, 0, UP);
        far_[i] = fmaxf(far_[i], far_[other] + 5.4f);
      }
    }
    for (int n = 0; n < 60; n++) // like a rope pulled tight round the rock
      for (int i = 1; i < last; i++)
        if (i < UP || i > UP + BEND)
          far_[i] = fmaxf(far_[i], (far_[i - 1] + far_[i + 1]) / 2);
    for (int i = 0; i <= last; i++)
      road_at[i] = v3(far_[i] * sinf(a[i]), 0, far_[i] * cosf(a[i]));
    V p = road_at[UP], q = road_at[UP + BEND], mid = mix(p, q, .5f), h = sub(p, mid);
    for (int i = 1; i < BEND; i++) { // half a circle
      float t = 3.14159f * i / BEND;
      road_at[UP + i] = add(mid, add(mul(h, cosf(t)), mul(v3(-h.z, 0, h.x), sinf(t))));
    }
    const V low = road_at[last], gate = {66.6f, 0, 71.4f};
    for (int i = 1; i <= OVER; i++)
      road_at[last + i] = mix(low, gate, (float)i / OVER);
    for (int i = 1; i <= ROAD; i++) {
      V d = sub(road_at[i], road_at[i - 1]);
      y[i] = y[i - 1] - ROAD_FALL * sqrtf(d.x * d.x + d.z * d.z);
      y[i] = fmaxf(y[i], road_ground(road_at[i]));
    }
  }
  for (int i = 0; i <= ROAD; i++) {
    V d = sub(road_at[i < ROAD ? i + 1 : i], road_at[i ? i - 1 : i]);
    d.y = 0, d = norm(d);
    road_at[i].y = y[i], road_side[i] = v3(-d.z, 0, d.x);
    for (int e = 0; e < 2; e++) {
      V p = mad(road_at[i], road_side[i], e ? 2.3f : -2.3f);
      road_foot[i][e] = fminf(ground_at(p.x, p.z), y[i]) - 1.5f;
    }
  }
}

void village_castle_road(Frame *f) {
  const float T = now.T, sunk = 62 * smooth(115, 117, T); // it goes with the castle
  static int known;
  if (T < 49.4f || T > 117)
    return;
  if (!known)
    find_road();
  known = 1;
  const V Y = v3(0, 1, 0);
  const Part paved = {CASTLE_FINE, GRAIN_X, 0, 0}, wall = {CASTLE_STONE, GRAIN_X, 1, 0};
  for (int i = 0; i < ROAD; i++) {
    float up = smooth(0, .45f, T - 49.5f - 1.05f * (ROAD - i) / ROAD); // from the valley upwards
    if (up <= 0 || !seen(f, road_at[i], 12))
      continue;
    V in[2], out[2], n = norm(add(road_side[i], road_side[i + 1]));
    float foot[2][2];
    for (int g = 0; g < 2; g++) {
      V p = road_at[i + g];
      for (int e = 0; e < 2; e++)
        foot[g][e] = road_foot[i + g][e] - sunk;
      p.y = lerp(fminf(foot[g][0], foot[g][1]), p.y - sunk, up);
      in[g] = mad(p, road_side[i + g], -ROAD_WIDE), out[g] = mad(p, road_side[i + g], ROAD_WIDE);
    }
    const V down = v3(0, -1, 0), rail = v3(0, .95f * up, 0);
    quad(f, in[0], in[1], out[1], out[0], Y, paved);
    for (int e = 0; e < 2; e++) { // two leaning walls, the valley's one with a parapet
      V a = e ? out[0] : in[0], b = e ? out[1] : in[1], m = mul(n, e ? 1 : -1);
      int valley = e == (i < UP);
      V A = mad(a, m, .45f), B = mad(b, m, .45f), C = mad(b, m, .9f), D = mad(a, m, .9f);
      C.y = fminf(C.y, foot[1][e]), D.y = fminf(D.y, foot[0][e]);
      if (valley)
        A = add(A, rail), B = add(B, rail);
      quad(f, A, B, C, D, norm(mad(m, down, -.05f)), wall);
      if (valley) {
        quad(f, add(a, rail), add(b, rail), B, A, Y, paved);
        quad(f, a, b, add(b, rail), add(a, rail), mul(m, -1), paved);
      } else
        quad(f, a, b, B, A, Y, paved);
    }
  }
}

// ---- its ground: trodden earth, ways, beds of the gardens ---------------------------------------
enum { WAYS = 14 };
static const float WAY[WAYS][5] = { // from x, z to x, z; half width
    {14, -172, 1, -200, 2.2f}, {1, -200, 0, -206, 1.6f}, {6, -168, -40, -192, 1.5f},
     {-40, -192, -96, -214, 1.4f},
    {36, -164, 66, -186, 1.6f}, {66, -186, 128, -196, 1.4f}, {128, -196, 190, -226, 1.2f},
     {34, -152, 78, -128, 1.6f},
    {78, -128, 128, -74, 1.5f}, {128, -74, 140, 0, 1.5f},
    {140, 0, 108, 62, 1.5f}, {108, 62, 88, 86, 1.6f},
    {88, 86, 72, 77, 1.7f}, {1, -200, 40, -207, 1.1f}};

V village_floor(const Frame *f, const Spot *s, V c) {
  (void)f;
  float T = now.T, x = s->p.x, z = s->p.z;
  if (T < 35 || T > 58 || fabsf(x) > 232 || z > 96 || z < -345)
    return c;
  float off = river_at(x, z);
  if (off < 19.5f)
    return c;
  float rough = 1.5f * (noise(x / 2.7f, z / 2.7f, 977) - .5f) + .7f * s->jn, way = 1e9f;
  for (int i = 0; i < WAYS; i++) { // the ways run out from the green, one after the other
    float ex = WAY[i][2] - WAY[i][0], ez = WAY[i][3] - WAY[i][1], l2 = ex * ex + ez * ez,
          u = ((x - WAY[i][0]) * ex + (z - WAY[i][1]) * ez) / l2;
    float reach = clamp((T - 35.6f - .12f * i) / .4f, 0, 1);
    u = clamp(u, 0, reach);
    float dx = x - WAY[i][0] - ex * u, dz = z - WAY[i][1] - ez * u;
    if (reach > 0)
      way = fminf(way, sqrtf(dx * dx + dz * dz) - WAY[i][4]);
  }
  float gx = (x - 18) / 27, gz = (z + 163) / 19, r = sqrtf(gx * gx + gz * gz); // the green
  if (village_land(x, z) > 0) {
    float patch = noise(x / 12, z / 12, 978);
    c = patch > .58f   ? v3(.66f, .78f, .36f)
        : patch > .34f ? v3(.56f, .72f, .32f)
                       : v3(.48f, .65f, .30f);
    way = fminf(way, (r - smooth(35.4f, 36.6f, T)) * 20);
  }
  if (x < 12 && x > -185 && z < -130) // the paths along both banks
    way = fminf(way, fabsf(off - 25.3f) - 1.15f * smooth(36.5f, 37.5f, T - .012f * fabsf(x)));
  for (int i = 0; i < HOMES; i++) {
    float born = home_born(i), dx = x - HOME[i][0], dz = z - HOME[i][1];
    if (T < born || dx * dx + dz * dz > 420)
      continue;
    float cs = cosf(HOME[i][2]), sn = sinf(HOME[i][2]), a = dx * cs - dz * sn,
          b = dx * sn + dz * cs, hx = HOME[i][3], hz = HOME[i][4];
    float qx = fmaxf(fabsf(a) - hx, 0), qz = fmaxf(fabsf(b) - hz, 0);
    way = fminf(way, sqrtf(qx * qx + qz * qz) - 2.6f * clamp((T - born) / .6f, 0, 1));
    float in = a - hx - .8f; // the garden, bed by bed
    if (i % 3 != 2 && in > 0 && in < 2 * GARDEN && fabsf(b) < hz && T > born + .5f) {
      float bed = (b + hz) / 1.7f, n = floorf(bed);
      if (bed - n < .24f)
        return v3(.56f, .40f, .31f);
      float luck = rnd(i, (int)n, 979);
      V bush = luck < .3f    ? v3(.36f, .60f, .28f)
               : luck < .55f ? v3(.62f, .80f, .34f)
               : luck < .72f ? v3(.80f, .46f, .56f)
               : luck < .86f ? v3(.92f, .80f, .36f)
                             : v3(.44f, .62f, .46f);
      return s->jn < -.32f ? v3(.50f, .36f, .29f) : bush;
    }
  }
  float cx = (x - CHURCH_X) / 17, cz = (z - CHURCH_Z) / 10; // the churchyard
  if (T > at(17, 2) && cx * cx + cz * cz < 2.2f)
    way = fminf(way, (sqrtf(cx * cx + cz * cz) - 1.1f) * 9), c = v3(.56f, .72f, .33f);
  if (way + rough < 0)
    return way + rough < -1.1f ? v3(.88f, .76f, .57f) : v3(.78f, .67f, .46f);
  return c;
}
