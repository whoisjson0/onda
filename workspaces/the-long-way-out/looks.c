// looks.c: the colours and the materials. Each part keeps its own in the header of its file.
#include "jupiter.h"

const Look looks[N_LOOKS] = {{
    .ink = {SMOKE_INKS, SATURN_INKS, PROBE_INKS, ROCKET_INKS, MARSH_INKS},
    .under = {.16f, .10f, .30f},
    .sun = {1, .98f, .92f},
    .haze = {.07f, .045f, .165f},
}};

const Material materials_of_film[N_MATERIALS] = {
    SPACE_MATERIALS, ROCKET_MATERIALS,  CRAFT_MATERIALS,  MARSH_MATERIALS,
    SMOKE_MATERIALS, JUPITER_MATERIALS, SATURN_MATERIALS, BLUE_MATERIALS,
};
