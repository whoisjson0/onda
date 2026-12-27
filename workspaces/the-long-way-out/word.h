// word.h: the word that a wave writes round the last star, from T_BLAST on. It lies in a plane: the
// star is at 0, 0, x runs to the right, y up, and the star's disc has the radius STAR_R.
#pragma once
#include "onda.h"

#define STAR_R 34.f

// What stands at x, y over the sky c. pixel: how wide a pixel is there.
V word_colour(float x, float y, float pixel, V c);
V word_glow(float x, float y, V c); // the light of the letters on gas that hides them
int word_covers(float x, float y);  // no star of the sky may be drawn here
