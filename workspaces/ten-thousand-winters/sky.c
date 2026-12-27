// sky.c: the light of the one day and what it does to every colour. The sky itself is painted in
// heaven.c, what flies and falls is in weather.c.
#include "sky.h"

#define DEGREE .01745329f

Air sky_air;

// ---- tables over T ----------------------------------------------------------------------
static float read(const float (*row)[2], int n, float T) { // straight lines between the rows
  if (T <= row[0][0])
    return row[0][1];
  for (int i = 1; i < n; i++)
    if (T < row[i][0])
      return lerp(row[i - 1][1], row[i][1], (T - row[i - 1][0]) / (row[i][0] - row[i - 1][0]));
  return row[n - 1][1];
}
#define READ(table, T) read(table, COUNT(table), T)

static const float AZIMUTH[][2] = {{5, 58}, {11.5f, 58}, {17.5f, 68}, {22.5f, 82}, {27.5f, 102},
    {32.5f, 126}, {37.5f, 156}, {40, 175}, {42.5f, 197}, {45, 216}, {47.5f, 229}, {50, 237},
    {52.5f, 242}, {55, 246}, {57.5f, 250}, {62.5f, 272}, {67.5f, 292}, {72.5f, 302}, {76.25f, 308},
    {78, 310}, {80, 311}, {82, 312}};
static const float HEIGHT[][2] = {{5, -4}, {11.5f, 0}, {17.5f, 7}, {22.5f, 16}, {27.5f, 27},
    {32.5f, 39}, {37.5f, 48}, {40, 50}, {42.5f, 47}, {45, 41}, {47.5f, 34}, {50, 28.5f},
    {52.5f, 24}, {55, 20.3f}, {57.5f, 17.2f}, {60, 13.5f}, {62.5f, 11}, {65, 9.6f}, {67.5f, 8.6f},
    {72.5f, 8.6f}, {76.25f, 8.6f}, {78, 6}, {80, 1.2f}, {82, -1.5f}, {86, -7}};
// the first ray: only the tip of the left peak at 5, the right one at 6.25, then down the mountains
static const float SUNLINE[][2] = {{4.7f, 5000}, {5, 2380}, {5.9f, 2260}, {6.25f, 2120},
    {7.5f, 1560}, {10, 700}, {12.3f, 0}, {12.6f, -60}, {79.4f, -60}, {80, 20}, {81.5f, 420},
    {83.4f, 1900}, {85, 2700}, {85.6f, 5000}, {DARKEST, 5000}, {DARKEST + .01f, -60}, {114, -60},
    {114.6f, 0}, {116.6f, 1200}, {118, 5000}};
static const float COLOURS[][2] = {
    {0, 0},     {4.5f, 0},  {6.5f, 1},     {9.5f, 1.15f}, {13.5f, 2}, {19, 2},       {24, 3},
    {31, 3},    {36, 4},    {43, 4},       {47, 5},       {51, 5},    {57, 6},       {60, 6},
    {65, 7},    {67, 7},    {72, 8},       {78, 8},       {83, 9},    {88, 10},      {101.95f, 10},
    {103.8f, 11}, {107, 11}, {110, 12},    {114, 12},     {117.5f, 13}};
static const float FOG_NEAR[][2] = {{0, 700},  {12, 500},  {15, 150}, {20, 200},     {27, 900},
                                    {40, 2000}, {52, 1500}, {58, 350}, {66, 300},    {72, 200},
                                    {83, 250}, {88, 150},  {97, 300}, {102, 300}, {103.8f, 500},
                                    {110, 900}, {120, 700}};
static const float FOG_FAR[][2] = {{0, 9000},  {12, 7000}, {15, 4200},  {20, 5000},    {27, 9000},
                                   {40, 14000}, {52, 9000}, {58, 4200}, {66, 4500},    {72, 3400},
                                   {83, 3600}, {88, 2400}, {97, 4200},  {102, 4200}, {103.8f, 7000},
                                   {110, 11000}, {120, 9000}};
