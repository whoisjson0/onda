// castle.c: the castle climbs its rock with the camera, course by course, like a zip round its
// walls: from 19.1 the ring, the west first, then on round the north to the gate; the keep from
// 19.3; 22.1 the roofs one after the other, then the flags.
// The town's wall with its gates, the stone bridge.
#include "castle.h"
#include "fluid.h"
#include "land.h"
#include "lodge.h"

// ---- paints -------------------------------------------------------------------------------------
// From the dark on rock and ruin are one shape, darker than all round it; the snow of 113 on gives
// them their own colours back
static float dark_rock(void) { return smooth(102.7f, 104, now.T) * smooth(115.2f, 113.4f, now.T); }
static V in_the_dark(V c, float own) {
  return mix(c, mul(v3(.13f, .15f, .24f), .85f + .35f * own), dark_rock());
}
static V last_fire;      // where it burns, set by castle_scenery()
static float last_glow;  // how bright it is now, set by castle_world()
// the only warm light in the dark, in three steps
static V by_the_fire(const Spot *s, V own, V out) {
  V d = sub(add(last_fire, v3(0, 9, 0)), s->p);
  float r = len(d);
  if (last_glow <= .02f || r > 46)
    return out;
  float q = 1 - r / 46,
        g = last_glow * clamp(.45f + .75f * dot(s->n, d) / (r + .1f), 0, 1) * q * q * 1.7f +
            .07f * s->jn;
  return g < .10f ? out
                  : add(out, mulv(own, g > .62f   ? v3(1.05f, .66f, .28f)
                                       : g > .32f ? v3(.86f, .38f, .14f)
                                                  : v3(.42f, .15f, .09f)));
}
// local.x: 0 a flame, y from the embers 0 to its tip 1; 1 light on the rock, y how near
V castle_paint_fire(const Frame *f, Spot *s) {
  (void)f;
  s->glow = 1;
  float up = s->local.y + .2f * s->jn;
  if (s->local.x > .5f)
    return up > .7f    ? v3(.98f, .50f, .18f)
           : up > .42f ? v3(.62f, .24f, .11f)
                       : v3(.30f, .11f, .10f);
  return up < .34f ? v3(1, .94f, .62f) : up < .64f ? v3(1, .74f, .26f) : v3(1, .46f, .12f);
}
// id 0 castle, 1 its foot on the rock, 2 town wall, 3 bridge
V castle_paint_stone(const Frame *f, Spot *s) {
  int kind = s->id & 3;
  float row = floorf(s->p.y / 1.3f), along = s->p.x * .83f + s->p.z * .71f,
        own = rnd(floori(along / 2.4f + .5f * row), (int)row, 701);
  V c = kind == 2 ? v3(.88f, .76f, .66f) : kind == 3 ? v3(.86f, .76f, .68f) : v3(.95f, .90f, .76f);
  c = mul(c, .86f + .20f * own + .06f * s->jn);
  if (s->p.y / 1.3f - row < .16f && s->n.y < .5f) // the joint under each course
    c = mulv(c, v3(.80f, .76f, .84f));
  if (own > .88f)
    c = mulv(c, v3(.86f, .85f, .88f));
  if (kind == 1) // the foot takes the colour of the rock
    c = mix(c, v3(.62f, .56f, .58f), clamp(.55f + .6f * s->jn, 0, 1));
  if (s->tone == 2) // the shade: warmer where the ground throws light up, cooler above
    c = mulv(c, mix(v3(1.02f, 1.03f, .94f), v3(.90f, 1.04f, 1.10f), smooth(66, 96, s->p.y)));
  float low = kind < 2 ? ROCK_TOP - 4 : 0;
  if (now.moss > .02f && s->n.y < .5f) { // ivy after 44.1
    float a = noise(along / 5 + 80, s->p.y / 9, 712) + .25f * s->jn;
    if (a + .5f * (1 - (s->p.y - low) / 34) > 1.18f - .62f * now.moss)
      c = s->jn > 0 ? v3(.42f, .64f, .28f) : v3(.26f, .48f, .26f);
  }
  const V clean = c; // what the fire shows of it
  if (kind < 2 && now.T > 100) // the ruin is dark with rain and age, before pale mountains
    c = in_the_dark(mul(c, lerp(1, .30f, smooth(107.5f, 110, now.T))), own);
  // the town's wall lies in the dark with the town: no moonlight on single towers
  if (kind == 2 && now.T > 102.5f)
    c = mul(v3(.20f, .22f, .32f), .85f + .30f * own);
  V out = stone_shade(s, coat(f, s, c));
  // rims of gold against the low sun
  if (s->tone && f->sun.y > 0 && f->sun.y < .55f && now.T < 80) {
    V to = norm(sub(f->cam.o, s->p));
    if ((1 - fabsf(dot(to, s->n))) * smooth(.5f, .95f, -dot(to, f->sun)) > .86f + .1f * s->jn)
      out = mulv(v3(1, .86f, .62f), f->lit[0]);
  }
  if (now.lamps > 0 && s->n.y < .6f && floodlit()) { // lamps at its foot, 34.1 to 42.1
    float k = now.lamps * smooth(80, 84, now.T) *
              (kind < 2 ? .2f + .8f * smooth(low + 40, low, s->p.y) : smooth(12, 0, s->p.y)) *
              (.7f + .6f * noise(along / 9 + 90, 1, 713) + .3f * s->jn);
    out = add(out, mul(mulv(c, v3(1.f, .58f, .28f)), (kind < 2 ? 1.25f : .5f) * k));
  }
  return by_the_fire(s, clean, out);
}
V castle_paint_roof(const Frame *f, Spot *s) {
  float row = floorf(s->p.y / .9f);
  V c = s->id & 1 ? v3(.86f, .40f, .25f) : v3(.36f, .46f, .62f);
  c = mul(c,
      .9f + .2f * rnd(floori((s->p.x + s->p.z) / 1.7f + .5f * row), (int)row, 702) + .2f * s->jn);
  if (!(s->id & 1) && s->tone == 0)
    c = mix(c, v3(.70f, .70f, .74f), .45f); // slate gleams
  return coat(f, s, in_the_dark(c, .5f + s->jn));
}
V castle_paint_dark(const Frame *f, Spot *s) {
  if (now.lamps > .3f && now.T > 80 && floodlit() && s->id && rnd(s->id, 1, 703) > .35f) {
    s->glow = 1;
    return s->jn > 0 ? v3(1, .82f, .44f) : v3(1, .68f, .32f);
  }
  return coat(f, s, v3(.24f, .19f, .34f));
}
V castle_paint_flag(const Frame *f, Spot *s) {
  return coat(f, s, s->id & 1 ? v3(1.f, .82f, .30f) : v3(1.f, .30f, .22f));
}
V castle_paint_wood(const Frame *f, Spot *s) {
  return coat(f, s, mul(s->id & 1 ? v3(.88f, .66f, .42f) : v3(.62f, .42f, .29f), 1 + .25f * s->jn));
}
V castle_paint_leaf(const Frame *f, Spot *s) {
  return coat(f, s, mix(v3(.36f, .58f, .26f), v3(.60f, .74f, .28f), s->jn + .5f));
}

static const Part stone = {CASTLE_STONE, GRAIN_X, 0, 0}, upright = {CASTLE_STONE, GRAIN_X, 0, 0},
                  foot_stone = {CASTLE_STONE, GRAIN_Y, 1, 0}, fine = {CASTLE_FINE, GRAIN_X, 0, 0},
                  wall_stone = {CASTLE_STONE, GRAIN_X, 2, 0},
                  wall_fine = {CASTLE_FINE, GRAIN_X, 2, 0},
                  bridge_stone = {CASTLE_STONE, GRAIN_X, 3, 0},
                  bridge_fine = {CASTLE_FINE, GRAIN_X, 3, 0}, slate = {CASTLE_ROOF, GRAIN_Y, 0, 0},
                  tiles = {CASTLE_ROOF, GRAIN_Y, 1, 0}, wood = {CASTLE_WOOD, GRAIN_Y, 0, 0},
                  boards = {CASTLE_WOOD, GRAIN_X, 1, 0}, hollow = {CASTLE_DARK, GRAIN_Y, 0, 0};
// roofs at 22.1; ruin from 44.1; under the ice by 117
static const float ROOFS = 52.5f, WAKES = 107.5f, SINKS = 115.f;

static V turned(float a) { return v3(sinf(a), 0, cosf(a)); } // a: 0 north, clockwise
// from 77 on: the bridge and the town's wall, they fell in while it was dark
static float decay(int id) {
  return id >= 77 ? now.T > DARKEST
                  : ease(WAKES + 4 * rnd(id, 1, 720), WAKES + 1 + 4 * rnd(id, 1, 720));
}

// How many courses stand at place u (0..1) of a round: the masons go round it, the next course
// begins where the last one ends. Every stone comes up quickly; the edge on top is never level
static float zipped(float h, float each, float k, float u) {
  if (k >= 1)
    return h;
  if (k <= 0)
    return 0;
  float c = k * ceilf(h / each) - u;
  float i = floorf(c);
  return clamp(each * (i + smooth(0, .25f, c - i)), 0, h);
}

// ---- small things -------------------------------------------------------------------------------
static void slit(Frame *f, V o, V n, float w, float h, int id) { // a window: dark, in a light frame
  V u = v3(-n.z, 0, n.x), a = mad(mad(o, n, .10f), u, -w), b = mad(mad(o, n, .10f), u, w),
    up = v3(0, h, 0), t = v3(0, h + w, 0), in = mul(n, .06f);
  Part dark = {CASTLE_DARK, GRAIN_Y, 1 + (id & 8191), 0};
  put4(f, mad(a, u, -.25f), mad(b, u, .25f), add(mad(b, u, .25f), up), add(mad(a, u, -.25f), up), n,
      fine);
  put4(f, add(a, in), add(b, in), add(add(b, up), in), add(add(a, up), in), n, dark);
  put(f, add(add(a, up), in), add(add(b, up), in), add(add(mul(add(a, b), .5f), t), in), n, dark);
}
static void putlog(Frame *f, V o, V n) { // the hole where a beam of the scaffold was
  V u = v3(-n.z * .17f, 0, n.x * .17f), p = mad(o, n, .08f), up = v3(0, .34f, 0);
  put4(f, sub(p, u), add(p, u), add(add(p, u), up), add(sub(p, u), up), n, hollow);
}
static void flag(Frame *f, V o, float h, float k, int id) {
  if (k <= 0)
    return;
  o.y -= sunk;
  V top = add(o, v3(0, h * k, 0)), side = v3(.80f, 0, .60f), a = top,
    b = add(top, v3(0, -1.9f * k, 0));
  line(f, o, top, .16f, v3(.30f, .22f, .30f), (Pen){.min = 1.1f, .fade = .02f});
  for (int i = 1; i <= 5; i++) { // a long pennon in the wind
    float u = i / 5.f, w = .55f * u * sinf(i * 1.25f - now.wind * 6 + id * 2.f);
    V c = add(mad(top, side, 1.15f * i * k), v3(-.6f * w, .5f * w - .10f * i, .8f * w)),
      d = add(c, v3(0, -1.9f * k * (1 - .8f * u), 0)), n = norm(cross(sub(c, a), v3(0, 1, 0)));
    quad(f, a, c, d, b, n, (Part){CASTLE_FLAG, GRAIN_X, id, 0});
    a = c, b = d;
  }
}
// a pointed roof: flatter at its eaves
static void crown(Frame *f, V o, float r, float h, float flare, int sides, Part p) {
  if (h < .05f)
    return;
  float y = .16f * h, r1 = r * (1 - flare);
  V top = add(o, v3(0, h, 0));
  for (int i = 0; i < sides; i++) {
    float a = i * 6.28319f / sides, b = a + 6.28319f / sides;
    V u = turned(a), v = turned(b), A = mad(o, u, r), B = mad(o, v, r),
      C = add(mad(o, v, r1), v3(0, y, 0)), D = add(mad(o, u, r1), v3(0, y, 0));
    out4(f, A, B, C, D, sub(o, v3(0, 2, 0)), p);
    out3(f, D, C, top, o, p);
  }
}
static void merlons(Frame *f, V a, V b, float h, float thick, Part p) { // on the edge from a to b
  V d = sub(b, a);
  float l = sqrtf(d.x * d.x + d.z * d.z);
  int n = (int)(l / 2.3f + .5f);
  for (int i = 0; i < n && h > .05f; i++)
    stand(f, mad(a, d, (i + .5f) / n), thick, h, l / n * .29f, atan2f(d.x, d.z), p);
}

