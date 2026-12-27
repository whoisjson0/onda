// pillars.c: the Pillars of Creation, where the film ends (from T 149 on). Gas has a place here:
// five columns and a sea of clouds are heaped up once from thousands of puffs, and for each pixel
// of the sky the ray is followed to the first of them. The light on them is worked out beforehand
// too. Places: x right, y up, z ahead, in heights of the great pillar, see nebula_place().
#include "pillars.h"
#include "story.h"
#include "word.h"
#include <stdlib.h>

#define TO_LIGHT {-.55f, .52f, .66f} // the young stars above and behind the pillars, to the left
#define NEVER 1e9f

static struct {
  V at;               // where we are
  V ahead, right, up; // the axes in the space of the film
  int on;
} here;

// ---- the columns ----------------------------------------------------------------
enum { COLUMNS = 5, KNOTS = 9 };
typedef struct {
  float fx, fz, tx, tz; // the axis at the foot (y FOOT) and at the tip
  float bend;           // how far it swings aside between them
  float tip;            // height
  float r[KNOTS];       // how wide it is, from the foot to the tip in equal steps
  int puffs, seed;
  int nx, ny; // points of its grid
} Column;
#define FOOT (-.86f)
#define ROOM .09f // above the tip, for its horns
// clang-format off
static const Column column[COLUMNS] = {
    {-.47f, .16f, -.37f, .08f, .035f, .58f,
     {.27f, .205f, .170f, .148f, .134f, .128f, .124f, .102f, .040f}, 70, 700, 64, 176},
    {.42f, .47f, .25f, .40f, -.030f, .27f,
     {.23f, .165f, .126f, .106f, .095f, .086f, .076f, .058f, .022f}, 54, 717, 52, 136},
    {.80f, 1.02f, .60f, .96f, .060f, .03f,
     {.27f, .200f, .155f, .126f, .108f, .095f, .083f, .064f, .024f}, 26, 722, 34, 68},
    {-.76f, 1.02f, -.60f, .98f, -.040f, .22f,
     {.27f, .200f, .150f, .126f, .112f, .104f, .098f, .082f, .034f}, 26, 746, 34, 78},
    {.40f, 1.95f, .185f, 1.90f, .030f, .11f,
     {.27f, .190f, .130f, .100f, .083f, .070f, .058f, .044f, .016f}, 26, 740, 34, 76}};
// clang-format on
enum { CELLS = 64 * 64 * 176 + 52 * 52 * 136 + 34 * 34 * (68 + 78 + 76) };
#define BAND .05f // the distance to the gas is kept up to here
static int first_cell[COLUMNS];
static int8_t off_gas[CELLS]; // distance to the gas, in shares of BAND
static uint8_t sunlit[CELLS]; // how light it is there

static float axis_x(const Column *b, float y) {
  float u = (y - FOOT) / (b->tip - FOOT);
  return lerp(b->fx, b->tx, u) + b->bend * sinf(4.6f * u + .4f);
}
static float axis_z(const Column *b, float y) {
  float u = (y - FOOT) / (b->tip - FOOT);
  return lerp(b->fz, b->tz, u) + .6f * b->bend * sinf(5.3f * u + 1.3f);
}
static float width_at(const Column *b, float y) {
  float u = clamp((y - FOOT) / (b->tip - FOOT), 0, .9999f) * (KNOTS - 1);
  int i = (int)u;
  float v = u - i;
  return lerp(b->r[i], b->r[i + 1], v * v * (3 - 2 * v));
}

// The grid of a column goes along with it: so wide is half of it, so far apart are its points.
static float half_at(const Column *b, float y) {
  return 1.32f * width_at(b, y) + .060f +
         .25f * b->r[KNOTS - 3] * smooth(.55f, .8f, (y - FOOT) / (b->tip - FOOT));
}
static float step_up(const Column *b) {
  return (b->tip + ROOM - FOOT) / (b->ny - 1);
}
static float step_aside(const Column *b, float y) {
  return 2 * half_at(b, y) / (b->nx - 1);
}

static float noise3(float x, float y, float z, int seed) {
  int i = floori(x), j = floori(y), k = floori(z);
  float u = smooth(0, 1, x - i), v = smooth(0, 1, y - j), w = smooth(0, 1, z - k), sum = 0;
  for (int n = 0; n < 8; n++) {
    int a = n & 1, b = n >> 1 & 1, c = n >> 2;
    sum += (a ? u : 1 - u) * (b ? v : 1 - v) * (c ? w : 1 - w) *
           rnd(i + a, j + b, (k + c) * 61 + seed);
  }
  return sum;
}

// ---- heaping up the gas: once, before the first picture -------------------------------
static float *heap;   // distances, while they are being made
static uint8_t *fold; // and the folds

static V place_of(const Column *b, int i, int j, int k) {
  float y = FOOT + j * step_up(b), e = step_aside(b, y), h = half_at(b, y);
  return v3(axis_x(b, y) + i * e - h, y, axis_z(b, y) + k * e - h);
}

// One puff: round, `wide`, and `along` long in the direction w. It melts into the others a little.
static void puff(int c, V at, V w, float wide, float along) {
  const Column *b = &column[c];
  float reach = fmaxf(wide, along) + BAND, melt = .75f * fminf(wide, .05f);
  int j0 = (int)((at.y - reach - FOOT) / step_up(b)),
      j1 = (int)((at.y + reach - FOOT) / step_up(b));
  for (int j = j0 < 0 ? 0 : j0; j <= j1 && j < b->ny; j++) {
    V corner = place_of(b, 0, j, 0);
    float e = step_aside(b, corner.y);
    int i0 = (int)((at.x - reach - corner.x) / e), i1 = (int)((at.x + reach - corner.x) / e);
    int k0 = (int)((at.z - reach - corner.z) / e), k1 = (int)((at.z + reach - corner.z) / e);
    for (int k = k0 < 0 ? 0 : k0; k <= k1 && k < b->nx; k++)
      for (int i = i0 < 0 ? 0 : i0; i <= i1 && i < b->nx; i++) {
        V q = sub(add(corner, v3(i * e, 0, k * e)), at);
        float h = dot(q, w), r2 = fmaxf(dot(q, q) - h * h, 0);
        float in = sqrtf(h * h / (along * along) + r2 / (wide * wide));
        float slope =
            sqrtf(h * h / (along * along * along * along) + r2 / (wide * wide * wide * wide));
        float d = in < .05f ? -fminf(wide, along) : in * (in - 1) / slope;
        float *old = &heap[first_cell[c] + (j * b->nx + k) * b->nx + i];
        float m = clamp((melt - fabsf(*old - d)) / melt, 0, 1);
        *old = fminf(*old, d) - .25f * m * m * melt;
      }
  }
}

static V sphere_dir(int i, int seed) {
  float y = 2 * rnd(i, 1, seed) - 1, a = TURN * rnd(i, 2, seed), r = sqrtf(1 - y * y);
  return v3(r * cosf(a), y, r * sinf(a));
}

// Round heads with sharp creases between them, from 0 in a crease to 1.
static float folds(V p, int seed) {
  p.x +=
      .06f * (noise3(p.x * 9 + 70, p.y * 9 + 70, p.z * 9 + 70, seed + 20) - .5f); // curled a little
  p.y += .11f * (noise3(p.x * 9 + 70, p.y * 9 + 70, p.z * 9 + 70, seed + 21) - .5f);
  float v = 0, size = 10, share = .55f;
  for (int i = 0; i < 3; i++, size *= 2.2f, share *= .52f)
    v += share *
         fabsf(2 * noise3(p.x * size + 90, p.y * size * .80f + 90, p.z * size + 90, seed + i) - 1);
  return clamp(1.55f * v, 0, 1);
}

