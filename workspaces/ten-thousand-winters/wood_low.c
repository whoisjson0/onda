// wood_low.c: ferns, grass, flowers and moss before the lens; reeds; hedges.
#include "wood_low.h"
#include "fields.h"
#include "land.h"
#include "wood_tree.h"

enum { FERN, TUFT, FLOWER, CUSHION, REED, HEDGE };
enum { GREEN, DARK_GREEN, GOLDEN, WHITE, VIOLET, REEDY, BROWN, MOSS };
typedef struct {
  float x, y, z, size, comes, goes;
  short id;
  signed char kind, close;
} Low;
enum { MAX_LOW = 16000 };
static Low low[MAX_LOW];
static int n_low;

V wood_paint_herb(const Frame *f, Spot *s) { // id: ink, and its own luck
  static const float ink[8][3] = {{.50f, .72f, .26f}, {.30f, .54f, .28f}, {.95f, .80f, .26f},
                                  {.97f, .95f, .92f}, {.66f, .50f, .90f}, {.60f, .64f, .34f},
                                  {.48f, .32f, .24f}, {.40f, .60f, .28f}};
  int k = s->id >> 12 & 7;
  V c = v3(ink[k][0], ink[k][1], ink[k][2]), to = norm(sub(s->p, f->cam.o));
  c = mul(c, .84f + .32f * rnd(s->id, 1, 660));
  float d = dot(norm(s->local), f->sun), through = dot(to, f->sun);
  int tone = d > .22f ? 0 : d > -.2f ? 1 : 2;
  if (s->shadow)
    tone = tone < 2 ? tone + 1 : 2;
  else if (tone && s->p.y > f->sunline && rnd(s->id, 2, 660) < .8f * smooth(.2f, .9f, through))
    tone = 0, c = mix(c, v3(.90f, .88f, .30f), k < 2 || k == 7 ? .4f : 0);
  if (s->p.y < f->sunline && tone == 0)
    tone = 1;
  s->tone = tone;
  s->n = norm(s->local);
  return coat(f, s, c);
}

float wood_low_leaves(
    float x, float z) { // the east bank is cleared at 56, the rest before the chimneys and the city
  return x > 150 && z > -760 && z < 420 ? 55 + 1.6f * rnd((int)x, (int)z, 661)
                                        : 66 + 14 * noise(x / 120, z / 120, 224);
}

float wood_brook(float x, float z) {
  static const float WAY[9][2] = {{-262, -590}, {-222, -522}, {-180, -472},
                                  {-140, -428}, {-104, -396}, {-86, -372},
                                  {-94, -340},  {-72, -308},  {-66, -266}};
  float least = 1e9f;
  for (int i = 0; i < 8; i++) {
    float ex = WAY[i + 1][0] - WAY[i][0], ez = WAY[i + 1][1] - WAY[i][1], dx = x - WAY[i][0],
          dz = z - WAY[i][1];
    float u = clamp((dx * ex + dz * ez) / (ex * ex + ez * ez), 0, 1);
    dx -= ex * u, dz -= ez * u;
    least = fminf(least, dx * dx + dz * dz);
  }
  return sqrtf(least) + 2.4f * (noise(x / 11, z / 11, 656) - .5f);
}

static void put_low(float x, float z, float size, int kind, float comes, float goes, int id,
                    int close) {
  if (n_low < MAX_LOW)
    low[n_low++] = (Low){x,
                         ground_at(x, z),
                         z,
                         size,
                         comes,
                         goes,
                         (short)(id & 4095),
                         (signed char)kind,
                         (signed char)close};
}

