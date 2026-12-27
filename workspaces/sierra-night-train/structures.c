// structures.c: everything built along the line: rails, wires, bridges, the gallery, the tunnel.
#include "story.h"

void track_box(Frame *f, float z, float side, float up, V half, Part p) {
  V t = path_dir(z), r = norm(v3(t.z, 0, -t.x)), u = cross(t, r);
  box(f, track(z, side, up), mul(r, half.x), mul(u, half.y), mul(t, half.z), p);
}

// Seconds since the end of the train passed z; negative before.
static float since_tail(float z) { return now.t - (z - (now.start - TRAIN_LENGTH)) / TRAIN_SPEED; }

static int fallen(float z, float after) { // this part of the trestle is gone
  return now.collapse && z > TRESTLE_FROM - 1 && z < TRESTLE_TO && since_tail(z) > after;
}

// ---- rails and wires ------------------------------------------------------------
static void rail_pair(Frame *f, float z) {
  for (int side = -1; side <= 1; side += 2)
    track_box(f, z + 3, side * .75f, -.09f, v3(.045f, .09f, 3.06f), (Part){RAIL, GRAIN_PATH, 50});
}

static void rails(Frame *f) {
  float here = f->cam.o.z, far = here + (here > 12000 ? 2600 : 900);
  for (float z = floorf((here - 420) / 6) * 6; z < far; z += 6)
    if (seen(f, track(z, 0, 0), 12) && !fallen(z, .15f))
      rail_pair(f, z);
  if (len(f->velocity) >= 60)
    return; // too fast to see the sleepers
  for (float z = floorf((here - 110) / 1.2f) * 1.2f; z < here + 190; z += 1.2f) {
    int on_bridge = (z > VIADUCT_FROM && z < VIADUCT_TO) || (z > TRESTLE_FROM && z < TRESTLE_TO);
    if (!on_bridge && seen(f, track(z, 0, 0), 3))
      track_box(f, z, 0, -.30f, v3(1.3f, .12f, .16f), (Part){SLEEPER, GRAIN_X, 51});
  }
}

static void pole(Frame *f, float z) {
  V steel = f->ink[INK_STEEL][2];
  Pen thin = {.min = .8f, .smear = 1};
  line(f, track(z, -3.9f, -.5f), track(z, -3.9f, 8), .26f, steel, (Pen){.min = 1.1f, .smear = 1});
  line(f, track(z, -3.9f, 7.4f), track(z, .2f, 6.9f), .12f, steel, thin);
  line(f, track(z, -3.9f, 6.0f), track(z, .2f, 5.7f), .12f, steel, thin);
  line(f, track(z, -3.9f, 6.0f), track(z, -.6f, 6.95f), .09f, steel, (Pen){.min = .6f, .smear = 1});
}

static void wires(Frame *f, float z) { // to the next pole
  V colour = now.night > .5f ? v3(.10f, .07f, .26f) : v3(.20f, .10f, .36f);
  Pen pen = {.min = .8f, .fade = .1f, .smear = 1}, hanger = {.min = .4f, .fade = .2f, .smear = 1};
  for (int k = 0; k < 5; k++) {
    float a = k / 5.f, b = (k + 1) / 5.f;
    V low = track(z + a * 50, .2f, 5.6f), high = track(z + a * 50, .2f, 6.9f - 3.6f * a * (1 - a));
    line(f, low, track(z + b * 50, .2f, 5.6f), .05f, colour, pen);
    line(f, high, track(z + b * 50, .2f, 6.9f - 3.6f * b * (1 - b)), .05f, colour, pen);
    if (k)
      line(f, low, high, .03f, colour, hanger);
  }
}

static void overhead(Frame *f) {
  float here = f->cam.o.z;
  for (float z = floorf((here - 900) / 50) * 50; z < here + 1800; z += 50) {
    if ((z > TUNNEL_FROM - 20 && z < TUNNEL_TO + 20) || fallen(z, .1f) ||
        !seen(f, track(z, -3.9f, -.5f), 70))
      continue;
    if (z <= GALLERY_FROM - 20 || z >= GALLERY_TO + 20)
      pole(f, z);
    wires(f, z);
  }
}

