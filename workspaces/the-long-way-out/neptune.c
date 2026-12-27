// neptune.c: the blue one. Broad belts, a great dark oval, and white cirrus racing over all. Then
// its night: a thin crescent, and a dark globe in a ring of light when it hides the sun.
#include "globe.h"

// ---- the oval -------------------------------------------------------------------
#define OVAL_NORTH (13 * DEGREE) // the latitude of its middle, which lies at longitude 0
#define OVAL_WIDE .29f           // radians, half of its width and of its height
#define OVAL_HIGH .125f

typedef struct { float x, y, r2; } Off; // from its middle, its edge at 1

static float turned_back(float a) { // to between minus half a turn and half a turn
  return a - TURN * floori(a / TURN + .5f);
}

static Off from_oval(float latitude, float longitude, float size) { // size: 1 is its true one
  float x = turned_back(longitude) * cosf(OVAL_NORTH) / (OVAL_WIDE * size),
        y = (latitude - OVAL_NORTH) / (OVAL_HIGH * size);
  return (Off){x, y, x * x + y * y};
}

// ---- strokes --------------------------------------------------------------------
// oval: its size.
static Flow belts(V d, float width, float oval) {
  float latitude = asinf(clamp(d.z, -1, 1)), ring = hypotf(d.x, d.y) + 1e-6f;
  float longitude = atan2f(d.y, d.x);
  V east = v3(-d.y / ring, d.x / ring, 0);
  Flow w = {.latitude = latitude, .along = east, .across = cross(d, east),
            .length = 13, .ragged = 3.2f, .width = width};
  float t = .022f * sinf(3 * longitude + 5 * latitude + .1f * fly.T) +
            .012f * sinf(7 * longitude - 9 * latitude);
  t = latitude + smooth(.05f, .5f, ring) * t; // the pole is calm
  Off p = from_oval(latitude, longitude, oval);
  float y = OVAL_HIGH * oval * p.y; // north of its middle
  if (p.r2 < 1) { // strokes from tip to tip, no rings: it must not look like an eye
    w.oval = 1;
    w.seed = 300;
    t = OVAL_NORTH + y / sqrtf(fmaxf(1 - .8f * p.x * p.x, .05f));
  } else if (p.r2 < 10) { // the bands part round it
    float reach = smooth(10, 2, p.r2);
    t = lerp(t, OVAL_NORTH + y * (1 - reach / p.r2), reach);
  }
  float shrink = fmaxf(cosf(row_middle(&t, width)), .08f);
  w.s = longitude * shrink;
  w.t = t;
  w.around = TURN * shrink;
  return w;
}

// ---- cirrus ---------------------------------------------------------------------
// Rows of long cells run round the ball; in some of them lies one white streak.
typedef struct { float high, cell, thick, speed, missing; int seed; } Cirrus; // radians; a second
static const Cirrus cirrus[3] = {{.085f, 1.25f, .021f, .060f, .30f, 1},
                                 {.050f, .63f, .010f, .080f, .45f, 2},
                                 {.026f, .42f, .0036f, .070f, .35f, 3}}; // hairs, only near by

enum { CLEAR, WHITE, PALE };
typedef struct {
  int tone;
  float off;    // from its middle line, radians north
  float early;  // how far before the edge of night it ends here, radians: its end is round
  float thick;  // radians
  float slit;   // if this is a slit between two threads of its tail, how wide it is; or 0
  float luck;   // 0..1, its own
} Streak;

