// saturn.c: the globe. Calm wide belts, the shadow of the rings on them, their light by night.
#include "story.h"

Saturn saturn;

// ---- the belts ------------------------------------------------------------------
#define CREAM {1, .95f, .80f}
#define BUTTER {1, .87f, .57f}
#define HONEY {.97f, .76f, .45f}
#define ROSE {.95f, .68f, .55f}
#define LILAC {.76f, .65f, .84f}

typedef struct {
  float north;  // degrees: from here down to the next one
  float speed;  // degrees of longitude a second, to the east
  float ragged; // degrees: how far strokes of its northern edge stray
  V colour[3];  // most of it; long runs; single strokes
} Belt;

static const Belt belts[] = {
    {91, .5f, 0, {{.60f, .48f, .74f}, {.66f, .54f, .78f}, LILAC}},
    {74, -.3f, 3, {LILAC, {.84f, .70f, .82f}, {.68f, .56f, .78f}}},
    {62, .4f, 3, {{.93f, .72f, .66f}, {.88f, .66f, .70f}, BUTTER}},
    {53, -.4f, 2, {BUTTER, {1, .80f, .54f}, CREAM}},
    {41, .5f, 2, {HONEY, {.90f, .62f, .36f}, BUTTER}},
    {33, -.3f, 2, {CREAM, BUTTER, ROSE}},
    {21, .9f, 1.5f, {{.91f, .62f, .36f}, HONEY, ROSE}},
    {14, 1.4f, 1.5f, {BUTTER, CREAM, HONEY}},
    {10, 1.5f, 1, {{.95f, .66f, .46f}, ROSE, HONEY}},
    {7.5f, 1.6f, 1, {BUTTER, {1, .80f, .54f}, CREAM}},
    {4, 1.8f, 1.2f, {CREAM, {1, .98f, .88f}, BUTTER}},
    {-8, 1.2f, 1.5f, {HONEY, BUTTER, ROSE}},
    {-17, .5f, 1.5f, {{.93f, .64f, .46f}, HONEY, BUTTER}},
    {-25, -.3f, 2, {BUTTER, CREAM, HONEY}},
    {-38, .4f, 2, {{.92f, .66f, .44f}, HONEY, ROSE}},
    {-48, -.3f, 2, {ROSE, BUTTER, CREAM}},
    {-60, .3f, 3, {{.84f, .62f, .70f}, ROSE, LILAC}},
    {-73, .2f, 3, {LILAC, {.66f, .54f, .76f}, ROSE}},
};

static int belt_at(float latitude) { // radians
  int i = COUNT(belts) - 1;
  while (i > 0 && latitude > DEG(belts[i].north))
    i--;
  return i;
}

// The rows lie closer together here and farther apart there: no two neighbours are equally wide.
// They are counted by t, about the latitude; *slope: how fast it grows with the latitude.
static float rows_at(float latitude, float *slope) {
  static const float often[3] = {44, 97, 171};
  float t = latitude;
  *slope = 1;
  for (int i = 0; i < COUNT(often); i++) {
    t += .22f / often[i] * sinf(often[i] * latitude + 2.1f * i);
    *slope += .22f * cosf(often[i] * latitude + 2.1f * i);
  }
  return t;
}

static float latitude_at(float t) { // the way back
  float latitude = t, slope;
  for (int i = 0; i < 5; i++) {
    float off = rows_at(latitude, &slope) - t;
    latitude -= off / slope;
  }
  return latitude;
}

// d: a direction on a ball. When the film begins the globe is turned by .4 radians.
static Flow belt_flow(V d, float width) {
  float latitude = asinf(clamp(d.z, -1, 1)), ring = hypotf(d.x, d.y) + 1e-6f;
  float l = atan2f(d.y, d.x) - .4f, a = latitude / DEGREE, drift = saturn.T * DEGREE;
  V east = v3(-d.y / ring, d.x / ring, 0);
  float wave =
      .9f * sinf(5 * (l - 1.1f * drift) + .10f * a) * smooth(4, 30, a) * smooth(80, 50, a) +
      .7f * sinf(6 * (l + .8f * drift) - .09f * a) * smooth(-4, -30, a) * smooth(-80, -50, a);
  float slope, t = rows_at(latitude + DEG(wave), &slope);
  float middle = latitude_at(row_middle(&t, width)), shrink = fmaxf(cosf(middle), .08f);
  return (Flow){.along = east,
                .across = cross(d, east),
                .s = (l - DEG(belts[belt_at(middle)].speed) * saturn.T) * shrink,
                .t = t,
                .around = TURN * shrink,
                .length = width < .01f ? 40 : 17, // seen from close by
                .ragged = 2.7f};
}

