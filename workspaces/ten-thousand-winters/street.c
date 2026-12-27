// street.c: the avenue at night in the rain: its mirror, signs, bridges, cars, trams, people under
// umbrellas, the neon
#include "city.h"
#include "build.h"
#include "street.h"

static int beats_past(float from) { return now.T >= from; }
#define STREET_Y .22f // the avenue lies this much above the land's own mesh
static float street_y(float x, float z) { return ground_at(x, z) + STREET_Y; }

// ---- signs and pictures on the fronts -------------------------------------------------------
// A sign hangs on arms from .8 m to 2.9 m before the wall, a picture stands on struts. Their places
// are worked out once, so that nothing crosses anything and every arm ends in a wall
// y0: above the street. wall: its distance from the middle of the avenue at the foot, the top,
// halfway, and where the stay goes; 0 for none
typedef struct { float z, y0, h, wall[4]; int there, ink; } Sign;
enum { SIGNS = 4 };
#define SIGN_WIDE 2.1f
typedef struct { int side; float z, y, falls; } Board; // y: its foot; falls: when, among the ruins
#define BOARD_HALF 6.5f
#define BOARD_HIGH 8.f
static const Board boards[] = {{-1, -606, 17, 110.6f},    {1, -549.5f, 21, 107.5f},
                               {-1, -514.2f, 15, 111.3f}, {1, -475.9f, 20, 108.2f},
                               {-1, -450.5f, 24, 109.7f}, {1, -650, 24, 0}};
// The two bridges. y: the floor. waits: the brackets are there; comes: it hangs in the air;
// lies: it is on them
typedef struct { float z, y, waits, comes, lies; } Bridge;
static const Bridge bridges_at[] = {{-596.6f, 37, 88.72f, 88.75f, 89.7f},
                                    {-519.6f, 29, 90.6f, 90.95f, 91.95f}};
static Sign signs_at[2][CITY_LOTS][SIGNS];

static float street_at(int side, float z) { return ground_at(side * CITY_FRONT_X, z); }
static int lot_of(float z) { return floori((z - CITY_FIRST_Z) / CITY_LOT); }
static V sign_ink(int k) {
  return k == 0   ? v3(1, .78f, .24f)
         : k == 1 ? v3(.34f, .86f, 1)
         : k == 2 ? v3(1, .96f, .84f)
         : k == 3 ? v3(1, .44f, .18f)
                  : v3(1, .22f, .58f);
}
static float sign_born(int side, int lot, int n) {
  return city_lot_born(side, lot) + 2.42f + .5f * BEAT * n;
}
#define SIGN_LIT .38f // seconds later its light is on
static Sign sign_luck(int side, int lot, int n) {
  int id = city_front_id(side, lot) * 8 + n;
  float r = rnd(id, 2, 130);
  Sign s = {.z = 4 + 9.2f * n + 3 * rnd(id, 1, 130), .y0 = 5.6f + 7 * rnd(id, 3, 130)};
  s.h = 5 + 15 * rnd(id, 4, 130) * rnd(id, 5, 130), s.there = rnd(id, 6, 130) < .8f;
  s.ink = r < .34f ? 0 : r < .60f ? 1 : r < .76f ? 2 : r < .93f ? 3 : 4;
  return s;
}
// how high a sign may reach at z, above the street: its upper arm needs a wall, and there may be
// a bridge
static float room_at(int side, float z, float top) {
  float g = street_at(side, z);
  for (int i = 0; i < COUNT(bridges_at); i++)
    if (fabsf(z - bridges_at[i].z) < 3.4f)
      top = fminf(top, bridges_at[i].y - 7.5f - g);
  while (top > 5 && !city_wall_at(side, z, g + top + .3f))
    top -= .3f;
  return top;
}
static void find_place(Sign *s, int side, int lot) { // z comes as metres along the lot
  float z0 = CITY_FIRST_Z + CITY_LOT * lot + (lot & 1 ? 0 : 7);
  float a = z0 + .8f, b = z0 + CITY_LOT - 7.8f;
  while (a < b && !city_wall_at(side, a - .6f, 5)) // some fronts are narrower than their lot
    a += .2f, b -= .2f;
  float z = clamp(z0 + s->z, a, b), p0 = b, p1 = b, top = s->y0 + s->h;
  for (int i = 0; i < COUNT(boards); i++)
    if (boards[i].side == side && lot_of(boards[i].z) == lot) {
      p0 = boards[i].z - BOARD_HALF - .8f, p1 = boards[i].z + BOARD_HALF + .8f;
      float left = fmaxf(0, p0 - a), right = fmaxf(0, b - p1); // none before a picture: they share
      float at_ = (s->z - 4) / 30.6f * (left + right);         // the rest
      z = at_ < left || right == 0 ? a + at_ : p1 + at_ - left;
    }
  float best = z;
  for (int i = 1; i <= 8 && room_at(side, best, top) < top; i++) { // more wall a little aside?
    float q = z + .4f * ((i + 1) / 2) * (i & 1 ? 1 : -1);
    int there = q >= a && q <= b && (q <= p0 || q >= p1);
    if (there && room_at(side, q, top) > room_at(side, best, top) + 1)
      best = q;
  }
  s->z = best;
  float room = room_at(side, best, top), g = street_at(side, best);
  if (room < top)
    s->h = fmaxf(room - s->y0, fminf(s->h, fminf(7, room - 5.6f))), s->y0 = room - s->h;
  if (s->h < 2.8f)
    s->there = 0;
  float up[4] = {-.1f, s->h + .1f, .5f * s->h, s->h + 1.6f};
  for (int i = 0; i < 4; i++)
    s->wall[i] = city_wall_at(side, best, g + s->y0 + up[i]);
}
static void plan_signs(void) {
  static int known;
  for (int i = 0; i < 2 * CITY_LOTS * SIGNS && !known; i++) {
    int side = i & 1 ? 1 : -1, n = (i >> 1) % SIGNS, lot = i / (2 * SIGNS);
    Sign s = sign_luck(side, lot, n);
    find_place(&s, side, lot);
    signs_at[side > 0][lot][n] = s;
  }
  known = 1;
}
static int touch(float a0, float a1, float b0, float b1) { return a0 < b1 && b0 < a1; }
int street_sign_between(int side, float z0, float z1, float y0, float y1) {
  plan_signs();
  y0 -= 1, y1 += 1; // the street rises and falls a little along a front
  for (int i = 0; i < CITY_LOTS * SIGNS; i++) {
    const Sign *s = &signs_at[side > 0][i / SIGNS][i % SIGNS];
    if (s->there && touch(z0, z1, s->z - .25f, s->z + .25f) &&
        touch(y0, y1, s->y0 - .2f, s->y0 + s->h + 1.6f))
      return 1;
  }
  for (int i = 0; i < COUNT(boards); i++) {
    float z = boards[i].z, y = boards[i].y;
    if (boards[i].side == side && touch(z0, z1, z - BOARD_HALF, z + BOARD_HALF) &&
        touch(y0, y1, y - 1, y + 9))
      return 1;
  }
  for (int i = 0; i < COUNT(bridges_at); i++) { // with the brackets under them
    float z = bridges_at[i].z, y = bridges_at[i].y;
    if (touch(z0, z1, z - 2.6f, z + 2.6f) && touch(y0, y1, y - 5, y + 5))
      return 1;
  }
  return 0;
}
// A flat box that may lean. foot: the middle of its lower face; X, Z: half its sizes, U: up;
// local as in block()
static void tilted_box(Frame *f, V foot, V X, V Z, V U, float h, float y0, float k, Part side,
                       Part top) {
  V up = mul(U, h), nx = norm(X), nz = norm(Z);
  V a = sub(sub(foot, X), Z), b = sub(add(foot, X), Z);
  V c = add(add(foot, X), Z), d = add(sub(foot, X), Z);
  float wx = 2 * len(X), wz = 2 * len(Z);
  face(f, a, b, add(b, up), add(a, up), mul(nz, -1), 0, wx, y0, y0 + h, k, side);
  face(f, b, c, add(c, up), add(b, up), nx, wx, wx + wz, y0, y0 + h, k, side);
  face(f, c, d, add(d, up), add(c, up), nz, wx + wz, 2 * wx + wz, y0, y0 + h, k, side);
  face(f, d, a, add(a, up), add(d, up), mul(nx, -1), 2 * wx + wz, 2 * (wx + wz), y0, y0 + h, k,
       side);
  face(f, add(a, up), add(b, up), add(c, up), add(d, up), U, 0, wx, 0, wz, k, top);
  face(f, a, b, c, d, mul(U, -1), 0, wx, 0, wz, k, top);
}
// Among the ruins the upper fastening gives way first: it leans out over the lower one, then it
// drops, faster and faster. since: seconds; returns 0 when it has gone under
static int breaks_loose(float since, int side, V *foot, V *X, V *U) {
  if (since <= 0)
    return 1;
  float g = fmaxf(0, since - .55f), w = len(*X);
  float a = side * 1.2f * since * since / (1 + .5f * since);
  V hinge = mad(*foot, *X, side * 1.f); // its lower edge on the side of the wall
  *X = v3(w * cosf(a), w * sinf(a), 0), *U = v3(-sinf(a), cosf(a), 0);
  *foot = add(mad(hinge, *X, -side * 1.f), v3(-side * 1.2f * g, -11 * g * g, 0));
  return foot->y > -26;
}
// A picture drops along its wall, leans against it for a moment and slips flat into the water.
// low: the wall at its foot, street: the height there
static int slides_down(float since, float side, float low, float street, V *foot, V *X, V *U) {
  if (since <= 0)
    return 1;
  float hits = sqrtf((foot->y - street) / 9), x = side * foot->x;
  float flat = smooth(hits + .25f, hits + 1.1f, since); // its foot slips away from the wall
  x = lerp(x, fminf(x, low - .95f), smooth(0, .4f, since));
  x -= 2.4f * smooth(.6f * hits, hits, since) + 4.6f * flat * flat;
  float a = asinf(clamp((low - x - .3f) / BOARD_HIGH, 0, 1)) * smooth(0, .5f * hits, since);
  float y = fmaxf(street, foot->y - 9 * since * since) - 1.6f * flat;
  *foot = v3(side * x, y, foot->z);
  *U = v3(side * sinf(a), cosf(a), 0), *X = v3(.14f * cosf(a), -side * .14f * sinf(a), 0);
  return flat < 1;
}
// high: how far up the wall stands
static void hang_sign(Frame *f, int side, int lot, int n, float high) {
  const Sign *s = &signs_at[side > 0][lot][n];
  int id = city_front_id(side, lot) * 8 + n;
  float age = now.T - sign_born(side, lot, n);
  float y = street_at(side, s->z) + s->y0, in = s->wall[0] - .8f;
  if (!s->there || age <= 0 || !seen(f, v3(side * 20.f, y + .5f * s->h, s->z), .5f * s->h + 14))
    return;
  Part iron = part(CITY_CRANE, GRAIN_X, 2);
  float grown = clamp(age / .10f, 0, 1), tip = in - SIGN_WIDE - .12f;
  for (int i = 0; i < 3; i++) { // the arms: below, above, and one to the edge of a tall sign
    float h = i == 0 ? -.09f : i == 1 ? s->h + .09f : .5f * s->h, to = i < 2 ? tip : in;
    if ((i == 2 && s->h < 10) || y + h > high || s->wall[i] == 0)
      continue;
    float wall = s->wall[i];
    V a = v3(side * (wall + .1f), y + h, s->z), b = v3(side * lerp(wall, to, grown), y + h, s->z);
    beam(f, a, b, .17f, iron);
    V stay = v3(side * s->wall[3], y + h + 1.5f, s->z);
    if (i == 1 && grown >= 1 && s->wall[3] > 0 && stay.y < high)
      beam(f, stay, mad(b, v3((float)side, 0, 0), .15f), .07f, iron);
  }
  // it is let down from the upper arm; it falls in the night, or one after the other while we look
  float falls = rnd(id, 7, 130) < .4f ? DARKEST : 107.4f + 3.5f * rnd(id, 8, 130);
  if (side > 0 && lot > 2 && lot < 10) // these houses go early
    falls = fminf(falls, 105.8f + .5f * lot);
  float down = smooth(.08f, .32f, age), up = s->h * (1 - down);
  int lit = age > SIGN_LIT && (age < SIGN_LIT + .06f || age > SIGN_LIT + .13f);
  V X = v3(.5f * SIGN_WIDE, 0, 0), U = v3(0, 1, 0), foot = v3(side * (in - X.x), y, s->z);
  if (down <= 0 || (now.T >= DARKEST && falls <= DARKEST) ||
      (now.T >= DARKEST && !breaks_loose(now.T - falls, side, &foot, &X, &U)))
    return;
  tilted_box(f, mad(foot, U, up), X, v3(0, 0, .22f), U, s->h * down, up, id,
             part(CITY_SIGN, GRAIN_Y, s->ink + 16 * !lit), iron);
}
static float board_born(int i) {
  return city_lot_born(boards[i].side, lot_of(boards[i].z)) + 2.45f + .1f * i;
}
// a frame of struts first, then its picture, strip by strip
static void hang_board(Frame *f, int i, float high) {
  const Board *b = &boards[i];
  float age = now.T - board_born(i), grown = clamp(age / .16f, 0, 1);
  float wall = city_wall_at(b->side, b->z, b->y + 4);
  if (age <= 0 || !seen(f, v3(b->side * 21.f, b->y + 4, b->z), 22))
    return;
  Part iron = part(CITY_CRANE, GRAIN_X, 2);
  float back = wall - .60f, front = back - .28f, side = b->side;
  for (int k = 0; k < 4 && b->y + 2.5f * k + .3f < high; k++) {
    float y = b->y + .3f + 2.45f * k;
    for (int j = 0; j < 6; j++) { // struts, and raking ones at both ends
      float z = b->z - 6 + 2.4f * j;
      V in = v3(side * (wall + .1f), y, z);
      beam(f, in, v3(side * lerp(wall, back - .05f, grown), y, z), .13f, iron);
      if (k < 3 && j % 5 == 0 && grown >= 1)
        beam(f, add(in, v3(0, 2.45f, 0)), v3(side * back, y, z), .10f, iron);
    }
    V rail = v3(side * (back - .02f), y, b->z);
    if (grown >= 1)
      box(f, rail, v3(.07f, 0, 0), v3(0, .07f, 0), v3(0, 0, BOARD_HALF), iron);
  }
  if (now.T >= DARKEST) { // it hangs dark, and comes down in one piece
    V X = v3(.14f, 0, 0), U = v3(0, 1, 0), foot = v3(side * (front + .14f), b->y, b->z);
    Part dark = part(CITY_SIGN, GRAIN_X, i + 16);
    float street = street_at(b->side, b->z), low = city_wall_at(b->side, b->z, 5);
    if (b->falls > 0 && slides_down(now.T - b->falls, side, low, street, &foot, &X, &U))
      tilted_box(f, foot, X, v3(0, 0, BOARD_HALF), U, BOARD_HIGH, 0, 9000 + i, dark, iron);
    return;
  }
  int lit = age > .62f && (age < .68f || age > .76f);
  Part picture = part(CITY_SIGN, GRAIN_X, i + 16 * !lit);
  for (int k = 0; k < 5; k++) {
    float down = BOARD_HIGH * smooth(0, .16f, age - .18f - .055f * k), w = 2 * BOARD_HALF / 5;
    if (down <= .05f)
      continue;
    float z0 = b->z - BOARD_HALF + w * k, y0 = BOARD_HIGH - down;
    float u0 = side < 0 ? .28f + w * k : .56f + 4 * BOARD_HALF - w * k, u1 = u0 - side * w;
    V p = v3(side * front, b->y + y0, z0), q = add(p, v3(0, 0, w)), up = v3(0, down, 0);
    face(f, p, q, add(q, up), add(p, up), v3(-side, 0, 0), u0, u1, y0, BOARD_HIGH, 9000 + i,
         picture);
    V back_of = v3(side * (front + .15f), p.y + .5f * down, z0 + .5f * w); // the case behind it
    box(f, back_of, v3(.13f, 0, 0), v3(0, .5f * down, 0), v3(0, 0, .5f * w), iron);
  }
}
static void signs(Frame *f) {
  plan_signs();
  for (int side = -1; side <= 1; side += 2)
    for (int lot = 0; lot < CITY_LOTS; lot++) {
      float high = now.T < DARKEST ? 999 : city_front_high(side, lot);
      for (int n = 0; n < SIGNS && high > 6; n++)
        hang_sign(f, side, lot, n, high);
    }
  for (int i = 0; i < COUNT(boards); i++) {
    float high = now.T < DARKEST ? 999 : city_front_high(boards[i].side, lot_of(boards[i].z));
    if (high > boards[i].y)
      hang_board(f, i, high);
  }
}