// A head of gas with smaller heads on it, and smaller ones on those. comb: how far the light has
// drawn them out along the column.
static void billow(int c, V at, V out, float r, float comb, int order, int seed) {
  V w = norm(v3(.5f * (rnd(1, 1, seed) - .5f) + .1f * out.x, 1,
                .5f * (rnd(1, 2, seed) - .5f) + .1f * out.z));
  puff(c, at, w, r, r * lerp(1, lerp(1.2f, 2.0f, rnd(1, 3, seed)), comb));
  for (int i = 0; order > 1 && i < 4; i++) {
    V n = norm(add(sphere_dir(i, seed + 7), mul(norm(out), .9f)));
    float q = r * lerp(.40f, .72f, rnd(i, 5, seed));
    V p = add(at, mulv(n, v3(r, r * lerp(1, 1.7f, comb), r)));
    billow(c, mad(p, n, -.45f * q), n, q, comb, order - 1, seed * 7 + i + 1);
  }
}

static void roughen(int c);

// A lower column that leans on the great one: a small head of gas that has held out against the
// light and the long tail in its shadow, which gets wider downwards until it is lost in the others.
static void spur(int c, float a, float top, float r, float length, int seed) {
  enum { BEADS = 16 };
  const Column *b = &column[c];
  V last = {0};
  for (int i = 0; i < BEADS; i++) {
    float u = (float)i / (BEADS - 1), y = top - length * u;
    float R = r * (i ? .62f + 1.7f * powf(u, .7f) : .80f) * lerp(.85f, 1.15f, rnd(i, 1, seed));
    float off = width_at(b, y) + lerp(.80f * r, -.80f * R, sqrtf(u)),
          turn = a + .25f * u * wander(u, seed % 90);
    V at =
        v3(axis_x(b, y) + off * cosf(turn) - .5f * r * (1 - u), y, axis_z(b, y) + off * sinf(turn));
    puff(c, at, i ? norm(sub(last, at)) : v3(0, 1, 0), R, fmaxf(1.1f * R, .75f * length / BEADS));
    last = at;
  }
}

// What the folds have cut off from the column would hang in the air like a stone: it goes.
static void drop_loose(int c) {
  const Column *b = &column[c];
  int n = b->nx, layer = n * n, cells = layer * b->ny, count = 0;
  float *d = heap + first_cell[c];
  char *held = calloc(cells, 1);
  int *todo = malloc(cells * sizeof *todo);
  if (!held || !todo)
    abort();
  todo[count++] = 3 * layer + n / 2 * n + n / 2; // in its foot
  held[todo[0]] = 1;
  while (count) {
    int at = todo[--count], x = at % n, z = at / n % n, y = at / layer;
    const int next[6] = {x ? at - 1 : at,     x < n - 1 ? at + 1 : at,
                         z ? at - n : at,     z < n - 1 ? at + n : at,
                         y ? at - layer : at, y < b->ny - 1 ? at + layer : at};
    for (int i = 0; i < 6; i++)
      if (!held[next[i]] && d[next[i]] < 0)
        held[next[i]] = 1, todo[count++] = next[i];
  }
  for (int i = 0; i < cells; i++)
    if (!held[i] && d[i] < .02f) {
      int beside = 0; // the skin of what stays must keep its distances
      for (int k = -2; k <= 2; k++)
        for (int m = -1; m <= 1; m++) {
          int j = i + k * n + m;
          beside |= j >= 0 && j < cells && held[j];
          j = i + k * layer + m;
          beside |= j >= 0 && j < cells && held[j];
        }
      if (!beside)
        d[i] = .035f;
    }
  free(held);
  free(todo);
}

static void heap_column(int c) {
  const Column *b = &column[c];
  int cells = b->nx * b->nx * b->ny, s = b->seed;
  float *d = heap + first_cell[c], size = b->tip - FOOT;
  for (int i = 0; i < cells; i++)
    d[i] = BAND;
  for (int i = 0; i <= 60; i++) { // the heart of it
    float y = lerp(FOOT, b->tip - .05f, i / 60.f), r = .74f * width_at(b, y);
    puff(c, v3(axis_x(b, y), y, axis_z(b, y)), v3(0, 1, 0), r, 1.2f * r);
  }
  for (int i = 0; i < b->puffs; i++) { // heads and folds on it, the big ones low in the list
    float u = (i + rnd(i, 1, s)) / b->puffs, y = lerp(FOOT, b->tip, u),
          head = smooth(.66f, .84f, u);
    float a = i * 2.4f + 1.5f * rnd(i, 2, s), R = width_at(b, y), q = rnd(i, 3, s);
    float r = R * lerp(.20f, .55f, q * q), off = R * lerp(.86f, .62f, q);
    V at = v3(axis_x(b, y) + off * cosf(a), y, axis_z(b, y) + off * sinf(a));
    billow(c, at, v3(cosf(a), .25f + .5f * head, sinf(a)), r, .45f * (1 - head), 2, s * 100 + i);
  }
  int spurs = c < 2 ? 34 : 24;
  for (int i = 0; i < spurs; i++) { // the highest ones make its crown
    float u = (float)i / spurs,
          r = b->r[KNOTS - 3] * lerp(.13f, .46f, powf(rnd(i, 1, s + 1), 1.4f));
    float top = b->tip + .02f - size * (u < .2f ? .8f * u : .16f + .75f * (u - .2f));
    spur(c, i * 2.4f + rnd(i, 2, s + 1), top, r, size * lerp(.16f, .38f, rnd(i, 3, s + 1)),
         s + 60 + i);
  }
  roughen(c);
  drop_loose(c);
}

static void roughen(int c) { // folds all over
  const Column *b = &column[c];
  for (int j = 0; j < b->ny; j++)
    for (int k = 0; k < b->nx; k++)
      for (int i = 0; i < b->nx; i++) {
        int n = first_cell[c] + (j * b->nx + k) * b->nx + i;
        fold[n] = 0;
        if (fabsf(heap[n]) > .055f)
          continue;
        V p = place_of(b, i, j, k);
        float bulge = folds(p, b->seed + 3), u = (p.y - FOOT) / (b->tip - FOOT);
        float big = fabsf(2 * noise3(p.x * 7 + 50, p.y * 6 + 50, p.z * 7 + 50, b->seed + 12) - 1);
        fold[n] = (uint8_t)(255 * bulge);
        heap[n] -=
            b->r[4] * lerp(.50f, .62f, smooth(.6f, .85f, u)) * (.80f * bulge + .85f * big - .72f);
      }
}

static float heap_at(int c, V p) { // between the points of the grid
  const Column *b = &column[c];
  float h = half_at(b, p.y), e = (b->nx - 1) / (2 * h), y = (p.y - FOOT) / step_up(b);
  float x = (p.x - axis_x(b, p.y) + h) * e, z = (p.z - axis_z(b, p.y) + h) * e;
  if (x < 0 || y < 0 || z < 0 || x >= b->nx - 1 || y >= b->ny - 1 || z >= b->nx - 1)
    return BAND;
  int i = (int)x, j = (int)y, k = (int)z, n = b->nx;
  const float *d = &heap[first_cell[c] + (j * n + k) * n + i];
  x -= i, y -= j, z -= k;
  float low = lerp(lerp(d[0], d[1], x), lerp(d[n], d[n + 1], x), z);
  d += n * n;
  return lerp(low, lerp(lerp(d[0], d[1], x), lerp(d[n], d[n + 1], x), z), y);
}

static V heap_normal(int c, V p, float e) {
  return norm(v3(heap_at(c, v3(p.x + e, p.y, p.z)) - heap_at(c, v3(p.x - e, p.y, p.z)),
                 heap_at(c, v3(p.x, p.y + e, p.z)) - heap_at(c, v3(p.x, p.y - e, p.z)),
                 heap_at(c, v3(p.x, p.y, p.z + e)) - heap_at(c, v3(p.x, p.y, p.z - e))));
}

