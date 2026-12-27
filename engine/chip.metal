// chip.metal: the passes of one frame on the graphics chip.
//
// Only what touches memory in another way than in C is written here. How things look is written
// once, in C: at the two pragmas the bridge (cli/bridge.c) puts the types and functions that are
// named here and not declared, out of the engine and the film. What is declared here replaces C's.
// ONDA_EARLY (film.early), ONDA_KINDS (there is a film.ground.kind), ONDA_VEILS (a material has
// FADES), ONDA_FLAGS (all flags that a triangle of the film can have), ONDA_INKS and NEAR_PLANE are
// defined by chip.c.
#include <metal_stdlib>
using namespace metal;

// ---- C's names for the maths functions ------------------------------------------
// The chip's quick sin and cos are neither exact enough nor made for large angles (a stroke's
// place along a mile of land, a hash), its exact ones too slow, even behind a test. So: whole
// turns are taken off, 2048 at a time and then half ones, each in two parts so that nothing is
// lost, and a polynomial does the rest. Good to 1e10; from 1e12 on only between -1 and 1.
static inline float half_turns_off(float x, thread float *turns) {
  float far = rint(x * 7.77123746e-5f), r = fma(-far, 12867.9639f, x);
  *turns = rint(fma(-far, -3.58083693e-4f, r) * .318309886f);
  r = fma(-*turns, 3.140625f, r);
  return fma(-*turns, 9.67653589793e-4f, fma(-far, -3.58083693e-4f, r));
}
static inline float turned(float x, float turns) { // an odd number of half turns changes the sign
  return as_type<float>(as_type<uint>(x) ^ (uint(int(turns)) << 31));
}
static inline float sinf(float x) {
  float turns, r = half_turns_off(x, &turns), q = r * r;
  float p = fma(fma(-2.3889859e-8f, q, 2.7525562e-6f), q, -1.9840874e-4f);
  p = fma(fma(p, q, 8.3333310e-3f), q, -.16666667f);
  return clamp(turned(fma(r * q, p, r), turns), -1.f, 1.f);
}
static inline float cosf(float x) {
  float turns, r = half_turns_off(x, &turns), q = r * r;
  float p = fma(fma(-2.6051615e-7f, q, 2.4760495e-5f), q, -1.3888378e-3f);
  p = fma(fma(p, q, 4.1666638e-2f), q, -.5f);
  return clamp(turned(fma(q, p, 1.f), turns), -1.f, 1.f);
}
static inline float tanf(float x) { return precise::tan(x); }
static inline float asinf(float x) { return asin(x); }
static inline float acosf(float x) { return acos(x); }
static inline float atanf(float x) { return atan(x); }
static inline float atan2f(float y, float x) { // the quick one does not know zeros and their signs
  float a = x == 0 && y == 0 ? 0 : atan2(fabs(y), fabs(x));
  a = as_type<int>(x) < 0 ? 3.14159265f - a : a;
  return as_type<float>(as_type<int>(a) | (as_type<int>(y) & (1 << 31)));
}
static inline float sqrtf(float x) { return sqrt(x); }
static inline float hypotf(float x, float y) { // their squares must be neither 0 nor endless
  float most = max(fabs(x), fabs(y));
  bool big = most > 1e18f, small = most < 1e-18f;
  return length(float2(x, y) * (big ? 1e-20f : small ? 1e20f : 1)) *
         (big ? 1e20f : small ? 1e-20f : 1);
}
static inline float powf(float x, float y) {
  int n = int(y);
  if (y != n || n < 1 || n > 9)
    return pow(x, y);
  float two = x * x, four = two * two; // so that (int)powf(10, 3) is 1000, as in C
  return (n & 1 ? x : 1) * (n & 2 ? two : 1) * (n & 4 ? four : 1) * (n & 8 ? four * four : 1);
}
static inline float expf(float x) { return exp(x); }
static inline float exp2f(float x) { return exp2(x); }
static inline float logf(float x) { return log(x); }
static inline float log2f(float x) { return log2(x); }
static inline float log10f(float x) { return log10(x); }

static inline float fabsf(float x) { return fabs(x); }
static inline float fminf(float a, float b) { return fmin(a, b); }
static inline float fmaxf(float a, float b) { return fmax(a, b); }

static inline float floorf(float x) { return floor(x); }
static inline float ceilf(float x) { return ceil(x); }
static inline float roundf(float x) { return round(x); }
static inline float truncf(float x) { return trunc(x); }
static inline float rintf(float x) { return rint(x); }
static inline float nearbyintf(float x) { return rint(x); }
static inline long lroundf(float x) { return long(round(x)); }
static inline long lrintf(float x) { return long(rint(x)); }
static inline long llroundf(float x) { return lroundf(x); }
static inline long llrintf(float x) { return lrintf(x); }

static inline float copysignf(float a, float b) { return copysign(a, b); }
static inline float fdimf(float a, float b) { return fdim(a, b); }
static inline float fmaf(float a, float b, float c) { return fma(a, b, c); }
static inline float cbrtf(float x) { return copysign(pow(fabs(x), 1 / 3.f), x); }
// The quick ones are wrong for small numbers, and tanh is 0 from 44 on.
static inline float sinhf(float x) { return precise::sinh(x); }
static inline float coshf(float x) { return precise::cosh(x); }
static inline float tanhf(float x) { return precise::tanh(x); }
static inline float asinhf(float x) { return precise::asinh(x); }
static inline float acoshf(float x) { return precise::acosh(x); }
static inline float atanhf(float x) { return precise::atanh(x); }
static inline float hypot(float x, float y) { return hypotf(x, y); }

