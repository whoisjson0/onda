// film.c: the long way out. One space probe, from its launch to the dark between the stars, in one
// take of 200 seconds.
#include "pillars.h"
#include "story.h"

Now now;

static void begin(Frame *f) {
  now = (Now){0};
  f->shadows = 0;
}

void the_flight(Frame *f) {
  use_look(f, 0);
  fly_to(f);
  if (!f->plan) // the engine is only asking where the camera goes
    return;
  dark_scene(f);
  earth_scene(f);
  smoke_scene(f); // first, for the water mirrors it
  morning_scene(f);
  marsh_scene(f);
  rocket_scene(f);
  craft_scene(f);
  jupiter_scene(f);
  io_scene(f);
  saturn_scene(f);
  uranus_scene(f);
  neptune_scene(f);
  triton_scene(f);
}

static void world(Frame *f) { backdrop(f); }

static void over(Frame *f) {
  stars(f);
  earth_over(f);
  nebula_stars(f);
  dust(f);
  uranus_over(f);
  neptune_over(f);
  dark_over(f);
}

const Film film = {
    .shots = shots,
    .n_shots = N_SHOTS,
    .looks = looks,
    .n_looks = N_LOOKS,
    .materials = materials_of_film,
    .n_materials = N_MATERIALS,
    .haze = {.near = 1e6f, .far = 1e7f, .most = -1},
    .begin = begin,
    .world = world,
    .over = over,
};
