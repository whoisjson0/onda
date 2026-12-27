// wood.c: where every tree stands, when it comes and when and how it goes. How tall the wood is at
// a place wood_at() in valley.c knows; it is asked once for every tree, before the first picture.
#include "fields.h"
#include "land.h"
#include "wood_low.h"
#include "city.h"
#include "wood_tree.h"

typedef struct {
  float x, y, z, size;
  float comes, takes; // T at which it starts to grow; seconds
  float goes, way; // T at which it falls (way: direction, radians) or sinks (way < 0); NEVER: 84 on
  float back, again; // T at which it is there again after the city, and its size then
  short id;
  signed char kind, level, hue;
} Tree;
enum { MAX_TREES = 90000 };
static Tree trees[MAX_TREES];
static int n_trees;
enum { BARE = -1 }; // as a hue: dead
#define NEVER 1e6f
#define RISES 1.6f // takes of the first ones: they rise slowly enough to be seen

// ---- the camera's places while there is wood ----------------------------------------------------
enum { PLACES = 256 };
static V place[PLACES];
// eye_at() searches the keys, and thousands of trees ask for the same moments: they are looked up
// once
typedef struct {
  float T;
  V eye;
} Moment;
static Moment early[440], sunny[8], low_way[80], return_way[116];
static int n_early, n_sunny, n_low_way, n_return_way;
static int moments(Moment *m, int most, float from, float to, float step) {
  int n = 0;
  for (float T = from; T < to && n < most; T += step)
    m[n++] = (Moment){T, eye_at(fminf(T, 116))}; // later it rests before the stone
  return n;
}
static void look_ahead(void) {
  n_early = moments(early, COUNT(early), 12.4f, 34, .05f);
  n_sunny = moments(sunny, COUNT(sunny), 13.6f, 17, .5f);
  n_low_way = moments(low_way, COUNT(low_way), 34.5f, 53, .25f);
  n_return_way = moments(return_way, COUNT(return_way), 107, 118, .1f);
  for (int i = 0; i < PLACES; i++)
    place[i] = eye_at(i < 85    ? 12.4f + i * .18f
                      : i < 200 ? 27.7f + (i - 85) * .35f
                                : fminf(106 + (i - 200) * .2f, 116));
}
static float how_near(float x, float y, float z,
                      float height) { // to its nearest point up the trunk
  float best = 1e18f;
  for (int i = 0; i < PLACES; i++) {
    float dx = place[i].x - x, dz = place[i].z - z,
          dy = place[i].y - clamp(place[i].y, y, y + height);
    best = fminf(best, dx * dx + dy * dy + dz * dz);
  }
  return sqrtf(best);
}
static int in_the_way(float x, float y, float z,
                      float size) { // would the lens go through its crown or trunk?
  for (int i = 0; i < n_early; i++) {
    V e = early[i].eye;
    float dx = e.x - x, dz = e.z - z, up = (e.y - y) / size,
          r = up > 1.06f  ? 0
              : up > .22f ? .15f * size + 1.f
                          : 1.7f;
    if (dx * dx + dz * dz < r * r)
      return 1;
  }
  return 0;
}
static int hides_the_sun(float x, float z, float size) { // keep a window open towards the light
  for (int i = 0; i < n_sunny; i++) {
    float T = sunny[i].T;
    V e = sunny[i].eye;
    float dx = x - e.x, dz = z - e.z, d = sqrtf(dx * dx + dz * dz),
          off = (atan2f(dx, dz) * 57.2958f) - (58 + 1.67f * (T - 11.5f));
    if (d < 42 && d > .5f && fabsf(off) < 3 + 130 / (d + 6) && size + 3 > e.y + .06f * d)
      return 1;
  }
  return 0;
}

