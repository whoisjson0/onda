// minster.c: the cathedral, built as one would build it, along x: tower 60, nave 68 to 110,
// transept to 122, choir to 146, round it an ambulatory with chapels to 164. Middle line z = -120.
// 19.1 the plan · 19.3 pillars in pairs · 20.2 walls · 22.1 rafters and roof, east to west ·
// 22.3 buttresses, left and right
// 23.1 to 23.3 the tower, scaffolding ahead · 23.4 the ribs of the spire draw together · 24.1 the
// tip · 24.3 the cage goes
#include "minster.h"
#include "lodge.h"

// ---- measures -----------------------------------------------------------------------------------
#define MID -120.f
#define NAVE_E 110.f
#define CHOIR_W 122.f
#define CHOIR_E 146.f
#define HALF 6.5f     // half width of nave and choir
#define AISLE 13.5f   // half width with the aisles
#define ARM 22.f      // reach of the transept
#define NAVE_EAVE 23.f
#define NAVE_RIDGE 37.f
#define CHOIR_EAVE 26.f
#define CHOIR_RIDGE 44.f
#define LOW 10.5f     // eaves of the aisles
#define SQUARE 38.f   // the tower: top of its square part
#define OCTAGON 64.f  // top of the octagon, foot of the spire
#define SPIRE_R 6.1f
// ---- its beats: first steps seen from the west before the rock hides them, T 47 to 51.5 ---------
#define PLAN 45.f         // 19.1
#define PILLARS 46.25f    // 19.3, a pair every half beat
#define WALLS 48.125f     // 20.2
#define SINKS 115.f       // from here to 117 it goes down under snow and ice

// ---- paints -------------------------------------------------------------------------------------
static V flood(const Spot *s, V c, V out, float reach) { // lamps at its foot, 34.1 to 42.1
  float k = now.lamps * floodlit() * smooth(80, 84, now.T) *
            (.25f + .75f * smooth(reach, 0, s->p.y)) * (1 - smooth(.3f, .8f, s->n.y));
  k *= .75f + .5f * noise(s->p.x / 9 + 100, s->p.z / 9, 811) + .3f * s->jn;
  float hot = smooth(.55f, 1.1f, k); // almost white at the lamps, amber above
  return add(out, mul(mulv(c, mix(v3(1.f, .56f, .20f), v3(1.f, .80f, .48f), hot)), 1.25f * k));
}
static V ivy(const Spot *s, V c, float high) { // climbs from the ground after 44.1
  if (now.moss < .02f || s->n.y > .5f)
    return c;
  float a = noise((s->p.x + s->p.z) / 6 + 80, s->p.y / 11, 812) + .25f * s->jn, up = s->p.y / high;
  return a + .55f * (1 - up) > 1.28f - .62f * now.moss
             ? (s->jn > 0 ? v3(.42f, .64f, .28f) : v3(.26f, .48f, .26f))
             : c;
}
V minster_paint_stone(const Frame *f, Spot *s) {
  float row = floorf(s->p.y / 1.3f);
  V c = mul(v3(.97f, .92f, .78f),
      .95f + .10f * rnd(floori((s->p.x + s->p.z) / 2.7f + .5f * row), (int)row, 801) +
          .08f * s->jn);
  // in the shade it is not one colour: warmer below, where the ground throws light, cooler above
  if (s->tone == 2)
    c = mulv(c, mix(v3(1.02f, 1.03f, .94f), v3(.92f, 1.04f, 1.10f), smooth(0, 60, s->p.y)));
  c = ivy(s, c, 48);
  V out = stone_shade(s, coat(f, s, c));
  // against the low sun its edges burn
  if (s->tone && f->sun.y > 0 && f->sun.y < .5f && now.T < 80) {
    V to = norm(sub(f->cam.o, s->p));
    float edge = 1 - fabsf(dot(to, s->n)), behind = -dot(to, f->sun);
    if (edge * smooth(.55f, .95f, behind) > .86f + .1f * s->jn)
      out = mulv(v3(1, .86f, .62f), f->lit[0]);
  }
  return flood(s, c, out, 100);
}
V minster_paint_roof(const Frame *f, Spot *s) {
  float row = floorf(s->p.y / 1.1f);
  V c = mul(v3(.35f, .48f, .60f),
      .94f + .16f * rnd(floori((s->p.x + s->p.z) / 3 + .4f * row), (int)row, 802) + .16f * s->jn);
  if (s->jn > .38f)
    c = v3(.44f, .60f, .62f); // copper green here and there
  // one sunny piece between the shadows of the towers would look like a hole in the evening
  Spot q = *s;
  if (q.tone == 0 && now.T > 50 && now.T < 80)
    q.tone = 2, c = mul(c, 1.22f);
  return coat(f, &q, c);
}
V minster_paint_glass(const Frame *f, Spot *s) {
  float k = rnd(floori((s->p.x + s->p.z) / .9f), floori(s->p.y / 1.4f), 803);
  if (now.T > 80 && now.lamps > .3f && floodlit()) { // somebody has lit the nave
    s->glow = 1;
    return k > .82f    ? v3(1, .50f, .30f)
           : k > .70f  ? v3(.60f, .72f, 1)
           : s->jn > 0 ? v3(1, .82f, .44f)
                       : v3(1, .66f, .32f);
  }
  return coat(f, s,
      k > .84f   ? v3(.62f, .34f, .52f)
      : k > .62f ? v3(.26f, .40f, .66f)
                 : v3(.17f, .20f, .44f));
}
V minster_paint_pole(const Frame *f, Spot *s) {
  return coat(f, s, mul(s->id ? v3(.86f, .64f, .40f) : v3(.60f, .40f, .26f), 1 + .2f * s->jn));
}
V minster_paint_gold(const Frame *f, Spot *s) {
  return coat(f, s, v3(1, .80f, .34f));
}

// ---- the mason's hands: everything goes through put(), which cuts off what is not built yet -----
static const Part wall = {MINSTER_STONE, GRAIN_Y, 0, 0}, fine = {MINSTER_FINE, GRAIN_Y, 0, 0},
                  lead = {MINSTER_ROOF, GRAIN_Y, 0, 0}, glass = {MINSTER_GLASS, GRAIN_Y, 0, 0},
                  pole = {MINSTER_POLE, GRAIN_Y, 0, 0}, plank = {MINSTER_POLE, GRAIN_X, 1, 0},
                  gold = {MINSTER_GOLD, 0, 0, 0};
// a shaft, four gablets, a steep cap, a knob
static void pinnacle(Frame *f, V o, float w, float h, float turn) {
  float s = .42f * h;
  if (h < .1f)
    return;
  stand(f, o, w, s, w, turn, fine);
  V x = aside(turn), z = ahead(turn), up = v3(0, 1, 0);
  for (int i = 0; i < 4; i++) {
    V n = i == 0   ? x
          : i == 1 ? z
          : i == 2 ? mul(x, -1)
                   : mul(z, -1),
      side = v3(-n.z, 0, n.x), m = add(o, add(mul(n, w * 1.12f), mul(up, s * .92f)));
    put(f, mad(m, side, w * 1.05f), mad(m, side, -w * 1.05f), mad(m, up, w * 2.6f), n, fine);
  }
  spike(f, mad(o, up, s), w * 1.3f, h - s, 4, .7854f - turn, fine);
  knob(f, mad(o, up, h * .985f), w * .42f, fine);
}

