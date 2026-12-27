// glow.c: the carpet of light over the whole valley, ordered like a weave; and the fireworks
#include "city.h"
#include "build.h"
#include "land.h"

// ---- the bursts of the fireworks, one a beat ----------------------------------------------------
typedef struct { float x, y, z, size; int ink, willow; } Burst;
// seven one by one; on the eighth beat, 41.4, the last three at once, the largest of all
enum { BEATS = 7, BURSTS = 10 };
#define BURST_AT(k) (at(40, 1) + ((k) < BEATS ? (k) : BEATS) * BEAT)
static const Burst bursts[BURSTS] = {{-190, 335, 1084, 300, 0, 0}, {665, 440, 1090, 200, 1, 0},
    {-37, 560, 1654, 440, 3, 1}, {317, 400, 968, 185, 2, 0}, {-620, 690, 900, 370, 1, 0},
    {640, 610, 900, 260, 0, 1}, {-210, 510, 560, 190, 2, 0}, {-560, 560, 1000, 470, 1, 0},
    {40, 620, 1200, 660, 3, 1}, {640, 560, 1000, 470, 2, 0}};
// small ones between the beats, low over the far city; they throw no light. The last number: when
enum { SMALL = 8 };
static const Burst small_ones[SMALL] = {{420, 235, 1600, 190, 4, 0}, {-520, 255, 1400, 160, 3, 0},
    {250, 290, 1700, 215, 5, 0}, {-330, 215, 1300, 140, 4, 0}, {720, 265, 1450, 205, 5, 0},
    {840, 200, 1380, 130, 3, 0}, {-700, 250, 1500, 185, 2, 0}, {120, 230, 1600, 175, 4, 0}};
static const float small_at[SMALL] = {
    98.35f, 98.95f, 99.7f, 100.2f, 100.85f, 100.95f, 101.32f, 101.5f};
static const V burst_inks[6][2] = {{{1, .84f, .42f}, {1, .50f, .14f}},
    {{.70f, .96f, 1}, {.22f, .62f, 1}}, {{1, .56f, .80f}, {1, .16f, .54f}},
    {{1, .98f, .88f}, {1, .76f, .36f}}, {{.80f, 1, .66f}, {.26f, .86f, .48f}},
    {{.90f, .78f, 1}, {.62f, .36f, 1}}};

// ---- the weave ----------------------------------------------------------------------------------
// Two numbers for every place: u across the valley, v up the valley. Every road is a line of one or
// the other. The long roads (u) draw together towards the notch between the peaks, the cross roads
// (v) are shallow arcs.
#define LONG 150.f  // from one long road to the next
#define CROSS 130.f // from one cross road to the next
enum { U0 = -8, U1 = 8, V0 = -11, V1 = 28 };
static float squeeze(float z) { return 1 - .34f * smooth(300, 3600, z); }
static float drift(float z) { return 55 * sinf(z * .0017f + .6f) * smooth(100, 900, fabsf(z)); }
static float arc(float x) { return -.00011f * x * x + 16 * sinf(x * .0052f); }
static V weave(float u, float v) {
  float x = 0, z = v;
  for (int i = 0; i < 4; i++)
    x = u * squeeze(z) + drift(z), z = v + arc(x);
  return v3(x, 0, z);
}
static V unweave(float x, float z) { return v3((x - drift(z)) / squeeze(z), 0, z - arc(x)); }
static int is_big(int k) { return k % 3 == 0; } // every third long road is a main one

// one quarter a beat, each in blocks of its own, outward from the bridge
static float quarter_born(float x, float z) {
  float d = sqrtf(x * x + (z + 300) * (z + 300)), q = rnd(floori(x / 400), floori(z / 400), 89);
  return at(34, 1) + BEAT * floorf(clamp(d / 330 + 1.8f * (q - .5f), 0, 7)) +
         .33f * noise(x / 130, z / 130, 88);
}
// at the end of the valley the streets stop at the foot of the mountain
static float highest(float z) { return lerp(320, 60, smooth(1300, 2200, z)); }
static int may_build(float x, float z, float y) {
  if (y > highest(z) || z < -1450 || z > 3700 || river_at(x, z) < 26 || in_old_town(x, z))
    return 0;
  if (x * x / (128 * 128.f) + z * z / (103 * 103.f) < 1)
    return 0; // the rock
  return !(x > -482 && x < 282 && z < -300 && z > -850);
}
static int suburb_of_town(float x, float z) {
  return (x > 175 && x < 440 && z > -262 && z < 185) ||
         (x > -335 && x < -170 && z > -270 && z < 130) ||
         (z < -255 && z > -345 && x > -265 && x < 195);
}
static int old_houses(float x, float z) { // where they stand too close for a road
  return (x > 255 && x < 442 && z > -265 && z < 165) ||
         (x > -325 && x < -235 && z > -180 && z < 135);
}
// 0 park .. 1 dense: what stands between four roads
static float density(int i, int j) {
  float r = rnd(i, j, 150);
  return r < .13f ? 0 : r < .22f ? 1.5f : .45f + .5f * rnd(i, j, 151);
}

// ---- the lights ---------------------------------------------------------------------------------
typedef struct { V p; float born, size; int ink; } Light;
// na, nb: one metre across the road, along the ground
typedef struct { V a, b, na, nb; float born, wide; } String;
// luck: its number before any was shortened
typedef struct { V foot, X, Z; float h, born; int id, luck; } Row;
enum {
  MAX_LIGHTS = 34000, MAX_STRINGS = 5000, MAX_ROWS = 4200, ROAD_STEPS = 260, ROADS = U1 - U0 + 1
};
static Light lights[MAX_LIGHTS];
static String strings[MAX_STRINGS];
static Row rows[MAX_ROWS];
static V roads[ROADS][ROAD_STEPS];     // the long roads, every 20 m of v, for the cars
static uint8_t road_free[ROADS][ROAD_STEPS];
static int n_lights, n_strings, n_rows;
enum { MAX_MIRRORS = 1000 };
static V mirrors[MAX_MIRRORS]; // where the river's edge gives back the lamps of its quays
static int n_mirrors;

