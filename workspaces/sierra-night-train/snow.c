// snow.c: the avalanche, from the first trickle to the wave that follows the train.
#include "story.h"

#define WAVE_SPEED 64.f // downhill

// ---- where it is ----------------------------------------------------------------
static float ragged(float z) { // metres one part of the front is ahead of another
  return 30 * (noise(z / 46, 3, 401) - .5f) + 14 * (noise(z / 14, 5, 402) - .5f);
}

float slide_front(float t) {
  float k = fmaxf(0, t - now.slide_start);
  return now.slide_from + now.slide_speed * k + .5f * now.slide_pull * k * k;
}

static float slide_lag(float z) { // the sides of the first slope come later than its middle
  float d = (z - BOWL_Z) / 255;
  return 78 * d * d - ragged(z * 1.3f) * .8f;
}

// Metres past the rails; negative while still above them.
static float wave_front(float z) {
  float first = now.wave_from + 90, lag = z < first ? (first - z) * .035f : 0;
  return WAVE_SPEED * (now.t - (z - now.wave_tail) / TRAIN_SPEED - .20f - lag) + ragged(z);
}

static float wave_top(float z) { // where the slope broke, metres beside the rails
  if (now.wave_wide && fabsf(z - BOWL_Z) < 235)
    return -1240;
  return -640 - 60 * noise(z / 60, 9, 403);
}

int snow_passed(float x, float z) {
  if (now.snow == FIRST_SLOPE)
    return fabsf(z - BOWL_Z) <= 255 && x >= BOWL_X + 16 &&
           x - BOWL_X < slide_front(now.t) - slide_lag(z);
  if (now.snow == ALONG_THE_LINE && z >= now.wave_from) {
    float side = x - track_x(z);
    return side > wave_top(z) && side < wave_front(z);
  }
  return 0;
}

// ---- what it is made of ---------------------------------------------------------
static float ground_or_roof(float x, float z) {
  float y = height(x, z);
  if (z > GALLERY_FROM - 2 && z < GALLERY_TO + 2 && fabsf(x - track_x(z)) < 7.5f)
    y = fmaxf(y, track_y(z) + 8.7f);
  return y;
}

// One cloud thrown up at x z, age seconds ago, by snow running at speed.
static void dust(Frame *f, float x, float z, float age, float speed, int seed, float big) {
  if (age <= 0 || age > 9)
    return;
  float size = rnd(seed, 1, 410), lift = rnd(seed, 2, 410), drift = rnd(seed, 3, 410);
  float slowing = 1 - expf(-age / 1.5f);
  x += speed * .62f * 1.5f * slowing + (drift - .5f) * 12;
  z += (rnd(seed, 4, 410) - .5f) * 14 + 3 * sinf(age * .9f + seed) * slowing;
  if (!seen(f, v3(x, height(x, z) + 20, z), 75 * big))
    return;
  float ground = ground_or_roof(x, z);
  float gorge = fmaxf(0, track_y(z) - ground - 12) * (1 - smooth(40, 130, fabsf(x - track_x(z))));
  float r =
      (4.5f + 8.5f * size) * (.38f + 1.55f * (1 - expf(-age / 1.15f))) * big * (1 + gorge / 150);
  float up = (5 + 33 * lift * lift) * (1 - expf(-age / 1.7f)) * big +
             gorge * lift * .95f * (1 - expf(-age / .7f));
  float density = (1.15f - .35f * lift) * smooth(0, .16f, age) * expf(-age / 3.4f);
  powder(f, v3(x, ground + r * .30f + up, z), r, density, seed,
         .35f * age * (drift > .5f ? 1 : -1));
}

// A block of snow that has rolled so far.
static void block(Frame *f, float x, float z, float rolled, int seed, float r) {
  float hop = fabsf(sinf(rolled / (9 + 7 * rnd(seed, 5, 411)) + seed)) * r * .35f;
  V p = v3(x, ground_or_roof(x, z) + r * .55f + hop, z);
  if (seen(f, p, r * 2))
    lump(f, p, r, .86f, .5f, seed, -rolled / (r * 1.3f), v3(0, 0, 1), 9, 6,
         (Part){SLAB, GRAIN_Y, 5900 + (seed & 63)});
}

void chunk(Frame *f, V p, float r, int seed) {
  r = fminf(r, len(sub(p, f->cam.o)) * .10f); // never fills the picture
  V axis = norm(v3(1, .2f * (rnd(seed, 8, 8) - .5f), .1f));
  Part part = {seed & 3 ? SLAB : ROCK, GRAIN_Y, 5900 + (seed & 255), NEARSIZE};
  lump(f, p, r, .9f, .5f, seed + 77, -f->t * 5 - seed, axis, 9, 6, part);
}

// ---- the first slope ------------------------------------------------------------
static float slide_time(float way) { // when the front had come so far past its first place
  if (now.slide_pull <= 0)
    return now.slide_start + way / now.slide_speed;
  float v = now.slide_speed, a = now.slide_pull;
  return now.slide_start + (way > 0 ? (-v + sqrtf(v * v + 2 * a * way)) / a : 0);
}

