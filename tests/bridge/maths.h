// maths.h: every maths function of engine/chip.metal, as a question that C and the graphics chip
// can both be asked. C on one side, Metal on the other (maths.m).
//
// EXACT: made of the bits of a float, so that numbers below 2^-126 come out right too.
#define ALL_MATHS(ONE, TWO, EXACT) \
  ONE(sinf) ONE(cosf) ONE(tanf) ONE(asinf) ONE(acosf) ONE(atanf) \
  ONE(sinhf) ONE(coshf) ONE(tanhf) ONE(asinhf) ONE(acoshf) ONE(atanhf) \
  ONE(expf) ONE(exp2f) ONE(expm1f) ONE(logf) ONE(log2f) ONE(log10f) ONE(log1pf) \
  ONE(sqrtf) ONE(cbrtf) ONE(erff) ONE(erfcf) ONE(fabsf) \
  ONE(floorf) ONE(ceilf) ONE(roundf) ONE(truncf) ONE(rintf) ONE(nearbyintf) \
  ONE(lroundf) ONE(lrintf) ONE(llroundf) ONE(llrintf) \
  ONE(to_int) ONE(to_uint) ONE(to_char) \
  TWO(atan2f) TWO(hypotf) TWO(hypot) TWO(powf) TWO(whole_power) \
  TWO(copysignf) TWO(fdimf) TWO(fminf) TWO(fmaxf) TWO(fma_of) \
  EXACT(fmodf) EXACT(remainderf) EXACT(nextafterf) \
  EXACT(ldexp_by) EXACT(scalbn_by) EXACT(scalbln_by) EXACT(logb_of) EXACT(ilogb_of) \
  EXACT(part_of) EXACT(power_of) EXACT(rest_of) EXACT(whole_of)

// What is no function of one or two floats, or gives something else than a float.
static inline float to_int(float x) { return (float)(int)x; }
static inline float to_uint(float x) { return (float)(unsigned)x; }
static inline float to_char(float x) { return (float)(unsigned char)x; }
static inline float fma_of(float x, float y) { return fmaf(x, y, -x); }
static inline float whole_power(float x, float y) { // (int)powf(10, 2) is 100
  float p = y >= 1 && y <= 9 && y == floorf(y) ? powf(x, y) : 0;
  return fabsf(p) < 16777216 ? (float)(int)p : 0;
}
static inline float ldexp_by(float x, float y) { return ldexpf(x, (int)y); }
static inline float scalbn_by(float x, float y) { return scalbnf(x, (int)y); }
static inline float scalbln_by(float x, float y) { return scalblnf(x, (long)y); }
static inline float logb_of(float x, float y) { return logbf(x); }
static inline float ilogb_of(float x, float y) { return (float)ilogbf(x); }
static inline float part_of(float x, float y) {
  int e;
  return frexpf(x, &e);
}
static inline float power_of(float x, float y) {
  int e;
  frexpf(x, &e);
  return (float)e;
}
static inline float rest_of(float x, float y) {
  float whole;
  return modff(x, &whole);
}
static inline float whole_of(float x, float y) {
  float whole;
  modff(x, &whole);
  return whole;
}

#define NUMBER_ONE(name) IS_##name,
enum { ALL_MATHS(NUMBER_ONE, NUMBER_ONE, NUMBER_ONE) MATHS };

static inline float maths(int what, float x, float y) {
#define ASK_ONE(name)                                                                              \
  case IS_##name:                                                                                  \
    return name(x);
#define ASK_TWO(name)                                                                              \
  case IS_##name:                                                                                  \
    return name(x, y);
  switch (what) { ALL_MATHS(ASK_ONE, ASK_TWO, ASK_TWO) }
  return 0;
}
