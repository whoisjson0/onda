// steam.c: the age of coal: chimneys under long banks of smoke, the viaduct, the train, gas lamps
#include "steam.h"
#include "build.h"
#include "city.h"
#include "land.h"
#include "sky.h"

// ---- chimneys and factory halls ------------------------------------------------------------
// layer: how far above the mouth its smoke lies down; much: how thick
typedef struct { float x, z, h, layer, much; } Stack;
// From T 72.5 to 76 the lens looks along the viaduct's parapet: behind it they end clearly below
// it, two stand high above. Ordered as they rise, one a beat from 28.1 on; at 31.3 none stands
// before the sun, only banks from the left cross it
static const Stack stacks[15] = {
    {-205, -566, 47, 51, 1}, {-290, -770, 76, 80, .7f}, {-118, -612, 46, 68, 1},
     {-335, -742, 44, 44, .1f}, {-168, -704, 43, 39, 1}, {-240, -615, 46, 88, 1},
    {-310, -545, 48, 62, 1}, {-240, -778, 43, 108, .25f}, {-440, -806, 56, 50, 1},
     {-104, -752, 42, 45, 1}, {-352, -805, 43, 109, 1}, {-172, -808, 41, 110, .15f},
    // the last three: the ironworks at the river, on the first three beats (works.c)
    {112, -664, 60, 34, 1.1f}, {151, -632, 52, 58, 1}, {113, -714, 56, 82, 1}};
#define WORKS_GONE STEAM_WORKS_GONE

static float under_way(float from, float to) { return clamp((now.T - from) / (to - from), 0, 1); }
// when the last corner of this foot has land under it; only the yard of the ironworks is filled in
// (land.c)
static float earth_there(V o, V X, V Z) {
  float last = 0;
  for (int i = 0; i < 4; i++)
    last = fmaxf(last, earth_comes(o.x + (i & 1 ? 1 : -1) * X.x + (i & 2 ? 1 : -1) * Z.x,
                           o.z + (i & 1 ? 1 : -1) * X.z + (i & 2 ? 1 : -1) * Z.z));
  return last;
} // 0..1 in even time; built when it is `ready`
// u: how far the work is. Course by course, slower towards the top, the crown last
static void mason_chimney(Frame *f, V o, float h, int i, float u) {
  Part p = part(STEAM_BRICK, GRAIN_Y, 900 + i);
  float v = clamp(u / .86f, 0, 1), done = 1 - powf(1 - v, 1.7f), course = 1.3f,
        high = done >= 1 ? h : fminf(h, course * ceilf(done * h / course)),
        crown = clamp((u - .86f) / .14f, 0, 1),
        foot = fminf(7, course * ceilf(clamp(u / .16f, 0, 1) * 7 / course));
  const V Y = {0, 1, 0};
  block(f, o, v3(4.4f, 0, 0), v3(0, 0, 4.4f), foot, 0, 900, p, p);
  if (high > foot)
    barrel(f, o, mad(o, Y, high), 3.5f, lerp(3.5f, 2.1f, high / h), 10, 1, 901, p);
  if (crown > 0)
    barrel(f, mad(o, Y, h - 2.4f), mad(o, Y, h - 2.4f + 3 * crown), 2.7f, 2.7f + .2f * crown, 10, 1,
        902, p);
}
static void chimney(Frame *f, int i) {
  Stack k = stacks[i];
  float ready = STEAM_STACK_BORN(i) + .55f, from = ready - .85f;
  if (i >= 12) // never before its land, but its smoke waits for no one
    from = fminf(fmaxf(from, earth_there(v3(k.x, 0, k.z), v3(4.4f, 0, 0), v3(0, 0, 4.4f)) + .15f),
        ready - .605f);
  float work = under_way(from, fmaxf(ready, from + .68f)),
        up = work < 1 ? work : life(STEAM_STACK_BORN(i), .55f, WORKS_GONE + (i % 4) * BEAT, 1.2f),
        y = ground_at(k.x, k.z) - 1;
  if (up <= 0 || !seen(f, v3(k.x, y + 30, k.z), 48))
    return;
  V o = v3(k.x, y, k.z);
  if (work < 1) {
    mason_chimney(f, o, k.h, i, work);
    return;
  }
  Part p = part(STEAM_BRICK, GRAIN_Y, 900 + i);
  block(f, o, v3(4.4f, 0, 0), v3(0, 0, 4.4f), 7 * up, 0, 900, p, p);
  barrel(f, o, mad(o, v3(0, 1, 0), k.h * up), 3.5f, 2.1f, 10, 0, 901, p);
  barrel(f, mad(o, v3(0, 1, 0), (k.h - 2.4f) * up), mad(o, v3(0, 1, 0), (k.h + .6f) * up), 2.7f,
      2.9f, 10, 1, 902, p);
}
static void smoke(Frame *f, int i) {
  Stack k = stacks[i];
  steam_smoke(f, k.x, ground_at(k.x, k.z) + k.h, k.z, i, WORKS_GONE - 1, k.layer, k.much);
}
typedef struct { float x, z, turn, wide, deep, born; } Hall;
static const Hall halls[] = {{-232, -600, .1f, 32, 20, 0}, {-335, -735, -.1f, 36, 22, 1},
    {-150, -650, .05f, 26, 17, 2}, {-400, -615, .15f, 26, 18, 3}, {-205, -740, 0, 27, 20, 4},
    {-285, -575, .1f, 22, 15, 6}, {-140, -785, 0, 24, 16, 9}, {-395, -790, .1f, 28, 18, 8},
    {132, -676, .963f, 24, 13, .5f}, {166, -606, 1.25f, 20, 11, 1.5f}};