void slide(Frame *f, int blocks) {
  float front = slide_front(f->t),
        speed = now.slide_speed + now.slide_pull * fmaxf(0, f->t - now.slide_start);
  // snow already on its way when the shot begins has left clouds further up
  float older = now.slide_pull > 0 ? 0 : 330;
  for (int c = -17; c <= 17; c++) {
    float z = BOWL_Z + c * 15, lag = slide_lag(z);
    for (int i = 0; i < 34; i++) {
      int row = floori((front - lag) / 16) - i;
      float down = row * 16 + 16 * rnd(c, row, 412);
      if (down < now.slide_from - lag * .2f - older)
        continue;
      dust(f, BOWL_X + down, z, f->t - slide_time(down + lag - now.slide_from), fminf(speed, 80),
           (c + 40) * 4099 + row, 1.30f);
    }
  }
  for (int i = 0; i < blocks; i++) {
    float z = BOWL_Z + (rnd(i, 1, 413) - .5f) * 430;
    float behind = 2 + 26 * rnd(i, 2, 413) * rnd(i, 2, 413);
    float down = front - slide_lag(z) - behind;
    if (down >= now.slide_from - 20)
      block(f, BOWL_X + down, z, down, i * 7 + 3, 1.2f + 4.2f * powf(rnd(i, 3, 413), 2.5f));
  }
}

// ---- along the line -------------------------------------------------------------
void wave(Frame *f, float start) {
  now.snow = ALONG_THE_LINE;
  now.wave_tail = start - TRAIN_LENGTH;
  float tail = now.wave_tail + TRAIN_SPEED * f->t;
  int last = floori((tail + 960) / 15);
  for (int c = floori(fmaxf(tail - 620, now.wave_from) / 15); c <= last; c++) {
    float z = c * 15 + 7, top = wave_top(z), front = wave_front(z);
    if (front < top)
      continue;
    int first = floori(fminf(front, 330) / 17);
    for (int row = first; row >= floori(top / 17) && row > first - 34; row--) {
      float side = row * 17 + 17 * rnd(c, row, 414);
      dust(f, track_x(z) + side, z, (front - side) / WAVE_SPEED, WAVE_SPEED, c * 4099 + row + 300,
           1.12f);
    }
    float side = front - 2 - 14 * rnd(c, 2, 415);
    if ((c & 1) == 0 && side > top + 8 && side < 320)
      block(f, track_x(z) + side, z + 6 * (rnd(c, 4, 415) - .5f), side - top, c * 13 + 5,
            1.0f + 3.4f * powf(rnd(c, 3, 415), 2.5f));
  }
}

// ---- before and at the break ----------------------------------------------------
static V crack_point(int i, float a) {
  float z = BOWL_Z - 235 + 470 * a + 7 * (rnd(i, 2, 140) - .5f),
        x = BOWL_X + 30 - 16 * sinf(a * 3.1416f) + 9 * (rnd(i, 1, 140) - .5f) + 5 * sinf(a * 31);
  return v3(x, height(x, z) + 2.2f, z);
}

// The line where the slab parts: done 0..1 is how far it has run, open how wide it gapes.
void crack(Frame *f, float done, float open) {
  enum { STEPS = 60 };
  const V light = f->ink[INK_POWDER][0], dark = {.20f, .10f, .50f}, shift = {1.5f, .6f, 0};
  V from = {0, 0, 0};
  int running = 0;
  for (int i = 0; i <= STEPS; i++) {
    float a = (float)i / STEPS;
    if (fabsf(a - .42f) > done * .62f) { // it starts at .42 and runs both ways
      running = 0;
      continue;
    }
    V p = crack_point(i, a);
    if (running) {
      float w = (3.4f + open * 15) * sinf(a * 3.1416f) + .8f;
      line(f, from, p, w + 2.6f, light, (Pen){.min = 2.2f, .fade = .01f, .taper = 1});
      line(f, add(from, shift), add(p, shift), w, dark, (Pen){.min = 2});
    }
    from = p;
    running = 1;
  }
}

enum { TRICKLE = 33 };

static int trickle_path(int i, float length, V *path) { // from a random place downhill
  const float step = 5;
  float z = BOWL_Z - 165 + 330 * rnd(i, 2, 141),
        x = BOWL_X - 10 + 90 * rnd(i, 3, 141) * rnd(i, 4, 141);
  V p = v3(x, height(x, z), z);
  int n = 0;
  for (float d = 0; d < length && n < TRICKLE; d += step) {
    path[n++] = add(p, v3(0, 1.3f, 0));
    V slope = ground_normal(p.x, p.z, step);
    V way = norm(v3(slope.x + .12f * (rnd(i, n, 142) - .5f) + .05f, 0,
                    slope.z + .25f * (rnd(i, n, 143) - .5f)));
    p = mad(p, way, step * .8f);
    p.y = height(p.x, p.z);
  }
  return n;
}