static const float FOG_MOST[][2] = {{0, .55f}, {12, .60f}, {15, .54f}, {20, .54f}, {27, .60f},
                                    {40, .55f}, {52, .58f}, {58, .76f}, {72, .84f}, {88, .86f},
                                    {102, .86f}, {103.8f, .66f}, {110, .62f}, {120, .55f}};
// how far the light takes the colours of things over: nothing by day, much at dusk and night
static const float TAKES_OVER[][2] = {{0, .12f}, {5, .10f}, {12, -.12f}, {24, -.12f}, {44, -.10f},
    {54, .04f}, {66, .16f}, {72, .42f}, {83, .50f}, {102, .50f}, {103, .96f}, {114.6f, .96f},
    {115.8f, .88f}, {117.6f, .15f}, {118.4f, .12f}};
static const float GLOW[][2] = {{2, .15f}, {5, .55f}, {11.5f, .85f}, {18, .80f}, {24, .55f},
    {30, .40f}, {48, .40f}, {56, .62f}, {64, .72f}, {70, .62f}, {80, .55f}, {84, .5f}, {86, 0}};
static const float RAYS[][2] = {{16.5f, 0}, {18, .6f}, {20.5f, .5f}, {22.5f, 0}, {56.6f, 0},
    {57.5f, 1}, {59.4f, .8f}, {61.5f, 0}};
static const float BARS[][2] = {{0, .50f}, {8, .54f}, {13, .58f}, {20, .54f}, {24, .50f},
    {27.2f, 0}, {58, 0}, {64, .74f}, {70, .66f}, {77, .58f}, {82, .40f}, {85, 0}, {113.6f, 0},
    {115.6f, .44f}, {120, .50f}};
static const float SMOKE[][2] = {{67, 0}, {72, .62f}, {78, .72f}, {82, .5f}, {85, 0}};
static const float HEAPS[][2] = {
    {17, 0}, {20, .30f}, {29, .45f}, {33, 1}, {46, 1}, {52, 1.12f}, {60, 1}};
static const float TOWERS[][2] = {{43, 0}, {52, 1}, {60, 1}};
static const float SHADOWS[][2] = {{16.5f, 0}, {19.5f, .85f}, {25.4f, .85f}, {27.4f, .04f},
    {36, .04f}, {36.8f, .30f}, {38, .92f}, {41.6f, .92f}, {42.7f, .32f}, {43.6f, .02f},
    {45.4f, .02f}, {47.4f, .90f}, {51.5f, 0}};
static const float LID[][2] = {{79.4f, 0}, {81.6f, 1}, {96.6f, 1}, {98.4f, .82f}, {101.4f, .82f},
    {101.9f, 1}, {102.4f, 1}, {104.2f, 0}};
static const float AURORA[][2] = {{108.4f, 0}, {110.6f, 1}, {113.6f, 1}, {116.4f, 0}};
static const float MIST[][2] = {{0, .35f},  {8, .25f},  {11, 0},    {58, 0},
                                {63, .40f}, {68, .50f}, {73, .80f}, {79, .60f}, {82, 0},
                                 {107, 0},   {110, .6f},
                                {114, .55f}, {120, .35f}};
static const float MIST_TOP[][2] = {{0, 9}, {11, 9}, {60, 14}, {73, 26},
                                    {84, 20}, {107, 18}, {112, 26}, {120, 9}};

float sun_azimuth(float T) { return READ(AZIMUTH, T); }
float sun_height(float T) { return READ(HEIGHT, T); }

static V from_degrees(float azimuth, float height) {
  float a = azimuth * DEGREE, h = height * DEGREE;
  return v3(sinf(a) * cosf(h), sinf(h), cosf(a) * cosf(h));
}

