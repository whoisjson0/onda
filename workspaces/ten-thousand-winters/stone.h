// stone.h: the boulder with the marks of all ages, and the ring of standing stones.
#pragma once
#include "valley.h"
enum { STONE_BODY = STONE0, STONE_RING, STONE_SNOW, STONE_MAN, STONE_FOOT };
V stone_paint_body(const Frame *f, Spot *s);
V stone_paint_ring(const Frame *f, Spot *s);
V stone_paint_snow(const Frame *f, Spot *s);
V stone_paint_foot(const Frame *f, Spot *s);
V stone_paint_man(const Frame *f, Spot *s);
// What the two lamps of the island in the avenue add to lit, a finished colour. c: in white light
V stone_lamps(V p, V n, float jn, V c, V lit);
void stone_sprayer(Frame *f); // sprayer.c
// marks.c: colour of the south face at x, y. flat becomes 1 for paint and rime, 2 for the plate
V stone_marks(V c, float x, float y, float jn, int *flat);
float hand_shape(float x, float y); // distance from a hand .37 high, less than 0 inside
void stone_spray_at(float T, float *x, float *y); // the place on the face the can points at

#define STONE_MATERIALS                                                                            \
  [STONE_BODY] = {"stone", .flags = LIFTS | STEADY | NOCREASE,                        \
                  .along = {.93f, .36f, .30f}, .across = {-.36f, .93f, .55f}, .nib = 12,           \
                  .length = 5, .outline = .8f, .gap = .25f, .paint = stone_paint_body},            \
  [STONE_RING] = {"standing stone", .flags = LIFTS | LOCAL | CASTS | NOCREASE,        \
                  .nib = 9, .length = 4, .gap = .3f, .paint = stone_paint_ring},                   \
  [STONE_SNOW] = {"snow on the stone", .flags = LIFTS | ROUND | NOCREASE,             \
                  .along = {.97f, -.2f, -.1f}, .across = {.2f, .97f, .6f}, .nib = 12, .length = 6, \
                  .outline = .9f, .gap = .16f, .paint = stone_paint_snow}, \
  [STONE_FOOT] = {"gravel and grass", .flags = LIFTS | NOEDGE | NOCREASE, .nib = 7, .gap = .2f,    \
                  .paint = stone_paint_foot},                                                      \
  [STONE_MAN] = {"sprayer", .flags = LIFTS | CASTS | NOCREASE, .nib = 8, .gap = .2f,              \
                 .paint = stone_paint_man}
