// lifts.c: LIFTS and Material.flow, for tests/engine.sh.
#include "plain.h"

enum { WALL = STUCK + 1, GROWS, RINGS, SIDE, CHECKED, FLANK, PALE, PALE_LIFTS, STEPS,
       NO_STEPS, VEIL };
enum { SIZES = 1, GROWN, WHOLE, FIRST, SECOND, ROUND_A, ROUND_B, RING_SIZES, SIDE_ON,
       ROUND_GIVEN, ROUND_FELT, FLANK_GIVEN, FLANK_FELT, // FELT: the flow gives only s and t
       HAZE_GIVEN, HAZE_MIXED, HAZE_LEFT_OUT, LINE_NEAR, LINE_HELD, LINE_FAR, LINE_FAR_HELD,
       HAZE_STEPS, VEIL_NONE, VEIL_WHOLE, VEIL_HALF, VEIL_GONE, VEILS, VEILS_TURNED };

static const float sizes_from = 40, sizes_to = 80; // the camera backs off: one power of two

static float height(float x, float z) { return 6 * noise(x / 60, z / 60, 1); }

static float down(const Frame *f) { // 0..1 on the way from 300 m to 3 m and up again
  return (f->t + (f->shot->id == SECOND ? 2 : 0)) / 4;
}

static void scene(Frame *f) {
  int id = f->shot->id;
  use_look(f, 0);
  view(f);
  f->shadow_size = 60;
  if (id == WHOLE || id == FIRST || id == SECOND) {
    float u = down(f), away = 3 * powf(100, fabsf(2 * u - 1));
    camera(f, v3(20 * u, 8 + away * .6f, -away), v3(0, 5, 10), 45, 0, 0);
  } else {
    int backs_off = id == SIZES || id == RING_SIZES;
    float far = sizes_from * (backs_off ? powf(sizes_to / sizes_from, f->u) : 1);
    camera(f, v3(0, 1000, -far), v3(0, 1000, 0), 45, 0, 0);
  }
}

static void put(Frame *f, float x, float z, float near, int a, int b) {
  tree(f, v3(x, height(x, z), z), 6, a + b, 7, (Part){POST, .id = a * 7 + b});
}

static void scenery(Frame *f) {
  if (f->shot->id >= WHOLE && f->shot->id <= SECOND)
    scatter(f, 25, 120, 3, put);
}

static void things(Frame *f) {
  const int id = f->shot->id;
  const V n = v3(0, 0, -1);
  if (id == SIZES)
    quad(f, v3(-80, 950, 0), v3(80, 950, 0), v3(80, 1050, 0), v3(-80, 1050, 0), n, (Part){WALL});
  if (id == GROWN) { // it gets higher, and what is there of it stays as it is
    V a = v3(-12, 985, 0), b = v3(12, 985, 0), up = v3(0, 10 + 20 * f->u, 0), o = {0, 0, 0};
    V side = v3(24, 0, 0);
    tri(f, a, b, add(b, up), n, n, n, o, side, add(side, up), (Part){GROWS});
    tri(f, a, add(b, up), add(a, up), n, n, n, o, add(side, up), up, (Part){GROWS});
  }
  if (id == SIDE_ON) // a turned thing whose face looks along its own x: across has no way on it
    box(f, v3(0, 1000, 0), v3(.29552f, 0, -.955336f), v3(0, 12, 0), v3(13.37f, 0, 4.137f),
        (Part){SIDE});
  if (id == FLANK_GIVEN || id == FLANK_FELT)
    box(f, v3(0, 1000, 0), v3(.29552f, 0, -.955336f), v3(0, 12, 0), v3(13.37f, 0, 4.137f),
        (Part){FLANK});
  if (id >= ROUND_A && id <= RING_SIZES)
    quad(f, v3(-80, 950, 0), v3(80, 950, 0), v3(80, 1050, 0), v3(-80, 1050, 0), n, (Part){RINGS});
  if (id == ROUND_GIVEN || id == ROUND_FELT)
    quad(f, v3(-80, 950, 0), v3(80, 950, 0), v3(80, 1050, 0), v3(-80, 1050, 0), n, (Part){CHECKED});
}

