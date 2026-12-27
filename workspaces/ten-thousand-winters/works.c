// works.c: the ironworks on the river's west bank, near the camera's way at T 67.5 to 72: a furnace
// that glows, its stoves, a crane, coal wagons, barges. Its chimneys and halls stand in the lists
// of steam.c. All of it is up by 29.1 and goes when the towers come
#include "steam.h"
#include "build.h"
#include "land.h"

#define BANK_TURN .963f // the quay runs with the river here
static const V HEART = {132, 0, -676}; // middle of the great hall
#define RAISED .9f // it stands on a bank of slag, for the meadow round it is wet (town_river.c)
// metres along the quay (downstream), metres in from the river's side
static V yard(float along, float in) {
  V a = level(BANK_TURN), p = add(mad(HEART, a, along), mul(beside(a), in));
  p.y = ground_at(p.x, p.z) + RAISED;
  return p;
}
#define YARD_COMES 66.5f // before the first chimney, so that all of it rises on land
// behind the bank of thrown earth (land.c)
static float slice_born(float along, float in) {
  return .06f + earth_comes(
                    HEART.x + .5712f * along - .8208f * in, HEART.z + .8208f * along + .5712f * in);
}
// ragged towards the fields
static float yard_ends(float in) { return -70 + 26 * noise(in / 13, 4, 87); }
static int on_yard(float x, float z, float a, float in) {
  return x > 95 && a < 96 && in > -40 && in < 44 && river_at(x, z) > 27;
}
int steam_yard(float x, float z) { // the made ground of the works
  float dx = x - HEART.x, dz = z - HEART.z, a = .5712f * dx + .8208f * dz,
        in = -.8208f * dx + .5712f * dz;
  return a > yard_ends(in) && on_yard(x, z, a, in);
}
// begun so much earlier; ready on the half beat after `beat`
#define AHEAD(beat) ((beat) < 1 ? 0 : .3f)
static float there(float beat) {
  return life(
      at(28, 1) + beat * BEAT - AHEAD(beat), .5f + AHEAD(beat), STEAM_WORKS_GONE + .2f * beat, 1);
}

static void made_ground(Frame *f) {
  const float e = 4;
  Part top = part(STEAM_RUBBLE, GRAIN_X, 210), edge = part(STEAM_DECK, GRAIN_X, 5);
  V a = level(BANK_TURN), b = beside(a);
  for (int i = -18; i < 24; i++)
    for (int j = -10; j < 11; j++) {
      V m = add(mad(HEART, a, e * (i + .5f)), mul(b, e * (j + .5f)));
      float up = life(slice_born(e * (i + .5f), e * (j + .5f)), .35f, STEAM_WORKS_GONE + 1, 1);
      const float end[2] = {yard_ends(e * j), yard_ends(e * (j + 1))};
      if (up <= 0 || e * (i + 1) <= fminf(end[0], end[1]) ||
          !on_yard(m.x, m.z, e * (i + .5f), e * (j + .5f)) || !seen(f, m, 4))
        continue;
      V c[4];
      for (int k = 0; k < 4; k++) {
        c[k] = add(mad(HEART, a, fmaxf(e * (k == 1 || k == 2 ? i + 1 : i), end[k > 1])),
            mul(b, e * (k > 1 ? j + 1 : j)));
        c[k].y = fmaxf(ground_at(c[k].x, c[k].z), 0) - .3f + (.3f + RAISED) * up;
      }
      quad(f, c[0], c[1], c[2], c[3], v3(0, 1, 0), top);
      const V out[4] = {mul(b, -1), a, b, mul(a, -1)};
      for (int k = 0; k < 4; k++)
        if (!steam_yard(m.x + e * out[k].x, m.z + e * out[k].z)) {
          V p = c[k], q = c[(k + 1) % 4], down = v3(0, -2.6f, 0);
          quad(f, p, q, add(q, down), add(p, down), out[k], edge);
        }
    }
}

