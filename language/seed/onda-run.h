// onda-run.h: what the C that the Onda compiler writes stands on: numbers, lists, texts, tables, passes.
//
// Every name here ends with _ (types begin with a capital). A name of an Onda program never appears in C with
// a single _ at its end, so the two cannot meet.
//
// ONDA_CHIP is 1 for a program that can also draw on the graphics chip, and 2 while the bridge reads the same
// text for the chip itself. There nothing can stop, follow a pointer of the film or look at the bits of a
// number.
#pragma once
#define ONDA_RUN_
#pragma GCC diagnostic ignored "-Wtautological-compare" // k == k is true: that is how the program was written
#pragma GCC diagnostic ignored "-Wtype-limits"          // and so is byte(k) >= 0
#if defined __clang__ || __GNUC__ >= 12
#pragma GCC diagnostic ignored "-Winfinite-recursion" // deep_() ends it, and says where
#endif
// a * b + c is rounded twice on every machine, but where speed was asked for
#ifndef __FAST_MATH__
#ifdef __clang__
#pragma STDC FP_CONTRACT OFF
#elif defined __FP_FAST_FMAF
#pragma GCC optimize("fp-contract=off")
#endif
#endif
#include <math.h>
#include <pthread.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>
#ifdef __aarch64__
#include <arm_neon.h>
#endif

#define HERE_ static inline __attribute__((unused))          // a function that a program may leave unused
#define RARE_ static __attribute__((unused, cold, noinline)) // one that hardly ever runs
#define UNUSED_ __attribute__((unused))
#define UNLIKELY_(c) __builtin_expect(!!(c), 0)
#ifndef BORDER_ // before every extern fn and export fn. C that has all of them itself can make this `static`
#define BORDER_ // and include the text: then their names stay in that file
#endif

// ---- vectors, chance and noise: the engine's, or the same without an engine
#if __has_include("onda.h")
#include "onda.h"
#else
typedef struct { float x, y, z; } V; // a point, a direction or a colour
HERE_ V v3(float x, float y, float z) { return (V){x, y, z}; }
HERE_ V add(V a, V b) { return v3(a.x + b.x, a.y + b.y, a.z + b.z); }
HERE_ V sub(V a, V b) { return v3(a.x - b.x, a.y - b.y, a.z - b.z); }
HERE_ V mul(V a, float k) { return v3(a.x * k, a.y * k, a.z * k); }
HERE_ V mulv(V a, V b) { return v3(a.x * b.x, a.y * b.y, a.z * b.z); }
HERE_ float dot(V a, V b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
HERE_ V cross(V a, V b) { return v3(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x); }
HERE_ V norm(V a) { return mul(a, 1.f / sqrtf(dot(a, a) + 1e-20f)); }
HERE_ float len(V a) { return sqrtf(dot(a, a)); }
HERE_ float clamp(float x, float a, float b) { return x < a ? a : x > b ? b : x; }
HERE_ float smooth(float a, float b, float x) {
  x = clamp((x - a) / (b - a), 0, 1);
  return x * x * (3 - 2 * x);
}
HERE_ float lerp(float a, float b, float t) { return a + (b - a) * t; }
HERE_ V mix(V a, V b, float t) { return add(mul(a, 1 - t), mul(b, t)); }
HERE_ int floori(float x) {
  int i = (int)x;
  return i - (x < i);
}
HERE_ uint32_t hash(int x, int y, int z) {
  uint32_t h = x * 374761393u + y * 668265263u + z * 2147483647u * 3u + z * 1274126177u;
  h = (h ^ (h >> 13)) * 1274126177u;
  h ^= h >> 16;
  h *= 2246822519u;
  return h ^ (h >> 13);
}
HERE_ float rnd(int x, int y, int z) { return (hash(x, y, z) >> 8) * (1.f / 16777216.f); }
#endif
#if __has_include("onda.h") && ONDA_ONCE != 2 // see onda-film.h, "worked out only once"
#define noise_ noise
#define wander_ wander
#else
HERE_ float noise_(float x, float y, int seed) { // as engine/both/noise.onda
  x = clamp(x, -2147483520.f, 2147483520.f);
  y = clamp(y, -2147483520.f, 2147483520.f);
  int i = floori(x), j = floori(y);
  float u = x - i, v = y - j;
  u = u * u * (3 - 2 * u);
  v = v * v * (3 - 2 * v);
  return lerp(lerp(rnd(i, j, seed), rnd(i + 1, j, seed), u),
              lerp(rnd(i, j + 1, seed), rnd(i + 1, j + 1, seed), u), v);
}
HERE_ float wander_(float t, int seed) { return 2 * noise_(t, seed * 7.13f + .37f, 400 + seed) - 1; }
#endif
#define rnd_ rnd
#define lerp_ lerp
HERE_ int hash_(int a, int b, int c) { return (int)hash(a, b, c); }
HERE_ float smooth_(float from, float to, float x) { // a step where both are equal
  if (from == to)
    return x < from ? 0 : 1;
  return smooth(from, to, x);
}

// ---- the mathematics: C's. The language's own takes its place here
#define sin_ sinf
#define cos_ cosf
#define tan_ tanf
#define asin_ asinf
#define acos_ acosf
#define atan_ atanf
#define atan2_ atan2f
#define exp_ expf
#define exp2_ exp2f
#define log_ logf
#define log2_ log2f
#define pow_ powf
#define hypot_ hypotf
#define sqrt_ sqrtf
#define abs_float_ fabsf
#define fma_ fmaf

#if defined __linux__ && !defined __SANITIZE_ADDRESS__ && defined __has_feature
#if __has_feature(address_sanitizer)
#define __SANITIZE_ADDRESS__ 1
#endif
#endif
// gcc follows a pointer to a literal through all copies and warns of free(), whatever `room` says
#if defined __GNUC__ && !defined __clang__
HERE_ void free_(const void *p) {
  __asm__("" : "+r"(p));
  free((void *)p);
}
#else
#define free_(p) free((void *)(p))
#endif

// ---- a mistake that shows only while running: tells file:line and what is wrong, and ends the program
static __attribute__((unused)) int stop_status_ = 1; // what it ends with
#if defined __linux__ && defined __SANITIZE_ADDRESS__
// Then nothing is given back. The program ends before the leak checker has its turn, who would complain of that
static __attribute__((unused)) void leave_(void) {
  fflush(NULL);
  _exit(stop_status_);
}
#define STOPPED_ atexit(leave_)
#else
#define STOPPED_ (void)0
#endif
static _Noreturn void mistake_(const char *where, const char *what);
#ifndef ONDA_FILM
static __attribute__((cold, noinline)) void mistake_(const char *where, const char *what) {
  static int told; // several cores may find one at the same time: only the first may speak
  while (__atomic_exchange_n(&told, 1, __ATOMIC_SEQ_CST))
    sleep(1);
  fflush(stdout);
  fprintf(stderr, "%s%s%s\n", where, *where ? ": " : "", what);
  STOPPED_;
  exit(stop_status_);
}
#endif
HERE_ void *memory_(size_t size) {
  void *p = malloc(size + !size);
  if (!p)
    mistake_("", "out of memory");
  return p;
}
HERE_ void *longer_(void *old, size_t size) {
  void *p = realloc(old, size + !size);
  if (!p)
    mistake_("", "out of memory");
  return p;
}

// ---- whole numbers wrap round; division rounds down
HERE_ int add_(int a, int b) { return (int)((uint32_t)a + (uint32_t)b); }
HERE_ int sub_(int a, int b) { return (int)((uint32_t)a - (uint32_t)b); }
HERE_ int mul_(int a, int b) { return (int)((uint32_t)a * (uint32_t)b); }
HERE_ int shl_(int a, int n) { return (int)((uint32_t)a << (n & 31)); }
HERE_ int shr_(int a, int n) { return a >> (n & 31); }
HERE_ int abs_(int a) { return a < 0 ? sub_(0, a) : a; }
HERE_ int64_t add_long_(int64_t a, int64_t b) { return (int64_t)((uint64_t)a + (uint64_t)b); }
HERE_ int64_t sub_long_(int64_t a, int64_t b) { return (int64_t)((uint64_t)a - (uint64_t)b); }
HERE_ int64_t mul_long_(int64_t a, int64_t b) { return (int64_t)((uint64_t)a * (uint64_t)b); }
HERE_ int64_t shl_long_(int64_t a, int64_t n) { return (int64_t)((uint64_t)a << (n & 63)); }
HERE_ int64_t shr_long_(int64_t a, int64_t n) { return a >> (n & 63); }
HERE_ int64_t abs_long_(int64_t a) { return a < 0 ? sub_long_(0, a) : a; }
#define DIVISION_(T, name, sub)                                                                              \
  HERE_ T div_by_##name(T a, T b) { /* b is not 0 */                                                         \
    if (b == -1)                                                                                             \
      return sub(0, a);                                                                                      \
    T q = a / b;                                                                                             \
    return q - (a % b != 0 && (a < 0) != (b < 0));                                                           \
  }                                                                                                          \
  HERE_ T mod_by_##name(T a, T b) {                                                                          \
    if (b == -1)                                                                                             \
      return 0;                                                                                              \
    T r = a % b;                                                                                             \
    return r != 0 && (r < 0) != (b < 0) ? r + b : r;                                                         \
  }
