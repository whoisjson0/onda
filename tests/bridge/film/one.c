// one.c: the odd film of tests/bridge.sh: C that is not easy to say in Metal. See also two.c.
#include "odd.h"

#pragma pack(push, 1)
struct Tight { // only C uses it, so it may lie as it likes
  char letter;
  float number;
};
#pragma pack(pop)
static struct Tight tight = {'a', 7};
typedef __attribute__((unused)) struct {
  float line[3];
} __attribute__((aligned(16))) Aligned;
static __attribute__((noinline)) float only_c(Aligned a) { return a.line[1] + tight.number; }

Story now;
float heights[] = {1, 2.5, .5, 3, 4};
static float distance = 7; // only C uses it
static const float length = .25, step[2] = {.5, 1.5}; // names of Metal's library

// two.c has another function of this name
static V shade(V c, float k) { return mul(c, 1 - k * .5); }

static float grain(float x) { return x * 2; } // the engine has one as well, and so has chip.metal

static void split(const V *c, float *light, float rest[2]) { // pointers into any memory
  *light = (c->x + c->y + c->z) / 3.;
  rest[0] = c->x - *light;
  rest[1] = c->z - *light;
}

static const V *row(const V *table, int i) { return &table[i]; }

static V paint_ball(const Frame *f, Spot *s) {
  static const V gold[3] = {{1, .82, .30}, {.95, .58, .20}, {.66f, .30f, .20f}},
                 rust[] = {[1] = {.84f, .42f, .20f}, [0] = {.98f, .66f, .26f}};
  static const V nothing;
  const V *from = s->id & 1 ? gold : &gold[1];
  float light, rest[2], half = .5, fragment = sin(s->local.x * 3) * half;
  int vertex = s->tone < 1;
  split(from + (s->tone > 1), &light, rest);
  V c = add(*from, v3(rest[0] * .1, light * .1, rest[1] * .1));
  if (fragment > .2)
    c = mix(c, rust[vertex], .5);
  else if (fragment < -.4)
    return add(nothing, *row(gold, s->tone));
  s->glow = s->id % 7 == 0;
  return shade(c, .3);
}

static V paint_cube(const Frame *f, Spot *s) {
  enum { TURNS = 3, UP = 1 };
  float shade = .2f, sum = 0; // hides the function
  int i = 0;
  do {
    sum += heights[i] * (i & UP ? -1 : 1);
    i++;
  } while (i < TURNS);
  while (i-- > 0)
    if (i == 1)
      continue;
    else
      shade += .05;
  for (const float *h = heights, *end = h + COUNT(heights); h < end; h++)
    sum += *h > 2 ? .01f : 0;
  for (;;) {
    if (sum > -100)
      break;
  }
  return v3(shade, fmod(fabs(sum * grain(s->local.y)), 1.), step[s->id & 1] * length);
}

static V paint_never(const Frame *f, Spot *s) { return v3(9, 9, 9); } // a later entry wins

#pragma clang diagnostic ignored "-Winitializer-overrides"
static const Material materials[N_MATERIALS] = {
    {0},
    {"ground", GRASS, ROUND, .gap = -1},
    [BALL] = {"ball", .flags = ROUND | LOCAL, .paint = paint_never},
    [CUBE] = {.name = "cube", .paint = paint_cube, .ink = RED},
    [STRIPED] = {"striped", .paint = &paint_striped},
    {"plain", RED}, // without a number of its own, and so is the next
    {"after it", BLUE, 0, {0}, {0}, 0, 0, 0, 0, 0, {0}, paint_striped},
    [BALL] = {"ball", .flags = ROUND | LOCAL, .paint = (paint_ball)},
    [CUBE + 4] = {"last", .paint = paint_cube},
    [SUMS] = {"sums", .paint = paint_sums}, // nothing has it: asked with any id
};

static const Look looks[] = {
    {.ink = {[GRASS] = {{.3f, .8f, .3f}, {.2f, .6f, .3f}, {.1f, .3f, .5f}},
             [RED] = {{.9f, .2f, .2f}, {.7f, .1f, .3f}, {.4f, .05f, .4f}},
             [BLUE] = {{.2f, .3f, .9f}, {.1f, .2f, .7f}, {.1f, .1f, .5f}},
             [half] = {{.9f, .9f, .5f}, {.7f, .6f, .4f}, {.4f, .3f, .5f}}},
     .band = {{1, .9f, .6f}, {1, .8f, .6f}, {.9f, .8f, .7f}, {.6f, .8f, .9f}},
     .haze = {.6f, .7f, .9f},
     .under = {1, .5f, .3f}},
};

static float path(float z) { return 3 * sinf(z / 11 + 7); }

static float height(float x, float z) { return 2 * noise(x / 20, z / 20, 3); }

static void scenery(Frame *f) {
  for (int i = BALL; i < SUMS; i++)
    lump(f, v3(3 * i - 2 * distance, 3, 0), 1.4f, 1, .1f, i, 0, v3(0, 1, 0), 12, 9,
         (Part){i, .id = 40 + i});
}

static void scene(Frame *f) {
  now = (Story){
      .t = f->t + 0 * only_c((Aligned){{0}}),
      .hour = EVENING,
      .band = {.4f, {{{1, .5f, .2f}, 0}, {{.2f, .5f, 1}, 1}}},
      .lamps = {[1] = {{0, 4, -3}, .sampler = {1, .9f, .5f}, .constant = 6, "the lamp"}},
      .lit = 1,
      .small = 40000,
  };
  begin_sums();
  heights[2] = .5f + f->t;
  f->sun = norm(v3(-.5f, .6f, -.4f));
  f->sky.clouds = 1;
  f->sky.stars = .5f;
  camera(f, v3(0, 5, -20), v3(0, 3, 0), 45, 0, 0);
}
static const Shot shots[] = {{2, scene, "odd"}};

const Film film = {
    shots, COUNT(shots),
    .looks = looks, .n_looks = COUNT(looks),
    .materials = materials, .n_materials = COUNT(materials),
    .ground = {height, kind},
    .path.x = path,
    .path.bed = 2,
    .scenery = scenery,
    .light = film_light,
};
