// shots.c: the eleven shots in the order of the film: where the camera is, the light, and what
// happens only there.
#include "story.h"

// ---- light and camera -----------------------------------------------------------
static V way(float azimuth) { return v3(sinf(azimuth), 0, cosf(azimuth)); } // 0 is +z, 1.57 +x
static V aside(V w) { return v3(w.z, 0, -w.x); }                            // to the right of it

static V light_from(float azimuth, float high) {
  return add(mul(way(azimuth), cosf(high)), v3(0, sinf(high), 0));
}

static void ring(Frame *f, int i, float size, V c) {
  f->sky.ring[i].size = size;
  f->sky.ring[i].amount = 1;
  f->sky.ring[i].c = c;
}

static void autumn_sun(Frame *f, V sun) { // a disc of bare paper with its steps of light
  f->sun = sun;
  f->sky.clouds = 1;
  ring(f, 0, .085f, v3(1, .97f, .74f));
  ring(f, 1, .15f, v3(1, .92f, .60f));
  ring(f, 2, .24f, v3(1, .85f, .55f));
  ring(f, 3, .36f, v3(1, .79f, .58f));
}

static void spring_sun(Frame *f, V sun) {
  autumn_sun(f, sun);
  ring(f, 0, .085f, v3(1, .98f, .84f));
  ring(f, 1, .15f, v3(1, .95f, .76f));
  ring(f, 2, .24f, v3(1, .90f, .74f));
  ring(f, 3, .34f, v3(1, .85f, .74f));
}

static void look(Frame *f, V from, V at, float degrees, float roll, float shake) {
  camera(f, from, at, degrees, roll, shake);
  now.eye = f->plan ? f->plan->mid : from; // the land is covered once for the whole shot
  lay_strokes(f->plan ? f->plan->cam[6].F : f->cam.F);
}

// For a camera that travels over bumps.
static float smooth_height(float x, float z, float r) {
  float sum = 0;
  for (int i = -2; i <= 2; i++)
    for (int k = -2; k <= 2; k++)
      sum += height(x + i * r * .5f, z + k * r * .5f);
  return sum / 25;
}

// ---- him ------------------------------------------------------------------------
static Squirrel him(V p, float heading) {
  return (Squirrel){.at = on_ground(p.x, p.z, 0), .heading = heading, .size = 1, .ground = height};
}

static void light_for_him(const Frame *f) { // far away: what we see of him is in the sun
  V to_us = norm(sub(f->cam.o, now.him));
  now.his_light = norm(add(add(to_us, mul(f->sun, .7f)), v3(0, .5f, 0)));
}

// From one key to the next: {time, value}. ALONG goes straight: runs start at once and stop dead.
// EASE starts and stops softly at every key.
typedef float Key[2];
static float keyed(float t, const Key *k, int n, int soft) {
  if (t <= k[0][0])
    return k[0][1];
  for (int i = 1; i < n; i++)
    if (t < k[i][0]) {
      float u = (t - k[i - 1][0]) / (k[i][0] - k[i - 1][0]);
      return lerp(k[i - 1][1], k[i][1], soft ? u * u * (3 - 2 * u) : u);
    }
  return k[n - 1][1];
}
#define KEYS_OF(...) (const Key[]){__VA_ARGS__}, COUNT(((const Key[]){__VA_ARGS__}))
#define ALONG(t, ...) keyed(t, KEYS_OF(__VA_ARGS__), 0)
#define EASE(t, ...) keyed(t, KEYS_OF(__VA_ARGS__), 1)

static float pop(float t) { // 0 to 1, too far, and back, in half a second
  float k = t / .6f;
  return k <= 0 ? 0 : k >= 1 ? 1 : 1 - (1 - k) * (1 - k) * cosf(k * 8);
}

static void puff(Frame *f, V p, float t, float size, int seed) { // dust where he lands
  if (t < 0 || t > .5f)
    return;
  for (int i = 0; i < 4; i++) {
    float a = 6.28f * rnd(seed, i, 750), k = t / .5f, out = size * (.5f + 1.3f * k);
    V q = add(p, v3(cosf(a) * out, size * (.15f + .7f * k * rnd(seed, i, 751)), sinf(a) * out));
    powder(f, q, size * (.32f + .55f * k), .9f * (1 - k), seed * 7 + i, k * 2);
  }
}

