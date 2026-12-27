// train.c: the train, its paint, its headlight and the sparks from its wheels.
#include "story.h"

// ---- shape ----------------------------------------------------------------------
typedef struct {
  float side, up, roll;
} Jolt;

static Jolt jolt_at(float along) { // each car is thrown about on its own while the track heaves
  if (now.shake <= 0)
    return (Jolt){0, 0, 0};
  int car = floori(along / CAR_LENGTH);
  float a = now.shake_t * 7.5f + car * 1.9f, h = fmaxf(0, sinf(a));
  return (Jolt){
      .side = now.shake * .55f * sinf(a * .63f + car),
      .up = now.shake * .85f * h * h,
      .roll = now.shake * .17f * sinf(a * .8f + car * .7f),
  };
}

// A point of the train: metres behind the nose, to the side, above the rails.
static V on_train(float along, float side, float up) {
  float z = now.nose - along;
  Jolt j = jolt_at(along);
  float c = cosf(j.roll), s = sinf(j.roll), x = side * c - up * s, y = side * s + up * c;
  side = x + j.side;
  up = y + j.up + 1.5f * fabsf(s);
  V t = path_dir(z), r = norm(v3(t.z, 0, -t.x)), u = cross(t, r);
  // it leans into curves
  float lean = -(track_x(z + 30) + track_x(z - 30) - 2 * track_x(z)) / 900 * 9;
  V r2 = add(mul(r, cosf(lean)), mul(u, sinf(lean))),
    u2 = sub(mul(u, cosf(lean)), mul(r, sinf(lean)));
  return add(track(z, 0, 0), add(mul(r2, side), mul(u2, up)));
}

typedef struct {
  float half_width, top, bottom;
} Section;

static Section section_at(float from_end) { // full size 13.5 m behind either nose
  float u = clamp(from_end / 13.5f, 0, 1);
  return (Section){
      .half_width = 1.68f * powf(fmaxf(1 - powf(1 - u, 2.5f), .0f), .60f) + .05f,
      .top = .98f + 3.0f * powf(sinf(u * 1.5708f), 1.42f),
      .bottom = .40f + .38f * (1 - u) * (1 - u),
  };
}

static float from_end(float along) { return fminf(along, TRAIN_LENGTH - along); }

static void body(Frame *f) {
  enum { AROUND = 26, MAX_RINGS = 160 };
  static V p[MAX_RINGS][AROUND + 1], l[MAX_RINGS][AROUND + 1], n[MAX_RINGS][AROUND + 1];
  float at[MAX_RINGS];
  int rings = 0;
  for (int i = 0; i <= 20; i++) // close together at both noses
    at[rings++] = 13.5f * powf(i / 20.f, 1.5f);
  for (float z = 18; z < TRAIN_LENGTH - 15; z += 4.2f)
    at[rings++] = z;
  for (int i = 20; i >= 0; i--)
    at[rings++] = TRAIN_LENGTH - 13.5f * powf(i / 20.f, 1.5f);

  for (int s = 0; s < rings; s++) {
    Section e = section_at(from_end(at[s]));
    float middle = e.bottom + .40f * (e.top - e.bottom);
    for (int i = 0; i <= AROUND; i++) {
      float a = i * 6.2832f / AROUND, c = cosf(a), q = sinf(a);
      float x = e.half_width * (c < 0 ? -1 : 1) * powf(fabsf(c), .62f),
            y = q > 0 ? middle + (e.top - middle) * powf(q, .80f)
                      : middle - (middle - e.bottom) * powf(-q, .55f);
      l[s][i] = v3(x, y, at[s]);
      p[s][i] = on_train(at[s], x, y);
    }
  }
  for (int s = 0; s < rings; s++)
    for (int i = 0; i <= AROUND; i++) {
      int s0 = s ? s - 1 : 0, s1 = s < rings - 1 ? s + 1 : s;
      int i0 = i ? i - 1 : AROUND - 1, i1 = i < AROUND ? i + 1 : 1;
      V m = norm(cross(sub(p[s][i1], p[s][i0]), sub(p[s1][i], p[s0][i])));
      V inside = on_train(at[s], 0, l[s][i].y * .5f + .9f);
      n[s][i] = dot(m, sub(p[s][i], inside)) < 0 ? mul(m, -1) : m;
    }
  Part part = {TRAIN, GRAIN_PATH, 900};
  for (int s = 0; s < rings - 1; s++)
    for (int i = 0; i < AROUND; i++) {
      int t = s + 1, k = i + 1;
      tri(f, p[s][i], p[s][k], p[t][k], n[s][i], n[s][k], n[t][k], l[s][i], l[s][k], l[t][k], part);
      tri(f, p[s][i], p[t][k], p[t][i], n[s][i], n[t][k], n[t][i], l[s][i], l[t][k], l[t][i], part);
    }
}