// u: how far the work is: the walls course by course round an open floor, then the timber of the
// saw, then its slates, tooth by tooth
static void hall_rises(Frame *f, int i, V o, V X, V Z, float u) {
  const Hall *h = &halls[i];
  Part brick = part(STEAM_BRICK, GRAIN_X, 950 + i), slate = part(STEAM_SLATE, GRAIN_X, 950 + i),
       glass = part(STEAM_COACH, GRAIN_Y, 0), timber = part(STEAM_IRON, GRAIN_X, 14);
  const V Y = {0, 1, 0};
  const int teeth = 6;
  V nx = norm(X), nz = norm(Z), x = sub(X, mul(nx, .7f)), z = sub(Z, mul(nz, .7f));
  float course = .79167f, high = fminf(9.5f, course * ceilf(clamp(u / .52f, 0, 1) * 12)),
        k = 950 + i;
  for (int e = 0; e < 4; e++) { // outside, inside, the top of the wall
    static const float cx[5] = {-1, 1, 1, -1, -1}, cz[5] = {-1, -1, 1, 1, -1};
    V a = add(mul(X, cx[e]), mul(Z, cz[e])), b = add(mul(X, cx[e + 1]), mul(Z, cz[e + 1])),
      c = add(mul(x, cx[e]), mul(z, cz[e])), d = add(mul(x, cx[e + 1]), mul(z, cz[e + 1]));
    V n = e == 0 ? mul(nz, -1) : e == 1 ? nx : e == 2 ? nz : mul(nx, -1), up = mul(Y, high);
    float wide = 2 * (e & 1 ? h->deep : h->wide), from = e == 0   ? 0
                                                         : e == 1 ? 2 * h->wide
                                                         : e == 2 ? 2 * (h->wide + h->deep)
                                                                  : 4 * h->wide + 2 * h->deep;
    a = add(o, a), b = add(o, b), c = add(o, c), d = add(o, d);
    face(f, a, b, add(b, up), add(a, up), n, from, from + wide, 0, high, k, brick);
    face(f, c, d, add(d, up), add(c, up), mul(n, -1), from, from + wide, 0, high, k, brick);
    quad(f, add(a, up), add(b, up), add(d, up), add(c, up), Y, part(STEAM_DECK, GRAIN_X, 5));
  }
  V floor = mad(o, Y, 1.25f);
  quad(f, sub(sub(floor, x), z), sub(add(floor, x), z), add(add(floor, x), z),
      add(sub(floor, x), z), Y, part(STEAM_RUBBLE, GRAIN_X, 210));
  float frames = clamp((u - .50f) / .22f, 0, 1) * (teeth + 1),
        roofs = clamp((u - .70f) / .30f, 0, 1) * teeth;
  for (int j = 0; j < teeth; j++) {
    V a = add(mad(o, X, -1 + 2.f * j / teeth), mul(Y, 9.5f)), b = mad(a, X, 2.f / teeth),
      t = mad(a, Y, 5.2f);
    float wood = clamp(frames - j, 0, 1), over = clamp(roofs - j, 0, 1);
    if (wood <= 0)
      continue;
    for (int q = 0; q <= 4 && over < 1; q++) { // posts, rafters, the beam they lie on
      V m = mul(Z, -.98f + .49f * q), low = add(a, m), top = mad(low, Y, 5 * wood);
      beam(f, low, top, .45f, timber), beam(f, top, mix(top, add(b, m), wood), .45f, timber);
    }
    if (over < 1)
      beam(f, sub(mad(a, Y, 5 * wood), Z), add(mad(a, Y, 5 * wood), Z), .45f, timber),
          beam(f, sub(a, Z), add(a, Z), .5f, timber);
    if (over <= 0)
      continue;
    V n = norm(cross(nz, sub(b, t))), low = mix(b, t, over); // the slates go on from the eaves up
    if (n.y < 0)
      n = mul(n, -1);
    quad(f, sub(low, Z), sub(b, Z), add(b, Z), add(low, Z), n, slate);
    if (over >= 1) {
      face(f, sub(a, Z), add(a, Z), add(t, Z), sub(t, Z), mul(nx, -1), 0, 2 * h->deep, 0, 5.2f, 990,
          glass);
      tri(f, sub(a, Z), sub(b, Z), sub(t, Z), mul(nz, -1), mul(nz, -1), mul(nz, -1), v3(0, 20, 950),
          v3(1, 20, 950), v3(0, 22, 950), brick);
      tri(f, add(a, Z), add(b, Z), add(t, Z), nz, nz, nz, v3(0, 20, 950), v3(1, 20, 950),
          v3(0, 22, 950), brick);
    }
  }
}
static void hall(Frame *f, int i) {
  const Hall *h = &halls[i];
  V X = mul(level(h->turn), h->wide), Z = mul(beside(level(h->turn)), h->deep);
  float ready = at(28, 1) + h->born * BEAT + .75f, from = ready - 1.05f;
  if (i == 8 || i == 9)
    from = fmaxf(from, earth_there(v3(h->x, 0, h->z), X, Z) + .15f);
  float work = under_way(from, fmaxf(ready, from + 1)),
        built = life(at(28, 1) + h->born * BEAT, .8f, WORKS_GONE + i % 3 * BEAT, 1),
        y = ground_at(h->x, h->z) - 1;
  // first the walls, then the saw on them
  float up = clamp(1.7f * built, 0, 1), lid = clamp((built - .55f) / .45f, 0, 1.15f);
  if (work <= 0 || (work >= 1 && up <= 0) || !seen(f, v3(h->x, y + 5, h->z), 48))
    return;
  V o = v3(h->x, y, h->z), nz = norm(Z);
  if (work < 1) {
    hall_rises(f, i, o, X, Z, work);
    return;
  }
  Part brick = part(STEAM_BRICK, GRAIN_X, 950 + i), slate = part(STEAM_SLATE, GRAIN_X, 950 + i),
       glass = part(STEAM_COACH, GRAIN_Y, 0);
  // dark inside while it is open
  block(f, o, X, Z, 9.5f * up, 0, 950 + i, brick, lid > 0 ? slate : part(STEAM_IRON, GRAIN_X, 1));
  if (lid <= 0)
    return;
  int teeth = 6;
  for (int k = 0; k < teeth; k++) { // the saw: a steep side of glass, a long side of slate
    V a = add(mad(o, X, -1 + 2.f * k / teeth), v3(0, 9.5f * up, 0)), b = mad(a, X, 2.f / teeth),
      t = add(a, v3(0, 5.2f * lid, 0)), nx = norm(X);
    V n = norm(cross(nz, sub(b, t)));
    if (n.y < 0)
      n = mul(n, -1);
    quad(f, sub(t, Z), sub(b, Z), add(b, Z), add(t, Z), n, slate);
    face(f, sub(a, Z), add(a, Z), add(t, Z), sub(t, Z), mul(nx, -1), 0, 2 * h->deep, 0, 5.2f, 990,
        glass);
    tri(f, sub(a, Z), sub(b, Z), sub(t, Z), mul(nz, -1), mul(nz, -1), mul(nz, -1), v3(0, 20, 950),
        v3(1, 20, 950), v3(0, 22, 950), brick);
    tri(f, add(a, Z), add(b, Z), add(t, Z), nz, nz, nz, v3(0, 20, 950), v3(1, 20, 950),
        v3(0, 22, 950), brick);
  }
}