// ---- the edge of the rock -----------------------------------------------------------------------
// its distance from the middle every 5 degrees; height of the ground there
static float rim[73], level[73];
static void find_rim(void) {
  for (int i = 0; i <= 72; i++) {
    V d = turned(i % 72 * .0872665f);
    float r = 20;
    while (r < 90 && rock_outline(d.x * r, d.z * r) <= .001f)
      r += .5f;
    rim[i] = r, level[i] = ground_at(d.x * (r - 4), d.z * (r - 4));
  }
}
static V rim_at(float degrees, float inset) {
  float u = degrees / 5, i = floorf(u);
  int k = (((int)i % 72) + 72) % 72;
  V d = turned(degrees * .0174533f);
  float r = lerp(rim[k], rim[k + 1], u - i) - inset;
  return v3(d.x * r, lerp(level[k], level[k + 1], u - i), d.z * r);
}
// When the masons begin there: the west first, then with the camera round the north to the gate;
// the far side meanwhile
static float begins(float degrees) {
  // 200 south .. 270 west .. 360 north .. 450 east
  float a = degrees < 200 ? degrees + 360 : degrees;
  return a < 400
             ? lerp(44.4f, 48.9f, smooth(225, 400, a) * .4f + .6f * clamp((a - 225) / 175, 0, 1))
             : lerp(48.9f, 46.2f, smooth(430, 540, a));
}

// ---- a round tower ------------------------------------------------------------------------------
// look: 1 red tiles, 2 no roof, 4 a stair turret, 8 wooden gallery, 16 its ruin is a tooth
typedef struct { float turn, r, h, born, takes, roof; int look; } Tower;

// A pole of a scaffold: down to the ground; where the rock falls away it stands on a beam out of
// the wall, with two struts back to the rock. in: towards the wall
static void pole_at(Frame *f, V p, V in, float hi, float k) {
  float g = ground_at(p.x, p.z) - p.y;
  if (g > -1.5f) {
    rod(f, add(p, v3(0, g - .6f, 0)), add(p, v3(0, hi, 0)), .11f, wood);
    return;
  }
  V foot = add(p, v3(0, -.5f, 0)), hold = foot;
  for (float t = .5f; t < 9 && ground_at(hold.x, hold.z) < hold.y + .3f; t += .5f)
    hold = add(mad(foot, in, t), v3(0, -1.25f * t, 0));
  rod(f, foot, add(p, v3(0, hi, 0)), .11f, wood);
  rod(f, mad(foot, in, -.6f * k), mad(foot, in, 2.6f), .16f, wood);
  hold = add(hold, mul(norm(sub(hold, foot)), 1.6f)); // well into the rock
  for (int i = -1; i <= 1; i += 2) // spread, so that they hold it sideways, too
    rod(f, foot, mix(foot, mad(hold, v3(in.z, 0, -in.x), 1.7f * i), k), .12f, wood);
}
// poles in a ring, boards, ladders, men below the height `men`
static void scaffold(Frame *f, V o, float r, float high, float h, float born, float whole,
    float gone, float men, int id) {
  float up = high * ease(born - .2f, whole), down = ease(gone, gone + .5f);
  if (up <= .5f || down >= 1)
    return;
  up = fminf(up, h) * (1 - down);
  enum { POLES = 9 };
  for (int i = 0; i < POLES; i++) {
    float a = i * .698132f + id, b = a + .698132f;
    V p = mad(o, turned(a), r), q = mad(o, turned(b), r), in = turned((a + b) / 2 + 3.14159f);
    pole_at(f, p, mul(turned(a), -1), up + 1.5f * rnd(i, id, 730), clamp((up - .5f) / 2, 0, 1));
    for (int j = 1; j * 2.8f < up; j++) {
      float y = j * 2.8f;
      if (rnd(i, j, 731 + id) > .22f) {
        V A = add(p, v3(0, y, 0)), B = add(q, v3(0, y, 0));
        put4(f, A, B, mad(B, in, 1.2f), mad(A, in, 1.2f), v3(0, 1, 0), boards);
        rod(f, A, B, .12f, boards);
        if (j * 2.8f > up - 6 && y < men && rnd(i, j, 733 + id) > .5f)
          mason(f, mad(mix(A, B, rnd(i, j, 734)), in, .6f), i * 7 + j);
      }
      if (rnd(i, j, 732 + id) > .6f && y + 2.8f < up)
        rod(f, add(p, v3(0, y, 0)), add(q, v3(0, y + 2.8f, 0)), .07f, wood);
    }
  }
}
static int in_a_house(V p);
// a mast on a floor of boards within the walls, r: half their width; an arm, a stone on its rope
static void hoist(Frame *f, V o, float size, float born, float gone, float r, int id) {
  float k = life(born, .4f, gone, .5f);
  if (k <= 0)
    return;
  // the stones lie in the yard, beside the houses
  float yard_ = atan2f(-o.x, -o.z), away = r + 3.4f;
  for (int i = 0; i < 7; i++) {
    float a = yard_ + (i + 1) / 2 * (i & 1 ? .35f : -.35f);
    if (!in_a_house(mad(o, turned(a), away))) {
      yard_ = a;
      break;
    }
  }
  V pile = mad(o, turned(yard_), away), within = mad(o, turned(yard_ + 1), .34f * r);
  pile.y = ground_at(pile.x, pile.z), within.y = o.y + .1f;
  Haul h = haul(born + .3f, gone, 1.875f, pile.y + 1, o.y + 5.4f, within.y + 1);
  V d = turned(yard_ + h.turn), side = v3(d.z, 0, -d.x), top = add(o, v3(0, 6 * size * k, 0)),
    tip = add(top, add(mul(d, lerp(away, .34f * r, h.reach) * k), v3(0, 2.6f * size * k, 0)));
  stand(f, sub(o, v3(0, .3f, 0)), .5f * r, .4f, .5f * r, yard_, boards);
  stand(f, pile, .72f * k, 1.01f * k, .52f * k, id, fine);
  stand(f, add(pile, mul(turned(yard_ + 1.5f), 1.7f)), .7f * k, .9f * k, .5f * k, id + .3f, fine);
  stand(f, within, .72f * k, 1.01f * k, .52f * k, id, fine);
  rod(f, o, add(top, v3(0, 2 * size, 0)), .20f * size, wood);
  for (int s = -1; s <= 1; s += 2)
    rod(f, add(mad(o, side, s * 1.8f * size), mul(d, -1.2f * size)),
        add(o, v3(0, 4.5f * size * k, 0)), .13f * size, wood);
  rod(f, add(o, v3(0, 3.4f * size * k, 0)), tip, .16f * size, wood);
  rod(f, add(top, v3(0, 2 * size, 0)), tip, .07f, wood);
  V hub = add(mad(o, d, -2.2f * size), v3(0, 1.7f * size, 0)); // the wheel
  for (int i = 0; i < 8; i++) {
    float a = now.T * 2 + i * .7854f, b = a + .7854f, r = 1.6f * size * k;
    V u = add(mul(d, cosf(a)), v3(0, sinf(a), 0)), v = add(mul(d, cosf(b)), v3(0, sinf(b), 0));
    rod(f, mad(hub, u, r), mad(hub, v, r), .12f * size, boards);
    if (i < 4)
      rod(f, mad(hub, u, -r), mad(hub, u, r), .06f * size, wood);
  }
  V hang = v3(tip.x, fminf(h.y, tip.y - .5f), tip.z);
  rod(f, tip, hang, .05f, wood);
  if (h.load)
    stand(f, add(hang, v3(0, -1, 0)), .7f, 1, .5f, id, fine);
}

// corbels, battlements or a gallery, the roof
static void head_of_tower(Frame *f, V o, const Tower *t, int id, float head, Part small) {
  enum { SIDES = 16 };
  const float r = t->r, R = r * 1.2f;
  V y = add(o, v3(0, t->h, 0));
  for (int i = 0; i < SIDES; i++) {
    V u = turned(i * .392699f), v = turned((i + 1) * .392699f), m = turned((i + .5f) * .392699f);
    if (t->look & 8) { // a gallery: first its struts, then boards round the ring
      float done = t->born + t->takes, strut = ease(done + .02f * i, done + .02f * i + .2f);
      float high = 3.4f * ease(done + .3f + .05f * i, done + .5f + .05f * i) * head;
      V low = add(y, v3(0, -1.6f, 0)), A = mad(low, u, R * 1.06f), B = mad(low, v, R * 1.06f);
      V up = v3(0, high, 0), a = mix(A, B, .3f), b = mix(A, B, .7f);
      V foot = mad(add(y, v3(0, -4, 0)), u, r);
      if (high > .01f)
        out4(f, A, B, add(B, up), add(A, up), o, i & 1 ? wood : boards);
      rod(f, foot, mix(foot, A, strut), .16f, wood);
      if (i & 1 && high > 1.8f) { // a window, as far as its boards stand
        V lo = v3(0, 1.7f, 0), hi = v3(0, fminf(2.5f, high - .05f), 0);
        put4(f, mad(add(a, lo), m, .06f), mad(add(b, lo), m, .06f), mad(add(b, hi), m, .06f),
             mad(add(a, hi), m, .06f), m, (Part){CASTLE_DARK, 0, 1 + id * 16 + i, 0});
      }
      continue;
    }
    V A = mad(add(y, v3(0, -1.2f, 0)), u, R), B = mad(add(y, v3(0, -1.2f, 0)), v, R),
      up = v3(0, 1.5f * head, 0);
    put4(f, A, B, add(B, up), add(A, up), m, small);
    put4(f, A, B, mad(add(y, v3(0, -1.2f, 0)), v, r), mad(add(y, v3(0, -1.2f, 0)), u, r),
        v3(0, -1, 0), small);
    // a corbel
    stand(f, mad(add(y, v3(0, -2.6f, 0)), u, (R + r) / 2), .28f, 1.4f, (R - r) * .55f, i * .392699f,
        small);
    stand(f, mad(add(y, v3(0, .3f, 0)), m, R - .3f), .62f, 1.35f * head, .3f, (i + .5f) * .392699f,
        small);
  }
  if (!(t->look & 8))
    spike(f, add(y, v3(0, .1f, 0)), R, .3f, SIDES, 0, small);
  float fall = 1 - ease(WAKES + 3.5f * rnd(id, 2, 720), WAKES + 1.2f + 3.5f * rnd(id, 2, 720)),
        roof = rise(t->roof, .45f) * fall;
  if (t->look & 2 || roof <= 0)
    return;
  float wide = t->look & 8 ? R * 1.2f : R * 1.02f, y0 = t->look & 8 ? 1.7f : .5f,
        H = r * 3.1f * roof;
  Part tile = t->look & 1 ? tiles : slate;
  crown(f, add(y, v3(0, y0, 0)), wide, H, .2f, SIDES, tile);
  knob(f, add(y, v3(0, y0 + H, 0)), .3f, fine);
  if (fall < 1)
    return;
  flag(f, add(y, v3(0, y0 + H - .2f, 0)), 3.6f, rise(ROOFS + 1.25f + .12f * (id % 11), .35f), id);
  for (int i = 0; i < 2; i++) { // dormers
    V n = turned(1.2f + i * 3.1f + id), a = add(mad(y, n, wide * .72f), v3(0, y0 + H * .2f, 0)),
      u = v3(-n.z, 0, n.x), top = add(a, v3(0, 1.8f, 0)),
      back = add(mad(y, n, wide * .35f), v3(0, y0 + H * .2f + 2, 0));
    put(f, mad(a, u, -.6f), mad(a, u, .6f), top, n,
        (Part){CASTLE_DARK, 0, 1 + id * 16 + 14 + i, 0});
    out3(f, mad(a, u, -.75f), add(top, v3(0, .2f, 0)), back, a, tile);
    out3(f, mad(a, u, .75f), add(top, v3(0, .2f, 0)), back, a, tile);
  }
}

