// home.h: the Earth from above, from the clouds up to the last crescent.
#pragma once
#include "flight.h"

#define EARTH_GONE 64.f // seconds: by then it has left the picture for good

void earth_scene(Frame *f);       // notes where the camera is over the Earth
V outside(const Frame *f, V ray); // what the sheet of the sky shows in this direction
void earth_over(Frame *f);        // from film.over: shreds of ice cloud, the lights of the towns
float dark_sky(V ray);            // 0 before the Earth and in its bright air, 1 in the dark