DIVISION_(int, , sub_)
DIVISION_(int64_t, long_, sub_long_)
#undef DIVISION_
#if ONDA_CHIP == 2 // there nothing can stop, and what a division by 0 gives is open
#define not_0_(b, where) (b)
#define not_0_long_(b, where) (b)
#else
HERE_ int not_0_(int b, const char *where) {
  if (UNLIKELY_(b == 0))
    mistake_(where, "a whole number is divided by 0");
  return b;
}
HERE_ int64_t not_0_long_(int64_t b, const char *where) {
  if (UNLIKELY_(b == 0))
    mistake_(where, "a whole number is divided by 0");
  return b;
}
#endif

// ---- numbers with a point. With -ffast-math a comparison with NaN may go either way: here the bits decide
HERE_ int bits_(float x) {
  int n;
  memcpy(&n, &x, 4);
#if defined __FAST_MATH__ && ONDA_CHIP != 2
  __asm__("" : "+r"(n)); // else the compiler takes for granted that x is a number, and what its bits then say
#endif
  return n;
}
HERE_ float from_bits_(int n) {
  float x;
  memcpy(&x, &n, 4);
  return x;
}
#if ONDA_CHIP == 2 // these two of the chip look at the bits
HERE_ bool is_number_(float x) { return ilogbf(x) < 128; }
HERE_ float nearer_0_(float x) { return nextafterf(x, 0); }
#else
HERE_ bool is_number_(float x) { return (bits_(x) & 0x7f800000) != 0x7f800000; }
HERE_ float nearer_0_(float x) { return from_bits_(bits_(x) - 1); } // the next one; x is not 0
#endif
HERE_ float mod_float_(float a, float b) {
  float r = fmodf(a, b);
  if (is_number_(r) && r != 0 && (r < 0) != (b < 0)) {
    float most = nearer_0_(b); // never b itself, though with a tiny r the sum is rounded to it
    r += b;
    return b < 0 ? (r < most ? most : r) : r > most ? most : r;
  }
  return r;
}
// To whole numbers: beyond the ends the nearest one, NaN becomes 0.
#if ONDA_CHIP == 2
// The bridge writes it (cli/bridge.c). A cast will not do: the chip's own keeps to this, but Metal's compiler
// makes 0 of int(1e10).
int int_(float x);
#elif defined __aarch64__ && defined ONDA_CASTS_HOLD
// `onda` says so when it gives clang -fno-strict-float-cast-overflow. Then a plain cast keeps to this, too,
// and C can do several at once; without that flag it leaves open what becomes of a number that is too large.
HERE_ int int_(float x) { return (int)x; }
#elif defined __aarch64__
HERE_ int int_(float x) { return vcvts_s32_f32(x); }
#else
HERE_ int int_(float x) {
  int size = bits_(x) & 0x7fffffff;
  if (size > 0x7f800000)
    return 0;
  if (size >= 0x4f000000) // 2 ^ 31
    return bits_(x) < 0 ? INT32_MIN : INT32_MAX;
  return (int)x;
}
#endif
#if defined __aarch64__ && ONDA_CHIP != 2 && !defined ONDA_CASTS_HOLD
HERE_ int floor_(float x) { return vcvtms_s32_f32(x); }
HERE_ int ceil_(float x) { return vcvtps_s32_f32(x); }
#else
HERE_ int floor_(float x) { return int_(floorf(x)); }
HERE_ int ceil_(float x) { return int_(ceilf(x)); }
#endif
// The same for a number that surely lies within the ints, if it is one at all: less work for C. The chip has
// nothing to save; and with -ffast-math x == x says nothing, and NaN would be INT32_MIN on an Intel chip.
#if ONDA_CHIP == 2 || (defined __FAST_MATH__ && !defined __aarch64__)
#define int_within_ int_
#define floor_within_ floor_
#define ceil_within_ ceil_
#else // so written, C can do several at once
HERE_ int int_within_(float x) { return x == x ? (int)x : 0; }
HERE_ int floor_within_(float x) { return x == x ? (int)floorf(x) : 0; }
HERE_ int ceil_within_(float x) { return x == x ? (int)ceilf(x) : 0; }
#endif
HERE_ int round_(float x) { // a half goes up
  float low = floorf(x);
  return int_(x - low >= .5f ? low + 1 : low);
}
HERE_ int near_int_(int64_t x) { return x > INT32_MAX ? INT32_MAX : x < INT32_MIN ? INT32_MIN : (int)x; }
#if ONDA_CHIP == 2
#define byte_(x, where) ((uint8_t)(x))
#define short_(x, where) ((uint16_t)(x))
#else
HERE_ uint8_t byte_(int64_t x, const char *where) {
  if (UNLIKELY_(x < 0 || x > 255))
    mistake_(where, "a byte goes from 0 to 255, and this is beyond");
  return (uint8_t)x;
}
HERE_ uint16_t short_(int64_t x, const char *where) {
  if (UNLIKELY_(x < 0 || x > 65535))
    mistake_(where, "a short goes from 0 to 65535, and this is beyond");
  return (uint16_t)x;
}
#endif
#define LEAST_(T, name)                                                                                      \
  HERE_ T min_##name(T a, T b) { return b < a ? b : a; }                                                     \
  HERE_ T max_##name(T a, T b) { return a < b ? b : a; }                                                     \
  HERE_ T clamp_##name(T x, T low, T high) { return min_##name(max_##name(x, low), high); }
LEAST_(int, )
LEAST_(int64_t, long_)
LEAST_(float, float_)
#undef LEAST_
HERE_ int how_many_(int n) { return max_(n, 0); } // things in C: many a library says -1 for none

