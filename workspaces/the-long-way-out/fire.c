// fire.c: see fire.h.
#include "story.h"
#include "fire.h"

// All that a flame does goes by the size of its nozzle: it runs RUN such sizes a second, and what
// lies on it, streaks, bulges and tongues, runs along.
#define RUN 45.f
static const float nozzle_size[FIRE_KINDS] = { // metres
    [BOOSTER_FIRE] = 1.3f, [WHITE_BURST] = .4f, [GOLDEN_FIRE] = .23f};

static struct {
  float pale; // 0..1: how much the thin air has bleached the flames
} air;

void fire_begin(void) { air.pale = smooth(.5f, .02f, fly.air); }

// The gas keeps the way that the nozzle had when it left, and also its speed to the side: so the
// flame swings like the water of a hose that one shakes.
void nozzle_past(Stance at[PAST], V nozzle) {
  V up[PAST + 2], south[PAST + 2]; // of the rocket, from one step after this moment on, backwards
  float lever = .5f * (PROBE_UP - nozzle.y); // metres: the rocket turns round its middle
  for (int i = 0; i < PAST + 2; i++) {
    Flight then = flight_at(fly.T - (i - 1) * PAST_STEP);
    up[i] = then.up, south[i] = then.south;
  }
  Stance foot = rocket_foot(fly.T);
  for (int i = 0; i < PAST; i++) {
    V turned = mul(sub(up[i], up[i + 2]), .5f * i); // had the rocket turned on as it did then
    at[i] = foot_along(up[i + 1], south[i + 1]);
    at[i].o = mad(on_stance(&foot, nozzle), sub(sub(up[1], up[i + 1]), turned), lever);
  }
}

// For the gas that has been under way for `age` seconds: from where and which way it blows.
static Stance nozzle_then(const Stance at[PAST], float age) {
  float x = clamp(age / PAST_STEP, 0, PAST - 1.01f), u = x - floorf(x);
  const Stance *a = at + (int)x, *b = a + 1;
  return (Stance){mix(a->o, b->o, u), mix(a->x, b->x, u), mix(a->y, b->y, u), mix(a->z, b->z, u)};
}

// ---- colours -----------------------------------------------------------------------
typedef enum { EMBER, EDGE, ORANGE, GOLD, HEART, TONES } Tone; // from cool to hot
enum { COATS = 4 };  // of a dense flame, one inside the other: EDGE to HEART
enum { TORN = 4 };   // added to the kind of a jet in its Part.id

static V fire_colour(int kind, int tone) {
  static const V low[FIRE_KINDS][TONES] = {
      [BOOSTER_FIRE] = {{.96f, .37f, .28f}, {1, .42f, .17f}, {1, .63f, .20f}, {1, .86f, .42f},
                        {1, .985f, .90f}},
      [WHITE_BURST] = {{.62f, .48f, .92f}, {.80f, .66f, .96f}, {.95f, .84f, .98f},
                       {1, .95f, .88f}, {1, .99f, .96f}},
      [GOLDEN_FIRE] = {{.90f, .35f, .45f}, {1, .50f, .20f}, {1, .68f, .22f}, {1, .87f, .40f},
                       {1, .985f, .88f}},
      [ICE] = {{.44f, .35f, .80f}, {.64f, .56f, .95f}, {.80f, .84f, 1}, {.95f, .96f, 1},
               {1, 1, .98f}}};
  static const V high[TONES] = {{.94f, .42f, .44f}, {.98f, .50f, .42f}, {1, .72f, .46f},
                                {1, .88f, .62f}, {1, .985f, .93f}};
  return kind == BOOSTER_FIRE ? mix(low[kind][tone], high[tone], air.pale) : low[kind][tone];
}

// A jet: local.x counts its strokes, side by side, local.y is how hot it is.
static V torn_colour(int kind, int seed, V local) {
  int lane = floori(local.x);
  float x = 2 * (local.x - lane) - 1; // across the stroke; its end is round
  float heat = local.y + .30f * (rnd(lane, seed, 342) - .5f) - .06f * x * x;
  int tone = heat > .84f ? HEART : heat > .60f ? GOLD : heat > .28f ? ORANGE :
             heat > -.02f ? EDGE : EMBER;
  return mul(fire_colour(kind, tone), 1 + .05f * (rnd(lane, seed, 341) - .5f));
}

