// jupiter.c: Jupiter, from a disc beside the golden record to a world that fills the picture: belts
// that flow against each other, eddies that tear them, the Red Spot, three moons and the night.
#include "jupiter.h"

// ---- shared with Io -------------------------------------------------------------
V own_place(float latitude, float longitude) {
  return v3(cosf(latitude) * cosf(longitude), cosf(latitude) * sinf(longitude), sinf(latitude));
}

V own_way(const Ball *b, V way) {
  return v3(dot(way, b->noon), dot(way, b->dusk), dot(way, b->north));
}

float zoom_on(const Frame *f, const Ball *b) {
  return b->r * f->cam.f / (len(sub(b->at, f->cam.o)) - b->r) / (f->cam.cy / 360);
}

Hit hit_on(const Frame *f, const Spot *s, const Ball *b) {
  V ray = norm(sub(s->p, f->cam.o)), to = sub(b->at, f->cam.o);
  V past = mad(mul(to, -1), ray, dot(to, ray)); // from its middle to where the ray passes nearest
  V n = norm(mad(past, ray, -sqrtf(fmaxf(b->r * b->r - dot(past, past), 0))));
  return (Hit){v3(dot(n, b->noon), dot(n, b->dusk), dot(n, b->north)),
               (b->r - len(past)) / len(to) * f->cam.f / (f->cam.cy / 540)};
}

Stroke stroke_on(const Flow *w) {
  return stroke_of(w->s, w->t, w->width, w->length, w->around, w->ragged, w->seed);
}

int is_drawn(const Flow *w, const Stroke *k, float grown, float most) {
  float turn = rnd(k->n, k->row, 75), done = (1.4f * grown * most - turn) / (.4f * most + 1e-6f);
  if (turn > most || done <= 0)
    return 0;
  float along = (w->s + k->round - k->mid) / (w->length * w->width); // -.5 to .5
  return done >= 1 || along < lerp(-.8f, .8f, done);
}

// It changes slowly along the row, so that no piece of it comes loose, and ends grow and shrink
// while the strokes slide by.
float reach_of(const Flow *w, const Stroke *k) {
  float turn = w->around > 0 ? w->s / w->around * TURN : 0;
  float bumps = w->around / TURN / (2.5f * w->length * w->width);
  return 2.4f * w->ragged * w->width * (ring_noise(turn, k->row * 3.3f, bumps, 74) - .5f);
}

// Where a row passes from one tone to the next is its own luck: neighbours reach out together, and
// now and then a single one far beyond them.
int tone_at(float light, const Stroke *k) {
  static const float ends[NIGHT] = {.36f, .20f, .08f, -.05f}; // of all tones but the last
  int tone = DAY;
  float group = .26f * (noise(k->row * .29f, 5.5f, 77) - .5f);
  for (int i = 0; i < NIGHT; i++) {
    float own = rnd(k->row, i, 78) - .5f;
    if (light < ends[i] + group + .08f * own + .8f * own * own * own)
      tone = i + 1;
  }
  return tone;
}

static float brightness(V c) { return .3f * c.x + .59f * c.y + .11f * c.z; }

V paint_flat(const Frame *f, Spot *s) {
  static const V flats[N_FLATS] = {
      [FIRE] = {1, .62f, .14f},       [WHITE] = {1, .98f, .92f},      [ICE] = {.70f, .84f, 1},
      [VIOLET] = {.50f, .44f, .90f},  [DEEP] = {.27f, .20f, .58f},    [EUROPA] = {1, .95f, .84f},
      [GANYMEDE] = {.90f, .78f, .76f}, [CALLISTO] = {.80f, .64f, .74f}, [ROSE] = {.80f, .34f, .46f},
      [EMBER] = {.94f, .42f, .16f}};
  s->glow = 1;
  return even(f, s, flats[(s->id >> 4) % N_FLATS]);
}