static void lines_and_haze(Frame *f) {
  const int id = f->shot->id;
  const V n = norm(v3(0, 1, -.2f));
  if (id >= HAZE_GIVEN && id <= HAZE_LEFT_OUT) // two ways that lead into the haze
    for (int k = 0; k < 2; k++)
      quad(f, v3(k * 60 - 60, 985, 0), v3(k * 60, 985, 0), v3(k * 60, 1085, 500),
           v3(k * 60 - 60, 1085, 500), n, (Part){k ? PALE : PALE_LIFTS});
  if (id == HAZE_STEPS)
    for (int k = 0; k < 2; k++)
      quad(f, v3(k * 60 - 60, 985, 0), v3(k * 60, 985, 0), v3(k * 60, 1085, 500),
           v3(k * 60 - 60, 1085, 500), n, (Part){k ? NO_STEPS : STEPS});
  if (id >= LINE_NEAR && id <= LINE_FAR_HELD) {
    float z = f->cam.o.z + (id < LINE_FAR ? .7f : 7);
    line(f, v3(0, 990, z), v3(0, 1010, z), .05f, v3(.9f, .1f, .1f),
         (Pen){.most = id == LINE_HELD || id == LINE_FAR_HELD ? 12 : 0});
  }
}

static void veil(Frame *f, float z) {
  const V n = v3(0, 0, -1);
  quad(f, v3(-15, 992, z), v3(15, 992, z), v3(15, 1008, z), v3(-15, 1008, z), n, (Part){VEIL, .id = z});
}
static void veils(Frame *f) {
  int id = f->shot->id;
  if (id >= VEIL_WHOLE && id <= VEIL_GONE)
    veil(f, 0);
  if (id == VEILS || id == VEILS_TURNED) { // the nearer one first, and last
    veil(f, id == VEILS ? 1 : 2);
    veil(f, id == VEILS ? 2 : 1);
  }
}

static void world(Frame *f) {
  things(f);
  veils(f);
  lines_and_haze(f);
}

static void round_and_round(const Frame *f, const Spot *s, Course *w) {
  V p = sub(s->p, v3(0, 1000, 0));
  float r = hypotf(p.x, p.y), row = mid_row(r, w->width), k = 1 / fmaxf(r, 1e-3f);
  w->around = 6.2831853f * row;
  w->s = atan2f(p.y, p.x) * row;
  if (f->shot->id == ROUND_B)
    w->s += w->around; // a whole turn changes nothing
  w->t = r;
  if (f->shot->id == ROUND_FELT)
    return;
  w->across = mul(p, k);
  w->along = mul(v3(-p.y, p.x, 0), k * r / row);
}

// Squares in the world: a stroke has the colour of its middle, so along and across must be right.
static V paint_checked(const Frame *f, Spot *s) {
  int odd = (floori(s->p.x / 3) + floori(s->p.y / 3)) & 1;
  return f->ink[odd ? RED : GRASS][0];
}

// A thing that shines and mixes the haze in itself, by the share it is told.
static V paint_pale(const Frame *f, Spot *s) {
  V c = f->ink[RED][s->tone];
  if (f->shot->id == HAZE_GIVEN)
    return c;
  s->glow = 1;
  return f->shot->id == HAZE_MIXED ? mix(c, f->haze, s->haze) : c;
}

// Red where there is haze and its share is a whole number of sevenths, green elsewhere.
static V paint_steps(const Frame *f, Spot *s) {
  float sevenths = s->haze * 7;
  s->glow = 1;
  int whole = s->haze > 0 && fabsf(sevenths - floorf(sevenths + .5f)) < 1e-3f;
  return f->ink[whole ? RED : GRASS][0];
}

static V paint_veil(const Frame *f, Spot *s) {
  int id = f->shot->id;
  s->fade = id == VEIL_WHOLE ? 0 : id == VEIL_GONE ? 1 : .5f;
  return f->ink[s->id == 2 ? GRASS : RED][0];
}

// The box is seen from its own x, along which s runs: on that face s stands still, but for the
// last digits.
static void along_own_x(const Frame *f, const Spot *s, Course *w) {
  w->s = dot(sub(s->p, v3(0, 1000, 0)), v3(.29552f, 0, -.955336f));
  w->t = s->local.y;
  if (f->shot->id == FLANK_GIVEN)
    w->across = v3(0, 1, 0);
}

