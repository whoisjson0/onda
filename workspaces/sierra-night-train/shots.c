// shots.c: the 25 shots in the order of the film: where the camera is, the light, and what
// happens only there.
#include "story.h"

static void train_from(const Frame *f, float start) {
  now.train = 1;
  now.start = start;
  now.nose = start + TRAIN_SPEED * f->t;
}

// The camera goes along the line at this speed. After camera(), which says where it is.
static void travel(Frame *f, float speed) { f->velocity = mul(path_dir(f->cam.o.z), speed); }

static void by_dawn(Frame *f, float look) {
  hour(f, look);
  f->sun = dawn();
}

static void by_gold(Frame *f, float look) {
  hour(f, look);
  f->sun = gold();
}

static void flash(Frame *f) {
  f->flash.on = 1;
  f->flash.dark = v3(.12f, .06f, .42f);
  f->flash.mid = v3(1, .26f, .36f);
  f->flash.light = v3(1, .95f, .80f);
}

static void focus(Frame *f, float amount, V c) {
  f->focus.amount = amount;
  f->focus.c = c;
}

static void sparks(int count, float a, float b, float c, float d) { // metres behind the nose
  now.sparks = count;
  now.spark_at[0] = a;
  now.spark_at[1] = b;
  now.spark_at[2] = c;
  now.spark_at[3] = d;
}

// ---- night ----------------------------------------------------------------------
static void night_range(Frame *f) {
  float e = f->e;
  hour(f, 0);
  f->sun = moon();
  train_from(f, 1290);
  now.windows_run = now.far_lamp = 1;
  now.headlight = 1;
  now.clear_rocks = 330;
  V from = v3(lerp(330, 300, e), lerp(19, 27, e), lerp(1350, 1430, e));
  camera(f, from, v3(-2500, lerp(1000, 880, e), 2480), lerp(50, 53, e), 0, 0);
  f->shadow_at = track(now.nose - 100, 0, 0);
  f->shadow_size = 330;
}

static void low_pass(Frame *f) { // it comes up, roars past overhead, and the camera swings after it
  const float here = 2035;
  hour(f, 0);
  f->sun = moon();
  train_from(f, 1665);
  now.windows_run = now.beam_soft = 1;
  now.headlight = 1;
  sparks(16, 28.75f, 56.75f, 96.25f, 124.25f);
  V from = track(here, 3.9f, .75f), at;
  float past = now.nose - here, turn = smooth(-24, 70, past);
  if (turn > 0 && turn < 1) {
    float a = turn * 3.1416f;
    at = add(from, v3(-sinf(a) * 20, 1.2f, -cosf(a) * 20));
  } else
    at = mix(track(fminf(now.nose, here - 8), 0, 2), track(fmaxf(now.nose - 70, here + 40), 0, 3),
             turn);
  float shake = past > -110 && past < TRAIN_LENGTH + 20 ? 2.0f * smooth(-110, 0, past) : .1f;
  camera(f, from, at, lerp(36, 66, smooth(-300, 0, past)), lerp(0, .07f, turn), shake);
  f->shadow_at = from;
}

static void alongside(Frame *f) {
  float e = f->e, u = f->u;
  hour(f, .05f);
  f->sun = moon();
  train_from(f, 2060);
  now.headlight = 1;
  float z = now.nose - lerp(128, 2, e);
  V from = track(z, lerp(15, 10.0f, u), lerp(3.6f, 3.2f, u));
  camera(f, from, track(z + lerp(8, 24, e), -1, lerp(3.6f, 3.3f, u)), 52,
         -.03f + .03f * wander(f->t * .7f, 30), .45f);
  travel(f, TRAIN_SPEED);
  f->shadow_at = from;
}