// A flat strip in the plane of u and up, from (x0, y0) to (x1, y1), w: half its width
static void strip(Frame *f, V o, V u, float x0, float y0, float x1, float y1, float w, V n) {
  float dx = x1 - x0, dy = y1 - y0, l = sqrtf(dx * dx + dy * dy) + 1e-6f, px = -dy / l * w,
        py = dx / l * w;
  V a = add(mad(o, u, x0 + px), v3(0, y0 + py, 0)), b = add(mad(o, u, x0 - px), v3(0, y0 - py, 0)),
    c = add(mad(o, u, x1 - px), v3(0, y1 - py, 0)), d = add(mad(o, u, x1 + px), v3(0, y1 + py, 0));
  put4(f, a, b, c, d, n, fine);
}
static void ring(Frame *f, V o, V u, V n, float x, float y, float r, float w, int parts) {
  for (int i = 0; i < parts; i++) {
    float a = i * 6.28319f / parts, b = (i + 1) * 6.28319f / parts;
    strip(f, o, u, x + r * cosf(a), y + r * sinf(a), x + r * cosf(b), y + r * sinf(b), w, n);
  }
}
static V on(V o, V u, float x, float y) { return add(mad(o, u, x), v3(0, y, 0)); }

// A wall of half width W and height H with one pointed opening: half width w, sill, height where
// the arch begins, its top. o: middle of its foot, u to the right, n outwards. lights: tracery with
// so many lights, 0 none; glazed: not a hole
static void opening(Frame *f, V o, V u, V n, float W, float H, float w, float sill, float start,
    float top, float deep, int lights, int glazed, Part p) {
  enum { ARC = 4 };
  float X[ARC + 1], Y[ARC + 1];
  for (int i = 0; i <= ARC; i++) {
    float a = i * 1.0472f / ARC;
    X[i] = w * (2 * cosf(a) - 1);
    Y[i] = start + (top - start) * sinf(a) / .866025f;
  }
  X[ARC] = 0;
  if (W > w + .01f) {
    put4(f, on(o, u, -W, 0), on(o, u, -w, 0), on(o, u, -w, H), on(o, u, -W, H), n, p);
    put4(f, on(o, u, w, 0), on(o, u, W, 0), on(o, u, W, H), on(o, u, w, H), n, p);
  }
  if (sill > .01f)
    put4(f, on(o, u, -w, 0), on(o, u, w, 0), on(o, u, w, sill), on(o, u, -w, sill), n, p);
  V in = mul(n, -deep), mid = on(o, u, 0, (sill + top) / 2);
  put4(f, on(o, u, -w, sill), on(o, u, w, sill), add(on(o, u, w, sill), in),
      add(on(o, u, -w, sill), in), v3(0, 1, 0), p);
  for (int s = -1; s <= 1; s += 2) {
    V a = on(o, u, s * w, sill), b = on(o, u, s * w, start);
    put4(f, a, b, add(b, in), add(a, in), mul(u, -s), p);
    for (int i = 0; i < ARC; i++) {
      V c = on(o, u, s * X[i], Y[i]), d = on(o, u, s * X[i + 1], Y[i + 1]);
      put4(f, c, d, on(o, u, s * X[i + 1], H), on(o, u, s * X[i], H), n, p);
      put4(f, c, d, add(d, in), add(c, in), mul(facing(c, d, add(d, in), mid), -1), p);
    }
  }
  if (glazed) {
    V g = mad(o, n, -.72f * deep);
    put4(f, on(g, u, -w, sill), on(g, u, w, sill), on(g, u, w, start), on(g, u, -w, start), n,
        glass);
    for (int i = 0; i < ARC; i++)
      put4(f, on(g, u, -X[i], Y[i]), on(g, u, X[i], Y[i]), on(g, u, X[i + 1], Y[i + 1]),
          on(g, u, -X[i + 1], Y[i + 1]), n, glass);
  }
  if (!lights)
    return;
  V lace = mad(o, n, -.6f * deep);
  float step = 2 * w / lights, bar = fmaxf(.09f, .055f * w), foot = start - .1f * (top - start);
  for (int i = 1; i < lights; i++)
    strip(f, lace, u, -w + i * step, sill, -w + i * step, foot, bar, n);
  for (int i = 0; i < lights; i++) { // every light has its small arch, a ring stands over them
    float m = -w + (i + .5f) * step;
    strip(f, lace, u, m - step / 2, foot, m, foot + step * .8f, bar, n);
    strip(f, lace, u, m + step / 2, foot, m, foot + step * .8f, bar, n);
  }
  ring(f, lace, u, n, 0, start + .42f * (top - start), .40f * w, bar, 8);
}

static void balustrade(Frame *f, V a, V b, V n) { // a at the foot, on the edge of the wall
  V d = sub(b, a);
  float l = len(d);
  V u = mul(d, 1 / l);
  int posts = (int)(l / .95f);
  strip(f, a, u, 0, 1.35f, l, 1.35f, .16f, n);
  strip(f, a, u, 0, .12f, l, .12f, .14f, n);
  for (int i = 0; i <= posts; i++)
    strip(f, a, u, l * i / posts, .1f, l * i / posts, 1.3f, .11f, n);
}
// a string course: a thin lit line along a wall
static void ledge(Frame *f, V a, V b, V n, float h) {
  V o = mul(n, .32f), up = v3(0, h, 0);
  put4(f, add(a, o), add(b, o), add(add(b, o), up), add(add(a, o), up), n, fine);
  put4(f, add(a, up), add(b, up), add(add(b, o), up), add(add(a, o), up), v3(0, 1, 0), fine);
}

// ---- when what stands ---------------------------------------------------------------------------
// height of the masonry at x: the plan, then course by course from the east
static float built(float born, float takes, float low, float high, float x) {
  float k = clamp((now.T - born - .006f * (164 - x)) / takes, 0, 1);
  return k >= 1 ? 1e9f : fmaxf(k > 0 ? low + courses(high - low, 1.2f, k) : 0, 1.15f);
}
static void all(void) { cut = 1e9f, sweep = -1e9f; }
static float plan_sweep(void) {
  return now.T > PLAN + 1.1f ? -1e9f : lerp(166, 50, ease(PLAN - .15f, PLAN + 1.1f));
}

typedef struct { float x0, x1, eave, ridge; } Bay;
static const Bay bays[10] = {{68, 75, NAVE_EAVE, NAVE_RIDGE}, {75, 82, NAVE_EAVE, NAVE_RIDGE},
    {82, 89, NAVE_EAVE, NAVE_RIDGE}, {89, 96, NAVE_EAVE, NAVE_RIDGE},
    {96, 103, NAVE_EAVE, NAVE_RIDGE}, {103, 110, NAVE_EAVE, NAVE_RIDGE},
    {122, 128, CHOIR_EAVE, CHOIR_RIDGE}, {128, 134, CHOIR_EAVE, CHOIR_RIDGE},
    {134, 140, CHOIR_EAVE, CHOIR_RIDGE}, {140, 146, CHOIR_EAVE, CHOIR_RIDGE}};

// ---- nave and choir -----------------------------------------------------------------------------
static void long_walls(Frame *f) {
  const V x = v3(1, 0, 0);
  for (int i = 0; i < 10; i++) {
    const Bay *b = &bays[i];
    float m = (b->x0 + b->x1) / 2, W = (b->x1 - b->x0) / 2, low = i > 5 ? LOW + 1.5f : LOW;
    int choir = i > 5;
    float outer = built(WALLS, 1.2f, 1.1f, low, m),
          inner = built(WALLS + 1.25f, 1.4f, LOW, b->eave, m);
    for (int s = -1; s <= 1; s += 2) {
      V n = v3(0, 0, s);
      sweep = plan_sweep();
      cut = outer;
      opening(f, v3(m, 0, MID + s * AISLE), x, n, W, low, choir ? 1.75f : 1.9f, 2.4f, low - 3.6f,
          low - .8f, .9f, 3, 1, wall);
      ledge(f, v3(b->x0, 1.4f, MID + s * AISLE), v3(b->x1, 1.4f, MID + s * AISLE), n, .35f);
      if (outer > 100)
        balustrade(
            f, v3(b->x0, low, MID + s * (AISLE + .1f)), v3(b->x1, low, MID + s * (AISLE + .1f)), n);
      cut = inner; // clerestory; below it the arcade is open inside, but nobody sees it
      V o = v3(m, 0, MID + s * HALF);
      if (inner < 2)
        stand(f, o, W, 1.2f, .5f, 0, wall);
      else {
        float h = b->eave - LOW;
        opening(f, add(o, v3(0, LOW, 0)), x, n, W, h, choir ? 1.9f : 1.8f, 4.6f, h - 4.2f, h - 1.f,
            .8f, choir ? 3 : 2, 1, wall);
        ledge(f, v3(b->x0, b->eave - .5f, o.z), v3(b->x1, b->eave - .5f, o.z), n, .5f);
        if (inner > 100)
          balustrade(f, v3(b->x0, b->eave, o.z + .5f * s), v3(b->x1, b->eave, o.z + .5f * s), n);
      }
      all();
      float lean = rise(at(21, 4) + .008f * (164 - m), .3f); // the slanting roof over the aisle
      if (lean > 0)
        out4(f, v3(b->x0, low + .2f, MID + s * (AISLE - .3f)),
            v3(b->x1, low + .2f, MID + s * (AISLE - .3f)), v3(b->x1, low + .2f + 4 * lean, o.z),
            v3(b->x0, low + .2f + 4 * lean, o.z), v3(m, 0, MID), lead);
    }
  }
  all();
}

