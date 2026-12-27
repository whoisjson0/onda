// squirrel.c: the hero: how he holds himself, his bones, his flesh, his skin, his paint, his acts.
//
// A Squirrel (what the film asks for) becomes a Pose (angles and places), the pose becomes Bones,
// and the bones carry Flesh: a field that tells for any point how far it is from his body. knit()
// lays a net of triangles round that, new for every drawing, so his limbs have no seams. The tail
// grows out of it; ears, eyes, claws and tufts are shapes of their own.
#include "squirrel.h"

#define DEG .0174533f
#define PI 3.14159f

// ---- places with directions -----------------------------------------------------
typedef struct {
  V o, x, y, z; // x right, y up or along, z ahead or out; x cross y is z
} Axes;

static V out_of(const Axes *a, V p) { // from a thing's own place to that of what is around it
  return add(a->o, add(mul(a->x, p.x), add(mul(a->y, p.y), mul(a->z, p.z))));
}

static V turned_by(const Axes *a, V d) { // the same for a direction
  return add(mul(a->x, d.x), add(mul(a->y, d.y), mul(a->z, d.z)));
}

static V into(const Axes *a, V p) { // and back; the directions must have length 1
  V q = sub(p, a->o);
  return v3(dot(q, a->x), dot(q, a->y), dot(q, a->z));
}

static void spin(V *a, V *b, float w) { // turns a towards b, and b away from a
  V p = *a, q = *b;
  *a = add(mul(p, cosf(w)), mul(q, sinf(w)));
  *b = sub(mul(q, cosf(w)), mul(p, sinf(w)));
}

static V across(V d, V side) { // side, made square to d
  return norm(mad(side, d, -dot(side, d)));
}

// ---- curves through numbers -----------------------------------------------------
static float curve(float a, float b, float c, float d, float t) { // from b to c, smoothly
  return b + .5f * t * (c - a + t * (2 * a - 5 * b + 4 * c - d + t * (3 * (b - c) + d - a)));
}

static float spline(const float *k, int n, float u) { // k: n values evenly spaced over 0..1
  float x = clamp(u, 0, 1) * (n - 1);
  int i = x >= n - 1 ? n - 2 : (int)x;
  return curve(k[i ? i - 1 : 0], k[i], k[i + 1], k[i < n - 2 ? i + 2 : n - 1], x - i);
}

static float round_trip(const float *k, int n, float u) { // the same in a circle
  float x = (u - floorf(u)) * n;
  int i = (int)x % n;
  return curve(k[(i + n - 1) % n], k[i], k[(i + 1) % n], k[(i + 2) % n], x - (int)x);
}

typedef struct {
  float t, v;
} Key;

static float keys(float t, const Key *k, int n) { // eased from each to the next
  if (t <= k[0].t)
    return k[0].v;
  for (int i = 1; i < n; i++)
    if (t < k[i].t)
      return lerp(k[i - 1].v, k[i].v, smooth(k[i - 1].t, k[i].t, t));
  return k[n - 1].v;
}
#define KEYS(t, ...) keys(t, (const Key[]){__VA_ARGS__}, COUNT(((const Key[]){__VA_ARGS__})))

// ---- how he holds himself -------------------------------------------------------
enum { LEFT, RIGHT, SPINE_KNOTS = 3, TAIL_KNOTS = 8 };

// Seen from his place on the ground: x right, y up, z ahead; metres and degrees. A direction seen
// from the side is an angle: 0 ahead, 90 up. The tail counts from behind: 0 back, 90 up.
typedef struct {
  V hip;                    // where the spine leaves the pelvis; it runs just under the back
  float spine[SPINE_KNOTS]; // its direction from there to the shoulders
  float bend;               // how far it curves to his right on the way
  float length;             // of the spine, 1 is his own
  float neck, stretch;      // the neck's direction; how far it is drawn out
  float head;               // the head's direction; level, his nose points down a little
  float belly;              // how full it hangs
  struct {
    V ball, knee;    // the ball of the foot; where the knee points
    float heel, out; // heel lifted by; toes turned out by
  } foot[2];
  struct {
    V at;          // the palm
    float down;    // 1 it stands on the ground, 0 it goes with the chest
    V point, palm; // where the fingers point, where the palm looks
    float curl;    // of the fingers, 1 a fist
  } hand[2];
  float tail[TAIL_KNOTS], side[TAIL_KNOTS]; // from root to tip; side: to his right
  float brush;                              // how thick the tail is, 1 is his own
  float ear, ear_out;                       // laid back by; leaning out by
} Pose;

static Pose blend(Pose a, Pose b, float k) {
  float *p = (float *)&a;
  const float *q = (const float *)&b;
  if (k != 0)
    for (int i = 0; i < (int)(sizeof a / sizeof *p); i++)
      p[i] = lerp(p[i], q[i], k);
  return a;
}

static V mirror(V p, int side) { return v3(side == LEFT ? -p.x : p.x, p.y, p.z); }

static void feet(Pose *p, V ball, V knee, float heel, float out) {
  for (int i = 0; i < 2; i++) {
    p->foot[i].ball = mirror(ball, i);
    p->foot[i].knee = mirror(knee, i);
    p->foot[i].heel = heel;
    p->foot[i].out = out;
  }
}

static void hands(Pose *p, V at, float down, V point, V palm, float curl) {
  for (int i = 0; i < 2; i++) {
    p->hand[i].at = mirror(at, i);
    p->hand[i].down = down;
    p->hand[i].point = mirror(point, i);
    p->hand[i].palm = mirror(palm, i);
    p->hand[i].curl = curl;
  }
}

static void set(float *to, int n, const float *from) {
  for (int i = 0; i < n; i++)
    to[i] = from[i];
}
#define SPINE_IS(...) set(p.spine, SPINE_KNOTS, (const float[SPINE_KNOTS]){__VA_ARGS__})
#define TAIL_IS(...) set(p.tail, TAIL_KNOTS, (const float[TAIL_KNOTS]){__VA_ARGS__})
#define TAIL_GOES(...) set(p.side, TAIL_KNOTS, (const float[TAIL_KNOTS]){__VA_ARGS__})

// Where his hind feet are while he sits, rises, reaches out: they carry him, so they stay there.
#define FEET v3(.75f, 0, .54f)

static Pose sitting(void) {
  Pose p = {.hip = {0, .50f, -.55f},
            .length = .93f,
            .neck = 30,
            .stretch = .8f,
            .head = -4,
            .belly = 1,
            .brush = 1,
            .ear = 6,
            .ear_out = 12};
  SPINE_IS(124, 80, 16);
  TAIL_IS(6, 48, 88, 104, 100, 66, 14, -22);
  TAIL_GOES(0, 2, 6, 8, 4, -6, -16, -24);
  feet(&p, FEET, v3(.18f, .60f, 1), 0, 28);
  hands(&p, v3(.20f, 1.50f, 1.00f), 0, v3(-.22f, -.62f, .75f), v3(-.45f, -.45f, -.75f), .50f);
  return p;
}

static Pose standing(void) { // tall, but leaning ahead: the hips stay behind the heels
  Pose p = sitting();
  p.hip = v3(0, 1.05f, -.84f);
  SPINE_IS(94, 70, 54);
  p.length = 1.02f;
  p.neck = 58;
  p.stretch = 1.1f;
  p.head = 2;
  p.belly = .80f;
  feet(&p, FEET, v3(.30f, .5f, 1), 0, 26);
  hands(&p, v3(.17f, 2.34f, 1.24f), 0, v3(-.2f, -.75f, .6f), v3(-.35f, -.5f, -.75f), .55f);
  TAIL_IS(-4, 10, 10, -8, -32, -54, -62, -54);
  return p;
}

static Pose sunken(void) {
  Pose p = sitting();
  p.hip = v3(0, .46f, -.52f);
  SPINE_IS(126, 74, -14);
  p.neck = -10;
  p.stretch = .9f;
  p.head = -40;
  p.belly = 1.1f;
  hands(&p, v3(.20f, .13f, 1.16f), 1, v3(-.1f, -.35f, 1), v3(-.5f, -.6f, -.3f), .5f); // they hang
  TAIL_IS(-8, -6, -2, 2, 3, 2, 0, -3);
  TAIL_GOES(0, 6, 14, 24, 34, 44, 54, 62);
  p.brush = .86f;
  p.ear = 20;
  p.ear_out = 56;
  return p;
}

static Pose bent_down(void) { // paws on the ground before him, the feet where they were
  Pose p = sitting();
  p.hip = v3(0, .96f, -.62f);
  SPINE_IS(64, 20, -24);
  p.length = .98f;
  p.neck = -30;
  p.stretch = 1.05f;
  p.head = -44;
  p.belly = .8f;
  hands(&p, v3(.16f, .10f, 1.92f), 1, v3(-.25f, -.35f, 1), v3(-.6f, -.8f, 0), .4f);
  TAIL_IS(10, 50, 86, 100, 94, 56, 8, -26);
  return p;
}

static Pose on_all_fours(void) { // low and long, the neck stretched out; the hind feet stay
  Pose p = sitting();
  p.hip = v3(0, 1.10f, -.30f);
  SPINE_IS(44, 0, -18);
  p.length = 1.02f;
  p.neck = -6;
  p.stretch = 1.7f;
  p.head = -8;
  p.belly = .55f;
  feet(&p, FEET, v3(.4f, .4f, 1), 8, 24);
  hands(&p, v3(.26f, .10f, 1.90f), 1, v3(0, -.25f, 1), v3(0, -1, -.2f), .15f);
  TAIL_IS(-22, -12, 4, 18, 24, 20, 8, -6);
  return p;
}

static Pose recoiling(void) { // up and away from it, one paw lifted, the tail well behind him
  Pose p = sitting();
  p.hip = v3(0, .74f, -.80f);
  SPINE_IS(118, 98, 66);
  p.length = .99f;
  p.neck = 74;
  p.stretch = 1.1f;
  p.head = -4;
  p.belly = .7f;
  hands(&p, v3(.17f, 1.58f, .56f), 0, v3(-.5f, .1f, .8f), v3(-.7f, -.3f, -.6f), .7f);
  p.hand[LEFT].at = v3(-.36f, 2.02f, .74f);
  p.hand[LEFT].point = v3(-.1f, .9f, .4f);
  p.hand[LEFT].palm = v3(.35f, -.4f, .85f);
  p.hand[LEFT].curl = .25f;
  TAIL_IS(4, 22, 48, 72, 84, 88, 80, 62);
  p.brush = 1.32f;
  p.ear = -4;
  return p;
}

static Pose leaping(void) { // frisks: all four in the air, the rump up, the hind legs kicked out
  Pose p = sitting();
  p.hip = v3(0, 1.62f, -.82f);
  SPINE_IS(44, 12, -4);
  p.length = 1.0f;
  p.neck = 42;
  p.stretch = 1.1f;
  p.head = 8;
  p.belly = .6f;
  feet(&p, v3(.50f, .92f, -2.30f), v3(.2f, -1, .3f), 118, 12);
  p.foot[LEFT].ball = v3(-.72f, 1.34f, -2.36f);
  hands(&p, v3(.50f, 1.46f, 1.50f), 1, v3(.2f, -.35f, 1), v3(-.2f, -1, -.2f), .3f);
  p.hand[LEFT].at = v3(-.56f, 1.86f, 1.62f);
  TAIL_IS(44, 70, 88, 92, 80, 48, 8, -26);
  return p;
}

// A ring: he lies on his belly, bent to his right; the tail closes the ring round his nose, and
// his head lies on it.
static Pose asleep(void) {
  Pose p = sitting();
  p.hip = v3(-1.0f, .62f, -.23f);
  SPINE_IS(12, 12, 10);
  p.length = .96f;
  p.bend = 170;
  p.neck = 26;
  p.stretch = .8f;
  p.head = -20;
  p.belly = 1.1f;
  feet(&p, FEET, v3(.5f, .4f, 1), 0, 40);
  p.foot[LEFT].ball = v3(-.80f, .02f, .69f); // the ring lies to his left, both feet inside it
  p.foot[RIGHT].ball = v3(-.36f, .02f, .49f);
  hands(&p, v3(0, 0, 0), 0, v3(0, -.1f, -1), v3(0, -1, 0), .4f);
  p.hand[LEFT].at = v3(.70f, .16f, -.93f); // under his chin
  p.hand[RIGHT].at = v3(.24f, .16f, -.97f);
  TAIL_IS(-22, -12, 0, 1, 1, 2, 4, 2);
  TAIL_GOES(0, 20, 64, 114, 150, 174, 192, 206);
  p.brush = .72f;
  p.ear = 36;
  p.ear_out = 24;
  return p;
}

// On a branch that runs along under him: the feet close together, the knees outside, and the tail
// hangs down in a loose S to his side.
static void perch(Pose *p, float k) {
  static const float tail[TAIL_KNOTS] = {-12, -38, -54, -82, -118, -130, -98, -30},
                     side[TAIL_KNOTS] = {0, 40, 80, 90, 90, 90, 90, 90};
  for (int i = 0; i < 2; i++) {
    p->foot[i].ball = mix(p->foot[i].ball, mirror(v3(.30f, 0, .55f), i), k);
    p->foot[i].knee = mix(p->foot[i].knee, mirror(v3(.60f, .55f, .75f), i), k);
    p->foot[i].out = lerp(p->foot[i].out, 9, k);
  }
  for (int i = 0; i < TAIL_KNOTS; i++) {
    p->tail[i] = lerp(p->tail[i], tail[i], k);
    p->side[i] = lerp(p->side[i], side[i], k);
  }
}

static Pose digging(float scrapes) {
  static const float up[TAIL_KNOTS] = {44, 68, 80, 84, 82, 72, 52, 28};
  Pose p = bent_down();
  float sway = sinf(scrapes * PI), beat = sinf(scrapes * 2 * PI);
  p.hip = v3(.06f * sway, 1.80f + .03f * beat, -1.30f);
  SPINE_IS(2, -14, -22);
  p.length = 1.02f;
  p.neck = -26;
  p.stretch = 1.05f;
  p.head = -26 + 3 * beat;
  p.belly = .45f;
  feet(&p, v3(.62f, 0, -.86f), v3(.3f, .1f, 1), 10, 16);
  for (int i = 0; i < 2; i++) { // each paw in turn: far out, down, back under the belly, up
    float a = (scrapes + i) * PI;
    p.hand[i].at = mirror(v3(.17f, .14f - .26f * sinf(a), SQ_SPOT - .05f + .52f * cosf(a)), i);
    p.hand[i].down = 1;
    p.hand[i].point = mirror(v3(-.1f, -.75f, .65f + .5f * cosf(a)), i);
    p.hand[i].palm = v3(0, -.4f, -1);
    p.hand[i].curl = .45f;
  }
  for (int i = 0; i < TAIL_KNOTS; i++) {
    p.tail[i] = up[i] + 5 * sinf(scrapes * PI * 2 - i * .6f);
    p.side[i] = 7 * sinf(scrapes * PI - i * .5f);
  }
  p.ear = 30;
  return p;
}

// One bound in eighths: 0 the hind feet land ahead of the front ones, 1 he folds over them, 2 he
// pushes off, 3 and 4 he flies stretched, 5 the front feet carry him, 6 they push off, 7 he flies
// folded.
static const float HIND_DOWN = .222f;                    // the hind feet stand from 0 to here
static const float FORE_DOWN = .55f, FORE_UP = .755f;    // the front feet from here to here

static V hind_foot(float q) {
  static const float z[] = {.45f, -.68f, -1.80f, -2.86f, -2.78f, -1.98f, -.98f, .06f},
                     y[] = {0, 0, .12f, .54f, .92f, .86f, .56f, .32f};
  q -= floorf(q);
  if (q < HIND_DOWN)
    return v3(.46f, 0, .45f - SQ_BOUND * q);
  return v3(.44f, fmaxf(round_trip(y, 8, q), 0), round_trip(z, 8, q));
}

static V fore_foot(float q) {
  static const float z[] = {1.22f, 1.48f, 1.98f, 2.66f, 2.50f, 1.38f, .25f, .52f},
                     y[] = {1.12f, 1.22f, 1.40f, 1.24f, .30f, 0, 0, .74f};
  q -= floorf(q);
  if (q > FORE_DOWN && q < FORE_UP)
    return v3(.22f, 0, 2.05f - SQ_BOUND * (q - FORE_DOWN));
  return v3(.22f, fmaxf(round_trip(y, 8, q), 0), round_trip(z, 8, q));
}

static Pose bounding(float stride) {
  static const float height[] = {1.34f, 1.16f, 1.40f, 1.90f, 2.07f, 1.99f, 1.80f, 1.54f},
                     ahead[] = {-.74f, -.92f, -1.20f, -1.38f, -1.34f, -1.18f, -.94f, -.76f},
                     low[] = {66, 52, 28, 8, 9, 30, 50, 64}, mid[] = {10, 18, 20, 3, -3, -3, 2, 8},
                     high[] = {-52, -22, 14, 2, -18, -38, -51, -60},
                     length[] = {.96f, .98f, 1.05f, 1.10f, 1.09f, 1.02f, .96f, .95f},
                     neck[] = {8, 22, 32, 20, 12, 8, 0, 0},
                     head[] = {-10, -2, 6, 0, -8, -10, -12, -12},
                     heel[] = {4, 12, 62, 122, 130, 104, 58, 18},
                     knee[] = {.4f, .5f, .2f, -.7f, -.9f, -.8f, -.35f, .1f},
                     belly[] = {.85f, .78f, .55f, .42f, .42f, .50f, .68f, .82f};
  float q = stride - floorf(stride);
  Pose p = on_all_fours();
  p.hip = v3(0, round_trip(height, 8, q), round_trip(ahead, 8, q));
  SPINE_IS(round_trip(low, 8, q), round_trip(mid, 8, q), round_trip(high, 8, q));
  p.length = round_trip(length, 8, q);
  p.neck = round_trip(neck, 8, q);
  p.stretch = 1.05f;
  p.head = round_trip(head, 8, q);
  p.belly = round_trip(belly, 8, q);
  for (int i = 0; i < 2; i++) { // the hind feet land together, the front ones one after the other
    float h = q - .012f * i, w = q - .045f * i;
    p.foot[i].ball = mirror(hind_foot(h), i);
    p.foot[i].knee = mirror(v3(.3f, round_trip(knee, 8, h), 1), i);
    p.foot[i].heel = round_trip(heel, 8, h);
    p.foot[i].out = 8;
    p.hand[i].at = mirror(fore_foot(w), i);
    p.hand[i].at.y += .10f;
    float air = smooth(.1f, .7f, p.hand[i].at.y), tucked = air * smooth(1.9f, 1.3f, p.hand[i].at.z);
    p.hand[i].point = v3(0, lerp(-.2f, -.7f, air) - .6f * tucked, 1 - .5f * tucked);
    p.hand[i].palm = v3(0, -1, -.4f - .8f * tucked);
    p.hand[i].curl = .15f + .3f * air + .4f * tucked;
  }
  for (int i = 0; i < TAIL_KNOTS; i++) { // streams, each part later than the one before
    p.tail[i] = 4 + (7 + 3.5f * i) * sinf((q - .20f - .075f * i) * 2 * PI);
    p.side[i] = 0;
  }
  p.brush = .92f;
  p.ear = 58;
  p.ear_out = 18;
  return p;
}

