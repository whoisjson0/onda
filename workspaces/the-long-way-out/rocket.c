// rocket.c: see rocket.h and stages.h. First how the skins are painted, then the shapes, then what
// lets go, then the engines.
#include "story.h"
#include "fire.h"

#define R2 2.135f   // metres: radius of the nose section
#define APART 3.05f // from the middle line to that of a booster
#define JOINT 22.2f // height where the two stages part
#define SPLIT 31.1f // where the nose section stands on the second stage
#define COLLAR 33.2f // top of the collar in which the Centaur stands
#define TOP 48.8f

static struct { // what paint needs to know in this picture
  Stance at[N_BODIES];
  V sun[N_BODIES], bounce[N_BODIES]; // both lights in the body's own directions
  V glow;                            // the second light in the world
  int on[N_BODIES];                  // 1: it has not let go yet
  int closed;                        // 1: the two halves of the nose stand together
  float glare[N_BODIES];             // 0..1: a fire burns before its upper end
  float heat[N_BODIES];              // 0..1: of its nozzles
  float day;                         // 0 the gold of sunrise, 1 the white of space
  float veil;                        // 0..1: how much the bright air below lights its shaded side
  float side;                        // how squarely a stroke must face the second light
  float soot;                        // metres it has crept up from the nozzles
  float fire;                        // 0..1: the boosters burn and light what is above them
} rocket;

static float since(float T) { return fly.T - T; }

// ---- colours ---------------------------------------------------------------------
typedef enum { GLEAM, LIT, HALF, SHADE, DEEP, BOUNCE, TONES } Tone;
enum { WHITE, BAND, STEEL, INNER, GOLDEN, N_PAINTS };
static const V sunrise[N_PAINTS][TONES] = {
    [WHITE] = {{1, .97f, .86f}, {1, .89f, .68f}, {1, .70f, .56f}, {.62f, .43f, .77f},
               {.36f, .24f, .60f}, {.93f, .54f, .60f}},
    [BAND] = {{.60f, .31f, .52f}, {.55f, .27f, .49f}, {.42f, .20f, .47f}, {.25f, .14f, .43f},
              {.15f, .09f, .33f}, {.46f, .20f, .42f}},
    [STEEL] = {{1, .84f, .70f}, {.94f, .68f, .58f}, {.66f, .40f, .56f}, {.35f, .21f, .51f},
               {.20f, .12f, .38f}, {.72f, .36f, .48f}},
    [INNER] = {{1, .93f, .84f}, {1, .84f, .74f}, {.92f, .62f, .66f}, {.52f, .36f, .70f},
               {.32f, .20f, .55f}, {.80f, .46f, .58f}},
    [GOLDEN] = {{1, .86f, .48f}, {1, .74f, .36f}, {.88f, .48f, .36f}, {.46f, .25f, .46f},
                {.28f, .15f, .36f}, {.74f, .36f, .42f}},
};
static const V daylight[N_PAINTS][TONES] = {
    [WHITE] = {{1, .99f, .96f}, {.97f, .95f, .95f}, {.80f, .76f, .95f}, {.53f, .45f, .81f},
               {.31f, .24f, .60f}, {.50f, .54f, .92f}},
    [BAND] = {{.50f, .34f, .63f}, {.45f, .29f, .59f}, {.33f, .21f, .52f}, {.21f, .13f, .42f},
              {.13f, .08f, .32f}, {.24f, .20f, .52f}},
    [STEEL] = {{.94f, .86f, .90f}, {.82f, .72f, .82f}, {.55f, .44f, .66f}, {.30f, .21f, .48f},
               {.17f, .11f, .34f}, {.32f, .32f, .62f}},
    [INNER] = {{1, .95f, .88f}, {.98f, .87f, .84f}, {.82f, .67f, .84f}, {.52f, .40f, .74f},
               {.32f, .22f, .56f}, {.46f, .46f, .84f}},
    [GOLDEN] = {{1, .90f, .56f}, {1, .78f, .38f}, {.84f, .52f, .38f}, {.44f, .27f, .48f},
                {.25f, .15f, .36f}, {.42f, .34f, .62f}},
};

static V colour_of(int paint, int tone) {
  V c = mix(sunrise[paint][tone], daylight[paint][tone], rocket.day);
  if (tone == SHADE && paint == WHITE)
    c = mix(c, mix(v3(.98f, .62f, .80f), v3(.86f, .82f, 1), rocket.day), .5f * rocket.veil);
  return c;
}

// ---- what is drawn on the skins ---------------------------------------------------
typedef struct {
  int paint;
  float line;  // 0..1: a drawn line covers this place
  float shift; // a panel is a little lighter or darker than its neighbours
} Drawn;

// How much of a line of this width covers a place so far from its middle; px: pixels a metre.
// Too thin to be seen, it fades away.
static float line_at(float off, float wide, float px) {
  float half = fmaxf(wide * px, 1.2f) / 2;
  return clamp(half - fabsf(off) * px + .5f, 0, 1) * smooth(.12f, .7f, wide * px);
}

static float from_nearest(float x, float step) { // signed distance to the next multiple of step
  return x - step * floori(x / step + .5f);
}

// A row of rivets on both sides of such a ring. Only from close by does one see them.
static float rivets(float y, float a, float from, float step, float px) {
  float up = fabsf(fabsf(from_nearest(y - from, step)) - .12f) - .02f;
  float off = hypotf(fmaxf(up, 0), from_nearest(a, TURN / 60) * R1);
  return clamp((.020f - off) * px + .5f, 0, 1) * smooth(1.3f, 2.2f, .020f * px);
}

// Rings between two heights, and straight lines up the body between them.
static float panels(float y, float a, float from, float step, float wide, float px, int seed,
                    int *which) {
  int row = floori((y - from) / step), sector;
  float turn = TURN / 8, shifted = a + turn * .5f * (row & 1);
  sector = floori(shifted / turn + .5f) & 7;
  *which = row * 16 + sector + seed * 512;
  float up = rnd(*which, 5, 330) < .6f ? line_at(from_nearest(shifted, turn) * R1, wide, px) : 0;
  up = fmaxf(up, .7f * rivets(y, a, from, step, px));
  return fmaxf(line_at(from_nearest(y - from, step), wide, px), up);
}

// The outline of a small door with round corners: its middle and half sizes, in metres.
static float door(float x, float y, float wide, float high, float px) {
  float r = .08f, a = fabsf(x) - wide + r, b = fabsf(y) - high + r;
  float off = hypotf(fmaxf(a, 0), fmaxf(b, 0)) + fminf(fmaxf(a, b), 0) - r;
  return line_at(off, .03f, px);
}