// ---- the two bridges over the avenue --------------------------------------------------------
// A steel truss in one piece. Brackets wait for it on both walls; it comes down on four ropes, dark
// and open, is laid on them, and then gets its glass, its light and its people
enum { BAYS = 15, BENT_AT = 9 };
#define BAY 2.7f
#define TRUSS (BAYS * BAY) // it clears both walls; sleeves close what is left when it lies
#define TRUSS_HIGH 4.1f
typedef struct { V o, x, y; float bent; } Truss; // o: left end of its floor. bent: at the knee
static V on_truss(const Truss *t, float u, float up, float across) {
  float knee = BENT_AT * BAY, past = fmaxf(0, u - knee), c = cosf(t->bent), s = sinf(t->bent);
  V x = t->x, y = t->y, z = cross(x, y), p = mad(t->o, x, fminf(u, knee));
  if (past > 0)
    x = add(mul(t->x, c), mul(t->y, s)), y = sub(mul(t->y, c), mul(t->x, s));
  return mad(mad(mad(p, x, past), y, up), z, across);
}
static void along(Frame *f, const Truss *t, float a, float b, float up, float across, float w,
                  Part p) {
  float knee = BENT_AT * BAY;
  if (t->bent == 0 || b <= knee || a >= knee) {
    beam(f, on_truss(t, a, up, across), on_truss(t, b, up, across), w, p);
    return;
  }
  beam(f, on_truss(t, a, up, across), on_truss(t, knee, up, across), w, p);
  beam(f, on_truss(t, knee + .01f, up, across), on_truss(t, b, up, across), w, p);
}
static void plate(Frame *f, const Truss *t, float a, float b, float up, float half, V n, Part p) {
  quad(f, on_truss(t, a, up, -half), on_truss(t, b, up, -half), on_truss(t, b, up, half),
       on_truss(t, a, up, half), n, p);
}
static void steelwork(Frame *f, const Truss *t, int from, int to) { // its bays from .. to - 1
  Part p = part(CITY_CRANE, GRAIN_X, 2), under = part(CITY_TRAM, GRAIN_X, 10);
  float first = from ? from * BAY : 0, last = to < BAYS ? to * BAY : TRUSS;
  float a0 = from ? first : -.2f, b0 = to < BAYS ? last : TRUSS + .2f;
  for (int e = -1; e <= 1; e += 2) {
    along(f, t, a0, b0, -.25f, 2.3f * e, .5f, p);
    along(f, t, a0, b0, TRUSS_HIGH, 2.3f * e, .42f, p);
    along(f, t, first, last, -.40f, .8f * e, .2f, p);
    for (int i = from; i <= to; i++) {
      float u = i * BAY, w = i % BAYS ? .24f : .42f;
      beam(f, on_truss(t, u, 0, 2.3f * e), on_truss(t, u, TRUSS_HIGH, 2.3f * e), w, p);
    }
    for (int i = from; i < to; i++) { // the ties fall towards the middle, and cross there
      V a = on_truss(t, i * BAY, TRUSS_HIGH, 2.3f * e), b = on_truss(t, (i + 1) * BAY, 0, 2.3f * e);
      V c = on_truss(t, (i + 1) * BAY, TRUSS_HIGH, 2.3f * e), d = on_truss(t, i * BAY, 0, 2.3f * e);
      if (i <= BAYS / 2)
        beam(f, a, b, .19f, p);
      if (i >= BAYS / 2)
        beam(f, c, d, .19f, p);
    }
  }
  for (int i = from; i <= to; i++) {
    beam(f, on_truss(t, i * BAY, -.42f, -2.3f), on_truss(t, i * BAY, -.42f, 2.3f), .36f, p);
    V l = on_truss(t, i * BAY, TRUSS_HIGH, -2.3f), r = on_truss(t, i * BAY, TRUSS_HIGH, 2.3f);
    beam(f, l, r, .24f, p);
    if (i < to) {
      float e = i & 1 ? 2.2f : -2.2f;
      beam(f, on_truss(t, i * BAY, -.46f, e), on_truss(t, (i + 1) * BAY, -.46f, -e), .13f, p);
    }
  }
  Part roof = part(CITY_ROOF, GRAIN_X, 3);
  if (now.T >= DARKEST) { // among the ruins some sheets of floor and roof are left
    for (int i = from; i < to; i++) {
      V n = norm(sub(on_truss(t, (i + .5f) * BAY, 1, 0), on_truss(t, (i + .5f) * BAY, 0, 0)));
      if (rnd(i, from, 165) < .6f)
        plate(f, t, i * BAY, (i + 1) * BAY - .01f, -.14f, 2.2f, n, under);
      if (rnd(i, from, 166) < .4f)
        plate(f, t, i * BAY, (i + 1) * BAY - .01f, TRUSS_HIGH + .22f, 2.45f, n, roof);
    }
    return;
  }
  for (int i = 0; i < 2; i++) { // floor and roof, up to the knee and from it on
    float a = i ? BENT_AT * BAY + .01f : 0, b = i ? TRUSS : BENT_AT * BAY;
    V n = norm(sub(on_truss(t, a, 1, 0), on_truss(t, a, 0, 0)));
    plate(f, t, a, b, -.14f, 2.2f, mul(n, -1), under);
    plate(f, t, a, b, TRUSS_HIGH + .22f, 2.45f, n, roof);
  }
}
static float pane_set(int k, int i) { // the glass, pane after pane from both ends
  return bridges_at[k].lies + .10f + .04f * fmaxf(0, fminf(i, BAYS - 1 - i));
}
static void glass(Frame *f, const Truss *t, int k, float left, float right) {
  Part p = part(CITY_TRAM, GRAIN_X, 9);
  for (int i = -1; i <= BAYS; i++) {
    float u0 = i < 0 ? -left : i * BAY, u1 = i == BAYS ? TRUSS + right : (i + 1) * BAY;
    if (now.T < pane_set(k, i) || u1 - u0 < .05f)
      continue;
    for (int e = -1; e <= 1; e += 2)
      face(f, on_truss(t, u0, 0, 2.05f * e), on_truss(t, u1, 0, 2.05f * e),
           on_truss(t, u1, TRUSS_HIGH, 2.05f * e), on_truss(t, u0, TRUSS_HIGH, 2.05f * e),
           v3(0, 0, e), u0, u1, 0, TRUSS_HIGH, 9100 + k, p);
  }
}
// two consoles with struts, a beam across them. x: the wall behind, low: the one under the struts
static void bracket(Frame *f, const Bridge *b, int side, float grown) {
  Part p = part(CITY_CRANE, GRAIN_X, 2);
  float x = city_wall_at(side, b->z, b->y), low = city_wall_at(side, b->z, b->y - 4.6f);
  float y = b->y - .85f, reach = lerp(x, 19.1f, grown);
  for (int e = -1; e <= 1; e += 2) {
    float z = b->z + 1.9f * e;
    beam(f, v3(side * (x + .2f), y, z), v3(side * reach, y, z), .42f, p);
    V foot = v3(side * (low + .1f), y - 3.6f, z);
    beam(f, foot, v3(side * lerp(low, 19.5f, grown), y - 3.6f * (1 - grown), z), .32f, p);
    V edge = v3(side * (low + .35f), y, z); // where the lower part of the house stands further out:
    if (x > low + .5f)                      // a post on the edge of its roof
      beam(f, mad(edge, v3(0, -3, 0), 1), edge, .36f, p);
  }
  if (grown > .95f)
    box(f, v3(side * 19.7f, y + .1f, b->z), v3(.2f, 0, 0), v3(0, .2f, 0), v3(0, 0, 2.5f), p);
}
// high: where they end; loose: metres they have gone up again
static void ropes(Frame *f, const Truss *t, float z, float high, float loose) {
  Part p = part(CITY_CRANE, GRAIN_Y, 2);
  for (int i = 0; i < 4; i++) {
    int right = i & 1;
    float u = right ? TRUSS - 1.5f * BAY : 1.5f * BAY, across = i & 2 ? 2.3f : -2.3f;
    V hook = on_truss(t, u, TRUSS_HIGH + 2.4f, across);
    V top = v3((right ? 1 : -1) * (.5f * TRUSS - 1.5f * BAY), high, z + across);
    hook.y += loose;
    beam(f, hook, top, .13f, p);
    box(f, hook, v3(.22f, 0, 0), v3(0, .42f, 0), v3(0, 0, .16f), p);
    if (loose <= 0) // two slings
      for (int e = -1; e <= 1; e += 2)
        beam(f, hook, on_truss(t, u + 1.5f * BAY * e, TRUSS_HIGH + .1f, across), .09f, p);
  }
}
static void bridge(Frame *f, int k) {
  const Bridge *b = &bridges_at[k];
  float T = now.T;
  if (T < b->waits || !seen(f, v3(0, b->y + 15, b->z), 50))
    return;
  for (int side = -1; side <= 1; side += 2)
    bracket(f, b, side, smooth(b->waits, b->waits + .2f, T));
  if (T < b->comes)
    return;
  float way = clamp((T - b->comes) / (b->lies - b->comes), 0, 1), left = 1 - way;
  float high = 62 * powf(left, 2.1f), swing = 1.3f * left * sinf(7 * way + k);
  float lean = .030f * left * sinf(9 * way + 1 + 2 * k);
  Truss t = {.x = v3(cosf(lean), sinf(lean), 0), .y = v3(-sinf(lean), cosf(lean), 0)};
  t.o = mad(v3(0, b->y + high, b->z + swing), t.x, -.5f * TRUSS);
  steelwork(f, &t, 0, BAYS);
  if (T < b->lies + .35f)
    ropes(f, &t, b->z, 150, 260 * powf(fmaxf(0, T - b->lies - .06f), 1.6f));
  if (way < 1)
    return;
  float out = smooth(b->lies, b->lies + .12f, T);
  float l = out * (city_wall_at(-1, b->z, b->y) - .5f * TRUSS);
  float r = out * (city_wall_at(1, b->z, b->y) - .5f * TRUSS);
  Part p = part(CITY_CRANE, GRAIN_X, 2);
  for (int e = 0; e < 2 && out > .1f; e++) { // the sleeves
    float a = e ? TRUSS : -l, c = e ? TRUSS + r : 0;
    V half = v3(.5f * (c - a), 0, 0), floor_ = on_truss(&t, .5f * (a + c), -.3f, 0);
    box(f, floor_, half, v3(0, .3f, 0), v3(0, 0, 2.2f), p);
    box(f, mad(floor_, t.y, TRUSS_HIGH + .3f), half, v3(0, .22f, 0), v3(0, 0, 2.3f), p);
  }
  glass(f, &t, k, l, r);
}
// Among the ruins. The first bridge lies across the street on its cars, broken at the knee, one end
// up on the cornice of the house beside it. The second is torn: the longer part hangs from its left
// bracket with the end in the water, the shorter one lies below its right one
enum { TORN = 11 };
#define PROP_GONE 109.9f // that house is a heap: the end comes down
// its point u is at `at`
static Truss piece_of(V at, float u, float turn, float rises, float roll, float bent) {
  V x = v3(cosf(turn) * cosf(rises), sinf(rises), sinf(turn) * cosf(rises));
  V z = norm(cross(x, v3(0, 1, 0))), y = add(mul(cross(z, x), cosf(roll)), mul(z, sinf(roll)));
  return (Truss){mad(at, x, -u), x, y, bent};
}
static void torn_end(Frame *f, const Truss *t, float u, int way) { // its chords stick out, bent
  Part steel = part(CITY_CRANE, GRAIN_X, 2);
  for (int i = 0; i < 4; i++) {
    float up = i & 1 ? TRUSS_HIGH : -.25f, e = i & 2 ? 2.3f : -2.3f;
    float l = way * (.6f + rnd(i, way, 168));
    V a = on_truss(t, u, up, e), b = on_truss(t, u + l, up + .5f * rnd(i, 2, 168) - .3f, e * .95f);
    V c = on_truss(t, u + 1.7f * l, up + 1.4f * rnd(i, 3, 168) - .8f, e * .8f);
    beam(f, a, b, .36f, steel), beam(f, b, c, .22f, steel);
  }
}
static int below_a_bridge(V p) { // cars that lie under it now
  float a = p.z - bridges_at[0].z - .10f * p.x, b = p.z - bridges_at[1].z;
  return now.T >= DARKEST && (fabsf(a) < 5.2f || (fabsf(b) < 5.6f && p.x > 4 && p.x < 21));
}
static void fallen_bridges(Frame *f) {
  for (int k = 0; k < COUNT(bridges_at); k++)
    for (int side = -1; side <= 1; side += 2)
      if (city_front_high(side, lot_of(bridges_at[k].z)) > bridges_at[k].y + 1)
        bracket(f, &bridges_at[k], side, 1);
  float z = bridges_at[0].z, y = bridges_at[1].y;
  float goes = now.T - PROP_GONE, falls = clamp(5 * goes * fabsf(goes), 0, 1);
  Truss lies = piece_of(v3(-17.6f, 2.15f, z - 2), 0, .10f, 0, .07f, lerp(.24f, -.02f, falls));
  steelwork(f, &lies, 0, BAYS);
  z = bridges_at[1].z;
  Truss below = piece_of(v3(7.4f, 3, z + .2f), TORN * BAY, -.07f, .05f, .45f, 0);
  steelwork(f, &below, TORN, BAYS), torn_end(f, &below, TORN * BAY, -1);
  if (city_front_high(-1, lot_of(z)) < y)
    return;
  Truss hangs = piece_of(v3(-19.1f, y - .05f, z), 0, 0, -1.169f, 0, .22f);
  steelwork(f, &hangs, 0, TORN), torn_end(f, &hangs, TORN * BAY, 1);
}
static void bridges(Frame *f) {
  if (now.T >= DARKEST) {
    fallen_bridges(f);
    return;
  }
  for (int k = 0; k < COUNT(bridges_at); k++)
    bridge(f, k);
}