static void holding(Pose *p, float k) { // the acorn between the finger tips of both paws
  Pose q = *p;
  for (int i = 0; i < 2; i++) {
    float up = 1 - p->hand[i].down;
    q.hand[i].at = add(p->hand[i].at, v3(0, .16f * up, .02f * up));
    q.hand[i].at.x = i == LEFT ? -.25f : .25f;
    q.hand[i].point = mirror(v3(-.16f, .12f, 1), i);
    q.hand[i].palm = mirror(v3(-1, .1f, -.1f), i);
    q.hand[i].curl = .34f;
  }
  *p = blend(*p, q, k);
}

static Pose pose_of(const Squirrel *s) {
  Pose p = sitting();
  p = blend(p, standing(), s->stand);
  p = blend(p, sunken(), s->sink);
  p = blend(p, bent_down(), s->down);
  p = blend(p, on_all_fours(), s->reach);
  p = blend(p, recoiling(), s->recoil);
  p = blend(p, leaping(), s->leap);
  p = blend(p, digging(s->scrapes), s->dig);
  p = blend(p, bounding(s->stride), s->run);
  p = blend(p, asleep(), s->sleep);
  perch(&p, s->perch);
  holding(&p, s->holds == SQ_IN_PAWS ? 1 : s->grasp);
  // when his feet have to go somewhere else they do it with a hop
  float step = 1.2f * s->dig * (1 - s->dig) + .5f * s->run * (1 - s->run);
  for (int i = 0; i < 2; i++)
    p.foot[i].ball.y += step;
  for (int i = 0; i < TAIL_KNOTS; i++) {
    float u = i / (TAIL_KNOTS - 1.f), wave = (s->tail_wave - .12f * i) * 2 * PI;
    float up = s->tail_up > 0 ? 88 : -70;
    p.tail[i] = lerp(p.tail[i], up, fabsf(s->tail_up) * (.4f + .6f * u));
    p.tail[i] += s->tail_waving * (3 + 20 * u) * sinf(wave) - s->tail_curl * 110 * u * u * u;
    p.side[i] += s->tail_side * 70 * u + s->tail_waving * 14 * u * sinf(wave * .5f + 1);
    p.tail[i] += s->tail_late[0][i];
    p.side[i] += s->tail_late[1][i];
  }
  p.brush *= 1 + .3f * s->puff;
  p.ear += s->ears > 0 ? 62 * s->ears : 12 * s->ears;
  p.ear_out += 76 * s->droop + 6 * fminf(s->ears, 0);
  return p;
}

// ---- his bones ------------------------------------------------------------------
enum { SPINE = 12, TAIL = 28, FINGERS = 4 };
#define SPINE_LENGTH 2.35f
#define NECK .36f
#define THIGH .86f
#define SHANK .97f
#define HEEL .66f // heel to the ball of the foot
#define SOLE .10f // half the thickness of the foot
#define UPPER_ARM .78f
#define FOREARM .86f
#define TAIL_LENGTH 4.7f
#define HEAD_SIZE 1.07f // of the head as it is modelled below

typedef struct {   // in his own measure: metres of an animal of size 1, from where he stands
  Axes root;       // his place in the film; the lengths of its directions hold his size
  float size, spread; // spread: how much wider he is while something presses him down
  float edge;         // stretches the places that tell how far a colour's edge is: see squirrel()
  Pose pose;
  Axes spine[SPINE + 1]; // y along it to the head, z to the belly
  Axes head;             // y up, z ahead, in the middle of the skull; as long as his head is large
  Axes tail[TAIL + 1];   // y along it to the tip, x to his right
  struct {
    V hip, knee, ankle, hinge; // hinge: the axis of the knee
    Axes sole, toes; // from the heel and from the ball: z to the tips, y up
    V toe[FINGERS][3]; // root, joint and tip of each
  } leg[2];
  struct {
    V shoulder, elbow, hinge;
    Axes hand; // from the wrist: y to the finger tips, z out of the palm
  } arm[2];
  Axes acorn;
} Bones;

// The joint between a and c: ab and bc are the lengths of the bones, pole is where it points.
// When c is out of reach it is brought nearer.
static V joint(V a, V *c, float ab, float bc, V pole) {
  V way = sub(*c, a);
  float d = len(way), most = (ab + bc) * .995f;
  way = norm(way);
  if (d > most) {
    d = most;
    *c = mad(a, way, d);
  }
  d = fmaxf(d, fabsf(ab - bc) + .02f);
  float along = (ab * ab - bc * bc + d * d) / (2 * d);
  return add(mad(a, way, along), mul(across(way, pole), sqrtf(fmaxf(ab * ab - along * along, 0))));
}

// The axis such a joint turns round, the same way for all of a limb's bones: outwards. The fur is
// laid round them from there, so it does not creep round a limb that swings. When the limb points
// at its pole there is no such axis; the body's own side keeps it steady.
static V hinge_of(V a, V c, V pole, V out, float turn) {
  return norm(mad(mul(cross(norm(sub(c, a)), norm(pole)), turn), out, .7f));
}

// Which way a thing goes that is seen from the side at an angle, then turned to his right.
static Axes heading_for(float up, float right) {
  Axes a;
  a.o = v3(0, 0, 0);
  a.y = v3(sinf(right) * cosf(up), sinf(up), cosf(right) * cosf(up));
  a.x = v3(cosf(right), 0, -sinf(right));
  a.z = cross(a.x, a.y);
  return a;
}

static float ground_at(const Squirrel *s, V p) { // height of the ground below a place in the film
  return s->ground ? s->ground(p.x, p.z) - s->ground(s->at.x, s->at.z) + s->at.y : s->at.y;
}

static float ground_below(const Bones *b, const Squirrel *s, V p) { // the same in his own measure
  V q = out_of(&b->root, v3(p.x, 0, p.z));
  return (ground_at(s, q) - q.y) / b->size;
}

static void find_spine(Axes *to, const Pose *p, float twist, float breath) {
  V at = p->hip;
  float step = SPINE_LENGTH * p->length / SPINE;
  for (int i = 0; i <= SPINE; i++) {
    float u = (float)i / SPINE, up = spline(p->spine, SPINE_KNOTS, u) + breath * u * u;
    to[i] = heading_for(up * DEG, p->bend * DEG * u + twist * smooth(.1f, 1, u));
    if (i)
      at = add(at, mul(norm(add(to[i - 1].y, to[i].y)), step));
    to[i].o = at;
  }
}

static void find_head(Bones *b, const Squirrel *s) {
  const Pose *p = &b->pose;
  float right = p->bend * DEG + s->twist;
  Axes neck = heading_for(p->neck * DEG, right + s->turn * .35f);
  V skull = mad(b->spine[SPINE].o, neck.y, NECK * p->stretch); // where it sits on the neck
  Axes h = {{0, 0, 0}, {1, 0, 0}, {0, 1, 0}, {0, 0, 1}};
  spin(&h.z, &h.x, right + s->turn);
  spin(&h.z, &h.y, p->head * DEG - s->nod);
  spin(&h.y, &h.x, s->tilt);
  h.x = mul(h.x, HEAD_SIZE);
  h.y = mul(h.y, HEAD_SIZE);
  h.z = mul(h.z, HEAD_SIZE);
  h.o = add(skull, add(mul(h.y, .10f), mul(h.z, .42f)));
  b->head = h;
}

// How steeply the ground rises under p along d, as an angle; no more than a foot can follow.
static float rise_along(const Bones *b, const Squirrel *s, V p, V d) {
  const float e = .10f;
  float rise = ground_below(b, s, mad(p, d, e)) - ground_below(b, s, mad(p, d, -e));
  return clamp(atanf(rise / (2 * e)), -.85f, .85f);
}

#define TOE .056f // half its thickness

// The end of a toe's bone that begins at `from` and would point along `way`. The ground lifts it;
// with grip it also bends down until the ground stops it: on a branch, round its sides.
static V on_ground(const Bones *b, const Squirrel *s, V from, V way, float l, float thick,
                   float stands, float grip) {
  V flat = norm(v3(way.x, 0, way.z));
  float w = asinf(clamp(way.y, -1, 1)), low = -1.5f, high = 1.2f;
  for (int i = 0; i < 12; i++) { // looks for the angle at which it lies on the ground
    float m = .5f * (low + high);
    V p = mad(from, add(mul(flat, cosf(m)), v3(0, sinf(m), 0)), l);
    if (p.y > ground_below(b, s, p) + thick)
      high = m;
    else
      low = m;
  }
  w = lerp(w, high, high > w ? stands : grip);
  return mad(from, add(mul(flat, cosf(w)), v3(0, sinf(w), 0)), l);
}

static void find_toes(Bones *b, const Squirrel *s, int i, float stands) {
  static const float at[] = {-.110f, -.040f, .040f, .110f}, wide[] = {-.22f, -.06f, .06f, .22f},
                     l[] = {.28f, .34f, .34f, .27f};
  const Axes *toes = &b->leg[i].toes;
  float grip = s->perch * stands, steep = 1 / fmaxf(toes->y.y, .5f);
  for (int k = 0; k < FINGERS; k++) {
    V *to = b->leg[i].toe[k];
    float w = wide[k] * (1 + .9f * grip);
    V along = add(mul(toes->z, cosf(w)), mul(toes->x, sinf(w)));
    to[0] = out_of(toes, v3(at[k], -.02f, .04f - fabsf(at[k]) * .4f));
    to[1] = on_ground(b, s, to[0], norm(mad(along, toes->y, .10f)), l[k] * .55f,
                      TOE * .92f * steep, stands, grip);
    to[2] = on_ground(b, s, to[1], norm(mad(along, toes->y, -.24f)), l[k] * .45f,
                      TOE * .72f * steep, stands, grip);
  }
}

static void find_legs(Bones *b, const Squirrel *s) {
  const Pose *p = &b->pose;
  for (int i = 0; i < 2; i++) {
    float out = (i == LEFT ? -1 : 1) * p->foot[i].out * DEG, lift = p->foot[i].heel * DEG;
    float stands = smooth(.30f, .05f, p->foot[i].ball.y);
    V ball = p->foot[i].ball;
    ball.x /= lerp(1, b->spread, stands); // it stays where it stands when he is pressed down
    ball.z /= lerp(1, b->spread, stands);
    ball.y += ground_below(b, s, ball) + SOLE;
    Axes sole = {{0, 0, 0}, {1, 0, 0}, {0, 1, 0}, {0, 0, 1}}, toes;
    spin(&sole.z, &sole.x, out);
    if (stands > 0 && s->ground) { // the sole lies on the ground as it slopes there
      V side = sole.x, ahead = sole.z;
      spin(&sole.x, &sole.y, rise_along(b, s, ball, side) * stands);
      spin(&sole.z, &sole.y, rise_along(b, s, ball, ahead) * stands);
      ball.y += SOLE * (1 / fmaxf(sole.y.y, .5f) - 1) * stands;
    }
    toes = sole;
    spin(&sole.z, &sole.y, -lift);
    // on the ground the toes stay flat when the heel comes up; in the air they hang a little
    spin(&toes.z, &toes.y, -lerp(lift + .3f, fmaxf(lift - 1.1f, 0), stands));
    V heel = mad(ball, sole.z, -HEEL), hip = out_of(&b->spine[0], mirror(v3(.26f, .03f, .17f), i));
    V ankle = add(heel, add(mul(sole.y, .06f), mul(sole.z, .06f))), wanted = ankle;
    b->leg[i].hip = hip;
    b->leg[i].knee = joint(hip, &ankle, THIGH, SHANK, p->foot[i].knee);
    b->leg[i].hinge = hinge_of(hip, ankle, p->foot[i].knee,
                               mul(b->spine[0].x, i == LEFT ? -1 : 1), i == LEFT ? 1 : -1);
    b->leg[i].ankle = ankle;
    sole.o = add(heel, sub(ankle, wanted));
    toes.o = mad(sole.o, sole.z, HEEL);
    b->leg[i].sole = sole;
    b->leg[i].toes = toes;
    find_toes(b, s, i, stands);
  }
}

// plain: the chest as the pose has it, before he breathed or turned; paws at the chest follow it.
static void find_arms(Bones *b, const Squirrel *s, const Axes *plain) {
  const Pose *p = &b->pose;
  const Axes *chest = &b->spine[SPINE - 1];
  for (int i = 0; i < 2; i++) {
    float down = p->hand[i].down;
    V at = p->hand[i].at, with = out_of(chest, into(plain, at));
    at.x /= lerp(1, b->spread, down);
    at.z /= lerp(1, b->spread, down);
    at.y += ground_below(b, s, at) * down;
    at = add(mix(with, at, down), s->paw[i]);
    V point = p->hand[i].point, palm = p->hand[i].palm;
    if (i == (s->left ? LEFT : RIGHT) && s->scratch > 0) { // behind the ear
      float stroke = sinf(s->scratches * 2 * PI);
      V ear = v3(.50f, .28f + .13f * stroke, -.16f - .07f * stroke);
      at = mix(at, out_of(&b->head, mirror(ear, i)), s->scratch);
      point = mix(point, mirror(v3(-.5f, .8f, -.2f), i), s->scratch);
      palm = mix(palm, mirror(v3(-1, -.2f, 0), i), s->scratch);
    }
    Axes hand;
    hand.y = norm(point);
    hand.z = across(hand.y, palm);
    hand.x = cross(hand.y, hand.z);
    V shoulder = out_of(chest, mirror(v3(.37f, .22f, .42f), i)), wrist = mad(at, hand.y, -.12f);
    V pole = add(turned_by(chest, mirror(v3(.62f, -.8f, .4f), i)), v3(0, -.6f, 0)); // elbows hang
    b->arm[i].elbow = joint(shoulder, &wrist, UPPER_ARM, FOREARM, pole);
    b->arm[i].hinge =
        hinge_of(shoulder, wrist, pole, mul(chest->x, i == LEFT ? -1 : 1), i == LEFT ? -1 : 1);
    b->arm[i].shoulder = shoulder;
    hand.o = wrist;
    b->arm[i].hand = hand;
  }
}

static float brush_at(const Bones *b, float u) { // half the thickness of the tail
  static const float k[] = {.17f, .30f, .46f, .57f, .63f, .66f, .60f, .40f, .05f};
  return b->pose.brush * spline(k, COUNT(k), u);
}

#define TAIL_FLAT .80f // it is a little wider than deep

// Where the tail would go into the ground it lies down on it.
static void find_tail(Bones *b, const Squirrel *s) {
  const Pose *p = &b->pose;
  const float step = TAIL_LENGTH / TAIL;
  V at = out_of(&b->spine[0], v3(0, -.28f, -.06f));
  // what presses him down hardly presses his tail
  float wide = 1 / lerp(1, b->spread, .85f), flat = 1 / (b->spread * b->spread);
  const V own = {wide, 1 / lerp(1, flat, .85f), wide};
  for (int i = 0; i <= TAIL; i++) {
    float u = (float)i / TAIL;
    float up = spline(p->tail, TAIL_KNOTS, u) * DEG, right = spline(p->side, TAIL_KNOTS, u) * DEG;
    if (i && s->perch < 1) { // on a branch it hangs down beside it
      V level = v3(sinf(right), 0, -cosf(right));
      float lies = .85f * TAIL_FLAT * brush_at(b, u) - 9 * s->perch;
      float least = (ground_below(b, s, mad(at, level, step)) + lies - at.y) / (step * own.y);
      up = fmaxf(up, asinf(clamp(least, -1, .7f)));
    }
    Axes a;
    a.y = v3(sinf(right) * cosf(up), sinf(up), -cosf(right) * cosf(up));
    a.x = v3(cosf(right), 0, sinf(right));
    a.z = cross(a.x, a.y); // to his back when it stands up
    if (i)
      at = add(at, mulv(mul(norm(add(b->tail[i - 1].y, a.y)), step), own));
    a.o = at;
    b->tail[i] = a;
  }
}

#define NUT 1.3f // his acorn
static void find_acorn(Bones *b, const Squirrel *s) {
  Axes a;
  if (s->holds == SQ_IN_MOUTH) { // aslant under his nose, the upper lip over it
    static const V cup = {.62f, .20f, -.76f}; // where the cup points
    const Axes *h = &b->head;
    a.o = out_of(h, v3(0, -.53f, .50f));
    a.y = norm(turned_by(h, cup));
    a.x = across(a.y, h->y);
    a.z = cross(a.x, a.y);
  } else {
    const V tips = {0, .27f, .05f};
    a = (Axes){{0, 0, 0}, {1, 0, 0}, {0, 1, 0}, {0, 0, 1}};
    spin(&a.y, &a.z, s->acorn_tip - .35f); // it rolls between his paws
    spin(&a.x, &a.z, s->acorn_turn);
    a.o = mul(add(out_of(&b->arm[LEFT].hand, tips), out_of(&b->arm[RIGHT].hand, tips)), .5f);
    a.o = add(a.o, v3(0, .06f, .02f)); // it stands a little out of them, so that one sees it
  }
  b->acorn = a;
}