// how much is missing on this side of a ruin that ends in a point: least in the west or the east
static float tooth(V d, int id) {
  // 6: the keep
  float up =
      smooth(id == 6 ? -.95f : -.6f, id == 6 ? .7f : .85f, (id & 2 ? -d.x : d.x) - .25f * d.z);
  return .80f * (1 - up) + .14f * noise(d.x * 4 + 20, d.z * 4 + 20 + id, 749) * (1.2f - up);
}
static void tower(Frame *f, V o, const Tower *t, int id, Part p, Part small, float skirt) {
  enum { SIDES = 16 };
  float k = clamp((now.T - t->born) / t->takes, 0, 1), rot = decay(id), r = t->r,
        done = t->born + t->takes, wide = p.id ? 1.2f : .95f, stands[SIDES];
  if (k <= 0 || !seen(f, v3(o.x, o.y + t->h / 2, o.z), t->h * 1.4f))
    return;
  Part low = p.id ? p : foot_stone;
  V below = add(mad(o, norm(v3(o.x, 0, o.z)), p.id ? 0 : -.75f * r), v3(0, -skirt, 0)),
    top = v3(0, 1, 0);
  for (int i = 0; i < SIDES; i++) {
    stands[i] = zipped(t->h, 1.4f, k, (i + 1.f) / SIDES);
    if (rot > 0)
      stands[i] -= rot * t->h *
                   (t->look & 16 ? tooth(turned(i * 6.28319f / SIDES), id)
                                 : .35f + .45f * noise(i * .45f, id * 3.3f, 740));
  }
  for (int i = 0; i < SIDES; i++) {
    float a = i * 6.28319f / SIDES, b = a + 6.28319f / SIDES, h = stands[i],
          g = stands[(i + 1) % SIDES];
    V u = turned(a), v = turned(b), A = mad(below, u, r * wide), B = mad(below, v, r * wide),
      C = add(mad(o, v, r), v3(0, 1.5f, 0)), D = add(mad(o, u, r), v3(0, 1.5f, 0));
    A.y -= sunk, B.y -= sunk, C.y -= sunk, D.y -= sunk;
    tri(f, A, B, C, u, v, v, A, B, C, low);
    tri(f, A, C, D, u, v, u, A, C, D, low);
    if (h < 1.5f)
      continue;
    V E = v3(C.x, o.y + h - sunk, C.z), F = v3(D.x, o.y + h - sunk, D.z);
    tri(f, D, C, E, u, v, v, D, C, E, p);
    tri(f, D, E, F, u, v, u, D, E, F, p);
    if (k >= 1 && rot <= 0)
      continue;
    // the masonry's top, thick as it is
    V in = v3(o.x, E.y, o.z), G = mix(E, in, .32f), H = mix(F, in, .32f), J = G, K = H;
    quad(f, F, E, G, H, top, small);
    J.y = K.y = o.y - sunk;
    quad(f, H, G, J, K, mul(turned((a + b) / 2), -1), p);
    if (fabsf(g - h) > .05f) { // the step to the next stone
      V E2 = E, G2 = G, m = norm(cross(top, v));
      E2.y = G2.y = o.y + g - sunk;
      quad(f, E, E2, G2, G, g > h ? mul(m, -1) : m, small);
    }
  }
  int holes = nearest(o.x, o.y + 15, o.z) < 90;
  for (int i = 0; i < 9; i++) { // slits, in a rising turn
    float y = t->h * (.18f + .085f * i);
    if (y + 2.2f <
        stands[(int)(((i * 2.1f + id) / 6.28319f - floorf((i * 2.1f + id) / 6.28319f)) * SIDES)])
      slit(f, add(mad(o, turned(i * 2.1f + id), r), v3(0, y, 0)), turned(i * 2.1f + id), .26f, 1.5f,
          id * 16 + i);
  }
  for (int j = 1; holes && j * 2.8f < t->h - 2; j++)
    for (int i = 0; i < 8; i++)
      if (stands[i * 2] > j * 2.8f + 1 && rnd(i, j, 735 + id) > .3f)
        putlog(f, add(mad(o, turned((i * 2 + .5f) * .392699f), r * .985f), v3(0, j * 2.8f, 0)),
            turned((i * 2 + .5f) * .392699f));
  float up = zipped(t->h, 1.4f, k, .5f);
  scaffold(f, o, r + 1.7f, t->h, up + 4, t->born, done - .2f,
           done + (t->look & 8 ? 1.1f : .5f), t->look & 8 ? t->h - 3.4f : 1e9f, id);
  if (t->takes > 1.8f)
    hoist(f, add(o, v3(0, up - 2, 0)), .9f, t->born + .5f, done + .1f, r, id);
  if (k < 1)
    return;
  float head = rise(done, .3f) * (rot > .5f ? 0 : 1);
  if (head > 0)
    head_of_tower(f, o, t, id, head, small);
  if (t->look & 4 && rot <= 0 && head > 0) { // a stair turret clings to its side
    V c = mad(o, norm(v3(-o.x, 0, -o.z)), r * .98f);
    float h = t->h + 5;
    for (int i = 0; i < 8; i++) {
      V u = turned(i * .785398f), v = turned((i + 1) * .785398f), A = mad(c, u, 1.6f),
        B = mad(c, v, 1.6f), hi = v3(0, h * head, 0);
      out4(f, A, B, add(B, hi), add(A, hi), c, upright);
    }
    crown(f, add(c, v3(0, h * head, 0)), 2, 5.5f * rise(t->roof + .3f, .4f), .2f, 8, slate);
  }
}

// ---- a wall between two places of the rim -------------------------------------------------------
// The pole beside the step i of n of a curtain wall: where it stands, how high it is now, 0 for
// none
static float wall_pole(float from, float to, float crest, int n, int i, V *p, V *out) {
  int s = i < n ? i : n - 1; // the last one stands at the end of the last step
  float a0 = lerp(from, to, (float)s / n), a1 = lerp(from, to, (s + 1.f) / n);
  V a = rim_at(a0, 2.6f), b = rim_at(a1, 2.6f), m = mul(add(a, b), .5f);
  *out = norm(v3(b.z - a.z, 0, a.x - b.x));
  if (dot(*out, m) < 0)
    *out = mul(*out, -1);
  *p = mad(i < n ? a : b, *out, 1.5f);
  float born = begins((a0 + a1) / 2), k = clamp((now.T - born) / 2.8f, 0, 1);
  float poles = 1 - ease(born + 3, born + 3.5f);
  if (k <= .1f || poles <= 0)
    return 0;
  float low = ground_at(m.x + out->x * 3, m.z + out->z * 3);
  low = fminf(low, fminf(a.y, b.y)) - 3;
  return (low + zipped(crest - low, 1.3f, k, (float)(s % 9) / 9) - m.y + 2.4f) * poles;
}
// degrees; it follows the rim, a stone and a half to a step
static void curtain(Frame *f, float from, float to, float h, int id) {
  int n = (int)((to - from) / 2.5f + .5f);
  float crest = floorf((rim_at((from + to) / 2, 4).y + h) / 1.3f) * 1.3f;
  for (int i = 0; i < n; i++) {
    float a0 = lerp(from, to, (float)i / n), a1 = lerp(from, to, (i + 1.f) / n),
          mid = (a0 + a1) / 2;
    V a = rim_at(a0, 2.6f), b = rim_at(a1, 2.6f), m = mul(add(a, b), .5f),
      out = norm(v3(b.z - a.z, 0, a.x - b.x));
    if (dot(out, m) < 0)
      out = mul(out, -1);
    if (!seen(f, v3(m.x, m.y + 3, m.z), 16))
      continue;
    float low = fminf(ground_at(m.x + out.x * 3, m.z + out.z * 3), fminf(a.y, b.y)) - 3,
          born = begins(mid), k = clamp((now.T - born) / 2.8f, 0, 1);
    float y = low + zipped(crest - low, 1.3f, k, (float)(i % 9) / 9),
          fall = decay(id * 7 + i / 5) * noise(i * .3f, id * 5.f, 741);
    y -= fall * (crest - low) * .75f;
    if (y - low < .1f)
      continue;
    V in = mul(out, -1.9f), foot = mul(out, .9f), top = v3(0, 1, 0), way = norm(sub(b, a));
    V A = v3(a.x, low, a.z), B = v3(b.x, low, b.z), C = v3(b.x, y, b.z), D = v3(a.x, y, a.z),
      belt = v3(0, fminf(y, m.y + 1.5f) - low, 0);
    // battered foot, grown into the rock
    put4(f, add(A, foot), add(B, foot), add(B, belt), add(A, belt), norm(mad(out, top, .15f)),
        foot_stone);
    if (y > m.y + 1.5f)
      put4(f, add(A, belt), add(B, belt), C, D, out, stone);
    V Ai = add(A, in), Bi = add(B, in), Ci = add(C, in), Di = add(D, in);
    put4(f, Ai, Bi, Ci, Di, mul(out, -1), stone);
    put4(f, D, C, Ci, Di, top, fine);
    if (k < 1 || fall > 0) {
      put4(f, B, C, Ci, Bi, way, fine);
      put4(f, A, D, Di, Ai, mul(way, -1), fine);
    }
    if (i % 2 == 0)
      for (int j = 0; j < 3; j++)
        if (m.y + 3 + 2.7f * j < y - .8f)
          putlog(f, add(m, v3(0, 2.6f + 2.7f * j, 0)), out);
    if (k > 0 && k < 1 && i % 4 == 1) // men on the wall, a pole beside it
      mason(f, add(mad(m, out, -.9f), v3(0, y - m.y, 0)), i + id * 9);
    if (i % 3 == 0) { // a pole, and boards from it to the next one
      int next = i + 3 < n ? i + 3 : n;
      V p, q, p_out, q_out;
      float hi = wall_pole(from, to, crest, n, i, &p, &p_out), hi_q = wall_pole(from, to, crest,
          n, next, &q, &q_out);
      if (hi > 0)
        pole_at(f, p, mul(p_out, -1), hi, clamp(hi / 2, 0, 1));
      if (next == n && hi_q > 0)
        pole_at(f, q, mul(q_out, -1), hi_q, clamp(hi_q / 2, 0, 1));
      for (int j = 0; j < 4; j++)
        if (2.7f * j + 1.5f < fminf(hi, hi_q) - 1) {
          V up = v3(0, 2.7f * j + 1.5f, 0), P = add(p, up), Q = add(q, up);
          put4(f, P, Q, mad(Q, q_out, -1.2f), mad(P, p_out, -1.2f), top, boards);
          rod(f, P, Q, .10f, boards);
        }
    }
    if (k < 1 || fall > .05f)
      continue;
    merlons(f, mad(D, out, -.3f), mad(C, out, -.3f), 1.4f * rise(born + 2.8f, .3f), .3f, fine);
    if (i % 2)
      slit(f, add(m, v3(0, h * .5f, 0)), out, .17f, 1.5f, 1000 + id * 32 + i);
    if (id == 2 || id == 5) { // a roof over the walk
      float r = rise(ROOFS + .2f + .025f * i, .4f) * (now.T > WAKES ? 1 - decay(i / 3 + id) : 1);
      if (r > 0) {
        V eave = v3(0, 2.7f * r, 0), ridge = v3(0, 4.2f * r, 0);
        out4(f, add(mad(D, out, .4f), eave), add(mad(C, out, .4f), eave),
            add(mad(C, out, -1.f), ridge), add(mad(D, out, -1.f), ridge), m, tiles);
        out4(f, add(mad(D, out, -2.6f), eave), add(mad(C, out, -2.6f), eave),
            add(mad(C, out, -1.f), ridge), add(mad(D, out, -1.f), ridge), m, tiles);
        rod(f, D, add(D, eave), .14f, wood);
      }
    }
    if (i % 6 == 3) // a pilaster runs down to the rock
      stand(f, v3(m.x + out.x * .5f, low, m.z + out.z * .5f), .8f, y - low - 2.4f, .9f,
          atan2f(out.x, out.z), upright);
  }
}