static int on_the_way_back(float x, float y, float z,
                           float size) { // T 107 to 118: 14 m free, and the view of the stone
  for (int i = 0; i < n_return_way; i++) {
    float T = return_way[i].T;
    V e = return_way[i].eye;
    float dx = x - e.x, dz = z - e.z, r = 14 + .16f * size;
    if (dx * dx + dz * dz < r * r && e.y - y < size + 12)
      return 1;
    if (T < 113.5f)
      continue;
    float sx = STONE_AT.x - e.x, sz = STONE_AT.z - e.z, far = sqrtf(sx * sx + sz * sz) + .1f,
          along = (dx * sx + dz * sz) / far, off = fabsf(dx * sz - dz * sx) / far;
    if (along > 0 && along < far + 25 && off < 5 + .42f * along)
      return 1;
  }
  return 0;
}
static int by_the_low_way(float x, float y, float z,
                          float size) { // T 35 to 52, round the rock, and all before the village
  if (z > -300 && z < -90 && x > -115 && x < 135 && ground_at(x, z) < 12)
    return 1;
  for (int i = 0; i < n_low_way; i++) {
    V e = low_way[i].eye;
    float dx = x - e.x, dz = z - e.z, r = 11 + .16f * size;
    if (dx * dx + dz * dz < r * r && e.y - y < size + 7)
      return 1;
  }
  return 0;
}

// ---- when ---------------------------------------------------------------------------------------
static float there(const Tree *t, float T) {
  now.T = T;
  return wood_at(t->x, t->z);
}
static float when(const Tree *t, float from, float to, float level, int growing,
                  int steps) { // it crosses level
  for (int i = 0; i < steps; i++) {
    float mid = (from + to) / 2;
    if ((there(t, mid) >= level) == growing)
      to = mid;
    else
      from = mid;
  }
  return (from + to) / 2;
}
static void its_times(Tree *t, float near) {
  float luck = rnd(t->id, 5, 640);
  int steps = near > 300 ? 4 : 6;
  float full = there(t, 22.6f), slow = smooth(70, 30, near);
  t->takes = lerp(.55f + .3f * luck, 1.5f + .5f * luck, slow);
  t->comes = full < .5f ? NEVER : when(t, 12.5f, 22.6f, .5f, 1, steps) - .35f + .22f * luck;
  t->goes = NEVER;
  t->way = -1;
  if (full >= .5f && there(t, 81) < .5f) {
    float T = when(t, 23.6f, 81, .5f, 0, steps + 2), dx = t->x - STONE_AT.x, dz = t->z - STONE_AT.z;
    if (T < 26 && dx * dx + dz * dz < 60 * 60) { // the clearing: two rings on two beats, outward
      t->goes = at(10, dx * dx + dz * dz < 20 * 20 ? 3 : 4) + .12f * luck;
      t->way = atan2f(dz, dx) + .5f * (luck - .5f);
    } else if (T < 36 && dx * dx + dz * dz < 235 * 235) { // before the camp: one wave outward
      float r = sqrtf(dx * dx + dz * dz),
            row = floorf((r + 5 * noise(t->x / 30, t->z / 30, 656) - 34) / 23);
      t->goes = 32.75f + .165f * fmaxf(row, 0) + .15f * luck; // row by row, one after the other
      t->way = atan2f(dz, dx) + .12f * (luck - .5f);
    } else if (T < 54.5f) { // a wave through the parcel
      Parcel p = parcel_here(t->x, t->z);
      t->goes = T - .25f + .30f * (p.along / p.length - .5f) + .10f * luck;
      t->way = 6.28319f * rnd(p.id, 1, 642) + .4f * (luck - .5f);
    } else
      t->goes = T - .3f;
    if (T < 54.5f)
      t->way -= 6.28319f * floorf(t->way / 6.28319f);
  }
  if (t->comes < NEVER && t->goes > 36.8f && by_the_low_way(t->x, t->y, t->z, t->size))
    t->goes = 35.6f + 1.1f * luck, t->way = 6.28319f * luck;
  float fx = t->x - WOOD_FALLS.x, fz = t->z - WOOD_FALLS.z,
        along = fx * WOOD_FALLS_X + fz * WOOD_FALLS_Z, off = fx * WOOD_FALLS_Z - fz * WOOD_FALLS_X;
  if (along > 2 && along < 58 && fabsf(off) < 8.5f) { // struck by the old one
    t->goes = WOOD_FALLS_AT + .62f + .16f * luck,
    t->way = atan2f(WOOD_FALLS_Z, WOOD_FALLS_X) + .03f * off;
  }
  t->back = NEVER;
  t->again = there(t, 114.3f);
  if (t->kind == SPRUCE && near < 330 && luck < .5f)
    t->again = 0;
  if (t->again > .3f && t->x > -36 && t->x < 116 && t->z > -406 &&
      t->z < -334) // a tower falls here
    t->again = fmaxf(.31f, fminf(t->again, 14.5f / t->size));
  if (t->again > .3f && !on_the_way_back(t->x, t->y, t->z, t->size) && (near < 330 || luck < .6f))
    t->back = when(t, 107, 114.3f, .3f, 1, steps) - .3f + .3f * luck;
}

