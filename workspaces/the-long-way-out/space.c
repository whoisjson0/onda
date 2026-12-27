// space.c: strokes of our own, the dark, how it rushes past us, the stars, and the balls that hang
// in it.
#include "pillars.h"
#include "story.h"

// ---- strokes --------------------------------------------------------------------
static int wrap(int i, int n) { return n ? ((i % n) + n) % n : i; }

typedef struct { // a place in its row, and the end between two strokes that lies nearest to it
  float s, f, b, end;    // f: 0..1 across the row; b, end: along it, in strokes
  float width, l, first; // l: length of a stroke; first: where the row begins
  float round, side;     // which of the two lies on top with its round end: 1 the later one
  int row, key, count, next; // next: the number of the later one
} In_row;

static In_row in_row(float s, float t, float width, float length, float around, int seed) {
  float a = t / width, l = width * length;
  int row = floori(a), key = around < 0 ? wrap(row, -around) : row, count = 0;
  float f = a - row, q = f - .5f;
  if (around > 0) {
    count = fmaxf(1, around / l + .5f);
    l = around / count;
  }
  float round = .62f * width * (1 - sqrtf(1 - 3.7f * q * q));
  // Strokes differ in length, and of two that meet either may lie on top with its round end.
  float first = rnd(key, seed, 3) * 9, b = s / l + first;
  int next = floori(b + .5f), m = wrap(next, count);
  float end = next + .5f * (rnd(key, m, seed + 1) - .5f);
  float side = rnd(key, m, seed + 4) < .5f ? 1 : -1;
  return (In_row){s, f, b, end, width, l, first, round, side, row, key, count, next};
}

static int on_top(const In_row *p) { // the number of the stroke seen here
  return p->b + p->side * p->round / p->l < p->end ? p->next - 1 : p->next;
}

// Darker and lighter streaks of the nib. f: 0..1 across the stroke n of a row
static float ink_at(float f, int row, int n, int seed) {
  float ink = .965f + .07f * rnd(row, n, seed);
  ink *= f < .07f ? 1.045f : f < .14f ? .945f : 1;
  return ink * (1 + .045f * (rnd((int)(f * 9), row, seed + 5) - .5f));
}

static Stroke stroke_number(const In_row *p, int at, float ragged, int seed) {
  int n = wrap(at, p->count), key = p->key;
  float f = p->f, own = (rnd(key, n, seed + 9) - .5f) * 2 * ragged * p->width;
  return (Stroke){
      .s = p->s + own + (own > 0 ? p->round : -p->round),
      .t = (p->row + .5f) * p->width,
      .mid = (at + .5f - p->first) * p->l,
      .own = own,
      .round = p->round,
      .r = rnd(key, n, seed + 2),
      .ink = ink_at(f, key, n, seed),
      .row = p->row,
      .n = n,
      .gap = f > .90f && rnd(key, n, seed + 6) < .16f && fabsf(p->b - p->end) > .12f,
  };
}

Stroke stroke_of(float s, float t, float width, float length, float around, float ragged,
                 int seed) {
  In_row p = in_row(s, t, width, length, around, seed);
  return stroke_number(&p, on_top(&p), ragged, seed);
}

float row_middle(float *t, float width) {
  int row = floori(*t / width);
  *t = clamp(*t, (row + .002f) * width, (row + .998f) * width);
  return (row + .5f) * width;
}

Widths widths_for(float want) {
  float w = log2f(want); // steps lie at 1.41 times the powers of two
  int step = floori(w);
  float next = smooth(.7f, 1, w - step);
  return (Widths){{ldexpf(1.4142f, step), ldexpf(1.4142f, step + 1)}, {1 - next, next}};
}

float ring_noise(float turn, float t, float bumps, int seed) {
  return noise(cosf(turn) * bumps + t + 60, sinf(turn) * bumps - .7f * t + 60, seed);
}

