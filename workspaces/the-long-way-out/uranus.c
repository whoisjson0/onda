// uranus.c: the tilted one. A pale calm ball that turns its pole to us, and its thin rings, which
// stand round it like a target until we fly through between the two.
#include "globe.h"

static Globe tilted; // z is its axis. Set by uranus_scene(), read by the painting
static float turned; // radians it has turned

// ---- strokes --------------------------------------------------------------------
// They wind from the pole over the whole ball, so no circle closes, not even in the middle: in one
// line where they are wide, in 2, 4, 8 ... side by side where they are finer. All of these climb by
// the same step in one turn, so finer strokes lie exactly under the wider ones.
#define CLIMB .70711f // radians in one turn
#define SEAM .25f     // in turns: where one row passes into the next, on the day side

static int arms_of(float width) { return fmaxf(1, floori(CLIMB / width + .5f)); }

static Flow winding(V d, float width) {
  int arms = arms_of(width);
  float climb = arms * width, t = asinf(clamp(d.z, -1, 1)), ring = hypotf(d.x, d.y) + 1e-6f;
  float turn = atan2f(d.y, d.x) - turned, round = turn / TURN + SEAM;
  round -= floori(round);
  t += fminf(1, 1.5f * ring) * (.030f * sinf(turn + .6f) + .014f * sinf(2 * turn + 1) +
                              .006f * sinf(3 * turn - 9 * t));
  t += climb * round;
  float latitude = row_middle(&t, width) - climb * round;
  V east = v3(-d.y / ring, d.x / ring, 0);
  return (Flow){.along = east,
                .across = cross(d, east),
                .s = TURN / climb * (1 - sinf(latitude)),
                .t = t,
                .around = -arms,
                .length = 10,
                .ragged = 1.5f * smooth(.15f, .75f, ring),
                .width = width};
}

static float sine_at(float s, float width) { // of the latitude
  return clamp(1 - s * arms_of(width) * width / TURN, -1, 1);
}

static int arm_of(const Stroke *k, float width) {
  int arms = arms_of(width);
  return (k->row % arms + arms) % arms;
}

// The middle of the whole stroke, as a direction.
static V middle_of(const Stroke *k, float width) {
  float sine = sine_at(k->mid, width), ring = sqrtf(1 - sine * sine);
  float a = ((k->t - asinf(sine)) / (arms_of(width) * width) - SEAM) * TURN + turned;
  return v3(ring * cosf(a), ring * sinf(a), sine);
}

// ---- colours --------------------------------------------------------------------
static V uranus_colour(const Flow *w, const Stroke *k) {
  static const V mint[5] = {{.86f, .97f, .925f}, {.79f, .95f, .905f}, {.87f, .98f, .94f},
                            {.71f, .915f, .89f}, {.62f, .865f, .875f}};
  static const float north[4] = {63, 47, 40, 11}; // degrees: where each zone ends
  static const V step[3] = {{.94f, .975f, .985f}, {1, 1, 1}, {1.035f, 1.015f, 1.015f}};
  int arm = arm_of(k, w->width);
  float luck = rnd(k->n, arm, 78), press = rnd(k->n, arm, 79);
  // whole strokes stray over the borders, so these are made of stroke ends
  float stray = 26 * smooth(.02f, .35f, w->width) + 7;
  float latitude = asinf(sine_at(k->mid, w->width)) / DEGREE + stray * (k->r - .5f);
  int i = 0;
  while (i < 4 && latitude < north[i])
    i++;
  if (luck < .14f) // some have the tone of the next zone
    i += i == 4 || (i && luck < .07f) ? -1 : 1;
  return mulv(mint[i], step[press < .3f ? 0 : press < .72f ? 1 : 2]);
}

// Towards the night in steps: a deeper mint, teal, blue, slate, then the night itself.
enum { NIGHT, SLATE, DUSK, TEAL, EVENING, DAY };
static const float dawn[DAY] = {0, .05f, .13f, .25f, .42f}; // sine of the sun's height at the end