static Tree *plant(float x, float z, float size, int id, int kind, float near) {
  static Tree none;
  if (n_trees == MAX_TREES) // no room: the caller fills in one that is never drawn
    return &none;
  Tree *t = &trees[n_trees++];
  *t = (Tree){.x = x,
              .y = ground_at(x, z),
              .z = z,
              .size = size,
              .id = id & 4095,
              .kind = kind,
              .level = wood_level(near)};
  int luck = hash(id, 6, 641) % 1000,
      grove = (int)(clamp(noise(x / 48, z / 48, 638) * 1.5f - .25f, 0, .99f) *
                    6); // groves of one green
  t->hue = kind == BIRCH    ? (luck < 30    ? 8
                               : luck < 80  ? 6
                               : luck < 700 ? grove
                                            : luck % 6)
           : kind == SPRUCE ? HUE_SPRUCE + luck % 3
           : kind == WILLOW ? HUE_WILLOW
           : kind == OAK    ? HUE_OAK
                            : HUE_POPLAR;
  return t;
}

// Every 40 m or so an old one stands far above the rest: broad oaks, some of them dead
static int old_one(int a, int b, V *p) {
  p->x = (a + .15f + .7f * rnd(a, b, 630)) * 46, p->z = (b + .15f + .7f * rnd(a, b, 631)) * 46;
  float dx = p->x - STONE_AT.x, dz = p->z - STONE_AT.z, gx = p->x - WOOD_GLADE.x,
        gz = p->z - WOOD_GLADE.z;
  return rnd(a, b, 632) < .72f && dx * dx + dz * dz > 48 * 48 && gx * gx + gz * gz > 46 * 46 &&
         wood_brook(p->x, p->z) > 12 && river_at(p->x, p->z) > 32;
}
static int under_an_old_one(float x, float z) {
  int a = floori(x / 46), b = floori(z / 46);
  for (int j = b - 1; j <= b + 1; j++)
    for (int i = a - 1; i <= a + 1; i++) {
      V p;
      if (old_one(i, j, &p) && (p.x - x) * (p.x - x) + (p.z - z) * (p.z - z) < 8.5f * 8.5f)
        return 1;
    }
  // the one that falls stands free towards the lens
  float dx = x - WOOD_FALLS.x, dz = z - WOOD_FALLS.z, along = dx * -.62f + dz * -.78f,
        off = fabsf(dx * .78f - dz * .62f);
  return dx * dx + dz * dz < 100 || (along > 0 && along < 40 && off < 9);
}
static void old_ones(void) {
  for (int b = -40; b < 50; b++)
    for (int a = -20; a < 20; a++) {
      V p;
      if (!old_one(a, b, &p))
        continue;
      float y = ground_at(p.x, p.z), near = how_near(p.x, y, p.z, 24),
            size = 25 + 8 * rnd(a, b, 633);
      if (near > 700 || near < 30 || y > 60 ||
          (near < 45 && (in_the_way(p.x, y, p.z, size) || hides_the_sun(p.x, p.z, size))))
        continue;
      int dead = rnd(a, b, 634) < .16f;
      Tree *t = plant(p.x, p.z, dead ? size * .9f : size, hash(a, b, 635), OAK,
                      near < 60 && dead ? near : fmaxf(near, 33));
      its_times(t, near);
      if (dead)
        t->hue = BARE, t->back = NEVER, t->level = t->level > PLAIN ? PLAIN : t->level;
    }
  Tree *t = plant(WOOD_FALLS.x, WOOD_FALLS.z, 45, 777, OAK,
                  33); // the one that falls: long dead, white, far above all others
  its_times(t, 40);
  t->hue = BARE, t->goes = WOOD_FALLS_AT, t->way = atan2f(WOOD_FALLS_Z, WOOD_FALLS_X),
  t->back = NEVER;
  for (int i = 0; i < 60; i++) { // and what comes up in its light
    float along = 4 + 52 * rnd(i, 1, 636), off = 16 * (rnd(i, 2, 636) - .5f),
          x = WOOD_FALLS.x + along * WOOD_FALLS_X + off * WOOD_FALLS_Z,
          z = WOOD_FALLS.z + along * WOOD_FALLS_Z - off * WOOD_FALLS_X;
    t = plant(x, z, 4 + 5 * rnd(i, 3, 636), 1500 + i * 9, BIRCH, how_near(x, 3, z, 6));
    its_times(t, 100);
    t->comes = 25 + 1.3f * rnd(i, 4, 636), t->takes = .8f, t->hue = 3, t->back = NEVER;
    if (t->goes < 30)
      t->goes = 36;
  }
}