static void before_the_lens(void) { // T 11 to 14 and 27 to 35, within 25 m
  for (int i = 0; i < 2600; i++) {
    int late = i % 5 < 2;
    V e = eye_at(late ? 27.5f + 6.5f * rnd(i, 1, 666) : 10.8f + 3 * rnd(i, 1, 666));
    float a = 6.28319f * rnd(i, 2, 666), r = 1.6f + 23 * powf(rnd(i, 3, 666), .8f),
          x = e.x + r * sinf(a), z = e.z + r * cosf(a);
    float dx = x, dz = z + 420, d = sqrtf(dx * dx + dz * dz), luck = rnd(i, 4, 666);
    if (d < 2.6f || (d > 13.4f && d < 16.6f))
      continue;
    if (late && d < 30) // trodden ground between the huts
      continue;
    float patch = noise(x / 6, z / 6, 667);
    int kind = patch > .58f ? FERN : luck < .12f ? CUSHION : luck < .30f ? FLOWER : TUFT;
    float size = kind == FERN     ? 1.1f + .8f * luck
                 : kind == TUFT   ? .55f + .6f * luck
                 : kind == FLOWER ? .6f + .9f * luck
                                  : .3f + .6f * luck;
    put_low(x, z, size, kind, 11.3f + .006f * river_at(x, z) + .7f * rnd(i, 5, 666),
            d < 30 ? 23.8f + luck : 35.5f + luck, i * 13, 1);
  }
}
static void by_the_river(void) {
  for (float along = 3350; along < 5450; along += 2.6f)
    for (int side = -1; side <= 1; side += 2) {
      int i = (int)(along * 10) + side;
      if (noise(along / 19, side * 5.f, 668) < .47f)
        continue;
      V p = river_point(along + 2 * rnd(i, 1, 669), side * (14.6f + 3.6f * rnd(i, 2, 669)));
      float near = nearest(p.x, p.y, p.z);
      if (near > 190)
        continue;
      put_low(p.x, p.z, 1.7f + 1.3f * rnd(i, 3, 669), REED, 13 + 2 * rnd(i, 4, 669),
              80 + 3 * rnd(i, 5, 669), i, near < 60);
    }
}
static void
hedges(void) { // on those borders of the parcels where fields_leave() lets something stand
  Now real = now;
  now.T = 45;
  for (float z = -1700; z < 1500; z += 3.4f)
    for (float x = -800; x < 760; x += 3.4f) {
      if (field_land(x, z) < .5f)
        continue;
      Parcel p = parcel_here(x, z);
      if (p.edge > 2.2f || p.opens > 1e5f)
        continue;
      float left = fields_leave(x, z), px = x + 1.6f * (rnd((int)x, (int)z, 671) - .5f),
            pz = z + 1.6f * (rnd((int)x, (int)z, 672) - .5f);
      int id = hash((int)x, (int)z, 675) & 4095;
      if (left < .55f || left > .57f || rnd(id, 1, 673) < .25f || nearest(x, 5, z) > 700)
        continue;
      put_low(px, pz, rnd(id, 2, 674) > .93f ? 7.5f : 1.7f + 1.5f * rnd(id, 3, 674), HEDGE,
              p.opens + 1 + .5f * rnd(id, 4, 674), wood_low_leaves(x, z), id, 0);
    }
  now = real;
}

// ---- shapes -------------------------------------------------------------------------------------
static V luck_way(int a, int b) {
  return v3(rnd(a, b, 691) - .5f, rnd(a, b, 692) - .5f, rnd(a, b, 693) - .5f);
}

