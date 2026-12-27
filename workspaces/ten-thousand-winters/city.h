// city.h: the city of light, and what is left of it.
// city.c: the plan, the parts in order, the ground · towers.c: towers, cranes, ruins · street.c:
// the avenue, its mirror, signs, cars, people, the neon, rain · glow.c: the carpet of light over
// the valley, fireworks
#pragma once
#include "valley.h"
enum {
  CITY_FRONT = CITY0, CITY_ROOF, CITY_FRAME, CITY_CRANE, CITY_NEON, CITY_CAR, CITY_LAMP,
  CITY_SMALL = CITY0 + 9, CITY_STREET, CITY_SIGN, CITY_TRAM, CITY_STREAK, CITY_CROWN, CITY_LEDGE,
  CITY_WATER, CITY_HEAP, CITY_SPLASH
};
V city_paint_front(const Frame *f, Spot *s);
V city_paint_roof(const Frame *f, Spot *s);
V city_paint_frame(const Frame *f, Spot *s);
V city_paint_neon(const Frame *f, Spot *s);
V city_paint_car(const Frame *f, Spot *s);
V city_paint_lamp(const Frame *f, Spot *s);
V city_paint_small(const Frame *f, Spot *s);
V city_paint_street(const Frame *f, Spot *s);
V city_paint_sign(const Frame *f, Spot *s);
V city_paint_tram(const Frame *f, Spot *s);
V city_paint_streak(const Frame *f, Spot *s);
V city_paint_crown(const Frame *f, Spot *s);
V city_paint_ledge(const Frame *f, Spot *s);
V city_paint_water(const Frame *f, Spot *s);
V city_paint_heap(const Frame *f, Spot *s);
V city_paint_splash(const Frame *f, Spot *s);
#define CITY_MATERIALS                                                                         \
  [CITY_FRONT] = {"tower", .flags = LIFTS | CASTS | STEADY, .haze = .7f,                       \
                  .paint = city_paint_front},                                                  \
  [CITY_ROOF] = {"flat roof", .flags = LIFTS | CASTS, .haze = .7f, .paint = city_paint_roof},  \
  [CITY_FRAME] = {"steel frame", .flags = LIFTS | CASTS | STEADY | NOCREASE, .haze = .7f,      \
                  .paint = city_paint_frame},                                                  \
  [CITY_CRANE] = {"crane", .flags = LIFTS | CASTS | NOCREASE, .haze = .7f,                     \
                  .paint = city_paint_frame},                                                  \
  [CITY_NEON] = {"neon", .flags = NEARSIZE | HAZENOW | OWNLIGHT | EVEN | NOEDGE | NOCREASE,    \
                 .gap = -1, .paint = city_paint_neon},                                         \
  [CITY_CAR] = {"car", .flags = NEARSIZE | HAZENOW | CASTS | STEADY | NOCREASE,                \
                .paint = city_paint_car},                                                      \
  [CITY_LAMP] = {"street lamp", .flags = NEARSIZE | HAZENOW | OWNLIGHT | NOEDGE | NOCREASE,    \
                 .paint = city_paint_lamp},                                                    \
  [CITY_SMALL] = {"house of the suburbs", .flags = LIFTS | STEADY | NOEDGE | NOCREASE,         \
                  .paint = city_paint_small},                                                  \
  [CITY_STREET] = {"avenue", .flags = NEARSIZE | HAZENOW | STEADY | EVEN | NOEDGE | NOCREASE,  \
                   .gap = -1, .paint = city_paint_street},                                     \
  [CITY_SIGN] = {"lit sign", .flags = NEARSIZE | HAZENOW | STEADY | OWNLIGHT | NOCREASE,       \
                 .paint = city_paint_sign},                                                    \
  [CITY_TRAM] = {"tram", .flags = NEARSIZE | HAZENOW | CASTS | STEADY | NOCREASE,              \
                 .paint = city_paint_tram},                                                    \
  [CITY_STREAK] = {"mirrored lamp", .flags = NEARSIZE | HAZENOW | STEADY | EVEN | OWNLIGHT |   \
                   NOEDGE | NOCREASE, .gap = -1, .paint = city_paint_streak},                  \
  [CITY_CROWN] = {"lit crown", .flags = LIFTS | OWNLIGHT | NOEDGE | NOCREASE,                  \
                  .paint = city_paint_crown},                                                  \
  [CITY_LEDGE] = {"ledge and pier", .flags = LIFTS | CASTS, .haze = .7f,                       \
                  .paint = city_paint_ledge},                                                  \
  [CITY_WATER] = {"river of the city", .flags = LIFTS | NOEDGE | NOCREASE, .along = {1, 0, 0}, \
                  .across = {0, 0, 1}, .nib = 9, .length = 10, .gap = .15f, .haze = .5f,       \
                  .paint = city_paint_water},                                                  \
  [CITY_HEAP] = {"heap of rubble", .flags = LIFTS | CASTS | ROUND | NOCREASE, .haze = .7f,     \
                 .paint = city_paint_heap},                                                    \
  [CITY_SPLASH] = {"water thrown up", .flags = NEARSIZE | HAZENOW | LOCAL | ROUND | NOEDGE |   \
                   NOCREASE, .along = {0, 1, 0}, .across = {1, 0, 0}, .nib = 7, .length = 7,   \
                   .gap = -1, .paint = city_paint_splash}