static Bones bones_of(const Squirrel *s) {
  Bones b;
  b.pose = pose_of(s);
  b.size = s->size > 0 ? s->size : 1;
  b.edge = 1;
  float flat = s->squash > 0 ? 1 - .38f * s->squash : 1 - .22f * s->squash;
  Axes r = {s->at, {1, 0, 0}, {0, 1, 0}, {0, 0, 1}};
  spin(&r.z, &r.x, s->heading);
  float level = clamp(s->run + s->dig + s->reach, 0, 1); // on all fours he lies along a slope
  if (level > 0 && s->ground) {
    float l = b.size * 1.4f;
    float rise = ground_at(s, mad(s->at, r.z, l)) - ground_at(s, mad(s->at, r.z, -l));
    spin(&r.z, &r.y, atanf(rise / (2 * l)) * level);
  }
  b.spread = 1 / sqrtf(flat);
  r.y = mul(r.y, b.size * flat);
  r.x = mul(r.x, b.size * b.spread);
  r.z = mul(r.z, b.size * b.spread);
  b.root = r;
  float breath = sinf(s->breath * 2 * PI);
  Axes plain[SPINE + 1];
  find_spine(plain, &b.pose, 0, 0);
  b.pose.belly += .09f * breath;
  find_spine(b.spine, &b.pose, s->twist, 2 * breath);
  find_head(&b, s);
  find_legs(&b, s);
  find_arms(&b, s, &plain[SPINE - 1]);
  find_tail(&b, s);
  find_acorn(&b, s);
  return b;
}

static Axes tail_at(const Bones *b, float u) {
  float x = clamp(u, 0, .9999f) * TAIL;
  const Axes *p = &b->tail[(int)x], *q = p + 1;
  float k = x - (int)x;
  Axes a = {.o = mix(p->o, q->o, k), .y = norm(mix(p->y, q->y, k))};
  a.x = across(a.y, mix(p->x, q->x, k));
  a.z = cross(a.x, a.y);
  return a;
}


// ---- his flesh ------------------------------------------------------------------
typedef struct { // tapered, with round ends, squeezed along side
  V a, d, side, zero; // zero: where the angle round it begins, for the fur
  float l, ra, rb, flat;
} Rod;

typedef struct { // an ellipsoid: its middle, its directions, its half sizes
  V c, x, y, z, r;
} Lobe;

enum { TORSO, HEAD, ROOT, ARMS, LEGS = ARMS + 2, PARTS = LEGS + 2, LOBES = 4, ROOTS = 3 };
#define ROOT_END .15f // so far along his tail it is flesh of the body: it grows out of the rump

typedef struct {
  Lobe torso[LOBES]; // pelvis, belly, ribs, shoulders
  Rod neck, root[ROOTS];
  Axes head; // for into(): from the body to the head's own measure
  struct {
    Rod upper, fore, palm, finger[FINGERS][2];
  } arm[2];
  struct {
    Rod thigh, shank, sole, toe[FINGERS][2];
    Lobe ham; // fills the fold between thigh and shank
  } leg[2];
  int digits; // whether fingers and toes are made one by one
  V sun;      // the way to it, seen from him; length 1
} Flesh;

static Rod rod_between(V a, V b, float ra, float rb, V side, float flat) {
  V way = sub(b, a);
  float l = len(way);
  V d = norm(way), s = across(d, side);
  return (Rod){a, d, s, s, l, ra, rb, flat};
}

// How far p is from a rod. h: where along it p lies, 0 to 1.
static float to_rod(const Rod *r, V p, float *h) {
  V q = sub(p, r->a);
  float y = dot(q, r->d), s = dot(q, r->side), o2 = fmaxf(dot(q, q) - y * y - s * s, 0);
  float s2 = s * s / (r->flat * r->flat), x = sqrtf(s2 + o2) + 1e-6f;
  // where it is squeezed, distances come out too long by so much
  float steep = sqrtf(s2 / (r->flat * r->flat) + o2) / x;
  float b = (r->ra - r->rb) / fmaxf(r->l, 1e-3f), a = sqrtf(fmaxf(1 - b * b, 1e-4f));
  float k = a * y - b * x, d;
  if (k < 0)
    d = sqrtf(x * x + y * y) - r->ra;
  else if (k > a * r->l)
    d = sqrtf(x * x + (y - r->l) * (y - r->l)) - r->rb;
  else
    d = a * x + b * y - r->ra;
  *h = clamp(y / fmaxf(r->l, 1e-3f), 0, 1);
  return d / fmaxf(steep, .5f);
}

static float to_lobe(const Lobe *l, V p) {
  V q = sub(p, l->c);
  V u = v3(dot(q, l->x) / l->r.x, dot(q, l->y) / l->r.y, dot(q, l->z) / l->r.z);
  V w = v3(u.x / l->r.x, u.y / l->r.y, u.z / l->r.z);
  float k = len(u);
  return k * (k - 1) / (len(w) + 1e-6f);
}

static float join(float a, float b, float k) { // the nearer of the two, melted over a width of k
  float h = fmaxf(k - fabsf(a - b), 0) / k;
  return fminf(a, b) - h * h * k * .25f;
}

// The head, seen from its own middle: a wedge with full cheeks, the forehead running straight down
// to a small nose. It never changes its shape.
static float to_head(V q) {
  static const V X = {1, 0, 0}, Y = {0, 1, 0}, Z = {0, 0, 1};
  static const Lobe skull = {{0, .03f, -.09f}, X, Y, Z, {.43f, .47f, .53f}},
                    cheek[2] = {{{-.21f, -.25f, .12f}, X, Y, Z, {.25f, .29f, .34f}},
                                {{.21f, -.25f, .12f}, X, Y, Z, {.25f, .29f, .34f}}},
                    pad[2] = {{{-.080f, -.36f, .555f}, X, Y, Z, {.115f, .105f, .14f}},
                              {{.080f, -.36f, .555f}, X, Y, Z, {.115f, .105f, .14f}}},
                    jaw = {{0, -.46f, .33f}, X, Y, Z, {.18f, .14f, .25f}};
  static const Rod wedge = {
      {0, -.05f, .13f}, {0, -.4384f, .8988f}, {1, 0, 0}, {1, 0, 0}, .53f, .42f, .14f, .90f};
  float h, d = join(to_lobe(&skull, q), to_rod(&wedge, q, &h), .10f);
  for (int i = 0; i < 2; i++)
    d = join(d, to_lobe(&cheek[i], q), .16f);
  d = join(d, to_lobe(&jaw, q), .13f);
  for (int i = 0; i < 2; i++)
    d = join(d, to_lobe(&pad[i], q), .11f);
  return d;
}

static float to_arm(const Flesh *m, int i, V p, float *h) {
  float g, fore, d = to_rod(&m->arm[i].upper, p, h);
  fore = to_rod(&m->arm[i].fore, p, &g);
  if (fore < d)
    *h = 1 + g;
  d = join(d, fore, .12f);
  float hand = to_rod(&m->arm[i].palm, p, &g);
  if (hand > d + .5f)
    return d;
  if (m->digits)
    for (int k = 0; k < FINGERS; k++)
      hand = join(hand, fminf(to_rod(&m->arm[i].finger[k][0], p, &g),
                              to_rod(&m->arm[i].finger[k][1], p, &g)), .025f);
  if (hand < d)
    *h = 2;
  return join(d, hand, .06f);
}

static float to_leg(const Flesh *m, int i, V p, float *h) {
  float g, shank, d = to_rod(&m->leg[i].thigh, p, h);
  d = join(d, to_lobe(&m->leg[i].ham, p), .14f);
  shank = to_rod(&m->leg[i].shank, p, &g);
  if (shank < d)
    *h = 1 + g;
  d = join(d, shank, .14f);
  float foot = to_rod(&m->leg[i].sole, p, &g);
  if (foot > d + .6f)
    return d;
  if (m->digits)
    for (int k = 0; k < FINGERS; k++)
      foot = join(foot, fminf(to_rod(&m->leg[i].toe[k][0], p, &g),
                              to_rod(&m->leg[i].toe[k][1], p, &g)), .03f);
  if (foot < d)
    *h = 2;
  return join(d, foot, .12f);
}

typedef struct { // how far a point is from each part, how softly that part grows out of the rest
  float to[PARTS], soft[PARTS];
} Touch;

// How far a point is from one part alone.
static float to_part(const Flesh *m, int part, V p, float *soft) {
  float h, d;
  switch (part) {
  case TORSO:
    d = to_lobe(&m->torso[0], p);
    for (int i = 1; i < LOBES; i++)
      d = join(d, to_lobe(&m->torso[i], p), .34f);
    *soft = 0;
    return join(d, to_rod(&m->neck, p, &h), .30f);
  case HEAD: { // the nape has no edge, the jaw has one
    V q = into(&m->head, p);
    *soft = lerp(.08f, .24f, smooth(-.30f, .25f, q.y));
    return HEAD_SIZE * to_head(q);
  }
  case ROOT:
    d = to_rod(&m->root[0], p, &h);
    for (int i = 1; i < ROOTS; i++)
      d = join(d, to_rod(&m->root[i], p, &h), .05f);
    *soft = .30f;
    return d;
  case ARMS:
  case ARMS + 1:
    d = to_arm(m, part - ARMS, p, &h); // down to the elbow it lies in the skin of the body
    *soft = lerp(.36f, .04f, smooth(.45f, 1.2f, h));
    return d;
  default: // the haunch grows out of the back, but lies on the belly
    d = to_leg(m, part - LEGS, p, &h);
    *soft = lerp(.30f, .05f, smooth(.05f, .55f, h));
    return d;
  }
}

// How far a point is from his skin, less than 0 inside.
static float flesh(const Flesh *m, V p, Touch *t) {
  static const int order[] = {ROOT, HEAD, LEGS, LEGS + 1, ARMS, ARMS + 1};
  float d = t->to[TORSO] = to_part(m, TORSO, p, &t->soft[TORSO]);
  for (int i = 0; i < COUNT(order); i++) {
    int part = order[i];
    t->to[part] = to_part(m, part, p, &t->soft[part]);
    d = join(d, t->to[part], t->soft[part]);
  }
  return d;
}

static Lobe lobe_on(const Axes *a, V at, V r) { return (Lobe){out_of(a, at), a->x, a->y, a->z, r}; }

static void fill_torso(Flesh *m, const Bones *b) {
  float full = b->pose.belly;
  const Axes *s = b->spine;
  m->torso[0] = lobe_on(&s[0], v3(0, .06f, .17f + .12f * full),
                        v3(lerp(.44f, .60f, full), .60f, lerp(.38f, .62f, full)));
  m->torso[2] = lobe_on(&s[SPINE - 3], v3(0, 0, .40f), v3(.46f, .76f, .56f));
  m->torso[3] = lobe_on(&s[SPINE], v3(0, 0, .30f), v3(.46f, .46f, .48f));
  V low = m->torso[0].c, high = m->torso[2].c;
  Axes a = s[SPINE / 2 - 1];
  a.y = norm(sub(high, low));
  a.x = across(a.y, a.x);
  a.z = cross(a.x, a.y);
  a.o = mul(add(low, high), .5f);
  float depth = lerp(.56f, .80f, full);
  m->torso[1] = lobe_on(&a, v3(0, -.04f - .16f * full, -.03f + .31f * full),
                        v3(lerp(.46f, .64f, full), .34f * len(sub(high, low)) + .38f, depth));
  m->neck = rod_between(m->torso[3].c, out_of(&b->head, v3(0, -.06f, -.20f)), .44f,
                        .42f * HEAD_SIZE, b->head.x, .74f); // narrow, or from behind he has no head
}

static void fill_root(Flesh *m, const Bones *b) {
  for (int i = 0; i < ROOTS; i++) {
    float u = ROOT_END * i / ROOTS, w = ROOT_END * (i + 1) / ROOTS;
    Axes from = tail_at(b, u), to = tail_at(b, w);
    m->root[i] = rod_between(from.o, to.o, brush_at(b, u), brush_at(b, w), from.z, TAIL_FLAT);
  }
}

static void digit(Rod *to, V from, V a, V b, V side, float l, float r) { // two bones of a finger
  V knuckle = mad(from, a, l * .55f), tip = mad(knuckle, b, l * .45f);
  to[0] = rod_between(from, knuckle, r, r * .92f, side, 1);
  to[1] = rod_between(knuckle, tip, r * .92f, r * .72f, side, 1);
}

static void fill_arm(Flesh *m, const Bones *b, int i, float least) {
  const Axes *hand = &b->arm[i].hand;
  V out = mirror(b->spine[SPINE - 1].x, RIGHT);
  if (i == LEFT)
    out = mul(out, -1);
  m->arm[i].upper = rod_between(b->arm[i].shoulder, b->arm[i].elbow, .30f, .175f, out, .80f);
  m->arm[i].fore = rod_between(b->arm[i].elbow, hand->o, .170f, fmaxf(.092f, least), out, .92f);
  m->arm[i].upper.zero = across(m->arm[i].upper.d, b->arm[i].hinge);
  m->arm[i].fore.zero = across(m->arm[i].fore.d, b->arm[i].hinge);
  m->arm[i].palm = rod_between(hand->o, mad(hand->o, hand->y, .20f), fmaxf(.090f, least),
                               fmaxf(.120f, least), hand->z, least > .1f ? 1 : .62f);
  float curl = b->pose.hand[i].curl;
  for (int k = 0; k < FINGERS; k++) {
    static const float at[] = {-.095f, -.034f, .034f, .095f}, wide[] = {-.34f, -.10f, .10f, .34f},
                       l[] = {.24f, .29f, .29f, .23f};
    V along = add(mul(hand->y, cosf(wide[k])), mul(hand->x, sinf(wide[k]))), in = hand->z;
    V first = add(mul(along, cosf(curl * .9f)), mul(in, sinf(curl * .9f))),
      second = add(mul(along, cosf(curl * 1.9f)), mul(in, sinf(curl * 1.9f)));
    digit(m->arm[i].finger[k], out_of(hand, v3(at[k], .22f - .5f * fabsf(at[k]) * .4f, 0)), first,
          second, hand->x, l[k], .046f);
  }
}

static void fill_leg(Flesh *m, const Bones *b, int i, float least) {
  const Axes *sole = &b->leg[i].sole, *toes = &b->leg[i].toes;
  V out = i == LEFT ? mul(b->spine[0].x, -1) : b->spine[0].x;
  V hip = mad(b->leg[i].hip, out, .13f), knee = b->leg[i].knee, ankle = b->leg[i].ankle;
  float folded = smooth(1.62f, 1.05f, len(sub(hip, ankle)));
  // stretched, the thigh lies flat along the body; folded, it is a big round haunch
  float top = lerp(.40f, .52f, folded), bend = lerp(.23f, .27f, folded),
        low = fmaxf(lerp(.125f, .20f, folded), least);
  m->leg[i].thigh = rod_between(hip, knee, top, bend, out, .60f);
  m->leg[i].shank = rod_between(knee, ankle, bend, low, out, .70f);
  m->leg[i].thigh.zero = across(m->leg[i].thigh.d, b->leg[i].hinge);
  m->leg[i].shank.zero = across(m->leg[i].shank.d, b->leg[i].hinge);
  Axes a = {.y = norm(sub(knee, ankle))};
  a.x = across(a.y, out);
  a.z = cross(a.x, a.y);
  a.o = mix(mix(hip, knee, .5f), add(mul(add(hip, add(knee, ankle)), 1 / 3.f),
                                     add(mul(out, .16f), v3(0, .04f, -.04f))), folded);
  m->leg[i].ham = lobe_on(&a, v3(0, 0, 0), mix(v3(.24f, .40f, .37f), v3(.31f, .54f, .55f), folded));
  m->leg[i].sole = rod_between(sole->o, toes->o, fmaxf(.115f, least), fmaxf(.145f, least), sole->y,
                               least > .1f ? 1 : .72f);
  for (int k = 0; k < FINGERS; k++) {
    const V *toe = b->leg[i].toe[k];
    m->leg[i].toe[k][0] = rod_between(toe[0], toe[1], TOE, TOE * .92f, toes->x, 1);
    m->leg[i].toe[k][1] = rod_between(toe[1], toe[2], TOE * .92f, TOE * .72f, toes->x, 1);
  }
}

// least: nothing gets thinner than this; for seeing him from far off.
static Flesh flesh_on(const Bones *b, V sun, float least, int digits) {
  Flesh m;
  m.sun = norm(v3(dot(sun, b->root.x), dot(sun, b->root.y), dot(sun, b->root.z)));
  const float back = 1 / (HEAD_SIZE * HEAD_SIZE);
  m.digits = digits;
  m.head = (Axes){b->head.o, mul(b->head.x, back), mul(b->head.y, back), mul(b->head.z, back)};
  fill_torso(&m, b);
  fill_root(&m, b);
  for (int i = 0; i < 2; i++) {
    fill_arm(&m, b, i, least);
    fill_leg(&m, b, i, least);
  }
  return m;
}

// ---- how his fur lies -----------------------------------------------------------
// The strokes need a place on the fur that stays when he moves. Every part has its own: y runs
// along it, x round it, as if the fur were taken off and laid flat. z is how far, in metres, a
// point is inside the cream-coloured fur; less than 0 outside.
typedef struct {
  V at;
  float round; // x begins again after so much
} Fur;

static float angle_round(V q, V zero, V d) { return atan2f(dot(q, cross(d, zero)), dot(q, zero)); }