static Drawn drawn_on(int piece, float a, float y, float px) {
  Drawn d = {WHITE, 0, 0};
  int which = piece;
  switch (piece) {
  case FIRST_SKIN:
    d.line = panels(y, a, 4.3f, 2.8f, .035f, px, 1, &which);
    d.line = fmaxf(d.line, door((a - 1.75f) * R1, y - 15.3f, .30f, .45f, px));
    if (y < 4.3f || (y > 12.7f && y < 13.1f) || y > 21.2f)
      d.paint = BAND;
    if (y > 21.35f && y < 22.05f && fabsf(from_nearest(a, TURN / 16)) < .125f)
      d.line = 1; // the vents
    break;
  case SECOND_SKIN:
    d.line = panels(y, a, 23.3f, 2.45f, .035f, px, 2, &which);
    d.line = fmaxf(d.line, door((a - 1.5f) * R1, y - 24.4f, .26f, .38f, px));
    if (y < 23.3f || (y > 30.65f && y < SPLIT) || y > 32.8f)
      d.paint = BAND;
    if (y > SPLIT)
      d.line = line_at(from_nearest(a, TURN / 32) * R1, .05f, px); // the collar has folds
    break;
  case NOSE_SKIN: {
    float seam = from_nearest(a - TURN / 4, TURN / 2) * R2; // here the two halves part
    d.line = panels(y, a, 32.9f, 2.6f, .04f, px, 3, &which);
    d.line = fmaxf(d.line, line_at(seam, .06f, px));
    if (fabsf(seam) < .15f && fabsf(from_nearest(y, .9f)) < .07f)
      d.line = fmaxf(d.line, .8f * smooth(2, 5, px * .14f)); // its latches
    if ((y > 32.9f && y < 33.7f) || (y > 42.85f && y < 43.3f))
      d.paint = BAND;
    break;
  }
  case NOSE_INSIDE: { // a few strong ribs across, two stringers up each half
    float up = from_nearest(a - TURN / 12, TURN / 6) * R2;
    d.line = fmaxf(line_at(from_nearest(y - .7f, 2.6f), .20f, px), line_at(up, .10f, px));
    d.paint = INNER;
    which = floori((y - .7f) / 2.6f + .5f) + 90;
    break;
  }
  case BOOSTER_SKIN: { // five drums on one another
    float seam = from_nearest(y - 5.4f, 3.6f);
    if (y > 4 && y < 24)
      d.line = fmaxf(line_at(seam - .10f, .05f, px), line_at(seam + .10f, .05f, px));
    which = floori((y - 5.4f) / 3.6f) + 40;
    if (y < 3.1f)
      d.paint = BAND;
    break;
  }
  case BELL:
    d.paint = STEEL;
    d.line = line_at(from_nearest(y, .42f), .04f, px);
    break;
  case BELL_INSIDE: d.paint = STEEL; break;
  case WELL:
    d.paint = STEEL;
    d.line = line_at(from_nearest(a, TURN / 12) * .9f, .06f, px);
    break;
  case CENTAUR_SKIN:
    d.line = panels(y, a, 32.2f, 2, .03f, px, 4, &which);
    if ((y > 32.2f && y < 32.55f) || (y > 37.7f && y < 38.2f))
      d.paint = BAND;
    break;
  case CENTAUR_TOP: d.paint = BAND; break;
  case MOTOR_CASE: d.paint = GOLDEN; break;
  case UNDERSIDE: case FLAT_DARK: d.paint = BAND; break;
  case FLAT_STEEL: d.paint = STEEL; break;
  case FLAT_GOLD: d.paint = GOLDEN; break;
  default: break;
  }
  d.shift = .16f * (rnd(which, piece, 331) - .5f);
  return d;
}

// ---- light -----------------------------------------------------------------------
static V in_body(int body, V p) { // a place in the world, in the body's own metres
  const Stance *at = &rocket.at[body];
  V d = sub(p, at->o);
  return v3(dot(d, at->x), dot(d, at->y), dot(d, at->z));
}

// Metres from a place on a body to the skin of the next one beside it.
static float to_neighbour(int body, V p) {
  if (body == FIRST) {
    V s = in_body(SOUTH, p), n = in_body(NORTH, p);
    return s.y > 25.9f ? 9 : fminf(hypotf(s.x, s.z), hypotf(n.x, n.z)) - R1;
  }
  if (body == SOUTH || body == NORTH) {
    V q = in_body(FIRST, p);
    return hypotf(q.x, q.z) - (q.y > 32 ? R2 : R1);
  }
  return 9;
}

// The bodies that may throw a shadow on another one: radius, from, to.
typedef struct { int body; float r, from, to; } Post;
static const Post posts[] = {{FIRST, R1, 3.3f, JOINT}, {SECOND, R1, JOINT, SPLIT},
                             {HALF_SOUTH, R2, 32.9f, 46}, // the whole nose, while it is closed
                             {SOUTH, R1, 2, 25}, {NORTH, R1, 2, 25}};

// Does the way from here to the sun pass through another body, wherever it is by now?
static int in_shadow(int body, V place) {
  for (int i = 0; i < COUNT(posts); i++) {
    const Post p = posts[i];
    int nose = p.body == HALF_SOUTH && (body >= HALF_SOUTH || !rocket.closed);
    if (p.body == body || nose)
      continue;
    V s = rocket.sun[p.body], q = in_body(p.body, place);
    float flat = hypotf(s.x, s.z) + 1e-5f, ux = s.x / flat, uz = s.z / flat, rise = s.y / flat;
    float ahead = -q.x * ux - q.z * uz, off = fabsf(q.z * ux - q.x * uz);
    if (ahead <= 0 || off >= p.r)
      continue;
    float in = ahead - sqrtf(p.r * p.r - off * off), y = q.y + fmaxf(in, 0) * rise;
    if (in > .02f && y > p.from && y < p.to)
      return 1;
  }
  return 0;
}

// Inside a half of the nose: does its own wall stand between here and the sun?
static int own_wall(int body, V q) {
  V s = rocket.sun[body];
  float way = -2 * (q.x * s.x + q.z * s.z) / (s.x * s.x + s.z * s.z + 1e-6f);
  V out = mad(q, s, way);
  return way < .01f ||
         ((body == HALF_SOUTH ? out.x > 0 : out.x < 0) && out.y > SPLIT && out.y < TOP);
}

// ---- strokes on the skins ----------------------------------------------------------
#define ROWS (16 * .70711f / TURN) // to a radian: at every width the rows close round a body
#define NIB 15.f                   // width of a stroke in the picture, in 1/1080 of its height
#define FIRE_WHITE v3(1, .94f, .70f)
#define FIRE_ORANGE v3(1, .60f, .34f)

// Pieces beside the body's axis: their own radius, for the width of strokes. 0: on the axis.
static const float own_radius[N_PIECES] = {[SIDE_TANK] = .40f, [BELL] = .70f, [BELL_INSIDE] = .70f,
                                           [MOTOR_CASE] = .40f};

typedef struct { float lip, throat; } Bell;
static const Bell bells[N_BODIES] = {
    [FIRST] = {0, FIRST_THROAT},
    [SECOND] = {SECOND_LIP, SECOND_THROAT},
    [SOUTH] = {0, BOOSTER_THROAT},
    [NORTH] = {0, BOOSTER_THROAT},
    [CENTAUR] = {CENTAUR_LIP, CENTAUR_THROAT},
    [MOTOR] = {PARTING, MOTOR_THROAT}};

static int is_flat(int piece) { return piece >= FLAT_WHITE; }

