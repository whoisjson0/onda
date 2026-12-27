// morning.c: sunrise over the lagoon: sky, sun, water and land, all painted by ray on the sheet of
// the sky, from two metres over the water up to the clouds.
#include "story.h"
#include "map.h"

#define SMOKE_REACH 260.f // metres to each side of the pad in which the water shows the smoke
enum { BANDS = 10, RINGS_OF_LIGHT = 4, SMOKE_STEPS = 130 };

static struct {
  V eye;      // the camera on the pad's map: x south, y over the sea, z east
  float dip;  // radians from the level down to the edge of the sea
  float thin; // the air over the sea against that over us: 1 at the sea, more above
  float sun_az, sun_el; // azimuths run from the east to the south
  float unit;   // pixels in 1/1080 of the picture's height
  float haze;   // how much of the way to a place leads through the thick air at the sea
  float waves;  // how well one sees single waves
  float shadow; // how dark the shadow of the trail and the smoke still is, 0..1
  float mirror; // looking down more steeply than so many radians, water shows no mirror image
  float banks;  // how much of their height the banks have, see bank_share()
  // what stands over the line through the pad from north to south, for mirror and shadow
  float smoke[SMOKE_STEPS + 1]; // height of the bank of smoke, metres
  float foot;                   // of the rocket over the sea
  float flame;                  // its length, metres; 0: none
  float fire, fire_az;          // its brightness, 0 to 1, and where it is from here
} here;

void morning_scene(Frame *f) {
  here.eye = add(f->cam.o, v3(fly.over.x, fly.over.y + PROBE_UP, fly.over.z));
  here.eye.y = fmaxf(here.eye.y, .5f);
  here.dip = sqrtf(2 * here.eye.y / EARTH_RADIUS);
  here.thin = expf(here.eye.y / 8000);
  here.sun_az = atan2f(fly.sun.x, fly.sun.z);
  here.sun_el = asinf(fly.sun.y);
  here.unit = f->cam.cy / 540;
  // From 1300 m on we leave the thick air and the waves below us.
  here.haze = fminf(1, 1300 / here.eye.y);
  here.waves = smooth(2300, 1300, here.eye.y);
  here.shadow = smooth(21.4f, 19.2f, fly.T);
  here.mirror = lerp(.42f, .10f, smooth(1300, 1900, here.eye.y));
  here.banks = bank_share(here.eye.y);
  for (int i = 0; i <= SMOKE_STEPS; i++)
    here.smoke[i] = smoke_top((2.f * i / SMOKE_STEPS - 1) * SMOKE_REACH);
  here.foot = fly.over.y;
  float lit = fly.T - T_FIRE;
  here.flame = lit > 0 ? fminf(here.foot - 1.5f, 56) * smooth(0, .3f, lit) + 2 : 0;
  here.fire = smooth(0, .5f, lit) * (.86f + .28f * (noise(fly.T * 11, 0, 605) - .5f)) *
              smooth(-90, -160, here.eye.z); // only while we look at it over the water
  here.fire_az = atan2f(-here.eye.x, -here.eye.z);
}

// ---- the sky ---------------------------------------------------------------------
// The bands lie by the amount of air along the ray. el: radians over the level; the answer is where
// this much air would be seen from the sea.
static float seen_from_sea(float el) {
  return asinf(clamp((sinf(el + here.dip) + .03f) * here.thin - .03f, 0, 1));
}

// The way back: over the level, where we see what the sea sees at e.
static float seen_from_here(float e) {
  return asinf((sinf(e) + .03f) / here.thin - .03f) - here.dip;
}

static float from_sun(float az, float el) {
  float x = (az - here.sun_az) * cosf(el), y = el - here.sun_el;
  return sqrtf(x * x + y * y);
}

// A row of strokes is GROWTH * (e + THINNEST) wide: thin at the horizon, wider above. Radians.
#define THINNEST .05f
#define GROWTH .062f
#define DISC .021f // radius of the sun

// The air has ten bands, and four rings of light round the sun. luck: a stroke's own number, -.5 to
// .5. The answer is a row of air[].
static const V air[RINGS_OF_LIGHT + BANDS] = {
    {1, .96f, .70f}, {1, .90f, .55f}, {1, .81f, .46f}, {1, .70f, .45f},
    {1, .87f, .52f}, {1, .73f, .46f}, {1, .55f, .47f}, {.92f, .43f, .61f}, {.70f, .41f, .79f},
    {.46f, .37f, .84f}, {.31f, .29f, .76f}, {.22f, .18f, .58f}, {.13f, .095f, .36f},
    {.070f, .045f, .165f}};

