// trail.c: smoke in flight: what the rocket leaves standing in the air, the cloud over the pad that
// stays behind, the clouds on the way and torn streaks along the flames.
#include "story.h"
#include "gas.h"

static const V cream = {1, .94f, .82f}, rose = {1, .68f, .61f}, gold = {1, .82f, .38f},
               orange = {1, .56f, .30f}, lilac = {.61f, .44f, .86f}, violet = {.47f, .32f, .79f};

// ---- the way the rocket came ----------------------------------------------------
#define NOZZLE 3.1f // metres from the rocket's axis to the middle of each

typedef struct { // the middle of the trail at one height
  V at;              // from the craft
  V up, south, back; // the rocket's calm directions, when it was there
  float born;        // when that was
} Place;

static V wind(float high) { // metres a second
  float way = 9 * noise(high / 4600 + 3, 0, 760), strong = fminf(1.2f + high / 420, 26);
  return v3(strong * cosf(way), 0, strong * sinf(way));
}

static Flight passing(float high, float latest) { // when the rocket's foot is so high
  float a = T_LIFT, b = latest;
  for (int i = 0; i < 20; i++) {
    float m = .5f * (a + b);
    if (flight_at(m).high < high)
      a = m;
    else
      b = m;
  }
  return flight_at(b);
}

// The rocket stands on its map as if it never leaned; its foot is drawn PROBE_UP below the craft,
// where it leans to. And it blew the smoke to where its nozzles pointed at that moment, so the
// trail keeps every swing of the rocket.
#define BLOWN 40.f // metres
static Place place_at_height(float high) {
  Flight was = passing(high, fly.T);
  V p = mad(v3(was.over.x, high, was.over.z), wind(high), fly.T - was.T);
  p = mad(p, sub(was.steady_up, v3(0, 1, 0)), -PROBE_UP);
  p = mad(p, sub(was.up, was.steady_up), -PROBE_UP - BLOWN);
  return (Place){on_map(p), was.steady_up, was.steady_south, was.steady_back, was.T};
}

// ---- the trail ------------------------------------------------------------------
// It stands where the rocket was: places APART metres of height from each other. Behind the flames
// the smoke swells in heaps, then it lies in great rolls, three or four over the width of the
// column. The rocket leaves it behind; at T_LAST_SMOKE the last of it comes out, so its head stays
// back, faster and faster.
#define APART 4.f
#define T_LAST_SMOKE 21.f

static float wide_at(float behind, const Place *p) { // half the trail's width there, metres
  float age = fly.T - p->born, soon = 34 + fly.rising / 8;
  return 2.2f + 11 * (1 - expf(-behind / soon)) + 58 * (1 - expf(-powf(age / 2.4f, 1.35f)));
}

static float stays(int number, float level) { // which ones are left where fewer are needed
  int own = number ? __builtin_ctz(number) : 9;
  return smooth(own + 1, own, level);
}

// How many of them must go, in powers of two: they may stand so many metres from each other as we
// see it. The more we look along the trail, the farther apart that is.
static float level_for(const Frame *f, const Place *p, float metres, float least) {
  V us = sub(f->cam.o, p->at);
  float along = dot(us, p->up) / len(us), across = sqrtf(fmaxf(0, 1 - along * along));
  return log2f(fmaxf(1, metres / fmaxf(across, least) / APART));
}

static float behind_us(int i) { return (fly.high - i * APART) / fmaxf(fly.steady_up.y, .3f); }

static float shade_of(V side) { // what is turned away from the sun lies in the shade
  return .30f * smooth(.4f, -.7f, dot(side, fly.sun));
}

