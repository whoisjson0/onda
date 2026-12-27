// town.c: the old town: crooked streets full of steep roofs, its market, towers, yards and quays.
// The river's traffic is in town_river.c, the windmills are in town_mills.c.
#include "town.h"
#include "city.h"
#include "build.h"
#include "land.h"
#include "sky.h"

#define MARKET_X 20.f
#define MARKET_Z -160.f
#define ROWS 35.f // from one street to the next: two rows of houses back to back, yards between
#define STREET 6.4f

// ---- the plan: a grid of streets, pushed about so that no street is straight ----------------
static V bent(float x, float z) { // where a place lies in the grid
  float a = noise(x * .011f, z * .011f, 71) - .5f, b = noise(x * .011f + 9, z * .011f, 72) - .5f;
  return v3(x + 46 * a + .22f * z, 0, z + 46 * b - .15f * x);
}

// the place that the bend takes to u, v of the grid: found by steps, 5 come near enough for a
// person
static V street_place(float u, float v, int steps) {
  float x = u, z = v;
  for (int k = 0; k < steps; k++) {
    V q = bent(x, z);
    x += u - q.x, z += v - q.z;
  }
  return v3(x, 0, z);
}

// kind 0 round, 1 square, 2 a church with its nave
typedef struct { float x, z, r, h, cap; int kind; } Tower;
static const Tower towers[] = {{-6, -196, 4.2f, 25, 13, 1}, {-92, -150, 4.6f, 24, 12, 0},
    {-128, -112, 6.5f, 15, 21, 2}, {196, -190, 7.f, 17, 24, 2}, {132, -214, 4.4f, 25, 14, 1},
    {214, -84, 4.4f, 22, 12, 0}, {146, 58, 4.4f, 22, 14, 1}, {60, -238, 3.8f, 19, 10, 0},
    {-60, 132, 4.4f, 23, 12, 1}, {352, -96, 6.2f, 14, 19, 2}, {-6, -318, 4.2f, 19, 11, 1}};
static float from_towers(float x, float z) { // metres clear of the nearest tower or church
  float least = 1e9f;
  for (int i = 0; i < COUNT(towers); i++) {
    float dx = x - towers[i].x, dz = z - towers[i].z;
    if (towers[i].kind == 2)
      dx = fmaxf(fabsf(dx - 12) - 14, 0);
    least = fminf(least, sqrtf(dx * dx + dz * dz) - towers[i].r);
  }
  return least;
}

static int open_ground(float x, float z) { // squares, the rock, the river, the church: no houses
  float mx = x - MARKET_X, mz = z - MARKET_Z;
  if (mx * mx + mz * mz * 1.5f < 32 * 32)
    return 1;
  if (x > 34 && x < 182 && z > -153 && z < -89)
    return 1; // the cathedral and its square
  if (x * x / (126.f * 126) + z * z / (101.f * 101) < 1)
    return 1; // the rock
  if (fabsf(x) < 9.f && z < -160)
    return 1; // the old road
  return 0;
}
static float town_reach(float x, float z) { // 0: nothing here; else 1 inside the wall, 2 before it
  if (open_ground(x, z))
    return 0;
  if (in_old_town(x, z))
    return river_at(x, z) > 50 || z > -140;
  if (x > 268 && x < 440 && z > -255 && z < 120 + 40 * noise(x * .02f, z * .02f, 5) &&
      river_at(x, z) > 50 && noise(x * .012f, z * .012f, 73) > .30f - .0012f * (300 - x))
    return 2; // the suburb in the east
  if (z < -320 && z > -372 && x > -215 && x < 30 && noise(x * .02f, z * .02f, 74) > .34f)
    return 2; // behind the southern bank
  if (x < -240 && x > -330 && z > -230 && z < 120 && river_at(x, z) < 92)
    return 2;
  return 0;
}
// the wave that turns the village into a town, on the half beats
static float town_born(float x, float z) {
  float dx = x - MARKET_X, dz = z - MARKET_Z, d = sqrtf(dx * dx + dz * dz);
  return at(19, 1) + .5f * BEAT * floorf(d * .078f);
}
// the ground under it comes at the same speed, as one ragged front without steps; j: the stroke's
// own number
static float floor_born(float x, float z, float j) {
  float dx = x - MARKET_X, dz = z - MARKET_Z,
        d = sqrtf(dx * dx + dz * dz) + 9 * (noise(x / 7, z / 7, 40) - .5f) + 2.5f * j;
  return at(19, 1) + .5f * BEAT * (d * .078f - .5f);
}
static int in_waste_of_city(float z) { return z < -285; } // these make room for the towers

// ---- houses --------------------------------------------------------------------------------
enum { GABLE_TO_STREET = 1, STEPPED = 2, HIPPED = 4, HALF_HIPPED = 8, JETTY = 16, HALL = 32 };
typedef struct {
  V foot, X, Z;           // X half along the ridge, Z half across it
  float h, r, born, gone, near;
  int id, kind, rows;     // rows of dormers
  float sag;
} House;
enum { MAX_HOUSES = 2200 };
static House houses[MAX_HOUSES];
static int n_houses;

static void put_house(float x, float z, V along, float wide, float deep, int outside, int id) {
  // along: the street's direction; wide: half of its share of the street, deep: half its depth
  if (n_houses == MAX_HOUSES || from_towers(x, z) < 8.5f)
    return;
  House h = {.id = id, .kind = 0};
  int gable = rnd(id, 4, 5) < (wide > deep ? 0 : outside ? .45f : .68f);
  float style = rnd(id, 12, 5), high = rnd(id, 6, 5);
  V A = mul(along, wide), B = mul(beside(along), deep);
  h.X = gable ? B : A, h.Z = gable ? A : B;
  h.h = outside ? 3.1f + 2.8f * floorf(high * 1.9f) : 5.8f + 2.8f * floorf(high * 2.4f);
  h.h += .9f * (rnd(id, 13, 5) - .5f);
  float half = len(h.Z);
  h.r = fmaxf(half * (1.25f + .5f * rnd(id, 7, 5)), 4.6f);
  if (gable)
    h.kind |= GABLE_TO_STREET;
  if (!outside && gable && style < .22f)
    h.kind |= STEPPED;
  else if (style > .84f)
    h.kind |= HIPPED;
  else if (style > .62f)
    h.kind |= HALF_HIPPED;
  if (rnd(id, 14, 5) < .6f)
    h.kind |= JETTY;
  h.rows = h.r > 9 ? 3 : h.r > 6.4f ? 2 : rnd(id, 15, 5) < .75f;
  if (wide > 9)
    h.kind |= HALL, h.r = half * 1.5f, h.rows = 3;
  h.sag = .05f + .35f * rnd(id, 16, 5) * rnd(id, 17, 5);
  float g = 1e9f;
  for (int c = 0; c < 4; c++) {
    float sx = c & 1 ? 1 : -1, sz = c & 2 ? 1 : -1;
    g = fminf(g, ground_at(x + sx * A.x + sz * B.x, z + sx * A.z + sz * B.z));
  }
  if (g > 30)
    return;
  h.foot = v3(x, g - .3f, z);
  h.born = town_born(x, z) + .25f * BEAT * floorf(2 * rnd(id, 8, 5));
  h.gone = in_waste_of_city(z) ? at(35, 1) + BEAT * floorf(6 * rnd(id, 10, 5))
                               : 113.2f + 1.3f * clamp((170 - z) / 430, 0, 1);
  h.near = nearest(x, g + h.h, z);
  houses[n_houses++] = h;
}

// ---- the houses beside the town's wall --------------------------------------------------------
// The wall's corners, as town_wall() in castle.c has them
static const float WALL[][2] = {{-184, 118}, {-150, 160}, {-95, 176}, {-35, 180}, {28, 178},
    {90, 172}, {150, 158}, {205, 128}, {240, 78}, {254, 18}, {258, -44}, {258, -106}, {254, -168},
    {244, -228}, {226, -290}};
#define WALL_FREE 3.4f // metres from the wall's middle to a house
// How deep two boxes on the ground stand in each other; below 0: about the gap between them
static float overlap(V o, V x, V z, V o2, V x2, V z2) {
  const V side[4] = {norm(x), norm(z), norm(x2), norm(z2)};
  V d = v3(o2.x - o.x, 0, o2.z - o.z);
  float least = 1e9f;
  for (int i = 0; i < 4; i++) {
    float reach = fabsf(dot(side[i], x)) + fabsf(dot(side[i], z)) + fabsf(dot(side[i], x2)) +
                  fabsf(dot(side[i], z2));
    least = fminf(least, reach - fabsf(dot(side[i], d)));
  }
  return least;
}
static float in_the_wall(const House *h, V *across) { // above 0: too near by so much
  float most = -1e9f;
  for (int k = 0; k < COUNT(WALL); k++) {
    V a = v3(WALL[k][0], 0, WALL[k][1]), tower = v3(5.5f, 0, 0);
    most = fmaxf(most, overlap(h->foot, h->X, h->Z, a, tower, beside(tower)));
    if (k + 1 == COUNT(WALL))
      break;
    V b = v3(WALL[k + 1][0], 0, WALL[k + 1][1]), half = mul(sub(b, a), .5f);
    V n = mul(beside(norm(half)), WALL_FREE);
    float deep = overlap(h->foot, h->X, h->Z, mul(add(a, b), .5f), half, n);
    if (deep > most)
      most = deep, *across = norm(n);
  }
  return most;
}
static float in_the_street(const House *h) { // how far it reaches over the middle of one
  float most = 0;
  for (int i = 0; i < 9; i++) {
    V p = mad(mad(h->foot, h->X, i % 3 - 1), h->Z, i / 3 - 1), b = bent(p.x, p.z);
    most = fmaxf(most, .5f * STREET - fabsf(b.z - ROWS * roundf(b.z / ROWS)));
  }
  return most;
}
static float in_others(const House *h, int own) { // how deep it stands in another house
  float most = 0;
  for (int i = 0; i < n_houses; i++) {
    const House *o = &houses[i];
    if (i != own && o->gone > 0 && hypotf(o->foot.x - h->foot.x, o->foot.z - h->foot.z) < 40)
      most = fmaxf(most, overlap(h->foot, h->X, h->Z, o->foot, o->X, o->Z));
  }
  return most;
}
// a house too near steps back, a little smaller if it must, or is left out
static void free_the_wall(void) {
  for (int i = 0; i < n_houses; i++) {
    V n = v3(1, 0, 0), m = n;
    const House was = houses[i];
    if (in_the_wall(&was, &n) <= 0)
      continue;
    House best = was;
    best.born = best.near = 1e9f, best.gone = -1; // left out, but its number stays taken
    float least = 1e9f, street = in_the_street(&was) + .1f, others = fmaxf(in_others(&was, i), .3f);
    for (int size = 0; size < 3; size++)
      for (int step = 0; step < 21 * 9; step++) {
        float k = 1 - .13f * size, far = .7f * (step / 9 - 10), along = .8f * (step % 9 - 4);
        float cost = fabsf(far) + fabsf(along) + 20 * (1 - k);
        if (cost >= least)
          continue;
        House h = was;
        h.X = mul(was.X, k), h.Z = mul(was.Z, k), h.r *= k;
        h.foot = mad(mad(was.foot, n, far), beside(n), along);
        float x = h.foot.x, z = h.foot.z;
        if (open_ground(x, z) || river_at(x, z) < 34 || from_towers(x, z) < 8.5f ||
            in_the_wall(&h, &m) > 0 || in_the_street(&h) > street || in_others(&h, i) > others)
          continue;
        float g = 1e9f;
        for (int c = 0; c < 4; c++) {
          V p = mad(mad(h.foot, h.X, c & 1 ? 1 : -1), h.Z, c & 2 ? 1 : -1);
          g = fminf(g, ground_at(p.x, p.z));
        }
        h.foot.y = g - .3f, h.near = nearest(x, g + h.h, z);
        least = cost, best = h;
      }
    houses[i] = best;
  }
}