static int band_at(float az, float el, float luck) {
  static const float top[BANDS - 1] = {.030f, .072f, .125f, .19f, .265f, .37f, .55f, .8f, 1.2f};
  static const float size[RINGS_OF_LIGHT] = {.044f, .074f, .120f, .185f};
  float off = from_sun(az, el), e = seen_from_sea(el);
  float beside = fmaxf(0, fabsf(az - here.sun_az) - 3 * GROWTH * (e + THINNEST));
  for (int k = 0; k < RINGS_OF_LIGHT; k++) // each is some strokes wide even at its top
    if (hypotf(beside, el - here.sun_el) + luck * .035f < size[k])
      return k;
  float h = (e + .03f) * expf(.75f * (fminf(off, .8f) - .42f)) - .03f;
  h += luck * .012f + .045f * (noise(az * 3 + 31, e * 5 + 17, 84) - .5f);
  int i = 0;
  while (i < BANDS - 1 && h > top[i])
    i++;
  return RINGS_OF_LIGHT + i;
}

static V sky_at(float az, float el, float luck) { return air[band_at(az, el, luck)]; }

// Rows of the sky's strokes, counted upwards. They are not quite level: lean_at(), in rows.
static float lean_at(float az) { return .16f * az + .10f * sinf(3.1f * az + .8f); }

static float row_at(float az, float e) { return logf(1 + e / THINNEST) / GROWTH + lean_at(az); }

static float height_of(float row, float az) {
  return THINNEST * (expf((row - lean_at(az)) * GROWTH) - 1);
}

static float width_of(float row) { return THINNEST * expf(row * GROWTH) * GROWTH; }

// A row cut into equal pieces, for short marks that must not be cut off: which one this is.
static Stroke piece_of(float s, float t, float width, float length, int seed) {
  int row = floori(t / width);
  float l = length * width, first = 9 * rnd(row, seed, 3);
  int n = floori(s / l + first);
  return (Stroke){.s = s, .t = (row + .5f) * width, .mid = (n + .5f - first) * l,
                  .r = rnd(row, n, seed + 2), .ink = .965f + .07f * rnd(row, n, seed), .row = row,
                  .n = n};
}

// How thick a dash is, u: 0 in its middle to 1 at its pointed ends.
static float lens(float u) { return u < 1 ? powf(1 - u * u, .7f) : -1; }

// ---- thin high cloud -------------------------------------------------------------
// Flocks of it: middle, half length and half height, radians; how closely it is drawn.
static const struct { float az, e, long_, high, much; } flock[] = {
    {-.60f, .262f, .24f, .030f, .9f}, {-.16f, .150f, .20f, .013f, .8f},
    {.24f, .190f, .30f, .020f, .85f}, {.02f, .318f, .22f, .026f, .7f},
    {.44f, .285f, .20f, .024f, .8f},  {-.50f, .112f, .12f, .008f, .7f},
    {-1.02f, .19f, .30f, .022f, .8f}, {-1.5f, .27f, .34f, .03f, .8f}};

// How closely the wisps lie round here: 0 or less where there are none.
static float wisps(float az, float e) {
  float most = 0;
  for (int i = 0; i < COUNT(flock); i++) {
    float u = (az - flock[i].az) / flock[i].long_,
          v = (e - flock[i].e - .12f * (az - flock[i].az)) / flock[i].high;
    most = fmaxf(most, flock[i].much * (1.3f - u * u - v * v));
  }
  return most;
}

static V wisp_colour(float az, float e, int other) { // paler the nearer to the sun
  static const V c[3][2] = {{{1, .93f, .74f}, {1, .87f, .58f}},
                            {{1, .82f, .62f}, {1, .70f, .58f}},
                            {{1, .68f, .62f}, {.96f, .56f, .68f}}};
  float off = from_sun(az, e);
  return c[off < .30f ? 0 : off < .55f ? 1 : 2][other];
}

// They are long and pointed, three to a row. 0 where there is none.
static int wisp_at(float az, float e, V *c) {
  float row = 3 * row_at(az, e), middle = floorf(row) + .5f, wide = width_of(middle / 3) / 3;
  Stroke k = piece_of(az / wide, row, 1, 26, 420);
  float at = k.mid * wide, up = height_of(middle / 3, at), size = wisps(at, up) - .95f * k.r;
  float u = fabsf(az / wide - k.mid) / (13 * clamp(2.2f * size, .01f, 1));
  if (size <= 0 || u >= 1 || fabsf(row - middle) > .56f * (1 - u * u) * smooth(0, .2f, size))
    return 0;
  *c = mul(wisp_colour(at, up, k.n & 1), k.ink);
  return 1;
}

// ---- small clouds far off --------------------------------------------------------
// Flat-bottomed heaps, in circles round the pad, the nearest first: how far, one heap to so many
// metres of the circle, height of their bottom and greatest height of a heap over it.
static const struct { float far, cell, bottom, high; } circle[] = {
    {10e3f, 2100, 1260, 620}, {16e3f, 2900, 1270, 950}, {25e3f, 3900, 1290, 1350},
    {39e3f, 5400, 1300, 1900}, {62e3f, 7600, 1350, 2700}};

