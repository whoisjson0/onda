// town_river.c: sails on the river from bar 25, the water meadow with its reeds, herons.
#include "town.h"
#include "build.h"
#include "land.h"
#include "steam.h"
#include "land.h"

static const V UP = {0, 1, 0};

// ---- water meadow between river and old road, mirroring the low sun at T 63 to 68 ---------------
float town_mere(float x, float z) {
  float ax = x - 142, az = z + 412 + .12f * ax, bx = x - 142, bz = z + 510 - .06f * bx,
        cx = x - 186, cz = z + 462;
  float a = 1 - sqrtf(ax * ax / (104 * 104.f) + az * az / (35 * 35.f)),
        b = 1 - sqrtf(bx * bx / (116 * 116.f) + bz * bz / (36 * 36.f)),
        c = 1 - sqrtf(cx * cx / (74 * 74.f) + cz * cz / (46 * 46.f));
  float dx_ = x - 136, dz_ = z + 578,
        d = 1 - sqrtf(dx_ * dx_ / (112 * 112.f) + dz_ * dz_ / (38 * 38.f));
  float ex = x - 162, ez = z + 654, e = 1 - sqrtf(ex * ex / (80 * 80.f) + ez * ez / (34 * 34.f));
  float m = fmaxf(fmaxf(fmaxf(a, d), fmaxf(b, c)), e);
  if (m < -.5f)
    return m;
  m = fminf(m, .5f) + .55f * (noise(x / 27, z / 15, 81) - .5f) +
      .18f * (noise(x / 8, z / 5, 82) - .5f);
  // clear of the stone, the road and the river's bank
  float dx = x, dz = z + 420, r = sqrtf(dx * dx + dz * dz);
  m = fminf(m, .03f * (r - 46));
  dx = x - TOWN_NEAR_MILL_X, dz = z - TOWN_NEAR_MILL_Z; // the windmill stands on a small island
  m = fminf(m, .03f * (sqrtf(dx * dx + dz * dz) - 13));
  return fminf(m, .05f * (river_at(x, z) - 27));
}

#define SLAG_COMES 66.5f // as YARD_COMES in works.c
typedef struct { V p; float h, lean, born; int id; } Reed;
enum { MAX_REEDS = 3600 };
static Reed reeds[MAX_REEDS];
static int n_reeds;

static void plan_reeds(void) {
  n_reeds = 0;
  for (int a = 0; a < 104; a++) // round the water of the meadow
    for (int b = 0; b < 164; b++) {
      int id = a * 200 + b;
      float x = 22 + 2.3f * (a + rnd(id, 1, 83)), z = -696 + 2.1f * (b + rnd(id, 2, 83)),
            m = town_mere(x, z);
      // the stone is seen from the water at T 65
      if (m > .05f || m < -.10f || (x < 120 && fabsf(z + 420 + .24f * x) < 9) ||
          rnd(id, 3, 83) > .42f * smooth(.28f, .6f, noise(x / 19, z / 19, 84)) + .06f ||
          n_reeds == MAX_REEDS)
        continue;
      reeds[n_reeds++] = (Reed){v3(x, ground_at(x, z) - .1f, z), 1.7f + 1.5f * rnd(id, 4, 83),
          rnd(id, 5, 83) - .5f, MERE_COMES, id};
    }
  for (int i = 0; i < 1500 && n_reeds < MAX_REEDS; i++) { // and along the river below the town
    float at_ = 4215 + 420 * rnd(i, 1, 85), side = rnd(i, 2, 85) < .6f ? -1 : 1;
    if (noise(at_ / 17, side, 86) < .45f)
      continue;
    V p = river_point(at_, side * (16.5f + 3.5f * rnd(i, 3, 85)));
    p.y = fmaxf(ground_at(p.x, p.z), water_level(p.z) - .2f);
    reeds[n_reeds++] = (Reed){p, 1.8f + 1.4f * rnd(i, 4, 85), rnd(i, 5, 85) - .5f,
        at(19, 1) + 5 * rnd(i, 6, 85), 30000 + i};
  }
}