static V skin(const Spot *s, int body, int piece, float width, float px) {
  const Stance *at = &rocket.at[body];
  float a = s->local.x, y = s->local.y, rows = is_flat(piece) ? 1 : ROWS;
  Stroke k = stroke_of(y, a * rows, width, 13, 0, .9f, 300 + piece * 16 + body);
  float own = k.t / rows, luck = k.r - .5f;
  V sun = rocket.sun[body], bounce = rocket.bounce[body], q = in_body(body, s->p);
  V n = v3(dot(s->n, at->x), dot(s->n, at->y), dot(s->n, at->z)), mid = q;
  if (!is_flat(piece)) { // a whole stroke takes the light of its middle line
    float out = sqrtf(fmaxf(1 - n.y * n.y, 0)), r = hypotf(q.x, q.z);
    if (n.x * cosf(a) + n.z * sinf(a) < 0)
      out = -out;
    n = v3(out * cosf(own), n.y, out * sinf(own));
    if (own_radius[piece] <= 0)
      mid = v3(r * cosf(own), q.y, r * sinf(own));
  }
  Drawn d = drawn_on(piece, a, y + .10f * k.own, px);
  float light = dot(n, sun) + d.shift * .5f + .13f * luck;
  int tone = light > .80f ? GLEAM : light > .34f ? LIT : light > .05f ? HALF : SHADE;
  if (tone != SHADE &&
      (piece == NOSE_INSIDE ? own_wall(body, q) : s->shadow || in_shadow(body, s->p)))
    tone = SHADE;
  if (tone == SHADE) {
    if (light < -.62f)
      tone = DEEP;
    if (dot(n, bounce) + .22f * luck > rocket.side)
      tone = BOUNCE;
    if (to_neighbour(body, on_stance(at, mid)) < .55f + .3f * luck)
      tone = DEEP;
  }
  V c = colour_of(d.paint, tone);
  if (k.r < .16f && tone < DEEP) // here and there a stroke of the next marker
    c = mix(c, colour_of(d.paint, tone + 1), tone == SHADE ? .35f : .28f);
  else if (k.r > .93f && tone > GLEAM)
    c = mix(c, colour_of(d.paint, tone == BOUNCE ? SHADE : tone - 1), .25f);
  if (piece == CENTAUR_SKIN && d.paint == WHITE && tone <= HALF && k.r > .45f && k.r < .75f)
    c = mix(c, v3(.80f, .92f, 1), .8f); // frost
  if (d.line > 0)
    c = mix(c, colour_of(BAND, tone <= LIT ? HALF : SHADE), d.line * (tone <= LIT ? .55f : .75f));

  float low = body == FIRST || body == SOUTH || body == NORTH ? q.y : 99; // over the nozzles
  if (piece != BELL_INSIDE && low < rocket.soot * (.35f + 1.1f * k.r))
    c = mix(c, tone <= HALF ? v3(.62f, .30f, .50f) : v3(.22f, .12f, .36f), .55f);
  if (tone >= SHADE && rocket.fire > 0 && low < 7 * rocket.fire * (k.r - .15f))
    c = mix(c, FIRE_ORANGE, .55f);
  if (rocket.glare[body] > 0) { // a fire burns before its open end
    float top = body == FIRST ? JOINT : COLLAR;
    float lit = rocket.glare[body] * (piece == WELL ? 1.3f : smooth(top - 10, top - 1, q.y + luck));
    lit += .3f * luck;
    V near = body == FIRST ? FIRE_WHITE : v3(1, 1, 1);
    V far = body == FIRST ? FIRE_ORANGE : v3(.90f, .88f, 1);
    c = lit > .75f ? mix(c, near, .85f) : lit > .4f ? mix(c, far, .7f) : c;
  }
  if (piece == BELL_INSIDE) { // hottest in the throat
    float in = clamp((k.s - bells[body].lip) / (bells[body].throat - bells[body].lip), 0, 1);
    float hot = rocket.heat[body] * (.60f + .75f * in) + .36f * luck;
    c = hot > .98f ? v3(1, .97f, .84f) : hot > .72f ? v3(1, .82f, .40f)
        : hot > .44f ? v3(1, .50f, .24f) : hot > .22f ? v3(.62f, .20f, .30f) : c;
  }
  return mul(c, k.ink);
}

V rocket_paint(const Frame *f, Spot *s) {
  int body = s->id >> 12, piece = s->id >> 4 & 255;
  s->glow = 1;
  float metre = s->dist / f->cam.f, width = NIB * f->cam.cy / 540 * metre; // metre: of a pixel
  if (!is_flat(piece)) {
    const Stance *at = &rocket.at[body];
    V p = sub(s->p, at->o);
    float r = own_radius[piece];
    if (r <= 0)
      r = fmaxf(len(mad(p, at->y, -dot(p, at->y))), .05f);
    width *= ROWS / r;
  }
  Widths w = widths_for(width);
  V c = {0, 0, 0};
  for (int i = 0; i < 2; i++)
    if (w.share[i] > 0)
      c = mad(c, skin(s, body, piece, w.width[i], 1 / metre), w.share[i]);
  return even(f, s, c);
}

// ---- poses -------------------------------------------------------------------------
V along_stance(const Stance *a, V q) {
  return add(mul(a->x, q.x), add(mul(a->y, q.y), mul(a->z, q.z)));
}
V on_stance(const Stance *a, V q) { return add(a->o, along_stance(a, q)); }

static V spun(V v, V axis, float a) { // round an axis of length 1
  float c = cosf(a), s = sinf(a);
  return add(add(mul(v, c), mul(cross(axis, v), s)), mul(axis, dot(axis, v) * (1 - c)));
}

Stance leaning(Stance a, V point, V way, float roll, float angle) {
  V axis = norm(mad(cross(a.y, along_stance(&a, way)), a.y, roll)), p = on_stance(&a, point);
  return (Stance){add(p, spun(sub(a.o, p), axis, angle)), spun(a.x, axis, angle),
                  spun(a.y, axis, angle), spun(a.z, axis, angle)};
}

static float gained(float from, float to, float pull) { // metres won by one burn
  float burnt = clamp(fly.T - from, 0, fmaxf(to - from, 0)), after = fmaxf(fly.T - to, 0);
  return pull * burnt * (.5f * burnt + after);
}

float left_behind(float from, float push, float pull) {
  const float kick = 4.4f, slow = .1f; // m/s2 of the probe's motor; seconds a spring takes
  float t = fmaxf(fly.T - from, 0);
  return push * (t - slow * (1 - expf(-t / slow))) + gained(from, T_SILENCE, pull) +
         gained(fmaxf(from, T_KICK), T_BURNT, kick);
}

Stance foot_along(V up, V south) {
  up = norm(up);
  south = norm(mad(south, up, -dot(south, up)));
  return (Stance){mul(up, -PROBE_UP), south, up, cross(up, south)};
}

Stance rocket_foot(float T) {
  Flight then = flight_at(T);
  return foot_along(then.up, then.south);
}

Stance loose_foot(float from) { // it had the sway of its last moment, and comes to rest from it
  Stance then = rocket_foot(fminf(fly.T, from));
  float calm = smooth(0, .3f, fly.T - from);
  return foot_along(mix(then.y, fly.steady_up, calm), mix(then.x, fly.steady_south, calm));
}