static V where_light_comes_from(float T) {
  const V dawn = from_degrees(140, 16), moon = from_degrees(130, 35),
          above = norm(v3(-.25f, 1, -.35f));
  if (T < 11.5f)
    // so that the peaks turn their faces to it
    return from_degrees(lerp(140, 58, smooth(8, 11.5f, T)),
                        lerp(16, sun_height(11.5f), smooth(7, 11.5f, T)));
  if (T < 82.5f)
    return from_degrees(sun_azimuth(T), fmaxf(sun_height(T), -1.2f));
  if (T < DARKEST)
    return norm(mix(from_degrees(312, -1.2f), above, smooth(82.5f, 86, T)));
  if (T < 114) // the moon comes up: first it only draws edges
    return from_degrees(lerp(112, 130, smooth(106, 110, T)), lerp(4, 35, smooth(106, 110, T)));
  return norm(mix(moon, dawn, smooth(114.4f, 117.4f, T)));
}

// ---- the light of the moment --------------------------------------------------------------
// the heaped clouds that may be in the picture, far ones first
static void gather_heaps(const Frame *f) {
  Air *a = &sky_air;
  float distance[SKY_HEAPS], looks = atan2f(f->cam.F.x, f->cam.F.z);
  float half = atanf(f->cam.cx / f->cam.f) + .12f;
  int ca = floori((a->eye.x - a->wind_x) / SKY_GREAT),
      cb = floori((a->eye.z - a->wind_z) / SKY_GREAT);
  a->n_heaps = 0;
  // one more stands behind the castle's rock while the towers rise; it comes and goes outside the
  // picture
  int behind = a->T > 43.8f && a->T < 49.6f;
  for (int j = cb - 4; j <= cb + 4 + behind && a->heap_size > .01f; j++)
    for (int i = ca - 4; i <= ca + 4; i++) {
      float x, z, r;
      int great = j > cb + 4;
      if (great) {
        if (i > ca - 4)
          break;
        x = 3137 + a->wind_x;
        z = -457 + a->wind_z;
        r = 2600;
      } else if (!sky_great_cloud(i, j, &x, &z, &r))
        continue;
      float dx = x - a->eye.x, dz = z - a->eye.z, d = sqrtf(dx * dx + dz * dz),
            az = atan2f(dx, dz) + .16f * a->fray * a->fray;
      r *= a->heap_size * smooth(12500, 9500, d) * smooth(1500, 3000, d);
      // the towers of the evening leave the sun free
      float to_sun = az - atan2f(a->sun.x, a->sun.z), off = az - looks;
      to_sun -= 6.2831853f * floorf(to_sun / 6.2831853f + .5f);
      off -= 6.2831853f * floorf(off / 6.2831853f + .5f);
      r *= lerp(1, smooth(.05f, .30f, fabsf(to_sun)), a->tower);
      float wide = r / fmaxf(d, 1);
      if (r < 60 || fabsf(off) > half + wide)
        continue;
      int at = a->n_heaps;
      if (at == SKY_HEAPS) { // full: the farthest is left out
        if (d >= distance[0])
          continue;
        for (at = 0; at < SKY_HEAPS - 1; at++) {
          distance[at] = distance[at + 1];
          a->heap[at] = a->heap[at + 1];
        }
      } else
        a->n_heaps++;
      for (; at > 0 && distance[at - 1] < d; at--) {
        distance[at] = distance[at - 1];
        a->heap[at] = a->heap[at - 1];
      }
      // in half widths
      float high = .78f + .34f * rnd(i, j, 283) + a->tower * (.10f + .45f * rnd(i, j, 285));
      distance[at] = d;
      a->heap[at] = (Heap){az, atan2f(SKY_CLOUDS_AT - a->eye.y, d), wide, high,
          floorf(smooth(2500, 11000, d) * .72f * 6 + .5f) / 6, 1 + (int)(hash(i, j, 284) & 1023)};
      if (great)
        a->heap[at] = (Heap){az, a->heap[at].base, wide, .98f, .10f, 1033};
    }
}

