// minster.h: the cathedral and its scaffolding.
#pragma once
#include "valley.h"
enum {
  MINSTER_STONE = MINSTER0, MINSTER_FINE, MINSTER_ROOF, MINSTER_GLASS, MINSTER_POLE, MINSTER_GOLD
};
V minster_paint_stone(const Frame *f, Spot *s);
V minster_paint_roof(const Frame *f, Spot *s);
V minster_paint_glass(const Frame *f, Spot *s);
V minster_paint_pole(const Frame *f, Spot *s);
V minster_paint_gold(const Frame *f, Spot *s);
#define MINSTER_MATERIALS                                                                          \
  [MINSTER_STONE] = {"cathedral", .flags = LIFTS | CASTS | NOCREASE, .nib = 11, .length = 5,       \
                     .gap = .25f, .paint = minster_paint_stone},                                   \
  [MINSTER_FINE] = {"stone lace", .flags = LIFTS | CASTS | NOCREASE | NOEDGE, .nib = 8,            \
                    .length = 5, .gap = -1, .paint = minster_paint_stone},                         \
  [MINSTER_ROOF] = {"cathedral roof", .flags = LIFTS | CASTS, .nib = 11, .gap = .3f,               \
                    .paint = minster_paint_roof},                                                  \
  [MINSTER_GLASS] = {"cathedral glass", .flags = LIFTS | NOEDGE | NOCREASE, .nib = 7, .length = 4, \
                     .gap = -1, .paint = minster_paint_glass},                                     \
  [MINSTER_POLE] = {"scaffolding", .flags = LIFTS | CASTS | NOEDGE | NOCREASE, .gap = -1,          \
                    .paint = minster_paint_pole},                                                  \
  [MINSTER_GOLD] = {"the tip", .flags = LIFTS | NOEDGE | NOCREASE, .gap = -1,                      \
                    .paint = minster_paint_gold}
