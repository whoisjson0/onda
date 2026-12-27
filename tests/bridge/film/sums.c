// sums.c: of the odd film: C that Metal takes as well and could understand differently. Each case
// is a question of its own; its number is in the answer.
#include "odd.h"
#include <limits.h>
#include <stdbool.h>
#include <stdlib.h>

enum { BELOW = (-2), ALSO_BELOW, ZERO };
enum Inverted { ALL_BITS = ~0, NEXT };
typedef enum { SMALLER = ZERO - 3, LARGER = 7 } Derived;
enum Shifted { TOP = 1 << 4, OVER = 1 << 31 };
typedef struct {
  enum Inverted kind;
  uint8_t byte;
  int16_t wide;
} Mixed;

typedef struct { // fields of a few bits
  unsigned low : 4, high : 7;
  int : 3, below : 5;
  uint8_t next;
} Bits;

// state: what is known only when the film runs
int one, five, minus;
unsigned mess;
long far_away;
unsigned long long seed;
float tenth, nine_tenths, less;
uint8_t bytes[3];
int16_t shorts[2];
Mixed mixed;
enum Shifted shifted;
Bits bits;
float behind;
static int count; // own.c has one as well

static const long primes[3] = {1000000007, 4294967311, -4294967311L};
static const uint8_t wrapped[2] = {(uint8_t)300, 255};
static const int8_t low[2] = {-128, '\xe9'};
static const unsigned long masks[] = {[1] = 0xffffffffffull, 1ul << 35};

static float tone(float x) { return x; }
static const float BASE[2] = {2};
typedef struct {
  int b;
} Row;
#include "each.h"

// Tables with small numbers in structs, of sizes that Apple's compiler reads wrongly
static const Rgb inks[] = {{1, 2, 3}, {4, 5, 6}, {7, 8, 9}, {10, 11, 12}, {13, 14, 15}};
typedef struct { // 8 bytes
  int k;
  struct {
    uint8_t r, g;
  } c;
  short z;
} Inner;
static const Inner inners[] = {{1, {10, 11}, 12}, {2, {30, 31}, 32}, {3, {40, 41}, 42}};
static const struct {
  Rgb of[4];
  bool on;
} one_box = {{{1, 2, 3}, {4, 5, 6}, {7, 8, 9}, {10, 11, 12}}, true};
static const Rgb squares[][2] = {[1] = {{1, 2, 3}, {.b = 77}}, {{4, 5, 6}, {7, 8, 9}}};
typedef union {
  int8_t all[3];
  bool first;
} Any;
static const Any anys[] = {{{-1, 2, -3}}, {{4, -5, 6}}, {{-7, 8, -9}}};
enum { N_INKS_HERE = COUNT(inks) };
static const int doubled[COUNT(inks)] = {2, 4, 6, 8, 10};

struct Pair {
  int a, b;
};
enum { SEED = 0x9e3779b9u };
enum Far { NEAR_BY = -1, FAR_OFF = 1ll << 40 };

void begin_sums(void) {
  hits[1] = 1;
  one = 1, five = 5, minus = -3;
  mess = 3123456789u;
  far_away = 1l << 40;
  seed = 0x9e3779b97f4a7c15ull;
  tenth = .1f, nine_tenths = .9f, less = -.5f;
  bytes[0] = 200, bytes[1] = 100, bytes[2] = 255;
  shorts[0] = -30000, shorts[1] = 32767;
  mixed = (Mixed){ALL_BITS, 250, -5};
  shifted = OVER;
  bits = (Bits){9, 100, -7, 201};
  behind = 12.5f;
  count = 11;
  own_begin();
  begin_rows();
}

#pragma clang diagnostic ignored "-Wabsolute-value"
#pragma clang diagnostic ignored "-Wbool-operation"

// Names of Metal's. probe.metal calls Metal's min, and that call must not come here.
static int min(int a, int b) { return a * 60 + b; }
static float max(float a, float b) { return a > b ? a + 50 : b; }
static float select(float a) { return a * 2; }

static uint8_t to_byte(int x) { return x; }
static _Bool to_bool(float x) { return x; }
static int to_int(float x) { return x; }
static short to_short(long x) { return x; }
static long to_long(int x) { return x * 3000000000; }
static unsigned to_unsigned(long x) { return x; }

