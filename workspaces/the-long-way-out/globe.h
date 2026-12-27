// globe.h: a world that we fly past, for uranus.c, triton.c and neptune.c: a smooth ball that is
// painted along the ray, in strokes that belong to sets of one width each. From set to set the
// width doubles. As we come nearer, each stroke lifts by itself and shows the finer ones below.
#pragma once
#include "story.h"

typedef struct {
  V at;        // its middle, in metres
  float r;
  V x, y, z;   // its own directions in the world
  V sun, eye;  // the light and the camera's place, in its own directions and radii
  float lens;  // units of the picture, 1/1080 of its height, in one radian
  // Of globe_passed(), for globe_rush(): how far we fly in one picture, our place when we are
  // closest to it, the direction in which we pass there, and how far its ground slides through the
  // picture from one to the next, at most, in units.
  V going, near, way;
  float fastest;
} Globe;

static inline V globe_own(const Globe *g, V d) {
  return v3(dot(d, g->x), dot(d, g->y), dot(d, g->z));
}

static inline V globe_world(const Globe *g, V d) {
  return add(mul(g->x, d.x), add(mul(g->y, d.y), mul(g->z, d.z)));
}

static inline Globe globe_of(const Frame *f, V at, float r, V x, V y, V z) {
  Globe g = {.at = at, .r = r, .x = x, .y = y, .z = z, .lens = f->cam.f / (f->cam.cy / 540)};
  g.sun = globe_own(&g, fly.sun);
  g.eye = mul(globe_own(&g, sub(f->cam.o, at)), 1 / r);
  return g;
}

// Our place at another moment, seen from its middle, in its own directions and radii.
static inline V globe_eye_at(const Globe *g, Which w, float T) {
  const float now = fly.T;
  fly.T = T; // the clock of world_from()
  V from = world_from(w);
  fly.T = now;
  return mul(globe_own(g, from), -1 / world_size(w));
}

// How we fly past it. closest: the moment when we are.
static inline void globe_passed(Globe *g, Which w, float closest) {
  g->going = sub(globe_eye_at(g, w, fly.T + 1 / 48.f), globe_eye_at(g, w, fly.T - 1 / 48.f));
  g->near = globe_eye_at(g, w, closest);
  g->way = sub(globe_eye_at(g, w, closest + .1f), globe_eye_at(g, w, closest - .1f));
  g->way = norm(mad(g->way, g->near, -dot(g->way, g->near) / dot(g->near, g->near)));
  g->fastest = g->lens * len(g->going) / (len(g->eye) - 1);
}

// The part of it that the camera sees.
static inline void globe_mesh(Frame *f, const Globe *g, Part p) {
  enum { AROUND = 720, DOWN = 24 };
  static V n[2][AROUND + 1];
  V none = {0}, to = sub(f->cam.o, g->at);
  float far = len(to);
  to = mul(to, 1 / far);
  V x = norm(cross(to, fabsf(to.y) < .8f ? v3(0, 1, 0) : v3(1, 0, 0))), y = cross(to, x);
  V behind = add(mul(to, g->r / far), mul(add(x, mul(y, .37f)), .3f)); // inside the ball
  behind = mad(g->at, behind, g->r);
  for (int j = 0; j <= DOWN; j++) {
    float a = acosf(g->r / far) * sinf(j * TURN / 4 / DOWN), c = cosf(a), s = sinf(a);
    for (int i = 0; i <= AROUND; i++) {
      float turn = (i % AROUND) * TURN / AROUND;
      n[1][i] = add(mul(to, c), add(mul(x, s * cosf(turn)), mul(y, s * sinf(turn))));
    }
    for (int i = 0; i < AROUND && j; i++) {
      V q[4] = {n[0][i], n[0][i + 1], n[1][i + 1], n[1][i]}, w[4];
      for (int k = 0; k < 4; k++)
        w[k] = mad(g->at, q[k], g->r);
      if (j > 1)
        tri(f, w[0], w[1], w[2], q[0], q[1], q[2], none, none, none, p);
      tri(f, w[0], w[2], w[3], q[0], q[2], q[3], none, none, none, p);
      if (j == DOWN) // closes hairline cracks from behind, with edges that lie elsewhere
        tri(f, behind, w[2], w[3], to, to, to, none, none, none, p);
    }
    for (int i = 0; i <= AROUND; i++)
      n[0][i] = n[1][i];
  }
}

// Where a ray from the camera meets it: a direction in its own directions.
static inline V globe_hit(const Globe *g, const Frame *f, V ray) {
  V to = sub(g->at, f->cam.o);
  float along = dot(to, ray);
  V past = mad(mul(to, -1), ray, along); // from its middle to where the ray passes nearest
  float deep = g->r * g->r - dot(past, past);
  return globe_own(g, norm(mad(past, ray, -sqrtf(fmaxf(deep, 0)))));
}

