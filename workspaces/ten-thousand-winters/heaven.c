// heaven.c: how the sky is painted: strokes round the whole dome, and in them bands of colour, the
// sun, clouds, stars, the aurora. All it needs to know of the moment stands in sky_air.
#include "sky.h"

#define TURN 6.2831853f

// ---- strokes ----------------------------------------------------------------------------
typedef struct {
  float s, t; // where this stroke takes its colour
  float s2;   // ... and once more, for shapes whose strokes shall end round on both sides
  float r;    // its random number, 0..1
  float ink;  // brightness: overlaps, streaks of the nib
  int gap;    // the paper shows
  int horn;   // 1 where its end flares out hollow round the end of its neighbour
  float beside, beside_r; // ... and that neighbour's s and r
} Mark;

static int wrapped(int i, int n) { return n > 0 ? ((i % n) + n) % n : i; }

// The stroke through (s, t). around: length of a closed row, 0 for an open one. parts: a stroke may
// change its colour so many times less one, never close to its ends: no slivers.
static Mark mark_at(
    float s, float t, float width, float length, float around, int parts, float ragged, int seed) {
  float a = t / width, l = width * length;
  int row = floori(a), count = 0;
  float f = a - row, q = f - .5f;
  if (around > 0) {
    count = (int)fmaxf(1, around / l + .5f);
    l = around / count;
  }
  // of two strokes that meet either may lie on top with its round end
  float round = .62f * width * (1 - sqrtf(fmaxf(1 - 3.7f * q * q, 0)));
  float first = rnd(row, seed, 3) * 9, b = s / l + first;
  int next = floori(b + .5f), m = wrapped(next, count);
  float end = next + .5f * (rnd(row, m, seed + 1) - .5f);
  float side = rnd(row, m, seed + 4) < .5f ? 1 : -1;
  int late = b + side * round / l >= end, at = late ? next : next - 1;
  int n = wrapped(at, count), o = wrapped(late ? next - 1 : next, count);
  float from = at + .5f * (rnd(row, n, seed + 1) - .5f);
  float to = at + 1 + .5f * (rnd(row, wrapped(at + 1, count), seed + 1) - .5f);
  float own = (rnd(row, n, seed + 9) - .5f) * ragged * width,
        turn = own > 0 ? round / l : -round / l;
  int i = (int)clamp((b + turn - from) / (to - from) * parts, 0, parts - .5f);
  int j = (int)clamp((b - turn - from) / (to - from) * parts, 0, parts - .5f);
  float place = from + (to - from) * (i + .5f) / parts,
        place2 = from + (to - from) * (j + .5f) / parts;
  float his = (rnd(row, o, seed + 9) - .5f) * ragged * width,
        near = late ? end - .5f / parts : end + .5f / parts;
  float ink = .97f + .06f * rnd(row, n, seed);
  ink *= f < .07f ? 1.04f : f < .14f ? .955f : 1;
  ink *= 1 + .04f * (rnd((int)(f * 9), row, seed + 5) - .5f);
  return (Mark){.s = (place - first) * l + own,
                .s2 = (place2 - first) * l + own,
                .t = (row + .5f) * width,
                .r = rnd(row, n, seed + 2),
                .ink = ink,
                .gap = f > .91f && rnd(row, n, seed + 6) < .15f && fabsf(b - end) > .12f,
                .horn = (late ? b - end : end - b) * l < round,
                .beside = (near - first) * l + his,
                .beside_r = rnd(row, o, seed + 2)};
}

// Rows run round an axis that leans a little, so that they climb through the picture.
static float unrest(float s) { return .022f * sinf(s * 3 + 1.9f) + .010f * sinf(s * 7 + 2); }

typedef struct { // a stroke on the dome: the direction of its place, and of its neighbour's
  V at, at2, beside;
  float r, beside_r, ink;
  int gap, horn;
} Touch;

static Touch dome_touch(V d, float width, float length, int parts, float ragged, int seed) {
  const V pole = v3(-.128f, .9901f, .058f), to = v3(.9918f, .1278f, 0),
          side = v3(-.0074f, .0575f, -.9983f);
  float s = atan2f(dot(d, side), dot(d, to));
  float t = asinf(clamp(dot(d, pole), -1, 1)) + unrest(s);
  float middle = (floori(t / width) + .5f) * width, shrink = fmaxf(cosf(middle), .06f);
  Mark k = mark_at(s * shrink, t, width, length, TURN * shrink, parts, ragged, seed);
  const float place[3] = {k.s / shrink, k.s2 / shrink, k.beside / shrink};
  V at[3];
  for (int i = 0; i < 3; i++) {
    float t2 = k.t - unrest(place[i]);
    at[i] = add(mul(pole, sinf(t2)),
        mul(add(mul(to, cosf(place[i])), mul(side, sinf(place[i]))), cosf(t2)));
  }
  return (Touch){at[0], at[1], at[2], k.r, k.beside_r, k.ink, k.gap, k.horn};
}

static float round_angle(float a) { return a - TURN * floorf(a / TURN + .5f); }
static float height_of(V d) { return asinf(clamp(d.y, -1, 1)); }

// Half way from blue to gold lies grey; a painter goes round it, through something lighter.
static V through_light(V a, V b, float k) {
  float lift = .55f * k * (1 - k) * fabsf((b.x - b.z) - (a.x - a.z)) * smooth(.25f, .7f, a.z);
  return add(mix(a, b, k), v3(lift, lift * .85f, lift * .55f));
}

// The setting sun from white-gold to red, in five steps.
V sky_sun_colour(float step) {
  static const V suns[6] = {{1, .97f, .74f}, {1, .90f, .42f}, {1, .74f, .16f}, {1, .52f, .07f},
      {1, .31f, .06f}, {.95f, .13f, .13f}};
  int i = clamp(step, 0, 4);
  return mix(suns[i], suns[i + 1], clamp(step - i, 0, 1));
}

// ---- the open sky ------------------------------------------------------------------------
static V open_sky(V d, float r) { // bands, in half steps, and the glow round the sun
  // where each band is pure
  static const float top[7] = {-.02f, .045f, .105f, .19f, .31f, .47f, .70f};
  float e = height_of(d), az = atan2f(d.x, d.z);
  e += .05f * (r - .5f) * (.5f + e) + .05f * (noise(d.x * 3 + 31, d.z * 3 + 17, 84) - .5f);
  int i = 0;
  while (i < 5 && e > top[i + 1])
    i++;
  float u = clamp((e - top[i]) / (top[i + 1] - top[i]), 0, 1);
  u += r < .10f ? -.34f : r > .90f ? .34f : 0; // some strokes stray
  V low = sky_air.band[i], high = sky_air.band[i + 1];
  V c = u < .25f ? low : u < .75f ? mix(low, high, .5f) : high;
  if (sky_air.glow > 0) {
    V h = sky_air.sun;
    float off = acosf(clamp(dot(d, h), -1, 1)) + .05f * (r - .5f);
    if (sky_air.rays > 0) { // long rays, wider outward
      float a = atan2f(e - height_of(h), round_angle(az - atan2f(h.x, h.z)));
      float ray = noise(a * 5.1f + 20, 3, 260) + .5f * noise(a * 13 + 40, 4, 261);
      off *= 1 + sky_air.rays * (ray > .92f ? -.45f : ray > .74f ? -.12f : .28f);
    }
    float g = off / sky_air.glow;
    const V hot = sky_air.hot;
    c = g < .10f   ? mix(hot, sky_air.disc, .35f)
        : g < .27f ? hot
        : g < .48f ? through_light(c, hot, .70f)
        : g < .72f ? through_light(c, hot, .42f)
        : g < 1    ? through_light(c, hot, .18f)
                   : c;
  }
  return c;
}