static void plan_houses(void) {
  n_houses = 0;
  for (int row = -14; row <= 14; row++)
    for (int side = 0; side < 2; side++) {
      float u = -540 + 9 * rnd(row, side, 60);
      for (int i = 0; u < 560; i++) {
        int id = 2000 + ((row + 20) * 2 + side) * 160 + i;
        float half = 3.2f + 2.1f * rnd(id, 2, 5), deep = 5.2f + 1.6f * rnd(id, 3, 5);
        float across = u + half;
        u += 2 * half + .25f + (rnd(id, 20, 5) < .16f ? 3.6f : 0); // now and then a lane between
        float v = row * ROWS + (side ? 1 : -1) * (.5f * STREET + deep + .5f * rnd(id, 5, 5));
        V p = street_place(across, v, 7);
        float x = p.x, z = p.z;
        float reach = town_reach(x, z);
        // that one stood in the town's wall, near the lens at T 61
        if (reach == 0 || rnd(id, 1, 5) < (reach > 1 ? .16f : .03f) || id == 6560)
          continue;
        V q = bent(x + 1, z), o = bent(x, z);
        float turn = .10f * (rnd(id, 21, 5) - .5f);
        V along = norm(add(norm(v3(q.x - o.x, 0, -(q.z - o.z))), v3(turn, 0, turn)));
        put_house(x, z, along, half, deep, reach > 1, id);
      }
    }
  // rows along the river: their fronts look at the water
  for (int bank = 0; bank < 2; bank++) {
    float a = bank ? 3890 : 3770, end = bank ? 4256 : 4190;
    for (int i = 0; a < end; i++) {
      int id = 500 + bank * 200 + i;
      float half = 3.3f + 1.9f * rnd(id, 2, 5), deep = 5.4f + 1.2f * rnd(id, 3, 5),
            off = (bank ? -33 : 36) + (bank ? -1 : 1) * deep;
      V p = river_point(a + half, off), q = river_point(a + half + 2, off);
      a += 2 * half + .3f + (rnd(id, 20, 5) < .14f ? 4 : 0) +
           (bank && rnd(id, 22, 5) < .22f ? 12 : 0);
      if (open_ground(p.x, p.z) || (!bank && !in_old_town(p.x, p.z)) ||
          (bank && p.x > 66 && p.x < 142))
        continue;
      put_house(p.x, p.z, norm(v3(q.x - p.x, 0, q.z - p.z)), half, deep, bank, id);
    }
  }
  free_the_wall();
}

// One side of a wall. Local: metres from its middle, metres above the foot, house + a share that
// tells the paint how wide it is (a wall: half width / 20; a gable: half of its half width /
// height; there the metres are counted down from its tip)
enum { GABLE_FACE = 16, RIDGE = 32, DORMER = 64, CHIMNEY = 128, HOLLOW = 512, STOREYS = 1024 };
// where a face ends in the upper half of a row of windows, that row is left out: 1 + the rows that
// stay, as a part's id
static int whole_rows(float high) {
  float row = floorf(high / 2.8f), rest = high - row * 2.8f;
  return rest > .7f && rest < 1.6f ? STOREYS * (1 + (int)row) : 0;
}
// the paint rounds it the same way, so that a window fits for all of a face or not at all
static float share_of(float k) { return floorf(k * 256 + .5f) / 256; }
static void wall(
    Frame *f, V a, V b, float y0, float y1, float from, V n, int id, int mat, int rows) {
  float w = len(sub(b, a)) / 2, k = id + share_of(fminf(w, 19) / 20);
  V up0 = v3(0, y0 - from, 0), up1 = v3(0, y1 - from, 0);
  V p = add(a, up0), q = add(b, up0), r = add(b, up1), s = add(a, up1);
  V lp = v3(-w, y0, k), lq = v3(w, y0, k), lr = v3(w, y1, k), ls = v3(-w, y1, k);
  Part part_ = part(mat, GRAIN_Y, rows | (id & 15));
  tri(f, p, q, r, n, n, n, lp, lq, lr, part_);
  tri(f, p, r, s, n, n, n, lp, lr, ls, part_);
}
static void tiles(
    Frame *f, V a, V b, V c, V d, V n, float u0, float u1, float y0, float y1, int id, Part p) {
  V la = v3(u0, y0, id), lb = v3(u1, y0, id), lc = v3(u1, y1, id), ld = v3(u0, y1, id);
  tri(f, a, b, c, n, n, n, la, lb, lc, p);
  tri(f, a, c, d, n, n, n, la, lc, ld, p);
}

static const V UP = {0, 1, 0};
enum { LINDEN = 4000 }; // its leaves' id
#define LIGHTS_OUT city_out_at(60, 60) // the moment castle and cathedral go dark