V flame_paint(const Frame *f, Spot *s) {
  int coat = s->id >> 4 & 3, stroke = s->id >> 6 & 127, kind = s->id >> 13;
  s->glow = 1;
  if (kind >= TORN)
    return even(f, s, torn_colour(kind - TORN, stroke, s->local));
  // local.x: -1..1 across the stroke; local.y: how far down the flame, in sizes of its nozzle
  float x = s->local.x, run = (s->local.y - RUN * fly.T) / 9 + 7 * rnd(stroke, coat, 343);
  int cell = floori(run), tone = EDGE + coat;
  float q = run - cell, luck = rnd(cell, stroke, 344 + coat);
  // a streak of the next marker runs down it: here narrow, there wide, a little to one side
  float half = .30f + .55f * rnd(cell, stroke, 356 + coat);
  float aside = (x - (.8f - half) * (2 * rnd(cell, stroke, 364 + coat) - 1)) / half;
  float end = .04f * aside * aside, far = .30f + .60f * rnd(cell, stroke, 348 + coat);
  if (fabsf(aside) < 1 && q > .05f + end && q < far - end && luck < .5f)
    tone += luck < .28f ? (coat ? -1 : 1) : tone < HEART ? 1 : 0;
  float ink = 1 + .05f * (rnd(stroke, coat, 341) - .5f);
  ink *= x < -.84f ? 1.04f : x < -.68f ? .95f : 1;
  return even(f, s, mul(fire_colour(kind, tone), ink));
}

// ---- a jet in the wind ---------------------------------------------------------------
// Eddies of about 1 m/s in every direction, after Arnold, Beltrami and Childress: what drifts in
// such a flow is folded and pulled apart as smoke is, and never piles up.
static V eddies(V p) {
  return v3(sinf(p.z) + cosf(p.y), sinf(p.x) + cosf(p.z), sinf(p.y) + cosf(p.x));
}

// Where a bit of the jet is so many seconds after it left the mouth, in the metres of b->at.
static V blown(const Jet *b, float born, float age) {
  const float step = 1 / 60.f, k = TURN / b->eddy;
  float turning = born * 38 + b->seed; // the mouth does not blow evenly
  V p = b->from, v = add(b->push, mul(v3(sinf(turning), sinf(turning * .83f + 2),
                                         sinf(turning * 1.13f + 4)), b->swing));
  p.y -= b->slide * (born - b->start);
  for (float t = 0; t < age; t += step) {
    float dt = fminf(step, age - t);
    float drifted = .8f * b->wind * (born + t); // the eddies follow the wind, a little slower
    V q = v3(p.x * k, (p.y + drifted) * k * .6f, p.z * k + b->seed);
    V small = mul(eddies(mul(v3(q.z, q.x, q.y), 2.3f)), smooth(.05f, .30f, t));
    V flow = mad(v3(0, -b->wind, 0), add(eddies(q), small), b->stir);
    v = mad(v, sub(flow, v), 1 - expf(-b->brake * dt));
    p = mad(p, v, dt);
    float r = sqrtf(p.x * p.x + p.z * p.z), out = b->round * smooth(b->top + .3f, b->top, p.y);
    if (r < out) { // it runs along the body that it blows over
      p.x *= out / r, p.z *= out / r;
      float in = (v.x * p.x + v.z * p.z) / (out * out);
      if (in < 0)
        v.x -= in * p.x, v.z -= in * p.z;
    }
  }
  return p;
}

// A jet tears to rags, not all of one length. Where x lies in its own, 0..1; own: its luck.
static float rag_cut(int i, int seed) { return i + .6f * (rnd(i, seed, 396) - .5f); }

static float in_rag(float x, int seed, float *own) {
  int i = floori(x);
  i += x < rag_cut(i, seed) ? -1 : x >= rag_cut(i + 1, seed) ? 1 : 0;
  *own = rnd(i, seed, 397);
  return (x - rag_cut(i, seed)) / (rag_cut(i + 1, seed) - rag_cut(i, seed));
}

typedef struct {
  float born; // the second of the film when it left the mouth
  float tip;  // 0 at the tip of the jet, 1 from a little behind it on
  float wide; // metres: half the width of the jet there, 0 where it is burnt out
  V at;
} Bit;
enum { MOST_BITS = 50 };

static float jet_width(const Jet *b, float born, float blowing, float tip) {
  float age = fly.T - born, own, q = in_rag((born - b->start) * b->rags + 5, b->seed, &own);
  float gone = age / (b->life * (.5f + .6f * own)), torn = smooth(.03f, .14f, age);
  if (gone >= 1)
    return 0;
  q = clamp((q - .6f * gone * gone) / (1.001f - gone * gone), 0, 1); // it burns from its ends
  float drop = 2.72f * powf(q, 1.6f) * powf(1 - q, .4f); // its long point lies downwind
  float over = smooth(-.02f, .05f, fly.T - b->stop); // when it has ended, the last bit is thin too
  float end = clamp((b->start + blowing - born) / .09f + 1 - over, 0, 1);
  float puffs = lerp(1, .5f + noise(born * 50, b->seed * .71f, 398), smooth(0, .08f, age));
  return b->wide * (.55f + .45f * smooth(0, .08f, age)) * puffs * powf(tip, .8f) * sqrtf(end) *
         lerp(1, drop, torn) * sqrtf(1 - gone * gone);
}

