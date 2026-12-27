// many.c: shots with millions of triangles, more than the graphics chip can keep for three drawings
// at once. Each has to be drawn whatever the program drew before it. The triangles move, so that
// every frame differs.
#include "plain.h"

enum { MOVING = 1, STILL, MOST }; // shot ids

static void swarm(Frame *f, int n) {
  const V back = v3(0, 0, -1);
  for (int i = 0; i < n; i++) {
    V p = v3(rnd(i, 1, 1) * 30 - 15 + 3 * f->t, rnd(i, 2, 1) * 8, rnd(i, 3, 1) * 20 - 5);
    tri(f, p, add(p, v3(.04f, 0, 0)), add(p, v3(0, .05f, 0)), back, back, back, back, back, back,
        (Part){POST, GRAIN_Y, i & 0xffff});
  }
}

static void world(Frame *f) {
  if (f->shot->id == MOVING)
    swarm(f, 3000000);
  if (f->shot->id == MOST)
    swarm(f, 6000000);
}

static void scenery(Frame *f) {
  if (f->shot->id == STILL)
    swarm(f, 4000000);
}

static float height(float x, float z) { return 0; }

static const Shot shots[] = {{1, view, "moving", .id = MOVING},
                             {1, view, "still", .id = STILL},
                             {1, view, "most", .id = MOST}};

const Film film = {FILM_BASICS, .ground = {.height = height}, .world = world, .scenery = scenery};