// ---- lamps --------------------------------------------------------------------------------------
// The first blow of the falling tower (BLOWS in land.c) sends a wave through the street. It knocks
// over what still stands: seconds since it came to p, and which way that goes
static float hit_by_wave(V p, V *to) {
  float dx = p.x - 5, dz = p.z + 392, d = sqrtf(dx * dx + dz * dz) + .01f;
  float root = 7744 - 64 * fmaxf(0, d - 14);
  *to = v3(dx / d, 0, dz / d);
  return root <= 0 ? -1 : now.T - 113.11f - (88 - sqrtf(root)) / 32;
}
static V tipped(V v, V to, float a) { // v turned by a from upright towards `to`
  if (a <= 0)
    return v;
  float there = dot(v, to), c = cosf(a), n = sinf(a);
  V rest = v3(v.x - to.x * there, 0, v.z - to.z * there);
  return add(add(rest, mul(to, there * c + v.y * n)), v3(0, v.y * c - there * n, 0));
}
static float falls_over(float since, float takes) { // 0..1, faster and faster
  float t = clamp(since / takes, 0, 1);
  return t * t;
}
#define SNOWED_IN 114.95f // where they lie the snow has covered them
static float snowed(float deep) { return deep * smooth(114.1f, 114.9f, now.T); }
static void street_lamps(Frame *f) {
  if (now.T < at(35, 1) || now.T > SNOWED_IN)
    return;
  float bend = smooth(107, 115, now.T);
  for (int i = 0; i < CITY_LAMPS; i++)
    for (int e = -1; e <= 1; e += 2) {
      float z = -832 + CITY_LAMP_STEP * i, x = 16.5f * e, up = rise(city_lamp_born(z), .3f);
      if (up <= 0 || !seen(f, v3(x, 5, z), 12))
        continue;
      V to, o = v3(x, ground_at(x, z), z);
      float since = hit_by_wave(o, &to), first = rnd(i, e + 5, 88) < .3f ? .45f : 1;
      float a = first * falls_over(since, .5f) + (1 - first) * falls_over(since - .35f, .4f);
      to = norm(v3(.25f * to.x, 0, to.z < 0 ? -1 : 1)); // along the street: the arm lies as well
      a *= 1.52f;
      o.y -= snowed(1.5f);
      V top = add(o, tipped(v3(-2.6f * e * bend * rnd(i, e + 2, 88), 9 * up, 0), to, a));
      V arm = add(top, tipped(v3(-2.8f * e, .4f, 0), to, a)), Y = tipped(v3(0, 1, 0), to, a);
      V X = tipped(v3(1, 0, 0), to, a), Z = tipped(v3(0, 0, 1), to, a);
      Part iron = part(CITY_CRANE, GRAIN_Y, 2);
      barrel(f, o, top, .16f, .09f, 6, 0, 1, iron);
      beam(f, top, arm, .13f, iron);
      box(f, mad(arm, Y, .1f), mul(X, .75f), mul(Y, .09f), mul(Z, .24f), iron);
      if (city_lit(o))
        box(f, mad(arm, Y, -.03f), mul(X, .62f), mul(Y, .06f), mul(Z, .18f),
            part(CITY_LAMP, GRAIN_X, 0));
    }
}

// ---- a light and its mirror image in the wet: a strip from the light's foot towards the eye -----
static void streak(Frame *f, V p, float high, int ink) {
  V eye = f->cam.o;
  float gy = street_y(p.x, p.z), H = eye.y - gy, dx = p.x - eye.x, dz = p.z - eye.z,
        D = sqrtf(dx * dx + dz * dz);
  if (now.wet < .2f || !city_lit(p) || D > 260 || D < 6 || H < 2 || H > 60)
    return;
  float m = H / (H + high), m0 = m * .62f, m1 = fminf(m * 1.12f, .995f), w = .32f + D * .0035f;
  V s = v3(-dz / D, 0, dx / D), a = v3(eye.x + dx * m0, gy + .05f, eye.z + dz * m0),
    b = v3(eye.x + dx * m1, gy + .05f, eye.z + dz * m1);
  a.y = street_y(a.x, a.z) + .05f, b.y = street_y(b.x, b.z) + .05f;
  face(f, mad(a, s, -w), mad(a, s, w), mad(b, s, w), mad(b, s, -w), v3(0, 1, 0), -1, 1,
      (m0 - m) / m, (m1 - m) / m, ink, part(CITY_STREAK, GRAIN_X, ink));
}