// ---- the viaduct, in concrete ---------------------------------------------------
static void pier(Frame *f, float z, int id) {
  V b = track(z, 0, 0);
  float foot = height(b.x, b.z) - 6, top = track_y(z) - 12;
  if (top <= foot)
    return;
  float half = (top - foot) / 2;
  V t = path_dir(z), r = norm(v3(t.z, 0, -t.x)), o = v3(b.x, (top + foot) / 2, b.z);
  box(f, o, mul(r, 3.1f), v3(0, half, 0), mul(t, 2.6f), (Part){CONCRETE, GRAIN_Y, id});
  box(f, add(o, v3(0, half, 0)), mul(r, 3.9f), v3(0, .8f, 0), mul(t, 3.4f),
      (Part){CONCRETE, GRAIN_X, id});
}

static float arch(float a) { return -12 + 9.6f * sqrtf(1 - (2 * a - 1) * (2 * a - 1)); }

static void span(Frame *f, float z0, float length, int id, int last) {
  enum { STEPS = 10 };
  Part part = {CONCRETE, GRAIN_PATH, id};
  for (int k = 0; k < 4; k++) {
    float z = z0 + 5 + k * 10;
    track_box(f, z, 0, -1.0f, v3(4.6f, .5f, 5.05f), part);
    for (int side = -1; side <= 1; side += 2)
      track_box(f, z, side * 4.5f, .1f, v3(.16f, .65f, 5.05f), part);
  }
  pier(f, z0, id);
  if (last)
    pier(f, z0 + length, id);
  for (int k = 0; k < STEPS; k++) {
    float a = (float)k / STEPS, b = (float)(k + 1) / STEPS;
    float za = z0 + a * length, zb = z0 + b * length, ya = arch(a), yb = arch(b);
    V t = path_dir(za), across = norm(v3(t.z, 0, -t.x));
    for (int side = -1; side <= 1; side += 2)
      quad(f, track(za, side * 3.1f, ya), track(zb, side * 3.1f, yb), track(zb, side * 3.1f, -1.4f),
           track(za, side * 3.1f, -1.4f), mul(across, side), part);
    quad(f, track(za, -3.1f, ya), track(zb, -3.1f, yb), track(zb, 3.1f, yb), track(za, 3.1f, ya),
         norm(v3(0, -1, (a < .5f ? 1 : -1) * .5f)), (Part){CONCRETE, GRAIN_X, id});
  }
}

static void viaduct(Frame *f) {
  const float length = 40;
  int spans = (VIADUCT_TO - VIADUCT_FROM) / length;
  for (int i = 0; i < spans; i++) {
    float z = VIADUCT_FROM + i * length;
    if (seen(f, track(z + 20, 0, -40), 90))
      span(f, z, length, 300 + i, i == spans - 1);
  }
}

// ---- the trestle, in steel; it falls behind the train ---------------------------
typedef struct {
  V foot, across, along;
  float height, sink, lean;
} Tower;

static V on_tower(const Tower *t, int side, int end, float y) {
  float half = lerp(2.6f, 2.6f + t->height * .13f, 1 - y / t->height);
  return add(add(t->foot, v3(0, t->sink, 0)),
             add(mul(t->across, side * half + sinf(t->lean) * y),
                 add(mul(t->along, end * 2.0f + sinf(t->lean * .7f) * y * .5f),
                     v3(0, y * cosf(t->lean), 0))));
}