static void blade(Frame *f, V foot, V way, float length, float wide, V light, int steps,
                  Part p) { // bends over
  V side = norm(cross(way, v3(.01f, 1, .02f))), a = foot, d = way, g = v3(0, 0, 1);
  V l0 = mad(a, side, wide), r0 = mad(a, side, -wide);
  for (int j = 1; j <= steps; j++) {
    a = mad(a, norm(d), length / steps);
    d.y -= .75f / steps;
    float w = wide * (1 - (float)j / steps);
    V l1 = mad(a, side, w), r1 = mad(a, side, -w);
    tri(f, l0, r0, r1, g, g, g, light, light, light, p);
    if (j < steps)
      tri(f, l0, r1, l1, g, g, g, light, light, light, p);
    l0 = l1, r0 = r1;
  }
}
static void fern(Frame *f, V o, float size, float k, int id) {
  int fronds = 7 + id % 3;
  for (int i = 0; i < fronds; i++) {
    float a = i * 6.28319f / fronds + rnd(id, i, 680),
          lean = lerp(2.4f, .85f, k) + .3f * rnd(id, i, 681),
          sway = .05f * sinf(now.wind * 1.7f + id + i);
    V out = v3(cosf(a), 0, sinf(a)), d = norm(add(out, v3(sway, lean, 0))),
      side = v3(-out.z, 0, out.x), p = o;
    enum { STEPS = 9 };
    float step = size * k / STEPS * (.85f + .3f * rnd(id, i, 682));
    for (int j = 0; j < STEPS; j++) {
      V q = mad(p, d, step);
      float w = size * k * .30f * sinf(3.1416f * powf((j + .9f) / (STEPS + .9f), .7f));
      V n = norm(add(add(v3(0, .8f, 0), mul(out, .5f)), mul(luck_way(id, i * 16 + j), .5f)));
      Part part = {
          WOOD_HERB, 0,
          (rnd(id, j, 683) < .4f ? DARK_GREEN : GREEN) << 12 | ((id * 31 + i * 16 + j) & 4095), 0};
      for (int s = -1; s <= 1; s += 2) { // a pair of leaflets
        V tip = add(add(p, mul(side, s * w)), add(mul(d, step * .9f), v3(0, -.22f * w, 0)));
        tri(f, p, q, tip, n, n, n, n, n, n, part);
      }
      p = q;
      d = norm(mad(d, v3(0, -1, 0), .20f + .03f * j));
    }
  }
}
static void tuft(Frame *f, V o, float size, float k, int id, int ink, int blades, int steps,
                 float lean) {
  for (int i = 0; i < blades; i++) {
    float a = 6.28319f * rnd(id, i, 684),
          sway = .10f + .12f * sinf(now.wind * 1.9f - dot(o, WOOD_WIND) * .35f + i * .1f),
          h = size * k * (.6f + .5f * rnd(id, i, 685));
    V out = v3(cosf(a), 0, sinf(a)),
      up = norm(add(mul(out, lean * (.3f + rnd(id, i, 686))), v3(sway * .588f, 1, sway * .809f)));
    V light = norm(add(mul(out, .8f), v3(0, .5f, 0)));
    blade(f, mad(o, out, size * .16f * rnd(id, i, 687)), up, h,
          h * (steps > 2 ? .055f : .034f) + .008f, light, steps,
          (Part){WOOD_HERB, 0, ink << 12 | ((id * 17 + i) & 4095), 0});
  }
}
static void flower(Frame *f, V o, float size, float k, int id) {
  int ink = id % 3 == 0 ? VIOLET : id % 3 == 1 ? WHITE : GOLDEN;
  tuft(f, o, size * .6f, k, id, GREEN, 5, 2, .9f);
  for (int i = 0; i < 4; i++) {
    float a = 6.28319f * rnd(id, i, 688), h = size * k * (.8f + .5f * rnd(id, i, 689));
    V top = add(o, v3(cosf(a) * size * .4f, h, sinf(a) * size * .4f));
    blade(f, o, norm(sub(top, o)), h * 1.08f, .008f, v3(0, 1, 0), 2,
          (Part){WOOD_HERB, 0, GREEN << 12 | i, 0});
    float r = size * .14f * k;
    for (int j = 0; j < 5; j++) {
      float b = j * 1.2566f, c = b + .9f;
      V n = norm(v3(cosf(b) * .4f, .8f, sinf(b) * .4f));
      tri(f, top, add(top, v3(cosf(b) * r, r * .35f, sinf(b) * r)),
          add(top, v3(cosf(c) * r, r * .35f, sinf(c) * r)), n, n, n, n, n, n,
          (Part){WOOD_HERB, 0, ink << 12 | (id + j) % 4096, 0});
    }
  }
}
static void bush(Frame *f, V o, float size, float k, int id) { // sprays round a middle
  int tall = size > 5, n = tall ? 60 : 26;
  float r = size * (tall ? .36f : .62f), mid = size * (tall ? .62f : .45f),
        half = size * (tall ? .38f : .5f);
  if (tall)
    tuft(f, o, size * .6f, k, id, BROWN, 3, 1, .1f);
  for (int i = 0; i < n; i++) {
    float y = 1 - 1.75f * (i + .5f) / n, a = i * 2.39996f + id, w = sqrtf(fmaxf(1 - y * y, 0)),
          out = .55f + .35f * rnd(id, i, 690);
    V u = v3(w * cosf(a), y, w * sinf(a)),
      p = add(o, mul(v3(u.x * r * out * 1.2f, mid + u.y * half * out, u.z * r * out * 1.2f), k));
    V d = norm(add(add(u, v3(0, -.3f, 0)), mul(luck_way(id, i), 1.2f))),
      s = norm(cross(d, luck_way(id, i + 500)));
    float l = r * .62f * k;
    V m = mad(p, d, l * .45f), n_ = norm(add(u, mul(luck_way(id, i + 900), .6f)));
    Part part = {WOOD_SPRAY, 0,
                 (id % 7 == 0 ? HUE_BLOSSOM
                  : id % 3    ? HUE_OAK
                              : HUE_POPLAR)
                         << 12 |
                     ((id * 13 + i) & 4095),
                 0};
    V A = mad(m, s, l * .42f), B = mad(m, s, -l * .42f), tip = mad(p, d, l);
    tri(f, p, A, B, d, d, d, n_, n_, n_, part);
    tri(f, A, tip, B, d, d, d, n_, n_, n_, part);
  }
}