// the gasholder, the water tower, the heaps of slag
static void gasholder(Frame *f, float x, float z, float born) {
  float up = life(born, .7f, WORKS_GONE + .8f, 1.2f), r = 14.5f;
  V o = v3(x, ground_at(x, z) - 1, z), Y = v3(0, 1, 0);
  if (up <= 0 || !seen(f, add(o, v3(0, 14, 0)), 28))
    return;
  Part steel = part(STEAM_IRON, GRAIN_Y, 1), bell = part(STEAM_BRICK, GRAIN_Y, 903),
       dome = part(STEAM_SLATE, GRAIN_X, 903);
  // the bell rises as the gas comes
  float full = (8 + 9 * smooth(born + .4f, born + 7, now.T)) * up;
  barrel(f, o, mad(o, Y, full * .55f), r, r, 22, 0, 903, bell);
  barrel(f, mad(o, Y, full * .55f), mad(o, Y, full), r * .955f, r * .955f, 22, 0, 903, bell);
  barrel(f, mad(o, Y, full), mad(o, Y, full + 1.7f), r * .955f, r * .5f, 22, 1, 903, dome);
  for (int i = 0; i < 12; i++) {
    float a = 6.2831853f * i / 12, b = 6.2831853f * (i + 1) / 12, h = 22 * up;
    V p = add(o, v3(1.09f * r * cosf(a), 0, 1.09f * r * sinf(a))),
      q = add(o, v3(1.09f * r * cosf(b), 0, 1.09f * r * sinf(b)));
    beam(f, p, mad(p, Y, h), .75f, steel);
    for (int k = 1; k <= 3; k++)
      beam(f, mad(p, Y, h * k / 3 - .3f), mad(q, Y, h * k / 3 - .3f), .42f, steel);
    beam(f, mad(p, Y, h * 2 / 3), mad(q, Y, h - .3f), .2f, steel);
    beam(f, mad(q, Y, h * 2 / 3), mad(p, Y, h - .3f), .2f, steel);
  }
}
static void water_tower(Frame *f, float x, float z, float born) {
  float up = life(born, .5f, WORKS_GONE + .3f, 1);
  V o = v3(x, ground_at(x, z) - 1, z), Y = v3(0, 1, 0);
  if (up <= 0 || !seen(f, add(o, v3(0, 13, 0)), 18))
    return;
  Part steel = part(STEAM_IRON, GRAIN_Y, 1);
  for (int i = 0; i < 8; i++) {
    float a = 6.2831853f * i / 8, b = 6.2831853f * (i + 1) / 8;
    V p = add(o, v3(5.2f * cosf(a), 0, 5.2f * sinf(a))),
      t = add(o, v3(4 * cosf(a), 16 * up, 4 * sinf(a)));
    V q = add(o, v3(5.2f * cosf(b), 0, 5.2f * sinf(b))),
      s = add(o, v3(4 * cosf(b), 16 * up, 4 * sinf(b)));
    beam(f, p, t, .5f, steel);
    beam(f, mix(p, t, .5f), mix(q, s, .5f), .3f, steel);
    beam(f, mix(p, t, .5f), s, .2f, steel);
  }
  barrel(f, mad(o, Y, 15.5f * up), mad(o, Y, 21.5f * up), 5.1f, 5.3f, 14, 0, 902,
      part(STEAM_BRICK, GRAIN_Y, 902));
  barrel(f, mad(o, Y, 21.5f * up), mad(o, Y, 25 * up), 5.9f, .2f, 14, 0, 902,
      part(STEAM_SLATE, GRAIN_Y, 902));
}
static void slag(Frame *f, float x, float z, float r, float h, int k) {
  float up = life(at(28, 2) + k * BEAT, 1.6f, WORKS_GONE, 1.5f);
  if (up <= 0 || !seen(f, v3(x, 8, z), r + 6))
    return;
  V top = v3(x + .2f * r, ground_at(x, z) + h * up, z);
  for (int i = 0; i < 14; i++) {
    float a = 6.2831853f * i / 14, b = 6.2831853f * (i + 1) / 14,
          ra = r * (.86f + .3f * rnd(i, k, 81)), rb = r * (.86f + .3f * rnd((i + 1) % 14, k, 81));
    V p = v3(x + ra * cosf(a), 0, z + ra * sinf(a)), q = v3(x + rb * cosf(b), 0, z + rb * sinf(b));
    p.y = ground_at(p.x, p.z) - 1, q.y = ground_at(q.x, q.z) - 1;
    V n = norm(cross(sub(q, p), sub(top, p)));
    if (n.y < 0)
      n = mul(n, -1);
    tri(f, p, q, top, n, n, n, p, q, top, part(STEAM_RUBBLE, GRAIN_Y, 200 + k));
  }
}

// ---- rows of brick houses along the road -------------------------------------------------------
// Four rows on each side, built in lots of a few houses with one height each; the back rows bend a
// little
#define HOUSES 34
#define CHURCH_Z -676.f
static float row_bend(int side, int row, float z) {
  return row ? 2.6f * sinf(z / 47 + 2.3f * row + side) : 0;
}
BrickPlace steam_brick_place(int side, int row, int j) {
  BrickPlace p = {.id = 1000 + (side + 1) * 200 + row * 40 + j,
      .lot = 3000 + (side + 1) * 200 + row * 40 + (j + row * 2 + (side > 0)) / 4,
      .z = -840 + PLOT * j};
  p.x = side * (23.5f + 21 * row + row_bend(side, row, p.z) + 1.3f * rnd(p.lot, 4, 7));
  p.deep = 4.4f + .9f * rnd(p.lot, 3, 8), p.gable = rnd(p.id, 7, 7) < .2f;
  return p;
}
// How the quarter goes: the windows go out one after the other, boards and scaffolding climb up,
// then the roof is taken off, then storey by storey from the top, the lowest courses piece by
// piece. Then the ground is empty, and the first steel comes.
#define DOWN_TAKES 1.25f
static float steel_comes(int side, float z) { // the first post on the ground of the house at z
  float first = 1e9f;
  for (int lot = 0; lot < CITY_LOTS; lot++) { // between two blocks 14 m are free, half on each side
    float from = CITY_FIRST_Z + CITY_LOT * lot + (lot & 1 ? 0 : 7), to = from + CITY_LOT - 7;
    if (z + .5f * PLOT > from && z - .5f * PLOT < to)
      first = fminf(first, city_lot_born(side, lot));
  }
  return (first < 1e8f ? first : city_lot_born(side, 0)) - BEAT;
}
static float house_goes(int side, int row, float z, int lot) {
  float early = row > 1 ? .3f * rnd(lot, 2, 7) : 0;
  return steel_comes(side, z) - .4f - DOWN_TAKES - early;
}
// id: of one_house(). Has the light behind this window gone out?
static int house_dark(int id, int window) {
  int k = id - 1000, side = k / 200 - 1, row = k % 200 / 40, j = k % 40;
  if (now.T < 83.5f || k < 0 || k >= 600)
    return 0;
  BrickPlace p = steam_brick_place(side, row, j);
  return now.T > house_goes(side, row, p.z, p.lot) - .95f + .6f * rnd(id, window, 90);
}
#define LAST_WALL 1.6f // the height that comes down piece by piece
static float house_rest(float q) { return clamp((q - .74f) / .26f, 0, 1); }
// from a to b; rest: 0 whole .. 1 gone
static void last_wall(Frame *f, V a, V b, V n, float rest, int id, Part wall) {
  const int pieces = len(sub(b, a)) > 10 ? 4 : 3;
  float wide = len(sub(b, a)) / pieces;
  for (int i = 0; i < pieces; i++) {
    float late = .7f * rnd(id, floori(10 * fabsf(n.x) + 20 * n.z) + i, 93);
    float t = 4 * clamp(1.7f * rest - late, 0, 1);
    float courses = floorf(t) + smooth(.4f, 1, t - floorf(t));
    float h = .5f + (LAST_WALL - .5f) * (1 - .25f * courses) - .1f * smooth(3.4f, 4, t);
    V p = mix(a, b, (float)i / pieces), q = mix(a, b, (i + 1.f) / pieces), up = v3(0, h, 0);
    if (t < 4)
      face(f, p, q, add(q, up), add(p, up), n, wide * i, wide * (i + 1), 0, h, id, wall);
  }
}
static void house_dust(Frame *f, V o, V X, V Z, float rest, int id) { // where the last courses fall
  for (int i = 0; i < 5; i++) {
    float age = 1.5f * rest - .5f * rnd(id, i, 94);
    if (age <= 0 || age >= 1)
      continue;
    V p = mad(mad(o, X, 1.8f * rnd(id, i, 95) - .9f), Z, i & 1 ? 1 : -1);
    p.y += .9f + 1.1f * age;
    float much = .26f * smooth(0, .2f, age) * (1 - smooth(.35f, 1, age));
    powder(f, p, .7f + 1.5f * sqrtf(age), much, (id * 5 + i) & 1023, 0);
  }
}
// q: 0 whole .. 1 gone
static void half_a_house(Frame *f, V o, V X, V Z, float h, float eaves, float ridge, float q,
    int id, Part wall, Part roof) {
  const Part inside = part(STEAM_IRON, GRAIN_X, 0), timber = part(STEAM_IRON, GRAIN_X, 14);
  V up = v3(0, h, 0), nx = norm(X), nz = norm(Z), Y = v3(0, 1, 0), a = sub(sub(o, X), Z),
    b = sub(add(o, X), Z), c = add(add(o, X), Z), d = add(sub(o, X), Z);
  float wx = 2 * len(X), wz = 2 * len(Z), bare = clamp(q / .20f, 0, 1),
        rafters = clamp((q - .22f) / .16f, 0, 1);
  const float rest = fminf(1, house_rest(q) * (1 + .5f * rnd(id, 1, 96))); // some are quicker
  if (rest > 0) {
    last_wall(f, a, b, mul(nz, -1), rest, id, wall), last_wall(f, b, c, nx, rest, id, wall);
    last_wall(f, c, d, nz, rest, id, wall), last_wall(f, d, a, mul(nx, -1), rest, id, wall);
    V low = v3(0, lerp(LAST_WALL - .3f, .62f, smooth(0, .4f, rest)), 0);
    V cut = mul(X, 2 * smooth(.15f, .95f, rest)); // the floor goes from one end to the other
    quad(f, add(add(a, cut), low), add(b, low), add(c, low), add(add(d, cut), low), Y, inside);
    house_dust(f, o, X, Z, rest, id);
    return;
  }
  face(f, a, b, add(b, up), add(a, up), mul(nz, -1), 0, wx, 0, h, id, wall),
      face(f, b, c, add(c, up), add(b, up), nx, 0, wz, 0, h, id, wall);
  face(f, c, d, add(d, up), add(c, up), nz, 0, wx, 0, h, id, wall),
      face(f, d, a, add(a, up), add(d, up), mul(nx, -1), 0, wz, 0, h, id, wall);
  V low = v3(0, h - .3f, 0);
  quad(f, add(a, low), add(b, low), add(c, low), add(d, low), Y, inside);
  if (h < eaves || rafters >= 1)
    return;
  V r0 = add(sub(o, X), v3(0, h + ridge, 0)), along = mul(X, 2);
  float slope = sqrtf(.25f * wz * wz + ridge * ridge);
  if (bare < 1) // the slates go from one end to the other
    for (int e = -1; e <= 1; e += 2) {
      V foot = add(e < 0 ? a : d, up), n = norm(add(mul(nz, e * ridge), v3(0, .5f * wz, 0))),
        lift = mul(n, .15f);
      V p0 = add(mad(foot, along, bare), lift), p1 = add(add(foot, along), lift),
        q0 = add(mad(r0, along, bare), lift), q1 = add(add(r0, along), lift);
      face(f, p0, p1, q1, q0, n, wx * bare, wx, 0, slope, id, roof);
    }
  for (int i = 0; i <= 5; i++) // the rafters, then they too, one after the other
    if (i / 5.f >= rafters) {
      V at_ = mul(along, i / 5.f), top = add(r0, at_);
      beam(f, add(add(a, up), at_), top, .2f, timber),
          beam(f, add(add(d, up), at_), top, .2f, timber);
    }
  beam(f, mad(r0, along, rafters), add(r0, along), .24f, timber);
}
// before a front: poles, rails, boards between them; out: from the middle of the house to its front
static void scaffold(Frame *f, V o, V out, float high, int id) {
  const Part pole = part(STEAM_IRON, GRAIN_Y, 14);
  V foot = add(o, mul(out, 1 + 1.1f / len(out))), Z = v3(0, 0, PLOT / 3), n = norm(out);
  if (high < .2f)
    return;
  for (int i = 0; i < 3; i++)
    beam(f, mad(foot, Z, i - 1.5f), add(mad(foot, Z, i - 1.5f), v3(0, high, 0)), .16f, pole);
  for (int k = 0; k * 3.2f < high; k++) {
    float y = 3.2f * k, top = fminf(high, y + 2.7f);
    if (k)
      beam(f, add(mad(foot, Z, -1.5f), v3(0, y, 0)), add(mad(foot, Z, 1.5f), v3(0, y, 0)), .16f,
          pole);
    for (int i = 0; i < 3; i++)
      if (rnd(id * 9 + k, i, 91) < .72f && top > y + .3f) {
        V p = add(mad(mad(foot, Z, i - 1.44f), n, -.15f), v3(0, y + .2f, 0)), q = mad(p, Z, .88f),
          h = v3(0, top - y - .2f, 0);
        // pale new wood and old
        quad(f, p, q, add(q, h), add(p, h), n,
            part(STEAM_IRON, GRAIN_X, rnd(id * 9 + k, i, 92) < .45f ? 14 : 19));
      }
  }
}

