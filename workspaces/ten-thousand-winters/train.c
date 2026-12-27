// train.c: the evening express: a 4-6-0 with its tender and seven coaches, going west over the
// viaduct
#include "steam.h"
#include "build.h"
#include "sky.h"

#define K 1.22f          // a little larger than life, so that the engine reads against the sun
// metres a second; the last coach is over x = 0 when we pass under it at 33.3
#define SPEED 30.f
#define COACH (17.9f * K)
#define COACHES 7
#define DRIVER .98f      // radius of the driving wheels
#define TRACK (DECK_Y + .1f)

// iron(): the colours of the engine by id
enum {
  BLACK = 1, ROOF = 2, BRASS = 3, STEEL = 4, TYRE = 5, RED = 6, GREEN = 7, COAL = 8, DARK = 9
};
static Part iron(int id) { return part(STEAM_IRON, GRAIN_X, id); }

// x on the rails where the disc stands behind the engine at 31.3
static float before_the_sun(void) {
  static float x;
  static int known;
  if (known)
    return x;
  known = 1;
  V e = eye_at(at(31, 3));
  float a = sun_azimuth(at(31, 3)) * .01745329f, dx = sinf(a), dz = cosf(a);
  return x = e.x + dx * (viaduct_z(e.x) - e.z) / (dz - .25f * dx);
}
static float engine_x(float T) { // middle of the boiler; it comes on fast and falls in with us
  float early = fmaxf(0, 76 - T);
  return before_the_sun() + 3.5f - SPEED * (T - at(31, 3)) + 13 * early * early;
}
typedef struct { V o, d, s; } Place; // on the rails, forward, to the right
static Place on_rails(float x) {
  return (Place){steam_deck(x, TRACK, 0), v3(-.97014f, 0, -.24254f), v3(-.24254f, 0, .97014f)};
}
static V put(const Place *p, float along, float up, float side) {
  return add(mad(mad(p->o, p->d, along * K), p->s, side * K), v3(0, up * K, 0));
}
// half sizes a u s
static void slab(Frame *f, const Place *p, float along, float up, float side, float a, float u,
    float s, Part q) {
  box(f, put(p, along, up, side), mul(p->d, a * K), v3(0, u * K, 0), mul(p->s, s * K), q);
}
// in the middle of the engine
static void tube(Frame *f, const Place *p, float a0, float u0, float a1, float u1, float r0,
    float r1, int sides, Part q) {
  barrel(f, put(p, a0, u0, 0), put(p, a1, u1, 0), r0 * K, r1 * K, sides, 1, 1, q);
}
static V on_wheel(const Place *p, V c, float r, float a) {
  return add(mad(c, p->d, r * K * cosf(a)), v3(0, r * K * sinf(a), 0));
}
static void wheel(Frame *f, const Place *p, float along, float r, float side, float turn,
    int spokes, Part spoke) {
  V c = put(p, along, r, side), n = mul(p->s, side > 0 ? 1.f : -1.f), up = v3(0, 1, 0);
  int parts = spokes > 8 ? 18 : 10;
  for (int i = 0; i < parts; i++) {
    float a = 6.2831853f * i / parts, b = 6.2831853f * (i + 1) / parts;
    V u = on_wheel(p, c, r, a), v = on_wheel(p, c, r, b), in = mul(n, -.14f * K);
    quad(f, u, v, on_wheel(p, c, r * .84f, b), on_wheel(p, c, r * .84f, a), n, iron(TYRE));
    quad(f, u, v, add(v, in), add(u, in), up, iron(DARK));
  }
  for (int i = 0; i < spokes; i++)
    beam(f, c, on_wheel(p, c, r * .88f, -turn - 6.2831853f * i / spokes), .1f * K, spoke);
  barrel(f, c, mad(c, n, .1f * K), .2f * r * K, .16f * r * K, 8, 1, 1, spoke);
}