// How much a ball is turned to the sun here, -1 to 1. u, v: on its face, -1 to 1; az: where it is.
static float lit(float u, float v, float az) {
  float to_us = sqrtf(fmaxf(0, 1 - u * u - v * v)), apart = az - here.sun_az;
  return .35f * v - u * sinf(apart) - .8f * to_us * cosf(apart);
}

typedef struct {
  float in;    // metres into it; 0 or less: outside
  float light; // how much it and its nearest lobe are turned to the sun, -1 to 1
  float up;    // height over its bottom, 1: about its top
} Heap;

// The heap at a place. along: metres on the circle, y: over the heaps' bottom.
static Heap heap_at(int i, float along, float y) {
  enum { LOBES = 9 };
  float az = along / circle[i].far;
  Heap h = {-1e6f, 0, 0};
  if (y < 0 || y > 1.2f * circle[i].high)
    return h;
  int cell = floori(along / circle[i].cell);
  for (int c = cell - 1; c <= cell + 1; c++) {
    float at = (c + .25f + .5f * rnd(c, i, 450)) * circle[i].cell;
    float crowd = noise(c * .31f + 9, i * 3.f, 451) + .25f * (rnd(c, i, 452) - .5f);
    float size = (.35f + .65f * rnd(c, i, 453)) * circle[i].high;
    float a = at / circle[i].far, half = 1.3f * size / circle[i].far;
    if (crowd < .47f || fabsf(a - here.sun_az) < half + .035f ||
        (a > .11f - half && a < .25f + half && i < 4)) // sun, rocket and tower stay free
      continue;
    float top = .5f * (rnd(c, i, 456) - .5f); // where it towers highest, in its sizes
    for (int k = -1; k < LOBES; k++) {        // the body, then the lobes along its upper edge
      float x = 0, r = 1.02f * size, high = -.42f * size;
      if (k >= 0) {
        float w = (k + .5f + .8f * (rnd(c * 16 + k, i, 454) - .5f)) / LOBES * 1.9f - .95f;
        r = size * (.15f + .17f * rnd(c * 16 + k, i, 455));
        high = fmaxf(size * .92f * expf(-2.6f * (w - top) * (w - top)) - r, .1f * r);
        x = 1.1f * w * size;
      }
      float u = (along - at - x) / r, v = (y - high) / r, in = (1 - sqrtf(u * u + v * v)) * r;
      if (in > h.in && (in > 0 || k >= 0))
        h = (Heap){in, lerp(lit(u, v, az), lit((along - at) / (1.15f * size), y / size, az), .6f),
                   y / size};
    }
  }
  return h;
}

// What the heaps show in this direction: round edges, and in them short strokes in three tones.
// 0 where there is none.
static int heap_colour(float az, float el, V *c) {
  static const V tone[4][2] = {{{1, .95f, .74f}, {1, .82f, .64f}}, // lit: near the sun, far off it
                               {{1, .70f, .52f}, {.95f, .56f, .60f}},
                               {{.86f, .47f, .57f}, {.68f, .41f, .70f}},
                               {{.67f, .38f, .63f}, {.53f, .35f, .70f}}}; // their bottoms
  float dx = sinf(az), dz = cosf(az), rise = tanf(el);
  for (int i = 0; i < COUNT(circle); i++) {
    float far = circle[i].far, on = here.eye.x * dx + here.eye.z * dz, d = far - on;
    float up = here.eye.y + d * rise + d * d / (2 * EARTH_RADIUS) - circle[i].bottom;
    float along = atan2f(here.eye.x + d * dx, here.eye.z + d * dz) * far;
    Heap h = heap_at(i, along, up);
    if (h.in <= 0)
      continue;
    float wide = circle[i].high / 10;
    Stroke k = stroke_of(along / wide, up / wide, 1, 3.4f, 0, .7f, 440 + i);
    float light = heap_at(i, k.mid * wide, (floorf(up / wide) + .5f) * wide).light;
    light += .10f * (k.r - .5f);
    int t = h.up < .11f ? 3 : light > -.08f ? 0 : light > -.42f ? 1 : 2;
    float side = az + (k.mid * wide - along) / far; // where the stroke is
    *c = mul(mix(tone[t][from_sun(side, el) > .42f], sky_at(side, .05f, 0), .09f * i), k.ink);
    return 1;
  }
  return 0;
}

static int sky_band(float row, float az, float luck) {
  return band_at(az, seen_from_here(height_of(row, az)), luck);
}