static Fur fur_on_torso(const Flesh *m, V p) {
  static const float high[LOBES] = {0, .75f, 1.5f, 2.1f}, // the lobes, when he lies out straight
      cream[] = {.30f, .50f, .95f, 1.08f, 1.0f, .84f, .80f, .84f}; // half its angle, rump to throat
  const float r = .56f;
  float d[LOBES], least = 1e9, all = 0;
  V q = {0, 0, 0};
  for (int i = 0; i < LOBES; i++)
    least = fminf(least, d[i] = to_lobe(&m->torso[i], p));
  for (int i = 0; i < LOBES; i++) {
    const Lobe *l = &m->torso[i];
    float w = expf((least - d[i]) * 7);
    V o = sub(p, l->c);
    q = add(q, mul(v3(dot(o, l->x), dot(o, l->y) + high[i], dot(o, l->z)), w));
    all += w;
  }
  q = mul(q, 1 / all);
  float a = atan2f(q.x, q.z), limit = spline(cream, COUNT(cream), (q.y + .6f) / 3);
  return (Fur){v3(a * r, q.y, (limit - fabsf(a)) * hypotf(q.x, q.z)), 2 * PI * r};
}

static Fur fur_on_head(const Flesh *m, V p) {
  static const V to_nose = {0, -.36f, .933f}, top = {0, .933f, .36f};
  // the cream begins below this height, from behind the cheek to the nose
  static const float line[] = {-.64f, -.42f, -.27f, -.18f, -.15f, -.19f, -.28f, -.40f};
  const float r = .40f;
  V q = into(&m->head, p);
  float a = atan2f(q.x, dot(q, top));
  float cream = spline(line, COUNT(line), (q.z + .25f) / 1.05f) - q.y;
  return (Fur){v3(a * r, 3 - dot(q, to_nose), cream * .8f), 2 * PI * r};
}

static Fur fur_on_rod(const Rod *l, V p, float r, float from) {
  V q = sub(p, l->a);
  float a = angle_round(q, l->zero, l->d), y = dot(q, l->d);
  return (Fur){v3(a * r, from + y, 0), 2 * PI * r};
}

// Legs and arms have no cream of their own: z says so.
#define NO_CREAM -.3f
static Fur fur_on_leg(const Flesh *m, int i, V p) {
  float h;
  to_leg(m, i, p, &h);
  Fur a = h >= 1.5f ? fur_on_rod(&m->leg[i].sole, p, .15f, THIGH + SHANK)
          : h >= 1  ? fur_on_rod(&m->leg[i].shank, p, .22f, THIGH)
                    : fur_on_rod(&m->leg[i].thigh, p, .42f, 0);
  a.at.z = NO_CREAM;
  return a;
}

static Fur fur_on_arm(const Flesh *m, int i, V p) {
  float h;
  to_arm(m, i, p, &h);
  Fur a = h >= 2   ? fur_on_rod(&m->arm[i].palm, p, .12f, UPPER_ARM + FOREARM)
          : h >= 1 ? fur_on_rod(&m->arm[i].fore, p, .16f, UPPER_ARM)
                   : fur_on_rod(&m->arm[i].upper, p, .24f, 0);
  a.at.z = NO_CREAM;
  return a;
}

static Fur fur_on_root(const Flesh *m, V p) { // as on the tail, which goes on from here
  int near = 0;
  float h, least = 1e9;
  for (int i = 0; i < ROOTS; i++) {
    float d = to_rod(&m->root[i], p, &h);
    if (d < least) {
      least = d;
      near = i;
    }
  }
  Fur a = fur_on_rod(&m->root[near], p, .55f, near * ROOT_END * TAIL_LENGTH / ROOTS);
  a.at.z = NO_CREAM;
  return a;
}

static Fur fur_on(const Flesh *m, int part, V p) {
  return part == TORSO  ? fur_on_torso(m, p)
         : part == HEAD ? fur_on_head(m, p)
         : part == ROOT ? fur_on_root(m, p)
         : part < LEGS  ? fur_on_arm(m, part - ARMS, p)
                        : fur_on_leg(m, part - LEGS, p);
}

// The edge of the cream has to run on from part to part, so it is mixed from all that are near.
static float cream_at(const Flesh *m, V p, const float *to) {
  float least = 1e9, sum = 0, all = 0;
  for (int i = 0; i < PARTS; i++)
    least = fminf(least, to[i]);
  for (int i = 0; i < PARTS; i++)
    if (to[i] < least + .25f) {
      float w = expf((least - to[i]) * 18);
      sum += w * clamp(fur_on(m, i, p).at.z, -.3f, .3f);
      all += w;
    }
  return sum / all;
}

// ---- his skin -------------------------------------------------------------------
typedef struct { // what is within reach of the line from a to b is knitted with cells of this size
  V a, b;
  float reach, cell;
  V low, high; // a box round it
} Patch;

typedef struct {
  V p, n;      // place on the skin, the way out of it
  V lit[2];    // the way it faces for the light, on the nearest part and on the next
  int part[2]; // which they are
  float to[2]; // how far from the skin of each
  float cream; // how far inside the cream-coloured fur
  float line;  // how sharp the fold is where the two meet, 0 to 1
} Knot;

typedef struct { // a box of cells; corners are numbered x first, then y, then z
  V from;
  float cell;
  int nx, ny, nz;
} Net;

enum { MOST_CORNERS = 1 << 20, MOST_KNOTS = 60000, BLOCK = 4 };
static float field[MOST_CORNERS]; // work space, filled anew for every patch
static int knot_in[MOST_CORNERS];
static Knot knots[MOST_KNOTS];

static float from_line(V p, V a, V b) {
  V way = sub(b, a), q = sub(p, a);
  return len(mad(q, way, -clamp(dot(q, way) / (dot(way, way) + 1e-9f), 0, 1)));
}

static V corner(const Net *g, int i, int j, int k) {
  return add(g->from, mul(v3(i, j, k), g->cell));
}

static const V CORNERS[4] = {{1, 1, 1}, {1, -1, -1}, {-1, 1, -1}, {-1, -1, 1}};

static V slope(const Flesh *m, V p, float e) { // the way out of his skin
  Touch t;
  V n = {0, 0, 0};
  for (int k = 0; k < 4; k++)
    n = add(n, mul(CORNERS[k], flesh(m, mad(p, CORNERS[k], e), &t)));
  return norm(n);
}

static V slope_of(const Flesh *m, int part, V p, float e) { // the way out of one part
  float soft;
  V n = {0, 0, 0};
  for (int k = 0; k < 4; k++)
    n = add(n, mul(CORNERS[k], to_part(m, part, mad(p, CORNERS[k], e), &soft)));
  return norm(n);
}

// How deep p lies in a narrow fold, 0 to 1. n: the way out of the skin there.
static float folded_in(const Flesh *m, V p, V n) {
  const float e = .22f;
  Touch t;
  return smooth(.48f, .20f, flesh(m, mad(p, n, e), &t) / e);
}

#define FOLD .16f // so near to the next part, its edge may be seen
static void tie(Knot *k, const Flesh *m, V p, float cell) {
  Touch t;
  for (int again = 0; again < 2; again++) { // onto the skin
    k->n = slope(m, p, cell * .2f);
    p = mad(p, k->n, -clamp(flesh(m, p, &t), -cell, cell));
  }
  k->p = p;
  int a = 0, b = -1;
  for (int i = 1; i < PARTS; i++)
    if (t.to[i] < t.to[a]) {
      b = a;
      a = i;
    } else if (b < 0 || t.to[i] < t.to[b])
      b = i;
  // no spots of shade in the small hollows of his face, nor where the upper arm lies in his skin
  float even = a == HEAD;
  for (int i = ARMS; i < LEGS; i++)
    even = fmaxf(even, smooth(.12f, .30f, t.soft[i]) * smooth(.40f, .20f, t.to[i] - t.to[a]));
  V n = even > 0 ? norm(mix(k->n, slope(m, p, .12f), even)) : k->n;
  k->part[0] = a;
  k->part[1] = b;
  k->to[0] = t.to[a];
  k->to[1] = t.to[b];
  k->lit[0] = k->lit[1] = n;
  k->line = 0;
  k->cream = cream_at(m, p, t.to);
  // the haunch lies on the body as a form of its own: no light gathers on the ledge between them,
  // and the line round it is enough, its fold needs no shade
  int legs = a >= LEGS || b >= LEGS, haunch = legs && (a == TORSO || b == TORSO);
  float gap = t.to[b] - t.to[a], hidden = gap < .35f && !legs ? folded_in(m, p, k->n) : 0;
  if (gap > (haunch ? .32f : FOLD)) {
    k->lit[0] = k->lit[1] = norm(mad(n, m->sun, -1.6f * hidden));
    return;
  }
  float soft = fmaxf(t.soft[a], t.soft[b]);
  if (a != TORSO && b != TORSO)
    soft = fminf(t.soft[a], t.soft[b]);
  V na = slope_of(m, a, p, cell * .2f), nb = slope_of(m, b, p, cell * .2f);
  float early = a >= LEGS || b >= LEGS ? .30f : 0; // the haunch is always drawn
  k->line = smooth(.55f - early, 1.05f - early, len(sub(na, nb))) * smooth(.22f, .10f, soft);
  if (k->line < .2f || gap > FOLD) // no crumbs of a line
    k->line = 0;
  float apart = haunch ? 1 : k->line;
  V dark = mul(m->sun, -1.6f * hidden); // no light gets into a fold
  k->lit[0] = norm(add(mix(n, na, apart), dark));
  k->lit[1] = norm(add(mix(n, nb, apart), dark));
  k->cream = lerp(k->cream, clamp(fur_on(m, a, p).at.z, -.3f, .3f), k->line);
}

// Looks at the flesh at all corners near the skin. Blocks of cells far from it stay at FAR.
#define FAR 1e9f
static void feel(const Flesh *m, const Net *g, int block) {
  Touch to;
  float half = .5f * BLOCK * g->cell;
  int bi = block % ((g->nx - 1) / BLOCK), rest = block / ((g->nx - 1) / BLOCK),
      bj = rest % ((g->ny - 1) / BLOCK), bk = rest / ((g->ny - 1) / BLOCK);
  V middle = add(corner(g, bi * BLOCK, bj * BLOCK, bk * BLOCK), v3(half, half, half));
  if (fabsf(flesh(m, middle, &to)) > 2.6f * half)
    return;
  for (int k = bk * BLOCK; k <= bk * BLOCK + BLOCK; k++)
    for (int j = bj * BLOCK; j <= bj * BLOCK + BLOCK; j++)
      for (int i = bi * BLOCK; i <= bi * BLOCK + BLOCK; i++) {
        float *v = &field[(k * g->ny + j) * g->nx + i];
        if (*v == FAR)
          *v = flesh(m, corner(g, i, j, k), &to);
      }
}

// One knot in every cell that the skin passes through, drawn onto the skin.
static int tie_knots(const Flesh *m, const Net *g) {
  static const int edge[12][2] = {{0, 1}, {2, 3}, {4, 5}, {6, 7}, {0, 2}, {1, 3},
                                  {4, 6}, {5, 7}, {0, 4}, {1, 5}, {2, 6}, {3, 7}};
  int n = 0, row = g->nx, layer = g->nx * g->ny;
  for (int k = 0; k < g->nz - 1; k++)
    for (int j = 0; j < g->ny - 1; j++)
      for (int i = 0; i < g->nx - 1; i++) {
        int o = k * layer + j * row + i, inside = 0, known = 1;
        float v[8];
        for (int c = 0; c < 8; c++) {
          v[c] = field[o + (c & 1) + (c >> 1 & 1) * row + (c >> 2) * layer];
          inside += v[c] < 0;
          known &= v[c] != FAR;
        }
        if (!known || inside == 0 || inside == 8 || n == MOST_KNOTS)
          continue;
        V sum = {0, 0, 0};
        int crossed = 0;
        for (int e = 0; e < 12; e++) {
          int a = edge[e][0], b = edge[e][1];
          if ((v[a] < 0) == (v[b] < 0))
            continue;
          float t = v[a] / (v[a] - v[b]);
          V p = v3(a & 1, a >> 1 & 1, a >> 2), q = v3(b & 1, b >> 1 & 1, b >> 2);
          sum = add(sum, mix(p, q, t));
          crossed++;
        }
        tie(&knots[n], m, add(corner(g, i, j, k), mul(sum, g->cell / crossed)), g->cell);
        knot_in[o] = n++;
      }
  return n;
}

// Corners that look away from the camera are turned until they just see it: a corner behind the
// edge of the form would get the wrong side's light.
static V seen_side(const Frame *f, V p, V n) {
  V eye = norm(sub(f->cam.o, p));
  float facing = dot(n, eye);
  return facing < .04f ? norm(mad(n, eye, .04f - facing)) : n;
}

typedef struct { // a corner, ready for tri()
  V p, n, l;
  V out; // the way out of him; n may be turned for the light
} Corner;

static V way_in_film(const Bones *b, V n) { // of a surface that is squashed with him
  const Axes *r = &b->root;
  return norm(add(mul(r->x, n.x / dot(r->x, r->x)),
                  add(mul(r->y, n.y / dot(r->y, r->y)), mul(r->z, n.z / dot(r->z, r->z)))));
}

static Corner in_film(const Frame *f, const Bones *b, V p, V n, V l) {
  Corner c = {.p = out_of(&b->root, p), .l = mul(l, b->size), .out = way_in_film(b, n)};
  c.n = seen_side(f, c.p, c.out);
  return c;
}

static int rides; // RIDES while a squirrel is drawn that the camera travels with

static void emit(Frame *f, const Corner *a, const Corner *b, const Corner *c, Part p) {
  p.flags |= rides;
  // what faces neither the camera nor the sun is not seen, and others throw its shadow
  V n = cross(sub(b->p, a->p), sub(c->p, a->p));
  if (dot(n, add(a->out, add(b->out, c->out))) < 0)
    n = mul(n, -1);
  if (dot(n, sub(f->cam.o, a->p)) < 0 && dot(n, f->sun) < 0)
    return;
  tri(f, a->p, b->p, c->p, a->n, b->n, c->n, a->l, b->l, c->l, p);
}

// Where two parts meet, their border runs through the triangles. They are cut along it, so that the
// fur of each side ends exactly there, and z of the place on the fur tells how far it is to the
// border instead of the cream's edge. The bits of a Part's number: which part [0 to 3], how strong
// the line along the border is [4 to 8], whether this side is cream [9].
typedef struct {
  V p, n, lit; // as in a Knot
  float cream, fold; // fold: how far from the border, less than 0 on the other part
} Point;

static void piece(Frame *f, const Bones *b, const Flesh *m, int part, const Point *p, float line) {
  Corner c[3];
  int strong = line * 31;
  float first = 0, cream = 0;
  for (int i = 0; i < 3; i++) {
    Fur l = fur_on(m, part, p[i].p);
    if (!i)
      first = l.at.x;
    l.at.x -= l.round * roundf((l.at.x - first) / l.round);
    l.at.z = (strong ? p[i].fold : p[i].cream) * b->edge;
    cream += p[i].cream;
    c[i] = in_film(f, b, p[i].p, p[i].lit, l.at);
    c[i].out = way_in_film(b, p[i].n);
  }
  int number = part;
  if (strong)
    number |= strong << 4 | (cream > 0) << 9;
  emit(f, &c[0], &c[1], &c[2], (Part){SQ_BODY, .id = number, .flags = CASTS});
}

static Point point_on(const Knot *k, int part, int other) {
  int side = k->part[0] == part ? 0 : 1; // seen from this part
  float a = k->to[side], b = k->part[!side] == other ? k->to[!side] : a + FOLD;
  float steep = fmaxf(len(sub(k->lit[0], k->lit[1])), .6f);
  return (Point){k->p, k->n, k->lit[side], k->cream, (b - a) / steep};
}

static Point between(Point a, Point b, float t) {
  return (Point){mix(a.p, b.p, t), norm(mix(a.n, b.n, t)), norm(mix(a.lit, b.lit, t)),
                 lerp(a.cream, b.cream, t), 0};
}

static void three(Frame *f, const Bones *b, const Flesh *m, const Knot *k0, const Knot *k1,
                  const Knot *k2) {
  const Knot *k[3] = {k0, k1, k2};
  int part = k0->part[0], other = -1, alone = -1;
  float line = (k0->line + k1->line + k2->line) / 3, near = 1e9;
  for (int i = 0; i < 3; i++) { // is one corner on another part than the other two?
    int a = k[i]->part[0], next = k[(i + 1) % 3]->part[0], last = k[(i + 2) % 3]->part[0];
    if (a != next && next == last)
      alone = i;
    near = fminf(near, k[i]->to[1] - k[i]->to[0]);
  }
  if (alone < 0) {
    other = k0->part[1];
    Point p[3] = {point_on(k0, part, other), point_on(k1, part, other), point_on(k2, part, other)};
    piece(f, b, m, part, p, near < .10f && k1->part[0] == part ? line : 0);
    return;
  }
  const Knot *a = k[alone], *c = k[(alone + 1) % 3], *d = k[(alone + 2) % 3];
  part = a->part[0];
  other = c->part[0];
  float ga = a->to[1] - a->to[0], gc = c->to[1] - c->to[0], gd = d->to[1] - d->to[0];
  float t = clamp(ga / (ga + gc + 1e-6f), 0, 1), u = clamp(ga / (ga + gd + 1e-6f), 0, 1);
  for (int side = 0; side < 2; side++) {
    int me = side ? other : part, it = side ? part : other;
    Point pa = point_on(a, me, it), pc = point_on(c, me, it), pd = point_on(d, me, it),
          x = between(pa, pc, t), y = between(pa, pd, u);
    if (!side)
      piece(f, b, m, me, (const Point[3]){pa, x, y}, line);
    else {
      piece(f, b, m, me, (const Point[3]){x, pc, pd}, line);
      piece(f, b, m, me, (const Point[3]){x, pd, y}, line);
    }
  }
}