// ---- the belts ------------------------------------------------------------------
#define CREAM {1, .94f, .80f}
#define BUTTER {1, .84f, .56f}
#define ORANGE {.96f, .58f, .28f}
#define RUST {.80f, .34f, .20f}
#define BRICK {.64f, .20f, .20f}
#define ROSE {.95f, .65f, .58f}
#define LILAC {.62f, .62f, .88f}

typedef struct {
  float north;   // degrees: from here down to the next one
  float speed;   // degrees of longitude a second, to the east
  float ragged;  // degrees: how far strokes of its northern edge stray
  V colour[4];   // most of it; long runs; short runs; single strokes
} Belt;

static const Belt belts[] = {
    {91, .4f, 0, {{.44f, .36f, .60f}, {.52f, .44f, .68f}, {.36f, .28f, .54f}, {.66f, .54f, .72f}}},
    {74, .6f, 4, {{.60f, .40f, .54f}, {.70f, .48f, .56f}, {.50f, .33f, .52f}, {.82f, .60f, .62f}}},
    {63, -.4f, 4, {{.80f, .52f, .50f}, {.90f, .64f, .54f}, {.70f, .42f, .48f}, {.98f, .78f, .64f}}},
    {54, -.5f, 4, {{.90f, .64f, .46f}, {.84f, .54f, .42f}, {.97f, .78f, .60f}, ROSE}},
    {47, .8f, 2, {CREAM, {1, .88f, .70f}, BUTTER, ROSE}},
    {42, -.7f, 2, {{.93f, .62f, .38f}, {.86f, .48f, .32f}, BUTTER, RUST}},
    {36.5f, .7f, 2, {CREAM, {1, .88f, .68f}, {.98f, .78f, .62f}, BUTTER}},
    {30, -1.3f, 2, {{.90f, .48f, .23f}, RUST, ORANGE, BUTTER}},
    {24, .6f, 1.6f, {CREAM, BUTTER, {1, .97f, .88f}, ORANGE}},
    {18, -1.7f, 2, {{.72f, .27f, .18f}, {.86f, .39f, .19f}, {.56f, .16f, .20f}, ORANGE}},
    {7, 2.6f, 2.6f, {CREAM, BUTTER, {1, .97f, .88f}, {1, .76f, .46f}}},
    {0, 3, 1.5f, {BUTTER, CREAM, {1, .76f, .44f}, {1, .97f, .88f}}},
    {-7, -.8f, 2.6f, {{.93f, .50f, .23f}, ORANGE, RUST, BUTTER}},
    {-14, -2.2f, 2.6f, {{.78f, .32f, .18f}, {.88f, .43f, .21f}, {.66f, .22f, .19f}, BUTTER}},
    {-19.5f, .7f, 1.8f, {CREAM, BUTTER, {1, .97f, .88f}, ROSE}},
    {-27, 1.8f, 1, {RUST, {.90f, .47f, .25f}, BRICK, ORANGE}},
    {-30, -.7f, 1.4f, {{1, .88f, .68f}, CREAM, ROSE, BUTTER}},
    {-37, .9f, 2, {{.92f, .58f, .40f}, {.84f, .48f, .38f}, ROSE, BUTTER}},
    {-43, -.6f, 2, {{.98f, .80f, .66f}, ROSE, CREAM, {.88f, .56f, .50f}}},
    {-50, .5f, 2, {{.84f, .50f, .46f}, {.74f, .42f, .48f}, ROSE, {.94f, .72f, .60f}}},
    {-60, -.4f, 4,
     {{.58f, .38f, .56f}, {.68f, .44f, .56f}, {.50f, .32f, .54f}, {.78f, .52f, .58f}}},
};

static int belt_at(float latitude) { // radians
  int i = COUNT(belts) - 1;
  while (i > 0 && latitude > DEG(belts[i].north))
    i--;
  return i;
}