static void set_air(Frame *f, float T, float l) {
  Air *a = &sky_air;
  int up = T > 11 && T < 83;
  float evening = smooth(58, 74, T);
  a->T = T;
  a->run = now.run;
  a->eye = f->cam.o;
  a->ahead = f->cam.F;
  a->pixel = 1 / f->cam.f;
  a->light = norm(f->sun);
  a->sun = T < 90       ? from_degrees(sun_azimuth(T), sun_height(T))
           : T < 114.5f ? from_degrees(130, 35)
                        : from_degrees(58, -4);
  for (int k = 0; k < 7; k++)
    a->band[k] = f->sky.band[k];
  a->disc = f->sky.disc;
  a->haze = f->haze;
  a->under = f->under;
  int i = clamp(l, 0, N_LOOKS - 2);
  for (int t = 0; t < 3; t++)
    a->cloud[t] = mix(sky_cloud_inks[i][t], sky_cloud_inks[i + 1][t], l - i);
  // no beige before the ice is back
  static const V snow_night[3] = {{.50f, .62f, .92f}, {.32f, .42f, .76f}, {.20f, .27f, .58f}};
  for (int t = 0; t < 3; t++)
    a->cloud[t] = mix(a->cloud[t], snow_night[t], smooth(113, 114, T) * smooth(118.4f, 116.2f, T));
  a->hot = mix(sky_hot_inks[i], sky_hot_inks[i + 1], l - i);
  if (a->reddening > 0) // deeper round the disc while it is orange itself
    a->hot =
        mix(a->hot, v3(.95f, .44f, .30f), .75f * smooth(67.8f, 69.2f, T) * smooth(72.2f, 70.6f, T));
  a->against = smooth(56, 63, T) * (T < 90);
  a->disc_size = up ? lerp(.026f, .078f, evening) : T > 107.5f && T < 114.5f ? .028f : 0;
  a->glow = T < 90 ? READ(GLOW, T) : T > 114.5f ? .15f * smooth(114.5f, 120, T) : 0;
  a->rays = READ(RAYS, T);
  a->bars = READ(BARS, T);
  // these change only while there are no bars: they would take other shapes in one picture
  a->bar_low = T < 34 || T > 90 ? .20f : .10f;
  a->bar_high = T < 34 || T > 90 ? .55f : .42f;
  a->bar_long = T < 34 || T > 100 ? 1.25f : T > 58 && T < 90 ? 1.7f : .9f;
  a->held = T > 116 ? smooth(-1.8f, -2.5f, a->run) : 0;
  a->held_turn = .010f * (a->run - SKY_HOLDS) * a->bar_long / 3.4f; // the pace of their noise
  a->smoke = READ(SMOKE, T);
  a->lid = READ(LID, T);
  a->lamps = T > 101 && T < 103 ? 1 : now.lamps;
  a->dying = clamp((T - 101.92f) / .6f, 0, 1);
  a->blaze = smooth(96.5f, 98, T);
  a->heap_size = T < 64.2f ? READ(HEAPS, T) : 0;
  a->fray = smooth(60, 64, T);
  a->starlit = smooth(103.45f, 104.4f, T) * smooth(109.6f, 107.2f, T);
  a->tower = READ(TOWERS, T);
  a->wind_x = 84 * T;
  a->wind_z = 32 * T;
  a->shade = READ(SHADOWS, T);
  // the stars come out, each at its own moment
  a->wave = T > 100 ? clamp((T - 103.1f) / 1.35f, 0, 1) : 1;
  a->stars = T >= 103.1f ? lerp(.22f, 1, smooth(119, 114.5f, T)) : .22f * smooth(5, 1, T);
  a->river = T > 103.1f ? smooth(114.6f, 109, T) : 0;
  a->aurora = READ(AURORA, T);
  if (a->aurora > 0)
    sky_hang_curtains(a);
  sky_write(a);
  a->mist = READ(MIST, T);
  a->mist_top = READ(MIST_TOP, T);
  // in the evening lighter and more violet than the ground it lies on
  a->mist_colour = mix(mix(f->haze, f->sky.band[0], .4f), v3(.88f, .66f, .84f),
      .75f * smooth(58, 63, T) * smooth(76, 70, T));
  a->night = READ(TAKES_OVER, T);
  a->lilac = .30f * smooth(47, 57, T) * smooth(72, 66, T);
  gather_heaps(f);
}