// ---- what drives --------------------------------------------------------------------------------
static float street_time(void) { return fminf(now.T, CITY_OUT); } // on 42.1 the cars stand still
// small and lit; none in the outer lane, so that never two go abreast
static int is_bus(int id) { return rnd(id, 7, 87) < .14f && id / 40 != 3; }
static void car(Frame *f, V o, V d, int id) {
  V s = beside(d), Y = v3(0, 1, 0);
  if (!seen(f, o, 4))
    return;
  int van = is_bus(id);
  Part p = part(CITY_CAR, GRAIN_X, id * 2), glass = part(CITY_CAR, GRAIN_X, id * 2 + 1),
       l = part(CITY_LAMP, GRAIN_X, 1), r = part(CITY_LAMP, GRAIN_X, 2);
  V a = mad(o, Y, .32f);
  if (van) {
    box(f, mad(a, Y, 1.0f), mul(d, 2.6f), v3(0, 1.0f, 0), mul(s, .98f), p);
    box(f, mad(mad(a, Y, 1.35f), d, 1.9f), mul(d, .75f), v3(0, .42f, 0), mul(s, 1.0f), glass);
  } else {
    box(f, mad(a, Y, .36f), mul(d, 2.25f), v3(0, .36f, 0), mul(s, .92f), p);
    V m = mad(mad(a, Y, .72f), d, -.2f); // the cabin, narrower at the top
    V b0 = mad(m, d, -1.45f), b1 = mad(m, d, 1.25f), t0 = add(mad(m, d, -.95f), v3(0, .62f, 0)),
      t1 = add(mad(m, d, .45f), v3(0, .62f, 0)), w = mul(s, .84f), n = mul(s, .68f);
    quad(f, sub(b0, w), sub(b1, w), sub(t1, n), sub(t0, n), norm(sub(mul(s, -1), v3(0, -.3f, 0))),
        glass);
    quad(f, add(b0, w), add(b1, w), add(t1, n), add(t0, n), norm(add(s, v3(0, .3f, 0))), glass);
    quad(f, sub(b0, w), add(b0, w), add(t0, n), sub(t0, n), norm(add(mul(d, -1), v3(0, .8f, 0))),
        glass);
    quad(f, sub(b1, w), add(b1, w), add(t1, n), sub(t1, n), norm(add(d, v3(0, 1.2f, 0))), glass);
    quad(f, sub(t0, n), sub(t1, n), add(t1, n), add(t0, n), Y, p);
  }
  box(f, mad(o, Y, .30f), mul(d, 1.9f), v3(0, .20f, 0), mul(s, .8f), part(CITY_CRANE, GRAIN_X, 2));
  if (len(sub(o, f->cam.o)) < 60) { // near: wheels with hubs, mirrors, bumpers, a number plate
    Part tyre = part(CITY_CRANE, GRAIN_X, 2), hub = part(CITY_CRANE, GRAIN_X, 3);
    float r = van ? .42f : .35f, l0 = van ? 1.65f : 1.4f, w = van ? 1.0f : .94f;
    for (int e = -1; e <= 1; e += 2) {
      for (int k = -1; k <= 1; k += 2) {
        V c = add(mad(mad(o, d, l0 * k), Y, r), mul(s, e * (w - .16f)));
        barrel(f, c, mad(c, s, .20f * e), r, r, 14, 0, 1, tyre);
        barrel(f, mad(c, s, .20f * e), mad(c, s, .23f * e), .55f * r, .50f * r, 10, 0, 1, hub);
      }
      box(f, add(mad(mad(o, d, van ? 2.3f : .85f), Y, van ? 1.6f : 1.12f), mul(s, e * (w + .12f))),
          mul(d, .07f), v3(0, .09f, 0), mul(s, .12f), tyre);
      box(f, mad(mad(o, d, e * (van ? 2.66f : 2.31f)), Y, .46f), mul(d, .06f), v3(0, .08f, 0),
          mul(s, w * .96f), hub);
    }
  }
  if (!city_lit(o))
    return;
  float back = van ? 2.62f : 2.27f;
  for (int e = -1; e <= 1; e += 2) {
    V q = add(mad(mad(o, d, back), s, .64f * e), v3(0, .74f, 0)),
      t = add(mad(mad(o, d, -back), s, .66f * e), v3(0, .82f, 0));
    box(f, q, mul(d, .05f), v3(0, .13f, 0), mul(s, .22f), l);
    box(f, t, mul(d, .05f), v3(0, .11f, 0), mul(s, .24f), r);
  }
  int towards = dot(d, sub(f->cam.o, o)) > 0;
  streak(f, mad(o, d, towards ? back : -back), .8f, towards ? 1 : 2);
}
// The lanes part at the island. Where the avenue ends, those that come towards us (up = 0) turn in
// from the left, round the house at the corner. z: along the lane; d: which way it drives there
#define CORNER 62.f // metres of a lane beyond the end of the avenue
static V lane_at(float x, float z, int up, V *d) {
  float k = 1 - clamp((fabsf(z + 420) - 9) / 17, 0, 1), aside = fabsf(x) < 9.4f ? 1.3f : .5f;
  float steep = 6 * k * (1 - k) / 17 * (z > -420 ? -1 : 1), side = x > 0 ? 1.f : -1.f;
  V p = v3(x + side * aside * k * k * (3 - 2 * k), 0, z);
  *d = mul(norm(v3(side * aside * steep, 0, 1)), up ? 1.f : -1.f);
  const V turn = v3(-15.2f, 0, -330); // clear of the last lamp post
  if (up || z <= turn.z)
    return p;
  float r = x - turn.x, a = fminf((z - turn.z) / r, 1.5707963f), on_ = z - turn.z - 1.5707963f * r;
  *d = v3(sinf(a), 0, -cosf(a));
  return add(turn, v3(r * cosf(a) - fmaxf(0, on_), 0, r * sinf(a)));
}
// The first cars. Nobody comes into being before our eyes: those that drive with us start behind
// the lens and overtake us, those that come towards us start far away. Within three seconds both
// have the places that the clock gives them.
#define CARS_FROM 85.05f
#define CARS_TO 88.45f
// z as it is now, or 1e9 for one that is not there yet
static float let_in(float z, float at_start, int up) {
  if (now.T >= CARS_TO)
    return z;
  float d = at_start - eye_at(CARS_FROM).z,
        late = powf(1 - clamp((now.T - CARS_FROM) / (CARS_TO - CARS_FROM), 0, 1), 1.7f);
  if (now.T < CARS_FROM)
    return 1e9f;
  if (up)
    z -= d < 205 ? 215 * late : 0;
  else if (d < -5 && z < eye_at(now.T).z + 150)
    return 1e9f;
  else
    z += 260 * late;
  return z > -325 + CORNER || now.T < city_road_born(z) + .2f ? 1e9f : z;
}
#define LANE 520.f // after so many metres the cars of a lane come again
#define STANDS 502.f // where the first one waits, metres from the beginning of the lane
#define BRAKES 40.f
static int lane_has(int id) { return rnd(id, 2, 87) >= .22f; }
static float lane_start(int id, float speed) { // where in its lane it is when the first cars come
  float q = (id % 40 + .6f * rnd(id, 1, 87)) * LANE / 26 + speed * (CARS_FROM - 80);
  return q - LANE * floorf(q / LANE);
}
// Who drives up the avenue finds a red light at its end, slows down and waits behind the others
static float waits_at(int id, float speed, float q) {
  float start = lane_start(id, speed), stand = STANDS;
  for (int j = id / 40 * 40; j < id / 40 * 40 + 26; j++) {
    float other = lane_start(j, speed);
    if (lane_has(j) && other > start && other < STANDS - BRAKES)
      stand -= 7;
  }
  float u = clamp((q - stand + BRAKES) / (2 * BRAKES), 0, 1);
  return u > 0 ? stand - BRAKES + BRAKES * u * (2 - u) : q;
}
static void lane_car(Frame *f, int id, float q, float start, float x, float sunk) {
  int up = id / 40 > 1;
  float z = let_in(-845 + q, -845 + start, up);
  if (z > 0)
    return;
  V d, o = lane_at(x, z, up, &d);
  if (below_a_bridge(o))
    return;
  o.y = street_y(o.x, o.z) - sunk;
  car(f, o, d, id);
}
static void traffic(Frame *f) {
  float T = street_time(), under = smooth(111.5f, 114.2f, now.T); // among the ruins they go under
  float sunk = 2.2f * smooth(107, 113, now.T) + .9f * under;
  if (now.T < at(35, 1) || now.T > 114.2f)
    return;
  for (int lane = 0; lane < 4; lane++) // two lanes up, two down
    for (int i = 0; i < 26; i++) {
      int id = lane * 40 + i, up = lane > 1;
      float speed = up ? 13.f + lane : -13.f - lane, start = lane_start(id, speed);
      float x = lane == 0 ? -11.2f : lane == 1 ? -7.6f : lane == 2 ? 7.6f : 11.2f;
      float q = start + speed * (T - CARS_FROM), lap = q - LANE * floorf(q / LANE);
      x += .5f * (rnd(id, 4, 87) - .5f);
      if (!lane_has(id))
        continue;
      if (up && start < STANDS - BRAKES)
        lane_car(f, id, waits_at(id, speed, q), start, x, sunk);
      if (!up || q >= LANE)
        lane_car(f, id, lap, start, x, sunk);
      if (!up && lap < CORNER) // the next one is still behind the corner
        lane_car(f, id, lap + LANE, start, x, sunk);
    }
  for (int k = 0; k <= 5; k++) // the cross streets
    for (int i = 0; i < 26; i++) {
      int id = 300 + k * 40 + i, up = i & 1;
      float span = 720, q = i * span / 26 + (up ? 11.f : -11.f) * (T - 80);
      q -= span * floorf(q / span);
      float x = -460 + q, z = CITY_FIRST_Z + 85 * k + (up ? -3 : 3);
      // by then the first walls hide where they begin
      if (rnd(id, 3, 87) < .3f || river_at(x, z) < 24 || ground_at(x, z) > 40 || fabsf(x) < 26 ||
          now.T < CARS_TO)
        continue;
      car(f, v3(x, ground_at(x, z) + .1f - sunk, z), v3(up ? 1 : -1, 0, 0), id);
    }
  // Trams on the middle of the avenue, three cars each; one at 0 would touch the lens. The third
  // would reach the stone while we look, and there it cannot turn: it comes on its next round
  for (int i = 1; i < 5; i++) {
    int up = i & 1;
    float span = 460, q = i * 97.f + (up ? 10.f : -10.f) * (T - 80);
    q -= span * floorf(q / span);
    // the first one comes from behind us
    float z0 = -835 + q - (i == 1 ? 60 * smooth(CARS_TO, at(36, 1), now.T) : 0),
          x = up ? 2.1f : -2.1f;
    if ((i == 3 && now.T < 96) || (i != 4 && now.T < at(36, 1)))
      continue;
    for (int c = -1; c <= 1; c++) {
      float z = z0 + 10.4f * c;
      if (z > -452 || z < -838 || now.T < city_road_born(z) + .2f)
        continue;
      V o = v3(x, street_y(x, z) + .45f - sunk - 1.3f * under, z);
      if (!seen(f, o, 8))
        continue;
      block(f, o, v3(1.2f, 0, 0), v3(0, 0, 5), 2.9f, 0, 9200 + i, part(CITY_TRAM, GRAIN_X, i),
          part(CITY_ROOF, GRAIN_X, 3));
      // its roof: a raised ridge with louvres, two boxes, and on the middle car the pole
      if (len(sub(o, f->cam.o)) < 170) {
        Part ridge = part(CITY_TRAM, GRAIN_X, 8), dark = part(CITY_CRANE, GRAIN_X, 92);
        block(f, add(o, v3(0, 2.9f, 0)), v3(.62f, 0, 0), v3(0, 0, 4.3f), .42f, 0, 9200 + i, ridge,
            ridge);
        for (int e = 0; e < 7; e++)
          block(f, add(o, v3(0, 3.32f, -3.6f + 1.2f * e)), v3(.5f, 0, 0), v3(0, 0, .16f), .10f, 0,
              9200 + i, dark, dark);
        for (int e = -1; e <= 1; e += 2)
          block(f, add(o, v3(1.12f * e, 2.9f, 0)), v3(.07f, 0, 0), v3(0, 0, 4.9f), .10f, 0,
              9200 + i, ridge, ridge);
        if (c == 0 && now.T < DARKEST) {
          V k0 = add(o, v3(0, 3.4f, 1.2f)), k1 = add(o, v3(0, 4.6f, -.4f)),
            k2 = add(o, v3(0, 5.8f, 1));
          beam(f, k0, k1, .12f, dark), beam(f, k1, k2, .12f, dark),
              beam(f, add(k2, v3(-.9f, 0, 0)), add(k2, v3(.9f, 0, 0)), .14f, dark);
        }
      }
      if (city_burning() && c == (up ? 1 : -1) && (up ? f->cam.o.z > z : f->cam.o.z < z))
        streak(f, v3(x, 0, z + (up ? 5 : -5)), 1.8f, 1);
    }
  }
}
// Somebody: legs that step, a coat that widens downwards, shoulders, a head, one arm that holds the
// umbrella. way: 1 up the avenue. From afar (near = 0) without knees, feet, arms and stick, and all
// the rest is the same, so that nobody sees the one become the other
static void walker(Frame *f, V o, float up, float way, float swing, int i, int near) {
  Part p = part(CITY_CRANE, GRAIN_Y, 93 + (i / 3 & 1)), limb = part(CITY_CRANE, GRAIN_Y, 95);
  Part roof = part(CITY_CAR, GRAIN_X, 20001 + 2 * i);
  V Y = v3(0, up, 0), Z = v3(0, 0, way), X = v3(way, 0, 0);
  float tall = .94f + .10f * rnd(i, 5, 132), wide = .9f + .3f * rnd(i, 6, 132);
  for (int e = -1; e <= 1; e += 2) { // hip, knee, heel, toe
    float s = .30f * swing * e;
    float lift = .10f * fmaxf(0, e * cosf(asinf(clamp(swing, -1, 1))) * .5f + .5f * swing * e);
    V hip = add(add(o, mul(Y, .86f)), mul(X, .09f * e));
    V foot = add(add(add(o, mul(Y, .05f + lift)), mul(X, .10f * e)), mul(Z, s));
    V knee = add(mix(hip, foot, .5f), mul(Z, .07f));
    if (!near) {
      beam(f, hip, foot, .14f, limb);
      continue;
    }
    beam(f, hip, knee, .15f, limb), beam(f, knee, foot, .12f, limb);
    beam(f, mad(foot, Z, -.05f), mad(foot, Z, .20f), .09f, limb);
  }
  V hem = add(o, mul(Y, .56f)), waist = add(o, mul(Y, 1.05f * tall));
  V top = add(o, mul(Y, 1.42f * tall)), neck = add(o, mul(Y, 1.52f * tall));
  barrel(f, hem, waist, .31f * wide, .20f * wide, 8, 0, 1, p);
  barrel(f, waist, top, .20f * wide, .23f * wide, 8, 0, 1, p);
  barrel(f, top, neck, .23f * wide, .07f, 8, 1, 1, p); // the shoulders slope up to the neck
  lump(f, add(o, mul(Y, 1.66f * tall)), .125f, 1.2f, .04f, i, 0, v3(0, 1, 0), near ? 9 : 5,
       near ? 6 : 4, p);
  V grip = add(add(add(o, mul(Y, 1.18f)), mul(Z, .27f)), mul(X, .10f));
  V shoulder = add(add(o, mul(Y, 1.38f * tall)), mul(X, .22f * wide));
  V elbow = add(add(o, mul(Y, 1.08f)), mul(X, .27f * wide));
  if (near) { // the arm with the umbrella, the other one, and the stick
    beam(f, shoulder, elbow, .11f, limb), beam(f, elbow, grip, .09f, limb);
    V other = mul(shoulder, 1), swings = mul(Z, -.22f * swing);
    other.x = 2 * o.x - shoulder.x;
    beam(f, other, add(add(other, mul(Y, -.62f)), swings), .10f, limb);
    beam(f, mad(grip, Y, -.10f), add(o, mul(Y, 2.34f)), .035f, limb);
  }
  V rim = add(o, mul(Y, 1.86f)), bend = add(o, mul(Y, 2.10f)), tip = add(o, mul(Y, 2.22f));
  barrel(f, rim, bend, .70f * up, .42f * up, 8, 0, (float)i, roof); // the umbrella's roof is round
  barrel(f, bend, tip, .42f * up, .03f, 8, 0, (float)i, roof);
}
// Three lanes on a pavement: one before the lamp posts, two between them and the awnings and
// scaffolds. All in a lane go the same way at the same pace, so nobody walks through anybody. At
// the end of the avenue they turn the corner; on the right the first lane goes round the next house
enum { WALKERS = 288, LANES = 6 };
#define WALK 552.f // metres of a lane
static V walks(int i, float T, int *way) {
  int k = i % LANES, side = k & 1 ? 1 : -1, lane = k / 2;
  float x = lane == 0 ? 14.85f : lane == 1 ? 17.41f : 18.87f;
  x += (lane == 0 ? .9f : .05f) * (rnd(i, 3, 132) - .5f);
  *way = (k == 0 || k == 3 || k == 4) ? -1 : 1;
  float s = (i / LANES + .78f * rnd(i, 1, 132)) * WALK * LANES / WALKERS;
  s += *way * (1.15f + .5f * rnd(k, 2, 132)) * (T - 80);
  s -= WALK * floorf(s / WALK);
  float corner = k == 1 ? 536.6f : 503 + CITY_FRONT_X - x, past = fmaxf(0, s - corner);
  return v3(side * (x + past), 0, -840 + s - past);
}
static void people(Frame *f) { // dots under umbrellas on both pavements
  float T = street_time();
  if (now.T < at(35, 3) || now.T >= CITY_OUT + 4)
    return;
  float leave = smooth(CITY_OUT + .5f, CITY_OUT + 3.5f, now.T); // they have gone home
  for (int i = 0; i < WALKERS; i++) {
    int way;
    V o = walks(i, T, &way);
    float up = rise(at(35, 3) + 2 * rnd(i, 4, 132), .25f) * (1 - leave);
    o.y = street_y(o.x, o.z);
    if (up <= .02f || !seen(f, v3(o.x, 1.5f, o.z), 2))
      continue;
    walker(f, o, up, way, sinf(T * 7 + i), i, len(sub(o, f->cam.o)) < 70);
  }
}
// ---- the neon sign ------------------------------------------------------------------------------
#define SIGN_ON at(39, 3)
static int neon_burns(void) { // two flickers from 39.2 on, then it stays
  float t = now.T - at(39, 2);
  return now.T < at(41, 4) + .47f && (now.T >= SIGN_ON || on(t, .08f, .17f) || on(t, .33f, .46f));
}
typedef struct { V a, b; int letter; } Tube;
enum { MAX_TUBES = 100 };
static Tube tubes[MAX_TUBES];
static int n_tubes;
typedef struct { V at, X, Y, Z; } Stand; // the sign as one stiff piece, from its left lower end
static V on_sign(const Stand *s, float x, float y, float z) {
  return add(add(add(s->at, mul(s->X, x)), mul(s->Y, y)), mul(s->Z, z));
}
static void trace(const Stand *o, const float (*p)[2], int n, float scale, int letter) {
  for (int i = 0; i + 1 < n && n_tubes < MAX_TUBES; i++)
    tubes[n_tubes++] = (Tube){on_sign(o, p[i][0] * scale, p[i][1] * scale, 0),
                              on_sign(o, p[i + 1][0] * scale, p[i + 1][1] * scale, 0), letter};
}
static int bow(float (*p)[2], int n, float x, float y, float rx, float ry, float from, float to) {
  for (int i = 0; i <= 14; i++) {
    float a = from + (to - from) * i / 14;
    p[n][0] = x + rx * cosf(a), p[n][1] = y + ry * sinf(a), n++;
  }
  return n;
}
static void letters(const Stand *o, float s) { // o n d a, one height s for the small letters
  const float pi = 3.14159265f;
  float p[40][2];
  int n = 0;
  n_tubes = 0;
  trace(o, p, bow(p, 0, .5f, .5f, .44f, .5f, 0, 2 * pi), s, 0);
  p[n][0] = 1.20f, p[n][1] = 0, n++;
  n = bow(p, n, 1.58f, .62f, .38f, .38f, pi, 0), p[n][0] = 1.96f, p[n][1] = 0, n++;
  trace(o, p, n, s, 1);
  trace(o, (const float[][2]){{1.20f, .6f}, {1.20f, 1}}, 2, s, 1);
  trace(o, p, bow(p, 0, 2.62f, .5f, .40f, .5f, 0, 2 * pi), s, 2);
  trace(o, (const float[][2]){{3.02f, 0}, {3.02f, 1.5f}}, 2, s, 2);
  trace(o, p, bow(p, 0, 3.70f, .5f, .40f, .5f, 0, 2 * pi), s, 3);
  trace(o, (const float[][2]){{4.10f, 0}, {4.10f, 1}}, 2, s, 3);
}
// It stands on the roof of its house and is no wider than that: posts on the edge towards us, each
// with a strut down to the roof behind it, rails, and then the tubes, one after the other. When the
// house goes down it rides on its roof, is thrown back on the heap, and the heap takes it in
#define LETTER 6.f // height of the small letters
static void neon(Frame *f) {
  const float s = LETTER, r = .052f * s, left = -.05f * s, wide = 4.26f * s;
  float T = now.T, up = rise(at(38, 1), .35f), since = T - 112.76f;
  float gone = smooth(113.6f, 115.4f, T);
  if (up <= .1f || gone >= 1 || !seen(f, v3(SIGN_AT.x, 45, SIGN_AT.z), 70))
    return;
  float roof = T < at(45, 3) ? SIGN_AT.y : fmaxf(city_signed_roof(), 4.6f - 9 * gone);
  float back = -.10f * smooth(0, .22f, since) + .74f * smooth(.30f, .62f, since) + .5f * gone;
  float roll = -.13f * smooth(.02f, .40f, since) + .05f * smooth(.46f, .60f, since);
  V X = v3(cosf(roll), sinf(roll), 0), Z = v3(0, -sinf(back), cosf(back)), Y = cross(Z, X);
  V middle = v3(SIGN_AT.x, roof + 1.9f, SIGN_AT.z - 11);
  Stand at_ = {mad(middle, X, -2.08f * s), X, Y, Z}, *o = &at_;
  letters(o, s);
  n_tubes = (int)(n_tubes * clamp((T - at(38, 1) - .3f) / .5f, 0, 1));
  for (int i = 0; i < n_tubes; i++) {
    const Tube *t = &tubes[i];
    barrel(f, t->a, t->b, r, r, 7, 0, 0, part(CITY_NEON, GRAIN_X, t->letter));
    V fwd = mul(Z, -.8f * r);
    barrel(f, add(t->a, fwd), add(t->b, fwd), .42f * r, .42f * r, 5, 0, 0,
           part(CITY_NEON, GRAIN_X, 8));
  }
  V a = on_sign(o, left, -.17f * s, 0);
  V b = on_sign(o, left + wide * clamp(up * 2 - 1, .01f, 1), -.17f * s, 0); // the cyan line below
  barrel(f, a, b, .6f * r, .6f * r, 6, 1, 0, part(CITY_NEON, GRAIN_X, 9));
  Part steel = part(CITY_CRANE, GRAIN_X, 2);
  for (int i = 0; i < 9; i++) {
    float x = left + wide * i / 8, high = (i > 4 && i < 7 ? 1.55f : 1.1f) * s * up;
    beam(f, on_sign(o, x, -2.2f, .9f), on_sign(o, x, high, .9f), .24f, steel);
    beam(f, on_sign(o, x, -2.2f, 7.4f), on_sign(o, x, .8f * s * up, .9f), .2f, steel);
    if (i)
      beam(f, on_sign(o, x - wide / 8, -1.7f, .9f), on_sign(o, x, s * up, .9f), .13f, steel);
  }
  for (int i = 0; i < 4 && up > .5f; i++) {
    float y = (-.22f + .43f * i) * s * up;
    beam(f, on_sign(o, left, y, .9f), on_sign(o, left + wide, y, .9f), .2f, steel);
  }
}