static float whole_numbers(int question) { // long and unsigned
  switch (question) {
  case 0: return (mess * 2654435761ull) >> 32 & 1023;
  case 1: return five * 1000000007L % 1009;
  case 2: return (one * 1ull << 40) >> 38;
  case 3: return (1L << five * 8) > 0 ? 1 : 2;
  case 4: return 3000000000 * five / 1000000000;
  case 5: return five * 2147483648 / 1000000000;
  case 6: return (mess + 4000000000lu) / 1000000;
  case 7: return (mess + 4000000000u) / 1000000;
  case 8: return far_away * 3 / 1000000007 + (far_away >> 36);
  case 9: {
    unsigned long long x = seed;
    x ^= x >> 12, x ^= x << 25, x ^= x >> 27;
    return (x * 2685821657736338717ull) >> 50;
  }
  case 10: return minus < mess ? 1 : 2;           // as unsigned: false
  case 11: return minus < (long)mess ? 1 : 2;     // as long: true
  case 12: return (one ? minus : mess) > 0;       // unsigned
  case 13: return (one ? minus : 1l * mess) > 0;  // long
  case 14: return minus < sizeof(int) ? 1 : 2;    // as unsigned long
  case 15: return (far_away + mess) % 1000 + (int)far_away;
  case 16: return LONG_MAX / 1000000000000000 + ULONG_MAX % 1000;
  case 17: return -7 / five * 10 + -7 % five + (minus >> 1);
  }
  return 0;
}

static float small_types(int question) {
  uint8_t byte = bytes[0];
  int16_t wide = shorts[1];
  signed char tiny = 100;
  unsigned short pair = 65535;
  switch (question) {
  case 0: return bytes[0] + bytes[1];
  case 1: return ~bytes[1];
  case 2: return byte += bytes[1];
  case 3: return byte <<= 1;
  case 4: return (byte << 1) - (uint8_t)(byte << 1);
  case 5: return wide += 2;
  case 6: return (tiny *= 3) + ++pair;
  case 7: return byte -= 201, byte;
  case 8: return -bytes[2] + -shorts[0];
  case 9: return (bytes[0] - bytes[2]) / 2;
  case 10: return byte *= 1.2f;
  case 11: return byte /= .3f * 10;
  case 12: return (one ? byte : tiny) - 300 < 0;
  case 13: return to_byte(300) + to_byte(-1);
  case 14: return to_bool(.25f) + to_bool(0) * 10;
  case 15: return to_int(-2.75f) + to_int(9.99f);
  case 16: return to_short(far_away + 40000);
  case 17: return to_long(five) / 1000000;
  case 18: return to_unsigned(far_away - 1) / 1000000;
  case 19: return wrapped[0] + low[0] + low[1];
  case 20:
    return primes[one] % 1000 + primes[2] / 1000000 + masks[1] / 1000000 + (masks[2] >> 30);
  case 21: return 'a' + '\x41' * 2 + "abc"[one] - '\n';
  case 22: return (char)(byte + 60) + (int8_t)bytes[0];
  case 23: return pair--, pair * 10;
  }
  return 0;
}

static float comparisons(int question) {
  const float tiny_step = .3f;
  switch (question) {
  case 0: return tenth > .1;
  case 1: return tenth <= .1;
  case 2: return .1 < tenth;
  case 3: return nine_tenths >= .9;
  case 4: return .9 > nine_tenths;
  case 5: return -tenth < -.1;
  case 6: return -nine_tenths <= (-.9);
  case 7: return tenth < .5 && tenth != .5 && less == -.5;
  case 8: return tenth == .1f;
  case 9: return (tenth > .1) + (tiny_step > .3) * 2 + (tiny_step < .3) * 4;
  case 10: return tenth < 1e10 && tenth > 1e-3;
  }
  return 0;
}