static void draw_reeds(Frame *f) {
  float T = now.T;
  if (T < at(19, 1) || T > 86)
    return;
  for (int i = 0; i < n_reeds; i++) {
    const Reed *r = &reeds[i];
    int mere = r->id < 30000;
    float up =
        mere ? T > MERE_COMES && T < MERE_GOES + 1 ? 1 - smooth(MERE_GOES - 1, MERE_GOES + 1, T) : 0
             : life(r->born, .4f, 84, 2);
    if (up <= 0 || !seen(f, r->p, 4))
      continue;
    // under the ironworks
    if (mere && T > SLAG_COMES && T > earth_comes(r->p.x, r->p.z) && steam_yard(r->p.x, r->p.z))
      continue;
    V d = sub(r->p, f->cam.o);
    float far = len(d), sway = .16f * sinf(now.wind * 1.9f + r->p.x * .21f + r->p.z * .13f),
          thick = fmaxf(.075f, far * .00045f);
    if (far > 420)
      continue;
    V side = norm(cross(UP, d));
    int blades = far < 170 ? 6 : 4;
    for (int k = 0; k < blades; k++) {
      float t = (k + .5f) / blades - .5f, h = r->h * up * (.65f + .5f * rnd(r->id, k, 87));
      V o = add(r->p, add(mul(side, t * 1.7f), v3(.5f * (rnd(r->id, k, 88) - .5f), 0, 0))),
        tip = add(o, add(mul(side, t * .8f + (r->lean + sway) * h * .3f), mul(UP, h)));
      Part p = part(TOWN_REED, GRAIN_Y, (r->id * 4 + k) & 4095);
      V n = v3(.3f, .94f, .1f);
      tri(f, mad(o, side, -thick), mad(o, side, thick), tip, n, n, n, v3(0, 0, 0), v3(0, 0, 0),
          v3(0, 1, 0), p);
      if (k % 3 == 1) { // a bulrush
        V a = mad(o, sub(tip, o), .78f), b = mad(o, sub(tip, o), 1.04f),
          w = mul(side, thick * 1.7f);
        face(f, sub(a, w), add(a, w), add(b, w), sub(b, w), n, 0, 0, 2, 2, 0, p);
      }
    }
  }
}

// ---- boats --------------------------------------------------------------------------------
enum { SQUARE, SPRIT, LATEEN, OARS, EMPTY };
enum { STATIONS = 8 };

// a, b below, d above a; hangs from d c, blown to belly
static void cloth(Frame *f, V a, V b, V c, V d, V belly, float open, int id) {
  enum { NX = 5, NY = 6 };
  V p[NY + 1][NX + 1], n[NY + 1][NX + 1];
  for (int j = 0; j <= NY; j++)
    for (int i = 0; i <= NX; i++) {
      float u = (float)i / NX, v = 1 - (1 - (float)j / NY) * open,
            full =
                sinf(3.1416f * u) * sinf(3.1416f * clamp(.12f + .80f * (1 - (float)j / NY), 0, 1));
      p[j][i] = mad(mix(mix(a, b, u), mix(d, c, u), v), belly, full * open);
    }
  for (int j = 0; j <= NY; j++)
    for (int i = 0; i <= NX; i++) {
      V x = sub(p[j][i < NX ? i + 1 : i], p[j][i > 0 ? i - 1 : i]),
        y = sub(p[j < NY ? j + 1 : j][i], p[j > 0 ? j - 1 : j][i]);
      n[j][i] = norm(cross(x, y));
    }
  Part s = part(TOWN_SAIL, GRAIN_Y, id);
  for (int j = 0; j < NY; j++)
    for (int i = 0; i < NX; i++) {
      V l0 = v3((float)i / NX, (float)j / NY, id), l1 = v3((i + 1.f) / NX, (float)j / NY, id),
        l2 = v3((i + 1.f) / NX, (j + 1.f) / NY, id), l3 = v3((float)i / NX, (j + 1.f) / NY, id);
      tri(f, p[j][i], p[j][i + 1], p[j + 1][i + 1], n[j][i], n[j][i + 1], n[j + 1][i + 1], l0, l1,
          l2, s);
      tri(f, p[j][i], p[j + 1][i + 1], p[j + 1][i], n[j][i], n[j + 1][i + 1], n[j + 1][i], l0, l2,
          l3, s);
    }
}

