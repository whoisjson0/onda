// land.c: the ground's mesh, its colours, the river. The shape itself is ground_at() in valley.c.
#include "land.h"
#include "build.h"
#include "fields.h"
#include "castle.h"
#include "city.h"
#include "folk.h"
#include "minster.h"
#include "sky.h"
#include "steam.h"
#include "town.h"
#include "wood.h"

// ---- mesh: squares of 16 by 16 cells, halved where the camera comes near ------------------------
enum { N = 16 };
#define FINEST 1.f

static V on_sheet(V p, float sn, float cs) {
  return v3(p.x * cs - p.z * sn, p.y * .8f - (p.x * sn + p.z * cs) * .6f, 0);
}

// Round the stone the strokes run one way over all the low waves: else they turn at every crest.
static V smoothed(V p) {
  float r = sqrtf(p.x * p.x + (p.z + 420) * (p.z + 420));
  return v3(p.x, p.y * smooth(150, 280, r + fmaxf(0, 3 * (p.z + 270))), p.z);
}

// On steep slopes strokes run downhill: such pieces lie on a sheet of their own, across and up.
static void surface_piece(Frame *f, V a, V b, V c, V na, V nb, V nc) {
  V mid = mul(add(a, add(b, c)), 1 / 3.f), n = norm(add(na, add(nb, nc)));
  int on_rock = fabsf(mid.x) < 130 && fabsf(mid.z) < 115 && n.y < .8f;
  if (!on_rock && (n.y > .90f || mid.y < 40 || fabsf(mid.x) < 330 * (mid.z < 3000))) {
    tri(f, a, b, c, na, nb, nc, smoothed(a), smoothed(b), smoothed(c), (Part){LAND, GRAIN_X, 1, 0});
    return;
  }
  int turn = (int)roundf(atan2f(n.x, n.z) * (8 / 6.2831853f)) & 7;
  float sn = sinf(turn * .78539816f), cs = cosf(turn * .78539816f);
  tri(f, a, b, c, na, nb, nc, on_sheet(a, sn, cs), on_sheet(b, sn, cs), on_sheet(c, sn, cs),
      (Part){SLOPES, GRAIN_X, 1 + turn, 0});
}

static void patch(Frame *f, float x0, float z0, float cell) {
  float h[N + 3][N + 3];
  V p[N + 1][N + 1], n[N + 1][N + 1];
  for (int j = 0; j < N + 3; j++)
    for (int i = 0; i < N + 3; i++)
      h[j][i] = ground_at(x0 + (i - 1) * cell, z0 + (j - 1) * cell);
  for (int j = 0; j <= N; j++)
    for (int i = 0; i <= N; i++) {
      p[j][i] = v3(x0 + i * cell, h[j + 1][i + 1], z0 + j * cell);
      n[j][i] = norm(v3(h[j + 1][i] - h[j + 1][i + 2], 2 * cell, h[j][i + 1] - h[j + 2][i + 1]));
    }
  const Part part = {LAND, GRAIN_X, 1, 0};
  for (int j = 0; j < N; j++)
    for (int i = 0; i < N; i++)
      for (int half = 0; half < 2; half++) {
        int jb = half ? j + 1 : j, ib = i + 1, jc = j + 1, ic = half ? i : i + 1;
        surface_piece(f, p[j][i], p[jb][ib], p[jc][ic], n[j][i], n[jb][ib], n[jc][ic]);
      }
  // a skirt hides the gaps to a neighbour of another fineness
  V down = v3(0, -fmaxf(.8f * cell, z0 > 1500 ? 90 : 0), 0);
  for (int edge = 0; edge < 4; edge++)
    for (int i = 0; i < N; i++) {
      int across = edge < 2, last = edge % 2 ? N : 0;
      int ja = across ? last : i, ia = across ? i : last, jb = across ? last : i + 1,
          ib = across ? i + 1 : last;
      int step_j = across ? 0 : 1, step_i = across ? 1 : 0;
      float bend = fabsf(h[ja + 1 - step_j][ia + 1 - step_i] - 2 * h[ja + 1][ia + 1] +
                         h[ja + 1 + step_j][ia + 1 + step_i]) +
                   fabsf(h[jb + 1 - step_j][ib + 1 - step_i] - 2 * h[jb + 1][ib + 1] +
                         h[jb + 1 + step_j][ib + 1 + step_i]);
      // no gap that anybody could see, unless a finer neighbour knows of a bed that this one has
      // missed
      if (bend < .006f * cell && z0 < 2500 && river_at(p[ja][ia].x, p[ja][ia].z) > 30 + cell)
        continue;
      V a = p[ja][ia], b = p[jb][ib], na = n[ja][ia], nb = n[jb][ib], c = add(b, down),
        d = add(a, down);
      tri(f, a, b, c, na, nb, nb, a, b, c, part);
      tri(f, a, c, d, na, nb, na, a, c, d, part);
    }
}

static float finest_here(float x, float y, float z, float size) { // cells no larger than this
  if (fabsf(x + 5) < size / 2 + 118 && fabsf(z + 5) < size / 2 + 100)
    return 2.5f; // the castle's rock
  if (z > -1500 && z < 3300 && fabsf(x) < 330 + size / 2 && river_at(x, z) < size * .71f + 26)
    return z < 1500 ? 9 : 17; // or its bed would come and go along the river
  if (z + size / 2 > 3300)
    return y > 1350 && z < 5900 && size < 600 ? 17 : 33;
  return fmaxf(nearest(x, y, z) - size * .72f, 0) / 9;
}

static void square(Frame *f, float x, float z, float size) {
  float cell = size / N, y = ground_at(x, z);
  if (z - size / 2 > 7100 || !seen_ever(f, v3(x, y, z), size * .75f + (z > 2300 ? size * .5f : 40)))
    return;
  if (cell > FINEST * 1.5f && (cell > 300 || cell > finest_here(x, y, z, size))) {
    float q = size / 4;
    for (int k = 0; k < 4; k++)
      square(f, x + ((k & 1) ? q : -q), z + ((k & 2) ? q : -q), size / 2);
    return;
  }
  patch(f, x - size / 2, z - size / 2, cell);
}

// ---- the river's surface ------------------------------------------------------------------------
#define WATER_HALF 21.f // its edges lie under the banks

static void river(Frame *f) {
  for (float at = 760, step; at < 7100; // from where it leaves the foot of the mountains
       at += step) {
    V o = river_point(at, 0);
    float d = nearest(o.x, o.y, o.z);
    step = clamp(d * .06f, 6, 60);
    V a = river_point(at, -WATER_HALF), b = river_point(at, WATER_HALF),
      c = river_point(at + step, WATER_HALF), e = river_point(at + step, -WATER_HALF);
    const V up = v3(0, 1, 0), la = v3(at, -WATER_HALF, 0), lb = v3(at, WATER_HALF, 0),
            lc = v3(at + step, WATER_HALF, 0), le = v3(at + step, -WATER_HALF, 0);
    const Part part = {RIVER_WATER, GRAIN_X, 1, 0};
    tri(f, a, b, c, up, up, up, la, lb, lc, part);
    tri(f, a, c, e, up, up, up, la, lc, le, part);
  }
}

void land_scenery(Frame *f) {
  square(f, 0, 1000, 16384);
  river(f);
}