// The chip takes numbers below 2^-126 for 0, so what takes a float apart or makes one works on its
// bits. No fast maths here: that would cancel the very steps that keep the last digits.
static inline int ilogbf(float x) {
  int bits = as_type<int>(x) & 0x7fffffff, e = bits >> 23;
  if (e == 255)
    return 0x7fffffff;
  return e ? e - 127 : bits ? -118 - int(clz(uint(bits))) : -0x7fffffff - 1;
}
static inline float ldexpf(float x, int n) {
  int bits = as_type<int>(x), sign = bits & (1 << 31), e = ilogbf(x), part = bits & 0x7fffff;
  if (e == 0x7fffffff || (bits & 0x7fffffff) == 0)
    return x;
  part = e < -126 ? part << (-126 - e) : part | 0x800000; // 24 digits
  int to = e + clamp(n, -400, 400);
  if (to > 127)
    return as_type<float>(sign | 0x7f800000);
  if (to >= -126)
    return as_type<float>(sign | ((to + 126) << 23) + part);
  int off = min(-126 - to, 25), half_way = 1 << (off - 1), rest = part & ((1 << off) - 1);
  part >>= off;
  part += rest > half_way || (rest == half_way && part & 1);
  return as_type<float>(sign | part);
}
static inline float scalbnf(float x, int n) { return ldexpf(x, n); }
static inline float scalblnf(float x, long n) { return ldexpf(x, int(clamp(n, -400l, 400l))); }
static inline float logbf(float x) {
  int e = ilogbf(x);
  return e == 0x7fffffff ? fabs(x) : e < -200 ? -INFINITY : float(e);
}
static inline float frexpf(float x, thread int *e) {
  int at = ilogbf(x);
  *e = at == 0x7fffffff || at < -200 ? 0 : at + 1;
  return ldexpf(x, -*e);
}
static inline float modff(float x, thread float *whole) {
#pragma METAL fp math_mode(safe)
  *whole = trunc(x);
  return isinf(x) ? copysign(0.f, x) : *whole == 0 ? x : copysign(x - *whole, x);
}
static inline float nextafterf(float x, float to) {
  int bits = as_type<int>(x), up = as_type<int>(to), zero = (bits & 0x7fffffff) == 0;
  int from = bits < 0 ? -(bits & 0x7fffffff) : bits, goal = up < 0 ? -(up & 0x7fffffff) : up;
  if (from == goal)
    return to;
  if (zero)
    return as_type<float>((goal < 0 ? 1 << 31 : 0) | 1);
  return as_type<float>((goal > from) == (from > 0) ? bits + 1 : bits - 1);
}
static inline float fmodf(float a, float b) { // exact, as in C
#pragma METAL fp math_mode(safe)
  int bits = as_type<int>(a) & 0x7fffffff, by = as_type<int>(b) & 0x7fffffff;
  if (bits < by)
    return a;
  float x = fabs(a), y = fabs(b);
  if (by > 0x0d000000 && x / y < 4194304) { // x / y can be rounded up to the next whole number
    float r = fma(-trunc(x / y), y, x);
    return copysign(r < 0 ? r + y : r >= y ? r - y : r, a);
  }
  if (by == 0 || bits >= 0x7f800000)
    return NAN;
  int e = ilogbf(x), least = ilogbf(y); // too many whole numbers for one step: 8 bits in each
  uint part = uint(ldexpf(x, 23 - e)), whole = max(uint(ldexpf(y, 23 - least)), 1u);
  for (part %= whole; e > least; e -= 8)
    part = (part << min(e - least, 8)) % whole;
  return copysign(ldexpf(float(part), least - 23), a);
}
static inline float remainderf(float a, float b) {
#pragma METAL fp math_mode(safe)
  float y = fabs(b), r = fmodf(fabs(a), ldexpf(y, 1));
  int small = as_type<int>(y) < 0x0d000000 ? 60 : 0;
  r = ldexpf(r, small), y = ldexpf(y, small);
  if (r > .5f * y) {
    r -= y;
    r -= r >= .5f * y ? y : 0;
  }
  return as_type<float>(as_type<int>(ldexpf(r, -small)) ^ (as_type<int>(a) & (1 << 31)));
}
static inline float log1pf(float x) { // the log of 1 + x rounded, and what rounding took away
#pragma METAL fp math_mode(safe)
  float u = 1 + x;
  if (fabs(x) < 1e-8f)
    return x;
  return isinf(u) || u <= 0 ? precise::log(u) : precise::log(u) + (x - (u - 1)) / u;
}
static inline float expm1f(float x) {
#pragma METAL fp math_mode(safe)
  if (fabs(x) > .5f)
    return precise::exp(x) - 1;
  if (fabs(x) < 1e-8f)
    return x;
  float p = fma(fma(fma(x, 1 / 5040.f, 1 / 720.f), x, 1 / 120.f), x, 1 / 24.f);
  return fma(fma(fma(p, x, 1 / 6.f), x, .5f), x * x, x);
}
static inline float erfcf(float x) { // Numerical Recipes, chapter 6.2
#pragma METAL fp math_mode(safe)
  float z = min(fabs(x), 11.f), t = 1 / (1 + .5f * z), s = z * z;
  float p = fma(t, .17087277f, -.82215223f);
  p = fma(fma(fma(fma(p, t, 1.48851587f), t, -1.13520398f), t, .27886807f), t, -.18628806f);
  p = fma(fma(fma(fma(p, t, .09678418f), t, .37409196f), t, 1.00002368f), t, -1.26551223f);
  float r = t * precise::exp(-s) * precise::exp(p - fma(z, z, -s));
  return x < 0 ? 2 - r : r;
}
static inline float erff(float x) {
#pragma METAL fp math_mode(safe)
  if (fabs(x) > .9f)
    return copysign(1 - erfcf(fabs(x)), x);
  float s = x * x, p = fma(fma(-5.96761703e-4f, s, 4.99119423e-3f), s, -2.67681349e-2f);
  p = fma(fma(fma(p, s, 1.12819925e-1f), s, -3.76125336e-1f), s, 1.28379166e-1f);
  return fma(p, x, x);
}

#pragma onda types

// ---- what a pass gets -----------------------------------------------------------
// Which triangle is seen: its material and its number + 1 in one, 0 where there is none.
static inline int seen_mat(uint s) { return s >> 24; }
static inline uint seen_number(uint s) { return s & 0xffffff; }

struct ShadowMap { // C's, with an image instead of a list of points
  int size;
  float half_;
  V sun, right, up, centre;
  texture2d<float> depth;
};

struct Screen {
  int w, h;
  float unit;
};

// The layer of triangle k of the chip's list.
static inline int layer_at(constant ChipFrame &c, uint k) {
  return c.layers ? c.layers[k < uint(c.still_tris) ? k : k - c.first_new + c.still_tris] : 0;
}
static inline float power_of(int layers) { // lifted(), from 0 down to 4 layers and up to 2
  return as_type<float>((127 + LAYER_BITS * layers) << 23);
}

struct FilmFacts { // the parts of `film` that pulled functions ask for
  static constexpr constant int early = ONDA_EARLY;
  int powder_ink;
  struct {
    float bed;
  } path;
};