// ---- this moment ----------------------------------------------------------------
#define T_CHART 77.f // the moment for which the places of eddies and moons are told
enum { RED_SPOT = 1, PEARL }; // seeds, too
enum { MOST_CURLS = 72, MOST_OVALS = 40 };
typedef struct { float l, t, shrink, near, wind; } Curl; // near: 1 / size squared
#define CURL_LONG 1.8f // so many times longer than high: torn waves, not wheels
typedef struct {
  int kind, seed;
  float l, t, shrink;
  float wide, high;   // half its size, radians
  float spin;         // how far it has turned
  float reach;        // how far off the streams part round it, in its own size, squared
} Oval;
static struct {
  float time;         // seconds, for what flows
  float middle, thin; // 0..1: how many of the finer strokes have come
  V sun;              // in the ball's own directions, as `shade`
  V shade[2];         // moons that throw their round shadows, and their size, in radii of Jupiter
  float shade_r[2];
  float turn;         // of the ball, radians
  float wind;         // 0..1: how far the eddies have wound themselves up
  float aurora;       // 0..1: how bright it is
  float flash[7];     // 0..1: how bright each lightning is
  int n_curls, n_ovals;
  Curl curl[MOST_CURLS];
  Oval oval[MOST_OVALS];
} sky;

// ---- where the strokes run ------------------------------------------------------
static float bump(float x) { return 1 / (1 + x * x * x * x); }
static float round_off(float a) { return a - TURN * floori(a / TURN + .5f); } // -half a turn..half

// Waves on the edges of the belts; their crests lean over. Each has its height in degrees, the
// latitude it belongs to and how far it reaches, how many go round, and how fast it runs.
static float waves(float latitude, float longitude) {
  float a = latitude / DEGREE, l = longitude, t = DEG(sky.time);
  return DEGREE * (1.5f * bump((a - 6) / 5) * sinf(12 * (l - 1.6f * t) + .22f * (a - 6)) +
                   1.0f * bump((a - 26) / 6) * sinf(9 * (l + t) - .2f * (a - 26) + 2) +
                   1.2f * bump((a + 13.5f) / 4) * sinf(10 * (l + 1.4f * t) + .25f * a) +
                   1.1f * bump((a + 9) / 5) * sinf(14 * (l + .8f * t) - .2f * (a + 9) + 1) +
                   .8f * bump((a + 29) / 5) * sinf(11 * (l - 1.2f * t) + 4) +
                   1.2f * bump((a + 46) / 9) * sinf(7 * (l + .2f * t) + 1) +
                   1.2f * bump((a - 46) / 9) * sinf(8 * (l - .2f * t) + 3) +
                   1.8f * bump((a - 66) / 10) * sinf(5 * l + .3f * a));
}

typedef struct { // a place in the pattern of the clouds
  float l, t;    // longitude and latitude there
  int oval;      // which one it lies in, from 1 on; 0 for none
  float x, y, in; // in an oval: from its middle, 1 at its edge
  float wound;    // how far eddies have turned the rows here, radians
} Place;

static Place place_of(float latitude, float longitude) {
  Place p = {longitude, latitude, 0, 0, 0, 0, 0};
  for (int i = 0; i < sky.n_ovals; i++) {
    const Oval *w = &sky.oval[i];
    float y = (latitude - w->t) / w->high;
    if (y * y > w->reach)
      continue;
    float x = round_off(longitude - w->l) * w->shrink / w->wide, r2 = x * x + y * y;
    if (r2 > w->reach)
      continue;
    if (r2 < 1)
      return (Place){longitude, latitude, i + 1, x, y, sqrtf(r2), 0};
    // as round a cylinder, and nothing any more far off
    float share = smooth(w->reach, 1 + .1f * w->reach, r2), part = share / r2;
    p.t = lerp(p.t, w->t + w->high * y * (1 - part), share);
    p.l += w->wide * x * part / w->shrink;
  }
  for (int i = 0; i < sky.n_curls; i++) {
    const Curl *w = &sky.curl[i];
    float y = p.t - w->t;
    if (y * y * w->near > 16)
      continue;
    float x = round_off(p.l - w->l) * w->shrink / CURL_LONG, r2 = (x * x + y * y) * w->near;
    if (r2 > 16)
      continue;
    float turn = w->wind / ((1 + r2) * (1 + r2)) * smooth(16, 6, r2);
    float c = cosf(turn), s = sinf(turn);
    p.t = w->t + y * c + x * s;
    p.l += (x * c - y * s - x) * CURL_LONG / w->shrink;
    p.wound += fabsf(turn);
  }
  p.t += waves(p.t, p.l);
  // the rows are not all alike: some are twice as wide as others, and they swell and thin out
  p.t += .0050f * sinf(57 * p.t + 2 * sinf(2 * p.l)) + .0017f * sinf(131 * p.t + 2 * sinf(3 * p.l));
  return p;
}