// ---- houses in the yard -------------------------------------------------------------------------
// the same window in a wall that stands only `room` above its sill
static void slit_in(Frame *f, V o, V n, float w, float h, int id, float room) {
  if (room >= h + w) {
    slit(f, o, n, w, h, id);
    return;
  }
  if (room < .1f)
    return;
  float low = fminf(room, h), up = (room - low) / w;
  V u = v3(-n.z, 0, n.x), a = mad(mad(o, n, .10f), u, -w), b = mad(mad(o, n, .10f), u, w),
    top = v3(0, low, 0), in = mul(n, .06f), t = v3(0, room, 0), m = mul(add(a, b), .5f);
  Part dark = {CASTLE_DARK, GRAIN_Y, 1 + (id & 8191), 0};
  put4(f, mad(a, u, -.25f), mad(b, u, .25f), add(mad(b, u, .25f), top), add(mad(a, u, -.25f), top),
      n, fine);
  put4(f, add(a, in), add(b, in), add(add(b, top), in), add(add(a, top), in), n, dark);
  if (up > 0)
    put4(f, add(add(a, top), in), add(add(b, top), in), add(add(mix(b, m, up), t), in),
        add(add(mix(a, m, up), t), in), n, dark);
}
// how high the piece i of its twelve stands; the last stones settle just after the last course has
// begun
static float hall_wall(float h, float born, int i) {
  float n = ceilf(h / 1.3f), c = clamp((now.T - born) / 1.6f, 0, 1.2f) * n - i / 12.f,
        whole = floorf(c);
  return c >= n ? h : c <= 0 ? 0 : clamp(1.3f * (whole + smooth(0, .25f, c - whole)), 0, h);
}
static V on_hall_wall(V o, V x, V z, float hx, float hz, int i) {
  int s = i & 1 ? 1 : -1;
  return i < 8 ? mad(mad(o, x, s * (hx - .45f)), z, (i / 2 * 2 - 3) * hz / 4)
               : mad(mad(o, z, s * (hz - .45f)), x, (i / 2 * 2 - 9) * hx / 2);
}
// ridge along its own z
static void hall(Frame *f, V o, float hx, float hz, float h, float roof, float turn, float born,
    float roofed, int stepped, Part tile, int id) {
  float k = clamp((now.T - born) / 1.6f, 0, 1), fall = decay(id + 60);
  if (k <= 0)
    return;
  float y = courses(h, 1.3f, k), r = rise(roofed, .5f) * (1 - fall);
  V x = aside(turn), z = ahead(turn), up = v3(0, 1, 0);
  o.y -= 1.5f;
  // the joists come one after the other
  const float timbers = smooth(born + 1.6f, born + 1.9f, now.T);
  if (timbers < 1) { // four walls, open above, their edge uneven
    for (int i = 0; i < 12; i++) {
      float q = hall_wall(h, born, i) + 1.5f;
      V c = on_hall_wall(o, x, z, hx, hz, i);
      if (i < 8)
        stand(f, c, .45f, q, hz / 4, turn, stone);
      else
        stand(f, c, hx / 2, q, .45f, turn, stone);
      if (i % 5 == 1)
        mason(f, add(c, v3(0, q, 0)), i + id * 5);
    }
  } else
    stand(f, o, hx, y + 1.5f - fall * h * .3f, hz, turn, stone);
  int n = (int)(hz / 2.6f);
  for (int s = -1; s <= 1; s += 2) {
    for (int i = 0; i < n; i++)
      for (int q = 0; q < (h > 9 ? 2 : 1); q++)
      {
        // the lower of the pieces of wall it lies in
        float at_ = (i + .5f) / n * 4, sill = h * (q ? .22f : .62f), wall = 1e9f;
        for (int e = -1; timbers < 1 && e <= 1; e += 2)
          wall = fminf(
              wall, hall_wall(h, born, 2 * (int)clamp(at_ + e * 1.6f / hz, 0, 3.9f) + (s > 0)));
        slit_in(f,
            add(mad(mad(o, x, s * hx), z, hz * ((i + .5f) / n * 2 - 1)), v3(0, 1.5f + sill, 0)),
            mul(x, s), .55f, 1.8f, 2000 + id * 64 + i * 4 + q * 2 + (s > 0), wall - sill);
      }
    for (int i = -1; i <= 1; i += 2)
      slit_in(f, add(mad(mad(o, z, s * hz), x, i * hx * .45f), v3(0, 1.5f + h * .6f, 0)), mul(z, s),
          .55f, 1.8f, 2600 + id * 4 + (i > 0),
          timbers < 1 ? hall_wall(h, born, (i > 0 ? 10 : 8) + (s > 0)) - h * .6f : 1e9f);
    V e = add(mad(o, z, s * hz), v3(0, h + 1.5f, 0)); // the gable
    float g = rise(roofed - .5f, .4f) * (1 - fall) * roof;
    if (stepped && fall <= .5f && g > 0)
      for (int i = 0; i < 6; i++)
        stand(f, add(e, v3(0, g * i / 6.f, 0)), hx * (1 - i / 6.f) + .3f, g / 6 + .8f, .5f, turn,
            fine);
    else if (fall <= 0 && r < 1) // the gable goes up with the cover
      put4(f, mad(e, x, -hx), mad(e, x, hx), mix(mad(e, x, hx), mad(e, up, roof), r),
          mix(mad(e, x, -hx), mad(e, up, roof), r), mul(z, s), stone);
    else
      put(f, mad(e, x, -hx), mad(e, x, hx), mad(e, up, roof * r), mul(z, s), stone);
  }
  V e = add(o, v3(0, h + 1.5f, 0));
  float bare = rise(roofed - .45f, .3f) * (1 - fall); // rafters, then tiles
  // until the tiles lie: one looks down between the joists; boards go over them from one end to the
  // other
  if (r < 1 && fall <= 0 && timbers > 0) {
    V in_x = mul(x, hx - .9f), in_z = mul(z, hz - .9f), top = mad(e, up, .06f),
      to = mul(in_z, 2 * timbers - 1);
    put4(f, sub(sub(top, in_x), in_z), sub(add(top, in_x), in_z), add(add(top, in_x), to),
        add(sub(top, in_x), to), up, hollow);
    int joists = (int)(hz / .9f),
        laid =
            (int)(joists * clamp((now.T - born - 1.6f) / fmaxf(.5f, roofed - born - 1.9f), 0, 1));
    for (int i = 0; i < joists && i < timbers * joists; i++) {
      V m = mad(top, z, (hz - 1.1f) * (2.f * i / (joists - 1) - 1));
      rod(f, add(mad(m, x, .3f - hx), v3(0, .12f, 0)),
          add(mad(m, x, lerp(.3f - hx, hx - .3f, clamp(timbers * joists - i, 0, 1))),
              v3(0, .12f, 0)),
          .17f, wood);
      if (i < laid)
        for (int q = 0; q < 4; q++) // some still missing
          if (rnd(id * 40 + i, q, 788) < .82f) {
            V b = add(mad(m, x, (hx - .9f) * (q * .5f - .75f)), v3(0, .36f, 0)),
              w = mul(x, (hx - .9f) * .24f), l = mul(z, .84f + .3f * rnd(i, q, 789));
            put4(f, sub(sub(b, w), l), sub(add(b, w), l), add(add(b, w), l), add(sub(b, w), l), up,
                boards);
          }
    }
    if (bare <= 0 && timbers >= 1)
      for (int i = 0; i < 3; i++) // the masons step from the walls onto the joists
        // each on a joist
        mason(f,
            mix(add(on_hall_wall(o, x, z, hx, hz, 5 * i + 1), v3(0, h + 1.5f, 0)),
                add(mad(mad(top, x, hx * (.9f * rnd(id, i, 790) - .45f)), z,
                        (hz - 1.1f) * (2.f * (int)(joists * (.18f + .3f * i)) / (joists - 1) - 1)),
                    v3(0, .32f, 0)),
                smooth(born + 1.9f, born + 2.4f, now.T)),
            5 * i + 1 + id * 5);
  }
  for (int i = 0; i <= n && r < 1 && bare > 0; i++)
    for (int s = -1; s <= 1; s += 2)
      rod(f, mad(mad(e, x, s * hx), z, hz * (2.f * i / n - 1)),
          mad(mad(e, z, hz * (2.f * i / n - 1)), up, roof * bare), .14f, boards);
  if (r <= .01f)
    return;
  float w = hx + .5f, l = hz + (stepped ? 0 : .5f);
  for (int s = -1; s <= 1; s += 2) {
    V a = mad(mad(e, x, s * w), z, -l), b = mad(mad(e, x, s * w), z, l),
      c = mad(mad(e, z, l), up, roof * r), d = mad(mad(e, z, -l), up, roof * r);
    const int lies = fall > 0 || r >= 1; // before that its cover goes up the rafters from the eaves
    if (!lies)
      c = mix(b, mad(mad(e, z, l), up, roof), r), d = mix(a, mad(mad(e, z, -l), up, roof), r);
    out4(f, a, b, c, d, e, tile);
    for (int i = 0; i < n / 2 && (lies || r > .8f); i++) { // dormers
      V m = mad(mad(mad(e, x, s * w * .66f), z, l * ((i + .5f) / (n / 2) * 2 - 1)), up,
            roof * r * .32f),
        t = mad(m, up, lies ? 2.2f : 2.2f * smooth(.8f, 1, r)),
        g = mad(mad(t, x, -s * w * .4f), up, .2f);
      put(f, mad(m, z, -.7f), mad(m, z, .7f), t, mul(x, s),
          (Part){CASTLE_DARK, 0, 2900 + id * 8 + i, 0});
      out3(f, mad(m, z, -.9f), mad(t, up, .25f), g, m, tile);
      out3(f, mad(m, z, .9f), mad(t, up, .25f), g, m, tile);
    }
  }
  // a chimney
  stand(f, add(mad(mad(e, x, .3f * hx), z, .5f * hz), v3(0, roof * .55f * r, 0)), .6f,
      roof * .62f * r, .6f, turn, fine);
}
// square, 30 m to the battlements, a steep hipped roof between four corner turrets
static void keep(Frame *f) {
  const V o = v3(-17, ROCK_TOP - 1, 1);
  const float turn = .22f, w = 7.6f, d = 7, h = 31, born = at(19, 3), takes = 4.2f;
  float k = clamp((now.T - born) / takes, 0, 1), rot = decay(3), low = zipped(h, 1.4f, k, 1);
  if (k <= 0)
    return;
  V x = aside(turn), z = ahead(turn), top = v3(0, 1, 0);
  for (int e = 0; e < 4; e++) { // each side in five pieces, so that the courses run round
    V n = e == 0   ? z
          : e == 1 ? x
          : e == 2 ? mul(z, -1)
                   : mul(x, -1),
      u = e == 0   ? x
          : e == 1 ? mul(z, -1)
          : e == 2 ? mul(x, -1)
                   : z;
    float W = e & 1 ? d : w, D = e & 1 ? w : d;
    V m = mad(o, n, D);
    for (int i = 0; i < 5; i++) {
      float y = zipped(h, 1.4f, k, (e * 5 + i + 1) / 20.f) -
                rot * h * tooth(norm(add(mul(n, D), mul(u, W * (i * .4f - .8f)))), 6);
      V a = mad(m, u, W * (i * .4f - 1)), b = mad(m, u, W * (i * .4f - .6f)), up = v3(0, y, 0),
        in = mul(n, -1.8f);
      put4(f, a, b, add(b, up), add(a, up), n, upright);
      for (int j = 0; j < 9; j++)
        if (j * 3.1f + 6.5f < y - 1 && rnd(e * 5 + i, j, 745) > .35f)
          putlog(f, add(mix(a, b, .5f), v3(0, 6 + 3.1f * j, 0)), n);
      if (k < 1 || rot > 0) {
        put4(f, add(a, up), add(b, up), add(add(b, up), in), add(add(a, up), in), top, fine);
        put4(
            f, add(a, in), add(b, in), add(add(b, up), in), add(add(a, up), in), mul(n, -1), stone);
        put4(f, a, add(a, up), add(add(a, up), in), add(a, in), mul(u, -1), fine);
        put4(f, b, add(b, up), add(add(b, up), in), add(b, in), u, fine);
        if (rot <= 0 && i & 1)
          mason(f, add(mad(a, n, -.9f), up), e * 5 + i);
      }
    }
    float foot = 4.5f * fminf(1, 6 * k);
    put4(f, mad(mad(m, n, 1.4f), u, -W - 1.4f), mad(mad(m, n, 1.4f), u, W + 1.4f),
        add(mad(m, u, W), v3(0, foot, 0)), add(mad(m, u, -W), v3(0, foot, 0)),
        norm(mad(n, top, .3f)), foot_stone);
    for (int q = 0; q < 3; q++) // windows
      if (low > 11.5f + 7 * q && rot * noise(e * 2.f, 1, 743) < .3f)
        for (int s = -1; s <= 1; s++)
          if (q != 1 || s)
            slit(f, add(mad(m, u, s * W * (q == 2 ? .52f : .45f)), v3(0, 8.6f + 7 * q, 0)), n,
                q == 2 ? .62f : .42f, 2.2f, 3000 + e * 16 + q * 4 + s);
    if (k >= 1 && rot <= 0) { // corbelled battlements
      float up = rise(born + takes, .35f);
      V a = add(mad(mad(m, n, .8f), u, -W - .8f), v3(0, h - 1.4f, 0)),
        b = add(mad(mad(m, n, .8f), u, W + .8f), v3(0, h - 1.4f, 0)), hi = v3(0, 1.8f * up, 0);
      put4(f, a, b, add(b, hi), add(a, hi), n, fine);
      put4(f, a, b, mad(b, n, -.8f), mad(a, n, -.8f), v3(0, -1, 0), fine);
      for (int i = 0; i < 8; i++)
        stand(f, add(mad(mad(m, n, .3f), u, W * ((i + .5f) / 4 - 1)), v3(0, h - 2.8f, 0)), .25f,
            1.4f, .45f, atan2f(n.x, n.z), fine);
      merlons(f, mad(add(a, hi), n, -.3f), mad(add(b, hi), n, -.3f), 1.4f * up, .3f, fine);
    }
    // poles and boards before two of its sides
    float cage = 1 - ease(born + takes + .2f, born + takes + .8f);
    if (e != 1 && cage > 0 && rot <= 0)
      for (int i = 0; i < 6; i++) {
        float hi = (zipped(h, 1.4f, k, .5f) + 4.5f) * cage;
        V p = mad(mad(m, n, 2.1f), u, W * (i * .4f - 1));
        rod(f, p, add(p, v3(0, hi + rnd(i, e, 746), 0)), .11f, wood);
        for (int j = 1; j * 3.1f < hi && i < 5; j++)
          if (rnd(i, j * 4 + e, 747) > .25f) {
            V P = add(p, v3(0, 3.1f * j, 0)), Q = mad(P, u, W * .4f);
            put4(f, P, Q, mad(Q, n, -1.2f), mad(P, n, -1.2f), top, boards);
            rod(f, P, Q, .11f, boards);
            if (rnd(i, j * 4 + e, 748) > .6f && 3.1f * (j + 1) < hi)
              rod(f, P, mad(add(Q, v3(0, 3.1f, 0)), u, 0), .07f, wood);
          }
      }
  }
  if (rot > 0) { // a birch has found a place up there
    float g = ease(109, 111);
    V p = add(o, v3(1.5f, h * .62f, -1));
    rod(f, add(p, v3(0, -8, 0)), add(p, v3(.4f, 7 * g, .2f)), .18f, wood);
    p.y -= sunk;
    for (int i = 0; i < 6 && g > .1f; i++)
      lump(f, add(p, v3(1.7f * cosf(i * 2.1f), (4 + 1.1f * i) * g, 1.7f * sinf(i * 2.1f))),
          (2.1f - .2f * i) * g, 1, .4f, i, i, v3(0, 1, 0), 8, 5, (Part){CASTLE_LEAF, 0, i, 0});
    return;
  }
  float turrets = rise(born + takes + .2f, .4f), roof = rise(ROOFS, .55f);
  for (int i = 0; i < 4 && turrets > 0; i++) {
    V c =
        add(add(o, add(mul(x, (i & 1 ? 1 : -1) * (w + .3f)), mul(z, (i & 2 ? 1 : -1) * (d + .3f)))),
            v3(0, h - 5, 0));
    for (int q = 0; q < 8; q++) {
      V u = turned(q * .785398f), v = turned((q + 1) * .785398f), up = v3(0, 10 * turrets, 0);
      out4(f, mad(c, u, 1.9f), mad(c, v, 1.9f), add(mad(c, v, 1.9f), up), add(mad(c, u, 1.9f), up),
          c, upright);
      out3(f, mad(c, u, 1.9f), mad(c, v, 1.9f), add(c, v3(0, -3.4f * turrets, 0)),
          add(c, v3(0, 1, 0)), upright);
    }
    crown(f, add(c, v3(0, 10 * turrets, 0)), 2.5f, 7.5f * rise(ROOFS + .15f + .15f * i, .4f), .22f,
        8, slate);
    flag(f, add(c, v3(0, 17.2f, 0)), 3, rise(ROOFS + 1.4f + .15f * i, .35f), 30 + i);
  }
  if (roof > 0) {
    V e = add(o, v3(0, h + .3f, 0)), hi = add(e, v3(0, 12.5f * roof, 0)), r0 = mad(hi, x, -3),
      r1 = mad(hi, x, 3);
    V a = add(e, add(mul(x, -w + 1), mul(z, -d + 1))),
      b = add(e, add(mul(x, w - 1), mul(z, -d + 1))), c = add(e, add(mul(x, w - 1), mul(z, d - 1))),
      g = add(e, add(mul(x, -w + 1), mul(z, d - 1)));
    out4(f, a, b, r1, r0, e, slate);
    out4(f, g, c, r1, r0, e, slate);
    out3(f, a, g, r0, e, slate);
    out3(f, b, c, r1, e, slate);
    flag(f, r0, 6, rise(ROOFS + 1.25f, .4f), 41);
    flag(f, r1, 4, rise(ROOFS + 1.4f, .4f), 40);
  } else
    hoist(
        f, add(o, v3(0, zipped(h, 1.4f, k, .5f) - 1, 0)), 1.25f, born + .4f, ROOFS - .4f, 9.4f, 5);
}

