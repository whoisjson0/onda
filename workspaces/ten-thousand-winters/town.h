// town.h: the red roofs (town.c), the river's traffic and the water meadow (town_river.c), the
// windmills (town_mills.c)
#pragma once
#include "valley.h"
enum {
  TOWN_WALL = TOWN0, TOWN_ROOF, TOWN_HULL, TOWN_SAIL, TOWN_MILL, TOWN_VANE, TOWN_FAR_WALL,
  TOWN_FAR_ROOF, TOWN_REED, TOWN_LEAF, TOWN_CLOTH, TOWN_STONE, TOWN_WATER
};

void town_river_scenery(Frame *f);
void town_river_world(Frame *f);
void town_mills_scenery(Frame *f);
void town_mills_world(Frame *f);
// above 0: water of the meadow between river and old road; just below 0: its reeds
float town_mere(float x, float z);
#define MERE_COMES 56.6f           // while nobody looks there
#define TOWN_NEAR_MILL_X 204.f // the windmill 75 m from our way at T 67
#define TOWN_NEAR_MILL_Z -599.f
#define MERE_GOES 71.f
void town_boat(Frame *f, V o, V ahead, float size, int rig, float open, int id);
enum { TOWN_SHIPS = 17 };
// A ship on the river: middle of its hull at the water, heading, size (1 is 22 m), rig; open: 0..1
// of its sail is set; cloth: 0 cream, 1 red, 2 ochre, 3 striped, 4 rust, -1 has no sail (rowed)
typedef struct { V at, ahead; float size, speed, open; int rig, id, cloth; } TownShip;
// ship i, 0 to TOWN_SHIPS - 1, at now.T; the paint of the river cannot call it: ask in land_world,
// keep what it says
TownShip town_ship(int i);

V town_paint_wall(const Frame *f, Spot *s);
V town_paint_roof(const Frame *f, Spot *s);
V town_paint_hull(const Frame *f, Spot *s);
V town_paint_sail(const Frame *f, Spot *s);
V town_paint_mill(const Frame *f, Spot *s);
V town_paint_vane(const Frame *f, Spot *s);
V town_paint_reed(const Frame *f, Spot *s);
V town_paint_leaf(const Frame *f, Spot *s);
V town_paint_cloth(const Frame *f, Spot *s);
V town_paint_stone(const Frame *f, Spot *s);
V town_paint_water(const Frame *f, Spot *s);
#define TOWN_MATERIALS                                                                           \
  [TOWN_WALL] = {"house wall", .flags = LIFTS | CASTS | STEADY, .gap = .35f,                     \
                 .paint = town_paint_wall},                                                      \
  [TOWN_ROOF] = {"red roof", .flags = LIFTS | CASTS, .nib = 11, .length = 5, .gap = .4f,         \
                 .paint = town_paint_roof},                                                      \
  [TOWN_FAR_WALL] = {"far house wall", .flags = LIFTS | CASTS | STEADY | NOEDGE | NOCREASE,      \
                     .gap = .3f,                                                                 \
                     .paint = town_paint_wall},                                                  \
  [TOWN_FAR_ROOF] = {"far red roof", .flags = LIFTS | CASTS | NOEDGE | NOCREASE, .nib = 11,      \
                     .length = 5, .gap = .3f,                                                    \
                     .paint = town_paint_roof},                                                  \
  [TOWN_HULL] = {"barge", .flags = LIFTS | CASTS, .paint = town_paint_hull},                     \
  [TOWN_SAIL] = {"sail", .flags = LIFTS | CASTS | STEADY | NOCREASE, .gap = -1,                  \
                 .paint = town_paint_sail},                                                      \
  [TOWN_MILL] = {"windmill", .flags = LIFTS | CASTS | ROUND, .haze = .45f,                       \
                 .paint = town_paint_mill},                                                      \
  [TOWN_VANE] = {"windmill sail", .flags = LIFTS | CASTS | STEADY | NOCREASE, .haze = .45f,      \
                 .paint = town_paint_vane},                                                      \
  [TOWN_REED] = {"reeds", .flags = LIFTS | CASTS | NOEDGE | NOCREASE, .paint = town_paint_reed}, \
  [TOWN_LEAF] = {"garden tree", .flags = LIFTS | CASTS | ROUND | NOCREASE,                       \
                 .paint = town_paint_leaf},                                                      \
  [TOWN_CLOTH] = {"awning", .flags = LIFTS | CASTS | STEADY | NOCREASE,                          \
                  .paint = town_paint_cloth},                                                    \
  [TOWN_STONE] = {"quay stone", .flags = LIFTS | CASTS, .gap = .15f, .paint = town_paint_stone}, \
  [TOWN_WATER] = {"water meadow", .flags = LIFTS | OWNLIGHT | NOEDGE | NOCREASE,                 \
                  .along = {.36f, 0, .93f}, .across = {.93f, 0, -.36f},                          \
                  .nib = 9, .length = 9, .gap = .15f, .paint = town_paint_water}