// ---- autumn ---------------------------------------------------------------------
static float dash(float t) { // where he is at the foot of the oak: short runs and dead stops
  return ALONG(t, {.9f, 34}, {1.5f, 17}, {2.4f, 17}, {2.9f, 1}, {4.1f, 1}, {4.9f, -26}, {5.7f, -26},
               {6.2f, -9});
}

static void one_tree(Frame *f) {
  float e = f->e, t = f->t;
  mood(f, AUTUMN, AUTUMN, 0);
  autumn_sun(f, light_from(1.18f, .30f));
  now.grass = 1.9f;
  now.grass_reach = 60;
  V from = v3(lerp(-150, -110, e), 0, lerp(-590, -470, e));
  from.y = smooth_height(from.x, from.z, 40) + lerp(3.6f, 11, e);
  look(f, from, v3(lerp(-190, -146, e), 96, 0), 50, 0, 0);
  now.leaves.middle = v3(-20, height(0, 0) + 66, -40);
  now.leaves.half = v3(95, 55, 80);
  now.leaves.wind = v3(-10, -8, -6);
  now.leaves.count = 70;
  now.leaves.size = 2.6f;
  float x = dash(t), last = dash(t - .05f);
  Squirrel s = him(v3(x, 0, -31), x < last ? -1.57f : 1.57f);
  s.size = 2.8f; // or nobody finds him
  now.him = s.at;
  light_for_him(f);
  squirrel(f, fabsf(x - last) > .01f ? squirrel_runs(s, fabsf(x - 34), 0) : squirrel_sits(s, t));
}

static void bonk(Frame *f) {
  const float bay = -.58f; // between two roots, on the sunny side
  float e = f->e, t = f->t;
  V out = v3(cosf(bay), 0, sinf(bay)), right = aside(mul(out, -1));
  float facing = atan2f(out.x, out.z); // the way out of the bay
  mood(f, AUTUMN, AUTUMN, 0);
  autumn_sun(f, light_from(facing - .70f, .412f)); // under the crown, and most of him is lit
  now.close = 1400;
  now.fallen = 1;
  now.bark = 2.7f;
  Squirrel s = him(add(mul(out, 20.7f), mul(right, 1.8f)), facing - .62f);
  // it waits until he has picked the acorn up, and then it wants to see his face
  float near = smooth(.52f, 1, f->u);
  V from = add(mul(out, lerp(35.4f, 29.2f, near)), mul(right, lerp(3.2f, 2.3f, e)));
  from.y = height(s.at.x, s.at.z) + lerp(2.1f, 2.7f, near);
  look(f, from, add(s.at, v3(0, lerp(1.95f, 2.35f, near), 0)), 29, 0, 0);
  f->shadow_at = mad(s.at, out, -6); // the roots behind him have fine shadows too
  f->shadow_size = 21;
  float his = ALONG(t, {0, SQ_HIT_STRIKES - .8f}, {.8f, SQ_HIT_STRIKES}, {4.2f, SQ_HIT_TAKES},
                    {5.2f, SQ_HIT_SNIFFS - .2f}, {6.5f, SQ_HIT_SNIFFS + 1.1f});
  squirrel(f, squirrel_hit(s, his));
}

#define BOUNDS 3.f // a second; on twos that is four drawings for each

static void off(Frame *f) {
  const float speed = BOUNDS * SQ_BOUND;
  float u = f->u, gone = speed * f->t;
  mood(f, AUTUMN, AUTUMN, 0);
  autumn_sun(f, sun_at(16));
  now.close = 1900;
  now.grass = .8f; // no blade may stand before his feet
  now.grass_reach = 45;
  V w = way(.775f), right = aside(w), start = v3(450, 0, -70), p = mad(start, w, gone);
  now.bare = start;
  now.bare_way = w;
  now.bare_r = 4.6f;
  V from = add(mad(p, w, lerp(2.6f, 3.2f, u)), mul(right, lerp(12.5f, 11, u)));
  from.y = smooth_height(from.x, from.z, 24) + 1.9f;
  V at = mad(p, w, lerp(-.5f, -1.1f, u)); // turns back a little to keep the oak in the picture
  at.y = smooth_height(p.x, p.z, 24) + 3.0f;
  look(f, from, at, 42, .015f * sinf(f->t * 5), .4f);
  f->velocity = mul(w, 46); // more than he runs: the grass has to rush
  f->shadow_at = p;
  f->shadow_size = 14;
  Squirrel s = him(p, .775f);
  s.rides = 1;
  s.holds = SQ_IN_MOUTH;
  squirrel(f, squirrel_runs(s, gone, .6f));
  for (int k = 0; k < 3; k++) { // a puff where he pushed off
    float landed = floorf(gone / SQ_BOUND - k + .15f) - .15f;
    V q = add(mad(start, w, landed * SQ_BOUND - 1), mul(right, -1.2f)); // not before his tail
    if (landed > 0)
      puff(f, on_ground(q.x, q.z, .5f), f->t - landed / BOUNDS, 1.1f, (int)landed + 40);
  }
}