static V sky_colour(V ray) {
  V c;
  float az = atan2f(ray.x, ray.z), el = asinf(clamp(ray.y, -1, 1)), e = seen_from_sea(el);
  if (acosf(clamp(dot(ray, fly.sun), -1, 1)) < DISC)
    return v3(1, .99f, .92f);
  if (heap_colour(az, el, &c) || wisp_at(az, e, &c))
    return c;
  float row = row_at(az, e), middle = floorf(row) + .5f, wide = width_of(middle);
  float slant = 1.6f * (rnd((int)middle, 7, 401) - .5f) * (row - middle); // no two ends alike
  Stroke k = stroke_of(az / wide + slant, row, 1, 19, 0, 1.6f, 400);
  // It has the colours of two places near its middle, and changes from one to the other only
  // between them: no crumbs.
  float left = (k.mid - 3) * wide, right = (k.mid + 3) * wide, at = clamp(k.s * wide, left, right);
  int a = sky_band(middle, left, k.r - .5f), b = sky_band(middle, right, k.r - .5f);
  return mul(air[a != b && sky_band(middle, at, k.r - .5f) == b ? b : a], k.ink);
}

// ---- strokes on the flat land and water ------------------------------------------
// They lie fixed on the ground in rows that run south. Widths and lengths go in steps of two.
typedef struct { float least, more, most; } Nib; // width in the picture, in 1/1080 of its height:
                                                 // at the horizon, for a radian below it, at most
typedef struct { float wide, stretch; } Size;    // metres, and length against it; powers of two

static float nib_at(Nib n, float x, float z) {
  float far = hypotf(x - here.eye.x, z - here.eye.z);
  return fminf(n.least + n.more * atan2f(here.eye.y, far), n.most);
}

static Size size_at(const Frame *f, float x, float z, Nib nib) {
  const Cam *c = &f->cam;
  V ray = v3(x - here.eye.x, -here.eye.y, z - here.eye.z);
  float ahead = fmaxf(dot(ray, c->F), .3f), far = hypotf(ray.x, ray.z) + .1f;
  V g = v3(0, ray.z / here.eye.y, 1); // across the rows, and how the ray tilts for it
  float across = ahead / c->f * hypotf(dot(g, c->R), dot(g, c->U));
  float x_on = c->R.x - dot(ray, c->R) / ahead * c->F.x,
        y_on = c->U.x - dot(ray, c->U) / ahead * c->F.x;
  float along = ahead / c->f / fmaxf(hypotf(x_on, y_on), 1e-4f);
  float wide = fminf(nib_at(nib, x, z) * here.unit * across, .30f * far);
  return (Size){log2f(wide), log2f(clamp(along / across, .001f, 1000))};
}

typedef struct {
  float x, z;   // where it takes its colour
  float calm;   // the same, on x, but far from its ends: for large shapes, so that none is a crumb
  float r, ink; // its random number, its brightness
  float mid;    // its middle, on x
  float reach;  // half its length
  float own;    // its own shift along
  float wide;   // metres
} Dab;

// Metres: forms on the ground that are shorter do not show in this stroke.
static float seen_in(const Dab *k) { return fmaxf(k->wide, .8f * k->reach); }

// Which place on the line z = middle stands nearest to x, z in the picture: strokes end upright to
// their own way there, not slanted by the view.
static float beside(const Frame *f, float x, float z, float middle) {
  const Cam *c = &f->cam;
  V p = v3(x - here.eye.x, -here.eye.y, z - here.eye.z), m = v3(p.x, p.y, middle - here.eye.z);
  float ahead = fmaxf(dot(p, c->F), .1f), far = fmaxf(dot(m, c->F), .1f);
  float u = dot(m, c->R) / far, v = dot(m, c->U) / far;     // where m stands in the picture
  float du = c->R.x - u * c->F.x, dv = c->U.x - v * c->F.x; // and which way it goes along the line
  float off = (u - dot(p, c->R) / ahead) * du + (v - dot(p, c->U) / ahead) * dv;
  return x - off / fmaxf(du * du + dv * dv, 1e-6f) * far;
}

// The stroke through a place. Wide ones lie over finer ones, and a wide one is there while the
// camera is so far off that it looks right; when it comes nearer the stroke is wiped away from one
// end to the other, each at its own time. length: in widths.
static Dab dab_at(const Frame *f, float x, float z, Nib nib, float length, float ragged, int seed) {
  Size want = size_at(f, x, z, nib);
  int wide = floori(want.wide + .5f), longer = floori(want.stretch + .5f);
  for (int i = wide + 1;; i--) {
    float width = ldexpf(1, i), middle = (floorf(z / width) + .5f) * width;
    if (i >= wide && size_at(f, x, middle, nib).wide < i - .5f)
      continue;
    float on = beside(f, x, z, middle);
    for (int j = longer + 1; j > longer - 2; j--) {
      float stretch = ldexpf(1, j);
      int own_seed = seed + 37 * (i + 40) + 5 * (j + 40);
      Stroke k = stroke_of(on / stretch, z, width, length, 0, ragged, own_seed);
      Size a = size_at(f, on - k.round * stretch, middle, nib),
           b = size_at(f, on + k.round * stretch, middle, nib);
      float later = .3f * rnd(k.row, k.n, own_seed + 7) - .5f;
      if ((i >= wide && fminf(a.wide, b.wide) < i + later) ||
          (j >= longer && fminf(a.stretch, b.stretch) < j + later))
        continue;
      return (Dab){.x = k.s * stretch,
                   .calm = clamp(k.s, k.mid - 3 * width, k.mid + 3 * width) * stretch,
                   .z = middle,
                   .r = k.r,
                   .ink = k.ink,
                   .mid = k.mid * stretch,
                   .reach = .5f * length * width * stretch,
                   .own = k.own * stretch,
                   .wide = width};
    }
  }
}