static V evening(V c, int step) {
  switch (step) {
  case SLATE: return mulv(c, v3(.26f, .37f, .56f));
  case DUSK: return mix(v3(.46f, .56f, .82f), c, .10f);
  case TEAL: return mulv(c, v3(.72f, .85f, .95f));
  case EVENING: return mulv(c, v3(.90f, .955f, .975f));
  }
  return c;
}

// ---- the ball -------------------------------------------------------------------
// Few faint clouds, long and thin. full: how much of their width they have, 0 to 1.
static int in_cloud(V d, float full) {
  static const struct { float lat, lon, half, thick; } cloud[] = {
      {.60f, 1.9f, .30f, .010f}, {.545f, 2.25f, .22f, .007f}, {.42f, 4.4f, .26f, .009f},
      {.24f, .5f, .24f, .009f},  {.20f, .82f, .15f, .006f},   {.33f, 5.6f, .20f, .008f}};
  float lat = asinf(clamp(d.z, -1, 1)), lon = atan2f(d.y, d.x) - turned, ring = hypotf(d.x, d.y);
  for (int i = 0; i < COUNT(cloud); i++) {
    float x = lon - cloud[i].lon;
    x = (x - TURN * floori(x / TURN + .5f)) * ring / cloud[i].half;
    float y = lat - cloud[i].lat - .02f * sinf(3 * x + i);
    if (fabsf(y) < full * cloud[i].thick * sqrtf(fmaxf(1 - x * x, 0)))
      return 1;
  }
  return 0;
}

#define REACH .20f // radians: how far the longest strokes reach over the edge of a tone

// Its night is quiet petrol in close tones: darkest just behind the edge of day, lighter where we
// look through much air, towards the outer edge; on that lies a thin line of light.
static V by_night(const Flow *w, const Stroke *k, V c, V row, float back) {
  float luck = rnd(k->n, arm_of(k, w->width), 80);
  V night = mulv(c, v3(.058f, .182f, .246f));
  night = mul(night, luck < .25f ? .88f : luck > .75f ? 1.13f : 1);
  float slope = dot(w->along, tilted.eye);
  static const struct { float facing, light; } air[3] = {{.07f, 2.7f}, {.20f, 1.6f}, {.44f, 1.24f}};
  for (int i = 0; i < 3; i++) {
    float far = back * globe_end(k, w->t, w->width, i ? REACH : .1f * REACH, 6 + i, slope);
    if (globe_facing(&tilted, norm(mad(row, w->along, far))) < air[i].facing)
      return mul(night, air[i].light);
  }
  slope = dot(w->along, tilted.sun);
  float light = dot(row, tilted.sun) + back * slope * globe_end(k, w->t, w->width, REACH, 5, slope);
  return light > -.16f ? mul(night, .88f) : night;
}

// cloudy: how much of its width a cloud has there.
static V one_stroke(V d, float width, float units, const Flow *w, const Stroke *k, float cloudy) {
  float back = smooth(60, 400, units); // a small ball has a plain edge
  V row = mad(d, w->across, back * (k->t - w->t)); // on its middle line
  float light = dot(row, tilted.sun), slope = dot(w->along, tilted.sun);
  int step = 0;
  while (step < DAY &&
         light + back * slope * globe_end(k, w->t, width, REACH, step, slope) > dawn[step])
    step++;
  V c = width < .12f && in_cloud(d, cloudy) ? v3(.94f, .995f, .97f) : uranus_colour(w, k);
  return mul(step == NIGHT ? by_night(w, k, c, row, back) : evening(c, step), k->ink);
}

enum { VEIL = 1 }; // part id of its first tone; the ball is 0
static const V veil_tones[3] = {{.46f, .38f, .67f}, {.60f, .52f, .80f}, {.76f, .69f, .92f}};