static int jet_bits(const Jet *b, Bit *bit) { // from its tip to the mouth; how many there are
  float blowing = fminf(fly.T, b->stop) - b->start; // seconds up to now
  float step = fmaxf(1 / 140.f, (b->stop - b->start) / (MOST_BITS - 2)); // between two bits
  int n = 0;
  if (blowing <= 0)
    return 0;
  do {
    float after = fminf(n * step, blowing), born = b->start + after;
    float tip = clamp(after / (.7f * fminf(blowing, .14f)), 0, 1);
    bit[n++] = (Bit){born, tip, jet_width(b, born, blowing, tip), b->at.o};
  } while (n < MOST_BITS && (n - 1) * step < blowing);
  for (int j = 0; j < n; j++) // only where one sees something of it, or next to that
    if (bit[j].wide + bit[j ? j - 1 : j].wide + bit[j + 1 < n ? j + 1 : j].wide > 0)
      bit[j].at = on_stance(&b->at, blown(b, bit[j].born, fly.T - bit[j].born));
  return n;
}

// A ribbon through its bits, always broadside to us.
void fire_jet(Frame *f, const Jet *b) {
  Bit bit[MOST_BITS];
  int n = jet_bits(b, bit);
  Part part = {ROCKET_FLAME, 0, (b->kind + TORN) << 13 | (b->seed & 127) << 6 | 3, 0};
  float lanes = 1 + roundf(b->wide * b->fine);   // marker strokes side by side
  float hair = .8f * f->cam.cy / 540 / f->cam.f; // what is thinner is left out
  V last[3] = {{0}}, last_hue[3] = {{0}}, up = b->at.y;
  for (int j = 0; j < n; j++) {
    V along = sub(bit[j + 1 < n ? j + 1 : j].at, bit[j ? j - 1 : j].at);
    V ray = sub(bit[j].at, f->cam.o), across = norm(cross(along, ray)), side[3], hue[3];
    float away = 1 + b->behind / len(ray), cold = 1 - bit[j].tip;
    bit[j].wide = fmaxf(bit[j].wide - hair * len(ray), 0);
    // it cools with time and towards its tip, last on the side that is turned to the craft
    float inner = dot(across, sub(bit[j].at, b->at.o)) > 0 ? -1 : 1;
    float heat = b->heat - (fly.T - bit[j].born) / .34f - .40f * cold * cold -
                 1.4f * (bit[j].born - b->start) +
                 .4f * (noise(bit[j].born * 35, b->seed * .53f, 399) - .5f);
    float flat = lerp(1, .3f, smooth(.10f, .25f, fly.T - bit[j].born));
    for (int k = 0; k < 3; k++) {
      float cooler = k == 1 ? .12f : (k - 1) * inner > 0 ? 0 : .36f;
      side[k] = mad(f->cam.o, add(ray, mul(across, (k - 1) * bit[j].wide)), away);
      hue[k] = v3(k * .5f * lanes, heat - cooler * flat, 0);
    }
    for (int k = 0; k < 2 && j && bit[j - 1].wide + bit[j].wide > 0; k++) {
      tri(f, last[k], last[k + 1], side[k + 1], up, up, up, last_hue[k], last_hue[k + 1],
          hue[k + 1], part);
      tri(f, last[k], side[k + 1], side[k], up, up, up, last_hue[k], hue[k + 1], hue[k], part);
    }
    for (int k = 0; k < 3; k++)
      last[k] = side[k], last_hue[k] = hue[k];
  }
}

