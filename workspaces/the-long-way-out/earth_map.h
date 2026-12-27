// earth_map.h: the whole Earth, laid out along the flight: `along` is metres from the pad on the
// great circle of the flight (10 degrees south of east), `aside` metres to the south of it. Near
// the pad this is the pad's own map, turned by ten degrees.
#pragma once
#include "onda.h"

typedef struct { float along, aside; } Chart;

void draw_map(void);     // before the first use; the map is always the same
float coast_at(Chart p); // metres to the nearest shore: above 0 on land, below 0 at sea
float shoal_at(Chart p); // the same for the banks of pale shallow water

typedef struct {
  Chart at;
  int bright; // 1 to 4; 5: gas that burns over an oil field; 0: there are no more
  int thread; // a thread of small lights runs from it to the next
} Town;

Town town_at(int i); // the i-th town that lies in the night while we leave
