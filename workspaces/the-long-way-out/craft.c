// craft.c: see craft.h. Heights are metres over the foot of the rocket, as in rocket.c.
#include "story.h"
#include "craft.h"
#include "fire.h"

#define UNDER_PROBE 41.2f // where the probe stands on the truss
#define DOME 39.3f        // top of the Centaur

static float since(float T) { return fly.T - T; }

static V round_axis(float r, float y, float degrees) {
  return v3(r * cosf(DEG(degrees)), y, r * sinf(DEG(degrees)));
}

// A ring of bars between two hoops. They leave the sides open where the folded arms hang.
static void truss(Frame *f, Body body, const Stance *a, float r0, float y0, float r1, float y1) {
  for (int side = 0; side < 2; side++)
    for (int i = 0; i < 4; i++)
      body_bar(f, body, FLAT_WHITE, a,
               round_axis(r0, y0, 180 * side + 90 + 46 * ((i + 1) / 2 - 1)),
               round_axis(r1, y1, 180 * side + (i < 2 ? 62 : 118)), .045f);
}

// ---- the Centaur -------------------------------------------------------------------
#define BELLS .68f // from the axis to its two nozzles

static Stance centaur_pose(void) {
  float t = fmaxf(since(T_CENTAUR), 0);
  Stance a = loose_foot(T_CENTAUR);
  a.o = add(a.o, add(mul(a.y, -left_behind(T_CENTAUR, .8f, 0)), mul(a.x, .10f * t)));
  return leaning(a, v3(0, 36, 0), v3(.5f, 0, .8f), .5f, .012f * t * t);
}

static void centaur(Frame *f) {
  static const Ring
      skin_of[] = {{33.3f, R1, 0}, {38.4f, R1, 0}},
      top[] = {{38.4f, R1, 0}, {38.7f, 1.38f, 0}, {39, 1.02f, 0}, {39.2f, .6f, 0},
               {DOME, 0, 0}},
      under[] = {{32.7f, 0, 0}, {32.8f, .95f, 0}, {33, 1.36f, 0}, {33.3f, R1, 0}},
      bell[] = {{CENTAUR_LIP, .56f, 0}, {31.9f, .47f, 0}, {32.35f, .30f, 0},
                {CENTAUR_THROAT, .15f, 0}, {32.9f, .15f, 0}},
      hollow[] = {{CENTAUR_THROAT, 0, 0}, {CENTAUR_THROAT, .13f, 0}, {32.35f, .27f, 0},
                  {31.9f, .44f, 0}, {CENTAUR_LIP + .02f, .53f, 0}};
  const Stance *a = body_at(CENTAUR);
  ROUND_BODY(f, CENTAUR, CENTAUR_SKIN, a, skin_of);
  ROUND_BODY(f, CENTAUR, CENTAUR_TOP, a, top);
  ROUND_BODY(f, CENTAUR, UNDERSIDE, a, under);
  for (int s = -1; s <= 1; s += 2) {
    Stance b = *a;
    b.o = mad(a->o, a->x, s * BELLS);
    turned_body(f, CENTAUR, BELL, &b, bell, COUNT(bell), 24, 0, TURN, 0);
    turned_body(f, CENTAUR, BELL_INSIDE, &b, hollow, COUNT(hollow), 24, 0, TURN, 0);
  }
  cable_tunnel(f, CENTAUR, DEG(70), 33.4f, 38.3f);
  for (int i = 0; i < 4; i++) { // the boxes that steer it
    Stance b = *a;
    float c = cosf(DEG(45 + 90 * i)), s = sinf(DEG(45 + 90 * i));
    b.x = along_stance(a, v3(c, 0, s));
    b.z = along_stance(a, v3(-s, 0, c));
    body_block(f, CENTAUR, i % 2 ? FLAT_STEEL : FLAT_GOLD, &b, v3(1.08f, 39.02f, 0),
               v3(.20f, .16f, .28f));
  }
  static const Ring hoop[] = {{PARTING - .10f, .74f, 0}, {PARTING - .10f, .86f, 0},
                              {PARTING, .86f, 0}, {PARTING, .74f, 0}, {PARTING - .10f, .74f, 0}};
  ROUND_BODY(f, CENTAUR, UNDERSIDE, a, hoop);
  for (int i = 0; i < 12; i++) // what carries the truss
    body_bar(f, CENTAUR, FLAT_STEEL, a, round_axis(1.25f, 38.8f, 15 + 30 * i),
             round_axis(.80f, PARTING - .05f, 15 + 30 * i), .04f);
}