// ---- the works on the west face, 18.4 to 21.1: supply before the walls rise ---------------------
enum { FACE_A = 24, FACE_Y = 14, WAY = 26 };
// how far out the rock is, every 5 degrees from 190 on, every sixth metre up
static float face[FACE_A][FACE_Y];
static V carts_way[WAY + 1];       // the timber road that climbs round the foot
static V on_face(float degrees, float y, float out) {
  float a = clamp((degrees - 190) / 5, 0, FACE_A - 1.01f), b = clamp(y / 6, 0, FACE_Y - 1.01f),
        u = a - floorf(a), v = b - floorf(b);
  int i = (int)a, k = (int)b;
  float r =
      lerp(lerp(face[i][k], face[i + 1][k], u), lerp(face[i][k + 1], face[i + 1][k + 1], u), v) +
      out;
  V d = turned(degrees * .0174533f);
  return v3(d.x * r, y, d.z * r);
}
static void find_face(void) {
  for (int i = 0; i < FACE_A; i++) {
    V d = turned((190 + 5 * i) * .0174533f);
    float r = 130;
    for (int k = 0; k < FACE_Y; k++) { // from the foot up, inwards
      while (r > 30 && ground_at(d.x * r, d.z * r) < k * 6.f)
        r -= .5f;
      face[i][k] = r;
    }
  }
  for (int i = 0; i <= WAY; i++) {
    float u = (float)i / WAY, a = lerp(204, 292, u), y = lerp(5, 27, u), r = 0;
    for (int q = -2; q <= 2; q++) { // it does not follow every edge of the rock
      V p = on_face(a + 4 * q, y, 0);
      r = fmaxf(r, sqrtf(p.x * p.x + p.z * p.z) - 1.2f * (q < 0 ? -q : q));
    }
    V d = turned(a * .0174533f);
    carts_way[i] = v3(d.x * (r + 2.6f), y, d.z * (r + 2.6f));
  }
}
static V on_way(float u) {
  float k = clamp(u, 0, .999f) * WAY;
  int i = (int)k;
  return mix(carts_way[i], carts_way[i + 1], k - i);
}
static void ox_cart(Frame *f, float u, int id) { // two oxen, a cart, a block on it, a man beside
  V o = on_way(u), d = norm(sub(on_way(u + .02f), on_way(u - .02f))), side = norm(v3(d.z, 0, -d.x)),
    up = v3(0, 1, 0);
  float turn = atan2f(d.x, d.z);
  stand(f, add(o, v3(0, 1.f, 0)), 1.f, .25f, 1.9f, turn, boards);
  stand(f, add(o, v3(0, 1.25f, 0)), .8f, 1.2f, 1.2f, turn, fine);
  for (int s = -1; s <= 1; s += 2) {
    V hub = add(mad(o, side, 1.15f * s), v3(0, .95f, 0));
    for (int i = 0; i < 8; i++) {
      float a = i * .7854f + u * 60, b = a + .7854f;
      V p = add(mul(d, cosf(a)), mul(up, sinf(a))), q = add(mul(d, cosf(b)), mul(up, sinf(b)));
      rod(f, mad(hub, p, .9f), mad(hub, q, .9f), .10f, wood);
      if (i < 4)
        rod(f, mad(hub, p, -.9f), mad(hub, p, .9f), .06f, wood);
    }
    V ox = add(mad(mad(o, d, 4.6f), side, .75f * s), v3(0, .1f * sinf(now.T * 7 + s + id), 0));
    stand(f, add(ox, v3(0, .75f, 0)), .42f, .95f, 1.15f, turn, wood);
    stand(f, add(mad(ox, d, 1.45f), v3(0, 1.05f, 0)), .24f, .6f, .38f, turn, wood);
    for (int e = -1; e <= 1; e += 2) {
      V leg = mad(ox, d, .85f * e);
      rod(f, add(leg, v3(0, .8f, 0)), mad(leg, d, .3f * e * sinf(now.T * 7 + s)), .13f, wood);
    }
  }
  rod(f, add(mad(o, d, 1.8f), v3(0, 1.1f, 0)), add(mad(o, d, 5.4f), v3(0, 1.5f, 0)), .09f, boards);
  mason(f, mad(mad(o, d, 3), side, id & 1 ? 1.9f : -1.9f), id);
}
// a scaffold that clings to the rock, floor by floor
static void climber(Frame *f, float a, float low, float born, float gone, int id) {
  float top = rim_at(a, 0).y + 1.5f, up = low + (top - low) * ease(born, born + 1.5f),
        down = lerp(top, low, ease(gone, gone + 1));
  up = now.T > gone ? fminf(up, down) : up;
  const float storey = 3.6f, half = 4.2f * 57.3f / 62; // half its width, in degrees
  for (int j = 0; low + j * storey < up - .3f; j++) {
    float y0 = low + j * storey, y1 = fminf(y0 + storey, up);
    for (int i = -1; i <= 1; i++) {
      V p = on_face(a + i * half, y0, 2.7f), q = on_face(a + i * half, y1, 2.7f),
        in = on_face(a + i * half, y0, -.4f);
      rod(f, j ? p : v3(p.x, fminf(p.y, ground_at(p.x, p.z)), p.z),
          add(q, v3(0, y1 >= up - .01f ? 1.4f : 0, 0)), .17f, wood);
      rod(f, mad(p, norm(sub(p, in)), .8f), in, .13f, wood); // the beam in the rock
      if (i == 1)
        continue;
      V r = on_face(a + (i + 1) * half, y0, 2.7f), r_in = on_face(a + (i + 1) * half, y0, .5f),
        p_in = on_face(a + i * half, y0, .5f), r1 = on_face(a + (i + 1) * half, y1, 2.7f);
      put4(f, p, r, r_in, p_in, v3(0, 1, 0), boards);
      rod(f, p, r, .16f, boards);
      rod(f, add(p, v3(0, 1.1f, 0)), add(r, v3(0, 1.1f, 0)), .07f, wood);
      if ((j + i) & 1) // ladders and braces, one flight after the other
        for (int s = 0; s < 2; s++)
          rod(f, mix(p, r, .15f + .1f * s), mix(q, r1, .7f + .1f * s), .07f, boards);
      else
        rod(f, r, q, .08f, wood);
      if (rnd(j, i, 770 + id) > .45f) {
        V man = mix(mix(p, r, rnd(j, i, 771 + id)), p_in, .4f);
        float rock_ = ground_at(man.x, man.z);
        // a rib of the rock may come through the boards: nobody stands in it
        for (int s = 0; s < 4; s++)
          rock_ =
              fmaxf(rock_, ground_at(man.x + .7f * ((s & 1) * 2 - 1), man.z + .7f * ((s & 2) - 1)));
        if (rock_ < man.y + .3f)
          mason(f, man, j * 5 + i + id);
      }
    }
  }
}
// The cranes on the edge of the west face. Each arm reaches so far out that its ropes hang plumb
// and free: down to a ledge, where a stage of boards takes the stones that come up
enum { CRANES = 6 };
static const float crane_turn[CRANES] = {252, 299, 246, 258, 275, 293};
// from the foot of the crane; height of the stage
static float crane_arm[CRANES], crane_low[CRANES];
static float stage_level(V o, V out) { // over the highest rock below the stage
  float y = 0;
  for (int i = -3; i <= 3; i++)
    for (int j = -2; j <= 2; j++) {
      V p = mad(mad(o, out, .9f * j), v3(out.z, 0, -out.x), .9f * i);
      y = fmaxf(y, ground_at(p.x, p.z));
    }
  return y + .5f;
}
static void find_cranes(void) {
  for (int i = 0; i < CRANES; i++) {
    V o = rim_at(crane_turn[i], 1.5f), out = norm(v3(o.x, 0, o.z));
    float best = 1e9f;
    for (float arm = 7; arm <= 12; arm += .5f) {
      float y = stage_level(mad(o, out, arm), out);
      if (y < best - 1.5f)
        best = y, crane_arm[i] = arm, crane_low[i] = y;
    }
  }
}
static void stage(Frame *f, V o, V out, V side, float k, int id) { // boards on posts, stones, a man
  float turn = atan2f(out.x, out.z);
  stand(f, sub(o, v3(0, .25f * k, 0)), 3 * k, .25f * k, 1.9f * k, turn, boards);
  for (int i = 0; i < 4; i++) {
    V p = mad(mad(o, side, (i & 1 ? 2.7f : -2.7f) * k), out, (i & 2 ? 1.6f : -1.6f) * k);
    float g = ground_at(p.x, p.z) - .6f;
    if (g > o.y - 9)
      rod(f, v3(p.x, g, p.z), sub(p, v3(0, .2f, 0)), .13f, wood);
    else // back to the rock
      rod(f, sub(p, v3(0, .2f, 0)), add(mad(p, out, -3.4f), v3(0, -4, 0)), .13f, wood);
  }
  stand(f, mad(o, out, -1.2f), .7f * k, .8f * k, .5f * k, turn + .2f, fine);
  if (k >= 1)
    mason(f, mad(mad(o, side, 2.6f), out, -.8f), id + 50);
}
// a beam over the edge, two crates on one rope: stones go up, the empty one comes down
static void lift(Frame *f, int id, float born, float gone) {
  float k = life(born, .35f, gone, .4f);
  if (k <= 0)
    return;
  V o = rim_at(crane_turn[id], 1.5f), out = norm(v3(o.x, 0, o.z)), side = v3(out.z, 0, -out.x);
  V tip = add(mad(o, out, crane_arm[id] * k), v3(0, 6.6f * k, 0)), pen = mulv(v3(.40f, .28f,
      .24f), f->lit[1]);
  V tail = add(mad(o, out, -4.5f), v3(0, 2.4f * k, 0)), mast = add(o, v3(0, 7.6f * k, 0));
  for (int s = -1; s <= 1; s += 2) {
    rod(f, mad(o, side, 1.6f * s), add(o, v3(0, 4.2f * k, 0)), .20f, wood);
    rod(f, add(mad(o, out, -4), mul(side, .9f * s)), add(o, v3(0, 4.2f * k, 0)), .16f, wood);
  }
  rod(f, tail, tip, .20f, boards);
  rod(f, add(o, v3(0, 3.6f * k, 0)), mast, .16f, wood); // the mast holds the arm with two stays
  rod(f, mast, tip, .06f, wood), rod(f, mast, tail, .06f, wood);
  // the bar with two pulleys
  rod(f, mad(tip, side, -1.8f * k), mad(tip, side, 1.8f * k), .15f, wood);
  mason(f, mad(o, out, -3), id + 40);
  V below = mad(o, out, crane_arm[id]);
  below.y = crane_low[id];
  stage(f, below, out, side, k, id);
  float c = (now.T - born) / 1.25f + .23f * id, trip = floorf(c), u = smooth(.12f, .88f, c - trip);
  float full = smooth(0, .1f, c - trip) * smooth(1, .9f, c - trip);
  float runs = smooth(born + .3f, born + .9f, now.T) * smooth(gone, gone - .6f, now.T);
  for (int s = 0; s < 2; s++) { // two on one rope: one up, one down
    // its stones are laid in below and taken out above, behind its boards
    int rises = ((int)trip + s) % 2 == 0;
    float high = tip.y - 2.9f * k, y = lerp(high, lerp(below.y, high, rises ? u : 1 - u), runs);
    V bar = mad(tip, side, (s ? 1.5f : -1.5f) * k), p = v3(bar.x, y, bar.z);
    stand(f, sub(bar, v3(0, .4f * k, 0)), .12f * k, .5f * k, .26f * k, atan2f(out.x, out.z), wood);
    line(f, sub(bar, v3(0, .3f * k + sunk, 0)), sub(add(p, v3(0, 2.4f * k, 0)), v3(0, sunk, 0)),
        .12f, pen, (Pen){.min = 1.1f, .fade = .02f});
    float turn = .4f * sinf(now.T * 2 + id);
    stand(f, p, .85f * k, 1.f * k, .85f * k, turn, boards);
    if (rises)
      stand(f, add(p, v3(0, .1f * k, 0)), .62f * k, (.85f + .6f * full) * k, .55f * k, turn, fine);
    for (int q = 0; q < 4; q++)
      rod(f, add(p, v3(q & 1 ? .7f : -.7f, 1.f * k, q & 2 ? .7f : -.7f)),
          add(p, v3(0, 2.4f * k, 0)), .05f, wood);
  }
}
static void works(Frame *f) {
  const float start = at(18, 4), gone = 48.6f;
  if (now.T < start - .85f || now.T > gone + 1.6f)
    return;
  float built = ease(start - .8f, start + .7f) * (1 - ease(gone, gone + 1.2f)) * WAY;
  for (int i = 0; i < WAY && i < built; i++) { // the road on its trestles
    float k = clamp(built - i, 0, 1);
    V a = carts_way[i], b = mix(a, carts_way[i + 1], k), d = norm(sub(carts_way[i + 1], a)),
      n = mul(norm(v3(d.z, 0, -d.x)), 2.3f), low = v3(0, -.35f, 0);
    put4(f, add(a, n), add(b, n), sub(b, n), sub(a, n), v3(0, 1, 0), boards);
    for (int s = -1; s <= 1; s += 2) {
      V p = mad(a, n, s), q = mad(b, n, s), foot = v3(p.x, ground_at(p.x, p.z) - .4f, p.z);
      put4(f, p, q, add(q, low), add(p, low), mul(norm(n), s), boards);
      rod(f, add(p, v3(0, 1, 0)), add(q, v3(0, 1, 0)), .08f, wood);
      rod(f, p, add(p, v3(0, 1, 0)), .08f, wood);
      if (foot.y < p.y - .3f)
        rod(f, foot, p, .19f, wood);
    }
    V p = mad(a, n, 1), q = mad(carts_way[i + 1], n, 1), foot = v3(p.x, ground_at(p.x, p.z), p.z);
    if (k >= 1 && foot.y < p.y - 2)
      rod(f, foot, q, .11f, wood);
  }
  for (int i = 0; i < 5; i++) { // carts go up one behind the other
    float u = .02f + .19f * i + .055f * (now.T - start);
    if (u < .97f && u * WAY + 2 < built)
      ox_cart(f, u, i);
  }
  for (int i = 0; i < 16; i++) { // and men with loads on their backs
    float u = rnd(i, 1, 775) + (i & 1 ? .05f : -.05f) * (now.T - start);
    u -= floorf(u);
    if (u * WAY + 1 < built)
      mason(f, add(on_way(u), v3(.8f * sinf(i * 9.f), 0, .8f * cosf(i * 9.f))), i + 60);
  }
  climber(f, 212, 6, start - .8f, gone - .2f, 0);
  climber(f, 238, 14, start - .5f, gone, 9);
  climber(f, 284, 25, start - .1f, gone + .1f, 18);
  static const float later[CRANES] = {0, .3125f, .15f, .47f, .625f, .78f};
  for (int i = 0; i < CRANES; i++)
    lift(f, i, start - .2f + later[i], gone - .5f + .1f * i);
}

