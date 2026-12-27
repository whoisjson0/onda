// probe.metal: the hand-written text of tests/bridge.sh, in the place of engine/chip.metal. It has
// only what the functions taken from C need, and one kernel that asks them.
#include <metal_stdlib>
using namespace metal;

// tests/bridge.sh puts chip.metal's maths functions here, up to where the types begin
#pragma onda maths

#pragma onda types

struct FilmFacts { // the parts of `film` that functions of the engine ask for
  int powder_ink, early;
  struct {
    float bed;
  } path;
};

struct Code {
  constant FilmState &state;
  constant Material *materials;
  Canvas canvas;
  FilmFacts film;
  Haze haze_range;
  ShadowMap still, moving;
  int still_ready;
  constant int8_t *grain_fine, *grain_mid, *grain_wide;
  int kinds;
  float last_slope;

  Code(constant Sides &c, constant FilmState &s)
      : state(s), materials(c.materials), canvas(c.canvas),
        film{c.powder_ink, c.early, {c.bed}}, haze_range(c.haze_range), still(c.still),
        moving(c.moving), still_ready(c.still_ready), grain_fine(c.grains),
        grain_mid(c.grains + GRAIN_SIZE * GRAIN_SIZE),
        grain_wide(c.grains + 2 * GRAIN_SIZE * GRAIN_SIZE), kinds(c.kinds), last_slope(.5f) {}

  float grain(constant int8_t *g, int x, int y) {
    return g[(y & (GRAIN_SIZE - 1)) * GRAIN_SIZE + (x & (GRAIN_SIZE - 1))] * (1.f / 32);
  }
  float path_x(float z) { return film_path_x(z); }
  float path_y(float z) { return film_path_y(z); }
  bool has_kinds() { return kinds; }
  bool has_lie(int) { return true; }
  int wrong_kind(constant Frame *, int) { return 0; }
  int covered(thread const ShadowMap *m, V p, float bias, float step) {
    float x, y, d;
    project(m, p, &x, &y, &d);
    return x > 1 && y > 1 && x < m->size - 1 && y < m->size - 1 &&
           m->depth[(size_t)y * m->size + (size_t)x] > d + bias + step;
  }
#pragma onda functions
};

kernel void probe(constant Sides &c [[buffer(0)]], constant FilmState &state [[buffer(1)]],
                  constant int &what [[buffer(2)]], constant Case *cases [[buffer(3)]],
                  device Answer *out [[buffer(4)]], uint i [[thread_position_in_grid]]) {
  Code code(c, state);
  out[i] = code.answer(c.frame, what, cases[i]);
}

kernel void state_size(device int *out [[buffer(0)]]) { *out = sizeof(FilmState); }