// ---- vectors of 2, 3 and 4
typedef struct { float x, y; } V2;
typedef struct { float x, y, z, w; } V4;
HERE_ V2 add_V2_(V2 a, V2 b) { return (V2){a.x + b.x, a.y + b.y}; }
HERE_ V2 sub_V2_(V2 a, V2 b) { return (V2){a.x - b.x, a.y - b.y}; }
HERE_ V2 mul_V2_(V2 a, float k) { return (V2){a.x * k, a.y * k}; }
HERE_ V2 over_V2_(V2 a, float k) { return (V2){a.x / k, a.y / k}; }
HERE_ float dot_V2_(V2 a, V2 b) { return a.x * b.x + a.y * b.y; }
HERE_ V2 glide_V2_(V2 a, V2 b, float k) { return (V2){lerp(a.x, b.x, k), lerp(a.y, b.y, k)}; }
#define add_V_ add
#define sub_V_ sub
#define mul_V_ mul
#define dot_V_ dot
#define times_V_ mulv
#define cross_V_ cross
HERE_ V over_V_(V a, float k) { return (V){a.x / k, a.y / k, a.z / k}; }
HERE_ V glide_V_(V a, V b, float k) { return (V){lerp(a.x, b.x, k), lerp(a.y, b.y, k), lerp(a.z, b.z, k)}; }
HERE_ V4 add_V4_(V4 a, V4 b) { return (V4){a.x + b.x, a.y + b.y, a.z + b.z, a.w + b.w}; }
HERE_ V4 sub_V4_(V4 a, V4 b) { return (V4){a.x - b.x, a.y - b.y, a.z - b.z, a.w - b.w}; }
HERE_ V4 mul_V4_(V4 a, float k) { return (V4){a.x * k, a.y * k, a.z * k, a.w * k}; }
HERE_ V4 over_V4_(V4 a, float k) { return (V4){a.x / k, a.y / k, a.z / k, a.w / k}; }
HERE_ float dot_V4_(V4 a, V4 b) { return a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w; }
HERE_ V4 glide_V4_(V4 a, V4 b, float k) {
  return (V4){lerp(a.x, b.x, k), lerp(a.y, b.y, k), lerp(a.z, b.z, k), lerp(a.w, b.w, k)};
}
HERE_ bool same_V2_(V2 a, V2 b) { return a.x == b.x && a.y == b.y; }
HERE_ bool same_V_(V a, V b) { return a.x == b.x && a.y == b.y && a.z == b.z; }
HERE_ bool same_V4_(V4 a, V4 b) { return a.x == b.x && a.y == b.y && a.z == b.z && a.w == b.w; }
#define len_V_ len
#define norm_V_ norm
#define mix_V_ mix
#define LENGTHS_(V)                                                                                          \
  HERE_ float len_##V##_(V a) { return sqrtf(dot_##V##_(a, a)); }                                            \
  HERE_ V norm_##V##_(V a) { return mul_##V##_(a, 1.f / sqrtf(dot_##V##_(a, a) + 1e-20f)); }                 \
  HERE_ V mix_##V##_(V a, V b, float k) { return add_##V##_(mul_##V##_(a, 1 - k), mul_##V##_(b, k)); }
LENGTHS_(V2)
LENGTHS_(V4)
#undef LENGTHS_

// ---- what C declares in a header that stands before this one (extern struct, extern var): is it what the
// .onda file says? The chip's text is not asked: that of the C engine has been
#if ONDA_CHIP == 2
#define FIELD_(S, field, T, where)
#define WHOLE_(S, field, T, U, where)
#define MADE_(S, size, where)
#define VAR_(name, T, where)
#else
#define IS_(x, T) __builtin_types_compatible_p(__typeof__(x), T)
#define SIZE_(S, field) sizeof(((S *)0)->field)
#define FIELD_(S, field, T, where)                                                                           \
  _Static_assert(IS_(((S *)0)->field, T), where ": in C, " #S "." #field " is no " #T);
#define WHOLE_(S, field, T, U, where) /* an int, with or without a sign */                                   \
  _Static_assert(IS_(((S *)0)->field, T) || IS_(((S *)0)->field, U),                                         \
                 where ": in C, " #S "." #field " is no " #T);
#define VAR_(name, T, where) _Static_assert(IS_(name, T), where ": in C, " #name " is no " #T);
// All fields that Onda names are together as long as the struct, or a new one in C would stay 0 without a
// word. So there may be no gap between two of them either, for it could hide in there.
#define MADE_(S, size, where)                                                                                \
  _Static_assert(sizeof(S) == size, where ": a " #S " can be made here only if all of it has a name. In C " \
                                        "it has more fields, or a gap between two: name them there and here");
#endif
#define ARRAY_OF_C_(T, A, N) /* T x[N] in C, A in Onda */                                                    \
  HERE_ A A##_of_(const T *x) {                                                                              \
    A all;                                                                                                   \
    for (int i = 0; i < N; i++)                                                                              \
      all.v[i] = x[i];                                                                                       \
    return all;                                                                                              \
  }                                                                                                          \
  HERE_ void put_##A##_(T *x, A all) {                                                                       \
    for (int i = 0; i < N; i++)                                                                              \
      x[i] = all.v[i];                                                                                       \
  }

// ---- lists: n things at p. room: for how many there is room, or one of these
enum {
  PART_ = -1,   // not its own: a part of another list, or things that lie elsewhere. Only looked at
  STAYS_ = -2,  // a var at the top of a file: it grows where it is and never moves
  LITERAL_ = -3 // a text that stands in the program
};
// Given back at the end of its block, however that is left.
#define OWN_(T) __attribute__((cleanup(free_##T##_))) T

RARE_ _Noreturn void no_place_(int i, int n, const char *where) {
  char s[100];
  snprintf(s, sizeof s,
           n ? "there is no [%d]: the list has %d, counted from 0" : "there is no [%d]: the list is empty", i,
           n);
  mistake_(where, s);
}
HERE_ int near_(int i, int n) { return i < 0 || n < 1 ? 0 : i < n ? i : n - 1; }
RARE_ _Noreturn void no_part_(int from, int to, int n, const char *of, const char *where) {
  char s[100];
  snprintf(s, sizeof s, "there is no part [%d..%d]: the %s has %d%s", from, to, of, n,
           *of == 't' ? " bytes" : "");
  mistake_(where, s);
}
#if ONDA_CHIP == 2 // nothing can stop there
#define at_(i, n, where) near_(i, n)
#else
HERE_ int at_(int i, int n, const char *where) {
  if (UNLIKELY_((unsigned)i >= (unsigned)n))
    no_place_(i, n, where);
  return i;
}
#endif
// Before a loop: are all places from low to high there?
HERE_ bool fits_(int64_t low, int64_t high, int n) { return low >= 0 && high < n; }
HERE_ float pick_float_(bool is_so, float a, float b) { return is_so ? a : b; }
HERE_ int pick_int_(bool is_so, int a, int b) { return is_so ? a : b; }
// For tests: what the compiler took for granted (--sure)
#if ONDA_CHIP == 2
#define sure_(x, low, high, where) (x)
#define sure_place_(i, n, where) (i)
#else
HERE_ int sure_(int x, int low, int high, const char *where) {
  if (UNLIKELY_(x < low || x > high)) {
    char s[160];
    snprintf(s, sizeof s,
             "a fault of the compiler: it took for granted that this lies from %d to %d, but it is %d", low,
             high, x);
    mistake_(where, s);
  }
  return x;
}
HERE_ int sure_place_(int i, int n, const char *where) { return sure_(i, 0, n - 1, where); }
#define SURE_VIEW_(view, list, where)                                                                        \
  ({                                                                                                         \
    if (view.p != list.p || view.n != list.n)                                                                \
      mistake_(where, "a fault of the compiler: the list has changed in a loop");                            \
    view;                                                                                                    \
  })
