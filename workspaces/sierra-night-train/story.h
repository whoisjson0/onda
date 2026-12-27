// story.h: what the files of Sierra Night Train share.
#pragma once
#include "onda.h"

// ---- places along the track, by z -----------------------------------------------
#define CUT_MOUTH 3557.f // a short tunnel mouth just past the start of the viaduct
#define VIADUCT_FROM 3500.f
#define VIADUCT_TO 4140.f
#define GALLERY_FROM 5560.f
#define GALLERY_TO 5860.f
#define TRESTLE_FROM 6060.f
#define TRESTLE_TO 6476.f
#define TUNNEL_FROM 6720.f
#define TUNNEL_TO 7700.f

// the bowl above the line where the first slab breaks off
#define BOWL_X -1372.f
#define BOWL_Z 5010.f

#define TRAIN_LENGTH 204.f
#define CAR_LENGTH 25.5f
#define TRAIN_SPEED 108.f

// ---- materials and inks ---------------------------------------------------------
// Material numbers are stroke seeds: another number is another drawing. 9 is not used.
enum {
  TRAIN = 2,
  CONCRETE,
  STEEL,
  SNOWCAP,
  TREE,
  BUSH,
  ROCK,
  LINING = 10,
  DARK,
  RAIL,
  WHEEL,
  LAMP,
  SLEEPER,
  SLAB,
  N_MATERIALS
};
enum {
  INK_SNOW,
  INK_ROCK,
  INK_SAGE,
  INK_SCRUB,
  INK_BALLAST,
  INK_CONCRETE,
  INK_TREE,
  INK_STEEL,
  INK_POWDER,
  INK_RIVER,
  INK_BUSH,
  N_INKS
};

// ---- the story at this moment ---------------------------------------------------
// Set by the shot's scene function, read by everything else. begin() resets all of it.
enum { NO_SNOW, FIRST_SLOPE, ALONG_THE_LINE }; // which snow is coming down

typedef struct {
  float night; // 1 at night, 0 from sunrise on

  float t;              // seconds into the shot
  int train;            // it is in the picture
  float nose, start;    // z of its nose, now and when the shot began
  int windows_run;      // windows pass too fast to be seen one by one
  float headlight;      // 0..1
  int beam_soft;        // the beam has a soft edge
  int beam_blocked;     // the ground can stand in the beam's way
  int far_lamp;         // the lamp is seen from miles off, always facing us
  V lamp, beam;         // where the headlight is and points
  float shake, shake_t; // the track heaves by this much
  int collapse;         // the trestle falls behind the train
  int tunnel_mouth;     // the camera looks into the tunnel

  int snow;
  // on the first slope: metres down it at first, speed, acceleration, seconds until it starts
  float slide_from, slide_speed, slide_pull, slide_start;
  // along the line: z of the train's tail when the shot began; no snow before wave_from
  float wave_tail, wave_from;
  int wave_wide; // it comes all the way from the bowl

  float clear_trees, clear_rocks; // kept free round the camera's path
  Streaks air;
  int sparks;        // per wheel
  float spark_at[4]; // metres behind the nose; negative for none
} Story;
extern Story now;

// looks.c
extern const Look looks[3];
extern const Material paints[N_MATERIALS];
void hour(Frame *f, float l);         // 0 night, 1 sunrise, 2 gold morning
V moon(void), dawn(void), gold(void); // directions of the light

// terrain.c
float track_x(float z), track_y(float z);
V track(float z, float side, float up); // a point beside the track, as it heaves
float height(float x, float z);
float above(float x, float z, float step, float clear); // clear of everything around x z
int kind(V p, V n);
int hole(V a, V b, V c, V d, float cell);
extern const Lie lies[N_INKS];
V paint_ground(const Frame *f, Spot *s);
void plant(Frame *f);
void tunnel_brow(Frame *f);

// train.c
void train(Frame *f);
void aim_headlight(void);
V paint_train(const Frame *f, Spot *s);
V headlight(const Frame *f, const Spot *s, V c);
void draw_sparks(Frame *f);
void draw_lamps(Frame *f);

// structures.c
void track_box(Frame *f, float z, float side, float up, V half, Part p);
void structures(Frame *f);
void tunnel(Frame *f);
void tunnel_mouth(Frame *f);
void debris(Frame *f); // falling from the trestle

// snow.c
int snow_passed(float x, float z); // has it gone over this point?
float slide_front(float t);        // metres down the first slope
void slide(Frame *f, int blocks);  // the snow on the first slope
void wave(Frame *f, float start);  // slope after slope breaks beside a train from start
void chunk(Frame *f, V p, float r, int seed);
void crack(Frame *f, float done, float open);
void sift(Frame *f, float t, int runs); // loose snow trickling down before the break
void slab(Frame *f, float t);

// shots.c
extern const Shot shots[25];