// ---- thin clouds: streaks, bars, bands of smoke ----------------------------------------------
static float thin_cloud(V d, float r, int held, V *c) { // 0 none .. 1
  float bars = held ? .4455f : sky_air.bars; // held: what they were at T 116
  float e = height_of(d), az = atan2f(d.x, d.z);
  float in = smooth(sky_air.bar_low - .04f, sky_air.bar_low + .03f, e) *
             smooth(sky_air.bar_high + .14f, sky_air.bar_high, e);
  if (bars <= 0 || in <= 0)
    return 0;
  float t = held ? SKY_HOLDS : sky_air.T > 100 ? sky_air.run : sky_air.T > 60 ? sky_air.T - 120
      : sky_air.T,
      drift = t * .010f;
  float bow = .06f * noise(az * 1.3f + 9, 2, 262), l = sky_air.bar_long;
  float v = .64f * noise(az * 3.4f / l + drift + 40, (e + bow) * 19 + 5, 263) +
            .36f * noise(az * 8 / l + drift * 1.7f + 40, (e + bow) * 44 + 5, 264) +
            .05f * (r - .5f);
  float in_it = v - 1 + .62f * bars * in;
  // the evening's streaks: each only grows, it does not blink
  float coming = sky_air.T > 50 ? smooth(68, 64, sky_air.T) : 0;
  if (sky_air.disc_size > 0) // the sun stands free
    in_it -=
        lerp(.5f, 1.2f, coming) * smooth(lerp(2.4f, 4, coming), lerp(1.5f, 2.8f, coming),
                                      acosf(clamp(dot(d, sky_air.sun), -1, 1)) / sky_air.disc_size);
  if (in_it < 0)
    return 0;
  float there = coming > 0 ? clamp(in_it / (.07f * coming), 0, 1) : 1;
  if (coming > 0 && sky_air.T < 64) // it has its last colour from the start
    in_it += .62f * (.74f - bars) * in;
  if (sky_air.against > 0) { // before a low sun: dark bodies with burning edges
    V body = mix(sky_air.cloud[1], sky_air.cloud[2], .65f);
    *c = in_it < .045f  ? sky_air.cloud[0]
         : in_it < .10f ? sky_air.cloud[1]
                        : mix(sky_air.cloud[1], body, sky_air.against);
  } else
    *c = in_it > .13f   ? sky_air.cloud[0]
         : in_it > .05f ? mix(sky_air.cloud[0], sky_air.cloud[1], .55f)
                        : sky_air.cloud[1];
  return there;
}

// three thin ones of unequal length before the red sun, none across its middle; they come in from
// the right
static int sun_bar(V d) {
  // up, right, half length, half width
  static const float bars[3][4] = {
      {-.72f, -.55f, .95f, .060f}, {-.47f, .75f, 1.25f, .085f}, {.56f, .80f, .62f, .045f}};
  float t = sky_air.T, s = sky_air.disc_size;
  float up = (height_of(d) - height_of(sky_air.sun)) / s,
        right = round_angle(atan2f(d.x, d.z) - atan2f(sky_air.sun.x, sky_air.sun.z)) / s;
  if (fabsf(up) > 1 || fabsf(right) > 9)
    return 0;
  for (int k = 0; k < 3; k++) {
    float x = right - bars[k][1] - .03f * (k - 1) * (t - 73) -
              8 * smooth(69.8f + .3f * k, 68.4f + .3f * k, t);
    float along = clamp(x / bars[k][2], -1, 1), y = up - bars[k][0] - .03f * sinf(3 * along + k),
          wide = bars[k][3] * (1 - .45f * along * along);
    float over = fmaxf(fabsf(x) - bars[k][2] + wide, 0);
    if (over * over + y * y < wide * wide)
      return 1;
  }
  return 0;
}

static int smoke_band(V d, float r, V *c) { // long dark bars over the west, also before the sun
  float e = height_of(d), az = atan2f(d.x, d.z), t = sky_air.T;
  float v = .62f * noise(az * 2.1f + t * .035f + 30, e * 26 - .4f * az + 9, 265) +
            .38f * noise(az * 6.5f + t * .06f + 30, e * 60 + 9, 266) + .08f * (r - .5f);
  float need = 1 - .55f * sky_air.smoke * smooth(.42f, .10f, e);
  // the disc stays clear: it has bars of its own
  if (sky_air.disc_size > 0) {
    float off = acosf(clamp(dot(d, sky_air.sun), -1, 1)) / sky_air.disc_size;
    need += .5f * smooth(2.3f, 1.4f, off);
  }
  if (v < need)
    return 0;
  *c = v > need + .14f ? sky_air.cloud[2] : mix(sky_air.cloud[2], sky_air.cloud[1], .5f);
  return 1;
}

// ---- heaped clouds ---------------------------------------------------------------------------
int sky_heap(int a, int b, float *x, float *z, float *r) {
  if (rnd(a, b, 270) > .66f)
    return 0;
  *x = (a + .5f + .62f * (rnd(a, b, 271) - .5f)) * SKY_CELL + sky_air.wind_x;
  *z = (b + .5f + .62f * (rnd(a, b, 272) - .5f)) * SKY_CELL + sky_air.wind_z;
  *r = lerp(330, 760, rnd(a, b, 273));
  return 1;
}

// the ones to be seen: few and great
int sky_great_cloud(int a, int b, float *x, float *z, float *r) {
  if (rnd(a, b, 290) > .76f)
    return 0;
  *x = (a + .5f + .5f * (rnd(a, b, 291) - .5f)) * SKY_GREAT + sky_air.wind_x;
  *z = (b + .5f + .5f * (rnd(a, b, 292) - .5f)) * SKY_GREAT + sky_air.wind_z;
  *r = lerp(750, 1450, rnd(a, b, 293));
  return 1;
}

float cloud_shadow(float x, float z) {
  if (sky_air.shade <= 0)
    return 0;
  float k = SKY_CLOUDS_AT / fmaxf(sky_air.light.y, .3f); // up along the light to the clouds
  x += sky_air.light.x * k;
  z += sky_air.light.z * k;
  int a = floori((x - sky_air.wind_x) / SKY_CELL), b = floori((z - sky_air.wind_z) / SKY_CELL);
  float rough =
      .30f * (noise(x / 150, z / 150, 274) - .5f) + .12f * (noise(x / 40, z / 40, 275) - .5f);
  for (int j = b - 1; j <= b + 1; j++)
    for (int i = a - 1; i <= a + 1; i++) {
      float cx = 0, cz = 0, r = 1;
      if (!sky_heap(i, j, &cx, &cz, &r))
        continue;
      float dx = (x - cx) / r, dz = (z - cz) / (r * .72f), out = sqrtf(dx * dx + dz * dz),
            size = sky_air.shade - rough;
      if (size <= 0 || out > 1.8f * size)
        continue;
      // bulges of different size, no two clouds alike; they travel with the cloud
      float round = atan2f(dz, dx), own = TURN * rnd(i, j, 276);
      size *= 1 + .24f * sinf(2 * round + own) + .20f * sinf(3 * round + 2.3f * own) +
              .13f * sinf(5 * round + 4.1f * own);
      float px = x - sky_air.wind_x, pz = z - sky_air.wind_z;
      size *= 1 + .55f * (noise(px / 19, pz / 14, 295) - .5f) +
              .30f * (noise(px / 6, pz / 5, 296) - .5f);
      // light falls through near the border
      int hole = out > .50f * size && noise(px / 15 + 7, pz / 9, 297) > .66f;
      if (out < size && !hole)
        return 1;
    }
  return 0;
}