static void furnace(Frame *f) {
  float up = there(1);
  V o = yard(5, -25), Y = v3(0, 1, 0), a = level(BANK_TURN), b = beside(a);
  if (up <= 0 || !seen(f, mad(o, Y, 16), 40))
    return;
  Part shell = part(STEAM_IRON, GRAIN_Y, 1), brick = part(STEAM_BRICK, GRAIN_X, 904),
       fire = part(STEAM_COACH, GRAIN_Y, 77);
  // height, radius
  static const float ring[7][2] = {
      {0, 6.2f}, {5, 5.6f}, {9, 6.6f}, {13, 6.4f}, {24, 4.2f}, {27, 4.0f}, {28.6f, 4.6f}};
  for (int i = 0; i < 6; i++)
    barrel(f, mad(o, Y, ring[i][0] * up), mad(o, Y, ring[i + 1][0] * up), ring[i][1],
        ring[i + 1][1], 14, 0, 904, i == 0 ? brick : shell);
  for (int i = 1; i < 6; i++) // hoops
    barrel(f, mad(o, Y, (4 + 4 * i) * up), mad(o, Y, (4.5f + 4 * i) * up), lerp(7, 4.7f, i / 5.f),
        lerp(7, 4.7f, i / 5.f), 14, 0, 904, part(STEAM_IRON, GRAIN_X, 9));
  // the burning mouth
  barrel(f, mad(o, Y, 28.2f * up), mad(o, Y, (30.2f + .5f * sinf(7 * now.T)) * up), 3.7f, 2.2f, 10,
      1, 77, fire);
  for (int i = 0; i < 9; i++) { // arches round the hearth, iron light behind
    float w = 6.2831853f * i / 9;
    V n = v3(cosf(w), 0, sinf(w)), m = mad(o, n, 6.15f);
    box(f, mad(m, Y, 2 * up), mul(n, .12f), v3(0, 1.5f * up, 0), mul(beside(n), .85f), fire);
  }
  V run = mad(o, b, -7); // the running iron, down to the moulds
  box(f, mad(run, Y, 1.1f), mul(b, 8), v3(0, .12f, 0), mul(a, .45f), fire);
  for (int i = -4; i <= 4; i++)
    box(f, mad(mad(mad(o, b, -12 - .1f * i), a, 1.7f * i), Y, 1.05f), mul(b, 3), v3(0, .1f, 0),
        mul(a, .3f), fire);
  for (int i = 0; i < 3; i++) { // hot stoves with round heads
    float s = there(1.5f + .5f * i);
    V p = add(mad(o, a, -12.5f - 6.6f * i), mul(b, 1));
    if (s <= 0)
      continue;
    barrel(f, p, mad(p, Y, 18 * s), 2.7f, 2.7f, 12, 0, 903, shell);
    barrel(f, mad(p, Y, 18 * s), mad(p, Y, 20 * s), 2.7f, 1.7f, 12, 0, 903, shell);
    barrel(f, mad(p, Y, 20 * s), mad(p, Y, 20.8f * s), 1.7f, .2f, 12, 1, 903, shell);
    beam(f, mad(p, Y, 6 * s), mad(mad(p, a, 6.6f), Y, 6 * s), 1.1f, shell);
  }
  // the great pipe from the mouth to the stoves
  V top = mad(o, Y, 27 * up), knee = add(mad(o, a, -8), v3(0, 31 * up, 0));
  beam(f, top, knee, 1.7f, shell);
  beam(f, knee, add(mad(o, a, -12.5f), v3(0, 18 * up, 0)), 1.7f, shell);
  // the slope up which the ore goes
  V low = add(mad(o, a, 27), v3(0, .5f, 0)), high = add(mad(o, a, 4), v3(0, 28.5f * up, 0));
  for (int e = -1; e <= 1; e += 2)
    beam(f, mad(low, b, 1.3f * e), mad(high, b, 1.3f * e), .5f, shell);
  for (int i = 1; i < 9; i++) {
    V m = mix(low, high, i / 9.f);
    beam(f, mad(m, b, -1.3f), mad(m, b, 1.3f), .3f, shell);
    if (i % 2)
      beam(f, m, v3(m.x, o.y, m.z), .4f, shell);
  }
  float go = .5f - .5f * cosf(1.3f * now.T);
  box(f, add(mix(low, high, .08f + .84f * go), v3(0, 1.1f, 0)), mul(a, 1.3f), v3(0, .9f, 0),
      mul(b, 1), part(STEAM_IRON, GRAIN_X, 6));
}