void daylight(Frame *f) {
  float T = now.T, l = READ(COLOURS, T);
  use_look(f, l);
  int i = clamp(l, 0, N_LOOKS - 2);
  for (int k = 0; k < 7; k++) { // use_look() pushes colours between two looks far out: less of that
    V c = mix(film_looks[i].band[k], film_looks[i + 1].band[k], l - i);
    f->sky.band[k] = mix(c, f->sky.band[k], .35f);
  }
  if (T > 4 && T < 12) // the first ray burns in a world that is still blue
    f->lit[0] = mix(v3(1.70f, .66f, .27f), f->lit[0], smooth(8.5f, 12, T));
  if (T > 101.95f && T < 115.6f) { // the light goes out: one black shape. Then silver
    float out = smooth(101.95f, 103.3f, T), moon = smooth(105.8f, 109.5f, T),
          dawn = smooth(114, 115.6f, T);
    static const V black[3] = {{.042f, .050f, .110f}, {.034f, .041f, .095f}, {.027f, .033f, .082f}},
                   silver[3] = {{.76f, .94f, 1.36f}, {.17f, .25f, .60f}, {.045f, .065f, .23f}};
    static const V star[3] = {{.20f, .28f, .60f}, {.16f, .23f, .52f}, {.12f, .175f, .42f}};
    // the eye gets used to the dark: blue instead of black
    float stars = smooth(103.45f, 104.5f, T);
    for (int t = 0; t < 3; t++)
      f->lit[t] =
          mix(f->lit[t], mix(mix(black[t], star[t], stars), silver[t], moon), out * (1 - dawn));
    f->haze = mix(f->haze,
        mix(mix(v3(.040f, .050f, .125f), v3(.085f, .125f, .33f), stars), v3(.105f, .155f, .40f),
            moon),
        out * (1 - dawn));
    f->under = mix(f->under, v3(.02f, .025f, .07f), out * (1 - moon));
  }
  // blue snow, until the violet of the ice
  static const V snow_night[3] = {{.66f, .80f, 1.20f}, {.36f, .47f, .92f}, {.17f, .24f, .60f}};
  for (int t = 0; t < 3; t++)
    f->lit[t] = mix(f->lit[t], snow_night[t], .85f * smooth(114, 115, T) * smooth(117.4f, 116, T));
  f->haze = mix(f->haze, v3(.86f, .58f, .74f), .5f * smooth(63, 67, T) * smooth(76, 71, T));
  // the shadow of the mountains is blue
  f->haze = mix(f->haze, v3(.60f, .67f, .90f), .8f * smooth(14.4f, 15.4f, T) * smooth(22, 20, T));
  // the mountains stand dark behind the town
  f->haze = mix(f->haze, v3(.19f, .10f, .31f), .80f * smooth(79, 81.5f, T) * smooth(90, 86, T));
  f->sun = where_light_comes_from(T);
  f->sunline = READ(SUNLINE, T);
  f->sunline_rough = T > 77 && T < 86 ? 26 : 60;
  float flat = f->sun.y; // level ground is lit under a low sun too
  float moonlit = smooth(103.3f, 104.6f, T) * smooth(115.6f, 114, T); // the moon draws hard
  f->lit_from = lerp(clamp(flat * .62f, .004f, .36f), .46f, moonlit);
  f->half_from = lerp(clamp(flat * .2f, -.01f, .06f), .24f, moonlit);
  f->fog = (Haze){READ(FOG_NEAR, T), READ(FOG_FAR, T), READ(FOG_MOST, T)};
  f->shadows = !(T > 82.5f && T < 105.9f);
  float high = f->cam.o.y - 1, size = clamp(high * 4.5f, 26, 420);
  V ahead = norm(v3(f->cam.F.x, 0, f->cam.F.z));
  f->shadow_size = size;
  f->shadow_at = mad(v3(f->cam.o.x, 0, f->cam.o.z), ahead, size * .8f);
  sky_air.reddening = T > 60 && T < 79 ? clamp((T - 66.5f) / 5, 0, 1) : -1;
  // its light on the water; the disc itself goes band by band (heaven.c)
  if (sky_air.reddening >= 0)
    f->sky.disc = sky_sun_colour(5 * sky_air.reddening);
  set_air(f, T, l); // its dome stands before the engine's own sky
  f->sky.disc_size = sky_air.disc_size;
  int sunless = f->sunline > 400; // smoke and powder in the shadow of the mountains
  for (int t = 0; t < 3; t++) {
    V light = sunless ? mix(f->lit[t < 2 ? t + 1 : 2], f->haze,
                            t == 0   ? .45f
                            : t == 1 ? .15f
                                     : 0)
                      : f->lit[t];
    V c = mulv(v3(.95f, .96f, 1), light);
    f->ink[POWDER_INK][t] = v3(clamp(c.x, 0, 1), clamp(c.y, 0, 1), clamp(c.z, 0, 1));
  }
}

