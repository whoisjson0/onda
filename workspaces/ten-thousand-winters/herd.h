// herd.h: the mammoths of the first ten seconds.
#pragma once
#include "valley.h"
enum { HERD0 = 180, HERD_HIDE = HERD0, HERD_TUSK, HERD_SHADE };
V herd_paint_hide(const Frame *f, Spot *s);
V herd_paint_tusk(const Frame *f, Spot *s);
V herd_paint_shade(const Frame *f, Spot *s);
void herd_world(Frame *f); // after ice_world(): it asks how deep the snow lies

#define HERD_MATERIALS                                                                             \
  [HERD_HIDE] = {"mammoth", .flags = LIFTS | NOCREASE | HAZENOW, .along = {.12f, .97f, .12f},      \
                 .across = {.97f, -.12f, .5f}, .nib = 7, .length = 5, .outline = .7f, .gap = .12f, \
                 .paint = herd_paint_hide},                                                        \
  [HERD_TUSK] = {"tusk", .flags = LIFTS | NOCREASE | STEADY, .nib = 6, .gap = -1,                  \
                 .outline = .75f, .paint = herd_paint_tusk},                                       \
  [HERD_SHADE] = {"shade and tracks of the herd", .flags = LIFTS | ROUND | NOEDGE | NOCREASE,      \
                  .along = {.97f, 0, -.24f}, .across = {.24f, 1.1f, .97f}, .nib = 9, .length = 8,  \
                  .gap = -1, .paint = herd_paint_shade}