// size 1: a barge of 22 m
void town_boat(Frame *f, V o, V ahead, float size, int rig, float open, int id) {
  static const float wide[STATIONS] = {.62f, .86f, .97f, 1, 1, .92f, .62f, .06f},
                     high[STATIONS] = {2.5f, 1.9f, 1.55f, 1.4f, 1.4f, 1.6f, 2.2f, 3.3f};
  V d = ahead, s = beside(d);
  float S = size, beam_ = 2.7f * S, L = 22 * S;
  Part hull = part(TOWN_HULL, GRAIN_X, id * 4), deck = part(TOWN_HULL, GRAIN_X, id * 4 + 1),
       spar = part(TOWN_HULL, GRAIN_Y, id * 4 + 2), strip = part(TOWN_HULL, GRAIN_X, id * 4 + 3);
  V up[2][STATIONS], low[2][STATIONS], band[2][STATIONS];
  for (int i = 0; i < STATIONS; i++) {
    float t = i / (STATIONS - 1.f) - .5f, y = high[i] * S;
    V m = mad(o, d, t * L);
    for (int e = 0; e < 2; e++) {
      float k = (e ? 1 : -1) * beam_ * wide[i];
      up[e][i] = add(mad(m, s, k), mul(UP, y));
      band[e][i] = add(mad(m, s, k * .985f), mul(UP, y - .38f * S));
      low[e][i] = add(mad(mad(m, d, -.05f * L * t), s, k * .72f), mul(UP, -.5f * S));
    }
  }
  for (int i = 0; i + 1 < STATIONS; i++)
    for (int e = 0; e < 2; e++) {
      V n = norm(cross(sub(up[e][i + 1], up[e][i]), sub(low[e][i], up[e][i])));
      if (dot(n, mul(s, e ? 1.f : -1.f)) < 0)
        n = mul(n, -1);
      quad(f, up[e][i], up[e][i + 1], band[e][i + 1], band[e][i], n, strip);
      quad(f, band[e][i], band[e][i + 1], low[e][i + 1], low[e][i], n, hull);
      if (e == 0) {
        V sink = v3(0, -.45f * S, 0);
        quad(f, add(up[0][i], sink), add(up[0][i + 1], sink), add(up[1][i + 1], sink),
            add(up[1][i], sink), UP, deck);
      }
    }
  quad(f, up[0][0], up[1][0], low[1][0], low[0][0], mul(d, -1), hull);
  // rudder
  beam(f, add(mad(o, d, -.5f * L - .5f * S), mul(UP, 2.4f * S)),
      add(mad(o, d, -.5f * L - .7f * S), mul(UP, -.4f * S)), .45f * S, hull);
  V Z = mul(UP, 1);
  if (S > .6f) { // cabin and cargo
    V c = add(mad(o, d, -.30f * L), mul(UP, 1.2f * S));
    house(f, c, mul(d, 2.3f * S), mul(s, 1.7f * S), 1.5f * S, .8f * S, id, deck, hull);
    if (id % 3 == 0)
      for (int k = 0; k < 6; k++)
        barrel(f,
            add(mad(mad(o, d, (-2.6f + 1.4f * (k / 2)) * S), s, (k & 1 ? .8f : -.8f) * S),
                mul(UP, 1.f * S)),
            add(mad(mad(o, d, (-2.6f + 1.4f * (k / 2)) * S), s, (k & 1 ? .8f : -.8f) * S),
                mul(UP, 2.5f * S)),
            .6f * S, .6f * S, 7, 1, 0, deck);
    else // hay or sacks under a cloth
      lump(f, add(mad(o, d, -1.3f * S), mul(UP, 1.5f * S)), 2.1f * S, .62f, .25f, id, 0, UP, 9, 6,
          part(TOWN_CLOTH, GRAIN_X, 40 + (id % 3 == 1 ? 3 : 4)));
  }
  if (rig == EMPTY)
    return;
  if (rig == OARS) {
    float beat = sinf(now.T * 3 + id);
    for (int e = -1; e <= 1; e += 2)
      beam(f, add(mad(o, s, beam_ * .9f * e), mul(UP, 1.2f * S)),
          add(mad(mad(o, s, beam_ * 2.6f * e), d, 2.2f * beat * S),
              mul(UP, (-.1f + .5f * fmaxf(0, cosf(now.T * 3 + id))) * S)),
          .16f * S, spar);
    V man = add(mad(o, d, -1.2f * S), mul(UP, .8f * S));
    beam(f, man, add(mad(man, d, .5f * beat * S), mul(UP, 2.2f * S)), .9f * S, hull);
    return;
  }
  float tall = (rig == SQUARE ? 16 : rig == SPRIT ? 14.5f : 12) * S;
  V foot = add(mad(o, d, (rig == SQUARE ? .08f : .20f) * L), mul(Z, 1 * S)),
    top = mad(foot, UP, tall);
  barrel(f, foot, top, .28f * S, .15f * S, 6, 1, 0, spar);
  const V rope = v3(.20f, .14f, .24f);
  const Pen thin = {.min = .7f};
  line(f, top, up[0][7], .06f * S, rope, thin);
  line(f, mad(foot, UP, tall * .92f), up[0][1], .06f * S, rope, thin);
  line(f, mad(foot, UP, tall * .92f), up[1][1], .06f * S, rope, thin);
  // a pennant at the top
  float w0 = .5f * sinf(now.wind * 4 + id), w1 = sinf(now.wind * 4 + id - 1.2f);
  V p0 = mad(top, UP, 1.0f * S), p1 = add(p0, add(mul(d, 1.6f * S), mul(s, w0 * .5f * S))),
    p2 = add(p0, add(mul(d, 3.4f * S), mul(s, w1 * .7f * S)));
  V n = s, drop = v3(0, -.8f * S, 0);
  face(f, mad(top, UP, 0), add(p1, drop), p1, p0, n, 0, 1, 0, 1, 41, part(TOWN_CLOTH, GRAIN_X, 41));
  tri(f, add(p1, drop), p2, p1, n, n, n, v3(0, 0, 41), v3(1, 0, 41), v3(0, 1, 41),
      part(TOWN_CLOTH, GRAIN_X, 41));
  if (rig == SQUARE) {
    V y = norm(add(s, mul(d, .42f))), a = mad(mad(foot, UP, tall * .90f), d, .35f * S);
    beam(f, mad(a, y, -5.4f * S), mad(a, y, 5.4f * S), .26f * S, spar);
    if (open > .02f)
      cloth(f, add(mad(a, y, -5.6f * S), mul(UP, -10.6f * S)),
          add(mad(a, y, 5.6f * S), mul(UP, -10.6f * S)), mad(a, y, 5.1f * S), mad(a, y, -5.1f * S),
          mul(norm(sub(d, mul(s, .42f))), 2.6f * S), open, id);
  // a four-cornered sail behind the mast, held out by a slanting spar; a jib before it
  } else if (rig == SPRIT) {
    V aft = norm(add(mul(d, -1), mul(s, .55f))), tack = mad(foot, UP, 1.6f * S),
      throat = mad(foot, UP, 10.4f * S), clew = add(mad(foot, aft, 8.6f * S), mul(UP, 2.0f * S)),
      peak = add(mad(foot, aft, 7.6f * S), mul(UP, 14.6f * S));
    beam(f, mad(foot, UP, 2.2f * S),
        mad(mad(foot, UP, 2.2f * S), sub(peak, mad(foot, UP, 2.2f * S)), .3f + .72f * open),
        .2f * S, spar);
    if (open > .02f) {
      V blow = mul(norm(cross(aft, UP)), 1.5f * S);
      cloth(f, tack, clew, peak, throat, blow, open, id);
      V bow = mad(up[0][7], UP, .2f * S), hang = mad(foot, UP, tall * .95f),
        foot_ = add(mad(foot, d, .6f * S), v3(0, 1.4f * S, 0));
      cloth(f, mad(foot_, bow, 0), add(bow, v3(0, .1f, 0)), hang, hang, mul(blow, .5f), open, id);
    }
  } else { // lateen: one long slanting yard with a pointed sail
    V aft = norm(add(mul(d, -1), mul(s, .5f))),
      low_ = add(mad(foot, aft, -3.6f * S), mul(UP, 2.4f * S)),
      peak = add(mad(foot, aft, 5.2f * S), mul(UP, 15.5f * S));
    beam(f, low_, peak, .2f * S, spar);
    if (open > .02f)
      cloth(f, low_, add(mad(foot, aft, 7.5f * S), mul(UP, 1.9f * S)), peak, mix(low_, peak, .25f),
          mul(norm(cross(aft, UP)), 1.4f * S), open, id);
  }
}