static void light(V p, float size, int ink) {
  if (n_lights < MAX_LIGHTS)
    lights[n_lights++] = (Light){p, quarter_born(p.x, p.z), size, ink};
}
static int place(float u, float v, float up, V *p) { // 1 if lights may stand there
  *p = weave(u, v), p->y = ground_at(p->x, p->z);
  if (!may_build(p->x, p->z, p->y) || ground_up(p->x, p->z).y < .80f)
    return 0;
  p->y += up;
  return 1;
}
// one metre across a road that runs this way, up or down with the ground
static V aslope(V p, V along) {
  V n = norm(v3(along.z, 0, -along.x));
  if (river_at(p.x, p.z) < 34)
    return n; // a bridge is level
  float rise_to = ground_at(p.x + 7 * n.x, p.z + 7 * n.z) - ground_at(p.x - 7 * n.x, p.z - 7 * n.z);
  n.y = clamp(rise_to / 14, -.5f, .5f);
  return n;
}
static void string(V a, V b, V way_a, V way_b, float wide) {
  if (n_strings < MAX_STRINGS)
    strings[n_strings++] =
        (String){a, b, aslope(a, way_a), aslope(b, way_b), quarter_born(a.x, a.z), wide};
}

// The great roads: they leave the avenue at the stone along a cross street, cross the river and
// run up the valley through the new quarters; the third one passes the old town in the north
enum { GREATS = 3, GREAT_POINTS = 18, GREAT_STEPS = 520 };
static const float great[GREATS][GREAT_POINTS][2] = {
    {{0, -415}, {-60, -415}, {-112, -415}, {-129, -406}, {-133, -385}, {-136, -350}, {-164, -318},
     {-210, -304}, {-262, -294}, {-312, -268}, {-366, -205}, {-420, -110},
     {-480, 180}, {-470, 520}, {-400, 1000}, {-330, 1500}, {-200, 2300}},
    {{0, -415}, {60, -415}, {130, -415}, {230, -412}, {330, -392}, {450, -250}, {480, 40},
     {470, 400}, {380, 800}, {300, 1200}, {190, 2100}},
    {{478, 186}, {400, 192}, {330, 196}, {250, 205}, {120, 212}, {1, 208}, {-150, 197}}};
static V great_way[GREATS][GREAT_STEPS]; // every 7 m, y 0
static int great_long[GREATS];
static V level_of(V a) { return v3(a.x, 0, a.z); }
#define GREAT_HALF 8.f
static void plan_great(void) {
  for (int r = 0; r < GREATS; r++) {
    int n = 0, all = 1;
    while (all < GREAT_POINTS && great[r][all][0] != 0)
      all++;
    for (int k = 0; k < all - 1; k++) {
      const float *a = great[r][k ? k - 1 : 0], *b = great[r][k], *c = great[r][k + 1];
      const float *d = great[r][k < all - 2 ? k + 2 : all - 1];
      float L = hypotf(c[0] - b[0], c[1] - b[1]);
      for (float s = 0; s < L && n < GREAT_STEPS; s += 7) {
        float t = s / L, w0 = -.5f * t + t * t - .5f * t * t * t,
              w1 = 1 - 2.5f * t * t + 1.5f * t * t * t;
        float w2 = .5f * t + 2 * t * t - 1.5f * t * t * t, w3 = -.5f * t * t + .5f * t * t * t;
        great_way[r][n++] = v3(w0 * a[0] + w1 * b[0] + w2 * c[0] + w3 * d[0], 0,
                               w0 * a[1] + w1 * b[1] + w2 * c[1] + w3 * d[1]);
      }
    }
    great_long[r] = n;
  }
}
static float great_gap(float x, float z) { // metres to the kerb of the nearest great road
  float best = 1e9f;
  for (int r = 0; r < GREATS; r++)
    for (int k = 0; k < great_long[r]; k++) {
      float dx = x - great_way[r][k].x, dz = z - great_way[r][k].z;
      best = fminf(best, dx * dx + dz * dz);
    }
  return sqrtf(best) - GREAT_HALF;
}
float city_road_gap(float x, float z) {
  if (!great_long[0])
    plan_great();
  V w = unweave(x, z);
  float a = w.x / LONG, b = w.z / CROSS;
  float da = fabsf(a - roundf(a)) * LONG * squeeze(z) - (is_big((int)roundf(a)) ? 11 : 6);
  float db = fabsf(b - roundf(b)) * CROSS - 6;
  return fminf(great_gap(x, z), fminf(da, db));
}