enum { BROAD, MIDDLE, THIN };
static const float nib[] = {.0442f, .0221f, .01105f}; // radians

static Flow in_oval(const Place *p, int level) {
  const Oval *o = &sky.oval[p->oval - 1];
  float rows = o->kind == RED_SPOT ? 5.2f : 3.2f;
  float width = level == BROAD ? nib[BROAD] : o->high / rows;
  int arms = o->kind == RED_SPOT && level ? 4 : 1;
  float stretch = (o->wide / o->high + 1) / 2;
  float round = (atan2f(p->y, p->x) - o->spin) / TURN;
  round -= floori(round);
  // The spiral: for every round so many rows further in as it has arms.
  float t = p->in * o->high + width * arms * round;
  float left = row_middle(&t, width) / width - arms * round; // rows from here to the middle
  return (Flow){.s = -TURN / 2 / arms * width * stretch * left * fabsf(left),
                .t = t,
                .around = -arms,
                .length = o->kind == RED_SPOT ? 10 : 5,
                .ragged = 1.5f,
                .seed = 100 * o->kind + 37 * o->seed + 11 * level,
                .oval = o->kind,
                .in = p->in,
                .round = round,
                .width = width};
}

static Flow flow_at(const Place *p, int level) {
  if (p->oval)
    return in_oval(p, level);
  float width = nib[level], t = p->t, middle = row_middle(&t, width);
  float shrink = fmaxf(cosf(middle), .08f);
  return (Flow){.s = (p->l - DEG(belts[belt_at(middle)].speed) * sky.time) * shrink,
                .t = t,
                .around = TURN * shrink,
                .length = level == THIN ? 20 : 14,
                .ragged = 2.7f,
                .seed = level * 7,
                .width = width};
}

// ---- colours --------------------------------------------------------------------
static V oval_colour(const Flow *w) {
  static const V reds[3] = {{.96f, .53f, .36f}, {.87f, .37f, .25f}, {.76f, .27f, .22f}};
  float arm = w->round + 1.25f * w->in;
  arm -= floori(arm);
  if (w->oval == RED_SPOT)
    return w->in > .84f ? (V)CREAM : reds[arm < .40f ? 0 : arm < .74f ? 1 : 2];
  return arm > .72f ? (V){1, .91f, .76f} : (V){1, .98f, .92f};
}

// Blue-grey streams run along the dark belt's southern edge; the eddies there draw them out.
static int in_festoon(float longitude, float latitude, float r) {
  float a = latitude / DEGREE + 1.1f * (r - .5f);
  return a > 4.6f && a < 7.4f && ring_noise(longitude, 3, 2.6f, 66) + .16f * (r - .5f) > .50f;
}

static V colour_of(const Flow *w, const Stroke *k, int level) {
  if (w->oval)
    return oval_colour(w);
  float shrink = w->around / TURN, latitude = k->t;
  float longitude = k->mid / shrink; // a stroke has one colour from end to end
  if (in_festoon(longitude, latitude, k->r))
    return level == THIN || k->r < .3f ? (V){.78f, .76f, .94f}
           : k->r < .75f              ? (V)LILAC
                                      : (V){.50f, .50f, .80f};
  // The edges stray in wide waves and stroke by stroke.
  int i = belt_at(latitude);
  int near = i + 1 < COUNT(belts) && latitude - DEG(belts[i + 1].north) <
                                         DEG(belts[i].north) - latitude ? i + 1 : i;
  float stray = ring_noise(longitude, latitude * 9, 4, 62) - .5f + .5f * (k->r - .5f);
  i = belt_at(latitude + DEG(belts[near].ragged) * 2 * stray);
  const Belt *belt = &belts[i];
  float runs = ring_noise(longitude, k->row * 2.3f, 3.2f, 63) + .25f * (k->r - .5f);
  if (level == THIN)
    return belt->colour[k->r < .3f ? 3 : k->r < .65f ? 1 : 2];
  if (rnd(k->n, k->row, 64) < .07f)
    return belt->colour[3];
  return belt->colour[runs > .60f ? 1 : runs < .30f ? 2 : 0];
}