static void light_column(int c) {
  static const V to_light = TO_LIGHT;
  const Column *b = &column[c];
  V light = norm(to_light);
  float e = .5f * (step_up(b) + step_aside(b, .3f * FOOT));
  for (int j = 0; j < b->ny; j++)
    for (int k = 0; k < b->nx; k++)
      for (int i = 0; i < b->nx; i++) {
        int n = first_cell[c] + (j * b->nx + k) * b->nx + i;
        off_gas[n] = (int8_t)roundf(clamp(heap[n] / BAND, -1, 1) * 127);
        sunlit[n] = 0;
        if (fabsf(heap[n]) > .04f)
          continue;
        V p = place_of(b, i, j, k), way = heap_normal(c, p, 2.5f * e);
        p = mad(p, way, -heap[n] + .4f * e); // the nearest place on the surface
        float direct = dot(way, light), shade = 1, far = b->r[4];
        for (float s = 1.5f * e; s < 1.6f * far && direct > -.3f; s += 1.5f * e)
          shade = fminf(shade, .5f + 6 * heap_at(c, mad(p, light, s)) / s);
        float lit = clamp(.5f + .5f * direct, 0, 1) * lerp(.62f, 1, clamp(shade, 0, 1));
        sunlit[n] = (uint8_t)(255 * (.6f * lit + .4f * fold[n] / 255.f));
      }
}

// ---- the sea of clouds ------------------------------------------------------------
enum { SEA = 256 };
#define SEA_CELL .0224f
#define SEA_X (-2.86f)
#define SEA_Z (-2.10f)
static float *sea_bed;             // its height, while it is being made
static int16_t sea_high[SEA][SEA]; // in 1/8192
static uint8_t sea_lit[SEA][SEA];  // how light it is there

static float bank(float x,
                  float z) { // the land under the billows: it rises at the sides and far off
  float far = smooth(2.2f, 3.1f, z), side = smooth(1.0f, 2.6f, fabsf(x - .1f) + .30f * z);
  float y =
      -.90f + .40f * side * noise(x * 1.6f + 20, z * 1.6f + 20, 761) +
      .62f * far * (.50f + .9f * noise(x * 1.9f + 40, 5, 762)) -
      .30f * far * (smooth(.34f, .10f, fabsf(x + .62f)) + smooth(.42f, .12f, fabsf(x - 1.25f)));
  y += .40f * smooth(.42f, .08f, fabsf(z - 1.32f)) *
           noise(x * 2.4f + 20, 9, 766) + // crests that we glide over
       .30f * smooth(.30f, .05f, fabsf(z - .80f)) * noise(x * 3.1f + 20, 9, 767);
  y += far * (.27f * smooth(.42f, 0, fabsf(x + .30f)) +
              .15f * smooth(.40f, 0, fabsf(x - 1.0f))); // two high ones
  for (int c = 0; c < COLUMNS; c++)
    y += .16f * smooth(.52f, .1f, hypotf(x - column[c].fx, z - column[c].fz));
  y -= .55f * smooth(-1.65f, -2.10f, z) + .55f * smooth(2.45f, 2.85f, fabsf(x)); // it ends there
  return y + .16f * (noise(x * 2.6f + 30, z * 2.6f + 30, 763) - .5f);
}

#define SEA_BED(k, i) sea_bed[(k) * SEA + (i)]
static float bed_at(float x, float z) {
  x = clamp((x - SEA_X) / SEA_CELL, 0, SEA - 1.001f),
  z = clamp((z - SEA_Z) / SEA_CELL, 0, SEA - 1.001f);
  int i = (int)x, k = (int)z;
  x -= i, z -= k;
  return lerp(lerp(SEA_BED(k, i), SEA_BED(k, i + 1), x),
              lerp(SEA_BED(k + 1, i), SEA_BED(k + 1, i + 1), x), z);
}

static void heap_sea(void) {
  sea_bed = malloc(SEA * SEA * sizeof *sea_bed);
  if (!sea_bed)
    abort();
  V light = norm(v3(-.38f, .42f, .85f)); // low over the billows, so that only their crests burn
  for (int k = 0; k < SEA; k++)
    for (int i = 0; i < SEA; i++)
      SEA_BED(k, i) = bank(SEA_X + i * SEA_CELL, SEA_Z + k * SEA_CELL);
  static const struct {
    int n;
    float r;
  } size[] = {{230, .25f}, {800, .135f}, {2600, .068f}};
  for (int m = 0, seed = 764; m < COUNT(size); m++, seed++) // big heads, and smaller ones on them
    for (int n = 0; n < size[m].n; n++) {
      float x = SEA_X + SEA * SEA_CELL * rnd(n, 1, seed),
            z = SEA_Z + SEA * SEA_CELL * rnd(n, 2, seed);
      float r = size[m].r * lerp(.55f, 1.2f, rnd(n, 3, seed)), y = bed_at(x, z) - .36f * r;
      float steep = lerp(.5f, .95f, smooth(1.5f, 2.1f, z)); // the far ones have no walls
      for (int k = (int)((z - r - SEA_Z) / SEA_CELL); k <= (z + r - SEA_Z) / SEA_CELL; k++)
        for (int i = (int)((x - r - SEA_X) / SEA_CELL); i <= (x + r - SEA_X) / SEA_CELL; i++) {
          if (i < 0 || k < 0 || i >= SEA || k >= SEA)
            continue;
          float in =
              1 - (powf(SEA_X + i * SEA_CELL - x, 2) + powf(SEA_Z + k * SEA_CELL - z, 2)) / (r * r);
          if (in > 0)
            SEA_BED(k, i) = fmaxf(SEA_BED(k, i), y + .85f * r * powf(in, steep));
        }
    }
  for (int k = 0; k < SEA; k++)
    for (int i = 0; i < SEA; i++) {
      float x = SEA_X + i * SEA_CELL, z = SEA_Z + k * SEA_CELL, y = SEA_BED(k, i), e = SEA_CELL;
      V n =
          norm(v3(bed_at(x - e, z) - bed_at(x + e, z), 2 * e, bed_at(x, z - e) - bed_at(x, z + e)));
      float shade = 1, open;
      for (float s = 2 * e; s < .5f; s += 1.5f * e)
        shade = fminf(shade,
                      .6f + 5 * (y + s * light.y - bed_at(x + s * light.x, z + s * light.z)) / s);
      open = folds(v3(.6f * x, 0, .6f * z), 775);
      float lit = clamp(.5f + .5f * dot(n, light), 0, 1) * lerp(.4f, 1, clamp(shade, 0, 1));
      sea_lit[k][i] = (uint8_t)(255 * (.65f * lit + .35f * open));
    }
  for (int i = 0; i < SEA * SEA; i++)
    sea_high[i / SEA][i % SEA] = (int16_t)(8192 * sea_bed[i]);
  free(sea_bed);
}

static void heap_up(void) {
  static int made;
  if (made)
    return;
  made = 1;
  heap = malloc(CELLS * sizeof *heap);
  fold = malloc(CELLS);
  if (!heap || !fold)
    abort();
  for (int c = 0, n = 0; c < COLUMNS; c++) {
    first_cell[c] = n;
    n += column[c].nx * column[c].nx * column[c].ny;
    heap_column(c);
    light_column(c);
  }
  free(heap);
  free(fold);
  heap_sea();
}

// ---- reading it, while painting ---------------------------------------------------
typedef struct {
  int n, row, layer;
  float x, y, z;
} Cell; // the corner before a place, and the rest

static int cell_of(int c, V p, Cell *q) {
  const Column *b = &column[c];
  float h = half_at(b, p.y), e = (b->nx - 1) / (2 * h), y = (p.y - FOOT) / step_up(b);
  float x = (p.x - axis_x(b, p.y) + h) * e, z = (p.z - axis_z(b, p.y) + h) * e;
  if (x < 0 || y < 0 || z < 0 || x >= b->nx - 1 || y >= b->ny - 1 || z >= b->nx - 1)
    return 0;
  int i = (int)x, j = (int)y, k = (int)z;
  *q = (Cell){
      first_cell[c] + (j * b->nx + k) * b->nx + i, b->nx, b->nx * b->nx, x - i, y - j, z - k};
  return 1;
}

static float sea_at(float x, float z) {
  x = clamp((x - SEA_X) / SEA_CELL, 0, SEA - 1.001f),
  z = clamp((z - SEA_Z) / SEA_CELL, 0, SEA - 1.001f);
  int i = (int)x, k = (int)z;
  x -= i, z -= k;
  return lerp(lerp(sea_high[k][i], sea_high[k][i + 1], x),
              lerp(sea_high[k + 1][i], sea_high[k + 1][i + 1], x), z) /
         8192;
}