struct Images {
  texture2d<uint> seen;
  texture2d<float> depth; // NEAR_PLANE / distance, times lifted(layer - top layer); 0: nothing there
  texture2d<float> still, moving;
};

#define FRAME constant ChipFrame &c [[buffer(0)]], constant FilmState &state [[buffer(1)]]
#define IMAGES                                                                                     \
  texture2d<uint> seen_image [[texture(0)]], texture2d<float> depth_image [[texture(1)]],          \
      texture2d<float> still_image [[texture(2)]], texture2d<float> moving_image [[texture(3)]]
#define ALL_IMAGES                                                                                 \
  Images { seen_image, depth_image, still_image, moving_image }

// ---- the functions, C's and the few that replace C's ----------------------------
struct Code {
  constant FilmState &state;
  constant Material *materials;
  constant Lie *lies;
  int n_lies;
  Screen canvas;
  FilmFacts film;
  Haze haze_range;
  ShadowMap still, moving;
  int still_ready;
  Images images;
  constant ChipFrame &chip;
  constant int8_t *grain_fine, *grain_mid, *grain_wide;
  float last_slope = .5f;
  device atomic_uint *mistakes = 0; // where C is told of a wrong kind of ground
  uint place = 0;                   // the pixel or mark being drawn: the first in C's order counts

  static ShadowMap map_at(constant ShadowPlace &p, texture2d<float> points) {
    return {p.size, p.half_, p.sun, p.right, p.up, p.centre, points};
  }
  Code(constant ChipFrame &c, constant FilmState &s, Images i)
      : state(s), materials(c.materials), lies(c.lies), n_lies(c.n_lies),
        canvas{c.w, c.h, c.unit},
        film{c.powder_ink, {c.path_bed}}, haze_range(c.haze), still(map_at(c.still, i.still)),
        moving(map_at(c.moving, i.moving)), still_ready(c.still_ready), images(i), chip(c),
        grain_fine(c.grain_fine), grain_mid(c.grain_mid), grain_wide(c.grain_wide) {}

  float path_x(float z) { return film_path_x(z); }
  float path_y(float z) { return film_path_y(z); }
  // C's, but with every step rounded as written: a stroke's place is this times how far along the
  // path it lies, so that the last digit moves strokes.
  V path_dir(float z) {
#pragma METAL fp math_mode(safe)
    return norm(v3((path_x(z + 4) - path_x(z - 4)) / 8, (path_y(z + 4) - path_y(z - 4)) / 8, 1));
  }
  // What both/*.onda ask of C: the film's ground, and what the picture shows.
  bool has_kinds() { return ONDA_KINDS; }
  bool has_lie(int kind) { return !lies || kind < n_lies; }
  Lie lie_of(int kind) {
    Lie none = {};
    return lies ? lies[kind] : none;
  }
  // What belongs to a flag that nothing in the film has is not compiled: that makes room for more
  // threads at once.
  int flags_of(constant Tri *t) { return (materials[t->mat].flags | t->bits) & ONDA_FLAGS; }
  int wrong_kind(constant Frame *, int mistake) {
    if (mistakes)
      atomic_fetch_min_explicit(&mistakes[mistake], place, memory_order_relaxed);
    return 0;
  }
  float near_at(int x, int y) { return images.depth.read(uint2(x, y)).x * chip.near_unit; }
  // The same as if the highest layer were 0, which is as good to compare two pixels
  float near_from_top(int x, int y) { return images.depth.read(uint2(x, y)).x * (1 / NEAR_PLANE); }
  float own_of(uint number) { return power_of(-layer_at(chip, number - 1)); } // takes the layer out
  uint seen_there(int x, int y) { return images.seen.read(uint2(x, y)).x; }
  Seen seen_at(int x, int y) {
    uint s = seen_there(x, y);
    return {(int)seen_number(s), seen_mat(s)};
  }

  int covered(thread const ShadowMap *m, V p, float bias, float step) {
    float x, y, d;
    project(m, p, &x, &y, &d);
    return x > 1 && y > 1 && x < m->size - 1 && y < m->size - 1 &&
           m->depth.read(uint2(x, y)).x > d + bias + step;
  }

  float outline(constant Frame *f, int x, int y, uint here, float near) { // near: from the top
    int r = (int)(2.4f * canvas.unit), mat = seen_mat(here);
    constant Material *m = &materials[mat];
    if (m->flags & NOEDGE)
      return 1;
    float behind = near * (mat == GROUND ? .80f : .94f);
    int left = max(x - r, 0), right = min(x + r, canvas.w - 1), above = max(y - r, 0),
        below = min(y + r, canvas.h - 1);
    // all four are read at once: that is quicker than to stop at the first that decides
    uint4 other = {seen_there(left, y), seen_there(right, y), seen_there(x, above),
                   seen_there(x, below)};
    float4 there = {near_from_top(left, y), near_from_top(right, y), near_from_top(x, above),
                    near_from_top(x, below)};
    if (any(other >> 24 != uint(mat)) || any(there < behind))
      return m->outline;
    if (mat == GROUND || m->flags & NOCREASE || all(other == here))
      return 1;
    bool crease = false;
    V n = f->scene->tris[seen_number(here) - 1].n[0];
    for (int k = 0; k < 4; k++)
      crease |= dot(n, f->scene->tris[seen_number(other[k]) - 1].n[0]) < .7f;
    return crease ? .90f : 1;
  }

  // The chip's own depth loses digits on a triangle that reaches far out of the picture; there C
  // counts from the farthest corner. So the place is where the ray meets the triangle's plane, if
  // the triangle is wide enough to have an exact one.
  float depth_of(constant Tri &t, V from, V ray, float away) {
    V a = sub(t.p[1], t.p[0]), b = sub(t.p[2], t.p[0]), n = cross(a, b);
    float aa = dot(a, a), bb = dot(b, b);
    if (aa + bb < 64 * away * away || dot(n, n) < .01f * aa * bb)
      return away;
    float there = dot(n, sub(t.p[0], from)) / dot(n, ray);
    return fabs(there - away) < .01f * away ? there : away;
  }

