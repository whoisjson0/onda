// stacked.c: layers. Most shots come in twos that must give one picture, or say where a colour must be or
// must not be. Things are red, blue or yellow, each in a flat colour, before a white sky.
#include "plain.h"

enum { BLUE = NOT_AS_STUCK + 1, YELLOW, HAZY, VEIL, VEIL_TOO };
enum { // the shots, by their number in the list
  DEEP = 1, // two walls that cross at 4 km, 20 m apart at their ends, and a post 3 m away
  DEEP_APART,
  FAR_FRONT,
  FAR_ALONE,
  VEIL_NONE,
  VEIL_UNDER,
  VEIL_OVER,
  LINE_UNDER,
  LINE_OVER,
  POWDER_UNDER,
  POWDER_OVER,
  PEN_UNDER,
  PEN_OVER,
  PENS_CROSS,
  POWDER_ON_LINE,
  LINE_ON_POWDER,
  POWDERS,
  PLAIN_LAND, // haze, shadow, strokes and focus lines
  HIGH_LAND,
  LOW_LAND,
  TRAVELS,
  TRAVELS_HIGH,
  CLOSE_NONE, // something nearer than the near plane, in the lowest layer
  CLOSE_UNDER,
  STILL_UNDER,
  STILL_OVER,
  NEIGHBOURS, // two things beside each other while the camera travels
  NEIGHBOURS_APART,
  VEILS, // one before the other, above the land, which hides what is in a lower layer
  VEILS_APART,
  GROUPS, // every second one is hidden, others only cast shadows
  GROUPS_APART,
  OWN_PLACE, // a disc, a star and a line of over, three metres to the left
  OWN_CAMERA, // the same by a camera that stands three metres to the right
  GROWS, // over makes so many lines that the list moves
};

static const V none = {0, 0, 0};
static float height(float x, float z) { return 0; }

static void wall(Frame *f, float x0, float x1, float y0, float y1, float z0, float z1, int mat) {
  V a = v3(x0, y0, z0), b = v3(x1, y0, z1), c = v3(x1, y1, z1), d = v3(x0, y1, z0);
  quad(f, a, b, c, d, norm(cross(sub(d, a), sub(b, a))), (Part){mat, .id = 1});
}

static void far_things(Frame *f) { // above the land, so that nothing else is behind or before them
  wall(f, -900, 900, 60, 900, 4000, 4000, FLAT);
  wall(f, -900, 900, 60, 900, 4020, 3980, BLUE);
}
static void near_thing(Frame *f) { wall(f, -.4f, .3f, 4.1f, 4.6f, -17, -17, YELLOW); }
static void middle_thing(Frame *f) { wall(f, -3, 3, 1, 6, 0, 0, FLAT); } // in the middle of the picture

static void scenery(Frame *f) { // the scene function has left f->layer at 2: that must not reach here
  int id = f->shot->id;
  if (id == GROUPS || id == GROUPS_APART)
    for (int i = 0; i < 12; i++) {
      int group = group_begin(f);
      f->layer = id == GROUPS_APART ? i % 5 - 2 : 0;
      wall(f, i - 6, i - 5.2f, 5, 7, i % 4, i % 4, i % 3 ? FLAT : BLUE);
      group_end(f, group, i, 0);
    }
  if (id != STILL_UNDER && id != STILL_OVER)
    return;
  wall(f, -5, 5, 2, 5, 6, 6, YELLOW);
  f->layer = id == STILL_UNDER ? -1 : 1;
  wall(f, -5, 5, 3, 4, id == STILL_UNDER ? -5 : 9, id == STILL_UNDER ? -5 : 9, BLUE);
}

static int odd(float x, float z) { return (int)x & 1; }

static void casters(Frame *f) {
  if (f->shot->id != GROUPS && f->shot->id != GROUPS_APART)
    return;
  for (int i = 0; i < 3; i++) {
    f->layer = f->shot->id == GROUPS_APART ? 1 - i : 0;
    block(f, v3(4 * i - 4, 2, -4), 1, 1, 1, POST);
  }
}