static void crane(Frame *f, float along, float beat, float phase) {
  float up = there(beat);
  V o = yard(along, -33), Y = v3(0, 1, 0);
  if (up <= 0 || !seen(f, mad(o, Y, 14), 30))
    return;
  Part steel = part(STEAM_IRON, GRAIN_Y, 1);
  V a = level(BANK_TURN), b = beside(a), t[4], p[4];
  for (int i = 0; i < 4; i++) {
    float ea = i == 1 || i == 2 ? 1 : -1, eb = i > 1 ? 1 : -1;
    p[i] = add(mad(o, a, 3.4f * ea), mul(b, 3.4f * eb));
    t[i] = add(add(mad(o, a, 1.3f * ea), mul(b, 1.3f * eb)), v3(0, 15 * up, 0));
    beam(f, p[i], t[i], .5f, steel);
  }
  for (int k = 0; k < 4; k++)
    for (int i = 0; i < 4; i++) {
      int j = (i + 1) % 4;
      beam(f, mix(p[i], t[i], k / 4.f), mix(p[j], t[j], (k + 1) / 4.f), .2f, steel);
      beam(f, mix(p[i], t[i], (k + 1) / 4.f), mix(p[j], t[j], (k + 1) / 4.f), .26f, steel);
    }
  // it swings between barge and heap
  float w = BANK_TURN - 1.57f + .85f * sinf(.55f * now.T + phase);
  V d = level(w), s = beside(d), c = mad(o, Y, 15 * up),
    tip = add(mad(c, d, 19 * up), v3(0, 9.5f * up, 0)), back = mad(c, d, -6.5f);
  block(f, mad(c, d, -2.2f), mul(d, 3.2f), mul(s, 1.7f), 3.4f * up, 20, 904,
      part(STEAM_BRICK, GRAIN_X, 904), part(STEAM_SLATE, GRAIN_X, 903));
  box(f, mad(back, Y, 1), mul(d, 1.2f), v3(0, 1.1f, 0), mul(s, 1.5f), steel);
  for (int e = -1; e <= 1; e += 2)
    beam(f, mad(mad(c, s, 1.1f * e), Y, .8f), tip, .42f, steel);
  V mast = mad(mad(c, Y, 8.5f * up), d, -1);
  beam(f, mad(c, d, -1), mast, .45f, steel);
  beam(f, mast, tip, .16f, steel);
  beam(f, mast, back, .2f, steel);
  for (int i = 1; i < 7; i++)
    beam(f, mad(mix(mad(mad(c, s, 1.1f), Y, .8f), tip, i / 7.f), s, 0),
        mix(mad(mad(c, s, -1.1f), Y, .8f), tip, (i + .6f) / 7.f), .18f, steel);
  V hook = v3(tip.x, lerp(4, 15, .5f + .5f * sinf(1.1f * now.T + phase + 1)) * up + o.y, tip.z);
  beam(f, tip, hook, .12f, steel);
  barrel(f, mad(hook, Y, -1.8f), hook, .7f, 1.2f, 8, 1, 1, part(STEAM_IRON, GRAIN_X, 6));
}