static int in_a_house(V p) { // or in its walls
  // keep and halls: x, z, turn, half sizes
  static const float house_[5][5] = {{-17, 1, .22f, 7.6f, 7}, {20, -25, 1.42f, 6, 15},
      {-37, 17, .62f, 4, 9}, {8, 27, 1.72f, 3.8f, 8}, {39, 2, .1f, 3.6f, 8}};
  for (int i = 0; i < 5; i++) {
    V d = v3(p.x - house_[i][0], 0, p.z - house_[i][1]);
    if (fabsf(dot(d, aside(house_[i][2]))) < house_[i][3] + .8f &&
        fabsf(dot(d, ahead(house_[i][2]))) < house_[i][4] + .8f)
      return 1;
  }
  return 0;
}
// what masons need: piles of stone, timber, a lime pit, huts with awnings, men who carry
static void yard(Frame *f) {
  float gone = ease(ROOFS - .3f, ROOFS + 1.2f);
  if (now.T < 45.6f || gone >= 1)
    return;
  static const float place[14][3] = {{-34, -14, .3f}, {-6, -22, 1.1f}, {4, 14, .2f}, {-26, 25, .8f},
      {24, 20, .4f}, {30, -8, 1.3f}, {-42, 2, .1f}, {10, -8, .7f}, {-4, 32, .5f}, {42, 16, 1.2f},
      {-20, -26, .2f}, {18, 6, 1.f}, {-30, 12, .4f}, {38, -16, .9f}};
  for (int i = 0; i < 14; i++) {
    float k = rise(45.7f + .21f * i, .35f) * (1 - gone), t = place[i][2];
    if (k <= 0)
      continue;
    V o = on_ground(place[i][0], place[i][1], 0), x = aside(t), z = ahead(t);
    if (i % 4 == 0) // cut stones, three layers, the top one half used up
      for (int q = 0; q < 14; q++) {
        int l = q < 6 ? 0 : q < 11 ? 1 : 2, n = q < 6 ? q : q < 11 ? q - 6 : q - 11;
        stand(f,
            add(mad(mad(o, x, (n % 3 - 1) * 1.7f + .4f * l), z, (n / 3 - .5f) * 1.2f),
                v3(0, .9f * l * k, 0)),
            .75f, .85f * k, .52f, t + .1f * (rnd(q, i, 760) - .5f), fine);
      }
    else if (i % 4 == 1) // trunks
      for (int q = 0; q < 9; q++) {
        int l = q < 5 ? 0 : q < 8 ? 1 : 2, n = q < 5 ? q : q < 8 ? q - 5 : 0;
        V c = add(mad(o, x, (n - (4 - l) / 2.f) * .8f), v3(0, (.4f + .7f * l) * k, 0));
        rod(f, mad(c, z, -4), mad(c, z, 4 + rnd(q, i, 761)), .34f * k, q % 3 ? boards : wood);
      }
    else if (i % 4 == 2) { // an awning on four posts, the bench under it
      V e = add(o, v3(0, 2.7f * k, 0));
      for (int q = 0; q < 4; q++) {
        V p = mad(mad(o, x, q & 1 ? 2.6f : -2.6f), z, q & 2 ? 2 : -2);
        rod(f, p, add(p, v3(0, 2.7f * k, 0)), .1f, wood);
      }
      for (int q = 0; q < 6; q++) {
        V a = mad(e, x, -3.f + q), b = mad(a, x, 1);
        for (int s = -1; s <= 1; s += 2)
          put4(f, mad(a, z, 2.4f * s), mad(b, z, 2.4f * s), add(b, v3(0, 1.4f * k, 0)),
              add(a, v3(0, 1.4f * k, 0)), norm(mad(mul(z, s), v3(0, 1, 0), 1.6f)),
              q & 1 ? (Part){CASTLE_FLAG, GRAIN_Y, i & 4 ? 1 : 0, 0} : fine);
      }
      stand(f, o, 1.6f, 1 * k, .6f, t, boards);
    } else { // the lime pit, white
      for (int q = 0; q < 8; q++) {
        V a = mad(o, turned(q * .785f), 2.4f), b = mad(o, turned(q * .785f + .785f), 2.4f);
        rod(f, add(a, v3(0, .3f, 0)), add(b, v3(0, .3f, 0)), .22f * k, boards);
        put(f, add(o, v3(0, .3f, 0)), add(a, v3(0, .3f, 0)), add(b, v3(0, .3f, 0)), v3(0, 1, 0),
            fine);
      }
    }
    for (int q = 0; q < 3; q++) { // they walk between pile and wall
      float u = now.T * .11f + q * .37f + i * .13f;
      u = fabsf(2 * (u - floorf(u)) - 1);
      // from beside the pile, not out of it
      V to = mul(o, .45f + .1f * q),
        p = mix(mad(o, x, dot(sub(to, o), x) > 0 ? 3.8f : -3.8f), to, u);
      if (in_a_house(p))
        continue;
      p.y = ground_at(p.x, p.z);
      mason(f, p, i * 3 + q);
    }
  }
}
// two towers and between them the gate, where the ramp comes up in the north-east
static void gate(Frame *f) {
  static const Tower twins[2] = {
      {0, 4.2f, 19, 48.6f, 2.5f, 52.8f, 0}, {0, 4.2f, 19, 48.9f, 2.5f, 53.f, 0}};
  V m = rim_at(43, 2.5f), out = norm(v3(m.x, 0, m.z)), side = v3(out.z, 0, -out.x),
    front = mad(m, out, 2.5f);
  float turn = atan2f(out.x, out.z), k = clamp((now.T - 49) / 1.8f, 0, 1),
        y = zipped(14, 1.4f, k, .5f) - 7 * decay(22);
  tower(f, mad(m, side, -7), &twins[0], 20, upright, fine, 7);
  tower(f, mad(m, side, 7), &twins[1], 21, upright, fine, 7);
  if (k <= 0)
    return;
  stand(f, sub(m, v3(0, 3, 0)), 4, y + 3, 2.4f, turn, stone);
  if (y > 6)
    slit(f, add(front, v3(0, -.4f, 0)), out, 1.7f, 4.6f, 5000);
  if (k >= 1) {
    for (int i = -1; i <= 1; i += 2)
      slit(f, add(mad(front, side, i * 1.7f), v3(0, 9, 0)), out, .4f, 1.6f, 5002 + i);
    merlons(f, add(mad(front, side, -4), v3(0, y, 0)), add(mad(front, side, 4), v3(0, y, 0)), 1.4f,
        .3f, fine);
  }
  // The pier under the end of the drawbridge; the road comes up to it from the east (village.c)
  V pier = mad(front, out, 10.1f);
  pier.y = ground_at(mad(pier, out, 2).x, mad(pier, out, 2).z) - 3;
  float laid = clamp((now.T - 49.8f) / 1.2f, 0, 1);
  if (laid > 0)
    stand(f, pier, 2.2f, courses(front.y - 1.43f - pier.y, 1.3f, laid), 2.2f, turn, stone);
  // The drawbridge: it is built upright before the gate, then let down on two chains onto the pier
  float whole = 8.4f * ease(50.6f, 51);
  float falls = lerp(1.45f, -.168f, ease(at(21, 3), at(21, 3) + .45f));
  if (whole > 0) {
    V a = mad(mad(front, out, .25f), side, -1.8f), b = mad(a, side, 3.6f), hook = v3(0, 7.5f, 0);
    V far = v3(0, whole * sinf(falls), 0), thick = v3(0, -.25f, 0);
    far = mad(far, out, whole * cosf(falls));
    put4(f, a, b, add(b, far), add(a, far), v3(0, 1, 0), boards);
    put4(f, add(a, far), add(b, far), add(add(b, far), thick), add(add(a, far), thick), out, wood);
    for (int i = 0; i < 2 && whole > 8.3f && decay(22) <= 0; i++)
      rod(f, add(i ? b : a, hook), add(i ? b : a, far), .07f, hollow);
  }
  V g = mad(m, out, 53);
  g.y = ground_at(g.x, g.z) - 2;
  float t = courses(13, 1.3f, clamp((now.T - 50.6f) / 1.2f, 0, 1));
  stand(f, g, 5, t - 6 * decay(23), 3, turn, stone);
  if (t >= 13) {
    slit(f, add(mad(g, out, 3), v3(0, 1.6f, 0)), out, 1.7f, 4.4f, 5010);
    slit(f, add(mad(g, out, -3), v3(0, 1.6f, 0)), mul(out, -1), 1.7f, 4.4f, 5011);
    crown(f, add(g, v3(0, 13, 0)), 7, 7 * rise(ROOFS + .9f, .4f) * (1 - decay(23)), .2f, 4, tiles);
  }
}

