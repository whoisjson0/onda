// towers.c: the towers climb storey by storey under turning cranes; dark on 42.1; ivy, birches, and
// down into the snow
#include "city.h"
#include "build.h"
#include "fluid.h"
#include "street.h"
#include "wood.h"

// y in shares of the height, the rest in shares of the half widths
typedef struct { float y0, y1, w, d, ox, oz; int round; } Piece;
enum { MAX_PIECES = 6 };
typedef struct {
  float x, z, w, d, h;            // middle, half width (x) and depth (z), height
  float born, takes, sink, sinks; // begins, climbs for, goes under at, within
  float turn, y;                  // y: ground
  int id, style, near, seen, pieces, crown, per; // per: storeys set down in a sixteenth
  // what is left of the height in the end, and when the rest comes down
  float stump, breaks;
  Piece piece[MAX_PIECES];
} Tower;
enum { MAX_TOWERS = 380 };
#define FACED 96   // its neighbour, lot 8: a whole face slides down
// among the ruins; as long as the city burns it is as low as its neighbours
#define FALLS_HIGH (48 * CITY_STOREY)
#define FALLS 98   // lot 10: it stands alone before the northern lights, leans, hangs, and falls
#define HOLED 626 // stands against the northern sky as we come back: one sees the aurora through it
#define SIXTEENTH (.25f * BEAT)
static Tower towers[MAX_TOWERS];
static int n_towers;

// ---- the plan -----------------------------------------------------------------------------------
// when the camera first needs this air after the city went out
static float way_needs(float x, float z, float r, float h) {
  for (float T = 102; T < 119; T += .125f) {
    V e = eye_at(T);
    float dx = fmaxf(0, fabsf(e.x - x) - r), dz = fmaxf(0, fabsf(e.z - z) - r);
    if (dx * dx + dz * dz < 25 * 25 && e.y < h + 14)
      return T;
  }
  return 1e9f;
}
enum { SLAB, STEPS, TWIN, DRUM, NEEDLE, NOTCH, CROWN, PODIUM, STYLES };
static void shape(Tower *t) { // some twenty kinds: eight ideas, each with its own luck
  float r = rnd(t->id, 41, 82), q = rnd(t->id, 42, 82);
  Piece *p = t->piece;
  int n = 0;
  switch (t->style) {
  case SLAB: // a plain body, a narrower service shaft that looks out above
    p[n++] = (Piece){0, .94f, 1, 1, 0, 0, 0};
    p[n++] = (Piece){.94f, 1, .4f + .3f * r, .5f, q - .5f, 0, 0};
    break;
  case STEPS: // set back twice or three times
    p[n++] = (Piece){0, .46f + .1f * r, 1, 1, 0, 0, 0};
    p[n] = (Piece){p[n - 1].y1, .76f, .78f, .78f, .1f * (q - .5f), 0, 0}, n++;
    p[n++] = (Piece){.76f, .93f, .56f, .56f, 0, 0, 0};
    if (q > .4f)
      p[n++] = (Piece){.93f, 1, .3f, .3f, 0, 0, 0};
    break;
  case TWIN: // two slabs, the one overtopping the other, with a dark joint
    p[n++] = (Piece){0, 1, .44f, 1, -.56f, 0, 0};
    p[n++] = (Piece){0, .80f + .1f * r, .44f, .9f, .56f, 0, 0};
    p[n++] = (Piece){0, .72f, .14f, .7f, 0, 0, 0};
    break;
  case DRUM: // round
    p[n++] = (Piece){0, .88f, 1, 1, 0, 0, 1};
    p[n++] = (Piece){.88f, 1, .72f, .72f, 0, 0, 1};
    break;
  case NEEDLE: // slender, tapers in four steps
    for (int i = 0; i < 4; i++)
      p[n++] =
          (Piece){i * .25f, i < 3 ? (i + 1) * .25f : 1, .86f - .15f * i, .86f - .15f * i, 0, 0, 0};
    break;
  case NOTCH: // a cross in the plan
    p[n++] = (Piece){0, 1, 1, .58f, 0, 0, 0};
    p[n++] = (Piece){0, .9f - .1f * r, .58f, 1, 0, 0, 0};
    break;
  case CROWN: // a body with a waist and a lit head
    p[n++] = (Piece){0, .86f, .92f, .92f, 0, 0, 0};
    p[n++] = (Piece){.86f, .89f, .74f, .74f, 0, 0, 0};
    p[n++] = (Piece){.89f, 1, .92f, .92f, 0, 0, 0};
    break;
  default: // broad foot, a slab upon it
    p[n++] = (Piece){0, .2f + .1f * r, 1, 1, 0, 0, 0};
    p[n] = (Piece){p[n - 1].y1, 1, .92f, .46f, 0, .4f * (q - .5f), 0}, n++;
  }
  t->pieces = n;
}
static void add_tower(
    float x, float z, float w, float d, float h, float born, int id, int style, float turn) {
  if (n_towers == MAX_TOWERS)
    return;
  Tower *t = &towers[n_towers++];
  *t = (Tower){
      .x = x, .z = z, .w = w, .d = d, .h = h, .born = born, .turn = turn, .id = id, .style = style};
  t->y = ground_at(x, z) - 1;
  float all = floorf(h / CITY_STOREY), want = clamp(1.1f + h * .019f, 1.6f, at(40, 1) - .3f - born);
  t->per = (int)ceilf(all * SIXTEENTH / want), t->takes = ceilf(all / t->per) * SIXTEENTH;
  t->stump = rnd(id, 45, 82) < .34f ? 1 : .40f + .50f * rnd(id, 46, 82),
  t->breaks = at(44, 2) + .5f * BEAT * floorf(11 * rnd(id, 47, 82));
  if (id == FACED)
    t->stump = .9f, t->breaks = at(44, 2);
  t->crown = rnd(id, 43, 82) < (h > 90 ? .85f : .42f);
  // near the stone they go first
  float to_stone = clamp((900 - sqrtf(x * x + (z + 420) * (z + 420))) / 900, 0, 1);
  t->sink = at(46, 2) + .4f * (1 - to_stone) + .2f * rnd(id, 1, 82), t->sinks = .95f;
  if (fabsf(x) < 80 && z > -520)
    t->sink = at(46, 1) + .2f + .3f * rnd(id, 1, 82);
  float need = way_needs(x, z, fmaxf(w, d), h);
  if (need < 200)
    t->sink = fminf(t->sink, need - 3.1f), t->sinks = 1.5f;
  if (id == FALLS)
    t->stump = 1, t->sink = at(46, 2) + .3f, t->sinks = 1.1f;
  t->near = nearest(x, .5f * h, z) < 340;
  t->seen = nearest(x, .5f * h, z) < 900;
  shape(t);
  if (id == HOLED) {
    static const Piece with_hole[] = {{0, .60f, 1, 1, 0, 0, 0}, {.60f, .86f, .24f, 1, -.76f, 0, 0},
        {.60f, .86f, .16f, 1, .84f, 0, 0}, {.86f, 1, 1, 1, 0, 0, 0},
        {.60f, .86f, .60f, .97f, .08f, 0, 0}};
    for (int i = 0; i < COUNT(with_hole); i++)
      t->piece[i] = with_hole[i];
    t->pieces = COUNT(with_hole), t->style = SLAB, t->w = 17, t->stump = 1, t->crown = 1;
  }
}
#define CRANED HOLED // its crane was never taken down, and tips over at last
#define LEANS 196  // lot 8 on the right: it leans over the street behind it
#define SIGNED 300 // the tower that carries the neon sign; in the end it sinks to its knees

// clear of roads, of the towers there are, and where one may build
static int has_room(float x, float z, float r) {
  if (city_road_gap(x, z) < 1.15f * r + 3 || river_at(x, z) < 42 || ground_at(x, z) > 80 ||
      in_old_town(x, z) ||
      fabsf(viaduct_z(x) - z) < 40 || (x < 300 && x > -500 && z < -278) || (x > 160 &&
          x < 460 && z > -275 && z < 178) ||
      (x > -350 && x < -160 && z > -280 && z < 150))
    return 0;
  for (int i = 0; i < n_towers; i++)
    if (hypotf(towers[i].x - x, towers[i].z - z) < 1.2f * (r + fmaxf(towers[i].w, towers[i].d)) + 3)
      return 0;
  return 1;
}
static int find_room(float *x, float *z, float r) { // the nearest place that has it
  for (int i = 0; i < 900; i++) {
    float a = 2.399963f * i, far = 2.4f * sqrtf(i), px = *x + far * cosf(a), pz = *z +
        far * sinf(a);
    if (has_room(px, pz, r)) {
      *x = px, *z = pz;
      return 1;
    }
  }
  return 0;
}
int city_tower_plan(int i, float plan[5]) {
  if (i >= n_towers)
    return 0;
  const Tower *t = &towers[i];
  plan[0] = t->x, plan[1] = t->z, plan[2] = t->w, plan[3] = t->d, plan[4] = t->turn;
  return 1;
}
void city_plan_towers(void) {
  n_towers = 0;
  static const int left[CITY_LOTS] = {SLAB, STEPS, SLAB, CROWN, STEPS, SLAB, CROWN, PODIUM, SLAB,
      STEPS, SLAB, PODIUM},
                   right[CITY_LOTS] = {STEPS, SLAB, CROWN, SLAB, SLAB, CROWN, STEPS, SLAB, PODIUM,
                       SLAB, STEPS, PODIUM};
  for (int side = -1; side <= 1; side += 2)
    for (int lot = 0; lot < CITY_LOTS; lot++) { // the walls of the avenue
      float z = CITY_FIRST_Z + CITY_LOT * lot, z0 = lot & 1 ? z : z + 7,
            z1 = lot & 1 ? z + CITY_LOT - 7 : z + CITY_LOT;
      int id = city_front_id(side, lot);
      float w = 15 + 3 * rnd(id, 2, 82);
      add_tower(side * (CITY_FRONT_X + w), .5f * (z0 + z1), w, .5f * (z1 - z0),
          id == FALLS ? FALLS_HIGH : city_front_height(side, lot), city_lot_born(side, lot), id,
          side < 0 ? left[lot] : right[lot], 0);
    }
  add_tower(SIGN_AT.x, SIGN_AT.z, 13, 13, SIGN_AT.y - ground_at(SIGN_AT.x, SIGN_AT.z) + 1,
      at(37, 1), SIGNED, SLAB, 0);
  Tower *sign = &towers[n_towers - 1];
  // a flat roof for the letters
  sign->pieces = 1, sign->piece[0] = (Piece){0, 1, 1, 1, 0, 0, 0}, sign->crown = 0;
  for (int side = -1; side <= 1; side += 2)
    for (int col = 1; col < 9; col++)
      for (int lot = -1; lot < CITY_LOTS; lot++) { // behind them
        float x = side * (CITY_FRONT_X + 22 + CITY_COLUMN * col),
              z = CITY_FIRST_Z + CITY_LOT * (lot + .5f) + (lot & 1 ? -3.5f : 3.5f);
        int id = 400 + (side + 1) * 100 + col * 20 + lot;
        if (river_at(x, z) < 40 || x > 275 || x < -470 || rnd(id, 4, 82) < .16f ||
            ground_at(x, z) > 60 || z < viaduct_z(x) + 40)
          continue;
        float dx = fabsf(x) - 110, dz = z + 600,
              core = expf(-(dx * dx / (80 * 80) + dz * dz / (120 * 120))), r = rnd(id, 5, 82);
        // two hills of towers left and right of the avenue
        float h = 22 + 40 * r * r + core * (60 + 120 * rnd(id, 6, 82));
        int style = (int)(STYLES * rnd(id, 10, 82));
        float slim = style == NEEDLE || style == DRUM ? .8f : 1;
        add_tower(x, z, slim * (11 + 6 * rnd(id, 7, 82)), slim * (11 + 5 * rnd(id, 8, 82)),
            CITY_STOREY * floorf(h / CITY_STOREY),
            at(36, 1) + BEAT * floorf(12.5f * rnd(id, 9, 82)), id, style, 0);
      }
  // the new quarters round the old town: each a hill of its own in the skyline
  static const float hearts[][4] = {{470, 360, 185, 130}, {-500, 420, 150, 110},
      {300, 1120, 120, 100}, {-440, -90, 105, 90}, {640, -160, 120, 100}, {-330, 1500, 110, 90},
      {560, -560, 95, 90}};
  for (int k = 0; k < COUNT(hearts); k++)
    for (int i = 0; i < 34; i++) {
      int id = 1000 + k * 64 + i;
      float a = 2.399963f * i + k, r = hearts[k][3] * .27f * sqrtf(i + .4f),
            x = hearts[k][0] + r * cosf(a), z = hearts[k][1] + 1.15f * r * sinf(a);
      if (river_at(x, z) < 42 || ground_at(x, z) > 80 || in_old_town(x, z) ||
          fabsf(viaduct_z(x) - z) < 40 || (x < 278 && x > -480 && z < -300) ||
          (x > 180 && x < 400 && z > -250 && z < 150))
        continue;
      float core = expf(-r * r / (hearts[k][3] * hearts[k][3] * .55f)),
            h = 20 + 18 * rnd(id, 14, 82) + hearts[k][2] * core * (.45f + .6f * rnd(id, 15, 82));
      int style = (int)(STYLES * rnd(id, 19, 82));
      float w = 9 + 6 * rnd(id, 16, 82), d = 9 + 6 * rnd(id, 17, 82);
      if (find_room(&x, &z, fmaxf(w, d)))
        add_tower(x, z, w, d, CITY_STOREY * floorf(h / CITY_STOREY), at(36, 3) +
            BEAT * floorf(12 * rnd(id, 18, 82)), id, style, .5f * noise(x * .004f, z * .004f, 83));
    }
}

// of the finished towers; the first 24 stand on the avenue
float city_wall_at(int side, float z, float y) {
  float x = 0;
  for (int i = 0; i < 2 * CITY_LOTS; i++) {
    const Tower *t = &towers[i];
    float h = t->id == FALLS ? city_front_height(-1, FALLS - city_front_id(-1, 0)) : t->h;
    for (int k = 0; k < t->pieces && t->x * side > 0; k++) {
      const Piece *p = &t->piece[k];
      float y0 = t->y + CITY_STOREY * roundf(p->y0 * h / CITY_STOREY);
      float y1 = t->y + CITY_STOREY * roundf(p->y1 * h / CITY_STOREY);
      float in = side * (t->x + t->w * p->ox) - t->w * p->w;
      if (y >= y0 && y <= y1 && fabsf(z - t->z - t->d * p->oz) <= t->d * p->d && (x == 0 || in < x))
        x = in;
    }
  }
  return x;
}