// One deer. size: about its height at the shoulder. low: 1 its head is at the ground, 0 up. pace:
// steps gone
static void deer(Frame *f, V o, V way, float size, float low, float pace, float going, int stag,
                 int id) {
  Part p = {WOOD_HERB, 0, BROWN << 12 | id, 0};
  V up = v3(0, 1, 0), side = norm(cross(up, way));
  float leg = .62f * size, nod = .03f * size * going * sinf(pace * 12.5664f);
  V mid = add(o, v3(0, .82f * size + nod, 0)), rump = mad(mid, way, -.44f * size),
    chest = add(mid, add(mul(way, .42f * size), mul(up, .03f * size)));
  box(f, mid, mul(way, .54f * size), mul(up, .20f * size), mul(side, .15f * size), p);
  V head = add(chest,
               add(mul(way, lerp(.30f, .52f, low) * size), mul(up, lerp(.56f, -.66f, low) * size)));
  V neck = sub(head, chest), across = norm(cross(side, neck));
  box(f, mul(add(chest, head), .5f), mul(neck, .54f), mul(across, .10f * size),
      mul(side, .075f * size), p);
  V nose = norm(add(mul(way, lerp(1, .55f, low)), mul(up, lerp(-.15f, -.8f, low)))),
    brow = norm(cross(side, nose));
  if (brow.y < 0)
    brow = mul(brow, -1);
  box(f, mad(head, nose, .10f * size), mul(nose, .20f * size), mul(brow, .08f * size),
      mul(side, .06f * size), p);
  for (int i = 0; i < 4; i++) {
    V hip = add(i < 2 ? chest : rump,
                add(mul(side, (i & 1 ? .09f : -.09f) * size), mul(up, -.10f * size)));
    float a = .55f * going * sinf((pace + (i == 0 || i == 3 ? 0 : .5f)) * 6.2832f);
    V foot = add(hip, add(mul(way, sinf(a) * leg), mul(up, -cosf(a) * (hip.y - o.y))));
    box(f, mul(add(hip, foot), .5f), mul(sub(foot, hip), .5f), mul(way, .045f * size),
        mul(side, .035f * size), p);
  }
  V tail = mad(rump, way, -.12f * size), back = mul(way, -1); // the white mirror
  tri(f, add(tail, mul(up, .16f * size)), add(tail, mul(side, .12f * size)),
      sub(tail, mul(side, .12f * size)), back, back, back, up, up, up,
      (Part){WOOD_HERB, 0, WHITE << 12 | 5, 0});
  if (stag)
    for (int i = -1; i <= 1; i += 2) { // antlers: a beam that bends back and up, three tines
      V a = add(head, add(mul(brow, .06f * size), mul(side, .05f * size * i))),
        b = add(a, add(mul(brow, .30f * size),
                       add(mul(nose, -.18f * size), mul(side, .22f * size * i)))),
        c = add(b, add(mul(brow, .36f * size),
                       add(mul(nose, .10f * size), mul(side, .08f * size * i))));
      V from[5] = {a, b, mul(add(a, b), .5f), b, mul(add(b, c), .5f)},
        to[5] = {b, c, add(a, add(mul(nose, .22f * size), mul(brow, .26f * size))),
                 add(b, add(mul(nose, .22f * size), mul(brow, .16f * size))),
                 add(c, add(mul(nose, -.20f * size), mul(brow, .02f * size)))};
      for (int k = 0; k < 5; k++) {
        V d = sub(to[k], from[k]), e = norm(cross(d, side)), g = norm(cross(d, e));
        float w = (k < 2 ? .030f : .022f) * size;
        box(f, mad(from[k], d, .5f), mul(d, .5f), mul(e, w), mul(g, w),
            (Part){WOOD_HERB, 0, BROWN << 12 | (id + 40), 0});
      }
    }
}
// On the meadow by the brook, from before it comes into the picture: a stag, hinds, a fawn. Two
// drink; when the leaves turn they go into the trees behind. Drawn half as large again as in life,
// to be seen
static void herd(Frame *f) {
  static const struct {
    float x, z, face, size, low, leaves;
  } all[] = {{-103, -372, 100, 1.95f, .8f, 19.92f}, // the stag, broadside; lifts its head at 19.2
             {-98.5f, -380, 127, 1.55f, 1, 19.80f}, // two that drink
             {-95, -375.5f, 122, 1.5f, 1, 19.72f},   {-109, -367, 80, 1.55f, .9f, 19.66f},
             {-106.5f, -364.5f, 95, .9f, 0, 19.62f}, // the fawn beside her
             {-98, -363, 260, 1.5f, 0, 19.58f}};
  if (now.T < 17.8f || now.T > 21.4f)
    return;
  for (int i = 0; i < COUNT(all); i++) {
    float since = fmaxf(now.T - all[i].leaves, 0), going = smooth(0, .25f, since),
          gone = 15 * fmaxf(since - .12f, 0), turn = smooth(0, .35f, since),
          a = lerp(all[i].face, 20 + 6 * (i % 3), turn) * .0174533f,
          b = (20 + 6 * (i % 3)) * .0174533f;
    float low = all[i].low * smooth(.15f, 0, since) * (i ? 1 : smooth(19.35f, 19.1f, now.T));
    if (gone > 26) // among the trees
      gone = 26, going = 0;
    V p = v3(all[i].x + sinf(b) * gone, 0, all[i].z + cosf(b) * gone);
    p.y = ground_at(p.x, p.z);
    deer(f, p, v3(sinf(a), 0, cosf(a)), all[i].size, low, gone / 3.2f + .3f * i, going, i == 0,
         i * 7 + 1);
  }
}
static void burst(Frame *f) { // leaves and splinters where the old tree strikes the ground
  float t = now.T - WOOD_FALLS_AT - .86f;
  if (t < 0 || t > 1.7f)
    return;
  for (int i = 0; i < 170; i++) {
    float along = 8 + 30 * rnd(i, 1, 658), a = 6.28319f * rnd(i, 2, 658),
          v = 5 + 10 * rnd(i, 3, 658), h = 7 + 13 * rnd(i, 4, 658),
          size = (.5f + .7f * rnd(i, 5, 658)) * smooth(1.7f, 1, t);
    V p = v3(WOOD_FALLS.x + along * WOOD_FALLS_X + cosf(a) * v * t, 4 + h * t - 7 * t * t,
             WOOD_FALLS.z + along * WOOD_FALLS_Z + sinf(a) * v * t);
    if (p.y < ground_at(p.x, p.z))
      continue;
    V d = norm(add(luck_way(i, 7), v3(.3f * sinf(t * 9 + i), .3f * cosf(t * 7 + i), 0))),
      s = norm(cross(d, luck_way(i, 8)));
    Part part = {WOOD_SPRAY, 0, (i % 5 == 0 ? HUE_OAK : 3) << 12 | (i & 4095), 0};
    V n = norm(add(d, v3(0, 1, 0)));
    tri(f, mad(p, d, -size), mad(p, s, size * .45f), mad(p, s, -size * .45f), s, s, s, n, n, n,
        part);
    tri(f, mad(p, d, size), mad(p, s, size * .45f), mad(p, s, -size * .45f), s, s, s, n, n, n,
        part);
  }
}

