// steam.h: chimneys, factories, brick rows, the viaduct and its train, gas lamps
#pragma once
#include "valley.h"
enum {
  STEAM_BRICK = STEAM0, STEAM_SLATE, STEAM_ARCH, STEAM_DECK, STEAM_IRON, STEAM_COACH, STEAM_LAMP,
  STEAM_RUBBLE, STEAM_SMOKE
};
V steam_paint_brick(const Frame *f, Spot *s);
V steam_paint_slate(const Frame *f, Spot *s);
V steam_paint_arch(const Frame *f, Spot *s);
V steam_paint_iron(const Frame *f, Spot *s);
V steam_paint_coach(const Frame *f, Spot *s);
V steam_paint_lamp(const Frame *f, Spot *s);
V steam_paint_smoke(const Frame *f, Spot *s);
#define STEAM_MATERIALS                                                                           \
  [STEAM_BRICK] = {"brick", .flags = LIFTS | CASTS | STEADY, .paint = steam_paint_brick},         \
  [STEAM_SLATE] = {"slate", .flags = LIFTS | CASTS, .paint = steam_paint_slate},                  \
  [STEAM_ARCH] = {"viaduct", .flags = LIFTS | CASTS | STEADY | NOCREASE,                          \
                  .paint = steam_paint_arch},                                                     \
  [STEAM_DECK] = {"viaduct deck", .flags = LIFTS | CASTS, .paint = steam_paint_arch},             \
  [STEAM_IRON] = {"iron", .flags = LIFTS | CASTS | LOCAL | NOCREASE, .paint = steam_paint_iron},  \
  [STEAM_COACH] = {"coach", .flags = LIFTS | CASTS | LOCAL | STEADY, .paint = steam_paint_coach}, \
  [STEAM_LAMP] = {"gas light", .flags = LIFTS | OWNLIGHT | NOEDGE | NOCREASE,                     \
                  .paint = steam_paint_lamp},                                                     \
  [STEAM_RUBBLE] = {"rubble", .flags = LIFTS | CASTS | FACETS, .paint = steam_paint_arch},        \
  [STEAM_SMOKE] = {"smoke", .flags = LIFTS | STEADY | EVEN | OWNLIGHT | NOEDGE | NOCREASE,        \
                   .gap = -1, .haze = .22f, .paint = steam_paint_smoke}

// ---- between the files of this part ----
#define GAS_PAIRS 19      // gas lamps along the old road
#define GAS_STEP 21.5f
#define GAS_X 8.f
static inline float gas_z(int i) { return -842 + GAS_STEP * i; }
static inline float gas_born(int i) { return at(33, 1) + .5f * i * BEAT; }
float city_road_born(float z); // the asphalt comes up the road (city.c), the cars behind it
static inline float gas_gone(int i) { // just before that this pair is taken down
  return fmaxf(gas_born(i) + .8f, city_road_born(gas_z(i)) - .3f);
}
#define GAS_FLIES .6f // so long its light is on the way to the new lamp
// 0..1: how much of the lamps' warm light falls on a surface here, facing n
float steam_gaslight(V p, V n);
// a house of the brick rows: its middle, half its depth
typedef struct { int id, lot, gable; float x, z, deep; } BrickPlace;
#define PLOT 11.8f // from house to house
BrickPlace steam_brick_place(int side, int row, int j);
// Every house on the road has a shop or a door. Half the width of the shop, 0: a door
static inline float steam_shop(int side, int j) {
  int id = 60 * (side + 1) + j;
  return rnd(id, 2, 81) < .52f ? 3.1f + 1.4f * rnd(id, 3, 81) : 0;
}
// Which way the places along its front are counted: 1 with z. The door stands between two windows
static inline float steam_front_runs(BrickPlace p) { return (p.x > 0) == p.gable ? -1 : 1; }
// side -1 or 1, row 0 at the road, j from the south
static inline float steam_door_z(BrickPlace p) { return p.z + .3f * steam_front_runs(p); }
void steam_street_life(Frame *f);
// from pier to pier; the middle of an arch lies at every x = 20 n, one at x = 0
#define SPAN 20.f
#define SPRING 28.6f     // height where the round heads of the arches begin
#define RIM 8.f          // half the opening of an arch, and the radius of its head
#define HALF_WIDE 4.2f   // half the width of the viaduct
// side: metres to the north of the middle line
static inline V steam_deck(float x, float y, float side) {
  return v3(x - .24254f * side, y, viaduct_z(x) + .97014f * side);
}
void steam_viaduct(Frame *f);
void steam_train(Frame *f);
// from the mouth of chimney number slot, until to
void steam_smoke(
    Frame *f, float x, float y, float z, int slot, float to, float layer, float strength);
// fluid_thread() from a fire that moves
void steam_wisp(Frame *f, V foot, V moves, float size, float wide, float born, float gone, int id);
// white steam under pressure: up at once, all gone .3 s after
void steam_jet(Frame *f, V foot, V moves, float size, float born, float gone, int id);
void steam_veil(Frame *f); // over the town at T 80 to 85
void steam_from_train(Frame *f);
// chimney i begins to rise ...
#define STEAM_STACK_BORN(i) (at(28, 1) + ((i) < 12 ? (i) : (i) - 12) * BEAT)
#define STEAM_STACK_TAKES .6f // ... and so much later its smoke begins
#define STEAM_TRAIN_COMES 73.f
// where the steam hangs that left the engine's chimney so many seconds ago
V steam_train_left(float T, float age, float up);
#define STEAM_WORKS_GONE 88.f // the towers take the place of the works
void steam_hay(Frame *f); // the last harvest, on the fields left of the works (viaduct.c)
int steam_hay_lies(float x, float z);
V steam_hay_floor(float x, float z, V c);
void steam_works(Frame *f);
int steam_yard(float x, float z); // does the made ground of the ironworks lie here (T 67.5 to 89)?
void steam_works_over(Frame *f);
V steam_works_floor(const Spot *s, V c);
