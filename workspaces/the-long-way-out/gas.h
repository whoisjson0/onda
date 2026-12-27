// gas.h: smoke as a fluid. Two upright sheets of air through the pad, one before the rocket and one
// behind it, flow by a clock of their own: always from the same beginning, in equal steps. So a
// picture depends on its time only, but the first one asked for takes the longest.
//
// The sheets turn round the rocket's way up together with the camera: x is metres to the right of
// it as the camera sees it, y metres over the sea.
#pragma once
#include "smoke.h"

#define T_GAS_ENDS 15.7f // the camera has left them below; from here on trail.c draws the smoke

enum { GAS_X = 1024, GAS_Y = 512, GAS_POINTS = 336 * 1024, SHEETS = 2 };
// How much light a place gets: of the sun, wide and calm; of the flames; and what its folds do to
// both, above 0: lit, below: in the shade. In units of 1/SHINES: the graphics chip has little room.
typedef struct { short light, fire, fold; } Shine;
#define SHINES 4096.f

enum { STREAKS = 3000, LINE = 8 }; // more than there are ever at once; places on each
typedef struct { // a stroke: a line of smoke that is carried along and stretched by the wind
  float x[LINE], y[LINE];
  float age, ending; // seconds since it began; seconds since it has begun to end, or 0
  float born;        // its length then
  int seed;          // 0: none
} Strand;

typedef struct {
  float smoke[GAS_Y][GAS_X]; // 0..1
  Strand streak[STREAKS];
} Sheet;
extern Sheet sheet[SHEETS];
extern Shine shine[SHEETS][GAS_POINTS]; // for painting: row after row, each of grid.cols points

typedef struct {
  float cell, left, low; // metres between two points; the place of point 0 in x, of point 1 in y
  int cols, rows; // so many are in use, GAS_POINTS at most; above the last row there is only air
} Grid;
extern Grid grid;

void gas_to(float T); // both sheets as they are at T

// Or the sheets hold smoke in stock: puffs that have swollen for some time and then stand still,
// for what we leave behind so fast that nobody sees it move. They lie side by side, each kind in
// rows of its own (smoke.h), and the sun stands on their left and a little above. Sheet 1 has the
// same puffs with large folds only, for those far away.
enum { PUFF = 64, PUFFS_WIDE = GAS_X / PUFF, PUFFS_HIGH = 4, PUFFS = PUFFS_WIDE * PUFFS_HIGH };
#define PUFF_RADIUS 7.f // metres, about, of a whole one; PUFF: the points on a side of its place
#define SUN_LEFT .82f   // the way to its sun
#define SUN_ABOVE .57f
void gas_stock(void);

float seen_from(float T);   // where the camera is round the axis, radians: 0 west, a quarter south