static float sways(float e, float a) {
  return sinf(1.5f * e + a) + .45f * sinf(3.3f * e + 2.3f * a);
}
// The smoke of a hearth, drawn like steam_wisp(). At `gone` the fire is out: no new smoke,
// the rest drifts off and thins
static void hearth(Frame *f, V foot, float size, float born, float gone, int id) {
  const float T = now.T, lasts = 5, out = T - gone, dying = 1 - smooth(.2f, 1.5f, out);
  if (T < born || dying <= 0 || !seen(f, add(foot, v3(4 * size, 7 * size, 0)), 11 * size))
    return;
  const float far = len(sub(foot, f->cam.o));
  const float pixel = far / f->cam.f * f->cam.cy / 540; // metres to a pixel of 1080p
  const int steps = size / pixel > 9 ? 56 : 32, strands = size / pixel > 5 ? 5 : 3;
  const V aside = norm(v3(f->cam.R.x, 0, f->cam.R.z)), wind = {.940f, 0, .342f};
  for (int k = 0; k < strands; k++) {
    V last0 = foot, last1 = foot;
    float width0 = 0;
    for (int i = 0; i <= steps; i++) {
      float u = (float)i / steps, a = lasts * u * (.35f + .65f * u);
      float e = (T - a) * .62f, own = id * 1.7f + k * 2.4f, curl = .24f * a + .030f * a * a;
      float apart = k ? .10f * a + .22f * a * a / (1 + .25f * a) : 0;
      V p = add(foot, mul(wind, size * (.25f * a + .20f * a * a)));
      p.y += size * 4.4f * powf(a, .80f);
      p = mad(p, aside, size * (curl * sways(e, id * 1.7f) + .45f * apart * sways(.8f * e, own)));
      p.y += size * .6f * curl * sways(e + 1.1f, id * 2.9f);
      p.y += size * .35f * apart * sways(.9f * e + 2, own + 1);
      float beat = e * (1.5f + .23f * k) + 7.3f * k, n = floorf(beat), in = beat - n;
      float luck = rnd((int)n & 4095, 40 * (id & 255) + k, 79);
      int there_ = luck > ((k ? .28f : .10f) + .10f * a) * .45f && T - a > born;
      float ends = smooth(1, .4f, a / (lasts * (1 - .13f * ((k * 3 + id) % 5))));
      if (out > 0)
        ends *= smooth(0, .02f + fminf(.5f, out), a - out);
      float w = there_ * powf(4 * in * (1 - in), .6f) * 2 * size * ends * dying;
      w *= k ? .05f + .045f * a : .07f + .050f * a;
      w = w > .02f * size ? fmaxf(w, .55f * 1.7f * pixel * (out > 0 ? dying : 1)) : 0;
      V q0 = p, q1 = p, to = norm(sub(f->cam.o, p));
      V way = sub(p, mul(add(last0, last1), .5f)), across = cross(way, to);
      across = dot(across, across) > 1e-8f ? norm(across) : aside;
      q0 = mad(p, across, -w), q1 = mad(p, across, w);
      if (i && (w > 0 || width0 > 0)) {
        V l = v3(u, 0, 9);
        Part smoke = part(STEAM_SMOKE, GRAIN_X, 8 * (id & 255) + k);
        tri(f, last0, last1, q1, to, to, to, l, l, l, smoke);
        tri(f, last0, q1, q0, to, to, to, l, l, l, smoke);
      }
      last0 = q0, last1 = q1, width0 = w;
    }
  }
}
static V brick_size(BrickPlace p) { // x: to the eaves, y: from there to the ridge
  float tall = rnd(p.id, 8, 7) < .06f ? 4 : 0, low = 5.6f + 1.5f * floorf(3 * rnd(p.lot, 1, 8));
  return v3(low + .5f * rnd(p.id, 6, 7) + tall, 2.9f + 1.5f * rnd(p.lot, 2, 8), 0);
}
// Does the slope of its own roof cut the window at u, y?
static int gable_cuts(int id, V n, float u, float y) {
  int k = id - 1000, side = k / 200 - 1, row = k % 200 / 40;
  if (k < 0 || k >= 600)
    return 0;
  BrickPlace p = steam_brick_place(side, row, k % 40);
  if ((p.gable ? fabsf(n.x) : fabsf(n.z)) < .5f)
    return 0;
  V size = brick_size(p);
  float half = p.gable ? .5f * PLOT : p.deep, middle = 3.1f * (floorf(u / 3.1f) + .5f);
  float edge = (fabsf(middle - half) + .68f) / half, sill = 3.2f * (floorf(y / 3.2f) + .3f);
  return size.x + (size.y + (p.gable ? 2.2f : 0)) * (1 - edge) < sill + 1.54f + .5f;
}
// is the window at u on the ground floor behind a shop, or half behind it?
static int under_shop(int id, V n, float u) {
  int k = id - 1000, side = k / 200 - 1, j = k % 200;
  if (k < 0 || k >= 600 || j >= 40 || n.x * side > -.5f)
    return 0;
  float w = steam_shop(side, j), middle = 3.1f * (floorf(u / 3.1f) + .5f);
  return w > 0 && fabsf(middle - .5f * PLOT) < w + .2f + .87f;
}
static void one_house(Frame *f, int side, int row, int j) {
  const BrickPlace at_ = steam_brick_place(side, row, j);
  const int id = at_.id, lot = at_.lot, gable = at_.gable;
  const float x = at_.x, z = at_.z, deep = at_.deep, T = now.T;
  if (side > 0 && (row == 1 || row == 2) && fabsf(z - CHURCH_Z) < 15)
    return;
  if (river_at(x, z) < 30 || z > -445 || (side < 0 && row == 3 && z < -590) ||
      (row && rnd(id, 5, 7) < .07f) || (j + 3 * row) % 12 == 11)
    return; // lanes and yards between them
  // on the beat a slice of the quarter stands up, house by house, the near ones last
  float slice = 7.99f * clamp((-440 - z) / 400, 0, 1) * .8f + 1.2f * (3 - row) * .5f;
  float born = at(28, 1) + BEAT * floorf(slice) + .08f * (j % 4) + (side < 0 ? .04f : 0),
        up = rise(born, .32f);
  float goes = house_goes(side, row, z, lot), q = clamp((T - goes) / DOWN_TAKES, 0, 1);
  if (up <= 0)
    return;
  const V size = brick_size(at_);
  const float eaves = size.x, ridge = size.y;
  V o = v3(x, ground_at(x, z) - .5f, z);
  Part wall = part(STEAM_BRICK, GRAIN_X, id), roof = part(STEAM_SLATE, GRAIN_Y, id);
  float top = (eaves + ridge) * up, end = rnd(id, 9, 7) < .5f ? -1 : 1;
  V stack = add(o, v3(gable ? 1.5f * end : .4f * end, top - .9f, gable ? 3.6f * end : 4.9f * end));
  if (rnd(id, 15, 7) < .24f && up > .98f && T < 91 && nearest(x, 10, z) <= 75) {
    V pot = add(stack, v3(0, 3.1f, 0));
    hearth(f, pot, .55f + .275f * rnd(id, 16, 7), born + .6f, goes - .6f, id);
  }
  if (q >= 1 || !seen(f, v3(x, 6, z), 14))
    return;
  // a gable turns to the street
  V X = gable ? v3(deep + .4f, 0, 0) : v3(0, 0, .5f * PLOT),
    Z = gable ? v3(0, 0, .5f * PLOT) : v3(deep, 0, 0);
  float high = eaves * up, peak = (ridge + (gable ? 2.2f : 0)) * up;
  if (q <= 0)
    house(f, o, X, Z, high, peak, id, wall, roof);
  else {
    float storeys = ceilf((eaves - LAST_WALL) / 3.2f);
    float s = clamp((q - .38f) / .36f, 0, 1) * storeys, k = floorf(s);
    high = fmaxf(LAST_WALL, eaves - 3.2f * (k + smooth(0, .6f, s - k)));
    half_a_house(f, o, X, Z, high, eaves, peak, q, id, wall, roof);
    high *= 1 - house_rest(q); // so far down is what leans on it
  }
  float boards_ = fminf((eaves + 1) * smooth(goes - .75f, goes - .1f, T), high + 1 - house_rest(q));
  if (T > goes - .75f && row < 2 && nearest(x, 10, z) < 160)
    scaffold(f, o, v3(-side * (deep + (gable ? .4f : 0)), 0, 0), boards_, id);
  float shaft = 1.5f * (1 - smooth(0, .15f, q)); // the chimney goes first
  if (shaft > 0)
    box(f, add(stack, v3(0, shaft - .6f, 0)), v3(.45f, 0, 0), v3(0, shaft, 0),
        v3(0, 0, .95f + .4f * rnd(id, 10, 7)), wall);
  if (nearest(x, 10, z) > 75)
    return;
  if (q <= 0)
    for (int i = -1; i <= 1; i++) // pots
      barrel(f, add(stack, v3(0, 2.4f, .6f * i)), add(stack, v3(0, 3.1f, .6f * i)), .19f, .15f, 6,
          0, 902, part(STEAM_BRICK, GRAIN_Y, 902));
  if (!gable && row < 2 && rnd(id, 11, 7) < .45f && q <= 0) { // a dormer to the road
    V d =
        add(o, v3(-side * deep * .55f, (eaves + ridge * .30f) * up, 2.2f * (rnd(id, 12, 7) - .5f)));
    house(f, d, v3(1.1f, 0, 0), v3(0, 0, .95f), 1.5f * up, .8f * up, id, wall, roof);
  }
  if (row == 0) { // plinth, bay or step, and a sill of pale stone under the eaves
    Part stone = part(STEAM_DECK, GRAIN_X, 3);
    if (q < .40f)
      box(f, add(o, v3(-side * deep, eaves * up - .25f, 0)), v3(.22f, 0, 0), v3(0, .16f, 0),
          v3(0, 0, .5f * PLOT), stone);
    // a bay over the window farthest from the door
    if (rnd(id, 13, 7) < .4f && high > .1f && steam_shop(side, j) <= 0)
      block(f, add(o, v3(-side * (deep + .55f), 0, -4.35f * steam_front_runs(at_))), v3(.6f, 0,
          0), v3(0, 0, 1.4f), fminf(3.9f * up, high), 0, id, wall, roof);
  }
  float yard = up * (1 - smooth(.3f, .9f, q));
  if (row < 3 && rnd(id, 14, 7) < .5f && yard > 0) { // yard wall and shed behind
    float back = side * (deep + 4.2f);
    box(f, add(o, v3(back, 1.2f * yard, 0)), v3(.18f, 0, 0), v3(0, 1.2f * yard, 0),
        v3(0, 0, .5f * PLOT), part(STEAM_BRICK, GRAIN_X, 904));
    house(f, add(o, v3(back - side * 1.7f, 0, 3 * end)), v3(0, 0, 1.3f), v3(1.3f, 0, 0),
        2.2f * yard, .9f * yard, 904, part(STEAM_BRICK, GRAIN_X, 904), roof);
  }
}
static void church(Frame *f) {
  float up = life(at(29, 4), .6f, city_front_born(CHURCH_Z) - .2f, .9f);
  V o = v3(67, ground_at(67, CHURCH_Z) - .5f, CHURCH_Z), t = add(o, v3(-19, 0, 0)), Y = v3(0, 1, 0);
  if (up <= 0 || !seen(f, add(t, v3(0, 18, 0)), 30))
    return;
  Part wall = part(STEAM_BRICK, GRAIN_X, 905), roof = part(STEAM_SLATE, GRAIN_Y, 905),
       stone = part(STEAM_DECK, GRAIN_X, 5);
  house(f, o, v3(15, 0, 0), v3(0, 0, 5.5f), 9 * up, 8 * up, 905, wall, roof);
  for (int e = -1; e <= 1; e += 2)
    for (int i = 0; i < 6; i++)
      block(f, add(o, v3(-12.5f + 5 * i, 0, 6 * e)), v3(.5f, 0, 0), v3(0, 0, .8f), 7.5f * up, 20,
          905, wall, stone);
  block(f, t, v3(3.6f, 0, 0), v3(0, 0, 3.6f), 21 * up, 0, 906, part(STEAM_BRICK, GRAIN_X, 906),
      stone);
  box(f, mad(t, Y, 21 * up), v3(4, 0, 0), v3(0, .35f, 0), v3(0, 0, 4), stone);
  barrel(f, mad(t, Y, 21 * up), mad(t, Y, 40 * up), 3.5f, .05f, 8, 0, 905, roof);
  for (int i = 0; i < 4; i++)
    barrel(f, add(t, v3(i & 1 ? 3.3f : -3.3f, 21 * up, i & 2 ? 3.3f : -3.3f)),
        add(t, v3(i & 1 ? 3.3f : -3.3f, 25.5f * up, i & 2 ? 3.3f : -3.3f)), .7f, .03f, 6, 0, 905,
        stone);
}
// seen from above at T 85 to 87: arched, with a lantern of vents, boards along its sides and a pole
// to the wire
static void tram_roof(Frame *f, V o, float way) {
  // across, up
  static const float edge[9][2] = {{-1.34f, 0}, {-1.24f, .20f}, {-.98f, .33f}, {-.62f, .41f},
      {0, .45f}, {.62f, .41f}, {.98f, .33f}, {1.24f, .20f}, {1.34f, 0}};
  Part tin = part(STEAM_IRON, GRAIN_X, 2), dark = part(STEAM_IRON, GRAIN_X, 9),
       board = part(STEAM_IRON, GRAIN_X, 6);
  const V Z = {0, 0, 4.95f}, X = {1, 0, 0}, Y = {0, 1, 0};
  for (int i = 0; i < 8; i++) {
    V a = add(o, v3(edge[i][0], edge[i][1], 0)), b = add(o, v3(edge[i + 1][0], edge[i + 1][1], 0)),
      n = norm(v3(edge[i][1] - edge[i + 1][1], edge[i + 1][0] - edge[i][0], 0));
    quad(f, sub(a, Z), sub(b, Z), add(b, Z), add(a, Z), n, tin);
    for (int e = -1; e <= 1; e += 2) // its two ends
      quad(f, mad(a, Z, (float)e), mad(b, Z, (float)e),
          mad(add(o, v3(b.x - o.x, -.14f, 0)), Z, (float)e),
          mad(add(o, v3(a.x - o.x, -.14f, 0)), Z, (float)e), v3(0, 0, (float)e), dark);
  }
  for (int i = -3; i <= 3; i++) // ribs over the tin
    if (i)
      for (int k = 1; k < 7; k++)
        beam(f, add(o, v3(edge[k][0], edge[k][1] + .02f, 1.45f * i)),
            add(o, v3(edge[k + 1][0], edge[k + 1][1] + .02f, 1.45f * i)), .09f, dark);
  // the lantern, its lid and its vents
  box(f, add(o, v3(0, .55f, 0)), mul(X, .42f), mul(Y, .14f), v3(0, 0, 3.9f), dark);
  box(f, add(o, v3(0, .72f, 0)), mul(X, .54f), mul(Y, .04f), v3(0, 0, 4.05f), tin);
  for (int i = -2; i <= 2; i++)
    barrel(f, add(o, v3(0, .74f, 1.6f * i + .5f)), add(o, v3(0, .98f, 1.6f * i + .5f)), .22f, .15f,
        8, 1, 1, dark);
  for (int e = -1; e <= 1; e += 2) // painted boards that stand at the eaves
    box(f, add(o, v3(1.30f * e, .16f, 0)), mul(X, .04f), mul(Y, .22f), v3(0, 0, 3.2f), board);
  // the pole trails; the wire runs on over the road
  V foot = add(o, v3(0, .76f, -.4f * way)), shoe = add(o, v3(0, 2.15f, -4.6f * way));
  beam(f, foot, shoe, .09f, dark);
  box(f, shoe, mul(X, .10f), mul(Y, .08f), v3(0, 0, .2f), dark);
  const Pen thin = {.min = .7f};
  V w = add(shoe, v3(0, .1f, 0)), c = v3(.13f, .09f, .20f);
  line(f, add(w, v3(0, 0, -7)), add(w, v3(0, .05f, 42)), .035f, c, thin);
}
#define TRAMS_RUN 77.f // nobody can see the street then
static void tram(Frame *f, float x, float z, float way) { // two decks, all lit
  float up = now.T < TRAMS_RUN ? 0 : 1 - ease(87.6f, 88.2f);
  if (up <= 0 || !seen(f, v3(x, 3, z), 9))
    return;
  V o = v3(x, ground_at(x, z) + .5f - 7 * (1 - up), z);
  Part side = part(STEAM_COACH, GRAIN_X, 79), dark = part(STEAM_IRON, GRAIN_X, 9),
       roof = part(STEAM_IRON, GRAIN_X, 2);
  block(f, o, v3(0, 0, 4.6f), v3(1.15f, 0, 0), 4.1f, 0, 120, side, roof);
  tram_roof(f, add(o, v3(0, 4.12f, 0)), way);
  box(f, add(o, v3(0, -.1f, 0)), v3(.9f, 0, 0), v3(0, .35f, 0), v3(0, 0, 2.6f), dark);
  V lamp = add(o, v3(0, 1.0f, 4.65f * way));
  barrel(
      f, lamp, add(lamp, v3(0, 0, .2f * way)), .24f, .24f, 8, 1, 1, part(STEAM_LAMP, GRAIN_X, 2));
}
static void terraces(Frame *f) {
  for (int side = -1; side <= 1; side += 2)
    for (int row = 0; row < 4; row++)
      for (int j = 0; j < HOUSES; j++)
        one_house(f, side, row, j);
}