// close: pixels a metre has, at 1080
static void draw_house(Frame *f, const House *H, float up, float close) {
  float walls = clamp(up * 1.7f, 0, 1.1f), lid = clamp((up - .35f) / .65f, 0, 1.2f);
  float h = H->h * fminf(walls, 1.04f), r = H->r * lid, hop = 0;
  { // the red comes over the roof: the house gives a little jump
    float dx = H->foot.x - 110, dz = H->foot.z + 120,
          t = now.T - 60 - sqrtf(dx * dx + dz * dz) / 250;
    if (t > 0 && t < .5f)
      hop = sinf(t * 6.2832f) * expf(-t * 4);
    r *= 1 + .16f * hop;
  }
  int id = H->id, fine = H->near < 130, far = H->near > 210, mat = far ? TOWN_FAR_WALL : TOWN_WALL,
      top = far ? TOWN_FAR_ROOF : TOWN_ROOF, rows = whole_rows(H->h * 1.04f);
  V nx = norm(H->X), nz = norm(H->Z), foot = H->foot;
  float X = len(H->X), Z = len(H->Z), jut = (H->kind & JETTY) && fine ? .38f : 0,
        low = jut > 0 ? fminf(3.1f, h) : h;
  for (int storey = 0; storey < (jut > 0 && h > 3.2f ? 2 : 1); storey++) {
    float x = X - (storey ? 0 : jut), z = Z - (storey ? 0 : jut), y0 = storey ? low : 0,
          y1 = storey ? h : low;
    V a = add(foot, add(mul(nx, -x), add(mul(nz, -z), mul(UP, y0)))), b = mad(a, nx, 2 * x),
      c = mad(b, nz, 2 * z), d = mad(a, nz, 2 * z);
    wall(f, a, b, y0, y1, y0, mul(nz, -1), id, mat, rows);
    wall(f, b, c, y0, y1, y0, nx, id, mat, rows);
    wall(f, c, d, y0, y1, y0, nz, id, mat, rows);
    wall(f, d, a, y0, y1, y0, mul(nx, -1), id, mat, rows);
  }
  V o = mad(foot, UP, h);
  if (lid <= .01f) {
    tiles(f, add(add(o, mul(nx, -X)), mul(nz, -Z)), add(add(o, mul(nx, X)), mul(nz, -Z)),
        add(add(o, mul(nx, X)), mul(nz, Z)), add(add(o, mul(nx, -X)), mul(nz, Z)), UP, 0, 2 * X, 0,
        2 * Z, id, part(top, GRAIN_X, id & 15));
    return;
  }
  // the roof: two slopes, flatter at the eaves; the ridge sinks a little in the middle
  float hip = H->kind & HIPPED        ? 1
              : H->kind & HALF_HIPPED ? .42f
                                      : 0,
        over = H->kind & STEPPED ? -.1f : .45f;
  float rest = 1 - hip, in = hip * r * .55f; // hipped ends lean in by this much at the ridge
  in = fminf(in, X * .8f);
  float zk = Z * .80f, yk = r * .20f - .15f; // where the flatter foot of the slope ends
  float ze = Z + .55f, ye = -.42f;
  float sag = fine ? H->sag * lid : 0;
  Part tp = part(top, GRAIN_Y, id & 15);
  float slope = sqrtf(zk * zk + (r - yk) * (r - yk)),
        foot_len = sqrtf((ze - zk) * (ze - zk) + (yk - ye) * (yk - ye));
  for (int s = -1; s <= 1; s += 2) {
    V out = mul(nz, (float)s), n1 = norm(add(mul(out, r - yk), mul(UP, zk))),
      n0 = norm(add(mul(out, yk - ye), mul(UP, ze - zk)));
    // half hips begin here
    float xe = X + over, t_hip = rest, yh = yk + (r - yk) * t_hip, zh = zk * (1 - t_hip);
    V e0 = add(add(o, mul(nx, -xe)), add(mul(out, ze), mul(UP, ye))), e1 = mad(e0, nx, 2 * xe);
    float xk = hip >= 1 ? xe - in * .2f : xe;
    V k0 = add(add(o, mul(nx, -xk)), add(mul(out, zk), mul(UP, yk))), k1 = mad(k0, nx, 2 * xk);
    tiles(f, e0, e1, k1, k0, n0, 0, 2 * xe, 0, foot_len, id, tp);
    V r0 = add(o, add(mul(nx, -(xe - in)), mul(UP, r))),
      r1 = add(o, add(mul(nx, xe - in), mul(UP, r)));
    V m = add(o, mul(UP, r - sag)), km = mul(add(k0, k1), .5f);
    float L = foot_len, S = foot_len + slope;
    if (hip > 0 && hip < 1) { // five corners a half
      V h0 = add(add(o, mul(nx, -xe)), add(mul(out, zh), mul(UP, yh))), h1 = mad(h0, nx, 2 * xe);
      float yh_l = L + slope * t_hip;
      V l0 = v3(0, L, id), lm = v3(xe, L, id), lh = v3(0, yh_l, id), lr = v3(in, S, id),
        lt = v3(xe, S, id);
      tri(f, k0, km, h0, n1, n1, n1, l0, lm, lh, tp);
      tri(f, h0, km, r0, n1, n1, n1, lh, lm, lr, tp);
      tri(f, r0, km, m, n1, n1, n1, lr, lm, lt, tp);
      l0.x = 2 * xe, lh.x = 2 * xe, lr.x = 2 * xe - in;
      tri(f, k1, km, h1, n1, n1, n1, l0, lm, lh, tp);
      tri(f, h1, km, r1, n1, n1, n1, lh, lm, lr, tp);
      tri(f, r1, km, m, n1, n1, n1, lr, lm, lt, tp);
    } else {
      V l0 = v3(0, L, id), lm = v3(xe, L, id), lr = v3(in, S, id), lt = v3(xe, S, id);
      tri(f, k0, km, r0, n1, n1, n1, l0, lm, lr, tp);
      tri(f, r0, km, m, n1, n1, n1, lr, lm, lt, tp);
      l0.x = 2 * xe, lr.x = 2 * xe - in;
      tri(f, k1, km, r1, n1, n1, n1, l0, lm, lr, tp);
      tri(f, r1, km, m, n1, n1, n1, lr, lm, lt, tp);
    }
    // dormers
    if (H->near < 240 && close > 4.2f && lid > .5f) {
      int n = H->rows, per = (int)((2 * X - 2 * in - 1.6f) / (H->kind & HALL ? 2.9f : 2.6f));
      float small = clamp((up - .7f) * 4, 0, 1);
      for (int j = 0; j < n && per > 0; j++) {
        int here = per - (j > 0 && !(H->kind & HALL)) - (rnd(id, 30 + j, s) < .4f);
        float t = .16f + .27f * j, w = j ? .5f : .68f, tall = (j ? .85f : 1.25f) * small;
        for (int i = 0; i < here; i++) {
          float at_x = (i - .5f * (here - 1)) * (H->kind & HALL ? 2.9f : 2.6f),
                y = yk + (r - yk) * t, z = zk * (1 - t);
          V b = add(add(o, mul(nx, at_x)), add(mul(out, z + .05f), mul(UP, y)));
          float back = tall * zk / (r - yk) * 1.5f; // the lid runs back to the slope, less steep
          V bl = mad(b, nx, -w), br = mad(b, nx, w), tl = mad(bl, UP, tall),
            tr_ = mad(br, UP, tall);
          V kl = add(tl, add(mul(out, -back), mul(UP, tall * .5f))), kr = mad(kl, nx, 2 * w);
          Part dp = part(mat, GRAIN_Y, DORMER | (id & 15));
          float k = id + .5f;
          tri(f, bl, br, tr_, out, out, out, v3(-w, 0, k), v3(w, 0, k), v3(w, tall, k), dp);
          tri(f, bl, tr_, tl, out, out, out, v3(-w, 0, k), v3(w, tall, k), v3(-w, tall, k), dp);
          V dn = norm(add(mul(out, tall * .5f), mul(UP, back)));
          V el = add(tl, add(mul(out, .25f), add(mul(nx, -.15f), mul(UP, -.08f)))),
            er = mad(el, nx, 2 * w + .3f);
          tiles(f, el, er, mad(kr, nx, .15f), mad(kl, nx, -.15f), dn, 0, 2 * w, S - 2, S, id, tp);
          if (close > 9) {
            tri(f, bl, tl, kl, mul(nx, -1), mul(nx, -1), mul(nx, -1), v3(3, 0, k), v3(3, 1, k),
                v3(4, 1, k), dp);
            tri(f, br, tr_, kr, nx, nx, nx, v3(3, 0, k), v3(3, 1, k), v3(4, 1, k), dp);
          }
        }
      }
    }
  }
  // the ends: gables, or slopes of the hipped roof
  for (int e = -1; e <= 1; e += 2) {
    V out = mul(nx, (float)e), a = add(add(o, mul(out, X)), mul(nz, -Z)), b = mad(a, nz, 2 * Z);
    if (hip < 1) {
      float yh = yk + (r - yk) * rest, zh = hip > 0 ? zk * (1 - rest) : 0,
            k = id + share_of(clamp(Z / fmaxf(H->r, 1), .05f, 1.8f) * .5f);
      Part gp = part(mat, GRAIN_Y, whole_rows(H->r) | GABLE_FACE | (id & 15));
      if (r > 0) {
        V m0 = add(add(o, mul(out, X)), add(mul(nz, -zk), mul(UP, yk))), m1 = mad(m0, nz, 2 * zk);
        V t0 = add(add(o, mul(out, X)), add(mul(nz, -zh), mul(UP, yh))), t1 = mad(t0, nz, 2 * zh);
        V la = v3(-Z, r, k), lb = v3(Z, r, k), l0 = v3(-zk, r - yk, k), l1 = v3(zk, r - yk, k),
          h0 = v3(-zh, r - yh, k), h1 = v3(zh, r - yh, k);
        tri(f, a, b, m1, out, out, out, la, lb, l1, gp);
        tri(f, a, m1, m0, out, out, out, la, l1, l0, gp);
        tri(f, m0, m1, t1, out, out, out, l0, l1, h1, gp);
        if (hip > 0)
          tri(f, m0, t1, t0, out, out, out, l0, h1, h0, gp);
      }
      if (hip > 0) { // the small slope above it
        V h0 = add(add(o, mul(out, X + over)), add(mul(nz, -zh - .15f), mul(UP, yh - .1f))),
          h1 = mad(h0, nz, 2 * zh + .3f), t = add(o, add(mul(out, X + over - in), mul(UP, r)));
        V n = norm(add(mul(out, r - yh), mul(UP, in)));
        tri(f, h0, h1, t, n, n, n, v3(0, 2, id), v3(2 * zh, 2, id), v3(zh, 6, id), tp);
      }
      if (H->kind & STEPPED && lid > .3f) { // the steps stand above the roof like battlements
        int n = 5;
        for (int i = 0; i < n; i++) {
          float t0 = (float)i / n, z1 = Z * (1 - t0) + .15f, y1 = r * (i + 1) / n + .75f,
                y0 = r * t0 - .5f, z0 = Z * (1 - (i + 1.f) / n) - .2f;
          if (i == n - 1)
            z0 = 0;
          for (int s = -1; s <= 1; s += 2) {
            V c = add(add(o, mul(out, X - .05f)),
                add(mul(nz, s * .5f * (z0 + z1)), mul(UP, .5f * (y0 + y1))));
            box(f, c, mul(nx, .32f), mul(UP, .5f * (y1 - y0)), mul(nz, .5f * (z1 - z0)),
                part(mat, GRAIN_Y, CHIMNEY | (id & 15)));
          }
        }
      }
    } else { // a whole slope
      V a1 = add(add(o, mul(out, X + over)), add(mul(nz, -ze), mul(UP, ye))),
        b1 = mad(a1, nz, 2 * ze), t = add(o, add(mul(out, X + over - in), mul(UP, r)));
      V n = norm(add(mul(out, r), mul(UP, in)));
      tri(f, a1, b1, t, n, n, n, v3(0, 0, id), v3(2 * ze, 0, id), v3(ze, slope, id), tp);
    }
  }
  // ridge tiles catch the light
  if (H->near < 260 && close > 3) {
    float w = .2f, x = X + over - in;
    V a = add(o, add(mul(nx, -x), mul(UP, r + .16f))),
      b = add(o, add(mul(nx, x), mul(UP, r + .16f))), m = add(o, mul(UP, r - sag + .16f)),
      d = add(mul(nz, w), mul(UP, -.34f));
    Part p = part(top, GRAIN_X, RIDGE | (id & 15));
    V d2 = add(mul(nz, -w), mul(UP, -.34f)), n1 = norm(add(nz, mul(UP, .8f))),
      n2 = norm(add(mul(nz, -1), mul(UP, .8f)));
    tiles(f, a, m, add(m, d), add(a, d), n1, 0, x, 0, .3f, id, p),
        tiles(f, m, b, add(b, d), add(m, d), n1, x, 2 * x, 0, .3f, id, p);
    tiles(f, a, m, add(m, d2), add(a, d2), n2, 0, x, 0, .3f, id, p),
        tiles(f, m, b, add(b, d2), add(m, d2), n2, x, 2 * x, 0, .3f, id, p);
  }
  if (close > 2.5f)
    // chimneys, just beside the ridge
    for (int i = 0; i < 1 + (H->kind & HALL ? 2 : rnd(id, 23, 5) < .3f); i++) {
      if (rnd(id, 11 + i, 7) > .8f)
        continue;
      float x = (X - in - .8f) * (2 * rnd(id, 24 + i, 5) - 1),
            z = (rnd(id, 26 + i, 5) < .5f ? -1 : 1) * Z * .22f;
      V c = add(o, add(add(mul(nx, x), mul(nz, z)), mul(UP, r * .95f)));
      box(f, c, mul(nx, .42f), mul(UP, 1.5f * clamp(lid, 0, 1)), mul(nz, .42f),
          part(mat, GRAIN_Y, CHIMNEY | (id & 15)));
    }
}

// ---- towers and small churches ----------------------------------------------------------------
static void draw_tower(Frame *f, int i) {
  const Tower *t = &towers[i];
  float born = town_born(t->x, t->z) + BEAT,
        up = life(born, .7f,
            in_waste_of_city(t->z) ? at(35, 3) : 113.4f + 1.1f * clamp((170 - t->z) / 430, 0, 1),
            .8f);
  if (up <= 0)
    return;
  float y = ground_at(t->x, t->z) - .5f, cap = rise(born + .5f, .5f) * t->cap * up *
                                               (1 - smooth(0, .7f, now.T - at(44, 1) - .45f * i));
  V o = v3(t->x, y, t->z), turn = level(.25f + i * .37f), side = beside(turn);
  if (!seen(f, v3(t->x + 6, y + 18, t->z), 34))
    return;
  int id = 100 + i;
  Part stone = part(TOWN_STONE, GRAIN_Y, i), roof = part(TOWN_ROOF, GRAIN_Y, i);
  float h = t->h * fminf(up, 1.05f);
  V top = mad(o, UP, h);
  if (t->kind == 2) { // church: nave to the east, tower in the west
    float hn = 9.5f * up, r = 9 * rise(born + .35f, .4f) * up *
                              (1 - .97f * smooth(0, .8f, now.T - at(44, 2) - .45f * i));
    V N = v3(13, 0, 0), W = v3(0, 0, 5.6f);
    house(f, v3(t->x + 15, y, t->z), N, W, hn, r, id, part(TOWN_STONE, GRAIN_Y, 32 | i), roof);
    if (up >= 1) { // a round window in the eastern gable
      V c = v3(t->x + 28, y + 11.5f, t->z);
      barrel(f, c, add(c, v3(.25f, 0, 0)), 1.9f, 1.9f, 12, 1, 0, stone);
      barrel(f, c, add(c, v3(.35f, 0, 0)), 1.4f, 1.4f, 12, 1, 0, part(TOWN_HULL, GRAIN_Y, 8));
    }
    turn = v3(1, 0, 0), side = v3(0, 0, 1);
  }
  if (t->kind == 0) {
    barrel(f, o, top, t->r * 1.05f, t->r, 12, 0, 0, stone);
    barrel(f, mad(top, UP, -2.6f), top, t->r * 1.14f, t->r * 1.14f, 12, 1, 0, stone);
    if (cap > 0)
      barrel(f, mad(top, UP, -.3f), mad(top, UP, cap), t->r * 1.32f, .1f, 12, 0, id, roof);
  } else {
    float w = t->kind == 2 ? t->r * .52f : t->r * .92f;
    block(f, o, mul(turn, w), mul(side, w), h, 0, 0, stone, stone);
    box(f, mad(top, UP, -.2f), mul(turn, w * 1.12f), mul(UP, .35f), mul(side, w * 1.12f), stone);
    if (cap > 0) { // a pyramid, or an octagonal spire on four small gables
      V a[4], p = mad(top, UP, cap);
      for (int k = 0; k < 4; k++)
        a[k] = add(mad(top, UP, .1f), add(mul(turn, (k == 0 || k == 3 ? 1.2f : -1.2f) * w),
                                          mul(side, (k < 2 ? 1.2f : -1.2f) * w)));
      for (int k = 0; k < 4; k++) {
        V b = a[k], c = a[(k + 1) & 3], n = norm(cross(sub(c, b), sub(p, b)));
        if (dot(n, sub(b, top)) < 0)
          n = mul(n, -1);
        tri(f, b, c, p, n, n, n, v3(0, 0, id), v3(2 * w, 0, id), v3(w, cap, id), roof);
      }
      if (i == 0) // the lantern of the town hall
        box(f, mad(top, UP, cap * .55f), mul(turn, w * .5f), mul(UP, 1.7f), mul(side, w * .5f),
            stone);
    }
  }
  if (cap > 0) { // knob and vane
    V tip = mad(top, UP, cap);
    line(f, tip, mad(tip, UP, 2.6f), .16f, v3(.24f, .18f, .28f), (Pen){.min = 1});
  }
}