// The factor of the engine's stroke_at() at 0, 0 with its usual width, as in its surface().
V even(const Frame *f, const Spot *s, V c) {
  float width = log2f(s->dist / f->cam.f * (f->cam.cy / 540) * 15), sum = 0;
  int step = floori(width);
  float next = smooth(.7f, 1, width - step);
  for (int i = 0; i < 2; i++) {
    float share = i ? next : 1 - next;
    if (share <= 0)
      continue;
    int seed = s->mat * 7 + step + i + (s->id & 15);
    float a = .10f * sinf(seed);
    int row = floori(a);
    float g = a - row, b = rnd(row, seed, 3) * 9 + (g - .5f) * (g - .5f) * 1.6f / 9;
    float ink = .95f + .10f * rnd(row, floori(b), seed);
    ink *= g < .09f ? 1.06f : g < .17f ? .93f : 1;
    sum += share * ink * (1 + .05f * (rnd((int)(g * 9), row, seed + 5) - .5f));
  }
  return mul(c, 1 / sum);
}

V half_tone(V c) { return add(mul(mulv(c, v3(.76f, .56f, .86f)), .80f), v3(.06f, .01f, .15f)); }

V shadow_tone(V c) { return add(mul(mulv(c, v3(.8f, .6f, 1)), .16f), v3(.12f, .055f, .25f)); }

// ---- the dark -------------------------------------------------------------------
// One sky for the whole film. It is painted once, in strokes that never change their size, and only
// turns past the camera. Its rows run round an axis, and the places where they close never come
// into view. The river of stars lies along the row in the middle between them and crosses the
// direction in which we fly.
#define SKY_ROW .028f  // width of the broad strokes, radians
#define FINE_ROW .014f // ... and of the fine ones, that lie over them where the river is bright
#define SKY_LONG 13    // length of both, in widths

static struct {
  V pole, to, side; // the axis; along the rows s is 0 at `to`, and `side` is a quarter turn on
  float river;      // how much of the river has come out, 0..1
  float stars;      // ... and of the stars
  Widths fine;      // the widths of the dark strokes, 1 is SKY_ROW: finer for a narrow view
  float gaps;       // 0..1: how much shows between them; nothing in a narrow view
} sky;

// The value of a table {T, value} at this moment; straight between its rows.
static float this_moment(const float (*row)[2], int n) {
  float v = row[0][1];
  for (int i = 1; i < n; i++)
    v += (row[i][1] - row[i - 1][1]) *
         clamp((fly.T - row[i - 1][0]) / (row[i][0] - row[i - 1][0]), 0, 1);
  return v;
}

static void sky_now(const Frame *f) {
  static const float shown[][2] = {{50, 0},     {57, .10f},  {64, .17f}, {76, .20f}, {100, .28f},
                                   {120, .42f}, {131, .52f}, {141, .66f}, {149, .9f}, {153, 1}};
  sky.pole = space_dir(90, 40);
  sky.to = space_dir(0, 0);
  sky.side = cross(sky.pole, sky.to);
  sky.stars = smooth(26, 40, fly.T) * smooth(T_PILLARS + .5f, T_PILLARS - 1.5f, fly.T);
  float wide = fminf(2.72f * f->cam.cy / f->cam.f, .7072f);
  sky.fine = widths_for(wide);
  sky.gaps = smooth(.5f, .7071f, wide); // below .5 the strokes get finer
  sky.river = this_moment(shown, COUNT(shown));
}

// One end of the axis would show when the camera swings over the craft near the Earth. So the rows
// on that side do not all lie round it: each is a circle whose middle has slid a little further,
// and the last one closes far below, where the camera never looks.
#define CALM_ROW .5f // up to here they lie round the axis
static void slide_aside(float *s, float *t) {
  const float corner = .25f * TURN, most = .56f, k = most / (corner - CALM_ROW);
  float r = corner - *t, x = r * cosf(*s - corner) - most, y = r * sinf(*s - corner);
  float own = (k * x + sqrtf(k * k * x * x + (1 - k * k) * (x * x + y * y))) / (1 - k * k);
  *s = corner + atan2f(y, x + k * own);
  *t = corner - own; // own: how far this circle reaches from its middle
}

static void sky_place(V d, float *s, float *t) {
  *s = atan2f(dot(d, sky.side), dot(d, sky.to));
  *t = asinf(clamp(dot(d, sky.pole), -1, 1));
  if (*t > CALM_ROW)
    slide_aside(s, t);
  *t += .030f * sinf(*s * 3 + 1.9f) + .016f * sinf(*s * 7 + 4 * *t + 2); // no hand draws a circle
}