// ---- gas lamps along the old road: a pair each half beat from 33.1 on ---------------------------
float steam_gaslight(V p, V n) {
  float T = now.T, best = 0;
  if (T < at(33, 1) || T > 88 || fabsf(p.x) > 34 || p.z > -440 || p.z < -860)
    return 0;
  int i = floori((p.z + 842) / GAS_STEP + .5f);
  for (int k = i - 1; k <= i + 1; k++)
    if (k >= 0 && k < GAS_PAIRS && T > gas_born(k) && T < gas_gone(k) + .3f) {
      float up = life(gas_born(k), .3f, gas_gone(k), .3f); // as the lamp itself, see gas_lamps()
      for (int e = -1; e <= 1; e += 2) {
        V d = v3(GAS_X * e - p.x, 3.8f + 1 - p.y, gas_z(k) - p.z);
        float r2 = dot(d, d), facing = dot(d, n) / sqrtf(r2 + .01f);
        best = fmaxf(best,
            (.25f + .75f * fmaxf(0, facing)) * smooth(-.15f, .15f, facing) * up / (1 + r2 / 70));
      }
    }
  return clamp(1.45f * best, 0, 1) * smooth(8.5f, 3.5f, p.y - 2);
}
// what a lamp adds to a finished colour, in two hard steps
static V in_gaslight(const Spot *s, V dark, V own) {
  float g = steam_gaslight(s->p, s->n) + .07f * s->jn;
  return g < .22f ? dark
                  : mix(dark, mulv(own, g > .5f ? v3(1.20f, .82f, .46f) : v3(.86f, .54f, .42f)),
                        g > .5f ? .75f : .5f);
}
// The middle of a lantern; at the end it flies to the new street lamp
static V gas_light(int i, int e, float *big) {
  V p = v3(GAS_X * e, ground_at(GAS_X * e, gas_z(i)) + 3.8f, gas_z(i));
  float way = ease(gas_gone(i), gas_gone(i) + GAS_FLIES);
  *big = 1 - .75f * way;
  if (way <= 0)
    return p;
  float number = clamp(roundf((p.z + 832) / CITY_LAMP_STEP), 0, CITY_LAMPS - 1);
  float lamp = number * CITY_LAMP_STEP - 832;
  V to = v3(13.7f * e, ground_at(16.5f * e, lamp) + 9.3f, lamp);
  p = mix(p, to, way), p.y += 1.6f * sinf(3.1416f * way);
  return p;
}
static void gas_lamps(Frame *f) {
  float T = now.T;
  for (int i = 0; i < GAS_PAIRS; i++)
    for (int e = -1; e <= 1; e += 2) {
      float z = gas_z(i), x = GAS_X * e, up = life(gas_born(i), .3f, gas_gone(i), .3f), big_;
      if (T < gas_born(i) || T >= gas_gone(i) + GAS_FLIES || !seen(f, v3(x, 3, z), 14))
        continue;
      V o = v3(x, ground_at(x, z), z), Y = v3(0, 1, 0);
      // its light on the ground: single strokes along the road, close and bright beneath it, fewer
      // and redder outwards at last above the asphalt
      float away = len(sub(o, f->cam.o)), big = clamp(away / 60, 1, 3.2f),
            high = lerp(.1f, .3f, smooth(84, 85, T));
      int many = (int)(330 / (big * big) + 40);
      for (int k = 0; k < many && up > .02f; k++) {
        int id = k + 1000 * (2 * i + (e > 0));
        float a = 6.2831853f * rnd(id, 1, 72),
              far = 7.6f * powf(rnd(id, 2, 72), 1.05f) * lerp(.2f, 1, up), luck = rnd(id, 3, 72);
        float half = (.45f + 1.15f * luck) * lerp(1, .75f, far / 7.6f) * big * up,
              w = (.075f + .08f * rnd(id, 4, 72)) * lerp(1.35f, .6f, far / 7.6f) * big * up;
        float px = x + .92f * far * cosf(a), pz = z + 1.25f * far * sinf(a),
              lie = .05f * (rnd(id, 5, 72) - .5f), y = high + .012f * (k % 9);
        V p0 = v3(px - lie * half, 0, pz - half), p1 = v3(px + lie * half, 0, pz + half),
          m = v3(px, ground_at(px, pz) + y, pz);
        p0.y = ground_at(p0.x, p0.z) + y, p1.y = ground_at(p1.x, p1.z) + y;
        V r = v3(w, 0, 0), l = v3(far, luck, 0);
        Part q = part(STEAM_LAMP, GRAIN_X, 7);
        tri(f, p0, sub(m, r), add(m, r), Y, Y, Y, l, l, l, q),
            tri(f, p1, sub(m, r), add(m, r), Y, Y, Y, l, l, l, q);
      }
      const Part iron = part(STEAM_IRON, GRAIN_Y, 1);
      if (T <= gas_gone(i)) {
        barrel(f, o, mad(o, Y, 3.5f * up), .11f, .07f, 6, 0, 1, iron);
        barrel(f, mad(o, Y, 3.5f * up), mad(o, Y, 4.1f * up), .18f, .30f, 6, 1, 1,
            part(STEAM_LAMP, GRAIN_Y, 1));
        barrel(f, mad(o, Y, 4.1f * up), mad(o, Y, 4.5f * up), .36f, .05f, 6, 0, 1, iron);
        continue;
      }
      V p = gas_light(i, e, &big_); // the post is drawn up after it
      V low = mad(p, Y, -.3f * big_), top = mad(p, Y, .3f * big_);
      if (up > .02f)
        barrel(f, mad(low, Y, -3.5f * up), low, .11f, .07f, 6, 0, 1, iron);
      barrel(f, low, top, .18f * big_, .30f * big_, 6, 1, 1, part(STEAM_LAMP, GRAIN_Y, 1));
      barrel(f, top, mad(top, Y, .4f * big_), .36f * big_, .05f, 6, 0, 1, iron);
    }
}