static void world(Frame *f) {
  const V blue = f->ink[SMOKE][0], red = f->ink[RED][0];
  const int id = f->shot->id;
  switch (id) {
  case DEEP: case DEEP_APART: case FAR_FRONT: case FAR_ALONE:
    f->layer = id == DEEP_APART ? -2 : id == FAR_FRONT ? 2 : 0;
    far_things(f);
    f->layer = -f->layer;
    if (id != FAR_ALONE)
      near_thing(f);
    break;
  case VEIL_NONE: case VEIL_UNDER: case VEIL_OVER:
    middle_thing(f);
    f->layer = id == VEIL_UNDER ? -1 : 1;
    if (id != VEIL_NONE)
      wall(f, -9, 9, 0, 9, id == VEIL_UNDER ? -4 : 4, id == VEIL_UNDER ? -4 : 4, VEIL);
    break;
  case LINE_UNDER: case LINE_OVER: {
    float z = id == LINE_UNDER ? -5 : 5;
    f->layer = id == LINE_UNDER ? -1 : 1;
    line(f, v3(-9, 3.5f, z), v3(9, 3.5f, z), .8f, blue, (Pen){.fade = .02f});
    f->layer = 0;
    middle_thing(f);
    break;
  }
  case POWDER_UNDER: case POWDER_OVER:
    middle_thing(f);
    f->layer = id == POWDER_UNDER ? -1 : 1;
    for (int i = 0; i < 9; i++)
      powder(f, v3(i - 4, 3.5f, id == POWDER_UNDER ? -5 : 5), 1.6f, .8f, i, 0);
    break;
  case PEN_UNDER: case PEN_OVER:
    middle_thing(f);
    break;
  case PENS_CROSS: // each covers the ones below it, in whatever order they are asked for
    f->layer = 1;
    line(f, v3(-6, 3.5f, 0), v3(6, 3.5f, 0), 1, blue, (Pen){.fade = .02f});
    break;
  case POWDER_ON_LINE: case LINE_ON_POWDER:
    f->layer = id == LINE_ON_POWDER;
    line(f, v3(-9, 3.5f, id == LINE_ON_POWDER ? 5 : -5), v3(9, 3.5f, id == LINE_ON_POWDER ? 5 : -5), .5f, red,
         (Pen){.fade = .02f});
    f->layer = id == POWDER_ON_LINE;
    for (int i = 0; i < 9; i++)
      powder(f, v3(i - 4, 3.5f, 0), 1.6f, .8f, i, 0);
    break;
  case POWDERS: // three layers of it, with a wall between two of them
    for (int i = 0; i < 9; i++) {
      f->layer = i % 3 - 1;
      powder(f, v3(i - 4, 3.5f + f->layer, 2 * f->layer), 1.2f, .8f, i, 0);
    }
    f->layer = 0;
    middle_thing(f);
    break;
  case PLAIN_LAND: case HIGH_LAND: case LOW_LAND:
    f->layer = id == HIGH_LAND ? 2 : id == LOW_LAND ? -2 : 0;
    for (int i = 0; i < 5; i++) // the land is below them, so no layer hides anything here
      box(f, v3(-9 + 4.5f * i, 9, 10 + 12 * i), v3(1.5f, 0, 0), v3(0, 1.5f, 0), v3(0, 0, 1.5f),
          (Part){HAZY, .id = i, .flags = CASTS});
    break;
  case TRAVELS: case TRAVELS_HIGH:
    f->layer = 2 * (id == TRAVELS_HIGH);
    wall(f, -3, 3, 4.5f, 8, 0, 0, HAZY);
    break;
  case CLOSE_NONE: case CLOSE_UNDER:
    f->layer = 2;
    wall(f, 5, 6, 5, 6, 0, 0, FLAT);
    f->layer = -2;
    if (id == CLOSE_UNDER)
      wall(f, -.05f, .05f, 4, 4.05f, -19.9f, -19.8f, BLUE);
    break;
  case STILL_UNDER: case STILL_OVER:
    wall(f, -3, 3, 1, 6, 0, 0, FLAT);
    break;
  case NEIGHBOURS: case NEIGHBOURS_APART:
    f->layer = id == NEIGHBOURS_APART;
    wall(f, -3, 0, 4.5f, 8, 0, 0, HAZY);
    f->layer = -f->layer;
    wall(f, 0, 3, 4.5f, 8, 0, 0, BLUE);
    break;
  case VEILS: case VEILS_APART:
    middle_thing(f);
    f->layer = id == VEILS_APART;
    wall(f, -5, 4, 4.5f, 7, -3, -3, VEIL_TOO);
    f->layer = -f->layer;
    wall(f, -4, 5, 4.5f, 7, 3, 3, VEIL);
    break;
  case GROUPS: case GROUPS_APART:
    hide_groups(f, odd);
    for (int i = 0; i < 4; i++) {
      f->layer = id == GROUPS_APART ? 2 - i : 0;
      wall(f, 2 * i - 4, 2 * i - 3, 4.1f, 4.9f, i, i, YELLOW);
    }
    break;
  case GROWS:
    line(f, v3(-9, 3.5f, 0), v3(9, 3.5f, 0), .8f, blue, (Pen){.fade = .02f});
  }
  // Left at 1: film.over must begin with 0 all the same.
  f->layer = 1;
}