static V belt_colour(const Flow *w, const Stroke *k) {
  float turn = k->mid / (w->around / TURN), latitude = latitude_at(k->t);
  int i = belt_at(latitude), near = i;
  if (i + 1 < COUNT(belts) &&
      latitude - DEG(belts[i + 1].north) < DEG(belts[i].north) - latitude)
    near = i + 1;
  float stray = ring_noise(turn, latitude * 9, 3, 62) - .5f + .4f * (k->r - .5f);
  const Belt *belt = &belts[belt_at(latitude + DEG(belts[near].ragged) * 2 * stray)];
  float runs = ring_noise(turn, k->row * 2.3f, 2.2f, 63) + .2f * (k->r - .5f);
  runs +=
      .9f * (noise(latitude / DEG(2.1f) + 90, .5f, 65) - .5f); // fine bands within the wide ones
  return belt->colour[runs > .80f || rnd(k->n, k->row, 64) < .05f ? 2 : runs > .55f];
}

// ---- light and shadow -----------------------------------------------------------
// Places on the globe are directions d on a ball; stretched, its height is the true one.
static V facing(V d) { return norm(v3(d.x, d.y, d.z / GLOBE_HIGH)); }

// A colour in the shadow of the rings; its fine lines are mixed where they are finer than a pixel.
// pixel: its size in radii.
static V under_rings(V d, float pixel, V c) {
  enum { MIXED = 4 };
  float far = -d.z * GLOBE_HIGH / saturn.sun.z;
  if (far <= 0)
    return c;
  float x = d.x + saturn.sun.x * far, q = hypotf(x, d.y + saturn.sun.y * far);
  float wide = pixel * GLOBE_HIGH / saturn.sun.z * fabsf(x) / q; // of a pixel, thrown on the rings
  V sum = {0, 0, 0}, dark = add(mul(c, .10f), v3(.20f, .085f, .25f)),
    half = add(mul(c, .22f), v3(.27f, .13f, .28f));
  for (int i = 0; i < MIXED; i++) {
    float at = q + ((i + .5f) / MIXED - .5f) * 1.5f * wide;
    float veil = at < C_IN || at > A_OUT ? 0 : ring_veil(at, 1.5f * wide);
    sum = add(sum, veil > .62f ? dark : veil > .30f ? half : c);
  }
  return mul(sum, 1.f / MIXED);
}

// By night the belts go on round the ball in bronze and umber. It is darkest just behind the edge
// of day. The sunlit face of the rings throws light on the northern half, most of it close beside
// them; the outer edge is a little lighter too. Each stroke has one tone, that of its middle.
// day: its colour by day
static V by_night(V day, V at, const Flow *w, const Stroke *k) {
  static const V tone[6] = {{.164f, .090f, .084f}, {.200f, .112f, .089f}, {.240f, .141f, .095f},
                            {.284f, .173f, .107f}, {.334f, .211f, .123f}, {.390f, .256f, .148f}};
  float turn = (k->mid - w->s) / (w->around / TURN), c = cosf(turn), s = sinf(turn);
  at = v3(at.x * c - at.y * s, at.x * s + at.y * c, at.z);
  float seen = dot(facing(at), norm(sub(saturn.eye, v3(at.x, at.y, at.z * GLOBE_HIGH))));
  float light = dot(facing(at), saturn.sun);
  float aside = fabsf(at.y) / (hypotf(at.x, at.y) + 1e-6f); // 0 at midnight, 1 beside the day
  float rings = smooth(-.02f, .06f, at.z) * smooth(.80f, .10f, at.z) * lerp(.6f, 1, aside);
  float v = 1.5f * smooth(.60f, .97f, day.y) + 2.8f * rings + 1.6f * smooth(.60f, .10f, seen) -
            1.1f * smooth(-.36f, -.14f, light) + .8f * (k->r - .5f);
  return tone[(int)clamp(v, 0, 5.9f)];
}

// ---- from day to night ----------------------------------------------------------
// Day ends in coats, and on every row each of them ends at another place.
typedef enum { LIT, HALF, SHADE, DUSK, NIGHT } Coat;