// ---- lake infill for the ironworks: bank of thrown earth into the water, T 66.6 to 68.4 ---------
#define EARTH 60000 // its number among the pieces of RUBBLE
#define EARTH_FAST 110.f // metres a second
static V in_yard(float x, float z) { // metres along the quay, metres in from the river (works.c)
  float dx = x - 132, dz = z + 676;
  return v3(.5712f * dx + .8208f * dz, 0, -.8208f * dx + .5712f * dz);
}
float earth_comes(float x, float z) { // in uneven tongues
  V q = in_yard(x, z);
  return 66.6f + (q.x + 82 + 30 * (noise(q.x / 17, q.z / 11, 305) - .5f) +
                     9 * (noise(q.x / 5, q.z / 5, 306) - .5f)) /
                     EARTH_FAST;
}
static V thrown(float x, float z) {
  V q = in_yard(x, z);
  float behind = (now.T - earth_comes(x, z)) * EARTH_FAST; // metres behind its foot
  float high = behind < 0      ? 0
               : behind < 3.2f ? smooth(-.6f, 3.2f, behind)
                               : lerp(.16f, 1, expf(-(behind - 3.2f) * (behind - 3.2f) / 26));
  float ends = smooth(-88, -70, q.x) * smooth(104, 94, q.x) * smooth(-44, -38, q.z) *
               smooth(56, 44, q.z) * smooth(25, 30, river_at(x, z));
  high *= ends * smooth(68.75f, 68.3f, now.T) *
          (1.7f + 1.7f * noise(x / 6, z / 6, 307) + .5f * noise(x / 1.7f, z / 1.7f, 308));
  return v3(x, ground_at(x, z) - .25f + high, z);
}
static void earth_bank(Frame *f) {
  const float e = 1.7f, from = now.T - 17 / EARTH_FAST;
  if (now.T < 66.5f || now.T > 68.8f || !seen(f, v3(132, 0, -676), 130))
    return;
  for (int i = 0; i < 116; i++)
    for (int j = 0; j < 116; j++) {
      float x = 40 + i * e, z = -775 + j * e, born = earth_comes(x, z);
      V q = in_yard(x, z);
      if (born > now.T + .01f || born < from || q.x < -90 || q.x > 106 || q.z < -45 || q.z > 58)
        continue;
      V a = thrown(x, z), b = thrown(x + e, z), c = thrown(x + e, z + e), d = thrown(x, z + e);
      V up = norm(cross(sub(d, b), sub(c, a)));
      if (up.y < 0)
        up = mul(up, -1);
      quad(f, a, b, c, d, up, (Part){RUBBLE, GRAIN_X, EARTH, 0});
    }
}
static V paint_earth(const Frame *f, const Spot *s) { // a lit ochre edge, a dark foot, brown behind
  float high = s->p.y - ground_at(s->p.x, s->p.z),
        behind = (now.T - earth_comes(s->p.x, s->p.z)) * EARTH_FAST;
  Spot q = *s;
  V c = noise(s->p.x / 2.2f, s->p.z / 2.2f, 309) + .3f * s->jn > .5f ? v3(.56f, .40f, .27f)
                                                                     : v3(.46f, .33f, .26f);
  q.tone = 1;
  if (behind < 2.6f && high < 1.3f)
    c = v3(.27f, .20f, .22f);
  else if (high > 1.7f + .5f * s->jn && behind < 7)
    c = v3(.95f, .68f, .34f), q.tone = 0;
  return coat(f, &q, c);
}

// ---- small bodies on the ground before the lens -------------------------------------------------
static float bare_place(float x, float z) { // 0 on trodden ground, in the ring and on the road
  float r = sqrtf(x * x + (z + 420) * (z + 420));
  return smooth(11, 21, r) * smooth(1.5f, 3.5f, fabsf(x) + 40 * (z > -420));
}

static void tufts(Frame *f) {
  float T = now.T;
  if (T < 11.6f || (T > 35 && T < 107.8f) || T > 117)
    return;
  const float cell = 1.15f, reach = 30;
  int a0 = floori((f->cam.o.x - reach) / cell), b0 = floori((f->cam.o.z - reach) / cell),
      n = (int)(2 * reach / cell);
  if (f->cam.o.y > 24)
    return;
  for (int b = b0; b < b0 + n; b++)
    for (int a = a0; a < a0 + n; a++) {
      float x = (a + rnd(a, b, 250)) * cell, z = (b + rnd(a, b, 251)) * cell;
      float dx = x - f->cam.o.x, dz = z - f->cam.o.z, d = sqrtf(dx * dx + dz * dz);
      if (d > reach || d < 1.2f || noise(x / 6, z / 6, 252) < .46f ||
          rnd(a, b, 253) > bare_place(x, z))
        continue;
      float born = T < 40 ? 11.7f + 2 * rnd(a, b, 254) : 107.8f + 2 * rnd(a, b, 254);
      float high = (.40f + .55f * rnd(a, b, 255)) * rise(born, .5f) * (1 - ease(113.8f, 114.9f)) *
                   smooth(reach, reach * .7f, d);
      V p = v3(x, 0, z);
      if (high < .04f || !seen(f, v3(x, f->cam.o.y - 2, z), 3))
        continue;
      p.y = ground_at(x, z) - .03f;
      float sway = .16f * sinf(now.wind * 1.9f + x * .3f + z * .2f);
      for (int k = 0; k < 4; k++) {
        float turn = 6.2832f * rnd(a * 4 + k, b, 256), out = .5f + .5f * rnd(a * 4 + k, b, 257);
        V side = mul(f->cam.R, .035f + .02f * out),
          foot = add(p, v3(.12f * sinf(turn), 0, .12f * cosf(turn)));
        V tip = add(foot, v3(high * (.55f * out * sinf(turn) + sway), high * (1.1f - .3f * out),
                              high * .55f * out * cosf(turn)));
        V up = v3(0, 1, 0), l = v3(0, 0, 0), t = v3(0, 1, 0);
        tri(f, sub(foot, side), add(foot, side), tip, up, up, up, l, l, t,
            (Part){TUFTS, GRAIN_Y, (a * 7 + b * 13 + k) & 255, 0});
      }
    }
}

// blocks and pebbles from under the ice; people have carried them off
static void rubble(Frame *f) {
  // and then the snow lies over them
  float left = fmaxf(1 - ease(33, 36), ease(107.5f, 109) * (1 - ease(113.8f, 115)));
  if (left <= 0 || f->cam.o.y > 70)
    return;
  for (int i = 0; i < 230; i++) {
    float turn = 6.2832f * rnd(i, 0, 260), r = 9 + 170 * rnd(i, 1, 260) * rnd(i, 1, 260);
    float x = r * sinf(turn), z = -420 + r * cosf(turn),
          size = .16f + .9f * powf(rnd(i, 2, 260), 5) + .002f * r;
    if (z > -300 || (r < 22 && size > .35f) || fabsf(x) < 3 || river_at(x, z) < 26)
      continue;
    V p = v3(x, 0, z);
    if (!seen(f, v3(x, 3, z), 3) || len(v3(x - f->cam.o.x, 0, z - f->cam.o.z)) < 1.6f + 2 * size)
      continue;
    p.y = ground_at(x, z) + size * (.22f - 1.2f * (1 - left));
    lump(f, p, size, .62f, .5f, 300 + i, turn, v3(0, 1, 0), 7, 4, (Part){RUBBLE, .id = i});
  }
}

// Reeds and stones in the water, a stretch of each: a list made once, drawn when the camera is
// near.
typedef struct { V p; float size, turn; int stone, seed; } Growth;
enum { MOST_GROWTHS = 9000 };
static Growth growths[MOST_GROWTHS];
static int n_growths = -1;

static void find_growths(void) {
  n_growths = 0;
  for (int i = 0; i < 3600; i++)
    for (int k = 0; k < 2; k++) {
      float at = 2000 + i * .9f + .8f * rnd(i, k, 280), left = k ? 1 : -1,
            patch = noise(at / 42, k * 5.f, 281);
      int stone = rnd(i, k, 282) < .035f;
      if ((!stone && patch < .50f) || n_growths >= MOST_GROWTHS)
        continue;
      V p =
          river_point(at, left * (stone ? 9 + 8 * rnd(i, k, 283) : 16.2f + 2.6f * rnd(i, k, 283)));
      if (nearest(p.x, p.y, p.z) > 90 || fabsf(p.x) < 7 ||
          hypotf(p.x - MILL_AT.x, p.z - MILL_AT.z) < 24)
        continue;
      if (!stone)
        p.y = fmaxf(ground_at(p.x, p.z), p.y) - .1f;
      growths[n_growths++] = (Growth){p,
          stone ? .35f + 1.1f * rnd(i, k, 284) * rnd(i, k, 285) : .9f + 1.3f * rnd(i, k, 284),
          6.2832f * rnd(i, k, 286), stone, i * 2 + k};
    }
}

