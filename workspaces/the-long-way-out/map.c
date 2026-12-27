// map.c: the land round the launch pad: a narrow island between the lagoon and the ocean.
#include "map.h"

static float hill(float x, float middle, float half) {
  x = (x - middle) / half;
  return expf(-x * x);
}

// ---- the great outline ------------------------------------------------------------
static float lagoon_side(float south) { return -150 + 80 * noise(south / 400 + 9, 1, 481); }

static float ocean_side(float south) {
  return 900 + 700 * noise(south / 1700 + 5, 3, 480) + 14000 * hill(south, 15000, 7000) +
         90000 * hill(south, 160000, 60000);
}

static float mainland(float south, float east) { // metres into it
  float shore = -4300 + 900 * noise(south / 2500 + 2, 7, 482);
  float gulf = -260000 + 60000 * noise(south / 90000, 5, 483);
  return fmaxf(fminf(shore - east, east - shore + 9000), fminf(-22000 - east, east - gulf));
}

// ---- the small forms --------------------------------------------------------------
// The islets that the opening picture shows: middle, half length and half width, how far turned.
static const struct { float x, z, a, b, turn; } islet[] = {
    {-298, -52, 106, 22, .02f}, {76, -276, 98, 17, -.12f}, {-191, -335, 15, 5, .1f},
    {-341, -288, 82, 20, .1f}};

static float islets(float x, float z) { // metres into them
  float most = -1e3f;
  for (int i = 0; i < COUNT(islet); i++) {
    float c = cosf(islet[i].turn), s = sinf(islet[i].turn);
    float dx = x - islet[i].x, dz = z - islet[i].z;
    float u = (dx * c + dz * s) / islet[i].a, v = (dz * c - dx * s) / islet[i].b;
    most = fmaxf(most, (1 - sqrtf(u * u + v * v)) * islet[i].b);
  }
  return most;
}

// Noise around 0 with so many metres to a bump; none when its bumps are too small to be seen.
static float bumps(float x, float z, float size, float seen, int seed) {
  float share = smooth(1.5f * size, .7f * size, seen);
  return share > 0 ? share * (noise(x / size, z / size, seed) - .5f) : 0;
}

// All others: marsh cut into islands by winding creeks. The water before the pad stays open.
static float marshes(float x, float z, float seen) {
  float a = noise(x / 270, z / 270, 512) - .5f, b = noise(x / 270, z / 270, 513) - .5f;
  float u = .87f * x + .5f * z + 260 * a, v = .87f * z - .5f * x + 260 * b;
  float n = .56f * bumps(u, 1.4f * v, 560, seen, 514) + .30f * bumps(u, v, 200, seen, 515) +
            .14f * bumps(u, v, 80, seen, 516);
  float open = .5f * smooth(520, 260, hypotf((x + 80) * .9f, z + 330));
  float d = (n - .045f - open) * 520;
  if (seen > 200)
    return d;
  return fminf(d, (fabsf(noise(u / 300, v / 230, 517) - .5f) - .035f) * 420);
}

// A bay north of the pad, where the path of the sun on the water runs on: metres into it.
static float bay(float x, float z) {
  static const float c[][3] = { // round pieces: south, east, radius
      {-262, -130, 128}, {-282, 40, 118}, {-330, 190, 92}, {-392, 310, 58}};
  float most = -1e3f;
  for (int i = 0; i < COUNT(c); i++)
    most = fmaxf(most, c[i][2] - hypotf(x - c[i][0], (z - c[i][1]) * .8f));
  return most;
}

// The road over the lagoon to the mainland.
static const float causeway[][2] = {{0, 0},         {120, -95},     {330, -350},
                                    {1130, -880},   {2100, -2300},  {2500, -4600}};

static float to_line(float x, float z, const float *a, const float *b) { // metres to it
  float wx = b[0] - a[0], wz = b[1] - a[1];
  float k = clamp(((x - a[0]) * wx + (z - a[1]) * wz) / (wx * wx + wz * wz), 0, 1);
  return hypotf(x - a[0] - k * wx, z - a[1] - k * wz);
}

float road_at(float x, float z) {
  float near = fabsf(z - 330 - 70 * sinf(x / 640)); // along the island
  for (int i = 0; i + 1 < COUNT(causeway); i++)
    near = fminf(near, to_line(x, z, causeway[i], causeway[i + 1]));
  if (z > 0 && z < 335) // from there to the pad
    near = fminf(near, fabsf(x - 14 * sinf(z / 70)));
  return fminf(near, fabsf(hypotf(x * .86f, z) - 122) + 2); // a narrow one round the pad
}

// Old beaches lie on the island as long low ridges beside the coast; their rows bend like this.
static float ridge(float x, float z) { return z + 90 * noise(x / 520, z / 700, 510); }

// Between them stands water: metres to its edge, below 0 in it.
static float pools(float x, float z, float seen) {
  float wet = noise(x / 900 + 4, z / 420, 511), r = ridge(x, z);
  float n = noise(x / 330 + 7, r / 46, 508);
  if (seen < 90)
    n += .22f * noise(x / 70, r / 24, 509);
  else
    n += .11f;
  return (.98f - .30f * wet - n) * 62;
}