// One head of a heaped cloud: a ball whose strokes run round it and whose rim bulges.
// Returns 0 outside it, else its tone + 1 (lit, half, shade).
static int cloud_head(
    float dx, float dy, int rings, float across, float up, float towards, float low, int seed) {
  float round = atan2f(dy, dx), out = sqrtf(dx * dx + dy * dy);
  if (out > 1.12f)
    return 0;
  // the rim: small bulges of different width, each a piece of a circle
  float place = (round / TURN + .5f + .02f * sinf(3 * round + seed)) * (5 + seed % 3),
        in = 2 * (place - floorf(place)) - 1;
  float bulge = .10f * sqrtf(fmaxf(1 - in * in, 0)) - .02f;
  float ring = out / (1 + bulge * smooth(.35f, .85f, out)), width = 1.f / rings;
  if (ring >= 1)
    return 0;
  float middle = (floori(ring * rings) + .5f) * width;
  Mark k = mark_at(round * middle, ring, width, 4.2f, TURN * middle, 1, .5f, seed);
  float at = k.s / middle, nx = cosf(at) * middle, ny = sinf(at) * middle,
        nz = sqrtf(fmaxf(1 - middle * middle, 0));
  float light = nx * across + ny * up + nz * towards + .22f * (k.r - .5f) + low;
  return light > .10f ? 1 : light > -.16f ? 2 : 3;
}

// How much of a heap is left here when the evening frays it: streaks along the wind, the border
// goes first.
static float heap_left(const Heap h, V d) {
  float e = height_of(d), x = round_angle(atan2f(d.x, d.z) - h.az) * cosf(e) / h.wide,
        y = (e - h.base) / h.wide;
  float tall = h.high + .15f, dx = x / 1.05f, dy = (y - .38f * tall) / (.62f * tall),
        deep = 1 - sqrtf(dx * dx + dy * dy);
  // the noise stands still in the sky: what has gone does not come back
  float az = atan2f(d.x, d.z), n = .62f * noise(az * 8 + 40, e * 44 + 9, 298) +
                                   .38f * noise(az * 24 + 90, e * 102 + 9, 299);
  return clamp((.55f * deep + 1.25f * n - 1.75f * sky_air.fray + .35f) / .16f, 0, 1);
}

static int heaped_cloud(V d, V *c) {
  // x, height as a share of the whole, radius: from the back to the front; the first is the great
  // head
  static const float heads[11][3] = {{.12f, 1, .46f}, {-.30f, .74f, .33f}, {.46f, .66f, .30f},
      {.02f, .55f, .42f}, {-.60f, .40f, .27f}, {.72f, .30f, .24f}, {-.22f, .34f, .36f},
      {.34f, .26f, .36f}, {-.84f, .16f, .19f}, {-.52f, .12f, .25f}, {.93f, .10f, .17f}};
  float e = height_of(d), az = atan2f(d.x, d.z);
  int found = 0;
  for (int i = 0; i < sky_air.n_heaps; i++) { // the far ones first
    const Heap h = sky_air.heap[i];
    float x = round_angle(az - h.az) * cosf(e) / h.wide, y = (e - h.base) / h.wide;
    if (fabsf(x) > 1.35f || y < 0 || y > h.high + .25f)
      continue;
    float turn = round_angle(atan2f(sky_air.sun.x, sky_air.sun.z) - az),
          high = fmaxf(sky_air.sun.y, 0), flat = sqrtf(1 - high * high);
    float across = .75f * sinf(turn) * flat, up = .40f + .45f * high,
          towards = -.24f * cosf(turn) * flat;
    int great = h.seed > 1023; // the one behind the castle's rock: finer strokes, more shade
    float side = h.seed & 1 ? 1 : -1;
    int tone = 0;
    // the flat floor: one long bar with round ends, in the shade
    float end = fmaxf(fabsf(x + .02f) - .88f, 0), bar = y / .15f - .5f;
    if (end * end + .15f * .15f * bar * bar < .075f * .075f)
      tone = 3;
    for (int k = 0; k < 11; k++) {
      float r = heads[k][2] * (.86f + .30f * rnd(h.seed, k, 278));
      r *= 1 + .05f * sinf(sky_air.T * .55f + 6.3f * rnd(h.seed, k, 280)); // it swells as it drifts
      float hx = side * heads[k][0] + .14f * (rnd(h.seed, k, 277) - .5f);
      float hy = heads[k][1] * (h.high - .40f) * (.88f + .24f * rnd(h.seed, k, 279)) + .04f;
      float dx = (x - hx) / r, dy = (y - hy) / r;
      if (fabsf(dx) > 1.12f || fabsf(dy) > 1.12f || (y < .075f && fabsf(x) > .88f))
        continue;
      int own = cloud_head(dx, dy,
          (r > .33f      ? 5
              : r > .24f ? 4
                         : 3) +
              3 * great,
          across, up, towards, .04f - .16f * smooth(.45f, .05f, y) - .17f * great, h.seed + 37 * k);
      if (own)
        tone = y < .10f ? 3 : own;
    }
    if (!tone)
      continue;
    V own = mix(sky_air.cloud[tone - 1], sky_air.haze, h.far);
    if (sky_air.fray > 0) // stroke by stroke, and each melts
      own = mix(*c, own, heap_left(h, dome_touch(d, .0125f, 11, 4, 4.4f, 47).at));
    *c = own;
    found = 1;
  }
  return found;
}

// ---- the lid of rain cloud over the city ------------------------------------------------------
static V rain_lid(V d, float r, V c) {
  float e = height_of(d);
  if (sky_air.lid <= 0 || e < .012f)
    return c;
  float k = fmaxf(780 - sky_air.eye.y, 200) / fmaxf(d.y, .02f);
  float x = sky_air.eye.x + d.x * k, z = sky_air.eye.z + d.z * k, t = sky_air.T * 26;
  float v = .68f * noise((x + t) / 980 + 30, z / 520 + 40, 280) +
            .32f * noise((x + t) / 420 + 30, z / 210 + 40, 281) + .07f * (r - .5f);
  float dx = x + 40, dz = .6f * (z + 480),
        near = expf(-sqrtf(dx * dx + dz * dz) / lerp(1500, 3300, sky_air.blaze)) * sky_air.lamps;
  if (sky_air.dying > 0) {
    float late = .6f * smooth(.04f, .50f, e) + .08f * (r - .5f);
    near *= 1 - smooth(late, late + .4f, sky_air.dying);
  }
  const V deep = sky_air.cloud[2], mid = sky_air.cloud[1], light = sky_air.cloud[0];
  int step = v < .36f ? 0 : v < .47f ? 1 : v < .58f ? 2 : v < .69f ? 3 : 4;
  static const float lit[5] = {.10f, .26f, .46f, .70f, 1};
  V own = step == 0   ? deep
          : step == 1 ? mix(deep, mid, .55f)
          : step == 2 ? mid
          : step == 3 ? mix(mid, light, .6f)
                      : light;
  // as it closes it is a dark one, before it takes the city's light
  own = mix(own, mix(v3(.17f, .13f, .35f), v3(.45f, .27f, .53f), lit[step]),
      .88f * smooth(89, 83, sky_air.T));
  // magenta undersides, rose low over the avenue and round each burst of the fireworks while it
  // burns
  float hot = lit[step] * near, az = atan2f(d.x, d.z);
  own = mix(own, v3(.86f, .24f, .56f), clamp(hot * 1.2f, 0, .52f - .14f * sky_air.blaze));
  float rose =
      smooth(.20f, .09f, e) * smooth(.55f, .12f, fabsf(az)) * lerp(.35f, .75f, sky_air.blaze);
  if (sky_air.blaze > .5f && sky_air.dying < 1) {
    static const float side[8] = {-.12f, .42f, -.02f, .21f, -.40f, .40f, -.1f, .1f};
    // the sky answers the great ones, not the small (glow.c)
    static const float great[8] = {.50f, .06f, 1, 0, .74f, .32f, .04f, 1.1f};
    float beats = fmaxf((sky_air.T - 97.5f) / BEAT, 0);
    int k = floori(beats);
    rose +=
        .8f * great[k & 7] * expf(-4 * (beats - k)) * smooth(.42f, .08f, fabsf(az - side[k & 7]));
  }
  own = mix(own, v3(.97f, .34f, .64f), clamp(rose * lit[step] * near * 2, 0, .7f));
  // it closes and opens stroke by stroke
  float shut = 1 - smooth(1.3f * sky_air.lid - .3f, 1.3f * sky_air.lid, .5f * v + .5f * r);
  return mix(c, own, shut * (e < .035f ? .45f : e < .07f ? .75f : 1));
}