// ---- day and night --------------------------------------------------------------
typedef struct { V d; float latitude, longitude; Place p; } Here;
typedef struct { V along, across; } Way; // directions on the ball; across: to the next row

// The rows of the pattern run every way: how fast it changes to the east and to the north tells.
static Way way_at(const Here *h, int oval) {
  const float e = .004f;
  float ring = hypotf(h->d.x, h->d.y) + 1e-6f;
  V east = v3(-h->d.y / ring, h->d.x / ring, 0), north = cross(h->d, east);
  if (oval)
    return (Way){east, {0, 0, 0}};
  float te = (place_of(h->latitude, h->longitude + e / fmaxf(ring, .05f)).t - h->p.t) / e,
        tn = (place_of(h->latitude + e, h->longitude).t - h->p.t) / e;
  float steep = te * te + tn * tn + 1e-4f, unit = 1 / sqrtf(steep);
  return (Way){add(mul(east, tn * unit), mul(north, -te * unit)),
               add(mul(east, te / steep), mul(north, tn / steep))};
}

// The height of the sun over a stroke, as a sine: over its middle line, further out on its way.
static float light_on(const Here *h, const Flow *w, const Stroke *k) {
  float light = dot(h->d, sky.sun);
  if (light > .75f || light < -.60f) // far from every edge between two tones
    return light;
  Way way = way_at(h, w->oval);
  // The lit end of a stroke is the round one: its sides reach the night first.
  float shift = (dot(way.along, sky.sun) > 0 ? -1 : 1) * k->round;
  if (!w->oval)
    shift += reach_of(w, k);
  return dot(norm(add(mad(h->d, way.across, k->t - w->t), mul(way.along, shift))), sky.sun);
}

// The night: four close tones of wine and umber, so that the belts go on round the ball. It is
// darkest just behind the edge of day; further out the moons shine on it.
static V by_night(V c, int moonlit) {
  static const V tones[] = {
      {.150f, .050f, .108f}, {.200f, .070f, .128f}, {.245f, .096f, .138f}, {.290f, .136f, .156f}};
  float bright = brightness(c);
  c = tones[bright < .45f ? 0 : bright < .61f ? 1 : bright < .80f ? 2 : 3];
  return moonlit ? c : mul(c, .75f);
}

static V toned(V c, int tone, float light, const Stroke *k) {
  switch (tone) {
  case LATE: return mulv(c, v3(.90f, .74f, .80f));
  case SHADE: return half_tone(c);
  case DUSK: return mulv(half_tone(c), v3(.58f, .42f, .50f));
  case NIGHT: return by_night(c, light < -.30f + .24f * (rnd(k->row, 4, 78) - .5f));
  default: return c;
  }
}

static int in_moon_shadow(V d) { // a round shadow has a clean edge
  for (int i = 0; i < COUNT(sky.shade); i++) {
    V off = sub(sky.shade[i], d);
    float ahead = dot(off, sky.sun);
    off = mad(off, sky.sun, -ahead);
    if (ahead > 0 && dot(off, off) < sky.shade_r[i] * sky.shade_r[i])
      return 1;
  }
  return 0;
}