static void wheel(Frame *f, float z, int side, Jolt j) {
  enum { SPOKES = 16 };
  const float r = .46f;
  V o = track(z, j.side + side * .98f, .46f + j.up + side * j.roll), t = path_dir(z),
    up = v3(0, 1, 0), axle = norm(cross(up, t)), face = mad(o, axle, side * .14f),
    out = mul(axle, side);
  float turn = -z / r;
  int flags = RIDES | CASTS;
  for (int i = 0; i < SPOKES; i++) {
    float a = i * 6.2832f / SPOKES + turn, b = a + 6.2832f / SPOKES;
    V p = add(mul(t, r * cosf(a)), mul(up, r * sinf(a))),
      q = add(mul(t, r * cosf(b)), mul(up, r * sinf(b)));
    tri(f, face, add(face, p), add(face, q), out, out, out, p, p, q,
        (Part){(i % 8) < 2 ? DARK : WHEEL, GRAIN_Y, 912, flags});
    quad(f, add(face, p), add(face, q), add(o, q), add(o, p), norm(add(p, q)),
         (Part){WHEEL, GRAIN_PATH, 913, flags});
  }
}

static void bogie(Frame *f, float along) {
  V middle = on_train(along, 0, .5f);
  if (len(sub(middle, f->cam.o)) > 130 || !seen(f, middle, 6))
    return;
  Jolt j = jolt_at(along);
  float z = now.nose - along;
  int flags = RIDES | CASTS;
  track_box(f, z, j.side, .62f + j.up, v3(1.15f, .2f, 1.9f), (Part){DARK, GRAIN_PATH, 910, flags});
  for (int side = -1; side <= 1; side += 2) {
    track_box(f, z, j.side + side * 1.25f, .62f + j.up + side * j.roll, v3(.09f, .13f, 1.75f),
              (Part){DARK, GRAIN_PATH, 911, flags});
    for (int end = -1; end <= 1; end += 2)
      wheel(f, now.nose - along + end * 1.25f, side, j);
  }
}

static void pantograph(Frame *f, float along) {
  V steel = f->ink[INK_STEEL][1];
  Pen pen = {.min = 1.2f};
  V foot = on_train(along, 0, 3.95f), knee = on_train(along + 1.6f, 0, 4.8f),
    head = on_train(along + .2f, 0, 5.55f);
  line(f, foot, knee, .12f, steel, pen);
  line(f, knee, head, .12f, steel, pen);
  line(f, on_train(along + .2f, -.9f, 5.55f), on_train(along + .2f, .9f, 5.55f), .1f, steel, pen);
}

void train(Frame *f) {
  body(f);
  for (int car = 0; car < 8; car++) {
    bogie(f, car ? car * CAR_LENGTH + 4.5f : 8);
    bogie(f, car < 7 ? car * CAR_LENGTH + 21 : TRAIN_LENGTH - 8);
  }
  pantograph(f, 2 * CAR_LENGTH + 5);
  pantograph(f, 5 * CAR_LENGTH + 5);
}

// ---- paint ----------------------------------------------------------------------
static const V BLUE = {.10f, .24f, .88f}, RED = {1, .24f, .08f}, GLASS = {.07f, .08f, .26f};

// Windows seen one by one, lit at night, with the valley sliding over them by day.
static V window(V l, int *lit) {
  if (now.night > .25f) {
    *lit = rnd(floori(l.z / 2.05f), l.x > 0, 77) >= .14f;
    return *lit ? v3(1, .84f, .22f) : v3(.40f, .22f, .52f);
  }
  V c = l.y > 2.50f ? v3(.44f, .74f, .96f) : v3(.10f, .20f, .48f);
  float g = rnd(floori(l.y * 17), floori((now.nose - l.z) / 7.5f + l.y * 2), 88);
  return g > .70f   ? mix(c, v3(.86f, .90f, 1), .62f)
         : g < .22f ? mix(c, v3(.05f, .07f, .26f), .7f)
                    : c;
}