static void belt(float cell, float from, float to, int seed) {
  for (int b = floori(-3400 / cell); b < 4000 / cell; b++)
    for (int a = floori(-1700 / cell); a < 1700 / cell; a++) {
      float x = (a + .08f + .84f * rnd(a, b, seed)) * cell,
            z = (b + .08f + .84f * rnd(a, b, seed + 1)) * cell;
      float rough = 1 + .22f * (noise(x / 70, z / 70, 645) -
                                .5f); // so that no line shows where two belts meet
      float near = how_near(x, 6, z, 12) * rough;
      if (near < from || near >= to)
        continue;
      float off = river_at(x, z);
      if (off < 20)
        continue;
      float y = ground_at(x, z), luck = rnd(a, b, seed + 2);
      if (y > 340 + 110 * luck || ground_up(x, z).y < .70f)
        continue;
      if (y > 40)
        near = how_near(x, y, z, 12) * rough;
      // groups that stand high, hollows, glades, and bands of spruce
      float group = noise(x / 44, z / 44, 643) * .65f + noise(x / 17, z / 17, 644) * .35f,
            glade = noise(x / 38 + 9, z / 38, 639);
      if (glade > .67f && off > 34 && near > 26 && rnd(a, b, seed + 5) < .85f)
        continue;
      if (near < 420 && y < 60) { // the brook and its glade lie open; old trees keep their room
        float gx = x - WOOD_GLADE.x, gz = z - WOOD_GLADE.z;
        if (wood_brook(x, z) < 6.5f ||
            gx * gx + gz * gz < 36 * 36 * (.8f + .4f * rnd(a, b, seed + 8)) ||
            under_an_old_one(x, z))
          continue;
      }
      float band = noise((x + .6f * z) / 90, (z - .6f * x) / 260, 646);
      float dark = y < 12 ? .02f + .55f * smooth(.62f, .72f, band)
                          : lerp(.22f, .94f, smooth(10, 150, y + 90 * (band - .5f)));
      int kind = off < 33 && y < 20 && luck < .7f          ? WILLOW
                 : near > 24 && rnd(a, b, seed + 4) < dark ? SPRUCE
                                                           : BIRCH;
      float own = rnd(a, b, seed + 3), size = kind == SPRUCE   ? 20 + 11 * own
                                              : kind == WILLOW ? 8 + 4 * own
                                                               : 13.5f + 6 * own;
      if (kind != WILLOW)
        size *= lerp(.66f, 1.22f, smooth(.28f, .72f, group));
      if (near < 40 && kind == BIRCH)
        size = 22 + 7 * own;
      float dx = x - STONE_AT.x, dz = z - STONE_AT.z;
      if (dx * dx + dz * dz < 34 ||
          (near < 34 && (in_the_way(x, y, z, size) || hides_the_sun(x, z, size))))
        continue;
      Tree *t = plant(x, z, size, hash(a, b, seed), kind, near);
      its_times(t, near);
      if (t->comes >= NEVER && t->back >= NEVER && t == &trees[n_trees - 1])
        n_trees--;
    }
}