static void blade(Frame *f, V foot, V tip, float wide, int id) {
  const V up = v3(0, 1, 0);
  V side = mul(f->cam.R, wide);
  tri(f, sub(foot, side), add(foot, side), tip, up, up, up, v3(0, 0, 1), v3(0, 0, 1), v3(0, 1, 1),
      (Part){TUFTS, GRAIN_Y, id & 255, 0});
}

static void river_banks(Frame *f) {
  float T = now.T, there = T < 60
                               ? ease(14, 16)
                               : fmaxf(1 - ease(80, 84), ease(108, 110) * (1 - ease(114, 115.3f)));
  if (n_growths < 0)
    find_growths();
  if (there <= 0)
    return;
  for (int i = 0; i < n_growths; i++) {
    const Growth *g = &growths[i];
    float d = len(sub(g->p, f->cam.o));
    if (d > 130 || !seen(f, g->p, 3))
      continue;
    if (g->stone) {
      lump(f, g->p, g->size, .6f, .5f, 700 + g->seed, g->turn, v3(0, 1, 0), 7, 5,
          (Part){RUBBLE, .id = g->seed & 1023});
      V down = norm(sub(river_point(river_along(g->p.x, g->p.z) + 3, 0),
          river_point(river_along(g->p.x, g->p.z), 0)));
      for (int k = 0; k < 3; k++) { // foam
        float side = (k - 1) * g->size * .95f, run = .8f + .5f * sinf(T * 5 + k * 2 + g->seed);
        V a = add(g->p, add(mul(v3(down.z, 0, -down.x), side), v3(0, .06f, 0)));
        line(f, a, mad(a, down, g->size * (1.2f + run)), .16f * g->size,
            mulv(v3(.95f, .98f, 1), f->lit[0]), (Pen){.min = .8f, .taper = 1, .fade = .02f});
      }
      continue;
    }
    float far = smooth(130, 95, d) * there;
    for (int k = 0; k < 5; k++) {
      float turn = g->turn + k * 1.9f, out = rnd(g->seed, k, 287),
            high = g->size * (.6f + .5f * rnd(g->seed, k, 288)) * far;
      V foot = add(g->p, v3(.5f * out * sinf(turn), 0, .5f * out * cosf(turn)));
      float sway = .12f * sinf(now.wind * 1.7f + g->p.x * .2f + k);
      blade(f, foot,
          add(foot, v3(high * (.22f * sinf(turn) + sway), high, high * .22f * cosf(turn))),
          .035f + .02f * out + .0005f * d, g->seed + k * 3);
    }
  }
}

// One stair up the west face of the rock, and ferns on its ledges. From the meadow it climbs aslant
// to the top of the crag, a bridge of boards leads to the cliff, three flights to and fro end on
// the rim. Its line is smooth; where the rock falls back behind it the steps are boards on struts.
enum { STAIRS = 260, FERNS = 700, LINE = 680 };
typedef struct {
  V p, way, out; // the middle of the step's upper side; along the stair, away from the rock
  float gap;     // metres from the step to the rock behind it
} Step;
static Step stairs[STAIRS];
static V ferns[FERNS];
static int n_stairs, n_ferns = -1;

static V on_bearing(float degrees, float r, float y) { // looking from the middle of the rock
  float a = degrees * .01745329f;
  return v3(r * sinf(a), y, r * cosf(a));
}
static float cliff_at(float degrees, float r, float y) { // from r inwards: where rock is so high
  for (; r > 55; r -= .25f) {
    V p = on_bearing(degrees, r, y);
    if (ground_at(p.x, p.z) >= y)
      break;
  }
  return r;
}

static int flight_of_steps(V *line, int n, const float from[2], const float to[2], float r) {
  enum { MOST = 120 }; // from, to: degrees, height; the smooth line keeps outside every rib
  float raw[MOST], held[MOST], each = fabsf(to[0] - from[0]) * .01745329f * r / (MOST - 1);
  for (int i = 0; i < MOST; i++) {
    float u = i / (float)(MOST - 1);
    raw[i] = cliff_at(lerp(from[0], to[0], u), r, lerp(from[1], to[1], u));
  }
  for (int i = 0; i < MOST; i++) {
    held[i] = 0;
    for (int k = 0; k < MOST; k++)
      held[i] = fmaxf(held[i], raw[k] - .28f * each * fabsf((float)(i - k)));
  }
  for (int i = 0; i < MOST && n < LINE; i++) {
    float u = i / (float)(MOST - 1), sum = 0;
    for (int k = -8; k <= 8; k++)
      sum += held[(int)clamp(i + k, 0, MOST - 1)];
    line[n++] = on_bearing(lerp(from[0], to[0], u), sum / 17 + .7f, lerp(from[1], to[1], u));
  }
  return n;
}

static void lay_steps(const V *line, int n) { // every step follows from the last
  float gone = 0, rose = 0;
  n_stairs = 0;
  for (int i = 1; i < n && n_stairs < STAIRS; i++) {
    V d = sub(line[i], line[i - 1]);
    gone += sqrtf(d.x * d.x + d.z * d.z), rose += fabsf(d.y);
    if (rose < .42f && gone < 1.05f)
      continue;
    gone = rose = 0;
    V to = sub(line[i + 3 < n ? i + 3 : n - 1], line[i > 3 ? i - 3 : 0]), p = line[i];
    if (to.x * to.x + to.z * to.z < .16f) // where the stair turns
      to = v3(p.z, 0, -p.x);
    Step *s = &stairs[n_stairs++];
    s->p = p, s->way = norm(v3(to.x, 0, to.z)), s->out = v3(s->way.z, 0, -s->way.x);
    if (s->out.x * p.x + s->out.z * p.z < 0)
      s->out = mul(s->out, -1);
    for (s->gap = 0; s->gap < 9; s->gap += .25f) {
      V q = mad(p, s->out, -s->gap);
      if (ground_at(q.x, q.z) > p.y - 1.2f)
        break;
    }
  }
}

static void find_places_on_rock(void) {
  static const float foot[2] = {252, 3.4f}, flank[2] = {268, 32}, crag[2] = {275.5f, 44.5f};
  static const float turn[4][2] = {{269.4f, 43.6f}, {261.4f, 52}, {270.6f, 60.5f}, {261.6f, 69.8f}};
  static V line[LINE];
  int n = flight_of_steps(line, 0, foot, flank, 112);
  n = flight_of_steps(line, n, flank, crag, 112);
  int over = n;
  n = flight_of_steps(line, n + 80, turn[0], turn[1], 74);
  n = flight_of_steps(line, n, turn[1], turn[2], 74);
  n = flight_of_steps(line, n, turn[2], turn[3], 74);
  for (int i = 0; i < 80; i++) { // over the crag's flat top, then the bridge
    float u = (i + 1) / 81.f;
    V bend = on_bearing(270.8f, 85, 44), a = line[over - 1], b = line[over + 80];
    line[over + i] = u < .45f ? mix(a, bend, u / .45f) : mix(bend, b, (u - .45f) / .55f);
    V *p = &line[over + i];
    if (u < .45f) // slabs on the grass
      p->y = lerp(ground_at(p->x, p->z) + .35f, p->y, u * u * 4.9f);
  }
  lay_steps(line, n);
  n_ferns = 0;
  for (int i = 0; i < 9000 && n_ferns < FERNS; i++) {
    float x = -118 + 236 * rnd(i, 0, 290), z = -98 + 196 * rnd(i, 1, 290), y = ground_at(x, z);
    if (y < 7 || y > ROCK_TOP - 1 || ground_up(x, z).y < .66f || noise(x / 9, z / 9, 291) < .4f ||
        nearest(x, y, z) > 95)
      continue;
    ferns[n_ferns++] = v3(x, y - .1f, z);
  }
}