// ---- what the light does to a colour --------------------------------------------------------
float snow_on(const Spot *s) {
  if (now.snow <= .01f)
    return 0;
  float luck =
      .65f * noise(s->p.x / 7, s->p.z / 7, 230) + .35f * noise(s->p.x / 1.7f, s->p.z / 1.7f, 231);
  float up = s->n.y + .35f * s->jn;
  return up > lerp(.95f, .42f, now.snow) && now.snow * 1.15f > luck ? 1 : 0;
}

static V in_mist(const Frame *f, const Spot *s, V c) { // haze and smoke that lie on the ground
  float far = smooth(150, 330, s->dist);
  float rim = smooth(103.4f, 105.4f, sky_air.T) * smooth(116, 114, sky_air.T);
  if (rim > 0) // the rim of the world is lost in the night's haze
    c = mix(c, mix(f->haze, sky_air.band[1], .5f),
        .92f * rim * smooth(3000, 6500, s->dist) * smooth(700, 350, s->p.y));
  if (sky_air.mist <= 0 || far <= 0 || s->p.y > 190)
    return c;
  // houses, trees and piers stand in it, solid
  if (sky_air.T > 58 && sky_air.T < 92 && s->n.y < .75f)
    return c;
  V p = s->p;
  float t = sky_air.T > 116 ? sky_air.run + (SHOWN_SECONDS - FILM_SECONDS)
      * clamp(-sky_air.run / (SHOWN_SECONDS - 116), 0, 1)
      : sky_air.T > 60 ? sky_air.T - 120 : sky_air.T, sheet = noise(p.x / 210
      + t * .05f, p.z / 130 - t * .03f, 236) * .7f + .3f * noise(p.x / 60 - t * .08f, p.z / 45,
      237);
  float top = sky_air.mist_top * (-1.15f + 3.1f * sheet);
  float in = (top - p.y) / (.5f * sky_air.mist_top) + .3f * s->jn;
  float k = in < 0 ? 0 : in < .22f ? .50f : in < .6f ? .76f : .92f;
  return mix(c, sky_air.mist_colour, k * far * sky_air.mist);
}

static int crane_shadow(V p) {
  V low = sky_air.crane_low, high = sky_air.crane_high;
  if (p.x < low.x || p.x > high.x || p.z < low.z || p.z > high.z)
    return 0;
  for (int k = 0; k < sky_air.n_cranes; k++) {
    V at = sky_air.crane[k];
    float dx = p.x - at.x, dz = p.z - at.z;
    if (dx * dx + dz * dz > 20)
      continue;
    float along = dx * sinf(at.y) + dz * cosf(at.y),
          across = fabsf(dx * cosf(at.y) - dz * sinf(at.y));
    if ((across < 4.2f && fabsf(along + .10f * across) < .95f - .13f * across) ||
        (across < .42f && fabsf(along) < 2.6f))
      return 1;
  }
  return 0;
}