void fire_burst(Frame *f, const Burst *b) {
  if (fly.T <= b->start || fly.T > b->start + 1)
    return;
  for (int i = 0; i < b->jets; i++) {
    int low = i % 3 == 0, seed = b->seed + i; // low: out of a vent below the joint
    float turn = (i + 1.6f * rnd(seed, 1, 361)) * TURN / b->jets, luck = rnd(seed, 2, 361);
    float big = rnd(seed, 3, 361), start = b->start + .07f * rnd(seed, 4, 361);
    V out = v3(cosf(turn), 0, sinf(turn)), aside = v3(-out.z, 0, out.x);
    V push = mul(out, low ? 7 + 9 * luck : 12 + 34 * luck * luck);
    push = add(push, mul(aside, 22 * (rnd(seed, 5, 361) - .5f)));
    push.y = b->spread * (rnd(seed, 6, 361) - .5f) / b->size;
    V from = mad(mul(out, b->r), v3(0, 1, 0), b->y - low * b->vent);
    fire_jet(f, &(Jet){.at = b->at, .from = from, .push = mul(push, b->size),
                       .swing = 7 * b->size, .start = start,
                       .stop = start + .08f + .18f * rnd(seed, 7, 361),
                       .life = .32f + .16f * luck, .wide = b->size * (.17f + .34f * big * big),
                       .wind = b->wind, .brake = 12, .stir = 7 * b->size,
                       .eddy = 6 * b->size, .round = b->r + .2f * b->size, .top = b->y,
                       .rags = 16, .heat = 1, .fine = 8 / b->size, .kind = b->kind,
                       .seed = seed & 127});
  }
}

// ---- the dense flame ---------------------------------------------------------------
enum { STROKES = 18 }; // at most, round one coat
static const float share[COATS] = {1, .84f, .64f, .40f}, // of the flame's width, of its length
    reach[COATS] = {1, .88f, .72f, .52f},
    loose[COATS] = {1, .8f, .5f, .3f}; // how much it bulges: the hot ones stay close together

// A place in it, in the metres of its nozzle.
static V in_fire(const Solid_flame *b, float along, float r, float turn) {
  float down = b->deck > 0 ? fminf(along, b->deck) : along, over = along - down;
  float aside = b->bend * 12 * (1 - expf(-along / 12));
  r += .7f * over;
  return v3(aside + r * cosf(turn), -down + .05f * over, r * sinf(turn));
}

static float fire_speed(const Solid_flame *b) { return RUN * nozzle_size[b->kind]; }

// The radius of its outer coat without the bulges, q: 0..1 along it. It swells from the mouth,
// holds, and closes towards its end.
static float opened(const Solid_flame *b, float q) { // 0 at the mouth, 1 when it has its width
  return lerp(smooth(0, .30f, q), 1 - expf(-q / .10f), b->flare);
}

static float fire_radius(const Solid_flame *b, float q) {
  return lerp(b->mouth * .94f, b->wide, opened(b, q)) * (1 - .55f * smooth(.45f, 1.1f, q));
}

static float coat_radius(const Solid_flame *b, int coat, float q) {
  return fire_radius(b, q) * lerp(1, share[coat], lerp(.35f, 1, opened(b, q)));
}

// How a stroke bulges, 1: not at all. The bulges run down with the flame.
static float bulging(const Solid_flame *b, int coat, int key, float turn, float along) {
  float run = along / nozzle_size[b->kind] - RUN * fly.T;
  float wide = noise(run * .13f, turn * 1.4f + 7 * coat, b->seed + 353) - .5f;
  float small = noise(run * .33f, key * 1.7f, b->seed + 354) - .5f;
  float wild = (1 + .5f * fly.unrest) * loose[coat];
  return 1 + (.55f * wide + .20f * small) * wild * smooth(0, .10f, along / b->far);
}

// Where on the flame, seen from us at that moment, its outline is: the angle round it.
static float outline(const Stance *at, float T, float r, float side) {
  V to_us = sub(camera_place(T), at->o);
  float x = dot(to_us, at->x), z = dot(to_us, at->z);
  return atan2f(z, x) + side * acosf(clamp(r / hypotf(x, z), 0, .95f));
}

// In thin air its edge is torn all along: tongues run down it, bend outwards and burn out.
static void fray(Frame *f, const Solid_flame *b) {
  const float rate = 44, longest = .6f; // so many a second; seconds that one lives at most
  float run = fire_speed(b), wide = b->wide;
  for (int k = floori((fly.T - b->lit) * rate); k >= 0; k--) {
    int seed = b->seed * 2048 + k;
    float born = b->lit + (k + rnd(1, seed, 358)) / rate, age = fly.T - born;
    if (age > longest)
      return;
    float luck = rnd(2, seed, 358), q = (.4f + 26 * luck * luck) / b->far;
    Stance at = nozzle_then(b->at, age + q * b->far / run); // it goes with the gas it came from
    float r = fire_radius(b, q), turn = outline(&at, born, r, k % 2 ? 1 : -1);
    turn += .5f * (rnd(3, seed, 358) - .5f);
    float big = (.05f + .13f * rnd(4, seed, 358)) * (.5f + .5f * r / wide) * b->flare;
    if (age <= 0 || (b->out && born > b->out) || big <= 0)
      continue;
    float out = (.14f + .16f * rnd(5, seed, 358)) * run;
    fire_jet(f, &(Jet){.at = at, .from = in_fire(b, q * b->far, .92f * r, turn),
                       .push = v3(out * cosf(turn), -.9f * run, out * sinf(turn)),
                       .swing = .04f * run, .start = born,
                       .stop = born + .12f + .12f * rnd(6, seed, 358),
                       .life = .28f + .20f * rnd(7, seed, 358), .heat = .62f, .wide = wide * big,
                       .fine = 7 / wide, .wind = .9f * run, .brake = 4, .stir = .08f * run,
                       .eddy = 3 * wide, .rags = 4, .kind = b->kind,
                       .seed = (k + 61 * b->seed) & 127});
  }
}

