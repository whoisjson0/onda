// A hut on a hill: one shot, eight seconds. Change anything, then look: onda still 0:03
// Metres; y is up, and looking towards +z, as the camera does here, +x is on the right.
#include "onda.h"

enum { GRASS, HEATH, TRAIL, LEAF, STONE, WALL, SMOKE };    // inks: rows of Look.ink
enum { TREE = GROUND + 1, ROCK, HUT, ROOF, DOOR, WINDOW }; // materials: never renumber

static const Look looks[] = {{
    .ink = {[GRASS] = {{.68f, .80f, .32f}, {.30f, .62f, .38f}, {.12f, .32f, .50f}},
            [HEATH] = {{.98f, .70f, .34f}, {.70f, .48f, .46f}, {.28f, .26f, .56f}},
            [TRAIL] = {{1, .86f, .62f}, {.84f, .62f, .60f}, {.44f, .36f, .66f}},
            [LEAF] = {{.36f, .70f, .28f}, {.08f, .50f, .42f}, {.08f, .20f, .46f}},
            [STONE] = {{1, .80f, .62f}, {.72f, .54f, .68f}, {.38f, .30f, .62f}},
            [WALL] = {{1, .46f, .28f}, {.82f, .26f, .34f}, {.42f, .16f, .50f}},
            [SMOKE] = {{1, 1, .95f}, {.86f, .88f, 1}, {.58f, .62f, .96f}}},
    .band = {{1, .90f, .62f},
             {1, .82f, .60f},
             {.92f, .86f, .78f},
             {.62f, .84f, .92f},
             {.34f, .72f, .94f},
             {.18f, .56f, .92f},
             {.10f, .42f, .86f}},
    .sun = {1, .97f, .80f},
    .haze = {.60f, .74f, .97f},
    .under = {1, .46f, .24f},
}};

// ---- the land ----
static float trail(float z) { return -1.2f + 7 * sinf((z + 3) / 17); }

static float height(float x, float z) { // bumps narrower than 6 m are lost
  float hill = 30 * smooth(150, 12, hypotf(x, z));
  float far = smooth(350, 1500, hypotf(x, z)); // mountains all round
  float peaks = noise(x / 380, z / 380, 9) + .25f * noise(x / 130, z / 130, 10);
  return hill + 26 * noise(x / 190, z / 190, 1) + 3 * noise(x / 34, z / 34, 2) +
         far * (50 + 420 * peaks * peaks);
}

static int kind(V p, V n) { // which ink the ground has here
  if (p.z < -3 && p.z > -90 && fabsf(p.x - trail(p.z)) < 1.1f)
    return TRAIL;
  if (n.y < .80f && p.y > 120)
    return STONE;
  return noise(p.x / 44, p.z / 60, 7) + .4f * noise(p.x / 9, p.z / 9, 8) > .92f ? HEATH : GRASS;
}

static const Lie lies[SMOKE + 1] = {
    [GRASS] = {.tuft = 1, .length = 1.7f}, [HEATH] = {.tuft = 1, .length = 1.7f}};

// ---- things that never move ----
static int hides_hut(Frame *f, V p, float r) { // does it ever stand between the camera and the hut?
  for (int i = 0; i < COUNT(f->plan->cam); i++) {
    V from = f->plan->cam[i].o, way = sub(v3(0, p.y, 0), v3(from.x, p.y, from.z));
    V off = sub(p, v3(from.x, p.y, from.z));
    float k = clamp(dot(off, way) / dot(way, way), 0, 1);
    if (len(sub(off, mul(way, k))) < r)
      return 1;
  }
  return 0;
}

static void put_tree(Frame *f, float x, float z, float near, int a, int b) {
  V p = v3(x, height(x, z), z);
  float h = 6 + 7 * rnd(a, b, 4);
  if (near < 26 || p.y > 120 || noise(x / 60, z / 60, 3) < .50f || hides_hut(f, p, 11))
    return;
  p.y -= h * .1f;
  tree(f, p, h, a + b, 7, (Part){TREE, .id = (a * 13 + b) & 1023});
}

static void put_rock(Frame *f, float x, float z, float near, int a, int b) {
  float r = .5f + 1.4f * rnd(a, b, 5);
  V p = v3(x, height(x, z) + r * .25f, z);
  if (near < 8 || rnd(a, b, 6) < .72f || fabsf(x - trail(z)) < 4 || hides_hut(f, p, 5))
    return;
  lump(f, p, r, .8f, .45f, a * 31 + b, 0, v3(0, 1, 0), 8, 6,
       (Part){ROCK, .id = 2000 + ((a * 7 + b) & 1023)});
}