static void mesh(Frame *f, const Bones *b, const Flesh *m, const int *at) { // four knots
  const Knot *k[4];
  for (int i = 0; i < 4; i++)
    k[i] = &knots[at[i]];
  int turn = dot(k[0]->n, k[2]->n) < dot(k[1]->n, k[3]->n); // fold along the flatter diagonal
  three(f, b, m, k[turn], k[turn + 1], k[turn + 2]);
  three(f, b, m, k[turn], k[turn + 2], k[(turn + 3) & 3]);
}

static void knit(Frame *f, const Bones *b, const Flesh *m, const Patch *all, int which) {
  const Patch *me = &all[which];
  V low = me->low, high = me->high;
  float block = me->cell * BLOCK; // boxes begin and end with a whole block of cells
  int x0 = floori(low.x / block), y0 = floori(low.y / block), z0 = floori(low.z / block);
  int bx = floori(high.x / block) + 1 - x0, by = floori(high.y / block) + 1 - y0,
      bz = floori(high.z / block) + 1 - z0;
  Net g = {mul(v3(x0, y0, z0), block), me->cell, bx * BLOCK + 1, by * BLOCK + 1, bz * BLOCK + 1};
  int corners = g.nx * g.ny * g.nz, row = g.nx, layer = g.nx * g.ny;
  if (corners > MOST_CORNERS)
    return;
  for (int i = 0; i < corners; i++) {
    field[i] = FAR;
    knot_in[i] = -1;
  }
  for (int i = 0; i < bx * by * bz; i++)
    feel(m, &g, i);
  tie_knots(m, &g);
  const int side[3] = {1, row, layer};
  for (int k = 1; k < g.nz - 1; k++)
    for (int j = 1; j < g.ny - 1; j++)
      for (int i = 1; i < g.nx - 1; i++) {
        int o = k * layer + j * row + i;
        if (field[o] == FAR)
          continue;
        for (int d = 0; d < 3; d++) { // the skin crosses this edge: four cells meet at it
          float v = field[o + side[d]];
          if (v == FAR || (v < 0) == (field[o] < 0))
            continue;
          int u = side[(d + 1) % 3], w = side[(d + 2) % 3];
          int at[4] = {knot_in[o], knot_in[o - u], knot_in[o - u - w], knot_in[o - w]};
          if (at[0] < 0 || at[1] < 0 || at[2] < 0 || at[3] < 0)
            continue;
          V middle = mul(add(add(knots[at[0]].p, knots[at[1]].p),
                             add(knots[at[2]].p, knots[at[3]].p)), .25f);
          int mine = from_line(middle, me->a, me->b) < me->reach;
          for (int q = 0; q < which && mine; q++) // finer ones come first, with a little overlap
            mine = from_line(middle, all[q].a, all[q].b) > all[q].reach - me->cell;
          if (mine)
            mesh(f, b, m, at);
        }
      }
}

static void surround(Patch *a, V p, float r) {
  a->low = v3(fminf(a->low.x, p.x - r), fminf(a->low.y, p.y - r), fminf(a->low.z, p.z - r));
  a->high = v3(fmaxf(a->high.x, p.x + r), fmaxf(a->high.y, p.y + r), fmaxf(a->high.z, p.z + r));
}

static Patch patch(V a, V b, float reach, float cell) {
  Patch p = {a, b, reach, cell, a, a};
  surround(&p, a, reach + 2 * cell);
  surround(&p, b, reach + 2 * cell);
  return p;
}

static void draw_skin(Frame *f, const Bones *b, const Flesh *m, int level) {
  static const float cell[4][4] = {{0}, {0, 0, 0, .15f}, {.05f, .058f, .072f, .10f},
                                   {.031f, .042f, .050f, .074f}}; // hands, feet, head, the rest
  Patch all[6], *rest;
  int n = 0;
  for (int i = 0; i < 2 && level > 1; i++) {
    const Axes *a = &b->arm[i].hand;
    all[n++] = patch(mad(a->o, a->y, .02f), mad(a->o, a->y, .40f), .24f, cell[level][0]);
  }
  for (int i = 0; i < 2 && level > 1; i++)
    all[n++] = patch(b->leg[i].sole.o, mad(b->leg[i].toes.o, b->leg[i].toes.z, .26f), .25f,
                     cell[level][1]);
  if (level > 1)
    all[n++] = patch(out_of(&b->head, v3(0, .02f, -.10f)), out_of(&b->head, v3(0, -.24f, .44f)),
                     .66f, cell[level][2]);
  rest = &all[n++];
  *rest = patch(b->spine[SPINE / 2].o, b->head.o, 0, cell[level][3]);
  rest->reach = 1e9;
  for (int i = 0; i <= SPINE; i++)
    surround(rest, b->spine[i].o, .85f);
  surround(rest, m->torso[1].c, 1);
  surround(rest, b->head.o, 1);
  surround(rest, tail_at(b, ROOT_END).o, .6f);
  for (int i = 0; i < 2; i++) {
    surround(rest, b->leg[i].knee, .5f);
    surround(rest, b->leg[i].sole.o, .3f);
    surround(rest, b->leg[i].toes.o, .6f);
    surround(rest, b->arm[i].elbow, .4f);
    surround(rest, b->arm[i].hand.o, .6f);
  }
  for (int i = 0; i < n; i++)
    knit(f, b, m, all, i);
}

// ---- shapes of their own: tail, ears, eyes, claws -------------------------------
enum { ROWS = 72, COLS = 24 };
typedef struct { // rows of corners along a thing, each once round it: the last lies on the first
  int rows, cols;
  V p[ROWS][COLS + 1], l[ROWS][COLS + 1];
} Sheet;
static Sheet sheet; // work space

// a: the ring's middle, y along the thing. The angle runs from a.z towards a.x, from -PI to PI.
static float ring_angle(int col) { return (2.f * col / sheet.cols - 1) * PI; }

// lit: the way it all faces for the light; 0: each part as it lies.
static void sew(Frame *f, const Bones *b, Part part, const V *lit) {
  static Corner c[ROWS][COLS + 1];
  int rows = sheet.rows, cols = sheet.cols;
  for (int r = 0; r < rows; r++)
    for (int i = 0; i <= cols; i++) {
      int r0 = r ? r - 1 : 0, r1 = r < rows - 1 ? r + 1 : r, i0 = i ? i - 1 : cols - 1,
          i1 = i < cols ? i + 1 : 1;
      V n = cross(sub(sheet.p[r][i1], sheet.p[r][i0]), sub(sheet.p[r1][i], sheet.p[r0][i]));
      c[r][i] = in_film(f, b, sheet.p[r][i], lit ? *lit : norm(n), sheet.l[r][i]);
    }
  for (int r = 0; r < rows - 1; r++)
    for (int i = 0; i < cols; i++) {
      emit(f, &c[r][i], &c[r][i + 1], &c[r + 1][i + 1], part);
      emit(f, &c[r][i], &c[r + 1][i + 1], &c[r + 1][i], part);
    }
}

static V on_tail(const Bones *b, float u, float a, float *thick, V *out, V *along) {
  Axes x = tail_at(b, u);
  float r = *thick = brush_at(b, u);
  *out = norm(add(mul(x.x, sinf(a) * TAIL_FLAT), mul(x.z, cosf(a))));
  *along = x.y;
  return add(x.o, add(mul(x.x, r * sinf(a)), mul(x.z, r * TAIL_FLAT * cosf(a))));
}

// A lock of hair: slim, three-sided, bent like a flame. It has the light of the surface it stands
// on, so it shows only at the edge of the form.
typedef struct {
  V foot, out;     // out: of the surface it stands on
  V way, bend;     // where it points at its foot, and what is added to that on the way to the tip
  float wide, l;   // half its width at the foot, its length
  V place;         // of the foot on the fur
  float tip;       // what is added to its z on the way to the tip
  float bud;       // 1: it grows out thin and is widest further up
  Part part;
} Lock;

static void lock(Frame *f, const Bones *b, Lock k) {
  V side = norm(cross(k.way, k.out)), up = norm(cross(side, k.way)); // up: away from the surface
  const V ring[3] = {up, sub(mul(side, .9f), mul(up, .5f)), sub(mul(side, -.9f), mul(up, .5f))};
  Corner c[2][3];
  for (int r = 0; r < 2; r++) {
    float v = r * (.5f - .16f * k.bud), wide = k.wide;
    wide *= r ? 1 - .32f * (1 - k.bud) : 1 - .8f * k.bud;
    V p = add(k.foot, mul(add(mul(k.way, v), mul(k.bend, v * v)), k.l));
    for (int i = 0; i < 3; i++)
      c[r][i] = in_film(f, b, mad(p, ring[i], wide), k.out,
                        add(k.place, v3(((i == 1) - (i == 2)) * wide, v * k.l, v * k.tip)));
  }
  Corner tip = in_film(f, b, add(k.foot, mul(add(k.way, k.bend), k.l)), k.out,
                       add(k.place, v3(0, k.l, k.tip)));
  for (int i = 0; i < 3; i++) {
    int j = (i + 1) % 3;
    emit(f, &c[0][i], &c[0][j], &c[1][j], k.part);
    emit(f, &c[0][i], &c[1][j], &c[1][i], k.part);
    emit(f, &c[1][i], &c[1][j], &tip, k.part);
  }
}

// The place on the tail's fur: the hair is parted along the back of it (angle 0) and runs from
// there aslant to both sides.
static V combed(float a, float u, float z) {
  const float round = .55f, slant = .38f;
  float x = a * round, y = u * TAIL_LENGTH, side = a < 0 ? -1 : 1;
  return v3(x * cosf(slant) - side * y * sinf(slant), y * cosf(slant) + side * x * sinf(slant), z);
}

// In the number of a piece of tail, and of the hair at its root: no shadow falls on it, or the
// branch he sits on would draw stripes across it.
enum { CLEAR = 16, CLEAR_HAIR = 1 << 10 };

// Hair of the rump that lies over the place where the tail's own hair begins: strands of very
// different length, so that no ring is seen. Each follows the tail through its middle to its tip.
static void draw_skirt(Frame *f, const Bones *b, int level, int hangs) {
  static const int hairs[] = {0, 9, 22, 44};
  float large = level == 3 ? 1 : level == 2 ? 1.4f : 2;
  for (int i = 0; i < hairs[level]; i++) {
    float a = 2 * PI * (i + .5f) / hairs[level] - PI, x = rnd(i, 3, 71), y = rnd(i, 4, 71);
    float u = ROOT_END * lerp(.70f, 1.05f, x), l = lerp(.34f, 1.15f, y * y), thick;
    float wide = lerp(.085f, .060f, y) * large, aside = .25f * (rnd(i, 5, 71) - .5f);
    V out, there, along, foot = on_tail(b, u, a, &thick, &out, &along);
    V middle = on_tail(b, u + .5f * l / TAIL_LENGTH, a + .5f * aside, &thick, &there, &along);
    middle = mad(middle, there, -.1f * wide);
    V tip = on_tail(b, u + l / TAIL_LENGTH, a + aside, &thick, &there, &along);
    tip = mad(tip, there, -.012f); // it ends in the fur, or it would throw specks of shade
    foot = mad(foot, out, -.5f * wide);
    V bend = mul(sub(add(foot, tip), mul(middle, 2)), 2 / l);
    lock(f, b, (Lock){.foot = foot,
                      .out = out,
                      .way = sub(mul(sub(tip, foot), 1 / l), bend),
                      .bend = bend,
                      .wide = wide,
                      .l = l,
                      .place = v3(a * .55f, u * TAIL_LENGTH, NO_CREAM),
                      .part = {SQ_BODY, .id = ROOT | (hangs ? CLEAR_HAIR : 0)}});
  }
}

static void draw_tail(Frame *f, const Bones *b, int level, int hangs) {
  static const int rows[] = {0, 14, 30, 56}, cols[] = {0, 7, 12, 18}, locks[] = {0, 40, 190, 460};
  int clear = hangs ? CLEAR : 0;
  sheet.rows = rows[level];
  sheet.cols = cols[level];
  for (int r = 0; r < sheet.rows; r++) {
    float u = r == sheet.rows - 1 ? 1 : lerp(.6f * ROOT_END, 1, (float)r / (sheet.rows - 1)), thick,
          inside = .2f * smooth(1.35f * ROOT_END, .8f * ROOT_END, u);
    for (int i = 0; i <= sheet.cols; i++) {
      V out, along, p = on_tail(b, u, ring_angle(i), &thick, &out, &along);
      if (r == 0 || r == sheet.rows - 1) // closed at both ends
        p = mix(tail_at(b, u).o, p, .02f);
      p = mix(p, tail_at(b, u).o, inside); // it comes out of the fur of the rump
      sheet.p[r][i] = p;
      // z: less than 0, how far it is to the parting; near the ends there is none
      float ends = .4f * (smooth(.22f, .10f, u) + smooth(.75f, .9f, u)),
            parted = fabsf(ring_angle(i)) * thick + ends;
      sheet.l[r][i] = combed(ring_angle(i), u, -parted * b->edge);
    }
  }
  sew(f, b, (Part){SQ_TAIL, .id = clear, .flags = CASTS}, 0);
  V eye = into(&b->root, f->cam.o);
  eye = v3(eye.x / dot(b->root.x, b->root.x), eye.y / dot(b->root.y, b->root.y),
           eye.z / dot(b->root.z, b->root.z));
  float large = level == 3 ? 1 : level == 2 ? 1.5f : 2.4f;
  for (int i = 0; i < locks[level]; i++) { // spread evenly by the golden angle
    float u = ROOT_END + (1.01f - ROOT_END) * powf((i + .5f) / locks[level], .85f), thick;
    float a = fmodf(i * 2.39996f, 2 * PI) - PI, x = rnd(i, 1, 71), y = rnd(i, 2, 71);
    V out, along, p = on_tail(b, fminf(u, .995f), a, &thick, &out, &along);
    float edge = 1 - fabsf(dot(out, norm(sub(eye, p)))); // 1 where the form turns away
    float shows = smooth(.15f, .55f, edge);
    if (shows <= 0)
      continue;
    float end = smooth(.78f, 1, u); // the tip is a thin wisp
    float stands = lerp(.35f, .75f, x) * shows * (1 - .5f * end);
    float l = (.20f + .42f * thick + .34f * end) * lerp(.65f, 1.3f, y);
    V side = cross(along, out);
    lock(f, b, (Lock){.foot = mad(p, out, -.07f * large),
                      .out = out,
                      .way = norm(add(mad(mul(along, cosf(stands)), out, sinf(stands)),
                                      mul(side, (x - .5f) * .4f))),
                      .bend = add(mul(along, .30f), mul(out, -.20f * shows)),
                      .wide = .062f * large * (.6f + thick) * (1 - .3f * end),
                      .l = l,
                      .place = combed(a, u, 0),
                      .tip = shows,
                      .part = {SQ_TAIL, .id = clear | (i & 7)}});
  }
}

static void draw_ear(Frame *f, const Bones *b, int i, int level, float flick) {
  static const float wide[] = {.185f, .228f, .222f, .185f, .125f, .045f};
  static const int rows[] = {0, 4, 6, 10}, cols[] = {0, 5, 8, 16}, hairs[] = {0, 2, 5, 9};
  const float l = .56f, far = level == 1 ? 1.25f : 1;
  float side = i == LEFT ? -1 : 1;
  Axes e = b->head;
  e.o = out_of(&b->head, v3(side * .275f, .28f, -.20f));
  spin(&e.y, &e.x, side * (b->pose.ear_out + 10 * fabsf(flick)) * DEG);
  spin(&e.y, &e.z, -b->pose.ear * DEG);
  spin(&e.z, &e.x, side * .75f + flick * .9f); // it opens forward and outward
  sheet.rows = rows[level];
  sheet.cols = cols[level];
  for (int r = 0; r < sheet.rows; r++) {
    float u = (float)r / (sheet.rows - 1), w = spline(wide, COUNT(wide), u) * far;
    if (r == sheet.rows - 1)
      w = .004f;
    for (int c = 0; c <= sheet.cols; c++) {
      float a = ring_angle(c), x = sinf(a), hollow = (1 - x * x) * .46f * w;
      V p = v3(w * x, u * l * far, -hollow + .20f * w * cosf(a) - .10f * u * u);
      sheet.p[r][c] = out_of(&e, p);
      // z: 1 in the hollow, which ends in a point, 0 on the rim and behind, less than 0 in the tuft
      float in = cosf(a) > 0 ? smooth(.96f, .60f, fabsf(x) + .55f * smooth(.45f, 1, u)) : 0;
      sheet.l[r][c] = v3(w * a, u * l, in);
    }
  }
  sew(f, b, (Part){SQ_EAR, .id = i, .flags = CASTS}, 0);
  // the tuft: hairs that begin far down on the ear, are thickest where it ends and close to a soft
  // point, so that its outline runs on into theirs
  for (int k = 0; k < hairs[level]; k++) {
    float x = hairs[level] > 1 ? 2.f * k / (hairs[level] - 1) - 1 : 0, y = rnd(k, i, 73);
    float u = .60f - .16f * x * x;
    V foot = out_of(&e, v3(x * .74f * spline(wide, COUNT(wide), u) * far, u * l * far,
                           -.065f - .035f * (k & 1)));
    lock(f, b, (Lock){.foot = foot,
                      .out = norm(add(mul(e.z, k & 1 ? -1 : 1), mul(e.x, x))),
                      .way = norm(add(e.y, add(mul(e.x, -.06f * x), mul(e.z, -.10f)))),
                      .bend = add(mul(e.x, -.10f * x + .06f * side), mul(e.z, -.16f - .06f * y)),
                      .wide = .046f * (level == 3 ? 1 : 1.6f) * HEAD_SIZE,
                      .l = (.60f - .16f * x * x + .07f * (y - .5f)) * far * HEAD_SIZE,
                      .bud = 1,
                      .place = v3(k * .1f, 0, 0),
                      .tip = -1,
                      .part = {SQ_EAR, .id = 2 + (k & 3)}});
  }
}