// Tongues that come off its edge: the air holds them back, and they stay behind. In thin air none.
static void shed(Frame *f, const Solid_flame *b) {
  const float rate = 20, longest = 1.3f; // so many a second; seconds that one lives at most
  float size = nozzle_size[b->kind], run = fire_speed(b), wide = b->wide;
  V to_eye = sub(f->cam.o, b->at->o); // straight away from its middle line
  to_eye = norm(mad(to_eye, b->at->y, -dot(to_eye, b->at->y)));
  for (int k = floori((fly.T - b->lit) * rate); k >= 0; k--) {
    int seed = b->seed * 512 + k;
    float born = b->lit + (k + rnd(1, seed, 360)) / rate, age = fly.T - born;
    if (age > longest)
      return;
    float luck = rnd(2, seed, 360), q = .03f + .50f * luck * luck, turn = TURN * rnd(3, seed, 360);
    // not before the flame, where it would lie on the white like a stain, nor close to the deck
    float before = dot(along_stance(b->at, v3(cosf(turn), 0, sinf(turn))), to_eye);
    float room = b->deck > 0 ? smooth(19, 25, (b->deck - q * b->far) / size) : 1;
    float big = (.08f + .13f * rnd(6, seed, 360)) * smooth(.75f, .25f, before) * room;
    big *= smooth(.3f, .7f, fly.air);
    if (age <= 0 || (b->out && born > b->out) || big <= 0)
      continue;
    V push = v3(.26f * run * cosf(turn), -.8f * run, .26f * run * sinf(turn));
    fire_jet(f, &(Jet){.at = nozzle_then(b->at, age + q * b->far / run),
                       .from = in_fire(b, q * b->far, .85f * fire_radius(b, q), turn),
                       .push = push, .slide = .1f * run, .swing = .06f * run, .start = born,
                       .stop = born + .14f + .18f * rnd(4, seed, 360),
                       .life = .40f + .30f * rnd(5, seed, 360), .heat = .75f, .wide = wide * big,
                       .fine = 9 / wide, .wind = .72f * run, .brake = 5, .stir = .10f * run,
                       .eddy = 3.4f * wide, .rags = 6, .behind = 2.2f * wide, .kind = b->kind,
                       .seed = (k + 61 * b->seed) & 127});
  }
}