// the roof falls in
static int hole(float x) { return now.T > 107.5f + 2 * rnd((int)x, 3, 820) && x > 84 && x < 97; }
static void roofs(Frame *f) {
  // the rafters run ahead, the lead follows them, from east to west
  float beams = lerp(170, 60, ease(at(22, 1) - .2f, at(22, 2) + .3f)),
        cover = lerp(170, 60, ease(at(22, 2), at(22, 4)));
  if (now.T < at(22, 1) - .2f)
    return;
  int open = now.T < at(23, 1) || now.T > 107.4f;
  for (int i = 0; i < 10; i++) {
    const Bay *b = &bays[i];
    float w = HALF + .5f, m = (b->x0 + b->x1) / 2;
    if (open && (now.T < 100 || hole(m)))
      for (int q = 0; q < 4; q++) {
        float x = lerp(b->x0, b->x1, (q + .5f) / 4), y = lerp(b->eave, b->ridge, .45f);
        if (x < beams || (now.T > 100 && rnd(i, q, 821) > .6f))
          continue;
        for (int s = -1; s <= 1; s += 2) {
          rod(f, v3(x, b->eave, MID + s * (w - .3f)), v3(x, b->ridge - .4f, MID), .17f, plank);
          rod(f, v3(x, y, MID), v3(x, y, MID + s * w * .55f), .13f, plank);
        }
      }
    if (hole(m))
      continue;
    sweep = cover;
    for (int s = -1; s <= 1; s += 2) {
      out4(f, v3(b->x0, b->eave + .1f, MID + s * w), v3(b->x1, b->eave + .1f, MID + s * w),
          v3(b->x1, b->ridge, MID), v3(b->x0, b->ridge, MID), v3(m, b->eave, MID), lead);
      if (i % 2) { // a small dormer
        V o = v3(m, lerp(b->eave, b->ridge, .3f), MID + s * w * .74f);
        V a = add(o, v3(-.7f, 0, 0)), c = add(o, v3(.7f, 0, 0)), t = add(o, v3(0, 2.2f, 0)),
          back = v3(m, o.y + 2.2f, MID + s * w * .5f);
        put(f, a, c, t, v3(0, 0, s), glass);
        out3(f, a, t, back, o, lead);
        out3(f, c, t, back, o, lead);
      }
    }
    // the crest
    strip(f, v3(0, 0, MID), v3(1, 0, 0), b->x0, b->ridge + .25f, b->x1, b->ridge + .25f, .3f,
        v3(0, 0, 1));
    for (int q = 0; q < 6; q++)
      strip(f, v3(lerp(b->x0, b->x1, (q + .5f) / 6), 0, MID), v3(1, 0, 0), 0, b->ridge + .5f, 0,
          b->ridge + 1.2f, .12f, v3(0, 0, 1));
    all();
  }
  sweep = cover; // where the choir's higher roof ends over the crossing: a stone gable
  put(f, v3(CHOIR_W, CHOIR_EAVE, MID - HALF - .5f), v3(CHOIR_W, CHOIR_EAVE, MID + HALF + .5f),
      v3(CHOIR_W, CHOIR_RIDGE, MID), v3(-1, 0, 0), wall);
  for (int s = -1; s <= 1; s += 2) // roof of the crossing
    out4(f, v3(NAVE_E, NAVE_EAVE, MID + s * 7), v3(CHOIR_W, NAVE_EAVE, MID + s * 7),
        v3(CHOIR_W, NAVE_RIDGE, MID), v3(NAVE_E, NAVE_RIDGE, MID), v3(116, NAVE_EAVE, MID), lead);
  all();
}

// ---- the round end: apse, ambulatory, chapels ---------------------------------------------------
static V round_at(float r, float a, float y) {
  return v3(CHOIR_E + r * cosf(a), y, MID + r * sinf(a));
}
static void apse(Frame *f) {
  const float low = LOW + 1.5f;
  float outer = built(WALLS - .3f, 1.2f, 1.1f, low, 164),
        inner = built(WALLS + .95f, 1.4f, LOW, CHOIR_EAVE, 164),
        roof = ease(at(22, 1) + .2f, at(22, 2) + .2f);
  for (int i = 0; i < 6; i++) { // the high wall in six sides
    float a = -1.5708f + i * .5236f, b = a + .5236f, m = (a + b) / 2, h = CHOIR_EAVE - LOW;
    V n = v3(cosf(m), 0, sinf(m)), A = round_at(HALF, a, LOW), B = round_at(HALF, b, LOW);
    sweep = plan_sweep();
    cut = inner;
    if (inner > 2) {
      opening(f, mul(add(A, B), .5f), norm(sub(B, A)), n, len(sub(B, A)) / 2, h, 1.15f, 4.6f,
          h - 3.4f, h - 1, .7f, 2, 1, wall);
      ledge(f, round_at(HALF, a, CHOIR_EAVE - .5f), round_at(HALF, b, CHOIR_EAVE - .5f), n, .5f);
    }
    if (inner > 100)
      balustrade(f, round_at(HALF + .5f, a, CHOIR_EAVE), round_at(HALF + .5f, b, CHOIR_EAVE), n);
    all();
    if (roof > 0) {
      V top = v3(CHOIR_E - 2, lerp(CHOIR_EAVE + .2f, CHOIR_RIDGE, roof), MID),
        in = v3(CHOIR_E - 3, CHOIR_EAVE, MID);
      out3(f, round_at(HALF + .5f, a, CHOIR_EAVE + .1f), round_at(HALF + .5f, b, CHOIR_EAVE + .1f),
          top, in, lead);
    }
  }
  if (roof >= 1) { // a gilded cross at the end of the ridge
    rod(f, v3(CHOIR_E - 2, CHOIR_RIDGE, MID), v3(CHOIR_E - 2, CHOIR_RIDGE + 4.4f, MID), .14f, gold);
    rod(f, v3(CHOIR_E - 2, CHOIR_RIDGE + 3, MID - 1.1f),
        v3(CHOIR_E - 2, CHOIR_RIDGE + 3, MID + 1.1f), .14f, gold);
  }
  for (int i = 0; i < 5; i++) { // five chapels, each three sides under a roof of its own
    float m = -1.2566f + i * .62832f, half = .30f, r0 = AISLE - .2f, r1 = AISLE + 4.2f,
          eave = low - 1.5f;
    float a[4] = {m - half, m - .165f, m + .165f, m + half}, r[4] = {r0, r1, r1, r0};
    float k = rise(at(21, 4) - .1f + .07f * i, .35f);
    V top = round_at(AISLE - .6f, m, lerp(eave + .1f, low + 4.4f, k)), in = round_at(AISLE, m, 5);
    for (int q = 0; q < 3; q++) {
      V A = round_at(r[q], a[q], 0), B = round_at(r[q + 1], a[q + 1], 0), d = sub(B, A),
        c = mul(add(A, B), .5f), n = facing(A, B, add(A, v3(0, 5, 0)), v3(in.x, 0, in.z));
      cut = outer, sweep = plan_sweep();
      opening(f, c, norm(d), n, len(d) / 2, eave, q == 1 ? 1.35f : .95f, 2.4f, low - 5, low - 2.4f,
          .6f, 2, 1, wall);
      A.y = B.y = eave;
      if (outer > 100) {
        balustrade(f, A, B, n);
        stand(f, round_at(r[q] + .4f, a[q], 0), .55f, low - .5f, .55f, 0, wall);
        if (q)
          pinnacle(f, round_at(r[q] + .4f, a[q], low - .5f), .45f, 5.5f, m);
      }
      all();
      if (k > 0)
        out3(f, A, B, top, in, lead);
    }
  }
  float k = rise(at(21, 4), .4f);
  for (int i = 0; i < 10; i++) { // the ambulatory and its roof
    float a = -1.5708f + i * .31416f, b = a + .31416f;
    cut = outer, sweep = plan_sweep();
    out4(f, round_at(AISLE, a, 0), round_at(AISLE, b, 0), round_at(AISLE, b, low),
        round_at(AISLE, a, low), v3(CHOIR_E, 0, MID), wall);
    all();
    if (k > 0)
      out4(f, round_at(AISLE, a, low), round_at(AISLE, b, low), round_at(HALF, b, low + 4 * k),
          round_at(HALF, a, low + 4 * k), v3(CHOIR_E, 0, MID), lead);
  }
}

