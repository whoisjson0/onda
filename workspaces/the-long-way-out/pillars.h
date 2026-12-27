// pillars.h: the Pillars of Creation, where the film ends (from T 149 on).
#pragma once
#include "onda.h"

void pillars_now(void);                     // works out this moment, before anything is painted
V pillars_colour(const Frame *f, V d, V c); // the nebula in the direction d, over c, the dark there
float pillars_hide(V d);                    // 0..1: how much of a star behind it is hidden
void nebula_stars(Frame *f);                // from film.over: the stars that stand inside it