#define SURE_STAYS_(x, most, where) /* most: the larger, or smaller, of x and what it was before */          \
  if (most != x && x == x)                                                                                   \
    mistake_(where, "a fault of the compiler: this goes back on what it was before the loop");
#endif
// how many things there are in from..end; more: 1 for from..=end
HERE_ int count_(int64_t from, int64_t end, int more, const char *where) {
  if (UNLIKELY_(end + more - from > INT32_MAX))
    mistake_(where, "a list holds at most 2147483647 things");
  return end + more > from ? (int)(end + more - from) : 0;
}
// How often `for .. in from..to by step` goes round. known.onda works out the same beforehand (rounds).
HERE_ int64_t rounds_of_(int64_t from, int64_t to, int64_t step, bool and_to) {
  int64_t way = step > 0 ? to - from : from - to, size = step > 0 ? step : -step;
  return way < 0 || (way == 0 && !and_to) ? 0 : and_to ? way / size + 1 : (way + size - 1) / size;
}
// The same with fractions, without the round that ..= adds. A small rest does not count: so 0..1 by .1 is
// always ten.
HERE_ float whole_steps_(float from, float to, float step, bool and_to) {
  float way = (to - from) / step;
  float rest = fminf(.001f + (fabsf(from) + fabsf(to)) / fabsf(step) * 2e-7f, .25f);
  return and_to ? floorf(way + rest) : ceilf(way - rest);
}
RARE_ _Noreturn void no_step_(const char *where) { mistake_(where, "a step of 0 gets nowhere"); }
HERE_ int64_t steps_(int64_t from, int64_t to, int64_t step, bool and_to, const char *where) {
  if (UNLIKELY_(step == 0))
    no_step_(where);
  return rounds_of_(from, to, step, and_to);
}
HERE_ int64_t steps_float_(float from, float to, float step, bool and_to, const char *where) {
  if (UNLIKELY_(step == 0))
    no_step_(where);
  float all = whole_steps_(from, to, step, and_to);
  unsigned bits = bits_(all); // above those of an infinite one: below 0, or not a number
  if (UNLIKELY_(bits == 0x7f800000))
    mistake_(where, "this would go round without end");
  return bits > 0x7f800000 ? 0 : (int64_t)fminf(all, 4e18f) + and_to;
}
// The leak checker of Linux looks only at variables and at what malloc gives, so it has to hear of the lists
// that stay.
#if defined __linux__ && defined __SANITIZE_ADDRESS__
void __lsan_register_root_region(const void *p, size_t size);
static struct { void *p; const int *n; size_t size; } staying_[4096];
static int n_staying_;
static void tell_staying_(void) {
  for (int i = 0; i < n_staying_; i++)
    if (*staying_[i].n > 0)
      __lsan_register_root_region(staying_[i].p, *staying_[i].n * staying_[i].size);
}
static void stays_(void *p, const int *n, size_t size) {
  if (!n_staying_)
    atexit(tell_staying_);
  if (n_staying_ < 4096)
    staying_[n_staying_++] = (__typeof__(staying_[0])){p, n, size};
}
#else
#define stays_(p, n, size) (void)0
#endif
enum { IN_FRONT_ = 64 }; // bytes
static __attribute__((unused, noinline)) void *grown_(void *p, int n, int *room, int more, size_t size,
                                                      const char *where) {
  if (*room == PART_ && n)
    mistake_(where, "this is a part of another list and cannot grow");
  if (more > INT32_MAX - n)
    mistake_(where, "a list holds at most 2147483647 things");
  if (*room == STAYS_) {
    if (!p) { // 4 GB of addresses, or what there is. In front of the list stands how much
      size_t most = (size_t)4 << 30;
      while ((p = mmap(0, most, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANON | MAP_NORESERVE, -1, 0)) ==
             MAP_FAILED)
        if ((most /= 2) < 1 << 16)
          mistake_(where, "out of memory");
#ifdef MADV_NOHUGEPAGE // the first thing would make Linux clear 2 MB. What comes behind may have large pages
      madvise(p, most < (size_t)2 << 20 ? most : (size_t)2 << 20, MADV_NOHUGEPAGE);
#endif
      *(size_t *)p = most;
      p = (char *)p + IN_FRONT_;
      stays_(p, room - 1, size); // n stands before room in every list
    }
    size_t most = *(size_t *)((char *)p - IN_FRONT_);
    if ((size_t)(n + more) * size > most - IN_FRONT_) {
      char s[80];
      snprintf(s, sizeof s, "this list has grown beyond %zu MB", most >> 20);
      mistake_(where, s);
    }
    return p;
  }
  int64_t want = *room < 4 ? 8 : *room * (int64_t)2;
  if (want < n + more)
    want = n + more;
  if (want > INT32_MAX)
    want = INT32_MAX;
  p = longer_(*room > 0 ? p : 0, want * size);
  *room = (int)want;
  return p;
}
// new: from things that it takes over; more: room for so many at its end; first: the same, of a new list;
// take: puts all of b, a new list, behind it; moved: hands it on; cut: only its first n stay
#define LIST_(T, L)                                                                                          \
  HERE_ L new_##L##_(const T *p, int n) {                                                                    \
    L l = {n ? memory_(sizeof(T) * n) : 0, n, n};                                                            \
    if (n)                                                                                                   \
      memcpy(l.p, p, sizeof(T) * n);                                                                         \
    return l;                                                                                                \
  }                                                                                                          \
  HERE_ T *more_##L##_(L *l, int more, const char *where) {                                                  \
    if (l->room < 0 || more > l->room - l->n)                                                                \
      l->p = grown_(l->p, l->n, &l->room, more, sizeof(T), where);                                           \
    l->n += more;                                                                                            \
    return l->p + l->n - more;                                                                               \
  }                                                                                                          \
  HERE_ T *first_##L##_(L *l, int n, const char *where) { return n > 0 ? more_##L##_(l, n, where) : 0; }     \
  HERE_ void add_##L##_(L *l, T x, const char *where) { *more_##L##_(l, 1, where) = x; }                     \
  HERE_ void take_##L##_(L *l, L b, const char *where) {                                                     \
    if (b.n > 0)                                                                                             \
      memcpy(more_##L##_(l, b.n, where), b.p, sizeof(T) * b.n);                                              \
    if (b.room > 0)                                                                                          \
      free(b.p);                                                                                             \
  }                                                                                                          \
  HERE_ L part_##L##_(L l, int from, int to, const char *where) {                                            \
    if (UNLIKELY_((unsigned)from > (unsigned)to || (unsigned)to > (unsigned)l.n)) /* also from < 0 */        \
      no_part_(from, to, l.n, "list", where);                                                                \
    return (L){l.p + from, to - from, PART_};                                                                \
  }                                                                                                          \
  HERE_ L moved_##L##_(L *l) {                                                                               \
    L all = *l;                                                                                              \
    *l = (L){0};                                                                                             \
    return all;                                                                                              \
  }                                                                                                          \
  HERE_ void append_##L##_(L *l, L b, const char *where) {                                                   \
    ptrdiff_t in = l->n && b.p >= l->p && b.p < l->p + l->n ? b.p - l->p : -1; /* b is a part of l */        \
    if (b.n <= 0)                                                                                            \
      return;                                                                                                \
    T *to = more_##L##_(l, b.n, where);                                                                      \
    if (in >= 0)                                                                                             \
      b.p = l->p + in;                                                                                       \
    COPIES_##L##_(to, b.p, b.n);                                                                             \
  }                                                                                                          \
  HERE_ L copy_##L##_(L l) {                                                                                 \
    L all = {0};                                                                                             \
    if (l.n > 0) {                                                                                           \
      all = (L){memory_(sizeof(T) * l.n), l.n, l.n};                                                         \
      COPIES_##L##_(all.p, l.p, l.n);                                                                        \
    }                                                                                                        \
    return all;                                                                                              \
  }                                                                                                          \
  HERE_ L owned_##L##_(L l) { return l.room == PART_ ? copy_##L##_(l) : l; } /* C gives it, or lends it */   \
  HERE_ L from_c_##L##_(L l) { l.n = how_many_(l.n); return l; }                                             \
  HERE_ void free_##L##_(L *l) {                                                                             \
    if (l->room == PART_)                                                                                    \
      return;                                                                                                \
    ENDS_##L##_(l->p, 0, l->n);                                                                              \
    if (l->room > 0)                                                                                         \
      free_(l->p);                                                                                           \
    *l = l->room == STAYS_ ? (L){l->p, 0, STAYS_} : (L){0};                                                  \
  }                                                                                                          \
  HERE_ void set_##L##_(L *l, L b, const char *where) {                                                      \
    if (l->room == PART_ && l->n)                                                                            \
      mistake_(where, "this is a part of another list and cannot be replaced as a whole");                   \
    free_##L##_(l);                                                                                          \
    if (l->room == STAYS_)                                                                                   \
      take_##L##_(l, b, where);                                                                              \
    else                                                                                                     \
      *l = b;                                                                                                \
  }                                                                                                          \
  HERE_ void cut_##L##_(L *l, int n, const char *where) {                                                    \
    if (UNLIKELY_(n < 0 || n > l->n))                                                                        \
      no_part_(0, n, l->n, "list", where);                                                                   \
    if (l->room == PART_)                                                                                    \
      mistake_(where, "this is a part of another list and cannot be replaced as a whole");                   \
    ENDS_##L##_(l->p, n, l->n);                                                                              \
    l->n = n;                                                                                                \
  }                                                                                                          \
  HERE_ L plus_##L##_(L a, L b, const char *where) { /* a is new */                                          \
    append_##L##_(&a, b, where);                                                                             \
    return a;                                                                                                \
  }                                                                                                          \
  HERE_ L plus_new_##L##_(L a, L b, const char *where) { /* both are */                                      \
    take_##L##_(&a, b, where);                                                                               \
    return a;                                                                                                \
  }