// ---- buttresses: a pier with a pinnacle, and one or two thin arches over to the high wall -------
static float hollow(float u) {
  return .55f + 2.9f * (1 - sqrtf(clamp(1 - u * u, 0, 1))) + 1.6f * (1 - u) * (1 - u);
}
static void flyer(Frame *f, V from, V to, float thick, float k) { // straight above, hollow below
  V d = sub(to, from), flat = norm(v3(d.x, 0, d.z)), out = v3(-flat.z, 0, flat.x),
    side = mul(out, thick), up = v3(0, 1, 0);
  enum { N = 6 };
  for (int i = 0; i < N; i++) {
    float u = (float)i / N, v = fminf((i + 1.f) / N, k);
    if (u >= k)
      break;
    V a = mad(from, d, u), b = mad(from, d, v), c = mad(b, up, -hollow(v)),
      e = mad(a, up, -hollow(u));
    put4(f, add(a, side), add(b, side), add(c, side), add(e, side), out, fine);
    put4(f, sub(a, side), sub(b, side), sub(c, side), sub(e, side), mul(out, -1), fine);
    put4(f, add(a, side), add(b, side), sub(b, side), sub(a, side),
        norm(mad(up, d, -d.y / dot(d, d))), fine);
    put4(f, add(e, side), add(c, side), sub(c, side), sub(e, side), v3(0, -1, 0), fine);
  }
}
static void buttress(Frame *f, V foot, V in, float r_wall, float high, float to_wall, int arches,
    float born, int id) {
  // foot: where the pier stands; in: direction to the high wall, r_wall metres away; to_wall:
  // height where the arch meets it
  if (now.T < WALLS + .6f)
    return;
  float pier = courses(high, 1.4f, clamp((now.T - WALLS - .6f - .02f * (id & 15)) / 1.8f, 0, 1)),
        turn = atan2f(in.x, in.z);
  float a = fminf(pier, high * .52f), b = pier - a;
  stand(f, mad(foot, in, -.2f), .62f, a, 1.75f, turn, wall);
  if (b > 0)
    stand(f, add(mad(foot, in, .35f), v3(0, a, 0)), .55f, b, 1.15f, turn, wall);
  float k = rise(born, .3f);
  if (k <= 0)
    return;
  pinnacle(f, add(mad(foot, in, .35f), v3(0, high, 0)), .72f,
      (arches > 1 ? 11 : 8) * k * (.94f + .12f * rnd(id, 1, 822)), turn);
  pinnacle(f, add(mad(foot, in, -1.5f), v3(0, high * .52f, 0)), .42f, 5 * k, turn);
  float over = clamp((now.T - born - .1f) / .3f, 0, 1);
  if (over > 0)
    for (int q = 0; q < arches; q++)
      flyer(f, add(mad(foot, in, 1.2f), v3(0, high - 1.2f - 4.6f * q, 0)),
          add(mad(foot, in, r_wall), v3(0, to_wall - 5.2f * q, 0)), .34f, over);
}
static void buttresses(Frame *f) {
  int n = 0;
  for (int i = 0; i < 5; i++) { // round the choir's end first
    float a = -1.0472f + i * .5236f;
    buttress(f, round_at(AISLE + 3, a, 0), v3(-cosf(a), 0, -sinf(a)), AISLE + 3 - HALF, 20,
        CHOIR_EAVE - 2, 2, at(22, 3) + .055f * n++, 40 + i);
  }
  static const float xs[9] = {146, 140, 134, 128, 103, 96, 89, 82, 75};
  for (int i = 0; i < 9; i++)
    for (int s = 1; s >= -1; s -= 2) {
      int choir = i < 4;
      float r = AISLE + 1.6f;
      buttress(f, v3(xs[i], 0, MID + s * r), v3(0, 0, -s), r - HALF, choir ? 20 : 16.5f,
          choir ? CHOIR_EAVE - 2 : NAVE_EAVE - 2, choir ? 2 : 1, at(22, 3) + .055f * n++,
          i * 2 + (s > 0));
    }
}