static void tower(Frame *f, float z, V along, V across, float falling, int span) {
  V b = track(z, 0, 0);
  float ground = height(b.x, b.z) - 3, top = track_y(z) - 6;
  if (top <= ground + 4)
    return;
  float t = falling > 0 ? fmaxf(0, falling - .12f) : 0;
  Tower w = {
      .foot = v3(b.x, ground, b.z),
      .across = across,
      .along = along,
      .height = top - ground,
      .sink = -5 * t * t,
      .lean = t * t * .5f * (rnd(span, 6, 90) > .5f ? 1 : -1),
  };
  for (int side = -1; side <= 1; side += 2)
    for (int end = -1; end <= 1; end += 2) {
      V low = on_tower(&w, side, end, 0), high = on_tower(&w, side, end, w.height);
      box(f, mul(add(low, high), .5f), mul(across, .55f), mul(along, .55f),
          mul(sub(high, low), .5f), (Part){STEEL, GRAIN_Y, 440 + span});
    }
  int floors = fmaxf(2, w.height / 22);
  V steel = f->ink[INK_STEEL][1];
  Pen pen = {.smear = 1};
  for (int j = 0; j < floors; j++) {
    float ya = w.height * j / floors, yb = w.height * (j + 1) / floors;
    int from = j & 1 ? -1 : 1; // braces zigzag upward
    for (int end = -1; end <= 1; end += 2) {
      line(f, on_tower(&w, from, end, ya), on_tower(&w, -from, end, yb), .34f, steel, pen);
      line(f, on_tower(&w, -1, end, yb), on_tower(&w, 1, end, yb), .36f, steel, pen);
    }
  }
}

static void girders(Frame *f, V o, V along, V across, V up, float length, int id) {
  Part part = {STEEL, GRAIN_PATH, id};
  for (int side = -1; side <= 1; side += 2) {
    V s = mad(o, across, side * 2.8f);
    box(f, mad(s, up, -4.6f), mul(across, .22f), mul(up, .28f), mul(along, length / 2), part);
    for (int k = 0; k < 4; k++) { // the zigzag between deck and lower girder
      float a = -length / 2 + k * length / 4, b = a + length / 4;
      V p = mad(mad(s, along, a), up, k & 1 ? -4.6f : 0),
        q = mad(mad(s, along, b), up, k & 1 ? 0 : -4.6f), half = mul(sub(q, p), .5f);
      box(f, mul(add(p, q), .5f), mul(across, .16f), mul(norm(cross(half, across)), .16f), half,
          part);
    }
  }
}

static void trestle_span(Frame *f, int i) {
  const float length = 26;
  float z = TRESTLE_FROM + i * length, middle = z + length / 2, t = 0;
  if (!seen(f, track(middle, 0, -40), 110))
    return;
  if (now.collapse) // each span gives way a little after the train has left it
    t = fmaxf(0, since_tail(z + length) - .12f - .18f * rnd(i, 1, 90));
  float drop = -.5f * 14 * t * t;
  if (drop < -170)
    return;
  float pitch = t * (.55f + .5f * rnd(i, 2, 90)) * (rnd(i, 3, 90) > .35f ? 1 : -1),
        roll = t * .5f * (rnd(i, 4, 90) - .5f);
  V along = path_dir(middle), across = norm(v3(along.z, 0, -along.x)), up = v3(0, 1, 0);
  V t2 = add(mul(along, cosf(pitch)), mul(up, sinf(pitch))),
    u2 = sub(mul(up, cosf(pitch)), mul(along, sinf(pitch))),
    r2 = add(mul(across, cosf(roll)), mul(u2, sinf(roll)));
  u2 = cross(t2, r2);
  V o = add(track(middle, 0, -1.1f), v3(across.x * 8 * t * (rnd(i, 5, 90) - .3f), drop, -3 * t));
  box(f, o, mul(r2, 3.2f), mul(u2, .45f), mul(t2, length / 2 + .05f),
      (Part){CONCRETE, GRAIN_PATH, 400 + i});
  girders(f, o, t2, r2, u2, length, 400 + i);
  if (i)
    tower(f, z, along, across, t, i);
}

void debris(Frame *f) { // beams and slabs dropping into the gorge
  for (int i = 0; i < 26; i++) {
    float start = .05f + 1.5f * rnd(i, 1, 192), k = f->t - start;
    if (k < 0)
      continue;
    V p = track(6330 + 140 * (start / 1.55f) + 30 * (rnd(i, 2, 192) - .5f),
                6 + 46 * rnd(i, 3, 192) * fminf(1, .35f + k * .6f), -3 + 3 * k - 8 * k * k);
    float r = .7f + 2.0f * powf(rnd(i, 4, 192), 2);
    if (p.y < height(p.x, p.z) + r)
      continue;
    V a = norm(v3(sinf(k * 3 + i), .4f, cosf(k * 2.4f + i))), c = norm(cross(a, v3(.3f, 1, 0))),
      e = cross(a, c);
    if (rnd(i, 5, 192) < .55f)
      box(f, p, mul(a, r * 4.2f), mul(c, .28f), mul(e, .28f), (Part){STEEL, .id = 480 + i % 16});
    else
      box(f, p, mul(a, r * 1.5f), mul(c, r * .35f), mul(e, r * .9f),
          (Part){CONCRETE, .id = 480 + i % 16});
  }
}