static void wheels(Frame *f) {
  float u = f->u;
  hour(f, .1f);
  f->sun = moon();
  train_from(f, 2816);
  now.headlight = 1;
  now.air = (Streaks){6, .7f, 24, 2.2f, 5, {.66f, .60f, 1}};
  sparks(46, 28.75f, 31.25f, 45.25f, 47.75f);
  float z = now.nose - lerp(33.6f, 32.0f, u);
  V from = track(z, 2.45f, lerp(.42f, .62f, u));
  camera(f, from, track(z + 3.2f, 1.15f, .62f), 66, .10f, 1.5f);
  travel(f, TRAIN_SPEED);
  f->punch = .25f;
  f->shadow_at = from;
}

static void viaduct_at_first_grey(Frame *f) {
  float e = f->e, u = f->u, a = lerp(-.35f, .95f, e);
  hour(f, lerp(.25f, .55f, u));
  f->sun = norm(mix(moon(), dawn(), .35f));
  train_from(f, 3300);
  now.windows_run = now.beam_blocked = 1;
  now.headlight = .8f;
  V from = add(track(3830, 0, 0), v3(cosf(a) * lerp(235, 185, e), lerp(-88, 62, e),
                                     -sinf(a) * 260 + lerp(60, 120, e)));
  V at = add(track(lerp(3720, now.nose - 90, smooth(0, .7f, u)), 0, 0), v3(0, lerp(6, -6, u), 0));
  camera(f, from, at, lerp(58, 48, u), lerp(.10f, -.04f, u), 0);
  f->shadow_at = track(now.nose - 90, 0, 0);
  f->shadow_size = 300;
}

static void nose_to_nose(Frame *f) {
  float e = f->e, u = f->u;
  hour(f, .66f);
  f->sun = norm(mix(moon(), dawn(), .6f));
  train_from(f, 4300);
  now.headlight = .7f;
  V from = track(now.nose + lerp(19, 5.2f, e), lerp(4.6f, -2.9f, e), lerp(3.6f, 1.35f, e));
  camera(f, from, track(now.nose - lerp(6, 7, e), 0, 2.0f), lerp(44, 58, u), lerp(.02f, -.13f, u),
         1.0f);
  travel(f, TRAIN_SPEED);
  f->punch = .30f;
  f->shadow_at = track(now.nose - 40, 0, 0);
}

// ---- the slope wakes ------------------------------------------------------------
static void first_light(Frame *f) { // sunlight comes down the peaks
  float e = f->e;
  by_dawn(f, .98f);
  f->sunline = lerp(1550, 560, smooth(0, .85f, f->u));
  f->sunline_rough = 260;
  f->shadows = 0;
  V from = v3(lerp(160, 60, e), lerp(760, 820, e), lerp(4420, 4490, e));
  camera(f, from, v3(-1560, lerp(1120, 1040, e), 5030), lerp(46, 34, e), 0, 0);
}

static void snow_sifts(Frame *f) {
  float e = f->e, t = f->t, shaking = smooth(.10f, .42f, f->u);
  by_dawn(f, 1);
  f->shadows = 0;
  V edge = v3(BOWL_X + 34, 0, BOWL_Z);
  edge.y = height(edge.x, edge.z);
  V from = v3(BOWL_X + lerp(265, 215, e), 0, BOWL_Z - lerp(150, 105, e));
  from.y = above(from.x, from.z, 10, lerp(70, 50, e));
  camera(f, from, add(edge, v3(lerp(10, 34, e), lerp(16, -14, e), lerp(24, 8, e))), lerp(54, 46, e),
         .02f * wander(t * 3, 31) * shaking, 2.6f * shaking);
  sift(f, t - .7f, 34);
  crack(f, smooth(.62f, .98f, f->u), 0);
  for (int i = 0; i < 7 && t > 1; i++) {
    float rolled = .16f * (t - 1) * (t - 1) * (.5f + rnd(i, 1, 156));
    float x = BOWL_X + 10 + 130 * rolled, z = BOWL_Z - 120 + 240 * rnd(i, 2, 156),
          r = .5f + 1.1f * rnd(i, 3, 156);
    chunk(f, v3(x, height(x, z) + r * .6f, z), r, i * 4 + 801);
  }
}