static void a_good_place(Frame *f) {
  float e = f->e, t = f->t;
  mood(f, AUTUMN, AUTUMN, 0);
  autumn_sun(f, sun_at(16.2f));
  now.close = 1400;
  now.grass = 1.5f;
  now.grass_reach = 40;
  now.fallen = .25f;
  Place p = place(0);
  V spot = on_ground(p.x, p.z, 0), view = way(-.95f);
  now.bare = mad(spot, v3(f->sun.x, 0, f->sun.z), 5); // or thin shadows of grass cross the place
  now.bare_r = 9.5f;
  Squirrel s = him(mad(spot, way(.55f), -SQ_SPOT), .55f);
  V from = add(mad(spot, view, -lerp(13.4f, 10.8f, e)), mul(aside(view), lerp(-1.6f, -.3f, e)));
  from.y = height(from.x, from.z) + lerp(2.9f, 2.5f, e);
  V at = add(mad(spot, aside(view), lerp(-.9f, -.5f, e)), v3(0, lerp(2.55f, 1.9f, e), 0));
  look(f, from, at, 34, 0, 0);
  f->shadow_at = s.at;
  f->shadow_size = 24; // holds the grass on both sides too
  // the acorn falls slowly, or nobody sees it go into the ground
  float his = ALONG(t, {0, .30f}, {SQ_HIDE_DROPS - .33f, SQ_HIDE_DROPS - .03f},
                    {SQ_HIDE_DROPS + .27f, SQ_HIDE_DROPS + .27f}, {9, 9});
  squirrel(f, squirrel_hides(s, his));
  if (t > SQ_HIDE_LEAVES) // what he leaves behind
    dug_earth(f, spot, .61f, 0, 1, height);
}

// Where he is when `done` of his time is over: beside one place or on the way to the next.
static V on_his_round(float done, float *heading, float *metres) {
  float at = powf(clamp(done, 0, 1), 1 / HIDE_PACE) * (ACORNS - 1);
  int i = fminf(at, ACORNS - 2);
  Place a = place(i), b = place(i + 1);
  float k = clamp(at - i, 0, 1), slow = clamp(1 - i / 14.f, 0, 1);
  k = lerp(k, smooth(0, .5f, k), slow); // at first he still stops at each of them
  *heading = atan2f(b.x - a.x, b.z - a.z);
  *metres = (i + k) * 9;
  return v3(lerp(a.x, b.x, k) + 4, 0, lerp(a.z, b.z, k) - 2);
}

static void and_another(Frame *f) {
  const float busy = 5.7f; // seconds until the last one is in the ground
  float e = f->e, u = f->u, done = (f->t - .2f) / busy, heading, metres;
  mood(f, AUTUMN, DUSK, smooth(.45f, .97f, u));
  autumn_sun(f, sun_at(lerp(15, 17, smooth(0, 1, u))));
  f->sunline = lerp(-40, 27, smooth(.42f, .97f, u)); // the shade climbs the hill
  f->sunline_rough = 4;
  V from = v3(lerp(50, 70, e), lerp(112, 140, e), lerp(-404, -424, e));
  look(f, from, v3(-72, lerp(66, 74, e), -110), 50, 0, 0);
  f->shadow_at = v3(-90, height(-90, -150), -150);
  f->shadow_size = 190;
  now.mounds = clamp(done, 0, 1);
  now.mound_size = 2.6f;
  V p = on_his_round(done, &heading, &metres);
  Squirrel s = him(p, heading);
  s.size = lerp(2.6f, 3.3f, u);
  now.him = s.at;
  light_for_him(f);
  if (done >= 1) { // beside the last, in the last of the sun
    s.heading = -2.0f;
    squirrel(f, squirrel_sits(s, f->t));
    return;
  }
  squirrel(f, squirrel_runs(s, metres, 0));
  for (int k = 0; k < 6 && done > 0; k++) { // too fast to follow: he draws a line behind him
    float h, m, back = .011f / busy;
    V a = on_his_round(done - k * back, &h, &m), b = on_his_round(done - (k + 1) * back, &h, &m);
    line(f, on_ground(a.x, a.z, 2), on_ground(b.x, b.z, 2), 2.6f - .4f * k, f->ink[SQ_FUR][0],
         (Pen){.min = 3.4f - .45f * k});
  }
}

