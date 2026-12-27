// jupiter.h: what the paints of Jupiter and Io share. A ball's own directions are those of Flow:
// x towards noon, y a quarter turn east of it, z north. Its places are told in radians.
#pragma once
#include "story.h"

enum { FLAT = 50, JOVE, SULPHUR }; // materials
V paint_flat(const Frame *f, Spot *s);
V paint_jupiter(const Frame *f, Spot *s);
V paint_io(const Frame *f, Spot *s);
#define JUPITER_MATERIALS                                                                         \
  [FLAT] = {"flat", .flags = OWN_STROKES, .gap = -1, .paint = paint_flat},                        \
  [JOVE] = {"Jupiter", .flags = OWN_STROKES, .gap = -1, .paint = paint_jupiter},                  \
  [SULPHUR] = {"Io", .flags = OWN_STROKES, .gap = -1, .paint = paint_io}

// What FLAT paints, by part id: the gas of the volcano, small moons.
enum { FIRE, WHITE, ICE, VIOLET, DEEP, N_GASES, EUROPA = N_GASES, GANYMEDE, CALLISTO, ROSE, EMBER,
       N_FLATS };
#define FLAT_PART(colour) ((Part){FLAT, .id = (colour) << 4})

typedef enum { DAY, LATE, SHADE, DUSK, NIGHT } Tone; // the steps from day to night

typedef struct {
  V d;       // the place that the look meets, in the ball's own directions
  float rim; // from there to the edge of the ball, in 1/1080 of the picture's height
} Hit;
Hit hit_on(const Frame *f, const Spot *s, const Ball *b);

V own_place(float latitude, float longitude); // a direction in the ball's own ones
V own_way(const Ball *b, V way);              // of the world, in the ball's own ones
float zoom_on(const Frame *f, const Ball *b); // pixels of a picture 720 high to a radian below us

Stroke stroke_on(const Flow *w);
// The strokes of a finer nib come one by one as we come closer, each from its beginning to its end.
// grown: 0..1, 1 when all are there. most: the share of them that ever comes.
int is_drawn(const Flow *w, const Stroke *k, float grown, float most);
// How far a row reaches past the others into the night, along itself.
float reach_of(const Flow *w, const Stroke *k);
int tone_at(float light, const Stroke *k); // light: the height of the sun over it, as a sine