// ---- what the water mirrors ------------------------------------------------------
typedef enum { NOTHING, ROCKET, FLAME, TOWER, SMOKE } Thing;

// What stands over the line through the pad, so many metres south of it and over the sea.
static Thing thing_at(float south, float up) {
  float side = fabsf(south), over = up - here.foot, off = fabsf(south - TOWER_SOUTH);
  if (over > 0 && over < 48.8f &&
      (side < (over < 31 ? 1.55f : 2.13f * sqrtf(clamp((48.8f - over) / 6, 0, 1))) ||
       (over < 25.9f && side < 4.6f)))
    return ROCKET;
  if (over < 0 && over > -here.flame && side < 4.4f)
    return FLAME;
  float at = clamp((south / SMOKE_REACH + 1) * .5f, 0, 1) * SMOKE_STEPS;
  int i = clamp(at, 0, SMOKE_STEPS - 1);
  if (up < lerp(here.smoke[i], here.smoke[i + 1], at - i))
    return SMOKE;
  if (up < 5 && side < 24)
    return TOWER;
  return off < TOWER_HALF && up < TOWER_HIGH - 4 ? TOWER : NOTHING;
}

static float turned(float ax, float az, float bx, float bz) { return ax * bz - az * bx; }

// What water at x, z shows of the direction az, el; radians. luck: the stroke's number, -.5 to .5.
// calm: the direction in which it looks for the sky.
static V mirrored(const Frame *f, float x, float z, float az, float el, float luck, float calm) {
  float dx = sinf(az), dz = cosf(az), rise = tanf(el);
  for (int i = REED_BANKS - 1; i >= 0; i--) {
    const Reed_bank *b = &reed_bank[i];
    float wx = b->x1 - b->x0, wz = b->z1 - b->z0, all = hypotf(wx, wz);
    wx /= all, wz /= all;
    float over = turned(dx, dz, wx, wz), off = turned(b->x0 - x, b->z0 - z, wx, wz) / over;
    float along = turned(b->x0 - x, b->z0 - z, dx, dz) / over, up = off * rise;
    if (off > 0 && along > 0 && along < all && up < 1.6f * (b->grass + b->tree) &&
        up < 1.1f * bank_top(i, along) * here.banks)
      return mix(f->ink[INK_FAR + b->ink][luck > .32f ? 1 : 2], f->ink[INK_WATER][1], .25f);
    float way = -z / dz; // to the line through the pad
    if (i != BANK_OF_PAD || way <= 0)
      continue;
    switch (thing_at(x + way * dx, way * rise)) {
    case ROCKET: case TOWER: return f->ink[INK_TOWER][luck > 0 ? 0 : 1];
    case FLAME: return f->ink[INK_FLAME][luck > .25f];
    case SMOKE: return luck > .1f ? v3(1, .74f, .66f) : v3(.66f, .44f, .74f);
    case NOTHING: break;
    }
  }
  V c;
  if (el < .13f && heap_colour(az, el, &c))
    return luck > 0 ? v3(1, .70f, .60f) : v3(.82f, .47f, .62f);
  return sky_at(calm, el, luck);
}

// ---- shadows ---------------------------------------------------------------------
// Is the sun hidden here by what stands on the pad: the smoke, the tower, or the trail, which is
// the wider and the more bent the longer it stands there?
static int in_shadow(float x, float z) {
  float way = -z / cosf(here.sun_az); // to the line through the pad
  float south = x + way * sinf(here.sun_az), up = way * tanf(here.sun_el);
  if (way < 0)
    return 0;
  float old = 1 - up / here.foot; // 0 at the nozzles, 1 at the pad
  if (here.flame > 0 && old > 0) {
    float half = 7 + 42 * powf(old, .7f) * smooth(60, 600, here.foot);
    if (fabsf(south + old * 26 * sinf(up / 170)) < half)
      return 1;
  }
  return thing_at(south, up) != NOTHING;
}

static V dimmed(V c, V dark) { return here.shadow < 1 ? mix(c, dark, here.shadow) : dark; }

// ---- the water -------------------------------------------------------------------
// 0 to 1: at the front of the sound, just behind it, and from then on.
typedef struct { float front, shaken, busy; } Stir;