// ---- those with a beat of their own -------------------------------------------------------------
static void first_ones(
    void) { // 6.1 on, as the camera sees them then: degrees to its right, metres off, height, beat
  static const float first[][4] = {{30, 5.6f, 19, 0},  {-31, 7.5f, 20, 1}, {-9, 15, 21, 2},
                                   {39, 11, 20, 2.5f}, {-37, 14, 22, 3},   {-20, 11, 19, 3.5f},
                                   {4, 24, 23, 3.5f},  {-46, 6.5f, 20, 4}};
  for (int i = 0; i < COUNT(first); i++) {
    float T = at(6, 1) + first[i][3] * BEAT;
    V e = eye_at(13.4f);
    float a = (29 + first[i][0]) * .0174533f, x = e.x + sinf(a) * first[i][1],
          z = e.z + cosf(a) * first[i][1];
    float y = ground_at(x, z);
    if (in_the_way(x, y, z, first[i][2]))
      continue;
    Tree *t = plant(x, z, first[i][2], 100 + i * 37, BIRCH, how_near(x, y, z, first[i][2]));
    its_times(t, 0);
    t->comes = T - .75f, t->takes = RISES, t->hue = i % 6;
  }
}
// 13.3, 13.4, 14.1: three tall ones at the edge of the camp are felled, one a beat; light falls in
static void three_felled(void) {
  static const float spot[][4] = {{8, 31, 25, -1},
                                  {33, 32, 27, 1},
                                  {58, 33, 26, -1}}; // degrees from the stone, metres, height, side
  for (int i = 0; i < COUNT(spot); i++) {
    float a = spot[i][0] * .0174533f, x = STONE_AT.x + sinf(a) * spot[i][1],
          z = STONE_AT.z + cosf(a) * spot[i][1];
    Tree *t = plant(x, z, spot[i][2], 3300 + i * 23, BIRCH, how_near(x, 3, z, 20));
    its_times(t, 50);
    t->comes = 15.2f, t->takes = 1, t->hue = 3, t->back = NEVER;
    t->goes = at(13, 3 + i),
    t->way = atan2f(cosf(a) * .35f - sinf(a) * spot[i][3], sinf(a) * .35f + cosf(a) * spot[i][3]);
    t->way -= 6.28319f * floorf(t->way / 6.28319f);
  }
}
static void in_the_avenue(void) { // 44.1 on: young birches break through the street, one a beat
  for (int i = 0; i < 18; i++) {
    float x = (i & 1 ? 1 : -1) * (5 + 10 * rnd(i, 1, 648)),
          z = -800 + 19.5f * i + 8 * rnd(i, 2, 648), y = ground_at(x, z),
          size = 16 + 7 * rnd(i, 3, 648);
    if (on_the_way_back(x, y, z, size))
      continue;
    Tree *t = plant(x, z, size, 1000 + i * 41, BIRCH, how_near(x, y, z, size));
    t->comes = t->goes = NEVER, t->way = -1, t->takes = 1.2f;
    t->back = at(44, 1) + BEAT * (i * .5f), t->again = 1;
  }
  // one near the lens passes at the right when we come down; the middle is the falling tower's
  static const float tall[][4] = {{66, -490, 31, 111.875f}};
  for (int i = 0; i < COUNT(tall); i++) {
    Tree *t = plant(tall[i][0], tall[i][1], tall[i][2], 1900 + i * 31, BIRCH, 10);
    t->comes = t->goes = NEVER, t->way = -1, t->takes = 1.5f;
    t->back = tall[i][3], t->again = 1;
  }
  // 46.1 on: they break through the asphalt beside the water, larger ones at each side of the stone
  static const struct {
    float x, z, size, back;
    int kind;
  } last[] = {{80, -415, 34, 109, SPRUCE},
              {19, -392, 27, 114.35f, BIRCH},
              {-19, -398, 26, 114.45f, SPRUCE},
              {21, -372, 23, 114.6f, SPRUCE},
              {-20, -372, 25, 114.6f, BIRCH}};
  for (int i = 0; i < COUNT(last); i++) {
    Tree *t = plant(last[i].x, last[i].z, last[i].size, 2400 + i * 37, last[i].kind, 14);
    t->comes = t->goes = NEVER, t->way = -1, t->takes = .9f;
    if (t->kind == BIRCH)
      t->hue = 5;
    t->back = last[i].back, t->again = 1;
  }
  for (int i = 0; i < 8;
       i++) { // and on the two flat roofs that are still whole, a small grove each
    int east = i & 1;
    float x = (east ? 102 : -102) + 16 * (rnd(i, 4, 648) - .5f),
          z = -390 + 16 * (rnd(i, 5, 648) - .5f), roof = east ? 37 : 26,
          size = 8 + 5 * rnd(i, 6, 648);
    Tree *t = plant(x, z, size, 2100 + i * 29, BIRCH, how_near(x, roof, z, size));
    t->y = roof, t->comes = t->goes = NEVER, t->way = -1, t->takes = 1.2f;
    t->back = at(44, 2) + BEAT * i * .5f, t->again = 1;
  }
}
static void along_the_road(void) { // poplars, from the age of stone until the towers come
  for (int i = 0; i < 26; i++) {
    float z = -838 + 30 * (i / 2) + 5 * rnd(i, 1, 649),
          x = (i & 1 ? 12.5f : -12.5f) + rnd(i, 2, 649);
    if (z > -452)
      break;
    Tree *t = plant(x, z, 13 + 4 * rnd(i, 3, 649), 2000 + i * 13, POPLAR, how_near(x, 2, z, 14));
    t->comes = 43 + .16f * (i / 2) + .1f * (i & 1), t->takes = .9f, t->goes = 69 + .1f * (i / 2),
    t->way = -1, t->back = NEVER;
  }
}
static void at_the_bend(void) { // willows and alders we fly past, low over the water, T 38 to 46
  static const float spot[][3] = {{4092, -25, 11}, {4066, 25, 9},  {4034, 26, 11}, {3988, -25, 8},
                                  {3969, 26, 12},  {3938, 25, 8},  {3925, -27, 9}, {3862, 26, 11},
                                  {3846, -25, 12}, {3821, -27, 8}, {3806, 26, 12}, {3776, 27, 9}};
  for (int i = 0; i < COUNT(spot); i++) {
    V p = river_point(spot[i][0], spot[i][1]), m = sub(p, MILL_AT), b = sub(p, BRIDGE_AT);
    m.y = b.y = 0;
    if (dot(m, m) < 24 * 24 || dot(b, b) < 15 * 15)
      continue;
    int kind = i % 3 == 1 ? OAK : WILLOW;
    Tree *t = plant(p.x, p.z, spot[i][2], 3000 + i * 19, kind,
                    how_near(p.x, ground_at(p.x, p.z), p.z, spot[i][2]));
    t->comes = 14.5f + .1f * i, t->takes = 1, t->goes = 68 + i, t->way = -1, t->back = NEVER;
  }
}
static void in_the_fields(
    void) { // what fields_leave() lets stand gets broad single trees, the village its fruit trees
  now.T = 41;
  for (int b = -180; b < 260; b++)
    for (int a = -90; a < 90; a++) {
      float x = (a + .5f) * 9, z = (b + .5f) * 9, left = fields_leave(x, z);
      int fruit = left > .51f && left < .53f,
          oak = left > .79f && left < .81f && field_land(x, z) >= .5f;
      if (!fruit && !oak)
        continue;
      Tree *t = plant(x, z, (fruit ? 5.5f : 11) + 4 * rnd(a, b, 651), hash(a, b, 652), OAK,
                      how_near(x, ground_at(x, z), z, 9));
      t->comes = (fruit ? 38.5f : 36) + 3 * rnd(a, b, 653), t->takes = 1, t->way = -1,
      t->back = NEVER;
      t->goes = fruit ? village_goes(x, z) - .5f : wood_low_leaves(x, z);
      if (fruit)
        t->hue = HUE_BLOSSOM;
    }
}

