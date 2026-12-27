// squirrel.h: the hero. Fill in a Squirrel and draw it with squirrel().
// All 0 is: he sits at rest in v3(0, 0, 0) and looks along +z. Angles are radians.
#pragma once
#include "limbs.h"

// ---- materials and colours ------------------------------------------------------
enum { // 40 to 49 of film.materials
  SQ_BODY = 40, SQ_TAIL, SQ_EAR, SQ_EYE, SQ_LID, SQ_NOSE, SQ_CLAW, SQ_NUT, SQ_CUP, SQ_SOIL
};
enum { // rows 24 to 31 of Look.ink
  SQ_FUR = 24, SQ_CREAM, SQ_DARK, SQ_PINK, SQ_RIM, SQ_BROWN, SQ_SCALES, SQ_EARTH
};
V squirrel_paint(const Frame *f, Spot *s);

#define SQ_MOVES (ROUND | LOCAL | NEARSIZE | NOCREASE)
#define SQ_LINES .along = {0, 1, 0}, .across = {1, 0, 0}, .paint = squirrel_paint
// for the film's materials: static const Material materials[] = {..., SQUIRREL_MATERIALS};
#define SQUIRREL_MATERIALS                                                                        \
  [SQ_BODY] = {"squirrel", SQ_FUR, SQ_MOVES, .gap = .4f, SQ_LINES},                               \
  [SQ_TAIL] = {"squirrel's tail", SQ_FUR, SQ_MOVES, .gap = .4f, SQ_LINES},                        \
  [SQ_EAR] = {"squirrel's ears", SQ_FUR, SQ_MOVES, .gap = -1, SQ_LINES},                          \
  [SQ_EYE] = {"squirrel's eyes", SQ_DARK, SQ_MOVES | STEADY, .gap = -1, SQ_LINES},                \
  [SQ_LID] = {"skin round his eyes", SQ_CREAM, SQ_MOVES | STEADY, .gap = -1, SQ_LINES},           \
  [SQ_NOSE] = {"squirrel's nose", SQ_PINK, SQ_MOVES, .gap = -1, SQ_LINES},                        \
  [SQ_CLAW] = {"squirrel's claws", SQ_DARK, SQ_MOVES, .gap = -1, SQ_LINES},                       \
  [SQ_NUT] = {"acorn", SQ_BROWN, SQ_MOVES | CASTS, .gap = -1, SQ_LINES},                          \
  [SQ_CUP] = {"acorn's cup", SQ_SCALES, SQ_MOVES | CASTS, .gap = -1, SQ_LINES},                   \
  [SQ_SOIL] = {"dug earth", SQ_EARTH, ROUND | LOCAL | NEARSIZE | CASTS, .gap = -1, SQ_LINES}

// Ink rows; put one of them into each Look: .ink = {..., SQUIRREL_DAY}
#define SQUIRREL_DAY                                                                              \
  [SQ_FUR] = {{1, .44f, .13f}, {.90f, .25f, .15f}, {.55f, .12f, .32f}},                           \
  [SQ_CREAM] = {{1, .95f, .82f}, {.99f, .80f, .68f}, {.74f, .50f, .66f}},                         \
  [SQ_DARK] = {{.19f, .07f, .20f}, {.19f, .07f, .20f}, {.15f, .05f, .20f}},                       \
  [SQ_PINK] = {{.97f, .62f, .52f}, {.84f, .40f, .44f}, {.50f, .18f, .36f}},                       \
  [SQ_RIM] = {{1, .62f, .24f}, {.98f, .38f, .18f}, {.68f, .18f, .34f}},                           \
  [SQ_BROWN] = {{.86f, .58f, .22f}, {.64f, .35f, .20f}, {.36f, .16f, .30f}},                      \
  [SQ_SCALES] = {{.56f, .40f, .26f}, {.40f, .24f, .26f}, {.24f, .11f, .28f}},                     \
  [SQ_EARTH] = {{.62f, .38f, .26f}, {.46f, .25f, .27f}, {.28f, .13f, .30f}}
