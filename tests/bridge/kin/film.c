// film.c: for tests/bridge.sh: structs that point at their own kind, in every way C has for it, and
// types that are a list or a pointer by their name. Each is asked in a table, in a variable of the
// film and in a local one.
#include "onda.h"

typedef struct Plain { struct Plain *next; int v; } Plain;
typedef struct Named *Ref;
typedef struct Named { Ref next; int v; } Named;
typedef struct Both Both, *BothRef;
typedef BothRef Link;
struct Both { Link next, last; uint8_t v; };
struct Other;
typedef struct One { struct Other *next; int v; } One;
typedef struct Other { One *back; One in; int v; } Other;
typedef struct Listed { struct Listed *next[2]; uint8_t v; } Listed;
typedef struct Rowed *Refs[2];
typedef struct Rowed { Refs next; int v; } Rowed;
typedef struct Calls { int (*next)(struct Calls *); int v; } Calls;
typedef struct Goes Goes;
typedef int (*Go)(Goes *);
struct Goes { Go next; uint8_t v; };
typedef struct Hidden Hidden;
typedef struct Ahead { Hidden *next; int v; } Ahead;

// The pointers of a table may only be asked for on the chip; most are 0 here.
#define KINDS(DO) \
  DO(0, Plain) DO(1, Named) DO(2, Both) DO(3, One) DO(4, Other) \
  DO(5, Listed) DO(6, Rowed) DO(7, Calls) DO(8, Goes) DO(9, Ahead)
#define ASK(N, T) \
  static const T table_##T[4] = {[1] = {.v = 3 + N}, [2] = {.v = 50 + N}, [3] = {.v = 7 * N}}; \
  static T state_##T[4]; \
  static int of_##T(const T *t, int k) { return t[k].v * 3 + 1; } \
  static int ask_##T(int way, int k) { \
    static const T inside[4] = {[2] = {.v = 9 + N}, [3] = {.v = 90 + N}}; \
    T own = {.v = k + 5}, copy = own; \
    copy.v += 2; \
    const T *p = &table_##T[k]; \
    switch (way) { \
    case 0: return table_##T[k].v; \
    case 1: return state_##T[k].v; \
    case 2: return inside[k].v; \
    case 3: return copy.v * 100 + own.v; \
    case 4: return sizeof(T) + sizeof table_##T; \
    case 5: return p->v; \
    } \
    return of_##T(&own, 0); \
  }
KINDS(ASK)

typedef const struct Named *Way;
static int through(Way way) { return way->v * 2 + (way->next ? 1 : 0); }

typedef struct { short a, b; } Pair;
typedef Pair Row[2];
typedef Row Grid[2];
typedef uint8_t Three[3];
typedef struct { Three a[2]; uint8_t n; } Bytes;
typedef struct { float a[2]; int n; } Loose;
static const Grid grid = {{{1, 2}, {3, 4}}, {{5, 6}, {7, 8}}};
static const Bytes bytes[2] = {{{{1, 2, 3}, {4, 5, 6}}, 7}, {{{8, 9, 10}, {11, 12, 13}}, 14}};
#pragma clang diagnostic ignored "-Wmissing-braces" // left out on purpose
static const Loose loose[2] = {.5f, 1, 2, 3, .25f, 4};
static Three moving[2];

static int lists(int way, int k) {
  switch (way) {
  case 0: return grid[k & 1][k >> 1].b;
  case 1: return bytes[k & 1].a[k >> 1][k % 3] * 100 + bytes[k & 1].n;
  case 2: return (int)(loose[k & 1].a[k >> 1] * 4) * 100 + loose[k & 1].n;
  case 3: return moving[k & 1][k % 3];
  case 4: return sizeof(Grid) * 100 + sizeof(Bytes);
  }
  Row own = {{k, 2}, {3, k * 2}};
  return own[k & 1].a * 10 + own[k >> 1].b;
}

#define ANSWER(N, T) case N: r = ask_##T(way, k); break;
static V paint(const Frame *f, Spot *s) {
  int kind = s->id % 12, way = s->id / 12 % 7, k = s->id / 84 % 4, r = 0;
  switch (kind) {
    KINDS(ANSWER)
  case 10: r = lists(way, k); break;
  case 11: r = through(&table_Named[k]); break;
  }
  return v3(r & 4095, r >> 12, kind * 100 + way * 10 + k);
}

static const Look looks[] = {{.haze = {1, 1, 1}}};
static const Material materials[] = {[GROUND] = {"ground", .paint = paint}};
#define SET(N, T) state_##T[k].v = k * 20 + N + f->shot->id;
static void begin(Frame *f) {
  for (int k = 0; k < 4; k++) {
    KINDS(SET)
    moving[k & 1][k % 3] = k * 30 + 5;
  }
}
static void scene(Frame *f) { camera(f, v3(0, 5, -20), v3(0, 0, 0), 45, 0, 0); }
static const Shot shots[] = {{1, scene, "one"}};
const Film film = {.shots = shots, .n_shots = 1, .looks = looks, .n_looks = 1, .begin = begin,
                   .materials = materials, .n_materials = COUNT(materials)};
