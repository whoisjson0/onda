// wood_tree.h: how one tree is built and drawn. Used by wood.c and wood_low.c only.
#pragma once
#include "wood.h"

// The first four bits of a part's id say what leaf it is (the rest is the leaf's own luck)
enum {
  HUES = 16,
  HUE_SPRUCE = 9,
  HUE_WILLOW = 12,
  HUE_OAK = 13,
  HUE_POPLAR = 14,
  HUE_BLOSSOM = 15
};
enum { BIRCH, SPRUCE, WILLOW, OAK, POPLAR, KINDS };
enum {
  FINE,
  CLOSE,
  PLAIN,
  COARSE,
  ROUGH,
  MASS,
  BUMP,
  LEVELS
}; // how finely; the last two are solids

typedef struct {
  V foot;
  float size;   // height when grown, metres
  float grown;  // 0..1 (its own small show: trunk, branches, leaves; the overshoot is in it)
  float tilt;   // radians it has fallen over
  float way;    // direction in which it falls, radians
  float swing;  // metres its top swings out by itself, when it has shot up
  float limbed; // 0..1: felled, its crown is cut off and only the stem lies there
  float stump;  // metres, 0: none
  int kind, level, id, hue;
  float winter; // 0..1: its leaves have fallen and snow lies on its boughs
  float load;   // 0..1: how heavily the snow lies on a fir
  int bare;     // 1: an old dead one, only trunk and boughs
} Standing;
void wood_draw(Frame *f, const Standing *t);
int wood_level(float near); // for a tree the camera comes this near to
// The one year of the wood, 18.1 to 23: beats since it began here (below 0: not yet). 0 deep green,
// 1 gold and rust, 2.2 frost, 4.3 young green, 7 as before. It rolls from the camera to the far
// hills
float wood_year(float x, float z);
#define WOOD_WIND v3(.588f, 0, .809f) // the way the wind blows, as in smoke.c
float wood_spring(float k);           // 0..1, a little too far on the way
