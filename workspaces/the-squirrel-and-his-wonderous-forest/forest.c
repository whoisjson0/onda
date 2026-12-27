// forest.c: every place where an acorn lies: its number, when it was hidden, when it comes up and
// what tree it becomes. The mounds, the sprouts and the forest all stand where place() says.
#include "story.h"

// ---- the places -----------------------------------------------------------------
// The first ACORNS are the ones we see him hide: in groups, one after the other, with open grass
// between them, and the numbers run in the order he goes. The rest came later, year by year, in
// rings round the old oak.
typedef struct {
  float x, z, r;
  int count;
} Group;
static const Group group[] = {
    {-152, -188, 20, 12}, {-194, -192, 18, 14}, {-241, -168, 19, 9}, {-196, -146, 17, 7},
    {-158, -236, 19, 9},  {-105, -208, 22, 18}, {-112, -158, 14, 7}, {-160, -104, 19, 9},
    {-196, -66, 16, 7},   {-117, -64, 16, 9},   {-78, -117, 18, 11}, {-55, -168, 17, 11},
    {-30, -217, 18, 12},  {8, -176, 19, 14},    {-24, -122, 16, 11}, {49, -141, 20, 20},
};
static const float later_from[] = {84, 700, 1500, 2700, 4600}; // metres from the oak
static const float later_apart[] = {37, 44, 62, 96};           // from one tree to the next

static float ring_holds(int k, float to) { // how many places ring k has up to `to` metres
  float a = later_from[k], b = fminf(later_from[k + 1], to), s = later_apart[k];
  return b > a ? 3.14159f * (b * b - a * a) / (s * s) : 0;
}

static int places_within(float r) {
  float n = ACORNS;
  for (int k = 0; k < COUNT(later_apart); k++)
    n += ring_holds(k, r);
  return n;
}

typedef struct {
  int number;
  float x, z;
} Fixed;
static const Fixed fixed[] = { // the shots need these where they are
    {0, FIELD_X, FIELD_Z},
    {SECOND, SECOND_X, SECOND_Z},
    {FIRST, FIRST_X, FIRST_Z}};

static float room_at(const Place *all, int n, V p) { // metres to the nearest acorn in the ground
  float d = 1e9;
  for (int i = 0; i < COUNT(fixed); i++)
    d = fminf(d, hypotf(fixed[i].x - p.x, fixed[i].z - p.z));
  for (int i = 0; i < n; i++)
    d = fminf(d, hypotf(all[i].x - p.x, all[i].z - p.z));
  return d;
}

// Of many spots in the group he takes one that is free and not far from where he stands.
static V next_place(const Place *all, int n, const Group *g) {
  for (int i = 0; i < COUNT(fixed); i++)
    if (fixed[i].number == n)
      return v3(fixed[i].x, 0, fixed[i].z);
  V best = {0};
  float least = 1e9;
  int strays = rnd(n, 1, 642) < .17f; // now and then one lies by itself
  for (int c = 0; c < 48; c++) {
    float a = 6.28318f * rnd(n, c, 640),
          r = g->r * (strays ? 1.3f + .7f * rnd(n, c, 641) : sqrtf(rnd(n, c, 641)));
    V p = v3(g->x + cosf(a) * r, 0, g->z + sinf(a) * r);
    float want = 5.4f + 5.2f * rnd(n, 0, 642), room = room_at(all, n, p);
    float cost = hypotf(p.x - all[n - 1].x, p.z - all[n - 1].z) + 90 * fmaxf(0, want - room);
    if (cost < least) {
      least = cost;
      best = p;
    }
  }
  return best;
}

// Groves of one colour, and a stranger here and there.
static int crown_ink(float x, float z, int i) {
  static const int colour[] = {INK_TEAL, INK_GREEN, INK_MINT, INK_GOLD, INK_PINK, INK_VIOLET};
  float grove =
      noise(x / 300 + 40, z / 300 + 7, 601) * .75f + noise(x / 95 + 3, z / 95 + 50, 602) * .25f;
  int c = clamp((grove - .22f) / .56f * COUNT(colour), 0, COUNT(colour) - 1);
  return colour[rnd(i, 6, 600) < .12f ? floori(rnd(i, 7, 600) * COUNT(colour)) : c];
}