// units: of the picture in one radian there.
static Streak in_streak(int which, float latitude, float longitude, float units) {
  const Cirrus *c = &cirrus[which];
  const Streak none = {CLEAR, 0, 0, 0, 0, 0};
  float clear = smooth(1.5f, 4, from_oval(latitude, longitude, 1).r2); // none crosses the oval
  if (clear <= 0)
    return none;
  float wave = .016f * sinf(4 * (longitude - .5f * c->speed * fly.T) + c->seed) +
               .006f * sinf(11 * (longitude - .8f * c->speed * fly.T) + 2 * c->seed);
  wave *= smooth(0, .7f, cosf(latitude));
  int row = floori((latitude + wave) / c->high);
  if (fabsf((row + .5f) * c->high) > 84 * DEGREE) // no hooks round the pole
    return none;
  int all = TURN * fmaxf(cosf((row + .5f) * c->high), .12f) / c->cell + .5f;
  float speed = c->speed * (.75f + .5f * rnd(row, c->seed, 610));
  float x = (longitude - speed * fly.T) * all / TURN + rnd(row, c->seed, 611);
  int n = floori(x), key = ((n % all) + all) % all;
  // they come in herds
  float herd = noise((key + .5f) * 7.f / all + 3, row * c->high * 5 + 20, 612 + c->seed);
  if (rnd(row, key, 613 + c->seed) < c->missing || herd < .52f)
    return none;
  float half = .5f * (.35f + .62f * rnd(row, key, 614 + c->seed)); // of the cell
  float along = (x - n - .5f) / half;
  if (fabsf(along) >= 1)
    return none;
  float middle = .5f + .5f * (rnd(row, key, 615 + c->seed) - .5f);
  float mid = longitude + (n + .5f - x) * TURN / all; // no short ends are left beside the oval
  clear = fminf(clear, smooth(1.5f, 4, from_oval((row + middle) * c->high, mid, 1).r2));
  float across = ((latitude + wave) / c->high - row - middle) * c->high;
  float body = clear * c->thick * (.6f + .8f * rnd(row, key, 616 + c->seed));
  body *= smooth(.7f, 1.6f, c->thick * units); // they grow out of nothing as we come nearer
  // blunt in front, thin behind
  body *= along > 0 ? sqrtf(1 - powf(along, 6)) : powf(1 + along, .45f);
  float y = across / fmaxf(body, 1e-6f) + .5f; // 0..1 through it, 1 is north
  if (y < 0 || y > 1)
    return none;
  // near by its tail is torn into three threads, which end one after the other
  int thread = fminf(y * 3, 2);
  float torn = smooth(12, 26, c->thick * units), end = -1 + .7f * rnd(thread, key + 40 * row, 617);
  float full = 1.3f * sqrtf(clamp((along - end) / (.3f - end), 0, 1)); // how much of its room
  full = lerp(1, fminf(full, 1), torn);
  float slit = fabsf(y * 3 - thread - .5f) > .5f * full ? (1 - full) * body / 3 : 0;
  y -= .5f;
  float early = .05f * (rnd(row, key, 617 + c->seed) - .4f) + 1.8f * body * y * y;
  return (Streak){y < -.16f ? PALE : WHITE, y * body, early, body, slit, rnd(row, key, 620)};
}

#define TOO_THIN 1.4f // units of the picture: a thinner line falls into dots

// The bright cloud that rides below the oval, three strokes that trail to one side.
static int in_companion(float latitude, float longitude, float units) {
  static const struct { float x, y, half, thick; } bar[3] = {
      {.02f, -1.30f, .74f, .20f}, {.42f, -1.62f, .62f, .15f}, {-.40f, -1.60f, .30f, .11f}};
  Off p = from_oval(latitude, longitude, 1);
  for (int i = 0; i < 3; i++) {
    float along = (p.x - bar[i].x) / bar[i].half, off = p.y - bar[i].y - .16f * p.x * p.x;
    if (fabsf(along) > 1)
      continue;
    float thick = bar[i].thick * smooth(30, 110, units) * powf(1 - along * along, .4f);
    if (fabsf(off) < thick && 2 * thick * OVAL_HIGH * units > TOO_THIN)
      return off < -.3f * bar[i].thick ? PALE : WHITE;
  }
  return CLEAR;
}

// ---- colours --------------------------------------------------------------------
#define ULTRAMARINE {.13f, .27f, .84f}
#define DEEP {.08f, .16f, .60f}
#define AZURE {.20f, .47f, .95f}