static void dancing_stones(Frame *f) {
  for (int i = 0; i < 40; i++) {
    float k = fmodf(f->t * 1.9f + rnd(i, 1, 157), 1);
    V p = track(now.nose + 30 - 90 * rnd(i, 2, 157), (rnd(i, 3, 157) - .5f) * 16, 0);
    p.y = height(p.x, p.z) + now.shake * 1.6f * k * (1 - k) * 4 * rnd(i, 4, 157) * .6f;
    if (fabsf(p.x - track_x(p.z)) >= 2.3f)
      lump(f, p, .10f + .18f * rnd(i, 5, 157), 1, .5f, i, k * 6, v3(1, 0, 0), 6, 4,
           (Part){ROCK, GRAIN_Y, 5800 + i, NEARSIZE});
  }
}

static void track_ripples(Frame *f) {
  float e = f->e, u = f->u, t = f->t;
  by_dawn(f, 1.02f);
  train_from(f, 4330);
  now.headlight = .4f;
  sparks(34, 8, 20.5f, 33, 45.5f);
  // the camera is placed first: it does not heave with the track
  V from = track(now.nose + lerp(20, 9, e), lerp(8.0f, 7.2f, e), lerp(4.4f, 2.2f, e));
  V at = track(now.nose - lerp(12, 18, e), 0, 2.3f);
  now.shake = smooth(.25f, 1.1f, t) * (1 - .35f * smooth(3.6f, 4.5f, t)) * 1.75f;
  now.shake_t = t;
  camera(f, from, at, lerp(50, 58, u), lerp(-.05f, .12f, u) + .05f * now.shake * sinf(t * 13) * .6f,
         1.4f * now.shake);
  travel(f, TRAIN_SPEED);
  f->punch = .2f;
  f->shadow_at = track(now.nose - 40, 0, 0);
  focus(f, t > 1.0f && t < 1.35f ? .9f : 0, v3(1, 1, .95f));
  dancing_stones(f);
}

static void wheel_leaves_rail(Frame *f) {
  float u = f->u;
  by_dawn(f, 1.02f);
  train_from(f, 4820);
  sparks(46, 28.75f, 31.25f, 45.25f, 47.75f);
  now.shake_t = f->t + .35f;
  if (fmodf(now.shake_t * 7.5f + 1.9f, 6.283f) < 3.14f) // the first bogie is in the air
    now.spark_at[0] = now.spark_at[1] = -1;
  V from = track(now.nose - 30, 2.35f, .50f), at = track(now.nose - 30 + 3.1f, 1.0f, .75f);
  now.shake = 1.05f * (1 - smooth(.72f, .80f, u)); // then it slams back
  camera(f, from, at, 64, lerp(.14f, .02f, u), 3.0f);
  travel(f, TRAIN_SPEED);
  f->shadow_at = from;
  focus(f, u > .70f && u < .95f, v3(1, .96f, .70f));
  if (u > .70f && u < .76f)
    flash(f);
}

static void slab_lets_go(Frame *f) {
  float e = f->e, u = f->u, t = f->t;
  by_dawn(f, 1);
  f->shadows = 0;
  V from = v3(BOWL_X + lerp(290, 440, e), 0, BOWL_Z - lerp(140, 205, e));
  from.y = above(from.x, from.z, 10, lerp(54, 92, e));
  V at = v3(BOWL_X + lerp(34, 150, smooth(.1f, 1, u)), 0, BOWL_Z + 10);
  at.y = height(at.x, at.z);
  camera(f, from, add(at, v3(0, 10, 0)), lerp(46, 60, e), lerp(.0f, -.07f, u), lerp(1.6f, 3.0f, u));
  crack(f, 1, clamp(t * 1.1f, 0, 2.2f));
  slab(f, t - .35f);
  now.slide_from = 290;
  now.slide_pull = 16.5f;
  now.slide_start = .35f;
  slide(f, 26); // now.snow stays unset: the ground behind the slab keeps its colours
  sift(f, 4, 20);
  if (t > .29f && t < .36f)
    flash(f);
}