  // What draw_surfaces() does for one pixel.
  V surface_or_sky(constant Frame *f, int x, int y) {
    int X, Y;
    look_aside(f, x, y, &X, &Y);
    uint here = seen_there(X, Y);
    float scale = 1; // takes the layer out of the distance. Asked further down it cost 3% of all surfaces
    if (chip.layers && here)
      scale = power_of(layer_at(chip, seen_number(here) - 1) - chip.top_layer);
    constant Cam &cam = f->cam;
    V ray = ray_to(&cam, X, Y);
    if (!here)
      return sky(f, x, y, norm(ray));
    if (!film.early) // the depth was taken in the middle of the pixel
      ray = add(ray, mul(sub(cam.R, cam.U), .5f / cam.f));
    float near = near_from_top(X, Y), away = scale / near;
    float edge = outline(f, X, Y, here, near); // first, while there is little else to remember
    if (!film.early)
      away = depth_of(f->scene->tris[seen_number(here) - 1], cam.o, ray, away);
    return mul(surface(f, seen_number(here), mad(cam.o, ray, away), away), edge);
  }

  // What draw_veil() does for one pixel; at: its middle, near: as in canvas.near.
  V veil_at(constant Frame *f, uint number, float2 at, float near, thread float *cover) {
    constant Cam &cam = f->cam;
    constant Tri *t = &f->scene->tris[number - 1];
    V ray = add(cam.F, add(mul(cam.R, (at.x - cam.cx) / cam.f),
                           mul(cam.U, -(at.y - cam.cy) / cam.f)));
    V p = mad(cam.o, ray, depth_of(*t, cam.o, ray, 1 / (near * own_of(number)))), n, local;
    on_triangle(t, p, &n, &local);
    return veil_on(f, t, p, n, local, cover);
  }

#pragma onda functions
};

static inline float4 colour4(V c) { return float4(c.x, c.y, c.z, 1); }
static inline V from4(float4 c) { return V{c.x, c.y, c.z}; }
// Whole numbers are the middles of pixels, as in C.
static inline float4 on_picture(float2 at, float w, float h) {
  return float4((at.x + .5f) * 2 / w - 1, 1 - (at.y + .5f) * 2 / h, 0, 1);
}
constant float4 NOWHERE = {-2, -2, 0, 1};
// the corners of two triangles that make a square from -1 to 1
constant float2 SQUARE[6] = {{-1, -1}, {1, -1}, {-1, 1}, {-1, 1}, {1, -1}, {1, 1}};

// ---- shadow maps ----------------------------------------------------------------
// The chip places corners on a grid of 1/256 of a map point, which is coarse for a blade of grass
// seen from the sun. So it only finds the points that a triangle might cover; C's own rule decides.
struct CastCorner {
  float4 at [[position]];
  uint which [[flat]]; // the triangle's place in its list
};

struct Shade { // a triangle as the sun sees it, in map points
  float x[3], y[3], d[3], area;
};

template <typename P>
static Shade shade_of(thread Code &code, thread const ShadowMap &m, P p) {
  Shade s;
  for (int i = 0; i < 3; i++)
    code.project(&m, p[i], &s.x[i], &s.y[i], &s.d[i]);
  s.area = (s.x[1] - s.x[0]) * (s.y[2] - s.y[0]) - (s.x[2] - s.x[0]) * (s.y[1] - s.y[0]);
  return s;
}

// The triangle, larger by a hundredth, C's most, and by a margin that is wider than the grid. A
// needle would get endless tips: there a triangle round the whole box that C looks at is drawn.
template <typename P>
static CastCorner cast_corner(thread Code &code, thread const ShadowMap &m, P p, uint i) {
  const float margin = 1.f / 32, longest_tip = 32;
  Shade s = shade_of(code, m, p);
  float area = fabs(s.area);
  if (area < 1e-6f)
    return {NOWHERE, 0};
  float2 at[3] = {{s.x[0], s.y[0]}, {s.x[1], s.y[1]}, {s.x[2], s.y[2]}};
  float3 side = {length(at[2] - at[1]), length(at[0] - at[2]), length(at[1] - at[0])};
  uint k = i % 3;
  float2 to;
  float longest = max3(side.x, side.y, side.z);
  if (longest * longest * margin > longest_tip * area) {
    float2 from = floor(min3(at[0], at[1], at[2])), end = floor(max3(at[0], at[1], at[2])) + 1;
    to = select(from, end * 2 - from, bool2(k == 1, k == 2));
  } else { // how far outside each side, as a share of the triangle's height over it
    float3 beyond = .01f + margin * side / area;
    float2 a = at[k], b = at[(k + 1) % 3], c = at[(k + 2) % 3];
    to = a + beyond[(k + 1) % 3] * (a - b) + beyond[(k + 2) % 3] * (a - c);
  }
  return {float4(to.x * 2 / m.size - 1, 1 - to.y * 2 / m.size, 0, 1), i / 3};
}

template <typename P>
static float cast_at(thread Code &code, thread const ShadowMap &m, P p, float2 at) {
  Shade s = shade_of(code, m, p);
  int X = at.x, Y = at.y;
  float d, beyond[3];
  code.margins(s.x, s.y, s.area, beyond);
  bool in_box = X >= floor(min3(s.x[0], s.x[1], s.x[2])) && X <= max3(s.x[0], s.x[1], s.x[2]) &&
                Y >= floor(min3(s.y[0], s.y[1], s.y[2])) && Y <= max3(s.y[0], s.y[1], s.y[2]);
  // the map keeps the most, so this is no shade at all
  return in_box && code.casts_on(s.x, s.y, s.d, s.area, beyond, X, Y, &d) ? d : -1e9f;
}

vertex CastCorner cast_still(uint i [[vertex_id]], FRAME) {
  if (ONDA_VEILS && c.materials[c.tris[i / 3].mat].flags & FADES)
    return {NOWHERE, 0};
  Code code(c, state, Images());
  return cast_corner(code, code.still, c.tris[i / 3].p, i);
}

vertex CastCorner cast_now(uint i [[vertex_id]], FRAME) {
  uint k = i / 3;
  int is_still = k < uint(c.still_tris);
  if (is_still && c.hidden && c.hidden[k >> 5] >> (k & 31) & 1)
    return {NOWHERE, 0};
  Code code(c, state, Images());
  if (!code.casts_now(c.frame, &c.tris[k], is_still))
    return {NOWHERE, 0};
  return cast_corner(code, code.moving, c.tris[k].p, i);
}