static void one_step(Frame *f, int i, float k) {
  const Part timber = {CASTLE_WOOD, GRAIN_Y, 0, 0}, boards = {CASTLE_WOOD, GRAIN_X, 1, 0};
  const Step *s = &stairs[i], *next = &stairs[i + 1 < n_stairs ? i + 1 : i];
  int wooden = s->gap > 1.6f;
  if (k <= 0 || (wooden && now.T > DARKEST)) // the wood is gone when the light comes back
    return;
  if (!wooden) {
    box(f, add(s->p, v3(0, -.8f, 0)), mul(s->way, .66f), v3(0, .9f, 0), mul(s->out, 1.5f * k),
        (Part){STAIR, GRAIN_X, i & 15, 0});
  } else {
    box(f, add(s->p, v3(0, -.02f, 0)), mul(s->way, .60f), v3(0, .12f, 0), mul(s->out, 1.3f * k),
        boards);
    for (int side = -1; side <= 1; side += 2) {
      V a = add(mad(s->p, s->out, 1.1f * side), v3(0, -.32f, 0)),
        b = add(mad(next->p, next->out, 1.1f * side), v3(0, -.32f, 0));
      if (len(sub(a, b)) < 3)
        beam(f, a, b, .34f, timber);
      if (i % 4)
        continue;
      V foot = mad(a, s->out, -1.1f * side - s->gap - .6f); // a strut into the rock below
      foot.y -= .9f * s->gap + 1;
      float ground = ground_at(a.x, a.z);
      if (ground > a.y - 9) // or a post
        foot = v3(a.x, ground - .4f, a.z);
      beam(f, mix(a, foot, k), a, .30f, timber);
    }
  }
  V rail = v3(0, 1.15f * k, 0), a = mad(s->p, s->out, 1.25f), b = mad(next->p, next->out, 1.25f);
  if (now.T > DARKEST || len(sub(a, b)) > 2.4f)
    return;
  beam(f, add(a, rail), add(b, rail), .12f, timber);
  if (i % 3 == 0)
    beam(f, a, add(a, rail), .14f, timber);
}

static void on_the_rock(Frame *f) {
  float T = now.T;
  if (n_ferns < 0)
    find_places_on_rock();
  if (T < 13 || T > 117 || !seen(f, v3(0, 35, 0), 130) || len(f->cam.o) > 330)
    return;
  for (int i = 0; i < n_stairs && T > 37.5f; i++)
    one_step(f, i, rise(37.5f + 2.5f * i / n_stairs, .25f));
  for (int i = 0; i < n_ferns; i++) {
    V p = ferns[i];
    float d = len(sub(p, f->cam.o)), high = (.9f + .9f * rnd(i, 2, 290)) * smooth(125, 90, d) *
                                            (T > 60 ? 1 : rise(13 + 2 * rnd(i, 4, 290), .5f));
    if (high < .05f || !seen(f, p, 2))
      continue;
    for (int k = 0; k < 6; k++) {
      float turn = k * 1.05f + 6 * rnd(i, 3, 290), out = .65f + .3f * rnd(i, k, 292);
      blade(f, add(p, v3(.1f * sinf(turn), 0, .1f * cosf(turn))),
          add(p, v3(high * out * sinf(turn), high * (.95f - .5f * out), high * out * cosf(turn))),
          .10f + .0004f * d, i * 5 + k);
    }
  }
}

// The falling tower strikes the water twice (towers.c), first its walls, then its head; each blow
// sends two rings out. {T, x, z}
static const float BLOWS[2][3] = {{113.11f, 5, -392}, {113.506f, 70, -394}};
static float ring_at(int k, float T) { // metres from the blow
  float since = T - BLOWS[k / 2][0] - .16f * (k & 1);
  return since <= 0 ? 0 : 14 + 88 * since - 16 * since * since;
}
static void rings_out(Frame *f) {
  enum { PIECES = 150 };
  float T = now.T;
  if (T < BLOWS[0][0] || T > 114.9f)
    return;
  for (int k = 0; k < 4; k++) {
    float r = ring_at(k, T), age = (T - BLOWS[k / 2][0]) / 1.2f;
    if (r <= 0 || age >= 1)
      continue;
    V bright = mix(v3(.30f, .72f, .62f), v3(.74f, 1, .88f), 1 - age), dark = v3(.03f, .07f, .19f),
      last[2];
    int before = 0;
    for (int i = 0; i <= PIECES; i++) {
      float t = 6.2831853f * (i % PIECES) / PIECES,
            own = r + 2.2f * (noise(2.2f * cosf(t) + 5, 2.2f * sinf(t) + 5, 292 + k) - .5f);
      V to = v3(cosf(t), 0, sinf(t)),
        p = v3(BLOWS[k / 2][1] + own * to.x, 2.68f, BLOWS[k / 2][2] + own * to.z),
        q = mad(p, to, -.9f - .5f * age);
      int wet = ground_at(p.x, p.z) < 2.5f && len(sub(p, f->cam.o)) > 5;
      if (wet && before) {
        line(f, last[1], q, .50f, dark, (Pen){.min = .8f, .fade = .25f + .7f * age});
        line(f, last[0], p, .34f, bright, (Pen){.min = .8f, .fade = .10f + .85f * age});
      }
      last[0] = p, last[1] = q, before = wet;
    }
  }
}

// The sails lie in the river as coloured bands (T 60 to 70).
// x, z, how far the sail is open, size, cloth (-1: none), for this picture
static float mirrored[TOWN_SHIPS][5];
static void sails_in_water(void) {
  for (int i = 0; i < TOWN_SHIPS; i++) {
    TownShip ship = town_ship(i);
    mirrored[i][0] = ship.at.x, mirrored[i][1] = ship.at.z,
    mirrored[i][2] = now.T < 56 || now.T > 72 ? 0 : clamp(ship.open, 0, 1);
    mirrored[i][3] = ship.size, mirrored[i][4] = (float)ship.cloth;
  }
}

void land_world(Frame *f) {
  sails_in_water();
  rings_out(f);
  river_banks(f);
  on_the_rock(f);
  tufts(f);
  rubble(f);
  earth_bank(f);
}

// ---- colours ------------------------------------------------------------------------------------
static V limits(V c) { return v3(clamp(c.x, 0, 1), clamp(c.y, 0, 1), clamp(c.z, 0, 1)); }

V paint_tuft(const Frame *f, Spot *s) {
  float own = rnd(s->id, 1, 261);
  V c = own < .4f ? v3(.38f, .60f, .25f) : own < .8f ? v3(.54f, .74f, .30f) : v3(.80f, .80f, .42f);
  s->n = v3(0, .3f, 0); // no snow lies on it
  return coat(f, s, mul(c, s->local.y > .4f ? 1.06f : .86f));
}

V paint_rubble(const Frame *f, Spot *s) {
  if (s->id == EARTH)
    return paint_earth(f, s);
  float own = rnd(s->id, 2, 261);
  return coat(f, s,
      own < .5f   ? v3(.57f, .55f, .61f)
      : own < .8f ? v3(.66f, .60f, .58f)
                  : v3(.47f, .46f, .55f));
}