static void centaur_parts(Frame *f) { // the small charges that cut it off
  Stance a = loose_foot(T_CENTAUR);
  fire_burst(f, &(Burst){.at = a, .y = PARTING, .r = .80f, .start = T_CENTAUR, .size = .34f,
                         .wind = 3, .spread = 9, .jets = 34, .seed = 160, .kind = GOLDEN_FIRE});
  sparks(f, &(Thrown){.at = a, .y = PARTING, .r = .86f, .t = since(T_CENTAUR), .life = .8f,
                      .speed = 17, .pull = .8f, .size = .12f, .count = 34, .seed = 42});
}

static void centaur_fire(Frame *f) {
  float lit = since(T_CENTAUR_LIT), out = since(T_SILENCE);
  if (lit <= 0 || out >= 1.5f)
    return;
  float swell = smooth(0, .5f, lit);
  // it lights while the second stage is still close
  fire_burst(f, &(Burst){.at = *body_at(SECOND), .y = 33.3f, .r = R1, .start = T_CENTAUR_LIT,
                         .size = .55f, .wind = 44, .jets = 44, .seed = 200, .kind = WHITE_BURST});
  for (int s = -1; s <= 1; s += 2) {
    Stance a[PAST];
    nozzle_past(a, v3(s * BELLS, CENTAUR_LIP, 0));
    clear_flame(f, &(Clear_flame){
        .at = a, .mouth = .53f, .far = 22, .open = .32f, .lit = T_CENTAUR_LIT, .out = T_SILENCE,
        .colour = {{.86f, .84f, 1}, {.66f, .62f, 1}, {.50f, .44f, .98f}},
        .solid = .27f * swell, .petals = 14, .seed = 20 + s});
    solid_flame(f, &(Solid_flame){.at = a, .mouth = .40f, .far = 2.6f * swell, .wide = .42f,
                                  .strokes = 8, .lit = T_CENTAUR_LIT, .out = T_SILENCE,
                                  .kind = WHITE_BURST, .seed = 25 + s});
    gas(f, &(Gas){.at = a, .mouth = .53f, .open = .8f, .reach = 90, .speed = 100, .wide = .26f,
                  .solid = .6f, .lit = T_CENTAUR_LIT, .out = T_SILENCE, .hot = {1, .98f, .94f},
                  .warm = {.96f, .93f, 1}, .cool = {.66f, .60f, 1}, .rate = 70, .seed = 7 + s});
  }
}

// ---- the probe's own motor ---------------------------------------------------------
static Stance motor_pose(void) {
  // seconds that it falls straight back, until its upper ring is out from between the folded arms;
  // and until it then drifts aside and leans at its full speed
  const float straight = .4f, slow = .4f;
  float t = fmaxf(since(T_FREE) - straight, 0), aside = 1.6f * (t - slow * (1 - expf(-t / slow)));
  Stance a = loose_foot(T_FREE);
  a.o = add(a.o, add(mul(a.y, -left_behind(T_FREE, 2.2f, 0)), mul(a.x, aside)));
  return leaning(a, v3(0, 40.4f, 0), v3(-.7f, 0, 1), .4f, .24f * t * t / (t + slow));
}

static void motor(Frame *f) {
  static const Ring
      shell[] = {{39.98f, .12f, 0}, {40.05f, .30f, 0}, {40.25f, .45f, 0}, {40.5f, .50f, 0},
                 {40.75f, .45f, 0}, {40.95f, .30f, 0}, {41.02f, 0, 0}},
      bell[] = {{PARTING, .27f, 0}, {39.7f, .23f, 0}, {MOTOR_THROAT, .14f, 0}, {40.05f, .10f, 0}},
      hollow[] = {{MOTOR_THROAT, 0, 0}, {MOTOR_THROAT, .12f, 0}, {39.7f, .20f, 0},
                  {PARTING + .01f, .24f, 0}},
      above[] = {{UNDER_PROBE - .14f, .51f, 0}, {UNDER_PROBE - .14f, .62f, 0},
                 {UNDER_PROBE, .62f, 0}, {UNDER_PROBE, .51f, 0}, {UNDER_PROBE - .14f, .51f, 0}},
      below[] = {{PARTING, .74f, 0}, {PARTING, .86f, 0}, {PARTING + .10f, .86f, 0},
                 {PARTING + .10f, .74f, 0}, {PARTING, .74f, 0}};
  const Stance *a = body_at(MOTOR);
  ROUND_BODY(f, MOTOR, MOTOR_CASE, a, shell);
  ROUND_BODY(f, MOTOR, BELL, a, bell);
  ROUND_BODY(f, MOTOR, BELL_INSIDE, a, hollow);
  ROUND_BODY(f, MOTOR, UNDERSIDE, a, above);
  ROUND_BODY(f, MOTOR, UNDERSIDE, a, below);
  truss(f, MOTOR, a, .80f, PARTING + .05f, .56f, UNDER_PROBE - .07f);
  for (int i = 0; i < 4; i++) // what the motor hangs in
    body_bar(f, MOTOR, FLAT_STEEL, a, round_axis(.48f, 40.5f, 45 + 90 * i),
             round_axis(.56f, UNDER_PROBE - .1f, 45 + 90 * i), .035f);
}

