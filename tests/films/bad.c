// bad.c: one mistake a film can make in each shot, and in each value of FILM_CASE.
#ifndef FILM_CASE
#define FILM_CASE 0
#endif
enum { NO_HEIGHT = 1, BAD_KIND, NO_LIE, NO_N_LIES, SHORT_SHOT, GROUND_FADES };
#define GROUND_FLAGS (FILM_CASE == GROUND_FADES ? FADES : 0)
#include "plain.h"

static volatile float minus = -1; // or clang -ffast-math works the root out itself and drops it
static float height(float x, float z) {
  return FILM_CASE == NO_HEIGHT && x > 5 && x < 20 ? sqrtf(minus - x * x) : 0;
}

static int kind(V p, V n) {
  if (p.x < 0)
    return GRASS;
  return FILM_CASE == BAD_KIND ? ONDA_INKS : FILM_CASE == NO_LIE ? RED : GRASS;
}

static const Lie lies[] = {{.tuft = 1}};

// Eighteen triangles, each with one number of its corners that is none, or without end.
static void no_corners(Frame *f) {
  for (int k = 0; k < 18; k++) {
    float p[3][3] = {{-9, 0, 5}, {9, 0, 5}, {0, 8, 5}}, none = sqrtf(minus);
    p[k % 9 / 3][k % 3] = k < 9 ? none : -1 / (minus + 1);
    V a = v3(p[0][0], p[0][1], p[0][2]), b = v3(p[1][0], p[1][1], p[1][2]),
      c = v3(p[2][0], p[2][1], p[2][2]), n = v3(0, 0, -1);
    tri(f, a, b, c, n, n, n, a, b, c, (Part){POST});
  }
}

static void scenery(Frame *f) {
  if (f->shot->id == 9)
    powder(f, v3(0, 2, 0), 1, 1, 1, 0);
  if (f->shot->id == 17 || f->shot->id == 18)
    block(f, v3(0, 2, 0), 1, 2, 1, POST);
  if (f->shot->id == 17)
    no_corners(f);
}

static void same_point(Frame *f) { camera(f, v3(0, 4, -20), v3(0, 4, -20), 45, 0, 0); }
static void no_angle(Frame *f) { camera(f, v3(0, 4, -20), v3(0, 2, 0), 0, 0, 0); }
static void great_angle(Frame *f) { camera(f, v3(0, 4, -20), v3(0, 2, 0), 200, 0, 0); }
static void nowhere(Frame *f) { camera(f, v3(sqrtf(-1 - f->t), 4, -20), v3(0, 2, 0), 45, 0, 0); }
static void no_camera(Frame *f) { f->sun = v3(0, 1, 0); }

static void no_sun(Frame *f) {
  view(f);
  f->sun = v3(0, 0, 0);
}

static void no_shadow_size(Frame *f) {
  view(f);
  f->shadow_size = 0;
}

static void bodies(Frame *f) {
  int id = f->shot->id;
  float none = sqrtf(minus);
  V stick[] = {{1, 0}, {id == 12 ? none : 1, 2}};
  view(f);
  lathe(f, v3(0, 0, 0), v3(id == 13 ? none : 1, 0, 0), v3(0, 1, 0), v3(0, 0, 1), stick,
        id == 11 ? 1 : 2, id == 10 ? 2 : 8, (Part){POST});
}

static void punch_1(Frame *f) {
  view(f);
  f->punch = 1;
}

static void no_look(Frame *f) {
  view(f);
  use_look(f, sqrtf(-1 - f->t));
}

static void no_layer(Frame *f) {
  view(f);
  f->layer = f->shot->id == 19 ? 3 : -3;
  if (f->shot->id == 19)
    block(f, v3(0, 2, 0), 1, 2, 1, POST);
  else
    line(f, v3(0, 2, 0), v3(1, 2, 0), .1f, f->haze, (Pen){0});
}

static const Shot shots[] = {
    {2, view, "good", .id = 1},
    {2, same_point, "same point", .id = 2},
    {2, no_angle, "no angle", .id = 3},
    {2, great_angle, "great angle", .id = 4},
    {2, nowhere, "nowhere", .id = 5},
    {2, no_camera, "no camera", .id = 6},
    {2, no_sun, "no sun", .id = 7},
    {2, no_shadow_size, "no shadow size", .id = 8},
    {2, view, "powder in scenery", .id = 9},
    {2, bodies, "a body with two sides", .id = 10},
    {2, bodies, "a profile of one point", .id = 11},
    {2, bodies, "a radius that is no number", .id = 12},
    {2, bodies, "nor a direction", .id = 13},
    {2, punch_1, "punch 1", .id = 14},
    {2, no_look, "no look", .id = 15},
    {2, view, "corners that are no numbers", .id = 17},
    {2, view, "the same without them", .id = 18},
    {2, no_layer, "layer 3", .id = 19},
    {2, no_layer, "layer -3", .id = 20},
    {FILM_CASE == SHORT_SHOT ? .01f : 2, view, "the last one", .id = 16},
};

const Film film = {
    FILM_BASICS,
    .ground = {.height = height,
               .kind = kind,
               .lie = lies,
               .n_lies = FILM_CASE == NO_N_LIES ? 0 : COUNT(lies)},
    .scenery = scenery,
};
