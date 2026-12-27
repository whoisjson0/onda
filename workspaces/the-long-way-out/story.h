// story.h: what the files of this film share.
#pragma once
#include "onda.h"
#include "flight.h"
#include "home.h"
#include "morning.h"
#include "marsh.h"
#include "smoke.h"
#include "rocket.h"
#include "craft.h"
#include "blue.h"
#include "saturn.h"

#define TURN 6.28319f
#define DEGREE .0174533f
#define DEG(a) ((a) * DEGREE)
#define PAPER_WHITE v3(1, .98f, .92f)
#define FPS 24.f
#define BEAT .625f     // seconds; 15 pictures, 96 a minute
#define BAR (4 * BEAT) // 60 pictures

// ---- materials ------------------------------------------------------------------
// Material numbers are stroke seeds: never renumber. 10 to 18 are the probe's (probe.h), 30 and 31
// the rocket's, 34 to 43 stand in marsh.h and smoke.h, 50 to 63 are the worlds' (jupiter.h,
// saturn.h, blue.h); all others are free. The same goes for the rows of Look.ink: 0 stands in
// smoke.h, 4 in saturn.h, 10 to 16 in probe.h, 21 to 30 in rocket.h and marsh.h.
enum { SPACE = GROUND + 1, RINGS = SPACE + 2 };

// For surfaces that draw their own strokes: the engine's then shrink to one even factor, which
// even() takes out again. All `local` corners must be (0,0,0).
#define OWN_STROKES (OWNLIGHT | NEARSIZE | LOCAL | STEADY | NOEDGE | NOCREASE | RIDES)
#define SPACE_MATERIALS                                                                           \
  [SPACE] = {"space", .flags = OWN_STROKES, .gap = -1, .paint = paint_space}

// ---- strokes of our own (space.c) -----------------------------------------------
typedef struct {
  float s, t;   // where this stroke takes its colour: on its middle line; along moved by
                // `own` and, for a round end, by `round`
  float mid;    // the middle of the whole stroke, on s: the same for all of it
  float own;    // its random shift along
  float round;  // how far its end draws back here, away from its middle line; 0 or more
  float r;      // its random number, 0..1
  float ink;    // brightness: overlaps, streaks of the nib
  int row, n;   // which one it is
  int gap;      // a sliver of under-colour shows here
} Stroke;

// s, t: along and across, in the unit of width. length: in widths. ragged: how far strokes reach
// past one another at the edge of a colour, in widths, either way.
// around: after so much s a row meets itself; 0 never; -n: all rows are a spiral of n arms.
Stroke stroke_of(float s, float t, float width, float length, float around, float ragged, int seed);

// The middle of the row that t lies in. A flow that moves each row by itself must find the same row
// as stroke_of() does, so this also moves t off the very edge, where rounding could tip it over.
float row_middle(float *t, float width);

// Strokes are drawn in widths of 1.41 times the powers of two, near a step in both, mixed.
// The seed must not depend on which of the two it is: the second becomes the first at the step.
typedef struct { float width[2], share[2]; } Widths; // the second share is 0 most of the time
Widths widths_for(float want);  // within a factor of 1.41 of it
float ring_noise(float turn, float t, float bumps, int seed); // meets itself after a full TURN
V even(const Frame *f, const Spot *s, V c); // takes the engine's own stroke out of a paint's colour
V half_tone(V c);   // the narrow coat between day and night
V shadow_tone(V c); // where another world's shadow falls

// ---- space ----------------------------------------------------------------------
V paint_space(const Frame *f, Spot *s);
V space_colour(const Frame *f, V d); // the dark in direction d
void backdrop(Frame *f);             // from film.world, when the camera is final
void stars(Frame *f);                // from film.over
// The backdrop hides what lies farther away than it does, 134 to 260 km. This moves such a place
// towards the camera, where it looks the same, and returns by how much sizes there must shrink.
float before_sky(const Frame *f, V *p);

// ---- worlds ---------------------------------------------------------------------
typedef struct { // Jupiter and Io; the other worlds have files of their own
  V at;                // its middle
  float r;
  V north, noon, dusk; // its own directions, see ball_axes(); noon is longitude 0, dusk 90 east
  V sun;               // direction to the light, length 1
  float turn;          // radians it has turned to the east
  int mat;             // its material, whose paint finds the ball by the part's id
} Ball;

// Sets the three directions: the axis, and which longitude looks towards `to`.
void ball_axes(Ball *b, V north, V to, float longitude);
void ball(Frame *f, const Ball *b); // after camera()
V on_ball(const Ball *b, float latitude, float longitude); // direction in the world

// How the strokes run over one spot of a world. All in radians of the ball, along and across are
// directions on it (x: noon, y: dusk, z: north).
typedef struct {
  V along, across;
  float s, t, around, length, ragged; // see stroke_of()
  int seed, oval; // oval: which swirl this is, 0 for none; the world's own business
  // in an oval: in is 0 in the middle, 1 at its edge; round is the way round it, 0..1
  float in, round;
  float width;     // of the strokes, for a world that needs it when it chooses colours
  float latitude;  // neptune.c: of the place itself, radians
} Flow;

// ---- this moment ----------------------------------------------------------------
// Set by the scene functions, read by everything else; begin() in film.c resets it.
enum { MAX_BALLS = 2 };
typedef struct {
  Ball ball[MAX_BALLS];
  int n_balls;
} Now;
extern Now now;

// ---- the parts of the flight ----------------------------------------------------
// Each looks at fly.T itself and draws nothing outside its time. The others are in the headers of
// their files.
void jupiter_scene(Frame *f), io_scene(Frame *f), uranus_scene(Frame *f), neptune_scene(Frame *f),
    triton_scene(Frame *f);
void dark_scene(Frame *f);
void dust(Frame *f);       // from film.over: specks that drift past us

// ---- the dark and the craft in it (dark.c, machine.c) ------------------------------
V in_the_rays(V d, V c);        // the rays of the sun in the look back, over the dark
void dark_over(Frame *f);       // from film.over
void craft_out_there(Frame *f); // the probe from T_MAST_OUT on; before that see craft.h
void craft_lights(Frame *f);    // from film.over: the glints on its record
// A flash that is brightest at T: 0..1. It opens and closes in so many seconds.
float flash_at(float T, float opens, float closes);
// A star of four rays, `size` long in 1/1080 of the picture height; only in film.over.
void drawn_star(Frame *f, V at, float size, V core, V glow);

// ---- looks.c, shots.c, film.c ---------------------------------------------------
enum { N_LOOKS = 1 };
extern const Look looks[N_LOOKS];
enum { N_MATERIALS = 64 };
extern const Material materials_of_film[N_MATERIALS];
void the_flight(Frame *f); // the scene of every chapter
enum { N_SHOTS = 22 };
extern const Shot shots[N_SHOTS];