const Stance *body_at(Body body) { return &rocket.at[body]; }

void put_body(Body body, Stance a) {
  rocket.at[body] = a;
  rocket.sun[body] = v3(dot(fly.sun, a.x), dot(fly.sun, a.y), dot(fly.sun, a.z));
  rocket.bounce[body] = v3(dot(rocket.glow, a.x), dot(rocket.glow, a.y), dot(rocket.glow, a.z));
}

// ---- shapes ------------------------------------------------------------------------
static Part part_of(Body body, Piece piece) {
  return (Part){ROCKET_SKIN, 0, body << 12 | piece << 4, 0};
}

void turned_body(Frame *f, Body body, Piece piece, const Stance *a, const Ring *ring, int n,
                 int sides, float from, float to, int by_radius) {
  Part part = part_of(body, piece);
  for (int j = 0; j + 1 < n; j++) {
    Ring lo = ring[j], hi = ring[j + 1];
    float high = hi.y - lo.y, l = hypotf(high, hi.r - lo.r) + 1e-6f;
    float out = high / l, up = (lo.r - hi.r) / l;
    int steps = 1 + (int)(l / 2.5f); // long thin triangles would lose exactness
    for (int m = 0; m < steps; m++) {
      float u[2] = {(float)m / steps, (m + 1.f) / steps}, y[2], r[2], x[2];
      for (int e = 0; e < 2; e++) {
        y[e] = lerp(lo.y, hi.y, u[e]);
        r[e] = lerp(lo.r, hi.r, u[e]);
        x[e] = lerp(lo.lean, hi.lean, u[e]);
      }
      V w[2][2], nn[2], q[2][2];
      for (int i = 0; i <= sides; i++) {
        float t = from + (to - from) * i / sides, c = cosf(t), s = sinf(t);
        nn[1] = along_stance(a, v3(out * c, up, out * s));
        for (int e = 0; e < 2; e++) {
          w[1][e] = on_stance(a, v3(x[e] + r[e] * c, y[e], r[e] * s));
          q[1][e] = v3(t, by_radius ? r[e] : y[e], 0);
        }
        if (i) {
          tri(f, w[0][0], w[1][0], w[1][1], nn[0], nn[1], nn[1], q[0][0], q[1][0], q[1][1], part);
          tri(f, w[0][0], w[1][1], w[0][1], nn[0], nn[1], nn[0], q[0][0], q[1][1], q[0][1], part);
        }
        nn[0] = nn[1];
        for (int e = 0; e < 2; e++)
          w[0][e] = w[1][e], q[0][e] = q[1][e];
      }
    }
  }
}
#define ROUND_FLAT(f, body, piece, a, ring) \
  turned_body(f, body, piece, a, ring, COUNT(ring), 48, 0, TURN, 1)

void body_block(Frame *f, Body body, Piece piece, const Stance *a, V centre, V half) {
  V e[3] = {v3(half.x, 0, 0), v3(0, half.y, 0), v3(0, 0, half.z)};
  Part part = part_of(body, piece);
  for (int k = 0; k < 3; k++) {
    V u = e[(k + 1) % 3], w = e[(k + 2) % 3];
    if (dot(w, w) > dot(u, u)) {
      V t = u;
      u = w, w = t;
    }
    float lu = len(u), lw = len(w), at = centre.y + 3.7f * k;
    for (int side = -1; side <= 1; side += 2) {
      V o = mad(centre, e[k], side), n = along_stance(a, mul(norm(e[k]), side));
      V p[4] = {sub(sub(o, u), w), sub(add(o, u), w), add(add(o, u), w), add(sub(o, u), w)};
      V l[4] = {v3(-lw, at - lu, 0), v3(-lw, at + lu, 0), v3(lw, at + lu, 0), v3(lw, at - lu, 0)};
      for (int i = 0; i < 4; i++)
        p[i] = on_stance(a, p[i]);
      tri(f, p[0], p[1], p[2], n, n, n, l[0], l[1], l[2], part);
      tri(f, p[0], p[2], p[3], n, n, n, l[0], l[2], l[3], part);
    }
  }
}

void body_bar(Frame *f, Body body, Piece piece, const Stance *a, V from, V to, float r) {
  enum { SIDES = 8 };
  Part part = part_of(body, piece);
  V way = sub(to, from), y = norm(way);
  V x = norm(cross(fabsf(y.y) < .8f ? v3(0, 1, 0) : v3(1, 0, 0), y)), z = cross(x, y);
  for (int i = 0; i < SIDES; i++) {
    float t[2] = {i * TURN / SIDES, (i + 1) * TURN / SIDES};
    V d[2], p[2][2];
    for (int e = 0; e < 2; e++) {
      d[e] = add(mul(x, cosf(t[e])), mul(z, sinf(t[e])));
      p[e][0] = on_stance(a, mad(from, d[e], r));
      p[e][1] = on_stance(a, mad(to, d[e], r));
      d[e] = along_stance(a, d[e]);
    }
    float l = len(way), u0 = t[0] * r, u1 = t[1] * r;
    tri(f, p[0][0], p[1][0], p[1][1], d[0], d[1], d[1], v3(u0, 0, 0), v3(u1, 0, 0), v3(u1, l, 0),
        part);
    tri(f, p[0][0], p[1][1], p[0][1], d[0], d[1], d[0], v3(u0, 0, 0), v3(u1, l, 0), v3(u0, l, 0),
        part);
  }
}

// ---- the pieces ----------------------------------------------------------------------
void cable_tunnel(Frame *f, Body body, float turn, float from, float to) {
  Stance a = *body_at(body);
  float c = cosf(turn), s = sinf(turn);
  V x = along_stance(&a, v3(c, 0, s)), z = along_stance(&a, v3(-s, 0, c));
  a.x = x, a.z = z;
  float half = (to - from) / 2, out = .12f; // metres that it stands out of the skin
  // where that is less than a pixel its flanks would flicker: from afar it sinks into the skin
  V middle = on_stance(&a, v3(R1, from + half, 0));
  out *= smooth(1, 1.35f, out * f->cam.f / len(sub(middle, f->cam.o)));
  if (out > 0)
    body_block(f, body, FLAT_WHITE, &a, v3(R1 + out / 2 - .03f, from + half, 0),
               v3(out / 2 + .03f, half, .13f));
}