// [x; n]: n times the same, and reversed(list)
#define FILLED_(T, L)                                                                                        \
  HERE_ L filled_##L##_(T x, int n, const char *where) {                                                     \
    L l = {0};                                                                                               \
    T *to = first_##L##_(&l, n, where);                                                                      \
    for (int i = 0; i < n; i++)                                                                              \
      COPIES_##L##_(to + i, &x, 1);                                                                          \
    return l;                                                                                                \
  }
#define REVERSED_(T, L)                                                                                      \
  HERE_ L reversed_##L##_(const T *p, int n, const char *where) {                                            \
    L l = {0};                                                                                               \
    T *to = first_##L##_(&l, n, where);                                                                      \
    for (int i = 0; i < n; i++)                                                                              \
      COPIES_##L##_(to + i, p + (n - 1 - i), 1);                                                             \
    return l;                                                                                                \
  }
// pick(share, list) and mix(list, x): which of n things, and how far on the way through them; thing_before_:
// the last one on that way. On the chip an empty list has room for one thing
#if ONDA_CHIP == 2
#define picked_(share, n, where) clamp_(int_((share) * (n)), 0, max_((n) - 1, 0))
#define along_(x, n, where) clamp_float_(x, 0, max_((n) - 1, 0))
#else
HERE_ int picked_(float share, int n, const char *where) {
  if (UNLIKELY_(n < 1))
    mistake_(where, "this list is empty: there is nothing to pick");
  return clamp_(int_(share * n), 0, n - 1);
}
HERE_ float along_(float x, int n, const char *where) {
  if (UNLIKELY_(n < 1))
    mistake_(where, "this list is empty: there is nothing to mix");
  return clamp_float_(x, 0, n - 1);
}
#endif
HERE_ int thing_before_(float way, int n) { return clamp_(int_(way), 0, max_(n - 1, 0)); }
// how the things of a list are copied and given back: as they are, or each by itself
#define COPY_PLAIN_(to, p, n) memcpy(to, p, sizeof *(p) * (n))
#define END_PLAIN_(p, from, to) (void)0
#define COPY_EACH_(T, to, p, n)                                                                              \
  for (int i_ = 0; i_ < (n); i_++)                                                                           \
  (to)[i_] = copy_##T##_((p)[i_])
#define END_EACH_(T, p, from, to)                                                                            \
  for (int i_ = from; i_ < (to); i_++)                                                                       \
  free_##T##_(&(p)[i_])
// into: instead of what is there, also where that is only looked at
#define INTO_(T)                                                                                             \
  HERE_ void into_##T##_(T *x, T new) {                                                                      \
    free_##T##_(x);                                                                                          \
    *x = new;                                                                                                \
  }
// a struct, a fixed list or a T? that owns something
#define MOVES_(T)                                                                                            \
  HERE_ T moved_##T##_(T *x) {                                                                               \
    T all = *x;                                                                                              \
    memset(x, 0, sizeof *x);                                                                                 \
    return all;                                                                                              \
  }                                                                                                          \
  HERE_ void set_##T##_(T *x, T new) {                                                                       \
    free_##T##_(x);                                                                                          \
    *x = new;                                                                                                \
  }
// min, max and sum of the n numbers at p
#define NUMBERS_(T, L, S, plus)                                                                              \
  HERE_ T min_##L##_(const T *p, int n, const char *where) {                                                 \
    if (!n)                                                                                                  \
      mistake_(where, "this list is empty and has no smallest");                                             \
    T least = p[0];                                                                                          \
    for (int i = 1; i < n; i++)                                                                              \
      least = p[i] < least ? p[i] : least;                                                                   \
    return least;                                                                                            \
  }                                                                                                          \
  HERE_ T max_##L##_(const T *p, int n, const char *where) {                                                 \
    if (!n)                                                                                                  \
      mistake_(where, "this list is empty and has no largest");                                              \
    T most = p[0];                                                                                           \
    for (int i = 1; i < n; i++)                                                                              \
      most = most < p[i] ? p[i] : most;                                                                      \
    return most;                                                                                             \
  }                                                                                                          \
  HERE_ S sum_##L##_(const T *p, int n) {                                                                    \
    S all = 0;                                                                                               \
    for (int i = 0; i < n; i++)                                                                              \
      all = plus(all, p[i]);                                                                                 \
    return all;                                                                                              \
  }
HERE_ float add_float_(float a, float b) { return a + b; }
// is x among the n things at p?
#define HAS_(T, L, same)                                                                                     \
  HERE_ bool has_##L##_(const T *p, int n, T x) {                                                            \
    for (int i = 0; i < n; i++)                                                                              \
      if (same(p[i], x))                                                                                     \
        return true;                                                                                         \
    return false;                                                                                            \
  }
#define same_plain_(a, b) ((a) == (b))

