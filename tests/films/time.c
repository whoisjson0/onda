// time.c: values that go through keys, and the clock of the whole film. In pass 1 it says what the
// clock shows wherever the engine calls the film; tests/engine.sh compares that. Colours as in
// plain.h.
#include "onda.h"
#include <stdio.h>
#ifndef CUTS
#define CUTS 1 // 0: the same 60 frames in one shot
#endif

enum { WHITE, RED, YELLOW, BLUE }; // inks
enum { WALL = GROUND + 1, BAR };
static const Look looks[] = {
    {.ink = {[WHITE] = {{1, 1, 1}, {1, 1, 1}, {1, 1, 1}},
             [RED] = {{.9f, .1f, .1f}, {.9f, .1f, .1f}, {.9f, .1f, .1f}},
             [YELLOW] = {{.9f, .9f, .1f}, {.9f, .9f, .1f}, {.9f, .9f, .1f}},
             [BLUE] = {{.1f, .1f, .9f}, {.1f, .1f, .9f}, {.1f, .1f, .9f}}},
     .under = {1, 1, 1}}};

// ---- keys -----------------------------------------------------------------------
static int right;

static void expect(const char *what, float got, float wanted, float off) {
  if (fabsf(got - wanted) <= off)
    right++;
  else
    fprintf(stderr, "keys: %s: %.7g, expected %.7g\n", what, got, wanted);
}

static const V hill[] = {{1, 2}, {3, 6}, {3.5f, 6.5f}, {4, 6}, {6, 0}, {7, 0}};

static void try_keys(void) {
  static const char *const name[] = {"straight", "eased", "smooth"};
  const float d = 1 / 1024.f;
  right = 0;
  for (int how = STRAIGHT; how <= SMOOTH; how++) {
    for (int i = 0; i < COUNT(hill); i++)
      expect(name[how], tween(hill[i].x, how, hill, COUNT(hill)), hill[i].y, 0);
    expect("long before the first", tween(-1e6f, how, hill, COUNT(hill)), 2, 0);
    expect("just before the first", tween(1 - d, how, hill, COUNT(hill)), 2, 0);
    expect("just after the last", tween(7 + d, how, hill, COUNT(hill)), 0, 0);
    expect("long after the last", tween(1e6f, how, hill, COUNT(hill)), 0, 0);
    for (int t = 0; t < 4; t++)
      expect("a single key", TWEEN(t, how, {2, 7}), 7, 0);
    expect("no key", tween(2, how, hill, 0), 0, 0);
    expect("no key on the spot", TWEEN(1, how), 0, 0);
    expect("just before a jump", TWEEN(1 - d, how, {0, 0}, {1, 0}, {1, 5}, {2, 5}), 0, 0);
    expect("at a jump", TWEEN(1, how, {0, 0}, {1, 0}, {1, 5}, {2, 5}), 5, 0);
    // it stays between the keys on both sides
    int past = 0;
    for (float t = 1; t < 7; t += d)
      for (int i = 1; i < COUNT(hill); i++)
        if (t >= hill[i - 1].x && t < hill[i].x) {
          float a = hill[i - 1].y, b = hill[i].y, v = tween(t, how, hill, COUNT(hill));
          past += v < fminf(a, b) - 1e-5f || v > fmaxf(a, b) + 1e-5f;
        }
    expect("moments past a key", past, 0, 0);
  }
  expect("straight, between", TWEEN(1.5f, STRAIGHT, {0, 0}, {1, 1}, {2, 3}), 2, 1e-6f);
  expect("eased, between", TWEEN(1.25f, EASED, {0, 0}, {1, 1}, {2, 3}), 1.3125f, 1e-6f);
  // smooth: it passes the middle key at 2 * 1 * 2 / (1 + 2) a second
  expect("smooth, before", TWEEN(.5f, SMOOTH, {0, 0}, {1, 1}, {2, 3}), 1 / 3.f, 1e-6f);
  expect("smooth, after", TWEEN(1.5f, SMOOTH, {0, 0}, {1, 1}, {2, 3}), 2 + 1 / 6.f, 1e-6f);
  for (int side = -1; side <= 1; side += 2) { // how fast, just before and just after a key
    expect("a pass", (TWEEN(1 + side * d, SMOOTH, {0, 0}, {1, 1}, {2, 3}) - 1) * side / d, 4 / 3.f,
           .01f);
    expect("a rest", (TWEEN(1 + side * d, EASED, {0, 0}, {1, 1}, {2, 3}) - 1) * side / d, 0, .01f);
  }
  fprintf(stderr, "keys: %d right\n", right);
}

// ---- the clock ------------------------------------------------------------------
static void say(const Frame *f, const char *where) {
  if (f->pass == 1)
    fprintf(stderr, "%s %d %d %.9g %.9g\n", where, f->shot->id, f->n, f->t, f->clock);
}
static void begin(Frame *f) { say(f, f->plan ? "begin" : "plan"); }
static void scenery(Frame *f) { say(f, "scenery"); }
static void casters(Frame *f) { say(f, "casters"); }

static void scene(Frame *f) { // a wall, 14 m by 8 in the picture, at height 0 below
  camera(f, v3(7, 4, -20), v3(7, 4, 0), 22.6f, 0, 0);
  quad(f, v3(0, 0, 0), v3(14, 0, 0), v3(14, 8, 0), v3(0, 8, 0), v3(0, 0, -1), (Part){WALL});
}

static void world(Frame *f) {
  say(f, "world");
  if (f->pass == 1 && f->n == 0)
    try_keys();
}

// Painting may ask for both: a hill made of keys, red, and above it a yellow bar as long as the
// film has run, 4 m to the second.
static V paint_wall(const Frame *f, Spot *s) {
  if (s->p.y > 7)
    return f->ink[s->p.x < 4 * f->clock ? YELLOW : WHITE][0];
  float high = f->shot->id == 2 ? TWEEN(s->p.x, STRAIGHT, {2, 0}, {7, 6}, {12, 0})
                                : tween(s->p.x / 2, SMOOTH, hill, COUNT(hill));
  high += tween(s->p.x, EASED, hill, 0); // no key: 0
  return f->ink[s->p.y < high ? RED : WHITE][0];
}

static const Material materials[] = {
    [WALL] = {"wall", WHITE, OWNLIGHT | EVEN | STEADY | NOEDGE, .gap = -1, .paint = paint_wall}};

static const Shot shots[] = {
#if CUTS
    {1.02f, scene, "24 frames and a half", .id = 1},
    {1, scene, "on twos", 2, .id = 2},
    {.5f, scene, "the last", .id = 3},
#else
    {2.5f, scene, "all in one", .id = 1},
#endif
};

const Film film = {
    .shots = shots,
    .n_shots = COUNT(shots),
    .looks = looks,
    .n_looks = COUNT(looks),
    .materials = materials,
    .n_materials = COUNT(materials),
    .haze = {.most = -1},
    .begin = begin,
    .scenery = scenery,
    .casters = casters,
    .world = world,
};