static float gas_off(int c, V p) {
  Cell q;
  if (!cell_of(c, p, &q))
    return .7f * BAND;
  int n = q.n, m = n + q.layer, r = q.row;
  float low = lerp(lerp(off_gas[n], off_gas[n + 1], q.x),
                   lerp(off_gas[n + r], off_gas[n + r + 1], q.x), q.z);
  float high = lerp(lerp(off_gas[m], off_gas[m + 1], q.x),
                    lerp(off_gas[m + r], off_gas[m + r + 1], q.x), q.z);
  return lerp(low, high, q.y) * (BAND / 127);
}

static V gas_normal(int c, V p, float e) {
  return norm(v3(gas_off(c, v3(p.x + e, p.y, p.z)) - gas_off(c, v3(p.x - e, p.y, p.z)),
                 gas_off(c, v3(p.x, p.y + e, p.z)) - gas_off(c, v3(p.x, p.y - e, p.z)),
                 gas_off(c, v3(p.x, p.y, p.z + e)) - gas_off(c, v3(p.x, p.y, p.z - e))));
}

static float gas_light(int c, V p) {
  Cell q;
  if (!cell_of(c, p, &q))
    return .3f;
  float sum = 0;
  for (int i = 0; i < 8; i++)
    sum += (i & 1 ? q.x : 1 - q.x) * (i >> 1 & 1 ? q.z : 1 - q.z) * (i >> 2 ? q.y : 1 - q.y) *
           sunlit[q.n + (i & 1) + (i >> 1 & 1) * q.row + (i >> 2) * q.layer];
  return sum / 255;
}

typedef struct {
  int who;            // the column, SEA_HIT, -1 for none
  V at;               // the place
  float s;            // how far along the ray
  int by;             // the column or sea that the ray only just missed, or -1
  float by_s, by_off; // where; by how much, in units of the picture
} Hit;
enum { SEA_HIT = COLUMNS };
// The ray from here in the direction d (right, up, ahead; length 1). unit: see widths_for().
static Hit follow(V d, float unit, float most) {
  Hit h = {-1, {0}, most, -1, 0, 1e9f};
  float flat = hypotf(d.x, d.z);
  for (int c = 0; c < COLUMNS; c++) {
    const Column *b = &column[c];
    float mx = .5f * (b->fx + b->tx) - here.at.x, mz = .5f * (b->fz + b->tz) - here.at.z;
    float reach =
        1.2f * half_at(b, FOOT) + .5f * hypotf(b->fx - b->tx, b->fz - b->tz) + fabsf(b->bend);
    float t = (mx * d.x + mz * d.z) / (flat * flat), miss = hypotf(mx - t * d.x, mz - t * d.z);
    if (miss > reach)
      continue;
    float half = sqrtf(reach * reach - miss * miss) / flat, s = fmaxf(t - half, .004f),
          e = fminf(t + half, h.s);
    float top = b->tip + ROOM, y0 = here.at.y + s * d.y;
    if (y0 > top && d.y < 0)
      s = fmaxf(s, (top - here.at.y) / d.y);
    if (d.y > 0)
      e = fminf(e, (top - here.at.y) / d.y);
    for (int n = 0; n < 90 && s < e; n++) {
      float off = gas_off(c, add(here.at, mul(d, s)));
      if (off < fminf(.6f * unit * s, .008f)) { // from very far a pixel is wider than a column
        h.who = c, h.s = s, h.at = add(here.at, mul(d, s));
        break;
      }
      if (off < .4f * BAND && off / (unit * s) < h.by_off)
        h.by = c, h.by_s = s, h.by_off = off / (unit * s);
      s += fmaxf(.8f * off, .5f * unit * s);
    }
  }
  if (h.by_s > h.s)
    h.by = -1;
  if (d.y < .25f) { // the sea
    float s = fmaxf(.02f, (SEA_Z + .02f - here.at.z) / d.z), was = s;
    for (int n = 0; n < 120 && s < h.s; n++) {
      V p = add(here.at, mul(d, s));
      if (p.z > SEA_Z + SEA * SEA_CELL - .02f || fabsf(p.x) > 2.8f)
        break;
      float over = p.y - sea_at(p.x, p.z);
      if (over < 0 && was == s) // below its near end
        break;
      if (over < 0) {
        for (int m = 0; m < 6; m++) {
          float mid = .5f * (was + s);
          p = add(here.at, mul(d, mid));
          if (p.y < sea_at(p.x, p.z))
            s = mid;
          else
            was = mid;
        }
        h.who = SEA_HIT, h.s = s, h.at = add(here.at, mul(d, s));
        break;
      }
      if (over / (unit * s) < h.by_off && s > .3f)
        h.by = SEA_HIT, h.by_s = s, h.by_off = over / (unit * s);
      was = s;
      s += fmaxf(.6f * over, .012f + .015f * s);
    }
  }
  return h;
}

// ---- colours --------------------------------------------------------------------
// From the shade to the light.
static const V body[] = {{.120f, .068f, .225f}, {.185f, .095f, .300f}, {.310f, .140f, .350f},
                         {.520f, .210f, .360f}, {.800f, .350f, .310f}, {.960f, .580f, .340f},
                         {1, .810f, .510f},     {1, .950f, .770f}};
static const V glow[] = {{.092f, .064f, .235f}, {.098f, .108f, .305f}, {.080f, .160f, .345f},
                         {.070f, .250f, .400f}, {.090f, .365f, .450f}, {.170f, .490f, .490f},
                         {.360f, .635f, .540f}, {.610f, .760f, .580f}, {.860f, .860f, .620f},
                         {1, .930f, .720f}};
static const V deep = {.105f, .330f, .430f}; // what far things step towards

static int step_of(float v, int n) { // v: 0..1 over n steps
  int i = floori(v * n);
  return i < 0 ? 0 : i >= n ? n - 1 : i;
}

// ---- the stars that are born ------------------------------------------------------
typedef struct {
  float T;
  V at;
  float reach;
} Young;
enum { YOUNG = 6, LAST = YOUNG - 1 };
static const Young young[YOUNG] = {
    {165, {.274f, .175f, .290f}, .055f},   {167.5f, {-.234f, -.150f, .125f}, .026f},
    {170, {-.508f, .019f, .920f}, .060f},  {172.5f, {.185f, -.167f, .400f}, .042f},
    {175, {.250f, -.255f, 1.825f}, .075f}, {T_STAR, {.185f, .255f, 1.960f}, 1.0f}};
static float shines[YOUNG]; // 0..1, this moment
static V last;              // where the last one is: it rises
static V star_place(int i) {
  return i == LAST ? last : young[i].at;
}

// The step of light that young stars add at p, where the gas looks towards n.
// The great one reaches everything, so it only turns the edges that face it.
static float young_light(V p, V n, float r, int stars) { // the first so many
  float v = 0;
  for (int i = 0; i < stars; i++) {
    if (shines[i] <= 0)
      continue;
    V to = sub(star_place(i), p);
    float far = len(to), in = 1 - far / (young[i].reach * shines[i]) + .25f * (r - .5f);
    if (in <= 0)
      continue;
    float step = in < .3f ? .35f : in > .62f && i < LAST ? .80f : .60f;
    v = fmaxf(v, step * smooth(-.35f, .5f, dot(to, n) / (far + 1e-5f)));
  }
  return v;
}

// How thin the gas is behind p along the ray: 1 at its torn edges, 0 where nothing shines through.
static float thin_at(int c, V p, V d, float deep_in) {
  enum { STEPS = 10 };
  float in = 0;
  for (int i = 0; i < STEPS; i++)
    in += clamp(.5f - gas_off(c, mad(p, d, (i + .5f) / STEPS * deep_in)) / (.12f * deep_in), 0, 1) /
          STEPS;
  return 1 - in;
}

