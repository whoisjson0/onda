// places.c: things whose places and shadows are known, for `film ... -report`. The film says itself,
// to standard error, at which pixel of the picture each place lies: "ask NAME X,Y".
// -DNAMED tells what makes a thing, as a film in Onda does; then a rope comes first in scenery.
// -DNEVER=MATERIAL makes nothing of that material, -DNO_LINES no lines: ONDA_PICK must draw the same.
#include "onda.h"
#include <stdio.h>

enum { INK };
enum { POST = GROUND + 1, MOVER, VEIL, HOLES, LAMP, HIDDEN_ONE };
static const Look looks[] = {{.ink = {[INK] = {{.9f, .1f, .1f}, {.5f, .1f, .1f}, {.2f, .1f, .4f}}},
                              .band = {{1, 1, 1}, {1, 1, 1}, {1, 1, 1}, {1, 1, 1}, {1, 1, 1},
                                       {1, 1, 1}, {1, 1, 1}},
                              .sun = {1, 1, 1},
                              .haze = {1, 1, 1},
                              .under = {1, 1, 1}}};
static V whole(const Frame *f, Spot *s) { return f->ink[INK][0]; }
static V holes(const Frame *f, Spot *s) { // nowhere to be seen
  s->fade = 1;
  return f->ink[INK][0];
}
static const Material materials[] = {
    [GROUND] = {"ground", INK, .gap = -1},
    [POST] = {"post", INK, .gap = -1},
    [MOVER] = {"mover", INK, CASTS, .gap = -1},
    [VEIL] = {"veil", INK, FADES, .gap = -1, .paint = whole},
    [HOLES] = {"holes", INK, FADES, .gap = -1, .paint = holes},
    [LAMP] = {"lamp", INK, OWNLIGHT, .gap = -1},
    [HIDDEN_ONE] = {"caster", INK, CASTS, .gap = -1},
};
static float height(float x, float z) { return 0; }

#ifndef NEVER
#define NEVER 0
#endif
#ifdef NO_LINES
#define line(...) ((void)0)
#endif
static void block(Frame *f, V centre, float x, float y, float z, int material, int id) {
  if (material == NEVER)
    return;
  box(f, centre, v3(x, 0, 0), v3(0, y, 0), v3(0, 0, z), (Part){material, GRAIN_Y, id});
}
#ifdef NAMED
void onda_made_by(const Frame *f, const char *thing, const char *line, const char *library, const char *from,
                  int is_named);
#define MADE_BY(thing) onda_made_by(f, thing, "film.onda:1", "", "", 0)
#else
#define MADE_BY(thing) ((void)0)
#endif
static void scenery(Frame *f) {
#ifdef NAMED
  MADE_BY("rope");
  for (int i = 0; i < 5; i++)
    line(f, v3(-14, 5 + i, -3), v3(-14, 5 + i, 5), .8f, f->ink[INK][0], (Pen){.min = 1});
#endif
  MADE_BY("still_one");
  block(f, v3(-6, 3, 0), .5f, 3, .5f, POST, 5);
  line(f, v3(-14, 5, -3), v3(-14, 5, 5), .8f, f->ink[INK][0], (Pen){.min = 1});
}
static void casters(Frame *f) { block(f, v3(12, 6, 0), 1, 1, 1, HIDDEN_ONE, 9); }
static void world(Frame *f) {
  MADE_BY("moving_one");
  block(f, v3(4, 3, 0), .5f, 3, .5f, MOVER, 7);
  block(f, v3(0, 1, 4), 1, 1, .3f, LAMP, 8);
  // on the way from the camera to the post and to the mover
  block(f, v3(-5.4f, 5.4f, -3.05f), .3f, .3f, .02f, VEIL, 11);
  block(f, v3(3.6f, 5.4f, -3.05f), .3f, .3f, .02f, HOLES, 12);
  line(f, v3(-9, 13, 0), v3(9, 13, 0), .6f, f->ink[INK][0], (Pen){.min = 3});
}
static void ask(Frame *f, const char *name, V p) {
  V d = sub(p, f->cam.o);
  float far = dot(d, f->cam.F);
  if (f->n == 12) // the picture itself, no set-up
    fprintf(stderr, "ask %s %d,%d\n", name, (int)(f->cam.cx + dot(d, f->cam.R) / far * f->cam.f),
            (int)(f->cam.cy - dot(d, f->cam.U) / far * f->cam.f));
}
static V shadow_of(Frame *f, V p) { return mad(p, f->sun, -p.y / f->sun.y); }
static void scene(Frame *f) {
  f->sun = norm(v3(-.5f, .9f, .35f));
  f->shadow_at = v3(4, 0, 0);
  f->shadow_size = 8;
  camera(f, v3(0, 9, -26), v3(0, 5, 0), 55, 0, 0);
  ask(f, "still", shadow_of(f, v3(-6, 4, 0)));
  ask(f, "moving", shadow_of(f, v3(4, 4, 0)));
  ask(f, "casters", shadow_of(f, v3(12, 6, 0)));
  ask(f, "line", shadow_of(f, v3(-14, 5, 1)));
  ask(f, "open", v3(0, 0, -6));
  ask(f, "post", v3(-6, 2, -.5f));
  ask(f, "lamp", v3(0, 1, 3.7f));
  ask(f, "veil", v3(-5.4f, 5.4f, -3.07f));
  ask(f, "holes", v3(3.6f, 5.4f, -3.07f));
  ask(f, "over", v3(0, 13, 0));
  ask(f, "sky", v3(0, 15, 0));
}
static const Shot shots[] = {{1, scene, "Places"}};
const Film film = {.shots = shots, .n_shots = 1, .looks = looks, .n_looks = 1,
                   .materials = materials, .n_materials = COUNT(materials), .ground = {.height = height},
                   .scenery = scenery, .casters = casters, .world = world};