static void trickle_head(Frame *f, int i, float t, float age, const V *path, int n) {
  for (int j = 0; j < 5; j++) {
    V at = path[n - 1 - (j < n ? j / 2 : 0)];
    V off =
        v3((rnd(i, j, 144) - .5f) * 4, 1.5f + 2.2f * rnd(i, j, 145), (rnd(i, j, 146) - .5f) * 6);
    powder(f, add(at, off), (1.8f + 3.2f * rnd(i, j, 147)) * fminf(1, age), .55f, i * 7 + j, age);
  }
  for (int j = 0; j < 7; j++) { // crumbs jumping ahead of it
    float q = fmodf(t * 1.8f + rnd(i, j, 148), 1);
    V b = add(path[n - 1], v3(q * 9, 3.2f * q * (1.3f - q) * 2 + .4f, (rnd(i, j, 149) - .5f) * 8));
    line(f, b, add(b, v3(.9f, -.2f, 0)), .28f, f->ink[INK_POWDER][0],
         (Pen){.min = 1.4f, .fade = .01f, .taper = 1});
  }
}

void sift(Frame *f, float t, int runs) {
  const V shade = {.4f, -.5f, .8f};
  for (int i = 0; i < runs; i++) {
    float age = t - rnd(i, 1, 141) * 2.4f;
    if (age < 0)
      continue;
    V path[TRICKLE];
    int n = trickle_path(i, age * (16 + 20 * rnd(i, 5, 141)) + 4 * age * age, path);
    for (int j = 1; j < n; j++) { // it widens downhill
      float w = (.7f + 2.0f * (float)j / n) * (.6f + .8f * rnd(i, 6, 141));
      line(f, add(path[j - 1], shade), add(path[j], shade), w * 1.25f, f->ink[INK_POWDER][2],
           (Pen){.fade = .03f});
      line(f, path[j - 1], path[j], w, f->ink[INK_POWDER][0], (Pen){.min = 1.3f, .fade = .03f});
    }
    if (n > 1)
      trickle_head(f, i, t, age, path, n);
  }
}

static void slab_piece(Frame *f, V p, V n, int seed, float t, float down) {
  float loose = smooth(12, 90, down); // it moves as one sheet before it breaks up
  p = mad(p, n, 1.0f + loose * 1.6f * fabsf(sinf(t * 3 + seed)));
  V t1 = norm(cross(n, v3(0, 0, 1)));
  if (t1.x < 0)
    t1 = mul(t1, -1);
  V t2 = cross(n, t1);
  float turn = loose * (rnd(seed, 4, 150) - .5f) * 2.2f * t,
        tilt = loose * .34f * sinf(t * 2.4f + seed);
  V ahead = add(mul(t1, cosf(turn)), mul(t2, sinf(turn))), across = cross(n, ahead);
  V up = add(mul(n, cosf(tilt)), mul(ahead, sinf(tilt)));
  ahead = cross(across, up);
  if (dot(ahead, t1) < 0)
    ahead = mul(ahead, -1);
  float worn = 1 - .62f * smooth(40, 260, down);
  box(f, p, mul(ahead, 15.4f * worn), mul(up, 6.5f),
      mul(across, 17.4f * worn * (.9f + .1f * rnd(seed, 5, 150))),
      (Part){SLAB, GRAIN_PATH, 6200 + seed});
}

static void slab_powder(Frame *f, float x, float z, int seed, float t, float down) {
  float grown = smooth(2, 95, down);
  for (int j = 0; j < 5; j++) {
    float a = fmodf(t * .8f + rnd(seed, j, 151), 1);
    V p = v3(x - 10 * a - down * .10f * a, 0, z + (rnd(seed, j, 152) - .5f) * 34);
    float r = (2.0f + 15 * grown) * (.45f + .8f * a) * (.6f + .6f * rnd(seed, j, 153));
    p.y = height(p.x, p.z) + r * .4f + grown * 20 * a * rnd(seed, j, 154);
    powder(f, p, r, (.25f + .75f * grown) * sinf(a * 3.1416f), seed * 7 + j, t * .5f);
  }
}

void slab(Frame *f, float t) {
  enum { ROWS = 9, COLUMNS = 15 };
  for (int row = 0; row < ROWS; row++)
    for (int c = -2; c < COLUMNS - 2; c++) {
      int seed = row * COLUMNS + c + 2;
      // the lowest row and the middle go first
      float wait = .10f * fabsf(c - 4.5f) + .05f * (ROWS - 1 - row) + .25f * rnd(seed, 1, 150);
      float k = fmaxf(0, t - wait);
      float down = .5f * (16.5f + 3 * rnd(seed, 2, 150)) * k * k;
      float x = BOWL_X + 20 + row * 30 + 15 + down,
            z = BOWL_Z - 170 + c * 34 + 22 * sinf(down / 170) * smooth(0, 120, down) +
                8 * (rnd(seed, 3, 150) - .5f) * k;
      slab_piece(f, v3(x, height(x, z), z), ground_normal(x, z, 14), seed, k, down);
      if (down > 2)
        slab_powder(f, x, z, seed, k, down);
    }
}