// ---- strokes on the gas -----------------------------------------------------------
static V on_column(int c, V p, float s, V d, float width) {
  const Column *b = &column[c];
  float R = b->r[4], x = p.x - axis_x(b, p.y), z = p.z - axis_z(b, p.y),
        a = atan2f(z, x) + 3.14159f;
  float sway =
      1.9f * (noise(p.y * 5.5f + 20, a * 1.1f + 9, b->seed + 5) - .5f) +
      .8f * (noise(p.y * 14 + 20, a * 2.6f + 9, b->seed + 7) - .5f); // they curl with the folds
  float rows = fmaxf(floorf(TURN * R / width), 5), row = TURN / rows;
  Stroke k = stroke_of(p.y / R + 90, a + 10 + sway * .5f, row, 5, 0, 1.3f, b->seed + 8);
  float turn = k.t - (a + 10 + sway * .5f), rise = (k.s - 90) * R - p.y;
  V q = v3(p.x - turn * z, p.y + rise, p.z + turn * x);
  if (p.y > b->tip - .9f * R &&
      gas_normal(c, p, .015f).y > .55f) { // seen from above they lie side by side
    k = stroke_of(.7f * p.x - .7f * p.y + 9, .5f * p.x + .5f * p.y + .7f * p.z + 9, width, 4, 0,
                  1.2f, b->seed + 7);
    float l = k.s - (.7f * p.x - .7f * p.y + 9), m = k.t - (.5f * p.x + .5f * p.y + .7f * p.z + 9);
    q = add(p, v3(.7f * l + .5f * m, -.7f * l + .5f * m, .7f * m));
  }
  q.x += axis_x(b, q.y) - axis_x(b, p.y), q.z += axis_z(b, q.y) - axis_z(b, p.y);
  float lit = gas_light(c, q);
  V n = gas_normal(c, q, .012f);
  float x1 = (k.t - 10) * R, y1 = (k.s - 90) * R,
        curl = noise(x1 * 13 + 60, y1 * 7 + 60, b->seed + 5);
  float crease =
      fabsf(2 * noise(x1 * 21 + 2.8f * curl + 60, y1 * 15 + 2.4f * curl + 60, b->seed + 16) - 1);
  // Near by finer folds come out, and a few ridges that catch the light.
  float fine =
      fabsf(2 * noise(x1 * 48 + 3 * curl + 60, y1 * 33 + 3 * curl + 60, b->seed + 9) - 1) - .42f;
  float finest =
      fabsf(2 * noise(x1 * 104 + 4 * curl + 60, y1 * 66 + 4 * curl + 60, b->seed + 10) - 1) - .42f;
  float ridge =
      1 -
      fabsf(2 * noise(x1 * 8 + 1.6f * curl + 40, y1 * 4.5f + 1.2f * curl + 40, b->seed + 23) - 1);
  float detail = .24f * smooth(1.1f, .5f, s) * fine + .18f * smooth(.55f, .25f, s) * finest +
                 .34f * smooth(1, .45f, s) * smooth(.88f, .98f, ridge) * (.5f + crease);
  float thin = thin_at(c, q, d, .75f * R);
  float v = 1.10f * lit - .18f + .24f * smooth(2.6f, .5f, s) * (crease - .42f) + detail +
            .11f * (k.r - .5f) + .50f * thin * smooth(.20f, .58f, lit);
  if (c == 0) // near by, the shaded side of the great wall stays dark
    v -= .26f * smooth(-.35f, .15f, n.x) * smooth(1, .5f, s) * smooth(.3f, .6f, lit);
  v += .7f * young_light(q, n, k.r, YOUNG);
  int i = step_of(v, COUNT(body));
  V colour = body[i];
  if (i < 3 && n.x > .25f &&
      k.r > .25f) // turned away from the light: the sea green of the sky in it
    colour = mix(colour, v3(.10f, .20f, .36f), i == 0 ? .30f : .50f);
  float haze = .80f * smooth(.9f, 4.2f, s);
  haze = fmaxf(haze, .55f * smooth(-.42f, -.72f, q.y + .10f * (k.r - .5f)));
  if (i > 4)
    haze *= .7f;
  return mul(mix(colour, deep, haze), k.ink);
}

// Seen from outside, the sea is no raft: towards its ends there are fewer and fewer strokes, and
// between them the light behind shows. How much of it is left at a place, 0..1:
static float sea_there(V p) {
  return smooth(-2.0f, -1.1f, p.z) * smooth(2.7f, 1.5f, fabsf(p.x));
}

static V on_sea(V p, float s, float width, V c) {
  float roll = .13f * noise(p.x * 5 + 20, p.z * 5 + 20, 770) +
               .06f * noise(p.x * 13 + 20, p.z * 13 + 20, 772);
  Stroke k = stroke_of(p.x + 30, 1.6f * p.y + .5f * p.z + roll + 30, width, 5, 0, .8f, 771);
  float x = k.s - 30, z = p.z;
  if (k.r > 1.02f * sea_there(v3(x, 0, z)))
    return c;
  float gx = clamp((x - SEA_X) / SEA_CELL, 0, SEA - 1.001f),
        gz = clamp((z - SEA_Z) / SEA_CELL, 0, SEA - 1.001f);
  int i = (int)gx, j = (int)gz;
  gx -= i, gz -= j;
  float lit = lerp(lerp(sea_lit[j][i], sea_lit[j][i + 1], gx),
                   lerp(sea_lit[j + 1][i], sea_lit[j + 1][i + 1], gx), gz) /
              255;
  float v = 1.10f * lit - .24f + .12f * (k.r - .5f);
  v += .6f * young_light(v3(x, p.y, z), v3(0, 1, 0), k.r, LAST);
  int t = step_of(v, COUNT(body));
  float haze = .86f * smooth(.8f, 3.8f, s);
  V far = t < 3 ? v3(.075f, .20f, .36f) : t < 5 ? deep : v3(.45f, .66f, .52f);
  return mul(mix(body[t], far, haze), k.ink);
}

// ---- the star's own wave ----------------------------------------------------------
#define DISC .092f             // the radius of the last star
#define WORD (.0697f / STAR_R) // the unit of the word that is written round it, see word.h
static float blast;            // so far its light has flown off, in DISC; behind it the sky is dark
static float calm;             // 0..1: then the star is small and quiet

static V in_space(V d) {
  return add(mul(here.right, d.x), add(mul(here.up, d.y), mul(here.ahead, d.z)));
}

// Where a direction of space meets the plane of the word: it stands upright at the last star and
// faces us. z: how far that is, in units of the word.
static V in_word(const Frame *f, V d) {
  V to = add(mul(here.right, last.x - here.at.x),
             add(mul(here.up, last.y - here.at.y), mul(here.ahead, last.z - here.at.z)));
  V up = norm(mad(here.up, f->cam.F, -dot(here.up, f->cam.F))), right = cross(up, f->cam.F);
  float z = dot(to, f->cam.F), s = z / fmaxf(dot(d, f->cam.F), 1e-3f);
  return mul(v3(dot(d, right) * s - dot(to, right), dot(d, up) * s - dot(to, up), z), 1 / WORD);
}

// Has it passed a stroke behind the star? As we see it from here.
static int blown_away(const Frame *f, V stroke, float r) { // r: the stroke's random number
  if (blast <= 0)
    return 0;
  V p = in_word(f, in_space(sub(stroke, here.at)));
  return hypotf(p.x, p.y) * WORD < (blast + 2 * r) * DISC;
}

