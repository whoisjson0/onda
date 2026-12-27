// page.c: the film of page.onda by hand in C. Both draw the same bytes.
#include "onda.h"

enum { SNOW, WOOD, DARK };
enum { POST = GROUND + 1, LAMP, ROOF };

static const Look looks[] = {{
    .ink = {[SNOW] = {{.92f, .96f, 1}, {.56f, .70f, .92f}, {.30f, .40f, .74f}},
            [WOOD] = {{.80f, .50f, .30f}, {.52f, .30f, .30f}, {.26f, .16f, .36f}},
            [DARK] = {{.30f, .26f, .42f}, {.20f, .16f, .34f}, {.10f, .08f, .24f}}},
    .band = {{1, .90f, .74f}, {.96f, .84f, .80f}, {.82f, .82f, .88f}, {.62f, .78f, .94f},
             {.42f, .66f, .92f}, {.26f, .52f, .88f}, {.16f, .40f, .80f}},
    .sun = {1, .96f, .84f},
    .haze = {.80f, .86f, .96f},
    .under = {.96f, .50f, .40f},
    .lit = {{1.08f, 1.03f, .96f}, {.80f, .78f, .90f}, {.48f, .46f, .70f}},
}};

static float height(float x, float z) { return 6 * noise(x / 60, z / 60, 3); }

static V lamp(const Frame *f, Spot *s) {
  int shines = s->id % 3 == 0;
  V c = shines ? v3(1, .8f, .3f) : v3(.8f, .3f + .1f * (s->id % 4), .3f);
  s->glow = shines;
  return shines ? c : mix(mulv(c, f->lit[s->tone]), f->ink[WOOD][s->tone], .3f);
}
static const Material materials[] = {
    [GROUND] = {.name = "Ground", .ink = SNOW, .flags = ROUND},
    [POST] = {.name = "Post", .ink = WOOD, .flags = LOCAL},
    [LAMP] = {.name = "Lamp", .flags = ROUND, .paint = lamp},
    [ROOF] = {.name = "Roof", .ink = DARK, .nib = 11.5f, .gap = .5f},
};

static void roof(Frame *f, float z) {
  box(f, v3(9, height(9, z) + 7, z), v3(6, 0, 0), v3(0, .3f, 0), v3(0, 0, 2.4f), (Part){ROOF, .id = 40});
}
static void scenery(Frame *f) {
  for (int z = 0; z < 90; z += 10) {
    float y = height(-6, z);
    int group = group_begin(f);
    box(f, v3(-6, y + 2, z), v3(.3f, 0, 0), v3(0, 2.6f, 0), v3(0, 0, .3f), (Part){POST, GRAIN_Y, z});
    for (int i = 0; i < 5 && z % 20; i++) {
      float k = i * .25f;
      lump(f, v3(-6 + k, y + 4.6f + k, z), .34f, 1, 0, 0, 0, v3(0, 1, 0), 8, 6, (Part){LAMP, .id = z + i});
    }
    group_end(f, group, -6, z);
  }
  for (int i = 8; i > 0; i -= 2)
    box(f, v3(4, height(4, i * 6) + 1, i * 6), v3(.5f, 0, 0), v3(0, 1.4f, 0), v3(0, 0, .5f),
        (Part){POST, GRAIN_Y, 100 + i});
}
static int is_gone(float x, float z) { return z > 45 && z < 75 && x < 0; }
static void world(Frame *f) {
  roof(f, 30 + 4 * f->t);
  if (f->shot == film.shots + 1)
    hide_groups(f, is_gone);
}
static void casters(Frame *f) { roof(f, f->cam.o.z + 14); }

static void posts(Frame *f) {
  camera(f, v3(0, 9, lerp(-14, 30, smooth(.1f, .8f, f->u))),
         v3(-3, 5, lerp(20, 60, clamp((f->t - 1) / 2.5f, 0, 1))),
         lerp(46, 30, smooth(.25f * f->seconds, 2, f->t)), 0, 0);
  f->sun = norm(v3(-.6f, .45f, -.5f));
  f->shadow_size = 60;
}
static void gap(Frame *f) {
  float gone = f->seconds - .5f;
  camera(f, v3(3, 10, 10), v3(-6, 4, 60), 50, 0, .8f * clamp(f->t - (gone - 1), 0, 1));
  f->sun = norm(v3(-.6f, .45f + .1f * f->u, -.5f));
  f->shadow_size = 60;
}
static const Shot shots[] = {{4, posts, "Along the posts"}, {3, gap, "The gap"}};

const Film film = {
    .shots = shots, .n_shots = COUNT(shots),
    .looks = looks, .n_looks = COUNT(looks),
    .materials = materials, .n_materials = COUNT(materials),
    .ground = {.height = height},
    .powder_ink = SNOW,
    .haze = {900, 9000, .62f},
    .scenery = scenery, .casters = casters, .world = world,
};
