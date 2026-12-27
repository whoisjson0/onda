// folk.h: fires, huts, fields, the village and its church, the wooden bridge, the palisade, the
// mill. folk.c: camp, bridge, palisade, mill, the light of the fires. village.c: village and all
// that lives on the land. people.c: small figures at the fire, in the fields and on the ways;
// beasts, birds. fields.c: the plan of the fields and their colours.
#pragma once
#include "valley.h"
enum {
  FOLK_FIRE = FOLK0, FOLK_HIDE, FOLK_WOOD, FOLK_STRAW, FOLK_CLAY, FOLK_DARK, FOLK_BEAST, FOLK_ROCK,
  FOLK_WATER, FOLK_CORN, FOLK_PATH, FOLK_MAN
};
V folk_paint_fire(const Frame *f, Spot *s);
V folk_paint_hide(const Frame *f, Spot *s);
V folk_paint_wood(const Frame *f, Spot *s);
V folk_paint_straw(const Frame *f, Spot *s);
V folk_paint_clay(const Frame *f, Spot *s);
V folk_paint_dark(const Frame *f, Spot *s);
V folk_paint_beast(const Frame *f, Spot *s);
V folk_paint_rock(const Frame *f, Spot *s);
V folk_paint_water(const Frame *f, Spot *s);
V folk_paint_corn(const Frame *f, Spot *s);
V folk_paint_path(const Frame *f, Spot *s);
V folk_paint_man(const Frame *f, Spot *s);
// Film.light: what the camp's fires add to a finished colour
V folk_light(const Frame *f, const Spot *s, V c);

enum { BOARDS = 600 }; // timber with this number and up is a wall of boards; odd: fresh wood

// people.c
typedef struct {
  float size;        // 1: grown up, .6: a child
  float left, right; // how high the arms are: -1 down, 0 level, 1 up
  float ahead;       // how far both hands reach forward, 0..1
  float step;        // radians: the walk; 0 stands
  float apart;       // how far the feet stand apart, more than usual
  float bow;         // leans forward by this many radians
  int sits, clothes; // clothes: 0..5 cloth; HIDES + 0..5: furs and hides, arms and knees bare
} Pose;
void folk_person(Frame *f, V foot, V way, Pose p); // way: level, where the face looks
// size: length of the body; kind: 0 sheep, 1 ox, 2 dark sheep, 3 dog, 4 deer on somebody's back
void folk_beast(Frame *f, V o, V way, float size, float k, int kind, float step);
// flap: radians; 1e9: it sits
void folk_bird(Frame *f, V o, V way, float size, float flap, int dark);
enum { DANCERS = 13, HIDES = 8 };
static inline float dance_turn(float T) { return .62f * T; } // radians the ring has turned
// middle of the old road at z: it winds between the clearing and the bridge
static inline float road_x(float z) {
  return 3 * sinf(z / 37) * smooth(20, 60, fabsf(z + 420)) * smooth(-300, -330, z);
}
// The way over the wooden bridge: height of the planks at z, far below ground where there are none.
// On our side a ramp leads up to it from RAMP_NEAR, on the other one down to RAMP_FAR
#define RAMP_NEAR (-312.f)
#define RAMP_FAR (-235.f)
static inline float bridge_way(float z) {
  if (z < RAMP_NEAR || z > RAMP_FAR)
    return -100;
  if (z < -298)
    return lerp(ground_at(road_x(RAMP_NEAR), RAMP_NEAR) + .12f, 2.95f,
                (z - RAMP_NEAR) / (-298 - RAMP_NEAR));
  if (z > -246)
    return lerp(2.95f, ground_at(road_x(RAMP_FAR), RAMP_FAR) + .12f, (z + 246) / (RAMP_FAR + 246));
  return 2.95f + .5f * sinf(3.1416f * (z + 298) / 52);
}
void folk_camp_people(Frame *f);
void people_scenery(Frame *f);
void people_world(Frame *f);

// village.c, called by folk.c
void folk_cart(Frame *f, V o, float turn, float k, int hay);
void village_scenery(Frame *f);
void village_world(Frame *f);
void village_castle_road(Frame *f);
V village_floor(const Frame *f, const Spot *s, V c);
void folk_boat(Frame *f, V o, V d, float length, float wide, int id); // d: where its bow points
void folk_clods(Frame *f, V at, float since, int seed); // a splash of earth, half a second long
void folk_figure(Frame *f, V o, float k, int id); // somebody far off: one upright stroke

#define FOLK_MATERIALS                                                                           \
  [FOLK_FIRE] = {"fire", .flags = LIFTS | NOEDGE | NOCREASE | STEADY, .paint = folk_paint_fire}, \
  [FOLK_HIDE] = {"hides", .flags = LIFTS | CASTS | NOCREASE, .paint = folk_paint_hide},          \
  [FOLK_WOOD] = {"timber", .flags = LIFTS | CASTS | LOCAL, .paint = folk_paint_wood},            \
  [FOLK_STRAW] = {"straw", .flags = LIFTS | CASTS, .paint = folk_paint_straw},                   \
  [FOLK_CLAY] = {"clay wall", .flags = LIFTS | CASTS, .paint = folk_paint_clay},                 \
  [FOLK_DARK] = {"door", .flags = LIFTS, .paint = folk_paint_dark},                              \
  [FOLK_BEAST] = {"beasts", .flags = LIFTS | CASTS | NOEDGE | NOCREASE,                          \
                  .paint = folk_paint_beast},                                                    \
  [FOLK_ROCK] = {"mill wall", .flags = LIFTS | CASTS, .paint = folk_paint_rock},                 \
  [FOLK_WATER] = {"mill water", .flags = LIFTS | NOEDGE | NOCREASE, .nib = 9, .gap = -1,         \
                  .paint = folk_paint_water},                                                    \
  [FOLK_CORN] = {"standing corn", .flags = LIFTS | NOEDGE | NOCREASE, .nib = 8, .gap = -1,       \
                 .paint = folk_paint_corn},                                                      \
  [FOLK_PATH] = {"old road", .flags = LIFTS | NOEDGE | NOCREASE, .along = {.05f, 0, 1},          \
                 .across = {1, 0, 0}, .gap = .2f, .paint = folk_paint_path},                     \
  [FOLK_MAN] = {"people", .flags = LIFTS | CASTS | NOCREASE, .nib = 8, .gap = .2f,               \
                .paint = folk_paint_man}