// ---- transept -----------------------------------------------------------------------------------
// the front of an arm: portal, a rose, a gable with three lancets
static void gable_end(Frame *f, int s) {
  const V u = v3(1, 0, 0), n = v3(0, 0, s), in = v3(0, 0, -s * .9f);
  const float y = 16.6f, r = 4.1f;
  V o = v3(116, 0, MID + s * ARM), lace = add(o, mul(in, .5f)),
    c = add(on(o, u, 0, y), mul(in, .7f));
  opening(f, o, u, n, 6, 10, 2, .3f, 4.4f, 7.6f, 1.3f, 2, 1, wall);
  ledge(f, on(o, u, -6, 9.6f), on(o, u, 6, 9.6f), n, .5f);
  for (int i = 0; i < 16; i++) { // wall round the rose, the rose itself
    float a = i * .3927f, b = a + .3927f, ca = cosf(a), sa = sinf(a), cb = cosf(b), sb = sinf(b);
    float ka = fminf(6 / fmaxf(fabsf(ca), 1e-4f), 6.6f / fmaxf(fabsf(sa), 1e-4f)),
          kb = fminf(6 / fmaxf(fabsf(cb), 1e-4f), 6.6f / fmaxf(fabsf(sb), 1e-4f));
    V A = on(o, u, r * ca, y + r * sa), B = on(o, u, r * cb, y + r * sb);
    put4(f, A, B, on(o, u, kb * cb, y + kb * sb), on(o, u, ka * ca, y + ka * sa), n, wall);
    put4(f, A, B, add(B, in), add(A, in), v3(-ca, -sa, 0), wall);
    put(f, add(A, mul(in, .7f)), add(B, mul(in, .7f)), c, n, glass);
    strip(f, lace, u, 1.1f * ca, y + 1.1f * sa, (r - .9f) * ca, y + (r - .9f) * sa, .13f, n);
    if (i % 2 == 0)
      ring(f, lace, u, n, (r - .95f) * cb, y + (r - .95f) * sb, .62f, .11f, 6);
  }
  ring(f, lace, u, n, 0, y, 1.05f, .15f, 10);
  ring(f, add(o, v3(0, 0, s * .1f)), u, n, 0, y, r + .15f, .2f, 16);
  float k = rise(at(22, 1) - .1f, .4f);
  if (k <= 0 || cut < 100)
    return;
  float h = (NAVE_RIDGE + 1.5f - NAVE_EAVE) * k;
  V g = add(o, v3(0, 0, .3f * s)), l = add(o, v3(0, 0, .42f * s));
  put(f, on(g, u, -6.6f, NAVE_EAVE), on(g, u, 6.6f, NAVE_EAVE), on(g, u, 0, NAVE_EAVE + h), n,
      wall);
  for (int q = -1; q <= 1; q++) {
    float hh = (q ? 3.2f : 5) * k, x = q * 1.7f, y0 = NAVE_EAVE + 1.6f;
    put4(f, on(l, u, x - .5f, y0), on(l, u, x + .5f, y0), on(l, u, x + .5f, y0 + hh * .75f),
        on(l, u, x - .5f, y0 + hh * .75f), n, glass);
    put(f, on(l, u, x - .5f, y0 + hh * .75f), on(l, u, x + .5f, y0 + hh * .75f),
        on(l, u, x, y0 + hh), n, glass);
  }
  for (int q = 0; q < 7; q++) // crockets up the gable
    for (int e = -1; e <= 1; e += 2)
      knob(f, on(g, u, e * lerp(6.2f, .5f, q / 6.5f), NAVE_EAVE + h * q / 6.5f + .5f), .34f, fine);
  knob(f, on(g, u, 0, NAVE_EAVE + h + .8f), .6f, fine);
}
static void transept(Frame *f) {
  for (int s = -1; s <= 1; s += 2) {
    sweep = plan_sweep();
    cut = built(WALLS + .6f, 2.f, 1.1f, NAVE_EAVE, 116);
    gable_end(f, s);
    for (int e = -1; e <= 1; e += 2) {
      V n = v3(e, 0, 0), u = v3(0, 0, 1);
      float reach = ARM - AISLE, m = MID + s * (AISLE + reach / 2), x = 116 + e * 6;
      opening(f, v3(x, 0, m), u, n, reach / 2, NAVE_EAVE, 1.9f, 4, NAVE_EAVE - 5, NAVE_EAVE - 1.6f,
          .9f, 3, 1, wall);
      put4(f, v3(x, LOW, MID + s * HALF), v3(x, LOW, MID + s * AISLE),
          v3(x, NAVE_EAVE, MID + s * AISLE), v3(x, NAVE_EAVE, MID + s * HALF), n, wall);
      stand(f, v3(116 + e * 6.3f, 0, MID + s * ARM), 1.25f, NAVE_EAVE + 2, 1.25f, 0, wall);
      if (cut > 100) {
        balustrade(f, v3(116 + e * 6.4f, NAVE_EAVE, MID + s * HALF),
            v3(116 + e * 6.4f, NAVE_EAVE, MID + s * (ARM - 1)), n);
        pinnacle(f, v3(116 + e * 6.3f, NAVE_EAVE + 2, MID + s * ARM), .95f,
            11 * rise(at(22, 2) + .1f * (e > 0), .35f), 0);
      }
    }
    all();
    float k = ease(at(22, 2) + .2f, at(22, 3) + .2f);
    if (k > 0)
      for (int e = -1; e <= 1; e += 2)
        out4(f, v3(116 + e * 6.5f, NAVE_EAVE + .1f, MID + s * 4),
            v3(116 + e * 6.5f, NAVE_EAVE + .1f, MID + s * lerp(4, ARM, k)),
            v3(116, NAVE_RIDGE, MID + s * lerp(4, ARM, k)), v3(116, NAVE_RIDGE, MID),
            v3(116, NAVE_EAVE, MID + s * 10), lead);
  }
}

// ---- lace towers: an open octagon and an open spire, large and small ----------------------------
static void octagon(Frame *f, V o, float r, float h, float w, float sill, float deep) {
  float half = r * .41421f; // r: from the middle to a side
  for (int i = 0; i < 8; i++) {
    float a = i * .785398f;
    V n = v3(cosf(a), 0, sinf(a)), u = v3(-n.z, 0, n.x), m = mad(o, n, r);
    opening(f, m, u, n, half, h, w, sill, h * .74f, h * .90f, deep, r > 4 ? 2 : 0, 0, wall);
    V edge = add(o, mul(add(mul(n, r), mul(u, half)), 1.03f));
    rod(f, edge, add(edge, v3(0, h, 0)), .07f * r, fine);
    V g = add(mad(m, n, .15f), v3(0, h * .84f, 0)); // a gablet over the opening
    strip(f, g, u, -half * .9f, 0, 0, half * 1.9f, .05f * r, n);
    strip(f, g, u, half * .9f, 0, 0, half * 1.9f, .05f * r, n);
  }
}
// lean: 1 when the ribs meet, less while they are still open
typedef struct { V o; float r, h, lean; } Cone;
static V rib(const Cone *c, float i, float u) {
  float a = (i + .5f) * .785398f, r = c->r * (1 - u * c->lean);
  return add(c->o, v3(r * cosf(a), c->h * u, r * sinf(a)));
}
// ribs, lace: how far up they stand, 0..1
static void lace_spire(
    Frame *f, V o, float r, float h, float ribs, float lace, float lean, int levels) {
  Cone c = {o, r, h, lean};
  for (int i = 0; i < 8; i++) {
    float a = (i + .5f) * .785398f;
    for (int q = 0; q < 3; q++) {
      float u = q / 3.f, v = fminf((q + 1) / 3.f, ribs);
      if (v > u)
        rod(f, rib(&c, i, u), rib(&c, i, v), r * lerp(.065f, .042f, u), fine);
    }
    int teeth = levels + levels / 2;
    for (int q = 1; q < teeth; q++) {
      float u = (float)q / teeth;
      if (u < ribs)
        { // a crocket: a leaf that bends outwards and up
        V p = rib(&c, i, u), d = v3(cosf(a), 0, sinf(a)),
          e = mad(add(p, v3(0, .06f * r, 0)), d, r * lerp(.17f, .12f, u));
        rod(f, p, e, r * lerp(.045f, .03f, u), fine);
        knob(f, add(e, v3(0, .03f * r, 0)), r * lerp(.085f, .06f, u), fine);
      }
    }
    a = (i + 1) * .785398f;
    V n = norm(v3(cosf(a), r / h, sinf(a)));
    // between two ribs: bars, and in every field a ring or a cross
    for (int q = 0; q < levels; q++) {
      float u = powf((float)q / levels, .92f), v = powf((q + 1.f) / levels, .92f);
      if (v > lace || v > .97f)
        break;
      V A = rib(&c, i, u), B = rib(&c, i + 1, u), C = rib(&c, i + 1, v), D = rib(&c, i, v),
        m = mul(add(add(A, B), add(C, D)), .25f);
      float w = r * lerp(.026f, .019f, u), wide = len(sub(B, A)) / 2, high = len(sub(D, A)) / 2;
      rod(f, D, C, w, fine);
      if (wide < .11f * r)
        continue;
      V side = norm(sub(B, A)), up = norm(cross(n, side));
      if (up.y < 0)
        up = mul(up, -1);
      float R = fminf(wide * .74f, high * .60f);
      for (int k = 0; k < 8; k++) {
        float p0 = k * .7854f, p1 = p0 + .7854f;
        V a0 = add(mul(side, cosf(p0)), mul(up, sinf(p0))),
          a1 = add(mul(side, cosf(p1)), mul(up, sinf(p1)));
        put4(
            f, mad(m, a0, R + w), mad(m, a1, R + w), mad(m, a1, R - w), mad(m, a0, R - w), n, fine);
      }
      if (q % 2 == 0 && levels < 8) {
        rod(f, mad(m, up, -R), mad(m, up, R), w * .7f, fine);
        rod(f, mad(m, side, -R), mad(m, side, R), w * .7f, fine);
      }
    }
  }
}