// ---- the chase ------------------------------------------------------------------
static void avalanche_runs(Frame *f) {
  float u = f->u;
  by_dawn(f, 1);
  f->shadows = 0;
  now.clear_trees = 150;
  now.snow = FIRST_SLOPE;
  now.slide_from = 380;
  now.slide_speed = 78;
  float down = slide_front(f->t), x = BOWL_X + down, z = BOWL_Z + 22 * sinf(down / 170);
  V from = v3(x + lerp(330, 265, u), 0, BOWL_Z - lerp(95, 20, f->e));
  from.y = above(from.x, from.z, 32, lerp(34, 22, u));
  camera(f, from, add(v3(x, height(x, z), z), v3(-90, lerp(34, 40, u), 0)), 62,
         lerp(-.06f, .12f, u), 1.5f);
  f->punch = .2f;
  slide(f, 46);
}

static void converging(Frame *f) {
  float e = f->e;
  by_dawn(f, 1);
  train_from(f, 4650);
  now.windows_run = 1;
  now.clear_trees = 130;
  V from = v3(lerp(262, 212, e), lerp(186, 163, e), lerp(5180, 5215, e));
  V at = v3(track_x(4990) - lerp(110, 0, e), lerp(205, 158, e), lerp(4930, 5060, e));
  camera(f, from, at, lerp(64, 56, e), 0, .5f + f->u);
  f->shadow_at = track(now.nose - 60, 0, 0);
  f->shadow_size = 420;
  now.wave_from = 4790;
  now.wave_wide = 1;
  wave(f, now.start);
}

static void looking_back(Frame *f) {
  float e = f->e, u = f->u;
  by_dawn(f, 1.05f);
  train_from(f, 4640);
  V from = track(now.nose - lerp(105, 158, e), lerp(3.4f, 4.4f, e), lerp(5.6f, 6.4f, e));
  V at = track(now.nose - lerp(210, 235, e), lerp(-2, 1, u), lerp(6, 10, u));
  camera(f, from, at, 60, .07f * sinf(f->t * 1.3f), 1.5f + u);
  travel(f, TRAIN_SPEED);
  f->punch = .25f;
  f->shadow_at = track(now.nose - 90, 0, 0);
  wave(f, now.start);
}

static void slope_after_slope(Frame *f) {
  float e = f->e, u = f->u;
  by_dawn(f, 1.1f);
  train_from(f, 4660);
  V from = track(now.nose + lerp(-34, 14, e), lerp(19, 13, e), lerp(-1.0f, 2.8f, e));
  V at = track(now.nose - lerp(26, 7, e), 0, lerp(5.5f, 3, e));
  camera(f, from, at, lerp(62, 56, u), lerp(.17f, -.10f, e), 1.3f);
  travel(f, TRAIN_SPEED);
  f->punch = .22f;
  f->shadow_at = track(now.nose - 40, 0, 0);
  wave(f, now.start);
}

static void drivers_view(Frame *f) {
  float u = f->u;
  by_dawn(f, 1.12f);
  train_from(f, 5300);
  now.train = 0; // we sit in it
  float z = now.nose, bend = track_x(z + 60) - 2 * track_x(z + 30) + track_x(z);
  camera(f, track(z + .6f, 0, 2.55f), track(z + 70, 0, 2.4f + 1.5f * (1 - u)), lerp(62, 78, u),
         bend * .05f, 1.1f);
  travel(f, TRAIN_SPEED);
  f->punch = .2f;
  f->shadow_at = track(z + 90, 0, 0);
  wave(f, now.start);
}