// ---- in the picture -----------------------------------------------------------------------------
static void shoots_up(Standing *s, const Tree *t,
                      float since) { // near birches: a leafy sapling that rises, then sways
  if (t->kind != BIRCH || t->takes < 1.2f || t->hue < 0)
    return;
  float k = clamp(since / t->takes, 0, 1), after = since - .55f * t->takes;
  if (t->takes == RISES) { // at every moment a small but whole tree
    after = since - .93f;
    s->size *= lerp(.03f, 1, smooth(-.10f, 1.05f, since)) * smooth(0, .08f, since);
    s->grown = lerp(.76f, 1, smooth(.10f, 1.15f, since));
  } else {
    s->size *= lerp(.07f, 1, wood_spring(k));
    s->grown = lerp(now.T < 100 && t->comes < 17 ? .78f : .66f, 1, k);
  }
  if (after > 0)
    s->swing = .055f * t->size * sinf(after * 6.2f) * expf(-1.5f * after);
}
// The last storm buries a tree from below: the drift climbs its windward foot, the tree leans away
// under its load, the drift closes over it and is blown flat, as over the ruins (towers.c)
static void buried(Frame *f, const Tree *t, Standing *s, float since) {
  float climbs = smooth(-.05f, .85f, since), flat = 1 - smooth(.86f, 1.28f, since), size = s->size;
  s->load = smooth(.05f, .90f, since);
  s->way = atan2f(.809f, .588f) + .5f * (rnd(t->id, 11, 640) - .5f);
  s->tilt = .48f * smooth(.05f, .80f, since) + .95f * powf(clamp((since - .55f) / .50f, 0, 1), 2);
  V o = s->foot, w = v3(cosf(s->way), 0, sinf(s->way));
  float r = size * lerp(.22f, .74f, climbs),
        high = size * (.02f + (t->kind == SPRUCE ? .25f : .16f) * climbs) * flat;
  V c = mad(o, w, size * lerp(-.14f, .16f, climbs));
  if (since > -.05f && high > .05f && seen(f, c, r))
    lump(f, v3(c.x, t->y - 1, c.z), r, high / r, .06f, 760 + (t->id & 63), rnd(t->id, 12, 640),
         v3(0, 0, 1), 14, 8, (Part){CITY_HEAP, GRAIN_X, 4990, 0});
  s->foot.y -= size * .25f * smooth(1.0f, 1.2f, since); // under the drift by now
}
static void stand(Frame *f, const Tree *t) {
  float T = now.T, size = t->size;
  Standing s = {.foot = v3(t->x, t->y - .15f, t->z),
                .size = size,
                .kind = t->kind,
                .level = t->level,
                .id = t->id,
                .hue = t->hue < 0 ? 0 : t->hue,
                .bare = t->hue < 0};
  if (T < 100) {
    if (T < t->comes)
      return;
    s.grown = clamp((T - t->comes) / t->takes, 0, 1);
    shoots_up(&s, t, T - t->comes);
    float gone = fminf(t->goes, 84 + 2.5f * rnd(t->id, 7, 640)), k = T - gone;
    if (k > 0 &&
        t->goes ==
            WOOD_FALLS_AT) { // the old one: slowly, then with all its weight; its trunk stays
      float u = fminf(k / .95f, 1);
      s.way = t->way, s.tilt = 1.52f * u * u * u -
                               (u >= 1 ? .06f * sinf(clamp((k - .95f) / .2f, 0, 1) * 3.1416f) : 0);
      s.foot.y -= 6 * smooth(8, 9, k);
      if (k > 9)
        return;
    } else if (k > 0 &&
               t->way >= 0) { // it falls ever faster, bounces a little, and the ground takes it
      float u = fminf(k / .52f, 1);
      s.way = t->way,
      s.tilt = 1.5f * u * u - (u >= 1 ? .10f * sinf(clamp((k - .52f) / .16f, 0, 1) * 3.1416f) : 0);
      s.stump = 1.1f * (1 - smooth(1.15f, 1.4f, k)); // its white stem lies there, the stump stands
      s.limbed = smooth(.50f, .78f, k);
      s.foot.y -= size * .03f * smooth(1.0f, 1.3f, k);
      if (k > 1.4f)
        return;
    } else if (k > 0) {
      s.size *= 1 - smooth(0, .8f, k);
      if (k > .78f)
        return;
    }
  } else {
    float leaves = t->y > 20 && t->z > -410 && t->z < -370 && fabsf(t->x) < 115 ? 112.8f
                   : t->id >= 2400 && t->id < 2700 && t->y < 20 && fabsf(t->x) < 90 && t->z > -490
                       ? 115.3f
                       : 114.9f + .5f * rnd(t->id, 8, 640),
          deep = t->y > 20 ? .8f : 1.5f, k = T - t->back;
    int near =
        t->y < 20 && t->level <= COARSE && (t->kind == SPRUCE || (t->id >= 2400 && t->id < 2700));
    if (near)
      leaves = fminf(leaves, 115.3f), deep = 1.28f;
    else // all gone by then: from 116.1 on the story lingers, and one would see each of them go
      deep = fminf(deep, 116.05f - leaves);
    if (k <= 0 || T > leaves + deep || t->z > now.ice_front - 6)
      return;
    s.grown = clamp(k / (t->takes + .5f), 0, 1);
    s.winter = t->kind == SPRUCE ? 0 : smooth(0, .9f, T - 109.4f - 1.1f * rnd(t->id, 9, 640));
    if (t->kind == SPRUCE) // a small fir becomes a large one; none unfolds in the snow
      s.size *= .04f + .96f * smooth(0, 1, s.grown), s.grown = 1;
    shoots_up(&s, t, k);
    s.size *= clamp(t->again, .5f, 1);
    if (near)
      buried(f, t, &s, T - leaves);
    else // the snow rises round it, its top goes last
      s.foot.y -= s.size * smooth(leaves, leaves + deep, T);
  }
  if (seen(f, v3(t->x, t->y + size * .5f, t->z), size * (s.tilt > 0 ? 1.4f : .72f)))
    wood_draw(f, &s);
}