static V running_windows(V l, int in_glass, int *lit) { // streaks of light
  float g = rnd(floori(l.y * 26), floori(l.z / 17 + l.y * 3), 78);
  if (now.night <= .25f)
    return g < .3f ? v3(.30f, .60f, .92f) : v3(.08f, .10f, .32f);
  *lit = 1;
  if (!in_glass)
    return v3(.30f, .16f, .40f);
  return g < .24f ? v3(1, .62f, .20f) : g > .8f ? v3(1, .95f, .62f) : v3(1, .80f, .24f);
}

static V door(V l, float in_car, V body) {
  float e = in_car < 10 ? in_car - 1.9f : in_car - 22.6f;
  if (e < .09f || e > 1.11f || l.y > 3.0f)
    return v3(.30f, .30f, .58f);
  return l.y > 2.0f && l.y < 2.8f && e > .38f && e < .82f ? GLASS : body;
}

V paint_train(const Frame *f, Spot *s) { // later coats cover earlier ones
  const V white = {.96f, .97f, 1};
  V l = s->local, n = s->n, c = white;
  float q = from_end(l.z), off = fabsf(l.x), in_car = fmodf(l.z, CAR_LENGTH);
  int nose = q < 13.5f, one_by_one = !now.windows_run, lit = 0;

  if (l.y > 3.42f && !nose)
    c = BLUE;
  if (nose && n.y > .12f && off < .30f + .088f * q && l.y > 1.35f)
    c = BLUE;
  if (l.y < .92f)
    c = v3(.20f, .19f, .40f);

  // the red band drops and widens towards the nose
  float k = clamp((12.8f - q) / 8, 0, 1), band = 1.62f - .50f * k,
        half = .17f + .30f * k * (1 - k) * 2.2f;
  if (q > 4.6f && fabsf(l.y - band) < half && n.y < .75f)
    c = k > 0 ? mix(RED, v3(.98f, .08f, .36f), k) : RED;
  if (q > 12 && l.y > 1.33f && l.y < 1.40f)
    c = v3(.80f, 1, .16f);

  if (q > 13.3f - (l.y - 1.95f) * 2.4f && l.y > 1.98f && l.y < 2.86f) {
    float w = fmodf(l.z, 2.05f);
    int in_glass = l.y > 2.10f && l.y < 2.74f;
    c = GLASS;
    if (now.windows_run)
      c = running_windows(l, in_glass, &lit);
    else if (in_glass && in_car > 4 && in_car < 21.8f && w > .42f && w < 1.75f)
      c = window(l, &lit);
  }
  if (one_by_one && !nose) {
    int at_door = (in_car > 1.9f && in_car < 3.1f) || (in_car > 22.6f && in_car < 23.8f);
    if (at_door && l.y > .95f && l.y < 3.1f)
      c = door(l, in_car, white);
    if (in_car < .32f || in_car > 25.2f) // the gap between two cars
      c = v3(.14f, .12f, .30f);
  }
  if (nose && q > 5.4f && q < 9.4f && off < .40f + .10f * (q - 4) && n.y > .25f && l.y > 1.9f)
    c = l.x > .1f && l.x < .42f ? v3(.36f, .80f, 1) : v3(.06f, .09f, .28f); // windscreen
  if (q > 1.3f && q < 2.9f && off > .42f && l.y > 1.12f + .05f * q && l.y < 1.50f + .06f * q &&
      n.y < .9f) {
    c = l.z < TRAIN_LENGTH / 2 ? v3(1, .98f, .74f) : v3(1, .08f, .14f); // front and tail lamps
    lit = 1;
  }
  s->glow = lit;
  return lit ? c : mulv(c, f->lit[s->tone]);
}

// ---- light ----------------------------------------------------------------------
void aim_headlight(void) {
  now.lamp = track(now.nose - 1, 0, 1.5f);
  now.beam = norm(add(path_dir(now.nose), v3(0, -.012f, 0)));
}

static int ground_between(V from, V way) {
  for (int k = 1; k < 14; k++) {
    V p = mad(from, way, k / 14.f);
    if (fabsf(p.x - track_x(p.z)) < 5.2f && p.y < track_y(p.z) + 8)
      continue; // the train itself does not count
    if (height(p.x, p.z) > p.y + .8f)
      return 1;
  }
  return 0;
}