static void motor_fire(Frame *f) {
  float lit = since(T_KICK), out = since(T_BURNT);
  Stance a = *body_at(MOTOR), nozzle[PAST];
  a.o = on_stance(&a, v3(0, PARTING, 0));
  nozzle_past(nozzle, v3(0, PARTING, 0));
  if (lit > 0 && out < 1.5f) {
    float burning = smooth(-.03f, .22f, lit) * lerp(1, .6f, smooth(-.5f, .1f, out));
    float gap = PARTING - DOME + left_behind(T_CENTAUR, .8f, 0); // to the top of the Centaur
    solid_flame(f, &(Solid_flame){.at = nozzle, .mouth = .23f, .wide = .20f + .45f * burning,
                                  .far = fminf(.3f + 9 * burning, gap + 1), .deck = gap,
                                  .strokes = 12, .lit = T_KICK, .out = T_BURNT,
                                  .kind = GOLDEN_FIRE, .seed = 31});
  }
  for (int i = 0; i < 9; i++) { // it coughs three times more, each time less
    int cough = i / 3;
    float start = T_BURNT + .16f + .24f * cough + .04f * rnd(i, 1, 366), less = 1 - .25f * cough;
    V push = v3(3 * (rnd(i, 2, 366) - .5f), -8 * less, 3 * (rnd(i, 3, 366) - .5f));
    fire_jet(f, &(Jet){.at = a, .from = {0, 0, 0}, .push = push, .swing = 1, .start = start,
                       .stop = start + .10f, .life = .34f * less, .heat = .9f,
                       .wide = .13f * less, .fine = 24, .wind = 4, .brake = 3, .stir = 1.6f,
                       .eddy = 1, .rags = 16, .kind = GOLDEN_FIRE, .seed = 100 + i});
  }
}

// ---- the probe ---------------------------------------------------------------------
// An arm starts slowly, arrives, swings a little past its place and comes to rest in it, at 1, as
// probe_at() has it. past: how far it swings beyond.
static float swing(float weight, float past) {
  const float over_for = .375f, back_for = .345f, there = T_ARMS_OUT - over_for - back_for;
  float q = clamp(since(T_ARMS) / (there - T_ARMS), 0, 1);
  float over = clamp(since(there) / over_for, 0, 1);
  float back = clamp(since(there + over_for) / back_for, 0, 1);
  return powf(q, weight) * (1 + .75f * weight * (1 - q)) +
         past * (sinf(TURN / 2 * over) - .25f * sinf(TURN / 2 * back));
}

static float shoot(void) { // off quickly, then slower and slower
  float q = clamp(since(T_MAST) / (T_MAST_OUT - T_MAST), 0, 1);
  return (1 - powf(1 - q, 2.4f)) * smooth(-.07f, .07f, q);
}

static void unfolding_probe(Frame *f) {
  Probe p = probe_at(v3(0, 0, 0), fly.Y, fly.X);
  p.power = swing(2.2f, .040f);
  p.science = swing(1.9f, .015f);
  p.mast = p.whips = shoot();
  probe(f, &p);
}

// ---- the scene ---------------------------------------------------------------------
void craft_scene(Frame *f) {
  if (since(T_NOSE) < 0)
    return; // the closed nose hides it
  if (fly.T < T_MAST_OUT) // from then on see machine.c
    unfolding_probe(f);
  if (since(T_LOST) > 0)
    return;
  put_body(MOTOR, motor_pose());
  motor(f);
  motor_fire(f);
  put_body(CENTAUR, centaur_pose());
  centaur(f);
  centaur_fire(f);
  centaur_parts(f);
}