static void over(Frame *f) {
  const V blue = f->ink[SMOKE][0], red = f->ink[RED][0];
  const int id = f->shot->id;
  if (id == PEN_UNDER || id == PEN_OVER) {
    float z = id == PEN_UNDER ? -5 : 5;
    draw_disc(f, v3(-1.5f, 2, 5), .3f, blue, 0); // in layer 0, so hidden
    f->layer = id == PEN_UNDER ? -1 : 1;
    draw_disc(f, v3(-1, 4.5f, z), .7f, blue, 0);
    draw_star(f, v3(1, 4.5f, z), 1, blue, blue);
    draw_line(f, v3(-9, 3, z), v3(9, 3, z), .8f, blue, (Pen){.fade = .02f});
  } else if (id == PENS_CROSS) {
    f->layer = 2;
    draw_disc(f, v3(-3, 3.5f, 9), .4f, f->haze, 0);
    f->layer = 0;
    draw_line(f, v3(0, 0, -4), v3(0, 8, -4), .6f, red, (Pen){.fade = .02f});
    f->layer = -2;
    draw_line(f, v3(1, 0, -5), v3(1, 8, -5), .6f, f->haze, (Pen){.fade = .02f});
  } else if (id == OWN_PLACE || id == OWN_CAMERA) {
    Cam was = f->cam;
    float x = id == OWN_PLACE ? -3 : 0;
    if (id == OWN_CAMERA)
      f->cam.o.x += 3;
    draw_disc(f, v3(x, 5, 0), .7f, blue, 0);
    draw_star(f, v3(x - 2, 5, 0), 1, red, red);
    draw_line(f, v3(x, 3, 0), v3(x + 2, 3, 0), .4f, blue, (Pen){.fade = .02f});
    f->cam = was;
    draw_disc(f, v3(4, 5, 0), .7f, red, 0); // and this one by the shot's
  } else if (id == GROWS)
    for (int i = 0; i < 20000; i++)
      line(f, v3(-9, 6, 0), v3(9, 6, 0), .8f, red, (Pen){.fade = .02f});
}

static void scene(Frame *f) {
  int id = f->shot->id;
  view(f);
  if (id == DEEP || id == DEEP_APART || id == FAR_FRONT || id == FAR_ALONE)
    camera(f, v3(0, 4, -20), v3(0, 4.4f, -10), 45, 0, 0);
  if (id >= PLAIN_LAND && id <= LOW_LAND) {
    camera(f, v3(0, 4, -20), v3(0, 9, 10), 60, 0, 0);
    f->fog = (Haze){.near = 10, .far = 80, .most = .9f};
    f->focus = (FrameFocus){.amount = .5f, .x = .5f, .y = .5f, .c = none};
  } else
    f->fog.most = -1;
  if (id == TRAVELS || id == TRAVELS_HIGH || id == NEIGHBOURS || id == NEIGHBOURS_APART)
    f->velocity = v3(300, 0, 0);
  f->layer = 2;
}