// ---- where a row has room -----------------------------------------------------------------------
typedef struct { float x, z, w, d; V u; } Plot; // middle, half sizes, the direction of w
static int meet(const Plot *a, const Plot *b) { // no line passes between them
  const Plot *q[2] = {a, b};
  for (int i = 0; i < 4; i++) {
    V u = q[i / 2]->u, n = i & 1 ? v3(-u.z, 0, u.x) : u;
    float reach = 0;
    for (int k = 0; k < 2; k++)
      reach += q[k]->w * fabsf(dot(n, q[k]->u)) +
               q[k]->d * fabsf(n.z * q[k]->u.x - n.x * q[k]->u.z);
    if (fabsf(n.x * (a->x - b->x) + n.z * (a->z - b->z)) >= reach)
      return 0;
  }
  return 1;
}
enum { MAX_NEAR = 24, SLICES = 64 };
typedef struct { float from, to; } Stretch;
static Plot near_plots[MAX_NEAR]; // the towers round the row in question, 4 m larger
static int n_near;
static void look_round(V o) {
  float t[5];
  n_near = 0;
  for (int i = 0; city_tower_plan(i, t); i++)
    if (hypotf(t[0] - o.x, t[1] - o.z) < 75 && n_near < MAX_NEAR)
      near_plots[n_near++] = (Plot){t[0], t[1], t[2] + 4, t[3] + 4, v3(cosf(t[4]), 0, sinf(t[4]))};
}
// the two longest stretches of a row where nothing stands in its way; gives their length
static float free_stretches(V o, V u, float half, float deep, int by_road, Stretch out[2]) {
  V n = v3(-u.z, 0, u.x);
  float from = -half, sum = 0;
  out[0] = out[1] = (Stretch){0, 0};
  for (int i = 0; i <= SLICES; i++) {
    float s = half * (2 * (i + .5f) / SLICES - 1);
    Plot slice = {o.x + s * u.x, o.z + s * u.z, half / SLICES, deep, u};
    int blocked = i == SLICES;
    for (int k = 0; k < n_near && !blocked; k++)
      blocked = meet(&slice, &near_plots[k]);
    for (int e = -1; e <= 1 && by_road && !blocked; e++)
      blocked = great_gap(slice.x + e * deep * n.x, slice.z + e * deep * n.z) < 6;
    if (!blocked)
      continue;
    float to = half * (2.f * i / SLICES - 1);
    if (to - from >= 13) {
      int k = out[0].to - out[0].from < out[1].to - out[1].from ? 0 : 1;
      if (to - from > out[k].to - out[k].from)
        out[k] = (Stretch){from, to};
    }
    from = half * (2.f * (i + 1) / SLICES - 1);
  }
  for (int k = 0; k < 2; k++)
    sum += out[k].to - out[k].from;
  return sum;
}
// whole, or moved aside, shortened, parted
static void add_rows(V o, V A, V B, float h, int id, int luck) {
  V u = norm(B), n = norm(A);
  float half = len(B), deep = len(A), best = 0, aside = 0;
  int by_road = great_gap(o.x, o.z) < half + 30;
  Stretch now_[2], keep[2] = {{0, 0}, {0, 0}};
  look_round(o);
  // one that moved aside must not meet its neighbour
  for (int i = n_rows - 1; i >= 0 && n_near < MAX_NEAR; i--)
    if (hypotf(rows[i].foot.x - o.x, rows[i].foot.z - o.z) < 75)
      near_plots[n_near++] = (Plot){rows[i].foot.x, rows[i].foot.z, len(rows[i].X) + 3,
                                    len(rows[i].Z) + 2, norm(rows[i].X)};
  static const float moves[] = {0, 4, -4, 8, -8};
  for (int i = 0; i < COUNT(moves) && best < 2 * half - .5f; i++) {
    float all = free_stretches(mad(o, n, moves[i]), u, half, deep, by_road, now_) -
        .5f * fabsf(moves[i]);
    if (all > best)
      best = all, aside = moves[i], keep[0] = now_[0], keep[1] = now_[1];
  }
  for (int k = 0; k < 2; k++) {
    float l = .5f * (keep[k].to - keep[k].from);
    if (l <= 0 || n_rows == MAX_ROWS)
      continue;
    V m = mad(mad(o, n, aside), u, .5f * (keep[k].to + keep[k].from));
    V b = l > half - .1f ? B : mul(u, l);
    if (fabsf(m.x) < 200 && m.z > 0 && m.z - l < 180)
      continue; // there the old town ends
    m.y = fminf(ground_at(m.x - b.x, m.z - b.z), ground_at(m.x + b.x, m.z + b.z)) - 1;
    rows[n_rows++] = (Row){m, A, b, h, quarter_born(o.x, o.z), id & 32767, luck};
  }
}
// ---- the gaps beside the great roads and between the towers -------------------------------------
// is there room for a house that runs along u, with air round it?
static int row_fits(V o, V u, float half, float deep, int parks) {
  V n = v3(-u.z, 0, u.x), b = mul(u, half);
  o.y = fminf(ground_at(o.x - b.x, o.z - b.z), ground_at(o.x + b.x, o.z + b.z));
  if (!may_build(o.x, o.z, o.y) || (suburb_of_town(o.x, o.z) && o.z < 176) ||
      ground_up(o.x, o.z).y < .86f || river_at(o.x, o.z) < 48 || o.y > 200 ||
      (fabsf(o.x) < 200 && o.z > 0 && o.z < 182) || (o.x > -300 && o.x < 100 && o.z < -225))
    return 0;
  V w = unweave(o.x, o.z);
  float kind = density(floori(w.x / LONG), floori(w.z / CROSS));
  if (!parks && (kind <= 0 || kind > 1))
    return 0; // a park or a square
  Plot own = {o.x, o.z, half + 4, deep + 4, u};
  for (int i = 0; i < n_rows; i++) {
    const Row *r = &rows[i];
    float dx = r->foot.x - o.x, dz = r->foot.z - o.z;
    if (dx * dx + dz * dz > 60 * 60)
      continue;
    Plot other = {r->foot.x, r->foot.z, len(r->X), len(r->Z), norm(r->X)};
    if (meet(&own, &other))
      return 0;
  }
  float t[5];
  for (int i = 0; city_tower_plan(i, t); i++) {
    Plot other = {t[0], t[1], t[2], t[3], v3(cosf(t[4]), 0, sinf(t[4]))};
    if (hypotf(t[0] - o.x, t[1] - o.z) < 60 && meet(&own, &other))
      return 0;
  }
  for (int e = 0; e < 9; e++) {
    V p = mad(mad(o, u, half * (e % 3 - 1)), n, deep * (e / 3 - 1));
    if (city_road_gap(p.x, p.z) < 4 || great_gap(p.x, p.z) < 7.5f)
      return 0;
  }
  return 1;
}
static int fill(V o, V u, float half, float deep, float h, int luck, int parks) {
  if (n_rows == MAX_ROWS || !row_fits(o, u, half, deep, parks))
    return 0;
  V b = mul(u, half);
  o.y = fminf(ground_at(o.x - b.x, o.z - b.z), ground_at(o.x + b.x, o.z + b.z)) - 1;
  rows[n_rows++] = (Row){o, mul(v3(-u.z, 0, u.x), deep), b, h, quarter_born(o.x, o.z),
                         28000 + luck % 4000, luck};
  return 1;
}
static V up_the_valley(V o) {
  V w = unweave(o.x, o.z);
  return level_of(norm(sub(weave(w.x, w.z + 5), weave(w.x, w.z - 5))));
}
static void fill_gaps(int luck) {
  static const float kerbs[] = {16, 12, 9, 7.5f, 6}, halves[] = {9, 7.5f, 6};
  for (int line = 0; line < 2; line++) // two rows of houses along each great road
    for (int r = 0; r < GREATS; r++)
      for (int k = 1; k + 1 < great_long[r]; k++)
        for (int side = -1; side <= 1; side += 2) {
          V u = norm(sub(great_way[r][k + 1], great_way[r][k - 1])), n = v3(-u.z, 0, u.x);
          V o = mad(great_way[r][k], n, side * (GREAT_HALF + 14 + 22 * line));
          float tall = 1 - .6f * smooth(300, 1900, hypotf(o.x, o.z));
          for (int i = 0; i < COUNT(kerbs); i++)
            if (fill(o, u, kerbs[i], 5.5f, 7 + (4 + 11 * rnd(luck, 7, 163)) * tall, luck, 1)) {
              luck++;
              break;
            }
        }
  for (int r = 0; r < GREATS; r++) // what is still free behind them
    for (int k = 1; k + 1 < great_long[r]; k++)
      for (int i = -8; i <= 8; i++) {
        V u = norm(sub(great_way[r][k + 1], great_way[r][k - 1])), n = v3(-u.z, 0, u.x);
        V o = mad(great_way[r][k], n, i * 9 + (i > 0 ? 14 : -14));
        float tall = 1 - .6f * smooth(300, 1900, hypotf(o.x, o.z));
        luck += fill(o, up_the_valley(o), halves[k % 3], 5.5f,
                     7 + (3 + 10 * rnd(luck, 7, 163)) * tall, luck, 0);
      }
  float t[5];
  for (int i = 0; city_tower_plan(i, t); i++) { // short ones and low courts between the towers
    if (t[0] > -500 && t[0] < 300 && t[1] < -300)
      continue; // the avenue and its streets
    for (int k = 0; k < 90; k++) {
      float a = 2.399963f * k, far = 13 + 4.2f * sqrtf(k);
      V o = v3(t[0] + far * cosf(a), 0, t[1] + far * sinf(a)), u = up_the_valley(o);
      if (fill(o, u, halves[k % 3], 5.5f, 7 + 10 * rnd(luck, 7, 163), luck, 1) ||
          fill(o, u, 5, 5, 4.5f, luck, 1))
        luck++;
    }
  }
}
void city_plan_carpet(void) {
  n_lights = n_strings = n_rows = n_mirrors = 0;
  V p, q;
  for (int i = U0; i <= U1; i++) { // the long roads
    int big = is_big(i);
    float last = -1e9f;
    for (int k = 0; k < ROAD_STEPS; k++) {
      float v = -1450 + 20.f * k;
      V *here = &roads[i - U0][k];
      road_free[i - U0][k] = place(i * LONG, v, 1.6f, here) && !old_houses(here->x, here->z);
      if (road_free[i - U0][k] && k % 2 == 0 && k > 1 && road_free[i - U0][k - 1] &&
          road_free[i - U0][k - 2])
        string(roads[i - U0][k - 2], roads[i - U0][k], sub(roads[i - U0][k], roads[i - U0][k - 2]),
               sub(roads[i - U0][k], roads[i - U0][k - 2]), big ? 11 : 5);
    }
    for (float v = -1450; v < 3750; v += 11 + 5 * smooth(400, 2600, v)) {
      if (!place(i * LONG, v, 7, &p) || v - last < 1)
        continue;
      last = v;
      if (big) // two rows of lamps
        for (int e = -1; e <= 1; e += 2)
          light(add(p, v3(9.f * e, 0, 0)), 1.25f, 1);
      else
        light(p, 1, 0);
    }
  }
  for (int j = V0; j <= V1; j++) { // the cross roads
    int big = j % 4 == 0;
    int had = 0;
    for (float u = U0 * LONG; u <= U1 * LONG; u += 40) {
      int has = place(u, j * CROSS, 1.6f, &p) && !old_houses(p.x, p.z); // its houses stand closer
      if (has && had)
        string(q, p, sub(p, q), sub(p, q), big ? 9 : 4);
      had = has, q = p;
    }
    for (float u = U0 * LONG; u <= U1 * LONG; u += 13 + 6 * smooth(5, 24, (float)j))
      if (place(u, j * CROSS, 7, &p))
        light(p, big ? 1.2f : .95f, big ? 1 : 0);
  }
  plan_great();
  for (int r = 0; r < GREATS; r++) {
    V way = v3(0, 0, 0);
    for (int k = 0, had = -1, lamps = 0; k < great_long[r]; k++) {
      p = great_way[r][k];
      // over the river on a bridge
      p.y = fmaxf(ground_at(p.x, p.z), river_at(p.x, p.z) < 24 ? 5 : -10) + 2;
      if (fabsf(p.x) < 34 && p.z < -300) {
        had = -1;
        continue; // the avenue has its own lamps
      }
      V to = sub(great_way[r][k + 1 < great_long[r] ? k + 1 : k], great_way[r][k ? k - 1 : 0]);
      float bend = had < 0 ? 0 : acosf(clamp(dot(norm(level_of(way)), norm(level_of(to))), -1, 1));
      int here = had < 0 || k - had >= 4 || bend > .16f; // short pieces where it turns
      if (had >= 0 && here) {
        V n = norm(v3(to.z, 0, -to.x));
        // narrow between the towers
        string(q, p, way, to, q.z < -395 && fabsf(q.x) < 115 ? 12 : 2 * GREAT_HALF);
        if (k - lamps >= 4)
          lamps = k, light(add(p, add(mul(n, -9), v3(0, 6, 0))), 1.35f, 1),
          light(add(p, add(mul(n, 9), v3(0, 6, 0))), 1.35f, 1);
      }
      if (here)
        had = k, q = p, way = to;
    }
  }
  for (float x = -176; x < 262; x += 15) // the lamps of the old town, amber
    for (float z = -260; z < 164; z += 15) {
      int id = (int)(x + 200) * 512 + (int)(z + 300);
      float px = x + 9 * rnd(id, 8, 153), pz = z + 9 * rnd(id, 9, 153);
      if (in_old_town(px, pz) && px * px / (126 * 126.f) + pz * pz / (101 * 101.f) > 1 &&
          river_at(px, pz) > 24)
        light(v3(px, ground_at(px, pz) + 8, pz), 1.05f, 5);
    }
  for (int side = -1; side <= 1; side += 2) // both quays of the river
    for (float z = -1300; z < 2900; z += 13) {
      float best = 1e9f, bx = 0; // where the bank is, by looking for it
      for (float x = -330; x < 330; x += 3) {
        float d = fabsf(river_at(x, z) - 29);
        int right = river_at(x + 2, z) > river_at(x - 2, z);
        if (right == (side > 0) && d < best)
          best = d, bx = x;
      }
      if (best < 3 && fabsf(bx) > 9 && n_mirrors < MAX_MIRRORS)
        mirrors[n_mirrors++] = v3(bx, water_level(z) + .25f, z);
      if (best < 3 && fabsf(bx) > 9)
        light(v3(bx, ground_at(bx, z) + 6, z), 1.15f, 1);
    }
  int luck = 0;
  for (int i = U0; i < U1; i++) // what lies between the roads
    for (int j = V0; j < V1; j++) {
      float much = density(i, j), thin = 1 - .55f * smooth(6, 26, (float)j);
      int cool = rnd(i, j, 152) < .16f, square = much > 1.2f;
      if (much == 0)
        continue;
      for (int a = 0; a < 8; a++) // small windows and yard lamps, in rows along the blocks
        for (int b = 0; b < 5; b++) {
          int id = (i + 20) * 4096 + (j + 20) * 64 + a * 8 + b;
          if (rnd(id, 1, 153) > (square ? .95f : much * .8f) * thin)
            continue;
          float jit = square ? 0 : 5;
          if (!place((i + (a + 1) / 9.f) * LONG + jit * (rnd(id, 2, 153) - .5f),
                  (j + (b + 1) / 6.f) * CROSS + jit * (rnd(id, 3, 153) - .5f), 9, &p))
            continue;
          float r = rnd(id, 4, 153);
          light(p, square ? 1.05f : .62f + .2f * r,
              square      ? 1
              : cool      ? 2
              : r > .985f ? 3
              : r > .9f   ? 2
                          : 4);
        }
      // the houses themselves: long rows round the edge of the block
      V c = weave((i + .5f) * LONG, (j + .5f) * CROSS),
        cu = weave((i + .6f) * LONG, (j + .5f) * CROSS),
        cv = weave((i + .5f) * LONG, (j + .6f) * CROSS);
      V X = norm(sub(cu, c)), Z = norm(sub(cv, c));
      float wide = LONG * squeeze(c.z),
            tall = 1 - .6f * smooth(300, 1900, sqrtf(c.x * c.x + c.z * c.z));
      for (int k = 0; k < 6; k++) {
        int id = (i + 20) * 4096 + (j + 20) * 64 + k;
        if (square ? k != 0 : rnd(id, 5, 153) < .12f)
          continue;
        V o = k < 4 ? add(add(c, mul(X, (k & 1 ? .32f : -.32f) * wide)), mul(Z, k & 2 ? 28 : -28))
                    : add(c, mul(X, (k & 1 ? .10f : -.10f) * wide));
        V A = k < 4 ? mul(X, 7) : mul(X, 6),
          B = k < 4 ? mul(Z, 17 + 6 * rnd(id, 6, 153)) : mul(Z, 30);
        float y = fminf(ground_at(o.x - B.x, o.z - B.z), ground_at(o.x + B.x, o.z + B.z));
        if (!may_build(o.x, o.z, y) || suburb_of_town(o.x, o.z) || ground_up(o.x, o.z).y < .86f ||
            river_at(o.x, o.z) < 48 || y > 200 || n_rows == MAX_ROWS)
          continue;
        add_rows(o, A, B, 7 + (5 + 14 * rnd(id, 7, 153)) * tall, id, luck++);
      }
    }
  fill_gaps(luck);
}
static void dark_river(Frame *f) { // a skin on the land's river while the city burns
  if (now.T < at(38, 1) || now.T >= CITY_OUT)
    return;
  for (float s = 1200; s < 5600; s += 14) {
    V a = river_point(s, -20.5f), b = river_point(s, 20.5f), c = river_point(s + 14, 20.5f),
      d = river_point(s + 14, -20.5f);
    if (!seen(f, a, 45))
      continue;
    a.y += .14f, b.y += .14f, c.y += .14f, d.y += .14f;
    quad(f, a, b, c, d, v3(0, 1, 0), part(CITY_WATER, GRAIN_X, 1));
  }
}
// black, a little of the sky, and every burst of the fireworks upside down
V city_paint_water(const Frame *f, Spot *s) {
  V flat = norm(v3(s->p.x - f->cam.o.x, 0, s->p.z - f->cam.o.z)),
    c = add(v3(.055f, .045f, .15f), mul(f->sky.band[4], .16f));
  float wave = noise(s->p.x / 7, s->p.z / 2.5f + now.T, 159) - .5f + .5f * s->jn;
  c = mul(c, 1 + .6f * wave);
  for (int k = 0; k < BURSTS; k++) {
    float t = now.T - BURST_AT(k);
    if (t < 0 || t > 1.6f)
      continue;
    V to = norm(v3(bursts[k].x - f->cam.o.x, 0, bursts[k].z - f->cam.o.z));
    float off = acosf(clamp(dot(flat, to), -1, 1)) + .10f * wave;
    if (off < .16f * smooth(0, .3f, t) &&
        noise(s->p.x / 9, s->p.z / 3.5f, 160 + k) > .36f + .3f * t)
      c = mix(c, burst_inks[bursts[k].ink][k & 1],
          .85f * (k < BEATS ? 1 - t / 1.6f : 1 - smooth(.30f, .60f, t)));
  }
  s->glow = 1;
  return c;
}
static const V light_inks[6] = {{1, .70f, .28f}, {1, .92f, .66f}, {.58f, .88f, 1}, {1, .22f, .58f},
    {1, .64f, .28f}, {1, .56f, .16f}};