static void snow_gallery(Frame *f) {
  float u = f->u;
  by_dawn(f, 1.15f);
  train_from(f, 5651);
  now.windows_run = 1;
  V from = track(lerp(5770, 5800, u), lerp(58, 50, u), lerp(7, 12, u));
  V at =
      track(clamp(now.nose - lerp(60, 175, smooth(.1f, .8f, u)), 5600, 5860), -1, lerp(7, 20, u));
  camera(f, from, at, 58, lerp(-.06f, .05f, u), lerp(.4f, 2.2f, smooth(.35f, .6f, u)));
  f->shadow_at = track(5740, 0, 0);
  wave(f, now.start);
}

static void trestle_collapse(Frame *f) {
  float e = f->e, u = f->u;
  by_dawn(f, 1.2f);
  train_from(f, 6047);
  now.windows_run = now.collapse = 1;
  now.clear_trees = 95;
  V from = track(lerp(6270, 6400, e), lerp(112, 74, e), lerp(-26, 2, e));
  float tail = now.nose - TRAIN_LENGTH;
  V at = track(clamp(tail + lerp(95, -20, smooth(0, .6f, u)), 6120, 6390), 0, lerp(-16, -30, u));
  camera(f, from, at, lerp(60, 56, u), lerp(.08f, -.10f, u), .8f + .7f * u);
  f->punch = .2f;
  f->shadow_at = track(clamp(now.nose - 120, 6100, 6500), 0, -20);
  f->shadow_size = 260;
  f->all_cast = 1;
  wave(f, now.start);
}

static void from_the_gorge(Frame *f) {
  float u = f->u;
  by_dawn(f, 1.2f);
  train_from(f, 6515);
  now.windows_run = now.collapse = 1;
  now.clear_trees = 60;
  V from = track(6352, 92, 0);
  from.y = track_y(6352) + lerp(-26, 5, u);
  camera(f, from, track(lerp(6362, 6440, smooth(0, 1, u)), 0, lerp(-12, -8, u)), 70,
         lerp(-.10f, .16f, u), .6f + 1.6f * u);
  f->punch = .2f;
  f->shadow_at = track(6330, 0, -20);
  f->all_cast = 1;
  debris(f);
  wave(f, now.start);
}

static void into_the_tunnel(Frame *f) {
  float u = f->u, turn = smooth(.50f, .80f, u);
  by_dawn(f, 1.25f);
  train_from(f, 6731);
  now.windows_run = now.tunnel_mouth = 1;
  V from = track(lerp(6666, 6652, u), lerp(12, 16, u), lerp(10, 6.0f, u));
  V at = track(fminf(lerp(now.nose + 30, 6716, smooth(.05f, .35f, u)), 6716), 0, lerp(4, 5, u));
  at = mix(at, track(6612, -3, 24), turn * .62f); // up to the snow coming down
  camera(f, from, at, lerp(60, 64, u), lerp(-.07f, .06f, u), 1 + turn * 1.6f);
  f->punch = .2f;
  f->shadow_at = track(6640, 0, 0);
  wave(f, now.start - 110); // the snow has caught up
}

// ---- out into the morning -------------------------------------------------------
static void in_the_tunnel(Frame *f) { // round the nose, then ahead to the light
  const float cut = .48f;
  float u = f->u;
  by_gold(f, 2);
  f->inside = 1;
  f->shadows = 0;
  now.air = (Streaks){12, .5f, 4.6f, 2.2f, 5, {1, .82f, .20f}};
  if (u >= cut) {
    float z = lerp(7372, 7682, (u - cut) / .52f);
    camera(f, track(z, 0, 2.7f), track(z + 60, 0, 2.6f), lerp(84, 60, smooth(cut, 1, u)),
           .35f * (1 - smooth(cut, .75f, u)), 1.0f);
    travel(f, 80);
    return;
  }
  train_from(f, 6800);
  now.air.c = v3(1, .36f, .60f);
  float k = smooth(0, .42f, u);
  V from = track(now.nose + lerp(13, 5.5f, k), lerp(-2.4f, 2.6f, k), lerp(1.2f, 3.2f, k));
  camera(f, from, track(now.nose - 8, 0, 2.2f), 72, lerp(.22f, -.25f, u / cut), 1.2f);
  travel(f, 80);
}