V sky_breath(const Spot *s, V c) {
  if (sky_air.shine <= 0)
    return c;
  float turned = .32f + .50f * s->n.y + .28f * fmaxf(s->n.z, 0) + .06f * s->jn;
  float falls = noise(s->p.x / 60 + now.run * .5f + 90, s->p.z / 90 + 90, 239) + .14f * s->jn;
  float k = lerp(.12f, .60f, smooth(.34f, .80f, turned))
      * lerp(.40f, 1, smooth(.34f, .66f, falls)) * sky_air.shine;
  // it comes with the writing, from the left
  float along = .5f + .45f * atan2f(s->p.x - sky_air.eye.x, s->p.z - sky_air.eye.z);
  k *= 1 + .22f * sky_air.breath * (1 - smooth(0, .45f, fabsf(along - .5f - .12f
      * sky_air.breath_at)));
  k *= lerp(.25f, 1, smooth(along, along + .45f, 1.45f * sky_air.swept));
  float grey = .32f * c.x + .52f * c.y + .16f * c.z;
  grey = grey > .74f ? .74f + .4f * (grey - .74f) : grey; // the brightest snow does not glare in it
  return mix(c, v3(.60f * grey, 1.05f * grey, .87f * grey), k);
}

V coat(const Frame *f, const Spot *s, V c) {
  int tone = s->tone;
  if (now.moss > .01f && s->n.y > .30f) { // the green comes back over all that lies still
    float patch =
        .6f * noise(s->p.x / 13, s->p.z / 13, 234) + .4f * noise(s->p.x / 3, s->p.z / 3, 235);
    // above it bare rock, as at the beginning
    float limit = 480 + 420 * noise(s->p.x / 90, s->p.z / 90, 240) + 60 * s->jn;
    if (s->p.y < limit && patch < now.moss * 1.05f - .12f)
      c = mix(c, patch < .4f ? v3(.36f, .60f, .30f) : v3(.50f, .66f, .30f), .85f);
  }
  float white = snow_on(s);
  if (white > 0)
  {
    float cold = fmaxf(smooth(11, 8.5f, now.T), smooth(114.5f, 117, now.T)); // lilac before dawn
    V snow = s->jn > .22f ? v3(.88f, .93f, 1) : v3(.96f, .97f, 1);
    c = mix(c, mulv(snow, mix(v3(1, 1, 1), v3(1.16f, .87f, .99f), cold)), white);
  }
  V light = f->lit[tone];
  if (tone == 0 && sky_air.shade > 0 && s->p.y < 900 &&
      cloud_shadow(s->p.x + 7 * s->jn, s->p.z + 5 * s->jn) > 0)
    light = mix(f->lit[1], f->lit[2], .22f);
  if (tone < 2 && sky_air.n_cranes > 0 && s->p.y < 60 && s->mat != SKY_CRANE && crane_shadow(s->p))
    light = f->lit[2];
  // the moon leaves the valley floor softly, before the shadow line crosses it
  if (tone == 0 && now.T > 113.4f && now.T < 117.2f)
    light = mix(light, f->lit[1],
        smooth(113.4f, 114.5f, now.T) * smooth(117.2f, 115.4f, now.T) * smooth(260, 60, s->p.y));
  if (tone == 2) { // the open sky lights what lies flat, most of all snow before the sun is there
    float cold = fmaxf(smooth(12, 8, now.T), smooth(114, 117, now.T));
    light =
        mix(light, f->lit[1], smooth(.55f, .97f, s->n.y + .2f * s->jn) * lerp(.12f, .80f, cold));
  }
  if (now.T > 4.5f && now.T < 10.5f && s->p.y > f->sunline + 40) { // the peak burns all over
    V fire = tone == 2 ? v3(.98f, .40f, .44f) : tone == 1 ? v3(1.35f, .52f, .34f) : light;
    light = mix(fire, light, smooth(7.5f, 10.5f, now.T));
  }
  float grey = .32f * c.x + .52f * c.y + .16f * c.z, green = clamp(c.y - fmaxf(c.x, c.z), 0, .3f);
  c = mix(c,
      mul(sky_air.lilac > 0
              ? mix(v3(1.02f, .95f, 1.05f), v3(1.10f, .84f, 1.20f), fminf(1, green * 8))
              : v3(1, 1, 1),
          grey),
      tone == 2 ? fminf(1, sky_air.night + sky_air.lilac * (.45f + 9 * green)) : sky_air.night);
  c = mulv(c, light);
  if (tone > 0) // what the sky sends into the shade: no colour goes to black or brown there
    c = mad(c, f->lit[2], tone == 2 ? .14f + .22f * sky_air.lilac : .06f + .12f * sky_air.lilac);
  float morning = smooth(14.4f, 15.4f, now.T) * smooth(22, 20, now.T) * smooth(170, 330, s->p.y);
  if (morning > 0) { // the great mountain against the low sun: gold on its ridges, blue behind them
    float turned = dot(s->n, sky_air.sun) + .16f * s->jn;
    V blue = mul(v3(.17f, .25f, .52f), s->n.y + .3f * s->jn > .52f ? 1.30f : .72f);
    V there = tone < 2 && turned > .10f ? v3(1.25f, .60f, .22f)
              : turned > -.02f          ? v3(.80f, .40f, .40f)
                                        : blue;
    c = mix(c, mad(there, c, .25f), morning);
  }
  // from straight above, in two tones: on the snow of the peaks, on the hills, on the towers' roofs
  if (sky_air.starlit > 0) {
    float up = s->n.y + .22f * s->jn + .30f * (noise(s->p.x / 170, s->p.z / 170, 294) - .5f),
          high = smooth(150, 420, s->p.y),
          side = 1 - fabsf(dot(s->n, norm(sub(s->p, sky_air.eye))));
    float falls = up > .62f ? lerp(.26f, white > 0 ? .84f : .52f, high) : lerp(.08f, .15f, high);
    if (high > .5f && side + .10f * s->jn > .80f) // a pale edge against the sky
      falls = 1.15f;
    c = add(c, mul(v3(.17f, .26f, .60f), falls * sky_air.starlit));
  }
  if (sky_air.aurora > 0) { // its light comes from the north, from above
    float k = clamp(.45f * s->n.y + .55f * s->n.z, 0, 1) * sky_air.aurora;
    // in wandering patches; the light of the words begins and ends dark, so none sees the change
    float t = sky_air.beside > 0 ? now.run : now.T;
    float falls = noise(s->p.x / 330 + t * .22f, s->p.z / 520, 239) + .12f * s->jn;
    k *= smooth(.52f, .72f, falls);
    c = add(c, mul(mulv(v3(.10f, .42f, .27f), add(v3(.35f, .35f, .35f), c)), k > .55f   ? .75f
                                                                             : k > .25f ? .40f
                                                                                        : 0));
  }
  c = sky_breath(s, c);
  if (now.wet > 0 && s->n.y > .8f && s->p.y < 60)
    c = mix(c, f->sky.band[s->jn > .1f ? 1 : 3], .22f * now.wet);
  c = in_mist(f, s, c);
  return v3(clamp(c.x, 0, 1), clamp(c.y, 0, 1), clamp(c.z, 0, 1));
}