static V way(int e) {
  return e == 0 ? v3(1, 0, 0) : e == 1 ? v3(0, 0, 1) : e == 2 ? v3(-1, 0, 0) : v3(0, 0, -1);
}

// two slender ones in the corners between transept and choir, a turret on the crossing
static void small_towers(Frame *f) {
  for (int s = -1; s <= 1; s += 2) {
    V o = v3(125.2f, 0, MID + s * 9.8f);
    float k = clamp((now.T - at(21, 1) - (s > 0 ? .15f : 0)) / 1.8f, 0, 1),
          born = at(22, 4) + (s > 0 ? .3125f : 0);
    if (k <= 0)
      continue;
    cut = k < 1 ? courses(31, 1.2f, k) : 1e9f;
    stand(f, o, 2.7f, 31, 2.7f, 0, wall);
    for (int e = 0; e < 4; e++) {
      V n = way(e), u = v3(-n.z, 0, n.x), p = mad(o, n, 2.8f);
      ledge(f, on(p, u, -2.7f, 30), on(p, u, 2.7f, 30), n, .6f);
      ledge(f, on(p, u, -2.7f, 19), on(p, u, 2.7f, 19), n, .4f);
      put4(f, on(p, u, -.5f, 22), on(p, u, .5f, 22), on(p, u, .5f, 27), on(p, u, -.5f, 27), n,
          glass);
    }
    float h = ease(born, born + .4f);
    if (h > 0) {
      cut = h < 1 ? 31 + 9 * h : 1e9f;
      octagon(f, add(o, v3(0, 31, 0)), 2.4f, 8.5f, .62f, 1, .5f);
      all();
      lace_spire(f, add(o, v3(0, 39.5f, 0)), 2.4f, 13, ease(born + .3f, born + .7f),
          ease(born + .4f, born + .9f), .96f, 5);
      if (h >= 1)
        for (int e = 0; e < 4; e++)
          pinnacle(f, add(o, v3(e & 1 ? 2.3f : -2.3f, 31, e & 2 ? 2.3f : -2.3f)), .36f, 5.5f, 0);
      if (now.T > born + .7f)
        knob(f, add(o, v3(0, 52.8f, 0)), .5f, fine);
    }
    all();
  }
  float k = rise(at(22, 4), .5f);
  if (k > 0) {
    V o = v3(116, NAVE_RIDGE - 2, MID);
    for (int i = 0; i < 6; i++) {
      float a = i * 1.0472f;
      rod(f, add(o, v3(1.2f * cosf(a), 0, 1.2f * sinf(a))),
          add(o, v3(1.1f * cosf(a), 7 * k, 1.1f * sinf(a))), .16f, fine);
    }
    stand(f, o, 1.5f, 3 * k, 1.5f, .785f, lead);
    spike(f, add(o, v3(0, 7 * k, 0)), 1.7f, 12 * k, 6, 0, lead);
  }
}

// ---- the west tower -----------------------------------------------------------------------------
static void west_tower(Frame *f) {
  const V o = v3(MINSTER_AT.x, 0, MID);
  const float w = 7;
  float k0 = clamp((now.T - WALLS - .6f) / 3, 0, 1), k1 = clamp((now.T - at(23, 1)) / .5f, 0, 1),
        k2 = clamp((now.T - at(23, 2)) / .5f, 0, 1);
  cut = k2 >= 1  ? 1e9f
        : k2 > 0 ? SQUARE + courses(OCTAGON - SQUARE, 1.6f, k2)
        : k1 > 0 ? 20 + courses(SQUARE - 20, 1.6f, k1)
                 : fmaxf(1.15f, courses(20, 1.4f, k0));
  sweep = plan_sweep();
  for (int e = 0; e < 4; e++) {
    V n = way(e), u = v3(-n.z, 0, n.x), m = mad(o, n, w);
    if (e == 2) // the porch
      opening(f, m, u, n, w, 20, 3.1f, .2f, 7.5f, 13, 3.4f, 2, 1, wall);
    else
      opening(f, m, u, n, w, 20, 1.3f, 8, 14, 16.6f, 1, 2, 1, wall);
    opening(f, add(m, v3(0, 20, 0)), u, n, w, SQUARE - 20, 1.9f, 3, 11, 14.6f, 1.2f, 3, 1, wall);
    ledge(f, on(m, u, -w, 19.6f), on(m, u, w, 19.6f), n, .7f);
    ledge(f, on(m, u, -w, SQUARE - .7f), on(m, u, w, SQUARE - .7f), n, .7f);
    for (int s = -1; s <= 1; s += 2) { // buttresses, two at each corner, in three steps
      static const float y[4] = {0, 13, 25, 34.5f};
      float turn = atan2f(n.x, n.z);
      V c = mad(m, u, s * (w - .7f));
      for (int q = 0; q < 3; q++) {
        float out = 3 - .8f * q;
        stand(f, add(mad(c, n, out / 2), v3(0, y[q], 0)), .95f - .1f * q, y[q + 1] - y[q], out / 2,
            turn, wall);
      }
      if (cut > SQUARE)
        pinnacle(f, add(mad(c, n, 1.5f), v3(0, 25, 0)), .5f, 9, turn);
    }
  }
  if (k1 >= 1)
    put4(f, add(o, v3(-w, SQUARE, -w)), add(o, v3(w, SQUARE, -w)), add(o, v3(w, SQUARE, w)),
        add(o, v3(-w, SQUARE, w)), v3(0, 1, 0), wall);
  if (k2 > 0) {
    V b = add(o, v3(0, SQUARE, 0));
    octagon(f, b, 5.9f, OCTAGON - SQUARE, 1.62f, 3.4f, 1.2f);
    for (int e = 0; e < 4; e++) { // four free pinnacles over the corners of the square
      V c = add(b, v3(e & 1 ? 5.6f : -5.6f, 0, e & 2 ? 5.6f : -5.6f));
      for (int q = 0; q < 4; q++)
        rod(f, add(c, v3(q & 1 ? .8f : -.8f, 0, q & 2 ? .8f : -.8f)),
            add(c, v3(q & 1 ? .8f : -.8f, 11, q & 2 ? .8f : -.8f)), .26f, fine);
      stand(f, c, 1.05f, 2.2f, 1.05f, 0, wall);
      if (cut > SQUARE + 12) {
        stand(f, add(c, v3(0, 10.4f, 0)), 1.1f, .9f, 1.1f, 0, fine);
        pinnacle(f, add(c, v3(0, 11.2f, 0)), .8f, 11, 0);
      }
    }
  }
  all();
  if (now.T < at(23, 3))
    return;
  V b = add(o, v3(0, OCTAGON, 0));
  float g = rise(at(23, 3), .3f); // the gallery at the foot of the spire
  for (int i = 0; i < 8; i++) {
    float a = i * .785398f;
    V n = v3(cosf(a), 0, sinf(a)), u = v3(-n.z, 0, n.x), m = mad(b, n, 6.6f);
    ledge(f, on(m, u, -2.73f, -.8f), on(m, u, 2.73f, -.8f), n, .8f);
    balustrade(f, on(m, u, -2.73f, 0), on(m, u, 2.73f, 0), n);
    pinnacle(f, on(m, u, 2.73f, 0), .42f, 7.5f * g, a);
  }
  // 23.3 the ribs shoot up, a little open; 23.4 they draw together; the lace follows; 24.1 the tip
  float high = SPIRE_TOP - base - OCTAGON, h = high - 4.4f;
  float ribs = ease(at(23, 3), at(23, 4)),
        lean = lerp(.80f, .985f, ease(at(23, 4) - .1f, at(24, 1) - .15f)),
        lace = ease(at(23, 3) + .3f, at(24, 1) - .08f);
  lace_spire(f, b, SPIRE_R, h, ribs, lace, lean, 8);
  float tip = smooth(at(24, 1) - .15f, at(24, 1), now.T);
  if (tip <= 0)
    return;
  V p = add(b, v3(0, h * .985f, 0));
  float up = high - h * .985f;
  rod(f, p, add(p, v3(0, up * tip, 0)), .17f, gold);
  knob(f, add(p, v3(0, up * .18f, 0)), .85f * tip, fine);
  for (int i = 0; i < 4; i++) { // the finial: a flower of four leaves, twice
    float a = i * 1.5708f + .7854f;
    V d = v3(cosf(a), 0, sinf(a));
    knob(f, add(mad(p, d, .95f * tip), v3(0, up * .45f, 0)), .5f * tip, gold);
    knob(f, add(mad(p, d, .55f * tip), v3(0, up * .72f, 0)), .34f * tip, gold);
  }
  knob(f, add(p, v3(0, up * tip - .36f * tip, 0)), .36f * tip, gold);
}

