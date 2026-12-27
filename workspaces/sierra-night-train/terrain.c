// terrain.c: the line, the mountains it runs through, and what grows and lies on them.
#include "story.h"

// ---- the track ------------------------------------------------------------------
float track_x(float z) {
  return 105 * sinf((z - 2500) / 330) * smooth(2600, 3300, z) * (1 - smooth(5900, 6500, z)) +
         90 * sinf((z - 7700) / 520) * smooth(7900, 8700, z) * (1 - smooth(11200, 12300, z));
}

float track_y(float z) { return 8 + 132 * smooth(2700, 4000, z) - 124 * smooth(7780, 9500, z); }

V track(float z, float side, float up) {
  if (now.shake > 0) {
    side += now.shake *
            (.62f * sinf(z * .105f - now.shake_t * 11) + .30f * sinf(z * .31f + now.shake_t * 17));
    up += now.shake * (.34f * fabsf(sinf(z * .083f - now.shake_t * 8.5f)) - .05f);
  }
  return path_at(z, side, up);
}

// ---- the mountains --------------------------------------------------------------
static float mountain_foot(float z) { // x where the range begins to rise
  float beside_track = smooth(2750, 3400, z) * (1 - smooth(7750, 8300, z));
  return -520 + lerp(0, track_x(z) + 700, beside_track) +
         260 * smooth(6550, 6800, z) * (1 - smooth(7600, 7760, z));
}

static float ridges(float x, float z) {
  float size = 1, fine = 1, sum = 0, weight = 1, total = 0;
  for (int i = 0; i < 5; i++) {
    float n = 1 - fabsf(2 * noise(x * fine + i * 17.3f, z * fine - i * 9.1f, 300 + i) - 1);
    n *= n;
    sum += size * n * weight;
    total += size;
    weight = clamp(n * 1.6f, 0, 1); // detail grows on ridges, not in valleys
    size *= .52f;
    fine *= 2.07f;
  }
  return sum / total;
}

static float peak(float x, float z, float px, float pz, float wx, float wz) {
  float a = (z - pz) / wz, b = (x - px) / wx;
  return expf(-1.9f * sqrtf(a * a + b * b));
}

static float gorge_middle(float x, int second) {
  float z = second ? (TRESTLE_FROM + TRESTLE_TO) / 2 : (VIADUCT_FROM + VIADUCT_TO) / 2;
  return z + 70 * sinf(x / 210 + second) * smooth(60, 400, fabsf(x - 60));
}

static float bowl_middle(float x) { return BOWL_Z + 22 * sinf(x / 170); }

static float in_bowl(float x, float z) { // 0 outside, 1 well inside
  if (x < -1440 || x > -260 || z < 4650 || z > 5370)
    return 0;
  float half = lerp(150, 230, clamp((x + 1400) / 1100, 0, 1));
  return (1 - smooth(half, half + 95, fabsf(z - bowl_middle(x)))) * smooth(-1425, -1385, x) *
         (1 - smooth(-420, -270, x));
}

static float bowl_height(float x, float z) {
  float d = z - bowl_middle(x);
  float h = x < -900 ? 510 + .90f * (-900 - x) : 180 + .471f * (-200 - x);
  h += 18 * smooth(-1020, -900, x) * (1 - smooth(-900, -760, x));
  return h + .0011f * d * d + 9 * (noise(x / 85, z / 85, 95) - .5f) +
         3 * (noise(x / 26, z / 26, 96) - .5f);
}

// How much the ground gives way under a bridge, 0..1.
static float under_bridge(float z) {
  float a = 0;
  if (z > VIADUCT_FROM - 20 && z < VIADUCT_TO + 20)
    a = smooth(VIADUCT_FROM - 14, VIADUCT_FROM + 2, z) *
        (1 - smooth(VIADUCT_TO - 2, VIADUCT_TO + 14, z));
  if (z > TRESTLE_FROM - 20 && z < TRESTLE_TO + 20)
    a = smooth(TRESTLE_FROM - 14, TRESTLE_FROM + 2, z) *
        (1 - smooth(TRESTLE_TO - 2, TRESTLE_TO + 14, z));
  return a;
}