// ---- stars ------------------------------------------------------------------------------------
// The river of stars is a great bow from edge to edge over the two peaks: a circle round a place
// deep in the north, for a straight one would look straight in the picture.
#define BOW .88295f    // its bend: sine of the 62 degrees from that place to the bow
#define BOW_FAR 1.0821f // those degrees, in radians
// heading -8, 36 degrees below the horizon
static V bow_mid(void) { return v3(-.11259f, -.58779f, .80113f); }
static V bow_up(void) { return v3(-.08180f, .80902f, .58205f); }
static V bow_right(void) { return v3(.99027f, 0, .13917f); }

static void river_place(V d, float *along, float *off) {
  *along = BOW * atan2f(dot(d, bow_right()), dot(d, bow_up()));
  *off = acosf(clamp(dot(d, bow_mid()), -1, 1)) - BOW_FAR;
}

static V river_dir(float along, float off) {
  float a = along / BOW, o = off + BOW_FAR;
  return add(mul(bow_mid(), cosf(o)),
      mul(add(mul(bow_up(), cosf(a)), mul(bow_right(), sinf(a))), sinf(o)));
}

static float river_of_stars(V d) { // below 0 outside, about 1.6 in the core
  float a = 0, o = 0;
  river_place(d, &a, &o);
  float core = smooth(.85f, .05f, fabsf(a - .22f));
  float bend = .020f * sinf(a * 4 + .6f) + .05f * (noise(a * 5 + 9, 5, 320) - .5f);
  float w = (o - bend) / lerp(.150f, .250f, core);
  float v = lerp(.92f, 1.36f, core) - w * w + .36f * (noise(a * 4 + 20, o * 9 + 9, 321) - .5f) +
            .46f * (noise(a * 12 + 30, o * 24 + 9, 322) - .5f) +
            .32f * (noise(a * 27 + 40, o * 52 + 19, 325) - .5f);
  // dark lanes split it along its middle
  float lane = o - bend - .035f * sinf(a * 9 + 1) - .05f * (noise(a * 8 + 3, 7, 326) - .5f);
  float thick = .028f + .035f * noise(a * 11 + 5, 3, 327);
  v -= .95f * smooth(thick * 1.7f, thick * .5f, fabsf(lane)) * smooth(1.3f, .8f, fabsf(a - .1f));
  float side = o - bend + .07f - .25f * (a - .35f); // one lane that leaves the others
  v -= .55f * smooth(.030f, .010f, fabsf(side)) * smooth(.10f, .3f, a) * smooth(.8f, .55f, a);
  return v;
}

static float river_shown(V d) { // it comes out from the right to the left
  float a = 0, o = 0;
  river_place(d, &a, &o);
  return clamp(sky_air.river * 2.0f - .55f * (1.1f - a), 0, 1);
}

// How far the stroke or star there has lit up: a wave from the brightest core outwards, loosened by
// its own luck.
static float lit_up(V d, float r) {
  if (sky_air.wave >= 1)
    return 1;
  const V core = norm(v3(.30f, .58f, .80f));
  float far = acosf(clamp(dot(d, core), -1, 1)) / 1.25f;
  float moment = .80f * clamp(1.05f * (.62f * far + .38f * r) - .05f, 0, 1);
  return smooth(moment, moment + .20f, sky_air.wave);
}

static int river_step(V d, float r) { // -1 outside
  float v = river_of_stars(d) + .16f * (r - .5f);
  return v < -.08f   ? -1
         : v < .12f  ? 0
         : v < .34f  ? 1
         : v < .60f  ? 2
         : v < .88f  ? 3
         : v < 1.16f ? 4
         : v < 1.44f ? 5
                     : 6;
}

// a coat of strokes that run along it
static V in_river(V d, V c, float width, float length, int seed, int from) {
  static const V step[7] = {{.090f, .100f, .270f}, {.130f, .130f, .345f}, {.200f, .180f, .450f},
      {.310f, .255f, .570f}, {.470f, .370f, .680f}, {.680f, .550f, .770f}, {.930f, .800f, .860f}};
  float a = 0, o = 0;
  river_place(d, &a, &o);
  if (fabsf(o) > .55f || fabsf(a) > 1.7f)
    return c;
  Mark k = mark_at(a, o + .02f * sinf(a * 5), width, length, 0, 3, 4.4f, seed);
  float t = k.t - .02f * sinf(k.s * 5);
  V at = river_dir(k.s, t);
  int i = river_step(at, k.r);
  if (i < from)
    return c;
  if (from > 0) { // strokes end round, on both sides
    V again = river_dir(k.s2, t);
    if (river_step(again, k.r) < from)
      return c;
  }
  if (k.horn && from > 0) { // ... also where the neighbour is missing
    V beside = river_dir(k.beside, t);
    if (river_step(beside, k.beside_r) < from)
      return c;
  }
  float rose = noise(at.x * 9 + 27, at.y * 11 + 9, 324) + .2f * (k.r - .5f);
  V own = step[i];
  if (i > 1 && rose > .62f)
    own = mulv(own, v3(1.20f, .90f, .92f));
  else if (i > 1 && rose < .34f)
    own = mulv(own, v3(.80f, 1.02f, 1.12f));
  own = mul(own, 1 + .30f * sky_air.starlit);
  return mix(c, mul(own, k.ink), floorf(river_shown(at) * 5 + .5f) / 5 * lit_up(at, k.r));
}

// One grid of stars. cells: to a radian; share: how many hold one; small, large: radii in 1/1000
// radian
static V star_grid(V d, V c, float cells, float share, float small, float large, float bright,
    float amount, int seed) {
  float az = atan2f(d.x, d.z), v = height_of(d) * cells;
  int b = floori(v);
  float u = az * cosf((b + .5f) / cells) * cells;
  int a = floori(u);
  if (rnd(a, b, seed) >= share)
    return c;
  float size = rnd(a, b, seed + 3);
  size *= size * size;
  float x = (u - a - .25f - .5f * rnd(a, b, seed + 1)) / cells,
        y = (v - b - .25f - .5f * rnd(a, b, seed + 2)) / cells;
  float r = lerp(small, large, size) * .001f, least = sky_air.pixel * .75f,
        lamp = bright * lerp(.55f, 1, size);
  if (r < least) { // no smaller than a pixel: paler instead
    lamp *= r / least;
    r = least;
  }
  float cover = clamp((r - sqrtf(x * x + y * y)) / (sky_air.pixel * .6f) + .5f, 0, 1);
  if (cover <= 0)
    return c;
  float born = clamp(amount * 2.2f - 1.2f * (1 - size) * rnd(a, b, seed + 5), 0, 1) *
               lit_up(d, rnd(a, b, seed + 5));
  lamp *= .84f + .16f * sinf(TURN * (now_crossed(floorf(60 + 120 * rnd(a, b, seed + 6))) + rnd(a,
      b, seed + 7)));
  float hue = rnd(a, b, seed + 4);
  V own = hue < .22f   ? v3(1, .84f, .62f)
          : hue < .34f ? v3(1, .70f, .62f)
          : hue < .72f ? v3(1, .98f, .94f)
                       : v3(.72f, .86f, 1);
  return mix(c, own, clamp(cover * lamp * born, 0, 1));
}