// ---- the river of stars ---------------------------------------------------------
// Its bright clouds and dark lanes near the place where the film ends: where they lie, how far they
// reach along and across, how bright or dark they are, and how much they turn towards rose.
typedef struct { float s, t, along, across, slant, v, rose; } Cloud_of_stars;
static const Cloud_of_stars clouds[] = {
    {.44f, .035f, .36f, .085f, .10f, .44f, .06f},   {-.45f, -.020f, .36f, .075f, -.10f, .36f, 0},
    {.20f, -.110f, .30f, .055f, .12f, .30f, .8f},   {-.22f, .095f, .34f, .055f, .06f, .30f, .7f},
    {.02f, .160f, .20f, .035f, 0, .20f, 0},         {.62f, .130f, .24f, .045f, .10f, .25f, .7f},
    {.02f, .012f, .32f, .026f, .20f, -.75f, 0},     {-.30f, .040f, .22f, .018f, .10f, -.55f, 0},
    {.36f, -.045f, .24f, .018f, .05f, -.55f, 0},    {-.62f, .055f, .22f, .022f, -.1f, -.50f, 0}};

// How deep in the river this is: below 0 outside, about 1 in its heart. It is widest where we fly
// to, thin on the other side, and none is left where the sun stands.
static float river_at(float s, float t, float *rose) {
  float heart = smooth(2.2f, .45f, fabsf(s - .1f)), sunward = smooth(2.3f, 2.9f, fabsf(s));
  float middle = .05f * sinf(s * 2.3f + .5f) + .06f * (noise(s * 3 + 9, 5, 320) - .5f);
  float off = (t - middle) / lerp(.10f, .21f, heart);
  float v = lerp(.60f, .92f, heart) - sunward - off * off +
            .75f * (noise(s * 4.2f + 20, t * 11 + 9, 321) - .5f) +
            .50f * (noise(s * 11 + 30, t * 27 + 9, 322) - .5f) +
            .30f * (noise(s * 24 + 40, t * 58 + 19, 325) - .5f);
  *rose = 0;
  for (int i = 0; i < COUNT(clouds) && heart > .5f; i++) {
    const Cloud_of_stars *c = &clouds[i];
    float a = (s - c->s) / c->along, b = (t - c->t - c->slant * (s - c->s)) / c->across;
    float in = smooth(1.3f, .35f, sqrtf(a * a + b * b));
    v += c->v * in;
    *rose += c->rose * in;
  }
  return v;
}

static const V dark_step[] = {{.059f, .036f, .143f}, {.067f, .042f, .159f}, {.079f, .050f, .186f},
                              {.100f, .063f, .228f}, {.122f, .076f, .270f}};
static const V river_step[] = {{.074f, .047f, .174f}, {.105f, .066f, .238f}, {.150f, .095f, .335f},
                               {.205f, .135f, .440f}, {.265f, .190f, .545f}, {.355f, .272f, .645f},
                               {.490f, .395f, .755f}};

// The colour that a stroke of the river has at the end, or -1 outside.
static int river_tone(float s, float t, float r, V *c) {
  float rose, v = river_at(s, t, &rose) + .16f * (r - .5f);
  int i = v < -.10f ? -1 : v < .06f ? 0 : v < .30f ? 1 : v < .60f ? 2 : v < .92f ? 3
        : v < 1.24f ? 4 : v < 1.56f ? 5 : 6;
  if (i < 0)
    return i;
  *c = river_step[i];
  rose += noise(s * 4 + 27, t * 11 + 9, 324) + .2f * (r - .5f);
  if (i > 1 && rose > .72f)
    *c = mulv(*c, i > 4 ? v3(1.30f, .98f, .95f) : v3(1.32f, .92f, .94f));
  return i;
}

// ... and what of it can be seen now: the heart comes out first, the outer strokes later.
static float shown_of(int i) {
  return i < 0 ? 0 : smooth(.5f - .09f * i, 1, sky.river * (1.25f - .25f * sky.river));
}