typedef struct { float along, side, born, speed, size; int rig, id; } Sailing; // along at T 62
// the first eight unfold one a beat, each the nearest to us at its moment
static const Sailing fleet[TOWN_SHIPS] = {
    {4144, 5, 60.f, 2, 1.10f, SPRIT, 2},      {4179, -5, 60.625f, 2, 1.12f, SQUARE, 5},
     {4208, 6, 61.25f, 2, 1.15f, SPRIT, 6},
    {4237, -6, 61.875f, 2, 1.15f, SQUARE, 10}, {4264, 5, 62.5f, 2, 1.22f, SQUARE, 8},
     {4284, -7, 63.125f, 2, 1.15f, SPRIT, 12},
    {4304, 7, 63.75f, 2, 1.2f, SQUARE, 15},   {4322, -6, 64.375f, 2, 1.0f, SPRIT, 17},
     {4026, 4, 58.f, 1.8f, 1, SQUARE, 9},
    {4066, -5, 58.f, 1.8f, .95f, SPRIT, 0},   {4104, 6, 58.f, 1.8f, 1, LATEEN, 4},
     {4004, -8, 59.f, 1.2f, .42f, OARS, 18},
    {4124, 10, 59.f, 1.0f, .42f, OARS, 19},   {4196, -11, 59.f, -1.2f, .42f, OARS, 11},
     {4440, 5, 62.f, 2, 1, SPRIT, 13},
    {4530, -5, 62.f, 2, 1, SQUARE, 14},       {4620, 4, 62.f, 2, 1, SPRIT, 16}};