// One stroke of a coat, from the nozzle, or from where it has torn off, to its tip.
static void flame_stroke(Frame *f, const Solid_flame *b, int coat, int i, float gap) {
  enum { STEPS = 18 };
  int key = i + STROKES * coat, closing = i % 2 || coat == COATS - 1;
  float size = nozzle_size[b->kind], turn = (i + .5f + .3f * (coat % 2)) * gap;
  float luck = rnd(key, b->seed, 351), wave = noise(fly.T * 5, key * .37f, b->seed + 352);
  float front = fire_speed(b) * (fly.T - b->lit) * (.7f + .3f * luck); // so far it has come
  float leap = .30f * fly.unrest * (noise(fly.T * 11, key * .61f, b->seed + 357) - .5f);
  float tip = fminf(b->far * reach[coat] * (.62f + .30f * luck + .24f * wave + leap), front);
  // when the flame ends its strokes let go of the nozzle, not all together, and run away
  float torn = b->out ? fire_speed(b) * fmaxf(fly.T - b->out, 0) : 0;
  torn *= .7f + .5f * rnd(key, b->seed, 355);
  if (tip <= torn)
    return;
  Part part = {ROCKET_FLAME, 0, b->kind << 13 | key << 6 | coat << 4 | 3, 0};
  V last[2] = {{0}}, side[2];
  float before = torn, r0 = 0, point = fminf(6 * size, .2f * b->far); // metres, where it has torn
  for (int j = 0; j <= STEPS; j++) {
    float u = (float)j / STEPS, along = lerp(torn, tip, u);
    float smooth_r = coat_radius(b, coat, along / b->far);
    float w = gap * (coat == COATS - 1 ? .70f : .56f); // no chink in the white
    float r = smooth_r * bulging(b, coat, key, turn, along);
    if (torn > 0)
      w *= smooth(0, point, along - torn);
    if (closing) { // every second one runs to the axis: no hole in the middle
      r *= sqrtf(1 - .985f * u * u * u);
      w *= lerp(1, coat == COATS - 1 ? 1.2f : 2, smooth(.5f, .95f, u));
    } else {
      float end = clamp((u - .82f) / .18f, 0, 1);
      w *= lerp(1, .74f, smooth(.4f, .9f, u)) * sqrtf(fmaxf(1 - end * end, 0));
    }
    Stance at = nozzle_then(b->at, along / fire_speed(b));
    side[0] = on_stance(&at, in_fire(b, along, r, turn - w));
    side[1] = on_stance(&at, in_fire(b, along, r, turn + w));
    V out = along_stance(&at, v3(cosf(turn), 0, sinf(turn)));
    V outside = mad(out, at.y, (smooth_r - r0) / (along - before + 1e-6f));
    if (j && dot(outside, sub(f->cam.o, side[0])) < 0) { // it looks away from us
      V x0 = v3(-1, before / size, 0), x1 = v3(1, before / size, 0);
      V y0 = v3(-1, along / size, 0), y1 = v3(1, along / size, 0);
      tri(f, last[0], last[1], side[1], out, out, out, x0, x1, y1, part);
      tri(f, last[0], side[1], side[0], out, out, out, x0, y1, y0, part);
    }
    last[0] = side[0], last[1] = side[1];
    before = along, r0 = smooth_r;
  }
}

// Each coat is a bundle of strokes that lie round the flame. Only what looks away from us is
// drawn. So from everywhere, also from ahead and from behind, the inner coats stand before the
// outer ones.
void solid_flame(Frame *f, const Solid_flame *b) {
  int n = b->strokes ? b->strokes : STROKES;
  if (fly.T <= b->lit)
    return;
  for (int coat = 0; coat < COATS; coat++)
    for (int i = 0; i < n; i++)
      flame_stroke(f, b, coat, i, TURN / n);
  shed(f, b);
  if (b->flare > 0)
    fray(f, b);
}

// ---- the clear flame ---------------------------------------------------------------
#define CLEAR_RUN 3.2f // it runs so many of its lengths a second

// Each stroke shoots out of the nozzle, stands for a moment, lets go of it, runs after the others
// and fades; then its number begins again in another direction. from, to: 0..1 of the flame's
// length, between which there is any fire now.
static void clear_stroke(Frame *f, const Clear_flame *b, int cone, int i, float from, float to) {
  static const float opens[3] = {.16f, .50f, 1}, lasts[3] = {1, .80f, .62f},
                     covers[3] = {1, .62f, .40f}; // each cone's share of the angle, length, cover
  const float round = .55f;                       // seconds of one stroke
  int key = i + 64 * cone + 256 * b->seed;
  float age = fly.T / round + rnd(key, 1, 372);
  int turns = floori(age);
  float u = age - turns, l = lasts[cone] * (.65f + .35f * rnd(key, turns, 373));
  to = fminf(to, l * (1 - powf(1 - fminf(u / .5f, 1), 2)));
  from = fmaxf(from, l * .8f * smooth(cone ? .35f : .5f, 1.2f, u));
  if (to <= from)
    return;
  float turn = (i + .9f * rnd(key, turns, 374)) * TURN / b->petals + cone;
  float slant = opens[cone] * b->open * (.8f + .4f * rnd(key, turns, 375));
  V ends[2];
  for (int k = 0; k < 2; k++) {
    float along = b->far * (k ? to : from), r = b->mouth * (.35f + .2f * cone) + slant * along;
    Stance at = nozzle_then(b->at, along / (CLEAR_RUN * b->far));
    ends[k] = on_stance(&at, v3(r * cosf(turn), -along, r * sinf(turn)));
  }
  float wide = 1.5f * (b->mouth + slant * b->far * l * .5f) * TURN / 2 / b->petals;
  wide = (wide + b->mouth * .2f) * fminf(1, (to - from) / (.6f * l));
  float cover = b->solid * covers[cone] * (.7f + .6f * rnd(key, turns, 376));
  cover *= 1 - smooth(.55f, 1, u);
  line(f, ends[0], ends[1], wide, b->colour[cone],
       (Pen){.min = 1, .fade = 1 - fminf(cover, .9f), .taper = 1});
}