// a long heap
static void coal_heap(Frame *f, V o, V d, float half, float wide, float high, int seed) {
  V s = beside(d), Y = v3(0, 1, 0), ring[12],
    ridge[2] = {add(mad(o, d, -.45f * half), mul(Y, high)),
        add(mad(o, d, .45f * half), mul(Y, high * .9f))};
  for (int i = 0; i < 12; i++) {
    float w = 6.2831853f * i / 12, r = .88f + .24f * rnd(i, seed, 83);
    ring[i] = add(mad(o, d, half * r * cosf(w)), mul(s, wide * r * sinf(w)));
  }
  Part p = part(STEAM_IRON, GRAIN_X, 8);
  for (int i = 0; i < 12; i++) {
    V u = ring[i], v = ring[(i + 1) % 12], m = ridge[i < 3 || i >= 9],
      q = ridge[i + 1 < 3 || i + 1 >= 9];
    V n = norm(cross(sub(v, u), sub(m, u)));
    n = n.y < 0 ? mul(n, -1) : n;
    tri(f, u, v, m, n, n, n, u, v, m, p);
    if (i == 2 || i == 8)
      tri(f, v, m, q, n, n, n, v, m, q, p);
  }
}
// L, w: half its length and width; an arched roof, a painted board, two windows a side, one lit, a
// stovepipe
static void cabin(Frame *f, V o, V d, float L, float w, float h, int board) {
  V s = beside(d), Y = v3(0, 1, 0);
  Part roof = part(STEAM_IRON, GRAIN_X, 2), dark = part(STEAM_IRON, GRAIN_X, 1),
       frame = part(STEAM_IRON, GRAIN_X, 14), wall = part(STEAM_BRICK, GRAIN_X, 904);
  block(f, o, mul(d, L), mul(s, w), h, 20, 904, wall, dark);
  // across, up
  static const float bow[7][2] = {
      {-1, 0}, {-.72f, .20f}, {-.38f, .32f}, {0, .36f}, {.38f, .32f}, {.72f, .20f}, {1, 0}};
  V X = mul(d, L + .32f), top = mad(o, Y, h), edge = mul(Y, -.13f);
  float wide = w + .30f;
  for (int i = 0; i < 6; i++) {
    float z0 = wide * bow[i][0], z1 = wide * bow[i + 1][0], y0 = bow[i][1], y1 = bow[i + 1][1];
    V a = add(top, add(mul(s, z0), mul(Y, y0))), b = add(top, add(mul(s, z1), mul(Y, y1))),
      n = norm(add(mul(s, y0 - y1), mul(Y, z1 - z0)));
    quad(f, sub(a, X), sub(b, X), add(b, X), add(a, X), n, roof);
    for (int e = -1; e <= 1; e += 2) { // its edge, and the wall under the arch
      V g = mad(a, X, (float)e), k = mad(b, X, (float)e), out = mul(d, (float)e),
        in = mul(d, e * -.30f), low = mul(Y, -y0 - .02f), low1 = mul(Y, -y1 - .02f);
      quad(f, g, k, add(k, edge), add(g, edge), out, dark);
      quad(f, add(g, in), add(k, in), add(add(k, in), low1), add(add(g, in), low), out, wall);
    }
  }
  for (int e = -1; e <= 1; e += 2) {
    V out = mul(s, (float)e), side = mad(o, out, w);
    box(f, add(mad(side, Y, h - .02f), mul(out, .29f)), X, mul(Y, .07f), mul(out, .03f), dark);
    box(f, mad(side, Y, .30f * h), mul(d, L + .04f), mul(Y, .15f), mul(out, .05f),
        part(STEAM_IRON, GRAIN_X, board));
    for (int i = -1; i <= 1; i += 2) {
      V m = add(mad(side, Y, .67f * h), mul(d, .48f * L * i)), x = mul(d, .27f), y = mul(Y, .25f),
        c = mad(m, out, .09f);
      box(f, m, mul(d, .36f), mul(Y, .34f), mul(out, .07f), frame);
      face(f, sub(sub(c, x), y), sub(add(c, x), y), add(add(c, x), y), add(sub(c, x), y), out, .70f,
          1.50f, 0, 1, 0, i > 0 ? part(STEAM_COACH, GRAIN_X, 78) : dark);
    }
  }
  V pipe = add(mad(top, d, -.55f * L), mul(s, .45f * w));
  barrel(f, pipe, mad(pipe, Y, 1.25f), .13f, .13f, 7, 0, 1, dark);
  barrel(f, mad(pipe, Y, 1.25f), mad(pipe, Y, 1.48f), .27f, .06f, 7, 1, 1, dark); // its hat
}