// on the meadow's water; way: degrees from north
static const struct { float x, z, way, born, speed, size; int rig, id; } punts[] = {
    {118, -404, 250, 62.5f, 1.1f, .72f, LATEEN, 21},
     {168, -424, 100, 63.125f, .9f, .62f, LATEEN, 22}, {88, -398, 80, 59, .6f, .42f, OARS, 23},
    {150, -505, 255, 64.375f, 1.f, .74f, LATEEN, 24}, {124, -520, 60, 65, .9f, .62f, LATEEN, 25},
     {186, -512, 200, 59, .5f, .42f, OARS, 26},
    {132, -486, 300, 59, .5f, .42f, OARS, 27},  {170, -548, 215, 63.75f, 1.3f, .80f, SPRIT, 30},
     {122, -396, 160, 63.125f, .8f, .74f, LATEEN, 35},
    {128, -566, 235, 65, 1.2f, .80f, SPRIT, 31}};

TownShip town_ship(int i) {
  const Sailing *b = &fleet[i];
  float a = b->along + (now.T - 62) * b->speed;
  V o = river_point(a, b->side), d = sub(river_point(a + 5, b->side), river_point(a - 5, b->side));
  d.y = 0;
  return (TownShip){o, norm(d), b->size, b->speed, b->rig == OARS ? 0 : life(b->born, .95f, 84, 2),
      b->rig, b->id, b->rig == OARS ? -1 : b->id % 5};
}

// two light strokes behind it, and a short one at the bow
static void wake(Frame *f, V o, V d, float size, float speed) {
  V s = beside(d), c = mix(f->sky.band[0], v3(1, .97f, .90f), .55f), y = v3(0, .12f, 0);
  if (speed < 0)
    d = mul(d, -1);
  Pen p = {.min = .8f, .fade = .45f, .taper = 1};
  for (int e = -1; e <= 1; e += 2) {
    line(f, add(add(mad(o, d, 9 * size), mul(s, 2.2f * e * size)), y),
        add(add(mad(o, d, -23 * size), mul(s, 5.6f * e * size)), y), .34f * size, c, p);
    line(f, add(add(mad(o, d, -8 * size), mul(s, 1.9f * e * size)), y),
        add(add(mad(o, d, -17 * size), mul(s, 2.7f * e * size)), y), .26f * size, c, p);
  }
}

static void draw_boats(Frame *f) {
  float T = now.T;
  if (T < at(22, 1) || T > 88)
    return;
  for (int i = 0; i < TOWN_SHIPS; i++) {
    float up = life(at(22, 1) + (i % 8) * BEAT, .8f, 86, 1.6f);
    if (up <= 0)
      continue;
    TownShip b = town_ship(i);
    V o = b.at;
    if (!seen(f, o, 30))
      continue;
    o.y += .10f * sinf(now.wind * 1.7f + i) - 2.6f * (1 - up);
    town_boat(f, o, b.ahead, b.size, b.rig, b.open, b.id);
    if (up > .9f)
      wake(f, v3(o.x, water_level(o.z), o.z), b.ahead, b.size, b.speed);
  }
  if (T > MERE_COMES && T < MERE_GOES)
    for (int i = 0; i < COUNT(punts); i++) {
      V d = v3(sinf(punts[i].way * .0174533f), 0, cosf(punts[i].way * .0174533f)),
        o = mad(v3(punts[i].x, 0, punts[i].z), d, (T - 65) * punts[i].speed);
      if (!seen(f, o, 20))
        continue;
      o.y = ground_at(o.x, o.z) + .05f + .05f * sinf(now.wind * 1.9f + i);
      town_boat(f, o, d, punts[i].size, punts[i].rig, rise(punts[i].born, .8f), punts[i].id);
      wake(f, o, d, punts[i].size * .8f, 1);
    }
}