void clear_flame(Frame *f, const Clear_flame *b) {
  float front = CLEAR_RUN * (fly.T - b->lit);
  float root = b->out ? CLEAR_RUN * fmaxf(fly.T - b->out, 0) : 0;
  for (int cone = 2; cone >= 0; cone--)
    for (int i = 0; i < b->petals; i++)
      clear_stroke(f, b, cone, i, root, front);
}

// ---- the thin gas --------------------------------------------------------------------
// How long a stroke looks from the camera, in metres. One that flies away from us looks short; it
// must be thin too then, else it is a leaf and not a streak.
static float seen_length(const Frame *f, V a, V b) {
  V along = sub(b, a), ray = norm(sub(mul(add(a, b), .5f), f->cam.o));
  return len(mad(along, ray, -dot(along, ray)));
}

#define GUST .16f // seconds: the engine throbs, so most of the gas comes in gusts

// A sheaf of thin strokes that flies away from the bell and spreads, drawn anew in every picture.
// born: when it left the bell; wild: 0..1, how far out of the cone it flies.
static void gas_sheaf(Frame *f, const Gas *b, int k, float born, float wild) {
  enum { STALKS = 7 };
  int seed = b->seed * 8192 + k, drawn = seed + 64 * floori(fly.T * FPS + .5f);
  float head = b->speed * (fly.T - born), luck = rnd(seed, 1, 377);
  float long_ = b->speed * (.04f + .08f * luck) + .36f * head, far = head / b->reach;
  if (head <= 0 || far >= 1)
    return;
  float turn = TURN * rnd(seed, 2, 377), out = powf(rnd(seed, 3, 377), .7f) * (1 + wild);
  float spread = .10f + .16f * rnd(seed, 4, 377); // radians round the cone
  float sunny = dot(along_stance(b->at, v3(cosf(turn), 0, sinf(turn))), fly.sun);
  sunny = smooth(-.7f, .7f, sunny + .8f * (rnd(seed, 5, 377) - .5f));
  float hot = smooth(.40f, .05f, born - b->lit) * smooth(.65f, .20f, fly.T - b->lit);
  V colour = mix(mix(b->cool, b->warm, sunny), b->hot, hot * (.6f + .4f * rnd(seed, 7, 377)));
  float cover = b->solid * (.6f + .6f * rnd(seed, 6, 377)) * (1 - far);
  int gust = floori((born - b->lit) / GUST); // the more it shakes the less they are alike
  cover *= 1 + (gust > 0) * .9f * fly.unrest * (rnd(gust, b->seed, 383) - .5f);
  for (int i = 0; i < STALKS; i++) {
    float beside = (i + rnd(i, seed, 378)) / STALKS - .5f, a = turn + spread * beside;
    float slant = (out + .10f * (rnd(i, seed, 379) - .5f)) * b->open, root = b->mouth * out;
    float to = head - .35f * long_ * rnd(i, drawn, 380);
    float from = fmaxf(head - long_ * (1 - .5f * rnd(i, drawn, 381)), 0);
    if (to <= from)
      continue;
    V way = v3(cosf(a), 0, sinf(a)), ends[2];
    for (int e = 0; e < 2; e++) {
      float s = e ? to : from;
      Stance at = nozzle_then(b->at, s / b->speed);
      ends[e] = on_stance(&at, mad(v3(0, -s, 0), way, root + slant * s));
    }
    float wide = b->wide * (.4f + .9f * rnd(i, seed, 382));
    line(f, ends[0], ends[1], fminf(wide, .06f * seen_length(f, ends[0], ends[1])), colour,
         (Pen){.min = 1.1f, .fade = 1 - fminf(cover, .95f), .taper = 1});
  }
}

void gas(Frame *f, const Gas *b) {
  const float early = .2f; // seconds: none leaves the bell more than this off its turn
  float life = b->reach / b->speed + early, until = b->out ? fminf(fly.T, b->out) : fly.T;
  int first = fmaxf(floorf((fly.T - life - b->lit) * b->rate), 0);
  for (int k = first; k < (until - b->lit + GUST) * b->rate; k++) {
    float t = (k + rnd(k, b->seed, 379)) / b->rate / GUST, in = t - floorf(t);
    float born = b->lit + (floorf(t) + .6f * in) * GUST;
    if (born < until)
      gas_sheaf(f, b, k, born, 0);
  }
  if (fly.T - b->lit < life) // the burst
    for (int k = 0; k < b->rate / 3; k++)
      gas_sheaf(f, b, 4096 + k, b->lit + .14f * rnd(k, b->seed, 380), .7f * rnd(k, b->seed, 387));
}

