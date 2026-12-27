// smoke.h: everything that billows, from the engines' first breath to the thread they leave behind.
#pragma once
#include "flight.h"

void smoke_scene(Frame *f); // after fly_to()
void trail_scene(Frame *f); // its part in flight, see trail.c
// How high the smoke on the pad stands over the sea so many metres south of it, seen from the
// west; 0: there is none. Only for scene functions, not for painting: it may move the smoke on.
float smoke_top(float south);

// ---- pieces of smoke that stand still in the air ---------------------------------
enum { SMOKE_HEAP, SMOKE_ROLL = 2, SMOKE_SCRAPS }; // many heads; one great one; torn to bits
typedef struct {
  V at;        // from the craft
  float r;     // metres
  int seed;    // which one of the stock, and which way round
  int kind;    // SMOKE_HEAP ...; each is the first row of its kind in the stock, see gas.h
  float less;  // 0: whole; the more, the more is eaten away from its edge; 1.4: all of it
  float shine; // above 0: the flames shine into it; below: it lies in the shade
} Puff;
void smoke_puff(Frame *f, const Puff *p);

// A ribbon through n places. wide: half its width at each, metres.
void smoke_ribbon(Frame *f, const V *p, const float *wide, int n, V colour, int seed);

// ---- materials and colours -------------------------------------------------------
enum { LAUNCH_SMOKE = 38, SMOKE_WISP, SMOKE_STROKE = 42 }; // of film.materials
V smoke_paint(const Frame *f, Spot *s), stroke_paint(const Frame *f, Spot *s);
V streak_paint(const Frame *f, Spot *s);

#define SMOKE_MATERIALS                                                                           \
  [LAUNCH_SMOKE] = {"smoke", .flags = OWN_STROKES, .along = {0, 0, 1e-6f},                       \
                    .across = {0, 0, 1e-6f}, .gap = -1, .paint = smoke_paint},                   \
  [SMOKE_WISP] = {"torn smoke", .flags = OWN_STROKES, .along = {0, 0, 1e-6f},                    \
                  .across = {0, 0, 1e-6f}, .gap = -1, .paint = streak_paint},                    \
  [SMOKE_STROKE] = {"strokes of smoke", .flags = OWN_STROKES, .along = {0, 0, 1e-6f},            \
                    .across = {0, 0, 1e-6f}, .gap = -1, .paint = stroke_paint}
#define SMOKE_INKS [0] = {{1, .94f, .82f}, {1, .64f, .60f}, {0, .03f, .92f}}