static const Material lifting[] = {
    [GROUND] = {"turf", GRASS, ROUND | LIFTS, .gap = -1},
    [POST] = {"post", RED, ROUND | LIFTS, .gap = -1},
    [WALL] = {"wall", .flags = LIFTS | EVEN | OWNLIGHT, .along = {0, 1, 0}, .across = {1, 0, 0},
              .nib = 24, .length = 4, .gap = -1, .paint = paint_stuck},
    [GROWS] = {"grows", .flags = LIFTS | EVEN | OWNLIGHT | LOCAL, .along = {0, 1, 0},
               .across = {1, 0, 0}, .nib = 60, .length = 4, .gap = -1, .paint = paint_stuck},
    [SIDE] = {"side", .flags = LIFTS | EVEN | OWNLIGHT | LOCAL, .along = {0, 1, 0},
              .across = {1, 0, 0}, .nib = 24, .length = 4, .gap = -1, .paint = paint_stuck},
    [RINGS] = {"rings", .flags = EVEN | OWNLIGHT, .nib = 24, .length = 4, .gap = -1,
               .paint = paint_stuck, .flow = round_and_round},
    [CHECKED] = {"checked", .flags = EVEN | OWNLIGHT, .nib = 24, .length = 4, .gap = -1,
                 .paint = paint_checked, .flow = round_and_round},
    [PALE] = {"pale", .gap = -1, .paint = paint_pale},
    [PALE_LIFTS] = {"pale, lifts", .flags = LIFTS, .gap = -1, .paint = paint_pale},
    [STEPS] = {"steps", .flags = LIFTS, .gap = -1, .paint = paint_steps},
    [NO_STEPS] = {"no steps", .flags = LIFTS, .gap = -1, .haze = .9f, .paint = paint_steps},
    [VEIL] = {"veil", .flags = FADES | CASTS | EVEN, .along = {1, 0, 0}, .across = {0, 1, 0},
              .nib = 24, .length = 4, .gap = -1, .paint = paint_veil},
    [FLANK] = {"flank", .flags = EVEN | OWNLIGHT | LOCAL, .nib = 24, .length = 4, .gap = -1,
               .paint = paint_checked, .flow = along_own_x},
};
static const Lie lies[] = {{.tuft = 1, .length = 1.7f}};
static const Shot shots[] = {
    {1, scene, "sizes", .id = SIZES},
    {1, scene, "grown", .id = GROWN},
    {4, scene, "whole", .id = WHOLE},
    {2, scene, "first", .id = FIRST, .take = 1},
    {2, scene, "second", .id = SECOND, .take = 1},
    {1, scene, "round", .id = ROUND_A},
    {1, scene, "round again", .id = ROUND_B},
    {1, scene, "ring sizes", .id = RING_SIZES},
    {1, scene, "side on", .id = SIDE_ON},
    {1, scene, "squares", .id = ROUND_GIVEN},
    {1, scene, "squares, felt out", .id = ROUND_FELT},
    {1, scene, "flank", .id = FLANK_GIVEN},
    {1, scene, "flank, felt out", .id = FLANK_FELT},
    {1, scene, "haze", .id = HAZE_GIVEN},
    {1, scene, "haze, mixed in by the paint", .id = HAZE_MIXED},
    {1, scene, "haze, left out", .id = HAZE_LEFT_OUT},
    {1, scene, "line near the camera", .id = LINE_NEAR},
    {1, scene, "the same, held", .id = LINE_HELD},
    {1, scene, "line farther off", .id = LINE_FAR},
    {1, scene, "the same, held", .id = LINE_FAR_HELD},
    {1, scene, "haze in steps, and not", .id = HAZE_STEPS},
    {1, scene, "no veil", .id = VEIL_NONE},
    {1, scene, "a veil with all its strokes", .id = VEIL_WHOLE},
    {1, scene, "with half of them", .id = VEIL_HALF},
    {1, scene, "with none", .id = VEIL_GONE},
    {1, scene, "two veils", .id = VEILS},
    {1, scene, "the other one first", .id = VEILS_TURNED},
};
const Film film = {
    .shots = shots, .n_shots = COUNT(shots), .looks = looks, .n_looks = COUNT(looks),
    .materials = lifting, .n_materials = COUNT(lifting), .powder_ink = SMOKE,
    .ground = {.height = height, .lie = lies, .n_lies = COUNT(lies)},
    .haze = {.near = 100, .far = 600, .most = .5f}, .scenery = scenery, .world = world,
};