static void swelling(Frame *f, int top) { // the heaps behind the flames
  for (int i = top, step = 1; i * APART > 12 && behind_us(i) < 170; i = (i - 1) & -step) {
    Place p = place_at_height(i * APART);
    float behind = behind_us(i), w = wide_at(behind, &p), level = level_for(f, &p, .30f * w, .25f);
    step = 1 << (int)level;
    float left = stays(i, level) * smooth(8, 45, behind) * smooth(170, 95, behind);
    float glow = .48f * smooth(75, 25, behind);
    glow *= .7f + .6f * noise(fly.T * 4.2f - behind * .05f, 3, 702);
    for (int k = 0; k < 2 && left > .02f; k++) { // one on each side of the middle
      float a = 2.39996f * i + 3.1f * k + rnd(i, k, 720);
      float out = w * lerp(.1f, .5f, rnd(i, 2 + k, 720));
      V side = add(mul(p.south, cosf(a)), mul(p.back, sinf(a)));
      float dark = shade_of(side) + .08f * rnd(i, 10 + k, 720);
      Puff q = {.at = mad(p.at, side, out), .r = left * w * lerp(.60f, 1.05f, rnd(i, 4 + k, 720)),
                .seed = (int)(4096 * rnd(i, 6 + k, 720)), .shine = glow > dark ? glow : -dark};
      smoke_puff(f, &q);
    }
  }
}

static void column(Frame *f, int top) {
  enum { ROLLS = 2 };
  for (int i = top, step = 1; i * APART > 12; i = (i - 1) & -step) {
    Place p = place_at_height(i * APART);
    float behind = behind_us(i), w = wide_at(behind, &p), level = level_for(f, &p, .75f * w, .03f);
    step = 1 << (int)level;
    float left = (i == top ? 1 : stays(i, level)) * smooth(40, 110, behind);
    if (left < .02f)
      continue;
    V lee = norm(wind(i * APART));
    for (int k = 0; k <= ROLLS; k++) { // the last one is a small scrap at the edge
      float a = 2.39996f * i + 3.1f * k + .7f * rnd(i, k, 724), luck = rnd(i, 4 + k, 724);
      V side = add(mul(p.south, cosf(a)), mul(p.back, sinf(a)));
      float dark = 1.4f * shade_of(side), frays = dot(side, lee) > .1f; // the wind tears that side
      int one = 2 * (int)(8 * rnd(i, 8 + k, 724)) + (frays > 0); // every other roll has knobs
      Puff q = {.at = mad(p.at, side, w * lerp(.30f, .48f, luck)), .kind = SMOKE_ROLL,
                .r = left * w * lerp(.88f, .68f, luck), .seed = 2 * one + (luck > .5f),
                .shine = -dark};
      if (k == ROLLS)
        q = (Puff){.at = mad(p.at, norm(mad(lee, side, .8f)), w * lerp(.85f, 1.15f, luck)),
                   .kind = SMOKE_SCRAPS, .r = left * w * lerp(.25f, .45f, luck), .seed = one,
                   .shine = -.5f * dark};
      smoke_puff(f, &q);
    }
  }
}

static void trail(Frame *f) {
  if (fly.T <= T_GAS_ENDS || fly.T > 23)
    return;
  int top = floori(fminf(fly.high, flight_at(T_LAST_SMOKE).high) / APART); // its head
  swelling(f, top), column(f, top);
}

// What billowed at the pad stays there, long and flat, and spreads slowly: great rolls, small ones
// and scraps at the edge.
static void pad_cloud(Frame *f) {
  enum { ROLLS = 9, MANY = 18 };
  if (fly.T <= T_GAS_ENDS || fly.T > 23)
    return;
  float half = 100 + 3.5f * (fly.T - 10);
  for (int i = 0; i < MANY; i++) {
    float share = i < ROLLS ? .85f * sqrtf((i + .5f) / ROLLS) : 1, a = 2.39996f * i;
    float along = half * share * cosf(a), across = .42f * half * share * sinf(a);
    float luck = rnd(i, 1, 722), r = lerp(66, 40, share) * (.8f + .4f * luck);
    if (i >= ROLLS)
      r = 12 + 10 * luck;
    V p = v3(.985f * along + .174f * across, .5f * r, -.174f * along + .985f * across);
    Puff q = {.at = on_map(p), .r = r, .seed = 4 * (i % 8) + 2 * (share > .6f) + (i & 1),
              .kind = i < ROLLS ? SMOKE_ROLL : i % 3 ? SMOKE_HEAP : SMOKE_SCRAPS,
              .shine = -.24f * smooth(.5f, -.8f, dot(p, fly.sun) / half)};
    smoke_puff(f, &q);
  }
}