// ---- the snow gallery -----------------------------------------------------------
static void gallery(Frame *f) {
  for (float z = GALLERY_FROM; z < GALLERY_TO; z += 10) {
    if (!seen(f, track(z + 5, 0, 3), 30))
      continue;
    int id = 600 + (int)((z - GALLERY_FROM) / 10);
    Part part = {CONCRETE, GRAIN_PATH, id};
    track_box(f, z + 5, -.6f, 8.1f, v3(6.2f, .55f, 5.05f), part); // roof
    track_box(f, z + 5, -6.2f, 3.4f, v3(.6f, 4.4f, 5.05f), part); // back wall
    track_box(f, z + 5, 5.4f, 7.3f, v3(.5f, .8f, 5.05f), part);   // beam over the open side
    track_box(f, z + 5, 5.2f, -.1f, v3(.5f, .5f, 5.05f), part);   // sill
    track_box(f, z + 1, 5.2f, 3.5f, v3(.45f, 3.9f, .55f), (Part){CONCRETE, GRAIN_Y, id}); // column
    lump(f, add(track(z + 5, -3.5f, 9.2f), v3(-2, 0, 0)), 4.6f, .32f, .3f, (int)z, 0, v3(0, 1, 0),
         9, 6, (Part){SNOWCAP, .id = id});
  }
}

// ---- the tunnel -----------------------------------------------------------------
static V ring_point(float a, float r) { // round the mouth, but not below the rails
  return v3(cosf(a) * r, fmaxf(-1, 2.2f + sinf(a) * r), 0);
}

static float to_rectangle(float a) { // how far out the front wall reaches in direction a
  return 17 / fmaxf(fabsf(cosf(a)), fabsf(sinf(a)) * 1.45f);
}

// dir: which way the tunnel goes in, along z
static void mouth(Frame *f, float z, int dir, int id) {
  enum { SIDES = 16 };
  const float r = 5.6f, wall = z - dir * 5, front = z - dir * 8.5f;
  V facing = mul(path_dir(z), -dir);
  for (int i = 0; i < SIDES; i++) {
    float a = -.45f + i * (3.1416f + .9f) / SIDES, b = -.45f + (i + 1) * (3.1416f + .9f) / SIDES;
    V p = ring_point(a, r), q = ring_point(b, r), p2 = ring_point(a, r + 1.5f),
      q2 = ring_point(b, r + 1.5f);
    V out = norm(v3(cosf((a + b) / 2), sinf((a + b) / 2), 0));
    quad(f, track(front, p.x, p.y), track(front, q.x, q.y), track(front, q2.x, q2.y),
         track(front, p2.x, p2.y), facing, (Part){CONCRETE, GRAIN_X, id});
    quad(f, track(front, p2.x, p2.y), track(front, q2.x, q2.y), track(z + dir * 8, q2.x, q2.y),
         track(z + dir * 8, p2.x, p2.y), out, (Part){CONCRETE, GRAIN_PATH, id});
    for (int s = 0; s < 4; s++) { // the first metres inside, soon dark
      float za = front + dir * s * 13, zb = za + dir * 13;
      quad(f, track(za, p.x, p.y), track(zb, p.x, p.y), track(zb, q.x, q.y), track(za, q.x, q.y),
           mul(out, -1), (Part){s ? DARK : LINING, GRAIN_PATH, id});
    }
    V in_a = ring_point(a, r + .4f), in_b = ring_point(b, r + .4f),
      out_a = ring_point(a, to_rectangle(a)), out_b = ring_point(b, to_rectangle(b));
    quad(f, track(wall, in_a.x, in_a.y), track(wall, in_b.x, in_b.y), track(wall, out_b.x, out_b.y),
         track(wall, out_a.x, out_a.y), facing, (Part){CONCRETE, GRAIN_Y, id});
  }
  track_box(f, wall, 0, 14.4f, v3(18, .8f, 1.4f), (Part){CONCRETE, GRAIN_X, id});
}