// What the water shows in this direction: the sky, or the castle's rock where it stands in the way.
static V in_water(const Frame *f, V p, V d) {
  float a = d.x * d.x / (84 * 84.f) + d.z * d.z / (64 * 64.f),
        b = p.x * d.x / (84 * 84.f) + p.z * d.z / (64 * 64.f),
        c = p.x * p.x / (84 * 84.f) + p.z * p.z / (64 * 64.f) - 1, root = b * b - a * c;
  // its image is broken, its ends most of all
  float ripple = noise(p.x / 5, p.z / 1.4f + 1.3f * now.T, 271) - .5f;
  if (now.T > 10 && root > a * .10f * fabsf(ripple) && b < 0 && a > 1e-9f && ripple < .24f) {
    float t = (-b - sqrtf(root)) / a, high = p.y + d.y * t;
    if (high < ROCK_TOP - 6 + (now.T > 50 && now.T < 116 ? 14 : 0)) {
      V n = norm(v3((p.x + d.x * t) / (84 * 84.f), 0, (p.z + d.z * t) / (64 * 64.f)));
      V own = high < 14 + 16 * ripple                     ? v3(.36f, .50f, .28f)
              : noise(atan2f(n.x, n.z) * 9, 3, 272) > .5f ? v3(.66f, .58f, .58f)
                                                          : v3(.56f, .50f, .56f);
      if (now.T > 102.5f) { // at night: dark, frayed, broken by the waves
        float fray = noise((p.x + p.z) / 2.1f, p.z / 6, 280) + .5f * fabsf(ripple),
              edge = root / (a * .5f);
        if (fray > .30f + .45f * clamp(edge, 0, 1))
          return sky_colour(d);
        return mix(sky_colour(d), mulv(v3(.40f, .40f, .54f), f->lit[2]), .85f);
      }
      if (now.T > 55 && now.T < 70) // in the golden river: violet, not ink
        return mix(sky_colour(d), mulv(v3(.80f, .52f, .92f), f->lit[1]), .55f);
      return mix(sky_colour(d), mulv(own, f->lit[dot(n, f->sun) > .1f ? 0 : 1]), .72f);
    }
  }
  return sky_colour(d);
}

// Water: the sky upside down in strokes that follow the course, the banks as a dark hem, quick
// water in white dashes, the sun as a path of single glittering strokes, the lamps of the city as
// long streaks. The river in the golden hour: the bands of the sky, blue where one looks down into
// it, the sails, glints.
static V golden_river(const Frame *f, const Spot *s, V to, float far, float flow, float side) {
  float ripple = noise(side / 3.1f, flow / 1.5f, 276) - .5f, down = asinf(clamp(-to.y, 0, 1)),
        up = down + .10f * ripple + .07f * s->jn;
  V band = up < .10f   ? f->sky.band[1]
           : up < .17f ? f->sky.band[3]
           : up < .28f ? f->sky.band[4]
           : up < .40f ? f->sky.band[5]
                       : f->sky.band[6];
  V c = mix(band, mulv(v3(.26f, .50f, .82f), f->lit[1]), lerp(.10f, .62f, smooth(.12f, .50f, up)));
  if (up < .05f)
    c = mulv(v3(.62f, .46f, .92f), f->lit[1]); // the hills
  float flat = sqrtf(to.x * to.x + to.z * to.z) + 1e-6f, rise_ = fabsf(to.y) / flat;
  for (int i = 0; i < TOWN_SHIPS; i++) {
    if (mirrored[i][2] <= 0 || mirrored[i][4] < 0)
      continue;
    float dx = mirrored[i][0] - s->p.x, dz = mirrored[i][1] - s->p.z, size = mirrored[i][3];
    float ahead = (dx * to.x + dz * to.z) / flat,
          off = (dx * to.z - dz * to.x) / flat + (2.2f * ripple + 1.2f * s->jn) * (1 + ahead / 30);
    float high = ahead * rise_ + 1.5f * ripple;
    if (ahead < 0 || high > (2 + 13 * mirrored[i][2]) * size || fabsf(off) > 4.6f * size)
      continue;
    int kind = (int)mirrored[i][4];
    V dye = kind == 1   ? v3(.95f, .25f, .16f)
            : kind == 2 ? v3(.99f, .74f, .28f)
            : kind == 4 ? v3(.74f, .32f, .24f)
                        : v3(.99f, .90f, .72f);
    if (kind == 3 && (floori(off / (1.4f * size)) & 1))
      dye = v3(.95f, .25f, .16f);
    c = high < 2.4f * size ? mulv(v3(.40f, .28f, .42f), f->lit[1])
                           : mix(c, mulv(dye, mix(f->lit[0], f->lit[1], .45f)), .72f);
    break;
  }
  if (noise(flow / 6, side / .7f, 277) > .80f && s->jn > -.1f && far < 700) // glints
    c = noise(flow / 40, side / 6, 278) > .5f ? v3(1, .82f, .42f) : v3(1, .66f, .44f);
  return c;
}

// 113.8 to 115.6: the flood freezes outwards from the shore round the stone. Everything depends on
// place and front position and only grows, so nothing blinks: frost needles ahead, bright rim, dark
// glass with sky reflection, cracks, and wind-blown snow streaks.
#define FREEZES 113.8f
static V freezing(const Frame *f, const Spot *s, V c) {
  enum { NEEDLES = 84, TEETH = 330 };
  float x = s->p.x, z = s->p.z + 420, r = sqrtf(x * x + z * z) + .01f, u = now.T - FREEZES;
  float front = 15 + 14 * u + 4 * u * u + 8.5f * u * u * u * u; // metres from the stone
  if (r > front + 26)
    return c;
  float turn = atan2f(z, x) / 6.2831853f + .5f,
        bend = 9 * (noise(3 * x / r + 7, 3 * z / r + 7, 310) - .5f) +
               3 * (noise(x / 5 + 60, z / 5 + 60, 311) - .5f);
  // short points side by side
  float tooth = turn * TEETH + .8f * noise(r / 3, 3.5f, 319), t = tooth - floorf(tooth);
  // metres behind the front
  float in = front + bend - r + 2.6f * rnd(floori(tooth), 5, 312) * (1 - fabsf(2 * t - 1));
  if (in < 0) {
    float grown = smooth(0, .3f, u), best = 0;
    for (int i = -1; i <= 1; i++) {
      int k = floori(turn * NEEDLES) + i, id = (k + NEEDLES) % NEEDLES;
      // metres behind its tip
      float reach = rnd(id, 1, 312), behind = in + grown * (1.5f + 13 * reach * reach);
      if (behind <= 0)
        continue;
      float lean = .35f * (rnd(id, 2, 312) - .5f),
            off = (turn * NEEDLES - k - .2f - .6f * rnd(id, 3, 312)) * 6.2831853f * r / NEEDLES -
                  lean * (r - 26);
      float aside = fabsf(off), barb = (r - 1.1f * aside) / 1.05f + rnd(id, 4, 312);
      if (aside < .05f + .055f * behind)
        best = 1;
      else if (aside < .30f * behind && barb - floorf(barb) < .42f * (1 - aside / (.30f * behind)))
        best = fmaxf(best, .72f);
    }
    return best > 0 ? mix(c, v3(.78f, .92f, 1), best) : c;
  }
  float rim =
      .35f +
      2.1f * noise(x / 2.1f + 60, z / 2.1f + 60, 313) * noise(x / .7f + 60, z / .7f + 60, 320) +
      .5f * t;
  if (in < rim)
    return v3(.88f, .97f, 1);
  // snow drifts over the glass, first from the shore
  float streak = noise(x / 13 + 60, z / 1.1f + 200, 314) +
                 .35f * (noise(x / 5 + 60, z / .5f + 400, 315) - .5f);
  int snowed = streak < (in - 3.5f) / 11 + .5f * smooth(25, 17, r);
  for (int i = 0; i < 3; i++) { // cracks, until the snow lies deep
    float a = .5f + 1.15f * i, along = x * cosf(a) + z * sinf(a),
          off = z * cosf(a) - x * sinf(a) + 9 - 8 * i;
    off += 5 * (noise(along / 9 + 60, i + .5f, 316) - .5f) +
           1.4f * (noise(along / 1.7f + 60, i + .5f, 317) - .5f);
    if (fabsf(off) < .055f + .04f * (i == 1) && in > 2.5f && in < 17)
      return snowed ? v3(.10f, .20f, .46f) : v3(.66f, .86f, .98f);
  }
  if (snowed)
    return last_snow(f, s, c, 1);
  // glass: darker than the water, a little milky
  float veil = noise(x / 3 + 60, z / 3 + 60, 318) > .64f ? .30f : .12f;
  return mix(mix(c, v3(.03f, .10f, .24f), .52f), v3(.45f, .68f, .90f), veil);
}