// ---- scaffolding and cranes ---------------------------------------------------------------------
static float cage_half(float y) {
  return y < 40 ? 11.4f : y < 67 ? 9.4f : lerp(8.4f, 3.4f, (y - 67) / 34);
}
// thin poles and planks, always a storey ahead of the masons; it slides down at 24.3
static void scaffolding(Frame *f) {
  if (now.T < at(21, 1) || now.T > at(25, 3))
    return;
  float high = 24 * ease(at(21, 1), at(22, 1)) + 18 * ease(at(22, 4) - .2f, at(23, 1) - .1f) +
               26 * ease(at(23, 1), at(23, 2) - .1f) + 27 * ease(at(23, 2) + .1f, at(23, 4) - .1f);
  float gone = ease(at(24, 3), at(25, 1) + .3f), drop = (high + 4) * gone * gone;
  if (gone >= 1)
    return;
  sunk += drop;
  const V o = v3(MINSTER_AT.x, 0, MID);
  const float storey = 3.4f;
  for (int j = 0; j * storey < high; j++) {
    float y0 = j * storey, y1 = fminf(y0 + storey, high), w0 = cage_half(y0), w1 = cage_half(y1);
    if (y1 < drop) // already in the ground
      continue;
    int posts = y0 < 67 ? 5 : y0 < 95 ? 4 : 3;
    for (int e = 0; e < 4; e++) {
      V n = way(e), u = v3(-n.z, 0, n.x), a0 = mad(o, n, w0), a1 = mad(o, n, w1);
      if (e == 0 && y0 < 24) // the nave stands there
        continue;
      for (int i = 0; i < posts; i++) {
        float q = (float)i / posts * 2 - 1;
        rod(f, on(a0, u, w0 * q, y0),
            on(a1, u, w1 * q, y1 + .5f + .5f * (rnd(e * 9 + i, j, 830) - .5f)), .10f, pole);
      }
      V m = add(a0, v3(0, y0 + .1f * (rnd(e, j, 831) - .5f), 0));
      if (j) { // boards, not everywhere, and the rail over them
        float l = w0 * (.55f + .45f * rnd(e, j, 832)), at_ = (w0 - l) * (rnd(e, j, 833) * 2 - 1);
        V a = mad(m, u, at_ - l), c = mad(m, u, at_ + l), in = mul(n, -1.1f);
        put4(f, a, c, add(c, in), add(a, in), v3(0, 1, 0), plank);
        put4(f, on(a, u, 0, -.12f), on(c, u, 0, -.12f), on(c, u, 0, .14f), on(a, u, 0, .14f), n,
            plank);
        rod(f, on(m, u, -w0, 1.1f), on(m, u, w0, 1.1f + .2f * (rnd(e, j, 835) - .5f)), .06f, pole);
      }
      // beams that stick out, each its own length; on some a rope hangs, on some a man stands
      if (j > 5) {
        for (int s = -1; s <= 1; s += 2)
          if (rnd(e * 2 + s, j, 837) > .45f) {
            V a = on(a0, u, s * w0, y0), b = mad(a, u, s * (1 + 2.6f * rnd(e * 2 + s, j, 838)));
            rod(f, mad(a, u, -s * 1.f), b, .13f, pole);
            if (rnd(e * 2 + s, j, 839) > .7f)
              rod(f, b, add(b, v3(0, -3 - 5 * rnd(s, j, 840), 0)), .05f, pole);
          }
        if (rnd(e, j, 841) > .6f)
          mason(f, add(mad(mad(m, u, w0 * (rnd(e, j, 842) - .5f)), n, -.5f), v3(0, .1f, 0)),
              e * 7 + j);
      }
      if (y1 - y0 > 3 && rnd(e, j, 836) > .35f) { // a ladder or a brace
        float s = (j + e) & 1 ? 1 : -1;
        rod(f, mad(m, u, -.75f * w0 * s), on(a1, u, .1f * w1 * s, y1), .07f, pole);
      }
    }
  }
  sunk -= drop;
}
// A treadwheel crane; it takes stones from the pile at `from` and sets them down at `to`. hatches:
// both lie under the roof it stands on
static void crane(
    Frame *f, V foot, float size, float born, float gone, float last, V from, V to, int hatches) {
  float k = life(born, .5f, gone, .6f);
  if (k <= 0)
    return;
  V u0 = sub(from, foot), u1 = sub(to, foot);
  float r0 = sqrtf(u0.x * u0.x + u0.z * u0.z), r1 = sqrtf(u1.x * u1.x + u1.z * u1.z),
        a0 = atan2f(u0.x, u0.z), a1 = atan2f(u1.x, u1.z);
  Haul h = haul(born + .5f, last, 2.5f, from.y + 1.2f, foot.y + 12.6f * size, to.y + 1.2f);
  float a = lerp(a0, a1, h.turn), r = lerp(r0, r1, h.reach);
  V d = v3(sinf(a), 0, cosf(a)), side = v3(d.z, 0, -d.x), up = v3(0, 1, 0);
  V top = add(foot, v3(0, 6 * size * k, 0)),
    tip = add(top, add(mul(d, r * k), v3(0, 8 * size * k, 0)));
  for (int i = 0; i < 2; i++) {
    V p = i ? to : from;
    if (hatches) // a frame of boards round a hole in the ridge
      for (int s = 0; s < 4; s++) {
        static const float corner[5][2] = {
            {-1.3f, -1.3f}, {1.3f, -1.3f}, {1.3f, 1.3f}, {-1.3f, 1.3f}, {-1.3f, -1.3f}};
        rod(f, add(p, v3(corner[s][0], 3.4f, corner[s][1])),
            add(p, v3(corner[s + 1][0], 3.4f, corner[s + 1][1])), .2f * k, plank);
      }
    else {
      stand(f, p, (.8f * size + .02f) * k, 1.21f * k, (.6f * size + .02f) * k, a0, fine);
      stand(f, add(p, v3(1.9f * size, 0, .5f)), .8f * size * k, 1.f * k, .6f * size * k, a0 + .2f,
          fine);
    }
  }
  for (int s = -1; s <= 1; s += 2) {
    rod(f, add(mad(foot, side, s * 1.6f * size), mul(d, -1.2f * size)), top, .17f * size, pole);
    rod(f, mad(top, side, s * .5f * size), tip, .16f * size, pole);
  }
  rod(f, mad(foot, d, 2 * size), top, .17f * size, pole);
  rod(f, mad(top, d, -3 * size * k), top, .16f * size, pole);
  V hub = add(mad(foot, d, -1.6f * size), mul(up, 2.4f * size));
  for (int i = 0; i < 10; i++) { // the wheel in which two men walk
    float p = now.T * 1.3f + i * .6283f, q = p + .6283f, r = 2.2f * size * k;
    V u = add(mul(d, cosf(p)), mul(up, sinf(p))), v = add(mul(d, cosf(q)), mul(up, sinf(q))),
      l = mad(hub, side, .6f * size), m = mad(hub, side, -.6f * size);
    rod(f, mad(l, u, r), mad(l, v, r), .11f * size, pole);
    rod(f, mad(m, u, r), mad(m, v, r), .11f * size, pole);
    put4(f, mad(l, u, r), mad(m, u, r), mad(m, v, r), mad(l, v, r), u, plank);
    if (i % 2 == 0)
      rod(f, mad(hub, u, -r), mad(hub, u, r), .07f * size, pole);
  }
  V hang = v3(tip.x, fminf(h.y, tip.y - .5f), tip.z);
  rod(f, tip, hang, .05f, pole);
  if (h.load)
    stand(f, add(hang, v3(0, -1.2f, 0)), .8f * size, 1.2f, .6f * size, a0, fine);
}