static float truths_and_casts(int question) { // a < b is an int in C and a bool in Metal
  int two = 2, a, chain[3] = {[1] = -7};
  uint8_t b;
  bool lit = 256;
  char word[] = "sum", letter = '\xff';
  union {
    float number;
    uint32_t bits;
    uint8_t parts[4];
  } raw = {.number = less};
  switch (question) {
  case 0: return ~(one < five) + -(one < five) * 10 + ((one < five) << 3);
  case 1: return (one < five) + (one < five) + !minus + !!five * 4;
  case 2: return ((one < five) == two) + ((one < two) + 1 == two) * 10;
  case 3: return (one < five) / 2 + (one < five) / 2.f;
  case 4: return (minus ? one < five : two) + lit * 4 + (_Bool)bytes[0] + (bool).25f;
  case 5: return a = b = five * 60, a;
  case 6: return letter < 0 ? letter == bytes[2] ? 1 : 2 : 3;
  case 7: return (int)(far_away + 7) + (unsigned)minus / 1000000 + (int)(mess >> 1) / 1000000;
  case 8: return (long)(less * 1e12f) / 1000000000 + (unsigned long)(nine_tenths * 1e13f) % 1000;
  case 9: return (far_away + 1) * 1.f / 1000000 + (float)(seed >> 3) / 1e15f;
  case 10: return bytes[0] << 24 >> 26;
  case 11: return raw.bits >> 20;
  case 12: return raw.parts[3] * 1000 + raw.parts[2];
  case 13: return (one ? minus : .5f) + (five & 4 && less ? 10 : 20);
  case 14: return -7 % 3 * 10 + chain[1] / 2 + (chain[1] >> 1) + chain[2];
  case 15: return sizeof word * 100 + word[1] - word[3];
  case 16: return round(less * 5) * 100 + rint(less * 5) * 10 + (int)(less * 5);
  case 17: return fmod(minus, 2) * 10 + fabs(minus) + ceil(less) + floor(less) * 100;
  case 18: return mess > minus ? 1 : 2;
  case 19: return bytes[0] - 201u > 5 ? 1 : 2;
  case 20: return (uint8_t)(bytes[0] - 201) + (int8_t)(bytes[0] + bytes[1]) * 1000;
  case 21: return 0x7fffffff / 1000000 + 0xffffffff / 1000000 + 4294967295 / 1000000 + 017 + '\101';
  }
  return 0;
}

// What divides is 0 for some strokes, and then not used. Metal's compiler loses the test when the
// divisor was chosen between 0 and something, and the chip divides anyway (write_division).
static int wrap(int i, int n) { return n ? ((i % n) + n) % n : i; }
static int only_if(int i, int n) {
  if (n == 0)
    return i;
  return i / n;
}
static float divisions(int question, float at) { // half of the strokes have at < 0
  int many = at > 0 ? fmaxf(1, at * 9 + 3) : 0, i = at * 1000, back = at > 0 ? -many : 0;
  unsigned whole = many;
  long wide = 0;
  const int three = 3, seven = 2 * three + 1;
  int n = 0;
  if (at > 0)
    n = fmaxf(1, at * 5 + .5f);
  if (at > 0)
    wide = fmaxf(1, at * 5 + .5f);
  switch (question) {
  case 0: return wrap(i, many);
  case 1: return only_if(i, many);
  case 2: return n ? i % n : i;
  case 3: return whole ? (unsigned)i % whole : 7;
  case 4: return wide ? i * 5000000000 % wide : 7;
  case 5: return n != 0 && i % n == 0 ? 3 : n;
  case 6: {
    int left = i;
    if (many)
      left /= many;
    if (n)
      left %= n;
    return left + 1000 * (n == 0);
  }
  case 7: return back ? i / back * 100 + i % back : i;
  case 8: return wrap(i, seven) + i / three * 10;
  case 9: return many ? -i / -(many + 1) + i % (int)(many * 1.f) : 5;
  case 10: return (n ? 1 / (float)n : 1) + (at > 0 ? 100 / (at + 1) : 2);
  }
  return 0;
}