// ---- the light behind -------------------------------------------------------------
#define BACK 3.25f
static V behind(const Frame *f, V d, float unit, V c) {
  float Z = (BACK - here.at.z) / d.z, x = here.at.x + d.x * Z, y = here.at.y + d.y * Z;
  Widths w = widths_for(26 * unit * Z);
  V sum = {0};
  for (int i = 0; i < 2; i++) {
    if (w.share[i] <= 0)
      continue;
    // strokes that fan out from far up on the left, as the light does
    float fx = x + 9.0f, fy = y - 10.5f, far = hypotf(fx, fy), turn = atan2f(fy, fx) * 13.8f;
    Stroke k = stroke_of(far + 30, turn + 30, w.width[i], 10, 0, 2.2f, 780);
    float a = (k.t - 30) / 13.8f, r = k.s - 30, bx = r * cosf(a) - 9.0f, by = r * sinf(a) + 10.5f;
    float billow = .6f * noise(bx * 1.1f + 20, by * 1.4f + 20, 781) +
                   .4f * noise(bx * 2.9f + 20, by * 3.4f + 20, 782);
    float v = 1.04f - .31f * hypotf((bx + .20f) * .78f, by - .86f) + .95f * (billow - .5f) +
              .09f * (k.r - .5f);
    float drift =
        noise(bx * .9f + 40, by * .9f + 40, 783) + .4f * noise(bx * 2.3f + 40, by * 2.3f + 40, 784);
    v -= .9f * smooth(-.45f, -1.3f, by); // dark under the sea
    v = fmaxf(v,
              .02f + .42f * (drift - .38f) + .06f * (k.r - .5f)); // clouds in the far corners too
    V star = last;                                                // it outshines the sky round it
    v -= .24f * shines[LAST] * smooth(1.9f, .3f, hypotf(bx - star.x, by - 1.5f * star.y));
    if (blown_away(f, v3(bx, by, BACK), k.r))
      v = .08f + .34f * (billow - .25f) + .15f * (k.r - .5f); // the blast has cleared it
    float end =
        40 * smooth(T_STAR, T_STAR + 5.5f, fly.T); // from within the nebula nobody sees its end
    float shown = smooth(7.4f + end, 5.6f + end, hypotf(bx, by) + 2.4f * billow);
    sum = add(sum, mul(mix(c, mul(glow[step_of(v, COUNT(glow))], k.ink), shown), w.share[i]));
  }
  return sum;
}

// The star that is born at the end: a disc of bare paper, and round it strokes of light that all
// run outwards, in coats whose edges are the ends of the strokes.
static V last_star(const Frame *f, V d, V c) {
  static const V coat[] = {{1, .945f, .74f}, {1, .86f, .54f}, {1, .72f, .42f}, {.96f, .55f, .38f}};
  enum { ROWS = 72, RAYS = 260 };
  float open = shines[LAST], own = lerp(1, STAR_R * WORD / DISC, calm);
  own *= 1 + .016f * smooth(T_SWELL_OVER - 1, T_SWELL_OVER + .5f, fly.T) *
                 sinf((fly.T - T_SWELL_OVER) * 2.51f); // it breathes
  V p = mul(in_word(f, d), WORD);
  float x = p.x, y = p.y, r = hypotf(x, y) / DISC;
  if (open <= 0 || r > 26 * open + blast)
    return c;
  if (r < open * own)
    return PAPER_WHITE;
  if (blast > 0) {
    if (r < (1.16f + .05f * noise(9 + 2 * x / (r * DISC), 9 + 2 * y / (r * DISC), 796)) * own)
      return v3(1, .84f, .50f); // a thin ring of gold stays
    r -= blast;                 // the rest flies off as it is, stroke by stroke
    if (r < .6f)
      return c;
  }
  float round = (atan2f(y, x) + 3.14159f) / TURN;
  static const struct {
    float at, wide, length;
  } ray[] = {// turns, turns, in discs
             {.075f, .0105f, 11}, {.205f, .0130f, 17}, {.345f, .0095f, 12}, {.455f, .0135f, 19},
             {.625f, .0110f, 14}, {.790f, .0140f, 21}, {.915f, .0100f, 13}};
  float thin = (r + 1.5f) / (r + 1.5f + blast);           // no stroke gets wider on its way
  Stroke k = stroke_of(r, round * RAYS, 1, 9, 0, 1, 792); // each a few strokes side by side
  for (int i = 0; i < COUNT(ray); i++) {
    float end = ray[i].length * open * lerp(.62f, 1.08f, rnd(k.row, 3, 793));
    if (fabsf(k.t / RAYS - ray[i].at) < ray[i].wide * thin && r + 1.2f * k.round < end)
      c = mul(r - k.round < .58f * end ? v3(1, .94f, .72f) : v3(.80f, .87f, .64f), k.ink);
  }
  k = stroke_of(r * 2.6f, round * ROWS, 1, 5, 0, .7f, 794); // a row is about 1 / 2.6 wide here
  if (fabsf(round * ROWS - k.t) > .5f * thin)
    return c;
  float at = TURN * k.t / ROWS, late = .9f * (rnd(k.row, 5, 793) - .5f);
  float uneven = (.72f + .62f * noise(5 + 1.6f * cosf(at), 5 + 1.6f * sinf(at), 795)) / open;
  float luck = rnd(k.row, 6, 793), longest = luck < .3f    ? 4.6f
                                             : luck < .72f ? 5.6f
                                                           : lerp(6.2f, 8.4f, luck);
  float strand = (round * ROWS - k.t + .5f) * 3,
        mid = floorf(strand) + .5f; // a row frays into three
  float end = longest / uneven - late - .9f * open * rnd(k.row, 7 + (int)mid, 793);
  float half = .5f * TURN * end / (3 * ROWS); // and each of them has a round end
  if (r > end - half && hypotf((r - end + half) / half, 2 * (strand - mid)) > 1)
    return c;
  float ring = (k.s / 2.6f + late) * uneven;
  int i = ring < 1.7f ? 0 : ring < 3.0f ? 1 : ring < 4.6f ? 2 : 3;
  return mul(coat[i], k.ink);
}

// ---- threads --------------------------------------------------------------------
// Where the light eats the gas away, thin threads of it stream off the edge.
static V threads(Hit h, V d, float unit, V c) {
  const Column *b = &column[h.by];
  V p = add(here.at, mul(d, h.by_s)), n = gas_normal(h.by, p, .012f);
  float off = gas_off(h.by, p), lit = gas_light(h.by, mad(p, n, -off));
  float along = p.x * -.55f + p.y * .83f, across = p.x * .83f + p.y * .55f,
        wide = 5 * unit * h.by_s;
  Widths w = widths_for(wide);
  Stroke k = stroke_of(along + 30, across + 30, w.width[w.share[1] > .5f], 13, 0, 3, b->seed + 9);
  float v = noise((k.t - 30) * 34 + 40, (k.s - 30) * 5 + 40, b->seed + 10) + .35f * (k.r - .5f);
  if (off < 2.2f * unit * h.by_s && lit > .50f)
    return mix(v3(1, .94f, .74f), v3(.62f, .80f, .62f), smooth(1.2f, 3.5f, h.by_s));
  if (lit < .48f || v < .33f + .52f * off / fminf(.045f, 22 * unit * h.by_s))
    return c;
  V colour = v > .95f ? v3(1, .80f, .50f) : v > .72f ? v3(.86f, .84f, .58f) : v3(.52f, .74f, .58f);
  return mul(mix(colour, v3(.36f, .62f, .55f), .7f * smooth(1.2f, 3.8f, h.by_s)), k.ink);
}

// ---- veils ----------------------------------------------------------------------
// Thin torn curtains of gas that let the light through in big holes. The first hangs across our way
// and opens as we come out of the rush. They are made of single long strokes: towards the outside
// there are fewer of them, and shorter ones.
typedef struct {
  float z, x, y, clear; // where our way goes through it, and how far round that it has a hole
  float size, much;     // of its folds; how much of it there is
  float low;            // none of it below this height
  int seed;
  V dark, half, lit; // lit: where the light stands right behind it
} Veil;
// clang-format off
static const Veil veil[] = { // the far one first
    {2.30f, .19f, .26f, .75f, .8f, .52f, .06f, 804, {.080f, .285f, .410f},
     {.110f, .360f, .450f}, {.240f, .530f, .520f}},
    {-1.24f, .115f, -.34f, .16f, 3.2f, .74f, -9, 808, {.150f, .085f, .300f},
     {.330f, .125f, .330f}, {.800f, .360f, .310f}}};
// clang-format on