// ---- the clouds on the way ------------------------------------------------------
// They hang still and fall past us with the rocket's true speed, on both sides, some so near that
// the edge of the picture cuts them. None comes nearer to the rocket's outline in the picture than
// its body is wide.
static const struct {
  float when;  // seconds of the film at which the rocket's foot is at their height
  float round; // the way that they fall from in the picture, degrees: 0 along the rocket, 90 right
  float out;   // metres from us
  float wide;  // half of what they measure, metres
} way_side[] = {
    {18.02f, 62, 84, 13},   {18.30f, -112, 78, 10}, {18.56f, 58, 60, 12},
    {18.84f, -106, 104, 16}, {19.04f, 88, 62, 10},  {19.22f, -120, 70, 10},
    {19.38f, 55, 100, 19},  {19.56f, -100, 62, 13}, {19.74f, 72, 58, 14},
    {19.92f, -114, 104, 17}, {20.08f, 94, 74, 12},  {20.26f, -98, 64, 15},
    {20.42f, 60, 92, 17},   {20.58f, -112, 150, 19}, {20.78f, 64, 112, 17}};
enum { CLOUDS = COUNT(way_side) };
#define LOST 640.f // so many metres below us the last of a cloud has dissolved

static void one_cloud(Frame *f, int n) { // a flat heap, highest in the middle
  enum { PUFFS_OF = 11 };
  const float along = 1.8f; // so much longer it is one way than the other
  Flight then = flight_at(way_side[n].when);
  float gone = smooth(240, LOST, fly.high - then.high);
  if (gone == 1)
    return;
  V eye = camera_place(then.T);
  eye = mad(eye, then.steady_up, -dot(eye, then.steady_up)); // from the rocket's axis to us
  V ahead = norm(mul(eye, -1)), right = cross(then.steady_up, ahead);
  float round = way_side[n].round / 57.3f, wide = way_side[n].wide * (1 - .75f * gone);
  V off = add(eye, mul(add(mul(ahead, cosf(round)), mul(right, sinf(round))), way_side[n].out));
  V middle = add(v3(then.over.x, then.high, then.over.z), off);
  float turn = TURN * rnd(n, 2, 770), c = cosf(turn), s = sinf(turn);
  for (int i = 0; i < PUFFS_OF; i++) {
    float share = sqrtf((i + .5f) / PUFFS_OF), a = 2.39996f * i + TURN * rnd(n, 1, 770);
    float x = share * cosf(a) * along * (.8f + .4f * rnd(n, i, 772)), z = share * sinf(a);
    float high = .5f * wide * (1 - share * share) * rnd(n, i, 774);
    V o = v3(x * c - z * s, 0, x * s + z * c);
    Puff q = {.at = on_map(add(middle, add(mul(o, wide), v3(0, high, 0)))),
              .r = .8f * wide * (1.2f - .6f * share) * (.65f + .7f * rnd(n, i, 771)),
              .seed = (int)(4096 * rnd(n, i, 773)),
              .kind = share > .93f ? SMOKE_SCRAPS : SMOKE_HEAP,
              .shine = -.28f * smooth(.5f, -.8f, dot(o, fly.sun))};
    smoke_puff(f, &q);
  }
}

static void clouds(Frame *f) {
  if (fly.T > 17.5f && fly.T < 23)
    for (int i = 0; i < CLOUDS; i++)
      one_cloud(f, i);
}

