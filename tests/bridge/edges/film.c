// film.c: for tests/bridge.sh: whole numbers at the edges of their types, in every sum with a
// number the compiler does not know. Metal's compiler divides some of them wrongly (write_dividing
// in cli/bridge.c), so each is asked as it stands, in a local variable, as an argument, in a loop.
#include "onda.h"

// a large constant with a small type: compared always the same, or cut. Both are meant.
#pragma clang diagnostic ignored "-Wtautological-constant-out-of-range-compare"
#pragma clang diagnostic ignored "-Wconstant-conversion"

typedef unsigned uns; // each type in one word: the names of functions are made of it
typedef unsigned long wide;

enum { MINUS_SEVEN = -7, CONSTANTS = 24, TYPES = 5, WAYS = 16 };
// 2^32 - 128 is the first that Metal gets wrong, also in 64 bits
#define ALL_CONSTANTS(DO, T) \
  DO(T, 0, uns, 4294967295u) DO(T, 1, uns, 4294967289u) DO(T, 2, uns, 4294967168u) \
  DO(T, 3, uns, 4294967167u) DO(T, 4, uns, 2147483648u) DO(T, 5, uns, 16777217u) \
  DO(T, 6, int, MINUS_SEVEN) DO(T, 7, int, -1) DO(T, 8, int, 2147483647) \
  DO(T, 9, int, (-2147483647 - 1)) DO(T, 10, int, -16777217) DO(T, 11, long, 4294967295l) \
  DO(T, 12, long, 4294967168l) DO(T, 13, long, 4294967167l) DO(T, 14, long, 4294967296l) \
  DO(T, 15, long, -4294967289l) DO(T, 16, long, 9223372036854775807l) \
  DO(T, 17, wide, 4294967289ul) DO(T, 18, wide, 4294967295ul) DO(T, 19, wide, -1ul) \
  DO(T, 20, wide, -128ul) DO(T, 21, wide, 9007199254740993ul) DO(T, 22, uint8_t, 255) \
  DO(T, 23, short, -32768)
#define ALL_TYPES(DO) DO(0, int) DO(1, uns) DO(2, long) DO(3, wide) DO(4, uint8_t)

static uns both(wide x) { return (uns)x ^ (uns)(x >> 32) * 31; } // halves of a number

// x is never 0 or -1. What C leaves open is not asked: a signed sum may not overflow.
#define ASK(T, N, K, VALUE) \
  static uns ask_##T##_##N(int way, T x) { \
    K k = VALUE; \
    switch (way) { \
    case 0: return both(VALUE / x); \
    case 1: return both(VALUE % x); \
    case 2: return both(k / x); \
    case 3: return both(k % x); \
    case 4: k /= x; return both(k); \
    case 5: return both(k %= x); \
    case 6: return both(over_##T(VALUE, x)); \
    case 7: return both(rest_##T(VALUE, x)); \
    case 8: return both(VALUE / -(x / 2 | 2)); \
    case 9: return both(x / VALUE) + both(x % VALUE); \
    case 10: x /= k; return both(x); \
    case 11: return both((VALUE & x) + (k ^ x)) + both(~k | x); \
    case 12: return both((wide)VALUE * x + k) + both((wide)x - VALUE); \
    case 13: return (VALUE < x) + (x <= k) * 2 + (k == x) * 4 + (x > 5 ? VALUE != x : 3) * 8; \
    case 14: return both(VALUE >> (x & 7)) + both((wide)k << (x & 63)); \
    } \
    return in_a_loop_##T(x); \
  }
#define CASE(T, N, K, VALUE) case N: return ask_##T##_##N(way, x);

#define FUNCTIONS(N, T) \
  static T over_##T(T a, T x) { return a / x; } \
  static T rest_##T(T a, T x) { return a % x; } \
  static uns in_a_loop_##T(T x) { \
    uns sum = 0; \
    for (int k = -3; k < 0; k++) \
      sum = sum * 7 + both((T)k % x) + both((uns)k / x); \
    return sum; \
  } \
  ALL_CONSTANTS(ASK, T) \
  static uns ask_##T(int constant, int way, wide random, int shift, int below) { \
    T x = random >> (65 - 8 * sizeof(T)) >> shift % (8 * sizeof(T) - 1); \
    x = below ? -x : x; \
    x = x == 0 || x == (T)-1 ? 3 : x; \
    switch (constant) { ALL_CONSTANTS(CASE, T) } \
    return 0; \
  }
ALL_TYPES(FUNCTIONS)

static uns ask(int type, int constant, int way, wide random, int shift, int below) {
#define ASK_TYPE(N, T) case N: return ask_##T(constant, way, random, shift, below);
  switch (type) { ALL_TYPES(ASK_TYPE) }
  return 0;
}

static V paint(const Frame *f, Spot *s) { // a stroke asks one thing with 32 numbers
  int question = s->id % (TYPES * CONSTANTS * WAYS);
  wide random = s->id + 1;
  uns sum = f->shot->id;
  for (int i = 0; i < 32; i++) {
    random = (random ^ random >> 29) * 6364136223846793005ul + 1442695040888963407ul;
    sum = sum * 31 + ask(question / WAYS % TYPES, question / WAYS / TYPES, question % WAYS, random,
                         i * 2 + (s->id >> 11 & 1), random >> 7 & 1);
  }
  return v3(sum & 4095, sum >> 12 & 4095, sum >> 24);
}

static const Look looks[] = {{.haze = {1, 1, 1}}};
static const Material materials[] = {[GROUND] = {"ground", .paint = paint}};
static void scene(Frame *f) { camera(f, v3(0, 5, -20), v3(0, 0, 0), 45, 0, 0); }
static const Shot shots[] = {{1, scene, "one"}};
const Film film = {.shots = shots, .n_shots = 1, .looks = looks, .n_looks = 1,
                   .materials = materials, .n_materials = COUNT(materials)};