static void engine(Frame *f, const Place *p, float rolled) {
  const int fine = 18;
  // frames, running board with its curve down to the red beam
  slab(f, p, 0, 1.12f, 0, 7.6f, .24f, .62f, iron(RED));
  slab(f, p, .3f, 1.98f, 0, 5.9f, .06f, 1.32f, iron(RED));
  for (int k = -1; k <= 1; k += 2)
    beam(f, put(p, 6.2f, 1.95f, .95f * k), put(p, 7.5f, 1.35f, .95f * k), .14f * K, iron(RED));
  slab(f, p, 7.7f, 1.12f, 0, .14f, .3f, 1.35f, iron(RED));
  for (int k = -1; k <= 1; k += 2) { // buffers and lamps
    V a = put(p, 7.8f, 1.15f, .88f * k);
    barrel(f, a, mad(a, p->d, .42f * K), .13f * K, .13f * K, 8, 0, 1, iron(BLACK));
    barrel(f, mad(a, p->d, .42f * K), mad(a, p->d, .52f * K), .27f * K, .27f * K, 10, 1, 1,
        iron(STEEL));
    V l = put(p, 7.72f, 1.62f, .78f * k);
    barrel(f, l, mad(l, p->d, .3f * K), .2f * K, .2f * K, 8, 1, 1, part(STEAM_LAMP, GRAIN_X, 2));
  }
  // boiler: green, bound in brass; the smokebox black, its door with a bright rim
  tube(f, p, -1.8f, 3.02f, 4.5f, 2.98f, 1.02f, .93f, fine, iron(GREEN));
  static const float band[5] = {-1.7f, -.2f, 1.3f, 2.9f, 4.45f};
  for (int i = 0; i < 5; i++)
    tube(f, p, band[i], 3.0f, band[i] + .1f, 3.0f, 1.05f - .018f * i, 1.05f - .018f * i, fine,
        iron(BRASS));
  tube(f, p, 4.55f, 2.98f, 6.5f, 2.98f, .99f, .99f, fine, iron(BLACK));
  tube(f, p, 6.5f, 2.98f, 6.62f, 2.98f, .92f, .86f, fine, iron(STEEL));
  tube(f, p, 6.62f, 2.98f, 6.84f, 2.98f, .8f, .34f, fine, iron(BLACK));
  slab(f, p, 5.5f, 1.95f, 0, .9f, .5f, .62f, iron(BLACK)); // its saddle
  slab(f, p, -3.0f, 2.75f, 0, 1.25f, 1.25f, 1.02f, iron(GREEN)); // firebox
  tube(f, p, -4.2f, 3.32f, -1.8f, 3.2f, 1.1f, 1.06f, fine, iron(GREEN));
  // chimney with its lip, dome, valves, whistle
  tube(f, p, 5.55f, 3.8f, 5.55f, 4.1f, .62f, .42f, 14, iron(BLACK));
  tube(f, p, 5.55f, 4.05f, 5.55f, 4.95f, .37f, .45f, 14, iron(BLACK));
  tube(f, p, 5.55f, 4.95f, 5.55f, 5.16f, .62f, .58f, 14, iron(BRASS));
  tube(f, p, 2.1f, 3.8f, 2.1f, 4.35f, .56f, .52f, 14, iron(BRASS));
  tube(f, p, 2.1f, 4.35f, 2.1f, 4.68f, .52f, .2f, 14, iron(BRASS));
  tube(f, p, -2.7f, 4.2f, -2.7f, 4.7f, .24f, .17f, 10, iron(BRASS));
  tube(f, p, -3.6f, 4.3f, -3.6f, 4.95f, .07f, .07f, 6, iron(BRASS));
  // cab: a low front and side, an open window with the fire behind it, a round roof that stands out
  slab(f, p, -4.3f, 3.2f, 0, .08f, 1.35f, 1.36f, iron(GREEN));
  slab(f, p, -5.2f, 2.45f, 0, 1.0f, .62f, 1.36f, iron(GREEN));
  slab(f, p, -5.2f, 1.9f, 0, 1.0f, .1f, 1.4f, iron(RED));
  for (int k = -1; k <= 1; k += 2) {
    beam(f, put(p, -6.1f, 3.0f, 1.28f * k), put(p, -6.1f, 4.55f, 1.28f * k), .12f * K, iron(GREEN));
    beam(f, put(p, -5.2f, 3.0f, 1.3f * k), put(p, -5.2f, 4.5f, 1.3f * k), .1f * K, iron(GREEN));
  }
  // the glow of the open fire door
  slab(f, p, -4.42f, 3.6f, 0, .04f, .7f, 1.1f, part(STEAM_COACH, GRAIN_X, 77));
  for (int i = 0; i < 6; i++) {
    float a = -1.55f + 3.1f * i / 6, b = -1.55f + 3.1f * (i + 1) / 6, ya = 4.98f - .17f * a * a,
          yb = 4.98f - .17f * b * b;
    quad(f, put(p, -4.0f, ya, a), put(p, -6.7f, ya, a), put(p, -6.7f, yb, b), put(p, -4.0f, yb, b),
        norm(v3(0, 1, 0)), iron(BLACK));
  }
  for (int k = -1; k <= 1; k += 2) {
    // the two sides a quarter turn apart
    float s = 1.0f * k, turn = rolled / (DRIVER * K) + (k > 0 ? 1.5708f : 0);
    for (int i = 0; i < 3; i++) {
      float x = -3.3f + 2.2f * i;
      wheel(f, p, x, DRIVER, s, turn, 12, iron(RED));
      slab(f, p, x, 2.12f, 1.05f * k, .7f, .2f, .22f, iron(GREEN)); // splasher
    }
    wheel(f, p, 4.55f, .5f, s, rolled / (.5f * K), 8, iron(RED));
    wheel(f, p, 6.4f, .5f, s, rolled / (.5f * K), 8, iron(RED));
    V c = put(p, 4.6f, 1.25f, 1.28f * k); // cylinder, slide bars, rods
    barrel(f, c, mad(c, p->d, 1.7f * K), .37f * K, .37f * K, 12, 1, 1, iron(GREEN));
    barrel(f, mad(c, p->d, -.06f * K), c, .4f * K, .4f * K, 12, 0, 1, iron(BRASS));
    beam(f, put(p, 2.9f, 1.5f, 1.32f * k), put(p, 4.6f, 1.5f, 1.32f * k), .09f * K, iron(STEEL));
    float cx = .5f * cosf(turn), cy = DRIVER - .5f * sinf(turn),
          cross_x = -1.1f + cx + sqrtf(4.6f * 4.6f - (cy - 1.25f) * (cy - 1.25f));
    beam(f, put(p, -3.3f + cx, cy, 1.2f * k), put(p, 1.1f + cx, cy, 1.2f * k), .15f * K,
        iron(STEEL));
    beam(f, put(p, -1.1f + cx, cy, 1.32f * k), put(p, cross_x, 1.25f, 1.32f * k), .17f * K,
        iron(STEEL));
    beam(f, put(p, cross_x, 1.25f, 1.32f * k), put(p, cross_x + 1.25f, 1.25f, 1.32f * k), .1f * K,
        iron(STEEL));
    slab(f, p, cross_x, 1.27f, 1.32f * k, .2f, .24f, .1f, iron(STEEL));
    for (int i = 0; i < 3; i++) // cranks
      beam(f, put(p, -3.3f + 2.2f * i, DRIVER, 1.12f * k),
          put(p, -3.3f + 2.2f * i + cx, cy, 1.12f * k), .24f * K, iron(RED));
    // handrail
    beam(f, put(p, -3.9f, 3.45f, 1.14f * k), put(p, 6.3f, 3.3f, 1.08f * k), .07f * K, iron(BRASS));
  }
  // tender: tall sides that lean out at the top, coal heaped over them
  slab(f, p, -10.3f, 1.15f, 0, 3.3f, .2f, 1.15f, iron(RED));
  slab(f, p, -10.3f, 2.3f, 0, 3.3f, .95f, 1.3f, iron(GREEN));
  slab(f, p, -10.3f, 3.32f, 0, 3.4f, .1f, 1.42f, iron(BRASS));
  slab(f, p, -12.9f, 3.4f, 0, .8f, .22f, 1.2f, iron(GREEN));
  for (int i = 0; i < 4; i++)
    lump(f, put(p, -8.1f - 1.15f * i, 3.35f, .25f * (i & 1 ? 1 : -1)), (1.25f - .14f * i) * K, .62f,
        .4f, 31 + i, 0, v3(0, 1, 0), 9, 6, iron(COAL));
  for (int k = -1; k <= 1; k += 2)
    for (int i = 0; i < 3; i++)
      wheel(f, p, -12.4f + 2.1f * i, .62f, 1.05f * k, rolled / (.62f * K), 9, iron(RED));
}