// ---- the part -----------------------------------------------------------------------------------
void steam_world(Frame *f) {
  float T = now.T;
  if (T < at(28, 1)) // its ground comes first, close behind the thrown earth
    steam_works(f);
  if (T < at(28, 1) - .35f || T > 118)
    return;
  if (T < at(28, 1)) { // the first of them are begun
    for (int i = 0; i < COUNT(stacks); i++)
      chimney(f, i);
    for (int i = 0; i < COUNT(halls); i++)
      hall(f, i);
    return;
  }
  if (T < 106) {
    for (int i = 0; i < COUNT(stacks); i++)
      chimney(f, i), smoke(f, i);
    steam_veil(f);
    for (int i = 0; i < COUNT(halls); i++)
      hall(f, i);
    gasholder(f, -126, -692, at(28, 3));
    gasholder(f, -372, -690, at(29, 2));
    gasholder(f, 128, -604, at(28, 4));
    steam_works(f);
    water_tower(f, -108, -648, at(29, 1));
    slag(f, -432, -632, 26, 17, 0);
    slag(f, -468, -676, 22, 13, 2);
    slag(f, -400, -588, 17, 10, 4);
    terraces(f);
    church(f);
    tram(f, -1.9f, -520 - 9.5f * (T - 81), -1);
    tram(f, 1.9f, -795 + 11 * (T - 81), 1); // always well before the lens, which goes low here
    gas_lamps(f);
    steam_street_life(f);
  }
  float red = smooth(67, 71, T) * smooth(86, 80, T); // steam against the evening: rose, not grey
  static const V rose[3] = {{1, .74f, .52f}, {.95f, .52f, .44f}, {.62f, .32f, .46f}};
  for (int t = 0; t < 3; t++)
    f->ink[POWDER_INK][t] = mix(f->ink[POWDER_INK][t], rose[t], red);
  steam_hay(f);
  steam_viaduct(f);
  steam_train(f);
}
void steam_over(Frame *f) {
  steam_works_over(f);
  for (int i = 0; i < GAS_PAIRS; i++) // the glow round each flame
    for (int e = -1; e <= 1; e += 2) {
      float big, up = now.T < gas_gone(i) + GAS_FLIES ? smooth(gas_born(i), gas_born(i) + .3f,
          now.T) : 0;
      V p = gas_light(i, e, &big);
      up *= big;
      if (up > .1f && seen(f, p, 3))
        draw_star(f, p, .5f * up, v3(1, .93f, .70f), v3(1, .62f, .22f));
    }
}