// row: which one; where strokes of two widths meet, both go by the row of the wider one, or chips
// would be left. s: where on it, seen from the pixel. round: by how much its end is rounded there.
static int coat_at(const Flow *w, V at, int row, float width, float s, float round) {
  static const float until[NIGHT] = {.120f, .040f, -.040f, -.130f}; // the sun's height, as a sine
  static const float least[NIGHT] = {-4, -3, -4, -4}, more[NIGHT] = {11, 9, 11, 14}; // in widths
  float one = fminf(width, .030f), to_day = dot(w->along, saturn.sun) > 0 ? 1 : -1;
  for (int i = LIT; i < NIGHT; i++) {
    float far = rnd(row, i, 74), reach = one * (least[i] + more[i] * far * far) - round;
    if (dot(facing(norm(mad(at, w->along, s + to_day * reach))), saturn.sun) > until[i])
      return i;
  }
  return NIGHT;
}

static float length_of(const Flow *w, float width) { // of a stroke; they go evenly round the ball
  return w->around / floorf(fmaxf(1, w->around / (width * w->length) + .5f));
}

// No coat ends close to the end of a stroke, or a drop of the next one would be left there.
static Coat coat_of(const Flow *w, const Stroke *k, V at, int row, float width, float own) {
  float s = k->mid - w->s, half = .5f * length_of(w, own) - 2.5f * own;
  int one = coat_at(w, at, row, width, s - half, 0);
  int other = coat_at(w, at, row, width, s + half, 0);
  int here = coat_at(w, at, row, width, 0, k->round);
  int least = one < other ? one : other, most = one < other ? other : one;
  return (Coat)(here < least ? least : here > most ? most : here);
}

// wider: the wider one of the widths that are drawn now
static V globe_stroke(V d, const Flow *w, const Stroke *k, float width, float wider, float pixel) {
  // On a small globe the edge of the night is plain.
  float rough = smooth(.21f, .08f, width);
  V at = norm(mad(d, w->across, rough * (latitude_at(k->t) - latitude_at(w->t))));
  Coat coat = coat_of(w, k, at, floori(k->t / wider), rough * wider, width);
  V c = belt_colour(w, k);
  if (coat == NIGHT)
    return mul(by_night(c, at, w, k), k->ink);
  if (coat < SHADE)
    c = under_rings(d, pixel, c); // at the pixel's own place: this shadow has clean edges
  V half = half_tone(c), dusk = add(mulv(c, v3(.15f, .05f, .10f)), v3(.095f, .035f, .110f));
  return mul(coat == LIT ? c : coat == HALF ? half : coat == SHADE ? mix(half, dusk, .58f) : dusk,
             k->ink);
}

// ---- where a ray meets it -------------------------------------------------------
#define GLOBE_STROKE 19.f // width of a stroke in the picture, in 1/1080 of its height

// Strokes come in widths of 1.41 times the powers of two. While the globe grows, each wide stroke
// draws back from one end to the other, and the finer ones come out from under it.
// size: how wide they should be, as a power of two; its whole part is the finer width.
static int still_wide(const Flow *w, const Stroke *k, float width, float size) {
  float along = (w->s - k->mid) / length_of(w, width) + .5f + k->round / length_of(w, width);
  float upto = (size - floorf(size) - .58f - .22f * k->r) / .16f, piece = 3 / w->length;
  // no shorter piece than that, or it would look like a drop between two strokes
  return upto > 1 - piece || (upto > piece && along < upto);
}

int globe_colour(const Frame *f, V ray, V *c) {
  // squeezed so far that the globe is a ball
  V e = v3(saturn.eye.x, saturn.eye.y, saturn.eye.z / GLOBE_HIGH), way = in_saturn(ray);
  way = norm(v3(way.x, way.y, way.z / GLOBE_HIGH));
  float ahead = -dot(e, way);
  V past = mad(e, way, ahead); // where the ray passes nearest to the middle
  float deep = 1 - dot(past, past);
  if (ahead < 0 || deep < -.004f)
    return 0;
  V d = norm(mad(past, way, -sqrtf(fmaxf(deep, 0))));
  float unit = f->cam.cy / 540, far = len(e), pixel = (far - .8f) / f->cam.f;
  float size = log2f(GLOBE_STROKE * unit * pixel);
  int wide = size - floorf(size) > .58f;
  float width = ldexpf(1.4142f, floori(size) + wide), wider = width;
  Flow w = belt_flow(d, width);
  Stroke k = stroke_of(w.s, w.t, width, w.length, w.around, w.ragged, 0);
  if (wide && !still_wide(&w, &k, width, size)) {
    width /= 2;
    w = belt_flow(d, width);
    k = stroke_of(w.s, w.t, width, w.length, w.around, w.ragged, 0);
  }
  *c = globe_stroke(d, &w, &k, width, wider, pixel);
  float rim = (1 - len(past)) / far * f->cam.f / unit; // to its edge, in 1/1080
  float light = dot(facing(d), saturn.sun);
  if (light > 0) {
    if (rim < fminf(4.5f, .15f / far * f->cam.f / unit))
      *c = mulv(*c, v3(.84f, .74f, .80f));
    return 1;
  }
  // along the dark edge a thin line of haze, now wider, now gone, fading away from the day
  float haze = 7.5f * (noise(past.x * 5 + 9, past.y * 5 + past.z * 4.1f + 7, 344) - .30f);
  if (rim < haze)
    *c = mix(v3(.290f, .180f, .180f), v3(.620f, .400f, .360f), smooth(-.75f, -.05f, light));
  return 1;
}

