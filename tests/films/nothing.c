// nothing.c: shots without a single triangle, for the chip: before, between and after others. The
// second has a still box, the fourth one that is new in every frame.
#include "plain.h"

enum { STILL = 2, NEW = 4 };

static void scenery(Frame *f) {
  if (f->shot->id == STILL)
    block(f, v3(0, 2, 0), 3, 3, 3, POST);
}

static void world(Frame *f) {
  if (f->shot->id == NEW)
    block(f, v3(0, 2, 0), 3, 3, 3, MOVER);
}

static const Shot shots[] = {{1, view, "nothing", .id = 1},
                             {1, view, "a still box", .id = STILL},
                             {1, view, "nothing again", .id = 3},
                             {1, view, "a new box", .id = NEW},
                             {1, view, "nothing at last", .id = 5}};

const Film film = {FILM_BASICS, .scenery = scenery, .world = world};