static Place later_place(const Place *all, int i) {
  float n = i - ACORNS, r = 0, apart = 0;
  for (int k = 0; k < COUNT(later_apart); k++) {
    float holds = ring_holds(k, 1e9);
    apart = later_apart[k];
    r = sqrtf(later_from[k] * later_from[k] + n * apart * apart / 3.14159f);
    if (n < holds)
      break;
    n -= holds;
  }
  float a = i * 2.399963f; // the golden angle spreads them evenly
  Place p = {.x = cosf(a) * r + .7f * apart * (rnd(i, 2, 600) - .5f),
             .z = sinf(a) * r + .7f * apart * (rnd(i, 3, 600) - .5f),
             .hidden = 2,
             .year = 2 + (r - 84) / 130 + 5 * rnd(i, 4, 600)};
  p.tall = (40 + 28 * rnd(i, 5, 600)) * (.6f + .4f * apart / later_apart[0]);
  if (r < 420 && room_at(all, ACORNS, v3(p.x, 0, p.z)) < 17)
    p.tall = 0; // one of his own stands here already
  return p;
}

Place place(int i) {
  enum { MOST = 16000 };
  static Place all[MOST];
  static int ready;
  if (!ready) {
    int n = 0;
    for (int g = 0; g < COUNT(group); g++)
      for (int k = 0; k < group[g].count && n < ACORNS; k++, n++) {
        V p = next_place(all, n, &group[g]);
        // they stand close: one in four has room to grow tall
        float tall = n % 4 == 2 ? 44 + 22 * rnd(n, 5, 600) : 9 + 13 * rnd(n, 5, 600);
        all[n] = (Place){.x = p.x,
                         .z = p.z,
                         .year = .4f + 1.2f * rnd(n, 4, 600),
                         .tall = tall,
                         .hidden = powf((float)n / (ACORNS - 1), HIDE_PACE)};
      }
    for (; n < MOST; n++)
      all[n] = later_place(all, n);
    for (int k = 0; k < MOST; k++) {
      all[k].number = k;
      all[k].luck = rnd(k, 1, 600);
      all[k].ink = crown_ink(all[k].x, all[k].z, k);
    }
    ready = 1;
  }
  return all[i < MOST ? i : MOST - 1];
}

// ---- shapes ---------------------------------------------------------------------
// A leaf folded along its middle and bent down towards its tip.
// d: the way it grows; up: its upper side. open: 0 folded, 1 spread. round: 0 pointed, 1 a coin.
void leaf(Frame *f, V foot, V d, V up, float l, float open, float bend, float round, Part part) {
  enum { STEPS = 8 };
  static const float pointed[STEPS + 1] = {.02f, .18f, .30f, .36f, .36f, .31f, .22f, .11f, 0},
                                     coin[STEPS + 1] = {.03f, .29f, .43f, .50f, .51f,
                                                        .47f, .38f, .24f, .03f};
  d = norm(d);
  V side = norm(cross(up, d)), top = cross(d, side);
  V mid[STEPS + 1], a[STEPS + 1], b[STEPS + 1], na, nb;
  V p = foot;
  float angle = 0;
  for (int i = 0; i <= STEPS; i++) {
    V way = add(mul(d, cosf(angle)), mul(top, -sinf(angle)));
    V face = add(mul(top, cosf(angle)), mul(d, sinf(angle)));
    float half = lerp(pointed[i], coin[i], round) * l;
    mid[i] = p;
    a[i] = add(
        p, add(mul(side, half * (.25f + .75f * open)), mul(face, half * lerp(.9f, .22f, open))));
    b[i] = mad(a[i], side, -2 * half * (.25f + .75f * open));
    p = mad(p, way, l / STEPS);
    angle += bend / STEPS;
  }
  for (int i = 0; i < STEPS; i++) {
    na = norm(cross(sub(mid[i + 1], mid[i]), sub(a[i ? i : 1], mid[i])));
    nb = norm(cross(sub(b[i ? i : 1], mid[i]), sub(mid[i + 1], mid[i])));
    V u = v3(0, (float)i / STEPS, 0), v = v3(0, (i + 1.f) / STEPS, 0), h = v3(1, 0, 0);
    tri(f, mid[i], mid[i + 1], a[i + 1], na, na, na, u, v, add(v, h), part);
    tri(f, mid[i], a[i + 1], a[i], na, na, na, u, add(v, h), add(u, h), part);
    tri(f, mid[i], b[i + 1], mid[i + 1], nb, nb, nb, u, sub(v, h), v, part);
    tri(f, mid[i], b[i], b[i + 1], nb, nb, nb, u, sub(u, h), sub(v, h), part);
  }
}