static V with_stars(V d, V c) {
  // cells, share, small, large, brightness; the two in the middle belong to the river
  static const float grid[5][5] = {{95, .42f, .75f, 1.5f, .80f}, {230, .62f, .55f, 1.2f, .85f},
      {150, .42f, .8f, 1.6f, .9f}, {24, .40f, 1.2f, 3.2f, 1.1f}, {8, .42f, 2.6f, 5.6f, 1.2f}};
  if (sky_air.stars <= 0 || d.y < -.12f)
    return c;
  float v = sky_air.river > 0 ? river_of_stars(d) : 0, in = sky_air.river > 0 ? river_shown(d) : 0;
  for (int i = 0; i < 5; i++) {
    int rivers = i == 1 || i == 2;
    if ((rivers && v <= 0) || (i == 4 && sky_air.river <= 0))
      continue;
    c = star_grid(d, c, grid[i][0], rivers ? clamp(v * grid[i][1], 0, .8f) : grid[i][1], grid[i][2],
        grid[i][3], grid[i][4], rivers ? in : sky_air.stars, 330 + 10 * i);
  }
  return c;
}

// ---- the aurora -------------------------------------------------------------------------------
// Two curtains. The hem folds back on itself and is nothing but the feet of the rays: close and
// bright where it turns, loose and dim between. The rays rise towards one place far above.
// Everything is measured round that place: the angle round it (x) and the distance from it (y).
static V round_above(V d) {
  const V above = v3(.0543f, .8912f, .4503f), right = v3(.9928f, 0, -.1197f),
          down = v3(.1067f, -.4536f, .8848f);
  return v3(atan2f(dot(d, right), dot(d, down)), acosf(clamp(dot(d, above), -1, 1)), 0);
}

void sky_hang_curtains(Air *a) {
  float t = a->T - 110;
  for (int i = 0; i < 2; i++)
    for (int k = 0; k <= SKY_HEM; k++) {
      float q = (float)k / SKY_HEM,
            wave = TURN * (i ? 1.7f : 2.6f) * q + (i ? 2.2f : .4f) + t * (i ? -.10f : .13f);
      float wide = (i ? .20f : .25f) * (1 + .35f * sinf(5 * q + .17f * t + i));
      float az = lerp(i ? -.95f : -1.05f, i ? 1.05f : 1.20f, q) + wide * sinf(wave);
      float e = (i ? .37f : .255f) + (i ? .030f : .050f) * sinf(wave - .25f) +
                .030f * sinf(7 * q + 1 + .2f * t + 2 * i);
      V p = round_above(v3(sinf(az) * cosf(e), sinf(e), cosf(az) * cosf(e)));
      p.z = smooth(0, .10f, q) * smooth(1, .90f, q) * (i ? .72f : 1);
      a->hem[i][k] = p;
    }
}

static V aurora(V d, V c) {
  static const V ink[4] = {
      {.80f, 1, .56f}, {.22f, .93f, .52f}, {.10f, .62f, .62f}, {.38f, .27f, .74f}};
  static const float until[4] = {0, .38f, .68f, 1}, strong[4] = {.92f, .80f, .58f, .40f};
  if (sky_air.aurora <= 0 || d.z < .1f || d.y < -.1f)
    return c;
  V at = round_above(d);
  float t = sky_air.beside > 0 ? sky_air.run : sky_air.T - 110, best = 0, thin = 1, rose = 0;
  V own = c;
  for (int i = 0; i < 2; i++)
    for (int k = 0; k < SKY_HEM; k++) {
      V a = sky_air.hem[i][k], b = sky_air.hem[i][k + 1];
      float w = b.x - a.x, u = fabsf(w) > 1e-6f ? (at.x - a.x) / w : -1;
      if (u < 0 || u >= 1)
        continue;
      float hang = lerp(a.z, b.z, u), y = lerp(a.y, b.y, u) - at.y; // the height over the hem
      if (y < -.012f || y > .52f || hang <= 0)
        continue;
      float before = b.x - sky_air.hem[i][k > 0 ? k - 1 : 0].x,
            after = sky_air.hem[i][k < SKY_HEM - 1 ? k + 2 : SKY_HEM].x - a.x;
      // 1 where the cloth turns away
      float crowd = smooth(3.6f, .9f, fabsf(lerp(before, after, u)) * .5f * SKY_HEM);
      crowd = fmaxf(crowd, .55f * sky_air.beside);
      // which ray: they are fixed to the cloth, so they crowd where it turns away from us
      float q = (k + u) / SKY_HEM + .006f * t,
            n = q * (i ? 145 : 205) * lerp(1, .40f, sky_air.fewer);
      n += 2.2f * noise(n * .38f, i, 301); // here broad, there narrow
      int ray = floori(n);
      float f = n - ray, cut = .28f + .44f * rnd(ray, i, 302); // two of unequal width in each
      int id = 2 * ray + (f > cut);
      float l = f > cut ? (f - cut) / (1 - cut) : f / cut, bow = 2 * l - 1;
      float luck = rnd(id, i, 303), flare = .5f + .5f * sinf(1.7f * t + TURN * rnd(id, i, 304));
      flare *= flare * flare * flare;
      if (y < 0) { // now and then a short stroke of magenta below a bright fold
        if (crowd > .35f && crowd < .93f && rnd(floori(n / 5), i, 310) < .30f &&
            y > -.0075f - .003f * luck && y < -.002f)
          rose = .72f * hang;
        continue;
      }
      // a ragged edge of blunt points
      y -= (.004f + .030f * rnd(id, i, 311) * rnd(id, i, 312)) * (1 - .75f * crowd) +
           (.004f + .012f * rnd(id, i, 313)) * bow * bow;
      if (y < 0)
        continue;
      // folds with much light, gaps with little
      float full = smooth(.22f, .74f, noise(q * 11 - .10f * t, i, 305));
      float tall = lerp(.035f, .36f, luck * luck * (.35f + .65f * full) + .30f * full) *
                   (1 + .5f * flare) * (.4f + .6f * hang);
      tall *= 1 - .5f * fabsf(bow) * (.4f + .6f * fabsf(bow)); // it runs out in a point
      float v = y / tall + .10f * (rnd(id, i, 306) - .5f) * smooth(0, .1f, y);
      if (v >= 1)
        continue;
      int step = y < (.005f + .026f * rnd(id, i, 308) * (1 - bow * bow)) *
                             smooth(.10f, .75f, crowd + .30f * full + .35f * flare)
                     ? 0
                 : v < until[1] ? 1
                 : v < until[2] ? 2
                                : 3;
      float light = (rnd(id, i, 309) < .16f ? .35f : 1) * strong[step] * hang *
                    lerp(.42f, 1, fmaxf(full, flare)) * (.86f + .28f * rnd(id, i, 307));
      // loose feet are dim
      light *= lerp(lerp(.45f, 1, smooth(0, .07f, y)), 1, fmaxf(crowd, .6f * full));
      thin *= 1 - clamp(light, 0, .95f);
      if (light > best) {
        best = light;
        own = mul(step ? ink[step] : mix(ink[0], v3(.90f, 1, .84f), crowd),
            l < .12f   ? 1.05f
            : l > .90f ? .92f
                       : .97f + .06f * luck);
      }
    }
  if (best <= 0) // the magenta only where no ray stands behind it
    return mix(c, v3(.93f, .30f, .64f), rose * sky_air.aurora);
  c = mix(c, own, (1 - thin) * sky_air.aurora);
  return c;
}

