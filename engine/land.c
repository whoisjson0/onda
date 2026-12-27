// land.c: what the film says of its ground, checked. ground.onda makes the mesh and the strokes.
#include "internal.h"

Mark *marks;
int n_marks;

float land(const Frame *f, float x, float z) {
  float y = film.ground.height(x, z);
  if (!is_number(y))
    fail(f, "film.ground.height gave something that is not a number");
  return y;
}

const char *const kind_mistakes[2] = {
    [NO_INK] = "film.ground.kind gave a number that is not a row of Look.ink",
    [NO_LIE] = "film.ground.lie has no entry for a kind that film.ground.kind gave",
};

bool has_kinds(void) { return film.ground.kind != 0; }
int film_kind(V p, V n) { return film.ground.kind(p, n); }
bool has_lie(int kind) { return !film.ground.lie || kind < film.ground.n_lies; }
Lie lie_of(int kind) { return film.ground.lie ? film.ground.lie[kind] : (Lie){0}; }
int wrong_kind(const Frame *f, int mistake) { fail(f, kind_mistakes[mistake]); }

V ground_normal(float x, float z, float e) { // its twin: language/own/onda-film.h
  float (*height)(float, float) = film.ground.height;
  return norm(v3(height(x - e, z) - height(x + e, z), 2 * e, height(x, z - e) - height(x, z + e)));
}