// A thin stem from a to b that bows out sideways by `bow`.
static V on_stem(V a, V b, V bow, float u) { return add(mix(a, b, u), mul(bow, 4 * u * (1 - u))); }

static void stem(Frame *f, V a, V b, V bow, float ra, float rb, int steps, Part part) {
  for (int i = 0; i < steps; i++) {
    float u = (float)i / steps, v = (i + 1.f) / steps;
    limb(f, on_stem(a, b, bow, u), on_stem(a, b, bow, v), lerp(ra, rb, u), lerp(ra, rb, v), 7,
         part);
  }
}

// Two round leaves on a thin stem, `size` metres high in all. grown: 0 to 1, a little more while it
// springs. facing: where its first leaf points. press: how far something bends that leaf down.
void sprout(Frame *f, V foot, float grown, float size, float facing, float press, int seed) {
  if (grown <= .01f)
    return;
  int moving = NEARSIZE | CASTS;
  float h = size * .82f * grown, open = smooth(.35f, 1, grown);
  V out = v3(sinf(facing), 0, cosf(facing));
  V top = add(foot, add(v3(0, h * (1 - .08f * press), 0), mul(out, h * (.10f + .20f * press))));
  stem(f, mad(foot, v3(0, 1, 0), -.1f * size), top, mul(out, -.10f * h), .048f * size, .030f * size,
       6, (Part){STEM, 0, seed, moving});
  for (int k = 0; k < 2; k++) {
    float s = k ? -1 : 1, rise = lerp(1.45f, k ? .34f : .40f, open) - (k ? 0 : .85f * press);
    V d = add(mul(out, s * cosf(rise)), v3(0, sinf(rise), 0));
    V up = add(mul(out, -s * sinf(rise)), v3(0, cosf(rise), 0));
    up = mad(up, f->sun, .9f); // to the light
    leaf(f, top, d, up, size * (.25f + .75f * open) * (k ? .48f : .54f), open, .5f, 1,
         (Part){SPROUT, 0, seed + 1 + k, moving});
  }
}

// Where the middle of the first leaf is when a grown sprout stands at v3(0, 0, 0).
V sprout_leaf(float size, float facing) {
  return add(mul(v3(sinf(facing), 0, cosf(facing)), .36f * size), v3(0, .93f * size, 0));
}