// ---- the words in the sky -----------------------------------------------------------------------
// At the end the lower edge of the northern lights is handwriting: one line of light, and out of
// it rise short rays. The line lies on a plane that touches the sky at WORD_AT, so that the camera
// sees them as they are drawn.
#define WORD_AT v3(0, .3289f, .9444f)   // where the camera looks then (flight.c)
#define WORD_UP v3(0, .9444f, -.3289f)
#define WORD_FOOT .172f                 // how high over that place the letters stand, as a tangent
#define WORD_SIZE .1740f                // a small letter of "onda", as a tangent
#define SMALL .305f                     // letters of "powered by"
#define LIFTED -99.f                    // the pen comes to this point through the air

static float pen_to(Air *a, float x, float y, int down) { // how far that was
  V *l = a->word_line, p = v3(x, y, down ? 0 : LIFTED);
  if (a->n_word >= SKY_WORD)
    return 0;
  float far = a->n_word > 0 ? hypotf(x - l[a->n_word - 1].x, y - l[a->n_word - 1].y) : 0;
  l[a->n_word++] = p;
  return far;
}

// One letter's strokes. x < -8 begins a new stroke, x > 8 is a bow: x - 10, y its middle, then a
// second point: half width, half height, then a third: from, to in degrees
static void pen(Air *a, const float (*p)[2], int n, float x, float y, float size) {
  int down = 0;
  for (int i = 0; i < n; i++) {
    if (p[i][0] < -8) {
      down = 0;
      continue;
    }
    if (p[i][0] > 8) {
      float turn = p[i + 2][1] - p[i + 2][0];
      int steps = (int)(fabsf(turn) / (size < 1 ? 30 : 12)) + 1;
      for (int k = 0; k <= steps; k++) {
        float w = (p[i + 2][0] + turn * k / steps) * TURN / 360;
        pen_to(a, x + size * (p[i][0] - 10 + p[i + 1][0] * cosf(w)),
            y + size * (p[i][1] + p[i + 1][1] * sinf(w)), down);
        down = 1;
      }
      i += 2;
      continue;
    }
    pen_to(a, x + size * p[i][0], y + size * p[i][1], down);
    down = 1;
  }
}

static void written(Air *a, int from, float begin, float end) { // at an even pace, lifts included
  V *l = a->word_line;
  float all = 0;
  for (int pass = 0; pass < 2; pass++) {
    float far = 0;
    for (int k = from; k < a->n_word; k++) {
      if (k > from)
        far += hypotf(l[k].x - l[k - 1].x, l[k].y - l[k - 1].y);
      if (pass) // a lifted point keeps its moment below LIFTED
        l[k].z = begin + (end - begin) * far / all + (l[k].z <= LIFTED ? 2 * LIFTED : 0);
    }
    all = far;
  }
}

static V in_the_sky(float x, float y) { // the direction of a place on the words' plane
  return norm(add(WORD_AT, mad(v3(x * WORD_SIZE, 0, 0), WORD_UP, WORD_FOOT + y * WORD_SIZE)));
}

// The curtains left and right of the words: the hem comes down from afar and runs into the line
static void hang_beside(Air *a) {
  float t = a->run;
  for (int i = 0; i < 2; i++)
    for (int k = 0; k <= SKY_HEM; k++) {
      float q = (float)k / SKY_HEM, off = 1 - q, wave = 9.5f * off + (i ? 1.1f : -.4f) + .16f * t;
      float x = 2.28f + 5.6f * off + 1.15f * off * sinf(1.35f * wave);
      float y = .10f + .75f * off * off + (.9f * off * expf(-1.5f * off)) * (.55f + .5f
          * sinf(wave + 2));
      V p = round_above(in_the_sky(i ? x + .22f : .22f - x, y));
      p.z = smooth(0, .25f, q) * lerp(1, .85f, smooth(.80f, 1, q));
      // it goes from the left
      p.z *= i ? smooth(SKY_GO + 1.2f, SKY_GO + .3f, t) : smooth(SKY_GO + .8f, SKY_GO, t);
      a->hem[i][k] = p;
    }
}

// Every point of the line is the foot of rays as well. How long they may grow there: long on the
// tops of the letters, short under a stroke of the same word, where they would fill the letter
static void raise_rays(Air *a, int from, int to, float size) {
  V *l = a->word_line, *r = a->word_ray;
  for (int k = from; k < to; k++) {
    float room = size < 1 ? .30f : 1;
    for (int j = from; j < to - 1; j++) {
      float x0 = l[j].x, x1 = l[j + 1].x, w = x1 - x0;
      if (l[j + 1].z <= LIFTED || fabsf(w) < 1e-4f)
        continue;
      float u = (l[k].x - x0) / w, over = lerp(l[j].y, l[j + 1].y, u) - l[k].y;
      if (u >= -.3f && u <= 1.3f && over > .12f * size)
        room = fminf(room, .30f);
    }
    if (l[k].y > 1.1f && size >= 1) // the small words stand close above
      room = fminf(room, .35f);
    r[k] = round_above(in_the_sky(l[k].x, l[k].y));
    r[k].z = room;
  }
  for (int pass = 0; pass < 3; pass++) // no step along the line
    for (int k = from + 1; k < to - 1; k++)
      r[k].z = .25f * r[k - 1].z + .5f * r[k].z + .25f * r[k + 1].z;
  for (int k = from; k < to; k++)
    r[k].z *= size * WORD_SIZE;
}

