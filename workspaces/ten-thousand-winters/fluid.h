// fluid.h: smoke that really flows: the air of an upright sheet, worked out picture after picture
// and kept.
#pragma once
enum { FLUID_X = 512, FLUID_Y = 128, FLUID_STROKES = 900, FLUID_BACK = 9 };
enum { FLUID_COAL, FLUID_TRAIN, FLUID_BURST, FLUID_RUNS };
#define FLUID_COLUMN 14 // the mouth stands in this column of the sheet ...
#define FLUID_MIDDLE 256 // in FLUID_BURST: there the mass comes down
typedef struct {
  float cell;    // metres between two points
  int blown;     // so many points the wind carries everything on from one picture to the next
  int pictures;  // so many are kept, 24 a second
  int row;       // ... and in this row
} FluidSheet;
extern const FluidSheet fluid_sheet[FLUID_RUNS];
typedef struct { short x, y; } FluidSpot; // in 1/32 points; x < 0: none
// rows of FLUID_X, 0..255; picture 0 already holds the first smoke
const unsigned char *fluid_smoke(int run, int picture);
// where it is folded: which smoke came out together
const unsigned char *fluid_dye(int run, int picture);
// specks that float along: FLUID_STROKES of them
const FluidSpot *fluid_spots(int run, int picture);

// A heavy cloud (smoke.c): something great strikes the ground at place, at T = born. It bursts out
// to both sides along the line `along`, about 100 m * size far and 25 m * size high, tears, lies
// down and is gone after 2.5 s (dust: 1.9 s). Snow of size 1.2 and more also runs 70 m * size
// towards us. Two upright sheets that face us: `along` lies across our view. For the world function
// of any part
#include "onda.h"
enum { BURST_SNOW, BURST_DUST };
#define FLUID_BURST_LASTS 3.2f // as it was worked out; it is shown quicker
void fluid_burst(Frame *f, V place, V along, float born, float size, int kind);
// The smoke of a small fire: a thin thread that leans with the wind, curls, frays into strands and
// gaps. size 1: about 15 m high. born: the fire is lit; from gone on all of it gets thinner, within
// 2 s. id: its own luck
void fluid_thread(Frame *f, V foot, float size, float born, float gone, int id);
// The smoke of a great fire: a column one sees through. From gone on it thins out everywhere at
// once, within 1.6 s
void fluid_column(Frame *f, V foot, float size, float born, float gone, int id);