// ---- winter ---------------------------------------------------------------------
static void snow(Frame *f) {
  float e = f->e;
  mood(f, NIGHT, NIGHT, 0);
  f->sun = norm(v3(-.21f, .46f, .97f)); // the moon
  f->sky.stars = 1;
  f->sky.disc_size = .05f;
  f->sky.clouds = 0;
  ring(f, 0, .095f, v3(.50f, .49f, .90f));
  ring(f, 1, .155f, v3(.36f, .33f, .78f));
  now.snow = 1;
  now.leaf = 0;
  now.glow = 1;
  now.bark = 2;
  now.flakes = 700;
  V hole = oak_hole(), out = oak_hole_faces();
  V from = add(hole, add(mul(out, lerp(92, 11, e)), v3(lerp(-24, 1.3f, e), lerp(-12, .35f, e), 0)));
  look(f, from, add(hole, v3(0, lerp(15, -.25f, e), 0)), lerp(48, 34, e), 0, 0);
  f->shadow_at = hole;
  f->shadow_size = lerp(80, 30, e);
  for (int i = SQ_FUR; i < ONDA_INKS; i++) // in there he has his own colours, not the night's
    for (int t = 0; t < 3; t++)
      f->ink[i][t] = looks[AUTUMN].ink[i][t];
  now.his_light = norm(add(out, v3(.55f, .75f, 0)));
  Squirrel s = {.at = add(hole, add(mul(out, -2.7f), v3(.35f, -1.75f, 0))),
                .heading = atan2f(out.x, out.z) + 4, // we see his face over his tail
                .size = 1.7f};
  squirrel(f, squirrel_sleeps(s, f->t));
  // his last three, where his tail leaves a gap
  acorn(f, add(hole, add(mul(out, -1.5f), v3(-1.95f, -.30f, 0))), norm(v3(-.5f, .7f, -.5f)), 1.3f);
  acorn(f, add(hole, add(mul(out, -2.3f), v3(-1.66f, -.13f, 0))), norm(v3(.8f, .5f, -.3f)), 1.3f);
  acorn(f, add(hole, add(mul(out, -1.7f), v3(2.1f, -.35f, 0))), norm(v3(-.5f, .7f, -.5f)), 1.3f);
}

// ---- spring ---------------------------------------------------------------------
static void spring_morning(Frame *f, V sun, float patches) {
  mood(f, SPRING, SPRING, 0);
  spring_sun(f, sun);
  now.snow = patches;
  now.leaf = 0;
  now.buds = .5f;
}

#define SMALL 1.f // metres, a sprout: a third of him when he sits

static float bump(float t, float up, float down) { // 0, quickly up to 1, held, quickly down again
  return smooth(up, up + .2f, t) - smooth(down, down + .2f, t);
}

static Squirrel digs(Squirrel s, float t, float from, float to) { // and then looks into the hole
  s.dig = fmaxf(s.dig, bump(t, from - .1f, to));
  s.down = fmaxf(s.down, bump(t, to, to + .30f));
  s.nod = fmaxf(s.nod, .5f * bump(t, to, to + .30f));
  if (t > from && t < to + .8f) {
    s.scrapes = (fminf(t, to) - from) * 8;
    s.dirt = t - from;
    s.dirt_end = to - from;
  }
  return s;
}