void city_carpet(Frame *f) {
  if (now.T < at(34, 1) || now.T > 117)
    return;
  dark_river(f);
  for (int i = 0; i < n_rows; i++) {
    const Row *r = &rows[i];
    float up = life(r->born - .12f, .33f, 113.2f + 2 * rnd(r->luck, 1, 91), 1);
    if (up <= 0 || !seen(f, add(r->foot, v3(0, 8, 0)), 36))
      continue;
    float s = clamp(up * 3, 0, 1);
    Part wall = part(CITY_SMALL, GRAIN_X, r->id),
         roof = part(CITY_SMALL, GRAIN_X, 40000 + r->id % 1000);
    float ruin = smooth(106.5f, 108.5f, now.T);
    // in the first black after the lights half of them become wood
    if (now.T > 102.55f + .4f * rnd(r->luck, 5, 91) &&
        (r->foot.y > 32 || rnd(r->luck, 4, 91) < .45f))
      continue;
    if (ruin <= 0 || len(sub(r->foot, f->cam.o)) > 1500) {
      block(f, r->foot, mul(r->X, s), mul(r->Z, s),
            r->h * (up - .35f * ruin * rnd(r->luck, 2, 91)), 0, r->id, wall, roof);
      continue;
    }
    // seven centuries later: some houses of the row stand, others are heaps
    int along = len(r->X) > len(r->Z);
    V axis = along ? r->X : r->Z;
    for (int k = 0; k < 5; k++) {
      float left = rnd(r->luck * 5 + k, 3, 91),
            high = r->h * up * lerp(1, left < .3f ? .12f : .35f + .65f * left, ruin);
      V o = add(r->foot, mul(axis, -.8f + .4f * k)), x = along ? mul(r->X, .2f) : r->X,
        z = along ? r->Z : mul(r->Z, .2f);
      block(f, o, x, z, high, 0, r->id + k * 7, wall, roof);
    }
  }
}
static V river_mid_from(V a) { // from a bank to the middle of the water
  float e = 3;
  return norm(v3(river_at(a.x - e, a.z) - river_at(a.x + e, a.z), 0,
      river_at(a.x, a.z - e) - river_at(a.x, a.z + e)));
}
// A strip of light on the ground. A line of the engine is as near all over as its middle is, so
// a wide one would lie on the wall before it: here it is made of narrow lanes, each where it lies
static void strip(Frame *f, const String *s, float wide, V c, Pen pen) {
  const Cam *cam = &f->cam;
  V pa = sub(s->a, cam->o), pb = sub(s->b, cam->o);
  float da = dot(pa, cam->F), db = dot(pb, cam->F), unit = cam->cy / 540;
  float px = da > 2 && db > 2 ? wide * cam->f * 2 / (da + db) : 0;
  int lanes = (int)clamp(ceilf(px / unit / 3), 1, 7);
  if (lanes == 1 || px < pen.min * unit * 1.2f) {
    draw_line(f, s->a, s->b, wide, c, pen);
    return;
  }
  float xa = dot(pa, cam->R) / da, ya = dot(pa, cam->U) / da, xb = dot(pb, cam->R) / db,
      yb = dot(pb, cam->U) / db;
  float out[2];
  // how far a metre across the road goes in the picture, seen from the line's side
  for (int e = 0; e < 2; e++) {
    V n = e ? s->nb : s->na;
    float x = e ? xb : xa, y = e ? yb : ya, t = dot(n, cam->F);
    float nx = dot(n, cam->R) - x * t, ny = dot(n, cam->U) - y * t;
    V w = v3(-n.z, 0, n.x); // along the road: the next piece starts with the same, so they meet
    float dx = dot(w, cam->R) - x * dot(w, cam->F), dy = dot(w, cam->U) - y * dot(w, cam->F);
    float side = (nx * dy - ny * dx) / (sqrtf(dx * dx + dy * dy) + 1e-6f);
    out[e] = 1 / (side < 0 ? fminf(side, -.12f) : fmaxf(side, .12f));
  }
  float one = wide / lanes, more = .4f * wide / px;
  pen.min = .05f;
  for (int k = 0; k < lanes; k++) {
    float off = (k + .5f) * one - .5f * wide;
    draw_line(f, mad(s->a, s->na, off * out[0]), mad(s->b, s->nb, off * out[1]), one + more, c,
        pen);
  }
}
void city_carpet_over(Frame *f) {
  float T = now.T, beat = (T - at(40, 1)) / BEAT,
        pulse = T > at(40, 1) ? 1 + .06f * expf(-3.5f * (beat - floorf(beat))) : 1;
  float full = (.86f + .34f * smooth(at(39, 1), at(40, 1), T)) * pulse;
  for (int i = 0; i < n_strings; i++) { // the glow along the roads
    const String *s = &strings[i];
    float up = smooth(s->born, s->born + .3f, T);
    if (up <= 0 || !city_lit(s->a) || !seen(f, s->a, 45))
      continue;
    int big = s->wide > 8;
    // it lies on the ground
    float hx = s->a.x - f->cam.o.x, hz = s->a.z - f->cam.o.z,
          flat = clamp(1.3f * (f->cam.o.y - s->a.y) / sqrtf(hx * hx + hz * hz + 1), 0, 1);
    if (flat <= 0)
      continue;
    strip(f, s, s->wide * flat * up * full, v3(1, .46f, .12f),
          (Pen){.min = big ? 1 + 2.6f * smooth(.1f, .35f, flat) : 1.3f, .fade = big ? .26f : .44f});
    if (big)
      strip(f, s, .42f * s->wide * flat * up * full, v3(1, .84f, .46f),
            (Pen){.min = .6f + 1.2f * smooth(.1f, .35f, flat), .fade = .15f});
  }
  for (int i = 0; i < n_mirrors; i++) { // the river: a black ribbon full of colours
    V a = mirrors[i], to = sub(f->cam.o, a);
    if (T < quarter_born(a.x, a.z) || !city_lit(a) || !seen(f, a, 30) || i % 2)
      continue;
    float flat = sqrtf(to.x * to.x + to.z * to.z) + 1, r = rnd(i, 1, 157),
          along = 11 + 20 * rnd(i, 2, 157);
    V d = v3(to.x / flat, 0, to.z / flat),
      c = r < .40f   ? v3(1, .66f, .24f)
          : r < .64f ? v3(.36f, .84f, 1)
          : r < .78f ? v3(1, .92f, .70f)
          : r < .92f ? v3(1, .24f, .56f)
                     : v3(1, .26f, .18f),
      in = river_mid_from(a);
    for (int k = 0; k < 4; k++) { // broken into pieces, each a little aside
      float s0 = 5 + along * k / 4, s1 = s0 + along * (.13f + .09f * rnd(i, k + 3, 157));
      V b = add(mad(a, in, 15 + 5 * rnd(i, 7, 157)), v3(1.2f * sinf(T * 3 + i + 2 * k), 0, 0)),
        p = mad(b, d, s0 - 8), q = mad(b, d, s1 - 8);
      if (river_at(p.x, p.z) < 17 && river_at(q.x, q.z) < 17)
        draw_line(f, p, q, 2.6f - .4f * k, add(c, city_flash(p)),
            (Pen){.min = 1.7f - .2f * k, .fade = .05f + .13f * k});
    }
  }
  for (int i = 0; i < n_lights; i++) {
    const Light *l = &lights[i];
    if (T < l->born || !city_lit(l->p) || !seen(f, l->p, 2))
      continue;
    float d = len(sub(l->p, f->cam.o)), up = rise(l->born, .22f);
    // for the view from above; in the street none hangs near us
    up *= fmaxf(smooth(60, 160, d), smooth(15, 50, f->cam.o.y - l->p.y));
    if (up <= 0)
      continue;
    draw_disc(f, l->p, .62f * l->size * up * full, light_inks[l->ink],
        l->size * up * full * lerp(1.25f, .72f, smooth(500, 3200, d)));
  }
  if (T > at(35, 1)) // the rivers of cars: white towards us on the one side, red away on the other
    for (int i = 0; i < ROADS; i++) {
      int big = is_big(i + U0), count = big ? 230 : 70;
      for (int k = 0; k < count; k++) {
        int id = i * 512 + k, up = k & 1;
        float span = ROAD_STEPS - 2, s = (k + .8f * rnd(id, 1, 154)) * span / count +
                                         (up ? 1 : -1) * (.75f + .3f * rnd(i, up, 155)) * (T - 80);
        s -= span * floorf(s / span);
        int c = (int)s;
        if (!road_free[i][c] || !road_free[i][c + 1])
          continue;
        V p = mix(roads[i][c], roads[i][c + 1], s - c);
        p.x += up ? 3 : -3;
        if (T < quarter_born(p.x, p.z) + .5f || !city_lit(p) || !seen(f, p, 3))
          continue;
        float d = len(sub(p, f->cam.o));
        draw_disc(f, p, .8f * full, up ? v3(1, .26f, .20f) : v3(1, .98f, .90f),
            (up ? .8f : 1.05f) * lerp(1.1f, .7f, smooth(500, 2600, d)) * full);
      }
    }
}