static V out_of_face(V q) { // the way out of the head's skin at q, seen from the head
  const float e = .01f;
  float d = to_head(q);
  return norm(v3(to_head(add(q, v3(e, 0, 0))) - d, to_head(add(q, v3(0, e, 0))) - d,
                 to_head(add(q, v3(0, 0, e))) - d));
}

static V on_face(V q) { // the nearest place on that skin
  for (int k = 0; k < 4; k++)
    q = mad(q, out_of_face(q), -to_head(q));
  return q;
}

#define EYE_WIDE .142f
#define EYE_HIGH .152f
static Axes eye_on_head(int i) { // x to the nose, y up, z out; in the head's own measure
  Axes e;
  e.z = norm(v3(.77f, .15f, .62f));
  e.o = mad(on_face(v3(.40f, .055f, .235f)), e.z, -.050f);
  e.x = across(e.z, v3(0, -.18f, 1));
  e.y = cross(e.z, e.x);
  if (e.y.y < 0)
    e.y = mul(e.y, -1);
  if (i == LEFT) {
    e.o.x = -e.o.x;
    e.x.x = -e.x.x;
    e.y.x = -e.y.x;
    e.z.x = -e.z.x;
  }
  return e;
}

#define LID_LOW(x) (-.62f + .22f * (x) * (x)) // the edge of the shut lid, on a ball of radius 1

// A dark line on the skin of his head, through places seen from the head; out: the way out of the
// skin at each. line() would shine through his paws, so this is a strip that lies on the fur.
enum { ON_LINE = 12, OF_LASHES = 1, OF_MOUTH };
static void skin_line(Frame *f, const Bones *b, const V *p, const V *out, int n, float wide,
                      int which) {
  Corner c[ON_LINE][2];
  for (int i = 0; i < n; i++) {
    float u = (float)i / (n - 1), w = wide * (1 - .7f * powf(fabsf(2 * u - 1), 3));
    V way = sub(p[i < n - 1 ? i + 1 : i], p[i ? i - 1 : 0]), side = norm(cross(way, out[i]));
    for (int k = 0; k < 2; k++)
      c[i][k] = in_film(f, b, out_of(&b->head, mad(mad(p[i], out[i], .012f), side, w * (k - .5f))),
                        norm(turned_by(&b->head, out[i])), v3(w * k, u * n * wide, 0));
  }
  for (int i = 0; i < n - 1; i++) {
    emit(f, &c[i][0], &c[i][1], &c[i + 1][1], (Part){SQ_CLAW, .id = which});
    emit(f, &c[i][0], &c[i + 1][1], &c[i + 1][0], (Part){SQ_CLAW, .id = which});
  }
}

static void draw_lashes(Frame *f, const Bones *b, const Axes *e, V half, float thinnest) {
  V p[10], out[10];
  for (int k = 0; k < COUNT(p); k++) {
    float x = lerp(-.80f, .74f, k / (COUNT(p) - 1.f)), y = LID_LOW(x);
    V u = v3(x, y, sqrtf(fmaxf(1 - x * x - y * y, 0)));
    p[k] = out_of(e, mulv(u, half));
    float under = fmaxf(-to_head(p[k]), 0); // on the lid, or on the cheek where that is higher
    p[k] = mad(p[k], e->z, under);
    V lid = turned_by(e, norm(v3(u.x / half.x, u.y / half.y, u.z / half.z)));
    out[k] = norm(add(lid, mul(e->z, 1 + 20 * under)));
  }
  skin_line(f, b, p, out, COUNT(p), fmaxf(.036f, thinnest), OF_LASHES);
}

// The ball bulges out of the head; its paint draws glint and lids. Round it lies a pale rim. When
// it is quite shut there is only fur, and the dark line where the lids meet.
static void draw_eye(Frame *f, const Bones *b, const Flesh *m, int i, int level, float blink,
                     float wide, float thinnest) {
  static const int rows[] = {0, 4, 6, 9}, cols[] = {0, 8, 12, 24};
  Axes e = eye_on_head(i);
  int shut = (int)(clamp(blink, 0, 1) * 63 + .5f) << 4, closed = level > 1 && blink > .94f;
  float large = (level == 1 ? 1.35f : 1) * (1 + .12f * wide), way = i == LEFT ? -1 : 1;
  V half = v3(EYE_WIDE * large, EYE_HIGH * large, .108f * large);
  sheet.rows = rows[level];
  sheet.cols = cols[level];
  for (int r = 0; r < sheet.rows; r++)
    for (int c = 0; c <= sheet.cols; c++) {
      float w = 1.7f * (1 - (float)r / (sheet.rows - 1)) + .01f, a = way * ring_angle(c);
      V u = v3(sinf(w) * sinf(a), sinf(w) * cosf(a), cosf(w));
      V p = sheet.p[r][c] = out_of(&b->head, out_of(&e, mulv(u, half)));
      sheet.l[r][c] = closed ? fur_on_head(m, p).at : u;
      if (closed)
        sheet.l[r][c].z = NO_CREAM;
    }
  Part lid = {SQ_BODY, .id = HEAD, .flags = CASTS}, eye = {SQ_EYE, .id = shut | i};
  sew(f, b, closed ? lid : eye, 0);
  if (closed)
    draw_lashes(f, b, &e, half, thinnest);
  if (closed || level == 1)
    return;
  sheet.rows = 4;
  for (int r = 0; r < sheet.rows; r++) // it lies on the skin, its edges sink in
    for (int c = 0; c <= sheet.cols; c++) {
      float k = r / (sheet.rows - 1.f), a = ring_angle(c), out = lerp(.78f, 1.19f, k);
      V p = on_face(out_of(&e, v3(sinf(a) * out * half.x, cosf(a) * out * half.y, .055f)));
      p = mad(p, e.z, r == 3 ? -.012f : .020f);
      sheet.p[r][c] = out_of(&b->head, p);
      sheet.l[r][c] = v3(a * .2f, k * .1f, .2f);
    }
  V out = norm(turned_by(&b->head, e.z));
  sew(f, b, (Part){SQ_LID, .id = shut}, &out);
}

static void draw_claw(Frame *f, const Bones *b, const Rod *tip, V down) {
  V a = mad(tip->a, tip->d, tip->l), way = norm(add(tip->d, mul(down, .7f)));
  limb(f, out_of(&b->root, mad(a, tip->d, .01f)), out_of(&b->root, mad(a, way, .060f)),
       .021f * b->size, .002f * b->size, 4, (Part){SQ_CLAW, .flags = rides});
}

static void draw_mouth(Frame *f, const Bones *b, float thinnest) { // from cheek to cheek
  static const V at[] = {{.160f, -.483f, .48f}, {.125f, -.483f, .54f}, {.080f, -.480f, .60f},
                         {.035f, -.462f, .66f}, {0, -.425f, .70f}};
  enum { HALF = COUNT(at) - 1 };
  V p[2 * HALF + 1], out[2 * HALF + 1], split[2] = {{0, -.365f, .73f}, {0, -.425f, .70f}}, ahead[2];
  for (int i = 0; i <= 2 * HALF; i++) {
    V q = at[i <= HALF ? i : 2 * HALF - i];
    p[i] = on_face(v3(i <= HALF ? q.x : -q.x, q.y, q.z));
    out[i] = out_of_face(p[i]);
  }
  skin_line(f, b, p, out, COUNT(p), fmaxf(.026f, thinnest), OF_MOUTH);
  for (int i = 0; i < 2; i++) { // and up to the nose
    split[i] = on_face(split[i]);
    ahead[i] = out_of_face(split[i]);
  }
  skin_line(f, b, split, ahead, 2, fmaxf(.030f, thinnest), OF_MOUTH);
}

static void draw_face(Frame *f, const Bones *b, const Flesh *m, const Squirrel *s, int level) {
  float thinnest = 1.5f * stroke_size(f, s->at) / b->size; // or a line would break up
  for (int i = 0; i < 2; i++) {
    draw_ear(f, b, i, level, s->flick[i]);
    draw_eye(f, b, m, i, level, s->blink, s->wide, thinnest);
  }
  const Axes *h = &b->head;
  V x = turned_by(&b->root, h->x), y = turned_by(&b->root, h->y), z = turned_by(&b->root, h->z);
  float large = level == 3 ? 1 : 1.3f;
  egg(f, out_of(&b->root, out_of(h, v3(0, -.292f, .708f))), mul(x, .086f * large),
      mul(add(mul(y, .058f), mul(z, .02f)), large), mul(z, .058f), 12, 7,
      (Part){SQ_NOSE, .flags = rides});
  if (level == 3 && s->holds != SQ_IN_MOUTH)
    draw_mouth(f, b, thinnest);
}

static int level_of(const Frame *f, const Squirrel *s) { // by his height in the picture
  if (s->detail > 0)
    return s->detail > 3 ? 3 : s->detail;
  // his height in 1/1080 of the picture's
  float tall = 3.3f * (s->size > 0 ? s->size : 1) / stroke_size(f, s->at);
  return tall > 210 ? 3 : tall > 75 ? 2 : 1;
}

static void draw_acorn(Frame *f, const Axes *a);

void squirrel(Frame *f, Squirrel s) {
  if (!f->plan) // the engine only asks for the camera
    return;
  Bones b = bones_of(&s);
  int level = level_of(f, &s);
  // where a colour ends its strokes are rough by their own width. Far away one stroke is as wide as
  // he is: there the edges are drawn as if he were near
  b.edge = fmaxf(1, 9 * stroke_size(f, s.at) / (.12f * b.size));
  rides = s.rides ? RIDES : 0;
  Flesh m = flesh_on(&b, f->sun, level == 1 ? .15f : level == 2 ? .08f : 0, level > 2);
  draw_skin(f, &b, &m, level);
  draw_tail(f, &b, level, s.perch > .5f);
  draw_skirt(f, &b, level, s.perch > .5f);
  draw_face(f, &b, &m, &s, level);
  for (int i = 0; i < 2 && level > 2; i++)
    for (int k = 0; k < FINGERS; k++) {
      draw_claw(f, &b, &m.arm[i].finger[k][1], b.arm[i].hand.z);
      draw_claw(f, &b, &m.leg[i].toe[k][1], mul(b.leg[i].toes.y, -1));
    }
  if (s.holds == SQ_IN_PAWS || s.holds == SQ_IN_MOUTH) {
    Axes a = {.o = out_of(&b.root, b.acorn.o), .y = norm(turned_by(&b.root, b.acorn.y))};
    a.x = across(a.y, turned_by(&b.root, b.acorn.x));
    a.z = cross(a.x, a.y);
    a.x = mul(a.x, NUT * b.size);
    a.y = mul(a.y, NUT * b.size);
    a.z = mul(a.z, NUT * b.size);
    draw_acorn(f, &a);
  } else if (s.holds == SQ_LOOSE)
    acorn(f, s.acorn_at, s.acorn_up, NUT * b.size);
  V spot = squirrel_spot(s);
  if (s.heap > 0 || s.hole > 0)
    dug_earth(f, spot, s.heap, s.hole, b.size, s.ground);
  if (s.dirt > 0)
    flying_earth(f, spot, s.heading, s.dirt, s.dirt_end, b.size, s.ground);
  rides = 0;
}

// ---- his paint ------------------------------------------------------------------
#define CRUMB 16 // numbers of earth: from here on single pieces, before it the heap
static float nib_at(const Frame *f, const Spot *s) { // width of a stroke here, in metres
  return 9 * s->dist / f->cam.f * f->cam.cy / 540;
}

// His tones have calmer edges than the engine's: a stroke strays less from its neighbours.
static int tone_on(const Spot *s) {
  int small = s->mat == SQ_NUT || s->mat == SQ_CUP || s->mat == SQ_LID; // no room for stray strokes
  float nl = s->nl - (small ? .16f : .11f) * s->jn;
  int shadow = s->shadow || (s->tone == 2 && nl > .2f); // or the sun has not reached him yet
  int clear = s->mat == SQ_TAIL ? CLEAR : s->mat == SQ_BODY ? CLEAR_HAIR : 0;
  if (shadow && !(s->id & clear))
    return 2;
  return nl > .33f ? 0 : nl > .07f ? 1 : 2;
}

static V paint_eye(const Frame *f, Spot *s, int tone) { // local: a place on a ball of radius 1
  V l = s->local;
  float shut = (s->id >> 4) / 63.f;
  float lid = lerp(1.25f, -.62f, shut) - .22f * l.x * l.x * (1 - 2 * shut); // height of its edge
  if (l.y > lid + .09f)
    return f->ink[SQ_FUR][tone];
  if (l.y > lid - .07f)
    return f->ink[SQ_DARK][0];
  if (shut > .9f) // the lower lid
    return f->ink[SQ_FUR][tone];
  // the sky in it: always up and on the sunny side, wherever he is seen from
  float side = .34f * clamp(2 * dot(f->sun, f->cam.R), -1, 1);
  float x = dot(s->n, f->cam.R), y = dot(s->n, f->cam.U);
  float glint = hypotf(x - side, y - .42f), small = hypotf(x + side, y + .40f);
  if (glint > .20f && small > .09f)
    return f->ink[SQ_DARK][tone];
  s->glow = 1;
  return glint < .20f ? v3(1, .99f, .96f) : f->ink[SQ_CREAM][1];
}

static V paint_fur(const Frame *f, const Spot *s, int tone) {
  float nib = nib_at(f, s), rough = s->jn * nib; // the edge of a colour, stroke by stroke
  int line = s->id >> 4 & 31, cream = line ? s->id >> 9 & 1 : s->local.z + rough > 0;
  if (line && fabsf(s->local.z) < nib * (.26f + .14f * s->jn) * line / 31)
    return mul(f->ink[SQ_FUR][2], tone == 2 && !cream ? .75f : 1);
  return f->ink[cream ? SQ_CREAM : SQ_FUR][tone];
}

static V paint_cup(const Frame *f, const Spot *s, int tone) { // rows of scales
  float x = s->local.x / .055f, y = s->local.y / .045f;
  int row = floori(y);
  x += .5f * (row & 1);
  float scale = hypotf(x - floorf(x) - .5f, (y - row) * .9f);
  return f->ink[SQ_SCALES][scale > .62f && tone < 2 ? tone + 1 : tone];
}

V squirrel_paint(const Frame *f, Spot *s) {
  int tone = tone_on(s), darker = tone < 2 ? tone + 1 : 2;
  float z = s->local.z;
  switch (s->mat) {
  case SQ_EYE: return paint_eye(f, s, tone);
  case SQ_BODY: return paint_fur(f, s, tone);
  case SQ_LID: // when the eye shuts the lids are drawn over most of the rim
    if (s->local.y < .062f * (s->id >> 4) / 63)
      return f->ink[SQ_FUR][tone];
    return mix(f->ink[SQ_CREAM][tone], f->ink[SQ_RIM][tone], .25f);
  case SQ_TAIL:
    if (z < 0 && -z < nib_at(f, s) * (.22f + .2f * s->jn)) // the parting
      return tone < 2 ? f->ink[SQ_FUR][darker] : mul(f->ink[SQ_FUR][2], .8f);
    return f->ink[z + s->jn * .2f > .50f ? SQ_RIM : SQ_FUR][tone];
  case SQ_EAR:
    if (z > .5f)
      return f->ink[SQ_PINK][tone];
    return f->ink[SQ_FUR][z < -.45f && !tone ? 1 : tone]; // the tuft is a little darker
  case SQ_NOSE: return f->ink[SQ_PINK][darker];
  case SQ_CLAW: // and the lines on his face
    return s->id == OF_MOUTH    ? f->ink[SQ_PINK][2]
           : s->id == OF_LASHES ? f->ink[SQ_DARK][0]
                                : mix(f->ink[SQ_DARK][0], f->ink[SQ_FUR][2], .55f);
  case SQ_NUT: // smooth: it shines
    if (!tone && s->nl - .16f * s->jn > .86f)
      return mix(f->ink[SQ_BROWN][0], f->ink[SQ_CREAM][0], .45f);
    return f->ink[SQ_BROWN][tone];
  case SQ_CUP: return paint_cup(f, s, tone);
  default: // earth; its hole is dark, its crumbs never are
    if (s->id >= CRUMB)
      return f->ink[SQ_EARTH][tone ? 1 : 0];
    return mul(f->ink[SQ_EARTH][z > .5f ? 2 : tone], z > .5f ? .72f : 1);
  }
}

// ---- things of his --------------------------------------------------------------
// a: its middle, y to the cup; the lengths of its directions hold its size.
static void draw_acorn(Frame *f, const Axes *a) {
  static const V nut[] = {{0, -.283f}, {.010f, -.280f}, {.013f, -.255f}, {.034f, -.238f},
                          {.074f, -.212f}, {.112f, -.172f}, {.140f, -.120f}, {.156f, -.060f},
                          {.160f, 0}, {.155f, .060f}, {.140f, .110f}},
                 stalk[] = {{.040f, .180f}, {.026f, .215f, .004f}, {.024f, .250f, .018f},
                            {.027f, .285f, .044f}, {.024f, .292f, .050f}, {0, .292f, .050f}};
  enum { ROWS_OF_SCALES = 5 };
  V cup[2 * ROWS_OF_SCALES + 3] = {{.150f, .062f}, {.176f, .034f}}; // rolled in at its rim
  for (int k = 0; k <= ROWS_OF_SCALES; k++) { // each row of scales stands over the next
    float w = k * 1.32f / ROWS_OF_SCALES, next = (k + 1) * 1.32f / ROWS_OF_SCALES;
    cup[2 + 2 * k] = v3(.200f * cosf(w), .050f + .150f * sinf(w), 0);
    if (k < ROWS_OF_SCALES)
      cup[3 + 2 * k] = v3(.200f * cosf(next) - .013f, .050f + .150f * sinf(next), 0);
  }
  float wide = .2f * len(a->y) / stroke_size(f, a->o); // in 1/1080 of the picture's height
  int around = wide > 14 ? 36 : wide > 5 ? 16 : 8;
  Part of_nut = {SQ_NUT, .flags = rides}, of_cup = {SQ_CUP, .flags = rides};
  turned(f, a->o, a->x, a->y, a->z, nut, COUNT(nut), around, of_nut);
  turned(f, a->o, a->x, a->y, a->z, cup, COUNT(cup), around, of_cup);
  turned(f, a->o, a->x, a->y, a->z, stalk, COUNT(stalk), around / 3, of_cup);
}