static void where_was_it(Frame *f) {
  float t = f->t;
  spring_morning(f, light_from(-1.50f, .27f), .42f); // from behind us: he runs this way
  now.close = 1500;
  now.grass = 1.1f;
  now.grass_reach = 60;
  Place first = place(FIRST);
  V foot = on_ground(first.x, first.z, 0), view = way(.86f), right = aside(view);
  now.thaw = add(foot, mul(right, .5f));
  now.thaw_r = 2.1f;
  now.bare = foot;
  now.bare_r = 3;
  V from = add(mad(foot, view, -3.3f), mul(right, -1.15f));
  from.y = height(from.x, from.z) + 1.15f;
  look(f, from, add(from, add(mul(view, 10), v3(0, 1.55f, 0))), 46, 0, 0);
  // two holes, both empty: dig, look into it, two bounds, dig, look into it, give up
  const float leaves = 2.75f, lands = 3.4f, gives_up = 4.75f, right_way = 2.4f, left_way = -.70f;
  V one = add(mad(foot, view, 24), mul(right, 6)),
    two = add(mad(foot, view, 10), mul(right, -3.6f));
  V d = sub(two, one);
  float hops = ALONG(t, {leaves, 0}, {lands, 1}), away = atan2f(d.x, d.z);
  now.step[0] = mad(foot, right, -9); // he has been here already
  now.step[1] = add(mad(foot, view, 4), mul(right, -4.6f));
  now.step[2] = add(mad(foot, view, 13), mul(right, 1.5f));
  now.step[3] = one;
  now.steps = 4;
  f->shadow_at = mix(two, foot, .5f);
  f->shadow_size = 17;
  // the second time he digs to the left, with his back to what is coming
  float heading =
      t < leaves ? right_way : lerp(away, left_way, smooth(lands - .1f, lands + .15f, t));
  Squirrel s = squirrel_sits(him(mix(one, two, hops), heading), t);
  s.stand = bump(t, .15f, 1.15f);
  s.turn = ALONG(t, {.4f, 0}, {.5f, -.9f}, {.8f, -.9f}, {.9f, .9f}, {1.2f, .9f}, {1.3f, 0});
  s = digs(s, t, 1.4f, 2.25f);
  s = digs(s, t, lands + .15f, lands + .85f);
  if (hops > 0 && hops < 1) {
    s = squirrel_runs(s, 2 * hops * SQ_BOUND, .3f);
    s.run = smooth(0, .15f, hops) - smooth(.88f, 1, hops);
  }
  if (t > gives_up) {
    float his = ALONG(t, {gives_up, SQ_LOSS_SCRATCHES - .45f}, {6.25f, SQ_LOSS_SINKS - .15f},
                      {7.45f, SQ_LOSS_SINKS + 1.35f}, {9.25f, SQ_LOSS_SECONDS});
    s.left = 1; // the right one would scratch behind his head
    s = squirrel_gives_up(s, his);
    s.stand *= smooth(gives_up, gives_up + .3f, t);
    s.turn -= .9f * bump(t, gives_up + .1f, 6.2f); // or his arm hides his face
  }
  squirrel(f, s);
  V dug = mad(one, way(right_way), SQ_SPOT); // what he leaves behind
  float open = clamp((t - 1.4f) / .8f, 0, 1);
  dug_earth(f, on_ground(dug.x, dug.z, 0), open, open, 1.2f, height);
  dug = mad(two, way(left_way), SQ_SPOT);
  open = clamp((t - lands - .15f) / .7f, 0, 1);
  dug_earth(f, on_ground(dug.x, dug.z, 0), open, open, 1.2f, height);
  old_mound(f, foot, .8f, FIRST); // all the while it is under our nose
  sprout(f, mad(foot, v3(0, 1, 0), .08f), pop(t - 8.1f), SMALL, 1.9f, 0, FIRST);
}