static void first_stage(Frame *f) {
  const Stance *a = body_at(FIRST);
  static const Ring skin_of[] = {{3.3f, R1, 0}, {JOINT, R1, 0}},
                    under[] = {{3.7f, 0, 0}, {3.3f, R1, 0}},
                    bell[] = {{0, .60f, 0}, {.7f, .50f, 0}, {1.4f, .33f, 0},
                              {FIRST_THROAT, .16f, 0}, {2.3f, .26f, 0}, {2.9f, .26f, 0}},
                    hollow[] = {{FIRST_THROAT, 0, 0}, {FIRST_THROAT, .14f, 0}, {1.4f, .30f, 0},
                                {.7f, .47f, 0}, {.02f, .57f, 0}},
                    wall[] = {{JOINT, 1.46f, 0}, {20.2f, 1.46f, 0}}, // its open top
                    dome[] = {{20.2f, 1.46f, 0}, {20.7f, 1.2f, 0}, {21.05f, .75f, 0},
                              {21.2f, 0, 0}},
                    rim[] = {{JOINT, R1, 0}, {JOINT, 1.46f, 0}};
  ROUND_BODY(f, FIRST, FIRST_SKIN, a, skin_of);
  ROUND_FLAT(f, FIRST, UNDERSIDE, a, under);
  cable_tunnel(f, FIRST, DEG(62), 4.4f, 20.9f);
  cable_tunnel(f, FIRST, DEG(242), 4.4f, 20.9f);
  if (!rocket.on[FIRST]) {
    ROUND_BODY(f, FIRST, WELL, a, wall);
    ROUND_FLAT(f, FIRST, WELL, a, dome);
    ROUND_FLAT(f, FIRST, UNDERSIDE, a, rim);
  }
  for (int s = -1; s <= 1; s += 2) {
    Stance b = *a;
    b.o = mad(a->o, a->x, s * .72f);
    turned_body(f, FIRST, BELL, &b, bell, COUNT(bell), 24, 0, TURN, 0);
    turned_body(f, FIRST, BELL_INSIDE, &b, hollow, COUNT(hollow), 24, 0, TURN, 0);
    body_block(f, FIRST, FLAT_STEEL, a, v3(0, 2.75f, s * .62f), v3(.42f, .38f, .22f)); // the pumps
    for (int t = -1; t <= 1; t += 2) // what the engine hangs in
      body_bar(f, FIRST, FLAT_DARK, a, v3(s * .72f, 2.2f, 0), v3(s * 1.05f, 3.5f, t * .95f), .07f);
    body_bar(f, FIRST, FLAT_STEEL, a, v3(s * .3f, 2.6f, s * .62f), v3(s * .72f, 2, s * .1f), .09f);
  }
}

static void second_stage(Frame *f) {
  const Stance *a = body_at(SECOND);
  static const Ring skin_of[] = {{JOINT, R1, 0}, {SPLIT, R1, 0}},
                    bell[] = {{SECOND_LIP, .86f, 0}, {21.5f, .72f, 0}, {22.3f, .50f, 0},
                              {SECOND_THROAT, .22f, 0}},
                    hollow[] = {{SECOND_THROAT, 0, 0}, {SECOND_THROAT, .20f, 0}, {22.3f, .47f, 0},
                                {21.5f, .69f, 0}, {SECOND_LIP + .02f, .83f, 0}},
                    under[] = {{23.2f, 0, 0}, {22.9f, 1.46f, 0}, {JOINT, 1.46f, 0}, {JOINT, R1, 0}},
                    // on it a collar in which the Centaur stands
                    collar[] = {{SPLIT, 1.50f, 0}, {COLLAR, 1.50f, 0}},
                    top[] = {{COLLAR, 1.50f, 0}, {COLLAR, 1.42f, 0}, {29.6f, 1.42f, 0},
                             {29.9f, 0, 0}};
  ROUND_BODY(f, SECOND, SECOND_SKIN, a, skin_of);
  cable_tunnel(f, SECOND, DEG(62), 23.4f, 30.5f);
  cable_tunnel(f, SECOND, DEG(242), 23.4f, 30.5f);
  if (!rocket.on[FIRST]) {
    ROUND_BODY(f, SECOND, BELL, a, bell);
    ROUND_BODY(f, SECOND, BELL_INSIDE, a, hollow);
    ROUND_FLAT(f, SECOND, UNDERSIDE, a, under);
  }
  if (since(T_NOSE) > 0) {
    ROUND_FLAT(f, SECOND, WELL, a, top);
    ROUND_BODY(f, SECOND, SECOND_SKIN, a, collar);
  }
}

static const Ring nose[] = {{SPLIT, R1, 0},    {32.9f, R2, 0},    {43.3f, R2, 0},
                            {45.4f, 1.75f, 0}, {47.2f, 1.16f, 0}, {48.1f, .74f, 0},
                            {48.5f, .47f, 0},  {48.72f, .24f, 0}, {TOP, 0, 0}};
static float nose_radius(float y) {
  int i = 0;
  while (i < COUNT(nose) - 2 && y > nose[i + 1].y)
    i++;
  return lerp(nose[i].r, nose[i + 1].r, (y - nose[i].y) / (nose[i + 1].y - nose[i].y));
}

static void nose_half(Frame *f, Body body) {
  enum { N = COUNT(nose) };
  const float thick = .08f;
  const Stance *a = body_at(body);
  float from = body == HALF_SOUTH ? -TURN / 4 : TURN / 4;
  turned_body(f, body, NOSE_SKIN, a, nose, N, 32, from, from + TURN / 2, 0);
  if (rocket.on[body])
    return;
  Ring in[N]; // the inside, from the top down
  for (int i = 0; i < N; i++) {
    Ring o = nose[N - 1 - i];
    in[i] = (Ring){o.y - (i ? 0 : thick), fmaxf(o.r - thick, 0), 0};
  }
  turned_body(f, body, NOSE_INSIDE, a, in, N, 32, from, from + TURN / 2, 0);
  V n = mul(a->x, body == HALF_SOUTH ? -1 : 1); // the edges
  Part part = part_of(body, FLAT_WHITE);
  for (int i = 0; i + 1 < N; i++)
    for (int s = -1; s <= 1; s += 2) {
      Ring lo = nose[i], hi = nose[i + 1], li = in[N - 1 - i], ui = in[N - 2 - i];
      V p[4] = {on_stance(a, v3(0, lo.y, s * lo.r)), on_stance(a, v3(0, hi.y, s * hi.r)),
                on_stance(a, v3(0, ui.y, s * ui.r)), on_stance(a, v3(0, li.y, s * li.r))};
      V l[4] = {v3(0, lo.y, 0), v3(0, hi.y, 0), v3(thick, ui.y, 0), v3(thick, li.y, 0)};
      tri(f, p[0], p[1], p[2], n, n, n, l[0], l[1], l[2], part);
      tri(f, p[0], p[2], p[3], n, n, n, l[0], l[2], l[3], part);
    }
}

// Four small motors under its cone and four on its skirt push it away: two on each side, one over
// the other. Where one of them is, and where it blows. side: 1 for the south booster, else -1.
enum { SMALL_MOTORS = 8 };
static V small_motor(float side, int i, V *foot) {
  float a = i % 2 ? DEG(62) : DEG(-62); // from the side of the first stage
  float high = i < 4, y = high ? 23.6f : 3;
  V out = v3(-side * cosf(a), 0, sinf(a));
  *foot = mad(v3(0, y - .55f * (i / 2 % 2), 0), out, 1.47f);
  return norm(add(out, v3(0, high ? .55f : -.35f, 0)));
}