// ---- in the night ---------------------------------------------------------------
// A thin ring of violet light round the pole, in strokes along it.
static int in_aurora(float latitude, float longitude, V *c) {
  const float width = .0125f, shrink = .34f; // radians; how much shorter a turn is up there
  float ring = DEG(69 + 4 * sinf(longitude + 1.1f) + 1.6f * sinf(3 * longitude));
  float t = latitude - ring;
  if (sky.aurora <= 0 || fabsf(t) > 1.5f * width)
    return 0;
  Stroke k = stroke_of((longitude + .03f * sky.time) * shrink, t + .5f * width, width, 8,
                       TURN * shrink, 1.5f, 90);
  static const V dim = {.30f, .19f, .62f}, violet = {.56f, .43f, .96f}, pale = {.80f, .72f, 1};
  if (k.row && k.r > .55f * sky.aurora)
    return 0;
  *c = k.row || k.r > sky.aurora ? dim : k.r < .35f * sky.aurora ? pale : violet;
  return 1;
}

// Lightning inside the clouds along the edge of the night: a strong flash on every beat, a weak one
// half a beat later. When, and in degrees: where (east of noon) and how far it lights them.
#define HALF (8 / FPS) // of a beat, in whole pictures
static const struct { float T, north, east, wide; } flashes[] = {
    {T_KING - BEAT, 52, -102, 5.5f},    {T_KING - BEAT + HALF, 37, -104, 4},
    {T_KING, 45, -109, 7},              {T_KING + HALF, 61, -117, 4},
    {T_KING + BEAT, 37, -112, 7.5f},    {T_KING + BEAT + HALF, 55, -118, 4.5f},
    {T_KING + 2 * BEAT, 43, -119, 7.5f}};

static float flash_now(float since) { // it flickers for five pictures
  static const float flicker[] = {1, .45f, .85f, .55f, .3f};
  int picture = floori(since * FPS + .5f);
  return picture >= 0 && picture < COUNT(flicker) ? flicker[picture] : 0;
}

// The light of a flash on the clouds: one sees their belts. c: the colour a stroke has by day.
static int in_flash(const Here *h, const Flow *w, const Stroke *k, V *c) {
  float bright = brightness(*c);
  for (int i = 0; i < COUNT(flashes); i++) {
    if (sky.flash[i] <= 0)
      continue;
    float north = DEG(flashes[i].north), x = h->longitude + sky.turn - DEG(flashes[i].east);
    x = round_off(x) * cosf(north) + k->own;
    x += x > 0 ? k->round : -k->round; // the round ends point away from it
    float off = hypotf(.55f * x, h->latitude + k->t - w->t - north) / DEG(flashes[i].wide);
    off = (off + .3f * (k->r - .5f)) / (.5f + .5f * sky.flash[i]);
    if (off > 1)
      continue;
    *c = off < .40f && sky.flash[i] > .8f ? mul(v3(.93f, .96f, 1), .60f + .40f * bright)
         : off < .68f                     ? mul(v3(.56f, .58f, .98f), .45f + .55f * bright)
                                          : mul(v3(.40f, .28f, .66f), .40f + .60f * bright);
    return 1;
  }
  return 0;
}

// ---- one place ------------------------------------------------------------------
static int painted(V d, float turn, V *c) { // returns its tone
  float latitude = asinf(clamp(d.z, -1, 1)), longitude = atan2f(d.y, d.x) - turn;
  Here h = {d, latitude, longitude, place_of(latitude, longitude)};
  int level = sky.middle > 0 ? MIDDLE : BROAD;
  Flow w = flow_at(&h.p, level);
  Stroke k = stroke_on(&w);
  if (level && !is_drawn(&w, &k, sky.middle, 1)) {
    w = flow_at(&h.p, --level);
    k = stroke_on(&w);
  }
  float light = light_on(&h, &w, &k);
  int tone = tone_at(light, &k);
  if (tone == NIGHT && in_aurora(latitude, longitude, c))
    return tone;
  Stroke below = k; // a thin stroke has the light of the one it lies on
  if (sky.thin > 0 && !h.p.oval) {
    Flow w2 = flow_at(&h.p, THIN);
    Stroke k2 = stroke_on(&w2);
    if (is_drawn(&w2, &k2, sky.thin, .36f * smooth(2.4f, 1, h.p.wound)))
      w = w2, k = k2, level = THIN;
  }
  *c = colour_of(&w, &k, level);
  if (tone < NIGHT && in_moon_shadow(d))
    *c = shadow_tone(*c);
  if (tone < DUSK || !in_flash(&h, &w, &k, c))
    *c = toned(*c, tone, light, &below);
  *c = mul(*c, k.ink);
  return tone;
}