// ---- the last fire, 42.2 to 107.2: somebody is still there --------------------------------------
#define LAST_FROM at(42, 2)
enum { EMBERS = 240 };
static V ember[EMBERS]; // places on the rock round it
static void find_last_fire(void) {
  last_fire = rim_at(158, -.6f);
  last_fire.y = ground_at(last_fire.x, last_fire.z);
  for (int i = 0; i < EMBERS; i++) {
    float a = 158 + 62 * (rnd(i, 1, 780) - .5f), out = -1.5f + 15 * rnd(i, 2, 780);
    V p = rim_at(a, -out);
    ember[i] = v3(p.x, ground_at(p.x, p.z), p.z);
  }
}
// it is lit, burns until the shooting star of 43.3, sinks, flares up once more and is out
static float last_burns(void) {
  float T = now.T,
        k = ease(LAST_FROM, LAST_FROM + .7f) * lerp(1, .30f, smooth(106.25f, 106.85f, T));
  return (k + .75f * smooth(106.88f, 107, T)) * (1 - smooth(107.04f, 107.2f, T));
}
static void quad3(Frame *f, V a, V b, V c, V d, V n, V local, Part p) {
  tri(f, a, b, c, n, n, n, local, local, local, p);
  tri(f, a, c, d, n, n, n, local, local, local, p);
}
static void last_light(Frame *f) {
  float k = last_burns(), T = now.T;
  last_glow = k * (.80f + .32f * noise(T * 6, 1, 781));
  if (k <= 0 || !seen(f, last_fire, 20))
    return;
  // flames: each swells, stretches and sinks at its own pace; large, they are seen from 900 m
  for (int i = 0; i < 7; i++) {
    float a = i * 1.05f, r = i ? 2.9f : 0, own = T * (6.5f + 2.3f * rnd(i, 1, 782)) + i * 2.1f,
          h = k * (i ? 12.f : 23.f) * (.78f + .24f * sinf(own) + .18f * sinf(own * 1.73f + 1)),
          w = (i ? 2.5f : 4.1f) * fminf(1, .4f + k);
    V o = add(last_fire, v3(r * cosf(a), -.3f, r * sinf(a))),
      lean = v3(2.6f * sinf(own * .61f) + 2.2f, 0, 2 * cosf(own * .53f + i));
    static const float wide[4] = {.65f, 1, .6f, 0}, up[4] = {0, .28f, .66f, 1};
    for (int j = 0; j < 3; j++)
      for (int q = 0; q < 6; q++) {
        V u = turned(q * 1.0472f), v = turned(q * 1.0472f + 1.0472f),
          lo = add(o, add(v3(0, h * up[j], 0), mul(lean, up[j] * up[j]))),
          hi = add(o, add(v3(0, h * up[j + 1], 0), mul(lean, up[j + 1] * up[j + 1])));
        V A = mad(lo, u, w * wide[j]), B = mad(lo, v, w * wide[j]), C = mad(hi, v, w * wide[j + 1]),
          D = mad(hi, u, w * wide[j + 1]), l0 = v3(0, up[j], 0), l1 = v3(0, up[j + 1], 0);
        const Part flame = {CASTLE_FIRE, GRAIN_Y, 0, 0};
        tri(f, A, B, C, u, v, v, l0, l0, l1, flame);
        tri(f, A, C, D, u, v, u, l0, l1, l1, flame);
      }
  }
  // its light on the rock below: single strokes, more when it flares
  V to = norm(sub(f->cam.o, last_fire)), side = norm(v3(to.z, 0, -to.x));
  for (int i = 0; i < EMBERS; i++) {
    float r = len(sub(ember[i], last_fire)),
          near_ = last_glow * (1 - r / 36) + .18f * (rnd(i, 3, 780) - .5f);
    if (near_ < .12f || ember[i].y < last_fire.y - 16)
      continue;
    float w = .35f + .35f * rnd(i, 4, 780), h = 1.4f + 2.4f * rnd(i, 5, 780);
    V m = mad(ember[i], to, 1.2f), l = v3(1, near_, 0),
      lean = mad(v3(0, h, 0), side, .5f * (rnd(i, 6, 780) - .5f)), a = sub(m, lean),
      b = add(m, lean);
    quad3(f, mad(a, side, -w), mad(a, side, w), mad(b, side, .8f * w), mad(b, side, -.8f * w), to,
        l, (Part){CASTLE_FIRE, GRAIN_Y, 1, 0});
  }
  for (int i = 0; i < 9; i++) { // sparks
    float takes = 1.6f + rnd(i, 1, 783), clock = T / takes + rnd(i, 2, 783),
          u = clock - floorf(clock);
    if (T - u * takes < LAST_FROM + .3f || rnd((int)clock, i, 784) > k)
      continue;
    V p = add(
        last_fire, v3((rnd((int)clock, i, 785) - .3f) * 24 * u, 12 + 46 * u, 3 * sinf(4 * u + i)));
    line(f, p, add(p, v3(.5f, 1.4f, 0)), .5f * (1 - .5f * u),
        u < .5f ? v3(1, .74f, .30f) : v3(.80f, .32f, .12f), (Pen){.min = 1, .fade = .002f});
  }
}
static void castle(Frame *f) {
  if (!seen(f, v3(0, 88, 0), 90))
    return;
  static const Tower ring[7] = {{92, 5.f, 20, 48.f, 2.6f, 53.1f, 1},
      {134, 5.6f, 24, 47.f, 2.8f, 52.8f, 16}, {178, 4.8f, 21, 46.f, 2.8f, 53.4f, 9},
      {222, 6.2f, 27, 44.4f, 3.3f, 52.5f, 20}, {266, 5.f, 21, 44.7f, 3.f, 52.65f, 1},
      {308, 6.f, 25, 46.4f, 3.1f, 53.25f, 8}, {356, 4.8f, 20, 47.5f, 2.8f, 53.55f, 2}};
  static const float span[8][2] = {
      {52, 92}, {92, 134}, {134, 178}, {178, 222}, {222, 266}, {266, 308}, {308, 356}, {356, 394}};
  keep(f);
  yard(f);
  works(f);
  // the great hall over the town
  hall(f, v3(20, ground_at(20, -24), -25), 6, 15, 12, 10, 1.42f, 48.2f, ROOFS + .3f, 1, tiles, 1);
  hall(f, v3(-37, ground_at(-37, 16), 17), 4, 9, 7, 6.5f, .62f, 48.4f, ROOFS - 1.2f, 0, slate, 2);
  // the chapel
  hall(f, v3(8, ground_at(8, 26), 27), 3.8f, 8, 6.5f, 7.5f, 1.72f, 48.8f, ROOFS + .9f, 1, tiles, 3);
  hall(f, v3(39, ground_at(38, 2), 2), 3.6f, 8, 6, 5.5f, .1f, 49.4f, ROOFS + 1.1f, 0, tiles, 4);
  for (int i = 0; i < 7; i++)
    tower(f, rim_at(ring[i].turn, ring[i].r * .62f), &ring[i], i, upright, fine, 9);
  for (int i = 0; i < 8; i++)
    curtain(f, span[i][0], span[i][1], i == 6 ? 8 : 9.5f, i);
  gate(f);
  float lime = rise(at(22, 3), .6f); // the lime tree in the yard, smoke from the hall
  if (lime > 0) {
    V p = v3(8, ground_at(8, 4), 4);
    rod(f, p, add(p, v3(0, 4 * lime, 0)), .4f, wood);
    p.y -= sunk;
    for (int i = 0; i < 7; i++)
      lump(f, add(p, v3(2.2f * cosf(i * 2.4f), (4.4f + .7f * i) * lime, 2.2f * sinf(i * 2.4f))),
          (2.6f - .15f * i) * lime, .9f, .4f, i, i, v3(0, 1, 0), 9, 6,
          (Part){CASTLE_LEAF, 0, i, 0});
  }
  if (now.T > at(22, 4) && now.T < 102.5f)
    for (int i = 0; i < 9; i++) {
      float k = now.T * .35f + i / 9.f;
      k -= floorf(k);
      powder(f, v3(24 + 7 * k * k, ROCK_TOP + 24 + 16 * k, -22 + 2 * k), .5f + 1.5f * k,
          .55f * (1 - k), i, k);
    }
}

// ---- the town's wall: river to river round the north and east -----------------------------------
// a roof over a square tower
static void hipped(Frame *f, V e, V u, V n, float hx, float hz, float ridge, float h, Part tile) {
  V a = mad(mad(e, u, -hx), n, -hz), b = mad(mad(e, u, hx), n, -hz), c = mad(mad(e, u, hx), n, hz),
    d = mad(mad(e, u, -hx), n, hz), r0 = add(mad(e, u, -ridge), v3(0, h, 0)),
    r1 = add(mad(e, u, ridge), v3(0, h, 0));
  out4(f, a, b, r1, r0, e, tile);
  out4(f, d, c, r1, r0, e, tile);
  out3(f, a, d, r0, e, tile);
  out3(f, b, c, r1, e, tile);
}
// a tall square tower with a passage
static void wall_gate(Frame *f, V o, float turn, float born, int id) {
  float k = clamp((now.T - born) / 1.2f, 0, 1), rot = decay(id);
  V n = turned(turn), u = v3(n.z, 0, -n.x), e = add(o, v3(0, 21, 0));
  if (k <= 0)
    return;
  if (rot > 0) { // four corners of unequal height
    for (int i = 0; i < 4; i++)
      stand(f, add(mad(o, u, i & 1 ? 2.3f : -2.3f), mul(n, i & 2 ? 2 : -2)), 2.3f,
          8.5f + 9 * rnd(id, i, 750), 2, turn, wall_stone);
  } else
    stand(f, o, 4.6f, courses(21, 1.4f, k), 4, turn, wall_stone);
  if (k < 1)
    return;
  for (int s = -1; s <= 1; s += 2) {
    slit(f, add(mad(o, n, 4 * s), v3(0, 1, 0)), mul(n, s), 1.9f, 4.8f, 6000 + id);
    for (int i = -1; i <= 1 && rot <= 0; i += 2)
      slit(f, add(mad(mad(o, n, 4 * s), u, 2.f * i), v3(0, 15, 0)), mul(n, s), .5f, 1.7f,
          6100 + id * 4 + i);
  }
  float roof = rise(born + 1.3f, .4f) * (1 - rot);
  if (roof <= 0)
    return;
  for (int i = 0; i < 4; i++) // small turrets at its corners
    crown(f, add(e, add(mul(u, i & 1 ? 4.6f : -4.6f), mul(n, i & 2 ? 4.f : -4.f))), 1.5f,
        4.5f * roof, .2f, 6, slate);
  hipped(f, e, u, n, 5, 4.4f, 2, 9.5f * roof, tiles);
  flag(f, add(mad(e, u, 2), v3(0, 9.3f, 0)), 3, rise(born + 1.8f, .3f) * (1 - rot), id);
}
static void town_wall(Frame *f) {
  static const float w[][2] = {{-184, 118}, {-150, 160}, {-95, 176}, {-35, 180}, {28, 178},
      {90, 172}, {150, 158}, {205, 128}, {240, 78}, {254, 18}, {258, -44}, {258, -106}, {254, -168},
      {244, -228}, {226, -290}};
  const float start = at(21, 1);
  int n = COUNT(w);
  for (int i = 0; i < n; i++) {
    float born = start + i * .47f;
    if (now.T < born - .5f)
      break;
    V o = on_ground(w[i][0], w[i][1], -1);
    int p = i ? i - 1 : 0, q = i + 1 < n ? i + 1 : i;
    float turn = atan2f(-(w[q][1] - w[p][1]), w[q][0] - w[p][0]);
    if (seen(f, o, 40)) {
      if (i == 1 || i == 4 || i == 10)
        wall_gate(f, o, turn, born, 80 + i);
      else {
        Tower t = {0, i % 3 ? 3.9f : 4.6f, 13.5f + 2.5f * rnd(i, 1, 750), born - .5f, 1.6f,
            born + 1.4f, i % 4 == 2 ? 0 : 1};
        tower(f, o, &t, 90 + i, (Part){CASTLE_STONE, GRAIN_Y, 2, 0}, wall_fine, 1);
      }
    }
    if (i + 1 == n)
      break;
    V a = o, b = on_ground(w[i + 1][0], w[i + 1][1], -1), d = sub(b, a),
      out = norm(v3(d.z, 0, -d.x));
    if (dot(out, v3(a.x, 0, a.z + 60)) < 0)
      out = mul(out, -1);
    float l = sqrtf(d.x * d.x + d.z * d.z), face = atan2f(d.x, d.z);
    int parts = (int)(l / 7);
    for (int j = 0; j < parts; j++) {
      float k = clamp((now.T - born - .35f - .35f * j / parts) / .7f, 0, 1),
            fall = decay(100 + i * 9 + j / 2) * noise(j * .7f, i * 3.f, 744);
      V m = mad(a, d, (j + .5f) / parts);
      if (k <= 0 || !seen(f, m, 14))
        continue;
      m.y = ground_at(m.x, m.z) - 1;
      float h = courses(8.6f, 1.3f, k) - 5 * fall, half = l / parts / 2 + .05f;
      stand(f, m, .9f, h, half, face, wall_stone);
      if (k < 1 || fall > .05f)
        continue;
      V top = add(m, v3(0, h, 0)), e = mul(norm(v3(d.x, 0, d.z)), half), edge = mad(top, out, .6f);
      merlons(f, sub(edge, e), add(edge, e), 1.3f, .3f, wall_fine);
      slit(f, add(mad(m, out, .9f), v3(0, 5, 0)), out, .17f, 1.2f, 7000 + i * 16 + j);
      float r = rise(born + 1.2f + .04f * j, .35f); // red roofs over the walk on some stretches
      if (i % 3 != 1 && r > 0) {
        V low = add(mad(top, out, -2.4f), v3(0, 1.4f, 0)),
          high = add(mad(top, out, .1f), v3(0, 1.4f + 1.9f * r, 0)),
          over = add(mad(top, out, 1.1f), v3(0, 1.9f, 0));
        out4(f, sub(low, e), add(low, e), add(high, e), sub(high, e), m, tiles);
        out4(f, sub(over, e), add(over, e), add(high, e), sub(high, e), m, tiles);
        // it stands on posts, those behind with a strut under the eaves; boards close its ends
        V in = mad(top, out, -.75f), front_ = mad(top, out, .8f), up = v3(0, 1.15f + 1.25f * r, 0);
        V up_front = v3(0, lerp(1.4f + 1.9f * r, 1.9f, .7f) - .25f, 0), half_way = v3(0, .3f, 0);
        for (int q = -1; q <= 1; q++) {
          V at_ = mul(e, q * .96f);
          rod(f, add(in, at_), add(add(in, up), at_), .11f, wood);
          rod(f, add(front_, at_), add(add(front_, up_front), at_), .11f, wood);
          rod(f, add(add(in, half_way), at_), add(mad(low, out, .15f), at_), .08f, wood);
          if (q)
            put(f, add(low, at_), add(over, at_), add(high, at_), mul(e, q / half), boards);
        }
      }
    }
  }
}

