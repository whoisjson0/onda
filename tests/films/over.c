// over.c: film.over runs after everything else is drawn, so what it changes reaches only what is
// drawn from then on: its own lines and the last pass (flare, flash, focus lines), never the ground,
// the shapes, the haze or the strokes.
#include "onda.h"

enum { GRASS, RED };
enum { BOX = GROUND + 1 };
enum { CHANGES = 1, LAMPS, BLINK }; // shot ids

int over_has_run; // read by paint()

static const Look looks[] = {
    {.ink = {[GRASS] = {{.2f, .8f, .2f}, {.2f, .6f, .2f}, {.1f, .3f, .4f}},
             [RED] = {{.9f, .2f, .1f}, {.7f, .2f, .1f}, {.4f, .1f, .3f}}},
     .band = {{1, .9f, .8f}, {.9f, .9f, .9f}, {.7f, .8f, .9f}, {.5f, .7f, .9f},
              {.4f, .6f, .9f}, {.3f, .5f, .9f}, {.3f, .5f, .9f}},
     .haze = {.8f, .8f, .9f},
     .under = {1, 1, 1}},
    {.ink = {[GRASS] = {{.1f, .1f, .4f}, {.1f, .1f, .3f}, {0, 0, .2f}},
             [RED] = {{.3f, .1f, .4f}, {.2f, .1f, .3f}, {.1f, .1f, .2f}}},
     .haze = {.1f, .1f, .2f},
     .under = {.2f, .2f, .4f}},
};

static V paint(const Frame *f, Spot *s) { return over_has_run ? v3(0, 0, 1) : f->ink[RED][s->tone]; }

static const Material materials[] = {[GROUND] = {"ground", GRASS},
                                     [BOX] = {"box", RED, .paint = paint}};

static float height(float x, float z) { return 0; }
static void begin(Frame *f) { over_has_run = 0; }

static void scene(Frame *f) { camera(f, v3(0, 4, -20), v3(0, 3, 0), 45, 0, 0); }

static void world(Frame *f) { // one near, one far in the haze
  box(f, v3(-4, 3, 0), v3(2, 0, 0), v3(0, 3, 0), v3(0, 0, 2), (Part){BOX, GRAIN_Y, 1});
  box(f, v3(8, 6, 40), v3(4, 0, 0), v3(0, 6, 0), v3(0, 0, 4), (Part){BOX, GRAIN_Y, 2});
}

static void over(Frame *f) {
  over_has_run = 1;
  if (f->shot->id == CHANGES) {
    use_look(f, 1); // for the colour of this line alone
    draw_line(f, v3(-6, 8, 0), v3(6, 8, 0), .3f, f->ink[RED][0], (Pen){0});
    for (int tone = 0; tone < 3; tone++)
      f->ink[GRASS][tone] = f->ink[RED][tone] = v3(1, 1, 0);
    f->haze = v3(1, 0, 1);
  } else if (f->shot->id == LAMPS) {
    f->flare.at = v3(4, 6, 0);
    f->flare.core = v3(1, 1, 1);
    f->flare.warm = v3(1, .8f, .3f);
    f->flare.size = 1;
    f->focus.amount = 1;
    f->focus.x = f->focus.y = .5f;
    f->focus.c = v3(.1f, .1f, .3f);
  } else {
    f->flash.on = 1;
    f->flash.dark = v3(.1f, .1f, .4f);
    f->flash.mid = v3(1, .3f, .4f);
    f->flash.light = v3(1, .95f, .8f);
  }
}

static const Shot shots[] = {
    {1, scene, "over changes colours", .id = CHANGES},
    {1, scene, "over lights a flare and speed lines", .id = LAMPS},
    {1, scene, "over flashes", .id = BLINK},
};

const Film film = {
    .shots = shots,
    .n_shots = COUNT(shots),
    .looks = looks,
    .n_looks = COUNT(looks),
    .materials = materials,
    .n_materials = COUNT(materials),
    .ground = {.height = height},
    .haze = {.near = 15, .far = 80, .most = .8f},
    .begin = begin,
    .world = world,
    .over = over,
};
