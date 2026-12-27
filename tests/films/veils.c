// veils.c: FADES beside all that is drawn before and after it, for tests/look.sh and engine.sh.
#include "plain.h"

enum { MIST = STROKE_PROBE + 1, RAIN };
enum { STILL = 1, NEARER, TRAVELS, FLASH, CLOUDS };

static float height(float x, float z) { return 0; }

static void scenery(Frame *f) {
  for (int i = 0; i < 9; i++)
    block(f, v3(-12 + 3 * i, 2, 2 + 9 * rnd(i, 1, 3)), .5f, 2, .5f, POST);
  V n = v3(0, 0, -1); // a veil that stands still, and one that crosses it
  quad(f, v3(-18, 0, 6), v3(18, 0, 6), v3(18, 7, 6), v3(-18, 7, 6), n, (Part){MIST, .id = 1});
  quad(f, v3(-18, 0, 1), v3(18, 0, 9), v3(18, 7, 9), v3(-18, 7, 1), norm(v3(8, 0, -36)),
       (Part){MIST, .id = 2});
}

static void world(Frame *f) {
  float z = f->cam.o.z + 6;
  block(f, v3(4 * f->u - 2, 1, 4), 1, 1, 1, MOVER);
  if (f->shot->id == CLOUDS) {
    powder(f, v3(-3, 2, 3), 2, .5f, 1, 0); // before the veils and behind them
    powder(f, v3(4, 2, 12), 3, .5f, 2, 0);
    line(f, v3(-9, 1, 3), v3(9, 5, 12), .3f, f->ink[RED][0], (Pen){1});
  }
  quad(f, v3(-9, -1, z), v3(9, -1, z), v3(9, 9, z), v3(-9, 9, z), v3(0, 0, -1), (Part){RAIN});
}

static void fall(const Frame *f, const Spot *s, Course *w) {
  w->s = s->p.y + .2f * s->p.x + 9 * f->t;
  w->t = s->p.x - .2f * s->p.y;
}

static V paint_mist(const Frame *f, Spot *s) {
  s->fade = smooth(1, 6, s->p.y + 2 * noise(s->p.x * .3f, s->id, 5));
  return f->ink[s->id == 2 ? SMOKE : RED][s->tone];
}

static V paint_rain(const Frame *f, Spot *s) {
  s->glow = 1;
  s->fade = .85f;
  return f->lit[0];
}

static void scene(Frame *f) {
  int id = f->shot->id;
  view(f);
  if (id == NEARER) // strokes come while it goes in
    camera(f, v3(0, 4, -40 + 30 * f->u), v3(0, 2, 40), 45, 0, 0);
  if (id == TRAVELS)
    f->velocity = v3(70, 0, 0);
  if (id == FLASH)
    f->flash = (FrameFlash){1, {.1f, 0, .2f}, {.9f, .2f, .1f}, {1, .9f, .5f}};
}

#ifndef OTHERS // 0: a film with no flag but FADES
#define OTHERS ~0
#endif
static const Material veiled[] = {
    [GROUND] = {"ground", GRASS, .gap = -1},
    [POST] = {"post", RED, CASTS & OTHERS, .gap = -1},
    [MOVER] = {"mover", RED, CASTS & OTHERS, .gap = -1},
    [MIST] = {"mist", RED, FADES, .nib = 20, .length = 8, .paint = paint_mist},
    [RAIN] = {"rain", RED, FADES | (EVEN & OTHERS), .nib = 5, .length = 20, .gap = -1,
              .paint = paint_rain, .flow = fall},
};
static const Shot shots[] = {
    {2, scene, "still", .id = STILL},   {2, scene, "nearer", .id = NEARER},
    {2, scene, "travels", .id = TRAVELS}, {2, scene, "flash", .id = FLASH},
    {2, scene, "clouds", .id = CLOUDS},
};
const Film film = {.shots = shots, .n_shots = COUNT(shots), .looks = looks, .n_looks = COUNT(looks),
                   .materials = veiled, .n_materials = COUNT(veiled), .powder_ink = SMOKE,
                   .ground = {.height = height}, .haze = {.near = 10, .far = 60},
                   .scenery = scenery, .world = world};