// ---- four arches from bank to bank, one a beat from 19.1; a tower at its south end --------------
#define DECK 5.6f
#define SPAN 16.f
#define SOUTH_END (BRIDGE_AT.z - 2 * SPAN)
static float road(float z) { // it rises to the middle
  float u = (z - BRIDGE_AT.z) / (2 * SPAN);
  return DECK + 1.3f * (1 - clamp(u * u, 0, 1));
}
static void bridge_tower(Frame *f) { // two piers, an arch over the way, a steep roof
  float born = at(20, 1), t = clamp((now.T - born) / 1.6f, 0, 1), rot = decay(77),
        roof = rise(born + 1.7f, .4f) * (1 - rot);
  V o = v3(0, 2, SOUTH_END - 5), e = add(o, v3(0, 20, 0));
  const Part p = bridge_stone;
  if (t <= 0)
    return;
  cut = o.y + courses(20, 1.3f, t);
  for (int s = -1; s <= 1; s += 2) {
    float z = o.z + s * 4;
    stand(f, add(o, v3(s * 4.6f, 0, 0)), 1.5f, 20, 4, 0, p);
    for (int i = 0; i < 6; i++) {
      float a = i * .5236f, b = a + .5236f;
      V A = v3(-3.1f * cosf(a), o.y + 8 + 3.1f * sinf(a), z),
        B = v3(-3.1f * cosf(b), o.y + 8 + 3.1f * sinf(b), z);
      put4(f, A, B, v3(B.x, o.y + 20, z), v3(A.x, o.y + 20, z), v3(0, 0, s), p);
      if (s > 0)
        put4(f, A, B, v3(B.x, B.y, o.z - 4), v3(A.x, A.y, o.z - 4), v3(0, -1, 0), p);
    }
    for (int i = -1; i <= 1; i += 2)
      slit(f, add(o, v3(i * 2.2f, 14.5f, s * 4.f)), v3(0, 0, s), .5f, 1.8f, 7900 + s * 2 + i);
  }
  cut = 1e9f;
  if (roof > 0) {
    hipped(f, e, v3(1, 0, 0), v3(0, 0, 1), 6.6f, 4.6f, 2.5f, 9 * roof, slate);
    flag(f, add(e, v3(-2.5f, 9, 0)), 3, rise(born + 2.2f, .3f) * (1 - rot), 78);
  }
}
static void bridge(Frame *f) {
  const float WIDE = 4.6f, pier = 1.7f, water = water_level(BRIDGE_AT.z);
  const Part p = bridge_stone;
  if (!seen(f, BRIDGE_AT, 70))
    return;
  for (int i = 0; i < 5; i++) { // piers with a sharp edge against the water
    float k = rise(at(19, i < 4 ? 1 + i : 4), .35f), z = SOUTH_END + i * SPAN,
          h = 3.4f + DECK * .55f;
    if (k <= 0)
      continue;
    V o = v3(0, water - 3, z);
    stand(f, o, WIDE, (h + 1.5f) * k, pier, 0, p);
    for (int s = -1; s <= 1; s += 2) {
      V a = v3(s * WIDE, o.y, z - pier), b = v3(s * WIDE, o.y, z + pier),
        c = v3(s * (WIDE + 2.6f), o.y, z), up = v3(0, h * k, 0),
        top = v3(s * WIDE, o.y + (h + 1.6f) * k, z);
      out4(f, a, c, add(c, up), add(a, up), o, p);
      out4(f, b, c, add(c, up), add(b, up), o, p);
      out3(f, add(a, up), add(c, up), top, o, bridge_fine);
      out3(f, add(b, up), add(c, up), top, o, bridge_fine);
    }
  }
  for (int i = 0; i < 4; i++) {
    float k = clamp((now.T - at(19, 1 + i) - .05f) / .55f, 0, 1), a = SOUTH_END + i * SPAN + pier,
          b = a + SPAN - 2 * pier, mid = (a + b) / 2, r = (b - a) / 2, foot = water + .9f,
          up = 5.2f, deck = smooth(.55f, 1, k);
    enum { N = 12 };
    // stones set from both feet to the crown, then the road on them
    for (int j = 0; j < N && k > 0; j++) {
      if (1 - fabsf(j + .5f - N / 2.f) / (N / 2.f) > smooth(0, .6f, k) + .01f)
        continue;
      float t0 = 3.14159f * j / N, t1 = 3.14159f * (j + 1) / N, za = mid - r * cosf(t0),
            zb = mid - r * cosf(t1), ya = foot + up * sinf(t0), yb = foot + up * sinf(t1);
      float top0 = lerp(ya + .9f, fmaxf(road(za), ya + .3f), deck),
            top1 = lerp(yb + .9f, fmaxf(road(zb), yb + .3f), deck);
      put4(f, v3(-WIDE, ya, za), v3(WIDE, ya, za), v3(WIDE, yb, zb), v3(-WIDE, yb, zb),
          norm(v3(0, -sinf((t0 + t1) / 2), cosf((t0 + t1) / 2))), p);
      put4(f, v3(-WIDE, top0, za), v3(WIDE, top0, za), v3(WIDE, top1, zb), v3(-WIDE, top1, zb),
          v3(0, 1, 0), bridge_fine);
      for (int s = -1; s <= 1; s += 2) {
        put4(f, v3(s * WIDE, ya, za), v3(s * WIDE, yb, zb), v3(s * WIDE, top1, zb),
            v3(s * WIDE, top0, za), v3(s, 0, 0), p);
        V c = v3(0, foot, mid), oa = norm(sub(v3(0, ya, za), c)), ob = norm(sub(v3(0, yb, zb), c)),
          A = v3(s * (WIDE + .14f), ya, za), B = v3(s * (WIDE + .14f), yb, zb);
        // the ring of the arch stands out
        put4(f, A, B, mad(B, ob, .8f), mad(A, oa, .8f), v3(s, 0, 0), bridge_fine);
      }
    }
    for (int s = -1; s <= 1 && deck > 0; s += 2) // over the piers, and the parapet
      for (int q = 0; q < 8; q++) {
        float za = SOUTH_END + SPAN * (i + q / 8.f), zb = za + SPAN / 8;
        V hi = v3(0, 1.1f * deck, 0), t = v3(-s * .5f, 0, 0),
          A = v3(s * (WIDE + .2f), road(za) - .2f, za),
          B = v3(s * (WIDE + .2f), road(zb) - .2f, zb);
        put4(f, A, B, add(B, hi), add(A, hi), v3(s, 0, 0), bridge_fine);
        put4(f, add(A, t), add(B, t), add(add(B, t), hi), add(add(A, t), hi), v3(-s, 0, 0),
            bridge_fine);
        put4(f, add(A, hi), add(B, hi), add(add(B, t), hi), add(add(A, t), hi), v3(0, 1, 0),
            bridge_fine);
        if (q == 0 || q == 7)
          put4(f, v3(s * WIDE, water + 3, za), v3(s * WIDE, water + 3, zb), B, A, v3(s, 0, 0), p);
      }
  }
  float k = rise(at(19, 4), .5f);
  if (k <= 0)
    return;
  for (int s = -1; s <= 1; s += 2) { // ramps down to the road
    float za = BRIDGE_AT.z + s * 2 * SPAN, zb = za + s * 22, yb = ground_at(0, zb) + .15f;
    V a = v3(-WIDE, DECK * k, za), b = v3(WIDE, DECK * k, za), c = v3(WIDE, yb, zb),
      d = v3(-WIDE, yb, zb), in = v3(0, -5, (za + zb) / 2);
    put4(f, a, b, c, d, v3(0, 1, 0), bridge_fine);
    out4(f, a, d, v3(-WIDE, -3, zb), v3(-WIDE, -3, za), in, p);
    out4(f, b, c, v3(WIDE, -3, zb), v3(WIDE, -3, za), in, p);
  }
  bridge_tower(f);
}

void castle_scenery(Frame *f) {
  (void)f;
  find_rim();
  find_face();
  find_cranes();
  find_last_fire();
}
void castle_world(Frame *f) {
  if (now.T < 43.5f || now.T > SINKS + 2)
    return;
  float down = smooth(SINKS, SINKS + 2, now.T);
  sunk = 62 * down;
  last_light(f);
  fluid_thread(f, add(last_fire, v3(0, 15, 0)), 6.5f, LAST_FROM + .2f, 107.1f, 9);
  castle(f);
  sunk = 36 * down;
  town_wall(f);
  bridge(f);
}
V castle_floor(const Frame *f, const Spot *s, V c) { // the yard: trodden earth, later paving
  (void)f;
  if (now.T > 102.7f && now.T < 115.2f && s->p.y > 5 && fabsf(s->p.x) < 135 &&
      fabsf(s->p.z) < 115 && rock_outline(s->p.x, s->p.z) < 1) {
    float turn = atan2f(s->p.x, s->p.z) * 16,
          own = rnd(floori(turn + .8f * noise(s->p.y / 14, 3, 264)), 7, 264);
    V stone_ = in_the_dark(c, own);
    // thin snow, only where it can lie
    return s->n.y + .1f * s->jn > .80f && noise(s->p.x / 7, s->p.z / 7, 787) > .52f
               ? mix(stone_, v3(.40f, .50f, .74f), .8f * dark_rock())
               : stone_;
  }
  if (now.T < 44.4f || now.T > SINKS || s->p.y < ROCK_TOP - 6 || fabsf(s->p.x) > 64 ||
      fabsf(s->p.z) > 50)
    return c;
  float d = sqrtf(s->p.x * s->p.x / 3000 + s->p.z * s->p.z / 1500) + .15f * s->jn;
  if (d < smooth(44.4f, 46.4f, now.T))
    return s->jn > .1f ? v3(.88f, .76f, .60f) : v3(.78f, .66f, .54f);
  return c;
}