static void mouths(Frame *f) {
  if (seen(f, track(TUNNEL_FROM, 0, 4), 40)) {
    mouth(f, TUNNEL_FROM, 1, 700);
    track_box(f, TUNNEL_FROM + 4, 0, 13.6f, v3(17, .5f, 9.5f), (Part){CONCRETE, GRAIN_X, 700});
  }
  if (seen(f, track(TUNNEL_TO, 0, 4), 40)) {
    mouth(f, TUNNEL_TO, -1, 701);
    track_box(f, TUNNEL_TO - 4, 0, 13.6f, v3(17, .5f, 9.5f), (Part){CONCRETE, GRAIN_X, 701});
  }
  if (seen(f, track(CUT_MOUTH, 0, 4), 40)) {
    mouth(f, CUT_MOUTH, -1, 702);
    for (int side = -1; side <= 1; side += 2)
      track_box(f, CUT_MOUTH + 4, side * 12.4f, 5.5f, v3(5.4f, 8.4f, 8.6f),
                (Part){CONCRETE, GRAIN_Y, 702});
  }
}

void structures(Frame *f) {
  rails(f);
  overhead(f);
  viaduct(f);
  int spans = (TRESTLE_TO - TRESTLE_FROM) / 26;
  for (int i = 0; i < spans; i++)
    trestle_span(f, i);
  gallery(f);
  mouths(f);
}

// The first stretch of the tunnel as a dark box, for looking in from outside.
void tunnel_mouth(Frame *f) {
  const Part part = {DARK, GRAIN_PATH, 905, RIDES | CASTS};
  for (int k = 0; k < 12; k++) {
    float z = TUNNEL_FROM + 6 + k * 8;
    track_box(f, z, -6.4f, 3, v3(.4f, 6, 4.2f), part);
    track_box(f, z, 6.4f, 3, v3(.4f, 6, 4.2f), part);
    track_box(f, z, 0, -1.3f, v3(6.6f, .3f, 4.2f), part);
  }
  track_box(f, TUNNEL_FROM + 94, 0, 4, v3(6.6f, 6, .4f), (Part){DARK, GRAIN_X, 905, RIDES | CASTS});
}

void tunnel(Frame *f) { // from inside
  enum { SIDES = 18 };
  const float r = 5.5f, here = f->cam.o.z;
  float z = fmaxf(TUNNEL_FROM, floorf((here - 260) / 4) * 4), end = fminf(TUNNEL_TO, here + 900);
  for (; z < end; z += 4) {
    int ring = (int)(z / 4), lamps = ring % 9 == 0;
    for (int i = 0; i < SIDES; i++) {
      float a = -.5f + i * (3.1416f + 1.f) / SIDES, b = -.5f + (i + 1) * (3.1416f + 1.f) / SIDES;
      float ax = cosf(a) * r, ay = 2.1f + sinf(a) * r, bx = cosf(b) * r, by = 2.1f + sinf(b) * r;
      V in = mul(norm(v3(cosf((a + b) / 2), sinf((a + b) / 2), 0)), -1);
      int lamp = lamps && i > 1 && i < SIDES - 2;
      quad(f, track(z, ax, ay), track(z + 4, ax, ay), track(z + 4, bx, by), track(z, bx, by), in,
           (Part){lamp ? LAMP : LINING, GRAIN_PATH, ring & 4095});
    }
    quad(f, track(z, -5.6f, -.5f), track(z + 4, -5.6f, -.5f), track(z + 4, 5.6f, -.5f),
         track(z, 5.6f, -.5f), v3(0, 1, 0), (Part){DARK, GRAIN_PATH, 800});
  }
  for (z = floorf((here - 60) / 6) * 6; z < here + 300; z += 6)
    rail_pair(f, z);
}