static V in_beam(const Spot *s, V c) {
  const V glare = {.50f, .42f, .06f};
  V way = sub(s->p, now.lamp);
  float away = len(way), straight = dot(way, now.beam) / (away + .01f);
  if (straight > .90f && away < 310 &&
      (dot(s->n, way) > 0 || (now.beam_blocked && ground_between(now.lamp, way))))
    straight = 0;
  if (now.beam_soft) {
    float g = smooth(.915f, .985f, straight + .016f * s->jn) *
              (1 - smooth(12, 300, away + 26 * s->jn)) * (away > 1);
    g = floorf(g * 9 + .5f + s->jn * .8f) / 9.f;
    return g > 0 ? mix(c, add(mul(c, 1.1f), glare), now.headlight * .92f * clamp(g, 0, 1)) : c;
  }
  float edge = .955f + .012f * s->jn + .030f * noise(s->p.x / 2.2f, s->p.z / 26, 97);
  if (straight > edge && away < 150 && away > 1)
    c = mix(c, add(mul(c, 1.1f), glare), now.headlight * (away < 70 ? .85f : .5f));
  return c;
}

static V by_the_windows(const Spot *s, V c) { // warm light on the ground beside the train
  V p = s->p;
  float along = now.nose - p.z, off = fabsf(p.x - track_x(p.z));
  if (off >= 10.5f || off <= 1.6f || fabsf(p.y - track_y(p.z)) >= 2.5f)
    return c;
  float ragged = off + .9f * (noise(p.z / 21, off * 2.1f, 79) - .5f) + 1.6f * s->jn;
  float g = (1 - smooth(1.8f, 10.5f, ragged)) * smooth(-14, 16, along) *
            (1 - smooth(TRAIN_LENGTH - 14, TRAIN_LENGTH + 12, along));
  g = (int)(g * 5 + .5f) / 5.f;
  return mix(c, v3(1, .66f, .22f), .46f * g * now.headlight);
}

V headlight(const Frame *f, const Spot *s, V c) {
  if (now.headlight <= 0 || s->mat == TRAIN || s->mat == LAMP)
    return c;
  c = in_beam(s, c);
  float along = now.nose - s->p.z;
  if (along > -14 && along < TRAIN_LENGTH + 12 && now.night > .3f)
    c = by_the_windows(s, c);
  return c;
}

void draw_lamps(Frame *f) { // the two headlamps, as stars
  if (now.headlight <= 0 || !now.train || now.night <= .2f)
    return;
  V ahead = path_dir(now.nose), right = norm(cross(v3(0, 1, 0), ahead));
  float side = dot(sub(f->cam.o, track(now.nose, 0, 0)), right);
  for (int e = -1; e <= 1; e += 2) {
    V p = mad(on_train(2.1f, e * .60f, 1.34f), ahead, .12f);
    float size = 1;
    if (now.far_lamp) {
      if (e < 0)
        continue; // from there the two are one
    } else {
      float facing = dot(norm(sub(f->cam.o, p)), ahead);
      size = smooth(.10f, .45f, facing);
      if (side * e < 0) // the far one goes behind the nose sooner
        size *= smooth(.62f, .86f, facing);
    }
    if (size >= .02f)
      draw_star(f, p, size, v3(1, .99f, .86f), v3(1, .82f, .20f));
  }
}

void draw_sparks(Frame *f) {
  const V hot = {1, 1, .80f}, bright = {1, .80f, .14f}, cooling = {1, .36f, .10f};
  for (int w = 0; w < 4 && now.sparks; w++) {
    if (now.spark_at[w] < 0)
      continue;
    V from = track(now.nose - now.spark_at[w], 1.0f, .02f);
    for (int i = 0; i < now.sparks; i++) {
      float k = fmodf(rnd(i, w, 210) + f->t * (2.6f + rnd(i, w, 211)), 1);
      V d =
          v3((rnd(i, w, 212) - .25f) * 2.6f * k, (1.9f * k - 1.9f * k * k) * rnd(i, w, 213) * 1.6f,
             -k * 6.5f * (.4f + rnd(i, w, 214)));
      draw_line(f, add(from, d), add(from, add(mul(d, 1.16f), v3(0, -.05f * k, -.25f))),
                .016f * (1.2f - k),
                k < .3f    ? hot
                : k < .65f ? bright
                           : cooling,
                (Pen){.min = 1.5f, .taper = 1});
    }
  }
}
