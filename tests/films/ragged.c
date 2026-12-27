// ragged.c: a flat wall that the sun just grazes, a hair above the edge between half and shade, and one that it
// meets full. -DRAGGED=.15f lets the strokes of both stray over that edge (Material.ragged).
#include "onda.h"

#ifndef RAGGED
#define RAGGED 0
#endif
enum { INK };
enum { GRAZED = GROUND + 1, FULL };
static const Look looks[] = {{.ink = {[INK] = {{.9f, .1f, .1f}, {.1f, .9f, .1f}, {.1f, .1f, .9f}}},
                              .band = {{1, 1, 1}, {1, 1, 1}, {1, 1, 1}, {1, 1, 1}, {1, 1, 1},
                                       {1, 1, 1}, {1, 1, 1}},
                              .sun = {1, 1, 1},
                              .haze = {1, 1, 1},
                              .under = {1, 1, 1}}};
static const Material materials[] = {[GROUND] = {"ground", INK},
                                     [GRAZED] = {"grazed", INK, .gap = -1, .ragged = RAGGED},
                                     [FULL] = {"full", INK, .gap = -1, .ragged = RAGGED}};
static void walls(Frame *f) {
  camera(f, v3(0, 5, -20), v3(0, 5, 0), 55, 0, 0);
  f->half_from = .2f;
  f->lit_from = .5f;
  f->sun = norm(v3(-.9777f, 0, -.21f)); // .21 on the first, .84 on the second
  box(f, v3(-5, 5, 0), v3(3, 0, 0), v3(0, 3, 0), v3(0, 0, .1f), (Part){GRAZED, GRAIN_Y, 1});
  box(f, v3(5, 5, -3), v3(2, 0, -2), v3(0, 3, 0), v3(.07f, 0, .07f), (Part){FULL, GRAIN_Y, 2});
}
static const Shot shots[] = {{1, walls, "Walls"}};
const Film film = {.shots = shots, .n_shots = 1, .looks = looks, .n_looks = 1, .materials = materials,
                   .n_materials = COUNT(materials)};