// ---- a crown --------------------------------------------------------------------
// One bumpy ball of leaves. Its light direction travels in the local coordinates, as in the oak.
enum { MOST_AROUND = 12, MOST_DOWN = 8 };
static void ball(Frame *f, V c, float rx, float ry, int seed, int around, int down, V centre,
                 float whole, Part part) {
  V p[MOST_DOWN + 1][MOST_AROUND + 1], n[MOST_DOWN + 1][MOST_AROUND + 1],
      l[MOST_DOWN + 1][MOST_AROUND + 1];
  float spin = 6.28f * rnd(seed, 0, 610);
  for (int j = 0; j <= down; j++) {
    float w = j * 3.14159f / down, sw = sinf(w), cw = cosf(w);
    for (int i = 0; i <= around; i++) {
      int k = j == 0 || j == down ? 0 : i % around;
      float a = spin + k * 6.28318f / around;
      V u = v3(sw * cosf(a), cw, sw * sinf(a));
      float out = .80f + .40f * rnd(seed, j * 16 + k, 611);
      n[j][i] = u;
      p[j][i] = add(c, v3(u.x * rx * out, u.y * ry * out, u.z * rx * out));
      l[j][i] =
          whole > 0 ? norm(add(mul(u, 1 - whole), mul(norm(sub(p[j][i], centre)), whole))) : u;
    }
  }
  for (int j = 0; j < down; j++)
    for (int i = 0; i < around; i++) {
      if (j > 0)
        tri(f, p[j][i], p[j][i + 1], p[j + 1][i + 1], n[j][i], n[j][i + 1], n[j + 1][i + 1],
            l[j][i], l[j][i + 1], l[j + 1][i + 1], part);
      if (j < down - 1)
        tri(f, p[j][i], p[j + 1][i + 1], p[j + 1][i], n[j][i], n[j + 1][i + 1], n[j + 1][i],
            l[j][i], l[j + 1][i + 1], l[j + 1][i], part);
    }
}

// ---- one tree of any age --------------------------------------------------------
static float grown_at(const Place *p, float year) { // 0 to 1
  float age = year - p->year;
  return age <= 0 ? 0 : 1 - expf(-age / 9) * (1 + age / 9 * .55f);
}

static int part_id(const Place *p) {        // the ink and a number of its own, for the paint
  return (p->ink << 8) | (p->number & 127); // 128 marks the dark core under leaves
}

// Leaves that stand off a crown, so that close by its edge is not that of a stone.
static void leafy_edge(Frame *f, V c, float rx, float ry, float l, V centre, int seed, Part part) {
  enum { LEAVES = 72 };
  for (int i = 0; i < LEAVES; i++) {
    float y = 1 - 1.7f * (i + .5f) / LEAVES, a = i * 2.399963f + seed, w = sqrtf(1 - y * y);
    float out = .98f + .24f * rnd(seed, i, 624);
    V u = v3(w * cosf(a), y, w * sinf(a)),
      at = add(c, v3(u.x * rx * out, u.y * ry * out, u.z * rx * out));
    V x = across_from(u), z = cross(x, u);
    float spin = 6.28f * rnd(seed, i, 625);
    V d = norm(add(add(mul(x, cosf(spin)), mul(z, sinf(spin))), add(mul(u, .5f), v3(0, -.3f, 0))));
    V light = norm(add(add(mul(u, .5f), mul(norm(sub(at, centre)), .7f)),
                       v3(0, .5f * (rnd(seed, i, 626) - .5f), 0)));
    flat_leaf(f, at, d, norm(mad(u, d, -dot(u, d))), l * (.7f + .7f * rnd(seed, i, 627)), light,
              LEAF_FAR, part);
  }
}

// near: the closest the camera comes, in metres for each metre of height. Far ones are one ball.
static void young_tree(Frame *f, const Place *p, float h, float near, int flags) {
  V foot = on_ground(p->x, p->z, -.02f * h);
  Part leaves = {CROWN, 0, part_id(p), flags}, wood = {WOOD, 0, p->number & 0xffff, flags};
  int s = p->number;
  float lean = .10f * h * (rnd(s, 1, 620) - .5f), wide = .27f + .09f * rnd(s, 2, 620);
  V c = add(foot, v3(lean, h * .64f, lean * .7f));
  if (near > 34) {
    ball(f, c, h * (wide + .03f), h * .37f, s, near > 90 ? 5 : 6, near > 90 ? 3 : 4, c, 0, leaves);
    return;
  }
  int sides = near > 12 ? 4 : 7;
  V fork = mix(foot, c, .55f);
  limb(f, foot, fork, h * .030f, h * .020f, sides, wood);
  int balls = near > 16 ? 3 : 6, around = near > 16 ? 6 : near > 5 ? 8 : 11;
  int down = near > 16 ? 4 : near > 5 ? 5 : 7;
  ball(f, mad(c, v3(0, 1, 0), h * .04f), h * wide * .82f, h * .30f, s, around, down, c, .5f,
       leaves);
  for (int k = 0; k < balls; k++) {
    float a = 6.28318f * (k + .6f * rnd(s, k, 621)) / balls, up = rnd(s, k, 622);
    float out = h * wide * lerp(.72f, .42f, up), r = h * wide * (.44f + .18f * rnd(s, k, 623));
    V b = add(c, v3(cosf(a) * out, h * lerp(-.16f, .20f, up), sinf(a) * out));
    ball(f, b, r, r * .82f, s * 7 + k, around, down, c, .6f, leaves);
    if (near * h < 240)
      leafy_edge(f, b, r, r * .82f, fmaxf(.05f * h, 1.1f), c, s * 7 + k, leaves);
    if (near < 14)
      limb(f, mix(foot, fork, .8f), mix(fork, b, .7f), h * .014f, h * .006f, sides - 1, wood);
  }
}