static void coach(Frame *f, const Place *p, int i, float rolled) {
  Part side = part(STEAM_COACH, GRAIN_X, 10 + i);
  block(f, put(p, 0, 1.12f, 0), mul(p->d, 8.5f * K), mul(p->s, 1.4f * K), 2.35f * K, 0, 10 + i,
      side, side);
  for (int j = 0; j < 7; j++) { // a round roof, and on it the narrow one with little panes
    float a = 1.5f * cosf(3.14159265f * j / 7), b = 1.5f * cosf(3.14159265f * (j + 1) / 7);
    float ya = 3.45f + .46f * sinf(3.14159265f * j / 7),
          yb = 3.45f + .46f * sinf(3.14159265f * (j + 1) / 7);
    V n = norm(add(mul(p->s, .5f * (a + b)), v3(0, 1.2f, 0)));
    quad(f, put(p, 8.65f, ya, a), put(p, -8.65f, ya, a), put(p, -8.65f, yb, b),
        put(p, 8.65f, yb, b), n, iron(ROOF));
  }
  slab(f, p, 0, 3.98f, 0, 7.9f, .16f, .62f, part(STEAM_COACH, GRAIN_X, 78));
  slab(f, p, 0, 4.17f, 0, 8.1f, .05f, .74f, iron(ROOF));
  slab(f, p, 0, .98f, 0, 8.4f, .14f, 1.1f, iron(DARK));
  slab(f, p, -8.75f, 2.3f, 0, .3f, 1.0f, .55f, iron(DARK)); // bellows to the next one
  for (int k = -1; k <= 1; k += 2) {
    slab(f, p, 6.1f, .55f, 1.08f * k, 1.5f, .16f, .08f, iron(DARK));
    slab(f, p, -6.1f, .55f, 1.08f * k, 1.5f, .16f, .08f, iron(DARK));
    slab(f, p, 0, .66f, .8f * k, 2.2f, .2f, .2f, iron(DARK));
    for (int w = 0; w < 4; w++)
      wheel(f, p, (w < 2 ? -7.1f : 5.1f) + 2.0f * (w % 2), .46f, 1.0f * k, rolled / (.46f * K), 7,
          iron(DARK));
  }
}

