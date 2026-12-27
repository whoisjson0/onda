// sides.h: what sides.c, host.m and, through the bridge, probe.metal share.
#pragma once
#include "internal.h"

enum {
  SURFACE,
  SKY_ABOVE,
  PAINT,
  LIGHT,
  KIND,
  THE_PATH,
  NOISES,
  STROKES,
  SKY_TURN,
  SKY_COLOUR,
  GONE_ROUND,
  SIZES,
  SHADOWS,
  MARKS,
  KEYS,
  QUESTIONS
};

typedef struct {
  Spot spot;
  V colour;
  Mark mark;
  uint32_t number; // of a triangle, from 1
  float a, b;
  int i, j;
} Case;
typedef struct {
  V v;
  float more[2];
} Answer;

typedef struct { // what C has in variables; for the chip with its own addresses
  const Frame *frame;
  const Material *materials;
  Canvas canvas;
  Haze haze_range;
  ShadowMap still, moving;
  int still_ready;
  const int8_t *grains; // three tables, one after the other
  int powder_ink, early, kinds; // kinds: film.ground.kind is there
  float bed;
} Sides;

Sides sides(const Frame *f);
void answer_in_c(const Frame *f, int what, const Case *cases, int n, Answer *out);
int look_for(const Frame *f, int mat);
Case any_case(const Frame *f, int mat);
Case case_at_pixel(const Frame *f, int x, int y);
void compare_sides(const Frame *f); // host.m
