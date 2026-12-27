// map.h: the land round the launch pad, in metres from it: south and east.
#pragma once
#include "onda.h"

typedef enum { OPEN_WATER, MARSHLAND, WOODLAND, BEACH, PAD_DECK } Land;

// `seen`: forms shorter than so many metres are left out, for strokes that are longer than those.
Land land_at(float south, float east, float seen);   // OPEN_WATER is 0, all else is land
float shore_at(float south, float east, float seen); // metres to the water's edge, about; below 0
                                                     // in the water
int wood_at(float south, float east, float seen);    // do trees and bushes stand here?
float road_at(float south, float east);              // metres to the middle of the nearest road
#define DAM 15.f // half the width of the dam on which it crosses the water

// Rows of reed and bushes that stand upright on the marsh, the farthest first. Each runs from one
// end to the other; seen from the lagoon they are the edges of its islands.
typedef struct {
  float x0, z0, x1, z1;     // its ends
  float grass, tree, trees; // height of grass and bushes, and the share of it that bushes cover
  int ink;                  // 0 far, 1 middle, 2 near
} Reed_bank;
enum { REED_BANKS = 9, BANK_OF_PAD = 4 }; // the pad stands just behind this one
extern const Reed_bank reed_bank[REED_BANKS];
float bank_top(int i, float along); // metres over the water; along: metres from its first end
// Seen from above such a row would be a strip on edge. As the camera rises so many metres over the
// sea they sink into the marsh: which share of their height is left.
static inline float bank_share(float high) { return smooth(70, 16, high); }