static void one_leaf(Frame *f) {
  const float rise = .08f; // the crumbs it stands on
  float e = f->e, t = f->t;
  spring_morning(f, sun_at(8.2f), .42f);
  now.close = 1000;
  now.grass = 1.1f;
  now.grass_reach = 40;
  Place first = place(FIRST);
  V foot = on_ground(first.x, first.z, 0), view = way(1.27f), right = aside(view);
  now.thaw = foot;
  now.thaw_r = 2.6f;
  now.bare = foot;
  now.bare_r = 8;
  V from = add(mad(foot, view, -lerp(13, 12.6f, e)), mul(right, lerp(2.9f, 2.65f, e)));
  from.y = height(foot.x, foot.z) + lerp(1.9f, 1.6f, e);
  V at = add(mad(foot, right, lerp(2.9f, 2.65f, e)), v3(0, lerp(2.1f, 2.7f, e), 0));
  look(f, from, at, 28, 0, 0);
  f->shadow_at = add(foot, right);
  f->shadow_size = 12;
  float facing = atan2f(right.x, right.z); // he sits to the right of it with his back turned
  const float turns = SQ_FIND_NOTICES + .8f, turned = turns + .95f; // in one hop
  float his = SQ_FIND_NOTICES - .45f + 1.11f * t;
  float since = his - SQ_FIND_TOUCHES;
  // the leaf is where his nose will be when he stretches towards it and bows his head a little
  const float bow = .2f;
  Squirrel s = him(foot, facing), reaching = s;
  reaching.heading += 3.14159f;
  reaching.reach = 1;
  reaching.nod = bow;
  V nose = sub(squirrel_nose(reaching), s.at);
  float small = (nose.y - rise) / sprout_leaf(1, 0).y, leaf = sprout_leaf(small, 0).z;
  s.at = mad(foot, right, hypotf(nose.x, nose.z) + leaf);
  s.at.y = height(s.at.x, s.at.z);
  float hop = clamp((his - turns) / (turned - turns), 0, 1);
  s.at = mad(s.at, right, 2.3f * (1 - hop)); // the hop brings him to it
  s.at.y += 3.2f * hop * (1 - hop);
  float press = smooth(-.35f, 0, since) * .8f;
  if (since > .12f)
    press = .8f * expf(-(since - .12f) * 3.2f) * cosf((since - .12f) * 17);
  s = squirrel_finds(s, his);
  s.nod += bow * s.reach;
  squirrel(f, s);
  old_mound(f, foot, .8f, FIRST);
  sprout(f, mad(foot, v3(0, 1, 0), rise), 1, small, facing, press, FIRST);
}

#define JOY (2.4f * SQ_BOUND) // metres a second
#define STARES 2.03f
#define GOES_ON 3.1f

static float run_of_joy(float t) { // metres he has come: two bursts, and between them he stops dead
  return JOY * (fminf(t, STARES) + fmaxf(0, t - GOES_ON));
}

static void another(Frame *f) {
  float t = f->t, gone = run_of_joy(t), slow = 0;
  spring_morning(f, sun_at(8.6f), .2f);
  now.close = 1100;
  now.grass = .7f;
  now.grass_reach = 48;
  Place first = place(FIRST);
  V w = way(-1.40f), start = mad(v3(first.x, 0, first.z), w, 4), right = aside(w),
    p = mad(start, w, gone);
  for (int i = -4; i <= 4; i++) // the camera brakes and starts more softly than he does
    slow += run_of_joy(t + i * .10f) / 9;
  now.bare = start;
  now.bare_way = w;
  now.bare_r = 2.6f;
  V c = mad(start, w, slow), from = add(mad(c, w, 4.6f), mul(right, lerp(11.4f, 10, f->u)));
  from.y = smooth_height(from.x, from.z, 24) + .8f;
  V at = mad(c, w, 1.5f); // room before him
  at.y = smooth_height(c.x, c.z, 24) + 3.1f;
  look(f, from, at, 46, 0, .15f);
  f->shadow_at = p;
  f->shadow_size = 26;
  float still = smooth(STARES - .06f, STARES + .1f, t) - smooth(GOES_ON - .08f, GOES_ON + .06f, t);
  Squirrel s = squirrel_runs(squirrel_sits(him(p, -1.40f), t), gone, 1 - still);
  float bound = s.stride - floorf(s.stride);
  // leaps for joy
  s.at.y += 1.1f * (1 - still) * sinf(3.14159f * clamp((bound - .20f) / .40f, 0, 1));
  s.run = 1 - still;
  s.stand = .8f * still;
  s.turn = -.5f * still; // the one that shoots up is at his left
  s.nod = -.55f * smooth(STARES + .15f, STARES + .5f, t) * still;
  s.wide = still;
  s.ears = -still;
  squirrel(f, s);
  // each comes up as he gets there and shoots up when he has passed
  for (int i = 0; i < ACORNS; i++) {
    Place q = place(i);
    V d = sub(v3(q.x, 0, q.z), start);
    float ahead = dot(d, w), off = dot(d, right), here = ahead - 5.5f + 3 * q.luck;
    float when = here / JOY + (here > run_of_joy(STARES)) * (GOES_ON - STARES);
    if (i == SECOND)
      when = STARES - .25f;
    if (t < when || off > 9 || off < -95)
      continue;
    q.ink = q.luck > .72f ? INK_MINT : INK_GREEN;
    float shoots = when + .3f; // but none hides him while he stares
    if (off > -1 && fabsf(ahead - run_of_joy(STARES)) < 9)
      shoots = fmaxf(shoots, GOES_ON + .25f);
    sapling(f, &q, pop(t - when), .95f * smooth(shoots, shoots + 1, t), SMALL);
  }
}

