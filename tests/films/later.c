// later.c: a mistake in the ground's kind that only a narrow strip shows, and only in the last half
// second of a shot, so it is found while drawing and not when the shot is set up.
#include "plain.h"

float now;
int shot_id;

static float height(float x, float z) { return 0; }

static int kind(V p, V n) {
  if (now < 1.5f || p.x < 3 || p.x > 3.3f)
    return GRASS;
  return shot_id == 1 ? ONDA_INKS : RED; // no such ink; an ink that has no entry in lie
}

static const Lie lies[] = {{.tuft = 1}};

static void scene(Frame *f) {
  view(f);
  now = f->t;
  shot_id = f->shot->id;
}

static const Shot shots[] = {{2, scene, "no such ink", .id = 1}, {2, scene, "no lie", .id = 2}};

const Film film = {
    FILM_BASICS,
    .ground = {.height = height, .kind = kind, .lie = lies, .n_lies = COUNT(lies)},
};