// ---- colours ------------------------------------------------------------------------------------
static V window_light(Spot *s, float r) {
  s->glow = 1;
  return mix(v3(1, .60f, .22f), v3(1, .84f, .46f), r);
}

V steam_paint_brick(const Frame *f, Spot *s) {
  int id = (int)(s->local.z + .5f);
  float u = s->local.x, y = s->local.y;
  V c = mix(v3(.74f, .34f, .25f), v3(.58f, .26f, .24f), rnd(id, 3, 61));
  if (rnd(id, 18, 7) < .13f)
    c = v3(.66f, .47f, .39f); // a rendered front
  c = mul(c, .92f + .16f * rnd(floori(u / 1.7f), floori(y / .8f), id));
  if (id == 900 || id == 901)
    // chimneys: black with soot, a pale band under the mouth
    c = mul(c, y > .84f * 50 && y < .9f * 50 ? 1.3f : .58f);
  if (id >= 900 && id < 910)
    return coat(f, s,
        id == 902 ? v3(.16f, .10f, .14f)
        : id == 903
            ? mix(v3(.58f, .34f, .30f), v3(.46f, .42f, .46f), rnd(floori(u / 3), floori(y / 3), 19))
            : c);
  // of the church: dark before it goes
  int evening = now.night > .2f && now.T < city_front_born(CHURCH_Z) - .9f;
  if (id == 906) { // the church tower: a clock, sound holes, pale corners
    float a = u - 7.2f * floorf(u / 7.2f) - 3.6f, r2 = a * a + (y - 18.2f) * (y - 18.2f);
    if (r2 < 1.7f) {
      if (evening)
        return r2 < .02f || (fabsf(a) < .09f && y > 18.2f) ||
                       (fabsf(y - 18.2f - .4f * a) < .1f && a > 0 && a < .8f)
                   ? v3(.30f, .16f, .12f)
                   : window_light(s, .9f);
      return coat(f, s, v3(.95f, .90f, .78f));
    }
    if (r2 < 2.5f || fabsf(a) > 3.6f - (floori(y / .9f) & 1 ? .75f : .45f))
      return coat(f, s, v3(.88f, .76f, .64f));
    float side = fabsf(fabsf(a) - 1.05f);
    if (y > 10.5f && y < 15.2f - 1.6f * side && side < .6f)
      return coat(f, s, floori(y / .55f) & 1 ? v3(.20f, .16f, .24f) : v3(.42f, .34f, .40f));
    return coat(f, s, c);
  }
  if (id == 905) { // its nave: tall pointed windows
    float a = fabsf(u - 5 * floorf(u / 5) - 2.5f);
    if (y > 2.4f && y < 7.4f - 1.4f * a && a < .95f)
      return evening ? window_light(s, rnd(floori(u / .5f), floori(y / .9f), 22))
                     : coat(f, s, v3(.28f, .26f, .38f));
    return coat(f, s, c);
  }
  float col = u / 3.1f, row = y / 3.2f;
  int i = floori(col), j = floori(row);
  float a = col - i, b = row - j;
  int none = y > 3.2f ? gable_cuts(id, s->n, u, y) : under_shop(id, s->n, u);
  if (!none && y < 9 && a > .28f && a < .72f && b > .3f && b < .78f) {
    if (now.night > .12f + .5f * rnd(id, 20, 62) && now.T < at(42, 1) &&
        rnd(id * 5 + i, j, 62) < (rnd(id, 21, 62) < .62f ? .82f : .14f) &&
        !house_dark(id, 16 * i + j))
      return window_light(s, rnd(i, j, id));
    c = v3(.28f, .26f, .38f);
  } else if (!none && y < 9 && a > .22f && a < .78f && b > .24f && b < .84f) // the frame
    // pale only near by: from afar it would be white scraps
    c = mix(v3(.86f, .76f, .66f), c, id >= 950 && id < 990 ? .85f : smooth(45, 120, s->dist));
  return in_gaslight(s, coat(f, s, c), c);
}
V steam_paint_slate(const Frame *f, Spot *s) {
  int id = s->id;
  V c = id == 903 ? v3(.52f, .56f, .62f)
        : id > 990 && rnd(id, 16, 7) < .22f
            ? v3(.66f, .34f, .28f)
            : mix(v3(.36f, .38f, .52f), v3(.44f, .42f, .50f), rnd(id, 17, 7));
  c = mul(c, .9f + .2f * rnd(id, floori(s->local.y), 63));
  // a light in the attic
  if (now.night > .3f &&
      rnd(id * 3 + floori(s->local.x / 1.6f), floori(s->local.y / 1.9f), 18) < .05f &&
      s->local.y > 1.9f && s->local.y < 3.8f && s->dist < 160 && id > 990 && now.T < at(42, 1) &&
      !house_dark(id, 7)) {
    s->glow = 1;
    return v3(1, .72f, .32f);
  }
  return coat(f, s, c);
}
static V street(float x, float z, V c) { // the paved road between the brick rows, their yards
  float a = fabsf(x);
  float worn = noise(x / 3, z / 11, 69);
  if (a < 6.6f) // setts, worn paler in two tracks
    c = mul(fabsf(a - 2.2f) < .8f ? v3(.66f, .58f, .58f) : v3(.54f, .47f, .52f),
        .90f + .16f * rnd(floori(x / 1.1f + .5f * (floori(z / .8f) & 1)), floori(z / .8f), 67));
  else if (a < 7)
    c = v3(.80f, .72f, .66f); // kerb
  else if (a < 19)
    c = mul(v3(.70f, .60f, .56f), .92f + .14f * rnd(floori(x / 2.2f), floori(z / 2.2f), 70));
  else if (fabsf(fmodf(a - 23.5f + 210, 21) - 10.5f) < 3)
    c = worn > .5f ? v3(.50f, .42f, .44f) : v3(.44f, .37f, .42f);
  else if (worn > .62f)
    c = v3(.42f, .46f, .30f);
  return c;
}