static void booster(Frame *f, Body body) {
  const Stance *a = body_at(body);
  float s = body == SOUTH ? 1 : -1;
  static const Ring
      barrel[] = {{2, 1.45f, 0}, {3.1f, R1, 0}, {23.3f, R1, 0}},
      bell[] = {{0, 1.36f, 0}, {.7f, 1.16f, 0}, {1.5f, .86f, 0}, {BOOSTER_THROAT, .52f, 0},
                {2.6f, .52f, 0}},
      hollow[] = {{BOOSTER_THROAT, 0, 0}, {BOOSTER_THROAT, .48f, 0}, {1.5f, .82f, 0},
                  {.7f, 1.12f, 0}, {.02f, 1.32f, 0}},
      under[] = {{2.4f, 0, 0}, {2, 1.45f, 0}},
      tank[] = {{2.5f, 0, 0},     {2.62f, .24f, 0}, {2.9f, .37f, 0}, {3.2f, .40f, 0},
                {11.2f, .40f, 0}, {11.6f, .35f, 0}, {11.9f, .2f, 0}, {12, 0, 0}};
  Ring cone[] = {{23.3f, R1, 0}, {24.6f, 1.02f, .36f}, {25.45f, .60f, .60f}, {25.8f, .28f, .72f},
                 {25.9f, 0, .74f}};
  for (int i = 0; i < COUNT(cone); i++) // it slants towards the first stage
    cone[i].lean *= -s;
  ROUND_BODY(f, body, BOOSTER_SKIN, a, barrel);
  ROUND_BODY(f, body, BOOSTER_CONE, a, cone);
  ROUND_FLAT(f, body, UNDERSIDE, a, under);
  Stance b = leaning(*a, v3(0, 2.2f, 0), v3(-s, 0, 0), 0, DEG(6)); // canted outwards
  ROUND_BODY(f, body, BELL, &b, bell);
  ROUND_BODY(f, body, BELL_INSIDE, &b, hollow);
  Stance t = *a;
  t.o = mad(a->o, a->x, s * (R1 + .43f));
  turned_body(f, body, SIDE_TANK, &t, tank, COUNT(tank), 24, 0, TURN, 0);
  for (int i = 0; i < 3; i++)
    body_block(f, body, FLAT_DARK, a, v3(s * 1.92f, 3.6f + 3.6f * i, 0), v3(.45f, .06f, .44f));
  cable_tunnel(f, body, s > 0 ? DEG(56) : DEG(124), 3.2f, 23.1f);
  cable_tunnel(f, body, s > 0 ? DEG(304) : DEG(236), 3.2f, 23.1f);
  for (int i = -1; i <= 1; i += 2) {
    V inner = v3(-s * 1.36f, 3.2f, i * .72f), rise = v3(-s * .40f, .5f, 0);
    body_bar(f, body, FLAT_DARK, a, inner, add(inner, rise), .10f); // what held it to the stage
    inner.y = 20.6f;
    body_bar(f, body, FLAT_DARK, a, inner, add(inner, rise), .10f);
  }
  for (int i = 0; i < SMALL_MOTORS; i++) {
    V foot, way = small_motor(s, i, &foot);
    body_bar(f, body, i < 4 ? FLAT_WHITE : FLAT_STEEL, a, mad(foot, way, -.15f),
             mad(foot, way, .20f), .12f);
  }
}

// ---- letting go ----------------------------------------------------------------------
static float gathering(float t, float slow) { // a speed of 1 that is reached over `slow` seconds
  return t - slow * (1 - expf(-t / slow));
}

static Stance booster_at(Body body) { // pushed outwards, the nose first
  float s = body == SOUTH ? 1 : -1, t = fmaxf(since(T_BOOSTERS), 0);
  float own = body == SOUTH ? 1 : .88f;
  Stance a = loose_foot(T_BOOSTERS);
  a.o = mad(a.o, a.y, -left_behind(T_BOOSTERS, 2, 13.8f));
  float shove = .6f * (1 - expf(-t / .06f)); // at once, for the blow swings the rocket against it
  a.o = mad(a.o, a.x, s * (APART + shove + 5.6f * own * gathering(t, .22f)));
  a.o = mad(a.o, a.z, (.5f - own * .9f) * t);
  return leaning(a, v3(0, 12, 0), v3(s, 0, .16f), .30f, .66f * own * gathering(t, .5f));
}

// How hard the rocket pulls away from its first and its second stage, m/s2.
#define PULL_ONE 14.4f
#define PULL_TWO 11.2f

static Stance stage_at(float from, float pull, V middle, V way, float turning) {
  float t = fmaxf(since(from), 0);
  Stance a = loose_foot(from);
  a.o = mad(a.o, a.y, -left_behind(from, .8f, pull));
  return leaning(a, middle, way, .15f, turning * t * t / (t + 1.2f));
}

// The halves of the nose lean open round their foot, let go, and turn on.
static Stance half_at(Body body) {
  const float held = .9f, quick = 1.45f; // seconds; radians a second when it lets go
  float s = body == HALF_SOUTH ? 1 : -1, t = fmaxf(since(T_NOSE), 0), free = fmaxf(t - held, 0);
  float open = quick * (free > 0 ? held / 2 + free : t * t / held / 2);
  Stance foot = loose_foot(T_NOSE + held);
  Stance a = leaning(foot, v3(s * R1, SPLIT, 0), v3(s, 0, 0), .08f * s, open);
  a.o = mad(a.o, foot.x, s * 8.5f * free);
  a.o = mad(a.o, foot.y, -left_behind(T_NOSE + held, 8, 12.8f));
  return a;
}

// ---- its engines ---------------------------------------------------------------------
// 1 when something lights, then it dies until `fade` seconds after
static float burst(float T, float fade) {
  return smooth(0, .12f, since(T)) * smooth(fade, fade * .15f, since(T));
}

// Of the thin gas: when it lights, towards the sun, and away from it.
#define FLASH v3(1, .84f, .46f)
#define SUNLIT v3(1, .88f, .74f)
#define LILAC v3(.80f, .62f, 1)

static void booster_fire(Frame *f, Body body) {
  const float ends = T_BOOSTERS - .08f; // the flame lets go of the nozzle just before
  float t = since(T_FIRE), out = since(T_BOOSTERS), s = body == SOUTH ? 1 : -1, thin = 1 - fly.air;
  if (t < 0 || out > 1.5f)
    return;
  float swell = smooth(-.05f, .3f, t), dying = smooth(-.7f, .1f, out);
  Stance nozzle[PAST];
  nozzle_past(nozzle, v3(s * APART, 0, 0));
  // near the ground it is cut short by the deck, on which it splashes a little
  float far = fminf(lerp(56, 84, thin), fly.high + 9), wide = lerp(2.3f, 6.5f, thin * thin);
  solid_flame(f, &(Solid_flame){
      .at = nozzle, .mouth = lerp(1.30f, .7f, dying), .far = far * lerp(1, .5f, dying),
      .wide = wide * (.4f + .6f * swell) * lerp(1, .5f, dying), .flare = smooth(.3f, .7f, thin),
      .bend = .105f * s, .deck = fly.high - 1, .lit = T_FIRE, .out = ends, .kind = BOOSTER_FIRE,
      .seed = 1 + (body == NORTH)});
  for (int i = 0; i < SMALL_MOTORS && out > 0; i++) {
    V foot, way = small_motor(s, i, &foot);
    Stance a = *body_at(body), at = {.o = on_stance(&a, mad(foot, way, .20f)),
                                     .y = mul(along_stance(&a, way), -1)};
    at.x = norm(cross(at.y, a.y)), at.z = cross(at.x, at.y);
    for (int k = 0; k < PAST; k++) // it flies with the booster, which does not sway
      nozzle[k] = at;
    float start = T_BOOSTERS + .03f * rnd(i, body, 362);
    gas(f, &(Gas){.at = nozzle, .mouth = .12f, .open = .45f, .reach = 13, .speed = 42, .wide = .16f,
                  .solid = .7f, .lit = start, .out = start + .24f + .10f * rnd(i, body, 363),
                  .hot = {1, .97f, .90f}, .warm = SUNLIT, .cool = LILAC, .rate = 45,
                  .seed = 20 + i + SMALL_MOTORS * (body == NORTH)});
  }
}