// The ground near the track: a bed for the rails, cuttings, and the hill over the tunnel.
static float shape_for_track(float h, float z, float dx) {
  float off = fabsf(dx), rail = track_y(z);
  int in_tunnel = z > TUNNEL_FROM + 7 && z < TUNNEL_TO - 7;
  float mouth = z < TUNNEL_FROM + 200 ? smooth(TUNNEL_FROM - 80, TUNNEL_FROM, z)
                                      : 1 - smooth(TUNNEL_TO, TUNNEL_TO + 80, z);
  float bed = (1 - smooth(6.5f, lerp(dx < 0 ? 34 : 62, 18, mouth), off)) * (1 - under_bridge(z));
  if (in_tunnel)
    bed = 0;
  h = lerp(h, rail - .55f, bed);
  if (z > 3515 && z < 3612 && off < 30) { // the rock the line cuts through at CUT_MOUTH
    float near = 1 - smooth(11, 28, off);
    if (z < 3553)
      h = lerp(h, fminf(h, rail + 13.8f + (3553 - z) * 1.0f), near);
    else
      h = lerp(h, fminf(h, rail - 2.6f), near * (1 - smooth(3580, 3612, z)));
  }
  if (in_tunnel && off < 26) {
    float in = fminf(z - TUNNEL_FROM - 7, TUNNEL_TO - 7 - z);
    h = fmaxf(h, rail + 13.6f + fminf(in * .5f, 34) - fmaxf(0, off - 15) * .9f);
  }
  return h;
}

float height(float x, float z) {
  float up = mountain_foot(z) - x; // metres into the range
  float h = 5 * noise(x / 160, z / 160, 50) + 2.2f * noise(x / 38, z / 38, 51) +
            18 * smooth(300, 2500, x) * noise(x / 600, z / 600, 52);
  if (up > 0) {
    float wx = x + 90 * (noise(x / 330, z / 330, 53) - .5f),
          wz = z + 140 * (noise(x / 410 + 5, z / 410, 54) - .5f);
    float crest = 880 + 480 * noise(z / 1300, 1, 55);
    crest += 1050 * peak(x, z, -2500, 2700, 1000, 900);
    crest += 900 * peak(x, z, -1650, 5050, 800, 620);
    float rise = smooth(120, 2500, up);
    h += 126 * smooth(0, 185, up) * (.82f + .36f * noise(x / 90, z / 90, 56)) +
         crest * powf(rise, .92f) * (.22f + 1.25f * ridges(wx / 1150, wz / 560 + 3.1f));
  }
  float bowl = in_bowl(x, z);
  if (bowl > 0)
    h = lerp(h, bowl_height(x, z), bowl);
  for (int k = 0; k < 2; k++) {
    float q = fabsf(z - gorge_middle(x, k)) / (k ? 205 : 315);
    float floor = 2 + fmaxf(0, (up - 190) * .42f);
    if (q < 1 && floor < h)
      h = lerp(h, floor, 1 - smooth(.05f, 1, q));
  }
  float dx = x - track_x(z);
  if (fabsf(dx) < 80)
    h = shape_for_track(h, z, dx);
  if (up > 500) // crags
    h += smooth(500, 1200, up) * (34 * (1 - fabsf(2 * noise(x / 70, z / 70, 91) - 1)) - 12);
  return h;
}

// A mean of the ground around that leans strongly to the highest points.
float above(float x, float z, float step, float clear) {
  double sum = 0;
  int n = 0;
  for (int i = -4; i <= 4; i++)
    for (int k = -4; k <= 4; k++, n++)
      sum += pow(fmaxf(1, height(x + i * step, z + k * step)) / 1000., 10);
  return 1000 * pow(sum / n, .1) + clear;
}

int hole(V a, V b, V c, V d, float cell) { // the ground stays out of the tunnel mouths
  float rail = track_y(a.z);
  int at_mouth = (a.z > TUNNEL_FROM - 10 - cell && a.z < TUNNEL_FROM + 8) ||
                 (a.z > TUNNEL_TO - 9 - cell && a.z < TUNNEL_TO + 10) ||
                 (a.z > 3553 - cell && a.z < 3555);
  if (!at_mouth || fabsf(a.x + cell / 2 - track_x(a.z)) >= 8 + cell / 2)
    return 0;
  float high = fmaxf(fmaxf(a.y, b.y), fmaxf(c.y, d.y)),
        low = fminf(fminf(a.y, b.y), fminf(c.y, d.y));
  return high > rail + .6f && low < rail + 9.5f;
}

