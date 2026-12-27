// land.h: the ground's mesh, its colours, the river.
#pragma once
#include "valley.h"

enum { LAND = LAND0, RIVER_WATER, SLOPES, TUFTS, RUBBLE, STAIR };

// on the water, along metres from the glacier, side metres off the middle
V river_point(float along, float side);

int glacier_at(float x, float z);     // the pass between the two peaks
int wood_on_ground(float x, float z);
// T 10 to 13.8: blue, with light that runs down the streams towards us
V melt_water(const Spot *s);
// T 113 to 117: the calm snow on the valley floor
V last_snow(const Frame *f, const Spot *s, V under, float lies);
// T at which the thrown earth of the ironworks reaches this place (66.6 to 68.4)
float earth_comes(float x, float z);
float gully_at(float x, float z);     // in the high mountains: 0 on a rib, 1 deep in a gully
// height above which no tree stands: ragged, higher in the gullies
float tree_line(float x, float z);
float rock_outline(float x, float z); // 0 on the top of the castle's rock, 1 off its foot

V paint_land(const Frame *f, Spot *s);
V paint_river(const Frame *f, Spot *s);
V paint_tuft(const Frame *f, Spot *s);
V paint_rubble(const Frame *f, Spot *s);

#define LAND_MATERIALS                                                                             \
  [LAND] = {.name = "land", .flags = ROUND | LOCAL | LIFTS | NOCREASE, .nib = 13, .length = 6, \
            .outline = .93f, .gap = .35f, .paint = paint_land},                                    \
  [SLOPES] = {.name = "slopes", .flags = ROUND | LOCAL | LIFTS | NOCREASE,           \
              .along = {0, 1, 0}, .across = {1, 0, 0}, .nib = 12, .length = 7, .outline = .93f,    \
              .gap = .3f, .paint = paint_land},                                                    \
  [RIVER_WATER] = {.name = "river", .flags = LOCAL | STEADY | LIFTS | NOCREASE | NOEDGE, \
                   .along = {1, 0, 0}, .across = {0, 1, 0}, .nib = 8, .length = 11, .gap = -1,     \
                   .paint = paint_river},                                                          \
  [TUFTS] = {.name = "tufts", .flags = LIFTS | NOEDGE | NOCREASE | EVEN, .gap = -1,   \
             .paint = paint_tuft},                                                                 \
  [STAIR] = {.name = "stair in the rock", .flags = LIFTS | CASTS, .paint = paint_rubble},          \
  [RUBBLE] = {.name = "rubble", .flags = LOCAL | FACETS | LIFTS | CASTS, .nib = 10,   \
              .paint = paint_rubble}