// Burning slag flies out with the fire. While they overtake us it shoots past us on all sides;
// later there is less of it, and it flies along with the flame: such a share of the most, 0..1.
static float slag_thrown(float T) {
  return smooth(24.2f, 24.5f, T) * lerp(1, .12f, smooth(24.8f, 25.6f, T)) *
         smooth(T_BOOSTERS - .1f, T_BOOSTERS - .6f, T);
}

static void slag(Frame *f, Body body) {
  const float rate = 150, life = .5f, speed = 190; // a second; seconds; metres a second
  const float shown = .036f;                       // seconds that one streak shows
  for (int k = floori((fly.T - life - T_FIRE) * rate); k < (fly.T - T_FIRE) * rate; k++) {
    int seed = 2 * k + (body == NORTH);
    float born = T_FIRE + (k + rnd(seed, 1, 367)) / rate, age = fly.T - born;
    if (age <= 0 || age > life || rnd(seed, 2, 367) > slag_thrown(born))
      continue;
    Stance a = rocket_foot(born);
    a.o = mad(a.o, a.x, body == SOUTH ? APART : -APART);
    V to_us = sub(camera_place(born + .1f), a.o), way = norm(to_us);
    V down = norm(mad(mul(a.y, -1), way, dot(a.y, way))), aside = cross(way, down);
    // to either side of the fire, not before it: towards us, and past at some metres; or down
    // along with it
    float side = k % 2 ? 1 : -1, turn = side * TURN * lerp(.10f, .36f, rnd(seed, 3, 367));
    float far = 1.6f + 9 * rnd(seed, 4, 367), open = .14f + .40f * rnd(seed, 4, 367);
    V past = norm(add(to_us, add(mul(down, far * cosf(turn)), mul(aside, far * sinf(turn)))));
    V along = norm(mad(mad(mul(a.y, -1), aside, side * open), way, .5f * open * turn));
    V v = rnd(seed, 8, 367) < smooth(24.7f, 25.4f, born) ? along : past;
    v = mul(v, speed * (.7f + .6f * rnd(seed, 5, 367)));
    torn_streak(f, &(Streak){.tail = mad(a.o, v, fmaxf(age - shown, 0)), .head = mad(a.o, v, age),
                             .wide = (.05f + .12f * rnd(seed, 6, 367)) * smooth(.02f, .07f, age),
                             .heat = 1.05f - 1.2f * age - .4f * rnd(seed, 7, 367),
                             .kind = BOOSTER_FIRE, .seed = seed});
  }
}

#define ROSE {{1, .90f, .92f}, {.93f, .70f, .95f}, {.74f, .52f, .96f}}

static void first_fire(Frame *f) {
  if (since(T_CORE_LIT) <= 0 || since(T_STAGE_ONE) > 1.5f)
    return;
  for (int s = -1; s <= 1; s += 2) {
    Stance a[PAST];
    nozzle_past(a, v3(s * .72f, 0, 0));
    clear_flame(f, &(Clear_flame){.at = a, .mouth = .58f, .far = 60, .open = .34f, .colour = ROSE,
                                  .solid = .55f, .lit = T_CORE_LIT, .out = T_STAGE_ONE - .1f,
                                  .petals = 24, .seed = 5 + s});
    gas(f, &(Gas){.at = a, .mouth = .58f, .open = .8f, .reach = 200, .speed = 170, .wide = .55f,
                  .solid = .8f, .lit = T_CORE_LIT, .out = T_STAGE_ONE - .1f, .hot = FLASH,
                  .warm = SUNLIT, .cool = LILAC, .rate = 84, .seed = 2 + s});
  }
}

static void second_fire(Frame *f) {
  if (since(T_SECOND_LIT) <= 0 || since(T_STAGE_TWO) > 1.5f)
    return;
  Stance a[PAST];
  nozzle_past(a, v3(0, SECOND_LIP, 0));
  clear_flame(f, &(Clear_flame){.at = a, .mouth = .84f, .far = 48, .open = .40f, .colour = ROSE,
                                .solid = .45f, .lit = T_SECOND_LIT, .out = T_STAGE_TWO - .1f,
                                .petals = 34, .seed = 9});
  gas(f, &(Gas){.at = a, .mouth = .84f, .open = .8f, .reach = 150, .speed = 130, .wide = .42f,
                .solid = .8f, .lit = T_SECOND_LIT, .out = T_STAGE_TWO - .1f, .hot = FLASH,
                .warm = SUNLIT, .cool = LILAC, .rate = 160, .seed = 5});
  // it lights while the first stage is still close; its gas takes these flames along
  fire_burst(f, &(Burst){.at = *body_at(FIRST), .y = JOINT + .4f, .r = R1 - .1f, .vent = .9f,
                         .start = T_SECOND_LIT, .size = 1, .wind = 190, .jets = 66, .seed = 500,
                         .kind = GOLDEN_FIRE});
}

// Small charges cut the two seams of the nose, from its foot to its tip: sparks shoot out of them.
static void seam_fire(Frame *f) {
  enum { SPARKS = 170 };                 // the even ones on one side
  const float first = -.08f, run = .22f; // seconds: from T_NOSE; up the seam
  if (since(T_NOSE) < first || since(T_NOSE) > 1)
    return;
  Stance a = loose_foot(T_NOSE);
  for (int i = 0; i < SPARKS; i++) {
    float u = (i + rnd(i, 1, 364)) / SPARKS, y = lerp(SPLIT + .4f, TOP - .8f, u);
    float side = i % 2 ? 1 : -1, luck = rnd(i, 2, 364), life = .12f + .22f * luck;
    float age = since(T_NOSE) - first - run * u;
    if (age <= 0 || age >= life)
      continue;
    V start = {0, y, side * nose_radius(y)};
    V v = v3(44 * (rnd(i, 3, 364) - .5f), 14 * (rnd(i, 4, 364) - .6f), side * (5 + 14 * luck));
    spark(f, on_stance(&a, mad(start, v, fmaxf(age - SPARK_SHOWN, 0))),
          on_stance(&a, mad(start, v, age)), .11f, age / life);
  }
}

