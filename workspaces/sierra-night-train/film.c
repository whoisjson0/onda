// film.c: Sierra Night Train. A night train crosses the range, an avalanche chases it, and it
// comes out into the morning.
#include "story.h"

Story now;

static void begin(Frame *f) {
  now = (Story){
      .t = f->t,
      .wave_from = -1e9,
      .clear_trees = 18,
      .clear_rocks = 40,
  };
}

static void scenery(Frame *f) {
  if (f->plan->mid.z > 6000 && f->plan->mid.z < 6760)
    tunnel_brow(f);
  plant(f);
}

static void world(Frame *f) {
  if (now.headlight > 0)
    aim_headlight();
  if (f->inside)
    tunnel(f);
  else {
    if (now.tunnel_mouth)
      tunnel_mouth(f);
    if (now.snow)
      hide_groups(f, snow_passed);
    structures(f);
  }
  if (now.train)
    train(f);
}

static void over(Frame *f) {
  if (now.air.count)
    draw_streaks(f, now.air);
  draw_sparks(f);
  draw_lamps(f);
}

const Film film = {
    .shots = shots,
    .n_shots = COUNT(shots),
    .looks = looks,
    .n_looks = COUNT(looks),
    .materials = paints,
    .n_materials = N_MATERIALS,
    .ground = {.height = height,
               .kind = kind,
               .hole = hole,
               .lie = lies,
               .n_lies = COUNT(lies),
               .z = 6144,
               .size = 49152},
    .path = {.x = track_x, .y = track_y, .bed = 4},
    .powder_ink = INK_POWDER,
    .early = 1,
    .begin = begin,
    .scenery = scenery,
    .casters = structures,
    .world = world,
    .over = over,
    .light = headlight,
};