// Where the craft stands when Neptune hides the sun: a paler drift there lets its dark shape show.
static float behind_the_craft(float s, float t) {
  float a = s + 2.93f;
  a -= TURN * floorf(a / TURN + .5f);
  return smooth(1.3f, .3f, hypotf(a / .32f, (t + .11f - .75f * a) / .13f));
}

// The coat below, in strokes of that width. at: where the stroke stands along its row, as an angle.
static V dark_coat(float s, float t, float width, Stroke *k, float *at) {
  float shrink = fmaxf(cosf(row_middle(&t, width)), .05f);
  *k = stroke_of(s * shrink, t, width, SKY_LONG, TURN * shrink, 2.6f, 40);
  *at = k->s / shrink;
  // drifts: wide paler places, and long runs of strokes one step up or down everywhere
  float drift = .62f * ring_noise(*at, k->t * 3.2f, 1.5f, 71) +
                .38f * ring_noise(*at, k->t * 9, 4, 72);
  float run = ring_noise(*at, k->row * 3.7f, 5, 73) + .30f * (k->r - .5f);
  int step = run > .62f ? 2 : run > .36f ? 1 : 0;
  drift += .16f * (k->r - .5f) + .22f * behind_the_craft(*at, k->t);
  if (drift > .61f)
    step = drift > .70f ? 4 : 3;
  return dark_step[step];
}

static V sky_colour_at(V d) {
  float s, t, across, at;
  Stroke k;
  sky_place(d, &s, &t);
  if (sky.fine.width[0] < .7f) { // the look back at home: a narrow view gets finer strokes
    V sum = {0, 0, 0};
    for (int i = 0; i < 2; i++)
      if (sky.fine.share[i] > 0) {
        V c = dark_coat(s, t, SKY_ROW * 1.4142f * sky.fine.width[i], &k, &at);
        sum = mad(sum, c, k.ink * sky.fine.share[i]);
      }
    return sum;
  }
  across = t;
  V c = dark_coat(s, t, SKY_ROW, &k, &at);
  if (k.gap)
    c = mix(c, v3(.20f, .12f, .40f), .35f * sky.gaps);
  if (sky.river <= 0 || fabsf(t) > .5f)
    return mul(c, k.ink);
  V broad, fine;
  int i = river_tone(at, k.t, k.r, &broad);
  if (i >= 0)
    c = mix(c, broad, shown_of(i));
  c = mul(c, k.ink);
  if (fabsf(across) > .36f)
    return c;
  float shrink = cosf(row_middle(&across, FINE_ROW));
  In_row p = in_row(s * shrink, across, FINE_ROW, SKY_LONG, TURN * shrink, 41);
  int at_top = on_top(&p);
  k = stroke_number(&p, at_top, 2.6f, 41);
  i = river_tone(k.s / shrink, k.t, k.r, &fine);
  if (i <= 2)
    return c;
  // This coat has gaps. Where the neighbour is missing, a stroke does not end hollow, but round.
  float reach = at_top == p.next ? p.b - p.end : p.end - p.b;
  if (reach * p.l < p.round) {
    V unused;
    Stroke beside = stroke_number(&p, 2 * p.next - 1 - at_top, 2.6f, 41);
    if (river_tone(beside.s / shrink, beside.t, beside.r, &unused) <= 2)
      return c;
  }
  return mix(c, mul(fine, k.ink), shown_of(i));
}

// ---- space rushes past ----------------------------------------------------------
// From the last push on we race through space, and every planet throws us on a little faster.
// Strokes on the walls of three wide tubes round our way tell it. They stand still in space and we
// fly past them, past the near ones fast, past the far ones slowly, and all come out of the point
// that we fly to. They lie over the painted sky as a coat of their own.
typedef struct {
  float r;      // metres
  int rows;     // round it
  float place;  // from one place for a stroke to the next, in widths of a row
  float often;  // how many places hold a stroke when there are most of them
  float strong; // how much a stroke hides of what is behind it
  int seed;
} Tube;
static const Tube tube[] = {{300, 170, 15, .25f, .50f, 392},
                            {130, 150, 17, .22f, .62f, 391},
                            {52, 130, 21, .18f, .72f, 390}};