// when the towers along the avenue begin to climb at this place: brick and gas make room
float city_front_born(float z);

// ---- between the files of the city --------------------------------------------------------------
// The avenue is x = 0. Along it lots of 42.5 m, two to a block; between two blocks a cross street
// of 14 m.
#define CITY_LOT 42.5f
#define CITY_FIRST_Z -840.f
#define CITY_LOTS 12          // 0..11, z -840 to -330
#define CITY_FRONT_X 22.f     // house fronts of the avenue
#define CITY_COLUMN 58.f      // from one street beside the avenue to the next
#define CITY_STOREY 3.6f
#define CITY_OUT 102.5f       // 42.1: everything goes dark
#define CITY_LAMPS 19
// street lamps stand at z = -832 + 28 i, x = +-16.5, the light at +-13.7, 9.3 m up
#define CITY_LAMP_STEP 28.f
static inline int city_burning(void) { return now.T < CITY_OUT; }
// the power cut runs towards us through 41.4, district by district, the avenue last
float city_out_at(float x, float z);
static inline int city_lit(V p) { return now.T < city_out_at(p.x, p.z); }

float city_front_height(int side, int lot);
float city_lot_born(int side, int lot);
static inline int city_front_id(int side, int lot) { return 88 + (side + 1) * 50 + lot; }
float city_lamp_born(float z);
float city_road_born(float z); // when the asphalt gets there, and how far it has come at x
float city_road_end(float x);
// The front of a tower at u metres along it and y up. metre: pixels of a metre there; lit_to:
// storeys that have light
V city_window(int id, float u, float y, float metre, float lit_to, int *shines);
// a colour that comes out as it is after coat() has tinted it
V city_as_light(const Frame *f, const Spot *s, V c);
float city_kneels(void);
// height of the world of the roof under the neon sign now; 0: only the heap is left
float city_signed_roof(void);
// up to which height of the world this front stands now, whole:
float city_front_high(int side, int lot);
// without its torn top; 0 before it is begun and when only the heap is left
// metres from the middle of the avenue to its wall at
float city_wall_at(int side, float z, float y);
// this height of the world, 0: no wall there
#define CITY_ISLAND 5.6f // the round island of the stone, its kerb
// e: -1 left, 1 right
static inline V city_island_lamp(int e) { return add(STONE_AT, v3(4.3f * e, 4.6f, -2.4f)); }
static inline int city_island_lit(void) { return now.T > 88 && city_lit(STONE_AT); }
float city_road_gap(float x, float z);     // metres to the kerb of the nearest road of the carpet
// of tower i: middle x and z, half width, half depth, turn; 0: no more
int city_tower_plan(int i, float plan[5]);
V city_flash(V p);                                   // the light the fireworks throw on a place now

void city_plan_towers(void);
void city_towers(Frame *f);
void city_towers_over(Frame *f);
void city_street(Frame *f);
void city_street_over(Frame *f);
void city_plan_carpet(void);
void city_carpet(Frame *f);
void city_carpet_over(Frame *f);
void city_fireworks(Frame *f);
V city_carpet_floor(const Frame *f, const Spot *s, V c);