// ---- what stands between the houses -------------------------------------------------------------
typedef struct { V foot; float h; int id, near; } Tree;
enum { MAX_TREES = 420 };
static Tree trees[MAX_TREES];
static int n_trees;

static void plan_trees(void) {
  n_trees = 0;
  for (int row = -14; row < 14; row++)
    for (int i = 0; i < 70; i++) {
      int id = (row + 20) * 100 + i;
      float u = -540 + 16 * (i + rnd(id, 1, 61)),
            v = (row + .5f) * ROWS + 3 * (rnd(id, 2, 61) - .5f);
      V p = street_place(u, v, 7);
      float x = p.x, z = p.z;
      float reach = town_reach(x, z);
      if (reach == 0 || rnd(id, 3, 61) > (reach > 1 ? .75f : .5f) || n_trees == MAX_TREES ||
          from_towers(x, z) < 6)
        continue;
      trees[n_trees++] = (Tree){v3(x, ground_at(x, z) - .2f, z), 5.5f + 5 * rnd(id, 4, 61), id, 0};
    }
  for (int i = 0; i < 60 && n_trees < MAX_TREES; i++) { // willows on the grass of the southern bank
    float a = 3900 + 380 * rnd(i, 1, 66);
    V p = river_point(a, -28.5f - 2 * rnd(i, 2, 66));
    if (rnd(i, 3, 66) < .55f && fabsf(p.x) > 14 && !(p.x > 66 && p.x < 142))
      trees[n_trees++] =
          (Tree){v3(p.x, ground_at(p.x, p.z) - .2f, p.z), 5 + 4 * rnd(i, 4, 66), 6100 + i, 0};
  }
  // round the cathedral's square and in the market
  static const float P[][2] = {{40, -146}, {52, -147}, {170, -147}, {178, -132}, {178, -104},
      {150, -92}, {-6, -168}, {-4, -152}};
  for (int i = 0; i < COUNT(P) && n_trees < MAX_TREES; i++)
    trees[n_trees++] = (Tree){v3(P[i][0], ground_at(P[i][0], P[i][1]) - .2f, P[i][1]),
        9 + 3 * rnd(i, 5, 61), 6000 + i, 0};
  for (int i = 0; i < n_trees; i++)
    trees[i].near = nearest(trees[i].foot.x, 8, trees[i].foot.z) < 120;
}

// of a tree h high: five balls of leaves, the upper ones smaller
static void crown(Frame *f, V c, float h, int id, int near) {
  static const float ball[5][4] = {{0, 0, 0, .27f}, {.19f, -.04f, .06f, .20f},
      {-.16f, .02f, .12f, .19f}, {-.03f, .07f, -.19f, .20f}, {.03f, .21f, .02f, .17f}};
  float a = id * 2.4f, ca = cosf(a), sa = sinf(a);
  for (int i = 0; i < (near ? 5 : 3); i++) {
    const float *b = ball[near ? i : i * 2];
    V p = add(c, mul(v3(b[0] * ca - b[2] * sa, b[1], b[0] * sa + b[2] * ca), h));
    lump(f, p, h * b[3], .92f, .55f, id * 5 + i, a + i, UP, near ? 10 : 7, near ? 7 : 5,
        part(TOWN_LEAF, GRAIN_Y, id));
  }
}

static void draw_trees(Frame *f) {
  for (int i = 0; i < n_trees; i++) {
    const Tree *t = &trees[i];
    float up = life(town_born(t->foot.x, t->foot.z) + 1.1f, .4f,
        in_waste_of_city(t->foot.z) ? 86 : 103.2f + 2 * rnd(t->id, 6, 61), 1);
    if (up <= 0 || !seen(f, t->foot, 14))
      continue;
    float h = t->h * up, sway = .04f * sinf(now.wind * 1.3f + t->id);
    V c = add(t->foot, v3(sway * h, h * .66f, 0));
    beam(f, t->foot, c, .35f * up, part(TOWN_VANE, GRAIN_Y, 8));
    crown(f, c, h, t->id, t->near);
  }
}

#define RUINS DARKEST // in the dark the houses turn into their own ruins
// whole quarters are wood again
static int is_grown_over(const House *h) {
  return noise(h->foot.x / 62, h->foot.z / 62, 98) > .60f;
}
// its top in three steps
static void broken_wall(Frame *f, V a, V b, float h0, float h1, V n, int id) {
  V d = mul(sub(b, a), 1 / 3.f);
  for (int i = 0; i < 3; i++) {
    float h = lerp(h0, h1, i / 2.f) * (.72f + .42f * rnd(id, i, 99));
    V p = mad(a, d, i);
    wall(f, p, add(p, d), 0, h, 0, n, id, TOWN_FAR_WALL, 0);
  }
}
static void draw_ruin(Frame *f, const House *H, float up) {
  int id = H->id, over = is_grown_over(H);
  V nx = norm(H->X), nz = norm(H->Z), foot = H->foot;
  float X = len(H->X), Z = len(H->Z), h = H->h * up * (over ? .42f : 1), r = H->r * up,
        luck = rnd(id, 1, 99);
  Part wood = part(TOWN_FAR_WALL, GRAIN_Y, CHIMNEY | (id & 15)),
       roof = part(TOWN_FAR_ROOF, GRAIN_Y, id & 15), hole = part(TOWN_FAR_WALL, GRAIN_X, HOLLOW);
  V a = add(foot, add(mul(nx, -X), mul(nz, -Z))), b = mad(a, nx, 2 * X), c = mad(b, nz, 2 * Z),
    d = mad(a, nz, 2 * Z);
  int open = over || luck < .62f;
  if (open) { // walls round a black hole
    float h0 = h * (.45f + .6f * rnd(id, 2, 99)), h1 = h * (.45f + .6f * rnd(id, 3, 99));
    broken_wall(f, a, b, h0, h1, mul(nz, -1), id), broken_wall(f, b, c, h1, h1, nx, id + 1);
    broken_wall(f, d, c, h0, h1, nz, id + 2), broken_wall(f, a, d, h0, h0, mul(nx, -1), id + 3);
    V in = mul(UP, .38f * h);
    quad(f, add(a, in), add(b, in), add(c, in), add(d, in), UP, hole);
  } else {
    wall(f, a, b, 0, h, 0, mul(nz, -1), id, TOWN_FAR_WALL, 0),
        wall(f, b, c, 0, h, 0, nx, id, TOWN_FAR_WALL, 0);
    wall(f, d, c, 0, h, 0, nz, id, TOWN_FAR_WALL, 0),
        wall(f, a, d, 0, h, 0, mul(nx, -1), id, TOWN_FAR_WALL, 0);
  }
  V o = mad(foot, UP, h);
  // the roof hangs: its ridge has sunk in the middle, and in one slope there is a hole with the
  // timbers in it
  if (!over && !open) {
    float sag = r * (.22f + .35f * rnd(id, 4, 99)), from = -.5f + .7f * rnd(id, 5, 99),
          to = from + .5f + .4f * rnd(id, 6, 99);
    int side = rnd(id, 7, 99) < .5f ? -1 : 1;
    for (int s = -1; s <= 1; s += 2)
      for (int i = 0; i < 4; i++) {
        float u0 = -1 + .5f * i, u1 = u0 + .5f, m = .5f * (u0 + u1), y0 = r - sag * (1 - u0 * u0),
              y1 = r - sag * (1 - u1 * u1);
        V e0 = add(o, add(mul(nx, u0 * X), mul(nz, s * (Z + .4f)))),
          e1 = mad(e0, nx, (u1 - u0) * X), t0 = add(o, add(mul(nx, u0 * X), mul(UP, y0))),
          t1 = add(o, add(mul(nx, u1 * X), mul(UP, y1)));
        V n = norm(add(mul(nz, s * r), mul(UP, Z)));
        if (s == side && m > from && m < to) {
          V k = add(mul(add(e0, t0), .5f), mul(nz, -.6f * s)),
            l = add(mul(add(e1, t1), .5f), mul(nz, -.6f * s));
          quad(f, e0, e1, l, k, n, hole), quad(f, k, l, t1, t0, n, hole);
          beam(f, e0, t0, .28f, wood),
              beam(f, mul(add(e0, e1), .5f), mul(add(t0, t1), .5f), .28f, wood);
        } else
          tiles(f, e0, e1, t1, t0, n, 0, (u1 - u0) * X, 0, sqrtf(r * r + Z * Z), id, roof);
      }
    if (rnd(id, 8, 99) < .08f) // the moon on a piece of ridge
      for (int i = 0; i < 2; i++) {
        float u0 = -1 + .5f * i, u1 = u0 + .5f;
        beam(f, add(o, add(mul(nx, u0 * X), mul(UP, r - sag * (1 - u0 * u0) + .1f))),
            add(o, add(mul(nx, u1 * X), mul(UP, r - sag * (1 - u1 * u1) + .1f))), .34f,
            part(TOWN_FAR_ROOF, GRAIN_X, RIDGE | (id & 15)));
      }
    for (int e = -1; e <= 1; e += 2)
      tri(f, add(o, add(mul(nx, e * X), mul(nz, -Z))), add(o, add(mul(nx, e * X), mul(nz, Z))),
          add(o, add(mul(nx, e * X), mul(UP, r))), mul(nx, (float)e), mul(nx, (float)e),
          mul(nx, (float)e), v3(-Z, r, id + .3f), v3(Z, r, id + .3f), v3(0, 0, id + .3f),
          part(TOWN_FAR_WALL, GRAIN_Y, GABLE_FACE | (id & 15)));
  } else if (!over) { // some rafters still stand, and now and then a gable
    if (luck < .30f)
      for (int i = 0; i < 4; i++) {
        float u = -.8f + .5f * i, lean = .5f * (rnd(id, 20 + i, 99) - .5f);
        V top = add(o, add(mul(nx, u * X + lean), mul(UP, r * .92f)));
        beam(f, add(o, add(mul(nx, u * X), mul(nz, -Z))), top, .3f, wood);
        if (rnd(id, 30 + i, 99) < .7f)
          beam(f, add(o, add(mul(nx, u * X), mul(nz, Z))), top, .3f, wood);
      }
    if (luck > .42f) {
      int e = rnd(id, 9, 99) < .5f ? -1 : 1;
      V n = mul(nx, (float)e), m = mad(foot, n, X - .02f);
      float t = .55f + .3f * rnd(id, 10, 99); // its tip is gone
      V p = add(m, mul(nz, -Z)), q = add(m, mul(nz, Z)), y = mul(UP, h),
        g0 = add(m, add(mul(nz, -Z * (1 - t)), mul(UP, h + r * t))),
        g1 = add(m, add(mul(nz, Z * (1 - t) * .6f), mul(UP, h + r * t * .86f)));
      Part gp = part(TOWN_FAR_WALL, GRAIN_Y, GABLE_FACE | (id & 15));
      wall(f, p, q, 0, h, 0, n, id, TOWN_FAR_WALL, 0);
      quad(f, add(p, y), add(q, y), g1, g0, n, gp);
    }
  }
  if (rnd(id, 11, 99) < (over ? .06f : .15f)) { // a chimney, leaning
    V c0 = add(foot, mul(nx, .5f * X)), way = level(6 * rnd(id, 12, 99));
    beam(f, c0, add(mad(c0, way, 1.4f * rnd(id, 13, 99)), mul(UP, (H->h + H->r * .95f) * up)), 1.1f,
        wood);
  }
  if (over || luck < .10f) // young wood
    for (int i = 0; i < (over ? 3 : 1); i++) {
      float grown = rise(107 + 2 * rnd(id, 14 + i, 99), 1.5f) * up,
            t = (6 + 7 * rnd(id, 17 + i, 99)) * grown;
      V p = add(foot, add(mul(nx, X * (2.4f * rnd(id, 20 + i, 98) - 1.2f)),
                          mul(nz, Z * (3 * rnd(id, 23 + i, 98) - 1.5f))));
      if (grown <= .05f)
        continue;
      Part leaf = part(TOWN_LEAF, GRAIN_Y, id);
      if (rnd(id, i, 97) < .45f) // a spruce
        barrel(f, p, mad(p, UP, 1.25f * t), .24f * t, .05f, 7, 0, 0, leaf);
      else
        lump(f, mad(p, UP, .55f * t), .36f * t, 1.3f, .4f, id + i, i, UP, 7, 5, leaf);
    }
}