V paint_river(const Frame *f, Spot *s) {
  int river = s->mat == RIVER_WATER;
  float T = now.T, along = river ? s->local.x : s->p.x * .7f + s->p.z * .7f,
        side = river ? s->local.y : s->p.x * .7f - s->p.z * .7f;
  V way = sub(s->p, f->cam.o), to = norm(way);
  float far = len(way), still = T > 102.45f && T < 108 ? 1 : 0;
  float flow = along - 9 * T;
  float wave = (noise(flow / 7, side / 1.6f, 240) - .5f + .7f * s->jn) * (1 - .93f * still);
  V d = v3(to.x + .05f * wave, fabsf(to.y) + .11f * wave, to.z);
  d.y = fmaxf(d.y, .012f);
  // the blows of the tower bend the mirror a little, their rings are lines (rings_out)
  if (T > BLOWS[0][0] && T < 114.5f) {
    float bend = 0;
    for (int i = 0; i < 2; i++) {
      float dx = s->p.x - BLOWS[i][1], dz = s->p.z - BLOWS[i][2], out = sqrtf(dx * dx + dz * dz);
      bend += (i ? .6f : 1) * sinf(out / 2.6f - 17 * T) * smooth(0, 20, ring_at(2 * i, T) - out) *
              smooth(114.5f, 113.6f, T);
    }
    d = v3(d.x + .05f * bend, fmaxf(.012f, d.y + .035f * bend), d.z);
  }
  V c = in_water(f, s->p, norm(d));
  V own = mulv(v3(.20f, .52f, .62f), f->lit[s->tone]);
  float steep = smooth(.10f, .75f, fabsf(to.y));
  c = mix(c, own, lerp(.10f, .55f, steep) * (1 - .75f * still) * (1 - .6f * ease(56, 60)));
  if (river && T > 55 && T < 72)
    c = mix(c, golden_river(f, s, to, far, flow, side), ease(55, 58) * (1 - ease(68, 72)));
  if (T >= 102.5f && T < 105.2f)
    c = mix(mul(c, .10f), c, smooth(102.9f, 105.2f, T));
  float bank = river ? fabsf(side) + 2.2f * (noise(along / 11, side > 0, 246) - .5f) : 0;
  if (bank > 14.2f) // what stands on the bank lies in the water too
    c = mix(c, mulv(v3(.16f, .30f, .30f), f->lit[1]), bank > 15.6f ? .75f : .45f);
  if (river && !still && now.snow < .5f) { // quick water
    float quick = noise(along / 130, side > 0 ? 1 : 0, 247),
          dash = noise(flow / 5, side / .8f, 248);
    if (dash > .97f - .15f * smooth(.5f, .85f, quick) && s->jn > 0 && far < 900)
      c = mix(c, mulv(v3(.93f, .97f, 1), f->lit[s->tone]), .75f);
  }
  float high = sky_air.sun.y;
  if (high > -.01f && high < .75f && T > 9 && T < 81) { // the path of light
    V flat = norm(v3(to.x, 0, to.z)), sun = norm(v3(sky_air.sun.x, 0, sky_air.sun.z));
    float off = acosf(clamp(dot(flat, sun), -1, 1)), up = asinf(clamp(-to.y, 0, 1)),
          h = asinf(clamp(high, 0, 1));
    float wide = lerp(.30f, .10f, smooth(.05f, .5f, h)), here = 1 - off / wide;
    float gone = fabsf(up - h) / (.20f + .5f * h);
    float glitter = noise(flow / 3.2f, side / .9f, 249) + .55f * s->jn;
    if (here > 0 && glitter < .20f + .95f * here * smooth(1.5f, .2f, gone))
{
      V spark = mix(mix(sky_air.disc, v3(1, .97f, .82f), .45f * smooth(70, 67, T)),
          s->jn > .12f ? v3(1, .93f, .62f) : v3(1, .74f, .24f),
          smooth(54, 56, T) * smooth(70, 67, T));
      c = mix(c, spark, glitter < .52f * here ? .95f : .6f);
    }
  }
  if (now.lamps > 0) { // each lamp a long streak towards us, broken by the waves
    float turn = atan2f(to.x, to.z) / .0085f + .5f * wave;
    int k = floori(turn);
    float own_light = rnd(k, 3, 262),
          broken = noise(k * 3.7f, far / (9 + .05f * far) + 1.4f * T, 263);
    if (own_light < .62f * now.lamps && fabsf(turn - k - .5f) < .36f && broken > .42f &&
        T < 102.5f) {
      float tint = rnd(k, 4, 262);
      c = mix(c,
          tint < .62f   ? v3(1, .80f, .40f)
          : tint < .92f ? v3(.55f, .88f, 1)
                        : v3(1, .26f, .60f),
          broken > .6f ? .9f : .5f);
    }
  }
  float from_stone = sqrtf(s->p.x * s->p.x + (s->p.z + 420) * (s->p.z + 420));
  if (T > 112 && T < 115.6f && from_stone < 100) // round the stone one can watch it
    return T > FREEZES ? freezing(f, s, limits(c)) : limits(c);
  if (now.snow > .3f && noise(s->p.x / 9, s->p.z / 9, 241) < now.snow * 1.5f - .5f) { // frozen
    if (T > 113 && T < 117) // and at once under the same snow as the banks
      return last_snow(f, s, c, 1);
    return limits(coat(f, s,
        noise(s->p.x / 5, s->p.z / 14, 242) > .66f ? v3(.52f, .78f, .95f) : v3(.84f, .92f, 1)));
  }
  return limits(c);
}

static V bare_ground(const Spot *s, float broad, float fine) { // what lies there without any people
  const V stone = v3(.63f, .58f, .60f), dark = v3(.48f, .43f, .52f), deep = v3(.38f, .34f, .47f),
          snow = v3(.96f, .97f, 1);
  V p = s->p;
  float up = s->n.y + .12f * s->jn, T = now.T;
  float bare = tree_line(p.x, p.z);
  if (T > 104) // tongues down the gullies
    bare +=
        smooth(104, 107, T) * (190 * (noise(p.x / 60 + p.z / 60, (p.x - p.z) / 240, 287) - .5f) +
                                  70 * (noise(p.x / 17, p.z / 17, 288) - .5f));
  if (p.z > 3000 && p.y > bare) { // the high mountains: snow in the gullies, ribs of rock
    float cold = .04f + .13f * fmaxf(smooth(22.5f, 19, T), smooth(110, 113, T)) -
                 .07f * smooth(38, 41, T) * smooth(84, 81, T),
          gully = gully_at(p.x, p.z);
    float lies = s->n.y + .46f * gully + .30f * smooth(500, 2100, p.y) + cold + .07f * s->jn;
    if (glacier_at(p.x, p.z)) { // the glacier in the notch: flat snow above, blue where it breaks
      float cracks = noise(p.x / 34, p.z / 210, 270) + .25f * smooth(.97f, .86f, s->n.y);
      return cracks > .74f   ? v3(.36f, .66f, .93f)
             : cracks > .60f ? v3(.66f, .86f, .98f)
                             : v3(.93f, .96f, 1);
    }
    if (lies > 1.02f)
      return snow;
    if (lies > .96f)
      return v3(.80f, .86f, .97f);
    if (p.y > bare + 40 + 260 * broad || up < .62f)
      return gully < .18f + .1f * fine ? v3(.70f, .60f, .59f)
             : gully < .52f            ? v3(.55f, .47f, .53f)
                                       : deep;
  }
  if (up < .72f) { // rock: whole faces of one colour, streaks where water runs
    float face = noise(p.x / 38 + p.y / 90, p.z / 38, 244) + .10f * s->jn;
    return face > .56f ? stone : face > .34f ? dark : deep;
  }
  if (p.y > bare + 60 * broad) // bare tops
    return broad + .06f * s->jn > .5f ? v3(.64f, .62f, .40f) : v3(.55f, .55f, .42f);
  // gravel after the ice; the green goes out from the river, 5.3 on
  V gravel = fine > .5f ? v3(.60f, .55f, .54f) : v3(.50f, .45f, .47f);
  float reach = T < 11.25f ? 0 : (T - 11.25f) * (60 + 210 * (T - 11.25f)); // metres from the water
  if (T < 11.25f)
    return gravel;
  if (T < 17) { // moss: first dark spots in wet hollows, then they grow together
    float spots = .5f * noise(p.x / 5.5f, p.z / 5.5f, 273) +
                  .3f * noise(p.x / 1.9f, p.z / 1.9f, 274) + .2f * noise(p.x / 21, p.z / 21, 275);
    float wet = 1.15f * smooth(0, 1.5f, T - 11.25f) +
                .45f * (1 - river_at(p.x, p.z) / (reach + 20)) * smooth(0, .6f, T - 11.25f);
    float grown = wet - .20f - 1.05f * spots + .16f * s->jn;
    if (grown < 0)
      return gravel;
    if (grown < .13f)
      return fine > .5f ? v3(.36f, .42f, .24f) : v3(.44f, .48f, .26f);
  }
  V young = fine > .5f ? v3(.50f, .66f, .28f) : v3(.42f, .58f, .26f),
    meadow = fine > .52f   ? v3(.58f, .75f, .32f)
             : broad > .5f ? v3(.50f, .69f, .29f)
                           : v3(.44f, .64f, .30f);
  return mix(young, meadow, smooth(14, 24, T));
}

