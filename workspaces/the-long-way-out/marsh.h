// marsh.h: what stands on the marsh: rows of reed and bushes, palms, the launch pad with its tower,
// reeds near the camera, birds.
#pragma once
#include "flight.h"

void marsh_scene(Frame *f);
// The launch tower, metres south and east of the rocket: its middle, half its width, its height.
#define TOWER_SOUTH 13.f
#define TOWER_EAST 4.f
#define TOWER_HALF 4.2f
#define TOWER_HIGH 70.f

// ---- materials and colours -------------------------------------------------------
enum { LAUNCH_LAND = 34, LAUNCH_REED, LAUNCH_BIRD, LAUNCH_TOWER, LAUNCH_PALM = 43 };
// of film.materials; 32, 33, 44 and 45 are free
// rows of Look.ink:
enum { INK_FAR = 24, INK_MIDDLE, INK_NEAR, INK_REED, INK_BIRD, INK_TOWER, INK_WATER };
V bank_paint(const Frame *f, Spot *s);
V reed_paint(const Frame *f, Spot *s);
V bird_paint(const Frame *f, Spot *s);
V pad_paint(const Frame *f, Spot *s);

#define MARSH_OWN (OWNLIGHT | NEARSIZE | LOCAL | STEADY | NOEDGE | NOCREASE | RIDES)
#define MARSH_MATERIALS                                                                           \
  [LAUNCH_LAND] = {"marsh", INK_FAR, MARSH_OWN, .along = {0, 1, 0}, .across = {1, 0, 0},          \
                   .nib = 9, .length = 5, .gap = -1, .paint = bank_paint},                        \
  [LAUNCH_REED] = {"reeds", INK_REED, MARSH_OWN, .along = {0, 1, 0}, .across = {1, 0, 0},         \
                   .nib = 13, .length = 14, .gap = -1, .paint = reed_paint},                      \
  [LAUNCH_BIRD] = {"birds", INK_BIRD, LOCAL | NEARSIZE | STEADY | NOCREASE | RIDES,               \
                   .along = {1, 0, 0}, .across = {0, 1, 0}, .nib = 9, .gap = -1,                  \
                   .paint = bird_paint},                                                          \
  [LAUNCH_TOWER] = {"launch pad", INK_TOWER, OWNLIGHT | LOCAL | NEARSIZE | NOCREASE | NOEDGE,     \
                    .along = {0, 1, 0}, .across = {1, 0, 0}, .nib = 7, .gap = -1,                 \
                    .paint = pad_paint},                                                          \
  [LAUNCH_PALM] = {"palms", INK_REED, MARSH_OWN, .along = {0, 1, 0}, .across = {1, 0, 0},         \
                   .nib = 6, .length = 7, .gap = -1, .paint = reed_paint}
#define MARSH_INKS                                                                                \
  [INK_FAR] = {{.96f, .66f, .66f}, {.80f, .55f, .76f}, {.70f, .49f, .77f}},                       \
  [INK_MIDDLE] = {{.92f, .50f, .54f}, {.56f, .35f, .67f}, {.46f, .29f, .64f}},                    \
  [INK_NEAR] = {{.94f, .45f, .40f}, {.36f, .21f, .55f}, {.28f, .16f, .49f}},                      \
  [INK_REED] = {{1, .58f, .32f}, {.27f, .13f, .43f}, {.17f, .085f, .33f}},                        \
  [INK_BIRD] = {{1, .98f, .92f}, {.80f, .66f, .90f}, {.45f, .34f, .74f}},                         \
  [INK_TOWER] = {{.52f, .25f, .52f}, {.31f, .16f, .47f}, {.23f, .12f, .42f}},                     \
  [INK_WATER] = {{1, .93f, .74f}, {.40f, .24f, .70f}, {.21f, .15f, .50f}}