static void scenery(Frame *f) {
  scatter(f, 13, 900, 10, put_tree);
  scatter(f, 17, 300, 20, put_rock);
}

// ---- things drawn every frame: functions of f->t, the seconds into the shot ----
static void bird(Frame *f, int i) {
  float t = f->t + i * .7f, flap = .9f * sinf(t * 7 + i);
  V p = v3(-34 + 5.5f * t + 5 * (i % 3), height(0, 0) + 19 + 3.2f * (i % 2) + sinf(t), 26 + 6 * i);
  V ink = v3(.16f, .14f, .40f);
  line(f, p, add(p, v3(-.5f, flap, 1.5f)), .22f, ink, (Pen){.min = 2, .taper = 1});
  line(f, p, add(p, v3(-.5f, flap, -1.5f)), .22f, ink, (Pen){.min = 2, .taper = 1});
}

static void world(Frame *f) {
  V o = v3(0, height(0, 0), 0), x = v3(1, 0, 0), y = v3(0, 1, 0), z = v3(0, 0, 1);
  box(f, mad(o, y, 2), mul(x, 4), mul(y, 2.6f), mul(z, 3), (Part){HUT, GRAIN_Y, 1});
  for (int s = -1; s <= 1; s += 2) // two halves of the roof
    box(f, add(o, v3(0, 5.6f, s * 1.7f)), mul(x, 4.6f), mul(norm(v3(0, 1, s * .8f)), .15f),
        mul(norm(v3(0, -.8f, s)), 2.3f), (Part){ROOF, GRAIN_X, 2});
  box(f, add(o, v3(2.4f, 7, 0)), mul(x, .5f), mul(y, 1.4f), mul(z, .5f), (Part){HUT, GRAIN_Y, 3});
  box(f, add(o, v3(-1.2f, 1.6f, -3)), mul(x, .7f), mul(y, 1.5f), mul(z, .08f),
      (Part){DOOR, GRAIN_Y, 4});
  box(f, add(o, v3(1.6f, 2.3f, -3)), mul(x, .8f), mul(y, .7f), mul(z, .08f),
      (Part){WINDOW, GRAIN_X, 5});
  for (int i = 0; i < 14; i++) { // smoke: each puff rises for four seconds, then starts again
    float k = fmodf(f->t / 4 + i / 14.f, 1);
    powder(f, add(o, v3(2.4f + 9 * k * k, 8.6f + 13 * k, .6f * wander(k * 3, i))), .5f + 2.2f * k,
           .9f * (1 - k), i, k);
  }
  for (int i = 0; i < 5; i++)
    bird(f, i);
}

static V paint_door(const Frame *f, Spot *s) { return mulv(f->ink[LEAF][1], v3(.9f, .8f, 1)); }

static V paint_window(const Frame *f, Spot *s) { // somebody is at home
  s->glow = 1;
  return s->jn > .1f ? v3(1, .93f, .55f) : v3(1, .84f, .34f);
}

static const Material materials[] = {
    [GROUND] = {"grass", GRASS, ROUND, .gap = -1},
    [TREE] = {"tree", LEAF, ROUND},
    [ROCK] = {"rock", STONE, ROUND | LOCAL | FACETS},
    [HUT] = {"hut", WALL, CASTS},
    [ROOF] = {"roof", STONE, CASTS},
    [DOOR] = {"door", .paint = paint_door},
    [WINDOW] = {"window", .paint = paint_window},
};

// ---- the shot ----
static void hut(Frame *f) {
  use_look(f, 0);
  f->sky.clouds = 1;
  f->sky.cloud[0] = v3(1, .99f, .94f);
  f->sky.cloud[1] = v3(.84f, .92f, 1);
  f->sun = norm(v3(-.6f, .45f, -.5f));
  f->shadow_size = 90;
  V from = v3(lerp(-46, 16, f->e), 0, lerp(-62, -40, f->e));
  from.y = height(0, 0) + lerp(9, 5, f->e);
  camera(f, from, v3(0, height(0, 0) + 5, 0), lerp(46, 40, f->e), 0, .2f);
}

static const Shot shots[] = {{8, hut, "The hut on the hill"}};

const Film film = {
    .shots = shots,
    .n_shots = COUNT(shots),
    .looks = looks,
    .n_looks = COUNT(looks),
    .materials = materials,
    .n_materials = COUNT(materials),
    .ground = {.height = height, .kind = kind, .lie = lies, .n_lies = COUNT(lies)},
    .powder_ink = SMOKE,
    .haze = {.near = 150, .far = 1700, .most = .8f},
    .scenery = scenery,
    .world = world,
};