#define SQUIRREL_LOW_SUN                                                                          \
  [SQ_FUR] = {{1, .50f, .10f}, {.94f, .23f, .14f}, {.50f, .10f, .36f}},                           \
  [SQ_CREAM] = {{1, .91f, .66f}, {1, .66f, .50f}, {.66f, .38f, .66f}},                            \
  [SQ_DARK] = {{.19f, .06f, .20f}, {.19f, .06f, .20f}, {.14f, .04f, .22f}},                       \
  [SQ_PINK] = {{1, .60f, .42f}, {.86f, .34f, .38f}, {.46f, .15f, .38f}},                          \
  [SQ_RIM] = {{1, .74f, .24f}, {1, .40f, .16f}, {.66f, .16f, .38f}},                              \
  [SQ_BROWN] = {{.94f, .60f, .18f}, {.68f, .33f, .20f}, {.36f, .14f, .34f}},                      \
  [SQ_SCALES] = {{.62f, .40f, .22f}, {.44f, .22f, .26f}, {.24f, .10f, .30f}},                     \
  [SQ_EARTH] = {{.70f, .38f, .22f}, {.50f, .22f, .28f}, {.28f, .11f, .34f}}
#define SQUIRREL_WINTER_NIGHT                                                                     \
  [SQ_FUR] = {{.86f, .34f, .32f}, {.60f, .20f, .38f}, {.33f, .11f, .38f}},                        \
  [SQ_CREAM] = {{.82f, .82f, 1}, {.58f, .54f, .90f}, {.36f, .28f, .66f}},                         \
  [SQ_DARK] = {{.10f, .05f, .24f}, {.10f, .05f, .24f}, {.08f, .04f, .22f}},                       \
  [SQ_PINK] = {{.76f, .46f, .62f}, {.54f, .28f, .54f}, {.32f, .14f, .44f}},                       \
  [SQ_RIM] = {{.98f, .52f, .42f}, {.72f, .28f, .42f}, {.42f, .15f, .42f}},                        \
  [SQ_BROWN] = {{.62f, .42f, .50f}, {.42f, .25f, .44f}, {.24f, .12f, .36f}},                      \
  [SQ_SCALES] = {{.40f, .32f, .50f}, {.27f, .19f, .42f}, {.16f, .09f, .33f}},                     \
  [SQ_EARTH] = {{.42f, .30f, .50f}, {.30f, .18f, .42f}, {.18f, .09f, .33f}}

// ---- him ------------------------------------------------------------------------
enum { SQ_NOTHING, SQ_IN_PAWS, SQ_IN_MOUTH, SQ_LOOSE }; // where his acorn is

typedef struct {
  // where he is
  V at;          // the ground under the middle of him; higher when he is in the air or on a branch
  float heading; // which way he faces: 0 along +z, a quarter turn (1.571) along +x
  float size;    // [1] then he sits 3 m high, 3.6 m with the ears
  float (*ground)(float x, float z); // the film's height; his feet find it [flat, at at.y]
  int detail;    // 1 far, 2 middle, 3 near [by how close the camera comes to `at`]
  int rides;     // 1: the camera travels with him, so he is not smeared (RIDES)

  // what the whole of him does: 0 to 1, may be mixed. When all are 0 he sits
  float stand;   // up tall on his hind legs, paws hanging
  float sink;    // slumps: back round, head low, tail on the ground
  float down;    // bends down, paws on the ground before him
  float run;     // in bounds, stride says where in the bound
  float dig;     // head down, tail up, paws at work, scrapes says where they are
  float reach;   // on all fours, neck stretched forward and low
  float recoil;  // thrown back, tail bristling
  float leap;    // frisks: in the air for joy, hind legs kicked out (raise `at` too)
  float sleep;   // curled up in a ring, the tail round his nose
  float perch;   // on a branch that runs the way he faces: feet together, toes round it (give him
                 // its top as `ground`), the tail hangs down at his side
  float stride;  // counts bounds: one more for every SQ_BOUND metres
  float scrapes; // counts strokes of digging, right and left paw in turn
  float squash;  // 1 pressed down, -1 stretched up
  float breath;  // counts breaths

  // head, ears, eyes
  float turn, nod, tilt; // to his right, down, right ear down
  float twist;           // turns the chest too, to his right
  float blink;           // 1 shut
  float wide;            // 1 eyes wide open
  float ears;            // 1 laid back, -1 pricked
  float droop;           // 1 ears hang to the side
  float flick[2];        // one ear alone is turned aside, left and right: -1 to 1

  // tail
  float tail_up;     // 1 straight up behind him, -1 down
  float tail_side;   // to his right
  float tail_curl;   // the tip rolls out further; -1 open
  float tail_wave;   // counts slow waves running to the tip...
  float tail_waving; // ...and how large they are, 0 to 1
  float puff;        // 1 bristles
  float tail_late[2][8]; // how far each part is behind the body: up, to his right; degrees. The
                         // performances set it, so that the tail follows and never leads

  // paws and acorn
  V paw[2];        // left and right paw moved by so much: x right, y up, z ahead
  float grasp;     // 1: his paws are round an acorn that he does not hold yet, or no longer
  float scratch;   // his right paw is at his ear...
  float scratches; // ...and counts strokes there
  int left;        // 1: he scratches with his left paw
  int holds;       // SQ_NOTHING, SQ_IN_PAWS, SQ_IN_MOUTH, SQ_LOOSE
  float acorn_turn, acorn_tip; // how it is turned in the paws: round itself, over
  V acorn_at, acorn_up;        // where a loose one is (the film's own directions)

  // digging: he works at a spot SQ_SPOT before him
  float dirt;      // seconds he has been throwing earth [0: none]
  float dirt_end;  // it stops after so many
  float heap;      // 0 to 1: earth lying round the hole
  float hole;      // 0 to 1: how open it is; heap without hole is a small mound
} Squirrel;