void tunnel_brow(Frame *f) { // snow and rock hanging over the tunnel's first mouth
  static const float out[5] = {2, 5, 8, 12, 17};
  float least = track_y(TUNNEL_FROM) + 8;
  Part part = {GROUND, GRAIN_Y, 1};
  for (int i = -9; i < 9; i++) {
    float xa = track_x(TUNNEL_FROM) + i * 1.6f, xb = xa + 1.6f;
    for (int k = 0; k < 4; k++) {
      float za = TUNNEL_FROM + out[k], zb = TUNNEL_FROM + out[k + 1];
      V a = v3(xa, fmaxf(least, height(xa, za)), za), b = v3(xb, fmaxf(least, height(xb, za)), za),
        c = v3(xa, fmaxf(least, height(xa, zb)), zb), d = v3(xb, fmaxf(least, height(xb, zb)), zb);
      V size = v3(stroke_size(f, a), 0, 0), n = ground_normal(xa, za, 4);
      if (!k) {
        V front = norm(v3(0, .25f, -1)), a0 = v3(xa, least - 1, za), b0 = v3(xb, least - 1, za);
        tri(f, a0, b0, b, front, front, front, size, size, size, part);
        tri(f, a0, b, a, front, front, front, size, size, size, part);
      }
      tri(f, a, b, d, n, n, n, size, size, size, part);
      tri(f, a, d, c, n, n, n, size, size, size, part);
    }
  }
}

// ---- what covers the ground -----------------------------------------------------
int kind(V p, V n) {
  if (fabsf(p.x - track_x(p.z)) < 3.6f && fabsf(p.y - track_y(p.z)) < 1.6f)
    return INK_BALLAST;
  float up = mountain_foot(p.z) - p.x;
  for (int k = 0; k < 2; k++)
    if (fabsf(p.z - gorge_middle(p.x, k)) < (k ? 11 : 16) && p.y < 12 + fmaxf(0, (up - 190) * .45f))
      return INK_RIVER;
  float patch = noise(p.x / 85, p.z / 85, 58) - .5f + .6f * (noise(p.x / 24, p.z / 24, 59) - .5f);
  if (in_bowl(p.x, p.z) > .45f + .3f * (noise(p.x / 18, p.z / 18, 97) - .5f))
    return INK_SNOW;
  if (up < 30 && p.y < 42)
    return noise(p.x / 58, p.z / 90, 57) > .42f ? INK_SAGE : INK_SCRUB;
  float snow =
      (p.y - 330) / 420 + (n.y - .70f) * 2.6f + patch * .9f + (p.z > 4100 && p.z < 7000 ? .55f : 0);
  if (snow > 0 && n.y > .36f)
    return INK_SNOW;
  if (p.y < 330 && n.y > .72f && patch > -.05f)
    return INK_SCRUB;
  return INK_ROCK;
}

const Lie lies[N_INKS] = {
    [INK_SAGE] = {.tuft = 1, .length = 1.7f},
    [INK_SCRUB] = {.tuft = 1, .length = 1.7f},
    [INK_RIVER] = {.along = {1, 0, .2f}, .length = 4},
    [INK_BALLAST] = {.plain = 1},
};

static V under_the_snow(const Frame *f, const Spot *s) { // where the avalanche has gone over
  V p = s->p;
  int t = s->nl > .30f ? 0 : s->nl > -.05f ? 1 : 2;
  V c = f->ink[INK_SNOW][t];
  float g = noise(p.x / 9, p.z / 6, 107) * .6f + noise(p.x / 3.5f, p.z / 3, 108) * .4f;
  return g > .56f ? mix(c, f->ink[INK_SNOW][t < 2 ? t + 1 : 2], .6f) : c;
}

static V paint_rock_face(const Frame *f, const Spot *s) {
  V p = s->p, c = f->ink[INK_ROCK][s->tone], snow = f->ink[INK_SNOW][s->tone],
    darker = f->ink[INK_ROCK][s->tone < 2 ? s->tone + 1 : 2];
  if (noise(p.y / 26 + p.x / 90, p.z / 60, 68) > .66f)
    c = mix(c, darker, .55f);
  if (s->dist < 650) {
    float g = noise(p.x / 11 + p.y / 19, p.z / 11 - p.y / 23, 98);
    if (g > .64f)
      c = mix(c, darker, .8f);
    else if (g < .27f && p.z > 4000 && s->n.y > .45f)
      c = snow;
    else if (g < .36f)
      c = mul(c, 1.10f);
  }
  if (s->dist < 170 && p.z > TUNNEL_FROM - 120 && p.z < TUNNEL_TO + 120) {
    float g = noise(p.x / 4.2f + p.y / 7, p.z / 4.2f - p.y / 6, 103);
    if (g > .62f)
      c = mix(c, f->ink[INK_ROCK][2], .55f);
    else if (g < .30f)
      c = snow;
  }
  return c;
}