void sky_write(Air *a) {
  static const float ONDA[][2] = {{10.50f, .50f}, {.46f, .50f}, {62, 425}, {.98f, .84f}, {1.16f,
      .94f},
      {1.22f, .70f}, {1.22f, 0}, {-9, 0}, {1.22f, .52f}, {11.60f, .60f}, {.38f, .40f}, {176, 0},
      {1.98f, .24f}, {12.17f, .20f}, {.19f, .20f}, {180, 325}, {-9, 0},
      {12.70f, .50f}, {.44f, .50f}, {52, 372}, {-9, 0}, {3.14f, 1.34f}, {3.14f, .24f},
      {13.33f, .20f}, {.19f, .20f}, {180, 325}, {-9, 0},
      {13.86f, .50f}, {.44f, .50f}, {52, 372}, {-9, 0}, {4.30f, .99f}, {4.30f, .24f},
      {14.49f, .20f}, {.19f, .20f}, {180, 290}, {4.66f, .035f},
      {4.80f, .065f}, {4.96f, .10f}, {5.14f, .14f}, {5.34f, .185f}, {5.56f, .24f}};
  static const float P[][2] = {{0, .98f}, {0, -.62f}, {-9, 0}, {10.42f, .5f}, {.42f, .5f}, {160,
      -160}};
  static const float O[][2] = {{10.42f, .5f}, {.42f, .5f}, {70, 430}};
  static const float W_[][2] = {{0, .98f}, {.26f, .02f}, {.50f, .84f}, {.74f, .02f}, {1.0f, .98f}};
  static const float E_[][2] = {{.03f, .52f}, {.80f, .56f}, {10.42f, .5f}, {.40f, .5f}, {8, 318}};
  static const float R[][2] = {{0, .98f}, {0, 0}, {-9, 0}, {0, .52f}, {.14f, .84f}, {.34f, .99f},
      {.52f, .93f}};
  static const float D[][2] = {{10.42f, .5f}, {.42f, .5f}, {40, 320}, {-9, 0}, {.84f, 1.50f},
      {.84f, 0}};
  static const float B[][2] = {{0, 1.50f}, {0, 0}, {-9, 0}, {10.42f, .5f}, {.42f, .5f}, {160,
      -160}};
  static const float Y[][2] = {{0, .98f}, {.40f, .06f}, {-9, 0}, {.80f, .98f}, {.30f, -.36f},
      {.10f, -.60f}, {-.10f, -.62f}};
  static const struct { const float (*p)[2]; int n; float at; } WORDS[] = {{P, COUNT(P), 0},
      {O, COUNT(O), 1.10f}, {W_, COUNT(W_), 2.20f}, {E_, COUNT(E_), 3.46f}, {R, COUNT(R), 4.62f},
      {E_, COUNT(E_), 5.24f}, {D, COUNT(D), 6.36f}, {B, COUNT(B), 8.10f}, {Y, COUNT(Y), 9.18f}};
  a->n_word = a->n_small = 0;
  a->word = a->run > SKY_WORDS && a->run < SKY_GO + 1.2f;
  a->clear = smooth(SKY_WORDS - 2.6f, SKY_WORDS - 1.4f, a->run) * smooth(-.6f, -2.6f, a->run)
      * (a->run < 0);
  a->fewer = a->T > 116.4f;
  a->beside = smooth(SKY_WORDS - 1.65f, SKY_WORDS - .55f, a->run) * smooth(SKY_GO + 1.2f,
      SKY_GO + .7f, a->run);
  a->shine = smooth(SKY_WORDS - 1.65f, SKY_WORDS - .55f, a->run) * smooth(SKY_GO + 1.2f, SKY_GO,
      a->run);
  a->swept = clamp((a->run - SKY_WORDS) / 2.4f, 0, 1);
  // while the words stand, a gathering of the rays goes along them and back, two seconds each way
  float stood = a->run - SKY_WORDS - 2.15f;
  a->breath = smooth(0, .8f, stood) * smooth(SKY_GO + .4f, SKY_GO - .3f, a->run);
  a->breath_at = -2.6f * cosf(TURN * stood / 4);
  if (a->beside > 0) {
    a->aurora = fmaxf(a->aurora, .62f * a->beside);
    hang_beside(a);
  }
  if (a->word <= 0)
    return;
  for (int i = 0; i < COUNT(WORDS); i++)
    pen(a, WORDS[i].p, WORDS[i].n, SMALL * (WORDS[i].at - 4.99f), 1.46f, SMALL);
  raise_rays(a, 0, a->n_word, SMALL);
  written(a, 0, SKY_WORDS, SKY_WORDS + .75f);
  a->n_small = a->n_word;
  pen(a, ONDA, COUNT(ONDA), -2.32f, 0, 1);
  raise_rays(a, a->n_small, a->n_word, 1);
  written(a, a->n_small, SKY_WORDS + .65f, SKY_WORDS + 2.15f);
}

static float beside_words(V d) { // 0 where they stand: thin clouds melt before they get there
  float m = dot(d, WORD_AT);
  if (sky_air.clear <= 0 || m < .3f)
    return 1;
  float x = fabsf(d.x) / (m * WORD_SIZE) - 3.2f, y = fabsf((dot(d,
      WORD_UP) / m - WORD_FOOT) / WORD_SIZE - 1) - 1.2f;
  return 1 - sky_air.clear * smooth(.9f, .1f, fmaxf(x, y));
}

static float breath_at(float x) { // 0..1: x along the words
  float off = (x - sky_air.breath_at) / .85f;
  return sky_air.breath * expf(-off * off);
}

static float crowded(float along, float run, float x) { // 0..1 how close the rays stand; it wanders
  // counted from the first stroke, so that the times above can move
  float knots = noise((along - SKY_WORDS) * 9 - .34f * run + 90, 3.5f, 323);
  return smooth(.28f, .72f, knots - .06f * sky_air.breath + .34f * breath_at(x));
}

static V writing(V d, V c) {
  float m = dot(d, WORD_AT);
  if (sky_air.word <= 0 || m < .7f)
    return c;
  float x = d.x / (m * WORD_SIZE), y = (dot(d, WORD_UP) / m - WORD_FOOT) / WORD_SIZE;
  float run = sky_air.run;
  if (fabsf(x) > 3.35f || y < -.25f || y > 2.8f)
    return c;
  // at the end it lets go from the left: the hem rises, torn, and fades
  float gone = clamp((run - SKY_GO) / .50f - .85f * (x + 2.6f) / 5.9f, 0, 1);
  float lift = gone * gone * (.10f + .55f * noise(x * 6 + 60, 1.5f, 320));
  y -= lift;
  V at = round_above(d);
  at.y += lift * WORD_SIZE;
  float near = 9, age = 9, along = 0, side = 0, upright = 0, thin = 1, best = 0, size = 1;
  int small = 0;
  V own = c;
  for (int k = 0; k < sky_air.n_word - 1; k++) {
    V a = sky_air.word_line[k], b = sky_air.word_line[k + 1];
    if (b.z < LIFTED)
      continue;
    if (a.z < LIFTED)
      a.z -= 2 * LIFTED;
    float done = clamp((run - a.z) / (b.z - a.z + 1e-6f), 0, 1);
    if (done <= 0)
      continue;
    float scale = k < sky_air.n_small ? SMALL : 1;
    float dx = b.x - a.x, dy = b.y - a.y, long_ = dx * dx + dy * dy + 1e-9f;
    float u = clamp(((x - a.x) * dx + (y - a.y) * dy) / long_, 0, done);
    float ex = x - a.x - u * dx, ey = y - a.y - u * dy, off = sqrtf(ex * ex + ey * ey);
    if (off / scale < near) {
      near = off / scale;
      along = lerp(a.z, b.z, u);
      side = (ex * dy - ey * dx > 0 ? off : -off) / scale;
      upright = dy * dy / long_;
      size = scale;
      small = scale < 1;
      age = run - along;
    }
    // the rays that stand on this piece, by the rule of the curtains
    V p = sky_air.word_ray[k], q = sky_air.word_ray[k + 1];
    float w = q.x - p.x, v = fabsf(w) > 1e-6f ? (at.x - p.x) / w : -1;
    if (v < 0 || v > done)
      continue;
    float h = lerp(p.y, q.y, v) - at.y, room = lerp(p.z, q.z, v);
    if (h < 0 || h > 1.8f * room)
      continue;
    float when = lerp(a.z, b.z, v), hot = expf(-(run - when) * 6), full = crowded(when, run, x);
    float n = (when - SKY_WORDS) * (scale < 1 ? 330 : 118) + 1500 + .10f * run;
    n += 1.6f * noise(n * .41f, 1, 324);
    int ray = floori(n);
    float bow = fabsf(2 * (n - ray) - 1), luck = rnd(ray, 1, 325);
    float flare = .5f + .5f * sinf(1.9f * run + TURN * rnd(ray, 2, 325));
    float tall = room * lerp(.35f, 1, luck * (.35f + .65f * full)) * (.85f + .25f * flare) * (1
        + .40f * breath_at(x) * luck);
    // they rise when the line has passed, at first too far
    tall *= smooth(0, .30f, run - when) * (1 + 1.1f * hot * luck);
    float up = h / (tall * (1 - .35f * bow * bow)); // it ends in a point
    int step = up < .30f ? 0 : up < .66f ? 1 : 2;
    if (up >= 1 || bow > (step == 0 ? .96f : step == 1 ? .74f : .30f + .35f * luck))
      continue;
    float light = (step == 0 ? .56f : step == 1 ? .46f : .30f) * lerp(.55f, 1, full);
    light *= (.80f + .40f * rnd(ray, 3, 325)) * (1 + .5f * hot);
    thin *= 1 - clamp(light, 0, .9f);
    if (light > best) {
      best = light;
      own = step == 0 ? v3(.62f, .98f, .50f) : step == 1 ? v3(.20f, .88f, .52f)
          : mix(v3(.12f, .62f, .64f), v3(.40f, .30f, .76f), .7f * luck);
    }
  }
  c = mix(c, own, fminf(1 - thin, .66f) * smooth(.55f, 0, gone)); // the rays go first
  if (near > 1)
    return c;
  // the hem: strokes laid one over the other's end, bright where the rays crowd
  float soft = sky_air.pixel / (WORD_SIZE * size) * .5f, hot = expf(-age * 6);
  float full = fmaxf(crowded(along, run, x), .75f * upright);
  // like a brush it touches the sky with its point
  float touch = lerp(.22f, 1, smooth(0, small ? .03f : .13f, along - (small ? SKY_WORDS
      : SKY_WORDS + .65f)));
  if (!small) // and at the last it runs out into the hem of the curtain
    touch *= smooth(SKY_WORDS + 2.15f, SKY_WORDS + 2.02f, along);
  for (int coat = 0; coat < 2; coat++) {
    float q = (along - SKY_WORDS) * (small ? 46 : 17) * (coat ? 1.4f : 1) + 900 + .43f
        * coat - side * 2;
    int part = floori(q), who = part + 700 * coat;
    float f = q - part, luck = rnd(who, 4, 326);
    float broad = (small ? .062f : .046f) * lerp(small ? .96f : .80f, 1.20f, full) * (.88f
        + .24f * luck);
    if (coat) // between the knots it is pale
      broad *= clamp((.45f + .6f * full + hot - luck) / .25f, 0, 1);
    broad *= touch;
    // then the line breaks into short pieces, which grow shorter and pale
    broad *= (1 - .45f * gone) * smooth(0, .16f, .5f
        - .42f * smooth(0, .75f, gone) * (.6f + .8f * luck)
        - fabsf(f - .5f) + .16f * smooth(.25f, 0, gone));
    broad *= (coat ? .62f * (1 - smooth(.25f, .5f, fabsf(f - .5f))) : 1) * (1 + .6f * hot);
    float at_ = (rnd(who, 5, 326) - .5f) * .016f;
    if (broad < .004f)
      continue;
    float in = clamp((broad - fabsf(side - at_)) / soft + .5f, 0, 1);
    V ink = coat ? v3(.97f, 1, .90f)
        : mix(v3(.68f, .97f, .54f), v3(.88f, 1, .66f), fmaxf(hot, .35f * luck + .65f * full));
    ink = mix(ink, v3(.22f, .88f, .50f), gone); // it goes out green, not grey
    c = mix(c, ink, clamp(in * lerp(.94f, 1, full + hot), 0, 1) * smooth(.95f, .30f, gone));
  }
  return c;
}