vertex CastCorner cast_noted_big(uint i [[vertex_id]], FRAME,
                                 constant Caster *noted [[buffer(2)]]) {
  Code code(c, state, Images());
  return cast_corner(code, code.still, noted[i / 3].p, i);
}

vertex CastCorner cast_noted_small(uint i [[vertex_id]], FRAME,
                                   constant Caster *noted [[buffer(2)]]) {
  Code code(c, state, Images());
  return cast_corner(code, code.moving, noted[i / 3].p, i);
}

fragment float cast_big(CastCorner in [[stage_in]], FRAME) {
  Code code(c, state, Images());
  return cast_at(code, code.still, c.tris[in.which].p, in.at.xy);
}

fragment float cast_small(CastCorner in [[stage_in]], FRAME) {
  Code code(c, state, Images());
  return cast_at(code, code.moving, c.tris[in.which].p, in.at.xy);
}

fragment float noted_big(CastCorner in [[stage_in]], FRAME, constant Caster *noted [[buffer(2)]]) {
  Code code(c, state, Images());
  return cast_at(code, code.still, noted[in.which].p, in.at.xy);
}

fragment float noted_small(CastCorner in [[stage_in]], FRAME,
                           constant Caster *noted [[buffer(2)]]) {
  Code code(c, state, Images());
  return cast_at(code, code.moving, noted[in.which].p, in.at.xy);
}

// ---- what is seen ---------------------------------------------------------------
struct SeenCorner {
  float4 at [[position]];
  float beyond [[clip_distance]] [1]; // the near plane: in a lower layer it is not where depth is 1
  uint what [[flat]];
};
struct SeenPoint {
  float4 at [[position]];
  uint what [[flat]];
};

// Is it drawn later, over all that is there? In pass 1 it is a shape like others.
static bool is_veil(constant ChipFrame &c, constant Tri &t) {
  return ONDA_VEILS && c.materials[t.mat].flags & FADES && c.frame->pass > 1;
}

static SeenCorner corner_of(uint i, constant ChipFrame &c, bool veils) {
  uint k = i / 3;
  constant Tri &t = c.tris[k];
  if (is_veil(c, t) != veils)
    return {NOWHERE, {0}, 0};
  if (t.bits & HIDDEN || (c.hidden && k < uint(c.still_tris) && c.hidden[k >> 5] >> (k & 31) & 1))
    return {NOWHERE, {0}, 0};
  constant Cam &cam = c.frame->cam;
  constant V &p = t.p[i % 3];
  float3 d = float3(p.x - cam.o.x, p.y - cam.o.y, p.z - cam.o.z);
  float3 q = {dot(d, float3(cam.R.x, cam.R.y, cam.R.z)), dot(d, float3(cam.U.x, cam.U.y, cam.U.z)),
              dot(d, float3(cam.F.x, cam.F.y, cam.F.z))};
  return {float4(q.x * cam.f / cam.cx, q.y * cam.f / cam.cy,
                 NEAR_PLANE * power_of(layer_at(c, k) - c.top_layer), q.z),
          {q.z - NEAR_PLANE}, uint(t.mat) << 24 | (k + 1)};
}

vertex SeenCorner seen_corner(uint i [[vertex_id]], constant ChipFrame &c [[buffer(0)]]) {
  return corner_of(i, c, false);
}
fragment uint seen_point(SeenPoint in [[stage_in]]) { return in.what; }

// ---- surfaces and sky -----------------------------------------------------------
// A picture point keeps a colour in 16 bits a part. A flash frame asks on which side of a limit it
// lies, for whole strokes at once: a colour that rounding would take across is moved back.
static float4 for_flash(thread Code &code, constant Frame *f, V colour) {
  float4 exact = colour4(colour), kept = float4(half4(exact));
  V wanted = code.flash_at(f, colour);
  for (int i = 0; i < 3; i++) {
    float4 tried = float4(half4(i == 0 ? kept : exact * (i == 1 ? 1.002f : .998f)));
    V got = code.flash_at(f, from4(tried));
    if (got.x == wanted.x && got.y == wanted.y && got.z == wanted.z)
      return tried;
  }
  return kept;
}

kernel void surfaces(uint2 at [[thread_position_in_grid]], FRAME, IMAGES,
                     device atomic_uint *mistakes [[buffer(4)]],
                     texture2d<float, access::write> out [[texture(5)]]) {
  Code code(c, state, ALL_IMAGES);
  code.mistakes = mistakes;
  code.place = at.y * c.w + at.x;
  V colour = code.surface_or_sky(c.frame, at.x, at.y);
  out.write(c.frame->flash.on ? for_flash(code, c.frame, colour) : colour4(colour), at);
}

kernel void shapes(uint2 at [[thread_position_in_grid]], FRAME, IMAGES,
                   texture2d<float, access::write> out [[texture(5)]]) {
  Code code(c, state, ALL_IMAGES);
  out.write(colour4(code.model_pixel(c.frame, at.x, at.y)), at);
}

// ---- veils ----------------------------------------------------------------------
struct VeilPoint {
  float4 colour [[color(0)]];
  uint what [[color(1)]];
};

vertex SeenCorner veil_corner(uint i [[vertex_id]], constant ChipFrame &c [[buffer(0)]]) {
  return corner_of(i, c, true);
}

// Where a stroke is missing the point stays as it is, and so does its depth.
fragment VeilPoint veil_point(SeenPoint in [[stage_in]], FRAME,
                              texture2d<float> still_image [[texture(2)]],
                              texture2d<float> moving_image [[texture(3)]]) {
  Code code(c, state, Images{texture2d<uint>(), texture2d<float>(), still_image, moving_image});
  float cover;
  V colour = code.veil_at(c.frame, seen_number(in.what), in.at.xy, in.at.z * c.near_unit, &cover);
  if (cover == 0)
    discard_fragment();
  return {c.frame->flash.on ? for_flash(code, c.frame, colour) : colour4(colour), in.what};
}

// ---- marks on the ground --------------------------------------------------------
kernel void brushes(uint2 at [[thread_position_in_grid]], FRAME, IMAGES,
                    constant Mark *all [[buffer(2)]], device Brush *out [[buffer(3)]],
                    device atomic_uint *mistakes [[buffer(4)]]) {
  Code code(c, state, ALL_IMAGES);
  code.mistakes = mistakes;
  code.place = c.w * c.h + at.x;
  Brush b = {}; // alpha 0: not to be drawn
  code.brush_of(c.frame, &all[at.x], &b);
  out[at.x] = b;
}