V steam_train_left(float T, float age, float up) { // the air drifts a little to the right and away
  // while the engine still brakes its steam is dragged along, else it would be stretched
  float left = engine_x(T - age), near_by = engine_x(T) + SPEED * age;
  Place e = on_rails(lerp(left, near_by, .6f * smooth(76.2f, 75, T - age)));
  float a = fmaxf(0, age);
  // It goes past the roof of the cab, not through it; a gentle bend, or slits open in the sheet
  float behind = 3.2f * (1 - expf(-fmaxf(0, e.o.x - engine_x(T)) / 13));
  return add(put(&e, 5.55f, 5.2f, 0), v3(1.5f * a, up + 2.2f * (1 - expf(-a)), 2.2f * a + behind));
}
static void steam(Frame *f) { // it stays where the chimney left it and lies back over the coaches
  float T = now.T;
  steam_from_train(f);
  // the whistle: a white jet that stands up from before the cab; at 31.1, short, and long, gone
  // before the engine reaches the disc
  float cry = at(31, 1);
  float x = engine_x(T), fast = (engine_x(T - .02f) - x) / .02f;
  Place e = on_rails(x);
  // it stands up from the cab and leans back only a little
  V whistle = put(&e, -3.6f, 5.0f, 0), moves = mul(e.d, .2f * fast);
  steam_jet(f, whistle, moves, .8f, cry, cry + .22f, 251);
  steam_jet(f, whistle, moves, 1, cry + .27f, cry + .70f, 252);
}

void steam_train(Frame *f) {
  float x = engine_x(now.T), start = before_the_sun();
  if (now.T < 73 || x < -760 || x > 560)
    return;
  float rolled = (start - x) * 1.0308f;
  Place e = on_rails(x);
  if (seen(f, e.o, 22))
    engine(f, &e, rolled);
  for (int i = 0; i < COACHES; i++) {
    Place c = on_rails(x + ((13.9f + 8.9f) * K + COACH * i) * .97014f);
    if (c.o.x < 560 && seen(f, c.o, 14))
      coach(f, &c, i, rolled);
  }
  steam(f);
}

