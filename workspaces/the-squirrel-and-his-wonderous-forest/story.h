// story.h: what the files of this film share.
#pragma once
#include "squirrel.h"

// ---- materials and inks ---------------------------------------------------------
// Material numbers are stroke seeds: never renumber, add at the end. 40 to 49 are the squirrel's.
enum {
  BARK = GROUND + 1, // the old oak's wood
  OAK_LEAF,          // its crown
  LOOSE_LEAF,        // leaves in the air and on the ground
  EARTH,             // mounds, clods
  STONE,
  SNOW, // lying on boughs
  HOLLOW,
  STEM,
  SPROUT,           // the first leaves of a young tree
  CROWN,            // a young tree's
  WOOD,             // a young tree's trunk
  BLADE = WOOD + 2, // grass close to the camera; the number between is free
  PRINT,            // of his feet in the snow
  MIST,
  BIRD,
  N_MATERIALS = SQ_SOIL + 1
};
// Rows of Look.ink. 24 to 31 are the squirrel's.
enum {
  INK_GRASS,
  INK_PATCH, // where something else grows between the grass
  INK_EARTH,
  INK_ROCK,
  INK_SNOW,
  INK_BARK,
  INK_LEAF,
  INK_LEAF2,
  INK_SPROUT,
  INK_POWDER, // dust, mist
  INK_TEAL,   // from here on: the young trees' crowns
  INK_MINT,
  INK_GOLD,
  INK_PINK,
  INK_VIOLET,
  INK_GREEN,
  // the same colours again for land whose strokes lie flat, in two directions
  INK_GRASS_A,
  INK_GRASS_B,
  INK_PATCH_A,
  INK_PATCH_B,
  INK_SNOW_A,
  INK_SNOW_B,
  N_INKS
};

// ---- the story at this moment ---------------------------------------------------
// Set by the shot's scene function, read by everything else. begin() resets all of it.
typedef struct {
  float t;     // seconds into the shot
  float snow;  // 0 none, .3 patches, 1 everything is white
  V eye;       // where the camera is halfway through the shot
  float grass; // how high it grows near the camera, metres; 0: none is built
  float grass_reach;
  float fallen; // leaves lying under the oak, 0..1
  V bare;       // no grass round this spot...
  float bare_r; // ...as far as this
  V bare_way;   // and none along a track that leads through the spot this way [0: only the spot]
  V thaw;       // here the snow has melted, as far as...
  float thaw_r;
  V step[5]; // he has hopped from the first to the last: tracks in the snow
  int steps;
  V him;          // where he is
  V his_light;    // where the light on him comes from [0: the sun, like everything]
  float leaf;     // how much of the oak's crown is out, 0..1
  float bark;     // how fine its bark is: 1, more when the camera comes close
  int his_branch; // the one he sits on in the end has grown
  int misty;      // the valleys are full of mist
  float buds;     // share of its twigs that have one, 0..1
  float glow;     // light in the hole, 0..1
  float close;    // haze for close shots: full this far away; 0 leaves the engine's
  float mounds;   // 0 to 1: how many of his acorns are in the ground
  float mound_size;
  float year;       // age of the forest
  float reach;      // it stands as far as this from the oak
  int still_forest; // it does not grow in this shot: built once
  int flakes;
  struct {
    V middle, half, wind;
    int count;
    float size;
  } leaves; // falling
} Story;
extern Story now;

// looks.c
enum {
  AUTUMN,
  DUSK,
  NIGHT,
  SPRING,
  YEAR_SPRING, // the seasons as the forest grows
  YEAR_SUMMER,
  YEAR_AUTUMN,
  YEAR_WINTER,
  WONDER,
  N_LOOKS
};
extern const Look looks[N_LOOKS];
extern const Material materials_of_film[N_MATERIALS];
void mood(Frame *f, int a, int b, float k); // colours between two looks
V sun_at(float hour);                       // it rises at 6 at -x and sets at 18 at +x
V film_light(const Frame *f, const Spot *s, V c);

// land.c
float height(float x, float z);
V on_ground(float x, float z, float up);
int kind(V p, V n);
extern Lie lies[N_INKS];
void lay_strokes(V view); // for a camera that looks this way
V paint_ground(const Frame *f, Spot *s);
void land_scenery(Frame *f);
void copy_land_inks(Frame *f);

// oak.c
void oak(Frame *f);
V oak_hole(void);       // the middle of the hole in its trunk
V oak_hole_faces(void); // the way it looks out
#define LOOKOUT -1.2f   // the way he faces on its highest branch...
V oak_seat(void);       // ...where he sits there
float oak_seat_height(float x, float z);
enum { SILL = 60000 }; // ids of the snow on the edge of the hole start here
enum { LEAF_FAR, LEAF_OAK, LEAF_ROUND };
void flat_leaf(Frame *f, V foot, V d, V n, float l, V light, int shape, Part part);
V paint_bark(const Frame *f, Spot *s);
V paint_oak_leaf(const Frame *f, Spot *s);

// forest.c
#define ACORNS 180     // so many we see him hide
#define FIELD_X -150.f // the first of them lies here
#define FIELD_Z -190.f
#define FIRST 55 // this one comes up first
#define FIRST_X -90.f
#define FIRST_Z -205.f
#define SECOND 4 // this one shoots up beside him as he runs
#define SECOND_X -141.7f
#define SECOND_Z -198.4f
#define HIDE_PACE .52f // he gets faster and faster
typedef struct {
  int number;
  float x, z;
  float luck;   // 0 to 1, its own
  float hidden; // when he hides it, 0 to 1 of the time he takes for all
  float year;   // when it comes up, counted from the first spring
  float tall;   // metres when it is grown; 0: it never comes up
  int ink;
} Place;
Place place(int i);
void leaf(Frame *f, V foot, V d, V up, float l, float open, float bend, float round, Part part);
void sprout(Frame *f, V foot, float grown, float size, float facing, float press, int seed);
V sprout_leaf(float size, float facing);
void sapling(Frame *f, const Place *p, float up, float k, float size);
void old_mound(Frame *f, V foot, float size, int seed);
void mounds(Frame *f, float done, float size);
void forest(Frame *f, float year, float reach, int still, int flags);
void forest_shadows(Frame *f, float year, float reach); // flat discs that face the sun

// air.c
void falling_leaves(Frame *f, V middle, V half, V wind, int count, float size, int seed);
void startled_birds(Frame *f, V from, V way, float t, int count, float size);
void mist(Frame *f);
void falling_snow(Frame *f, float reach, int count, V wind, V colour); // only in film.over

// shots.c
enum { N_SHOTS = 11 };
extern const Shot shots[N_SHOTS];
