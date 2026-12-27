// plain.h: what the test films share: pure colours that tests/pixels.c can tell apart, and a
// flat green land under a white sky. Lit things are red, their shade is purple; the shade on the
// ground is blue; the haze is yellow.
#include "onda.h"
#ifndef GROUND_FLAGS
#define GROUND_FLAGS 0
#endif

enum { GRASS, RED, SMOKE, BAND }; // inks
enum { POST = GROUND + 1, MOVER, LAMP, GLAD, FLAT, STUCK, PROBE, STROKE_PROBE, AS_STUCK, NOT_AS_STUCK };
enum { ON_THING = 1, ON_SLAT, AT_ZERO, IN_PIXEL, NO_STROKE, FAR_NOISE }; // part ids for the probes

static const Look looks[] = {
    {.ink = {[GRASS] = {{.1f, .9f, .1f}, {.1f, .9f, .1f}, {.1f, .1f, .9f}},
             [RED] = {{.9f, .1f, .1f}, {.9f, .1f, .1f}, {.4f, .05f, .4f}},
             [SMOKE] = {{.1f, .1f, .9f}, {.1f, .1f, .9f}, {.1f, .1f, .9f}},
             [BAND] = {{.9f, .1f, .1f}, {.9f, .1f, .1f}, {.9f, .1f, .1f}}},
     .band = {{1, 1, 1}, {1, 1, 1}, {1, 1, 1}, {1, 1, 1}, {1, 1, 1}, {1, 1, 1}, {1, 1, 1}},
     .sun = {1, 1, 1},
     .haze = {.9f, .9f, .1f},
     .under = {1, 1, 1}},
};

static V paint_glad(const Frame *f, Spot *s) { return f->lit[0]; } // the tint a look leaves out

static V paint_stuck(const Frame *f, Spot *s) { // shows the single strokes
  return s->tone == 2 ? f->ink[SMOKE][0] : s->jn > 0 ? f->ink[RED][0] : f->haze;
}

static V paint_probe(const Frame *f, Spot *s) { // yellow, but red where it is told something wrong
  float column = s->p.x * f->cam.f / s->dist + f->cam.cx;
  float aside = .64422f * (s->p.x - 7.3f) + .76484f * (s->p.z + 3.1f) + 6;
  float far = noise(s->p.x * 1e9f, 3e9f, 1), loud = wander(s->p.x, 400000000);
  int wrong = s->id == ON_THING    ? fabsf(s->local.x - s->p.x) > .02f
              : s->id == ON_SLAT   ? fabsf(aside) > .09f
              : s->id == AT_ZERO   ? fabsf(s->p.y) > .02f
              : s->id == IN_PIXEL  ? fabsf(column - floorf(column) - .5f) > .1f
              : s->id == NO_STROKE ? s->jn != 0
                                   : far < 0 || far > 1 || loud < -1 || loud > 1;
  return wrong ? f->ink[RED][0] : f->haze;
}

static const Material materials[] = {
    [GROUND] = {"ground", GRASS, GROUND_FLAGS, .gap = -1},
    [POST] = {"post", RED, .gap = -1, .model = {.9f, .1f, .1f}},
    [MOVER] = {"mover", RED, CASTS, .gap = -1},
    [LAMP] = {"lamp", RED, OWNLIGHT, .gap = -1},
    [GLAD] = {"glad", RED, .gap = -1, .paint = paint_glad},
    [FLAT] = {"flat", RED, OWNLIGHT | EVEN, .gap = -1},
    [STUCK] = {"stuck", .flags = LOCAL | NEARSIZE, .nib = 60, .length = 4, .gap = -1,
               .paint = paint_stuck},
    [PROBE] = {"probe", .flags = LOCAL | NEARSIZE | STEADY | EVEN, .gap = -1, .paint = paint_probe},
    [STROKE_PROBE] = {"probe with strokes", .flags = LOCAL | NEARSIZE, .nib = 240, .length = 4,
                      .gap = -1, .paint = paint_probe},
    [AS_STUCK] = {"with its seed", .seed = STUCK, .flags = LOCAL | NEARSIZE, .nib = 60, .length = 4,
                  .gap = -1, .paint = paint_stuck},
    [NOT_AS_STUCK] = {"with its own", .flags = LOCAL | NEARSIZE, .nib = 60, .length = 4, .gap = -1,
                      .paint = paint_stuck},
};

static inline void block(Frame *f, V centre, float x, float y, float z, int material) {
  box(f, centre, v3(x, 0, 0), v3(0, y, 0), v3(0, 0, z), (Part){material, GRAIN_Y, 1});
}

static void view(Frame *f) { // the plain camera: 20 m back, looking at the middle
  f->sun = norm(v3(-.5f, .6f, -.4f));
  camera(f, v3(0, 4, -20), v3(0, 2, 0), 45, 0, 0);
}

#define FILM_BASICS                                                                                \
  .shots = shots, .n_shots = COUNT(shots), .looks = looks, .n_looks = COUNT(looks),                \
  .materials = materials, .n_materials = COUNT(materials), .powder_ink = SMOKE