void wood_scenery(Frame *f) {
  Now real = now;
  n_trees = 0;
  look_ahead();
  first_ones();
  three_felled();
  in_the_avenue();
  along_the_road();
  at_the_bend();
  in_the_fields();
  old_ones();
  belt(7, 0, 200, 650);
  belt(11.5f, 200, 520, 660);
  belt(18, 520, 1300, 670);
  belt(29, 1300, 3400, 680);
  now = real;
  wood_low_scenery(f);
}
void wood_world(Frame *f) {

  if ((now.T > 11.7f && now.T < 87.5f) || (now.T > 107 && now.T < 117))
    for (int i = 0; i < n_trees; i++)
      stand(f, &trees[i]);
  wood_low_world(f);
}
V wood_floor(const Frame *f, const Spot *s, V c) { // the year on the ground: fallen leaves, snow
  (void)f;
  if (now.T < 15 || now.T > 35 || s->p.y > 520 || s->n.y < .5f)
    return c;
  float q = wood_year(s->p.x, s->p.z) + .5f * s->jn;
  if (s->dist > 30 && s->p.y < 420 && wood_at(s->p.x, s->p.z) > .4f) // hollows between the crowns
    c = mix(c, v3(.18f, .38f, .36f),
            .8f * smooth(30, 60, s->dist) * smooth(15, 15.8f, now.T) * smooth(35, 33, now.T));
  if (s->p.y < 14 && now.T < 33.5f && now.T > 15.5f) {
    V was = c;
    float there_ =
        smooth(15.5f, 16.3f, now.T) * smooth(33.5f, 32.3f, now.T); // comes and goes softly
    float off = wood_brook(s->p.x, s->p.z), wide = 1.9f + 1.1f * noise(s->p.x / 9, s->p.z / 9, 637);
    if (off < wide) { // water: the sky in it, and sparks where the sun meets a ripple
      float spark = noise(s->p.x * .8f + now.T * 1.1f, s->p.z * .8f - now.T * 1.7f, 636);
      return mix(was,
                 spark > .64f ? v3(2.4f, 2.2f, 1.8f)
                              : mul(f->sky.band[s->jn > .1f ? 2 : 4], s->tone == 2 ? 1.6f : 1.05f),
                 there_);
    }
    if (off < wide + 1.6f)
      c = s->jn > 0 ? v3(.72f, .66f, .56f) : v3(.50f, .60f, .34f);
    float gx = s->p.x - WOOD_GLADE.x, gz = s->p.z - WOOD_GLADE.z, r = gx * gx + gz * gz;
    if (r < 32 * 32 && off > wide + 1.6f)
      c = s->jn > .1f ? v3(.92f, 1.12f, .42f) : v3(.80f, 1.04f, .38f); // open to the light
    float fx = s->p.x - WOOD_FALLS.x, fz = s->p.z - WOOD_FALLS.z,
          along = fx * WOOD_FALLS_X + fz * WOOD_FALLS_Z,
          side = fabsf(fx * WOOD_FALLS_Z - fz * WOOD_FALLS_X);
    if (now.T > WOOD_FALLS_AT + .8f && along > -6 && along < 60 && side < 9) // light falls in
      c = mix(c, s->jn > 0 ? v3(.72f, .86f, .34f) : v3(.60f, .78f, .30f),
              smooth(.8f, 1.3f, now.T - WOOD_FALLS_AT));
    c = mix(was, c, there_);
  }
  if (q > 1.4f && q < 2.4f && s->p.y < 40)
    return s->jn > 0 ? v3(.88f, .58f, .22f) : v3(.72f, .40f, .22f);
  return q >= 2.4f && q < 4.4f ? v3(.94f, .95f, 1) : c;
}