void acorn(Frame *f, V at, V up, float size) {
  V y = norm(up), x = across_from(y);
  float r = size > 0 ? size : 1;
  draw_acorn(f, &(Axes){at, mul(x, r), mul(y, r), mul(cross(x, y), r)});
}

// He scrapes eight times a second; every stroke throws a handful low between his hind legs.
void flying_earth(Frame *f, V from, float heading, float t, float end, float size,
                  float (*ground)(float x, float z)) {
  enum { HANDFUL = 7 };
  const float stroke = 1 / 8.f, air = .62f; // seconds: from stroke to stroke, that a clod flies
  V back = v3(-sinf(heading), 0, -cosf(heading)), side = v3(cosf(heading), 0, -sinf(heading));
  for (int n = 0; n * stroke < fminf(end, t); n++)
    for (int i = 0; i < HANDFUL; i++) {
      float k = (t - n * stroke - .03f * rnd(n, i, 40)) / (air * lerp(.8f, 1.2f, rnd(n, i, 41)));
      if (k < 0 || k > 1)
        continue;
      float away = lerp(3.2f, 6.2f, rnd(n, i, 42)) * k, high = lerp(.30f, .85f, rnd(n, i, 43));
      float aside = (rnd(n, i, 44) - .5f) * 1.5f * k;
      V p = add(from, mul(add(mul(back, away), mul(side, aside)), size));
      float floor = ground ? ground(p.x, p.z) : from.y;
      p.y = lerp(from.y, floor, k) + (.08f + 4 * high * k * (1 - k)) * size;
      float r = lerp(.07f, .20f, rnd(n, i, 45) * rnd(n, i, 46)) * size;
      lump(f, p, r, .8f, .5f, n * 8 + i, k * 9 + i, norm(v3(1, .3f, .5f)), 6, 4,
           (Part){SQ_SOIL, .id = CRUMB + (i & 7)});
    }
}

typedef struct { // the loose earth round a place
  V at;
  float heap, hole, size;
  float (*ground)(float x, float z);
} Digging;

static float loose_earth(const Digging *d, float a, float away) { // how high it lies, in metres
  float edge = .74f + .36f * noise(5 + 2 * cosf(a), 5 + 2 * sinf(a), 47) +
               .18f * noise(5 + 7 * cosf(a), 5 + 7 * sinf(a), 46);
  float inner = .34f * d->hole, k = (away - inner) / (edge - inner + 1e-3f);
  if (k <= 0 || k >= 1) // beyond its ragged edge it lies under the ground
    return k <= 0 ? -.05f * d->hole : -.05f - .3f * (k - 1);
  float crumbs = .7f + .6f * noise(9 + away * 7 * cosf(a), 9 + away * 7 * sinf(a), 48);
  float form = d->hole > 0 ? smooth(0, .22f, k) * smooth(1, .25f, k) : smooth(1, 0, k);
  return .19f * d->heap * form * crumbs - .05f * smooth(.8f, 1, k);
}

static V on_heap(const Digging *d, float a, float away, float up) {
  V p = v3(d->at.x + cosf(a) * away * d->size, 0, d->at.z + sinf(a) * away * d->size);
  float floor = d->ground ? d->ground(p.x, p.z) : d->at.y;
  p.y = floor + (loose_earth(d, a, away) + up) * d->size;
  return p;
}

void dug_earth(Frame *f, V at, float heap, float hole, float size,
               float (*ground)(float x, float z)) {
  enum { AROUND = 40, RINGS = 9, CRUMBS = 60 };
  const Digging d = {at, heap, hole, size, ground};
  if (heap <= 0 && hole <= 0)
    return;
  for (int i = 0; i < AROUND; i++)
    for (int k = 0; k < RINGS; k++) {
      V p[4], n[4], l[4];
      for (int c = 0; c < 4; c++) {
        int side = c == 1 || c == 2, out = c >= 2;
        float a = 2 * PI * ((i + side) % AROUND) / AROUND, away = 1.28f * (k + out) / RINGS;
        const float e = .05f;
        p[c] = on_heap(&d, a, away, -.015f);
        V along = sub(on_heap(&d, a, away + e, 0), on_heap(&d, a, away, 0)),
          round = sub(on_heap(&d, a + e, away + .02f, 0), on_heap(&d, a, away + .02f, 0));
        n[c] = norm(cross(round, along));
        // z: 1 is the hole's dark inside
        l[c] = v3(a * .8f * size, away * size, smooth(.40f, .26f, away / fmaxf(hole, .01f)));
      }
      Part part = {SQ_SOIL};
      tri(f, p[0], p[1], p[2], n[0], n[1], n[2], l[0], l[1], l[2], part);
      tri(f, p[0], p[2], p[3], n[0], n[2], n[3], l[0], l[2], l[3], part);
    }
  for (int i = 0; i < CRUMBS; i++) {
    float a = i * 2.39996f, luck = rnd(i, 1, 49), away = .40f * hole + 1.35f * luck * sqrtf(luck);
    float r = lerp(.045f, .14f, rnd(i, 2, 49) * rnd(i, 3, 49)) * heap;
    float lies = fmaxf(loose_earth(&d, a, away), 0) - loose_earth(&d, a, away);
    if (r > .02f)
      lump(f, on_heap(&d, a, away, lies + r * .4f), r * size, .7f, .5f, i, i, v3(0, 1, 0), 6, 4,
           (Part){SQ_SOIL, .id = CRUMB + (i & 7)});
  }
}

// ---- points on him --------------------------------------------------------------
static V on_head(const Squirrel *s, V p) {
  Bones b = bones_of(s);
  return out_of(&b.root, out_of(&b.head, p));
}

V squirrel_top(Squirrel s) { return on_head(&s, v3(0, .51f, -.08f)); }
V squirrel_nose(Squirrel s) { return on_head(&s, v3(0, -.30f, .76f)); }
V squirrel_mouth(Squirrel s) { return on_head(&s, v3(0, -.46f, .63f)); }
V squirrel_eyes(Squirrel s) { return on_head(&s, v3(0, .055f, .235f)); }

V squirrel_paws(Squirrel s) {
  Bones b = bones_of(&s);
  V l = out_of(&b.arm[LEFT].hand, v3(0, .20f, .08f)),
    r = out_of(&b.arm[RIGHT].hand, v3(0, .20f, .08f));
  return out_of(&b.root, mul(add(l, r), .5f));
}

V squirrel_spot(Squirrel s) {
  float l = SQ_SPOT * (s.size > 0 ? s.size : 1);
  V p = add(s.at, v3(sinf(s.heading) * l, 0, cosf(s.heading) * l));
  p.y = ground_at(&s, p);
  return p;
}

// ---- what he does ---------------------------------------------------------------
// He darts and freezes: a move takes a tenth of a second and goes a little too far, then nothing
// stirs until the next. Tail and ears come after.
static float snap(float t) { // begins gently, or it would look cut
  const float dies = 18, turns = 23;
  if (t <= 0)
    return 0;
  return 1 - expf(-dies * t) * (cosf(turns * t) + dies / turns * sinf(turns * t));
}

static float snaps(float t, const Key *k, int n) { // stays at each value until the next one's time
  float v = k[0].v;
  for (int i = 1; i < n; i++)
    v += (k[i].v - k[i - 1].v) * snap(t - k[i].t);
  return v;
}
#define SNAPS(t, ...) snaps(t, (const Key[]){__VA_ARGS__}, COUNT(((const Key[]){__VA_ARGS__})))

static float during(float t, float from, float to, float soft) { // 1 between two moments
  return smooth(from, from + soft, t) - smooth(to - soft, to, t);
}

static float shake(float t, float rate, float dies) { // begins at once and dies away
  return t <= 0 ? 0 : expf(-dies * t) * sinf(rate * 2 * PI * t);
}

static float hop(float t, float from, float seconds) { // height: 0 to 1 and back
  float k = (t - from) / seconds;
  return k <= 0 || k >= 1 ? 0 : 4 * k * (1 - k);
}

static float blinks(float t, int seed) { // shut for an instant every few seconds
  float shut = 0;
  for (int i = floori(t / 2.6f) - 1; i <= floori(t / 2.6f) + 1; i++) {
    float at = (i + .15f + .7f * rnd(i, seed, 61)) * 2.6f;
    shut = fmaxf(shut, smooth(at - .07f, at, t) - smooth(at + .04f, at + .13f, t));
  }
  return shut;
}

static float twitches(float t, float every, int seed) { // now and then a quick double flick
  float sum = 0;
  for (int i = floori(t / every) - 1; i <= floori(t / every); i++)
    if (rnd(i, seed, 63) > .35f)
      sum += shake(t - (i + rnd(i, seed, 62)) * every, 5, 9);
  return sum;
}

static Squirrel alive(Squirrel s, float t) { // under everything he does
  s.breath += t * .75f;
  s.blink = fmaxf(s.blink, blinks(t, 1));
  s.flick[LEFT] += .55f * twitches(t, 2.3f, 1);
  s.flick[RIGHT] += .55f * twitches(t, 2.9f, 2);
  s.tail_wave += t * .45f;
  s.tail_waving = fmaxf(s.tail_waving, .22f);
  return s;
}

static float size_of(const Squirrel *s) { return s->size > 0 ? s->size : 1; }

// His tail does what the rest of him did a moment ago, the tip last of all, and a little too much
// of it; and it drags behind when he moves.
#define TAIL_LATE .028f // seconds from one knot of it to the next
static Squirrel tail_follows(Squirrel (*act)(Squirrel, float), Squirrel s, float t) {
  const float more = .30f, reach = .5f * TAIL_LENGTH;
  Squirrel now = act(s, t);
  Pose p = pose_of(&now);
  for (int i = 1; i < TAIL_KNOTS; i++) {
    float up[2], side[2];
    for (int k = 0; k < 2; k++) { // as it was once and twice so long ago
      Squirrel was = act(s, t - TAIL_LATE * i * (k + 1));
      Pose q = pose_of(&was);
      up[k] = q.tail[i];
      side[k] = q.side[i] + (now.heading - was.heading) / DEG;
      if (k)
        continue;
      V moved = mul(sub(now.at, was.at), 1 / size_of(&now));
      float rises = moved.y + p.hip.y - q.hip.y, a = q.tail[i] * DEG,
            goes = moved.x * sinf(now.heading) + moved.z * cosf(now.heading) + p.hip.z - q.hip.z;
      up[0] -= clamp((rises * cosf(a) + goes * sinf(a)) / reach, -.6f, .6f) / DEG;
    }
    now.tail_late[0][i] += up[0] + more * (up[0] - up[1]) - p.tail[i];
    now.tail_late[1][i] += side[0] + more * (side[0] - side[1]) - p.side[i];
  }
  return now;
}

static V as_he_faces(const Squirrel *s, V d) { // from his directions to those of the film
  float c = cosf(s->heading), n = sinf(s->heading);
  return v3(d.x * c + d.z * n, d.y, d.z * c - d.x * n);
}

static V place_near(const Squirrel *s, float right, float up, float ahead) { // seen from him
  float k = size_of(s);
  V p = add(s->at, mul(as_he_faces(s, v3(right, 0, ahead)), k));
  p.y = ground_at(s, p) + up * k;
  return p;
}

static void move_paws(Squirrel *s, V by) { // both, x outwards
  for (int i = 0; i < 2; i++)
    s->paw[i] = add(s->paw[i], mirror(by, i));
}

static void acorn_as_held(Squirrel s, V *at, V *up) { // where it would be in his paws now
  s.holds = SQ_IN_PAWS;
  Bones b = bones_of(&s);
  *at = out_of(&b.root, b.acorn.o);
  *up = norm(turned_by(&b.root, b.acorn.y));
}

static Squirrel sits(Squirrel s, float t) { // looks here, looks there
  const float every = 1.15f;
  s = alive(s, t);
  float turn = 0, tilt = 0, nod = 0;
  for (int i = 0; i <= floori(fmaxf(t, 0) / every); i++) {
    float k = snap(t - (i + .25f + .5f * rnd(i, 1, 64)) * every);
    turn = lerp(turn, 1.5f * (rnd(i, 2, 64) - .5f), k);
    tilt = lerp(tilt, .35f * (rnd(i, 3, 64) - .5f), k);
    nod = lerp(nod, .30f * (rnd(i, 4, 64) - .4f), k);
  }
  s.turn += turn;
  s.tilt += tilt;
  s.nod += nod;
  s.tail_curl += .16f * twitches(t - .1f, 1.9f, 3);
  s.tail_up += .10f * twitches(t, 1.9f, 3);
  return s;
}

Squirrel squirrel_sits(Squirrel s, float t) { return tail_follows(sits, s, t); }

Squirrel squirrel_sleeps(Squirrel s, float t) {
  s.sleep = 1;
  s.blink = 1;
  s.breath += t * .27f;
  s.squash -= .06f + .06f * sinf(s.breath * 2 * PI); // all of him swells
  s.flick[LEFT] += .8f * shake(t - 1.6f, 5, 8);
  s.flick[RIGHT] += .7f * twitches(t, 3.7f, 5);
  s.tail_curl += .05f * sinf(s.breath * 2 * PI - .8f);
  return s;
}

Squirrel squirrel_runs(Squirrel s, float metres, float joy) {
  s.run = 1;
  s.stride = metres / (SQ_BOUND * size_of(&s));
  int bound = floori(s.stride);
  float q = s.stride - bound, flies = hop(q, HIND_DOWN, FORE_DOWN - HIND_DOWN);
  s.at.y += joy * 1.1f * size_of(&s) * flies;
  s.squash += .13f * (hop(q, 0, .16f) + hop(q, FORE_DOWN, .14f)) - .10f * hop(q, .2f, .3f);
  s.ears -= .55f * joy;
  s.nod -= .12f * joy * flies;
  s.turn += .5f * joy * (rnd(bound, 1, 65) - .5f) * flies; // a look round from up there
  s.tail_up += .12f * joy;
  s.tail_waving = fmaxf(s.tail_waving, .3f * joy);
  s.tail_wave += s.stride;
  return s;
}

static Squirrel is_hit(Squirrel s, float t) {
  const float takes = SQ_HIT_TAKES, sniffs = SQ_HIT_SNIFFS;
  s = alive(s, t);
  float d = t - SQ_HIT_STRIKES, size = size_of(&s);
  V top = add(squirrel_top(s), v3(0, .30f * size, 0));
  s.holds = SQ_LOOSE;
  s.turn += .22f;
  s.nod += .10f;
  const Squirrel begins = s;
  if (d < 0) { // he suspects nothing
    s.acorn_at = add(top, v3(0, (6 * d * d - 6.5f * d) * size, 0));
    s.acorn_up = norm(v3(.25f, 1, .1f));
    return s;
  }
  // struck: pressed down, then too tall; ears and paws fly; the tail stands on end a moment later
  s.squash += d < 1.2f ? 1.05f * expf(-7.5f * d) * cosf(17 * d) : 0;
  s.nod += .34f * expf(-6 * d);
  s.nod += SNAPS(t, {0, 0}, {1.75f, .46f}, {takes + .42f, .24f}, {sniffs + .55f, -.26f});
  s.turn += SNAPS(t, {0, 0}, {1.75f, -.22f});
  s.droop += .8f * expf(-5 * d);
  s.ears += .9f * expf(-7 * d) - 1.1f * during(t, 1.8f, takes + .1f, .1f) -
            1.1f * smooth(sniffs + .55f, sniffs + .65f, t);
  s.flick[LEFT] += .9f * shake(d - .35f, 4, 5);
  s.flick[RIGHT] -= .9f * shake(d - .48f, 4, 5);
  s.blink = fmaxf(s.blink * smooth(1.2f, 1.6f, d), 1 - smooth(.26f, .36f, d));
  s.blink = fmaxf(s.blink, during(t, 1.12f, 1.28f, .06f) + during(t, 1.36f, 1.52f, .06f));
  s.wide += during(t, .85f, 1.7f, .1f) + during(t, sniffs + .55f, SQ_HIT_SECONDS + 1, .1f);
  s.puff += expf(-1.6f * fmaxf(d - .1f, 0)) * smooth(.02f, .12f, d);
  s.tail_up += .75f * (smooth(.03f, .14f, d) - smooth(.5f, 1.3f, d));
  s.tail_up += .22f * snap(t - sniffs - .65f);
  move_paws(&s, mul(v3(.28f, .12f, .05f), expf(-7 * d) * smooth(0, .03f, d)));
  // it lies there. He tilts his head at it, one way, then the other, and goes down to it
  const float goes = takes - .92f;
  s.tilt += SNAPS(t, {0, 0}, {2.12f, .42f}, {2.58f, -.38f}, {goes, 0}, {takes + .72f, .20f},
                  {takes + 1.3f, -.12f}, {sniffs - .3f, 0});
  s.tail_curl += .30f * shake(t - 2.19f, 2.4f, 4) + .30f * shake(t - 2.65f, 2.4f, 4) +
                 .3f * shake(t - sniffs - .6f, 2.4f, 3);
  s.down = KEYS(t, {goes, 0}, {goes + .10f, -.07f}, {goes + .34f, 1}, {takes + .08f, 1},
                {takes + .42f, 0});
  s.nod += .05f * sinf(t * 44) * during(t, goes + .40f, takes - .15f, .05f) - .35f * s.down;
  move_paws(&s, v3(0, .15f * s.down, 0)); // they are as high as the acorn is thick
  s.squash += .14f * shake(t - takes - .30f, 2.4f, 6);
  if (t < takes) { // his head throws it up again; it hops once and rolls to where he takes it
    const float leaves = .09f, air = .72f; // seconds
    V there, up;
    Squirrel bent = s, thrown = begins;
    thrown.nod += .20f; // as he is when it leaves his head
    top = add(squirrel_top(d < leaves ? s : thrown), v3(0, .26f * size, 0));
    bent.down = 1;
    bent.nod = bent.squash = bent.tilt = bent.turn = 0;
    acorn_as_held(bent, &there, &up);
    float k = clamp((d - leaves) / air, 0, 1), on = clamp((d - leaves - air) / .34f, 0, 1);
    float roll = smooth(0, 1, d - leaves - air);
    V land = place_near(&s, .30f, .24f, 1.72f), rest = v3(there.x, 0, there.z);
    rest.y = ground_at(&s, rest) + .24f * size;
    V flies = mix(top, land, k), rolls = mix(land, rest, roll);
    flies.y += 4 * 2.1f * k * (1 - k) * size;
    rolls.y += .34f * hop(on, 0, 1) * size;
    s.acorn_at = k < 1 ? flies : rolls;
    float turned = 9 * k + 2.4f * roll;
    s.acorn_up = norm(v3(sinf(turned), .35f * cosf(turned), .5f + .5f * cosf(turned)));
    s.acorn_up = as_he_faces(&s, s.acorn_up); // at rest it lies across before him
    s.grasp = smooth(takes - .24f, takes - .02f, t);
    s.acorn_at = mix(s.acorn_at, there, s.grasp);
    s.acorn_up = norm(mix(s.acorn_up, up, s.grasp));
    return s;
  }
  // rolls it over in his paws by jerks, sniffs it, looks up: he has an idea
  s.holds = SQ_IN_PAWS;
  s.acorn_tip += SNAPS(t, {0, 0}, {takes + .75f, 1.0f}, {takes + 1.0f, 1.9f}, {takes + 1.3f, .7f},
                       {takes + 1.6f, 0});
  s.acorn_turn += SNAPS(t, {0, 0}, {takes + 1.0f, 1.1f}, {takes + 1.6f, 2.2f});
  float work = shake(t - takes - .75f, 6, 6) + shake(t - takes - 1.3f, 6, 6);
  s.paw[LEFT].y += .05f * work;
  s.paw[RIGHT].y -= .05f * work;
  float smells = during(t, sniffs - .2f, sniffs + .55f, .1f);
  move_paws(&s, mul(v3(0, .16f, .02f), smells));
  s.nod += .045f * sinf(t * 46) * smells;
  return s;
}