V paint_jupiter(const Frame *f, Spot *s) {
  const Ball *b = &now.ball[s->id >> 4];
  Hit h = hit_on(f, s, b);
  V c;
  s->glow = 1;
  int tone = painted(h.d, b->turn, &c);
  if (tone < DUSK && h.rim < 4.5f)
    c = mulv(c, v3(.84f, .74f, .80f));
  else if (tone >= DUSK && h.rim < 6 * noise(h.d.x * 6 + 20, h.d.z * 6 + 20, 79) - 1)
    c = (V){.40f, .22f, .27f}; // thin haze over the dark edge
  return even(f, s, c);
}

// ---- its weather ----------------------------------------------------------------
static void curl(float latitude, float longitude, float size, float wind) { // degrees, radians
  if (sky.n_curls < MOST_CURLS && fabsf(wind) > .01f)
    sky.curl[sky.n_curls++] = (Curl){DEG(longitude), DEG(latitude), cosf(DEG(latitude)),
                                     1 / (DEG(size) * DEG(size)), wind};
}

static void oval(int kind, float latitude, float longitude, float wide, float high, float spin) {
  if (sky.n_ovals < MOST_OVALS && high > .05f) {
    int seed = sky.n_ovals;
    sky.oval[sky.n_ovals++] = (Oval){kind, seed, DEG(longitude), DEG(latitude), cosf(DEG(latitude)),
                                     DEG(wide), DEG(high), spin, 11};
  }
}

static void weather(void) {
  float t = sky.time, since = t - T_CHART, near = sky.wind;
  sky.n_curls = sky.n_ovals = 0;
  oval(RED_SPOT, -22, 34, 12.2f, 6.6f, .1f * t);
  for (int i = -8; i < 8; i++)
    if (rnd(i, 1, 60) > .15f)
      oval(PEARL, -33.6f, i * 18 + 1.1f * since, 2.9f, 1.9f, -.6f * t);
  for (int i = -6; i < 6; i++)
    curl(3.2f, i * 23 + 8 * rnd(i, 11, 61) + 2.6f * since, 2.2f + rnd(i, 12, 61), 1.7f * near);
  for (int i = -8; i < 8; i++)
    curl(18, i * 17 + 7 * rnd(i, 1, 61) - .6f * since, 2 + 1.6f * rnd(i, 2, 61), 1.9f * near);
  for (int i = -6; i < 6; i++)
    curl(28, i * 21 + 8 * rnd(i, 3, 61) - .3f * since, 1.8f + 1.4f * rnd(i, 4, 61),
         -1.8f * near);
  for (int i = -6; i < 6; i++)
    curl(41, i * 27 + 9 * rnd(i, 5, 61), 2.8f + 2.6f * rnd(i, 6, 61), 2 * near);
  for (int i = -4; i < 4; i++)
    curl(56, i * 36 + 14 * rnd(i, 7, 61), 3.4f + 2.6f * rnd(i, 8, 61), -1.9f * near);
  for (int i = -4; i < 4; i++)
    curl(68, i * 45 + 16 * rnd(i, 9, 61), 3.4f + 2 * rnd(i, 10, 61), 1.8f * near);
}

// ---- its three other large moons ------------------------------------------------
// In radii of Jupiter, and degrees to the east of noon at T_CHART. They go round in its true time:
// as Jupiter turns 1.2 degrees a second, Ganymede does so 17 times more slowly.
#define JUPITER_TURNS 1.2f
typedef struct { float far, r, east, speed; int colour; } Moon;
static const Moon moons[] = {{9.4f, .0224f, 6.35f, JUPITER_TURNS / 8.6f, EUROPA},
                             {15, .0368f, 212, JUPITER_TURNS / 17.3f, GANYMEDE},
                             {26.3f, .0337f, 240, JUPITER_TURNS / 40.4f, CALLISTO}};
