// fire.h: the flames of the rocket's engines, sparks and small bits.
#pragma once
#include "stages.h"

void fire_begin(void); // once a picture, before the others

typedef enum { BOOSTER_FIRE, WHITE_BURST, GOLDEN_FIRE, ICE, FIRE_KINDS } Fire_kind; // its colours

// A nozzle: o is the middle of its end, it blows against y. The gas flies on as it left it, so a
// flame needs to know how the nozzle stood a moment ago: at[i] is for the gas that has been under
// way for i * PAST_STEP seconds.
enum { PAST = 64 };
#define PAST_STEP (1 / 32.f)
void nozzle_past(Stance at[PAST], V nozzle); // of one that is fixed to the rocket, at that place

// The dense flame of a solid motor: four coats, one inside the other.
typedef struct {
  const Stance *at; // of the nozzle, PAST of them
  float mouth;      // radius there
  float far, wide;  // metres: how long it is, and its greatest radius
  float flare;      // 0: it leaves the nozzle straight, 1: in thin air it bursts open at once
  float bend;       // it starts out slanting by this tangent towards x, and straightens
  float deck;       // metres to a floor on which it spreads [none]
  float lit, out;   // seconds of the film: when it lights; when it ends and runs away [never]
  int strokes;      // round one coat [18, the most]
  Fire_kind kind;
  int seed;
} Solid_flame;
void solid_flame(Frame *f, const Solid_flame *b);

// The clear flame of a liquid engine in thin air: long pointed strokes that one sees through, in
// three cones, one inside the other.
typedef struct {
  const Stance *at; // as above
  float mouth, far; // radius of the nozzle's end; metres
  float open;       // tangent of the widest cone's angle
  V colour[3];      // from the middle out
  float solid;      // how much a stroke covers
  float lit, out;   // seconds of the film, as above
  int petals, seed; // petals: of one cone
} Clear_flame;
void clear_flame(Frame *f, const Clear_flame *b);

// The gas of such an engine: in thin air it opens into a wide cone, lit by the sun, so thin that
// one sees it only as long streaks. All of them shoot back at one speed and thin out far behind.
typedef struct {
  const Stance *at;     // as above
  float mouth;          // radius of the nozzle's end
  float open;           // tangent of the cone's angle
  float reach, speed;   // metres to where one sees nothing of it any more; metres a second
  float wide, solid;    // metres: width of a streak; how much it covers
  float lit, out;       // seconds of the film: a burst of it when it lights, then evenly until out
  V hot, warm, cool;    // its colours: of the burst; later towards the sun, and away from it
  int rate, seed;       // so many streaks a second
} Gas;
void gas(Frame *f, const Gas *b);

// A jet of fire in the wind. Every bit of it flies on from the mouth by itself: the wind brakes it
// and takes it along, eddies stir it, and it burns out; so the jet bends, curls and tears to rags.
typedef struct {
  Stance at;         // the wind blows against its y
  V from, push;      // the mouth, and the speed there in m/s, both in its own metres
  float swing;       // m/s: that speed changes to and fro by as much
  float slide;       // m/s: the mouth itself moves down the wind [0]
  float start, stop; // seconds of the film between which it blows
  float life;        // seconds that a rag of it burns: half of this up to 1.1 times
  float wide;        // metres: half its width
  float rags;        // about so many come out of it in a second
  float heat, fine;  // 1: white at the mouth, .5: orange; marker strokes for a metre of `wide`
  float wind, brake; // m/s; how quickly the wind takes hold of it, 1/s
  float stir, eddy;  // m/s of the eddies; metres: their size
  float round, top;  // the body over which it blows: its radius, and where that ends [none]
  float behind;      // metres: it is drawn so much farther away, where it looks the same [0]
  Fire_kind kind;
  int seed; // 0..127
} Jet;
void fire_jet(Frame *f, const Jet *b);

// What shoots out of a joint all round, within two pictures, when something lights or bursts in
// it: jets of every length and width, which the wind blows back over the body below.
typedef struct {
  Stance at;
  float y, r;   // height and radius of the joint
  float vent;   // every third one comes out so many metres below it [0]
  float start;  // second of the film; the last one is burnt out .9 s later
  float size;   // 1: they reach 1 to 4 m
  float wind;   // m/s
  float spread; // m/s: the speeds along the axis differ by as much [0]
  int jets, seed;
  Fire_kind kind;
} Burst;
void fire_burst(Frame *f, const Burst *b);

// What is too fast to be seen as a thing: a long torn stroke, drawn anew in every picture.
typedef struct {
  V tail, head; // in the world
  float wide;   // metres: half its width
  float heat;   // as in a Jet; of ICE: 1 white, 0 violet
  Fire_kind kind;
  int seed;
} Streak;
void torn_streak(Frame *f, const Streak *s);

// Sparks, and small bits of sheet metal, that fly out from a ring round the axis and fall behind.
typedef struct {
  Stance at;
  float y, r;        // height and radius of the ring
  float t, life;     // seconds since they were thrown; how long the last one is to be seen
  float speed, pull; // metres a second outwards; how fast the craft leaves them, m/s2
  float size;        // metres: width of a spark, half length of a bit
  int count, seed;
} Thrown;
void sparks(Frame *f, const Thrown *b);
#define SPARK_SHOWN .075f // seconds of its way that one spark shows
void spark(Frame *f, V from, V to, float size, float age); // age: what share of its life is over
void bits(Frame *f, Body body, const Thrown *b); // body: whose light they take