static_assert(sizeof(Brush) <= BRUSH_SIZE, "chip.h must make more room for a Brush");

struct BrushCorner {
  float4 at [[position]];
  float2 middle [[flat]], way [[flat]], limits [[flat]];
  float l [[flat]], w [[flat]], bow [[flat]], near [[flat]], alpha [[flat]];
  float3 colour [[flat]];
  int2 look [[flat]];
  int seed [[flat]];
};

vertex BrushCorner brush_corner(uint i [[vertex_id]], uint k [[instance_id]], FRAME,
                                device const Brush *all [[buffer(3)]]) {
  Brush b = all[k];
  BrushCorner out = {};
  out.at = NOWHERE;
  if (b.alpha <= 0)
    return out;
  Code code(c, state, Images());
  float l = b.length * .5f, w = b.width * .5f;
  out.middle = {b.x, b.y};
  out.way = {b.dx, b.dy};
  out.limits = {fabs(b.dx) * l + fabs(b.dy) * w * 1.3f + 2,
                fabs(b.dy) * l + fabs(b.dx) * w * 1.3f + 2};
  out.l = l;
  out.w = w;
  out.bow = (code.rnd(b.seed, 1, 111) - .5f) * .14f / l;
  out.near = b.near;
  out.alpha = b.alpha;
  out.colour = {b.colour.x, b.colour.y, b.colour.z};
  out.look = {(int)((code.rnd(b.seed, 3, 111) - .5f) * 6 * c.unit),
              (int)((code.rnd(b.seed, 4, 111) - .5f) * 6 * c.unit)};
  out.seed = b.seed;
  float2 along = out.way * (l + 1), across = float2(-b.dy, b.dx);
  // the bow moves the middle line to one side by up to .6 of this at the tips, .4 in the middle
  float bend = out.bow * l * l, low = min(bend * .6f, bend * -.4f),
        high = max(bend * .6f, bend * -.4f);
  float2 s = SQUARE[i];
  float side = s.y < 0 ? low - w - 1 : high + w + 1;
  out.at = on_picture(out.middle + along * s.x + across * side, c.w, c.h);
  return out;
}

fragment float4 brush_point(BrushCorner b [[stage_in]], FRAME, IMAGES) {
  float2 p = b.at.xy - .5f, d = p - b.middle;
  float u = dot(d, b.way), v = b.way.x * d.y - b.way.y * d.x;
  v -= b.bow * (u * u - b.l * b.l * .4f);
  float side = fabs(v) / b.w;
  float cover = min(min(b.w - fabs(v), b.l - fabs(u) - b.w * .7f * side * side) + .5f, 1.f);
  if (cover <= 0 || fabs(d.x) > b.limits.x || fabs(d.y) > b.limits.y)
    discard_fragment();
  // only over ground at about its own distance, and never over a shape in front
  uint2 there = uint2(clamp(int2(p) + b.look, int2(0), int2(c.w - 1, c.h - 1)));
  int mat = seen_mat(seen_image.read(uint2(p)).x);
  float away = depth_image.read(there).x * c.near_unit / b.near;
  if ((mat != GROUND && mat != SKY) || away < .6f || away > 1.7f ||
      seen_mat(seen_image.read(there).x) != GROUND)
    discard_fragment();
  Code code(c, state, Images());
  float ink = 1 + .07f * (code.rnd((int)((v + b.w) / (b.w * 2 * .14f)), b.seed, 112) - .5f) +
              (b.w - fabs(v) < 1.4f * c.unit ? (v < 0 ? .05f : -.06f) : 0);
  return float4(b.colour * ink, cover * b.alpha);
}

// ---- travel blur ----------------------------------------------------------------
// What the blur asks of a pixel, in one point: 1 / distance, and how fast it moves or one of these.
constant float RIDING = -1;         // it moves with the camera
constant float UNSMEARED_ONLY = -2; // it is never smeared over others
constant float BOTH = -3;

// One thread for each row of pixels in each tile: the speed of all, and the fastest of their moves.
kernel void moves(uint2 row [[thread_position_in_grid]], FRAME, IMAGES,
                  texture2d<float, access::write> speeds [[texture(5)]],
                  texture2d<float, access::write> fastest [[texture(6)]]) {
  Code code(c, state, ALL_IMAGES);
  constant Frame *f = c.frame;
  Cam cam = f->cam;
  V way = code.v3(code.dot(f->velocity, cam.R), code.dot(f->velocity, cam.U),
                  code.dot(f->velocity, cam.F));
  Move most = {0, 0};
  float most_speed = 0;
  int y = row.y, from = row.x * c.tile, to = min(from + c.tile, c.w);
  for (int x = from; x < to; x++) {
    uint here = code.seen_there(x, y);
    if (!here) {
      speeds.write(float4(0), uint2(x, y));
      continue;
    }
    float near = code.near_at(x, y) * code.own_of(seen_number(here)), speed = 0;
    bool riding = code.rides(&f->scene->tris[seen_number(here) - 1]),
         alone = code.materials[seen_mat(here)].flags & UNSMEARED;
    if (!riding) {
      Move m = code.move_at(&cam, way, f->scene->shutter, x, y, 1 / near, &speed);
      if (speed > most_speed) {
        most = m;
        most_speed = code.speed_of(&m);
      }
    }
    if (riding || alone)
      speed = !alone ? RIDING : riding ? BOTH : UNSMEARED_ONLY;
    speeds.write(float4(near, speed, 0, 0), uint2(x, y));
  }
  fastest.write(float4(most.x, most.y, 0, 0), row);
}

// The fastest move in each tile and the two tiles on every side of it.
kernel void widen(uint2 tile [[thread_position_in_grid]], constant ChipFrame &c [[buffer(0)]],
                  texture2d<float> fastest [[texture(6)]],
                  texture2d<float, access::write> widest [[texture(7)]]) {
  int2 at = int2(tile), from = max(at - 2, 0), to = min(at + 3, int2(c.across, c.down));
  float2 most = 0;
  for (int y = from.y * c.tile; y < min(to.y * c.tile, c.h); y++)
    for (int x = from.x; x < to.x; x++) {
      float2 m = fastest.read(uint2(x, y)).xy;
      if (length(m) > length(most))
        most = m;
    }
  widest.write(float4(most, 0, 0), tile);
}