static Stir stir_at(float x, float z) {
  float since = fly.T - T_FIRE - hypotf(x, z) / 343;
  if (since < 0)
    return (Stir){0, 0, 0};
  return (Stir){expf(-since / .10f), expf(-since / .55f), .55f + .45f * expf(-since / 2.4f)};
}

static V deeper(V c, float down) {
  return mulv(c, mix(v3(1, 1, 1), v3(.96f, .70f, .84f), clamp(.35f + 4 * down, 0, 1)));
}

// Looking down steeply we see into it: banks of sand under the shores, channels between them.
static V deep_water(float x, float z, float seen, float luck, int shadow) {
  static const V c[4] = {
      {.23f, .17f, .53f}, {.29f, .23f, .63f}, {.36f, .28f, .70f}, {.44f, .36f, .74f}};
  float bed = shore_at(x, z, seen) + 24 * luck;
  float run = noise(x / 620, z / 340, 606) + .22f * luck;
  V tone = c[bed > -20 ? 3 : bed > -52 ? 2 : run > .62f ? 2 : run > .36f ? 1 : 0];
  return shadow ? dimmed(tone, v3(.17f, .12f, .43f)) : tone;
}

// How far a glint of a light is open, 0 to 1. Each opens, stays a while and closes again at its own
// time; the farther from the middle of the light's path, the longer it is away.
// off: from the middle, 0 to 1; hit: the glint's own number; pace: how fast it goes.
static float glint(float hit, float r, float off, float pace) {
  if (off >= 1)
    return 0;
  float turn = (1 + hit) / (.82f - .5f * off); // seconds from one time to the next
  float along = fly.T * pace / turn + r, lit = (1 + hit) * .5f;
  float open = smooth(-.17f, .17f, lit - fabsf(along - floorf(along) - .5f) * turn);
  return open * smooth(1, .9f, off);
}

typedef struct {
  float x, z;  // its middle
  float r;     // its random number
  float leaf;  // 0 to 1: where we are, from its middle to its ends
  float thick; // and from its middle line to its sides, in its widths
  float grown; // 0 to 1: how much of it is there while the camera is so far off
  int n;
} Dash;

// What this dash shows here: the sun, the fire, or the sky higher up. 0: nothing.
static int dash_colour(const Frame *f, const Dash *d, Stir stir, V *c) {
  float hit = rnd(d->r * 65536, 2, 604), size = .40f + .55f * rnd(d->r * 65536, 3, 604);
  float ex = d->x - here.eye.x, ez = d->z - here.eye.z, az = atan2f(ex, ez);
  float down = atan2f(here.eye.y, hypotf(ex, ez)), luck = d->r - .5f;
  float leaf = d->leaf / (size * (.3f + .7f * d->grown)), thick = d->thick / fmaxf(.05f, d->grown);
  float path = .020f + .30f * down, off = fabsf(az - here.sun_az) / path;
  float open = down < .5f ? glint(hit, d->r, off, 1) : 0;
  if (thick < .48f * open * lens(leaf / (.35f + .65f * open))) {
    *c = off < .55f ? v3(1, .99f, .92f) : v3(1, .96f, .70f);
    return 1;
  }
  float fire_path = .013f + (.05f + .20f * stir.busy) * down;
  float fire_off = fabsf(az - here.fire_az) / fire_path;
  float fire = d->z < -130 && down < .5f ? here.fire * glint(hit, d->r, fire_off, 2.2f) : 0;
  if (thick < .48f * fire * lens(leaf)) {
    *c = f->ink[INK_FLAME][fire_off < .45f ? 0 : fire_off < .8f ? 1 : 2];
    return 1;
  }
  if ((off < .9f && stir.busy <= 0) || thick > .42f * (1 - open) * lens(leaf))
    return 0;
  if (hit > .30f && hit < .30f + .40f * wisps(az, down * 1.1f + .004f)) { // high cloud, broken
    *c = deeper(wisp_colour(az, down, d->n & 1), down);
    return 1;
  }
  float calm = here.waves * (1 - .8f * smooth(.2f, .5f, down)); // fewer where we look down
  if (hit < calm * (.022f + .13f * stir.busy + .20f * stir.shaken + .3f * stir.front)) {
    V high = mirrored(f, d->x, d->z, az, fminf(down * 1.9f + .05f, .5f), luck, az);
    *c = down > .42f ? v3(.23f, .17f, .53f) : mulv(high, v3(.80f, .50f, .82f));
    return 1;
  }
  if (hit > 1 - calm * (.010f + .07f * stir.busy + .12f * stir.shaken)) {
    *c = down > .42f ? v3(.44f, .36f, .74f) : sky_at(az, fminf(down * .4f + .01f, .3f), luck);
    return 1;
  }
  return 0;
}

