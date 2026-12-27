// film.c: for tests/bridge.sh: little text, but every level holds the one below three times. With all
// put into one function it has some 286,000 words, so its large functions become real calls on the
// chip (choose_calls in cli/bridge.c). What is asked at the bottom is what a call could get wrong:
// structs and lists that go in and come back, pointers to results, a table that the chip reads out
// of the film's state, a division by something unknown.
#include "onda.h"

typedef struct {
  float x[3];
  int seen;
  uint8_t small;
} Bag;
static const struct { uint8_t a, b, c; } bytes[] = {{1, 2, 3}, {40, 50, 60}, {7, 80, 9}, {5, 4, 250}};
static int count, list[4];

static Bag filled(const float *from, int n) {
  Bag b = {.seen = n, .small = bytes[n & 3].b};
  for (int i = 0; i < 3; i++)
    b.x[i] = from[i] * (i + 1);
  return b;
}
static int divided(int a, int b, int *left) {
  *left = b ? a % b : a;
  return b ? a / b : -1;
}
static void turned(Bag *b, uint32_t k) {
  float first = b->x[0];
  b->x[0] = b->x[k % 3], b->x[k % 3] = first;
  b->seen += 4294967289u % (k % 97 + 1);
}

static Bag level_0(Bag b, int k, int *sum) {
  int left = 5, whole = divided(k, b.seen % 7, &left);
  const float mine[3] = {b.x[2] + 1, b.x[0] + left, b.x[1] + bytes[k & 3].c};
  *sum += whole + list[k & 3] + count;
  Bag next = filled(mine, k % 50);
  turned(&next, k + left);
  for (int i = 0; i < 3; i++)
    next.x[i] = fmodf(next.x[i], 64);
  next.small += b.small;
  return next;
}
#define LEVEL(N, BELOW) \
  static Bag level_##N(Bag b, int k, int *sum) { \
    if (k % 3 == 0) \
      return BELOW(b, k / 3 + N, sum); \
    b.seen++; \
    if (k % 3 == 1) \
      return BELOW(b, k / 3 + 2 * N, sum); \
    b = BELOW(b, k / 3 + 1, sum); \
    *sum += b.seen % (N + k % 5); \
    return b; \
  }
LEVEL(1, level_0) LEVEL(2, level_1) LEVEL(3, level_2) LEVEL(4, level_3)
LEVEL(5, level_4) LEVEL(6, level_5)

#define PAINT(NAME, LEVEL) \
  static V NAME(const Frame *f, Spot *s) { \
    int sum = f->shot->id; \
    Bag b = {{s->id % 13, s->id % 7, 3}, s->id % 31, s->id}; \
    b = LEVEL(b, s->id * 40503 & 0xfffff, &sum); \
    s->glow = b.small & 1; \
    return v3(b.x[0] + b.x[1] * 64, b.x[2] + b.small, sum + b.seen * 1000); \
  }
PAINT(paint, level_6)
PAINT(paint_less, level_2) // too small for a call, but the materials with it make film_paint() large

static const Look looks[] = {{.haze = {1, 1, 1}}};
enum { ONE = GROUND + 1, TWO, THREE, FOUR };
static const Material materials[] = {
    [GROUND] = {"ground", .paint = paint},  [ONE] = {"one", .paint = paint_less},
    [TWO] = {"two", .paint = paint_less},   [THREE] = {"three", .paint = paint_less},
    [FOUR] = {"four", .paint = paint_less},
};
static void begin(Frame *f) {
  count = f->shot->id + 2;
  for (int i = 0; i < 4; i++)
    list[i] = 10 * i - 7;
}
static void scene(Frame *f) { camera(f, v3(0, 5, -20), v3(0, 0, 0), 45, 0, 0); }
static const Shot shots[] = {{1, scene, "one"}};
const Film film = {.shots = shots, .n_shots = 1, .looks = looks, .n_looks = 1, .begin = begin,
                   .materials = materials, .n_materials = COUNT(materials)};