kernel void blur(uint2 at [[thread_position_in_grid]], FRAME, IMAGES,
                 texture2d<float> speeds [[texture(5)]], texture2d<float> widest [[texture(7)]],
                 texture2d<float> sharp [[texture(8)]],
                 texture2d<float, access::write> out [[texture(9)]]) {
  float4 sum = float4(sharp.read(at).xyz, 1); // w: how many are in it
  float2 here = speeds.read(at).xy, m = widest.read(at / uint(c.tile)).xy;
  float l = length(m);
  if (here.y == RIDING || here.y == BOTH || l < 2) {
    out.write(sum, at);
    return;
  }
  Code code(c, state, ALL_IMAGES);
  constant Frame *f = c.frame;
  float own_speed = 0, now = code.near_at(at.x, at.y);
  if (here.x > 0) {
    Cam cam = f->cam;
    V way = code.v3(code.dot(f->velocity, cam.R), code.dot(f->velocity, cam.U),
                    code.dot(f->velocity, cam.F));
    float layer = code.own_of(seen_number(code.seen_there(at.x, at.y)));
    Move own = code.move_at(&cam, way, f->scene->shutter, at.x, at.y, 1 / (now * layer), &own_speed);
    own_speed = code.speed_of(&own);
    if (own_speed > l * .35f) {
      m = float2(own.x, own.y);
      l = own_speed;
    }
  }
  int n = min((int)(l / (1.6f * c.unit)) + 3, 26);
  float shift = code.rnd(at.x, at.y, 310) - .5f;
  for (int k = 0; k < n; k++) {
    float along = (k + .5f + shift) / n - .5f;
    int2 there = int2(at) + int2(m * along);
    if (any(there < 0) || there.x >= c.w || there.y >= c.h)
      continue;
    float2 other = speeds.read(uint2(there)).xy;
    if (other.y <= UNSMEARED_ONLY)
      continue;
    // a nearer thing reaches as far as it moves itself; the rest as far as this pixel does
    bool nearer = c.layers ? code.near_at(there.x, there.y) > now * 1.02f : other.x > here.x * 1.02f;
    float reach = nearer ? max(other.y, 0.f) : own_speed;
    if (reach * .5f >= fabs(along) * l)
      sum += float4(sharp.read(uint2(there)).xyz, 1);
  }
  out.write(float4(sum.xyz / sum.w, 1), at);
}

// ---- powder ---------------------------------------------------------------------
struct BallCorner {
  float4 at [[position]];
  uint k [[flat]];
};

static BallCorner ball_corner(constant ChipFrame &c, constant Ball &b, float reach, uint i,
                              uint k) {
  float2 at = float2(b.x, b.y) + SQUARE[i % 6] * (reach + 1);
  return {on_picture(at, c.w / 2, c.h / 2), k};
}

vertex BallCorner front_corner(uint i [[vertex_id]], uint k [[instance_id]], FRAME,
                               constant Ball *all [[buffer(2)]]) {
  k += i / 6; // the balls of a layer begin there
  Code code(c, state, Images());
  if (!code.makes_front(&all[k]))
    return {NOWHERE, k};
  return ball_corner(c, all[k], code.ball_reach(&all[k]), i, k);
}

vertex BallCorner sum_corner(uint i [[vertex_id]], uint k [[instance_id]], FRAME,
                             constant Ball *all [[buffer(2)]]) {
  k += i / 6;
  Code code(c, state, Images());
  return ball_corner(c, all[k], code.ball_reach(&all[k]), i, k);
}

fragment float front_point(BallCorner in [[stage_in]], FRAME, constant Ball *all [[buffer(2)]]) {
  Code code(c, state, Images());
  Bulge a;
  if (!code.bulge_at(&all[in.k], in.at.x, in.at.y, &a))
    discard_fragment();
  return a.z;
}

struct CloudPoint { // one Cloud, in two images
  float4 a [[color(0)]], b [[color(1)]];
};
static Cloud cloud_of(float4 a, float4 b) {
  return {.weight = a.x, .normal = {a.y, a.z, a.w}, .thickness = b.x, .z = b.y, .best = b.z,
          .puff = (int)b.w};
}

fragment CloudPoint sum_point(BallCorner in [[stage_in]], CloudPoint there, FRAME,
                              constant Ball *all [[buffer(2)]],
                              texture2d<float> front [[texture(5)]]) {
  Code code(c, state, Images());
  Bulge a;
  if (!code.bulge_at(&all[in.k], in.at.x, in.at.y, &a))
    return there;
  Cloud sum = cloud_of(there.a, there.b);
  code.gather(&all[in.k], &a, front.read(uint2(in.at.xy)).x, &sum);
  return {{sum.weight, sum.normal.x, sum.normal.y, sum.normal.z},
          {sum.thickness, sum.z, sum.best, (float)sum.puff}};
}

// Puts the cloud of one layer on the picture, and makes the image of distances that holds from then on.
kernel void clouds(uint2 at [[thread_position_in_grid]], FRAME,
                   constant int &layer [[buffer(3)]],
                   texture2d<float> depth_image [[texture(1)]],
                   texture2d<float> sums [[texture(5)]], texture2d<float> more [[texture(6)]],
                   texture2d<float, access::read_write> picture_image [[texture(8)]],
                   texture2d<float, access::write> new_depth [[texture(9)]],
                   texture2d<uint, access::write> new_seen [[texture(10)]]) {
  Code code(c, state, Images());
  float depth = depth_image.read(at).x;
  int X, Y;
  float fx = code.among_points(at.x, c.w / 2, &X), fy = code.among_points(at.y, c.h / 2, &Y);
  float4 a[4];
  for (int k = 0; k < 4; k++)
    a[k] = sums.read(uint2(X + (k & 1), Y + (k >> 1)));
  if (a[0].x + a[1].x + a[2].x + a[3].x > 0) {
    Cloud round_it[4];
    for (int k = 0; k < 4; k++)
      round_it[k] = cloud_of(a[k], more.read(uint2(X + (k & 1), Y + (k >> 1))));
    V colour = from4(picture_image.read(at));
    Tones tones = code.powder_tones(c.frame);
    float near = code.cloud_over(c.frame, &tones, &round_it[0], &round_it[1], &round_it[2], &round_it[3], fx,
                                 fy, at.x, at.y, depth * c.near_unit * power_of(-layer), &colour);
    picture_image.write(colour4(colour), at);
    if (near > 0) {
      depth = near * power_of(layer) / c.near_unit;
      new_seen.write(uint4(uint(POWDER) << 24), at);
    }
  }
  new_depth.write(float4(depth), at);
}