float shore_at(float x, float z, float seen) {
  float dunes = ocean_side(x) - z, pad = hypotf(x, z), in = z - lagoon_side(x);
  if (in > -60 && in < 200 && pad > 160) // lobes of marsh along the lagoon
    in += 95 * bumps(x, 700, 170, seen, 518) + 60 * bumps(x, z, 70, seen, 519);
  float d = fminf(fminf(in, dunes), -bay(x, z));
  d = fmaxf(d, islets(x, z));
  if (z < 0)
    d = fmaxf(d, marshes(x, z, seen));
  if (d > -70)
    d += 15 * bumps(x, z, 64, seen, 502) + 7 * bumps(x, z, 21, seen, 503);
  if (d > 4 && pad > 170 && z > -40 && seen < 400)
    d = fminf(d, fmaxf(pools(x, z, seen), fmaxf(170 - pad, 190 - dunes)));
  if (seen < 25) // else the dam is finer than the strokes
    d = fmaxf(d, fminf(DAM - road_at(x, z), dunes - 60));
  return fmaxf(d, mainland(x, z));
}

int wood_at(float x, float z, float seen) {
  float dunes = ocean_side(x) - z, r = ridge(x, z);
  if (hypotf(x, z) < 210 || dunes < 80 || road_at(x, z) < 16 || seen > 500)
    return 0;
  float n = noise(x / 240, r / 52, 506) + (seen < 90 ? .3f * noise(x / 60, r / 26, 507) : .15f);
  return n > (z < -60 ? .98f : dunes < 330 ? .74f : .86f);
}

Land land_at(float x, float z, float seen) {
  if (shore_at(x, z, seen) <= 0)
    return OPEN_WATER;
  if (fabsf(x) < 26 && fabsf(z) < 19)
    return PAD_DECK;
  if (z > 0 && ocean_side(x) - z < 46 + 16 * noise(x / 60, 2, 505))
    return BEACH;
  return wood_at(x, z, seen) ? WOODLAND : MARSHLAND;
}

// ---- what stands upright ---------------------------------------------------------
const Reed_bank reed_bank[REED_BANKS] = {
    {-2600, 2300, 2600, 2300, 5, 16, .55f, 0},   // woods beyond the ocean's dunes
    {-1150, 640, 60, 560, 3.6f, 11, .45f, 0},    // the far side of the bay
    {200, 420, 1400, 420, 3.6f, 10, .40f, 0},
    {-760, 60, -330, 40, 2.6f, 7.5f, .40f, 1},   // the hook in the north
    {-120, -118, 430, -122, 1.5f, 5, .12f, 1},   // the island's own shore
    {-400, -52, -196, -44, 2, 5.5f, .42f, 1},    // an islet before the bay
    {-22, -285, 165, -262, 1.7f, 3.4f, .28f, 2}, // a tongue on the right
    {-204, -337, -178, -333, 1.5f, 2.2f, .16f, 2},
    {-420, -300, -262, -276, 1.7f, 3.8f, .30f, 2}};

// A bush: round lobes of leaves, the highest near its middle. u: metres from there; r: half width.
static float crown(float u, float r, int seed) {
  enum { LOBES = 6 };
  float y = 0;
  for (int k = 0; k < LOBES; k++) {
    float at = r * ((k + .5f + .7f * (rnd(seed, k, 838) - .5f)) / LOBES * 1.9f - .95f);
    float wide = r * (.24f + .20f * rnd(seed, k, 839)), v = (u - at) / wide;
    float high = r * (1.02f - .85f * at * at / (r * r)) * (.70f + .45f * rnd(seed, k, 842));
    if (fabsf(v) < 1)
      y = fmaxf(y, high - .55f * wide * (1 - sqrtf(1 - v * v)) - .7f * high * powf(fabsf(v), 5));
  }
  return y > 0 ? y + .10f * r * noise(u / r * 9, seed * 3.7f, 840) : 0;
}

// Grass, and bushes in clumps; both sink towards the ends.
float bank_top(int i, float along) {
  const Reed_bank *b = &reed_bank[i];
  float all = hypotf(b->x1 - b->x0, b->z1 - b->z0), g = b->grass, h = b->tree;
  if (along <= 0 || along >= all)
    return 0;
  float soft = fminf(9 * g, .35f * all);
  float ends = smooth(0, soft, along) * smooth(0, soft, all - along);
  float y = g * (.25f + .75f * ends) * (.55f + .9f * noise(along / g * .22f, i * 7.f, 830)) +
            .22f * g * noise(along / g * 1.7f, i * 7.f, 841);
  float cell = h * 1.25f;
  int c = floori(along / cell);
  for (int k = c - 1; k <= c + 1; k++) {
    float clump = noise(k * .23f, i * 5 + 2.f, 831);
    if (clump < 1 - b->trees - .12f * rnd(k, i, 832) || rnd(k, i, 836) < .15f)
      continue;
    float r = h * (.50f + .55f * rnd(k, i, 833)), at = (k + rnd(k, i, 834)) * cell;
    y = fmaxf(y, ends * (h * .28f * rnd(k, i, 835) + crown(along - at, r, k * 16 + i)));
  }
  return y;
}