static struct {
  V way, side, up; // where we fly to, and two directions across that
  float speed;     // metres a second
  float gone;      // metres that we have flown past the strokes
  float share;     // 0..1: how many of them there are
  float dark;      // 0..1: nothing lights them, for Neptune hides the sun
  float ahead;     // 0..1: how far the light of what lies ahead has got to them
  float pixel;     // its size in radians
} stream;

static void stream_now(const Frame *f) {
  // Fewer where a planet moves by itself, or where something small must be seen in peace.
  static const float share[][2] = {
      {52.9f, 0},    {54.8f, .8f},  {63, .8f},     {65, .4f},     {68.5f, .4f},  {70, .8f},
      {73, .8f},     {75, .65f},    {80, .65f},    {82, 1},       {84, 1},       {86, .65f},
      {94, .65f},    {97, .95f},    {100, .95f},   {103, .7f},    {106, 1},      {108.5f, 1},
      {111, .7f},    {113, .7f},    {115.5f, 1},   {119.5f, 1},   {123, .7f},    {126, .7f},
      {127.5f, .3f}, {131.2f, .3f}, {133, .4f},    {141, .4f},    {143, .5f},    {148.5f, .5f},
      {150, 1},      {T_PILLARS - 2, 1}, {T_PILLARS + .5f, 0}};
  stream.share = this_moment(share, COUNT(share));
  stream.share *= smooth(.13f, .19f, f->cam.cy / f->cam.f); // gone when the camera looks closely
  stream.speed = len(fly.drifting);
  if (stream.speed < 1)
    stream.share = 0;
  if (stream.share <= 0)
    return;
  stream.way = mul(fly.drifting, -1 / stream.speed);
  stream.side = norm(cross(stream.way, sky.pole)); // our way never comes near the pole
  stream.up = cross(stream.side, stream.way);
  stream.gone = fly.flown + dot(f->cam.o, stream.way);
  stream.dark = smooth(T_ECLIPSE - .2f, T_ECLIPSE + .4f, fly.T) *
                smooth(T_ECLIPSE_OVER + 1.3f, T_ECLIPSE_OVER, fly.T);
  stream.ahead = smooth(T_LEAVING + 2, T_PILLARS - 1, fly.T);
  stream.pixel = 1 / f->cam.f;
}

// Of all things that may be there, is this one? 0..1, so that none comes or goes at once. r: its
// random number
static float there(float r) { return smooth(0, .12f, 1.12f * stream.share - r); }

// How calm it is near the points where all lines run together, before us and behind us. off: the
// sine of the angle to our way
static float in_flow(float off) { return smooth(.06f, .34f, off); }

#define LIGHTEST 4 // of these tones
static V stream_tone(int i) {
  static const V usual[] = {{.190f, .125f, .400f}, {.150f, .135f, .410f}, {.235f, .150f, .420f},
                            {.130f, .190f, .440f}, {.330f, .270f, .620f}},
                 ahead[] = {{.075f, .190f, .370f}, {.080f, .270f, .390f}, {.130f, .150f, .390f},
                            {.140f, .430f, .470f}, {.960f, .750f, .420f}};
  V c = mix(usual[i], ahead[i], stream.ahead);
  return mix(c, v3(.084f, .056f, .200f), stream.dark);
}