static float veil_at(const Veil *b, float x, float y, float clear) { // 0 at its edge, more inside
  float u = (-.55f * x + .83f * y) * b->size, v = (.83f * x + .55f * y) * b->size;
  float curl = noise(u * .8f + 50, v * 1.2f + 50, b->seed + 1), off = hypotf(x - b->x, y - b->y);
  float n =
      .75f * fabsf(2 * noise(u * .7f + 1.5f * curl + 50, v * 1.9f + 1.5f * curl + 50, b->seed + 2) -
                   1) +
      .25f * noise(u * 2.2f + 50, v * 5 + 50, b->seed + 4);
  float thin = b->z < 0 ? .45f * smooth(159.2f, 157, fly.T) : 0; // as seen from afar
  return n - 1 + b->much - thin - .7f * smooth(1.5f * clear, .8f * clear, off) -
         smooth(b->low + .12f, b->low, y) -
         smooth(b->z < 0 ? 1.0f : 2.6f, b->z < 0 ? 2.0f : 4.2f, hypotf(x, y)); // each has an end
}

static float clear_now(const Veil *b) {
  return b->clear * (b->z < 0 ? 1 + .9f * smooth(T_PILLARS, T_PILLARS + 2, fly.T) : 1);
}

static V in_veil(const Frame *f, const Veil *b, V d, float unit, V c) {
  float s = (b->z - here.at.z) / d.z, x = here.at.x + d.x * s, y = here.at.y + d.y * s;
  if (s < .015f)
    return c;
  float along = -.55f * x + .83f * y, across = .83f * x + .55f * y; // combed towards the light
  float bend = .22f * noise(along * 2 + 40, across * 2 + 40, b->seed + 3);
  float to = (3.2f - here.at.z) / (b->z - here.at.z), clear = clear_now(b);
  float hx = here.at.x + (-.15f - here.at.x) / to,
        hy = here.at.y + (.75f - here.at.y) / to; // the light
  Widths w = widths_for(13 * unit * s);
  V sum = {0};
  for (int i = 0; i < 2; i++) {
    if (w.share[i] <= 0)
      continue;
    V colour = c;
    for (int coat = 0; coat < 2; coat++) {
      float width = w.width[i], l = 12 * width, t = (across + bend) / width + .5f * coat;
      int row = floori(t), key = b->seed + 5 + coat;
      float a = along / l + 7 * rnd(row, 1, key);
      int n = floori(a);
      float off = t - row - .5f, mid = (n + .5f - 7 * rnd(row, 1, key)) * l,
            side = (row + .5f - .5f * coat) * width - bend;
      float mx = -.55f * mid + .83f * side, my = .83f * mid + .55f * side,
            r = rnd(row, n, key + 40);
      if (b->z > last.z && blown_away(f, v3(mx, my, b->z), r))
        continue;
      float in = veil_at(b, mx, my, clear) + .16f * (r - .5f);
      float half = .5f * l * smooth(-.02f, .22f, in) * lerp(.7f, 1, r),
            end = fabsf(along - mid) - half + .5f * width;
      if (in <= .02f || half < 1.5f * width || hypotf(fmaxf(end / width, 0), off) > .48f)
        continue;
      float light = 1 - hypotf(mx - hx, my - hy) / (.30f * (b->z - here.at.z)) + .5f * (r - .5f);
      V ink = light > .45f ? b->lit : light > -.6f && r > .35f ? b->half : b->dark;
      colour = mul(ink, .96f + .08f * rnd(row, n, key + 41));
    }
    sum = add(sum, mul(colour, w.share[i]));
  }
  return sum;
}

// ---- all of it ------------------------------------------------------------------
static V to_here(V d) {
  return norm(v3(dot(d, here.right), dot(d, here.up), dot(d, here.ahead)));
}

static V on_gas(Hit h, V to, float unit, V c) { // c: what is behind the sea's gaps
  V sum = {0};
  Widths w = widths_for((h.who == SEA_HIT ? 12 : lerp(9, 14, smooth(.25f, 1, h.s))) * unit * h.s);
  for (int i = 0; i < 2; i++)
    if (w.share[i] > 0) {
      V k = h.who == SEA_HIT ? on_sea(h.at, h.s, w.width[i], c)
                             : on_column(h.who, h.at, h.s, to, w.width[i]);
      sum = add(sum, mul(k, w.share[i]));
    }
  return sum;
}

V pillars_colour(const Frame *f, V d, V c) {
  if (!here.on)
    return c;
  V to = to_here(d);
  float unit = f->cam.cy / 540 / f->cam.f;
  if (to.z < .05f)
    return c;
  Hit h = follow(to, unit, NEVER);
  if (h.who < 0 || (h.who == SEA_HIT && sea_there(h.at) < 1))
    c = behind(f, to, unit, c);
  if (h.who >= 0)
    c = on_gas(h, to, unit, c);
  if ((veil[0].z - here.at.z) / to.z < h.s) // the far veil: before the sky, behind the last star
    c = in_veil(f, &veil[0], to, unit, c);
  if (h.who < 0) {
    c = last_star(f, d, c);
    if (blast > 0) {
      V p = in_word(f, d);
      c = word_colour(p.x, p.y, p.z / f->cam.f, c);
    }
    if (h.by >= 0 && h.by < COLUMNS)
      c = threads(h, to, unit, c);
  } else if (h.who == SEA_HIT && h.at.z > .9f && fly.T > T_BLAST) {
    V p = in_word(f, d);
    float bend = noise(p.x * .022f + 90, p.y * .05f + 90, 777); // it lies on the billows
    if (bend > .36f)
      c = word_glow(p.x, p.y + 14 * (bend - .5f), c);
  }
  if (h.by == SEA_HIT && h.by_off < 2.6f + 2 * shines[LAST] &&
      h.s > h.by_s + .05f) { // a crest of the sea before it
    V p = add(here.at, mul(to, h.by_s));
    if (noise(p.x * 9 + 40, p.z * 9 + 40, 776) > 1.02f - .60f * sea_there(p)) {
      V far = sub(p, last);
      float star = shines[LAST] * smooth(1.7f, .9f, len(far));
      c = mix(mix(v3(1, .70f, .42f), v3(.60f, .80f, .60f), smooth(.9f, 3, h.by_s)),
              v3(1, .90f, .62f), star);
    }
  }
  if ((veil[1].z - here.at.z) / to.z < h.s)
    c = in_veil(f, &veil[1], to, unit, c);
  return c;
}
float pillars_hide(V d) {
  V to = to_here(d);
  if (!here.on || to.z < .05f)
    return 0;
  if (fly.T > 160.5f || follow(to, .001f, NEVER).who >= 0)
    return 1;
  float Z = (BACK - here.at.z) / to.z;
  return fmaxf(smooth(158, 160.5f, fly.T),
               smooth(5.4f, 4.4f, hypotf(here.at.x + to.x * Z, here.at.y + to.y * Z)));
}

// A star at p, `size` in 1/1080 of the picture height, if no gas stands before it.
static void star_at(Frame *f, V p, float size, int cross, V colour) {
  V d = sub(p, here.at);
  float far = len(d), unit = f->cam.cy / 540 / f->cam.f;
  d = mul(d, 1 / far);
  V way = in_space(d);
  if (fly.T > T_BLAST) { // none behind the word
    V w = in_word(f, way);
    if (word_covers(w.x, w.y))
      size *= smooth(T_BLAST + .6f, T_BLAST, fly.T);
  }
  const Veil *b = &veil[COUNT(veil) - 1]; // the near curtain hides it too
  float to = (b->z - here.at.z) / fmaxf(d.z, .1f);
  if (to > .015f && p.z > b->z)
    size *= smooth(.10f, 0, veil_at(b, here.at.x + to * d.x, here.at.y + to * d.y, clear_now(b)));
  if (d.z < .1f || dot(way, f->cam.F) < .3f || size < .2f || follow(d, unit, far).who >= 0)
    return;
  V at = mad(f->cam.o, way, 1e7f);
  before_sky(f, &at);
  draw_disc(f, at, 0, colour, size);
  if (cross) {
    float l = 3.4f * size * unit * to_camera(f, at).z;
    draw_line(f, mad(at, f->cam.U, -l), mad(at, f->cam.U, l), 0, colour,
              (Pen){.min = 1.3f, .taper = 1});
    draw_line(f, mad(at, f->cam.R, -l), mad(at, f->cam.R, l), 0, colour,
              (Pen){.min = 1.3f, .taper = 1});
  }
}