// A head of real leaves, for trees close by. Its leaves lie on a dark core; far away the core is
// most of what one sees, so there it takes the light itself.
static void leafy_head(Frame *f, V c, float r, float l, const Place *p, int seed, int flags) {
  int id = part_id(p), close = stroke_size(f, c) < .03f,
      cards = close ? 60 + 34 * r * r / (l * l) : 26;
  ball(f, c, r * .74f, r * .62f, seed, 9, 6, c, 0, (Part){CROWN, 0, id | close << 7, flags});
  for (int i = 0; i < cards; i++) {
    float y = 1 - 2 * (i + .5f) / cards, a = i * 2.399963f + seed, w = sqrtf(1 - y * y);
    V u = v3(w * cosf(a), y, w * sinf(a));
    float bumps = noise(u.x * 2.1f + seed, u.y * 2.1f + u.z * 1.7f, 612);
    V at = add(c, v3(u.x * r * (.60f + .46f * bumps), u.y * r * (.50f + .42f * bumps),
                     u.z * r * (.60f + .46f * bumps)));
    V x = across_from(u), z = cross(x, u);
    float spin = 6.28f * rnd(i, seed, 613);
    V d =
        norm(add(add(mul(x, cosf(spin)), mul(z, sinf(spin))), add(mul(u, .75f), v3(0, -.25f, 0))));
    V light = norm(add(u, v3(0, .6f * (bumps - .5f), 0)));
    flat_leaf(f, at, d, norm(mad(u, d, -dot(u, d))), l * (.7f + .5f * rnd(i, seed, 614)), light,
              close ? LEAF_ROUND : LEAF_FAR, (Part){CROWN, 0, id, flags});
  }
}