V paint_globe(const Frame *f, Spot *s) {
  s->glow = 1;
  V c = {0, 0, 0}, ray = norm(sub(s->p, f->cam.o));
  if (!globe_colour(f, ray, &c))
    c = space_colour(f, ray);
  return even(f, s, c);
}

// ---- shapes ---------------------------------------------------------------------
// The side of it that we see, like ball() in space.c, but flattened.
static void globe(Frame *f) {
  enum { AROUND = 360, DOWN = 20 };
  const V o = {0, 0, 0};
  V to = v3(saturn.eye.x, saturn.eye.y, saturn.eye.z / GLOBE_HIGH);
  float low = 1 / len(to); // cosine of the angle to the edge that we see
  to = norm(to);
  V x = norm(cross(to, v3(0, 0, 1))), y = cross(to, x), last[AROUND + 1], next[AROUND + 1];
  V facing_us = norm(from_saturn(to));
  Part p = {.mat = GLOBE};
  for (int j = 0; j <= DOWN; j++) {
    float a = acosf(low) * sinf(j * TURN / 4 / DOWN), c = cosf(a), s = sinf(a);
    for (int i = 0; i <= AROUND; i++) {
      float at = (i % AROUND) * TURN / AROUND;
      V d = add(mul(to, c), add(mul(x, s * cosf(at)), mul(y, s * sinf(at))));
      next[i] = mad(saturn.at, from_saturn(v3(d.x, d.y, d.z * GLOBE_HIGH)), saturn.r);
    }
    for (int i = 0; i < AROUND && j; i++) {
      V n = facing_us, w[4] = {last[i], last[i + 1], next[i + 1], next[i]};
      if (j > 1)
        tri(f, w[0], w[1], w[2], n, n, n, o, o, o, p);
      tri(f, w[0], w[2], w[3], n, n, n, o, o, o, p);
      if (j == DOWN) { // closes hairline cracks from behind, with edges that lie elsewhere
        V behind = mad(saturn.at, from_saturn(add(mul(to, low), mul(x, .3f))), saturn.r);
        tri(f, behind, w[2], w[3], n, n, n, o, o, o, p);
      }
    }
    for (int i = 0; i <= AROUND; i++)
      last[i] = next[i];
  }
}

// ---- the scene ------------------------------------------------------------------
V over_rings(float T) {
  float now_T = fly.T;
  fly.T = T; // world_from() goes by it
  V place = in_saturn(mul(world_from(W_SATURN), -1));
  fly.T = now_T;
  return place;
}

static int place_saturn(const Frame *f) {
  saturn = (Saturn){.T = fly.T};
  if (!world_place(f, W_SATURN, &saturn.at, &saturn.r)) {
    saturn.r = 0;
    return 0;
  }
  const float e = .5f / FPS;
  V back = space_dir(180, 0); // to the sun, and the same for the whole passage
  saturn.z = world_pole(W_SATURN);
  saturn.x = norm(mad(back, saturn.z, -dot(back, saturn.z)));
  saturn.y = cross(saturn.z, saturn.x);
  saturn.eye = over_rings(fly.T);
  saturn.flying = mul(sub(over_rings(fly.T + e), over_rings(fly.T - e)), .5f / e);
  saturn.right = in_saturn(f->cam.R);
  saturn.up = in_saturn(f->cam.U);
  saturn.ahead = in_saturn(f->cam.F);
  saturn.sun = in_saturn(norm(f->sun));
  return 1;
}

void saturn_scene(Frame *f) {
  if (!place_saturn(f))
    return;
  globe(f);
  rings(f);
  moons_and_ice(f);
}
