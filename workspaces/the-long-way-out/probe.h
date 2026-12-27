// probe.h: the space probe, in true metres. Its own frame: the origin is the middle of the
// ten-sided body, +Y the axis of the dish (towards Earth), +X the science arm, +Z the side that
// carries the golden record.
#pragma once
#include "onda.h"

// ---- materials and colours ------------------------------------------------------
enum { // 10 to 18 of film.materials
  PROBE_DISH = 10, PROBE_BLANKET, PROBE_STRUT, PROBE_POWER, PROBE_MIRROR, PROBE_RECORD,
  PROBE_BLACK, PROBE_PANEL, PROBE_BOX
};
enum { // rows 10 to 16 of Look.ink
  PROBE_WHITE = 10, PROBE_FOIL, PROBE_PALE, PROBE_STEEL, PROBE_COPPER, PROBE_GOLD, PROBE_FRAME
};
V probe_paint(const Frame *f, Spot *s);

// for the film's materials: static const Material materials[] = {..., PROBE_MATERIALS};
// Every surface is unrolled: local.x runs along the strokes, local.y across them.
#define PROBE_SKIN LOCAL | RIDES
#define PROBE_RUN .along = {1, 0, 0}, .across = {0, 1, 0}, .paint = probe_paint
#define PROBE_MATERIALS                                                                           \
  [PROBE_DISH] = {"dish", PROBE_WHITE, ROUND | STEADY | PROBE_SKIN, .nib = 34, .length = 9,       \
                  .gap = -1, .outline = .86f, PROBE_RUN},                                         \
  [PROBE_BLANKET] = {"blankets", PROBE_FOIL, STEADY | PROBE_SKIN | NOCREASE,                      \
                     .nib = 26, .length = 5,                                                      \
                     .gap = -1, PROBE_RUN},                                                       \
  [PROBE_STRUT] = {"pale struts", PROBE_PALE, STEADY | PROBE_SKIN | NOCREASE,                     \
                   .nib = 14, .length = 12,                                                       \
                   .gap = -1, .outline = .9f, PROBE_RUN},                                         \
  [PROBE_POWER] = {"generators", PROBE_STEEL, ROUND | PROBE_SKIN, .nib = 22, .length = 8,         \
                   .gap = -1, PROBE_RUN},                                                         \
  [PROBE_MIRROR] = {"mirror", PROBE_COPPER, ROUND | PROBE_SKIN, .nib = 20, .length = 6,           \
                    .gap = -1, PROBE_RUN},                                                        \
  [PROBE_RECORD] = {"record", PROBE_GOLD, STEADY | LOCAL | RIDES | NOCREASE,                      \
                    .nib = 16, .length = 9, .gap = -1, PROBE_RUN},                                \
  [PROBE_BLACK] = {"black struts", PROBE_FRAME, STEADY | PROBE_SKIN | NOCREASE,                   \
                   .nib = 18, .length = 10,                                                       \
                   .gap = -1, .outline = .9f, PROBE_RUN},                                         \
  [PROBE_PANEL] = {"white panels", PROBE_WHITE, STEADY | LOCAL | RIDES,                           \
                   .nib = 20, .length = 8, .gap = -1,                                             \
                   PROBE_RUN},                                                                    \
  [PROBE_BOX] = {"instruments", PROBE_FRAME, LOCAL | RIDES, .nib = 20, .length = 7, .gap = -1,    \
                 PROBE_RUN}

// Ink rows; put them into each Look: .ink = {..., PROBE_INKS}
#define PROBE_INKS                                                                                \
  [PROBE_WHITE] = {{1, .97f, .90f}, {.80f, .75f, .93f}, {.43f, .37f, .72f}},                      \
  [PROBE_FOIL] = {{.38f, .26f, .50f}, {.21f, .14f, .37f}, {.09f, .06f, .19f}},                    \
  [PROBE_PALE] = {{1, .88f, .72f}, {.68f, .55f, .74f}, {.30f, .22f, .50f}},                       \
  [PROBE_STEEL] = {{.60f, .48f, .66f}, {.36f, .27f, .50f}, {.16f, .11f, .29f}},                   \
  [PROBE_COPPER] = {{.66f, .52f, .64f}, {.44f, .33f, .52f}, {.23f, .16f, .35f}},                  \
  [PROBE_GOLD] = {{1, .80f, .20f}, {.88f, .54f, .12f}, {.74f, .46f, .16f}},                       \
  [PROBE_FRAME] = {{.46f, .33f, .56f}, {.25f, .17f, .41f}, {.11f, .07f, .22f}}

// ---- the craft ------------------------------------------------------------------
// The light of a world on the sides that lie in the shade.
typedef struct {
  V to, colour;         // where it comes from
  float strength, wide; // 0..1; how far it reaches round the craft: 0 no further than sunlight
  float rest;           // 0..1: how much of it there is where the craft looks away from it
  int strokes;          // it comes stroke by stroke, each in its full colour
} Glow;
enum { GLOWS = 4 }; // more than that never shine at once
int glows_now(const Frame *f, Glow g[GLOWS]); // machine.c. How many there are

// Light from far behind: only the edges that look there catch it.
typedef struct {
  V from, colour;
  float strength; // 0..1
} RimLight;

// A line of light on the edge of the dish, round the side that looks towards `from`, thick in the
// middle and thin at its ends.
typedef struct {
  V from, colour;
  float half, thick; // how far it reaches both ways, in radians; metres in the middle
  Pen pen;
} DishEdge;
enum { EDGES = 4 };

typedef struct {
  V o, X, Y, Z;        // place and directions: take them from probe_at()
  // How far the two arms are folded out: 0 hangs down along -Y, 1 is their place, and an arm that
  // swings past it may go up to 1.1.
  float power, science;
  float mast, whips;   // 0..1: how far they have grown out
  float turn;          // of the camera platform, radians: round Y from +Z to +X
  float gleam;         // 0..1: the record's gold goes to its lightest tone
  float plays;         // radians: so far a light has run round the record, with the clock
  float shines;        // 0..1: how much there is of that light. It comes and goes by strokes
  float name;          // 0..1: how bright the name on its rim stands where that light has been
  float night;         // 0..1: how far the light has gone out, stroke by stroke
  float used;          // 0..1: how far the eye is used to the dark and sees it by starlight
  RimLight rim;
  DishEdge edge[EDGES];
  int edges;
  V light;             // the light of the sun, times its usual one [1 1 1]
  float nebula;        // 0..1: how far this has given way to the light of the nebula
  V star;              // there: towards the star that lights it from behind
  float near;          // 0..1: how much of its own colours one sees there; from afar it is dark
  float gold;          // 0..1: how far the record shines there, from its middle outwards
  V wave;              // the way from which that star's own wave of light comes over it at last ...
  float waved;         // ... and how far it is: metres from the middle, against that way
} Probe;

// At o, unfolded. axis: where the dish points; science: roughly where the science arm points.
// The craft is not the same as its mirror image; this gets the third direction right.
Probe probe_at(V o, V axis, V science);
// After camera(). It may stand at any distance. It takes the small shadow map (f->shadow_at,
// f->shadow_size) for itself.
void probe(Frame *f, const Probe *p);

// The dish's edge, and how high it lies.
#define PROBE_DISH_R 1.83f
#define PROBE_DISH_HIGH 1.40f

// The record in the craft's own frame.
#define PROBE_RECORD_AT v3(0, -.02f, .952f)
#define PROBE_RECORD_R .155f
typedef struct { V record, light; } ProbePlaces; // light: the one that runs round the record
ProbePlaces probe_places(const Probe *p);
