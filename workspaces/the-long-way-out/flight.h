// flight.h: where everything is at each moment. One camera, one take.
//
// The world's axes stay the same for the whole film: x south, y up, z east, in metres. The craft
// stands at the origin all the time: the middle of the probe's ten-sided body, also while it is
// still inside the rocket's nose. The camera flies round it, everything else moves past.
//
// All of it follows from fly.T alone, the seconds of the film. The film is stored in pieces that
// must join without a trace, so nothing may use f->t, f->u, f->e, f->seconds, f->shot or f->plan.
#pragma once
#include "onda.h"

// ---- what happens when ----------------------------------------------------------
#define T_FIRE 2.5f          // the engines light: a spark, then slow billows; still no sound
#define T_SOUND 3.75f        // the sound arrives: camera, water and reeds shake, birds go up
#define T_LIFT 5.f           // lift-off
#define T_CLOUDS 19.5f       // through a deck of small clouds
#define T_CORE_LIT 34.4f     // the first stage lights between the burning boosters
#define T_BOOSTERS 35.f      // both boosters let go
#define T_STAGE_ONE 40.f     // the first stage falls away
#define T_SECOND_LIT 40.4f   // the second one lights
#define T_NOSE 45.f          // the nose opens: the probe stands there folded
#define T_STAGE_TWO 47.5f    // the second stage falls away
#define T_CENTAUR_LIT 47.8f  // the Centaur lights
#define T_SILENCE 50.f       // its engines stop
#define T_CENTAUR 51.25f     // the Centaur lets go
#define T_KICK 52.5f         // the probe's own motor burns
#define T_BURNT 54.8f        // it is burnt out
#define T_FREE 55.4f         // it falls away: the probe is alone, nothing trembles any more
#define T_TURN 55.8f         // the probe turns its dish home
#define T_TURNED 62.5f       // and stands like this for the rest of the film
#define T_ARMS 56.2f         // both arms swing out
#define T_ARMS_OUT 59.5f
#define T_MAST 58.5f         // the mast grows
#define T_MAST_OUT 62.5f
#define T_RECORD 65.f        // a flash of sun on the golden record
#define T_JUPITER 67.5f      // Jupiter stands beside the record, as large as it
#define T_IO 72.f            // closest to Io
#define T_KING 80.625f       // closest to Jupiter
#define T_PLANE 90.f         // through the plane of Saturn's rings, from the dark to the light
#define T_URANUS_IN 94.1f    // Uranus begins, just outside of the picture
#define T_URANUS 105.f       // closest to Uranus, between it and its rings
#define T_TRITON 113.75f     // closest to Triton
#define T_NEPTUNE 125.05f    // closest to Neptune; the camera turns over and looks back
#define T_ECLIPSE 127.5f     // Neptune hides the sun: a thin ring of light
#define T_ECLIPSE_OVER 131.25f
#define T_FAMILY 135.f       // in one line: Neptune, then Uranus, Saturn, Jupiter, one a beat
#define T_HOME 137.5f        // home flashes
#define T_GLINT 147.5f       // the record glints a last time
#define T_LEAVING 149.f      // the probe flies off into the river of stars
#define T_RUSH 152.5f        // faster and faster, to a light in its heart
#define T_PILLARS 160.f      // the rush ends: before us stand the Pillars of Creation
#define T_STAR 177.5f        // a great star lights up on the last of them
#define T_NAME 185.f         // close to the record again: a light runs along the name on its rim
#define T_NAME_LIT 187.5f    // the name stands there bright
#define T_BACK 189.4f        // the camera falls back, and round to the star
#define T_BLAST 192.5f       // the star's own wave clears the sky
#define T_SWELL 195.6f       // a wave has written a word round it; a big one runs through that
#define T_SWELL_OVER 197.5f  // from here on the picture rests
#define T_END 200.f          // all chapters of shots.c together are as long as this

// ---- one moment -----------------------------------------------------------------
#define EARTH_RADIUS 6.371e6f // metres
#define PROBE_UP 42.5f        // metres from the rocket's foot up to the craft

typedef struct {
  float T;
  // The probe's own directions, as in probe.h: Y where the dish looks, X the science arm,
  // Z = cross(Y, X) the record.
  V X, Y, Z;
  // The rocket's: up its body, towards its south booster, and its back: the west on the pad, the
  // side of the sky when it leans. What has fallen away keeps them after the probe begins to turn.
  // The craft sways and rattles, and until T_FREE the rocket does so with it. The steady ones are
  // the rocket's without that, for what has let go of it.
  V up, south, back;
  V steady_up, steady_south, steady_back;
  float unrest;  // how restless the craft is: 0 calm, 1 a strong engine in thick air, 1.75 at most
  V sun;         // direction to the light, length 1
  float high;    // metres from the sea up to the rocket's foot, 6 on the pad
  float rising;  // metres a second, for smoke and clouds that rush past
  float air;     // how thick the air is here: 1 at the sea, exp(-high / 8000)
  float down;    // metres flown along the ground since the pad, towards `heading`
  V heading;     // level direction of the flight: 10 degrees south of east
  // The pad's map: where the rocket's foot is over it, x south and z east of the pad. y is `high`
  // until 52.4 s; then the craft flies straight on and the round Earth falls away below it.
  V over;
  V middle;      // of the Earth. For what is near use `high` and `over`: they are exact
  V drifting;    // how fast the dust of space moves past us, metres a second: against our way
  float flown;   // metres through space since the probe's own motor, on a way that bends
} Flight;

// This moment; fly_to() sets it. Painting may read it, but call none of the functions below.
extern Flight fly;
Flight flight_at(float T);           // any other moment, for what was left behind. Cheap
V camera_place(float T);             // where the camera is then, if nothing shakes it. Cheap
void fly_to(Frame *f);               // sets fly, f->sun and the camera with its unrest

// From a place on the pad's map to where it is from the craft, near the pad, where the map is flat.
static inline V on_map(V p) {
  return v3(p.x - fly.over.x, p.y - fly.over.y - PROBE_UP, p.z - fly.over.z);
}

// ---- out in space ---------------------------------------------------------------
// In degrees. 0, 0 is straight away from the sun; pitch 90 is the side the dish looks to. These
// directions stand still. The sun does so within a degree, once the Earth is left behind.
V space_dir(float yaw, float pitch);

typedef enum { W_JUPITER, W_IO, W_SATURN, W_URANUS, W_NEPTUNE, W_TRITON, N_WORLDS } Which;
V world_from(Which w);     // from the craft to its middle, in radii of its planet:
                           // Io in those of Jupiter, Triton in those of Neptune
float world_size(Which w); // its own radius, in the same unit
V world_pole(Which w);     // its axis; the rings of Saturn and Uranus lie across it

// Where to draw it, once the camera is set: its middle and its radius in metres. Each is shrunk
// towards the camera, which changes nothing in the picture, and lies between the craft and the
// sheet of the sky, the one that stands in front nearer than the other. 0 when it is smaller than
// .4 of a pixel or not part of this stretch of the film.
int world_place(const Frame *f, Which w, V *at, float *r);

// ---- the nebula -----------------------------------------------------------------
// The film ends between the Pillars of Creation. Where we are in the nebula at T: x to the right,
// y up, z ahead, along space_dir(90, 0), (0, 90) and (0, 0), in heights of its great pillar, which
// stands near 0. This has nothing to do with the metres round the craft. Until T_LEAVING it lies
// 3600 heights before us, smaller than a pixel.
V nebula_place(float T);