static V paint_blue(const Frame *f, Spot *s) { s->glow = 1; return f->ink[SMOKE][0]; }
static V paint_yellow(const Frame *f, Spot *s) { s->glow = 1; return f->haze; }
static V paint_veil(const Frame *f, Spot *s) { s->fade = .3f; s->glow = 1; return f->ink[SMOKE][0]; }

static V paint_too(const Frame *f, Spot *s) { s->fade = .5f; s->glow = 1; return f->haze; }

static const Material stacked[] = {
    [GROUND] = {"ground", GRASS, .gap = -1},
    [FLAT] = {"flat", RED, OWNLIGHT | EVEN, .gap = -1},
    [BLUE] = {"blue", RED, OWNLIGHT | EVEN, .gap = -1, .paint = paint_blue},
    [YELLOW] = {"yellow", RED, OWNLIGHT | EVEN, .gap = -1, .paint = paint_yellow},
    [HAZY] = {"hazy", RED, HAZENOW | NEARSIZE},
    [VEIL] = {"veil", RED, FADES | EVEN, .nib = 20, .gap = -1, .paint = paint_veil},
    [VEIL_TOO] = {"another veil", RED, FADES | EVEN, .nib = 20, .gap = -1, .paint = paint_too},
    [POST] = {"post", RED, .gap = -1},
};
static const Shot shots[] = {
    {1, scene, "deep", .id = DEEP},
    {1, scene, "deep, in two layers", .id = DEEP_APART},
    {1, scene, "the far thing in front", .id = FAR_FRONT},
    {1, scene, "the far thing alone", .id = FAR_ALONE},
    {1, scene, "no veil", .id = VEIL_NONE},
    {1, scene, "a near veil below", .id = VEIL_UNDER},
    {1, scene, "a far veil above", .id = VEIL_OVER},
    {1, scene, "a near line below", .id = LINE_UNDER},
    {1, scene, "a far line above", .id = LINE_OVER},
    {1, scene, "near powder below", .id = POWDER_UNDER},
    {1, scene, "far powder above", .id = POWDER_OVER},
    {1, scene, "near pens below", .id = PEN_UNDER},
    {1, scene, "far pens above", .id = PEN_OVER},
    {1, scene, "lines cross", .id = PENS_CROSS},
    {1, scene, "far powder on a near line", .id = POWDER_ON_LINE},
    {1, scene, "a far line on near powder", .id = LINE_ON_POWDER},
    {1, scene, "powder in three layers", .id = POWDERS},
    {1, scene, "land", .id = PLAIN_LAND},
    {1, scene, "land, high", .id = HIGH_LAND},
    {1, scene, "land, low", .id = LOW_LAND},
    {1, scene, "travels", .id = TRAVELS},
    {1, scene, "travels, high", .id = TRAVELS_HIGH},
    {1, scene, "nothing close", .id = CLOSE_NONE},
    {1, scene, "too close to be seen", .id = CLOSE_UNDER},
    {1, scene, "still and below", .id = STILL_UNDER},
    {1, scene, "still and above", .id = STILL_OVER},
    {1, scene, "neighbours", .id = NEIGHBOURS},
    {1, scene, "neighbours, in two layers", .id = NEIGHBOURS_APART},
    {1, scene, "two veils", .id = VEILS},
    {1, scene, "two veils, in two layers", .id = VEILS_APART},
    {1, scene, "groups", .id = GROUPS},
    {1, scene, "groups, in all layers", .id = GROUPS_APART},
    {1, scene, "over by the camera of the shot", .id = OWN_PLACE},
    {1, scene, "over by its own camera", .id = OWN_CAMERA},
    {1, scene, "over makes many lines", .id = GROWS},
};
const Film film = {.shots = shots, .n_shots = COUNT(shots), .looks = looks, .n_looks = COUNT(looks),
                   .materials = stacked, .n_materials = COUNT(stacked), .powder_ink = SMOKE,
                   .ground = {.height = height}, .scenery = scenery, .world = world,
                   .casters = casters, .over = over};