static void draw_market(Frame *f) {
  float T = now.T;
  if (T < at(20, 1) || T > 114 || !seen(f, v3(MARKET_X, 3, MARKET_Z), 36))
    return;
  V o = v3(MARKET_X, ground_at(MARKET_X, MARKET_Z) - .3f, MARKET_Z);
  float up = rise(at(20, 2), .5f);
  Part stone = part(TOWN_STONE, GRAIN_Y, 3);
  barrel(f, o, mad(o, UP, 1.5f * up), 3.4f, 3.6f, 10, 1, 0, stone);
  barrel(f, o, mad(o, UP, 5.4f * up), .5f, .35f, 6, 1, 0, stone);
  if (T > at(37, 1))
    return;
  for (int i = 0; i < 16; i++) { // the stalls: striped cloth on four poles
    float u = rise(at(21, 1) + i * BEAT / 4, .3f), a = i * .3927f + .2f * rnd(i, 1, 62),
          r = 13 + 9 * rnd(i, 2, 62);
    if (u <= 0)
      continue;
    float x = MARKET_X + r * 1.1f * cosf(a), z = MARKET_Z + r * .8f * sinf(a), y = ground_at(x, z);
    V X = mul(level(a), 1.9f * u), Z = mul(beside(level(a)), 1.5f * u), c = v3(x, y + 2.3f * u, z),
      t = v3(x, y + 3.6f * u, z);
    V p[4] = {add(add(c, X), Z), add(sub(c, X), Z), sub(sub(c, X), Z), sub(add(c, X), Z)};
    for (int k = 0; k < 4; k++) {
      V b = p[k], d = p[(k + 1) & 3], n = norm(cross(sub(d, b), sub(t, b)));
      if (n.y < 0)
        n = mul(n, -1);
      tri(f, b, d, t, n, n, n, v3(0, 0, i), v3(3.6f, 0, i), v3(1.8f, 2, i),
          part(TOWN_CLOTH, GRAIN_Y, i));
    }
    box(f, v3(x, y + .5f * u, z), mul(X, .8f), v3(0, .5f * u, 0), mul(Z, .7f),
        part(TOWN_VANE, GRAIN_X, 8));
  }
}

static void draw_washing(Frame *f) { // lines across lanes and yards near our way
  if (now.T < at(22, 1) || now.T > 92)
    return;
  for (int i = 0; i < n_houses; i++) {
    const House *h = &houses[i];
    if (h->near > 100 || rnd(h->id, 40, 5) > .22f || !seen(f, h->foot, 14))
      continue;
    float up = rise(h->born + 2, .4f);
    if (up <= 0)
      continue;
    V n = norm(h->kind & GABLE_TO_STREET ? h->X : h->Z),
      a = add(mad(h->foot, n, 5.5f), v3(0, 5.2f, 0)), d = beside(n), b = mad(a, d, 9);
    line(f, a, b, .05f, v3(.30f, .22f, .30f), (Pen){.min = .6f});
    for (int k = 0; k < 6; k++) {
      float s = 1 + 1.35f * k, w = .5f, l = (1.1f + .7f * rnd(h->id, k, 41)) * up,
            blow = .3f * sinf(now.wind * 2.6f + k + i);
      V p = mad(a, d, s), q = mad(p, d, 2 * w), m = add(mul(UP, -l), mul(n, blow));
      face(f, p, q, add(q, m), add(p, m), n, 0, 1, 0, 1, 40 + (h->id + k) % 7,
          part(TOWN_CLOTH, GRAIN_Y, k));
    }
  }
}

// short upright strokes that walk along the streets and over the market
static void draw_people(Frame *f) {
  float T = now.T;
  if (T < at(22, 1) || T > 66)
    return;
  static const V dress[6] = {{.62f, .20f, .22f}, {.24f, .24f, .46f}, {.80f, .62f, .34f},
      {.34f, .22f, .30f}, {.90f, .84f, .78f}, {.26f, .40f, .38f}};
  for (int i = 0; i < 1100; i++) {
    int row = (int)(13 * rnd(i, 1, 68)) - 9, dir = i & 1 ? 1 : -1;
    float u = 40 + 400 * rnd(i, 2, 68) + dir * 1.3f * (T - 58), side = 4.6f * (rnd(i, 3, 68) - .5f);
    V p = street_place(u, row * ROWS + side, 5);
    if (i < 60) { // on the market and the cathedral's square
      float a = 6.28f * rnd(i, 4, 68) + .03f * dir * T, r = 6 + 22 * rnd(i, 5, 68);
      p = i < 34 ? v3(MARKET_X + r * cosf(a), 0, MARKET_Z + .8f * r * sinf(a))
                 : v3(46 + 130 * rnd(i, 6, 68) + dir * (T - 58), 0, i & 2 ? -148 : -93);
    }
    if (!seen(f, v3(p.x, 3, p.z), 3) || (i >= 60 && town_reach(p.x, p.z) == 0) ||
        T < town_born(p.x, p.z) + 1.5f)
      continue;
    p.y = ground_at(p.x, p.z) + .05f;
    V c = mulv(dress[i % 6], mix(f->lit[2], f->lit[1], .6f)),
      hip = mad(p, UP, .75f + .06f * sinf(T * 9 + i)), neck = mad(p, UP, 1.42f);
    line(f, p, neck, .52f, c, (Pen){.min = 1.0f});
    line(f, hip, mad(p, UP, .1f), .66f, c, (Pen){.min = 1.0f});
    line(f, neck, mad(neck, UP, .30f), .30f, mulv(v3(.95f, .74f, .60f), f->lit[1]),
        (Pen){.min = .8f});
  }
}

static void draw_storks(Frame *f) { // a nest on a roof here and there, a stork standing in each
  if (now.T < at(22, 1) || now.T > 84)
    return;
  const V white = mulv(v3(.98f, .95f, .92f), mix(f->lit[0], f->lit[1], .3f)),
          black = v3(.16f, .12f, .22f), red = v3(.86f, .26f, .16f);
  for (int i = 0; i < n_houses; i++) {
    const House *h = &houses[i];
    if (h->near > 95 || rnd(h->id, 55, 5) > .05f || h->kind & HIPPED || now.T < h->born + 2 ||
        !seen(f, h->foot, 25))
      continue;
    V o = add(mad(h->foot, norm(h->X), .55f * len(h->X)), v3(0, h->h + h->r - h->sag, 0)),
      s = norm(h->Z);
    barrel(f, o, mad(o, UP, .9f), .5f, 1.1f, 9, 1, 0, part(TOWN_VANE, GRAIN_X, 8));
    V b = mad(o, UP, 1.9f);
    line(f, mad(o, UP, .9f), b, .14f, red, (Pen){.min = .7f});
    line(f, mad(b, s, -.75f), mad(b, s, .45f), .62f, white, (Pen){.min = 1.2f, .taper = 1});
    line(f, mad(b, s, -.95f), mad(b, s, -.35f), .42f, black, (Pen){.min = 1, .taper = 1});
    V head = add(b, add(mul(s, .75f), v3(0, .85f + .1f * sinf(now.T * 2 + i), 0)));
    line(f, mad(b, s, .35f), head, .20f, white, (Pen){.min = .9f});
    line(f, head, add(head, add(mul(s, .75f), v3(0, -.12f, 0))), .14f, red,
        (Pen){.min = .8f, .taper = 1});
  }
}