// ---- all of it ----------------------------------------------------------------------------------
enum { STREAKS, HEAPED, SMOKE_BANDS, KINDS };

static V drifted(V d) { // where the held clouds were painted that now stand at d
  float s = sinf(sky_air.held_turn), c = cosf(sky_air.held_turn);
  return v3(d.x * c + d.z * s, d.y, d.z * c - d.x * s);
}

// a cloud's strokes end round: all that the stroke covers here must be cloud
static int clouded(int kind, V d, int held, V *c) {
  if (kind == HEAPED) // these have strokes of their own, round every head
    return heaped_cloud(d, c);
  // width, length, parts, raggedness
  static const float brush[KINDS][4] = {{.0185f, 14, 4, 4.4f}, {0, 0, 0, 0}, {.0165f, 15, 4, 4.4f}};
  Touch k = dome_touch(held ? drifted(d) : d, brush[kind][0], brush[kind][1],
      (int)brush[kind][2], brush[kind][3], 41 + kind);
  V own = v3(0, 0, 0);
  V first = v3(0, 0, 0);
  float shown = 1;
  for (int i = 0; i < (k.horn ? 3 : 2); i++) {
    V at = i == 0 ? k.at : i == 1 ? k.at2 : k.beside;
    float r = i == 2 ? k.beside_r : k.r;
    float in = kind == STREAKS ? thin_cloud(at, r, held, &own) : smoke_band(at, r, &own);
    if (in <= 0)
      return 0;
    shown = fminf(shown, in);
    if (i == 0)
      first = mul(own, k.ink);
  }
  // the thin ones melt into the sky before they go, and come out of it: none goes out like a lamp
  *c = mix(*c, first, kind == STREAKS ? shown * smooth(.20f, .44f, sky_air.bars)
      * beside_words(d) * (held ? sky_air.held : 1 - sky_air.held) : 1);
  return 1;
}

static V heaven(V d, int fine) {
  Touch k = dome_touch(d, .030f, 11, 3, 4.4f, 40);
  V c = rain_lid(k.at, k.r, open_sky(k.at, k.r));
  if (k.gap && fine)
    c = mix(c, sky_air.under, .22f);
  c = mul(c, k.ink);
  // the bright places of the river have a finer coat
  for (int coat = 0; coat < 1 + fine && sky_air.river > 0; coat++)
    c = in_river(d, c, coat ? .0115f : .026f, 9 + coat, 43 + coat, coat * 3);
  c = mix(c, with_stars(d, c), .45f + .55f * beside_words(d));
  c = aurora(d, c);
  c = writing(d, c);
  if (sky_air.disc_size > 0) {
    // round on the picture, also far from its middle, where a wide lens would draw it out
    float a = dot(d, sky_air.ahead), b = dot(sky_air.sun, sky_air.ahead), off = 9;
    if (a > .1f && b > .1f)
      off = len(sub(mul(d, 1 / a), mul(sky_air.sun, 1 / b))) * b;
    V sun = sky_air.disc;
    // red first below, where the air is thick; each band goes on by a step
    if (sky_air.reddening >= 0) {
      float up = (height_of(d) - height_of(sky_air.sun)) / sky_air.disc_size;
      up +=
          .07f * sinf(2.4f * round_angle(atan2f(d.x, d.z) - atan2f(sky_air.sun.x, sky_air.sun.z)) /
                          sky_air.disc_size +
                      1);
      sun = sky_sun_colour(
          floorf(5 * clamp(1.6f * sky_air.reddening - .30f - .30f * up, 0, 1) + .5f));
    }
    c = mix(c, sun, clamp((sky_air.disc_size - off) / sky_air.pixel + .5f, 0, 1));
  }
  for (int kind = 0; kind < KINDS; kind++)
    if (kind == STREAKS  ? sky_air.bars > 0
        : kind == HEAPED ? sky_air.n_heaps > 0
                         : sky_air.smoke > 0)
      for (int held = kind == STREAKS && sky_air.held >= 1;
          held <= (kind == STREAKS && sky_air.held > 0); held++)
        clouded(kind, d, held, &c);
  if (sky_air.smoke > 0 && sky_air.disc_size > 0 && sun_bar(d))
    c = mix(sky_air.cloud[2], sky_air.cloud[1], .3f);
  return v3(clamp(c.x, 0, 1), clamp(c.y, 0, 1), clamp(c.z, 0, 1));
}

V sky_colour(V direction) { return heaven(norm(direction), 0); }

V sky_paint_dome(const Frame *f, Spot *s) {
  s->glow = 1;
  return heaven(norm(sub(s->p, f->cam.o)), 1);
}