// The thaw, 10.3 to 13: melt water runs from the ice towards us in braids, more of it at each
// stride of the ice.
#define THAWS 10.25f
static float winding(float x, float z) {
  return 11 * (noise(z / 15, 1, 281) - .5f) + 6 * (noise(x / 12, z / 10, 283) - .5f);
}
// 0 in the middle of a stream .. about .4 on the back of a gravel bar
static float braid(float x, float z) {
  return fabsf(noise((x + winding(x, z)) / 6.5f, z / 20, 282) - .5f);
}
static float snow_isle(V p, float jn) { // > 0: snow still lies here, T 10.3 to 12.1
  if (now.T < THAWS || now.T > 12.3f || p.y > 12 || p.z > -110 || p.z < -760 || fabsf(p.x) > 420)
    return -1;
  float deep = .62f * noise(p.x / 9, p.z / 6, 299) + .26f * noise(p.x / 3.4f, p.z / 2.6f, 300) +
               .12f * noise(p.x, p.z, 301);
  float r = sqrtf(p.x * p.x + (p.z + 420) * (p.z + 420));
  // the last shrink fast
  return deep + .010f * jn - .05f * smooth(9, 3, r) -
         lerp(.30f, .72f, fmaxf(0, (now.T - 10.35f) / 1.7f)) -
         1.3f * fmaxf(0, now.T - 11.7f) * fmaxf(0, now.T - 11.7f);
}
static float melt(float x, float z, float jn) { // > 0: water
  float T = now.T, stride = (T - THAWS) / BEAT, whole = floorf(stride);
  if (T < THAWS || T > 13.8f || z > -60 || z < -640 || fabsf(x) > 300)
    return -1;
  // so far it has come
  float run = whole + smooth(0, .75f, stride - whole),
        head = -110 - 340 * run + 70 * (noise(x / 14, 2, 284) - .5f);
  float r = sqrtf(x * x + (z + 420) * (z + 420));
  float full = (.060f + .036f * fminf(run, 3)) * smooth(0, 45, z - head) *
               (1 - smooth(12.2f, 13.6f, T)) * smooth(3.2f, 8, r + .8f * jn);
  return full - braid(x, z) - .004f + .010f * jn * (full > .01f);
}

// Shallow lakes that the glacier has left: they mirror the morning, shrink, and are meadow by 20.
static float lake(float x, float z, float y) { // > 0: water, 0 .. -.02: its rim of sand
  float T = now.T;
  if (T < 12.6f || T > 19.2f || y > 19 || z < -395 || z > 2300 || river_at(x, z) < 34)
    return -1;
  float low = noise(x / 150, z / 88, 296) + .14f * (noise(x / 31, z / 24, 297) - .5f) -
              .012f * fmaxf(0, y - 8);
  // none near the clearing
  return low - lerp(1, .47f, smooth(12.6f, 14.2f, T)) - .55f * smooth(16.6f, 19.2f, T) -
         .6f * smooth(390, 290, sqrtf(x * x + (z + 420) * (z + 420)));
}
// T 113 to 117: blue-white, then lilac, one light on it all
V last_snow(const Frame *f, const Spot *s, V under, float lies) {
  V p = s->p;
  float drift =
      noise(p.x / 24 + 1.5f * noise(p.x / 40, p.z / 30, 303), p.z / 8, 302) + .10f * s->jn;
  V snow = mulv(mul(v3(.92f, .95f, 1), lerp(.90f, 1.06f, smooth(.35f, .65f, drift))),
      mix(v3(1, 1, 1), v3(1.16f, .87f, .99f), smooth(115, 117, now.T)));
  under = mix(under, snow, lies);
  Spot q = *s;
  q.tone = 1, q.n.y = .29f; // too steep for coat() to lay moss and flakes of its own
  V even = coat(f, &q, under);
  float turns = smooth(115.6f, 116.8f, now.T); // the first light of the ice comes slowly over it
  return turns > 0 ? mix(even, coat(f, s, under), turns) : even;
}

V melt_water(const Spot *s) {
  // the blue of the sky above, and waves of light that run down every stream towards us
  float u = s->p.x + winding(s->p.x, s->p.z),
        runs = noise(u / 1.1f, (s->p.z + 15 * now.T) / 3.6f, 285) + .22f * s->jn,
        slow = noise(u / 2.4f, (s->p.z + 9 * now.T) / 7, 298) + .2f * s->jn;
  return runs > .74f ? v3(1, .97f, .84f) : runs > .64f ? v3(.72f, .88f, .97f)
       : slow > .55f ? v3(.36f, .66f, .90f) : v3(.17f, .45f, .74f);
}

static V paint_lake(const Frame *f, const Spot *s, float deep) {
  V way = norm(sub(s->p, f->cam.o));
  float wave = noise(s->p.x / 16, s->p.z / 3.2f + .5f * now.T, 298) - .5f + .5f * s->jn;
  V sky_ = sky_colour(
      norm(v3(way.x + .04f * wave, fmaxf(.012f, fabsf(way.y) + .05f + .10f * wave), way.z)));
  float to = dot(norm(v3(way.x, 0, way.z)), norm(v3(sky_air.sun.x, 0, sky_air.sun.z)));
  V c = mix(sky_,
      to > .93f + .05f * wave   ? v3(1, .74f, .26f)
      : to > .78f + .08f * wave ? v3(1, .84f, .46f)
                                : v3(.66f, .80f, .92f),
      .72f);
  // light blue towards the banks
  c = mix(v3(.42f, .68f, .92f), c, smooth(.02f, .09f, deep + .05f * wave));
  if (wave > .30f && to > .80f) // glints
    c = v3(1, .98f, .84f);
  else if (wave < -.34f)
    c = mix(c, v3(.46f, .62f, .84f), .6f);
  return v3(clamp(c.x, 0, 1), clamp(c.y, 0, 1), clamp(c.z, 0, 1));
}

