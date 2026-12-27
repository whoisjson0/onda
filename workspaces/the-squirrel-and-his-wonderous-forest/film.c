// film.c: The squirrel and his wonderous forest. He hides his acorns, forgets them, and years
// later the bare hill is a forest.
#include "story.h"

Story now;

static void begin(Frame *f) { now = (Story){.t = f->t, .leaf = 1, .bark = 1, .reach = 6000}; }

static void scenery(Frame *f) {
  land_scenery(f);
  oak(f);
  if (now.still_forest)
    forest(f, now.year, now.reach, 1, 0);
  if (now.misty)
    mist(f);
}

static void casters(Frame *f) {
  if (now.year > 0 && !now.still_forest)
    forest_shadows(f, now.year, 1500);
}

static void world(Frame *f) {
  if (now.mounds > 0)
    mounds(f, now.mounds, now.mound_size);
  if (now.year > 0 && !now.still_forest)
    forest(f, now.year, now.reach, 0, 0);
  if (now.leaves.count)
    falling_leaves(f, now.leaves.middle, now.leaves.half, now.leaves.wind, now.leaves.count,
                   now.leaves.size, 740);
}

static void over(Frame *f) {
  if (now.flakes)
    falling_snow(f, 26, now.flakes, v3(1.1f, -3.4f, .5f), v3(.93f, .95f, 1));
}

const Film film = {
    .shots = shots,
    .n_shots = N_SHOTS,
    .looks = looks,
    .n_looks = N_LOOKS,
    .materials = materials_of_film,
    .n_materials = N_MATERIALS,
    .ground = {.height = height, .kind = kind, .lie = lies, .n_lies = COUNT(lies), .size = 24576},
    .powder_ink = INK_POWDER,
    .haze = {.near = 260, .far = 6500, .most = .8f},
    .begin = begin,
    .scenery = scenery,
    .casters = casters,
    .world = world,
    .over = over,
    .light = film_light,
};