V paint_mint(const Frame *f, Spot *s) {
  s->glow = 1;
  if (s->id >= VEIL)
    return even(f, s, veil_tones[s->id - VEIL]);
  V ray = norm(sub(s->p, f->cam.o)), sum = {0, 0, 0};
  Rush rush = globe_rush(&tilted, globe_hit(&tilted, f, ray));
  V d = rush.d;
  float units = globe_units(&tilted, d), left = 1;
  int set = floori(log2f(globe_wide(units)) + .95f);
  // no clouds on a small ball, where they would be scratches, and none in a hurry
  float cloudy = rush.share > 0 ? 0 : smooth(.3f, .05f, globe_hurry(&tilted, d));
  cloudy *= smooth(200, 420, units);
  for (int i = 0; i < 3 && left > .01f; i++, set--) {
    float width = ldexpf(1.41421f, set);
    Flow w = winding(d, width);
    Stroke k = stroke_of(w.s, w.t, width, w.length, w.around, w.ragged, w.seed);
    float share = 1;
    if (i < 2)
      share = globe_cover(globe_wide(globe_units(&tilted, middle_of(&k, width))), set, k.r);
    if (share <= 0)
      continue;
    sum = mad(sum, one_stroke(d, width, units, &w, &k, cloudy), left * share);
    left *= 1 - share;
  }
  return even(f, s, mul(sum, rush.ink));
}

// ---- the rings ------------------------------------------------------------------
// True radii. All of them lie in the light: the sun stands high over their plane.
static V on_ring(float radius, float angle, float high) {
  V d = add(mul(tilted.x, radius * cosf(angle)), mul(tilted.y, radius * sinf(angle)));
  return mad(tilted.at, mad(d, tilted.z, high), tilted.r);
}

typedef struct { float radius, wide; V colour; } Hoop; // wide: in thousandths of a radius
static const Hoop hoops[] = {
    {1.637f, .8f, {.36f, .30f, .58f}}, {1.652f, .5f, {.27f, .22f, .47f}},
    {1.666f, .9f, {.36f, .30f, .58f}}, {1.750f, 1.3f, {.42f, .35f, .64f}},
    {1.786f, .9f, {.36f, .30f, .58f}}, {1.834f, .5f, {.27f, .22f, .47f}},
    {1.863f, 1.1f, {.42f, .35f, .64f}}, {1.890f, .9f, {.36f, .30f, .58f}},
};

// The outer one is broad: strands side by side, each with thick and thin places, and lumps.
static const Hoop strands[] = {
    {1.9950f, 1.6f, {.46f, .38f, .67f}}, {2.0118f, 1.2f, {.46f, .38f, .67f}},
    {2.0084f, 2.2f, {.60f, .52f, .80f}}, {1.9985f, 2.0f, {.60f, .52f, .80f}},
    {2.0052f, 1.4f, {.86f, .80f, .92f}}, {2.0020f, 2.6f, {.74f, .66f, .92f}},
};

static float press_at(float round, int number, int lumpy) { // of the pen; round in turns
  float press = .8f + .5f * noise(round * 12, number, 602);
  return lumpy ? press * (.25f + 1.5f * smooth(.25f, .8f, noise(round * 150, number, 603))) : press;
}

// least: units of the picture.
static void hoop(Frame *f, const Hoop *h, int number, float least, int lumpy) {
  enum { PARTS = 360 };
  // the planet begins outside of the picture, but not its rings: they come out of the night
  V colour = mix(v3(.10f, .07f, .23f), h->colour, smooth(0, 1.2f, fly.T - T_URANUS_IN));
  V was = on_ring(h->radius, 0, 0);
  for (int k = 0; k < PARTS; k++) {
    V next = on_ring(h->radius, (k + 1.f) * TURN / PARTS, 0);
    float apart = len(sub(next, was)) / len(sub(was, f->cam.o)) * tilted.lens; // in the picture
    int pieces = clamp(apart / 8, 1, 120); // finer near by, where its thick and thin places show
    for (int j = 1; j <= pieces; j++) {
      float round = (k + (float)j / pieces) / PARTS, press = press_at(round, number, lumpy);
      V p = on_ring(h->radius, round * TURN, 0);
      if (seen(f, p, .1f * tilted.r))
        globe_pen(f, &tilted, was, p, h->wide * press * .001f * tilted.r, least * press, colour);
      was = p;
    }
  }
}