static float maths(int question, float x) { // x: -2..2. Small numbers are made large to be seen
  int e = 0;
  float whole = 0, small = x * 1e-5f, part;
  switch (question) {
  case 0: return ilogbf(x) + logbf(x * 1000) * 100 + ilogbf(1e-41f) + ilogbf(-8) + ilogb(.3);
  case 1: return ldexpf(x, 12) + scalbnf(x, -3) + scalblnf(x, 5) + ldexpf(ldexpf(x, -140), 140);
  case 2: return frexpf(x * 100, &e) + e * 10;
  case 3: return part = modff(x * 7, &whole), part + whole * 10;
  case 4: return log1pf(small) * 1e5f + log1pf(fabsf(x));
  case 5: return expm1f(small) * 1e5f + expm1f(x);
  case 6: return erff(x) + erfcf(x) * 10 + erff(small) * 1e5f;
  case 7: return erfcf(fabsf(x) + 1) * expf((fabsf(x) + 1) * (fabsf(x) + 1));
  case 8: return asinhf(small) * 1e5f + asinhf(x) + acoshf(1 + fabsf(x));
  case 9: return atanhf(small) * 1e5f + atanhf(x / 4.5f);
  case 10: return sinhf(small) * 1e5f + sinhf(x) + coshf(x);
  case 11: return tanhf(x * 30) + tanhf(small) * 1e5f + tanhf(x);
  case 12: return fmodf(x * 1e9f, .7f) + fmodf(x, -.3f) * 10 + fmodf(x, 100) * 100;
  case 13: return remainderf(x * 1e9f, .7f) + remainderf(x, .3f) * 10 + remainderf(x, 100) * 100;
  case 14: return lroundf(x * 1e10f) % 1000 + lrintf(x) * 1000 + llroundf(-2.5f) + llrintf(2.5f);
  case 15: return (nextafterf(x, 9) - x) * 1e6f + (nextafterf(x, -9) < x) + (nextafterf(0, 1) > 0);
  case 16: return fdimf(x, 1) + rintf(x) * 10 + nearbyintf(x * 3) * 100 + truncf(x) * 1000;
  case 17: return fmaf(x, x, 1) + cbrtf(x) + copysignf(3, x) * 10 + hypotf(x, 2) + exp2f(x);
  case 18: return log2f(fabsf(x) + 1) + log10f(fabsf(x) + 1) * 10 + powf(fabsf(x), 1.5f);
  }
  return 0;
}

static int three_of(int x) { return x * 3; }
static float ends_and_scopes(int question, float x) {
  int list[9] = {7, 8, 9, 1, 2, 3, 4, 5, 6}, i = five + 3, n = one + 1;
  struct Pair outer = {1, 2};
  switch (question) {
  case 0: return list[i /= n]; // the right side ends at the ]
  case 1: // and at the :
    x = one ? i /= n : 3;
    return x + (one ? i %= n + 1 : 3) * 10;
  case 2: {
    struct Pair { // hides the other
      int b, a;
    } inner = {3, 4};
    struct Pair copy = inner;
    return copy.a * 10 + outer.a;
  }
  case 3: {
    struct Pair again = outer;
    enum Far far = FAR_OFF + three_of(1);
    return again.a * 10 + again.b + (SEED > 5) * 100 + (NEAR_BY - 2 < 0) * 1000 +
           (far >> 38) * 10000;
  }
  case 4: return look(1) + open_box((Boxed){{4}, 5}) * 10;
  case 5: { // in a float or exact a double may stay, and a number that is compared
    int whole = 1e6, three = 3., down = floor(x), cut = (int)2.7 + (int)(.29);
    Mixed mix = {.byte = 7., .wide = 3.};
    float kept = x * .5 + .25;
    int compared = (x < .3) + ((int)floorf(.29) < x) + (fabs(x) > (float).7);
    return whole / 1000 + three + down + cut + compared + kept + mix.byte + mix.wide;
  }
  case 6: { // pointers of every kind, and the same numbers by another name
    const float *from = BASE, *end = from + COUNT(BASE);
    float sum = 0;
    for (const float *p = from; p < end; p++)
      sum += *p + 1;
    const signed char *small = low;
    const unsigned char *bits8 = wrapped;
    return sum * 100 + small[0] + bits8[1];
  }
  case 7: return own_names(0, x);
  case 8: return own_names(1, x);
  case 9: return own_names(2, x);
  case 10: return 0x1p-3f * 100 + 0x1.8p+2 * 1000 + 1e-3f * 2e+4f + 0X1P+1F * 10000;
  }
  return 0;
}

typedef struct {
  const char *name; // the chip may ask whether there is one
  int k;
} Named;
static const Named named[] = {{"a" "b", 1}, {NULL, 2}, {.k = 3, .name = "c"}, {0, 4}};