static inline float globe_units(const Globe *g, V d) { // units of the picture in one radius, there
  return g->lens / len(sub(d, g->eye));
}

// Whether the ground there slides through the picture too fast for the eye: 0 no, 1 far too fast.
static inline float globe_hurry(const Globe *g, V d) {
  V to = sub(d, g->eye);
  float far = len(to), ahead = dot(g->going, to) / far;
  float slides = g->lens / far * sqrtf(fmaxf(dot(g->going, g->going) - ahead * ahead, 0));
  return smooth(20, 85, slides); // units in one picture
}

// What is to be seen at one place of ground that slides through the picture.
typedef struct {
  V d;         // the place whose colour it has
  float ink;   // the brightness of the stroke
  float share; // how far that is drawn out, 0 to 1
} Rush;

// Ground in a hurry is drawn out along the way of flight, into strokes that lie still on it, side
// by side in planes through the line on which we pass. Each has the colour of the place in its
// middle. The faster that slides, the more of them have grown out of their middles, herd after
// herd, until all meet. Where the ground bends away at the side there are none.
static inline Rush globe_rush(const Globe *g, V d) {
  const float narrow = .018f; // an angle round the line
  Rush still = {d, 1, 0};
  if (g->fastest < 20)
    return still;
  float low = len(g->near);
  V down = mul(g->near, -1 / low), side = cross(g->way, down), to = sub(d, g->near);
  float turn = atan2f(dot(to, side), dot(to, down));
  float luck = rnd(floori(turn / (2 * narrow)), 0, 691); // one broad row, two, or four fine ones
  int fine = luck < .3f ? 0 : luck < .7f ? 1 : 2;
  float width = ldexpf(2 * narrow, -fine), length = 10 + 6 * fine;
  float row = (floori(turn / width) + .5f) * width, m = low * cosf(row);
  float deep = m * m + 1 - low * low; // below 0 it passes beside the ball
  float away = m - sqrtf(fmaxf(deep, 0)), s = dot(d, g->way) / away;
  Stroke k = stroke_of(s, turn, width, length, 0, 1, 690 + fine);
  deep -= k.mid * away * k.mid * away;
  if (deep < 0)
    return still;
  V off = add(mul(down, cosf(row)), mul(side, sinf(row)));
  V mid = add(mad(g->near, g->way, k.mid * away), mul(off, m - sqrtf(deep)));
  float share = globe_hurry(g, mid) * smooth(.1f, .5f, sqrtf(deep));
  float late = .4f * k.r + .9f * noise(row / .22f + 40, k.mid / .5f + 40, 692) - .15f;
  share = smooth(0, .35f, share - .65f * clamp(late, 0, 1));
  if (fabsf(s - k.mid) + k.round > 1.5f * share * width * length)
    return still;
  return (Rush){mid, k.ink, share};
}

// The width that strokes should have there, in radii: alike in the picture, but never too wide for
// a small ball.
static inline float globe_wide(float units) { return fminf(25 / units, .35f); }

// How much a stroke covers those of finer sets. wide: the width it should have at its middle,
// set: its own is 2^set.
static inline float globe_cover(float wide, int set, float luck) {
  return smooth(0, .15f, log2f(wide) + .8f * (luck - .5f) - set);
}

// From day to night the tones change in steps. Each row takes a step at its own place; this is how
// far from it, along the row, one has to ask for the light. Few rows reach as far as `most`, and
// some end in two halves, so that long and short, broad and narrow ends reach into one another.
// t: the place across the row. slope: how the light grows along it; its sign keeps lit ends round.
static inline float globe_end(const Stroke *k, float t, float width, float most, int seed,
                              float slope) {
  float y = 2 * (t - k->t) / width, wide = .5f * width; // y: -1 to 1 across it
  int part = 0;
  if (rnd(k->row, seed, 618) < .4f) {
    part = y > 0 ? 1 : 2;
    y = 2 * fabsf(y) - 1;
    wide *= .5f;
  }
  float own = 2 * rnd(k->row, seed, 619 + part) - 1;
  float round = wide * (1 - sqrtf(fmaxf(1 - .97f * y * y, 0)));
  own *= most * (.3f + .7f * own * own);
  return slope > 0 ? own - round : own + round;
}

// How squarely we look down on a place: 1 from straight above, 0 at the outer edge of the ball.
static inline float globe_facing(const Globe *g, V d) { return dot(d, norm(sub(g->eye, d))); }

// A line of so many metres, but never thinner than `least` units of the picture.
static inline void globe_pen(Frame *f, const Globe *g, V a, V b, float metres, float least, V c) {
  float unit = len(sub(b, f->cam.o)) / g->lens;
  draw_line(f, a, b, fmaxf(metres, least * unit), c, (Pen){.min = .5f, .fade = .021f});
}