static void burst_powder(Frame *f, float age) { // blown out of the tunnel ahead of the train
  for (int i = 0; i < 90; i++) {
    float a = rnd(i, 3, 194) * 6.28f, k = 1 - expf(-age * (1.6f + rnd(i, 1, 194)));
    V p = track(7704 + k * (8 + 30 * rnd(i, 4, 194)), cosf(a) * (4 + k * 17 * rnd(i, 5, 194)),
                2.5f + fabsf(sinf(a)) * (3 + k * 12) + k * 3);
    p.z = fminf(p.z, now.nose - 4);
    p.y = fmaxf(p.y, height(p.x, p.z) + 1);
    powder(f, p, (2 + 5 * rnd(i, 2, 194)) * (.4f + 1.1f * k), 1.1f * expf(-age / 1.1f), i + 1500,
           age * .6f);
  }
}

static void burst_into_sunrise(Frame *f) {
  float u = f->u;
  by_gold(f, 1.92f);
  train_from(f, 7702);
  now.windows_run = 1;
  float turn = smooth(7770, 7930, now.nose);
  V from = track(7812, lerp(12, 9, u), lerp(1.5f, 2.4f, u)), at;
  if (turn > 0) { // the camera swings round as the train goes by
    float a = turn * 2.95f;
    at = add(from, v3(-sinf(a) * 24, lerp(1.6f, 2.2f, turn), -cosf(a) * 24));
  } else
    at = mix(track(7706, 0, 5), track(fmaxf(now.nose - 6, 7706), 0, 3),
             smooth(7712, 7790, now.nose));
  camera(f, from, at, lerp(44, 64, turn), lerp(.05f, -.07f, turn),
         now.nose > 7640 && now.nose < 7930 ? 2.2f : .5f);
  f->shadow_at = track(7745, 0, 0);
  float age = f->t - .02f;
  if (age > 0)
    burst_powder(f, age);
  focus(f, age > 0 && age < .42f ? 1 - age * 2 : 0, v3(1, 1, .95f));
}

static void racing_the_sun(Frame *f) {
  float e = f->e, u = f->u;
  by_gold(f, 2);
  train_from(f, 8900);
  float z = now.nose - lerp(12, 66, e);
  V from = track(z, lerp(-15, -11, e), lerp(2.0f, 3.6f, e));
  camera(f, from, track(z + lerp(9, 5, u), 6, lerp(4.6f, 5.6f, u)), lerp(58, 62, u),
         lerp(-.05f, .04f, u), .4f);
  travel(f, TRAIN_SPEED);
  f->shadow_at = track(z, 0, 0);
}

static void open_valley(Frame *f) {
  float e = f->e, u = f->u;
  by_gold(f, 2);
  train_from(f, 9560);
  now.clear_rocks = 310;
  V from = v3(lerp(70, 215, e), lerp(12, 44, e), lerp(9660, 10120, u));
  V at = mix(track(now.nose - 60, 0, 8), add(track(now.nose - 100, 0, 0), v3(-300, 105, 60)), e);
  camera(f, from, at, lerp(50, 54, u), 0, .15f);
  f->shadow_at = track(now.nose - 90, 0, 0);
  f->shadow_size = 330;
}

static float slowing_camera(float t, float gone) { // z of a camera that stops following the train
  float z = 12700;
  int frames = (int)(t * 24);
  for (int i = 0; i < frames; i++)
    z += TRAIN_SPEED / 24 * (1 - .93f * smooth(.42f, .95f, i / 24.f / gone));
  return z;
}