static V belt_colour(const Flow *w, const Stroke *k) {
  static const struct { float north; V colour[2]; } bands[] = { // degrees
      {90, {{.16f, .58f, .84f}, AZURE}},
      {58, {AZURE, ULTRAMARINE}},
      {38, {ULTRAMARINE, {.10f, .21f, .72f}}},
      {17, {{.16f, .37f, .91f}, AZURE}},
      {3, {ULTRAMARINE, {.16f, .37f, .91f}}},
      {-27, {DEEP, {.10f, .21f, .72f}}},
      {-48, {ULTRAMARINE, DEEP}},
      {-66, {DEEP, {.07f, .13f, .50f}}},
  };
  if (w->oval)
    return k->r < .6f ? v3(.055f, .10f, .42f) : v3(.065f, .125f, .49f);
  float turn = k->mid / w->around * TURN;
  float at = k->t / DEGREE + 9 * (ring_noise(turn, k->row * 2.1f, 2, 76) - .5f) + 4 * (k->r - .5f);
  int i = COUNT(bands) - 1;
  while (i > 0 && at > bands[i].north)
    i--;
  return bands[i].colour[ring_noise(turn, k->row * 1.9f, 2.4f, 77) + .3f * (k->r - .5f) > .60f];
}

static const V CLOUD = {.95f, .97f, 1}, CLOUD_PALE = {.74f, .84f, 1}, SHADOW = {.06f, .11f, .47f};

// Towards the night in steps: deeper blue, indigo, violet, and the night itself.
enum { NIGHT, VIOLET, DUSK, EVENING, DAY };
static const float dawn[DAY] = {0, .075f, .17f, .30f}; // sine of the sun's height where each ends

static int step_of(float light) {
  int step = 0;
  while (step < DAY && light > dawn[step])
    step++;
  return step;
}

static V evening(V c, int step) {
  switch (step) {
  case VIOLET: return add(mul(mulv(c, v3(.62f, .34f, .52f)), .62f), v3(.17f, .035f, .20f));
  case DUSK: return add(mul(mulv(c, v3(.8f, .5f, .75f)), .72f), v3(.13f, .02f, .16f));
  case EVENING: return add(mulv(c, v3(.72f, .70f, .84f)), v3(.045f, 0, .03f));
  }
  return c;
}

// ---- the ball -------------------------------------------------------------------
static Globe blue; // z is its axis, the oval stands over x. Set by neptune_scene()

// The width that strokes should have there. On a small ball they are finer; then they grow with it.
static float wide_at(float units) {
  return fminf(lerp(10, 25, smooth(90, 480, units)) / units, .35f);
}

// A place on the middle line of a row, so far along it. back: 0 leaves it where w is.
static V on_row(const Flow *w, const Stroke *k, float far, float back) {
  float latitude = w->latitude + back * (k->t - w->t), ring = cosf(latitude);
  float turn = (w->s + back * far) / w->around * TURN;
  return v3(ring * cosf(turn), ring * sinf(turn), sinf(latitude));
}

#define REACH .16f // radians: how far the longest strokes reach over the edge of a tone

// Its night is ultramarine: the belts go on round the ball in close dark tones, darkest just behind
// the edge of day and in the middle, and lighter where we look through much air, at the outer edge.
static V by_night(const Flow *w, const Stroke *k, V c, float back) {
  V night = mad(v3(.035f, .065f, .24f), c, .17f);
  if (w->oval)
    night = mul(night, .64f);
  float slope = dot(w->along, blue.eye);
  for (int i = 0; i < 2; i++) {
    float far = globe_end(k, w->t, w->width, REACH, w->seed + 5 + i, slope);
    if (globe_facing(&blue, on_row(w, k, far, back)) < (i ? .46f : .22f))
      return mulv(night, i ? v3(1.25f, 1.28f, 1.16f) : v3(1.6f, 1.6f, 1.35f));
  }
  float far = globe_end(k, w->t, w->width, REACH, w->seed + 4, dot(w->along, blue.sun));
  return dot(on_row(w, k, far, back), blue.sun) > -.2f ? mul(night, .84f) : night;
}

static V one_stroke(float units, const Flow *w, const Stroke *k) {
  float back = smooth(60, 400, units); // a small ball has a plain edge
  V c = belt_colour(w, k);
  int step = 0;
  if (cosf(k->t) < .8f * w->width) // the one on the pole is a round spot without a seam
    step = step_of(k->t > 0 ? blue.sun.z : -blue.sun.z);
  else {
    float slope = dot(w->along, blue.sun);
    for (; step < DAY; step++) {
      float far = globe_end(k, w->t, w->width, REACH, w->seed + step, slope);
      if (dot(on_row(w, k, far, back), blue.sun) < dawn[step])
        break;
    }
  }
  return mul(step == NIGHT ? by_night(w, k, c, back) : evening(c, step), k->ink);
}

