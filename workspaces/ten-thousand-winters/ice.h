// ice.h: the glacier (ice.c) and the snow at the stone (snow.c).
#pragma once
#include "valley.h"
enum { ICE_TOP = ICE0, ICE_WALL, ICE_BLOCK, ICE_SNOW, ICE_FALL, ICE_WATER, ICE_FIR, ICE_BANK,
  ICE_FLOE, ICE_TOWER };
// The house of ice at the right: a crack runs down it, it leans, its great mass strikes the ground
#define ICE_CRACKS 5.0f  // 3.1
#define ICE_LEANS 5.9f
#define ICE_LANDS 8.125f // 4.2
#define ICE_REST (-110.f) // z where the ice ends while it rests, less its bow
// ICE_FALL: a slab in the air; ICE_TOWER: those of the first fall
V ice_paint_top(const Frame *f, Spot *s);
V ice_paint_wall(const Frame *f, Spot *s);
V ice_paint_block(const Frame *f, Spot *s);
V ice_paint_snow(const Frame *f, Spot *s);
V ice_paint_fir(const Frame *f, Spot *s);
V ice_paint_bank(const Frame *f, Spot *s);
V ice_paint_floe(const Frame *f, Spot *s);
V ice_paint_water(const Frame *f, Spot *s);

// Before the sun is there only the sky gives light, most of it from the east. ice_dawn(): is it
// so now, for this stroke? ice_sky(): how much of that light a thing gets, 0..1. ice_cold(): a
// colour in it
int ice_dawn(const Spot *s);
float ice_sky(V n);
V ice_cold(const Frame *f, V c, float light);
V ice_snow_light(const Frame *f, float light); // snow in it: lilac

float ice_front(float T); // z where the glacier ends at T, less ice_bow(x)
float ice_bow(float x); // how much further north the glacier's front lies at x than in the middle

void ice_bank(Frame *f, float front); // cloud.c
void ice_snow_world(Frame *f); // snow.c
void ice_snow_over(Frame *f);
// height of the snow field in this picture, up to 340 m from the stone; only after ice_world(), and
// while snow lies
float ice_snow_at(float x, float z);

#define ICE_MATERIALS                                                                              \
  [ICE_TOP] = {"ice", .flags = LIFTS | ROUND | NOEDGE | NOCREASE,                     \
               .along = {.96f, 0, .28f}, .across = {-.28f, 0, .96f}, .length = 7,                  \
               .paint = ice_paint_top},                                                            \
  [ICE_WALL] = {"ice wall", .flags = LIFTS | LOCAL | CASTS | NOCREASE,                \
                .along = {.16f, .98f, .1f}, .across = {.80f, -.13f, .58f}, .nib = 11, .length = 6, \
                .outline = .86f, .gap = .3f, .paint = ice_paint_wall},                             \
  [ICE_FALL] = {"falling ice", .flags = LIFTS | LOCAL | CASTS | NOCREASE,                         \
                .along = {.16f, .98f, .1f}, .across = {.80f, -.13f, .58f}, .nib = 11, .length = 6, \
                .outline = .86f, .gap = .3f, .paint = ice_paint_wall},                             \
  [ICE_TOWER] = {"falling ice", .flags = LIFTS | LOCAL | CASTS | NOCREASE,                         \
                .along = {.16f, .98f, .1f}, .across = {.80f, -.13f, .58f}, .nib = 11, .length = 6, \
                .outline = .86f, .gap = .3f, .paint = ice_paint_wall},                             \
  [ICE_WATER] = {"meltwater", .flags = LIFTS | NOEDGE | NOCREASE, .along = {1, 0, 0},       \
                 .across = {0, .5f, 1}, .nib = 8, .length = 10, .gap = .1f,                        \
                 .paint = ice_paint_water},                                                        \
  [ICE_FIR] = {"snowy fir", .flags = LIFTS | NOCREASE | NOEDGE | CASTS, .nib = 7,             \
               .length = 4, .gap = .2f, .paint = ice_paint_fir},                                  \
  [ICE_FLOE] = {"floe", .flags = LIFTS | NOEDGE | NOCREASE, .nib = 8, .length = 6,                \
                .gap = .12f, .paint = ice_paint_floe},                                             \
  [ICE_BANK] = {"pushed snow", .flags = LIFTS | ROUND | NOEDGE | NOCREASE,                         \
                .along = {.97f, .1f, 0},                                                           \
                .across = {-.1f, .97f, .4f}, .nib = 11, .length = 9, .gap = .14f,                  \
                .paint = ice_paint_bank},                                                          \
  [ICE_BLOCK] = {"ice block", .flags = LIFTS | LOCAL | FACETS | NOCREASE,             \
                 .nib = 9, .length = 4, .outline = .88f, .gap = .3f, .paint = ice_paint_block},    \
  [ICE_SNOW] = {"snow", .flags = LIFTS | ROUND | NOEDGE | NOCREASE,                   \
                .along = {.97f, 0, -.24f}, .across = {.24f, 1.1f, .97f}, .nib = 14, .length = 11,  \
                .gap = .16f, .paint = ice_paint_snow}