// ---- bodies -------------------------------------------------------------------------------------
// an upright body whose axis U may lean; local places as in block()
static void prism(
    Frame *f, V foot, V X, V Z, V U, float h, float y0, float k, Part side, Part top) {
  V up = mul(U, h), nx = norm(X), nz = norm(Z);
  V a = sub(sub(foot, X), Z), b = sub(add(foot, X), Z), c = add(add(foot, X), Z),
    d = add(sub(foot, X), Z);
  float wx = 2 * len(X), wz = 2 * len(Z);
  face(f, a, b, add(b, up), add(a, up), mul(nz, -1), 0, wx, y0, y0 + h, k, side);
  face(f, b, c, add(c, up), add(b, up), nx, 100, 100 + wz, y0, y0 + h, k, side);
  face(f, c, d, add(d, up), add(c, up), nz, 200, 200 + wx, y0, y0 + h, k, side);
  face(f, d, a, add(a, up), add(d, up), mul(nx, -1), 300, 300 + wz, y0, y0 + h, k, side);
  face(f, add(a, up), add(b, up), add(c, up), add(d, up), U, 0, wx, 0, wz, k, top);
}
static void drum(Frame *f, V foot, V X, V Z, V U, float h, float y0, float k, Part side, Part top) {
  enum { N = 16 };
  float r = .5f * (len(X) + len(Z));
  V nx = norm(X), nz = norm(Z), up = mul(U, h);
  for (int i = 0; i < N; i++) {
    float a = 6.2831853f * i / N, b = 6.2831853f * (i + 1) / N;
    V u = add(mul(nx, cosf(a)), mul(nz, sinf(a))), v = add(mul(nx, cosf(b)), mul(nz, sinf(b)));
    V p = mad(foot, u, r), q = mad(foot, v, r), la = v3(a * r, y0, k), lb = v3(b * r, y0, k),
      lc = v3(b * r, y0 + h, k), ld = v3(a * r, y0 + h, k);
    tri(f, p, q, add(q, up), u, v, v, la, lb, lc, side);
    tri(f, p, add(q, up), add(p, up), u, v, u, la, lc, ld, side);
    tri(f, add(foot, up), add(p, up), add(q, up), U, U, U, foot, p, q, top);
  }
}
#define PULL 190.f // what has broken loose falls alike, as fast as the great tower
// the one that will fall stands at the edge towards the avenue
static V crane_top(const Tower *t, float h) {
  return v3(
      t->x + (t->id == CRANED ? 1.4f - t->w : .35f * t->w), t->y + h + 15, t->z + .35f * t->d);
}
// with the power it stops
static float crane_turn(const Tower *t) {
  return 6 * rnd(t->id, 21, 82) + (rnd(t->id, 22, 82) < .5f ? -1 : 1) *
                                      (.5f + .5f * rnd(t->id, 23, 82)) *
                                      (fminf(now.T, CITY_OUT) - t->born);
}
static int has_crane(const Tower *t) {
  return t->id == CRANED || (t->near && rnd(t->id, 20, 82) < .6f);
}
static float jib_length(const Tower *t) {
  return t->id == CRANED ? 46 : 20 + 10 * rnd(t->id, 24, 82);
}
// The crane that was never taken down: one stiff body. Its foot is a hinge on the edge of the roof.
// It tips over it as a pendulum does, its jib goes up and over; past the horizontal the foot tears
// out of the roof, and it falls with the speed it has, turning on, head first into the water.
#define MAST 15.f // metres from the roof to the jib
enum { HEAVY = 10 }; // metres from the mast along the jib to its centre
#define TEARS_AT 111.f
#define CRANE_LEFT 102.8f // from here on it is a ruin
typedef struct { float a; V top; } Tip; // radians it has gone over; the head of the mast
static float crane_tips(V foot, float T, Tip *tip) { // gives when it strikes the water
  // of the pendulum; radians; seconds in which its turning dies
  const float law = 2.6f, tears = 1.9f, dies = .5f;
  float a = .12f, w = 0, step = .005f, takes = 0, now_, begins, ends;
  while (a < tears)
    w += law * sinf(a) * step, a += w * step, takes += step;
  begins = TEARS_AT - takes, ends = w;
  now_ = .12f * smooth(107, 108.5f, T), w = 0;
  if (T > begins) {
    for (float s = 0; s < fminf(T, TEARS_AT) - begins; s += step) {
      float part_ = fminf(step, fminf(T, TEARS_AT) - begins - s);
      w += law * sinf(now_) * part_, now_ += w * part_;
    }
  }
  float c = cosf(tears), s = sinf(tears), g = fmaxf(0, T - TEARS_AT);
  // its centre, from the hinge, as it tears off
  float out = MAST * s - HEAVY * c, up = MAST * c + HEAVY * s;
  float vx = ends * up, vy = -ends * out, high = foot.y + up - 6;
  if (g > 0) {
    now_ = tears + ends * dies * (1 - expf(-g / dies));
    V centre = add(foot, v3(-out - vx * g, up + vy * g - .5f * PULL * g * g, 0));
    *tip = (Tip){now_, add(centre, v3(-HEAVY * cosf(now_), -HEAVY * sinf(now_), 0))};
  } else
    *tip = (Tip){now_, add(foot, v3(-MAST * sinf(now_), MAST * cosf(now_), 0))};
  return TEARS_AT + (vy + sqrtf(vy * vy + 2 * PULL * high)) / PULL;
}
static V spun(V v, V axis, float a);
// deep: metres its mast goes on down through the open steel. over: how far it has gone over, or 0
static void crane(Frame *f, const Tower *t, float h, float up, float deep, const Tip *over) {
  Part p = part(CITY_CRANE, GRAIN_X, 91);
  float swings = crane_turn(t), way = -swings; // away from the avenue
  way -= 6.2831853f * roundf(way / 6.2831853f);
  V jib = level(swings + way * smooth(104, 108, now.T)); // the storms turn it
  V Y = v3(0, 1, 0), top = crane_top(t, h);
  float tips = over ? over->a : 0;
  if (over)
    jib = spun(jib, v3(0, 0, 1), tips), Y = spun(Y, v3(0, 0, 1), tips), top = over->top;
  V s = norm(cross(jib, Y));
  if (over) // the piece of the roof it stands in
    box(f, mad(top, Y, -MAST - .9f), mul(jib, 2), mul(Y, 1.2f), mul(s, 2.6f),
        part(CITY_LEDGE, GRAIN_X, t->id));
  top.y -= 15 * (1 - up);
  float m = lerp(1, 2.1f, smooth(103, 109, now.T)), L = jib_length(t) * up;
  for (int e = 0; e < 4; e++) { // the mast: four posts and struts
    // the lowest nine metres stand in the roof
    V c = add(mul(jib, e & 1 ? .8f : -.8f), mul(s, e & 2 ? .8f : -.8f)),
      foot = mad(add(top, c), Y, tips > .1f ? -15 : -24 - deep);
    beam(f, foot, add(top, c), .28f * m, p);
  }
  for (int i = tips > .1f ? 3 : -(int)ceilf(deep / 3); i < 8; i++) {
    float y = -24 + 3.f * i, e = i & 1 ? .8f : -.8f;
    V a = mad(top, Y, y), b = mad(top, Y, y + 3);
    beam(f, add(mad(a, jib, -e), mul(s, -.8f)), add(mad(b, jib, e), mul(s, -.8f)), .2f * m, p);
    beam(f, add(mad(a, jib, .8f), mul(s, -e)), add(mad(b, jib, .8f), mul(s, e)), .2f * m, p);
  }
  V peak = mad(top, Y, 5.5f * up), tip = mad(top, jib, L), tail = mad(top, jib, -9 * up);
  beam(f, mad(tail, s, .6f), mad(tip, s, .5f), .3f * m, p);
  beam(f, mad(tail, s, -.6f), mad(tip, s, -.5f), .3f * m, p);
  beam(f, mad(tail, Y, 1.4f), mad(tip, Y, .9f), .3f * m, p);
  for (int i = 0; i < 9; i++) {
    float a = L * i / 9, b = L * (i + 1) / 9;
    beam(f, mad(mad(top, jib, a), s, i & 1 ? .6f : -.6f),
        mad(mad(top, jib, .5f * (a + b)), Y, 1.2f), .18f * m, p);
  }
  beam(f, top, peak, .7f * m, p);
  beam(f, peak, mad(top, jib, .72f * L), .2f * m, p);
  beam(f, peak, tail, .2f * m, p);
  box(f, mad(tail, Y, -1.1f), mul(jib, 1.5f), mul(Y, 1.3f), mul(s, 1), p);
  V hook = mad(top, jib, L * (.55f + .3f * sinf(fminf(now.T, CITY_OUT) * 1.1f + t->id)));
  up *= 1 - smooth(103, 106, now.T); // the rope rots away in the dark
  if (up <= .01f)
    return;
  beam(f, hook, mad(hook, Y, -10 * up), .14f * m, p);
  // a girder on its way up
  box(f, mad(hook, Y, -10.4f * up), mul(jib, 1.6f), v3(0, .22f, 0), mul(s, .4f), p);
}
static void steel(Frame *f, V top, V A, V B, float g, int id) { // open frame above the last floor
  Part p = part(CITY_FRAME, GRAIN_Y, id);
  for (int i = 0; i <= 3; i++)
    for (int e = -1; e <= 1; e += 2) {
      V a = add(add(top, mul(A, -1 + i * .6667f)), mul(B, (float)e)),
        b = add(add(top, mul(B, -1 + i * .6667f)), mul(A, (float)e));
      beam(f, a, add(a, v3(0, g * (.8f + .2f * rnd(id, i, 44)), 0)), .45f, p);
      beam(f, b, add(b, v3(0, g * (.8f + .2f * rnd(id, i, 45)), 0)), .45f, p);
    }
  for (int fl = 1; fl * CITY_STOREY < g; fl++)
    for (int e = -1; e <= 1; e += 2) {
      V l = add(top, v3(0, fl * CITY_STOREY, 0)); // each beam is pushed across, not there at once
      float far = -1 + 2 * clamp((g / CITY_STOREY - fl) * 2.5f, .01f, 1);
      beam(
          f, add(sub(l, A), mul(B, (float)e)), add(add(l, mul(A, far)), mul(B, (float)e)), .45f, p);
      beam(
          f, add(sub(l, B), mul(A, (float)e)), add(add(l, mul(B, far)), mul(A, (float)e)), .45f, p);
    }
}
// Depth on the fronts of the avenue: piers, a cornice above the shops, ledges, awnings, balconies
static float wall_of(const Tower *t) { // x of its lowest wall on the avenue
  const Piece *p = &t->piece[0];
  return t->x + t->w * (p->ox + (t->x < 0 ? p->w : -p->w));
}
static void relief(Frame *f, const Tower *t, V o, float h) {
  int side = t->x < 0 ? -1 : 1, kind = (int)(6 * rnd(t->id, 44, 82));
  if (now.T < t->born)
    return;
  float x = wall_of(t), first = t->piece[0].y1 * t->h,
        high = fminf(h, CITY_STOREY * roundf(first / CITY_STOREY));
  float mid = t->z + t->d * t->piece[0].oz, d = t->d * t->piece[0].d, z0 = mid - d, wide = 2 * d;
  Part p = part(CITY_LEDGE, GRAIN_Y, t->id), q = part(CITY_LEDGE, GRAIN_X, t->id);
  if (high < 5)
    return;
  float out = -side;
  // cornice above the shops
  box(f, v3(x + .55f * out, o.y + 4.6f, mid), v3(.6f, 0, 0), v3(0, .32f, 0), v3(0, 0, d + .3f), q);
  int shops = (int)(wide / 8);
  for (int i = 0; i < shops; i++) // awnings
    if (rnd(t->id, 80 + i, 82) < .6f) {
      V a = v3(x, o.y + 3.7f, z0 + 8 * i + 1), b = v3(x + 2.1f * out, o.y + 2.9f, z0 + 8 * i + 1),
        dz = v3(0, 0, 6.6f);
      quad(f, a, b, add(b, dz), add(a, dz), norm(v3(.36f * out, 1, 0)),
          part(CITY_LEDGE, GRAIN_X, 5000 + i + (t->id & 7) * 8));
    }
  float gap = kind < 2 ? 6.6f : kind < 4 ? 9.9f : 0; // piers from the cornice to the top
  if (gap > 0)
    // flush with the corners
    for (float z = z0 + .38f; z < z0 + wide; z += (wide - .76f) / roundf(wide / gap) - .0001f)
      box(f, v3(x + .35f * out, o.y + 4.9f + .5f * (high - 4.9f), z), v3(.4f, 0, 0),
          v3(0, .5f * (high - 4.9f), 0), v3(0, 0, .38f), p);
  int every = kind == 4 ? 1 : kind == 5 ? 2 : 6;
  for (int j = every + 1; j * CITY_STOREY < high - 1 && j < 46; j += every) // ledges, or balconies
    if (kind == 5 && j < 20) {
      for (int b = 0; b < 4; b++) {
        float z = z0 + wide * (b + .5f) / 4, r = wide * .085f + .5f, y = j * CITY_STOREY;
        if (street_sign_between(side, z - r, z + r, y - .5f, y + 1.5f))
          continue; // a sign or a bridge is there
        box(f, v3(x + .7f * out, o.y + j * CITY_STOREY + .5f, z0 + wide * (b + .5f) / 4),
            v3(.75f, 0, 0), v3(0, .5f, 0), v3(0, 0, wide * .085f), q);
      }
    } else
      box(f, v3(x + .25f * out, o.y + j * CITY_STOREY + .12f, mid),
          v3(kind == 4 ? .45f : .35f, 0, 0), v3(0, kind == 4 ? .14f : .3f, 0), v3(0, 0, d + .15f),
          q);
}