// ---- the dome -----------------------------------------------------------------------------------
static void dome(Frame *f) { // goes with the camera; heaven.c paints it by the direction alone
  enum { AROUND = 32, UP = 7 };
  const float R = 24000;
  V p[UP + 1][AROUND + 1];
  for (int j = 0; j <= UP; j++)
    for (int i = 0; i <= AROUND; i++)
      p[j][i] = from_degrees(i % AROUND * (360.f / AROUND), lerp(-34, 90, (float)j / UP));
  const Part part = {SKY_DOME, GRAIN_X, 1, 0};
  for (int j = 0; j < UP; j++)
    for (int i = 0; i < AROUND; i++) {
      V q[4] = {p[j][i], p[j][i + 1], p[j + 1][i + 1], p[j + 1][i]}, w[4],
        n = mul(norm(add(q[0], q[2])), -1);
      for (int k = 0; k < 4; k++)
        w[k] = mad(f->cam.o, q[k], R);
      tri(f, w[0], w[1], w[2], n, n, n, w[0], w[1], w[2], part);
      if (j < UP - 1)
        tri(f, w[0], w[2], w[3], n, n, n, w[0], w[2], w[3], part);
    }
}

void sky_world(Frame *f) {
  dome(f);
  sky_weather(f);
}
void sky_over(Frame *f) { sky_falling(f); }
