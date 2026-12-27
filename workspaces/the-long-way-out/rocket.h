// rocket.h: the rocket, a Titan IIIE with a Centaur on top, 48.8 m high, and everything that lets
// go of it. It is always at its true place: the probe in its nose is at the origin, its foot is
// PROBE_UP below, along fly.up. What stands inside its nose is in craft.c, its flames in fire.c.
#pragma once
#include "flight.h"

void rocket_scene(Frame *f); // after fly_to(); all of it follows from fly.T

// ---- materials -------------------------------------------------------------------
enum { ROCKET_SKIN = 30, ROCKET_FLAME }; // of film.materials; 20 to 29 are free for more
V rocket_paint(const Frame *f, Spot *s);
V flame_paint(const Frame *f, Spot *s); // fire.c
// Both draw their own strokes and hold their colours themselves. For that all `local.z` are 0;
// local.x and local.y are free for the paint.
#define ROCKET_OWN (NEARSIZE | LOCAL | STEADY | NOCREASE | RIDES)
#define ROCKET_RUN .along = {0, 0, 1}, .across = {0, 0, 1}, .gap = -1
#define ROCKET_MATERIALS                                                                          \
  [ROCKET_SKIN] = {"rocket", .flags = ROCKET_OWN, ROCKET_RUN, .outline = .84f,                    \
                   .paint = rocket_paint},                                                        \
  [ROCKET_FLAME] = {"flame", .flags = ROCKET_OWN | OWNLIGHT | NOEDGE, ROCKET_RUN,                 \
                    .paint = flame_paint}

// Rows of Look.ink. The rocket holds its own colours; the pad and the birds take these.
enum { INK_PALE = 21, INK_FLAME = 23 };
#define ROCKET_INKS                                                                               \
  [INK_PALE] = {{1, .90f, .76f}, {.92f, .64f, .68f}, {.46f, .34f, .72f}},                         \
  [INK_FLAME] = {{1, .99f, .90f}, {1, .84f, .34f}, {1, .53f, .20f}}