// ---- texts: bytes in UTF-8, places and parts go by bytes
typedef struct { const char *p; int n, room; } Str;
#define TEXT_(s) ((Str){s, sizeof(s) - 1, LITERAL_})
HERE_ void free_Str_(Str *s) {
  if (s->room > 0)
    free_(s->p);
  *s = (Str){0};
}
static __attribute__((unused)) void put_Str_(Str *s, const char *p, int n, const char *where) {
  if (n <= 0)
    return;
  if (n > INT32_MAX - 1 - s->n)
    mistake_(where, "a text holds at most 2147483646 bytes");
  if (s->room <= s->n + n) { // also when it is not its own
    int64_t room = s->n + (int64_t)n + 1;
    if (room < 2 * (int64_t)s->room)
      room = 2 * (int64_t)s->room;
    if (room > INT32_MAX)
      room = INT32_MAX;
    char *q = memory_(room < 24 ? 24 : room);
    if (s->n)
      memcpy(q, s->p, s->n);
    memcpy(q + s->n, p, n); // p may lie in s, so the old text goes last
    if (s->room > 0)
      free_(s->p);
    s->p = q;
    s->room = (int)(room < 24 ? 24 : room);
  } else {
    memmove((char *)s->p + s->n, p, n);
  }
  s->n += n;
  ((char *)s->p)[s->n] = 0;
}
HERE_ Str copy_Str_(Str s) {
  Str all = {0};
  if (s.room == LITERAL_)
    return s;
  put_Str_(&all, s.p, s.n, "");
  return all;
}
HERE_ Str owned_Str_(Str s) { return s.room == PART_ ? copy_Str_(s) : s; }
HERE_ Str from_c_Str_(Str s) { s.n = how_many_(s.n); return s; }
MOVES_(Str)
HERE_ bool same_Str_(Str a, Str b) { return a.n == b.n && (a.n == 0 || !memcmp(a.p, b.p, a.n)); }
HERE_ Str part_Str_(Str s, int from, int to, const char *where) {
  if (UNLIKELY_(from < 0 || to > s.n || from > to))
    no_part_(from, to, s.n, "text", where);
  if (UNLIKELY_((from < s.n && (s.p[from] & 0xC0) == 0x80) || (to < s.n && (s.p[to] & 0xC0) == 0x80)))
    mistake_(where, "this part would cut a letter that has several bytes. Letter by letter goes: for c in s");
  return (Str){s.p + from, to - from, PART_};
}
// Where the letter ends that begins at `from`, for `for c in s`
static UNUSED_ int sign_end_(Str s, int from) {
  int end = from + 1;
  while (end < s.n && end < from + 4 && (s.p[end] & 0xC0) == 0x80)
    end++;
  return end;
}
static UNUSED_ int letter_end_(Str s, int from) {
  int end = sign_end_(s, from);
  while (end < s.n) { // an accent that is a sign of its own belongs to it
    int next = sign_end_(s, end), sign = (uint8_t)s.p[end];
    if (next - end > 1)
      sign &= 0xFF >> (next - end + 1);
    for (int i = end + 1; i < next; i++)
      sign = sign << 6 | (s.p[i] & 0x3F);
    if (!((sign >= 0x300 && sign <= 0x36F) || (sign >= 0x1AB0 && sign <= 0x1AFF) ||
          (sign >= 0x1DC0 && sign <= 0x1DFF) || (sign >= 0x20D0 && sign <= 0x20FF) ||
          (sign >= 0xFE00 && sign <= 0xFE0F) || (sign >= 0xFE20 && sign <= 0xFE2F)))
      break;
    end = next;
  }
  return end;
}
RARE_ _Noreturn void no_letter_(int i, int n, const char *where) {
  char s[100];
  snprintf(s, sizeof s,
           n ? "there is no [%d]: the text has %d bytes" : "there is no [%d]: the text is empty", i, n);
  mistake_(where, s);
}
HERE_ uint8_t letter_(Str s, int i, const char *where) {
  if (UNLIKELY_((unsigned)i >= (unsigned)s.n))
    no_letter_(i, s.n, where);
  return (uint8_t)s.p[i];
}

// A number as text. digits: after the point; -1: as few as read back as the same number.
static __attribute__((unused)) int float_text_(char *b, size_t size, float x, int digits) {
  if (!is_number_(x))
    return snprintf(b, size, "%s", bits_(x) & 0x7fffff ? "nan" : bits_(x) < 0 ? "-inf" : "inf");
  if (digits >= 0)
    return snprintf(b, size, "%.*f", digits < 60 ? digits : 60, (double)x);
  int k = 0;
  do
    snprintf(b, size, "%.*e", k, (double)x);
  while (strtof(b, 0) != x && ++k < 9);
  int ten = atoi(strchr(b, 'e') + 1);
  if (ten < -6 || ten > 9)
    return (int)strlen(b);
  return snprintf(b, size, "%.*f", k > ten ? k - ten : 0, (double)x);
}
static __attribute__((unused)) void put_number_(Str *s, const char *b, int n, int width, bool zeros,
                                                const char *where) {
  int sign = zeros && *b == '-';
  put_Str_(s, b, sign, where);
  for (int i = n; i < width; i++)
    put_Str_(s, zeros ? "0" : " ", 1, where);
  put_Str_(s, b + sign, n - sign, where);
}
static __attribute__((unused)) void put_floats_(Str *s, const float *x, int n, int digits, int width,
                                                bool zeros, const char *where) {
  char b[200];
  put_Str_(s, "(", n > 1, where);
  for (int i = 0; i < n; i++) {
    put_Str_(s, ", ", i ? 2 : 0, where);
    int k = float_text_(b, sizeof b, x[i], digits);
    put_number_(s, b, k, width, zeros && is_number_(x[i]), where);
  }
  put_Str_(s, ")", n > 1, where);
}
// form holds the text itself and, for each value, % with its width (03: with zeros) or .digits and a letter:
// t text, i whole, l long, b bool, f float, u v w vectors of 2, 3 and 4. %% is a % sign.
static __attribute__((unused)) void put_form_(Str *s, const char *where, const char *form, va_list *with) {
  for (;;) {
    const char *stop = strchr(form, '%');
    put_Str_(s, form, (int)(stop ? stop - form : (ptrdiff_t)strlen(form)), where);
    if (!stop)
      return;
    form = stop + 1;
    bool zeros = *form == '0', digits = *form == '.';
    int size = 0;
    for (form += digits; *form >= '0' && *form <= '9'; form++)
      size = size * 10 + *form - '0';
    int after = digits ? size : -1, width = digits ? 0 : size;
    char b[32];
    switch (*form++) {
    case 'i': put_number_(s, b, snprintf(b, sizeof b, "%d", va_arg(*with, int)), width, zeros, where); break;
    case 'l':
      put_number_(s, b, snprintf(b, sizeof b, "%lld", (long long)va_arg(*with, int64_t)), width, zeros,
                  where);
      break;
    case 'b': {
      const char *word = va_arg(*with, int) ? "true" : "false";
      put_number_(s, word, (int)strlen(word), width, false, where);
      break;
    }
    case 't': {
      Str t = va_arg(*with, Str);
      put_number_(s, t.n ? t.p : "", t.n, width, false, where);
      break;
    }
    case 'f': {
      float x = (float)va_arg(*with, double);
      put_floats_(s, &x, 1, after, width, zeros, where);
      break;
    }
    case 'u': {
      V2 v = va_arg(*with, V2);
      put_floats_(s, (float[]){v.x, v.y}, 2, after, width, zeros, where);
      break;
    }
    case 'v': {
      V v = va_arg(*with, V);
      put_floats_(s, (float[]){v.x, v.y, v.z}, 3, after, width, zeros, where);
      break;
    }
    case 'w': {
      V4 v = va_arg(*with, V4);
      put_floats_(s, (float[]){v.x, v.y, v.z, v.w}, 4, after, width, zeros, where);
      break;
    }
    default: put_Str_(s, "%", 1, where);
    }
  }
}
#define FORM_(s, where, form)                                                                                \
  va_list with;                                                                                              \
  va_start(with, form);                                                                                      \
  put_form_(s, where, form, &with);                                                                          \
  va_end(with)
