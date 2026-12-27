// blue.h: what the rest of the film needs to know of uranus.c, triton.c and neptune.c.
#pragma once
#include "onda.h"

// From film.over: their rings, and the ring of light when Neptune hides the sun.
void uranus_over(Frame *f), neptune_over(Frame *f);

enum { PLUME = 60, PINK_ICE, MINT, DEEP_BLUE }; // stroke seeds: never renumber
V paint_plume(const Frame *f, Spot *s), paint_land(const Frame *f, Spot *s);
V paint_mint(const Frame *f, Spot *s), paint_deep(const Frame *f, Spot *s);

#define BLUE_MATERIALS                                                                             \
  [PLUME] = {"plume", .flags = NEARSIZE | LOCAL | STEADY | OWNLIGHT | NOEDGE | NOCREASE | RIDES,   \
             .along = {1, 0, 0}, .across = {0, 1, 0}, .nib = 9, .length = 14, .gap = .35f,         \
             .paint = paint_plume},                                                                \
  [PINK_ICE] = {"ice", .flags = OWN_STROKES, .gap = -1, .paint = paint_land},                      \
  [MINT] = {"mint", .flags = OWN_STROKES, .gap = -1, .paint = paint_mint},                         \
  [DEEP_BLUE] = {"deep blue", .flags = OWN_STROKES, .gap = -1, .paint = paint_deep}
