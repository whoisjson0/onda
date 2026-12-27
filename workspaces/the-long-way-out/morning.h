// morning.h: sunrise over the lagoon, from two metres over the water up to the clouds: sky, sun,
// water and land, painted by ray on the sheet of the sky. For T below 22.4.
#pragma once
#include "flight.h"
#include "map.h"

void morning_scene(Frame *f);            // after fly_to(): works out what the painting has to know
V morning_colour(const Frame *f, V ray); // what the sheet of the sky shows in this direction

// The ground round the pad stays one landscape while the part "home" takes it over: that one lays
// its own strokes there, in the colours of this one. South and east: metres from the pad.
typedef struct {
  float south, east; // the middle of the stroke: from there it takes its colour
  float x, z;        // where we are on it, south and east: shadows have edges across strokes
  float wide, seen;  // metres: its width; nothing smaller shows in it
  float r;           // its random number, 0 to 1
} Ground_stroke;
V morning_tone(Land kind, const Ground_stroke *g);

typedef struct {
  float line; // how clearly the road shows here, 0 to 1
  int dam;    // are we on the dam on which it crosses the water?
} Road;
Road road_here(float south, float east, float pixel); // pixel: metres in 1/1080 of the picture
V road_colour(float south, float east);