// between the town's wall and the river: linen laid out to bleach, young fruit trees, a hay cart
static void draw_wall_meadow(Frame *f) {
  float T = now.T;
  if (T < at(23, 1) || T > 70 || !seen(f, v3(255, 3, -305), 60))
    return;
  for (int i = 0; i < 26; i++) { // strips of linen, side by side
    float x = 268 - 2.6f * (i % 13) - 3 * (i / 13), z = -352 + 17 * (i / 13) + 1.2f * rnd(i, 1, 69),
          l = 5.5f + 1.5f * rnd(i, 2, 69);
    if (river_at(x, z) < 25 || river_at(x, z + l) < 25)
      continue;
    V a = v3(x, ground_at(x, z) + .14f, z), b = v3(x + 1.7f, ground_at(x + 1.7f, z) + .14f, z),
      c = v3(b.x + 1.2f, ground_at(b.x, z + l) + .14f, z + l),
      d = v3(a.x + 1.2f, ground_at(a.x, z + l) + .14f, z + l);
    face(f, a, b, c, d, UP, 0, 1, 0, 1, i % 7 == 3 ? 41 : 40, part(TOWN_CLOTH, GRAIN_X, i));
  }
  for (int i = 0; i < 24; i++) {
    float x = 232 + 8.5f * (i % 6) + 1.5f * rnd(i, 3, 69),
          z = -318 + 9 * (i / 6) + 2 * rnd(i, 4, 69);
    if (river_at(x, z) < 27 || rnd(i, 5, 69) < .15f)
      continue;
    V o = v3(x, ground_at(x, z), z), c = mad(o, UP, 3.1f);
    beam(f, o, c, .22f, part(TOWN_VANE, GRAIN_Y, 8));
    crown(f, c, 4.6f, i * 5, 1);
  }
  V o = v3(286 - 1.1f * (T - 60), 0, -336 + .5f * (T - 60)), d = norm(v3(-1.1f, 0, .5f)),
    s = beside(d);
  o.y = ground_at(o.x, o.z);
  lump(f, mad(o, UP, 2.2f), 1.9f, .8f, .3f, 5, 0, UP, 9, 6, part(TOWN_CLOTH, GRAIN_X, 43));
  box(f, mad(o, UP, 1.1f), mul(d, 2.3f), v3(0, .25f, 0), mul(s, 1.0f), part(TOWN_VANE, GRAIN_X, 8));
  for (int k = 0; k < 4; k++) {
    V c = add(mad(mad(o, d, k & 1 ? 1.5f : -1.5f), s, k & 2 ? 1.1f : -1.1f), v3(0, .75f, 0));
    barrel(
        f, c, mad(c, s, k & 2 ? .16f : -.16f), .75f, .75f, 10, 1, 0, part(TOWN_VANE, GRAIN_Y, 8));
  }
  for (int e = -1; e <= 1; e += 2) { // two oxen before it
    V c = add(mad(mad(o, d, 4.4f), s, .7f * e), v3(0, 1.15f, 0));
    box(f, c, mul(d, 1.0f), v3(0, .42f, 0), mul(s, .36f), part(TOWN_HULL, GRAIN_X, 12));
    box(f, add(mad(c, d, 1.3f), v3(0, .15f, 0)), mul(d, .36f), v3(0, .24f, 0), mul(s, .2f),
        part(TOWN_HULL, GRAIN_X, 12));
    for (int l = -1; l <= 1; l += 2)
      line(f, mad(c, d, .75f * l),
          add(mad(c, d, .75f * l + .22f * sinf(T * 4 + l + e)), v3(0, -1.1f, 0)), .22f,
          v3(.34f, .20f, .26f), (Pen){.min = .8f});
  }
}

// the old linden and the wayside cross at the stone, black in the path of gold at T 65 to 66
static void draw_linden(Frame *f) {
  float up = life(at(22, 1), .8f, 76, 1);
  V stone = STONE_AT;
  if (up <= 0 || !seen(f, stone, 24))
    return;
  static const float ball[9][4] = {{0, .62f, 0, .20f}, {.17f, .52f, .06f, .16f},
      {-.17f, .53f, -.05f, .17f}, {.05f, .50f, .18f, .16f}, {-.05f, .51f, -.18f, .16f},
      {.10f, .73f, -.06f, .15f}, {-.09f, .75f, .05f, .15f}, {.01f, .86f, .01f, .12f},
      {.02f, .60f, -.20f, .13f}};
  Part bark = part(TOWN_VANE, GRAIN_Y, 8), leaf = part(TOWN_LEAF, GRAIN_Y, LINDEN);
  V o = v3(stone.x - 5, 0, stone.z - 10);
  o.y = ground_at(o.x, o.z) - .3f;
  float h = 18 * up, sway = .012f * h * sinf(now.wind * 1.1f);
  V fork = add(o, v3(.2f * sway, .34f * h, 0));
  barrel(f, o, fork, .062f * h, .040f * h, 9, 0, 0, bark);
  for (int i = 0; i < 9; i++) {
    const float *b = ball[i];
    V p = add(o, v3(b[0] * h + sway * b[1], b[1] * h, b[2] * h));
    if (i < 7)
      beam(f, fork, p, .035f * h, bark);
    lump(f, p, h * b[3], .88f, .5f, 900 + i, 1.3f * i, UP, 11, 8, leaf);
  }
  V c = v3(stone.x + 1, 0, stone.z + 8); // the cross: a post, two arms, a little roof
  c.y = ground_at(c.x, c.z) - .2f;
  V arm = v3(.26f, 0, .97f), top = mad(c, UP, 5.6f * up);
  beam(f, c, top, .42f, bark);
  beam(f, mad(mad(c, UP, 4.2f * up), arm, -1.35f), mad(mad(c, UP, 4.2f * up), arm, 1.35f), .38f,
      bark);
  for (int e = -1; e <= 1; e += 2)
    beam(f, mad(top, UP, .35f), add(mad(top, arm, 1.5f * e), v3(0, -.9f, 0)), .30f, bark);
}

static void reed_stack(Frame *f, V o, float h) { // a stack of cut reed, tied near the top
  barrel(f, o, mad(o, UP, h * .75f), h * .42f, h * .24f, 7, 0, 43, part(TOWN_CLOTH, GRAIN_Y, 43));
  barrel(f, mad(o, UP, h * .75f), mad(o, UP, h * 1.15f), h * .24f, h * .40f, 7, 1, 43,
      part(TOWN_CLOTH, GRAIN_Y, 43));
}

// ---- the quay -----------------------------------------------------------------------------------
static void draw_quay(Frame *f) {
  float T = now.T, up = life(at(22, 1), .6f, 86, 1);
  if (up <= 0)
    return;
  Part wood = part(TOWN_VANE, GRAIN_Y, 8), roof = part(TOWN_ROOF, GRAIN_Y, 7);
  V o = river_point(4147, 24), w = river_point(4147, 10), out = norm(v3(w.x - o.x, 0, w.z - o.z)),
    side = beside(out);
  o.y = ground_at(o.x, o.z) - .5f;
  // the crane: a house of planks on a round foot, its beak over the water, a wheel inside
  if (seen(f, o, 30)) {
    barrel(f, o, mad(o, UP, 5 * up), 4.6f, 4.2f, 10, 1, 0, part(TOWN_STONE, GRAIN_Y, 5));
    house(
        f, mad(o, UP, 5 * up), mul(out, 4.2f), mul(side, 3.6f), 6 * up, 6.5f * up, 77, wood, roof);
    V a = mad(mad(o, UP, 10 * up), out, 3), b = mad(mad(o, UP, 17.5f * up), out, 12.5f);
    beam(f, a, b, .7f, wood), beam(f, mad(mad(o, UP, 14 * up), out, 1), b, .4f, wood);
    float hang = 7 + 3.5f * sinf(T * .55f);
    V load = mad(b, UP, -hang * up);
    line(f, b, load, .1f, v3(.22f, .16f, .26f), (Pen){.min = .8f});
    box(f, load, v3(1, 0, 0), v3(0, .7f, 0), v3(0, 0, 1), part(TOWN_CLOTH, GRAIN_X, 42));
  }
  Part oak = part(TOWN_HULL, GRAIN_Y, 1), planks = part(TOWN_HULL, GRAIN_X, 5),
       hoop = part(TOWN_VANE, GRAIN_X, 8);
  for (int i = 0; i < 46; i++) { // goods: casks, sacks of corn, bales of cloth, a stack of planks
    float a = 3950 + 260 * rnd(i, 1, 63), u = life(at(22, 1) + (i % 12) * BEAT / 4, .3f, 86, .5f);
    V p = river_point(a, 21.5f + 4 * rnd(i, 2, 63)),
      way = sub(river_point(a + 3, 22), river_point(a - 3, 22));
    way.y = 0, way = norm(way);
    if (fabsf(p.x) < 12 || u <= 0 || !seen(f, p, 6))
      continue;
    V in = beside(way);
    int n = 3 + i % 4;
    p.y = ground_at(p.x, p.z);
    for (int k = 0; k < n; k++) {
      V q = add(mad(p, way, 1.7f * (k % 3) - 1.7f + .3f * rnd(i, k, 64)),
          mul(in, 1.6f * (k / 3) + .3f * rnd(k, i, 64)));
      q.y = ground_at(q.x, q.z) - .05f;
      if (i % 4 == 0) { // casks, with two hoops
        barrel(f, q, mad(q, UP, .9f * u), .62f, .78f, 9, 0, 0, oak),
            barrel(f, mad(q, UP, .9f * u), mad(q, UP, 1.8f * u), .78f, .62f, 9, 1, 0, oak);
        barrel(f, mad(q, UP, .45f * u), mad(q, UP, .6f * u), .75f, .77f, 9, 0, 0, hoop),
            barrel(f, mad(q, UP, 1.2f * u), mad(q, UP, 1.35f * u), .77f, .75f, 9, 0, 0, hoop);
      } else if (i % 4 == 1) // sacks
        lump(f, mad(q, UP, .55f * u), .85f * u, .8f, .3f, i * 8 + k, k, UP, 8, 5,
            part(TOWN_CLOTH, GRAIN_Y, k & 1 ? 44 : 43));
      else if (i % 4 == 2) // bales
        box(f, mad(q, UP, .55f * u), mul(way, .75f), v3(0, .55f * u, 0), mul(in, .62f),
            part(TOWN_CLOTH, GRAIN_X, 40 + (i + k) % 7));
      else // planks, crosswise
        box(f, mad(p, UP, (.15f + .3f * k) * u), mul(k & 1 ? way : in, k & 1 ? 1.9f : 1.6f),
            v3(0, .11f, 0), mul(k & 1 ? in : way, 1.3f), planks);
    }
  }
}