// Short pointed dashes lie on the water, everywhere in two widths and two lengths. As the camera
// comes nearer the largest shrink away one by one, and finer ones grow. 0 where there is none.
static int dash_at(const Frame *f, float x, float z, Stir stir, V *c) {
  enum { LONG = 11 }; // widths
  static const Nib nib = {3.3f, 96, 17};
  Size want = size_at(f, x, z, nib);
  int wide = floori(want.wide + .5f), longer = floori(want.stretch + .5f);
  for (int i = wide; i > wide - 2; i--) {
    float width = ldexpf(1, i), middle = (floorf(z / width) + .5f) * width;
    float on = beside(f, x, z, middle), thick = fabsf(z - middle) / width;
    for (int j = longer; j > longer - 2; j--) {
      float stretch = ldexpf(1, j);
      Stroke k = piece_of(on / stretch, z, width, LONG, 640 + 37 * (i + 40) + 5 * (j + 40));
      float leaf = fabsf(on / stretch - k.mid) / (.5f * LONG * width);
      if (thick > .48f * lens(leaf))
        continue;
      Size own = size_at(f, k.mid * stretch, middle, nib);
      float a = own.wide - i + .2f * (k.r - .5f), b = own.stretch - j + .2f * (k.r - .5f);
      float grown = smooth(-.38f, -.08f, a) * smooth(1.38f, 1.08f, a) *
                    smooth(-.38f, -.08f, b) * smooth(1.38f, 1.08f, b);
      Dash d = {k.mid * stretch, middle, k.r, leaf, thick, grown, k.n};
      if (grown > 0 && dash_colour(f, &d, stir, c))
        return 1;
    }
  }
  return 0;
}

static V water_at(const Frame *f, float x, float z, const Dab *k) {
  V c;
  Stir stir = stir_at(k->x, k->z);
  if (dash_at(f, x, z, stir, &c))
    return c;
  float dx = k->x - here.eye.x, dz = k->z - here.eye.z, luck = k->r - .5f;
  float az = atan2f(dx, dz), down = atan2f(here.eye.y, hypotf(dx, dz));
  if (down + .25f * luck > here.mirror) {
    c = deep_water(k->mid, k->z, seen_in(k), luck, in_shadow(k->x, k->z)); // a mirror shows none
  } else {
    float slope = .012f + .30f * down, phase = TURN * rnd(k->r * 9999, 1, 603);
    float breath = sinf(fly.T * (1.1f + 1.3f * k->r) + phase);
    float el = down + (.55f * luck + .16f * breath) * slope * lerp(.45f, 1, stir.busy);
    if (k->z > 600) // the ocean has waves, which look up at the sky
      el += .055f + .05f * luck;
    el += stir.shaken * (.02f + .5f * down) * (.24f + .8f * sinf(fly.T * 17 + phase));
    float calm = atan2f(k->calm - here.eye.x, dz);
    c = mirrored(f, k->x, k->z, az, clamp(el, .0005f, .4f), luck, calm);
    c = deeper(c, fminf(down, .3f));
  }
  return mul(c, k->ink);
}

// ---- the land --------------------------------------------------------------------
enum { SUNLIT, FIRST, SHADE = 4 };
static const V tone[][SHADE + 1] = { // in the sun; three for all the rest; in the shade
    [MARSHLAND] = {{1, .66f, .48f}, {.76f, .43f, .51f}, {.66f, .37f, .53f}, {.54f, .30f, .52f},
                   {.42f, .24f, .50f}},
    [WOODLAND] = {{.98f, .56f, .43f}, {.45f, .26f, .48f}, {.40f, .23f, .47f}, {.35f, .20f, .46f},
                  {.27f, .16f, .42f}},
    [BEACH] = {{1, .89f, .73f}, {1, .82f, .68f}, {.98f, .74f, .64f}, {.94f, .64f, .62f},
               {.62f, .42f, .66f}},
    [PAD_DECK] = {{1, .84f, .74f}, {.88f, .64f, .68f}, {.82f, .60f, .70f}, {.70f, .50f, .68f},
                  {.48f, .34f, .62f}}};

static V land_in_sun(Land kind, const Dab *k) {
  float x = k->mid, z = k->z, luck = k->r - .5f, seen = seen_in(k);
  float sx = sinf(here.sun_az), sz = cosf(here.sun_az), step = fmaxf(9, .8f * k->wide);
  if (kind == WOODLAND) { // its edge towards the sun is lit, if it is more than a few trees
    if (!wood_at(x + step * sx, z + step * sz, seen) &&
        wood_at(x - 2 * step * sx, z - 2 * step * sz, seen))
      return tone[kind][SUNLIT];
  } else if (wood_at(x + 25 * sx, z + 25 * sz, seen) || wood_at(x + 70 * sx, z + 70 * sz, seen))
    return tone[kind][SHADE]; // in the long shadow of a wood
  else if (kind == MARSHLAND) { // and so are the banks that fall towards it
    float in = shore_at(x, z, seen), there = shore_at(x + step * sx, z + step * sz, seen);
    if (in - there > .55f * step && in < 1.6f * step)
      return tone[kind][SUNLIT];
  }
  // Seen flat, grass shows its dark side, but not with the sun at our back.
  float dx = x - here.eye.x, dz = z - here.eye.z, far = hypotf(dx, dz) + 1e-3f;
  float dark = (far + dx * sx + dz * sz) / hypotf(far, here.eye.y);
  int t = noise(x / 420, z / 90, 520) + .3f * luck > .5f ? FIRST : FIRST + 1;
  return tone[kind][t + (dark + .3f * luck > .72f)];
}