static __attribute__((unused)) Str text_(const char *form, ...) {
  Str s = {0};
  FORM_(&s, "", form);
  return s;
}
static __attribute__((unused)) void add_text_(Str *s, const char *where, const char *form, ...) {
  FORM_(s, where, form);
}
static bool quiet_; // nothing is printed while something is only worked out once more
static __attribute__((unused)) void print_(const char *form, ...) {
  OWN_(Str) s = {0};
  if (quiet_)
    return;
  FORM_(&s, "", form);
  fprintf(stderr, "%s\n", s.n ? s.p : "");
}
static __attribute__((unused, noinline, cold)) _Noreturn void stop_(const char *where, const char *form,
                                                                    ...) {
  Str s = {0};
  FORM_(&s, where, form);
  mistake_(where, s.n ? s.p : "");
}
// A function of C that says -> never, or one that was handed over, in case it does come back
RARE_ _Noreturn void came_back_(const char *where, const char *name) {
  stop_(where, "%t came back, though it says -> never", (Str){name, (int)strlen(name), LITERAL_});
}
HERE_ Str join_(const Str *all, int n, Str between) {
  Str s = {0};
  for (int i = 0; i < n; i++) {
    put_Str_(&s, between.p, i ? between.n : 0, "");
    put_Str_(&s, all[i].p, all[i].n, "");
  }
  return s;
}

// ---- numbers out of texts ----
// number(s) and whole(s) take what a number looks like in Onda, with a - before it: -12 2.5 .5 1e-6.
// READS_ makes them, for R is float? or int?, a type that the compiler writes
#define READS_(R, name, reads)                                                                               \
  HERE_ R name(Str s) {                                                                                      \
    R r = {0};                                                                                               \
    r.ok = reads(s, &r.v, &r.why);                                                                           \
    return r;                                                                                                \
  }
HERE_ int digits_end_(Str s, int i) { // of the digits that begin there
  while (i < s.n && s.p[i] >= '0' && s.p[i] <= '9')
    i++;
  return i;
}
static __attribute__((unused)) bool no_read_(Str s, Str what, Str *why) {
  *why = s.n > 60 ? text_("a text of %i bytes %t", s.n, what) : text_("\"%t\" %t", s, what);
  return false;
}
static __attribute__((unused)) bool read_int_(Str s, int *n, Str *why) {
  int first = s.n && s.p[0] == '-';
  int64_t all = 0;
  if (first == s.n || digits_end_(s, first) < s.n)
    return no_read_(s, TEXT_("is no whole number"), why);
  for (int i = first; i < s.n && all <= INT32_MAX + INT64_C(1); i++) // of -2147483648, too, all are read
    all = all * 10 + s.p[i] - '0';
  all = first ? -all : all;
  if (all < INT32_MIN || all > INT32_MAX)
    return no_read_(s, TEXT_("does not fit into an int"), why);
  *n = (int)all;
  return true;
}
static __attribute__((unused)) bool read_float_(Str s, float *x, Str *why) {
  int first = s.n && s.p[0] == '-', end = digits_end_(s, first);
  if (end < s.n && s.p[end] == '.')
    end = digits_end_(s, end + 1);
  bool good = end > first && s.p[end - 1] != '.';
  if (good && end < s.n && s.p[end] == 'e') {
    int from = end + 1;
    from += from < s.n && (s.p[from] == '+' || s.p[from] == '-');
    end = digits_end_(s, from);
    good = end > from;
  }
  if (!good || end < s.n)
    return no_read_(s, TEXT_("is no number"), why);
  char few[64], *all = s.n < (int)sizeof few ? few : memory_(s.n + (int64_t)1);
  memcpy(all, s.p, s.n);
  all[s.n] = 0;
  *x = strtof(all, 0);
  if (all != few)
    free(all);
  if ((bits_(*x) & 0x7fffffff) != 0x7f800000)
    return true;
  *x = 0;
  return no_read_(s, TEXT_("does not fit into a float"), why);
}

// ---- tables: by name or by whole number, in the order in which the keys came.
// h: hashed places, twice as many as room; there stands the number of the key + 1
HERE_ uint32_t key_Str_(Str s) {
  uint32_t h = 2166136261u;
  for (int i = 0; i < s.n; i++)
    h = (h ^ (uint8_t)s.p[i]) * 16777619u;
  return h ^ h >> 15;
}
HERE_ uint32_t key_int_(int x) {
  uint32_t h = (uint32_t)x * 2654435769u;
  return h ^ h >> 16;
}
#define same_int_ same_plain_
#define copy_int_(x) (x)
#define free_int_(x) (void)(x)
#define no_Str_(k) text_("there is no \"%t\"", k)
#define no_int_(k) text_("there is no %i", k)
// find: the number of a key, -1 if it is not there; put: its place, a new one is all 0
#define TABLE_(K, V, M)                                                                                      \
  HERE_ int find_##M##_(M m, K key) {                                                                        \
    uint32_t last = 2u * m.room - 1;                                                                         \
    if (m.n)                                                                                                 \
      for (uint32_t i = key_##K##_(key) & last; m.h[i]; i = (i + 1) & last)                                  \
        if (same_##K##_(m.k[m.h[i] - 1], key))                                                               \
          return m.h[i] - 1;                                                                                 \
    return -1;                                                                                               \
  }                                                                                                          \
  HERE_ void hash_##M##_(M *m, int j) { /* finds a place for key j */                                        \
    uint32_t last = 2u * m->room - 1, i = key_##K##_(m->k[j]) & last;                                        \
    while (m->h[i])                                                                                          \
      i = (i + 1) & last;                                                                                    \
    m->h[i] = j + 1;                                                                                         \
  }                                                                                                          \
  HERE_ V *put_##M##_(M *m, K key) {                                                                         \
    int at = find_##M##_(*m, key);                                                                           \
    if (at >= 0)                                                                                             \
      return &m->v[at];                                                                                      \
    if (m->room > 1 << 29)                                                                                   \
      mistake_("", "a table holds at most 536870912 things");                                                \
    K own = copy_##K##_(key);                                                                                \
    if (m->n == m->room) {                                                                                   \
      m->room = m->room ? 2 * m->room : 8;                                                                   \
      m->k = longer_(m->k, sizeof(K) * m->room);                                                             \
      m->v = longer_(m->v, sizeof(V) * m->room);                                                             \
      m->h = longer_(m->h, sizeof(int) * 2 * m->room);                                                       \
      memset(m->h, 0, sizeof(int) * 2 * m->room);                                                            \
      for (int j = 0; j < m->n; j++)                                                                         \
        hash_##M##_(m, j);                                                                                   \
    }                                                                                                        \
    m->k[m->n] = own;                                                                                        \
    memset(&m->v[m->n], 0, sizeof(V));                                                                       \
    hash_##M##_(m, m->n);                                                                                    \
    return &m->v[m->n++];                                                                                    \
  }                                                                                                          \
  HERE_ void free_##M##_(M *m) {                                                                             \
    if (m->room == PART_)                                                                                    \
      return;                                                                                                \
    for (int i = 0; i < m->n; i++) {                                                                         \
      free_##K##_(&m->k[i]);                                                                                 \
      ENDS_##M##_(&m->v[i]);                                                                                 \
    }                                                                                                        \
    free(m->k);                                                                                              \
    free(m->v);                                                                                              \
    free(m->h);                                                                                              \
    *m = (M){0};                                                                                             \
  }                                                                                                          \
  HERE_ void set_in_##M##_(M *m, K key, V x) {                                                               \
    V *to = put_##M##_(m, key);                                                                              \
    ENDS_##M##_(to);                                                                                         \
    *to = x;                                                                                                 \
  }                                                                                                          \
  HERE_ M copy_##M##_(M m) {                                                                                 \
    M all = {0};                                                                                             \
    for (int i = 0; i < m.n; i++)                                                                            \
      *put_##M##_(&all, m.k[i]) = COPIES_##M##_(m.v[i]);                                                     \
    return all;                                                                                              \
  }                                                                                                          \
  HERE_ M owned_##M##_(M m) { return m.room == PART_ ? copy_##M##_(m) : m; }                                 \
  HERE_ M from_c_##M##_(M m) { m.n = how_many_(m.n); return m; }                                             \
  MOVES_(M)