// ---- fireworks ----------------------------------------------------------------------------------

V city_flash(V p) {
  V sum = v3(0, 0, 0);
  if (now.T < at(40, 1) || now.T >= CITY_OUT)
    return sum;
  for (int k = 0; k < BURSTS; k++) {
    float t = now.T - BURST_AT(k);
    if (t < 0 || t > 1.8f)
      continue;
    float dx = p.x - bursts[k].x, dz = p.z - bursts[k].z,
          near = 1 / (1 + (dx * dx + dz * dz) / (800.f * 800));
    sum = add(sum, mul(burst_inks[bursts[k].ink][1], (k < BEATS ? .36f * expf(-2.6f * t)
                                                                : .50f * near * smooth(0, .12f, t) *
                                                                      (1 - smooth(.28f, .62f, t))) *
                                                         near));
  }
  return sum;
}
static void small_burst(Frame *f, const Burst *b, float t, int id) {
  V c = v3(b->x, b->y, b->z), hot = burst_inks[b->ink][0], cold = burst_inks[b->ink][1];
  if (t < 0) {
    float a = 1 + t / .7f, y = lerp(60, b->y, 1 - (1 - a) * (1 - a));
    if (a > 0)
      draw_line(f, v3(b->x, y - 45 * (1 - a) - 6, b->z), v3(b->x, y, b->z), 1.8f, cold,
          (Pen){.min = 1.1f, .fade = .25f, .taper = 1});
    return;
  }
  float fade = fmaxf(smooth(.45f, 1.15f, t), smooth(at(41, 4), at(41, 4) + .3f, now.T));
  for (int i = 0; i < 56 && fade < 1; i++) {
    float h = 1 - 2 * (i + .5f) / 56, a = 2.399963f * i, r = sqrtf(1 - h * h),
          reach = b->size * (.82f + .24f * rnd(id, i, 94));
    if (rnd(id, i, 95) < fade)
      continue;
    V d = v3(r * cosf(a), h, r * sinf(a)), last = c;
    for (int j = 0; j <= 3; j++) {
      float q = lerp(fmaxf(0, t - .30f), t, j / 3.f);
      V p = mad(c, d, reach * (1 - expf(-5 * q)));
      p.y -= 22 * q * q;
      if (j)
        draw_line(f, last, p, 1.4f + .8f * j, mix(cold, hot, .33f * (j - 1)),
            (Pen){.min = .6f + .25f * j, .fade = .45f - .13f * j});
      last = p;
    }
  }
  if (t < .35f)
    draw_star(f, c, 1.3f * (1 - t / .35f), v3(1, 1, .95f), hot);
}
void city_fireworks(Frame *f) {
  for (int k = 0; k < SMALL; k++)
    if (now.T > small_at[k] - .7f && now.T < small_at[k] + 1.2f)
      small_burst(f, &small_ones[k], now.T - small_at[k], 40 + k);
  for (int k = 0; k < BURSTS; k++) {
    int last_ones = k >= BEATS; // they open quickly, and all is over with the light of the city
    const Burst *b = &bursts[k];
    float t = now.T - BURST_AT(k);
    V c = v3(b->x, b->y, b->z), hot = burst_inks[b->ink][0], cold = burst_inks[b->ink][1];
    if (t < 0) { // the way up: a spark on a thin tail
      float a = 1 + t / (2 * BEAT);
      if (a > 0) {
        float y = lerp(40, b->y, 1 - (1 - a) * (1 - a)), sway = 5 * sinf(9 * a + k);
        draw_line(f, v3(b->x + sway, y - 90 * (1 - a) - 14, b->z), v3(b->x + sway, y, b->z), 2.4f,
            cold, (Pen){.min = 1.6f, .fade = .25f, .taper = 1});
        draw_disc(f, v3(b->x + sway, y, b->z), 2.2f, v3(1, .98f, .86f), 1.8f);
      }
      continue;
    }
    if (t > 3.2f)
      continue;
    float lives = b->willow ? 3.2f : 2.3f,
          fade = last_ones ? smooth(.34f, .62f, t)
                           : fmaxf(smooth(lives * .5f, lives, t),
                                 smooth(at(41, 4), at(41, 4) + .5f, now.T)),
          drag = last_ones   ? 7.f
                 : b->willow ? 2.4f
                             : 3.8f;
    int n = last_ones ? 190 : b->willow ? 90 : 120;
    for (int i = 0; i < n; i++) {
      float h = 1 - 2 * (i + .5f) / n, a = 2.399963f * i, r = sqrtf(1 - h * h),
            reach = b->size * (i % 6 == 0 ? .5f : .90f + .14f * rnd(k, i, 94));
      if (rnd(k, i, 95) < fade)
        continue; // sparks go out one by one
      V d = v3(r * cosf(a), h, r * sinf(a)), last = c;
      float from = fmaxf(0, t - (b->willow ? 1.1f : .42f) - .1f * t), fall = last_ones   ? 240
                                                                             : b->willow ? 26
                                                                                         : 13;
      for (int j = 0; j <= 4; j++) { // a bent trail
        float q = lerp(from, t, j / 4.f);
        V p = mad(c, d, reach * (1 - expf(-drag * q)));
        p.y -= fall * q * q;
        if (j)
          draw_line(f, last, p, (1.6f + .9f * j) * (1 - .4f * fade) * (1 + .8f * expf(-3 * t)),
              i % 6 == 0 ? hot : mix(cold, hot, .25f * (j - 1)),
              (Pen){.min = .7f + .36f * j, .fade = .60f - .14f * j});
        last = p;
      }
      draw_disc(f, last, 3.4f * (1 - .6f * fade), mix(v3(1, 1, .95f), hot, clamp(t * .9f, 0, 1)),
          1.7f * (1 - .5f * fade));
    }
    if (t < .7f) { // its heart
      for (int i = 0; i < 26 && t < .17f; i++) { // for four pictures: a star of short thick strokes
        float a = 6.2831853f * (i + .5f * rnd(k, i, 96)) / 26, r0 = b->size * (.04f + .9f * t),
              r1 = r0 + b->size * (.16f + .16f * rnd(k, i, 97));
        V d = add(mul(f->cam.R, cosf(a)), mul(f->cam.U, sinf(a)));
        draw_line(f, mad(c, d, r0), mad(c, d, r1), 15 - 50 * t, i % 3 ? v3(1, .99f, .92f) : hot,
            (Pen){.min = 2, .fade = .02f, .taper = 1});
      }
      draw_star(f, c, 2.4f * (1 - t / .7f), v3(1, 1, .95f), hot);
    }
  }
}

