// craft.h: the probe on its flight, and what carries it inside the rocket's nose: the Centaur and
// its own motor. How the probe is drawn stands in probe.h.
#pragma once
#include "flight.h"
#include "probe.h"

void craft_scene(Frame *f); // after rocket_scene(); the probe is at the origin

#define CRAFT_MATERIALS PROBE_MATERIALS