// 23.1 to 24.3: a mast that climbs with the tower; its arm sets one stone after the other, at 24.1
// the last one
static void top_mast(Frame *f) {
  float born = at(23, 1), last = at(24, 1), gone = ease(at(24, 2), at(24, 4)), k = rise(born, .4f);
  if (now.T < born || gone >= 1)
    return;
  float foot = 38 + 24 * ease(born, at(23, 2)) + 28 * ease(at(23, 2) + .1f, at(23, 4)) -
               60 * gone * gone,
        high = 14 + 10 * ease(at(23, 3), at(23, 4)), w = cage_half(foot);
  V o = v3(MINSTER_AT.x - .2f, foot, MID + w * .8f), top = add(o, v3(0, high * k, 0));
  // 3.14: over the tip
  float after = smooth(last + .1f, last + .9f, now.T),
        a = 3.14159f +
            .5f * smooth(born + .45f, born + .75f, now.T) *
                smooth(last - .95f, last - 1.35f, now.T) +
            2.2f * after;
  V d = v3(sinf(a), 0, cosf(a)), hip = add(o, v3(0, (high - 5) * k, 0)),
    tip = add(mad(hip, d, w * .8f * k), v3(0, 7.5f * k, 0)),
    tail = add(mad(hip, d, -4.5f * k), v3(0, -2.6f * k, 0));
  rod(f, o, top, .24f, pole);
  rod(f, tail, tip, .20f, plank);
  rod(f, top, tip, .06f, pole);
  rod(f, top, tail, .06f, pole);
  stand(f, add(tail, v3(0, -1.1f, 0)), .6f, 1.2f, .6f, a, pole); // the counterweight
  for (int s = -1; s <= 1; s += 2)
    rod(f, add(o, v3(1.8f * s, 0, 0)), add(o, v3(0, high * .45f, 0)), .12f, pole);
  // Two stones: the first from within the walls onto them while they grow, the last one from the
  // lantern to the tip, there at 24.1
  float walls = now.T < at(23, 2)
                    ? 20 + (SQUARE - 20) * clamp((now.T - born) / .5f, 0, 1)
                    : SQUARE + (OCTAGON - SQUARE) * clamp((now.T - at(23, 2)) / .5f, 0, 1);
  float near_ = tip.y - (SPIRE_TOP - base), y = tip.y - 3;
  int load = now.T < last;
  if (now.T < last - 1.25f) {
    Haul h =
        haul(born, last - 1.25f, 1.25f, walls - 3.5f, fminf(walls + 7, tip.y - 2.5f), walls - 3.5f);
    y = now.T > last - 1.25f - .3f
            ? lerp(h.y, OCTAGON - 3.5f, smooth(last - 1.55f, last - 1.25f, now.T))
            : h.y,
    load = h.load;
  } else if (load)
    y = lerp(OCTAGON - 3.5f, tip.y - fmaxf(near_, 2.5f), smooth(last - 1.25f, last - .08f, now.T));
  else
    y = tip.y - lerp(fmaxf(near_, 2.5f), 3, smooth(last, last + .2f, now.T));
  V hang = v3(tip.x, y, tip.z);
  rod(f, tip, hang, .05f, pole);
  if (load)
    stand(f, add(hang, v3(0, -1.5f, 0)), .75f, 1.5f, .75f, a, fine);
}

static void pillars(Frame *f) { // a pair every half beat, from the choir to the west
  static const float xs[12] = {146, 140, 134, 128, 122, 110, 103, 96, 89, 82, 75, 68};
  if (now.T < PILLARS || now.T > at(23, 1))
    return;
  for (int i = 0; i < 12; i++) {
    float k = rise(PILLARS + i * BEAT / 2 * .94f, .32f), h = i < 5 ? CHOIR_EAVE : NAVE_EAVE;
    if (k <= 0)
      break;
    for (int s = -1; s <= 1; s += 2) {
      drum(f, v3(xs[i], base - sunk, MID + s * HALF), 1.15f, .95f, (h - 1) * k, 8, 0, wall);
      drum(f, v3(xs[i], base - sunk + (h - 1) * k, MID + s * HALF), .95f, 1.4f, 1, 8, 0, wall);
    }
    float arch = ease(at(21, 1) + .06f * i, at(21, 2) + .06f * i); // the arches of the vault
    for (int q = 0; q < 8 && (q + 1) / 8.f <= arch; q++)
      for (int s = -1; s <= 1; s += 2) {
        float a = q / 8.f * 1.0472f, b = (q + 1) / 8.f * 1.0472f;
        rod(f, v3(xs[i], h - 7 + 8.6f * sinf(a), MID + s * HALF * (2 * cosf(a) - 1)),
            v3(xs[i], h - 7 + 8.6f * sinf(b), MID + s * HALF * (2 * cosf(b) - 1)), .38f, fine);
      }
  }
}

void minster_world(Frame *f) {
  if (now.T < PLAN - .2f || now.T > SINKS + 2 || !seen(f, v3(108, 45, MID), 92))
    return;
  base = ground_at(MINSTER_AT.x, MINSTER_AT.z);
  sunk = 122 * smooth(SINKS, SINKS + 2, now.T);
  all();
  pillars(f);
  long_walls(f);
  apse(f);
  transept(f);
  roofs(f);
  buttresses(f);
  small_towers(f);
  west_tower(f);
  scaffolding(f);
  top_mast(f);
  const float R = NAVE_RIDGE - 4;
  crane(f, v3(80, NAVE_RIDGE - 1, MID), .8f, at(22, 4), at(24, 3), at(24, 3), v3(87, R, MID),
      v3(72, R, MID), 1);
  crane(f, v3(133, 0, MID - 30), 1.2f, PLAN + .3f, at(22, 4), 51, v3(143, 0, MID - 32),
      v3(131, 0, MID - 10.2f), 0);
  crane(f, v3(96, 0, MID + 29), 1.2f, PLAN + .6f, at(22, 4), 51, v3(86, 0, MID + 31),
      v3(99.5f, 0, MID + 10.2f), 0);
}
void minster_over(Frame *f) { // the tip flashes as it is set
  float k = smooth(at(24, 1) - .04f, at(24, 1) + .04f, now.T) *
            (1 - smooth(at(24, 1) + .1f, at(24, 3), now.T));
  if (k > .01f)
    draw_star(
        f, v3(MINSTER_AT.x, SPIRE_TOP - .3f, MID), 1.5f * k, v3(1, .98f, .86f), v3(1, .74f, .30f));
}

// the building ground: trodden earth, later paving
V minster_floor(const Frame *f, const Spot *s, V c) {
  (void)f;
  float x = s->p.x, z = s->p.z - MINSTER_AT.z;
  if (now.T < PLAN - .6f || now.T > SINKS || x < 36 || x > 180 || fabsf(z) > 42)
    return c;
  float d = fmaxf(fmaxf(47 - x, x - 168), fabsf(z) - 30) / 6 + 1.2f * s->jn +
            1.5f * (noise(x / 8, z / 8 + 50, 840) - .5f);
  if (d > 6 * (smooth(PLAN - .6f, PLAN + .4f, now.T) - 1) + .2f)
    return c;
  return now.T < 54 ? (s->jn > .1f ? v3(.88f, .74f, .54f) : v3(.78f, .62f, .46f))
                    : (s->jn > .1f ? v3(.80f, .73f, .66f) : v3(.72f, .64f, .60f));
}