static void gone_star(Frame *f, float t) { // where the train vanishes, t from just before it does
  f->flare.size = t < 0      ? 0
                  : t < .26f ? 1.10f * smooth(0, .26f, t)
                  : t < .42f ? lerp(1.10f, 1, smooth(.26f, .42f, t))
                             : 1 - smooth(.42f, 1.45f, t);
  f->flare.turn = -.55f + 1.25f * smooth(-.1f, 1.5f, t);
  f->flare.at = track(now.nose - TRAIN_LENGTH, 0, 3.4f);
  f->flare.core = v3(1, 1, .96f);
  f->flare.warm = v3(1, .95f, .66f);
}

static void gone(Frame *f) {
  const float end = 10.6f; // seconds until the train is gone
  float t = f->t, k = t / end;
  hour(f, 1.86f);
  f->sun = norm(v3(.27f, .105f, 1));
  // the train draws ahead without bound, but is followed only as far as this
  float l = -logf(1 - clamp(k, 0, .9985f));
  float ahead = 9 + 34 * l + 17 * l * l * l + .9f * powf(l, 4.4f);
  float z = slowing_camera(t, end);
  now.nose = z + ahead + TRAIN_LENGTH;
  now.train = t < end - .12f;
  V from = track(z, lerp(3.0f, .9f, smooth(0, .6f, k)), lerp(3.4f, 4.9f, smooth(.1f, .9f, k)));
  V at = track(z + 300, lerp(-2, 4, smooth(0, .7f, k)), lerp(3.0f, 17, smooth(0, .8f, k)));
  camera(f, from, at, lerp(62, 46, smooth(.1f, .95f, k)), lerp(.05f, 0, smooth(0, .4f, k)),
         .5f * (1 - smooth(.2f, .7f, k)));
  travel(f, TRAIN_SPEED * (1 - smooth(.42f, .80f, k)));
  f->shadow_at = track(z + 70, 0, 0);
  gone_star(f, t - (end - .42f));
}

// seconds, scene, name, hold, id
const Shot shots[25] = {
    {6, night_range, "Night, the range", 1, 0},
    {4.5f, low_pass, "Low pass", 1, 1},
    {5.5f, alongside, "Alongside", 1, 2},
    {2.25f, wheels, "Wheels", 2, 3},
    {6.5f, viaduct_at_first_grey, "Viaduct", 1, 4},
    {3.25f, nose_to_nose, "Nose to nose", 2, 5},
    {4, first_light, "First light", 1, 6},
    {4.5f, snow_sifts, "The ground shakes, snow sifts", 1, 20},
    {4.5f, track_ripples, "Track ripples", 2, 21},
    {1.5f, wheel_leaves_rail, "Wheel leaves the rail", 2, 22},
    {4, slab_lets_go, "The slab lets go", 2, 23},
    {6, avalanche_runs, "Avalanche runs", 2, 7},
    {5.5f, converging, "Converging", 2, 8},
    {6, looking_back, "Looking back", 2, 9},
    {5, slope_after_slope, "Slope after slope", 2, 10},
    {3.25f, drivers_view, "Driver's view", 2, 11},
    {3.666667f, snow_gallery, "Snow gallery", 2, 12},
    {4.333334f, trestle_collapse, "Trestle collapse", 2, 13},
    {2, from_the_gorge, "From the gorge", 2, 14},
    {3.583334f, into_the_tunnel, "Into the tunnel", 2, 15},
    {5.5f, in_the_tunnel, "Tunnel", 2, 16},
    {3.5f, burst_into_sunrise, "Burst into sunrise", 2, 17},
    {6, racing_the_sun, "Racing the sun", 1, 18},
    {5.5f, open_valley, "Open valley", 1, 19},
    {13, gone, "Gone", 1, 25},
};