// iron, 26 m, heaped with coal; or the tug that draws it
static void barge(Frame *f, V o, V d, float up, int tug, int id) {
  if (up <= 0 || !seen(f, o, 18))
    return;
  float L = tug ? 8 : 13, w = tug ? 2.4f : 3, h = tug ? 1.9f : 1.5f;
  V s = beside(d), Y = v3(0, 1, 0);
  o.y -= 2.4f * (1 - up);
  static const float at_[5][3] = {
      {-1, .72f, 1.1f}, {-.84f, 1, 1}, {.55f, 1, 1}, {.84f, .66f, 1.15f}, {1, .04f, 1.5f}};
  Part hull = part(STEAM_IRON, GRAIN_X, tug ? 7 : 9), rim = part(STEAM_IRON, GRAIN_X, tug ? 6 : 2),
       deck = part(STEAM_IRON, GRAIN_X, 1);
  V t[5][2], b[5][2];
  for (int i = 0; i < 5; i++)
    for (int e = 0; e < 2; e++) {
      t[i][e] = add(
          add(mad(o, d, L * at_[i][0]), mul(s, (e ? w : -w) * at_[i][1])), v3(0, h * at_[i][2], 0));
      b[i][e] = add(add(mad(o, d, .95f * L * at_[i][0]), mul(s, (e ? w : -w) * .86f * at_[i][1])),
          v3(0, -.5f, 0));
    }
  for (int i = 0; i < 4; i++) {
    for (int e = 0; e < 2; e++) {
      V n = norm(cross(sub(t[i + 1][e], t[i][e]), sub(b[i][e], t[i][e]))), k = v3(0, -.3f, 0);
      n = dot(n, s) * (e ? 1 : -1) < 0 ? mul(n, -1) : n;
      quad(f, add(t[i][e], k), add(t[i + 1][e], k), b[i + 1][e], b[i][e], n, hull);
      quad(f, t[i][e], t[i + 1][e], add(t[i + 1][e], k), add(t[i][e], k), n, rim);
    }
    quad(f, mad(t[i][0], Y, -.25f), mad(t[i + 1][0], Y, -.25f), mad(t[i + 1][1], Y, -.25f),
        mad(t[i][1], Y, -.25f), Y, deck);
  }
  quad(f, t[0][0], t[0][1], b[0][1], b[0][0], mul(d, -1), hull);
  if (!tug) {
    for (int i = 0; i < 2; i++)
      coal_heap(
          f, add(mad(o, d, -4.4f + 8.6f * i), v3(0, h - .3f, 0)), d, 4.3f, 2.5f, 2.1f, id * 2 + i);
    cabin(f, add(mad(o, d, -11), v3(0, h - .3f, 0)), d, 1.3f, 1.7f, 1.9f, 14);
    return;
  }
  cabin(f, add(mad(o, d, .6f), v3(0, h - .3f, 0)), d, 2.2f, 1.5f, 2.5f, 6);
  V foot = add(mad(o, d, -2.6f), v3(0, h - .3f, 0));
  barrel(f, foot, mad(foot, Y, 5.4f), .75f, .65f, 9, 0, 1, deck);
  barrel(f, mad(foot, Y, 4), mad(foot, Y, 4.7f), .78f, .76f, 9, 0, 1, part(STEAM_IRON, GRAIN_X, 6));
}

// coal trucks on the sidings
static void wagons(Frame *f, float in, float from, int many, float speed, int id) {
  V a = level(BANK_TURN), b = beside(a), Y = v3(0, 1, 0);
  for (int i = 0; i < many; i++) {
    float up = there(2 + .25f * i);
    V o = yard(from + 6.6f * i + speed * (now.T - 69), in);
    if (up <= 0 || !seen(f, o, 5))
      continue;
    Part body = part(STEAM_IRON, GRAIN_X, (i + id) % 3 ? 9 : 6);
    box(f, mad(o, Y, 1.9f * up), mul(a, 2.8f), v3(0, .8f * up, 0), mul(b, 1.25f), body);
    box(f, mad(o, Y, .8f), mul(a, 2.4f), v3(0, .3f, 0), mul(b, 1), part(STEAM_IRON, GRAIN_X, 1));
    coal_heap(f, mad(o, Y, 2.6f * up), a, 2.6f, 1.1f, .8f, id + i);
  }
}