typedef struct {
  float latitude, longitude, light; // light: how high the sun stands, as a sine
  float units;                      // of the picture in one radian
  V d, east, north;
} Place;

static Place place_at(V d, float units) {
  float ring = hypotf(d.x, d.y) + 1e-6f;
  V east = v3(-d.y / ring, d.x / ring, 0);
  return (Place){asinf(clamp(d.z, -1, 1)), atan2f(d.y, d.x), dot(d, blue.sun), units, d, east,
                 cross(d, east)};
}

// How many units of the picture one radian has across a streak: fewer towards the edge of the ball.
// It is measured on the middle line of the streak, so that none is cut along its length.
static float units_across(const Place *p, const Streak *w) {
  V d = mad(p->d, p->north, -w->off), ray = norm(sub(d, blue.eye));
  return p->units * fabsf(dot(d, ray)) / fmaxf(len(cross(p->east, ray)), .13f);
}

static int is_seen(const Streak *w, float units) {
  return w->tone && w->thick * units > TOO_THIN && w->slit * units < 2 * TOO_THIN;
}

static Streak cloud_at(const Place *p) {
  for (int i = 0; i < 3; i++) {
    Streak w = in_streak(i, p->latitude, p->longitude, p->units);
    if (is_seen(&w, units_across(p, &w)))
      return w;
  }
  return (Streak){in_companion(p->latitude, p->longitude, p->units), 0, 0, 0, 0, 1};
}

// White clouds over the belts. Towards the night each turns rose and violet by itself. A few high
// ones still catch light beyond the edge of day and near the ring of light; all others go on as
// pale strokes on the dark.
static int under_cloud(const Place *p, V *c) {
  static const V by_night[2] = {{.105f, .195f, .47f}, {.085f, .160f, .42f}};
  Streak w = cloud_at(p);
  if (!w.tone)
    return 0;
  V middle = mad(p->d, p->north, -w.off); // on its middle line
  float light = dot(middle, blue.sun) - w.early * fabsf(dot(p->east, blue.sun));
  float air = globe_facing(&blue, middle) + w.early - .7f * w.luck; // low: we look through much
  int high = w.luck < .4f && (light > -.2f || (light > -.5f && air < .26f));
  *c = w.tone == WHITE ? CLOUD : CLOUD_PALE;
  if (light < 0 && !high)
    *c = by_night[w.tone == PALE];
  else if (light < .22f)
    *c = mulv(*c, light < -.12f   ? v3(.36f, .38f, .76f)
                  : light < 0     ? v3(.50f, .38f, .72f)
                  : light < .10f ? v3(.72f, .50f, .84f)
                                  : v3(.94f, .80f, .95f));
  return 1;
}

static V with_shadow(V c, const Place *p) { // of a cloud; it falls away from the sun
  if (p->light < .08f)
    return c;
  float far = .013f / fmaxf(p->light, .25f), up = far * dot(p->north, blue.sun) + .006f;
  float ring = fmaxf(hypotf(p->d.x, p->d.y), .1f), latitude = p->latitude + up;
  float longitude = p->longitude + far * dot(p->east, blue.sun) / ring;
  Streak w = in_streak(0, latitude, longitude, p->units);
  float units = units_across(p, &w);
  int dark = is_seen(&w, units) || in_companion(latitude, longitude, p->units);
  return dark && fabsf(up) * units > TOO_THIN ? evening(SHADOW, step_of(p->light)) : c;
}