// ---- along the flames -----------------------------------------------------------
// The smoke beside the flames stands still in the air, so it shoots back as fast as the rocket
// flies. The faster that is, the longer are its streaks. They leave the nozzles at even times, so
// in each picture some are new.
enum { STREAKS_A_SECOND = 220, THREADS_A_SECOND = 44 };
#define T_THREADS 19.8f // about then the many short streaks give way to a few long threads

static float flame_radius(float behind) { // near the ground; higher up they are a little wider
  return lerp(1.2f, 2.3f, smooth(0, 17, behind)) * (1 - .55f * smooth(25, 62, behind));
}

static V streak_colour(float lit, float heat, float luck) {
  if (heat > .35f + .4f * luck)
    return luck < .4f ? gold : orange;
  float light = lit + 1.1f * (luck - .5f) + .5f * heat;
  return light > .15f ? cream : light > -.35f ? rose : light > -.8f ? lilac : violet;
}

// So many metres behind the rocket's foot, on the middle line of one flame: it stands where the
// nozzle pointed when that gas came out of it.
static V in_flame(float behind, float side) {
  Flight then = flight_at(fly.T - behind / fmaxf(fly.rising, 40));
  V sway = mul(sub(then.up, then.steady_up), -PROBE_UP - fminf(behind, BLOWN));
  return add(mad(sway, fly.steady_up, -PROBE_UP - behind), mul(then.south, side * NOZZLE));
}

// How much we see of smoke at the place p, so many metres behind the foot: nothing where we would
// see one of the flames behind it, for they outshine it.
static float beside_flames(const Frame *f, V p, float behind) {
  V eye = sub(f->cam.o, p);
  float above = dot(eye, fly.steady_up), much = 1;
  eye = mad(eye, fly.steady_up, -above);
  float steep = above / len(eye);
  eye = norm(eye);
  for (int side = -1; side <= 1; side += 2) {
    V out = sub(p, in_flame(behind, side));
    float before = dot(out, eye), there = behind + before * steep; // so far down our look meets it
    float over = smooth(.35f, 0, len(cross(out, eye)) - flame_radius(there));
    much *= 1 - over * smooth(0, .5f, before) * smooth(62, 40, there); // where it ends
  }
  return much;
}

// Smoke is torn along the wind: some thin ribbons that begin and end one after the other.
static void streak(Frame *f, int k, float born, float left) { // left: of its life, 1..0
  enum { STEPS = 12, RIBBONS = 3 };
  float back = (fly.high - flight_at(born).high) / fmaxf(fly.steady_up.y, .3f); // metres since then
  back += 12 * (1 - expf(-(fly.T - born) / .16f)); // the flames take it along at first
  float whole = (9 + fly.rising / 14) * (.5f + rnd(k, 2, 740)), first = .8f + 5 * rnd(k, 3, 740);
  float side = rnd(k, 4, 740) < .5f ? -1 : 1, turn = TURN * rnd(k, 5, 740), far = rnd(k, 6, 740);
  float w = .05f + .17f * rnd(k, 7, 740) * rnd(k, 8, 740), luck = rnd(k, 1, 740);
  w *= smooth(12.7f, 13.6f, born) * smooth(0, .2f, left);
  if (w < .01f || back + .5f * whole < first + 2)
    return;
  V out = add(mul(fly.steady_south, cosf(turn)), mul(fly.steady_back, sinf(turn)));
  V across = cross(out, fly.steady_up);
  float spread = .15f + .5f * far * far * 2.4f, wider = .05f * far * far * 2.4f;
  float heat = expf(-far * 2) * smooth(70, 10, back);
  for (int n = 0; n < RIBBONS; n++) {
    float length = whole * (.4f + .6f * rnd(k, 10 + n, 743)), own = rnd(k, 20 + n, 743) - .5f;
    float middle = back + own * (whole - length), from = fmaxf(middle - .5f * length, first);
    float to = middle + .5f * length;
    if (to < from + 1)
      continue;
    V p[STEPS + 1];
    float wide[STEPS + 1];
    for (int i = 0; i <= STEPS; i++) {
      float u = (float)i / STEPS, b = lerp(from, to, u), at = (b - back) / whole; // its own place
      float sway = (noise(at * 2, k * .73f, 741) - .5f) * (.5f + .05f * b);
      sway += (n - 1) * w * 2.2f * (1 + b / 40) + (noise(at * 4, k + 9 * n, 744) - .5f) * .8f * w;
      p[i] = mad(in_flame(b, side), out, flame_radius(b) + spread + wider * b);
      p[i] = mad(p[i], across, sway);
      wide[i] = w * (1 + b / 40) * powf(4 * u * (1 - u), .6f);
      wide[i] *= (.5f + noise(at * 6, k + 9 * n, 742)) * beside_flames(f, p[i], b);
    }
    V colour = streak_colour(dot(out, fly.sun), heat, luck + .25f * own);
    smoke_ribbon(f, p, wide, STEPS + 1, colour, k);
  }
}