// What flies off where two stages part.
static void debris(Frame *f) {
  Stance a = loose_foot(T_STAGE_ONE), b = loose_foot(T_STAGE_TWO);
  sparks(f, &(Thrown){.at = a, .y = JOINT, .r = R1, .t = since(T_STAGE_ONE), .life = .8f,
                      .speed = 20, .pull = PULL_ONE, .size = .13f, .count = 60, .seed = 50});
  bits(f, SECOND, &(Thrown){.at = a, .y = JOINT, .r = R1 - .2f, .t = since(T_STAGE_ONE), .life = 5,
                            .speed = 6, .pull = PULL_ONE, .size = .32f, .count = 14, .seed = 51});
  sparks(f, &(Thrown){.at = b, .y = COLLAR, .r = R1, .t = since(T_STAGE_TWO), .life = .7f,
                      .speed = 15, .pull = PULL_TWO, .size = .10f, .count = 40, .seed = 52});
  bits(f, SECOND, &(Thrown){.at = b, .y = COLLAR, .r = R1 - .2f, .t = since(T_STAGE_TWO), .life = 5,
                            .speed = 4, .pull = PULL_TWO, .size = .22f, .count = 8, .seed = 53});
}

// Flakes of ice and old paint come off where two pieces part, and a few between. The rocket races
// away from them: they shoot back along it, past the lens, and are gone.
typedef struct { float from, to; int count; } Shower; // seconds of the film; so many flakes
static const Shower showers[] = {{35, 35.6f, 10},    {36.1f, 39.8f, 9}, {40, 40.5f, 9},
                                 {41.2f, 44.8f, 9},  {45, 45.6f, 9},    {46, 47.4f, 3},
                                 {47.5f, 48, 7},     {48.4f, 49.9f, 3}};

static void flake(Frame *f, int seed, float born) {
  const float life = .5f, shown = .05f; // seconds: of a flake, and that one stroke shows
  const float speed = 30, pull = 170;   // metres a second when it comes off, m/s2
  float age = fly.T - born, back[2];
  if (age <= 0 || age >= life)
    return;
  Stance a = loose_foot(born);
  V us = sub(camera_place(born + .06f), a.o); // its way passes us at so many metres
  float turn = TURN * rnd(seed, 1, 368), far = 1.3f + 3 * rnd(seed, 2, 368);
  V start = v3(dot(us, a.x) + far * cosf(turn), dot(us, a.y) + 1.5f + 5 * rnd(seed, 3, 368),
               dot(us, a.z) + far * sinf(turn));
  float aside = fmaxf(R2 + .4f - hypotf(start.x, start.z), 0); // but not through the body
  start = mad(start, norm(v3(dot(us, a.x), 0, dot(us, a.z))), aside);
  for (int i = 0; i < 2; i++) {
    float t = fmaxf(age - i * shown, 0);
    back[i] = speed * t + .5f * pull * t * t;
  }
  float wide = (.03f + .05f * rnd(seed, 4, 368)) * smooth(life, .6f * life, age);
  torn_streak(f, &(Streak){.head = on_stance(&a, mad(start, v3(0, 1, 0), -back[0])),
                           .tail = on_stance(&a, mad(start, v3(0, 1, 0), -back[1])),
                           .wide = wide, .heat = .85f - .4f * rnd(seed, 5, 368),
                           .kind = rnd(seed, 6, 368) < .7f ? ICE : WHITE_BURST, .seed = seed});
}

static void flakes(Frame *f) {
  for (int j = 0; j < COUNT(showers); j++)
    for (int i = 0; i < showers[j].count; i++) {
      const Shower *s = &showers[j];
      flake(f, 64 * j + i, lerp(s->from, s->to, (i + rnd(i, j, 369)) / s->count));
    }
}

// ---- the scene -----------------------------------------------------------------------
void rocket_scene(Frame *f) {
  static const float until[N_BODIES] = {
      [FIRST] = T_STAGE_ONE, [SECOND] = T_STAGE_TWO, [SOUTH] = T_BOOSTERS, [NORTH] = T_BOOSTERS,
      [HALF_SOUTH] = T_NOSE, [HALF_NORTH] = T_NOSE, [CENTAUR] = T_CENTAUR, [MOTOR] = T_FREE};
  if (since(T_LOST) > 0)
    return;
  fire_begin();
  rocket.day = smooth(25, 45, fly.T);
  rocket.veil = smooth(31, 34.5f, fly.T) * smooth(47, 44, fly.T); // the camera is on that side
  // the second light: the bright horizon away from the sun, later the Earth below
  float above = smooth(39, 47, fly.T);
  V away = norm(v3(-fly.sun.x, 0, -fly.sun.z));
  rocket.glow = norm(add(mul(away, 1 - above), v3(0, -lerp(.35f, 1, above), 0)));
  rocket.side = lerp(.60f, .36f, smooth(22, 31, fly.T));
  rocket.soot = 1 + 3.2f * smooth(T_FIRE, T_BOOSTERS, fly.T);
  rocket.fire = smooth(0, .3f, since(T_FIRE)) * smooth(.1f, -.4f, since(T_BOOSTERS));
  for (int i = 0; i < N_BODIES; i++) {
    rocket.on[i] = since(until[i]) < 0;
    rocket.glare[i] = rocket.heat[i] = 0;
  }
  rocket.closed = rocket.on[HALF_SOUTH];
  rocket.glare[FIRST] = burst(T_SECOND_LIT, 1.9f);
  rocket.glare[SECOND] = .8f * burst(T_CENTAUR_LIT, 1.5f);
  rocket.heat[SOUTH] = rocket.heat[NORTH] =
      smooth(0, .3f, since(T_FIRE)) * expf(-fmaxf(since(T_BOOSTERS), 0) / 1.6f);
  rocket.heat[FIRST] = smooth(0, .3f, since(T_CORE_LIT)) * expf(-fmaxf(since(T_STAGE_ONE), 0));
  rocket.heat[SECOND] = smooth(0, .3f, since(T_SECOND_LIT)) * expf(-fmaxf(since(T_STAGE_TWO), 0));
  rocket.heat[CENTAUR] =
      .5f * smooth(0, .3f, since(T_CENTAUR_LIT)) * expf(-fmaxf(since(T_SILENCE), 0));
  rocket.heat[MOTOR] = smooth(0, .2f, since(T_KICK)) * expf(-fmaxf(since(T_BURNT), 0) / 1.5f);

  put_body(FIRST, stage_at(T_STAGE_ONE, PULL_ONE, v3(0, 11, 0), v3(.35f, 0, 1), .32f));
  put_body(SECOND, stage_at(T_STAGE_TWO, PULL_TWO, v3(0, 27, 0), v3(-.6f, 0, .8f), .36f));
  first_stage(f);
  second_stage(f);
  for (Body b = SOUTH; b <= NORTH; b++) {
    put_body(b, booster_at(b));
    booster(f, b);
    booster_fire(f, b);
    slag(f, b);
  }
  for (Body b = HALF_SOUTH; b <= HALF_NORTH; b++) {
    put_body(b, half_at(b));
    nose_half(f, b);
  }
  first_fire(f);
  second_fire(f);
  seam_fire(f);
  debris(f);
  flakes(f);
}