// dust: strokes that lie flat, roll out, fray and thin away; darker than the walls, a little of the
// sky's light on top
typedef struct { V p; float r, age; int id; } Puff;
static Puff puffs[900];
static int n_puffs; // of this picture: gathered while the towers are built, drawn over them
static void puff(V p, float r, float age, int id) {
  if (n_puffs < COUNT(puffs))
    puffs[n_puffs++] = (Puff){p, r, age, id};
}
static void draw_puff(Frame *f, V p, float r, float age, int id) {
  for (int i = 0; i < 4; i++) {
    float a = 6.2831853f * rnd(id, i, 155) + 1.5f * age, y = .5f * r * (rnd(id, i + 4, 155) - .2f),
          l = r * (.5f + .7f * rnd(id, i + 8, 155)), thick = r * (.62f - .1f * i) * (1 - age * age);
    V c = add(p, v3(.8f * r * cosf(a), y, .8f * r * sinf(a))),
      d = add(mul(f->cam.R, l), v3(0, .22f * l * (rnd(id, i + 12, 155) - .5f), 0));
    V ink = i == 3                       ? v3(.16f, .23f, .41f)
            : rnd(id, i + 16, 155) < .5f ? v3(.09f, .13f, .29f)
                                         : v3(.13f, .19f, .37f);
    if (thick > .1f)
      draw_line(f, sub(c, d), add(c, d), thick, ink, (Pen){.min = 1, .fade = .1f, .taper = 1});
  }
}
// A torn storey: floors that still stand on a column under every corner, one upon the other; or a
// floor that has come down on its outer side and hangs from the wall by its steel. ex, ez: which
// way is out; hangs: 0 to 1, how far that floor has come out
static void stands_open(Frame *f, V c, V x, V z, V U, int ex, int ez, float h, float high,
    float hangs, int id, Part slab, Part rust) {
  int n = 0;
  while (n < 3 && h + CITY_STOREY * (n + 1) < high && rnd(id, 3 + n, 134) > .55f)
    n++;
  for (int i = 0; i < n; i++) {
    V foot = mad(c, U, h + CITY_STOREY * i);
    for (int e = 0; e < 4; e++) {
      V p = add(add(foot, mul(x, e & 1 ? .84f : -.84f)), mul(z, e & 2 ? .84f : -.84f));
      beam(f, p, mad(p, U, CITY_STOREY - .4f), .55f, slab);
    }
    prism(f, mad(foot, U, CITY_STOREY - .4f), x, z, U, .4f, 0, 0, slab, slab);
  }
  if (n > 0 || hangs <= 0 || h < 2 * CITY_STOREY || rnd(id, 7, 134) < .35f)
    return;
  V out = ez ? mul(z, (float)ez) : mul(x, (float)ex), wide = ez ? x : z, o = norm(out),
    s = norm(wide);
  float steep = 1 + .4f * rnd(id, 5, 134), l = hangs * (2 + 1.6f * rnd(id, 6, 134));
  V down = add(mul(o, cosf(steep)), mul(U, -sinf(steep))), edge = add(mad(c, U, h - .3f), out);
  box(f, mad(edge, down, l), mul(down, l), mul(norm(cross(s, down)), .2f), mul(wide, .86f), slab);
  for (int i = -1; i <= 1; i++) { // its steel, bent over the edge of the wall
    V a = add(edge, mul(wide, .6f * i));
    beam(f, mad(a, o, -1.4f), mad(a, U, .3f), .22f, rust),
        beam(f, mad(a, U, .3f), mad(a, down, 1.2f), .22f, rust);
  }
}
static float ends_at(const Tower *t, int i) { // where a piece ends, in metres
  return t->piece[i].y1 >= 1 ? t->h : CITY_STOREY * roundf(t->piece[i].y1 * t->h / CITY_STOREY);
}
static int piece_over(const Tower *t, float y) { // the one that goes on above this height
  int at = 0;
  for (int i = 0; i < t->pieces; i++)
    if (y >= CITY_STOREY * roundf(t->piece[i].y0 * t->h / CITY_STOREY) && y < ends_at(t, i))
      at = i;
  return at;
}
enum { UPPER = 30 }; // hundredths of the ruin, until narrower storeys and round walls are down
// what the frost has made of the roof: a grid of corners, each broken off at its own storey, floors
// that hang out of them
static void torn_top(Frame *f, const Tower *t, V top, V A, V B, V U, float high, float y0, float k,
    float ruin, Part wall, Part roof) {
  enum { NX = 5, NZ = 4 };
  Part slab = part(CITY_LEDGE, GRAIN_X, t->id), rust = part(CITY_FRAME, GRAIN_Y, t->id);
  int storeys = (int)(high / CITY_STOREY + .5f), way = t->id % 4, tall = 0;
  const int over = piece_over(t, y0);
  float most = fminf(high, ends_at(t, over) - y0), first = 0; // no higher than its wall
  if (most < high || t->piece[over].round)
    first = .01f * UPPER;
  // they lose their walls
  int open = storeys > 8 && most > 5 * CITY_STOREY ? 2 + (t->id / 4) % 2 : 0;
  float within = lerp(.985f, 1, smooth(.9f, 1, ruin)); // frames stand inside the walls
  // loose floors are down before it crumbles
  float holds = t->id == FALLS ? 1 : 1 - smooth(-.3f, 0, now.T - t->sink);
  float bare = open * CITY_STOREY, best = -1;
  if (open) {
    for (int j = 0; j < NZ; j++)
      for (int i = 0; i < NX; i++) { // a piece of wall after the other breaks away downwards
        int id = t->id * 16 + j * NX + i;
        float goes = .12f + .55f * rnd(id, 41, 134);
        float left = bare * (1 - smooth(goes, goes + .25f, ruin));
        V c = add(add(top, mul(A, -1 + (2 * i + 1.f) / NX)), mul(B, -1 + (2 * j + 1.f) / NZ));
        if (left > .2f && (i % (NX - 1) == 0 || j % (NZ - 1) == 0))
          prism(f, c, mul(A, 1.f / NX), mul(B, 1.f / NZ), U, left, y0, k, wall, roof);
      }
    for (int j = 0; j <= NZ; j++)
      for (int i = 0; i <= NX; i++)
        if (i % NX == 0 || j % NZ == 0 || (i + j) % 3 == 0) {
          V c = add(add(top, mul(A, -.97f + 1.94f * i / NX)), mul(B, -.97f + 1.94f * j / NZ));
          beam(f, c, mad(c, U, bare), .55f, slab);
        }
    for (int n = 1; n <= open; n++)
      prism(f, mad(top, U, n * CITY_STOREY - .4f), mul(A, within), mul(B, within), U, .4f, 0, 0,
            slab, slab);
    top = mad(top, U, bare), high -= bare, most -= bare, y0 += bare, storeys -= open;
  }
  for (int j = 0; j < NZ; j++)
    for (int i = 0; i < NX; i++) {
      int id = t->id * 16 + j * NX + i;
      float a = (i + .5f) / NX, b = (j + .5f) / NZ, r = rnd(id, 1, 134), s;
      s = way == 0   ? 1.15f - 1.25f * (.6f * a + .4f * b)       // broken off on a slant
          // the shaft of the lifts stands alone
          : way == 1 ? (i == 2 && j > 0 && j < 3 ? .95f : .28f)
          : way == 2 ? (j == NZ - 1 || i == 0 ? .90f : .12f)     // two walls are left
                     : (i == 2 ? 0 : i < 2 ? .85f : .55f);       // split down the middle
      float keeps = fminf(most, CITY_STOREY * floorf(storeys * clamp(s + .34f * (r - .5f), 0, 1)));
      float h = lerp(most, keeps, smooth(lerp(first, 1, .6f * rnd(id, 2, 134)), 1, ruin));
      V c = add(add(top, mul(A, -1 + (2 * i + 1.f) / NX)), mul(B, -1 + (2 * j + 1.f) / NZ)),
        x = mul(A, 1.f / NX), z = mul(B, 1.f / NZ);
      if (h > .2f)
        prism(f, c, x, z, U, h, y0, k, wall, roof);
      if (keeps > best)
        best = keeps, tall = j * NX + i;
      float bent = !t->near ? 0 : smooth(.70f + .15f * r, .85f + .15f * r, ruin);
      for (int n = 0; n < 3 && bent > 0; n++) { // reinforcement, bent
        V p = add(add(mad(c, U, h), mul(x, 1.6f * rnd(id, 20 + n, 134) - .8f)),
            mul(z, 1.6f * rnd(id, 24 + n, 134) - .8f));
        V q = mad(p, U, bent * (2 + 3 * rnd(id, 28 + n, 134))),
          way_ = norm(add(mul(x, rnd(id, 32 + n, 134) - .5f), mul(z, rnd(id, 36 + n, 134) - .5f)));
        beam(f, p, q, .22f, rust),
            beam(f, q, mad(mad(q, way_, 1.8f * bent), U, .7f * bent), .20f, rust);
      }
      if (i == 0 || i == NX - 1 || j == 0 || j == NZ - 1)
        stands_open(f, c, mul(x, within), mul(z, within), U, i == 0 ? -1 : i == NX - 1,
                    j == 0 ? -1 : j == NZ - 1, keeps, most, bent * holds, id, slab, rust);
    }
  float grows = smooth(109, 110.2f, now.T);
  if (grows > 0 && now.moss > .1f) { // a birch has found the highest floor
    int i = tall % NX, j = tall / NX;
    wood_birch(f,
        mad(add(add(top, mul(A, -1 + (2 * i + 1.f) / NX)), mul(B, -1 + (2 * j + 1.f) / NZ)), U,
            best),
        9 * grows * now.moss * (.7f + .5f * rnd(t->id, 40, 134)), t->id);
  }
}

// 45.3: the southern face comes off in three sheets, one a half beat after the other, and slides
// into the street
static void face_slides(Frame *f, const Tower *t, V o, float h, float k, float since) {
  float z = t->z - t->d - .25f, x0 = t->x - t->w, x1 = t->x + t->w;
  Part open = part(CITY_LEDGE, GRAIN_X, 4999), wall = part(CITY_FRONT, GRAIN_Y, t->id);
  V n = v3(0, 0, -1);
  for (int i = 0; i < 3; i++) {
    float a = lerp(x0, x1, i / 3.f), b = lerp(x0, x1, (i + 1) / 3.f),
          g = fmaxf(0, since - .5f * BEAT * ((i + 1) % 3)), drop = 13 * g * g,
          y0 = 5 + 9 * rnd(i, 1, 135), y1 = h - 3 - 8 * rnd(i, 2, 135);
    if (g <= 0)
      continue;
    face(f, v3(a, o.y + y0, z), v3(b, o.y + y0, z), v3(b, o.y + y1, z), v3(a, o.y + y1, z), n, a, b,
        y0, y1, 0, open);
    if (drop > y1)
      continue;
    float cut = fmaxf(0, drop - y0), out = .5f + 3 * g; // what has reached the street is gone
    V p = v3(a, o.y + y0 - drop + cut, z - out - 4 * g),
      q = v3(a + .3f * g, o.y + y1 - drop, z - out), dx = v3(b - a - .4f, 0, 0);
    face(f, p, add(p, dx), add(q, dx), q, n, a - x0, b - x0, y0 + cut, y1, k, wall);
  }
  for (int i = 0; i < 34; i++) { // dust rolls out over the street
    float age = clamp((since - .4f - .9f * rnd(i, 1, 136)) / 1.4f, 0, 1),
          r = (2.6f + 3.4f * sqrtf(age)) * (.7f + .6f * rnd(i, 5, 136));
    if (age > 0 && age < 1)
      puff(v3(lerp(x0 - 16 * age, x1 + 16 * age, rnd(i, 4, 136)),
               o.y + r * (.35f - 1.2f * smooth(.55f, 1, age)) +
                   12 * age * (1 - age) * rnd(i, 3, 136),
               z - 2 - 30 * sqrtf(age) * rnd(i, 2, 136)),
          r, age, 940 + i);
  }
}

// while it climbs: poles and planks before the lower storeys, taken down when the tower is finished
static float height_now(const Tower *t);
static float scaffold_high(const Tower *t, float h) {
  float up = life(t->born, .3f, t->born + 1.3f, 1.05f); // down again before the first sign hangs
  return t->id < 212 && up > 0 && rnd(t->id, 48, 82) < .5f
             ? fminf(h, 8 * CITY_STOREY) * fminf(up, 1)
             : 0;
}
static void scaffold(Frame *f, const Tower *t, V o, float high) {
  float side = t->x < 0 ? 1.f : -1.f, x = wall_of(t) + 2.3f * side, z0 = t->z - t->d + 1,
        wide = 2 * t->d - 2;
  Part pole = part(CITY_FRAME, GRAIN_Y, 1), plank = part(CITY_CRANE, GRAIN_X, 91);
  if (high < .4f)
    return;
  for (int i = 0; i <= 8; i++) {
    float z = z0 + wide * i / 8;
    beam(f, v3(x, o.y, z), v3(x, o.y + high + 1.5f * fminf(1, high / 5), z), .16f, pole);
    if (i < 8 && i % 2 == 0 && high > 4.7f)
      beam(f, v3(x, o.y + 4.6f, z),
          v3(x, o.y + fminf(high, 4.6f + .3f * wide),
              z + .25f * wide * fminf(1, (high - 4.6f) / (.3f * wide))),
          .12f, pole);
  }
  for (float y = 4.8f; y < high; y += 2 * CITY_STOREY) {
    // planks are pushed out, and drawn in again
    float half = .5f * wide * fminf(1, .6f * (high - y));
    box(f, v3(x + .95f * -side, o.y + y, t->z), v3(.85f, 0, 0), v3(0, .08f, 0), v3(0, 0, half),
        plank);
    beam(f, v3(x, o.y + y + 1.1f, t->z - half), v3(x, o.y + y + 1.1f, t->z + half), .10f, pole);
  }
}