static int blue_of(const Rgb *p, int i) { return p[i].b; }
static float small_tables(int question, int i) { // i: Metal must not know the entry
  static const Rgb inks_too[] = {{21, 22, 23}, {24, 25, 26}, {27, 28, 29}}, single = {5, 6, 7};
  switch (question) {
  case 0: return inks[i % N_INKS_HERE].b;
  case 1: return inks[i % 5].r + inks[(i + 1) % 5].g * 100 + doubled[i % 5] * 10000;
  case 2: return inners[i % 3].c.g + inners[i % 3].z * 100;
  case 3: return one_box.of[i & 3].b + one_box.on * 100;
  case 4: return squares[i % 3][i & 1].b;
  case 5: return anys[i % 3].all[2];
  case 6: return inks_too[i % COUNT(inks_too)].b + single.g * 100;
  case 7: {
    static const struct {
      short k;
      char name[3];
    } inks_too[] = {{1, "ab"}, {2, "cd"}, {3, "ef"}}; // hides the other
    return inks_too[i % 3].name[1] + inks_too[i % 3].k * 1000;
  }
  case 8: return blue_of(inks + i % 2, i % 3);
  case 9: return shared_inks[i % 3].b;
  case 10: return own_state(3) + COUNT(squares) * 1000 + sizeof inks * 10000;
  case 11: {
    Rgb copy = inks[i % 5];
    const Rgb *from = &inks[i % 4], here[] = {{31, 32, 33}, {34, 35, 36}, {37, 38, 39}};
    return copy.g + from[1].g * 100 + here[i % 3].b * 10000;
  }
  case 12: {
    const Named *one_of_them = &named[i % 4];
    return one_of_them->k + (one_of_them->name ? 10 : 20) + (named[i % 4].name != 0) * 100;
  }
  default: return rows_by_name(question - 13, i);
  }
  return 0;
}

static float the_rest(int question) {
  int x = BELOW, changed = abs(five - 9);
  enum Inverted now = minus + 2;
  Derived derived = minus;
  enum { HERE = ZERO - 9, THERE } here = minus;
  switch (question) {
  case 0: return abs(less * 3); // 1, not 1.5
  case 1: return abs(less) * 100 + changed;
  case 2: return abs(tenth - 9.75f) < 10;
  case 3: return now < 0 ? 5 : 7;
  case 4: return derived < 0 ? 5 : 7;
  case 5: return here < HERE ? 5 : here < 0 ? 6 : 7;
  case 6: return mixed.kind >= 0 ? 1 : mixed.byte + mixed.wide;
  case 7: return shifted < 0 ? 1 : 2;
  case 8: return x + ALSO_BELOW + NEXT + LARGER + TOP + THERE;
  case 9: return (enum Inverted)minus < 0;
  case 10: return min(3, 2) + max(1, 2) + select(4);
  case 11: {
    float half_ = 2;
    {
      float half = 1, half__ = 5;
      return half * 10 + half_ + half__ * 100;
    }
  }
  case 12:
    return sizeof(Mixed) * 100 + sizeof primes + sizeof *shorts + sizeof(long) + sizeof "abc";
  case 16: return count * 1000 + own_state(0);
  case 17: return own_state(1);
  case 18: return own_state(2);
  case 14: return bits.low + bits.high * 20 + bits.below * 3000 + bits.next / 300.f;
  case 15: return bits.low - 10 < 0 ? behind : 0;
  case 13: return sizeof(far_away) + sizeof bytes[0] + sizeof(mixed.kind) + COUNT(masks);
  }
  return 0;
}

V paint_sums(const Frame *f, Spot *s) {
  int question = s->id % 30, group = s->id / 30 % 9;
  float answer = group == 0   ? whole_numbers(question)
                 : group == 1 ? small_types(question)
                 : group == 2 ? comparisons(question)
                 : group == 3 ? truths_and_casts(question)
                 : group == 4 ? divisions(question, s->local.x)
                 : group == 5 ? maths(question, s->local.x)
                 : group == 6 ? ends_and_scopes(question, s->local.x)
                 : group == 7 ? the_rest(question)
                              : small_tables(question, s->id / 270);
  return v3(answer, question, group);
}