static V land_colour(Land kind, const Dab *k, int shadow) {
  if (!shadow)
    return land_in_sun(kind, k);
  int t = noise(k->mid / 300, k->z / 70, 521) + .3f * (k->r - .5f) > .5f ? SHADE : SHADE - 1;
  return dimmed(land_in_sun(kind, k), mulv(tone[kind][t], v3(.66f, .56f, .80f)));
}

// Far land goes over into the colour of the thick air, in steps.
static V hazy(V c, float x, float z, float luck) {
  float dx = x - here.eye.x, dz = z - here.eye.z, far = hypotf(dx, dz);
  float air_there = floorf((1 - expf(-far * here.haze / 16000)) / .17f + .5f + .8f * luck) * .17f;
  V there = mix(v3(1, .66f, .50f), v3(.80f, .48f, .66f),
                smooth(.2f, 1.2f, fabsf(atan2f(dx, dz) - here.sun_az)));
  return mix(c, there, clamp(air_there, 0, .85f));
}

// A stroke of the painter who takes over while we rise, in the colours that it has here.
V morning_tone(Land kind, const Ground_stroke *g) {
  float luck = g->r - .5f;
  int shadow = in_shadow(g->x, g->z);
  if (kind == OPEN_WATER)
    return deep_water(g->south, g->east, g->seen, luck, shadow);
  Dab k = {.mid = g->south, .z = g->east, .r = g->r, .wide = g->wide, .reach = g->seen / .8f};
  return hazy(land_colour(kind, &k, shadow), g->south, g->east, luck);
}

// A road is one fine line that no stroke chops, and so is its dam. As we rise they get thinner, and
// then they fade.
Road road_here(float south, float east, float pixel) {
  float left = smooth(24, 21, fly.T) * (here.eye.y < 1300 ? pixel < 11 : smooth(11, 6, pixel));
  float d = left > 0 ? road_at(south, east) : 1e6f;
  return (Road){.line = d < fmaxf(4.5f, .9f * pixel) ? left : 0,
                .dam = d < fmaxf(DAM, 2.5f * pixel) * left};
}

V road_colour(float south, float east) {
  const V c = {1, .78f, .62f};
  return in_shadow(south, east) ? dimmed(c, v3(.42f, .26f, .52f)) : c;
}

static V ground_colour(const Frame *f, V ray, float far) {
  static const Nib on_water = {5.5f, 150, 34}, on_land = {4.2f, 34, 15};
  float x = here.eye.x + ray.x * far, z = here.eye.z + ray.z * far;
  Size fine = size_at(f, x, z, on_land);
  float wide = exp2f(fine.wide), seen = fmaxf(wide, 3.2f * wide * exp2f(fine.stretch));
  float pixel = wide / nib_at(on_land, x, z) / here.unit; // metres, across the rows
  Dab k = land_at(x, z, seen) == OPEN_WATER ? dab_at(f, x, z, on_water, 16, 1.2f, 600)
                                            : dab_at(f, x, z, on_land, 8, .9f, 700);
  Land kind = land_at(x + .4f * k.own, z + .6f * (k.z - z), seen); // edges chopped by the strokes
  Road road = road_here(x, z, pixel);
  if (road.line >= 1)
    return road_colour(x, z);
  if (kind == OPEN_WATER && road.dam) {
    kind = MARSHLAND;
    k = dab_at(f, x, z, on_land, 8, .9f, 700);
  }
  V c = kind == OPEN_WATER ? water_at(f, x, z, &k)
        : mul(hazy(land_colour(kind, &k, in_shadow(k.x, k.z)), k.mid, k.z, k.r - .5f), k.ink);
  return road.line > 0 ? mix(c, road_colour(x, z), road.line) : c;
}

// ---- all of it -------------------------------------------------------------------
// Metres along the ray to the sea, 0 when it passes over its edge.
static float to_sea(V ray) {
  float high = here.eye.y, b = ray.y * (EARTH_RADIUS + high);
  float c = high * (2 * EARTH_RADIUS + high), under = b * b - c;
  return b < 0 && under > 0 ? c / (sqrtf(under) - b) : 0;
}

V morning_colour(const Frame *f, V ray) {
  float far = to_sea(ray);
  return far > 0 ? ground_colour(f, ray, far) : sky_colour(ray);
}