// ---- herons: three stand in the reeds, five fly low over the water ------------------------------
static void draw_herons(Frame *f) {
  float T = now.T;
  if (T < 60 || T > 70)
    return;
  const V dark = v3(.24f, .18f, .32f);
  for (int i = 0; i < 5; i++) {
    float u = T - 62.4f - .33f * i;
    V o = v3(226 - 15 * u + 6 * (i & 1), 11 + 1.2f * i + .5f * sinf(T + i), -386 - 14 * u - 7 * i),
      d = v3(-.73f, 0, -.68f), s = beside(d);
    float flap = sinf(T * 7.5f + i * 1.7f);
    if (!seen(f, o, 4))
      continue;
    Pen p = {.min = 1.1f, .taper = 1};
    for (int e = -1; e <= 1; e += 2) {
      V m = add(o, add(mul(s, 1.0f * e), mul(UP, .55f * flap + .25f)));
      line(f, o, m, .30f, dark, p);
      line(f, m, add(m, add(mul(s, 1.1f * e), add(mul(UP, .4f * flap - .35f), mul(d, -.5f)))), .24f,
          dark, p);
    }
    line(f, mad(o, d, .9f), mad(o, d, -1.4f), .26f, dark, p);
  }
  static const float stand[][2] = {{196, -418}, {202, -424}, {176, -468}, {214, -500}};
  for (int i = 0; i < COUNT(stand); i++) {
    V o = v3(stand[i][0], ground_at(stand[i][0], stand[i][1]), stand[i][1]);
    line(f, o, mad(o, UP, .9f), .10f, dark, (Pen){.min = .8f});
    line(f, add(o, v3(-.5f, .9f, .2f)), add(o, v3(.35f, 1.25f, -.1f)), .42f, v3(.42f, .38f, .56f),
        (Pen){.min = 1.2f, .taper = 1});
    line(f, add(o, v3(.3f, 1.2f, -.1f)), add(o, v3(.5f, 2.0f, -.1f)), .13f, v3(.80f, .72f, .78f),
        (Pen){.min = .8f});
  }
}

// ---- the water of the meadow --------------------------------------------------------------
enum { PATCHES = 16000 };
#define PATCH 3.f
static V patches[PATCHES]; // the middles of its squares; y: half their width, finer at the shore
static int n_patches;
static void plan_water(void) {
  n_patches = 0;
  for (float x = 4; x < 262; x += PATCH)
    for (float z = -700; z < -350; z += PATCH) {
      float h = PATCH / 2, a = town_mere(x - h, z - h), b = town_mere(x + h, z - h),
            c = town_mere(x - h, z + h), d = town_mere(x + h, z + h);
      if (fminf(fminf(a, b), fminf(c, d)) > 0) {
        if (n_patches < PATCHES)
          patches[n_patches++] = v3(x, h, z);
      } else if (fmaxf(fmaxf(a, b), fmaxf(c, d)) > -.02f)
        for (int k = 0; k < 9; k++) {
          float px = x + (k % 3 - 1) * PATCH / 3, pz = z + (k / 3 - 1) * PATCH / 3;
          if (town_mere(px, pz) > -.006f && n_patches < PATCHES)
            patches[n_patches++] = v3(px, PATCH / 6, pz);
        }
    }
}
static V wet(float x, float z) { return v3(x, ground_at(x, z) + .16f, z); }
static void water_scenery(Frame *f) { (void)f; plan_water(); }
static void draw_water(Frame *f) {
  if (now.T < MERE_COMES || now.T > MERE_GOES)
    return;
  for (int i = 0; i < n_patches; i++) {
    float x = patches[i].x, z = patches[i].z, h = patches[i].y;
    if (seen(f, v3(x, 2, z), 3))
      quad(f, wet(x - h, z - h), wet(x + h, z - h), wet(x + h, z + h), wet(x - h, z + h), UP,
          part(TOWN_WATER, GRAIN_X, 0));
  }
}