V paint_ground(const Frame *f, Spot *s) {
  V p = s->p;
  int k = kind(p, s->n), t = s->tone;
  s->plain = snow_passed(p.x, p.z);
  if (s->plain && k != INK_RIVER)
    return under_the_snow(f, s);
  if (k == INK_ROCK)
    return paint_rock_face(f, s);
  V c = f->ink[k][t];
  if (k == INK_SNOW) {
    if (t == 2 && s->dist < 260 && noise(p.x / 19, p.z / 6 + p.x / 30, 104) > .60f)
      c = mix(c, f->ink[INK_SNOW][1], .35f);
    if (s->dist < 420 && noise(p.x / 7 + p.y / 3, p.z / 26, 99) > .70f)
      c = mix(c, f->ink[INK_SNOW][t < 2 ? t + 1 : 2], .45f);
  }
  if (k == INK_SAGE && noise(p.x / 14, p.z / 22, 69) > .62f)
    c = mix(c, f->ink[INK_BUSH][t], .7f);
  return c;
}

// ---- bushes, trees, rocks -------------------------------------------------------
static void put_bush(Frame *f, float x, float z, float near, int a, int b) {
  if (rnd(a, b, 62) > .72f || fabsf(x - track_x(z)) < 8 || x < mountain_foot(z) - 40)
    return;
  V p = v3(x, height(x, z), z);
  if (p.y > 70 || (z > VIADUCT_FROM - 300 && z < TUNNEL_TO && p.y < 4) || !seen_ever(f, p, 8))
    return;
  float r = .7f + 1.3f * rnd(a, b, 63);
  int close = near < 150, group = group_begin(f), id = 100 + ((a * 7 + b) & 1023);
  // one in ten stays sharp when the camera rushes past, and throws a moving shadow
  int sharp = id >= 900 && id < 1000 ? RIDES | CASTS : 0;
  p.y += r * .3f;
  lump(f, p, r, .8f, .5f, a * 31 + b, 0, v3(0, 1, 0), close ? 7 : 5, close ? 5 : 4,
       (Part){BUSH, .id = id, .flags = sharp});
  group_end(f, group, x, z);
}

static int room_for_tree(float x, float z, int a, int b) {
  float dx = x - track_x(z);
  if (dx > -13 && dx < 46)
    return 0;
  if (z > 3520 && z < 3610 && fabsf(dx) < 30)
    return 0;
  if (noise(x / 75, z / 75, 66) < .44f) // woods, not an even spread
    return 0;
  if (z < 2900 || (z > 7900 && x > mountain_foot(z) - 60))
    return 0;
  if (z > TUNNEL_FROM - 60 && z < TUNNEL_FROM + 40 && fabsf(dx) < 30)
    return 0;
  return !(z > TRESTLE_FROM - 90 && z < TRESTLE_TO + 70 && rnd(a, b, 68) > .16f);
}

static void put_tree(Frame *f, float x, float z, float near, int a, int b) {
  if (near < now.clear_trees || !room_for_tree(x, z, a, b))
    return;
  V p = v3(x, height(x, z), z);
  if (p.y < 8 || p.y > 520 || in_bowl(x, z) > .3f || !seen_ever(f, p, 25))
    return;
  float e = 4, steep = fabsf(height(x + e, z) - height(x - e, z)) +
                       fabsf(height(x, z + e) - height(x, z - e));
  if (steep > 17)
    return;
  int group = group_begin(f);
  tree(f, p, 9 + 11 * rnd(a, b, 67), a + b, near < 450 ? 7 : 5,
       (Part){TREE, .id = 2000 + ((a * 13 + b) & 2047)});
  group_end(f, group, x, z);
}

static void put_rocks(Frame *f, float x, float z, float near, int a, int b) {
  if (noise(x / 260, z / 260, 72) < .52f || fabsf(x - track_x(z)) < 26 || near < now.clear_rocks ||
      (now.clear_rocks > 300 && x > 0 && x < f->plan->mid.x + 60) || x < mountain_foot(z) - 10)
    return;
  V p = v3(x, height(x, z), z);
  if (p.y > 60 || !seen_ever(f, p, 30))
    return;
  for (int k = 0; k < 4; k++) {
    int seed = a * 5 + k, group = group_begin(f);
    float r = 2.5f + 7 * rnd(seed, b, 73);
    V c = v3(x + 14 * (rnd(seed, b, 74) - .5f), p.y + r * .35f + k,
             z + 14 * (rnd(seed, b, 75) - .5f));
    lump(f, c, r, .85f, .45f, a * 97 + b * 5 + k, 0, v3(0, 1, 0), 8, 6,
         (Part){ROCK, .id = 5000 + ((a * 5 + b * 11 + k) & 639)});
    group_end(f, group, x, z);
  }
}

void plant(Frame *f) {
  scatter(f, 9, 470, 60, put_bush);
  scatter(f, 17, 2300, 64, put_tree);
  scatter(f, 75, 2400, 70, put_rocks);
}