// ---- barbers' poles beside some doors, near the island ------------------------------------------
static void barbers(Frame *f) {
  static const float at_[][2] = {{-1, -484.7f}, {1, -476.7f},  {-1, -449.2f},
                                {1, -460.7f},  {1, -526.2f}, {-1, -534.2f}};
  if (now.T < 90 || now.T >= DARKEST) // they are gone when the night is over
    return;
  for (int i = 0; i < COUNT(at_); i++) {
    float x = at_[i][0] * (CITY_FRONT_X - .55f), z = at_[i][1];
    V o = v3(x, street_y(x, z) + 1.25f, z), Y = v3(0, 1, 0);
    if (!seen(f, o, 3))
      continue;
    Part iron = part(CITY_CRANE, GRAIN_Y, 2);
    barrel(f, o, mad(o, Y, 1.25f), .17f, .17f, 10, 0, 1, part(CITY_LEDGE, GRAIN_Y, 4998));
    barrel(f, mad(o, Y, -.14f), o, .12f, .22f, 10, 0, 1, iron);
    barrel(f, mad(o, Y, 1.25f), mad(o, Y, 1.42f), .22f, .10f, 10, 0, 1, iron);
    beam(f, mad(o, Y, .1f), add(mad(o, Y, .1f), v3(.6f * at_[i][0], 0, 0)), .06f, iron);
    beam(f, mad(o, Y, 1.2f), add(mad(o, Y, 1.2f), v3(.6f * at_[i][0], 0, 0)), .06f, iron);
  }
}
// ---- steam from gratings at the kerb: thin strokes that rise, lean and part ---------------------
static void gratings(Frame *f) {
  static const float at_[][2] = {{-13.0f, -478}, {13.2f, -506}, {-13.1f, -533}, {13.0f, -451}};
  if (now.T < 90 || now.T > at(41, 4))
    return;
  for (int k = 0; k < COUNT(at_); k++)
    for (int i = 0; i < 22; i++) {
      float lives = 2.2f, a = fmodf(now.T + lives * i / 22 + k, lives) / lives, high = 5.5f * a,
            z = at_[k][1], x = at_[k][0];
      int n = i + 50 * k;
      float sway = (.25f + 1.3f * a) * sinf(2.3f * a + 6.28f * rnd(n, 1, 164) + .8f * now.T);
      V p = v3(x + sway + .5f * a, street_y(x, z) + .1f + high,
            z + .8f * (rnd(n, 2, 164) - .5f) * (1 + 2 * a)),
        q = add(p, v3(.35f * cosf(2.3f * a + n), .55f + .5f * a, 0));
      if (seen(f, p, 2))
        draw_line(f, p, q, .20f + .55f * a, i % 3 ? v3(.62f, .46f, .70f) : v3(.92f, .70f, .66f),
            (Pen){.min = 1, .fade = .52f + .46f * a, .taper = 1});
    }
}

