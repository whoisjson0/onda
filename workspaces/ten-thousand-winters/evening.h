// evening.h: what evening.c needs besides the colours of steam_paint_iron. Its materials stand at
// the end of the castle's block
#pragma once
#include "valley.h"
enum { EVENING_SHADE = CASTLE0 + 8, EVENING_SHOP, EVENING_SILK };
V evening_paint_shade(const Frame *f, Spot *s);
V evening_paint_shop(const Frame *f, Spot *s);
V evening_paint_silk(const Frame *f, Spot *s);
#define EVENING_MATERIALS                                                                   \
  [EVENING_SHADE] = {"long shadow", .flags = LIFTS | EVEN | NOEDGE | NOCREASE, .gap = -1,   \
                     .paint = evening_paint_shade},                                         \
  [EVENING_SHOP] = {"shop window", .flags = LIFTS | OWNLIGHT | STEADY | NOCREASE, .nib = 5, \
                    .length = 3, .gap = -1, .paint = evening_paint_shop},                   \
  [EVENING_SILK] = {"umbrella", .flags = LIFTS | CASTS | NOCREASE, .gap = -1,               \
                    .paint = evening_paint_silk}