// High up only threads are left. One end stays in the air and falls behind, the other is still
// drawn along beside the flame; so it is stretched, the longer the thinner, until it is gone.
static void thread(Frame *f, int k, float born) {
  enum { STEPS = 14 };
  float back = (fly.high - flight_at(born).high) / fmaxf(fly.steady_up.y, .3f);
  float longest = 380 * (.6f + .8f * rnd(k, 2, 746)), done = back / longest;
  if (done > 1)
    return;
  float side = k & 1 ? -1 : 1, turn = 2.39996f * k + rnd(k, 3, 746), luck = rnd(k, 4, 746);
  float from = 1 + 3 * luck + .10f * back, to = 12 + back;
  float w = (.13f + .22f * rnd(k, 5, 746)) * smooth(1, .55f, done);
  V out = add(mul(fly.steady_south, cosf(turn)), mul(fly.steady_back, sinf(turn)));
  V across = cross(out, fly.steady_up), p[STEPS + 1];
  float off = .3f + 1.3f * rnd(k, 6, 746), wide[STEPS + 1], bend = 2 * rnd(k, 7, 746) - 1;
  for (int i = 0; i <= STEPS; i++) {
    float u = (float)i / STEPS, b = lerp(from, to, u);
    p[i] = mad(in_flame(b, side), out, flame_radius(fminf(b, 20)) + off + .012f * b);
    p[i] = mad(p[i], across, bend * .012f * b);
    wide[i] = w * (1 + b / 90) * powf(4 * u * (1 - u), .8f) * beside_flames(f, p[i], b);
  }
  V colour = streak_colour(dot(out, fly.sun), .5f * smooth(60, 0, back), luck);
  smoke_ribbon(f, p, wide, STEPS + 1, colour, k);
}

static void streaks(Frame *f) {
  if (fly.T < 12.7f || fly.T > 23) // when we see the flames again, they are too wide for it
    return;
  float window = lerp(1.1f, .4f, smooth(14, 20, fly.T)); // seconds
  int last = floori(fly.T * STREAKS_A_SECOND);
  for (int k = last; k > last - window * STREAKS_A_SECOND; k--) {
    float born = (k + rnd(k, 9, 740)) / STREAKS_A_SECOND;
    if (born < fly.T && rnd(k, 10, 740) > smooth(T_THREADS - 1, T_THREADS + .5f, born))
      streak(f, k, born, 1 - (fly.T - born) / window);
  }
  last = floori(fly.T * THREADS_A_SECOND);
  for (int k = last; k > last - 1.2f * THREADS_A_SECOND; k--) {
    float born = (k + rnd(k, 1, 746)) / THREADS_A_SECOND;
    if (born < fly.T && born > T_THREADS)
      thread(f, k, born);
  }
}

void trail_scene(Frame *f) {
  trail(f), pad_cloud(f), clouds(f), streaks(f);
}