// ---- the island of the stone: a kerb, cobbles, a low railing, two lamps ----------------------
// The railing is open towards us, and where a lamp stands one bay of it is left out. The posts are
// spread evenly from the far side up to a lamp, and one bay follows after it
// e: which side; j counts half bays
static V rail_at(V middle, int e, int j, float bend, float up, float lies) {
  float a = j <= 12 ? 1.9234f * j / 12 : 1.9234f + .1571f * (j - 12), out = 5.05f;
  if (up > 0)
    out += .7f * bend * rnd(e * 20 + j, 3, 150);
  if (lies > 0)
    out += up * sinf(lies), up *= cosf(lies);
  return add(middle, v3(out * e * sinf(a), up, out * cosf(a)));
}
static void railing(Frame *f, V middle, float up, float bend, float lies) {
  Part iron = part(CITY_CRANE, GRAIN_Y, 2);
  for (int e = -1; e <= 1; e += 2)
    for (int j = 0; j <= 16; j++) {
      if (j % 2 == 0 && (j || e > 0))
        beam(f, rail_at(middle, e, j, bend, 0, 0), rail_at(middle, e, j, bend, .8f * up, lies),
             .07f, iron);
      if (j == 12 || j == 13 || j == 16 || rnd(e * 20 + j, 4, 150) <= .5f * bend)
        continue;
      for (int k = 0; k < 2; k++) {
        float y = (k ? .42f : .8f) * up;
        beam(f, rail_at(middle, e, j, bend, y, lies), rail_at(middle, e, j + 1, bend, y, lies),
             k ? .04f : .06f, iron);
      }
    }
}
static void island(Frame *f) {
  float T = now.T, up = rise(87.6f, .4f), bend = smooth(107.5f, 112, T);
  float gy = street_y(0, STONE_AT.z) - .5f * smooth(108, 111, T) - snowed(.6f);
  V o = v3(STONE_AT.x, gy, STONE_AT.z), Y = v3(0, 1, 0), to;
  if (up <= 0 || T > SNOWED_IN || !seen(f, o, 12))
    return;
  enum { N = 40 };
  Part kerb = part(CITY_LEDGE, GRAIN_X, 7000), iron = part(CITY_CRANE, GRAIN_Y, 2),
       cobbles = part(CITY_STREET, GRAIN_X, 2);
  float high = .18f * up;
  for (int i = 0; i < N; i++) {
    float a = 6.2831853f * i / N, b = 6.2831853f * (i + 1) / N;
    V u = v3(sinf(a), 0, cosf(a)), v = v3(sinf(b), 0, cosf(b)), lift = v3(0, high, 0),
      top = add(o, lift);
    V p = mad(o, u, CITY_ISLAND), q = mad(o, v, CITY_ISLAND), p1 = mad(top, u, CITY_ISLAND - .3f),
      q1 = mad(top, v, CITY_ISLAND - .3f);
    quad(f, p, q, add(q, lift), add(p, lift), u, kerb);
    quad(f, add(p, lift), add(q, lift), q1, p1, Y, kerb);
    quad(f, p1, q1, mad(top, v, 2.6f), mad(top, u, 2.6f), Y, cobbles);
    tri(f, mad(top, u, 2.6f), mad(top, v, 2.6f), top, Y, Y, Y, top, top, top, cobbles);
  }
  railing(f, add(o, v3(0, high, 0)), up, bend, 1.5f * falls_over(hit_by_wave(o, &to), .4f));
  for (int e = -1; e <= 1; e += 2) { // a lantern on a slender post
    V l = city_island_lamp(e), foot = v3(l.x, gy + high - snowed(.7f), l.z);
    // the wave throws the right one over; the left one leans, iced over, and then goes down as well
    float since = hit_by_wave(foot, &to), a = 1.38f * falls_over(since, .45f);
    if (e < 0)
      a = .60f * falls_over(since, .35f) + .78f * falls_over(T - 113.9f, .5f);
    to = norm(add(to, v3(.9f * e, 0, 0)));
    V high_ = v3(.5f * e * bend * up, (l.y - gy - snowed(.6f) - high) * up, 0);
    V head = add(foot, tipped(high_, to, a)), U = tipped(Y, to, a);
    barrel(f, foot, mad(foot, U, .5f * up), .20f, .13f, 8, 0, 1, iron);
    barrel(f, foot, mad(head, U, -.32f), .08f, .06f, 6, 0, 1, iron);
    barrel(f, mad(head, U, .30f), mad(head, U, .62f), .36f, .05f, 8, 0, 1, iron);
    barrel(f, mad(head, U, -.36f), mad(head, U, -.28f), .16f, .22f, 8, 0, 1, iron);
    Part lit = part(CITY_LAMP, GRAIN_X, 0), dark = part(CITY_CAR, GRAIN_X, 1);
    barrel(f, mad(head, U, -.28f), mad(head, U, .30f), .20f, .29f, 8, 0, 1,
           city_island_lit() ? lit : dark);
  }
}

// ---- the part of the street ---------------------------------------------------------------------
void city_street(Frame *f) {
  float T = now.T;
  if (T < at(35, 1) || T > 117)
    return;
  Part p = part(CITY_STREET, GRAIN_X, 1);
  float sink = .5f * smooth(108, 111, T); // earth and grass over it
  if (T < 111)
    for (int j = 0; j < 87; j++) {
      float z0 = -846 + 6.f * j, z1 = z0 + 6;
      if (T < city_road_born(z0) - .03f || !seen(f, v3(0, 2, z0 + 3), 25))
        continue;
      if (T < city_road_born(z1) + .03f) { // the front runs through it: cut along its edge
        if (river_at(0, z1) < 24)
          continue;
        for (int i = 0; i < 60; i++) {
          float xa = -22.3f + 44.6f * i / 60, xb = -22.3f + 44.6f * (i + 1) / 60,
                ea = clamp(city_road_end(xa), z0, z1), eb = clamp(city_road_end(xb), z0, z1);
          if (ea <= z0 && eb <= z0)
            continue;
          V a = v3(xa, street_y(xa, z0), z0), b = v3(xb, street_y(xb, z0), z0),
            c = v3(xb, street_y(xb, eb), eb), d = v3(xa, street_y(xa, ea), ea);
          V up = v3(0, 1, 0);
          if (eb > z0)
            tri(f, a, b, c, up, up, up, a, b, c, p);
          if (ea > z0)
            tri(f, a, c, d, up, up, up, a, c, d, p);
        }
        continue;
      }
      static const float xs[] = {-22.3f, -13.6f, -5, 5, 13.6f, 22.3f};
      for (int i = 0; i < 5; i++) {
        V a = v3(xs[i], 0, z0), b = v3(xs[i + 1], 0, z0), c = v3(xs[i + 1], 0, z1),
          d = v3(xs[i], 0, z1);
        a.y = street_y(a.x, z0) - sink, b.y = street_y(b.x, z0) - sink,
        c.y = street_y(c.x, z1) - sink, d.y = street_y(d.x, z1) - sink;
        if (river_at(xs[i], z1) < 24)
          continue;
        quad(f, a, b, c, d, v3(0, 1, 0), p);
      }
    }
  street_lamps(f);
  barbers(f);
  island(f);
  signs(f);
  bridges(f);
  traffic(f);
  people(f);
  neon(f);
}

