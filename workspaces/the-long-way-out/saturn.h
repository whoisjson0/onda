// saturn.h: Saturn. The globe is drawn in saturn.c, its rings in rings.c, its moons and the ice
// that flies past us in moons.c, all in directions of its own.
#pragma once
#include "onda.h"

// ---- the film's side ------------------------------------------------------------
void saturn_scene(Frame *f); // all of it, once the camera is set

enum { MOONLET = 56, GLOBE, ICE_BLOCK }; // materials; RINGS stands in story.h
#define ICE_INKS {1, .96f, .90f}, {.76f, .68f, .90f}, {.23f, .15f, .36f}
#define SATURN_INKS [4] = {ICE_INKS}
#define SATURN_MATERIALS                                                                           \
  [RINGS] = {"rings", .flags = OWN_STROKES, .gap = -1, .paint = paint_rings},                      \
  [GLOBE] = {"Saturn", .flags = OWN_STROKES, .gap = -1, .paint = paint_globe},                     \
  [MOONLET] = {"small moons", .flags = OWNLIGHT | LOCAL | NEARSIZE | STEADY | NOCREASE | NOEDGE,   \
               .along = {1, 0, 0}, .across = {0, 0, 1}, .nib = 9, .gap = -1,                       \
               .paint = paint_moonlet},                                                            \
  [ICE_BLOCK] = {"ice", .ink = 4, .flags = OWNLIGHT | LOCAL | NEARSIZE | FACETS | STEADY,          \
                 .nib = 15, .length = 5, .gap = -1, .outline = .86f, .paint = paint_ice_block}
V paint_rings(const Frame *f, Spot *s);
V paint_globe(const Frame *f, Spot *s);
V paint_moonlet(const Frame *f, Spot *s);
V paint_ice_block(const Frame *f, Spot *s);

// ---- between the three files ----------------------------------------------------
#define GLOBE_HIGH .902f // how high the globe is, as a share of its width

// Lengths are in radii of its equator, counted from its middle. The rings lie in x and y.
typedef struct {
  V at;               // its middle, in the world
  float r;            // one radius in metres; 0 when it is not drawn
  V x, y, z;          // its own directions: x is the sun's side, z the pole that the sun shines on
  V eye;              // the camera: its place ...
  V right, up, ahead; // ... and its directions
  V flying;           // ... and its speed, a second
  V sun;              // direction to the light
  float T;            // seconds of the film
} Saturn;
extern Saturn saturn;

static inline V in_saturn(V d) { // a direction of the world, along x, y and z
  return v3(dot(d, saturn.x), dot(d, saturn.y), dot(d, saturn.z));
}
static inline V from_saturn(V d) {
  return add(mul(saturn.x, d.x), add(mul(saturn.y, d.y), mul(saturn.z, d.z)));
}

V over_rings(float T); // where we are at another moment, once `saturn` is set

// The globe where a ray from the camera meets it. 0: it passes by.
int globe_colour(const Frame *f, V ray, V *c); // ray: in the world, length 1

// The parts of the rings, from here to there. The first number and the last are for machine.c too.
#define C_IN 1.24f
#define B_IN 1.53f
#define B_OUT 1.95f
#define A_IN 2.03f
#define A_OUT 2.27f
#define ENCKE 2.214f // a gap in the outer ring, 325 km wide
#define ENCKE_WIDE .0054f

// The small moon in that gap: where it is, counted from the sun's side, and its radius, three times
// the true one, or nobody would see it.
#define PAN_TURN DEG(-58)
#define PAN .0007f

void rings(Frame *f);
V in_ring_plane(float q, float turn); // a place in the world
// How much light the rings keep back at a radius, 0..1; seen: the finest width that shows there.
float ring_veil(float q, float seen);

// ---- moons.c --------------------------------------------------------------------
void moons_and_ice(Frame *f);