enum { SHADY }; // Europa stands before the sun; until T 75 its shadow is on Jupiter
#define T_MOONS_GONE 92.f // Saturn and its rings hide them all, from T 90.5 to 94.2

static V moon_place(const Moon *m) {
  return mul(own_place(0, DEG(m->east + m->speed * (fly.T - T_CHART))), m->far);
}

// Some pixels wide: only the lit part of its disc is drawn.
static void moon(Frame *f, const Ball *b, const Moon *m) {
  enum { STEPS = 12 };
  V own = moon_place(m), io = world_from(W_IO), jupiter = world_from(W_JUPITER);
  V way = add(jupiter, add(mul(b->noon, own.x), add(mul(b->dusk, own.y), mul(b->north, own.z))));
  float far = len(way);
  // Io is drawn 20 km away and Jupiter 60, so this one lies before, between or behind them. The
  // worlds that come after Jupiter all stand before it.
  int before = b->r > 0 ? (len(io) < far) + (len(jupiter) < far) : 2;
  float drawn = before == 0 ? 12000 : before == 1 ? 40000 : 150000, r = m->r / far * drawn;
  V ahead = mul(way, 1 / far), at = mad(f->cam.o, ahead, drawn), to = mul(ahead, -1), o = {0};
  if (r / drawn * f->cam.f < .4f || !seen(f, at, r))
    return;
  V side = norm(mad(b->sun, ahead, -dot(b->sun, ahead))), up = cross(side, ahead);
  V old[2] = {at, at};
  for (int i = 0; i <= STEPS; i++) {
    float turn = TURN / 2 * i / STEPS, across = r * sinf(turn);
    V row = mad(at, up, r * cosf(turn));
    V edge[2] = {mad(row, side, across), mad(row, side, -across * dot(b->sun, to))};
    if (i) {
      tri(f, old[0], edge[0], edge[1], to, to, to, o, o, o, FLAT_PART(m->colour));
      tri(f, old[0], edge[1], old[1], to, to, to, o, o, o, FLAT_PART(m->colour));
    }
    old[0] = edge[0], old[1] = edge[1];
  }
}

// ---- the scene ------------------------------------------------------------------
static void planet(Frame *f, Ball *b) {
  b->turn = DEG(JUPITER_TURNS) * (fly.T - T_CHART);
  float zoom = zoom_on(f, b);
  sky.time = fly.T;
  sky.wind = smooth(240, 760, zoom);
  sky.middle = smooth(300, 520, zoom);
  sky.thin = smooth(520, 850, zoom);
  sky.sun = own_way(b, fly.sun);
  sky.turn = b->turn;
  sky.aurora = smooth(80.2f, 81.2f, fly.T);
  for (int i = 0; i < COUNT(flashes); i++)
    sky.flash[i] = flash_now(fly.T - flashes[i].T);
  sky.shade[0] = moon_place(&moons[SHADY]), sky.shade_r[0] = moons[SHADY].r;
  // that of Io runs over the clouds that we see from T 74.4 to 78.9
  sky.shade[1] = own_way(b, sub(world_from(W_IO), world_from(W_JUPITER)));
  sky.shade_r[1] = world_size(W_IO);
  weather();
  ball(f, b);
}

void jupiter_scene(Frame *f) {
  Ball b = {.sun = fly.sun, .mat = JOVE};
  int there = world_place(f, W_JUPITER, &b.at, &b.r);
  if (!there && (fly.T < T_KING || fly.T > T_MOONS_GONE))
    return;
  ball_axes(&b, world_pole(W_JUPITER), fly.sun, 0);
  if (there)
    planet(f, &b);
  for (int i = 0; i < COUNT(moons); i++) // one sees them for longer than Jupiter
    moon(f, &b, &moons[i]);
}