// ---- the veil -------------------------------------------------------------------
// The innermost ring is a broad veil of dust, too faint to be seen from afar. We fly through it:
// long strokes that lie along it, each a flat band which turns its broad side to us.
static void veil(Frame *f) {
  enum { MANY = 420, STEPS = 24 };
  const V none = {0};
  if (len(tilted.eye) > 3) // it is seen from 1.3 radii on
    return;
  for (int i = 0; i < MANY; i++) {
    float radius = 1.505f + .075f * (rnd(i, 0, 605) + rnd(i, 1, 605) - 1), from = i * 2.39996f;
    float way = .10f + .35f * rnd(i, 2, 605), wide = .0006f + .0030f * powf(rnd(i, 3, 605), 3);
    Part tone = {.mat = MINT, .id = VEIL + i % COUNT(veil_tones)};
    V last[2] = {none, none};
    float drawn = 0; // how wide it was at the last step, in units of the picture
    for (int k = 0; k <= STEPS; k++) {
      float share = (float)k / STEPS, angle = from + way * share;
      V p = on_ring(radius, angle, .004f * (rnd(i, 4, 605) - .5f)), to = sub(p, f->cam.o);
      V along = add(mul(tilted.x, -sinf(angle)), mul(tilted.y, cosf(angle)));
      float far = len(to), press = sqrtf(fmaxf(1 - powf(fabsf(2 * share - 1), 10), 0));
      press *= (.7f + .6f * noise(angle * 9, i, 606)) * smooth(1.3f, .7f, far / tilted.r);
      V side = mul(norm(cross(along, to)), .5f * press * wide * tilted.r);
      V next[2] = {add(p, side), sub(p, side)};
      float units = press * wide * tilted.r / far * tilted.lens;
      if (k && units + drawn > 1 && seen(f, p, .1f * tilted.r)) {
        tri(f, last[0], last[1], next[1], none, none, none, none, none, none, tone);
        tri(f, last[0], next[1], next[0], none, none, none, none, none, none, tone);
      }
      last[0] = next[0];
      last[1] = next[1];
      drawn = units;
    }
  }
}

// And its grains, torn into streaks by our speed.
static void grains(Frame *f) {
  enum { MANY = 5200 };
  if (len(tilted.eye) > 3)
    return;
  V back = mul(globe_world(&tilted, tilted.going), .6f * tilted.r); // where they were just before
  for (int i = 0; i < MANY; i++) {
    float off = rnd(i, 1, 604) + rnd(i, 2, 604) - 1, angle = (i + rnd(i, 0, 604)) * TURN / MANY;
    V p = on_ring(1.51f + .09f * off, angle, .006f * (rnd(i, 3, 604) - .5f));
    float far = len(sub(p, f->cam.o));
    if (far > .9f * tilted.r || (!seen(f, p, 0) && !seen(f, add(p, back), 0)))
      continue;
    float wide = (.0004f + .0014f * powf(rnd(i, 4, 604), 4)) * tilted.r;
    wide = fminf(wide, 4.5f * far / tilted.lens) * smooth(.9f, .6f, far / tilted.r);
    V c = rnd(i, 6, 604) < .3f ? v3(.90f, .84f, .92f) : v3(.60f, .52f, .80f);
    draw_line(f, p, add(p, back), wide, c, (Pen){.min = .8f, .fade = .021f, .taper = 1});
  }
}

// ---- the flight past it ---------------------------------------------------------
void uranus_scene(Frame *f) {
  V at;
  float r;
  if (!world_place(f, W_URANUS, &at, &r))
    return;
  V pole = world_pole(W_URANUS), noon = norm(mad(fly.sun, pole, -dot(fly.sun, pole)));
  tilted = globe_of(f, at, r, noon, cross(noon, pole), pole);
  globe_passed(&tilted, W_URANUS, T_URANUS);
  turned = .05f * fly.T;
  if (seen(f, at, r))
    globe_mesh(f, &tilted, (Part){.mat = MINT});
  veil(f);
}

void uranus_over(Frame *f) {
  V at;
  float r;
  if (!world_place(f, W_URANUS, &at, &r))
    return;
  for (int i = 0; i < COUNT(hoops); i++)
    hoop(f, &hoops[i], i, 1.1f, 0);
  for (int i = 0; i < COUNT(strands); i++)
    hoop(f, &strands[i], 20 + i, 1.7f, 1);
  grains(f);
}