void squirrel(Frame *f, Squirrel s); // with his acorn and his earth. Call camera() before it

#define SQ_BOUND 9.f  // metres one whole bound carries him: stride = metres / SQ_BOUND
#define SQ_SPOT 2.25f // metres before `at`: where he digs, for size 1

// ---- things of his --------------------------------------------------------------
// at: its middle. up: towards the cup. size: 1 is half a metre long
void acorn(Frame *f, V at, V up, float size);
// Clods thrown up from a spot, falling behind it. t: seconds since the first; end: when it stops
void flying_earth(Frame *f, V from, float heading, float t, float end, float size,
                  float (*ground)(float x, float z));
// The earth he leaves: a heap round a hole, or with hole 0 a small mound. Both 0 to 1
void dug_earth(Frame *f, V at, float heap, float hole, float size,
               float (*ground)(float x, float z));

// ---- points on him, for the camera and for what he touches ----------------------
V squirrel_top(Squirrel s);     // the top of his head
V squirrel_nose(Squirrel s);
V squirrel_mouth(Squirrel s);
V squirrel_eyes(Squirrel s);    // between them
V squirrel_paws(Squirrel s);    // between them
V squirrel_spot(Squirrel s);    // on the ground before him, where he digs

// ---- performances ---------------------------------------------------------------
// Give him a place (at, heading, size, ground) and the seconds since it began, then draw what comes
// back. Before 0 and after the end he holds the first and the last moment, but breathes and blinks.
Squirrel squirrel_sits(Squirrel s, float t); // breathes, blinks, twitches ears and tail
Squirrel squirrel_sleeps(Squirrel s, float t);
// `at` is where he is now, metres how far he has run. joy: 0 to 1, higher and livelier
Squirrel squirrel_runs(Squirrel s, float metres, float joy);

Squirrel squirrel_hit(Squirrel s, float t); // an acorn falls on his head; he takes and sniffs it
#define SQ_HIT_SECONDS 7.5f
#define SQ_HIT_STRIKES .5f // it hits him
#define SQ_HIT_TAKES 3.9f  // he has it in his paws
#define SQ_HIT_SNIFFS 5.9f

Squirrel squirrel_hides(Squirrel s, float t); // digs, pushes it in, covers and pats it, bounds off
#define SQ_HIDE_SECONDS 6.f
#define SQ_HIDE_DROPS 1.75f
#define SQ_HIDE_PATS 2.85f // first of three
#define SQ_HIDE_LOOKS 3.75f
#define SQ_HIDE_LEAVES 4.95f

Squirrel squirrel_gives_up(Squirrel s, float t); // stands, looks, scratches his head, sinks down
#define SQ_LOSS_SECONDS 7.6f
#define SQ_LOSS_SCRATCHES 3.6f
#define SQ_LOSS_SINKS 5.2f

Squirrel squirrel_finds(Squirrel s, float t); // begins sunken, with his back to the sprout
#define SQ_FIND_SECONDS 8.3f
#define SQ_FIND_NOTICES 1.f
#define SQ_FIND_TOUCHES 4.6f
#define SQ_FIND_JUMPS 6.3f
V squirrel_sprout(Squirrel s); // where the leaf is that he touches; s as given to squirrel_finds

Squirrel squirrel_lets_go(Squirrel s, float t); // on a branch: looks at his acorn, up, lets it fall
#define SQ_DROP_SECONDS 7.f
#define SQ_DROP_FALLS 4.4f
