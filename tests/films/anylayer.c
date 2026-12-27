// anylayer.c: things of every kind at random places, .5 m to 50 km away, and all of them in one layer:
// which one, the picture must not show. Shots 1 to 5 have them in layers -2 to 2, 6 to 10 again while the
// camera travels.
#include "plain.h"

enum { VEIL = NOT_AS_STUCK + 1, HAZY };

static V paint_thin(const Frame *f, Spot *s) { s->fade = .5f; return f->ink[SMOKE][0]; }

static const Material kinds[] = {
    [GROUND] = {"ground", GRASS, .gap = -1},
    [POST] = {"post", RED},
    [STUCK] = {"stuck", .flags = LOCAL | NEARSIZE, .nib = 60, .length = 4, .paint = paint_stuck},
    [VEIL] = {"veil", SMOKE, FADES, .paint = paint_thin},
    [HAZY] = {"hazy", SMOKE, .haze = 1},
};

static int layer_of_all(const Frame *f) { return (f->shot->id - 1) % 5 - 2; }

static void scene(Frame *f) {
  view(f);
  camera(f, v3(0, 4, 0), v3(0, 4, 10), 60, 0, 0);
  f->velocity = v3(f->shot->id > 5 ? 60 : 0, 0, 0);
}

static void things(Frame *f, int from) {
  static const int all[] = {POST, STUCK, HAZY, VEIL};
  for (int i = from; i < from + 60; i++) {
    float z = .5f * powf(1e5f, rnd(i, 1, 5)), r = z * (.02f + .1f * rnd(i, 4, 5));
    V p = v3((rnd(i, 2, 5) - .5f) * z * 1.6f, 4 + (rnd(i, 3, 5) - .5f) * z, z);
    box(f, p, v3(r, r * .3f, 0), v3(-r * .3f, r, 0), v3(0, r * .2f, r),
        (Part){all[i % 4], GRAIN_Y, i, i % 5 ? 0 : RIDES});
    if (i % 6 == 0)
      line(f, v3(p.x - r * 3, p.y, z), v3(p.x + r * 3, p.y + r, z * 1.1f), r * .2f, v3(0, 0, 1), (Pen){.smear = 1});
  }
}

static void scenery(Frame *f) {
  f->layer = layer_of_all(f);
  things(f, 0);
}

static void world(Frame *f) {
  f->layer = layer_of_all(f);
  things(f, 100);
  for (int i = 0; i < 30; i++) {
    float z = 3 * powf(1e3f, rnd(i, 1, 9));
    powder(f, v3((rnd(i, 2, 9) - .5f) * z, 4 + (rnd(i, 3, 9) - .5f) * z, z), z * .12f, .8f, i, i);
  }
}

static void over(Frame *f) {
  f->layer = layer_of_all(f);
  for (int i = 0; i < 30; i++) {
    float z = 1.5f * powf(1e4f, rnd(i, 1, 19));
    V p = v3((rnd(i, 2, 19) - .5f) * z, 4 + (rnd(i, 3, 19) - .5f) * z, z);
    if (i % 2)
      draw_disc(f, p, z * .02f, v3(1, 0, 1), 0);
    else
      draw_star(f, p, 1, v3(1, 1, 0), v3(1, .5f, 0));
  }
}

#define IN(n) {1, scene, "layer " #n, .id = n}
static const Shot shots[] = {IN(1), IN(2), IN(3), IN(4), IN(5), IN(6), IN(7), IN(8), IN(9), IN(10)};

const Film film = {.shots = shots, .n_shots = COUNT(shots), .looks = looks, .n_looks = COUNT(looks),
                   .materials = kinds, .n_materials = COUNT(kinds), .powder_ink = SMOKE,
                   .haze = {20, 40000, .8f}, .scenery = scenery, .world = world, .over = over};
