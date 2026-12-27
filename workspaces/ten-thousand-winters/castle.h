// castle.h: the castle on the rock, the town's wall, the stone bridge.
#pragma once
#include "valley.h"
#include "evening.h"
enum {
  CASTLE_STONE = CASTLE0, CASTLE_FINE, CASTLE_ROOF, CASTLE_DARK, CASTLE_FLAG, CASTLE_WOOD,
  CASTLE_LEAF, CASTLE_FIRE
};
V castle_paint_stone(const Frame *f, Spot *s);
V castle_paint_roof(const Frame *f, Spot *s);
V castle_paint_dark(const Frame *f, Spot *s);
V castle_paint_flag(const Frame *f, Spot *s);
V castle_paint_wood(const Frame *f, Spot *s);
V castle_paint_leaf(const Frame *f, Spot *s);
V castle_paint_fire(const Frame *f, Spot *s);
#define CASTLE_MATERIALS                                                                      \
  [CASTLE_STONE] = {"castle", .flags = LIFTS | CASTS | NOCREASE, .nib = 9, .length = 5,       \
                    .gap = .15f, .paint = castle_paint_stone},                                \
  [CASTLE_FINE] = {"castle, small", .flags = LIFTS | CASTS | NOCREASE | NOEDGE, .nib = 9,     \
                   .length = 4, .gap = -1, .paint = castle_paint_stone},                      \
  [CASTLE_ROOF] = {"castle roof", .flags = LIFTS | CASTS, .nib = 11, .length = 5, .gap = .3f, \
                   .paint = castle_paint_roof},                                               \
  [CASTLE_DARK] = {"castle window", .flags = LIFTS | NOEDGE | NOCREASE, .gap = -1,            \
                   .paint = castle_paint_dark},                                               \
  [CASTLE_FLAG] = {"flag", .flags = LIFTS | NOEDGE | NOCREASE, .gap = -1,                     \
                   .paint = castle_paint_flag},                                               \
  [CASTLE_WOOD] = {"castle timber", .flags = LIFTS | CASTS | NOEDGE | NOCREASE, .gap = -1,    \
                   .paint = castle_paint_wood},                                               \
  [CASTLE_LEAF] = {"castle tree", .flags = LIFTS | CASTS | ROUND | NOCREASE, .nib = 11,       \
                   .length = 3, .paint = castle_paint_leaf},                                  \
  [CASTLE_FIRE] = {"the last fire", .flags = LIFTS | OWNLIGHT | EVEN | NOEDGE | NOCREASE,     \
                   .gap = -1, .paint = castle_paint_fire},                                    \
  EVENING_MATERIALS