// ---- years ----------------------------------------------------------------------
#define LAST_SUN -1.95f // from the left when he looks out over it all

static void years(Frame *f) {
  float u = f->u, a = lerp(-2.0f, -1.15f, f->e), down = smooth(.60f, 1, u);
  static const int season[] = {YEAR_SPRING, YEAR_SUMMER, YEAR_AUTUMN, YEAR_WINTER, YEAR_SPRING};
  float s = clamp(u * 1.08f, 0, .9999f) * 4;
  int i = s;
  mood(f, season[i], season[i + 1], smooth(.35f, 1, s - i));
  // The sun goes round without setting, so the shadows turn like the hands of a clock and it never
  // gets dark. The more trees there are the slower it goes, or their shadows flicker over the
  // ground, and it comes to rest where the last shot needs it.
  float turns = 1.7f * (1 - u) * (1 - u), azimuth = LAST_SUN - 6.28318f * turns;
  spring_sun(f, light_from(azimuth, .30f + .12f * cosf(azimuth)));
  now.year = 1.2f + 44 * powf(u, 1.25f);
  V from = v3(cosf(a) * 900, lerp(400, 330, down), sinf(a) * 900);
  look(f, from, v3(0, lerp(60, 150, down), 0), 44, 0, 0);
  f->shadow_size = 300;
}

static void his_forest(Frame *f) {
  const float drops = SQ_DROP_FALLS - .4f; // when he opens his paws
  float t = f->t, since = t - drops;
  // rises, and then drifts on a little: a picture that stops dead looks frozen
  float e = .9f * smooth(1.1f, 10 - drops, since) + .1f * clamp((since - 1.1f) / 7, 0, 1);
  mood(f, WONDER, WONDER, 0);
  autumn_sun(f, light_from(LAST_SUN, .15f));
  now.year = 60;
  now.still_forest = now.misty = now.his_branch = 1;
  now.bark = 2;
  V seat = oak_seat();
  Squirrel s = {.at = seat, .heading = LOOKOUT, .size = 1, .ground = oak_seat_height};
  // close by and a little lower than he sits: there is only he, his acorn and the sky. When it has
  // fallen the camera rises and draws back, until all the land lies open
  float a = lerp(.36f, .17f, e),
        far = lerp(8.2f, 15.5f, e) - .5f * smooth(0, drops + 2, t) * (1 - e);
  V view = way(a), right = aside(view);
  V from = add(mad(seat, view, -far), v3(0, lerp(-1.5f, 2.7f, e), 0));
  look(f, from, add(mad(seat, right, -lerp(.9f, 3.5f, e)), v3(0, lerp(.9f, .1f, e), 0)), 48, 0, 0);
  f->shadow_at = seat;
  f->shadow_size = 22;
  V land = mad(seat, way(s.heading), 1.6f);
  s = squirrel_lets_go(s, SQ_DROP_FALLS + since);
  if (since > 0)
    s.acorn_at.y += 2.5f * since * since; // at half the speed, so that one can follow it down
  if (since > 2.3f)                       // it has long been under the leaves
    s.holds = SQ_NOTHING;
  squirrel(f, s);
  // where it fell the birds go up
  startled_birds(f, add(land, v3(0, -13, 0)), way(.05f), since - 1.9f, 11, 1.7f);
}

const Shot shots[N_SHOTS] = {
    {7, one_tree, "One tree"},
    {6.5f, bonk, "Bonk"},
    {4, off, "Off", 2},
    {6, a_good_place, "A good place", 2},
    {7, and_another, "And another"},
    {5.5f, snow, "Snow"},
    {9.25f, where_was_it, "Where was it?"},
    {6.5f, one_leaf, "One leaf"},
    {5.5f, another, "Another. And another"},
    {9, years, "Years"},
    {12, his_forest, "His wonderous forest"},
};