// The evening sky upside down: violet where the hills stand in it, blue where one looks down
// steeply, and one road of gold under the sun, wider and more broken the nearer it comes.
static V trodden(float x, float z) { // brown earth, and the ruts of the carts that brought it
  float in = -.8208f * (x - 132) + .5712f * (z + 676) + 5 * (noise(x / 21, z / 21, 98) - .5f),
        off = fabsf(in - 9 * floorf(in / 9) - 4.5f);
  return fabsf(off - .8f) < .22f         ? v3(.30f, .22f, .22f)
         : noise(x / 7, z / 4, 99) > .5f ? v3(.58f, .43f, .30f)
                                         : v3(.49f, .36f, .28f);
}
V town_paint_water(const Frame *f, Spot *s) {
  float depth = town_mere(s->p.x, s->p.z), x = s->p.x, z = s->p.z;
  // the bank of slag runs out into the water in tongues, round the yard of the ironworks
  if (now.T > SLAG_COMES && x > 80 && z < -570) {
    float grown = smooth(0, 1, now.T - SLAG_COMES),
          r = (1 + 15 * noise(x / 7, z / 7, 93) * noise(x / 19, z / 19, 94)) * grown;
    int in = steam_yard(x, z);
    for (int k = 0; k < 8 && !in; k++)
      in = steam_yard(x + r * cosf(.7854f * k), z + r * sinf(.7854f * k)) ||
           steam_yard(x + .5f * r * cosf(.7854f * k + .39f), z + .5f * r * sinf(.7854f * k + .39f));
    // metres behind the foot of the thrown bank (land.c)
    float behind = in ? 110 * (now.T - earth_comes(x, z)) : -99;
    if (behind > 0)
      depth = -1;
    // it pushes a pale rim of ripples before it
    else if (behind > -7 && depth > 0 &&
             noise(behind / 2.1f, x / 9 + z / 9, 97) + .25f * s->jn > .5f)
      return mulv(v3(.96f, .86f, .90f), mix(f->lit[1], v3(1, 1, 1), .5f));
  }
  // the brick rows are built along the old road: the meadow there is drained first, from the west
  if (now.T > 67.2f && z < -430) {
    float shore = 18 + 88 * smooth(67.2f, 68.3f, now.T) + 22 * (noise(x / 11, z / 11, 71) - .5f) -
                  .8f * fmaxf(0, z + 450);
    if (x < shore) {
      Spot q = *s;
      q.tone = 1;
      return coat(f, &q,
          mul(x > shore - 5                    ? v3(.50f, .40f, .38f)
              : noise(x / 14, z / 8, 72) > .5f ? v3(.80f, .62f, .34f)
                                               : v3(.56f, .60f, .30f),
              1 + .16f * s->jn));
    }
  }
  if (depth <= 0) { // the last hand's breadth of its mesh is mud
    Spot q = *s;
    q.tone = 1;
    return coat(f, &q,
        mul(depth == -1 ? trodden(x, z) : v3(.44f, .36f, .36f),
            .92f + .2f * noise(x / 2.5f, z / 2.5f, 95) + .12f * s->jn));
  }
  V to = norm(sub(s->p, f->cam.o));
  float ripple = noise(s->p.x / 3.1f, s->p.z / 1.3f + now.T * .7f, 91) - .5f,
        down = asinf(clamp(-to.y, 0, 1));
  float off = atan2f(to.x, to.z) - atan2f(f->sun.x, f->sun.z), az = off;
  off -= 6.2831853f * floorf(off / 6.2831853f + .5f);
  float up = down + .06f * ripple + .06f * s->jn;
  float hills =
      .02f + .10f * smooth(.10f, .32f, fabsf(off)) + .04f * (noise(az * 14 + 40, 3, 92) - .5f);
  V sky_ = up < .10f   ? f->sky.band[1]
           : up < .16f ? f->sky.band[3]
           : up < .27f ? f->sky.band[4]
           : up < .38f ? f->sky.band[5]
                       : f->sky.band[6];
  V c = mix(sky_, mulv(v3(.30f, .50f, .86f), f->lit[1]), lerp(.10f, .55f, smooth(.12f, .45f, up)));
  if (up < hills)
    c = mulv(v3(.62f, .46f, .92f), f->lit[1]);
  if (depth < .045f && ripple > -.1f) // the bank stands in it
    c = mulv(v3(.46f, .40f, .62f), f->lit[1]);
  float road = .040f + .05f * smooth(.05f, .30f, down) + .30f * fmaxf(0, ripple + .28f * s->jn);
  float core = fabsf(off) / road;
  if (core < 1)
    c = core < .5f ? v3(1, .96f, .74f) : v3(1, .80f, .36f);
  s->glow = core < 1;
  return v3(clamp(c.x, 0, 1), clamp(c.y, 0, 1), clamp(c.z, 0, 1));
}