void steam_works(Frame *f) {
  if (now.T < YARD_COMES || now.T > STEAM_WORKS_GONE + 3)
    return;
  made_ground(f);
  furnace(f);
  crane(f, -24, 2, 0);
  crane(f, 40, 3, 2.1f);
  for (int i = 0; i < 4; i++) { // coal and ore along the quay
    float up = there(1.5f + .5f * i);
    if (up > 0 && seen(f, yard(-40 + 23 * i, -29), 14) && i != 2)
      coal_heap(f, mad(yard(-40 + 23 * i, -26), v3(0, 1, 0), -.3f), level(BANK_TURN), 9, 5,
          5.5f * up, 40 + i);
  }
  wagons(f, -17, -40, 6, 0, 0);
  wagons(f, 19, 8, 7, -1.6f, 3);
  float mid = river_along(184, -716), T = now.T; // the water before the quay
  float west = river_point(mid, 8).x < river_point(mid, -8).x ? 1 : -1;
  for (int i = 0; i < 5; i++) { // two lie at the quay, two come up behind a tug
    int moves = i > 1, tug = i == 2;
    float s = mid + (moves ? 70 + 30.f * (i - 2) - (tug ? 0 : 4) - 5.5f * (T - 69) : -26 + 34 * i);
    V o = river_point(s, west * (moves ? -4.5f : 14)),
      d = norm(sub(river_point(s - 4, 0), river_point(s + 4, 0)));
    d.y = 0;
    barge(f, o, d, there(moves ? 0 : 1 + .5f * i), tug, i);
    if (tug && there(0) > .95f) { // under steam for some time already
      V mouth = river_point(s + 2.6f, west * -4.5f),
        moves = sub(river_point(s - 2.9f, west * -4.5f), mouth);
      steam_wisp(f, add(mouth, v3(0, 7.5f, 0)), v3(.45f * moves.x, 0, .45f * moves.z), .9f, 3.2f,
          at(28, 1) - 4, STEAM_WORKS_GONE - 1, 247);
    }
  }
}
void steam_works_over(Frame *f) { // the light of the fire
  float up = there(1);
  V o = yard(5, -25);
  if (up < .5f || !seen(f, mad(o, v3(0, 1, 0), 30), 6))
    return;
  draw_star(f, mad(o, v3(0, 1, 0), 30 * up), (1.7f + .2f * sinf(9 * now.T)) * up, v3(1, .86f, .50f),
      v3(1, .46f, .14f));
}
V steam_works_floor(const Spot *s, V c) { // cinders, sidings, a quay of stone
  float x = s->p.x, z = s->p.z, T = now.T, dx = x - HEART.x, dz = z - HEART.z;
  float a = .5712f * dx + .8208f * dz, in = -.8208f * dx + .5712f * dz;
  if (T < YARD_COMES || T > STEAM_WORKS_GONE || x < 95 || a < yard_ends(in) || a > 96 || in < -40 ||
      T < slice_born(a, in) || river_at(x, z) < 23)
    return c;
  if (in < -34)
    return mul(v3(.70f, .62f, .60f), .9f + .2f * rnd(floori(a / 2.4f), floori(in / 1.2f), 84));
  for (int i = 0; i < 2; i++) { // two tracks
    float off = in - (i ? 19 : -17);
    if (fabsf(fabsf(off) - .75f) < .16f)
      return v3(.86f, .76f, .72f);
    if (fabsf(off) < 1.5f && fmodf(a + 200, 1.4f) < .5f)
      return v3(.30f, .20f, .22f);
  }
  float worn = noise(x / 9, z / 9, 85);
  return worn > .66f ? v3(.52f, .40f, .38f)
                     : mix(v3(.34f, .28f, .35f), v3(.45f, .35f, .37f),
                           rnd(floori(a / 7), floori(in / 5), 86));
}