static void rain(Frame *f) {
  float T = now.T, much = smooth(at(35, 1), at(35, 3), T) * (1 - smooth(96.2f, 97.3f, T));
  if (much <= 0)
    return;
  const float wide = 30, high = 22;
  // how we travel: the drops lean against it
  V eye = f->cam.o, ride = mul(sub(eye_at(T + .05f), eye_at(T - .05f)), 10);
  // drops of a box that repeats through the world; the one round the eye is drawn
  for (int i = 0; i < 760 * much; i++) {
    float speed = 24 + 6 * rnd(i, 4, 92);
    float x = wide * rnd(i, 1, 92) + 2 * T, z = wide * rnd(i, 2, 92),
          y = high * rnd(i, 3, 92) - speed * T;
    V p = v3(x - wide * roundf((x - eye.x) / wide), y - high * roundf((y - eye.y) / high),
        z - wide * roundf((z - eye.z) / wide));
    V q = to_camera(f, p);
    if (q.z < 2.2f || !seen(f, p, 2))
      continue;
    V d = mul(sub(v3(2, -speed, 0), mul(ride, .55f)), .024f);
    draw_line(f, p, sub(p, d), .014f, i % 5 ? v3(.60f, .60f, .94f) : v3(.98f, .86f, .90f),
        (Pen){.min = .9f, .fade = .42f, .taper = 1});
  }
}
void city_street_over(Frame *f) {
  if (!beats_past(at(35, 1)))
    return;
  for (int i = 0; i < CITY_LAMPS; i++)
    for (int e = -1; e <= 1; e += 2) {
      float z = -832 + CITY_LAMP_STEP * i;
      V p = v3(13.7f * e, ground_at(16.5f * e, z) + 9.3f, z);
      if (now.T > city_lamp_born(z) + .2f && city_lit(p) && seen(f, p, 2))
        draw_star(f, p, .5f, v3(1, .95f, .82f), v3(1, .70f, .34f));
    }
  if (neon_burns() && seen(f, SIGN_AT, 30)) // its breath in the rain
    for (int i = 0; i < n_tubes; i++) {
      draw_line(f, tubes[i].a, tubes[i].b, 4.2f, v3(1, .16f, .54f), (Pen){.min = 2, .fade = .90f});
      draw_line(f, tubes[i].a, tubes[i].b, 2.0f, v3(1, .30f, .62f), (Pen){.min = 1, .fade = .80f});
    }
  gratings(f);
  if (city_island_lit())
    for (int e = -1; e <= 1; e += 2)
      draw_star(f, city_island_lamp(e), .8f, v3(1, .97f, .86f), v3(1, .74f, .36f));
  if (now.T >= at(41, 4) + .47f) // the last window, high in the tower at the river
    draw_disc(f, v3(SIGN_AT.x - 5.4f, SIGN_AT.y - 5.6f, SIGN_AT.z - 13.3f), 1.9f, v3(1, .82f, .44f),
        4.2f);
  rain(f);
}