// ---- a function that calls itself: told before the stack ends. It may not be turned into a loop
#ifdef __clang__
#define CALLS_ITSELF_ __attribute__((disable_tail_calls))
#else
#define CALLS_ITSELF_ __attribute__((optimize("no-optimize-sibling-calls")))
#endif
static _Thread_local char *stack_ends_; // near there
RARE_ void find_stack_(void) {
  void *p = 0;
  size_t size = 0;
#ifdef __APPLE__
  size = pthread_get_stacksize_np(pthread_self());
  p = (char *)pthread_get_stackaddr_np(pthread_self()) - size;
#else
  int pthread_getattr_np(pthread_t, pthread_attr_t *); // glibc shows it only to those who ask for all of GNU
  pthread_attr_t a;
  if (!pthread_getattr_np(pthread_self(), &a)) {
    pthread_attr_getstack(&a, &p, &size);
    pthread_attr_destroy(&a);
  }
#endif
  stack_ends_ = (char *)p + (size > 1 << 20 ? 256 << 10 : size / 4);
}
HERE_ void deep_(const char *where) {
  if (UNLIKELY_(!stack_ends_))
    find_stack_();
  if (UNLIKELY_((char *)__builtin_frame_address(0) < stack_ends_))
    mistake_(where, "this function calls itself without end");
}

// ---- a list of the top is in use while C runs, and C calls back: it may not change meanwhile. What C does
// in a pass is C's own: there the notes would be written on all cores at the same time
#ifdef ONDA_PASSES
static bool passing_;
#define PASSING_ __atomic_load_n(&passing_, __ATOMIC_RELAXED)
#else
#define PASSING_ false
#endif
typedef struct { const char **note, *before; } InUse_;
HERE_ InUse_ in_use_(const char **note, const char *where) {
  InUse_ use = {note, *note};
  if (!PASSING_)
    *note = where;
  return use;
}
HERE_ void no_more_in_use_(InUse_ *use) {
  if (!PASSING_)
    *use->note = use->before;
}
#define IN_USE_(name, where)                                                                                 \
  UNUSED_ __attribute__((cleanup(no_more_in_use_))) InUse_ name##_use_ = in_use_(&name##_in_use_, where)
RARE_ void in_use_here_(const char *where, const char *by, const char *name) {
  char what[400];
  snprintf(what, sizeof what,
           "C calls %s while %s is in use here, and %s changes it. Copy it first: let c = %s", by, name, by,
           name);
  mistake_(where, what);
}
HERE_ void not_in_use_(const char *where, const char *by, const char *name) {
  if (UNLIKELY_(where))
    in_use_here_(where, by, name);
}

// ---- passes: over all cores, or one after the other with -DONE_CORE. Which core takes which row never shows
#ifdef ONDA_PASSES
HERE_ int points_(const int *n, int k, const char *where) { // of a pass, all together
  int64_t all = 1;
  for (int i = 0; i < k; i++) {
    if (n[i] < 0)
      mistake_(where, "a pass cannot run over fewer than 0 points");
    if ((all *= n[i]) > INT32_MAX)
      mistake_(where, "a pass has at most 2147483647 points");
  }
  return (int)all;
}
#ifdef ONE_CORE
HERE_ void spread_(void (*row)(void *, size_t), void *with, int n) {
  for (int i = 0; i < n; i++)
    row(with, i);
}
#elif defined __APPLE__
#include <dispatch/dispatch.h>
HERE_ void spread_(void (*row)(void *, size_t), void *with, int n) {
  if (n > 0)
    dispatch_apply_f(n, dispatch_get_global_queue(QOS_CLASS_USER_INITIATED, 0), with, row);
}
#else
struct Rows_ { void (*row)(void *, size_t); void *with; int n, next; };
static _Thread_local bool on_a_core_; // a pass in a pass stays on its core
static __attribute__((unused)) void *some_rows_(void *p) {
  struct Rows_ *r = p;
  bool was = on_a_core_;
  on_a_core_ = true;
  for (int i; (i = __atomic_fetch_add(&r->next, 1, __ATOMIC_RELAXED)) < r->n;)
    r->row(r->with, i);
  on_a_core_ = was;
  return 0;
}
static __attribute__((unused)) void spread_(void (*row)(void *, size_t), void *with, int n) {
  struct Rows_ r = {row, with, n, 0};
  pthread_t other[63];
  int k = 0;
  long cores = on_a_core_ ? 1 : sysconf(_SC_NPROCESSORS_ONLN);
  while (k < cores - 1 && k < n - 1 && k < 63 && !pthread_create(&other[k], 0, some_rows_, &r))
    k++;
  some_rows_(&r);
  while (k)
    pthread_join(other[--k], 0);
}
#endif
HERE_ void on_cores_(void (*row)(void *, size_t), void *with, int n) {
  bool was = PASSING_;
  __atomic_store_n(&passing_, true, __ATOMIC_RELAXED);
  spread_(row, with, n);
  __atomic_store_n(&passing_, was, __ATOMIC_RELAXED);
}
#define MEETS_(T, name)                                                                                      \
  HERE_ void largest_##name(T *p, T x) {                                                                     \
    T old;                                                                                                   \
    __atomic_load(p, &old, __ATOMIC_RELAXED);                                                                \
    while (x > old && !__atomic_compare_exchange(p, &old, &x, true, __ATOMIC_RELAXED, __ATOMIC_RELAXED))     \
      ;                                                                                                      \
  }                                                                                                          \
  HERE_ void smallest_##name(T *p, T x) {                                                                    \
    T old;                                                                                                   \
    __atomic_load(p, &old, __ATOMIC_RELAXED);                                                                \
    while (x < old && !__atomic_compare_exchange(p, &old, &x, true, __ATOMIC_RELAXED, __ATOMIC_RELAXED))     \
      ;                                                                                                      \
  }
MEETS_(int, )
MEETS_(int64_t, long_)
MEETS_(uint8_t, byte_)
MEETS_(uint16_t, short_)
MEETS_(float, float_)
#undef MEETS_
HERE_ void sum_(int *p, int x) { __atomic_fetch_add((uint32_t *)p, (uint32_t)x, __ATOMIC_RELAXED); }
HERE_ void sum_long_(int64_t *p, int64_t x) {
  __atomic_fetch_add((uint64_t *)p, (uint64_t)x, __ATOMIC_RELAXED);
}
HERE_ void sum_byte_(uint8_t *p, uint8_t x) { __atomic_fetch_add(p, x, __ATOMIC_RELAXED); }
HERE_ void sum_short_(uint16_t *p, uint16_t x) { __atomic_fetch_add(p, x, __ATOMIC_RELAXED); }
#endif