// ahead: the cosine of the angle to our way; round: 0..1 about it
static V on_wall(const Tube *b, float ahead, float off, float round, V c, float much) {
  float width = TURN * b->r / b->rows, place = b->place * width, across = round * b->rows;
  int row = (int)across;
  float f = across - row, pixel = stream.pixel * b->r / off; // metres
  float s = (b->r * ahead / off + stream.gone) / place + 9 * rnd(row, 1, b->seed);
  // When we rush, a stroke gets so long that half of it lies over itself in the next picture.
  float least = 2 * stream.speed / FPS / place;
  int here = floori(s), before = (int)(least + .25f);
  for (int n = here - before; n <= here; n++) {
    float is = there(rnd(row, n, b->seed) / b->often);
    if (is <= 0)
      continue;
    float half = lerp(.22f, .5f, rnd(row, n, b->seed + 1)) * width;
    float from = n + .25f * rnd(row, n, b->seed + 2), to = n + 1 - .25f * rnd(row, n, b->seed + 3);
    to = fmaxf(to, from + least);
    float aside = (f - .5f) * width / half; // -1..1 across the stroke
    if (fabsf(aside) > 1.2f)
      continue;
    // It is round where it begins. At its end, where the pen left in haste, it frays.
    float q = fminf(fabsf(aside), 1), begins = (s - from) * place - half * (1 - sqrtf(1 - q * q));
    float hair = aside * 3.5f + 5, point = fabsf(2 * (hair - floorf(hair)) - 1);
    float frayed = 2.4f * rnd((int)hair, 8 * row + (n & 7), b->seed + 4) + .6f * point;
    float along = fminf(begins, (to - s) * place - frayed * half);
    float in = clamp(fminf(half * (1 - fabsf(aside)), along * off) / pixel + .5f, 0, 1);
    int tone = (int)(rnd(n, row, b->seed + 7) * 4.6f);
    float hides = tone == LIGHTEST ? lerp(b->strong, .92f, stream.ahead) : b->strong;
    c = mix(c, mul(stream_tone(tone), ink_at(.5f + .5f * aside, row, n, b->seed + 8)),
            in * is * much * hides);
  }
  return c;
}

static V in_the_stream(V d, V c) {
  float x = dot(d, stream.side), y = dot(d, stream.up), off = hypotf(x, y), much = in_flow(off);
  if (stream.share <= 0 || much <= 0)
    return c;
  // It must not hide the river of stars, nor lie like dirt on the light of the nebula.
  float bright = c.x + c.y + c.z;
  much *= lerp(1, .45f, smooth(.5f, 1.4f, bright)) * smooth(2.1f, 1.6f, bright);
  float ahead = dot(d, stream.way), round = clamp(atan2f(y, x) / TURN + .5f, 0, .99999f);
  for (int i = 0; i < COUNT(tube); i++)
    c = on_wall(&tube[i], ahead, off, round, c, much);
  return c;
}

V space_colour(const Frame *f, V d) {
  V c = sky_colour_at(d);
  if (fly.T > T_LEAVING)
    c = pillars_colour(f, d, c);
  return in_the_rays(d, in_the_stream(d, c));
}

V paint_space(const Frame *f, Spot *s) {
  s->glow = 1;
  V ray = norm(sub(s->p, f->cam.o));
  return even(f, s, fly.T < EARTH_GONE ? outside(f, ray) : space_colour(f, ray));
}

// A sheet far behind everything. At this depth the engine's stroke has one width, in the middle
// between two steps, so it is painted once.
static float far_away(const Frame *f) {
  return ldexpf(1.27f, 11) * f->cam.f / (f->cam.cy / 540) / 15;
}

float before_sky(const Frame *f, V *p) {
  V way = sub(*p, f->cam.o);
  float far = len(way), half = .45f * far_away(f); // up to there nothing changes
  float k = far > half ? half * (2 - half / far) / far : 1;
  *p = mad(f->cam.o, way, k);
  return k;
}

void backdrop(Frame *f) {
  sky_now(f);
  stream_now(f);
  pillars_now();
  const Cam *c = &f->cam;
  float z = far_away(f);
  V mid = mad(c->o, c->F, z), x = mul(c->R, 1.2f * z * c->cx / c->f),
    y = mul(c->U, 1.2f * z * c->cy / c->f), n = mul(c->F, -1), o = {0};
  V p[4] = {sub(sub(mid, x), y), sub(add(mid, x), y), add(add(mid, x), y), add(sub(mid, x), y)};
  tri(f, p[0], p[1], p[2], n, n, n, o, o, o, (Part){.mat = SPACE});
  tri(f, p[0], p[2], p[3], n, n, n, o, o, o, (Part){.mat = SPACE});
}

// ---- stars ----------------------------------------------------------------------
// They stand still on the sky, each with its own size. Some stand in loose groups; most of the
// river's come out with it, the faintest last.
static V sky_dir(float s, float t) { // the other way round, without the waves
  return add(mul(sky.pole, sinf(t)),
             mul(add(mul(sky.to, cosf(s)), mul(sky.side, sinf(s))), cosf(t)));
}