// on the other bank: boats drawn up, nets on poles, stacks of reed
static void draw_banks(Frame *f) {
  float T = now.T;
  if (T < at(22, 1) || T > 87)
    return;
  for (int i = 0; i < 34; i++) {
    float a = 3985 + 290 * (i + rnd(i, 1, 67)) / 34,
          u = life(at(22, 1) + (i % 8) * BEAT / 2, .35f, 85, 1);
    V p = river_point(a, -21.6f - .8f * rnd(i, 2, 67)),
      way = norm(sub(river_point(a + 3, -22), river_point(a - 3, -22)));
    p.y = ground_at(p.x, p.z), way.y = 0;
    if (fabsf(p.x) < 12 || u <= 0 || !seen(f, p, 8))
      continue;
    if (i % 3 == 0)
      town_boat(f, mad(p, UP, .25f), norm(add(way, mul(beside(way), .8f * (rnd(i, 3, 67) - .5f)))),
          .38f * u, 4, 0, i);
    else if (i % 3 == 1) { // a net drying
      V q = mad(p, way, 6 * u), h = v3(0, 2.6f * u, 0);
      const V rope = v3(.26f, .18f, .28f);
      line(f, p, add(p, h), .16f, rope, (Pen){.min = .8f}),
          line(f, q, add(q, h), .16f, rope, (Pen){.min = .8f});
      for (int k = 0; k < 5; k++) {
        V m = v3(0, -.45f * k, 0);
        line(f, add(add(p, h), m), add(add(q, h), m), .05f, rope, (Pen){.min = .5f});
        line(f, add(mad(p, way, 1.2f * (k + .5f) * u), mul(h, 1)),
            mad(mad(p, way, 1.2f * (k + .5f) * u), UP, .5f), .05f, rope, (Pen){.min = .5f});
      }
    } else
      reed_stack(f, mad(p, beside(way), -6), 2.6f * u);
  }
}

// ---- the part ------------------------------------------------------------------------------
void town_scenery(Frame *f) {
  plan_houses();
  plan_trees();
  town_river_scenery(f);
  town_mills_scenery(f);
}

static float pixels(const Frame *f, V p) { // of a picture 1080 high, for a metre there
  V d = sub(p, f->cam.o);
  return f->cam.f * 540 / f->cam.cy / (len(d) + 1);
}

void town_world(Frame *f) {
  float T = now.T;
  if (T >= at(19, 1) && T < 118) {
    for (int i = 0; i < n_houses; i++) {
      const House *h = &houses[i];
      float up = life(h->born, .45f, h->gone, .9f);
      if (up <= 0 || !seen(f, add(h->foot, v3(0, 7, 0)), h->kind & HALL ? 24 : 15))
        continue;
      if (T > RUINS)
        draw_ruin(f, h, up);
      else
        draw_house(f, h, up, pixels(f, h->foot));
    }
    for (int i = 0; i < COUNT(towers); i++)
      draw_tower(f, i);
    draw_trees(f);
    draw_market(f);
    draw_washing(f);
    draw_people(f);
    draw_storks(f);
    draw_wall_meadow(f);
    draw_linden(f);
    draw_quay(f);
    draw_banks(f);
  }
  town_river_world(f);
  town_mills_world(f);
}
// from high above the windows are too small to be seen: lamps in the streets instead
void town_over(Frame *f) {
  if (now.lamps <= 0 || now.T >= LIGHTS_OUT)
    return;
  for (int i = 0; i < n_houses; i++) {
    const House *h = &houses[i];
    float far = len(sub(h->foot, f->cam.o)), much = smooth(150, 330, far) * now.lamps;
    if (much <= 0 || now.T > h->gone || !seen(f, h->foot, 4))
      continue;
    V out = norm(h->kind & GABLE_TO_STREET ? h->X : h->Z);
    float deep = len(h->kind & GABLE_TO_STREET ? h->X : h->Z);
    for (int k = 0; k < 2; k++) {
      float luck = rnd(h->id, 50 + k, 5);
      if (luck > .8f)
        continue;
      V p =
          add(mad(h->foot, out, (k ? -1 : 1) * (deep + 1.2f)), v3(0, h->h * (.6f + .5f * luck), 0));
      draw_disc(f, p, .75f * much,
          luck < .5f    ? v3(1, .70f, .30f)
          : luck < .72f ? v3(1, .86f, .56f)
                        : v3(1, .52f, .20f),
          1.5f * much);
    }
  }
}

// ---- colours -------------------------------------------------------------------------------
static float soot(void) { return smooth(67, 73, now.T) * smooth(108, 104, now.T); }
static V sooty(V c) { return mix(c, v3(.40f, .32f, .38f), .34f * soot()); }
// The ruins are one quiet dark mass: no moonlight on single walls, snow only late
static V ruined(const Frame *f, const Spot *s, V c, float own) {
  Spot q = *s;
  if (now.T < 111.5f + 2 * own)
    q.n = v3(.8f, .1f, -.59f);
  q.tone = s->tone == 0 ? 1 : s->tone;
  V got = coat(f, &q, mul(c, 1 + .08f * s->jn));
  if (s->tone == 2) { // hardly darker on the other side
    q.tone = 1;
    got = mix(got, coat(f, &q, c), .5f);
  }
  return got;
}
static int numbered(const Spot *s) { return floori(s->local.z + .004f); }

V town_paint_wall(const Frame *f, Spot *s) {
  static const V plaster[8] = {{.95f, .90f, .82f}, {.96f, .84f, .60f}, {.92f, .72f, .58f},
      {.86f, .88f, .82f}, {.97f, .93f, .86f}, {.90f, .66f, .46f}, {.96f, .88f, .70f},
      {.84f, .78f, .80f}};
  static const V shutter[4] = {
      {.30f, .46f, .36f}, {.62f, .24f, .22f}, {.34f, .42f, .58f}, {.52f, .36f, .26f}};
  const V beam_ = {.40f, .25f, .21f}, glass = {.27f, .27f, .42f};
  int id = numbered(s), kind = s->id;
  float share = share_of(s->local.z - id), u = s->local.x, y = s->local.y;
  if (now.T > RUINS) {
    float own = rnd(id, 27, 5), fine = smooth(1.3f, 3, f->cam.f * 540 / f->cam.cy / s->dist);
    if (kind == HOLLOW)
      return ruined(f, s, v3(.07f, .08f, .13f), own);
    if (kind & CHIMNEY)
      return ruined(f, s, v3(.42f, .44f, .56f), own);
    V w = mul(v3(.50f, .55f, .70f), .86f + .28f * own);
    float wx = fabsf(u / 2.3f - floorf(u / 2.3f + .5f)) * 2.3f, wy = y - 2.8f * floorf(y / 2.8f);
    int door = !(kind & GABLE_FACE) && y < 2.4f && (floori(u / 2.3f + .5f) + id) % 3 == 0;
    if (door ? wx < .75f : wx < .58f && wy > .7f && wy < 2.3f)
      w = mix(w, v3(.07f, .08f, .13f), .30f + .70f * fine);
    return ruined(f, s, w, own);
  }
  V wall_ = plaster[(int)(rnd(id, 21, 5) * 7.99f)], c = wall_;
  if (kind & CHIMNEY)
    return coat(f, s, sooty(rnd(id, 27, 5) < .5f ? v3(.72f, .44f, .36f) : wall_));
  float px = f->cam.f * 540 / f->cam.cy / s->dist; // pixels a metre has at 1080
  int lamps = now.T > at(33, 1) && now.T < LIGHTS_OUT, lit = 0;
  float show = smooth(1.6f, 4, px);
  if (kind & DORMER) {
    if (fabsf(u) < .42f && y > .18f) {
      lit = lamps && rnd(id, floori(s->p.x * .5f), floori(s->p.z * .5f)) < .30f;
      c = glass;
    } else
      c = mix(wall_, beam_, .35f);
  } else {
    int gable = kind & GABLE_FACE;
    float half = gable ? y * share * 2 : share * 20; // half width of the face at this height
    int timber = rnd(id, 22, 5) < .46f, upper = gable || y > 2.9f;
    if (timber && upper && px > 3) {
      float lane = 1.15f + .3f * rnd(id, 28, 5),
            post = fabsf(u / lane - floorf(u / lane + .5f)) * lane,
            storey = fabsf(y / 2.8f - floorf(y / 2.8f + .5f)) * 2.8f, thick = .15f;
      int cell = floori(u / (2 * lane)), odd = cell & 1;
      float slant = (y / 2.8f - floorf(y / 2.8f)) * 2 * lane, in = u - cell * 2 * lane,
            brace = fabsf(odd ? in - slant : 2 * lane - in - slant) * .75f;
      if (post < thick || storey < thick * 1.2f ||
          (rnd(id, 29, 5) < .6f && (cell + floori(y / 2.8f)) % 3 == 0 && brace < .15f))
        c = mix(wall_, beam_, smooth(3, 8, px));
      else
        c = mix(mix(wall_, beam_, .22f), wall_, smooth(3, 8, px));
    }
    float pitch = 2.3f, col = floorf(u / pitch + .5f), wx = u - col * pitch, row = floorf(y / 2.8f),
          wy = y - row * 2.8f;
    if (gable)
      half = (row * 2.8f + .8f) * share * 2;
    int fits = fabsf(col * pitch) + (gable ? .55f : .75f) < half &&
               (kind < STOREYS || row + 1 < kind / STOREYS);
    int burns = lamps && rnd(id * 7 + (int)col, (int)row, 23 + gable) < .22f + .34f * now.night;
    // from far away a light looks larger than its window
    float wider = burns ? .55f * smooth(7, 2.5f, px) : 0;
    if (fits && show > .05f) {
      float ax = fabsf(wx);
      if (!gable && row < 1 && ((int)col + id) % 3 == 0) { // a door
        if (ax < .62f && y < 2.35f)
          c = mix(c, v3(.36f, .22f, .22f), show);
      } else if (ax < .48f + wider && wy > .85f - wider && wy < 2.15f + .5f * wider) {
        lit = burns;
        c = mix(c, glass, show);
        if (ax < .045f || fabsf(wy - 1.62f) < .045f) // the cross in the window
          c = mix(c, v3(.92f, .86f, .80f), smooth(12, 18, px));
      } else if (ax < .92f && wy > .80f && wy < 2.2f && rnd(id, 31, 5) < .7f)
        c = mix(c, shutter[(int)(rnd(id, 32, 5) * 3.99f)], show * smooth(5, 9, px));
      else if (ax < .62f && wy > .7f && wy < 2.3f)
        c = mix(c, v3(.98f, .95f, .90f), show * .7f);
    }
    if (!gable && y < .7f)
      c = mix(c, v3(.56f, .48f, .52f), .7f);
  }
  if (lit) {
    s->glow = 1;
    return mix(v3(1, .60f, .22f), v3(1, .84f, .46f), rnd(id, floori(u), floori(y)));
  }
  return coat(f, s, sooty(c));
}