// ---- streaks, sparks and bits ------------------------------------------------------
// A few strokes side by side that begin and end each somewhere else, on a broad one in the middle.
void torn_streak(Frame *f, const Streak *s) {
  enum { LANES = 5 };
  static const float place[3] = {0, .45f, 1}, swell[3] = {.06f, 1, .10f}; // along each: its width
  int seed = (s->seed * 37 + floori(fly.T * FPS + .5f) * 11) & 127;
  V along = sub(s->head, s->tail), ray = norm(sub(s->head, f->cam.o)), across = cross(along, ray);
  float seen = len(across), wide = fminf(s->wide, .16f * seen); // seen: how long it looks
  Part part = {ROCKET_FLAME, 0, (s->kind + TORN) << 13 | seed << 6 | 3, 0};
  if (seen <= 0)
    return;
  across = mul(across, 1 / seen);
  for (int i = 0; i < LANES; i++) {
    float from = .45f * rnd(i, seed, 401), to = 1 - (i ? .55f : .1f) * rnd(i, seed, 402);
    float lane = i ? (2 * (i - .7f + .4f * rnd(i, seed, 403)) / (LANES - 1) - 1) * wide : 0;
    float half = wide * (i ? .17f + .22f * rnd(i, seed, 404) : .70f);
    V side[3][2], n = f->cam.F;
    for (int j = 0; j < 3; j++) {
      V middle = mad(mad(s->tail, along, lerp(from, to, place[j])), across, lane);
      middle = mad(middle, ray, -.1f * i * wide); // each a little nearer than the one before
      side[j][0] = mad(middle, across, -half * swell[j]);
      side[j][1] = mad(middle, across, half * swell[j]);
    }
    V x0 = v3(i, s->heat, 0), x1 = v3(i + .999f, s->heat, 0);
    for (int j = 0; j < 2; j++) {
      tri(f, side[j][0], side[j][1], side[j + 1][1], n, n, n, x0, x1, x1, part);
      tri(f, side[j][0], side[j + 1][1], side[j + 1][0], n, n, n, x0, x1, x0, part);
    }
  }
}

// Where one of them is after t seconds. slow: its share of the speed.
static V thrown_to(const Thrown *b, int i, float t, float slow) {
  float turn = (i + rnd(i, b->seed, 381)) * TURN / b->count;
  float out = b->speed * slow * (.4f + .9f * rnd(i, b->seed, 383));
  float up = b->speed * slow * .5f * (rnd(i, b->seed, 384) - .5f), r = b->r + out * t;
  return v3(r * cosf(turn), b->y + up * t - .5f * b->pull * t * t, r * sinf(turn));
}

// Thin rays, whatever they are seen from: short thick ones would look like petals.
void spark(Frame *f, V from, V to, float size, float age) {
  static const V hot[3] = {{1, .98f, .88f}, {1, .84f, .42f}, {1, .52f, .24f}};
  line(f, from, to, fminf(size * (1 - .7f * age), .06f * seen_length(f, from, to)),
       hot[age < .35f ? 0 : age < .7f ? 1 : 2],
       (Pen){.min = 1.4f, .fade = .02f + .6f * smooth(.7f, 1, age), .taper = 1});
}

void sparks(Frame *f, const Thrown *b) {
  for (int i = 0; i < b->count; i++) {
    float life = b->life * (.35f + .65f * rnd(i, b->seed, 382)), age = b->t / life;
    if (age <= 0 || age >= 1)
      continue;
    spark(f, on_stance(&b->at, thrown_to(b, i, fmaxf(b->t - SPARK_SHOWN, 0), 1)),
          on_stance(&b->at, thrown_to(b, i, b->t, 1)), b->size, age);
  }
}

void bits(Frame *f, Body body, const Thrown *b) {
  for (int i = 0; i < b->count; i++) {
    float life = b->life * (.6f + .4f * rnd(i, b->seed, 390)); // in its last second it shrinks
    float long_ = b->size * (.5f + .5f * rnd(i, b->seed, 385)) * smooth(life, life - 1, b->t);
    if (b->t <= 0 || long_ <= 0)
      continue;
    float turn = 9 * (rnd(i, b->seed, 386) - .5f) * b->t + 6 * rnd(i, b->seed, 387);
    V way = v3(rnd(i, b->seed, 388) - .5f, 0, rnd(i, b->seed, 389) - .5f);
    Stance a = b->at;
    a.o = on_stance(&a, thrown_to(b, i, b->t, .6f));
    a = leaning(a, v3(0, 0, 0), norm(way), 1, turn);
    body_block(f, body, i % 3 ? FLAT_WHITE : FLAT_DARK, &a, v3(0, 0, 0),
               v3(long_ * .45f, long_, .02f));
  }
}