V paint_land(const Frame *f, Spot *s) {
  V p = s->p;
  float broad = noise(p.x / 90, p.z / 90, 242),
        fine = noise(p.x / 13, p.z / 13, 243) * .7f + .3f * noise(p.x / 4, p.z / 4, 244);
  V c = bare_ground(s, broad, fine);
  int on_rock = fabsf(p.x) < 135 && fabsf(p.z) < 112 && p.y > 5 && s->n.y + .1f * s->jn < .74f;
  if (on_rock) { // the castle's rock: every column its own tone, lichen, wet streaks
    float turn = atan2f(p.x, p.z) * 16,
          own = rnd(floori(turn + .8f * noise(p.y / 14, 3, 264)), 7, 264);
    c = own < .3f ? v3(.50f, .45f, .54f) : own < .72f ? v3(.62f, .56f, .58f) : v3(.72f, .65f, .60f);
    if (noise(turn * 1.7f, p.y / 38, 265) > .74f)
      c = v3(.42f, .38f, .50f);
    else if (noise(p.x / 6 + p.z / 6, p.y / 5, 266) > .84f)
      c = mix(c, v3(.62f, .62f, .40f), .5f);
  }
  float deep = s->n.y > .955f ? lake(p.x, p.z, p.y) : -1;
  if (deep > 0)
    return paint_lake(f, s, deep);
  if (deep > -.010f - .004f * s->jn)
    c = s->jn > 0 ? v3(.86f, .76f, .56f) : v3(.76f, .65f, .48f);
  if (p.y < 7 && s->n.y > .9f && melt(p.x, p.z, s->jn) > 0 && snow_isle(p, s->jn) < 0) {
    return melt_water(s);
  }
  if (p.y < 640 && s->n.y > .6f) {
    // it covers the wood's floor
    int corn = now.T > 32.5f && now.T < 55 && fields_floor(f, s, v3(-1, 0, 0)).x >= 0;
    if (!corn && deep < -.02f && wood_on_ground(p.x, p.z))
      c = fine > .5f ? v3(.34f, .50f, .26f) : v3(.26f, .42f, .28f);
    float off = river_at(p.x, p.z);
    float broadness = 15 * smooth(8.8f, 10, now.T) * smooth(14.5f, 12.5f, now.T);
    // sand, gravel, reeds: each for a stretch of the bank
    if (off < 27 && p.y < water_level(p.z) + 2.2f) {
      float kind = noise(p.x / 55, p.z / 55, 267), wet = p.y - water_level(p.z);
      c = kind > .50f ? (fine > .5f ? v3(.86f, .76f, .58f) : v3(.76f, .67f, .56f))
          : wet < .5f ? v3(.50f, .44f, .40f)
                      : c;
    }
    // the wet foot of the bank is as dark as its image in the water: so the ground's squares do not
    // cut the water's edge
    float shore = 1.7f * smooth(56, 58, now.T) * smooth(67.5f, 65.5f, now.T);
    if (shore > 0 && p.z < 1200 &&
        off < 17.6f + shore + .9f * s->jn + 1.2f * (noise(p.x / 7, p.z / 7, 304) - .5f) &&
        p.y < water_level(p.z) + 2)
      return v3(0.29f, 0.32f, 0.41f);
    // from the moment of darkness it stands high and still
    broadness += 11 * (now.T >= 102.5f ? 1 - ease(107, 110) : 0);
    float braids = off + 9 * (noise(p.x / 30, p.z / 17, 268) - .5f);
    if (broadness > 0 && off < 24 + broadness * (1 + 2 * broad) &&
        noise(p.x / 40, p.z / 14, 269) > .26f && braids < 20 + broadness * (1 + 2 * broad) &&
        p.y < 6 && p.z < 2850 && s->n.y > .9f)
      // meltwater
      return now.T > 9.5f && now.T < 13.8f
                 ? mix(melt_water(s), paint_river(f, s), smooth(12.8f, 13.8f, now.T))
                 : paint_river(f, s);
  }
  c = wood_floor(f, s, c);
  c = folk_floor(f, s, c);
  c = castle_floor(f, s, c);
  c = minster_floor(f, s, c);
  c = town_floor(f, s, c);
  c = steam_floor(f, s, c);
  V untouched = c;
  c = city_floor(f, s, c);
  // the far streets end in tongues on the hills, not in one cut edge
  if (now.T > DARKEST && fabsf(p.x) > 330 &&
      p.y > 95 + 170 * (noise(p.x / 70 + p.z / 200, p.z / 60, 289) - .5f) +
                60 * (noise(p.x / 16, p.z / 16, 290) - .5f) + 14 * s->jn)
    c = untouched;
  if (s->glow)
    return c;
  float isle = snow_isle(p, s->jn);
  if (isle > 0) { // what is left of the snow: rounded islands, blue and wet at the rim
    Spot q = *s;
    q.n.y = .29f; // coat() lays none of its own on it
    q.tone = s->tone == 0 && isle > .010f ? 0 : 1;
    return coat(f, &q,
        isle < .010f
            ? v3(.66f, .74f, .90f)
            : mix(v3(1.10f, .92f, .94f), v3(.99f, .97f, .96f), smooth(10.5f, 11.5f, now.T)));
  }
  // wet bars, lit from the right
  if (now.T > THAWS && now.T < 13.4f && p.z < -150 && p.z > -640 && fabsf(p.x) < 300 && p.y < 7) {
    float r = sqrtf(p.x * p.x + (p.z + 420) * (p.z + 420)),
          side = braid(p.x + .9f, p.z) - braid(p.x - .9f, p.z);
    if (r > 3 + 1.5f * s->jn && fine < 1.1f * smooth(13.4f, 12.5f, now.T)) {
      Spot q = *s;
      q.tone = side + .03f * s->jn < -.01f && r > 6 ? 0 : 1;
      if (now.T < 12.6f) { // stones, sand and what the water has just left
        float grain = noise(p.x / 2.2f, p.z / 3.6f, 286) + .2f * s->jn;
        V bar = grain > .62f   ? v3(.80f, .68f, .55f)
                : grain > .40f ? v3(.68f, .56f, .47f)
                               : v3(.56f, .46f, .42f);
        if (q.tone == 0)
          bar = mulv(bar, v3(.58f, .74f, 1.02f)); // the low sun is orange enough
        c = now.T < 11.25f || c.y < c.x + .02f ? bar : c; // the green keeps its own colour
      }
      return coat(f, &q, c);
    }
  }
  // on the floor of the valley one calm blanket, with soft drifts
  if (now.T > 113.2f && now.T < 117 && p.y < 45 && s->n.y > .6f) {
    float lies = clamp(
        (2.5f * smooth(113.2f, 114.8f, now.T) - .75f * broad - .25f * fine - .35f) / .35f, 0, 1);
    if (lies > 0)
      return last_snow(f, s, c, lies);
  }
  // on the slopes the snow closes in broad fields, not flake by flake
  float lies =
      now.T > 113 && p.y > 45 && s->n.y + .35f * s->jn > .42f
          ? clamp(
                (2.2f * smooth(113, 114.4f, now.T) - .75f * broad - .25f * fine - .5f) / .45f, 0, 1)
          : 0;
  int laid = lies > 0;
  if (laid) // the same white as in coat()
    c = mix(c,
        mulv(s->jn > .22f ? v3(.88f, .93f, 1) : v3(.96f, .97f, 1),
            mix(v3(1, 1, 1), v3(1.16f, .87f, .99f), smooth(114.5f, 117, now.T))),
        lies);
  // and the light lies on it in one piece, not tile by tile
  if (now.T > 105.8f && now.T < 116.5f && s->tone < 2 && p.y > 45 && p.z < 2600 &&
      .8f * broad + .2f * fine > 1.2f * smooth(115.2f, 116.5f, now.T) - .1f) {
    Spot q = *s;
    q.tone = dot(s->n, f->sun) + .10f * (broad - .5f) > f->lit_from - .05f ? 0 : 1;
    if (laid)
      q.n.y = .29f; // too steep for coat() to put its moss and flakes on top of it
    return coat(f, &q, c);
  }
  // the moon on the mills' hill, in strokes as on the other slopes, not one round patch
  if (now.T > DARKEST && now.T < 115 && s->tone == 0 && p.y > 8 &&
      (p.x + 430) * (p.x + 430) + (p.z + 300) * (p.z + 300) < 110 * 110) {
    float streak = noise((p.x - p.z) / 7, (p.x + p.z) / 34 + p.y / 9, 279) + .25f * s->jn;
    if (streak > .40f) {
      Spot q = *s;
      q.tone = 1;
      return coat(f, &q, c);
    }
  }
  return coat(f, s, c);
}