// ---- colours ------------------------------------------------------------------------------------
// three random numbers of the little facet of water at p; they grow with distance
static V shared_ripple(const Frame *f, V p) {
  float dx = p.x - f->cam.o.x, dz = p.z - f->cam.o.z, d = sqrtf(dx * dx + dz * dz) + 1,
        H = fmaxf(3, f->cam.o.y - p.y), F = f->cam.f * 540 / f->cam.cy;
  int deep = floori(log2f(fmaxf(.05f, 7 * d * d / (H * F)))),
      broad = floori(log2f(fmaxf(.05f, 30 * d / F)));
  float lz = exp2f((float)deep), lx = exp2f((float)broad);
  int row = floori(p.z / lz), col = floori(p.x / lx + rnd(row, deep, 140));
  return v3(rnd(col, row, 141 + deep), rnd(col, row, 171 + broad), rnd(col, row, 211));
}
static V cobble(const Spot *s) { // rings of setts round the stone; the wet lies between them
  float dx = s->p.x - STONE_AT.x, dz = s->p.z - STONE_AT.z, r = sqrtf(dx * dx + dz * dz),
        ring = floorf(r / .36f), n = floorf(6.2831853f * (ring + .5f) * .36f / .46f);
  float a = (atan2f(dx, dz) / 6.2831853f + .5f) * n + .5f * rnd((int)ring, 1, 151),
        u = a - floorf(a), v = r / .36f - ring;
  V c = mix(v3(.36f, .31f, .46f), v3(.56f, .47f, .58f), rnd((int)ring, floori(a), 152));
  return u < .12f || v < .14f ? v3(.17f, .15f, .28f) : c;
}
static V asphalt(const Frame *f, const Spot *s) { // the avenue before anything shines on it
  float x = s->p.x, z = s->p.z, ax = fabsf(x), cz = (z - CITY_FIRST_Z) / (2 * CITY_LOT),
        nz = fabsf(cz - roundf(cz)) * 2 * CITY_LOT;
  int cross = nz < 5.6f;
  V a = ax < 13.6f || cross ? v3(.25f, .23f, .36f) : v3(.42f, .37f, .50f);
  a = mul(
      a, .92f + .16f * rnd(floori(x / 1.3f), floori(z / 9 + .5f * (floori(x / 1.3f) & 1)), 142));
  float behind = now.T < 89 ? city_road_end(x) - z : 99; // metres behind the front of the asphalt
  if (behind < .7f && noise(x * .35f, now.T * 3, 223) > .42f)
    return v3(.62f, .52f, .68f); // here and there its wet rim gives back the sky
  if (behind < 9) // it runs out over the old setts
    a = mix(v3(.45f, .39f, .47f), a, smooth(-1, 8, behind + 5 * s->jn));
  // the bars of a crossing one after the other
  if (behind > 14 + 1.5f * (ax < 13.6f && nz > 6 && nz < 8.8f ? x + 13.6f : 0) &&
      !cross && ax < 13.6f && !(z > -446 && z < -394)) {
    if (nz > 6 && nz < 8.8f && fmodf(x + 90, 1.5f) < .75f)
      a = v3(.80f, .76f, .82f); // crossing
    else if (nz > 10 && (fabsf(ax - 1.35f) < .07f || fabsf(ax - 2.85f) < .07f))
      a = v3(.56f, .54f, .72f); // rails
    else if (nz > 10 && fabsf(ax - 9.4f) < .10f && fmodf(z + 900, 7) < 3)
      a = v3(.80f, .76f, .80f);
  } else if (!cross && ax > 13.6f && ax < 13.9f)
    a = v3(.62f, .56f, .66f); // kerb
  (void)f;
  return a;
}
// light that lies on the avenue; what the wet mirrors, how fully
typedef struct { V light, mirrored; float cover; } Shine;
static Shine shine(const Frame *f, const Spot *s, V facet) {
  float x = s->p.x, z = s->p.z, T = now.T, ax = fabsf(x);
  V light = city_flash(s->p);
  float on = smooth(.10f, .45f, T - city_road_born(z) + .08f * s->jn);
  if (on > 0) { // pools under the lamps
    float dz = z + 832 - CITY_LAMP_STEP * roundf((z + 832) / CITY_LAMP_STEP), dx = ax - 13.7f,
          g = expf(-(dx * dx + dz * dz) / 34);
    light = add(light, mul(v3(.74f * on, .42f * on, .20f * on), g > .62f   ? .85f
                                                                : g > .28f ? .5f
                                                                : g > .08f ? .24f
                                                                           : .10f));
  }
  if (city_island_lit()) // the two lamps of the island
    for (int e = -1; e <= 1; e += 2) {
      V l = city_island_lamp(e);
      float ex = x - l.x, ez = z - l.z, g = expf(-(ex * ex + ez * ez) / 26) * (.8f + .4f * facet.y);
      light = add(light, mul(v3(.78f, .50f, .22f), g > .5f    ? .72f
                                                   : g > .2f  ? .42f
                                                   : g > .06f ? .18f
                                                              : 0));
    }
  float wet = now.wet;
  if (wet < .05f)
    return (Shine){light, light, 0};
  float dx = x - f->cam.o.x, dz = z - f->cam.o.z, d = sqrtf(dx * dx + dz * dz) + .01f,
        slope = (f->cam.o.y - s->p.y) / d;
  dx = dx / d + .020f * (facet.y - .5f), dz /= d;
  // a facet tilts the ray up or down: every light becomes an upright streak
  float k = slope * exp2f(1.5f * (facet.x - .5f));
  light = add(mul(light, 1 - .35f * wet), mul(f->sky.band[2], .16f * wet)); // the sky in the wet
  Shine none = {light, light, 0};
  if (facet.z > .82f)
    return none;
  if (city_island_lit())
    for (int e = -1; e <= 1; e += 2) { // their images, upright and broken
      V l = city_island_lamp(e);
      float far = (l.x - x) * dx + (l.z - z) * dz, off = fabsf((l.x - x) * dz - (l.z - z) * dx),
            lh = k * far;
      if (far > 0 && far < 60 && off < .30f + .012f * far && lh > 2.6f && lh < 7.5f)
        return (Shine){light, v3(1, .84f, .52f), wet};
    }
  float side = dx > 0 ? 1.f : -1.f;
  int sd = side > 0 ? 1 : -1;
  float D = (side * CITY_FRONT_X - x) / (fabsf(dx) < 2e-3f ? 2e-3f * side : dx), h = k * D,
        hz = z + dz * D;
  if (dz > 0) { // the neon at the end of the street
    float E = (SIGN_AT.z - z) / dz, nx = x + dx * E, nh = k * E;
    if (E > 0 && T > SIGN_ON && fabsf(nx - SIGN_AT.x) < 13 && nh > SIGN_AT.y - 4 &&
        nh < SIGN_AT.y + 13 && (D < 0 || hz > -340))
      return (Shine){light, v3(1, .20f, .56f), wet};
  }
  // the row of lamps on that side
  float DL = (side * 13.7f - x) / (fabsf(dx) < 2e-3f ? 2e-3f * side : dx);
  if (DL > 0) {
    float lz = z + dz * DL, li = roundf((lz + 832) / CITY_LAMP_STEP),
          off = fabsf(lz - (li * CITY_LAMP_STEP - 832)) * fabsf(dx), lh = k * DL;
    if (li >= 0 && li < CITY_LAMPS && off < .42f + DL * .004f && lh > 6 && lh < 13 &&
        T > city_lamp_born(li * CITY_LAMP_STEP - 832))
      return (Shine){light, v3(1, .80f, .46f), wet};
  }
  int lot = floori((hz - CITY_FIRST_Z) / CITY_LOT);
  if (D > 0 && D < 420 && lot >= 0 && lot < CITY_LOTS) {
    float z0 = CITY_FIRST_Z + CITY_LOT * lot + (lot & 1 ? 0 : 7), z1 = z0 + CITY_LOT - 7,
          up = clamp((T - city_lot_born(sd, lot)) / 3.f, 0, 1);
    if (hz > z0 && hz < z1) {
      for (int n = 0; n < SIGNS; n++) {
        Sign b = signs_at[sd > 0][lot][n];
        if (b.there && T > sign_born(sd, lot, n) + SIGN_LIT && fabsf(hz - b.z) < .9f + .01f * D &&
            h > b.y0 && h < b.y0 + b.h)
          return (Shine){light, sign_ink(b.ink), .95f * wet};
      }
      if (h < city_front_height(sd, lot) * up) {
        int shines;
        V w = city_window(
            city_front_id(sd, lot), side > 0 ? 300 + z1 - hz : 100 + hz - z0, h, 3, 99, &shines);
        if (shines)
          return (Shine){light, mul(w, .94f), .88f * wet};
      }
    }
  }
  return none;
}
static V lit_street(const Frame *f, const Spot *s, V a, V facet) {
  Shine l = shine(f, s, facet);
  return mix(add(coat(f, s, a), l.light), l.mirrored, l.cover);
}
V city_paint_street(const Frame *f, Spot *s) {
  V a = s->id == 2 ? cobble(s) : asphalt(f, s);
  if (now.moss > 0 && noise(s->p.x * .12f, s->p.z * .12f, 110) < .1f + .75f * now.moss)
    a = mix(v3(.36f, .52f, .26f), v3(.50f, .64f, .30f), rnd(floori(s->p.x), floori(s->p.z), 111));
  if (!city_lit(s->p))
    return coat(f, s, a);
  return lit_street(f, s, a, shared_ripple(f, s->p));
}
V city_paint_streak(const Frame *f, Spot *s) {
  V facet = shared_ripple(f, s->p);
  float far = fabsf(s->local.y) * (s->local.y < 0 ? 2.4f : 6), across = fabsf(s->local.x);
  if (facet.x > .15f + .85f * far && across < 1.05f - .6f * facet.y)
    return s->local.z > 1.5f ? v3(1, .20f, .22f) : v3(1, .95f, .84f);
  return lit_street(f, s, asphalt(f, s), facet);
}
static float sign_high(int id) { // from the number that hang_sign gives it
  int front = id / 8, right = front >= city_front_id(1, 0);
  return signs_at[right][front - city_front_id(right ? 1 : -1, 0)][id % 8].h;
}
static V sign_colour(const Spot *s, int id) { // what is on it when its light burns
  float u = s->local.x, y = s->local.y;
  if (id >= 9000 && id < 9100) { // a wave under a sun, in two or three flat colours
    int k = id - 9000;
    int c = k % 3;
    V sky = c == 0 ? v3(.10f, .20f, .52f) : c == 1 ? v3(1, .66f, .22f) : v3(.12f, .46f, .62f);
    V sun = c == 1 ? v3(1, .95f, .80f) : v3(1, .74f, .28f);
    V sea = c == 0 ? v3(.34f, .86f, 1) : c == 1 ? v3(.86f, .24f, .24f) : v3(.96f, .96f, .88f);
    float w = u > 2 * BOARD_HALF + .4f ? u - 2 * BOARD_HALF - .56f : u;
    float dx = w - 5 - k, dy = y - 5.2f;
    if (w < .35f || w > 2 * BOARD_HALF - .35f || y < .3f || y > 7.7f)
      return v3(1, .95f, .82f);
    if (y < 2.6f + 1.1f * sinf(w * .75f + k + .6f * now.T))
      return sea;
    return dx * dx + dy * dy < 2.9f ? sun : sky;
  }
  V c = sign_ink(s->id & 15), dark = mul(c, .30f), pale = mix(c, v3(1, 1, .95f), .65f);
  // stacked marks: discs, bars, squares, no letters; as many as fit, so that none is cut
  float high = sign_high(id), tall = high / fmaxf(1, floorf(high / 1.9f));
  float cell = y / tall, b = cell - floorf(cell);
  int j = floori(cell), kind = (int)(5 * rnd(id, j, 143));
  if (s->n.y > .5f || fabsf(s->n.x) > .5f)
    return mul(c, .8f);
  float x = fmodf(u, SIGN_WIDE + .44f), dx = x / SIGN_WIDE - .5f;
  float dy = (b - .5f) * tall / 1.9f;
  int inverted = rnd(id, 1, 144) < .35f;
  int mark =
      kind == 0   ? dx * dx + dy * dy * .7f < .075f
      : kind == 1 ? fabsf(dy) < .12f && fabsf(dx) < .32f
      : kind == 2 ? fabsf(dx) < .28f && fabsf(dy) < .28f && !(fabsf(dx) < .13f && fabsf(dy) < .13f)
      : kind == 3 ? (fabsf(dx) < .09f || fabsf(dy) < .09f) && fabsf(dx) < .32f && fabsf(dy) < .32f
                  : 0;
  if (fabsf(dx) > .44f)
    return pale;
  return inverted ? (mark ? c : dark) : (mark ? dark : c);
}
V city_paint_sign(const Frame *f, Spot *s) { // id 16 and more: its light is off
  V c = sign_colour(s, (int)(s->local.z + .5f));
  s->glow = s->id < 16 && city_lit(s->p);
  return s->glow ? c : coat(f, s, mix(v3(.30f, .26f, .40f), c, .28f));
}
V city_paint_neon(const Frame *f, Spot *s) {
  if (neon_burns()) {
    s->glow = 1;
    return s->id == 8 ? v3(1, .90f, .95f) : s->id == 9 ? v3(.40f, .94f, 1) : v3(1, .17f, .55f);
  }
  return coat(f, s, s->id == 8 ? v3(.70f, .52f, .62f) : v3(.56f, .40f, .54f));
}
V city_paint_car(const Frame *f, Spot *s) {
  if (s->id > 20000) { // umbrellas, light shines through some of them
    float r = rnd(s->id, 1, 105);
    V c = r < .3f    ? v3(.62f, .84f, .96f)
          : r < .5f  ? v3(.96f, .80f, .36f)
          : r < .66f ? v3(.86f, .30f, .28f)
          : r < .74f ? v3(1, .36f, .62f)
                     : v3(.24f, .22f, .36f);
    return coat(f, s, city_lit(s->p) ? add(c, city_as_light(f, s, mul(c, .40f))) : c);
  }
  float r = rnd(s->id >> 1, 1, 105), y = s->p.y - street_y(s->p.x, s->p.z);
  int van = is_bus(s->id >> 1), upright = s->n.y < .5f, lies = fabsf(s->n.x) > .6f;
  float along = lies ? s->p.z : s->p.x;
  V c = r < .3f    ? v3(.24f, .26f, .42f)
        : r < .5f  ? v3(.82f, .80f, .88f)
        : r < .66f ? v3(.74f, .20f, .24f)
        : r < .9f  ? v3(.98f, .74f, .20f)
                   : v3(.24f, .52f, .64f);
  if (s->id & 1) { // panes: the street slides over them in slanting strips
    if (city_lit(s->p) && now.wet > .1f) {
      float q = noise((along + 1.4f * y) * .9f, y * .7f, 161);
      if (q > .60f)
        return mix(
            v3(.98f, .70f, .34f), v3(.46f, .82f, .96f), noise(along * .2f, 3, 162) > .5f ? 1 : 0);
      if (q > .52f)
        return coat(f, s, v3(.36f, .36f, .58f));
    }
    return coat(f, s, v3(.16f, .18f, .32f));
  }
  if (van && upright && city_lit(s->p)) { // small buses: a row of lit panes with heads in them
    float a = along / .95f - floorf(along / .95f);
    if (y > 1.25f && y < 1.95f && a > .10f) {
      float hx = (a - .55f) * .95f, hy = y - 1.42f;
      s->glow = 1;
      return lies && hx * hx + hy * hy < .03f ? v3(.30f, .16f, .30f) : v3(1, .86f, .54f);
    }
    if (y > .98f && y < 1.10f)
      c = v3(.96f, .92f, .90f);
  }
  if (upright && y < .42f)
    c = mul(c, .55f);
  // wet lacquer: a line of light on the shoulder, flecks on what lies flat
  if (city_lit(s->p) && now.wet > .1f) {
    if (upright && !van && y > .90f && y < .98f)
      return v3(.96f, .80f, .62f);
    if (!upright && noise(s->p.x * 1.6f, s->p.z * .7f, 163) > .60f)
      return mix(c, v3(.98f, .74f, .50f), .62f);
  }
  if (city_lit(s->p))
    c = add(c, city_as_light(f, s, mul(c, s->n.y > .5f ? .26f : .12f)));
  return coat(f, s, c);
}
static V bridge_glass(const Spot *s, int *shines) { // panes, and who walks behind them
  float u = s->local.x, y = s->local.y;
  int k = (int)(s->local.z - 9100 + .5f), i = floori(u / BAY);
  float a = u / BAY - i, since = now.T - pane_set(k, i) - .05f;
  V wall = v3(.40f, .36f, .54f);
  *shines = 0;
  if (y < .55f || y > 3.45f || a < .05f || a > .95f)
    return wall;
  if (since < 0 || (since > .05f && since < .09f) || !city_lit(s->p))
    return v3(.16f, .16f, .28f);
  *shines = 1;
  V light = v3(1, .84f, .50f);
  for (int n = 0; n < 9; n++) {
    float way = rnd(n, k, 146) < .5f ? -1 : 1, span = TRUSS + 6;
    float at_ = span * rnd(n, k, 147) + way * (1.5f + .7f * rnd(n, k, 148)) * (now.T - 88);
    at_ -= span * floorf(at_ / span) + 3;
    float dx = u - at_, tall = 1.62f + .2f * rnd(n, k, 149), h = y - tall + .13f;
    float wide = .17f + .10f * (tall - y); // a coat, and shoulders that slope up to the neck
    if (y > tall - .42f)
      wide = .22f - .9f * fmaxf(0, y - tall + .34f);
    if (dx * dx + h * h < .016f || (y < tall - .24f && fabsf(dx) < wide))
      return v3(.30f, .16f, .28f);
  }
  return y > 3.05f ? mix(light, v3(1, 1, .92f), .55f) : light;
}
// trams, and the bridges over the street (id 9: their glass, 10: the floor from below)
V city_paint_tram(const Frame *f, Spot *s) {
  float u = s->local.x, y = s->local.y;
  if (s->id == 9) {
    int shines;
    V c = bridge_glass(s, &shines);
    s->glow = shines;
    return shines ? c : coat(f, s, city_lit(s->p) ? add(c, city_as_light(f, s, mul(c, .18f))) : c);
  }
  if (s->id == 10)
    return coat(f, s, v3(.27f, .24f, .36f));
  if (s->id == 8) // ridge and gutters of the roof
    return coat(f, s, city_lit(s->p) ? v3(.80f, .62f, .52f) : v3(.42f, .40f, .54f));
  float w = u / 1.5f, a = w - floorf(w), y0 = 1.05f, y1 = 2.25f;
  if (y > y0 && y < y1 && a > .09f && city_lit(s->p)) {
    s->glow = 1;
    V c = v3(1, .90f, .66f);
    return y < y0 + 1.1f && rnd(floori(w), (int)s->local.z, 145) < .45f && fabsf(a - .5f) < .22f
               ? mulv(c, v3(.35f, .26f, .34f))
               : c;
  }
  if (y > y0 && y < y1)
    return coat(f, s, v3(.16f, .16f, .28f));
  V c = y < 1.05f ? v3(.86f, .24f, .22f) : v3(.95f, .88f, .76f);
  return coat(f, s, city_lit(s->p) ? add(c, city_as_light(f, s, mul(c, .18f))) : c);
}
V city_paint_lamp(const Frame *f, Spot *s) {
  (void)f;
  s->glow = 1;
  return s->id == 1 ? v3(1, .97f, .86f) : s->id == 2 ? v3(1, .16f, .20f) : v3(1, .90f, .66f);
}