V paint_deep(const Frame *f, Spot *s) {
  s->glow = 1;
  V ray = norm(sub(s->p, f->cam.o)), d = globe_hit(&blue, f, ray), sum = {0, 0, 0};
  float units = globe_units(&blue, d), left = 1;
  Place here = place_at(d, units);
  V cloud;
  if (under_cloud(&here, &cloud))
    return even(f, s, cloud);
  float oval = smooth(5, 25, units) + 1e-3f; // on a ball of some pixels it would be a speck
  int set = floori(log2f(wide_at(units)) + .95f);
  for (int i = 0; i < 3 && left > .01f; i++, set--) {
    float width = ldexpf(1.41421f, set);
    Flow w = belts(d, width, oval);
    Stroke k = stroke_of(w.s, w.t, width, w.length, w.around, w.ragged, w.seed);
    float turn = k.mid / w.around * TURN, share = 1;
    V middle = v3(cosf(k.t) * cosf(turn), cosf(k.t) * sinf(turn), sinf(k.t));
    if (i < 2)
      share = globe_cover(wide_at(globe_units(&blue, middle)), set, k.r);
    if (share <= 0)
      continue;
    sum = mad(sum, one_stroke(units, &w, &k), left * share);
    left *= 1 - share;
  }
  return even(f, s, with_shadow(sum, &here));
}

// ---- against the sun ------------------------------------------------------------
// The edge that we see, as a circle, laid out from the pole of the ball. Not from the sun: that
// passes so close behind the middle that the way to it swings right round within a few pictures.
typedef struct {
  V middle, x, y;      // of the circle, in radii, and its two half axes; y is the side of the pole
  float hidden, half;  // how far the sun is behind the middle, radians; the half width of the ball
  float sun_x, sun_y;  // how far it stands to the side, as sines: nothing when behind the middle
} Edge;

static Edge edge_of_ball(void) {
  float far = len(blue.eye), r = sqrtf(1 - 1 / (far * far));
  V to = mul(blue.eye, 1 / far), y = norm(mad(v3(0, 0, 1), to, -to.z)), x = cross(y, to);
  float sun_x = dot(blue.sun, x), sun_y = dot(blue.sun, y);
  float hidden = atan2f(hypotf(sun_x, sun_y), -dot(blue.sun, to));
  return (Edge){mul(to, 1 / far), mul(x, r), mul(y, r), hidden, asinf(1 / far), sun_x, sun_y};
}

// The air there. It still glows where the sun stands not too far below; so it does all round when
// the sun has gone behind. glow: how much of it still lies in the light, 0 to 1. burn: the nearer
// the sun itself stands behind that place of the edge, the more, up to 1.
typedef struct { float glow, burn; } Air;

static Air air_at(const Edge *e, float turn) {
  float aside = cosf(turn) * e->sun_x + sinf(turn) * e->sun_y; // of the sun, towards this place
  float high = aside * cosf(e->half) - cosf(e->hidden) * sinf(e->half);
  aside *= e->hidden / fmaxf(sinf(e->hidden), 1e-6f); // an angle now
  float apart = e->half * e->half + e->hidden * e->hidden - 2 * e->half * aside;
  return (Air){smooth(-2.3f * e->half, 0, asinf(clamp(high, -1, 1))),
               expf(-sqrtf(fmaxf(apart, 0)) / (.30f * e->half))};
}