static float red_comes(V p, int id) { // the wave from the cathedral, bar 25
  float dx = p.x - 110, dz = p.z + 120;
  return at(25, 1) + sqrtf(dx * dx + dz * dz) / 250 + .10f * rnd(id, 25, 6);
}
V town_paint_roof(const Frame *f, Spot *s) {
  static const V reds[10] = {{.88f, .37f, .22f}, {.80f, .31f, .22f}, {.92f, .47f, .27f},
      {.70f, .27f, .24f}, {.84f, .42f, .30f}, {.62f, .29f, .26f}, {.94f, .41f, .20f},
      {.76f, .36f, .30f}, {.86f, .33f, .25f}, {.42f, .42f, .54f}};
  int id = numbered(s);
  float luck = rnd(id, 24, 5);
  if (now.T > RUINS)
    return ruined(f, s,
        s->id & RIDGE ? v3(1.4f, 1.5f, 1.75f) : mul(v3(.36f, .40f, .54f), .88f + .24f * luck),
        luck);
  V red = reds[(int)(luck * 9.6f)],
    straw = mix(v3(1, .80f, .36f), v3(.84f, .62f, .34f), rnd(id, 25, 5));
  int early = rnd(id, 9, 5) < .14f;
  float since = now.T - red_comes(s->p, id);
  V c = early || since > 0 ? red : straw;
  if (since > 0 && since < .16f && !early)
    c = v3(1.1f, .62f, .30f); // the front of the wave glows
  // rows of tiles, and patches where a storm was
  float row = floorf(s->local.y / .85f),
        patch = rnd(id * 3 + floori(s->local.x / 2.4f), floori(s->local.y / 1.9f), 26);
  c = mul(c, .94f + .10f * rnd(id, (int)row, 27) + .14f * s->jn);
  if (patch < .10f)
    c = mul(c, .88f);
  else if (patch > .93f)
    c = mix(c, v3(.98f, .60f, .36f), .3f);
  c = sooty(c);
  Spot q = *s;
  if (s->id & RIDGE) { // low light lies on the ridges
    c = mix(c, v3(1, .72f, .46f), .35f);
    if (now.T < 79)
      q.tone = 0;
  }
  V got = coat(f, &q, c);
  if (q.tone == 2) { // a roof sees much of the sky: its dark side is never as dark as a wall
    q.tone = 1;
    got = mix(got, coat(f, &q, c), .30f + .25f * clamp(s->jn + .3f, 0, 1));
  }
  if (now.lamps > 0 && now.T < LIGHTS_OUT) // the light of the streets on the eaves
    got = add(got, mul(v3(.40f, .17f, .03f), now.lamps * smooth(5.5f, 0, s->local.y + 3 * s->jn)));
  return got;
}
V town_paint_leaf(const Frame *f, Spot *s) {
  float k = rnd(s->id, 1, 64);
  if (now.T > RUINS)
    return ruined(f, s, k < .5f ? v3(.20f, .28f, .31f) : v3(.24f, .32f, .33f), k);
  V c = k < .3f ? v3(.74f, .78f, .26f) : k < .7f ? v3(.46f, .68f, .28f) : v3(.95f, .66f, .22f);
  Spot q = *s;
  if (s->id == LINDEN) // dark against the evening
    return coat(f, s,
        mul(mix(v3(.44f, .62f, .27f), v3(.30f, .22f, .30f), smooth(61, 64.5f, now.T)),
            1 + .25f * s->jn));
  if (s->tone == 2 && s->n.y + .5f * s->jn > .25f) // the sky on the crown
    q.tone = 1;
  return coat(f, &q, mul(c, 1 + .30f * s->jn));
}
V town_paint_cloth(const Frame *f, Spot *s) {
  static const V dye[7] = {{.96f, .94f, .90f}, {.86f, .30f, .24f}, {.40f, .56f, .78f},
      {.96f, .78f, .36f}, {.95f, .92f, .86f}, {.58f, .70f, .50f}, {.92f, .56f, .40f}};
  int k = floori(s->local.z + .5f);
  if (s->id >= 40 || k >= 40)
    return coat(f, s, dye[(k >= 40 ? k - 40 : s->id - 40) % 7]);
  V a = dye[1 + (s->id * 5) % 6];
  return coat(f, s, fmodf(s->local.x + 20, 1.2f) < .6f ? a : v3(.97f, .94f, .88f));
}
V town_paint_stone(const Frame *f, Spot *s) {
  float row = floorf(s->p.y / .9f);
  V c = mul(v3(.84f, .74f, .64f),
      .92f + .12f * rnd(floori((s->p.x + s->p.z) / 1.7f), (int)row, 65) + .08f * s->jn);
  if (fabsf(s->n.y) < .3f) { // tall narrow windows
    float a = s->local.x / 3.6f, wx = fabsf(a - floorf(a) - .5f) * 3.6f, y = s->local.y;
    float wy = s->id & 32 ? y - 3.2f : fmodf(y + .001f, 6.5f) - 3;
    if (wx < .38f && wy > 0 && wy < (s->id & 32 ? 4.4f : 1.9f)) {
      if (now.T > at(33, 1) && now.T < LIGHTS_OUT) {
        s->glow = 1;
        return v3(1, .70f, .32f);
      }
      c = v3(.26f, .22f, .36f);
    }
  }
  return now.T > RUINS ? ruined(f, s, mul(c, .5f), .5f) : coat(f, s, sooty(c));
}

// ---- the ground between the houses -------------------------------------------------------------
// Warm light of strength g on a ground of colour own. coat() tints by the night and takes colour
// out: so much is put in before that the warm light is left.
static V lamplight(const Frame *f, const Spot *s, V own, float g) {
  V t = f->lit[s->tone];
  float a = fminf(sky_air.night, .85f), r = 1.05f * g / fmaxf(t.x, .05f),
        e = .56f * g / fmaxf(t.y, .05f), h = .16f * g / fmaxf(t.z, .05f);
  float grey = a * (.32f * r + .52f * e + .16f * h);
  return add(own, mul(v3(r - grey, e - grey, h - grey), 1 / (1 - a)));
}

V town_floor(const Frame *f, const Spot *s, V c) {
  float x = s->p.x, z = s->p.z, T = now.T, j = s->jn;
  if (T < at(19, 1) || T > 117 || x < -345 || x > 460 || z < -710 || z > 170)
    return c;
  if (T > MERE_COMES && T < MERE_GOES && x > 20 && x < 275 && z < -335) { // the water meadow
    float m = town_mere(x, z);
    if (m > -.12f) // wet ground under the reeds
      return m > -.03f ? v3(.50f, .42f, .38f) : j > 0 ? v3(.46f, .56f, .28f) : v3(.58f, .62f, .30f);
    if (m > -.34f + .3f * j) // rough grass round it, before the fields begin
      return noise(x / 9, z / 9, 35) > .52f ? v3(.62f, .72f, .32f) : v3(.48f, .62f, .28f);
  }
  if (z < -385 || T < floor_born(x, z, j) || (in_waste_of_city(z) && T > at(35, 1)))
    return c;
  float mx = x - MARKET_X, mz = z - MARKET_Z, m = mx * mx + mz * mz * 1.5f, w = river_at(x, z);
  int church = x > 34 && x < 182 && z > -153 && z < -89;
  if (x * x / (122.f * 122) + z * z / (97.f * 97) < 1 || w < 18.5f)
    return c;
  const V paved = {.86f, .75f, .64f};
  if (T > RUINS && in_old_town(x, z)) // rubble and scrub
    return noise(x / 12, z / 12, 39) > .5f ? v3(.27f, .33f, .36f) : v3(.32f, .35f, .43f);
  float lamps = now.lamps * (T < LIGHTS_OUT);
  if (m < 33 * 33 || church) {
    float ring = sqrtf(m);
    if (!church && ring > 26 && ring < 28)
      return v3(.72f, .60f, .54f);
    if (lamps > 0) {
      float u = x / 15 - floorf(x / 15) - .5f, v = z / 15 - floorf(z / 15) - .5f;
      return lamplight(
          f, s, v3(.36f, .27f, .32f), lamps * (.22f + .8f * expf(-(u * u + v * v) * 22)));
    }
    return mul(paved, .93f + .12f * rnd(floori(x / 2.4f), floori(z / 2.4f), 31) + .08f * j);
  }
  int inside = in_old_town(x, z);
  if (T < 70 && x > 214 && x < 300 && z < -262 && z > -372 && w > 21) // the green before the wall
  {
    float u = x + .35f * z, v = z - .2f * x + 5 * noise(x / 20, z / 20, 37);
    if (z < -322 || w < 29)
      return noise(x / 11, z / 11, 36) > .54f ? v3(.70f, .80f, .32f) : v3(.54f, .70f, .28f);
    int bed = floori(v / 6.5f), plot = floori(u / 21); // gardens: beds with paths between them
    if (v / 6.5f - bed < .13f || u / 21 - plot < .06f)
      return v3(.82f, .68f, .50f);
    float k = rnd(bed, plot, 38), row = .5f + .5f * sinf(u * 2.2f);
    V a = k < .25f   ? v3(.46f, .72f, .34f)
          : k < .45f ? v3(.92f, .36f, .28f)
          : k < .62f ? v3(.98f, .78f, .28f)
          : k < .8f  ? v3(.66f, .80f, .42f)
                     : v3(.80f, .52f, .86f);
    return row > .3f ? a : mix(a, v3(.50f, .42f, .30f), .3f);
  }
  if (!inside && town_reach(x, z) == 0 && !(w < 50 && z < -240 && z > -385 && x < 235))
    return c;
  if (w < 34 && (inside || z < -262)) { // the quay, a hem of darker stone at the water
    if (w < 20.5f)
      return v3(.58f, .50f, .52f);
    if (inside)
      return mul(
          v3(.80f, .69f, .58f), .94f + .1f * rnd(floori(x / 3), floori(z / 3), 32) + .08f * j);
    if (w > 23 && w < 26.5f + 2 * j) // the towpath on the other bank, grass on both sides
      return v3(.80f, .68f, .50f);
    return noise(x / 7, z / 7, 34) > .5f ? v3(.50f, .66f, .30f) : v3(.42f, .57f, .28f);
  }
  V q = bent(x, z);
  if (lamps > 0) { // the streets of the old town as strings of warm light
    float v_ = q.z / ROWS, across = (v_ - floorf(v_ + .5f)) * ROWS, u = q.x / 13,
          along = (u - floorf(u + .5f)) * 13;
    float r2 = along * along + 1.6f * across * across,
          g = expf(-r2 / 11) + .30f * expf(-across * across / 9);
    if (fabsf(across) < 5)
      return lamplight(f, s, v3(.30f, .22f, .30f), g * lamps);
  }
  float v = q.z / ROWS, off = fabsf(v - floorf(v + .5f)) * ROWS;
  if (off < .5f * STREET + .9f)
    return mul(v3(.79f, .67f, .58f), .95f + .1f * rnd(floori(x / 3), floori(z / 3), 32) + .08f * j);
  if (off < 15.2f && inside)
    return v3(.62f, .52f, .48f); // lanes and doorsteps
  float bed = rnd(floori(q.x / 5.5f), floori(q.z / 14), 33); // gardens in strips
  return bed < .30f   ? v3(.42f, .58f, .28f)
         : bed < .55f ? v3(.56f, .68f, .32f)
         : bed < .72f ? v3(.60f, .44f, .34f)
         : bed < .86f ? v3(.72f, .74f, .36f)
                      : v3(.36f, .50f, .28f);
}