// From sprout to little tree. up: how far the sprout is out, 0 to 1 and a little beyond while it
// springs. k: 0 to 1, then it shoots into a stem that forks and carries two to four uneven heads.
// size: metres of the sprout.
void sapling(Frame *f, const Place *p, float up, float k, float size) {
  int s = p->number, moving = NEARSIZE | CASTS;
  V foot = on_ground(p->x, p->z, 0);
  float turn = 6.28f * p->luck;
  if (k <= 0) {
    sprout(f, foot, up, size, turn, 0, 3000 + s * 4);
    return;
  }
  float tall = size * (4.2f + 4.2f * rnd(s, 8, 600)), h = lerp(size * .82f, tall, smooth(0, 1, k));
  float lean = (.05f + .17f * rnd(s, 9, 600)) * h, away = 6.28f * rnd(s, 10, 600);
  V way = v3(cosf(away), 0, sinf(away)), bow = mul(way, -.09f * h);
  V top = add(foot, add(mul(way, lean), v3(0, h, 0)));
  float thick = .052f * size + .017f * h;
  Part wood = {k > .35f ? WOOD : STEM, 0, s, moving};
  stem(f, mad(foot, v3(0, 1, 0), -.1f), top, bow, thick, thick * .45f, 8, wood);
  float first = 1 - smooth(.35f, .8f, k); // the two leaves it began with
  for (int side = 0; side < 2 && first > .05f; side++) {
    V out = v3(sinf(turn + side * 3.14159f), 0, cosf(turn + side * 3.14159f));
    V d = add(mul(out, .92f), v3(0, .38f, 0));
    V up = add(add(mul(out, -.38f), v3(0, .92f, 0)), mul(f->sun, .9f));
    leaf(f, on_stem(foot, top, bow, lerp(1, .45f, smooth(0, .5f, k))), d, up, .52f * size * first,
         1, .5f, 1, (Part){SPROUT, 0, 3000 + s * 4 + 1 + side, moving});
  }
  int heads = 2 + floori(2.99f * rnd(s, 11, 600));
  for (int i = 0; i < heads; i++) { // the first on top, the others lower on boughs of their own
    float later = .10f * i, swell = smooth(.05f + later, .72f + later, k) +
                                    .12f * sinf(3.14159f * smooth(.45f, 1, k));
    float r =
        tall * (i ? .115f + .075f * rnd(s, 20 + i, 600) : .20f + .04f * rnd(s, 12, 600)) * swell;
    if (r < .12f)
      continue;
    V c = mad(top, v3(0, 1, 0), r * .3f);
    if (i) {
      float a = away + 2.4f * i + 1.2f * rnd(s, 30 + i, 600),
            out = h * (.17f + .07f * rnd(s, 40 + i, 600));
      float high = h * (.88f - .13f * i + .08f * rnd(s, 50 + i, 600));
      V from = on_stem(foot, top, bow, .46f + .10f * rnd(s, 60 + i, 600));
      c = add(foot, add(mul(way, lean * high / h), v3(cosf(a) * out, high, sinf(a) * out)));
      stem(f, from, c, v3(0, -.03f * h, 0), thick * .55f, thick * .3f, 4, wood);
    }
    leafy_head(f, c, r, .56f * size * smooth(.05f, .4f, k), p, s * 5 + i, moving);
  }
}

// ---- mounds ---------------------------------------------------------------------
static float spring_up(float t) { // 0 to 1, a little beyond, and back
  return t <= 0 ? 0 : t >= 1 ? 1 : 1 - (1 - t) * (1 - t) * cosf(t * 7.5f) * (1 - .3f * t);
}

static void mound(Frame *f, float x, float z, float size, int seed) {
  enum { AROUND = 9, RINGS = 3 };
  V p[RINGS + 1][AROUND + 1], n[RINGS + 1][AROUND + 1];
  for (int j = 0; j <= RINGS; j++)
    for (int i = 0; i <= AROUND; i++) {
      int k = j ? i % AROUND : 0;
      float a = k * 6.28318f / AROUND + seed, u = (float)j / RINGS;
      float r = size * u * (.82f + .36f * rnd(seed, j * 16 + k, 630));
      float high = size * .50f * (1 - u * u) * (.85f + .3f * rnd(seed, k, 631));
      p[j][i] = on_ground(x + cosf(a) * r, z + sinf(a) * r, high - (j == RINGS) * .15f * size);
      n[j][i] = norm(v3(cosf(a) * u, 1.05f - .45f * u, sinf(a) * u));
    }
  Part part = {EARTH, 0, 200 + seed, CASTS};
  for (int j = 0; j < RINGS; j++)
    for (int i = 0; i < AROUND; i++) {
      V a = p[j][i], b = p[j + 1][i], c = p[j + 1][i + 1], d = p[j][i + 1];
      tri(f, a, b, c, n[j][i], n[j + 1][i], n[j + 1][i + 1], a, b, c, part);
      if (j)
        tri(f, a, c, d, n[j][i], n[j + 1][i + 1], n[j][i + 1], a, c, d, part);
    }
}

