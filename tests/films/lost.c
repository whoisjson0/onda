// lost.c: things with places, sizes and directions that are no numbers: the engine must say so, once for
// each material and shot, and draw the rest. -DHEALTHY: the same with numbers.
#include "onda.h"

enum { INK };
enum { DOOR = GROUND + 1, WALL, WHOLE };
static const Look looks[] = {{.ink = {[INK] = {{.9f, .1f, .1f}, {.5f, .1f, .1f}, {.2f, .1f, .4f}}},
                              .band = {{1, 1, 1}, {1, 1, 1}, {1, 1, 1}, {1, 1, 1}, {1, 1, 1},
                                       {1, 1, 1}, {1, 1, 1}},
                              .sun = {1, 1, 1},
                              .haze = {1, 1, 1},
                              .under = {1, 1, 1}}};
static const Material materials[] = {[GROUND] = {"ground", INK},
                                     [DOOR] = {"door", INK},
                                     [WALL] = {"wall", INK},
                                     [WHOLE] = {"whole", INK}};
static volatile float below = -1e-8f; // sin(180 degrees)
#ifdef HEALTHY
static float none(void) { return powf(-below, .7f); }
#else
static float none(void) { return powf(below, .7f); }
#endif
static void view(Frame *f) {
  f->sun = norm(v3(-.5f, .9f, .35f));
  camera(f, v3(0, 5, -20), v3(0, 3, 0), 55, 0, 0);
  box(f, v3(6, 3, 0), v3(1, 0, 0), v3(0, 1, 0), v3(0, 0, 1), (Part){WHOLE, GRAIN_Y, 1});
}
static void corners(Frame *f) {
  view(f);
  box(f, v3(0, 3 + none(), 0), v3(1, 0, 0), v3(0, 1, 0), v3(0, 0, 1), (Part){DOOR, GRAIN_Y, 4});
  tri(f, v3(-4, 1, 0), v3(-3, 4, 0), v3(-2, 1, 0), v3(none(), 0, -1), v3(0, 0, -1), v3(0, 0, -1),
      v3(0, 0, 0), v3(0, 0, 0), v3(0, 0, 0), (Part){WALL, GRAIN_Y, 5});
}
static void others(Frame *f) {
  view(f);
  line(f, v3(-9, 13, 0), v3(9, 13 + none(), 0), .6f, f->ink[INK][0], (Pen){.min = 3});
  powder(f, v3(0, 3, 0), 2 + none(), .8f, 1, 0);
  box(f, v3(0, 3, 0), v3(1, 0, 0), v3(0, 1, none()), v3(0, 0, 1), (Part){DOOR, GRAIN_Y, 4});
}
static const Shot shots[] = {{.5f, corners, "Corners"}, {.5f, others, "Others"}};
const Film film = {.shots = shots, .n_shots = 2, .looks = looks, .n_looks = 1, .materials = materials,
                   .n_materials = COUNT(materials), .powder_ink = INK};
