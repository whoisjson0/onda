// valley.h: the valley and its clock. Every part builds on this.
// Metres, seconds, degrees where it says so. x east, y up, z north.
#pragma once
#include "onda.h"

// ---- the clock --------------------------------------------------------------------
#define BEAT .625f
#define BAR 2.5f
#define FILM_SECONDS 120.f // the story's length: how far now.T runs
#define SHOWN_SECONDS 132.5f // the film as it is shown: T lingers near the end (film.c)
static inline float at(float bar, float beat) { return (bar - 1) * BAR + (beat - 1) * BEAT; }

typedef struct { // what time it is, worked out from the picture's number before anything is drawn
  float T;         // seconds of the story, 0 to 120
  float run;       // seconds of the film as it is shown, from the loop point: 0 to 66 after the
                   // beginning, -66 to 0 before the end. For what moves by itself while T lingers
  float ice_front; // z where the glacier ends now (5000 and more: gone)
  float snow;      // 0..1 how much snow lies: 1 at T 0, gone at 12, back from 112.5, 1 from 117
  float wet;       // 0..1 rain on the streets, T 85 to 102.5, dry again at 109
  // 0 day, 1 night: T 79 to 88 rising, 1 until 115, then falling to .6 at 120 and to 0 by T 11
  float night;
  float lamps;     // 0..1 how much of the electric light burns: 34.1 on; 0 from 42.1 on
  float moss;      // 0..1 how far the green has come back: from 44.1 on, 1 at 47.1
  float wind;      // seconds, for things that sway: runs on, the same at T 0 and 120
} Now;
extern Now now;

// 0 before born, 1 after born + takes, 8% too far on the way
float rise(float born, float takes);
float ease(float from, float to);                // 0 before, 1 after, soft at both ends
// rise(born), then back to 0 from gone to gone + leaves
float life(float born, float takes, float gone, float leaves);

// ---- the places ---------------------------------------------------------------------
#define STONE_AT v3(0, 3, -420)
#define ROCK_TOP 70.f
// foot of the spire's axis; the nave runs east from here to x = 160
#define MINSTER_AT v3(60, 0, -120)
#define SPIRE_TOP 118.f
#define BRIDGE_AT v3(0, 0, -272)   // middle of the river under the old road (the road is x = 0)
#define MILL_AT v3(-80, 0, -217)   // middle of the house, on the right bank
// roof of the tower with the neon sign, at the river's quay (26 by 26 m, z -331 to -305)
#define SIGN_AT v3(30, 86, -318)
#define DECK_Y 42.f                // rails of the viaduct
static inline float viaduct_z(float x) { return -870 + .25f * x; } // its middle line

// height of the ground that never changes, river bed included
float ground_at(float x, float z);
V ground_up(float x, float z);                   // direction it faces, taken over 4 m
// metres from the river's middle line, always positive
float river_at(float x, float z);
// metres downstream of the nearest place on it, from the glacier
float river_along(float x, float z);
float water_level(float z);
int in_old_town(float x, float z);               // inside the river's bend and the later wall

// How tall the wood stands here now, 0 none .. 1 grown: its waves, the clearings of every age, its
// return at the end. The one truth about trees for wood, land and folk
float wood_at(float x, float z);

// ---- the camera's way ------------------------------------------------------------------
void flight(Frame *f);                           // sets the camera for now.T
V eye_at(float T); // T here is the clock of the film as it is shown; the same up to 116.1
// how near the camera ever comes to this place, in the whole film
float nearest(float x, float y, float z);

// ---- light ------------------------------------------------------------------------------
void daylight(Frame *f);                         // look, sun, sunline, fog and shadows for now.T
// colour of a thing in the light of the moment (c: in white light), snow and moss on it
V coat(const Frame *f, const Spot *s, V c);
// 0..1: is this stroke under snow? (faces up, now.snow, its own luck)
float snow_on(const Spot *s);

// ---- materials: each part has a block of numbers -------------------------------------------
enum {
  LAND0 = 2, ICE0 = 10, STONE0 = 20, WOOD0 = 30, FOLK0 = 42, CASTLE0 = 58, MINSTER0 = 72,
  TOWN0 = 90, STEAM0 = 112, CITY0 = 136, SKY0 = 170
};

#define DARKEST 103.3f // the land is black: here changes what nobody may see change

// ---- the parts -----------------------------------------------------------------------------
void land_scenery(Frame *f), ice_scenery(Frame *f), stone_scenery(Frame *f), wood_scenery(Frame *f),
    folk_scenery(Frame *f), castle_scenery(Frame *f), town_scenery(Frame *f),
    city_scenery(Frame *f);
void land_world(Frame *f), ice_world(Frame *f), stone_world(Frame *f), wood_world(Frame *f),
    folk_world(Frame *f), castle_world(Frame *f), minster_world(Frame *f), town_world(Frame *f),
    steam_world(Frame *f), city_world(Frame *f), sky_world(Frame *f);
void ice_over(Frame *f), minster_over(Frame *f), town_over(Frame *f), steam_over(Frame *f),
    city_over(Frame *f), sky_over(Frame *f);
V wood_floor(const Frame *f, const Spot *s, V c), folk_floor(const Frame *f, const Spot *s, V c),
    castle_floor(const Frame *f, const Spot *s, V c),
    minster_floor(const Frame *f, const Spot *s, V c),
    town_floor(const Frame *f, const Spot *s, V c), steam_floor(const Frame *f, const Spot *s, V c),
    city_floor(const Frame *f, const Spot *s, V c);