// Violet haze, over it blue air, and on the edge the light itself, each in short strokes round the
// ball: thick and thin, as air is. The strokes lie still, only their light wanders with the sun.
static void ring_of_light(Frame *f) {
  enum { LAYERS = 3, PENS = 26, STEPS = 18 };
  static const struct { float least, glow, burn; } wide[LAYERS] = { // units of the picture
      {3, 7.5f, 13}, {2.2f, 4.3f, 9}, {0, 4.2f, 6.5f}};
  static const V tone[LAYERS][3] = { // where the air is dark, bright, and burns
      {{.17f, .12f, .40f}, {.36f, .27f, .68f}, {.62f, .42f, .80f}},
      {{.30f, .38f, .78f}, {.52f, .73f, 1}, {.74f, .86f, 1}},
      {{.66f, .82f, 1}, {1, .90f, .90f}, {1, .97f, .94f}}};
  Edge e = edge_of_ball();
  float seen_from = smooth(62 * DEGREE, 40 * DEGREE, e.hidden) * smooth(5, 40, e.half * blue.lens);
  if (seen_from <= 0) // only when we look back, and not from very far
    return;
  seen_from *= lerp(.7f, 1, smooth(120, 420, e.half * blue.lens));
  for (int i = 0; i < LAYERS * PENS; i++) {
    int layer = i / PENS;
    float from = (i % PENS + .5f * rnd(i, 0, 605)) * TURN / PENS;
    float way = (1.35f + .6f * rnd(i, 1, 605)) * TURN / PENS;
    Air air = air_at(&e, from + way / 2);
    V c = mix(tone[layer][0], tone[layer][1], smooth(.38f, .52f, air.glow)), was = {0, 0, 0};
    c = mix(c, tone[layer][2], smooth(.16f, .28f, air.burn));
    for (int k = 0; k <= STEPS; k++) {
      float share = (float)k / STEPS, turn = from + way * share;
      air = air_at(&e, turn);
      float ends = sqrtf(fmaxf(1 - powf(fabsf(2 * share - 1), layer ? 4 : 2), 0)); // round
      float press = (.75f + .5f * rnd(i, 2, 605)) * (.55f + .9f * noise(turn * 5 + 40, layer, 606));
      float units = press * (wide[layer].least + wide[layer].glow * air.glow);
      units += lerp(1, press, .3f) * wide[layer].burn * air.burn; // it swells round the sun
      units *= ends * seen_from;
      V d = add(mul(e.x, cosf(turn)), mul(e.y, sinf(turn)));
      float out = .5f * units / globe_units(&blue, add(e.middle, d)); // its inner side on the edge
      V p = mad(blue.at, globe_world(&blue, mad(e.middle, d, 1 + out)), blue.r);
      if (k && units > .6f)
        globe_pen(f, &blue, was, p, 0, units, c);
      was = p;
    }
  }
}

// Hair-thin rings, which catch the light when we look back; four thick places in the outer one.
// Where they pass through its shadow there is nothing to see.
static void hair_rings(Frame *f) {
  enum { STEPS = 720 };
  static const float radius[3] = {1.70f, 2.15f, 2.54f}, pen[3] = {1.1f, 1.3f, 1.5f};
  static const float arcs[4] = {.31f, .335f, .37f, .41f}; // in turns
  Edge e = edge_of_ball();
  float light = smooth(75 * DEGREE, 25 * DEGREE, e.hidden) * smooth(10, 90, e.half * blue.lens);
  if (light <= 0)
    return;
  V c = mix(v3(.10f, .07f, .23f), v3(.42f, .42f, .80f), light);
  for (int i = 0; i < 3; i++) {
    V was = {0, 0, 0};
    for (int k = 0; k <= STEPS; k++) {
      float round = (float)k / STEPS;
      V d = v3(radius[i] * cosf(round * TURN), radius[i] * sinf(round * TURN), 0);
      V p = mad(blue.at, globe_world(&blue, d), blue.r);
      float wide = pen[i] * (.75f + .5f * noise(round * 20, i, 607)), ahead = dot(d, blue.sun);
      for (int a = 0; a < 4 && i == 2; a++)
        wide += 2 * smooth(.010f, .005f, fabsf(round - arcs[a]));
      if (ahead < 0) // the pen lifts where the shadow begins
        wide *= smooth(1, 1.12f, len(mad(d, blue.sun, -ahead)));
      if (k && wide > .6f)
        globe_pen(f, &blue, was, p, 0, wide, c);
      was = p;
    }
  }
}

// ---- the flight past it ---------------------------------------------------------
void neptune_scene(Frame *f) {
  V at;
  float r;
  if (!world_place(f, W_NEPTUNE, &at, &r))
    return;
  V pole = world_pole(W_NEPTUNE), to = space_dir(180, 20); // the way we come
  V oval = norm(mad(to, pole, -dot(to, pole)));
  blue = globe_of(f, at, r, oval, cross(oval, pole), pole);
  if (seen(f, at, r))
    globe_mesh(f, &blue, (Part){.mat = DEEP_BLUE});
}

void neptune_over(Frame *f) {
  V at;
  float r;
  if (!world_place(f, W_NEPTUNE, &at, &r))
    return;
  hair_rings(f);
  ring_of_light(f);
}
