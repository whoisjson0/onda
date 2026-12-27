// wood_low.h: what grows low: ferns, grass, flowers, reeds, hedges. Used by wood.c only.
#pragma once
#include "wood.h"
void wood_low_scenery(Frame *f);
void wood_low_world(Frame *f);
float wood_brook(
    float x,
    float z); // metres from the middle of the brook that runs to the river while there is wood
#define WOOD_GLADE v3(-95, 0, -385) // the brook's glade
// The old tree that falls at 24.1, the way it falls, and how it opens the wood
#define WOOD_FALLS v3(-106, 0, -479)
#define WOOD_FALLS_X .42f
#define WOOD_FALLS_Z .91f
#define WOOD_FALLS_AT 23.95f
float wood_low_leaves(float x, float z); // T at which hedges and single trees go from here