Squirrel squirrel_hit(Squirrel s, float t) { return tail_follows(is_hit, s, t); }

static Squirrel hides(Squirrel s, float t) {
  const float drops = SQ_HIDE_DROPS, pats = SQ_HIDE_PATS, looks = SQ_HIDE_LOOKS,
              leaves = SQ_HIDE_LEAVES, stops = .72f, on = .98f, done = drops - .10f,
              covers = drops + .39f, sits = pats - .24f, pat = .25f; // seconds
  s = alive(s, t);
  float up = smooth(looks - .12f, looks + .04f, t), over = smooth(sits, sits + .14f, t);
  // digs, stops dead with his head up, digs on; to cover it, the paws work the other way round
  float listens = during(t, stops, on + .04f, .11f), covering = clamp(t, covers, sits) - covers;
  s.scrapes = 7.5f * (clamp(t, 0, stops) + clamp(t, on, done) - on - covering);
  s.dig = 1 - over;
  s.dirt = t < on ? t : t - on + 1e-3f;
  s.dirt_end = t < on ? stops : done - on;
  s.nod -= .55f * listens + .24f * during(t, covers - .04f, sits + .1f, .08f);
  s.ears -= 1.2f * listens;
  s.holds = t < drops ? SQ_IN_MOUTH : t < pats ? SQ_LOOSE : SQ_NOTHING;
  // in with it: three pushes with the nose
  float pushes = clamp((t - drops) / .12f, 0, 3), deep = floorf(pushes);
  s.nod += .20f * during(t, drops - .10f, covers, .08f) + .14f * hop(pushes - deep, 0, 1);
  deep = (deep + smooth(.3f, .8f, pushes - deep)) / 3;
  s.acorn_at = add(squirrel_spot(s), v3(0, lerp(.30f, -.42f, deep) * size_of(&s), 0));
  s.acorn_up = norm(v3(.5f, .55f, -.3f));
  s.hole = KEYS(t, {.05f, 0}, {stops, .7f}, {on, .7f}, {done, 1}, {covers, 1}, {sits, 0});
  s.heap = KEYS(t, {.05f, 0}, {stops, .6f}, {on, .6f}, {done, 1});
  // sits up to it and pats it three times with both paws, his weight behind them
  float at = (t - pats) / pat, k = at - floorf(at), lifted = 0;
  if (at > -.8f && at < 2.2f)
    lifted = at < 0 ? smooth(-.85f, -.50f, at) - smooth(-.45f, 0, at)
                    : smooth(.08f, .46f, k) - smooth(.55f, 1, k);
  s.down = over * (1 - .50f * lifted) * (1 - up);
  move_paws(&s, mul(v3(.03f, .30f * lifted, .24f), over * (1 - up)));
  s.nod -= .30f * over * (1 - up) + .12f * lifted;
  if (at > 0 && at < 3)
    s.squash += .16f * hop(k, 0, .32f);
  s.heap *= 1 - .13f * clamp(floorf(at + 1), 0, 3);
  // up. Has anybody seen it?
  s.at.y += .30f * size_of(&s) * hop(t, looks - .12f, .17f);
  s.turn += SNAPS(t, {0, 0}, {looks + .10f, -1.05f}, {looks + .52f, 1.05f}, {looks + .94f, 0});
  s.twist += SNAPS(t, {0, 0}, {looks + .12f, -.25f}, {looks + .54f, .25f}, {looks + .96f, 0});
  s.tilt += SNAPS(t, {0, 0}, {looks + .10f, .10f}, {looks + .52f, -.10f}, {looks + .94f, 0});
  s.nod += .12f * up;
  s.blink *= 1 - during(t, looks - .3f, looks + .8f, .1f);
  s.wide += .8f * up;
  s.ears += .30f * during(t, looks, looks + 1, .05f);
  s.tail_side += .35f * shake(t - looks - .16f, 1.8f, 4) - .45f * shake(t - looks - .58f, 1.8f, 4);
  if (t > leaves - .20f) { // off, right over the place: crouches first, then his feet push
    float l = fmaxf(t - leaves, 0), m = SQ_BOUND * (2.4f * l - .20f * (1 - expf(-l * 9)));
    s.at = place_near(&s, 0, 0, m);
    s = squirrel_runs(s, m * size_of(&s), .25f * smooth(0, .2f, l));
    s.run = smooth(-.20f, -.02f, t - leaves);
    s.squash += .20f * during(t, leaves - .16f, leaves + .08f, .10f);
    if (l > 0)
      s.heap = s.hole = s.dirt = 0; // the film draws the place he leaves
  }
  return s;
}

Squirrel squirrel_hides(Squirrel s, float t) { return tail_follows(hides, s, t); }

// Between standing and sunken lies sitting, with the tail up. This one goes down without it.
static void tail_sinks(Squirrel *s, float k) {
  Squirrel plain = {.stand = s->stand, .sink = s->sink};
  Pose is = pose_of(&plain), ought = blend(standing(), sunken(), k);
  for (int i = 0; i < TAIL_KNOTS; i++) {
    s->tail_late[0][i] += ought.tail[i] - is.tail[i];
    s->tail_late[1][i] += ought.side[i] - is.side[i];
  }
}

static Squirrel gives_up(Squirrel s, float t) {
  const float c = SQ_LOSS_SCRATCHES, sinks = SQ_LOSS_SINKS, hand = s.left ? -1 : 1;
  s = alive(s, t);
  float d = t - sinks;
  // up, and look: left, right, right round behind him, at the ground, into the air
  s.stand = KEYS(t, {0, 0}, {.10f, -.05f}, {.34f, 1.03f}, {.5f, 1}, {sinks, 1}, {sinks + 1.1f, 0});
  s.squash -= .12f * shake(t - .25f, 2.2f, 6);
  s.tail_up += .85f * smooth(.08f, .30f, t) * (1 - smooth(.34f, 1.15f, t)); // it sinks after him
  s.turn += SNAPS(t, {0, 0}, {.55f, -.95f}, {1.10f, .95f}, {1.68f, -1.45f}, {2.28f, 0},
                  {2.70f, .30f * hand}, {3.1f, 0});
  s.twist += SNAPS(t, {0, 0}, {.59f, -.2f}, {1.14f, .2f}, {1.72f, -.55f}, {2.32f, 0});
  s.nod += SNAPS(t, {0, 0}, {.55f, -.08f}, {2.28f, .10f}, {2.70f, .55f}, {3.1f, -.18f}, {c, .10f});
  s.tail_side += .30f * shake(t - .68f, 1.6f, 4) - .30f * shake(t - 1.22f, 1.6f, 4);
  s.tail_curl += .3f * shake(t - 1.83f, 2, 4);
  s.ears -= .9f * during(t, .45f, c - .2f, .1f);
  // scratches his head in two bursts, holds still with the paw up there, lets it go
  s.scratch = KEYS(t, {c - .22f, 0}, {c, 1}, {c + 1.32f, 1}, {c + 1.62f, 0});
  s.scratches = 7 * (clamp(t - c, 0, .5f) + clamp(t - c - .68f, 0, .40f));
  s.tilt += hand * SNAPS(t, {0, 0}, {c - .08f, .34f}, {c + 1.36f, .10f}, {sinks + .5f, 0});
  float busy = during(t, c, c + .53f, .05f) + during(t, c + .66f, c + 1.1f, .05f);
  s.blink = fmaxf(s.blink, .62f * busy);
  s.nod += .03f * sinf(s.scratches * 2 * PI) * busy;
  // a breath, and all the air goes out of him; ears and tail last
  s.squash -= .16f * during(t, sinks - .35f, sinks + .3f, .22f);
  s.sink = smooth(.12f, 1.35f, d);
  s.droop += .5f * smooth(.3f, .8f, d) + .5f * smooth(.65f, 1.35f, d);
  s.blink = fmaxf(s.blink, .30f * smooth(.5f, 1.4f, d) + .7f * during(d, 1.5f, 1.9f, .13f));
  if (d > 0)
    tail_sinks(&s, smooth(.2f, 1.5f, d));
  s.tail_waving *= 1 - .8f * smooth(0, 1, d);
  return s;
}

Squirrel squirrel_gives_up(Squirrel s, float t) { return tail_follows(gives_up, s, t); }

static Squirrel finds(Squirrel s, float t) {
  const float n = SQ_FIND_NOTICES, touch = SQ_FIND_TOUCHES, j = SQ_FIND_JUMPS;
  s = alive(s, t);
  float size = size_of(&s), round = clamp((t - n - .8f) / .95f, 0, 1), back = t - touch - .13f;
  // an ear first, then the head, then he sees it over his shoulder
  s.sink = 1 - .24f * snap(t - n - .32f) - .76f * smooth(n + .78f, n + 1.1f, t);
  s.droop += 1 - .5f * snap(t - n) - .5f * snap(t - n - .20f);
  s.flick[RIGHT] += .9f * shake(t - n, 4, 4);
  s.turn += 1.05f * snap(t - n - .32f) + .45f * snap(t - n - .58f) - 1.5f * smooth(.1f, .7f, round);
  s.twist += .45f * snap(t - n - .58f) - .45f * smooth(.1f, .7f, round);
  s.nod += -.25f * snap(t - n - .32f) + .25f * smooth(.1f, .8f, round);
  s.wide += during(t, n + .6f, n + 2.6f, .1f);
  // round in one hop; the tail comes last
  s.heading += PI * smooth(.08f, .88f, round);
  s.at.y += .35f * size * hop(round, .05f, .9f);
  s.squash += .22f * (hop(round, -.12f, .2f) + hop(t, n + 1.72f, .22f));
  s.squash -= .16f * hop(round, .1f, .8f);
  s.tail_side += -.75f * during(t, n + .95f, n + 2.0f, .3f) + .25f * shake(t - n - 1.95f, 1.7f, 4);
  // looks at it, head on one side; creeps up, stops, creeps on; touches it
  s.tilt += SNAPS(t, {0, 0}, {n + 1.96f, .36f}, {n + 2.42f, 0}, {touch + 1.02f, .30f},
                  {j - .16f, 0});
  s.ears -= .9f * smooth(n + 1.6f, n + 1.8f, t);
  float creeps = .55f * smooth(n + 2.42f, n + 2.66f, t) + .45f * smooth(n + 2.85f, touch - .1f, t);
  float away = smooth(0, .17f, back), again = smooth(.66f, 1.22f, back);
  s.reach = creeps * (1 - away) + .60f * again * (1 - smooth(j - .22f, j - .06f, t));
  s.nod += .035f * sinf(t * 45) * during(t, touch + .8f, j - .2f, .05f);
  // starts back; stands there with every hair on end; leans forward again, slowly
  s.recoil = away * (1 - again);
  s.at.y += .24f * size * hop(back, .02f, .20f);
  s.squash -= .14f * shake(back - .06f, 2.4f, 5);
  s.puff += away * (1 - .8f * smooth(.5f, 1.2f, back));
  s.wide += away;
  s.paw[LEFT].y += .03f * sinf(back * 60) * during(back, .1f, .6f, .05f);
  s.blink *= 1 - during(t, n + .2f, n + 2.4f, .1f) - during(t, touch - .4f, touch + 1, .1f);
  // it is a leaf. Up he goes, twice, with a twist
  float in = t - j, one = during(in, 0, .52f, .18f), two = during(in, .63f, 1.03f, .16f);
  s.leap = one + .8f * two;
  s.at.y += size * (.55f * hop(in, .02f, .48f) + .35f * hop(in, .64f, .34f));
  s.squash += .42f * during(in, -.16f, .03f, .07f) - .16f * one + .45f * hop(in, .47f, .17f) +
              .35f * hop(in, .97f, .17f);
  s.twist += .20f * two - .45f * one;
  s.heading += .30f * two - .35f * one;
  s.tilt += .25f * one - .20f * two;
  s.ears -= .4f * smooth(0, .1f, in);
  s.nod += .22f * smooth(1.1f, 1.2f, in);
  s.tail_up += .30f * smooth(.05f, .25f, in);
  s.tail_waving = fmaxf(s.tail_waving, .8f * smooth(.6f, 1.1f, in));
  s.tail_wave += 1.7f * fmaxf(in, 0);
  return s;
}

Squirrel squirrel_finds(Squirrel s, float t) { return tail_follows(finds, s, t); }

V squirrel_sprout(Squirrel s) {
  s.heading += PI;
  s.reach = 1;
  return squirrel_nose(s);
}

static Squirrel lets_go(Squirrel s, float t) {
  const float falls = SQ_DROP_FALLS;
  const V far = {-.12f, .04f, .62f}; // held out: ahead of him and a little to his left
  float d = t - falls;
  s = alive(s, t);
  s.tail_wave -= t * .17f; // the tail swings slowly
  s.tail_waving = .6f;
  s.perch = s.grasp = 1;
  // looks at it, turns it once more; looks out over the trees; back to it; holds it out, opens his
  // paws, and his head goes down after it. Then he looks up again
  s.nod += KEYS(t, {.2f, .24f}, {1.5f, .24f}, {1.85f, -.18f}, {3.05f, -.18f}, {3.35f, .30f},
                {falls, .34f}, {falls + .5f, .50f}, {falls + 1.5f, .56f}, {falls + 2.1f, -.16f});
  s.turn += KEYS(t, {1.5f, -.08f}, {1.85f, -.40f}, {3.05f, -.40f}, {3.35f, -.16f},
                 {falls + 1.5f, -.20f}, {falls + 2.1f, -.50f});
  s.tilt += KEYS(t, {.4f, 0}, {.6f, .14f}, {1.3f, .14f}, {1.6f, 0});
  s.acorn_tip += KEYS(t, {.45f, 0}, {.70f, .75f}, {1.0f, .75f}, {1.25f, 0});
  s.acorn_turn += KEYS(t, {.5f, 0}, {.75f, .9f}, {1.0f, .9f}, {1.2f, 1.7f});
  s.breath += .25f * smooth(2.0f, 3.1f, t); // a deep one
  float out = smooth(3.30f, 3.75f, t) - smooth(falls + 1.0f, falls + 1.6f, t);
  s.paw[LEFT] = add(s.paw[LEFT], mul(far, out));
  s.paw[RIGHT] = add(s.paw[RIGHT], mul(far, out));
  s.down += .10f * out + .16f * during(d, 0, 2.1f, .5f); // and he leans over the edge
  s.ears -= .7f * during(t, 1.7f, 3.1f, .15f) + .7f * smooth(falls + 1.8f, falls + 2.1f, t);
  if (d < 0) {
    s.holds = SQ_IN_PAWS;
    return s;
  }
  acorn_as_held(s, &s.acorn_at, &s.acorn_up); // where it was when he opened them
  s.acorn_at.y -= 5 * d * d;
  s.acorn_up = norm(add(s.acorn_up, v3(1.2f * sinf(d * 3), 0, .8f * sinf(d * 2))));
  s.holds = d < 6 ? SQ_LOOSE : SQ_NOTHING;
  move_paws(&s, mul(v3(.16f, .05f, -.03f), smooth(0, .08f, d) - smooth(1.0f, 1.6f, d)));
  move_paws(&s, v3(0, -.42f * during(d, .10f, 1.6f, .4f), 0)); // or they hide his face
  s.grasp = 1 - smooth(1.0f, 1.6f, d);
  return s;
}

Squirrel squirrel_lets_go(Squirrel s, float t) { return tail_follows(lets_go, s, t); }