void wood_low_scenery(Frame *f) {
  (void)f;
  n_low = 0;
  before_the_lens();
  by_the_river();
  hedges();
}
void wood_low_world(Frame *f) {
  float T = now.T;
  herd(f);
  burst(f);
  if (T < 11.3f || (T > 86 && T < 107.5f) || T > 116.2f)
    return;
  for (int i = 0; i < n_low; i++) {
    const Low *w = &low[i];
    float k = rise(w->comes, .5f) * (1 - smooth(w->goes, w->goes + .7f, T));
    if (T > 100)
      k = w->kind != REED
              ? 0
              : smooth(108.5f, 111, T + .002f * (w->id & 1023)) * smooth(116.2f, 115, T);
    V o = v3(w->x, w->y - .03f, w->z);
    if (k < .03f || !seen(f, add(o, v3(0, w->size * .5f, 0)), w->size * 1.2f))
      continue;
    if (w->close && w->kind != REED && len(sub(o, f->cam.o)) > 75)
      continue;
    switch (w->kind) {
    case FERN: fern(f, o, w->size, k, w->id); break;
    case TUFT: tuft(f, o, w->size, k, w->id, w->id % 4 ? GREEN : DARK_GREEN, 9, 3, .8f); break;
    case FLOWER: flower(f, o, w->size, k, w->id); break;
    case CUSHION:
      lump(f, o, w->size * k, .5f, .25f, w->id, 0, v3(0, 1, 0), 9, 5,
           (Part){WOOD_HERB, 0, MOSS << 12 | w->id, 0});
      break;
    case REED:
      tuft(f, o, w->size, k, w->id, w->id % 5 ? REEDY : GOLDEN, w->close ? 9 : 5, w->close ? 3 : 1,
           .28f);
      break;
    case HEDGE: bush(f, o, w->size, k, w->id); break;
    }
  }
}