V steam_paint_iron(const Frame *f, Spot *s) {
  static const V cloth[10] = {{.24f, .20f, .30f}, {.52f, .20f, .22f}, {.24f, .34f, .46f},
      {.50f, .38f, .28f}, {.84f, .74f, .62f}, {.92f, .66f, .52f}, {.30f, .20f, .18f},
      {.62f, .44f, .30f}, {.36f, .44f, .34f}, {.70f, .52f, .24f}};
  int k = s->id;
  V c = k == BRASS          ? v3(.96f, .70f, .28f)
        : k == RED          ? v3(.86f, .20f, .16f)
        : k == TYRE         ? v3(.62f, .56f, .60f)
        : k == ROOF         ? v3(.70f, .66f, .68f)
        : k == GREEN        ? v3(.16f, .34f, .28f)
        : k == STEEL        ? v3(.78f, .74f, .78f)
        : k == COAL         ? v3(.13f, .12f, .18f)
        : k == DARK         ? v3(.17f, .14f, .20f)
        : k >= 10 && k < 20 ? cloth[k - 10]
                            : v3(.13f, .15f, .20f);
  V lit = coat(f, s, c);
  // people under the lamps
  float g = k >= 10 && k < 20 ? steam_gaslight(s->p, s->n) + .05f * s->jn : 0;
  return g < .2f ? lit : mix(lit, mulv(c, v3(1.5f, 1.0f, .55f)), g > .45f ? .9f : .55f);
}
// coaches (local.z 10 to 16), the fire (77), the panes in the roof (78), glass of the saw roofs
// (990)
V steam_paint_coach(const Frame *f, Spot *s) {
  int k = (int)(s->local.z + .5f);
  float u = s->local.x / K, y = s->local.y / K;
  if (s->id == 77) {
    s->glow = 1;
    return s->jn > .1f ? v3(1, .74f, .28f) : v3(1, .46f, .14f);
  }
  if (s->id == 78) {
    float w = s->local.x / 1.7f;
    if (fabsf(s->n.y) > .5f || w - floorf(w) < .3f)
      return coat(f, s, v3(.40f, .16f, .18f));
    s->glow = 1;
    return v3(1, .70f, .34f);
  }
  if (k == 120) { // the tram: two rows of panes, cream between them
    float w = s->local.x / 1.05f, h = s->local.y;
    if (fabsf(s->n.y) < .5f && w - floorf(w) > .14f &&
        ((h > 1.0f && h < 1.85f) || (h > 2.75f && h < 3.6f))) {
      s->glow = 1;
      return v3(1, .84f, .48f);
    }
    return coat(f, s, h > 1.9f && h < 2.7f ? v3(.98f, .88f, .68f) : v3(.80f, .20f, .16f));
  }
  if (k == 990) { // the low sun flashes in the saw roofs; later lamps burn behind them
    float w = s->local.x / 1.15f, bar = w - floorf(w), h = s->local.y;
    int pane = floori(w), row = h > 2.6f;
    if (bar < .2f || h < .35f || fabsf(h - 2.6f) < .14f)
      return coat(f, s, v3(.24f, .18f, .26f));
    if (now.night > .15f && now.T < at(42, 1)) {
      s->glow = 1;
      return mix(v3(1, .56f, .20f), v3(1, .80f, .42f), rnd(pane, 1 + row, 65));
    }
    if (rnd(pane / 3, 4 + row, 67) > .8f) { // a pane that has caught the sun
      s->glow = 1;
      return v3(1, .56f, .26f);
    }
    return coat(f, s, mul(v3(.44f, .44f, .56f), .85f + .3f * rnd(pane, row, 66)));
  }
  if (fabsf(s->n.y) < .5f && u < 17.0f + 19.8f) { // long sides: 0 to 17 and 19.8 to 36.8
    float v = u > 19.8f ? u - 19.8f : u;
    if (v < 17) {
      float w = v / 1.7f, a = w - floorf(w);
      if (y > 1.02f && y < 1.92f && a > .17f && a < .83f) {
        s->glow = 1;
        float q = rnd(floori(w) + (u > 19.8f ? 20 : 0), k, 66);
        // heads and lamps behind the glass
        return y < 1.3f && q > .6f ? v3(.72f, .30f, .18f)
                                   : mix(v3(1, .66f, .26f), v3(1, .88f, .50f), q);
      }
      if (a < .035f || a > .965f)
        return coat(f, s, v3(.40f, .10f, .16f)); // doors
    }
  }
  V c = y > .92f && y < 2.05f   ? v3(.98f, .86f, .66f)
        : y > .84f && y < 2.13f ? v3(.94f, .68f, .26f)
                                : v3(.62f, .13f, .20f);
  return coat(f, s, c);
}