V steam_paint_lamp(const Frame *f, Spot *s) {
  (void)f;
  s->glow = 1;
  if (s->id != 7)
    return v3(1, .86f, .50f);
  // a stroke of light on the road: one colour each
  float far = s->local.x + 2.2f * (s->local.y - .5f);
  return far < 1.5f   ? v3(1, .90f, .58f)
         : far < 3.1f ? v3(1, .72f, .32f)
         : far < 5.0f ? v3(.74f, .40f, .27f)
                      : v3(.46f, .27f, .36f);
}

V steam_floor(const Frame *f, const Spot *s, V c) {
  (void)f;
  float x = s->p.x, z = s->p.z, T = now.T;
  if (T > DARKEST || z < -846 || z > -430)
    return c;
  if (T < at(28, 1)) // of all this only the yard is there, from its own time on
    return steam_works_floor(s, c);
  c = steam_hay_floor(x, z, c);
  if (T < city_front_born(z) && fabsf(x) < 95) { // the paved road between the brick rows, yards
    float gone = at(28, 1) + BEAT * floorf((z + 846) / 55);
    if (T > gone && (fabsf(x) < 19 || !steam_hay_lies(x, z))) {
      c = street(x, z, c);
    }
  }
  // cinders, they run on with a ragged edge; all there at 71
  if (x < -85 && x > -450 && z > -825 && z < -540 &&
      T > at(28, 1) + BEAT * (-(x + 85) / 71 + .5f * noise(x / 9, z / 9, 68)) && T < WORKS_GONE)
    c = mix(v3(.36f, .30f, .36f), v3(.48f, .38f, .38f), rnd(floori(x / 14), floori(z / 9), 68));
  return steam_works_floor(s, c);
}
