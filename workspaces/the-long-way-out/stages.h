// stages.h: how the pieces of the rocket are placed and built. For rocket.c, which holds it all,
// craft.c and fire.c.
#pragma once
#include "rocket.h"

// Seconds of the film. All that let go has been out of the picture since 63.4, and is drawn no more
#define T_LOST 66.f

// Metres: the radius of the stages, the boosters and the Centaur, and heights over the foot of the
// rocket: of the engines' bells, from the lip, which the lowest have at 0, up to the throat
#define R1 1.525f
#define FIRST_THROAT 1.9f
#define BOOSTER_THROAT 2.2f
#define SECOND_LIP 20.7f
#define SECOND_THROAT 23.f
#define CENTAUR_LIP 31.5f
#define CENTAUR_THROAT 32.6f
#define PARTING 39.55f // the lip of the probe's motor; here its truss stands on the Centaur
#define MOTOR_THROAT 39.9f

// A place and three directions. The rocket's own: x to its south booster, y up its body, z to its
// back, all from the foot, in metres. Round the body goes an angle: 0 is x, a quarter turn z.
typedef struct { V o, x, y, z; } Stance;
V on_stance(const Stance *a, V q);      // from its own metres into the world
V along_stance(const Stance *a, V way); // the same for a direction
Stance foot_along(V up, V south); // of a rocket that stands like this
Stance rocket_foot(float T);      // of ours, as it stands at that moment, or would stand
Stance loose_foot(float from);    // for what let go at `from`: it does not sway with ours since
// Leaning by an angle round a point, its top towards `way`, and rolling so much round itself for
// each radian of that. All in its own metres.
Stance leaning(Stance a, V point, V way, float roll, float angle);
// So many metres has what let go at `from` fallen behind by now. It keeps its speed, and the craft
// flies away from it: at `push` metres a second by the springs between them, and ever faster, by
// `pull` m/s2 up to T_SILENCE, then by the burn of the probe's motor. The pull is there at once,
// though the next engine lights only .3 or .4 s later: by then one should see a gap between them.
float left_behind(float from, float push, float pull);

typedef enum { // each has its own pose
  FIRST, SECOND, SOUTH, NORTH, HALF_SOUTH, HALF_NORTH, CENTAUR, MOTOR, N_BODIES
} Body;
typedef enum { // each is painted in its own way
  FIRST_SKIN, SECOND_SKIN, NOSE_SKIN, NOSE_INSIDE, BOOSTER_SKIN, BOOSTER_CONE, SIDE_TANK, BELL,
  BELL_INSIDE, WELL, CENTAUR_SKIN, CENTAUR_TOP, MOTOR_CASE, UNDERSIDE, // turned ones
  FLAT_WHITE, FLAT_DARK, FLAT_STEEL, FLAT_GOLD, N_PIECES               // flat ones
} Piece;
void put_body(Body body, Stance a); // before anything of it is drawn
const Stance *body_at(Body body);

typedef struct { float y, r, lean; } Ring; // lean: metres that its middle lies towards x
// A profile, from the foot up, turned round the axis from one angle to another. `at` may differ
// from the pose of the body. by_radius: its drawing goes by the radius, not by the height.
void turned_body(Frame *f, Body body, Piece piece, const Stance *at, const Ring *ring, int n,
                 int sides, float from, float to, int by_radius);
#define ROUND_BODY(f, body, piece, at, ring)                                                       \
  turned_body(f, body, piece, at, ring, COUNT(ring), 48, 0, 6.28319f, 0)
// a flat-sided block; its strokes run the long way
void body_block(Frame *f, Body body, Piece piece, const Stance *at, V centre, V half);
// a round bar between two points
void body_bar(Frame *f, Body body, Piece piece, const Stance *at, V a, V b, float r);
// a long low casing up the side of a stage in which the cables run
void cable_tunnel(Frame *f, Body body, float turn, float from, float to);