// ---- colours ------------------------------------------------------------------------------------
V city_paint_small(const Frame *f, Spot *s) {
  int id = (int)(s->local.z + .5f), roof = s->n.y > .5f;
  V flash = city_flash(s->p);
  if (roof)
    // fallen in the first snow
    return coat(f, s,
        now.T < CITY_OUT
            ? add(v3(.20f, .17f, .32f),
                  city_as_light(
                      f, s, add(flash, mul(v3(.13f, .055f, .03f), city_lit(s->p) ? 1.f : 0.f))))
        : noise(s->p.x * .22f, s->p.z * .22f, 156) < .30f ? v3(.10f, .09f, .17f)
        : noise(s->p.x * .15f, s->p.z * .15f, 174) < .62f * smooth(107, 109, now.T)
            ? v3(.70f, .74f, .88f)
        : noise(s->p.x * .1f, s->p.z * .1f, 157) < now.moss ? v3(.26f, .42f, .24f)
                                                            : v3(.32f, .30f, .44f));
  float wu = 3.2f, metre = f->cam.f / s->dist * 540 / f->cam.cy;
  int i = floori(s->local.x / wu), j = floori(s->local.y / 3.2f);
  float a = s->local.x / wu - i, b = s->local.y / 3.2f - j;
  V warm = mix(v3(1, .66f, .28f), v3(1, .84f, .48f), rnd(id, j, 109));
  if (city_lit(s->p)) {
    if (metre * wu < 3.4f) { // far away the rows are bands of a warm shimmer
      if (rnd(id * 9 + floori(s->local.x / 9), floori(s->local.y / 6), 108) < .58f) {
        s->glow = 1;
        return mul(warm, .82f);
      }
    } else if (a > .28f && a < .76f && b > .26f && b < .78f && rnd(id * 9 + i, j, 108) < .5f) {
      s->glow = 1;
      return warm;
    }
  }
  V c = mix(v3(.40f, .29f, .40f), v3(.30f, .28f, .44f), rnd(id, 1, 109));
  if (now.T > CITY_OUT) {
    if (metre * wu > 2.4f && a > .24f && a < .78f && b > .22f && b < .82f)
      return coat(f, s, mul(c, .42f));
    c = mul(c, .55f + .3f * rnd(id, 2, 109));
    if (noise(s->local.x * .16f + id, s->local.y * .2f, 158) < .8f * now.moss)
      c = v3(.24f, .42f, .22f);
  }
  if (now.T < CITY_OUT)
    c = add(c, city_as_light(f, s,
                   add(mul(flash, .30f + .5f * fmaxf(0, s->n.z * -.6f + s->n.x * .3f)),
                       mul(v3(.62f, .29f, .10f), city_lit(s->p) ? expf(-s->local.y / 7) : 0))));
  return coat(f, s, c);
}
// the meadow is built over: roads that glow, dark yards, parks
V city_carpet_floor(const Frame *f, const Spot *s, V c) {
  float x = s->p.x, z = s->p.z, y = s->p.y, T = now.T;
  if (y > highest(z) + 10 || z < -1450 || z > 3750 || fabsf(x) > 1350 || river_at(x, z) < 24 ||
      in_old_town(x, z) || s->n.y < .78f)
    return c;
  V w = unweave(x, z);
  float a = w.x / LONG, b = w.z / CROSS, da = fabsf(a - roundf(a)) * LONG,
        db = fabsf(b - roundf(b)) * CROSS;
  if (a < U0 || a > U1 || T < quarter_born(x, z))
    return c;
  int road = (da < (is_big((int)roundf(a)) ? 11 : 6) || db < 6) && !old_houses(x, z);
  float gone = smooth(107, 113, T) * (.5f + noise(x * .05f, z * .05f, 156));
  V built = road                                 ? v3(.30f, .26f, .36f)
            : density(floori(a), floori(b)) == 0 ? v3(.14f, .26f, .24f)
                                                 : v3(.20f, .18f, .28f);
  c = mix(c, built, gone > .55f ? 0 : .85f);
  if (!city_lit(s->p))
    return add(c, city_as_light(f, s, city_flash(s->p)));
  // metres from the kerb
  float off = fminf(da - (is_big((int)roundf(a)) ? 11 : 6), db - 6),
        big = is_big((int)roundf(a)) && da < 40 ? 1 : .7f;
  V light =
      road ? mul(v3(1.15f, .50f, .06f), big) : mul(v3(.62f, .25f, .04f), big * expf(-off / 11));
  if (road)
    c = v3(.12f, .10f, .14f);
  return add(c, city_as_light(f, s, add(light, city_flash(s->p))));
}