static void star(Frame *f, V d, float size, float r) {
  if (dot(d, f->cam.F) < .1f || size < .2f)
    return;
  V p = mad(f->cam.o, d, far_away(f) / dot(d, f->cam.F));
  if (!seen(f, p, 0))
    return;
  size *= sky.stars * dark_sky(d);
  if (fly.T > T_LEAVING && size > .15f)
    size *= 1 - pillars_hide(d);
  if (size > .15f)
    draw_disc(f, p, 0, r < .5f ? mix(PAPER_WHITE, v3(.45f, .36f, .72f), .45f) : PAPER_WHITE, size);
}

void stars(Frame *f) {
  enum { EVERYWHERE = 1000, IN_RIVER = 12000 };
  for (int i = 0; i < EVERYWHERE; i++) {
    int first = i - i % 7; // some stand near the first of their seven, the others anywhere
    float a = i > first && rnd(i, 3, 90) < .55f ? .02f + .14f * rnd(i, 4, 90) : 0;
    int from = a > 0 ? first : i;
    float z = 2 * rnd(from, 1, 90) - 1, turn = TURN * rnd(from, 2, 90);
    V d = v3(sqrtf(1 - z * z) * cosf(turn), z, sqrtf(1 - z * z) * sinf(turn));
    if (a > 0) {
      float w = 2 * rnd(i, 1, 90) - 1, b = TURN * rnd(i, 2, 90);
      d = norm(mad(d, v3(sqrtf(1 - w * w) * cosf(b), w, sqrtf(1 - w * w) * sinf(b)), a));
    }
    float r = rnd(i, 5, 90);
    star(f, d, (1.15f + 1.2f * r * r + 3.2f * powf(r, 22)), r);
  }
  for (int i = 0; i < IN_RIVER && sky.river > 0; i++) {
    int first = rnd(i, 3, 340) < .45f ? i : i - i % 6;
    float s = 3.1416f * (2 * rnd(first, 1, 340) - 1), t = .8f * (rnd(first, 2, 340) - .5f), rose;
    if (first != i) {
      float a = TURN * rnd(i, 4, 340), b = .045f * rnd(i, 5, 340);
      s += b * cosf(a), t += b * sinf(a);
    }
    if (rnd(i, 7, 340) > .03f + .50f * smooth(-.1f, 1.1f, river_at(s, t, &rose)))
      continue;
    float r = rnd(i, 6, 340), out = smooth(.95f - r, 1.35f - r, sky.river);
    star(f, sky_dir(s, t), (1.1f + 1.5f * r * r + 3.4f * powf(r, 14)) * out, r);
  }
}

// ---- streaks --------------------------------------------------------------------
// Near us thin streaks of light rush past, over everything. They too stand still in space, in a
// long box round the camera: what leaves it behind us comes in again far ahead, where one does not
// see it. Each is as long as its way in a moment.
static float in_box(float x, float size) { return x - size * floorf(x / size + .5f); }

void dust(Frame *f) {
  enum { STREAKS = 1300 };
  static const V pale[] = {{.84f, .82f, 1}, {.93f, .95f, 1}, {.70f, .74f, 1}, {1, .88f, .66f}};
  const float wide = 70, deep = 210, close = .5f; // metres
  if (stream.share <= 0 || stream.dark >= 1)
    return;
  V turning = mul(sub(camera_place(fly.T + .05f), camera_place(fly.T - .05f)), 10);
  V speed = sub(mul(stream.way, -stream.speed), turning);
  V half = mul(speed, lerp(.0125f, 1 / FPS, smooth(200, 700, stream.speed)));
  float x0 = dot(f->cam.o, stream.side), y0 = dot(f->cam.o, stream.up);
  for (int i = 0; i < STREAKS; i++) {
    float x = in_box(rnd(i, 1, 380) * wide - x0, wide), k = rnd(i, 4, 380),
          y = in_box(rnd(i, 2, 380) * wide - y0, wide),
          z = in_box(rnd(i, 3, 380) * deep - stream.gone, deep);
    float beside = hypotf(x, y), off = beside / hypotf(beside, z);
    float shows = there(rnd(i, 5, 380)) * (1 - stream.dark) * lerp(.5f, .95f, k) * in_flow(off) *
                  smooth(3, 8, beside) * smooth(.5f * wide, .32f * wide, beside) *
                  smooth(.5f * deep, .38f * deep, fabsf(z)); // it comes and goes unseen
    if (shows < .03f)
      continue;
    V p = add(mul(stream.way, z), add(mul(stream.side, x), mul(stream.up, y)));
    V a = sub(p, half), b = add(p, half);
    float za = dot(a, f->cam.F), zb = dot(b, f->cam.F);
    if (za < close && zb < close)
      continue;
    if (za < close)
      a = mix(a, b, (close - za) / (zb - za));
    else if (zb < close)
      b = mix(b, a, (close - zb) / (za - zb));
    V c = mix(pale[(int)(rnd(i, 6, 380) * 3.6f)], v3(1, .84f, .56f), .8f * stream.ahead);
    draw_line(f, add(f->cam.o, a), add(f->cam.o, b), .022f * lerp(.6f, 1.4f, k), c,
              (Pen){.min = 1.6f, .fade = 1 - shows, .taper = 1});
  }
}