// lumps tipped over the edge of the ironworks' yard into the water
static void draw_slag(Frame *f) {
  float T = now.T;
  if (T < SLAG_COMES || T > MERE_GOES || !seen(f, v3(145, 0, -655), 110))
    return;
  const V a = {.5712f, 0, .8208f}, in = {-.8208f, 0, .5712f}, heart = {132, 0, -676};
  for (int i = 0; i < 150; i++) {
    int side = i % 3; // the two ends of the yard, and its back
    float t = rnd(i, 1, 96), off = 1 + 6 * rnd(i, 2, 96) * rnd(i, 3, 96), up;
    V p = side == 0   ? add(mad(heart, a, 95 + off), mul(in, -40 + 84 * t))
          : side == 1 ? add(mad(heart, a, -71 - off), mul(in, -40 + 84 * t))
                      : add(mad(heart, a, -70 + 166 * t), mul(in, 43 + off));
    up = rise(earth_comes(p.x, p.z) + .05f + .2f * rnd(i, 4, 96), .3f);
    if (up <= 0 || steam_yard(p.x, p.z) || town_mere(p.x, p.z) < -.02f || !seen(f, p, 4))
      continue;
    float r = (.8f + 1.9f * rnd(i, 5, 96)) * (1.2f - .12f * off);
    p.y = ground_at(p.x, p.z) + .1f;
    lump(f, p, r * up, .7f, .6f, i, i, UP, 7, 4, part(STEAM_RUBBLE, GRAIN_Y, 200 + i % 9));
  }
}

void town_river_scenery(Frame *f) {
  plan_reeds();
  water_scenery(f);
}
void town_river_world(Frame *f) {
  draw_water(f);
  draw_slag(f);
  draw_reeds(f);
  draw_boats(f);
  draw_herons(f);
}

// ---- colours -------------------------------------------------------------------------------
V town_paint_hull(const Frame *f, Spot *s) {
  static const V paint_[5] = {{.34f, .24f, .28f}, {.46f, .24f, .22f}, {.26f, .32f, .42f},
      {.40f, .30f, .24f}, {.28f, .36f, .34f}};
  int kind = s->id & 3, k = s->id >> 2;
  V c = kind == 1   ? v3(.76f, .56f, .38f)
        : kind == 2 ? v3(.52f, .36f, .28f)
        : kind == 3 ? (k % 3 == 0      ? v3(.90f, .74f, .40f)
                          : k % 3 == 1 ? v3(.84f, .36f, .26f)
                                       : v3(.88f, .84f, .74f))
                    : paint_[k % 5];
  return coat(f, s, mul(c, 1 + .12f * s->jn));
}
V town_paint_sail(const Frame *f, Spot *s) {
  static const V dye[5] = {{.99f, .94f, .80f}, {.95f, .25f, .16f}, {.99f, .74f, .28f},
      {.99f, .94f, .82f}, {.74f, .32f, .24f}};
  int k = (int)(s->local.z + .5f), kind = k % 5; // cream, red, ochre, striped, rust
  float u = s->local.x, v = s->local.y;
  V c = dye[kind];
  if (kind == 3 && (floori(u * 6) & 1))
    c = dye[1];
  if (kind == 0 && k % 10 == 0 && fabsf(v - .55f) < .11f)
    c = v3(.24f, .42f, .66f);
  float seam = fabsf(u * 6 - floorf(u * 6 + .5f));
  if (seam < .06f)
    c = mul(c, .86f);
  c = mul(c, .95f + .10f * rnd(k, floori(u * 6), 89) + .06f * s->jn);
  // the sun falls through the cloth when it stands behind it
  V to = norm(sub(s->p, f->cam.o));
  float behind = smooth(.2f, .9f, dot(to, f->sun)) * (now.T < 79 ? 1 : 0);
  if (s->tone > 0 && behind > .1f) {
    Spot q = *s;
    q.tone = 0;
    return mix(coat(f, s, c), coat(f, &q, c), .92f * behind);
  }
  return coat(f, s, c);
}
V town_paint_reed(const Frame *f, Spot *s) {
  V c = s->local.y > 1.5f ? v3(.44f, .28f, .22f)
                          : mix(v3(.34f, .44f, .26f), v3(.84f, .74f, .40f),
                                clamp(s->local.y * .9f + .35f * (rnd(s->id, 1, 90) - .5f), 0, 1));
  return coat(f, s, c);
}