// What hangs round our way and slips past the lens, towards the edges of the picture. All of it is
// drawn nearer than the probe.
static V before_lens(const Frame *f, V d) {
  return mad(f->cam.o, in_space(d), 20 / d.z);
}

static int in_the_way(const Frame *f, V d, float unit) { // of nothing, and itself in the picture
  float far = len(d);
  return d.z > .03f && hypotf(d.x, d.y) > .24f * d.z && dot(in_space(d), f->cam.F) > .3f * far &&
         follow(mul(d, 1 / far), unit, far).who < 0;
}

// How far from the middle of the picture, where the probe and the last star are, in half heights.
static float off_middle(const Frame *f, V d) {
  V w = in_space(d);
  float to_px = f->cam.f / (f->cam.cy * fmaxf(dot(w, f->cam.F), 1e-6f));
  return to_px * hypotf(dot(w, f->cam.R), dot(w, f->cam.U));
}

static V round_our_way(int i, float least, float most, int seed) {
  float z = lerp(-1.60f, 1.40f, rnd(i, 1, seed)), a = TURN * rnd(i, 2, seed);
  float off = lerp(least, most, rnd(i, 3, seed)), way = clamp((z + 1.65f) / 1.9f, 0, 1);
  return v3(lerp(.14f, 0, way) + off * cosf(a), lerp(-.38f, -.09f, way) + .7f * off * sinf(a), z);
}

static void dust_of_gas(Frame *f, float unit, float out) { // short plain strokes
  enum { GRAINS = 520 };
  const V tail = norm(v3(.50f, -.80f, -.20f));
  for (int i = 0; i < GRAINS; i++) {
    V d = sub(round_our_way(i, .05f, .75f, 797), here.at);
    if (!in_the_way(f, d, unit))
      continue;
    float far = len(d), r = rnd(i, 4, 797),
          reach = fminf(.004f * lerp(.5f, 1.5f, r), 26 * unit * far);
    int dark = follow(mul(d, 1 / far), unit, NEVER).who >= 0;
    float shows = out * smooth(.03f, .10f, d.z) * smooth(1.5f, .9f, d.z);
    if (shows < .05f)
      continue;
    draw_line(f, before_lens(f, d), before_lens(f, mad(d, tail, reach)), 0,
              dark ? v3(.93f, .56f, .34f) : v3(1, .95f, .78f),
              (Pen){.min = lerp(1.5f, 4.2f, r * r) * clamp(.12f / far, .5f, 1), .fade = 1 - shows});
  }
}

// Small dark globules, torn like the pillars: a heap of plum strokes, with one edge that burns.
static void globules(Frame *f, float unit, float out) {
  enum { GLOBULES = 17, STROKES = 34 };
  static const V plum[] = {{.150f, .080f, .245f}, {.205f, .100f, .300f}, {.115f, .065f, .210f}};
  const V tail = norm(v3(.42f, -.85f, -.20f));
  for (int i = 0; i < GLOBULES; i++) {
    V d = sub(round_our_way(i, .10f, .42f, 799), here.at);
    float far = len(d), r = lerp(.0035f, .011f, rnd(i, 4, 798)), most = .021f * far;
    if (!in_the_way(f, d, unit) || r < 1.5f * unit * far)
      continue;
    r = fminf(r, most) * out * smooth(.03f, .09f, d.z) * smooth(.35f, .60f, off_middle(f, d));
    if (r <= 0)
      continue;
    for (int m = 0; m < 3 * STROKES; m++) { // its burning edge first; the dark lies on it
      int coat = m / STROKES, n = m % STROKES;
      float down = powf(rnd(n, 1, 820 + i), 1.4f); // 0 in its head, 1 at the end of its tail
      V from =
          add(d, mul(mulv(sphere_dir(n, 850 + i), v3(1, .8f, .4f)), .62f * r * (1 - .72f * down)));
      from = mad(from, tail, 2.6f * r * down);
      if (coat < 2)
        from = add(from, mul(v3(-.70f, .62f, 0), (coat ? .20f : .38f) * r * (1 - .6f * down)));
      V c = coat == 2 ? plum[n % 3] : coat ? v3(.86f, .40f, .30f) : v3(1, .84f, .55f);
      if (coat < 2 && down > (coat ? .75f : .45f))
        continue;
      draw_line(f, before_lens(f, from),
                before_lens(f, mad(from, tail, r * lerp(.5f, 1.3f, rnd(n, 2, 820 + i)))),
                .40f * r / d.z * 20 * (1 - .6f * down), c, (Pen){.min = 1, .taper = 1});
    }
  }
}

// Where the blast has cleared the sky more stars come out: they stand round the last
// star, straight across our way through the nebula. Two of them twinkle on a beat.
static void stars_of_the_dark(Frame *f) {
  enum { STARS = 90 };
  static const struct {
    float x, y, T; // x, y: like those of the word, but along the axes of the nebula
  } twinkle[] = {{-265, 205, T_SWELL_OVER}, {165, 178, T_SWELL_OVER + 1.25f}};
  if (blast <= 0)
    return;
  for (int i = 0; i < STARS + COUNT(twinkle); i++) {
    int k = i - STARS;
    V p = v3(lerp(-900, 1100, rnd(i, 1, 788)), lerp(-60, 620, rnd(i, 2, 788)), 0);
    float size = rnd(i, 3, 788) > .8f ? 2.9f : 1.7f;
    if (k >= 0) {
      p = v3(twinkle[k].x, twinkle[k].y, 0);
      size = 3 + 5 * powf(clamp(1 - fabsf(fly.T - twinkle[k].T - .1f) / .45f, 0, 1), 1.5f);
    }
    float came = blast - hypotf(p.x, p.y) * WORD / DISC;
    star_at(f, mad(last, p, WORD), size * smooth(0, 5, came), k >= 0,
            rnd(i, 4, 788) < .3f ? v3(1, .90f, .72f) : PAPER_WHITE);
  }
}

void nebula_stars(Frame *f) {
  enum { STARS = 190 };
  float out = smooth(158.5f, 161, fly.T);
  if (!here.on || out <= 0)
    return;
  for (int i = 0; i < STARS; i++) {
    float z = lerp(-1.2f, 3.1f, sqrtf(rnd(i, 1, 795))), wide = 1.1f * (z + 2.4f),
          r = rnd(i, 4, 795);
    V p = v3(wide * (2 * rnd(i, 2, 795) - 1), lerp(-.5f, .78f * wide, rnd(i, 3, 795)), z);
    float size = r > .96f ? 4.6f : r > .78f ? 3.1f : 1.9f;
    star_at(f, p, size * out, r > .96f, r < .3f ? v3(1, .90f, .72f) : PAPER_WHITE);
  }
  stars_of_the_dark(f);
  dust_of_gas(f, f->cam.cy / 540 / f->cam.f, out * smooth(T_BLAST + 1, T_BLAST, fly.T));
  globules(f, f->cam.cy / 540 / f->cam.f, out * smooth(T_STAR + 1.5f, T_STAR, fly.T));
  for (int i = 0; i < LAST; i++) {
    float flash = fly.T < young[i].T ? 0 : powf(clamp(1 - (fly.T - young[i].T) / .8f, 0, 1), 2);
    star_at(f, star_place(i), shines[i] * (5.5f + 10 * flash), 1, PAPER_WHITE);
  }
}

void pillars_now(void) {
  here.on = fly.T > T_LEAVING;
  if (!here.on)
    return;
  heap_up();
  here.at = nebula_place(fly.T);
  here.ahead = space_dir(0, 0), here.right = space_dir(90, 0), here.up = space_dir(0, 90);
  last = young[LAST].at;
  last.y = lerp(last.y, .50f, smooth(T_STAR + 1, T_BLAST - .5f, fly.T)); // it rises like a sun
  blast = 23 * powf(fmaxf(fly.T - T_BLAST, 0), .75f);
  calm = smooth(T_BLAST, T_BLAST + .8f, fly.T);
  for (int i = 0; i < YOUNG; i++)
    shines[i] = smooth(young[i].T - 1 / FPS, young[i].T + (i == LAST ? .6f : .35f), fly.T);
}