// ---- lines, discs, stars --------------------------------------------------------
struct PenCorner {
  float4 at [[position]];
  uint k [[flat]];
};

vertex PenCorner pen_corner(uint i [[vertex_id]], uint k [[instance_id]], FRAME, IMAGES,
                            constant PenMark *all [[buffer(2)]]) {
  k += i / 6; // the marks of a layer begin there
  constant PenMark &m = all[k];
  if (m.lamp_near > 0 &&
      m.lamp_near < depth_image.read(uint2(m.lamp_x, m.lamp_y)).x * c.near_unit * power_of(-m.layer))
    return {NOWHERE, k};
  float2 from = {m.x, m.y}, s = SQUARE[i % 6];
  if (m.disc) {
    float r = m.w0 + 1;
    float2 at = select(floor(from + r) + .25f, floor(from - r) - .25f, s < 0);
    return {on_picture(clamp(at, -1.f, float2(c.w, c.h) + 1), c.w, c.h), k};
  }
  // a line that is only a point is as long as it is wide
  bool point = m.l < .01f;
  float2 way = point ? float2(1, 0) : float2(m.dx, m.dy) * m.inv, across = {-way.y, way.x};
  float beyond = point ? m.margin : 1, reach = m.margin + .5f;
  // Only the part near the picture, counted from its middle: ends may lie billions of pixels
  // away, where the chip draws nothing.
  float2 middle = float2(c.w, c.h) / 2, there = middle - from;
  float most = length(middle) + 1, end = s.x < 0 ? -beyond : m.l + beyond;
  float2 at = middle + way * clamp(end - dot(there, way), -most, most) +
              across * (s.y * reach - dot(there, across));
  return {on_picture(at, c.w, c.h), k};
}

fragment float4 pen_point(PenCorner in [[stage_in]], FRAME, IMAGES,
                          constant PenMark *all [[buffer(2)]]) {
  Code code(c, state, ALL_IMAGES);
  constant PenMark *m = &all[in.k];
  int2 p = int2(in.at.xy);
  float near, through, cover, there = code.near_at(p.x, p.y) * power_of(-m->layer);
  V colour = m->colour;
  bool hidden;
  if (m->disc) {
    cover = min(code.disc_cover(p.x, p.y, m->x, m->y, m->w0), 1.f);
    hidden = code.disc_hidden(m->near0, there);
  } else {
    near = through = 0;
    cover = code.line_cover(m, p.x, p.y, c.unit, &near, &through, &colour);
    hidden = code.line_hidden(near, there, through);
  }
  if (cover <= 0 || hidden)
    discard_fragment();
  return float4(colour.x, colour.y, colour.z, cover);
}

// ---- what needs only its own pixel, and out -------------------------------------
static float3 finished(uint2 at, thread Code &code, constant ChipFrame &c, float4 colour) {
  constant Frame *f = c.frame;
  V now = from4(colour);
  int x = at.x, y = at.y;
  if (c.flares)
    now = code.flare_at(f, now, seen_mat(code.seen_there(x, y)), x, y, c.flare_x, c.flare_y);
  if (f->flash.on)
    now = code.flash_at(f, now);
  if (f->pass > 3 && f->focus.amount > 0)
    now = code.focus_at(f, now, x, y);
  float3 bytes = saturate(float3(now.x, now.y, now.z) * code.paper_at(f, x, y)) * 255 + .5f;
  return floor(bytes);
}

kernel void finish(uint2 at [[thread_position_in_grid]], FRAME, IMAGES,
                   texture2d<float> picture_image [[texture(8)]],
                   device packed_uchar3 *out [[buffer(2)]]) {
  Code code(c, state, ALL_IMAGES);
  out[at.y * c.w + at.x] = packed_uchar3(uchar3(finished(at, code, c, picture_image.read(at))));
}

kernel void finish_page(uint2 at [[thread_position_in_grid]], FRAME, IMAGES,
                        texture2d<float> picture_image [[texture(8)]],
                        texture2d<float, access::write> page [[texture(9)]]) {
  Code code(c, state, ALL_IMAGES);
  page.write(float4(finished(at, code, c, picture_image.read(at)) / 255, 1), at);
}

// The mean of the finished picture over the area that one point of the smaller one covers, 0..255.
// Lengths are counted in parts so small that both kinds of points are whole numbers of them.
static float3 mean_over(texture2d<float> page, int2 at, int2 small) {
  int2 large = int2(page.get_width(), page.get_height()), from = at * large, to = from + large;
  float3 sum = 0;
  for (int y = from.y / small.y; y * small.y < to.y; y++) {
    int high = min((y + 1) * small.y, to.y) - max(y * small.y, from.y);
    for (int x = from.x / small.x; x * small.x < to.x; x++) {
      int wide = min((x + 1) * small.x, to.x) - max(x * small.x, from.x);
      sum += page.read(uint2(x, y)).xyz * (float(wide) * high);
    }
  }
  return sum * (255 / (float(large.x) * large.y));
}

static float luma(float3 c) { return dot(c, float3(.2126f, .7152f, .0722f)); }

// One thread for each point of colour, which covers four points of brightness.
kernel void scale_nv12(uint2 at [[thread_position_in_grid]], constant ChipFrame &c [[buffer(0)]],
                       texture2d<float> page [[texture(9)]], device uchar *out [[buffer(2)]]) {
  int2 small = int2(c.out_w, c.out_h);
  float3 mean = 0;
  for (int k = 0; k < 4; k++) {
    int2 to = int2(at) * 2 + int2(k & 1, k >> 1);
    float3 one = mean_over(page, to, small);
    out[to.y * small.x + to.x] = uchar(16 + luma(one) * (219.f / 255) + .5f);
    mean += one * .25f;
  }
  float bright = luma(mean), k = 224.f / 255;
  device uchar *colour = out + (small.y + at.y) * small.x + at.x * 2;
  colour[0] = uchar(128 + (mean.z - bright) * (k / 1.8556f) + .5f);
  colour[1] = uchar(128 + (mean.x - bright) * (k / 1.5748f) + .5f);
}