// ---- balls ----------------------------------------------------------------------
void ball_axes(Ball *b, V north, V to, float longitude) {
  b->north = norm(north);
  V a = norm(mad(to, b->north, -dot(to, b->north))), east = cross(a, b->north);
  float c = cosf(longitude), s = sinf(longitude);
  b->noon = mad(mul(a, c), east, -s);
  b->dusk = mad(mul(east, c), a, s);
}

// Directions across an axis that never lies along it.
static void across_axis(V axis, V *x, V *y) {
  *x = norm(cross(axis, fabsf(axis.y) < .8f ? v3(0, 1, 0) : v3(1, 0, 0)));
  *y = cross(axis, *x);
}

static V own_to_world(const Ball *b, V d) {
  return add(mul(b->noon, d.x), add(mul(b->dusk, d.y), mul(b->north, d.z)));
}

V on_ball(const Ball *b, float latitude, float longitude) {
  float c = cosf(latitude), l = longitude + b->turn;
  return own_to_world(b, v3(c * cosf(l), c * sinf(l), sinf(latitude)));
}

void ball(Frame *f, const Ball *b) {
  enum { AROUND = 360, DOWN = 20 };
  if (now.n_balls == MAX_BALLS || !seen(f, b->at, b->r))
    return;
  V o = {0}, to = sub(f->cam.o, b->at);
  float far = len(to), low = b->r / far; // cosine of the angle to the edge we see
  if (far <= b->r)
    return;
  Part p = {b->mat, .id = now.n_balls * 16};
  now.ball[now.n_balls++] = *b;
  to = mul(to, 1 / far);
  V x, y, n[2][AROUND + 1];
  across_axis(to, &x, &y);
  V behind = add(b->at, mul(add(mul(to, low), mul(add(x, mul(y, .37f)), .3f)), b->r));
  for (int j = 0; j <= DOWN; j++) {
    float a = acosf(low) * sinf(j * TURN / 4 / DOWN), c = cosf(a), s = sinf(a);
    for (int i = 0; i <= AROUND; i++) {
      float at = (i % AROUND) * TURN / AROUND;
      n[1][i] = add(mul(to, c), add(mul(x, s * cosf(at)), mul(y, s * sinf(at))));
    }
    for (int i = 0; i < AROUND && j; i++) {
      V q[4] = {n[0][i], n[0][i + 1], n[1][i + 1], n[1][i]}, w[4];
      for (int k = 0; k < 4; k++)
        w[k] = mad(b->at, q[k], b->r);
      if (j > 1)
        tri(f, w[0], w[1], w[2], q[0], q[1], q[2], o, o, o, p);
      tri(f, w[0], w[2], w[3], q[0], q[2], q[3], o, o, o, p);
      if (j == DOWN) // closes hairline cracks from behind, with edges that lie elsewhere
        tri(f, behind, w[2], w[3], to, to, to, o, o, o, p);
    }
    for (int i = 0; i <= AROUND; i++)
      n[0][i] = n[1][i];
  }
}