float city_kneels(void) { // metres the signed tower has sunk: 45.3 to 46.1, a jerk for every storey
  float g = clamp((now.T - at(45, 3)) / (2 * BEAT), 0, 1), n = 11 * (.35f * g + .65f * g * g),
        whole = floorf(n);
  return CITY_STOREY * (whole + smooth(.3f, 1, n - whole));
}
// storeys, each set down with a little haste: the last one is on its way
static float height_now(const Tower *t) {
  float n = (now.T - t->born) / SIXTEENTH, whole = floorf(n),
        h = n < 0 ? 0 : CITY_STOREY * t->per * (whole + smooth(0, .6f, n - whole));
  return now.T >= t->born + t->takes || h > t->h ? t->h : h;
}
static void dust(const Tower *t, float from) {
  for (int i = 0; i < 22; i++) {
    float a = 6.28f * rnd(i, 1, 86),
          age = clamp((now.T - from - 1.2f * rnd(i, 2, 86)) / 1.5f, 0, 1),
          r = (3 + 3.5f * sqrtf(age)) * (.7f + .6f * rnd(i, 4, 86));
    if (age > 0 && age < 1) // low round banks that roll out and settle
      puff(v3(t->x + (14 + 26 * sqrtf(age)) * cosf(a),
               t->y + r * (.25f - 1.1f * smooth(.55f, 1, age)),
               t->z + (16 + 26 * sqrtf(age)) * sinf(a)),
          r, age, 900 + i);
  }
}
// not beside our way: there it would fill the picture
static int leaves_heap(const Tower *t) { return t->sinks < 1.3f; }
// What is left of a tower that has crumbled: a mound, floors that stick out of it, a birch. up: how
// much has come down
static void heap(Frame *f, V o, float wx, float wz, float high, float up, int id) {
  float gone = smooth(115.7f, 116.7f, now.T); // snowed in, and blown flat
  if (up <= 0 || gone >= 1)
    return;
  Part rubble = part(CITY_HEAP, GRAIN_X, id), slab = part(CITY_HEAP, GRAIN_X, id);
  high *= 1 - gone, o.y -= 1.2f * gone;
  for (int i = 0; i < 4; i++) {
    float r = (.62f + .3f * rnd(id, i, 167)) * fminf(wx, wz),
          h = high * up * (.55f + .45f * rnd(id, i + 4, 167));
    lump(f,
        v3(o.x + wx * (1.3f * rnd(id, i + 8, 167) - .65f), o.y,
            o.z + wz * (1.3f * rnd(id, i + 12, 167) - .65f)),
        r, h / r, .30f, id * 4 + i, rnd(id, i, 168), v3(0, 0, 1), 11, 7, rubble);
  }
  for (int i = 0; i < 5; i++) {
    float a = 6.28f * rnd(id, i, 169), tilt = .5f + .7f * rnd(id, i + 5, 169),
          l = 1.5f + 2.5f * rnd(id, i + 10, 169);
    V flat = level(a), U = add(mul(flat, cosf(tilt)), v3(0, sinf(tilt), 0)), s = beside(flat);
    V c = v3(o.x + wx * (1.2f * rnd(id, i + 15, 169) - .6f), o.y + high * up * .55f - 3 * gone,
        o.z + wz * (1.2f * rnd(id, i + 20, 169) - .6f));
    box(f, c, mul(U, l), mul(s, .8f * l), mul(norm(cross(U, s)), .2f), slab);
  }
  wood_birch(f, v3(o.x + .3f * wx, o.y + .45f * high * up, o.z - .4f * wz),
      6 * smooth(113.4f, 114.6f, now.T) * (.6f + .6f * rnd(id, 30, 169)), id);
}
// slabs breaking off the top of the wall and falling to the ground
static void debris(Frame *f, const Tower *t) {
  Part p = part(CITY_LEDGE, GRAIN_X, t->id);
  float whole = t->h * lerp(1, t->stump, smooth(t->breaks, t->breaks + 1.5f, now.T));
  for (int i = 0; i < 12; i++) {
    float starts = .45f * (i + rnd(t->id, i, 170)) / 12, g = now.T - t->sink - starts * t->sinks;
    float x = t->w * (2 * rnd(t->id, i + 9, 170) - 1), size = .8f + 1.8f * rnd(t->id, i + 18, 170);
    float turn = 10 * g * (rnd(t->id, i + 27, 170) - .5f);
    float y = .72f * whole * (1 - smooth(0, 1, starts)) - .5f * PULL * g * g;
    V c = v3(t->x + x, t->y + y, t->z - .9f * t->d - 14 * g);
    if (g > 0 && c.y > t->y - 2)
      box(f, c, mul(v3(cosf(turn), sinf(turn), 0), size), mul(v3(-sinf(turn), cosf(turn), 0), .2f),
          v3(0, 0, .7f * size), p);
  }
}
// ---- the tower that falls -----------------------------------------------------------------------
// One body. It leans from 44.4 on, crushes its lowest storeys on the falling side, and from 110.4
// goes over that edge as a pendulum does: a'' = k sin a. Two fifths of the way up it cracks. The
// upper part lags behind, but the two stay joined at a hinge until each has struck: the lower one
// at 113.12, the upper one at 113.506. Then it lies there in four pieces.
#define GOES_AT 110.4f
#define CRACKS_AT 111.95f
#define STRIKES_AT 113.12f
#define WHIPS_AT 113.506f
#define LAG .50f    // radians the upper part is behind when the lower one strikes
#define HINGE 7.f   // metres from the wall in front to the hinge at the crack
#define FALLS_TO v3(1, 0, -.06f) // across the avenue, a little towards us
enum { STUMP = 3, KNEE = 12, CRACK = 20, NECK = 35 }; // storeys: what stays, and where it breaks
static float falls_lean(float T) { // of the lower part
  enum { STEPS_ = 512 };
  static float a[STEPS_ + 1];
  static int known;
  const float h = (STRIKES_AT - GOES_AT) / STEPS_;
  if (!known) { // the pull that takes it from its lean to the ground in just this time
    float low = 0, high = 20;
    for (int n = 0; n < 40; n++) {
      float k = .5f * (low + high), b = .10f * smooth(109, 110.6f, GOES_AT);
      float v = (b - .10f * smooth(109, 110.6f, GOES_AT - .01f)) / .01f;
      for (int i = 0; i <= STEPS_; i++) {
        a[i] = b;
        v += k * sinf(b) * h, b += v * h;
      }
      if (a[STEPS_] > 1.5708f)
        high = k;
      else
        low = k;
    }
    known = 1;
  }
  if (T < GOES_AT)
    return .10f * smooth(109, 110.6f, T);
  float x = fminf((T - GOES_AT) / h, STEPS_ - .001f);
  return lerp(a[(int)x], a[(int)x + 1], x - floorf(x));
}
static float falls_lag(float T) {
  float s = T - STRIKES_AT, whole = STRIKES_AT - CRACKS_AT, last = WHIPS_AT - STRIKES_AT;
  if (T <= CRACKS_AT || T >= WHIPS_AT)
    return 0;
  if (s < 0)
    return LAG * (1 + s / whole) * (1 + s / whole);
  float v = (falls_lean(STRIKES_AT) - falls_lean(STRIKES_AT - .02f)) / .02f - 2 * LAG / whole;
  return LAG - v * s - (LAG - v * last) * s * s / (last * last); // whips down, faster and faster
}
// A part of the body: at lies on its axis, y metres up the tower; X points to the side it falls to
typedef struct { V at, X, Z, U; float y; } Trunk;
static V in_trunk(const Trunk *p, float x, float y, float z) {
  return mad(mad(mad(p->at, p->X, x), p->Z, z), p->U, y - p->y);
}
static Trunk leaning(float a) {
  Trunk p = {.U = add(v3(0, cosf(a), 0), mul(norm(FALLS_TO), sinf(a)))};
  p.X = norm(cross(p.U, v3(0, 0, 1))), p.Z = norm(cross(p.X, p.U));
  return p;
}
static float crushed_to(const Tower *t, float a) { // height of the stump on the falling side
  return fmaxf(1.2f, STUMP * CITY_STOREY - 2 * t->w * sinf(a));
}
// how a piece comes to lie
typedef struct { float at; int y0, y1; float top, tilt, turn, flat, side; } Rest;
static const Rest rests[4] = {
    {STRIKES_AT, STUMP, KNEE, 2.f, .05f, -.05f, .42f, 1},
    {STRIKES_AT, KNEE, CRACK, 5.8f, -.07f, .10f, .50f, 3},
    {WHIPS_AT, CRACK, NECK, 6.f, .05f, -.07f, .55f, -2},
    {WHIPS_AT, NECK, 48, 3.f, .13f, -.16f, .50f, -5},
};
static float settled(int i, float T) { // it goes in at full speed and slows down
  float q = 1 - clamp((T - rests[i].at) / .95f, 0, 1);
  return 1 - q * q * q;
}
static void settle(const Tower *t, int i, float T, Trunk *p) { // it sinks, flat and askew
  const Rest *r = &rests[i];
  float s = settled(i, T), mid = .5f * (r->y0 + r->y1) * CITY_STOREY;
  p->at = in_trunk(p, 0, mid, 0), p->y = mid;
  if (s <= 0)
    return;
  V U = norm(add(add(p->U, mul(p->Z, r->turn * s)), v3(0, r->tilt * s, 0)));
  p->at.y = lerp(p->at.y, t->y + r->top - r->flat * t->w, s), p->at.z += r->side * s;
  p->U = U, p->X = norm(cross(U, v3(0, 0, 1))), p->Z = norm(cross(p->X, U));
  p->X = mul(p->X, lerp(1, r->flat, s));
}
// 0, 1: the lower part, 2, 3: the upper one
static void trunk_of(const Tower *t, int i, float T, Trunk *p) {
  float y = CRACK * CITY_STOREY, then = fminf(T, rests[i].at), a = falls_lean(then);
  Trunk low = leaning(a);
  low.y = STUMP * CITY_STOREY;
  low.at = mad(v3(t->x + t->w, t->y + crushed_to(t, a), t->z), low.X, -t->w);
  if (i > 1) {
    settle(t, 1, then, &low);
    *p = leaning(a - falls_lag(then));
    p->y = y, p->at = mad(in_trunk(&low, t->w - HINGE, y, 0), p->X, HINGE - t->w);
  } else
    *p = low;
  settle(t, i, T, p);
}
static V spun(V v, V axis, float a) {
  return add(
      add(mul(v, cosf(a)), mul(cross(axis, v), sinf(a))), mul(axis, dot(axis, v) * (1 - cosf(a))));
}
// Where it is torn off one looks into the rooms: walls of all lengths, dark holes, steel, floors
// that have folded. N points out of it
static void broken_end(Frame *f, V o, V A, V B, V N, int seed) {
  Part rooms = part(CITY_LEDGE, GRAIN_X, 4997), wall = part(CITY_LEDGE, GRAIN_X, FALLS),
       rust = part(CITY_FRAME, GRAIN_Y, seed);
  float wa = 2 * len(A), wb = 2 * len(B);
  V na = norm(A), nb = norm(B);
  face(f, sub(sub(o, A), B), sub(add(o, A), B), add(add(o, A), B), add(sub(o, A), B), N, 0, wa, 0,
      wb, seed, rooms);
  for (int i = 0; i <= 5; i++)
    for (int j = 0; j < 4; j++) { // walls across, and along
      float edge = i % 5 == 0, high = (edge ? 1.5f : .6f) + (edge ? 5.f : 3.6f) *
                                                                rnd(seed + i, j, 180) *
                                                                rnd(seed + i, j, 181);
      if (rnd(seed + i, j, 182) > .28f)
        box(f, mad(mad(mad(o, A, -.98f + .392f * i), B, -.75f + .5f * j), N, .5f * high),
            mul(na, .28f), mul(B, .25f), mul(N, .5f * high), wall);
    }
  for (int j = 0; j <= 4; j++)
    for (int i = 0; i < 5; i++) {
      float edge = j % 4 == 0, high = (edge ? 1.5f : .6f) + (edge ? 5.f : 3.6f) *
                                                                rnd(seed + i, j, 183) *
                                                                rnd(seed + i, j, 184);
      if (rnd(seed + i, j, 185) > .28f)
        box(f, mad(mad(mad(o, A, -.8f + .4f * i), B, -.98f + .49f * j), N, .5f * high), mul(A, .2f),
            mul(nb, .28f), mul(N, .5f * high), wall);
    }
  for (int i = 0; i < 16; i++) { // bent steel
    V a = mad(mad(o, A, 1.9f * rnd(seed, i, 186) - .95f), B, 1.9f * rnd(seed, i, 187) - .95f),
      b = mad(a, N, 3 + 4 * rnd(seed, i, 188));
    beam(f, a, b, .30f, rust);
    beam(f, b,
        add(b, add(mul(na, 5 * (rnd(seed, i, 189) - .5f)), mul(nb, 5 * (rnd(seed, i, 190) - .5f)))),
        .26f, rust);
  }
  for (int i = 0; i < 6; i++) { // floors folded onto each other
    float tilt = .25f + .5f * rnd(seed, i, 191), e = i & 1 ? 1.f : -1.f;
    V d = norm(add(mul(na, e), mul(N, tilt))),
      c = mad(
          mad(mad(o, A, e * (.35f + .3f * rnd(seed, i, 192))), B, 1.4f * rnd(seed, i, 193) - .7f),
          N, 1.5f + 1.1f * i);
    box(f, c, mul(d, .30f * wa), mul(nb, .16f * wb), mul(norm(cross(d, nb)), .22f), wall);
  }
}
// Pieces that rain from the crack, each on its own way
static void rain_of_rubble(Frame *f, const Tower *t) {
  for (int i = 0; i < 90; i++) {
    int id = i + 1, slab = i % 3 == 0;
    float born = CRACKS_AT + (STRIKES_AT - CRACKS_AT) * rnd(id, 1, 153), g = now.T - born;
    if (g <= 0 || g > 1.6f)
      continue;
    Trunk p, q;
    trunk_of(t, 1, born, &p), trunk_of(t, 1, born - .02f, &q);
    float x = t->w * (2 * rnd(id, 3, 153) - 1), z = t->d * (1.7f * rnd(id, 4, 153) - 1.05f);
    V c = in_trunk(&p, x, CRACK * CITY_STOREY, z);
    V v = mul(sub(c, in_trunk(&q, x, CRACK * CITY_STOREY, z)), 50);
    v = mul(v, .55f + .35f * rnd(id, 6, 153)); // it stays behind the walls it came from
    v.z -= 12 * rnd(id, 7, 153), v.y = fminf(v.y, 0);
    c = add(c, v3(v.x * g, v.y * g - .5f * PULL * g * g, v.z * g));
    if (c.y < t->y)
      continue;
    V axis = norm(v3(rnd(id, 8, 153) - .5f, rnd(id, 9, 153) - .5f, rnd(id, 10, 153) - .4f));
    float turn = 6.28f * rnd(id, 11, 153) + 7 * g * (rnd(id, 12, 153) - .5f), l = rnd(id, 13, 153);
    V ax = spun(v3(1, 0, 0), axis, turn), ay = spun(v3(0, 1, 0), axis, turn), az = cross(ax, ay);
    if (slab)
      box(f, c, mul(ax, .8f + 2 * l), mul(ay, .25f), mul(az, .7f + 1.4f * rnd(id, 14, 153)),
          part(CITY_HEAP, GRAIN_X, id));
    else
      box(f, c, mul(ax, .8f + 2.4f * l), mul(ay, .25f), mul(az, .25f),
          part(i & 1 ? CITY_FRAME : CITY_LEDGE, GRAIN_X, FALLS));
  }
}
// The street stands under water: each blow throws up one closed wall round its place, like the
// crown of a stone fallen into milk. It leans outwards, sinks back as a whole, faster and faster,
// and turns from the foot up into a broad ring of foam that runs on over the water and thins into
// strokes.
enum { ROUND_IT = 192, UP_IT = 10 };
// own: metres round it, 20 * height share, how far from the nearest tear
typedef struct { V at, own; } Wet;
// height of the crown at this place round it: three to five swells
static float swell(float a, int k) {
  float slow = noise(1.1f * cosf(a) + 7, 1.1f * sinf(a) + 7, 180 + k),
        more = noise(2.6f * cosf(a) + 9, 2.6f * sinf(a) + 9, 182 + k);
  return .52f + .48f * smooth(.28f, .66f, .6f * slow + .4f * more);
}
// half the length of what strikes; radius it begins
typedef struct { V at; float half, first, lasts; } Blow;
// with; seconds from the blow until the water is down again
static float along_it(const Blow *b, float a) { return b->half * tanhf(2.4f * cosf(a)) / .9837f; }
static float way_round(const Blow *b, int i, int n) { // metres its length adds to the way round
  float off = along_it(b, 6.2831853f * (float)i / n);
  return 2 * i <= n ? b->half - off : 3 * b->half + off;
}
static V round_it(const Blow *b, float a, float r, float y) {
  return v3(b->at.x + along_it(b, a) + r * cosf(a), b->at.y + y, b->at.z + r * sinf(a));
}
// w: 0 at the water, 1 at the rim, above it the drops
static V crown_place(const Blow *b, float a, float w, float u, float high, int k) {
  float over = smooth(.5f, 1, u), h = high * swell(a, k) * 4 * u * (1 - u),
        r = b->first + 22 * powf(u, .7f) +
            3 * (noise(2 * cosf(a) + 4, 2 * sinf(a) + 4, 184 + k) - .5f);
  r += h * .33f * powf(w, 1.6f) + 6 * over * w * w; // it leans out, and its rim falls over
  return round_it(b, a, r, h * (w - .35f * over * w * w * w));
}
// a triangle, cut where there is no water. mark goes to the paint
static void wet_piece(Frame *f, const Wet *c, float mark, Part p) {
  Wet in[4];
  int n = 0;
  for (int i = 0; i < 3; i++) {
    Wet a = c[i], b = c[(i + 1) % 3];
    if (a.own.z > 0)
      in[n++] = a;
    if ((a.own.z > 0) != (b.own.z > 0)) {
      float s = a.own.z / (a.own.z - b.own.z);
      in[n++] = (Wet){mix(a.at, b.at, s), mix(a.own, b.own, s)};
    }
  }
  for (int i = 2; i < n; i++) {
    V N = cross(sub(in[i - 1].at, in[0].at), sub(in[i].at, in[0].at));
    if (len(N) < 1e-5f)
      continue;
    N = norm(N);
    if (i == 2)
      for (int j = 0; j < n; j++)
        in[j].own.z += mark;
    tri(f, in[0].at, in[i - 1].at, in[i].at, N, N, N, in[0].own, in[i - 1].own, in[i].own, p);
  }
}
static float crown_foot(const Blow *b, float u) {
  return b->first + 22 * powf(u, .7f) + 9 * fmaxf(0, u - 1);
}
static void crown(Frame *f, const Blow *b, float born, float high, int k) {
  float u = (now.T - born) / b->lasts;
  if (u > 1) // the foam that is left takes its time
    u = 1 + (now.T - born - b->lasts) / 1.1f;
  if (u <= 0 || u >= 1.7f)
    return;
  Part p = part(CITY_SPLASH, GRAIN_Y, k);
  static Wet row[2][UP_IT + 1];
  float white = floorf(50 * smooth(.62f, 1.02f, u)); // how far up it has turned into foam
  for (int i = 0; i <= ROUND_IT && u < 1; i++) {
    float a = 6.2831853f * (float)(i % ROUND_IT) / ROUND_IT, x = cosf(a), z = sinf(a);
    float teeth = .30f * smooth(.35f, .75f, noise(5 * x + 11, 5 * z + 11, 186 + k)) +
                  .16f * noise(13 * x + 15, 13 * z + 15, 188 + k);
    for (int j = 0; j <= UP_IT; j++) {
      float w = (float)j / UP_IT;
      V at = crown_place(b, a, w, u, high, k);
      // it grows thick at its foot, which stands under the water
      float spreads = 5 * smooth(.5f, 1, u) * (1 - w) * (1 - w);
      row[i & 1][j] = (Wet){v3(at.x + spreads * x, at.y - (j ? 0 : 2.5f), at.z + spreads * z),
          v3(130.f * (float)i / ROUND_IT + way_round(b, i, ROUND_IT), 20 * w, 1 - w - teeth)};
    }
    for (int j = 0; j < UP_IT && i; j++) {
      Wet *l = row[(i + 1) & 1], *r = row[i & 1];
      wet_piece(f, (Wet[3]){l[j], r[j], r[j + 1]}, 2 * white, p);
      wet_piece(f, (Wet[3]){l[j], r[j + 1], l[j + 1]}, 2 * white, p);
    }
  }
  float grown = smooth(.50f, 1.05f, u), thin = smooth(.70f, 1.50f, u);
  Part foam = part(CITY_SPLASH, GRAIN_Y, 2 + k);
  for (int i = 0; i <= ROUND_IT && u > .5f; i++) { // the ring of foam, a low swell
    float a = 6.2831853f * (float)(i % ROUND_IT) / ROUND_IT, x = cosf(a), z = sinf(a);
    float r = crown_foot(b, u) + 3 * (noise(2 * x + 4, 2 * z + 4, 184 + k) - .5f) +
              2.5f * (noise(7 * x + 14, 7 * z + 14, 206 + k) - .5f);
    for (int j = 0; j <= UP_IT; j++) {
      float w = (float)j / UP_IT, across = lerp(-3 * grown, 2 + 5 * grown + 4 * thin, w),
            edge = fabsf(2 * w - 1);
      float much = .5f * noise(9 * a + 5 * sinf(a), 6 * w, 208 + k) +
                   .5f * noise(21 * a, 11 * w + 3 * x, 210 + k);
      row[i & 1][j] =
          (Wet){round_it(b, a, r + across, .06f + 1.7f * grown * (1 - thin) * (1 - edge * edge)),
              v3(1.6f * across, 190.f * (float)i / ROUND_IT + way_round(b, i, ROUND_IT),
                  much - .26f * edge * edge - lerp(.20f, .82f, thin))};
    }
    for (int j = 0; j < UP_IT && i; j++) {
      Wet *l = row[(i + 1) & 1], *r_ = row[i & 1];
      wet_piece(f, (Wet[3]){l[j], r_[j], r_[j + 1]}, 0, foam);
      wet_piece(f, (Wet[3]){l[j], r_[j + 1], l[j + 1]}, 0, foam);
    }
  }
  // drops that leave the rim and go on by the same throw, a little further; they come down after it
  for (int i = 0; i < 180; i++) {
    float a = 6.2831853f * rnd(i, 1, 194 + k), leaves = .10f + .40f * rnd(i, 2, 194 + k),
          w = .75f + .60f * rnd(i, 3, 194 + k) * rnd(i, 6, 194 + k),
          v = u / (1 + .3f * rnd(i, 4, 194 + k));
    if (u < leaves || v >= .99f)
      continue;
    powder(f, crown_place(b, a, w, v, high, k),
        .10f + .26f * rnd(i, 5, 194 + k) * rnd(i, 7, 194 + k), .9f, i, 0);
  }
  // while it rises: torn strands at its foot, the outer ones ahead
  for (int n = 0; n < 4 && u < .8f; n++) {
    float r = crown_foot(b, u) + .6f + n * (.5f + 1.5f * u), ends = smooth(.5f, .8f, u);
    V last = b->at;
    for (int i = 0; i <= 240; i++) {
      float a = 6.2831853f * (float)(i % 240) / 240, x = cosf(a), z = sinf(a);
      float own = r + 3 * (noise(2 * x + 4, 2 * z + 4, 184 + k) - .5f) +
                  2.2f * (noise(9 * x + 14, 9 * z + 14, 206 + 2 * n + k) - .5f);
      float much = noise(12 * x + 18, 12 * z + 18, 214 + 2 * n + k) - .30f - .08f * n - .6f * ends;
      V q = round_it(b, a, own, .10f);
      if (i && much > 0)
        line(f, last, q, .15f + 1.5f * fminf(much, .4f),
            n & 1 ? v3(.52f, .68f, .92f) : v3(.80f, .90f, 1), (Pen){.min = .6f});
      last = q;
    }
  }
}
// a wall of the body with corners at the places x, y of the trunk, on the side z (-1 or 1)
static void side_wall(
    Frame *f, const Trunk *p, const Tower *t, const float c[][2], int n, float z, float k, Part q) {
  V N = mul(p->Z, z), at[6], own[6];
  for (int i = 0; i < n; i++) {
    at[i] = in_trunk(p, c[i][0], c[i][1], z * t->d);
    own[i] = v3((z < 0 ? 0 : 200 + 2 * t->w) - z * (c[i][0] + t->w), c[i][1], k);
  }
  for (int i = 2; i < n; i++)
    tri(f, at[0], at[i - 1], at[i], N, N, N, own[0], own[i - 1], own[i], q);
}
// Storeys y0 to y1. Behind the hinge they are folded: there the ends lose low and high metres
static void storeys(Frame *f, const Trunk *p, const Tower *t, float y0, float y1, float low,
    float high, float k, Part q) {
  float w = t->w, d = t->d, h = w - HINGE;
  const float c[6][2] = {{h, y0}, {w, y0}, {w, y1}, {h, y1}, {-w, y1 - high}, {-w, y0 + low}};
  side_wall(f, p, t, c, 6, -1, k, q), side_wall(f, p, t, c, 6, 1, k, q);
  V X = norm(p->X);
  face(f, in_trunk(p, w, y0, -d), in_trunk(p, w, y0, d), in_trunk(p, w, y1, d),
      in_trunk(p, w, y1, -d), X, 100, 100 + 2 * d, y0, y1, k, q);
  y0 += low, y1 -= high;
  face(f, in_trunk(p, -w, y0, d), in_trunk(p, -w, y0, -d), in_trunk(p, -w, y1, -d),
      in_trunk(p, -w, y1, d), mul(X, -1), 300, 300 + 2 * d, y0, y1, k, q);
}
// The crack: dark rooms, steel that still holds, floors that hang out
static void crack(Frame *f, const Tower *t, const Trunk *low, const Trunk *high, float lag) {
  Part rust = part(CITY_FRAME, GRAIN_Y, 7), slab = part(CITY_LEDGE, GRAIN_X, FALLS);
  Part rooms = part(CITY_LEDGE, GRAIN_X, 4997);
  float y = CRACK * CITY_STOREY, w = t->w, d = t->d, h = w - HINGE, open = smooth(0, .12f, lag);
  for (int e = 0; e < 2; e++) { // what one sees in the gap
    const Trunk *p = e ? high : low;
    face(f, in_trunk(p, h, y, -d), in_trunk(p, w, y, -d), in_trunk(p, w, y, d),
        in_trunk(p, h, y, d), mul(p->U, e ? -1.f : 1.f), 0, HINGE, 0, 2 * d, 7 + e, rooms);
  }
  for (int i = 0; i < 13; i++) { // steel and walls across the gap
    float z = i < 7 ? -d + .3f : lerp(-d, d, (i - 6) / 6.f),
          x = i < 7 ? lerp(h + .5f, w, i / 6.f) : w - .3f;
    V a = in_trunk(low, x, y - 1.5f, z), b = in_trunk(high, x - .8f * rnd(i, 1, 186), y + 1.5f, z);
    beam(f, a, b, i % 3 ? .35f : .9f, i % 3 ? rust : slab);
  }
  for (int i = 0; i < 26; i++) { // floors pressed out along the fold
    float u = rnd(i, 2, 186), x = lerp(-w, h, u), l = 1 + 2.2f * rnd(i, 3, 186),
          half = tanf(.5f * lag);
    int back = i > 17;
    V c =
        in_trunk(low, back ? -w : x, y - half * (h - (back ? -w : x)), back ? d * (2 * u - 1) : -d);
    V out = mul(back ? low->X : low->Z, -1), up = norm(add(low->U, high->U));
    V a = norm(mad(out, up, 1.4f * (rnd(i, 4, 186) - .5f))), s = norm(cross(a, up));
    box(f, mad(c, up, 2.4f * (rnd(i, 5, 186) - .5f) * open), mul(a, l * open + .05f),
        mul(cross(a, s), .22f), mul(s, 1 + 1.6f * rnd(i, 6, 186)), slab);
  }
}
// metres above its foot the falling body leaves for a tower in its way
static float body_above(const Tower *own, const Tower *t) {
  if (now.T < GOES_AT || own->id == FALLS || !own->near)
    return 1e9f;
  Trunk low, high;
  trunk_of(t, 0, fminf(now.T, STRIKES_AT), &low), trunk_of(t, 2, fminf(now.T, WHIPS_AT), &high);
  float least = 1e9f, joint = CRACK * CITY_STOREY;
  for (int e = 0; e < 2; e++) {
    const Trunk *p = e ? &high : &low;
    V a = in_trunk(p, t->w, e ? joint : STUMP * CITY_STOREY, 0),
      b = in_trunk(p, t->w, e ? t->h : joint, 0);
    for (int i = 0; i <= 8; i++) {
      float x = own->x + own->w * (.25f * i - 1), s = (x - a.x) / fmaxf(.01f, b.x - a.x);
      if (s >= 0 && s <= 1 && fabsf(lerp(a.z, b.z, s) - own->z) < t->d + own->d)
        least = fminf(least, lerp(a.y, b.y, s) - own->y);
    }
  }
  return least;
}
static void stump(Frame *f, const Tower *t, float a, float down, float k, Part wall) {
  float front = crushed_to(t, a), back = STUMP * CITY_STOREY, w = t->w, d = t->d;
  Part rubble = part(CITY_LEDGE, GRAIN_X, FALLS);
  Trunk p = {v3(t->x, t->y - 14 * down, t->z), v3(1, 0, 0), v3(0, 0, 1), v3(0, 1, 0), 0};
  const float c[4][2] = {{-w, 0}, {w, 0}, {w, front}, {-w, back}};
  side_wall(f, &p, t, c, 4, -1, k, wall), side_wall(f, &p, t, c, 4, 1, k, wall);
  face(f, in_trunk(&p, w, 0, -d), in_trunk(&p, w, 0, d), in_trunk(&p, w, front, d),
      in_trunk(&p, w, front, -d), p.X, 100, 100 + 2 * d, 0, front, k, wall);
  face(f, in_trunk(&p, -w, 0, d), in_trunk(&p, -w, 0, -d), in_trunk(&p, -w, back, -d),
      in_trunk(&p, -w, back, d), mul(p.X, -1), 300, 300 + 2 * d, 0, back, k, wall);
  V slope = mul(v3(2 * w, front - back, 0), .5f), up = norm(cross(v3(0, 0, 1), slope));
  float opens = smooth(.30f, .75f, a);
  if (opens > 0) // the body has lifted off: one looks into the storeys that stay
    broken_end(f, v3(p.at.x, p.at.y + .5f * (front + back), p.at.z), slope, v3(0, 0, d),
        mul(up, opens), 7);
  for (int i = 0; i < 30; i++) { // floors that the weight has pressed out
    float q = rnd(i, 1, 188),
          l = (1 + 2.6f * rnd(i, 2, 188)) * smooth(.03f + .2f * q, .2f + .2f * q, a);
    float x = w * (1 - .9f * q * q),
          high = lerp(back, front, .5f + .5f * x / w) - 1.6f * rnd(i, 4, 188);
    int near = i % 3 == 0;
    V s = near ? v3(1, 0, 0) : v3(0, 0, 1), o = near ? v3(0, 0, -1) : v3(1, 0, 0);
    V at = in_trunk(&p, near ? x : w, high, near ? -d : d * (2 * rnd(i, 3, 188) - 1));
    o = norm(add(o, v3(0, -.7f * rnd(i, 5, 188), 0)));
    if (l > .1f)
      box(f, at, mul(o, l), mul(norm(cross(o, s)), .2f), mul(s, 1 + 1.8f * rnd(i, 6, 188)), rubble);
  }
  for (int i = 0; i < 26; i++) { // dust, only where the storeys fold
    float born = 110.3f + 2.6f * rnd(i, 1, 189), age = (now.T - born) / 1.3f;
    float r = (1.6f + 3 * sqrtf(clamp(age, 0, 1))) * (.7f + .6f * rnd(i, 2, 189));
    if (age > 0 && age < 1)
      puff(v3(t->x + w + 2 + 16 * sqrtf(age) * rnd(i, 3, 189), t->y + front + .3f * r + 3 * age,
              t->z + d * (2 * rnd(i, 4, 189) - 1.3f) - 6 * age), r, age, 960 + i);
  }
}
static void falls(Frame *f, const Tower *t, float k, Part wall, Part roof) {
  float T = now.T, a = falls_lean(T), lag = falls_lag(T),
        fold = tanf(.5f * lag) * (2 * t->w - HINGE);
  // under the snow
  float down = smooth(t->sink, t->sink + t->sinks, T), gone = smooth(115.9f, 116.3f, T);
  float leans = .07f * smooth(114.9f, 116.2f, T); // the snow presses on them
  V foot = v3(t->x, t->y, t->z), edge = add(foot, v3(t->w, 0, 0));
  if (down < 1)
    stump(f, t, a, down, k, wall);
  heap(f, foot, t->w, t->d, 7, smooth(0, .7f, down), t->id);
  heap(f, add(edge, v3(3, 0, 0)), 7, t->d, 6, .7f * smooth(.10f, .9f, a), 727);
  Trunk p[4];
  for (int i = 0; i < 4; i++) {
    float y0 = rests[i].y0 * CITY_STOREY, y1 = i < 3 ? rests[i].y1 * CITY_STOREY : t->h;
    float torn = smooth(0, .6f, settled(i, T));
    trunk_of(t, i, T, &p[i]);
    p[i].at.y -= 32 * gone;
    V over = mul(p[i].Z, leans * (i & 1 ? 1 : -.7f)), flatten = p[i].X;
    p[i].X = mul(norm(add(norm(flatten), over)), len(flatten)),
    p[i].Z = norm(cross(p[i].X, p[i].U));
    V X = mul(p[i].X, t->w), Z = mul(p[i].Z, t->d), U = p[i].U;
    V low = in_trunk(&p[i], 0, y0, 0), high = in_trunk(&p[i], 0, y1, 0);
    if (i < 3)
      storeys(f, &p[i], t, y0, y1, i == 2 ? fold : 0, i == 1 ? fold : 0, k, wall);
    else
      torn_top(f, t, low, X, Z, U, y1 - y0, y0, k, 1, wall, roof);
    if (i == 0 && a > .3f) // it has left its foot
      broken_end(f, low, X, Z, mul(U, -smooth(.30f, .75f, a)), 27);
    if (i > 0 && torn > 0) // where it breaks between the pieces
      broken_end(f, low, X, Z, mul(U, -torn), 40 * i + 7);
    if (i < 3 && torn > 0)
      broken_end(f, high, X, Z, mul(U, torn), 40 * i + 27);
  }
  if (lag > 0)
    crack(f, t, &p[1], &p[2], lag);
  for (int i = 0; i < 9; i++) { // broken walls along the line where it lies
    float up = smooth(0, .8f, T - (i > 3 ? WHIPS_AT : STRIKES_AT));
    V c = mad(edge, FALLS_TO, 14 * i + 4 + 7 * rnd(i, 1, 171));
    c.z += (i & 1 ? 1 : -1) * (4 + 7 * rnd(i, 2, 171));
    heap(f, c, 11, 13, 4 + 4 * rnd(i, 8, 171), up, 700 + i);
  }
  // Snow: first a few backs before the walls. Then the drift climbs, closes over the pieces, and is
  // blown flat
  static const struct { int piece; float along, high, wide; } drifts[12] = {
      {0, 9, 4.5f, 19}, {1, 11, 7.5f, 25}, {2, 9, 7.5f, 26}, {0, -10, 4, 19}, {1, -12, 7.5f, 25},
       {2, -12, 8, 26},
      {1, 0, 8, 26}, {2, -26, 8, 26}, {2, 26, 7, 26}, {3, -14, 6.5f, 26}, {3, 2, 6, 26},
       {3, 17, 6, 24}};
  float white = smooth(113.9f, 115, T), flat = 1 - smooth(115.85f, 116.6f, T);
  for (int i = 0; i < 12 && white > 0 && flat > 0; i++) {
    const Trunk *q = &p[drifts[i].piece];
    float late = drifts[i].piece ? .15f * rnd(i, 18, 171) : -.2f,
          climbs = smooth(114.75f + late, 115.75f + late, T);
    float r0 = i < 6 ? 12 + 3 * rnd(i, 14, 171) : 8,
          h0 = i < 6 ? r0 * (.30f + .28f * rnd(i, 15, 171)) * white : 0;
    float r = lerp(r0, drifts[i].wide, climbs), high = lerp(h0, drifts[i].high, climbs) * flat;
    V c = in_trunk(q, 0, q->y + drifts[i].along, 0);
    if (high > .05f)
      lump(f, v3(c.x, t->y - 1, c.z - lerp(t->d - 4, 9, climbs)), r, high / r, .06f, 740 + i,
          rnd(i, 16, 171), v3(0, 0, 1), 14, 8, part(CITY_HEAP, GRAIN_X, 4990));
  }
  if (T > CRACKS_AT && T < STRIKES_AT + 1.6f)
    rain_of_rubble(f, t);
  float wet = -1.6f + 4.2f * (1 - smooth(114.8f, 116.9f, T)); // where the flood stands (city.c)
  Trunk struck[2];
  trunk_of(t, 1, STRIKES_AT, &struck[0]), trunk_of(t, 2, WHIPS_AT, &struck[1]);
  V first = in_trunk(&struck[0], 0, .5f * (STUMP + CRACK) * CITY_STOREY, 0);
  V blow = in_trunk(&struck[1], 0, 29 * CITY_STOREY, 0);
  crown(f, &(Blow){v3(first.x, wet, first.z), 20, 15, .76f}, STRIKES_AT - .01f, 15, 1);
  crown(f, &(Blow){v3(blow.x, wet, blow.z), 34, 14, .79f}, WHIPS_AT, 30, 0);
  fluid_burst(
      f, v3(first.x, t->y, first.z - t->d - 3), FALLS_TO, STRIKES_AT - .06f, .50f, BURST_DUST);
  fluid_burst(f, v3(blow.x, t->y, blow.z - t->d - 4), FALLS_TO, WHIPS_AT, .50f, BURST_DUST);
}
static void crane_falls(Frame *f, const Tower *t) {
  float T = now.T;
  V foot = crane_top(t, t->h - MAST);
  Tip tip;
  float strikes = crane_tips(foot, T, &tip), since = T - strikes, g = T - TEARS_AT;
  if (tip.top.y > -50)
    crane(f, t, t->h, 1, 0, &tip);
  for (int i = 0; i < 9 && g > 0; i++) { // what breaks out of the edge with it
    float turn = (5 + 6 * rnd(i, 1, 172)) * g, size = .5f + .9f * rnd(i, 2, 172);
    float late = fmaxf(0, g - .08f * rnd(i, 3, 172)), out = 1.6f + (3 + 7 * rnd(i, 4, 172)) * late;
    V c = add(foot, v3(-out, -1 - .5f * PULL * late * late, 5 * rnd(i, 5, 172) - 2.5f));
    if (late > 0 && c.y > 0)
      box(f, c, mul(v3(cosf(turn), sinf(turn), 0), size),
          mul(v3(-sinf(turn), cosf(turn), 0), .4f * size), v3(0, 0, .8f * size),
          part(CITY_LEDGE, GRAIN_X, t->id));
  }
  if (since <= 0 || since > 2)
    return;
  Tip then;
  crane_tips(foot, strikes, &then);
  V at = v3(then.top.x, 2.62f, then.top.z);
  crown(f, &(Blow){at, 14, 6, .8f}, strikes, 26, 0);
  for (int n = 0; n < 3; n++) { // rings on the water
    float age = since - .16f * n, r = 8 + 108 * age - 25 * age * age;
    float ends = smooth(.9f, 1.4f, age);
    V last = at;
    for (int i = 0; i <= 120 && age > 0 && ends < 1; i++) {
      float a = 6.2831853f * (float)(i % 120) / 120, x = cosf(a), z = sinf(a);
      float much = noise(3 * x + 5, 3 * z + 5, 216 + n) - .25f - .8f * ends;
      V q = v3(at.x + (r + 9) * x, 2.7f, at.z + r * z);
      if (i && much > 0)
        line(f, last, q, 2.2f * fminf(much, .5f) * (1 - smooth(.55f, 1.3f, age)),
             v3(.46f, .64f, .84f), (Pen){.min = .3f});
      last = q;
    }
  }
}
static Tower now_of(const Tower *t) { // the change of height falls into the black of the night
  Tower a = *t;
  if (t->id == FALLS && now.T < 102.8f)
    a.h = city_front_height(-1, FALLS - city_front_id(-1, 0));
  return a;
}
typedef struct {
  // whole storeys and torn ones above them, metres; how far it is a ruin, has crumbled
  float h, torn, ruin, down;
  float grown;               // the heap, 0 to 1
  int heap;                  // only the heap is left
} Stands;
enum { LAST = 3 }; // storeys that go down together at the end
static Stands stands(const Tower *t, const Tower *fall) {
  float T = now.T, left = lerp(1, t->stump, smooth(t->breaks, t->breaks + 1.5f, T));
  Stands s = {.h = height_now(t), .down = smooth(t->sink, t->sink + t->sinks, T)};
  int falling = t->id == FALLS;
  if (t->id != CRANED && t->id != HOLED && t->id != SIGNED)
    s.ruin = smooth(107.2f, 109, T);
  if (s.ruin > 0)
    s.h = CITY_STOREY * floorf(t->h * left / CITY_STOREY + .5f);
  if (s.down > 0 && !falling) { // a few storeys at a time
    float n = s.h / CITY_STOREY * (1 - s.down), whole = floorf(n);
    if (whole < LAST) // the last block sinks as one
      whole = n;
    // the sign rides down on it
    s.h = CITY_STOREY * (whole + (t->id == SIGNED ? smooth(0, .7f, n - whole) : 0));
    s.grown = smooth(0, .7f, s.down);
  }
  float share = .34f + .14f * rnd(t->id, 49, 82); // its upper third crumbles
  if (s.ruin > 0 && t->seen && s.h > 12)
    s.torn = CITY_STOREY * floorf(falling ? 13.5f : share * s.h / CITY_STOREY);
  float under = s.ruin > 0 && fall ? body_above(t, fall) : 1e9f;
  if (under < s.h) { // the falling one has struck it
    float n = fmaxf(0, under) / CITY_STOREY, h = CITY_STOREY * (n < LAST ? n : floorf(n));
    s.grown = fmaxf(s.grown, 1 - h / s.h), s.h = h, s.torn = 0;
  }
  s.h -= s.torn;
  s.heap = !falling && s.ruin + s.down > 0 && s.h < .5f;
  return s;
}
static const Tower *falling_one(void) { // from the moment it goes
  for (int i = 0; i < n_towers && now.T > GOES_AT; i++)
    if (towers[i].id == FALLS)
      return &towers[i];
  return 0;
}
float city_front_high(int side, int lot) {
  Tower t = {0};
  for (int i = 0; i < 2 * CITY_LOTS; i++)
    if (towers[i].id == city_front_id(side, lot))
      t = now_of(&towers[i]);
  if (t.id == 0 || now.T < t.born || now.T >= t.sink + t.sinks)
    return 0;
  Stands s = stands(&t, falling_one());
  float lean = t.id == FALLS   ? falls_lean(now.T)
               : t.id == LEANS ? .19f * smooth(107.5f, 113, now.T)
                               : 0;
  if (lean > 0) // as far up as the wall is still where it was, within half a metre
    s.h = fminf(s.h, .5f / lean);
  return s.heap || s.h <= 0 ? 0 : t.y + s.h;
}
float city_signed_roof(void) {
  for (int i = 0; i < n_towers; i++)
    if (towers[i].id == SIGNED && now.T >= towers[i].born &&
        now.T < towers[i].sink + towers[i].sinks) {
      const Stands s = stands(&towers[i], falling_one());
      return s.heap ? 0 : towers[i].y - city_kneels() + s.h + s.torn;
    }
  return 0;
}
static void tower(Frame *f, const Tower *t, const Tower *fall) {
  float T = now.T;
  // beside our way the heap stands 2.5 m above the water
  float mound = leaves_heap(t) ? 4 + 3 * rnd(t->id, 50, 82) : 5.1f - t->y;
  float wide = leaves_heap(t) ? 1.05f : .7f;
  if (T >= (t->id == FALLS ? 116.9f : t->sink + t->sinks)) {
    if (t->near && T < 117)
      heap(f, v3(t->x, t->y, t->z), wide * t->w, wide * t->d, mound, 1, t->id);
    return;
  }
  if (T < t->born - BEAT || !seen(f, v3(t->x, t->y + .5f * t->h, t->z), .5f * t->h + 36))
    return;
  const Stands now_ = stands(t, fall);
  float torn = now_.torn, h = now_.h, ruin = now_.ruin, down = now_.down;
  float built = clamp((T - t->born) / t->takes, 0, 1);
  if (now_.grown > 0 && t->near && t->id != FALLS)
    heap(f, v3(t->x, t->y, t->z), wide * t->w, wide * t->d, mound, now_.grown, t->id);
  if (down > 0 && t->near && t->id != FALLS)
    debris(f, t);
  if (now_.heap)
    return;
  V o = v3(t->x, t->y, t->z), U = v3(0, 1, 0), X = mul(level(t->turn), t->w),
    Z = mul(beside(level(t->turn)), t->d);
  if (now_.grown > 0 && t->near && t->id != FALLS && h < LAST * CITY_STOREY) {
    // it folds, behind its dust
    float q = 1 - h / (LAST * CITY_STOREY);
    o.y -= LAST * CITY_STOREY - h + 5 * q * q, h = LAST * CITY_STOREY;
    U = norm(v3(.16f * q * (rnd(t->id, 51, 82) - .5f), 1, -.10f * q));
    X = mul(norm(cross(U, v3(0, 0, 1))), t->w);
    Z = mul(norm(cross(X, U)), t->d);
    for (int i = 0; i < 9; i++) {
      float r = (2.4f + 3 * q) * (.7f + .6f * rnd(t->id, i + 60, 189));
      float b = i < 6 ? (i + .5f) / 3 - 1 : .8f * (i - 7);
      float side = t->x < 0 ? 1 : -1, out = 1 + 9 * q * rnd(t->id, i + 70, 189);
      V c = i < 6 ? v3(t->x + b * t->w, 0, t->z - t->d - out)
                  : v3(t->x + side * (t->w + out), 0, t->z + b * t->d);
      puff(v3(c.x, t->y + 2 + .5f * r, c.z), r, clamp(.1f + .85f * q, 0, 1), t->id * 16 + i);
    }
  }
  for (int i = 0; i < 6 && down > 0 && !t->near && t->seen; i++) {
    // far off: its dust, at the foot and where it breaks
    float a = 6.28f * rnd(t->id, i + 60, 189), out = 1 + .5f * down, high = i < 4 ? 0 : h + torn;
    puff(v3(t->x + out * t->w * cosf(a), t->y + high + 4 * down, t->z + out * t->d * sinf(a)),
         (5 + 7 * down) * (.7f + .6f * rnd(t->id, i + 70, 189)), .1f + .85f * down, t->id * 16 + i);
  }
  int kneels = t->id == SIGNED && T > at(45, 3);
  // its lower storeys give way, one after the other; it goes down upright, with the letters on its
  // roof
  if (kneels) {
    o.y -= city_kneels();
    dust(t, at(45, 3));
  } else if (t->id == LEANS && T > 107.5f) { // one has begun to lean, and leans a little more
    float lean = .19f * smooth(107.5f, 113, T);
    U = norm(v3(lean, 1, .35f * lean)), X = norm(cross(U, v3(0, 0, 1))),
    Z = mul(norm(cross(X, U)), t->d), X = mul(X, t->w);
  }
  float lit = clamp((T - t->born - .35f) / t->takes, 0, 1) * t->h / CITY_STOREY,
        k = t->id + .45f * clamp(lit / 90, 0, 1);
  Part wall = part(CITY_FRONT, GRAIN_Y, t->id), roof = part(CITY_ROOF, GRAIN_X, t->id);
  if (t->id == FALLS && ruin >= 1) {
    falls(f, t, k, wall, roof);
    return;
  }
  V top = mad(o, U, h), A = X, B = Z;
  for (int i = 0; i < t->pieces; i++) {
    const Piece *p = &t->piece[i];
    float y0 = CITY_STOREY * roundf(p->y0 * t->h / CITY_STOREY),
          y1 = p->y1 >= 1 ? t->h : CITY_STOREY * roundf(p->y1 * t->h / CITY_STOREY);
    // before the first floor the steel already stands on the lowest piece
    if (h <= y0 && (h > 0 || y0 > 0))
      continue;
    V foot = mad(add(add(o, mul(X, p->ox)), mul(Z, p->oz)), U, y0), px = mul(X, p->w),
      pz = mul(Z, p->d);
    float up = fminf(h, y1) - y0;
    if (t->id == HOLED && i == 4) // the storeys that fell out of its middle
      up = fminf(up, (y1 - y0) * (1 - smooth(106.8f, 108.6f, T)) + CITY_STOREY * .4f);
    if (up <= 0)
      ;
    else if (p->round)
      drum(f, foot, px, pz, U, up, y0, k, wall, roof);
    else
      prism(f, foot, px, pz, U, up, y0, k, wall, roof);
    if (h <= y1 && !(t->id == HOLED && i == 4))
      top = mad(foot, U, up), A = px, B = pz;
  }
  if (torn > 0) {
    int over = piece_over(t, h);
    const Piece *p = &t->piece[over];
    float ceiling = h + torn * (1 - smooth(0, .01f * UPPER, ruin)), in = p->round ? .72f : 1;
    // what is narrower, or round, goes first
    for (int i = 0; i < t->pieces && ceiling > h + .2f; i++) {
      const Piece *q = &t->piece[i];
      float y0 = fmaxf(h, CITY_STOREY * roundf(q->y0 * t->h / CITY_STOREY));
      float up = fminf(ceiling, ends_at(t, i)) - y0;
      if (up <= .2f || (i == over && !p->round))
        continue;
      V foot = mad(add(add(o, mul(X, q->ox)), mul(Z, q->oz)), U, y0);
      V qx = mul(X, q->w), qz = mul(Z, q->d);
      if (q->round)
        drum(f, foot, qx, qz, U, up, y0, k, wall, roof);
      else
        prism(f, foot, qx, qz, U, up, y0, k, wall, roof);
    }
    top = mad(add(add(o, mul(X, p->ox)), mul(Z, p->oz)), U, h);
    torn_top(f, t, top, mul(X, in * p->w), mul(Z, in * p->d), U, torn, h, k, ruin, wall, roof);
  }
  if (t->id < 212 && !kneels && t->id != LEANS)
    relief(f, t, o, h), scaffold(f, t, o, T < CITY_OUT ? scaffold_high(t, h) : 0);
  if (t->id == FACED && T >= at(45, 3))
    face_slides(f, t, o, h, k, T - at(45, 3));
  // the crane, of the last floor
  float ahead = 4 * CITY_STOREY * (1 - smooth(0, .4f, T - t->born - t->takes));
  float busy = t->id == CRANED && T < CITY_OUT
                   ? rise(t->born, .3f)
                   : life(t->born - BEAT, BEAT, t->born + t->takes + BEAT, .5f);
  if (busy > 0 && t->near && !(t->id == CRANED && built >= 1)) {
    if (busy > .05f) {
      // a floor of steel on every sixteenth, ahead of the walls
      float n = (T - t->born + BEAT) / SIXTEENTH,
            climbs = floorf(n) + smooth(0, .7f, n - floorf(n));
      float free = fmaxf(climbs - h / CITY_STOREY, built > 0 ? 3.4f * fminf(busy, 1) : 0);
      if (free > .05f)
        steel(f, top, A, B, fminf(free, (t->h - h) / CITY_STOREY + 1.4f) * CITY_STOREY, t->id);
    }
    if (has_crane(t))
      crane(f, t, h + ahead - (t->id == CRANED ? 0 : 36 * smooth(.9f, 0, T - t->born + BEAT)),
          clamp(busy, .02f, 1), ahead, 0);
  }
  if (t->id == CRANED && built >= 1 && T < CRANE_LEFT) // it stays
    crane(f, t, t->h + ahead, 1, ahead, 0);
  if (built < 1)
    return;
  if (now.T > t->breaks && t->stump < 1 && t->near && T < t->breaks + 4)
    dust(t, t->breaks);
  // before the roof breaks
  float a = rise(t->born + t->takes, .4f) * (1 - smooth(106.5f, 107.2f, T));
  const Piece *last = &t->piece[t->id == HOLED                          ? 3
                                : t->style == PODIUM                    ? 1
                                : t->style == TWIN || t->style == NOTCH ? 0
                                                                        : t->pieces - 1];
  V head = mad(add(add(o, mul(X, last->ox)), mul(Z, last->oz)), U, t->h), hx = mul(X, last->w),
    hz = mul(Z, last->d);
  if (a > .02f && t->crown) { // a band of light round the head
    Part glow = part(CITY_CROWN, GRAIN_X, t->id);
    float g = a * (1.7f + .0042f * len(sub(head, f->cam.o))); // broader far off, so that it holds
    V q = mad(head, U, -.4f);
    if (last->round)
      drum(f, q, mul(hx, 1.03f), mul(hz, 1.03f), U, g, 0, k, glow, roof);
    else
      prism(f, q, mul(hx, 1.03f), mul(hz, 1.03f), U, g, 0, k, glow, roof);
  }
  if (a <= .02f) {
  } else if (t->style == NEEDLE || (t->h > 130 && rnd(t->id, 25, 82) < .5f)) {
    float m = (8 + .16f * t->h) * a;
    beam(f, head, mad(head, U, .55f * m), 1.1f, part(CITY_CRANE, GRAIN_Y, 90));
    beam(f, mad(head, U, .55f * m), mad(head, U, m), .5f, part(CITY_CRANE, GRAIN_Y, 90));
  } else if (t->near && t->id != SIGNED)
    prism(f, head, mul(hx, .42f), mul(hz, .5f), U, 3.2f * a, 0, k, roof, roof);
  if (now.moss > 0 && down <= 0 && t->near)
    for (int i = 0; i < 5; i++) { // the first trees stand on the ledges and the roofs
      const Piece *p = &t->piece[i % t->pieces];
      if (t->id == HOLED || rnd(t->id, 70 + i, 82) < .55f)
        continue;
      float born = at(44, 1) + 3.6f * rnd(t->id, 30 + i, 82), g = smooth(born, born + 1.4f, T),
            y = p->y1 >= 1 ? t->h : CITY_STOREY * roundf(p->y1 * t->h / CITY_STOREY);
      if (y > h - 1 && y < t->h - 1)
        continue;
      y = fminf(y, h);
      V r = mad(add(add(o, mul(X, p->ox + p->w * (1.7f * rnd(t->id, 40 + i, 82) - .85f))),
                    mul(Z, p->oz + p->d * (i & 1 ? -.86f : 1.7f * rnd(t->id, 50 + i, 82) - .85f))),
          U, y);
      wood_birch(f, r, g * (8 + 7 * rnd(t->id, 60 + i, 82)), t->id * 8 + i);
    }
}
void city_towers(Frame *f) {
  n_puffs = 0;
  if (now.T < at(35, 3))
    return;
  const Tower *fall = falling_one();
  for (int i = 0; i < n_towers; i++) {
    Tower t = now_of(&towers[i]);
    tower(f, &t, fall);
    if (t.id == CRANED && now.T >= CRANE_LEFT)
      crane_falls(f, &t);
  }
}
void city_towers_over(Frame *f) { // dust, and red lamps on masts and jibs
  for (int i = 0; i < n_puffs; i++)
    draw_puff(f, puffs[i].p, puffs[i].r, puffs[i].age, puffs[i].id);
  for (int i = 0; i < n_towers; i++) {
    Tower own = now_of(&towers[i]);
    const Tower *t = &own;
    if (now.T < t->born || now.T >= city_out_at(t->x, t->z) ||
        !seen(f, v3(t->x, t->y + t->h, t->z), 40))
      continue;
    float busy = life(t->born, .3f, t->born + t->takes + BEAT, .5f);
    // lamps on the scaffold, and welders: a blue star that stutters, sparks that fall
    if (t->id < 212 && busy > 0) {
      float h = height_now(t), high = scaffold_high(t, h),
            x = wall_of(t) + (t->x < 0 ? 2.5f : -2.5f);
      for (int j = 0; 5.8f + 2 * CITY_STOREY * j < high; j++)
        for (int e = 0; e < 3; e++)
          draw_star(f,
              v3(x, t->y + 6.9f + 2 * CITY_STOREY * j,
                  t->z + t->d * (.66f * e - .66f + .2f * (j & 1))),
              1.1f, v3(1, .96f, .80f), v3(1, .66f, .24f));
      for (int w = 0; w < 3; w++) {
        int shift = (int)(now.T / (.5f * BEAT)), id = t->id * 8 + w;
        if (rnd(id, shift, 160) < .45f)
          continue;
        float y = h - CITY_STOREY * (.5f + 3 * rnd(id, shift, 161)),
              z = t->z + t->d * (1.8f * rnd(id, shift, 162) - .9f), out = t->x < 0 ? 1.f : -1.f;
        V p = v3(wall_of(t) + .4f * out, t->y + y, z);
        if (rnd(id, (int)(now.T * 24), 163) < .65f)
          draw_star(f, p, .9f, v3(1, 1, 1), v3(.50f, .80f, 1));
        for (int i = 0; i < 12; i++) {
          float a = fmodf(now.T + .55f * rnd(id, i, 164), .55f), b = a + .05f,
                vx = 5 * (rnd(id, i, 165) - .5f) + 2.5f * out, vz = 6 * (rnd(id, i, 166) - .5f);
          draw_line(f, add(p, v3(vx * a, -12 * a * a, vz * a)),
              add(p, v3(vx * b, -12 * b * b, vz * b)), .07f,
              i & 1 ? v3(1, .92f, .62f) : v3(1, .66f, .26f),
              (Pen){.min = 1.1f, .fade = .2f, .taper = 1});
        }
      }
    }
    if (busy > .6f && has_crane(t)) {
      V top = crane_top(
            t, height_now(t) + 4 * CITY_STOREY * (1 - smooth(0, .4f, now.T - t->born - t->takes))),
        jib = level(crane_turn(t));
      draw_star(f, mad(top, jib, jib_length(t)), .55f, v3(1, .62f, .52f), v3(1, .14f, .16f));
      draw_star(f, add(top, v3(0, 5.8f, 0)), .55f, v3(1, .62f, .52f), v3(1, .14f, .16f));
    } else if (t->style == NEEDLE && busy <= 0)
      draw_star(
          f, v3(t->x, t->y + t->h * 1.16f + 8, t->z), .5f, v3(1, .62f, .52f), v3(1, .14f, .16f));
  }
}