// What is left of a mound after the winter, close to the camera: flat crumbs of earth, some straw
// and an old leaf. The highest crumbs are .12 of its size high.
void old_mound(Frame *f, V foot, float size, int seed) {
  enum { CRUMBS = 70 };
  for (int i = 0; i < CRUMBS; i++) {
    float a = i * 2.399963f + seed,
          out = size * sqrtf((i + .5f) / CRUMBS) * (.8f + .4f * rnd(i, seed, 632));
    float r = size * lerp(.085f, .035f, out / size) * (.6f + .8f * rnd(i, seed, 633));
    V p = on_ground(foot.x + cosf(a) * out, foot.z + sinf(a) * out, size * .07f * (1 - out / size));
    lump(f, p, r, .62f, .55f, i + seed, a, v3(0, 1, 0), 7, 5, (Part){EARTH, .id = i});
  }
  V ink = f->ink[INK_GRASS][0];
  for (int i = 0; i < 6; i++) { // straw
    float a = 6.28f * rnd(i, seed, 634), out = size * (.3f + .8f * rnd(i, seed, 635)),
          w = a + 1.2f + i;
    V p = on_ground(foot.x + cosf(a) * out, foot.z + sinf(a) * out, .05f * size + .02f);
    V d = v3(cosf(w), .16f * rnd(i, seed, 636), sinf(w));
    V mid = mad(p, d, size * (.15f + .2f * rnd(i, seed, 637)));
    V bent =
        norm(add(d, v3(.5f * (rnd(i, seed, 638) - .5f), .1f, .5f * (rnd(i, seed, 639) - .5f))));
    line(f, p, mid, .024f, ink, (Pen){.min = 1.4f});
    line(f, mid, mad(mid, bent, size * (.15f + .25f * rnd(i, seed, 640))), .018f, ink,
         (Pen){.min = 1.2f});
  }
  V p = on_ground(foot.x + .5f * size, foot.z + .5f * size, .10f * size),
    n = norm(v3(-.3f, 1, -.35f));
  V d = norm(v3(.8f, .15f, -.5f));
  flat_leaf(f, p, d, norm(mad(n, d, -dot(n, d))), .62f, n, LEAF_OAK,
            (Part){LOOSE_LEAF, 0, seed, CASTS});
}

void mounds(Frame *f, float done, float size) { // done: 0 to 1, how many are in the ground
  for (int i = 0; i < ACORNS; i++) {
    Place p = place(i);
    float up = spring_up((done - p.hidden) * 9);
    if (up > 0)
      mound(f, p.x, p.z, size * up * (.62f + .75f * p.luck * p.luck), i);
  }
}

// ---- the whole forest -----------------------------------------------------------
static float nearness(const Frame *f, const Place *p, float h) { // metres away for each of height
  V o = f->plan ? f->plan->mid : f->cam.o;
  float d = f->plan ? camera_near(f, p->x, p->z) : hypotf(o.x - p->x, o.z - p->z);
  return hypotf(d, fmaxf(0, o.y - height(p->x, p->z) - h)) / h;
}

void forest(Frame *f, float year, float reach, int still, int flags) {
  int n = places_within(reach);
  for (int i = 0; i < n; i++) {
    Place p = place(i);
    float grown = grown_at(&p, year), h = p.tall * grown;
    if (h < .8f)
      continue;
    V middle = on_ground(p.x, p.z, h * .5f);
    if (!(still ? seen_ever(f, middle, h * .7f) : seen(f, middle, h * .7f)))
      continue;
    young_tree(f, &p, h, nearness(f, &p, p.tall), flags);
  }
}

// A ball and a disc of its size that faces the sun throw the same shadow, and the disc is cheap.
void forest_shadows(Frame *f, float year, float reach) {
  V right = norm(cross(v3(0, 1, 0), f->sun)), up = cross(f->sun, right);
  int n = places_within(reach);
  for (int i = 0; i < n; i++) {
    Place p = place(i);
    float h = p.tall * grown_at(&p, year), wide = (.30f + .09f * rnd(i, 2, 620)) * h;
    if (h < 3)
      continue;
    V c = on_ground(p.x, p.z, h * .62f), corner[8];
    for (int k = 0; k < 8; k++) {
      float a = k * .7854f;
      corner[k] = add(c, add(mul(right, cosf(a) * wide), mul(up, sinf(a) * h * .36f)));
    }
    for (int k = 1; k < 7; k++)
      tri(f, corner[0], corner[k], corner[k + 1], f->sun, f->sun, f->sun, c, c, c, (Part){CROWN});
  }
}