// ---- colours ------------------------------------------------------------------------------------
enum { RIBBON, HOLES, FINS, GLASS, HOMES, KINDS };
static int kind_of(int id) { return (int)(KINDS * rnd(id, 1, 95)); }
static float column_of(int kind) {
  return kind == RIBBON  ? 3.f
         : kind == HOLES ? 2.7f
         : kind == FINS  ? 1.8f
         : kind == GLASS ? 3.f
                         : 3.6f;
}
static V body_of(int id, int kind) {
  float r = rnd(id, 2, 95);
  if (kind == RIBBON || kind == GLASS)
    return r < .4f ? v3(.27f, .33f, .54f) : r < .7f ? v3(.22f, .38f, .52f) : v3(.34f, .28f, .54f);
  if (kind == FINS)
    return r < .5f ? v3(.62f, .52f, .60f) : v3(.44f, .38f, .58f);
  return r < .4f ? v3(.64f, .46f, .50f) : r < .7f ? v3(.54f, .48f, .62f) : v3(.66f, .56f, .56f);
}
// what stands in a shop window: x along the 8 m of the shop, y up, c its light. Seen from the
// street only when near
static V shop_inside(int id, int shop, float x, float y, V c) {
  int k = (int)(6 * rnd(id, shop, 128));
  V dark = mulv(c, v3(.26f, .15f, .26f)),
    back = mul(c, .80f + .16f * rnd(floori(x / 2), shop, 129));
  if (x > 6.3f && x < 7.7f) { // the door, a lamp behind its pane
    float a = (x - 6.3f) / 1.4f;
    return a < .10f || a > .90f || y > 2.75f || (y > 1.05f && y < 1.15f) ? dark
           : y < .6f                                                     ? mul(c, .42f)
                                                                         : mul(c, .92f);
  }
  if (y < .75f)
    return mul(dark, 1.3f); // the sill
  float bar = x / 2.05f - floorf(x / 2.05f);
  if (bar < .045f)
    return dark;
  if (y > 2.95f)
    return mul(c, .55f);
  if (k == 0 || k == 5) { // shelves full of things: books, tins, bottles
    float s = (y - .75f) / .55f, row = floorf(s), t = s - row;
    int n = floori(x / .19f);
    float r = rnd(n + 97 * shop, (int)row, id + 11);
    if (t < .10f)
      return dark;
    if (t < .45f + .45f * r && r > .12f)
      return r < .35f   ? v3(.86f, .24f, .30f)
             : r < .55f ? v3(.20f, .46f, .66f)
             : r < .75f ? v3(.98f, .86f, .62f)
                        : v3(.36f, .24f, .48f);
    return back;
  }
  if (k == 1 || k == 2) { // people at the counter, or dolls in coats
    float gap = k == 1 ? 1.35f : 1.7f, a = x / gap, n = floorf(a),
          u = (a - n - .5f) * gap + .25f * (rnd((int)n, shop, id + 12) - .5f),
          high = 2.25f + .22f * rnd((int)n, shop, id + 13);
    float head = (u * u + (y - high) * (y - high)) / (.15f * .15f);
    int body = y < high - .16f &&
               fabsf(u) < (y > high - .30f ? .10f : .19f + (k == 2 ? .10f * (high - y) : .06f));
    if (rnd((int)n, shop, id + 14) < .8f && (head < 1 || body))
      return k == 2 && body
                 ? (rnd((int)n, shop, id + 15) < .5f ? v3(.80f, .20f, .36f) : v3(.18f, .40f, .58f))
                 : dark;
    if (k == 1 && y < 1.45f)
      return mul(c, .50f);
    return back;
  }
  if (k == 3) { // a cafe: lamps that hang low, small tables, heads
    float a = x / 1.0f, u = a - floorf(a) - .5f, dy = y - 2.45f;
    if (u * u + dy * dy * 1.6f < .045f)
      return v3(1, .97f, .84f);
    if (fabsf(u) < .02f && y > 2.45f)
      return dark;
    float hx = u + .22f, hy = y - 1.55f;
    if (rnd(floori(a), shop, id + 16) < .7f &&
        (hx * hx + hy * hy < .022f || (y < 1.42f && fabsf(hx) < .17f)))
      return dark;
    return y < 1.18f && y > 1.08f ? dark : back;
  }
  // the barber: round mirrors in a row, chairs
  float a = x / .75f, u = a - floorf(a) - .5f, dy = (y - 1.9f) / .75f;
  float r2 = u * u + dy * dy;
  return r2 < .10f ? v3(.86f, .97f, 1) : r2 < .16f || (y < 1.25f && fabsf(u) < .28f) ? dark : back;
}
V city_window(int id, float u, float y, float metre, float lit_to, int *shines) {
  int kind = kind_of(id);
  float wide = column_of(kind), cu = u / wide, cy = y / CITY_STOREY;
  int i = floori(cu), j = floori(cy);
  float a = cu - i, b = cy - j;
  V body = mul(body_of(id, kind), now.T < CITY_OUT ? .66f : 1);
  *shines = 0;
  if (y < 4.6f) { // shops
    int shop = floori(u / 8);
    float q = u / 8 - shop, r = rnd(id, shop, 96);
    if (now.T < CITY_OUT && lit_to > 1 && y > .4f && y < 4 && q > .07f) {
      *shines = 1;
      V c = r < .5f    ? v3(1, .80f, .44f)
            : r < .74f ? v3(.62f, .92f, 1)
            : r < .94f ? v3(1, .60f, .26f)
                       : v3(1, .30f, .60f);
      if (y > 3.1f)
        // the board above the door
        return metre > 14 && y > 3.35f && y < 3.75f &&
                       rnd(id + shop, floori(q * 8 / .45f), 130) < .62f && q > .2f && q < .8f
                   ? v3(1, .97f, .86f)
                   : mul(c, .62f);
      if (metre > 14)
        return shop_inside(id, shop, q * 8, y, c);
      float pane = q * 8 / 1.6f;
      return pane - floorf(pane) < .07f                                   ? mul(c, .45f)
             : y < 1.3f && rnd(id + shop, floori(q * 8 / .7f), 123) < .5f ? mul(c, .6f)
                                                                          : c;
    }
    return mul(body, .6f);
  }
  float share =
      j < lit_to ? .26f + .26f * smooth(88, 97.5f, now.T) + .16f * (rnd(id, 5, 95) - .5f) : 0;
  int office = kind != HOMES && rnd(id, j, 97) < share * .6f; // a whole floor
  int run = floori(cu / 4); // rooms of four windows go on and off together
  int lit = office ? rnd(id * 31 + run, j, 98) < .84f
                   : rnd(id * 31 + (kind == HOMES ? i : run), j, 98) < share;
  int shaft = 0;
  // we rise close along these: rows of light would flicker, so they are dark, with tall bands of
  // light
  if (id >= 193 && id <= 198) {
    int col = floori(cu / 2);
    float foot_ = 14 * rnd(id * 31 + col, 2, 98), high = 5 + 18 * rnd(id * 31 + col, 3, 98);
    shaft = rnd(id * 5 + col, 6, 98) < .34f && rnd(id * 5 + col - 1, 6, 98) >= .34f && j < lit_to &&
            j > foot_ && j < foot_ + high;
    office = 0, lit = shaft || (j < lit_to && rnd(id * 31 + floori(cu / 2), j, 98) < .13f);
  }
  float warm = rnd(id, 4, 95),
        r = shaft ? rnd(id * 31 + floori(cu / 2), 4, 98) : rnd(id + run, j, 99);
  V light = (warm < .70f) == (r < .88f) ? mix(v3(1, .66f, .26f), v3(1, .87f, .52f), r)
                                        : mix(v3(.50f, .82f, 1), v3(.80f, .95f, 1), r);
  if (metre * wide < 2.4f) { // too small to tell apart: the front glows in patches
    if (rnd(id * 31 + floori(u / 8), floori(y / 9), 100) < share * 1.15f) {
      *shines = 1;
      return mul(light, .9f);
    }
    return body;
  }
  int open;
  switch (kind) {
  case RIBBON: open = b > .30f && b < .86f && a > .06f; break;
  case HOLES: open = a > .26f && a < .74f && b > .24f && b < .78f; break;
  case FINS: open = a > .36f && b > .16f; break;
  case GLASS: open = a > .06f && b > .18f; break;
  default: open = b > .24f && b < .78f && ((a > .12f && a < .44f) || (a > .56f && a < .88f));
  }
  if (shaft && !open && a > .06f) { // the light runs on behind the floors
    *shines = 1;
    return mul(light, .55f);
  }
  if (!open)
    return kind == HOMES && b < .20f ? mul(body, 1.12f) : body;
  if (!lit)
    return mul(body, kind == RIBBON || kind == GLASS ? .66f : .5f);
  *shines = 1;
  // near enough to look in: panes, a blind, a dark line of desks, the lamp under the ceiling
  if (metre * wide > 14) {
    float half = a * 2 - floorf(a * 2);
    if ((kind == RIBBON || kind == GLASS) && half < .07f)
      return mul(light, .40f);
    if (kind == GLASS && fabsf(b - .36f) < .025f)
      return mul(light, .40f);
    float blind = .92f - .55f * rnd(id * 31 + i, j, 115) * (rnd(i, j, id) < .45f);
    if (b > blind)
      return mul(light, .70f);
    float desk = .34f + .16f * rnd(floori(u / .8f), j, id + 7);
    if (b < desk && rnd(id * 7 + i, j, 116) < .75f)
      return mulv(light, v3(.58f, .40f, .42f));
    if (b > .74f)
      return mix(light, v3(1, 1, .92f), .55f);
    return mul(light, .86f + .14f * rnd(id + i, j, 124));
  }
  return light;
}
// coat() finds snow and moss by the way a face looks. What falls turns over: there it goes by the
// piece itself, so that no wall changes its colour in the air. flat: a roof keeps what lies on it,
// everything else loses it as it breaks
static V fallen_coat(const Frame *f, const Spot *s, V c, int flat) {
  Spot still = *s;
  if (flat)
    still.n = v3(0, 1, 0);
  else
    still.n.y *= 1 - smooth(110.9f, 111.6f, now.T);
  return coat(f, &still, c);
}
static V front_coat(const Frame *f, const Spot *s, V c, int id) {
  return id == FALLS && now.T > CITY_OUT ? fallen_coat(f, s, c, 0) : coat(f, s, c);
}
V city_paint_front(const Frame *f, Spot *s) {
  int shines, id = (int)(s->local.z + .02f);
  if (id == FALLS && s->local.x >= 299 && s->local.y > .29f * FALLS_HIGH &&
      .8f * noise(s->local.x * .3f, s->local.y * .3f, 173) + .2f * (s->jn + .5f) <
          1.05f * smooth(113.6f, 115, now.T))
    // snow on the fallen one: on the side that comes to lie on top
    return coat(f, s, v3(.84f, .88f, .97f));
  int burns = city_lit(s->p);
  float lit = burns ? (s->local.z - id) * 200 : 0, u = s->local.x, y = s->local.y, T = now.T,
        metre = f->cam.f / s->dist * 540 / f->cam.cy;
  V c = city_window(id, u, y, metre, lit, &shines);
  if (shines) {
    s->glow = 1;
    return c;
  }
  if (T < CITY_OUT) { // light from the street, and from the sky's fire
    float low = expf(-y / 16) * smooth(86, 90, T);
    V glow = add(mul(v3(.34f, .16f, .20f), burns ? low : 0), city_flash(s->p));
    return coat(f, s, add(c, city_as_light(f, s, glow)));
  }
  int kind = kind_of(id);
  float wide = column_of(kind);
  int i = floori(u / wide), j = floori(y / CITY_STOREY);
  // most openings are blind by now: walled up, grown over, full of rubble
  if (T > 106.5f && metre * wide > 1.5f &&
      c.x + c.y < .75f * (body_of(id, kind).x + body_of(id, kind).y))
    c = mix(c, mul(body_of(id, kind), .92f + .16f * rnd(id + i, j, 179)),
        smooth(106.5f, 108, T) *
            (rnd(id * 7 + i, j, 177) <
                .16f + .50f * smooth(.40f, .70f, noise(u * .07f, y * .045f + id, 177))));
  if (T > 106.5f) { // panes fall out in patches
    float loss = noise(u * .06f + id, y * .05f, 117) + .3f * (rnd(id + i, j, 118) - .5f);
    V body = body_of(id, kind);
    if (loss < .62f * smooth(106.5f, 113, T) && c.x + c.y < .75f * (body.x + body.y))
      return front_coat(f, s, v3(.035f, .03f, .08f), id);
    // ivy climbs from below, and hangs from the edges
    float reach =
        150 * now.moss * noise(u * .09f, id * 7.1f, 101) * noise(u * .31f, id * 3.3f, 119) * 1.7f +
        6 * now.moss;
    if (y < reach && noise(u * .45f, y * .30f, 102) + .5f * noise(u * 1.7f, y * 1.3f, 126) - .25f +
                             .3f * (rnd(floori(u / .6f), floori(y / .6f), 127) - .5f) >
                         .36f + .3f * y / (reach + 1))
      return front_coat(f, s,
          mix(v3(.06f, .16f, .09f), v3(.14f, .26f, .12f),
              rnd(floori(u * .8f), floori(y * .8f), 103)),
          id);
  }
  // seven centuries of rain: dark runs, stained storeys, black feet, each house a tone of its own
  float runs = noise(u * .55f, y * .035f + id, 122), stain = noise(u * .05f + id, y * .11f, 123);
  float old = .50f + .62f * rnd(id, 8, 95) * (.4f + .6f * rnd(id, 9, 95));
  old *= 1 - .22f * smooth(.50f, .74f, runs) - .26f * smooth(.45f, .70f, stain);
  old *= .62f + .38f * smooth(0, 70, y);
  V dark =
      front_coat(f, s, mul(mix(c, v3(.26f, .42f, .40f), .35f * smooth(.45f, .7f, stain)), old), id);
  if (kind == RIBBON || kind == GLASS) { // black glass mirrors the sky
    V to = norm(sub(s->p, f->cam.o));
    float up = fabsf(to.y) + .1f * (rnd(id + i, j, 120) - .5f);
    dark = mix(dark,
        f->sky.band[up < .06f   ? 1
                    : up < .16f ? 2
                    : up < .32f ? 3
                                : 4],
        c.x < .2f ? .5f : .22f);
    if (metre > 1.2f && rnd(id * 31 + i, j, 121) < .035f &&
        fabsf(u / wide - i - .5f) * wide < .22f &&
        fabsf(y / CITY_STOREY - j - .55f) * CITY_STOREY < .22f)
      return v3(.72f, .80f, 1);
  }
  return dark;
}
V city_paint_ledge(const Frame *f, Spot *s) {
  int id = s->id;
  V c;
  if (id == 4998) { // a barber's pole: its stripes climb
    float a = (atan2f(s->n.x, s->n.z) / 6.2831853f + s->p.y / .55f - .8f * now.T) * 2,
          b = a - floorf(a);
    c = b < .34f              ? v3(.92f, .16f, .24f)
        : b < .5f || b > .84f ? v3(1, .97f, .92f)
                              : v3(.20f, .36f, .86f);
    s->glow = city_lit(s->p);
    return s->glow ? c : coat(f, s, mul(c, .5f));
  }
  if (id == 4999) { // the open rooms behind a fallen face: dark floors between pale slabs
    float b = s->p.y / CITY_STOREY - floorf(s->p.y / CITY_STOREY);
    int room = floori(s->p.x / 6.6f), storey = floori(s->p.y / CITY_STOREY);
    // it lies uneven on the edges of the floors
    float snow = .05f + .15f * noise(s->p.x * .35f, storey * 5.3f, 175);
    if (b < snow && noise(s->p.x * .16f, storey * 3.7f, 176) > .42f)
      return coat(f, s, v3(.36f, .42f, .62f));
    return coat(f, s,
        b < .11f                       ? v3(.24f, .23f, .34f)
        : rnd(room, storey, 137) < .3f ? v3(.17f, .15f, .25f)
                                       : v3(.08f, .08f, .15f));
  }
  if (id == 4997) { // a floor torn open, from outside: dark rooms between pale walls
    float a = s->local.x / 5.4f, b = s->local.y / 6.1f;
    int i = floori(a), j = floori(b);
    if (a - i < .07f || b - j < .06f)
      return fallen_coat(f, s, v3(.40f, .38f, .50f), 0);
    float q = rnd(i + 31 * (int)(s->local.z + .5f), j, 178);
    return fallen_coat(f, s,
        q < .5f   ? v3(.03f, .03f, .08f)
        : q < .8f ? v3(.10f, .09f, .17f)
                  : v3(.20f, .18f, .28f),
        0);
  }
  if (id >= 5000) { // awnings
    float r = rnd(id, 7, 95);
    int stripe = floori(s->p.z / .9f) & 1;
    c = r < .4f   ? (stripe ? v3(.90f, .84f, .78f) : v3(.80f, .28f, .26f))
        : r < .7f ? (stripe ? v3(.92f, .86f, .70f) : v3(.24f, .50f, .56f))
                  : v3(.90f, .62f, .26f);
    if (city_lit(s->p))
      return coat(f, s, add(c, city_as_light(f, s, mul(c, .35f))));
    return coat(f, s, c);
  }
  c = mul(body_of(id, kind_of(id)), 1.22f);
  if (now.T < CITY_OUT) {
    float y = s->p.y;
    c = add(c,
        city_as_light(f, s,
            add(mul(v3(.40f, .20f, .20f), city_lit(s->p) ? expf(-y / 18) : 0), city_flash(s->p))));
  } else if (now.moss > 0 && id != FALLS && noise(s->p.z * .4f, s->p.y * .2f, 125) < .7f * now.moss)
    c = v3(.40f, .60f, .27f);
  return front_coat(f, s, now.T < CITY_OUT ? c : mul(c, .38f + .34f * rnd(id, 8, 95)), id);
}
V city_paint_heap(const Frame *f, Spot *s) { // broken walls, and the first snow on what lies flat
  if (s->id == 4990) { // a drift: nothing grows on it, and it turns lilac with the snow around it
    Spot bare = *s;
    bare.n.y = fminf(bare.n.y, .29f);
    return coat(
        f, &bare, mix(v3(.88f, .92f, 1), v3(1.04f, .82f, .99f), smooth(114.5f, 117, now.T)));
  }
  if (s->id == 4991) { // the end of a broken piece, in its own metres
    float q = rnd(floori(s->local.x / 1.7f), floori(s->local.y / 1.7f), 165);
    return fallen_coat(f, s,
        q < .3f   ? v3(.10f, .09f, .15f)
        : q < .7f ? v3(.24f, .22f, .32f)
                  : v3(.36f, .33f, .43f),
        0);
  }
  float snow = smooth(113.2f, 114.4f, now.T) + .8f * smooth(115.1f, 115.9f, now.T),
        r = rnd(floori(s->p.x / 1.7f), floori(s->p.y / .9f) * 31 + floori(s->p.z / 1.7f), 165);
  if (s->n.y + .30f * (noise(s->p.x * .5f, s->p.z * .5f, 166) - .5f) > 1.25f - .95f * snow)
    return coat(f, s, v3(.82f, .86f, .96f));
  return coat(f, s,
      r < .3f   ? v3(.10f, .09f, .15f)
      : r < .7f ? v3(.24f, .22f, .32f)
                : v3(.36f, .33f, .43f));
}
// dark water with the aurora in it, foam above, white where it tears
V city_paint_splash(const Frame *f, Spot *s) {
  (void)f;
  if (s->id >= 2) { // the ring of foam: strokes along it, white on pale blue on blue
    float q = .75f * noise(s->local.x * .9f, s->local.y * .16f, 212 + s->id) +
              .25f * noise(s->local.x * 2.1f, s->local.y * .4f, 214 + s->id) + .06f * s->jn +
              .5f * clamp(s->local.z, 0, .4f);
    s->glow = 1;
    return q > .70f   ? v3(.86f, .93f, 1)
           : q > .56f ? v3(.58f, .72f, .96f)
           : q > .43f ? v3(.30f, .46f, .78f)
                      : v3(.10f, .24f, .48f);
  }
  // white: how far up it has turned into foam, in fiftieths
  float white = floorf(s->local.z / 2), edge = s->local.z - 2 * white;
  // as it sinks the strokes join: whole shapes, one border
  float x = s->local.x, y = s->local.y, w = y / 20, late = clamp(white / 10, 0, 1),
        own = s->jn * lerp(s->id ? .5f : 1, .2f, late);
  float run = .7f * noise(x * .95f, y * .06f, 200 + s->id) +
              .3f * noise(x * 2.3f, y * .12f, 204 + s->id) + .10f * own;
  float bent = x + 3.2f * (noise(x * .20f, y * .16f, 222 + s->id) - .5f);
  // along the fall
  float tongues = .6f * noise(bent * .50f, y * .07f, 218 + s->id) +
                  .4f * noise(bent * 1.4f, y * .10f, 220 + s->id);
  // they are broad at the rim and at the foot, and end in points between
  float joined = tongues + .42f * (fabsf(2 * w - 1.05f) - .55f);
  float foam = w + .30f * own + .34f * (noise(x * .22f, y * .15f, 202 + s->id) - .5f) +
               .55f * late * (tongues - .5f);
  V c = run < .44f   ? v3(.05f, .09f, .27f)
        : run < .62f ? v3(.09f, .19f, .44f)
        : run < .73f ? v3(.07f, .40f, .40f)
                     : v3(.17f, .32f, .60f);
  if (foam > .56f && (w > .92f || joined > .45f * late))
    c = run + .5f * own < .45f ? v3(.48f, .62f, .90f) : v3(.66f, .79f, .98f);
  // from the foot up: a ragged front, behind it long white runs with dark water between them
  if (white > 0) {
    float into = .027f * white - .22f - w + .60f * (tongues - .5f) + .06f * s->jn;
    if (into > 0 && joined + .10f * into + .03f * s->jn > .45f)
      c = into < .05f || run > .50f ? v3(.86f, .93f, 1) : v3(.56f, .70f, .95f);
  }
  if (edge < .06f + .06f * own || (foam > .92f && (w > .92f || joined > .45f * late)))
    c = v3(.88f, .94f, 1);
  s->glow = 1;
  return mul(c, s->tone == 0 ? 1 : s->tone == 1 ? .90f : .80f);
}
V city_paint_crown(const Frame *f, Spot *s) {
  float r = rnd(s->id, 6, 95);
  if (!city_lit(s->p))
    return coat(f, s, v3(.40f, .38f, .52f));
  s->glow = 1;
  return r < .5f    ? v3(1, .80f, .40f)
         : r < .75f ? v3(.92f, .96f, 1)
         : r < .96f ? v3(.46f, .88f, 1)
                    : v3(1, .22f, .58f);
}
V city_paint_roof(const Frame *f, Spot *s) {
  V c = mul(v3(.38f, .35f, .50f), .9f + .2f * rnd(s->id, 1, 104));
  int falls_ = s->id == FALLS && now.T > CITY_OUT;
  if (now.moss > 0 && noise((falls_ ? s->local.x : s->p.x) * .2f,
                          (falls_ ? s->local.y : s->p.z) * .2f, 122) < .2f + .6f * now.moss)
    c = v3(.42f, .60f, .28f);
  if (falls_)
    return fallen_coat(f, s, c, 1);
  return coat(f, s, now.T < CITY_OUT ? add(c, city_as_light(f, s, city_flash(s->p))) : c);
}
V city_paint_frame(const Frame *f, Spot *s) {
  if (s->mat == CITY_FRAME)
    // work lights on red lead
    return front_coat(f, s,
        now.T < CITY_OUT ? add(v3(.80f, .36f, .26f), city_as_light(f, s, v3(.42f, .18f, .08f)))
                         : v3(.30f, .16f, .17f),
        s->id);
  // a walker: a dark shape, along one side the red or the blue of the signs
  if (s->id >= 93 && s->id <= 95) {
    float edge = dot(s->n, f->cam.R) * (s->p.x > 0 ? -1 : 1);
    if (s->id < 95 && city_lit(s->p) && edge > .90f + .12f * s->jn) {
      s->glow = 1;
      return s->id == 93 ? v3(.80f, .20f, .48f) : v3(.24f, .54f, .72f);
    }
    return coat(f, s,
        s->id == 93   ? v3(.15f, .11f, .24f)
        : s->id == 94 ? v3(.11f, .13f, .27f)
                      : v3(.10f, .09f, .20f));
  }
  if (s->id == 91 && !city_lit(s->p)) // its lamps go out with those of its district
    return coat(f, s, mul(v3(.22f, .17f, .26f), .6f + .4f * smooth(103, 105, now.T)));
  if (s->id == 91)
    return coat(f, s, add(v3(.95f, .66f, .24f), city_as_light(f, s, v3(.30f, .16f, .03f))));
  return coat(f, s, v3(.36f, .32f, .44f));
}
