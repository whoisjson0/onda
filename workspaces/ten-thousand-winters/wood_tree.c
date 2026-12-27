// wood_tree.c: trees. Each kind is grown once, a few of every kind, one metre high;
// a tree in the picture is such a model, turned, stretched, bent, and opened as far as it has
// grown.
#include "wood_tree.h"

// ---- colours ----------------------------------------------------------------------------------
static const float HUE[HUES][3] = {
    {.50f, .73f, .27f}, {.56f, .77f, .28f}, {.44f, .66f, .27f}, {.62f, .78f, .28f},
    {.40f, .62f, .28f}, {.52f, .70f, .24f}, {.70f, .78f, .28f}, {.46f, .70f, .33f},
    {.82f, .78f, .26f},                                         // birches, the last gold
    {.20f, .42f, .33f}, {.17f, .37f, .32f}, {.25f, .46f, .30f}, // spruces
    {.56f, .70f, .42f}, {.36f, .56f, .24f}, {.42f, .60f, .26f}, {.96f, .80f, .82f}};

static V hue_of(int id) {
  return v3(HUE[id >> 12 & 15][0], HUE[id >> 12 & 15][1], HUE[id >> 12 & 15][2]);
}

float wood_year(float x, float z) {
  if (now.T < 17.5f || now.T > 28)
    return now.T < 20 ? -1 : 9;
  float dx = x + 70, dz = z + 500,
        late = .5f * log2f(1 + sqrtf(dx * dx + dz * dz) / 50) +
               .5f * (noise(x / 90, z / 90, 648) - .5f);
  return (now.T - 18.1f - late) / BEAT;
}

static V in_season(V c, float q, float luck) {
  q += .5f * (luck - .5f);
  if (q < 0 || q > 7)
    return c;
  if (q < 1)
    return mul(c, .72f);
  if (q < 2.3f)
    return luck < .45f  ? v3(1.f, .74f, .18f)
           : luck < .8f ? v3(.95f, .52f, .15f)
                        : v3(.80f, .30f, .16f);
  if (q < 4.3f)
    return luck < .7f ? v3(.92f, .94f, 1) : v3(.74f, .72f, .86f);
  return mix(v3(.70f, .88f, .32f), c, smooth(5, 7, q));
}

V wood_paint_leaf(const Frame *f, Spot *s) { // local: the way it faces for the light
  V n = norm(s->local), to = norm(sub(s->p, f->cam.o));
  float d = dot(n, f->sun), luck = rnd(s->id, 1, 610), through = dot(to, f->sun);
  float open = len(s->local); // below 1: deep in the crown, where little light comes
  int tone = d > .26f ? 0 : d > -.16f ? 1 : 2;
  if (s->shadow && tone < 2)
    tone++;
  if (open < .8f)
    tone = open < .6f || tone ? 2 : 1;
  if (s->p.y < f->sunline && tone == 0)
    tone = 1;
  V c = hue_of(s->id);
  float own = rnd(s->id, 2, 610);
  c = own < .25f  ? mul(c, .86f)
      : own > .9f ? add(c, v3(.09f, .06f, .0f))
      : own > .6f ? mul(c, 1.07f)
                  : c;
  float q = wood_year(s->p.x, s->p.z);
  int kind = s->id >> 12 & 15, green = kind >= HUE_SPRUCE && kind < HUE_WILLOW;
  if (green) {
    if (q > 2.2f && q < 4.3f && n.y > .30f && luck < .75f)
      c = v3(.92f, .94f, 1);
  } else
    c = in_season(c, q, luck);
  if (green && now.T > 107) {
    int lies = n.y > .30f && luck < .42f * smooth(112.8f, 115, now.T);
    tone = lies ? 0 : 2;
    c = lies ? v3(.94f, .96f, 1) : mul(c, .8f);
    n = lies ? n : v3(n.x, 0, n.z);
  }
  // against the sun the light shines through a leaf
  int dawn = now.T > 11.7f && now.T < 12.6f; // leaf after leaf as the sun comes up
  if (!s->shadow && (dawn || (s->p.y > f->sunline && f->sun.y > -.01f)) && tone > 0 && open > .8f &&
      luck < .62f * smooth(.45f, 1, through) * (dawn ? smooth(11.8f, 12.6f, now.T) : 1)) {
    tone = 0;
    if (kind < HUE_SPRUCE && (q < 0 || q > 4.5f))
      c = mix(c, v3(.80f, .92f, .30f), .40f);
  }
  s->tone = tone;
  s->n = n;
  return coat(f, s, c);
}

V wood_paint_far(const Frame *f,
                 Spot *s) { // clumps of leaves, whole crowns. local as in wood_paint_leaf
  float open = len(s->local), jn = s->jn;
  V n = norm(s->local), c = hue_of(s->id);
  float d = dot(n, f->sun) + .24f * n.y + .16f * jn;
  int tone = d > .34f   ? 0
             : d > .02f ? 1
                        : 2,
      kind = s->id >> 12 & 15, evergreen = kind >= HUE_SPRUCE && kind < HUE_WILLOW;
  if (tone == 0 && (s->p.y < f->sunline || (s->shadow && !(n.y > .55f && open > .9f))))
    tone = 1;
  if (open + .1f * jn < .66f || (tone == 1 && open + .1f * jn < .82f))
    tone = 2;
  float q = wood_year(s->p.x, s->p.z), luck = rnd(s->id >> 3 & 511, 3, 610); // one tree, one colour
  if (!evergreen && now.T < 36 && (q < .8f || q > 4.3f)) { // the light lies on bunches of leaves
    float size = clamp(s->dist / 70, .9f, 2.2f),
          bunch = noise((s->p.x - s->p.z) / size, (1.5f * s->p.y + .4f * s->p.x) / size, 655) +
                  .10f * n.y;
    float calm = .4f * smooth(32.5f, 33.2f, now.T); // whole crowns while they are felled
    if (bunch > .60f + calm && tone > 0 && n.y > -.35f)
      tone--;
    else if (bunch < .32f - calm && tone < 2)
      tone++;
  }
  if (!evergreen)
    c = in_season(c, q, luck);
  if (tone == 0 && !evergreen && now.T < 27 && (q < 1 || q > 4.3f)) // the low sun
    c = mix(c, v3(.86f, .86f, .30f), .42f * smooth(27, 20, now.T));
  float lag = q + .5f * (luck - .5f);
  if (lag > 2.3f && lag < 4.3f) // snow lies on it; below are bare branches
    c = n.y + .3f * jn > (evergreen ? .42f : .12f) ? v3(.93f, .95f, 1)
        : evergreen                                ? c
                                                   : v3(.52f, .42f, .52f);
  else if (tone == 2 && (evergreen || lag < 1 || lag > 4.3f))
    c = mix(c, v3(.26f, .58f, .50f), .40f);
  if (!evergreen && now.T > DARKEST && now.T < 113)
    c = mul(c, 1 - .45f * smooth(70, 150, s->dist) * smooth(113, 112.2f, now.T));
  if (evergreen && now.T > 107) { // dark cones, and snow on the ends of the boughs
    float lies = smooth(112.8f, 114.9f, now.T);
    int snow = open + .03f * jn > lerp(1.04f, .835f, lies) && n.y > -.2f;
    float lit = dot(n, f->sun) + .3f * n.y;
    tone = snow ? (lit > .30f ? 0 : 1) : 2;
    c = snow ? v3(.90f, .95f, 1) : v3(.16f, .27f, .34f);
    n = v3(n.x, .2f, n.z); // too steep for coat() to lay its moss on it
  }
  s->tone = tone;
  s->n = n;
  return coat(f, s, mul(c, 1 + .10f * jn));
}

V wood_paint_twig(const Frame *f, Spot *s) {
  if (s->id == 4094) { // the snow that lies along a bough
    s->n.y = fminf(s->n.y, .29f);
    s->tone = s->tone == 2 ? 1 : 0;
    return coat(f, s, v3(.94f, .96f, 1));
  }
  return coat(f, s,
              s->id == 4095   ? v3(.80f, .76f, .74f)
              : s->id == 4093 ? v3(.96f, .80f, .52f)
                              : v3(.40f, .28f, .27f));
}

V wood_paint_bark(const Frame *f, Spot *s) { // local: angle, metres up, the tree's own number
  float a = s->local.x, y = s->local.y, seed = s->local.z;
  int id = (int)(seed + .5f);
  V c = s->jn > .25f ? v3(.98f, .90f, .84f) : v3(.95f, .94f, .90f);
  const V dark = v3(.16f, .14f, .18f);
  float turn = a / 6.28319f; // 0..1 round the trunk
  // fine rings, broken
  float row = floorf(y / .115f), in = y / .115f - row;
  if (s->dist < 26) {
    float at = rnd((int)row, id, 602), wide = .05f + .16f * rnd((int)row, id, 603);
    float off = fabsf(turn - at);
    off = off > .5f ? 1 - off : off;
    if (rnd((int)row, id, 604) < .62f && off < wide && fabsf(in - .5f) < .17f * (1.1f - off / wide))
      c = v3(.50f, .42f, .44f);
  }
  // black scars and eyes
  float big = floorf(y / .62f), up = y / .62f - big, at = rnd((int)big, id, 605);
  float off = fabsf(turn - at);
  off = off > .5f ? 1 - off : off;
  float half = .07f + .17f * rnd((int)big, id, 606), tall = .10f + .17f * rnd((int)big, id, 607);
  float mid = .5f + .5f * (off / half) * (off / half) * tall * 2;
  if (rnd((int)big, id, 608) < .80f && off < half && fabsf(up - mid) < tall * (1 - off / half))
    c = dark;
  // the cracked foot
  float foot =
      1.5f * noise(turn * 9, seed, 609) * (.6f + .8f * noise(turn * 27, y * 2 + seed, 609));
  if (y < foot)
    c = s->jn > .1f ? v3(.30f, .25f, .28f) : dark;
  if (now.T >
      106) { // white bark catches the moon near the lens; from afar the wood is dark until it snows
    float dark_yet = smooth(70, 150, s->dist) * smooth(113, 112.2f, now.T);
    if (s->tone > 0 && dark_yet < .5f)
      s->tone--;
    c = mul(c, 1 - .6f * dark_yet);
  }
  return coat(f, s, c);
}

// ---- the models: one metre high, the trunk along y --------------------------------------------
typedef struct {
  V p, d, side, n;
  float l, w, open;
} Leaf; // foot, way (both 1 long), light normal, length, half width, 1: near the light, less: deep
        // inside
typedef struct {
  V a, b, c;
  float r;
  int leafy;
} Bough;
typedef struct {
  V p;
  float r, high, open;
} Clump; // middle, half width, half height
enum { VARIANTS = 5, LEAVES = 2100, NEEDLES = 1500, MOST_BOUGHS = 280 };
// The leaves lie in no order: the first few, drawn larger, are the same crown seen from afar
typedef struct {
  Leaf leaf[LEAVES];
  int n;
  Bough bough[MOST_BOUGHS];
  int boughs;
} Model; // and a crown of clumps, for more than 40 m
static Model model[KINDS][VARIANTS];

static V luck3(int a, int b, int c) {
  return v3(rnd(a, b, c) - .5f, rnd(a, b + 1, c) - .5f, rnd(a, b + 2, c) - .5f);
}

static float girth(int kind,
                   float u) { // how far the crown reaches out at height u, for a tree of height 1
  if (kind == SPRUCE)
    return .012f + .165f * powf(clamp(1 - (u - .06f) / .94f, 0, 1), .9f);
  if (kind == POPLAR)
    return .085f * powf(sinf(3.1416f * clamp((u - .06f) / .96f, 0, 1)), .6f);
  if (kind == OAK)
    return .40f * powf(sinf(3.1416f * clamp((u - .16f) / .86f, 0, 1)), .62f);
  if (kind == WILLOW)
    return .36f * powf(sinf(3.1416f * clamp((u - .14f) / .90f, 0, 1)), .7f);
  return .172f * powf(sinf(3.1416f * powf(clamp((u - .20f) / .82f, 0, 1), .78f)), .8f);
}

static V on_bough(const Bough *b, float v) { // a bow through its three points
  return add(add(mul(b->a, (1 - v) * (1 - v)), mul(b->b, 2 * v * (1 - v))), mul(b->c, v * v));
}

static void add_leaf(Model *m, V p, V d, V side, V n, float l, float w) {
  d = norm(d);
  side = norm(mad(side, d, -dot(side, d)));
  m->leaf[m->n++] = (Leaf){p, d, side, norm(n), l, w, 1};
}

static void grow_spruce(Model *m, int seed) {
  for (int k = 0; k < NEEDLES; k++) {
    int i = (int)((k * 677ll) % NEEDLES);
    float q = (i + rnd(i, 1, seed)) / NEEDLES, u = .05f + .95f * (1 - powf(1 - q, .56f)),
          R = girth(SPRUCE, u) * (.72f + .5f * rnd(i, 2, seed));
    float a = i * 2.39996f + rnd(i, 3, seed), c = cosf(a), s = sinf(a), l = fmaxf(R * .95f, .025f);
    V p = v3(c * R * .12f, u, s * R * .12f);
    add_leaf(m, p, v3(c, -.62f + .3f * rnd(i, 4, seed), s), v3(-s, 0, c),
             add(v3(c * .85f, .55f, s * .85f), mul(luck3(i, 5, seed), .5f)), l, l * .17f);
    m->leaf[m->n - 1].open = u < .2f ? .5f : u < .34f ? .7f : 1;
  }
}

static void grow_crown(Model *m, int kind, int seed) {
  enum { NB = 34 };
  int n = LEAVES, nb = NB;
  float from = kind == BIRCH    ? .27f
               : kind == POPLAR ? .10f
                                : .22f,
        wide_crown = kind == OAK || kind == WILLOW ? 1.9f : 1;
  float weight[40], sum = 0;
  for (int i = 0; i < nb; i++) { // up and out, then over
    float u = from + (.95f - from) * (i + .7f * rnd(i, 1, seed)) / nb,
          R = girth(kind, u) * (.78f + .4f * rnd(i, 2, seed));
    float a = i * 2.39996f + .7f * rnd(i, 3, seed) + seed, c = cosf(a), s = sinf(a);
    float lift = kind == POPLAR ? 1.9f : kind == BIRCH ? .75f : .45f;
    float low = fminf(R * lift, 1 - u);
    Bough b = {v3(0, u - low * .55f, 0), v3(c * R * .55f, u + low * .32f, s * R * .55f),
               v3(c * R, u + low * (kind == BIRCH ? .12f : .3f), s * R), .0011f + .0085f * R, 1};
    m->bough[m->boughs++] = b;
    sum += weight[i] = R + .02f;
  }
  int k = 0;
  float upto = weight[0];
  for (int j_ = 0; j_ < n; j_++) {
    int i = (int)((j_ * 1009ll) % n);
    k = 0, upto = weight[0];
    while (k < nb - 1 && (i + .5f) / n * sum > upto)
      upto += weight[++k];
    const Bough *b = &m->bough[k];
    // twigs hang from the bough, and leaves sit along the twigs
    int twig = (int)(rnd(i, 4, seed) * 7);
    float v = .34f + .70f * (twig + .5f + .5f * rnd(twig, k, seed + 9)) / 7;
    float drop = (kind == BIRCH    ? .035f + .085f * rnd(twig, k, seed + 10)
                  : kind == WILLOW ? .20f
                                   : .05f) *
                 rnd(i, 5, seed);
    V out = norm(v3(b->c.x, 0, b->c.z)), j = luck3(i, 6, seed), p = on_bough(b, v);
    if (kind == BIRCH && (i % 9) == 0 && m->boughs < MOST_BOUGHS) // one of the twigs one can see
      m->bough[m->boughs++] =
          (Bough){p, add(p, v3(out.x * .022f + .030f * j.x, -.012f, out.z * .022f + .030f * j.z)),
                  add(p, v3(out.x * .016f + .045f * j.z, -.035f - .075f * rnd(i, 20, seed),
                            out.z * .016f - .045f * j.x)),
                  .0004f, 0};
    float loose = (kind == BIRCH ? .022f : .07f);
    p = add(p, add(mul(j, loose), v3(0, -drop, 0)));
    V n_ = add(v3(p.x * 6 / wide_crown, (p.y - .60f) * (kind == BIRCH ? 1.7f : 2.2f),
                  p.z * 6 / wide_crown),
               mul(luck3(i, 11, seed), kind == BIRCH ? .62f : .5f));
    V d = kind == POPLAR
              ? add(v3(out.x * .4f, 1, out.z * .4f), mul(j, .9f))
              : add(v3(out.x * .45f, kind == OAK ? -.25f : -.9f, out.z * .45f), mul(j, 1.5f));
    V side = add(cross(d, out), mul(luck3(i, 14, seed), 1.3f));
    float l = .0145f * (.72f + .56f * rnd(i, 17, seed)) *
              (kind == OAK      ? 1.9f
               : kind == WILLOW ? 2.4f
               : kind == POPLAR ? 1.05f
                                : 1);
    add_leaf(m, p, d, side, n_, l, l * (kind == WILLOW ? .17f : kind == OAK ? .42f : .33f));
    float inside = sqrtf(p.x * p.x + p.z * p.z) / (girth(kind, p.y) + .02f);
    if (p.y < .50f + .10f * rnd(i, 18, seed) ||
        (inside < .45f && p.y < .85f)) // crowns stand close: below and inside it is dark
      m->leaf[m->n - 1].open = p.y < .42f ? .5f : .7f;
  }
}

static const Model *model_of(int kind, int id) {
  int v = (id >> 2) % VARIANTS;
  Model *m = &model[kind][v];
  if (!m->n) {
    if (kind == SPRUCE)
      grow_spruce(m, 700 + 50 * kind + 7 * v);
    else
      grow_crown(m, kind, 700 + 50 * kind + 7 * v);
  }
  return m;
}

// ---- drawing ------------------------------------------------------------------------------------
float wood_spring(float k) {
  if (k <= 0)
    return 0;
  if (k >= 1)
    return 1;
  float q = k - 1;
  return 1 + q * q * (2.5f * q + 1.5f);
}

int wood_level(float near) {
  return near < 13    ? FINE
         : near < 32  ? CLOSE
         : near < 76  ? PLAIN
         : near < 130 ? COARSE
         : near < 320 ? ROUGH
         : near < 600 ? MASS
                      : BUMP;
}

typedef struct {
  V o, X, Y, Z, bow, nx, ny, nz;
  float open, lying;                          // lying 1: felled, on the ground
} Pose;                                       // a model's place in the world
static float opened(const Pose *q, float u) { // boughs and leaves unfold from below
  float k = clamp((q->open - .10f - .54f * u) / .32f, 0, 1), b = k - 1;
  return k <= 0 ? 0 : 1 + b * b * (3.4f * b + 2.4f);
}
static V put(const Pose *q, V p, float open) {
  float x = p.x * open, z = p.z * open, y2 = p.y * p.y;
  return v3(q->o.x + q->X.x * x + q->Y.x * p.y + q->Z.x * z + q->bow.x * y2,
            q->o.y + q->X.y * x + q->Y.y * p.y + q->Z.y * z + q->bow.y * y2,
            q->o.z + q->X.z * x + q->Y.z * p.y + q->Z.z * z + q->bow.z * y2);
}
static V way(const Pose *q, V n) {
  return add(add(mul(q->nx, n.x), mul(q->ny, n.y)), mul(q->nz, n.z));
}

static void tube(Frame *f, V a, V b, float ra, float rb, int sides, float ya, float yb, float seed,
                 Part p) {
  V d = norm(sub(b, a)), x = norm(cross(d, fabsf(d.y) > .9f ? v3(1, 0, 0) : v3(0, 1, 0))),
    z = cross(x, d);
  for (int i = 0; i < sides; i++) {
    float s = i * 6.28319f / sides, t = (i + 1) * 6.28319f / sides;
    V u = add(mul(x, cosf(s)), mul(z, sinf(s))), v = add(mul(x, cosf(t)), mul(z, sinf(t)));
    V A = mad(a, u, ra), B = mad(a, v, ra), C = mad(b, v, rb), D = mad(b, u, rb);
    V la = v3(s, ya, seed), lb = v3(t, ya, seed), lc = v3(t, yb, seed), ld = v3(s, yb, seed);
    tri(f, A, B, C, u, v, v, la, lb, lc, p);
    if (rb > 0)
      tri(f, A, C, D, u, v, u, la, lc, ld, p);
  }
}

static void trunk(Frame *f, const Pose *q, const Standing *t, float high, float away) {
  static const int SIDES[] = {10, 6, 3, 3, 3}, PARTS[] = {14, 7, 3, 1, 1};
  float thick = t->size *
                (t->kind == OAK || t->kind == WILLOW ? .034f
                 : t->kind == SPRUCE                 ? .013f
                                                     : .0105f) *
                (.35f + .65f * t->grown);
  int level = t->level > ROUGH ? ROUGH : t->level, now_ = away > 130  ? ROUGH
                                                          : away > 70 ? COARSE
                                                          : away > 40 ? PLAIN
                                                                      : FINE;
  if (now_ > level)
    level = now_;
  if (t->bare)
    thick *= 1.25f, level = level > PLAIN ? PLAIN : level;
  int parts = PARTS[level], white = t->kind == BIRCH || t->bare;
  Part bark = {white ? WOOD_BARK : WOOD_TWIG, GRAIN_X, t->id, 0};
  float top = t->kind == OAK || t->kind == WILLOW ? (t->bare ? .92f : .62f)
              : t->kind == SPRUCE && now.T > 107 && t->level <= COARSE
                  ? .74f - .30f * t->load // its tip is bent
                  : .96f;
  for (int j = 0; j < parts; j++) {
    float u = top * j / parts, v = top * (j + 1) / parts;
    float ra = thick * (1.02f - .93f * u / top) * (j ? 1 : 1.35f),
          rb = thick * (1.02f - .93f * v / top);
    tube(f, put(q, v3(0, u, 0), 1), put(q, v3(0, v, 0), 1), ra, rb, SIDES[level], u * high,
         v * high, t->id & 1023, bark);
  }
}

static void loose(Frame *f, V foot, V out, V light, float size, int seed,
                  Part p) { // one spray that stands off a crown
  V d = norm(add(out, mul(luck3(seed, 1, 626), 1.1f))),
    side = norm(cross(d, add(out, luck3(seed, 4, 626)))), g = cross(d, side);
  V a = mad(foot, d, -.25f * size), m = mad(foot, d, .3f * size),
    tip = mad(foot, d, size * (.75f + .5f * rnd(seed, 7, 626)));
  float w = size * (.26f + .16f * rnd(seed, 8, 626));
  V r = mad(m, side, w), l = mad(m, side, -w);
  tri(f, a, r, l, g, g, g, light, light, light, p);
  tri(f, r, tip, l, g, g, g, light, light, light, p);
}

// A triangle of a closed crown. From afar those on its far side are left out: nobody sees them
static void skin(Frame *f, V a, V b, V c, V na, V nb, V nc, V la, V lb, V lc, float away, Part p) {
  if (away > 150) {
    V g = cross(sub(b, a), sub(c, a)), to = sub(a, f->cam.o), n = add(na, add(nb, nc));
    if (dot(g, to) * dot(g, n) > 0)
      return;
  }
  tri(f, a, b, c, na, nb, nc, la, lb, lc, p);
}

static void clump(Frame *f, const Pose *q, const Clump *b, float open, float fringe, int seed,
                  int sides, int from, int single,
                  Part p) { // from: 1 leaves its underside out, 2 only a cap. single: lit for
                            // itself // an uneven ball of leaves
  static const float RING[3][3] = {{-.72f, .60f, -.45f},
                                   {.0f, 1, .15f},
                                   {.66f, .70f, .8f}}; // height, width, how far it looks up
  enum { MOST = 7 };
  V a[3][MOST], n[3][MOST], top = put(q, add(b->p, v3(0, b->high, 0)), open), nt = q->ny;
  V out = norm(v3(b->p.x, .02f, b->p.z));
  for (int j = from < 2 ? from : 1; j < (from < 2 ? 3 : 2); j++)
    for (int i = 0; i < sides; i++) {
      float t = seed + (i + .5f * j) * 6.28319f / sides,
            w = b->r * RING[j][1] * (.78f + .44f * rnd(seed, i + 8 * j, 621)), c = cosf(t),
            s = sinf(t);
      a[j][i] =
          put(q,
              add(b->p, v3(c * w, b->high * (RING[j][0] + .22f * (rnd(seed, i + 8 * j, 622) - .5f)),
                           s * w)),
              open);
      float dark = j == 0 ? .5f : j == 1 ? b->open * (single ? .84f : .9f) : single ? 1 : b->open;
      n[j][i] = mul(norm(add(way(q, add(v3(c, RING[j][2], s), mul(out, single ? .24f : .55f))),
                             v3(0, 1.1f * q->lying, 0))),
                    fmaxf(dark, .5f));
    }
  nt = mul(nt, single ? 1 : b->open);
  float dist = len(sub(top, f->cam.o));
  if (fringe > .02f)
    for (int k = 0; k <= (from ? sides : 3 * sides); k++) { // its edge is made of leaves
      int up = k == (from ? sides : 3 * sides), j = from ? 1 + (k & 1) : k / sides % 3,
          i = k % sides;
      float all = !up && !j ? smooth(78, 52, dist) : 1; // from afar nobody sees its underside
      if (all < .05f)
        continue;
      V at = up ? top : a[j][i], w = norm(up ? add(q->ny, mul(luck3(seed, 9, 626), .8f))
                                             : add(norm(n[j][i]), v3(0, j == 2 ? -.1f : -.75f, 0)));
      loose(f, at, w, up ? nt : n[j][i], all * fringe * (from ? 1 : .8f), seed * 16 + k, p);
    }
  for (int i = 0; i < sides; i++) {
    int m = (i + 1) % sides;
    if (from == 2) {
      skin(f, a[1][i], a[1][m], top, norm(n[1][i]), norm(n[1][m]), norm(nt), n[1][i], n[1][m], nt,
           dist, p);
      continue;
    }
    for (int j = from; j < 2; j++) {
      V A = a[j][i], B = a[j][m], C = a[j + 1][i], D = a[j + 1][m], na = n[j][i], nb = n[j][m],
        nc = n[j + 1][i], nd = n[j + 1][m];
      skin(f, A, B, C, norm(na), norm(nb), norm(nc), na, nb, nc, dist, p);
      skin(f, B, D, C, norm(nb), norm(nd), norm(nc), nb, nd, nc, dist, p);
    }
    skin(f, a[2][i], a[2][m], top, norm(n[2][i]), norm(n[2][m]), norm(nt), n[2][i], n[2][m], nt,
         dist, p);
  }
}

static void tiers(Frame *f, const Pose *q, const Standing *t, int many, int sides, float wide,
                  float grow, float fringe, Part p) { // a spruce: hems over one another
  float away = len(sub(q->o, f->cam.o));
  for (int j = 0; j < many; j++) {
    float y0 = .05f + .84f * j / many, y1 = j == many - 1 ? 1 : y0 + 1.45f / many + .06f,
          w = wide * (1 - .92f * y0) * grow;
    float open = opened(q, y0), dark = j == 0 ? .6f : .8f;
    V top = put(q, v3(0, y1, 0), open), last = {0}, first = {0}, nl = {0}, nf = {0};
    for (int i = 0; i <= sides; i++) {
      float a = t->id + i * 6.28319f / sides + 1.3f * j,
            w1 = w * (.74f + .52f * rnd(t->id, i + 8 * j, 621));
      V e = i == sides
                ? first
                : put(q, v3(cosf(a) * w1, y0 - .05f * rnd(t->id, i + 8 * j, 622), sinf(a) * w1),
                      open);
      V n = i == sides ? nf : norm(way(q, v3(cosf(a), .42f, sinf(a))));
      if (!i)
        first = e, nf = n;
      else {
        V m = norm(add(n, nl));
        skin(f, last, e, top, nl, n, m, mul(nl, dark), mul(n, dark), m, away, p);
      }
      if (fringe > .02f && i < sides) // the tips of the boughs hang over the hem
        loose(f, e, norm(add(n, v3(0, -.9f, 0))), mul(n, dark), fringe * (1.25f - .7f * y0),
              t->id * 64 + j * 8 + i, p);
      last = e, nl = n;
    }
  }
}

// A fir under snow: boughs one by one, uneven and hanging, gaps between them, a lump of snow on
// each
typedef struct {
  float x, z;   // its own tip, by the usual weight
  float lx, lz; // and how the last snow pulls all of its upper half over
  float load;
} Bend;
static V fir_at(const Pose *q, float x, float y, float z, Bend b) {
  float u = fmaxf(y - .72f, 0), v = fmaxf(y - .40f, 0);
  return put(q,
             v3(x + b.x * u * u + b.lx * v * v, y - .35f * u * u - .62f * b.load * v * v,
                z + b.z * u * u + b.lz * v * v),
             1);
}
static void snow_fir(Frame *f, const Pose *q, const Standing *t, float grow, Part p) {
  int close = t->level <= PLAIN, whorls = close ? 13 : 10, sides = close ? 7 : 6, steps = 3;
  float lean = t->id * 1.7f, over = t->way - 6.28319f * rnd(t->id, 3, 630), load = t->load;
  Bend bend = {.55f * cosf(lean), .55f * sinf(lean), .8f * load * cosf(over),
               .8f * load * sinf(over), load};
  for (int i = 0; i < 6; i++) { // the dark within
    float a = lean + i * 1.0472f, b = a + 1.0472f, r = .055f * grow;
    V na = way(q, v3(cosf(a), 0, sinf(a))), nb = way(q, v3(cosf(b), 0, sinf(b)));
    tri(f, fir_at(q, cosf(a) * r, .07f, sinf(a) * r, bend),
        fir_at(q, cosf(b) * r, .07f, sinf(b) * r, bend), fir_at(q, 0, .97f, 0, bend), na, nb, na,
        mul(na, .6f), mul(nb, .6f), mul(na, .6f), p);
  }
  for (int j = 0; j < whorls; j++)
    for (int i = 0; i < sides; i++) {
      int k = t->id * 97 + j * 16 + i;
      float luck = rnd(k, 1, 680),
            y = .11f + .86f * powf((j + .75f * (rnd(k, 2, 680) - .5f)) / whorls, .92f);
      if (y < .08f || (luck < .13f && j)) // a gap
        continue;
      float a = lean + (i + .5f * (j & 1) + .7f * (rnd(k, 3, 680) - .5f)) * 6.28319f / sides,
            lng = (.215f * powf(1 - y, .82f) + .012f) * (.62f + .62f * rnd(k, 4, 680)) *
                  (1 - .22f * load) * grow,
            sag = lng * (.42f + .35f * rnd(k, 5, 680) + .85f * load), wide = .006f + .40f * lng,
            c = cosf(a), s = sinf(a),
            heap = (.010f + .075f * lng) * (.6f + .8f * rnd(k, 6, 680)) * (1 + 1.3f * load),
            from = .06f + .22f * rnd(k, 7, 680), to = .72f + .34f * rnd(k, 8, 680);
      V n0 = norm(way(q, v3(c * .5f, 1, s * .5f))),
        nl = norm(way(q, v3(c * .3f - s, .25f, s * .3f + c))),
        nr = norm(way(q, v3(c * .3f + s, .25f, s * .3f - c))), was[3] = {{0}}, old[3] = {{0}};
      for (int m = 0; m <= steps; m++) { // the needles: a tent whose hems hang
        float u = (float)m / steps, r = .012f + lng * u,
              w = wide * (m == steps ? .12f : .55f + .7f * u * (1.5f - u)), h = y - sag * u * u,
              hem = (.55f + .9f * rnd(k, 10 + m, 680)) * w;
        V now_[3] = {fir_at(q, c * r - s * w, h - hem, s * r + c * w, bend),
                     fir_at(q, c * r, h, s * r, bend),
                     fir_at(q, c * r + s * w, h - hem * (.6f + .8f * luck), s * r - c * w, bend)};
        V dl = mul(nl, .6f), dr = mul(nr, .6f), d0 = mul(n0, .7f);
        if (m) {
          tri(f, was[0], was[1], now_[1], nl, n0, n0, dl, d0, d0, p);
          tri(f, was[0], now_[1], now_[0], nl, n0, nl, dl, d0, dl, p);
          tri(f, was[1], was[2], now_[2], n0, nr, nr, d0, dr, dr, p);
          tri(f, was[1], now_[2], now_[1], n0, nr, n0, d0, dr, d0, p);
        }
        for (int e = 0; e < 3; e++)
          was[e] = now_[e];
        // the snow: a lump of its own length, thick in its middle
        float v = lerp(from, to, u), high = heap * (m == 0 || m == steps ? .25f : 1),
              ws = wide *
                   (m == 0 || m == steps ? .18f : .80f + .4f * rnd(k, 20 + m, 680) + .25f * load),
              rs = .012f + lng * v, hs = y - sag * v * v + .004f,
              fall = ws * (.35f + .5f * rnd(k, 30 + m, 680));
        V lump[3] = {fir_at(q, c * rs - s * ws, hs - fall, s * rs + c * ws, bend),
                     fir_at(q, c * rs, hs + high, s * rs, bend),
                     fir_at(q, c * rs + s * ws, hs - fall, s * rs - c * ws, bend)};
        if (m) {
          tri(f, old[0], old[1], lump[1], nl, n0, n0, nl, n0, n0, p);
          tri(f, old[0], lump[1], lump[0], nl, n0, nl, nl, n0, nl, p);
          tri(f, old[1], old[2], lump[2], n0, nr, nr, n0, nr, nr, p);
          tri(f, old[1], lump[2], lump[1], n0, nr, n0, n0, nr, n0, p);
        }
        for (int e = 0; e < 3; e++)
          old[e] = lump[e];
      }
    }
}

static void crown(Frame *f, const Pose *q, const Standing *t, float grow,
                  float away) { // the tree in two or three coats
  static const Clump BIRCHES[] = {{{.075f, .42f, .02f}, .100f, .125f, .72f},
                                  {{-.055f, .47f, .065f}, .098f, .130f, .8f},
                                  {{.0f, .82f, .0f}, .080f, .170f, 1},
                                  {{-.03f, .63f, -.075f}, .105f, .135f, .9f},
                                  {{.06f, .66f, .05f}, .095f, .130f, 1},
                                  {{-.06f, .69f, .03f}, .085f, .110f, 1}},
                     OAKS[] = {{{.20f, .47f, .06f}, .19f, .15f, .74f},
                               {{-.17f, .50f, .15f}, .19f, .15f, .8f},
                               {{.02f, .80f, .0f}, .20f, .17f, 1},
                               {{-.08f, .52f, -.21f}, .19f, .15f, .8f},
                               {{.17f, .68f, -.12f}, .17f, .14f, 1},
                               {{-.18f, .70f, -.03f}, .17f, .14f, 1},
                               {{.08f, .67f, .20f}, .16f, .14f, 1}},
                     POPLARS[] = {{{0, .30f, 0}, .085f, .22f, .7f},
                                  {{.01f, .56f, .01f}, .090f, .24f, .9f},
                                  {{0, .80f, 0}, .062f, .20f, 1}};
  int id = t->hue << 12 | ((t->id * 8) & 4095);
  float fringe = t->level > ROUGH || (t->kind == SPRUCE && now.T > 107)
                     ? 0
                     : clamp(away * .0125f, .3f, 1.4f) * grow * smooth(140, 85, away) *
                           clamp(t->grown * 2 - .8f, 0, 1);
  if (t->kind == SPRUCE && now.T > 107 && t->level <= COARSE) {
    snow_fir(f, q, t, grow, (Part){WOOD_FAR, 0, id, 0});
    return;
  }
  if (t->kind == SPRUCE) {
    int many = t->level <= PLAIN    ? 6
               : t->level == COARSE ? 4
               : t->level == ROUGH  ? 3
               : t->level == MASS   ? 2
                                    : 1;
    tiers(f, q, t, many,
          t->level <= PLAIN   ? 7
          : t->level <= ROUGH ? 6
                              : 4,
          t->level == BUMP ? .26f : .20f, grow, fringe, (Part){WOOD_FAR, 0, id, 0});
    return;
  }
  if (t->level >= MASS) { // one body for the whole crown
    Clump c = {{0, .60f, 0},
               t->kind == OAK || t->kind == WILLOW ? .36f
               : t->kind == POPLAR                 ? .09f
                                                   : .185f,
               .40f,
               1};
    if (t->level == BUMP)
      c.r *= 1.5f;
    clump(f, q, &c, clamp((t->grown - .1f) / .9f, 0, 1) * grow, 0, t->id, t->level == MASS ? 5 : 4,
          t->level == MASS ? 1 : 2, 0, (Part){WOOD_FAR, 0, id, 0});
    return;
  }
  const Clump *from = t->kind == BIRCH ? BIRCHES : t->kind == POPLAR ? POPLARS : OAKS;
  int all = t->kind == BIRCH    ? COUNT(BIRCHES)
            : t->kind == POPLAR ? COUNT(POPLARS)
                                : COUNT(OAKS),
      n = t->level == ROUGH && all > 3 ? 3 : all;
  for (int i = 0; i < n; i++) {
    Clump c = from[i];
    float a = rnd(t->id, i, 624), b = rnd(t->id, i, 625), o = opened(q, c.p.y - .12f) * grow,
          fat = (n < all              ? 1.3f
                 : t->level <= PLAIN  ? .86f
                 : t->level == COARSE ? .93f
                                      : 1) *
                (.82f + .36f * a) * grow;
    if (t->kind != POPLAR) // lumps with air between them, no egg
      c.p.x *= 1.45f, c.p.z *= 1.45f, fat *= .86f + .34f * q->lying;
    c.p.x += .05f * (b - .5f), c.p.y += .11f * (a - .5f), c.r *= fat, c.high *= fat;
    if (t->kind == WILLOW)
      c.high *= 1.25f, c.p.y -= .06f;
    if (o > .04f)
      clump(f, q, &c, fminf(o, 1.1f), fringe, t->id * 7 + i, t->level >= COARSE ? 5 : 6,
            t->level >= COARSE, t->level <= COARSE, (Part){WOOD_FAR, 0, id | i, 0});
  }
}

// A crown in winter: dark boughs as thin blades that face the lens, forks, a line of snow on top
static void bare_crown(Frame *f, const Pose *q, const Standing *t, const Model *m, float away) {
  int leap = away < 90    ? 1
             : away < 170 ? 2
             : away < 400 ? 4
                          : 6,
      forks = away < 60    ? 4
              : away < 170 ? 2
                           : 0;
  int bits = away < 250 ? 3 : away < 420 ? 2 : 1; // of which a bough is made
  float thins = .9f / bits;
  Part dark = {WOOD_TWIG, 0, t->id & 2047, 0}, snow = {WOOD_TWIG, 0, 4094, 0};
  float least = .00075f * away, lies = t->winter * smooth(112.2f, 113.2f, now.T);
  for (int i = t->id % leap; i < m->boughs; i += leap) {
    const Bough *b = &m->bough[i];
    float o = opened(q, b->a.y);
    if (!b->leafy || o < .05f)
      continue;
    V p[4], to = norm(sub(t->foot, f->cam.o));
    for (int j = 0; j <= bits; j++)
      p[j] = put(q, on_bough(b, (float)j / bits), o);
    V along = norm(sub(p[bits], p[0])), side = norm(cross(along, to)), up = v3(0, 1, 0);
    if (side.y < 0)
      side = mul(side, -1);
    float w = fmaxf(t->size * b->r * .8f, least) * t->winter;
    if (away >= 60)
      for (int j = 0; j < bits; j++) {
        float wa = w * (1 - thins * j), wb = w * (1 - thins * (j + 1));
        V A = mad(p[j], side, -wa), B = mad(p[j], side, wa), C = mad(p[j + 1], side, wb),
          D = mad(p[j + 1], side, -wb);
        tri(f, A, B, C, to, to, to, to, to, to, dark);
        if (j < bits - 1)
          tri(f, A, C, D, to, to, to, to, to, to, dark);
      }
    if (lies > .02f)
      for (int j = 0; j < bits; j++) {
        float wa = w * (1 - .83f * thins * j) + .02f, wb = w * (1 - .83f * thins * (j + 1)) + .01f,
              h = lies * (1.1f * w + .035f);
        V A = mad(p[j], up, wa), B = mad(p[j], up, wa + h),
          C = mad(p[j + 1], up, wb + (j < bits - 1 ? h : 0)), D = mad(p[j + 1], up, wb);
        tri(f, A, B, C, up, up, up, up, up, up, snow);
        if (j < bits - 1)
          tri(f, A, C, D, up, up, up, up, up, up, snow);
      }
    for (int k = 0; k < forks; k++) {
      float v = .35f + .6f * (k + rnd(i, k, 651)) / forks,
            l = t->size * (.05f + .05f * rnd(i, k + 4, 651)) * o;
      V a = put(q, on_bough(b, v), o), d = norm(add(add(along, mul(side, k & 1 ? .9f : -.5f)),
                                                    mul(luck3(i * 8 + k, t->id & 63, 652), 1.1f)));
      if (t->kind == BIRCH)
        d.y -= .5f;
      V e = norm(cross(d, to));
      float wide = fmaxf(.35f * w, least * .8f);
      tri(f, mad(a, e, -wide), mad(a, e, wide), mad(a, d, l * t->winter), to, to, to, to, to, to,
          dark);
    }
  }
}

void wood_draw(Frame *f, const Standing *t) {
  if (t->grown <= .02f)
    return;
  float turn = 6.28319f * rnd(t->id, 3, 630), c = cosf(turn), s = sinf(turn),
        up = wood_spring(t->grown / .80f), H = t->size * up;
  float spread = t->size * lerp(.55f, 1, fminf(up, 1));
  Pose q = {t->foot,   {spread * c, 0, spread * s},
            {0, H, 0}, {-spread * s, 0, spread * c},
            {0, 0, 0}, {c, 0, s},
            {0, 1, 0}, {-s, 0, c},
            t->grown,  0};
  q.lying = smooth(.4f, 1.4f, t->tilt);
  float bend = (t->kind == BIRCH ? .055f : .015f) * H, a = 6.28319f * rnd(t->id, 4, 630);
  float gust = .8f + sinf(now.wind * 1.3f - dot(t->foot, WOOD_WIND) * .045f) +
               .4f * sinf(now.wind * 2.3f + t->id);
  float sway = (t->kind == SPRUCE ? .006f : .015f) * H * gust;
  q.bow =
      mul(add(v3(bend * cosf(a), 0, bend * sinf(a)), mul(WOOD_WIND, sway + t->swing)), 1 - q.lying);
  if (t->tilt > 0) { // over the foot, towards t->way
    V w = v3(cosf(t->way), 0, sinf(t->way));
    float ct = cosf(t->tilt), st = sinf(t->tilt);
    V *v[7] = {&q.X, &q.Y, &q.Z, &q.nx, &q.ny, &q.nz, &q.bow};
    for (int i = 0; i < 7; i++) {
      float along = dot(*v[i], w), high = v[i]->y;
      V flat = sub(*v[i], add(mul(w, along), v3(0, high, 0)));
      *v[i] = add(flat, add(mul(w, along * ct + high * st), v3(0, high * ct - along * st, 0)));
    }
  }
  const Model *m = model_of(t->kind, t->id);
  float leafy = (1 - t->winter) * (1 - t->limbed);
  if (t->stump > .02f && t->level < MASS) { // where it stood
    float r0 = t->size * (t->kind == OAK ? .05f : .019f);
    V foot = t->foot;
    tube(f, foot, add(foot, v3(0, t->stump, 0)), r0 * 1.2f, r0, 6, 0, .4f, t->id & 1023,
         (Part){t->kind == BIRCH ? WOOD_BARK : WOOD_TWIG, GRAIN_X, t->id, 0});
    for (int i = 0; i < 6; i++) { // the fresh cut
      float s0 = i * 1.0472f, s1 = s0 + 1.0472f;
      V top = add(foot, v3(0, t->stump, 0)), up_ = v3(0, 1, 0);
      tri(f, top, add(top, v3(cosf(s0) * r0, 0, sinf(s0) * r0)),
          add(top, v3(cosf(s1) * r0, 0, sinf(s1) * r0)), up_, up_, up_, up_, up_, up_,
          (Part){WOOD_TWIG, 0, 4093, 0});
    }
  }
  if (t->level >= MASS) {
    if (t->kind == OAK && leafy > .02f)
      tube(f, put(&q, v3(0, 0, 0), 1), put(&q, v3(0, .80f, 0), 1), .034f * t->size, .022f * t->size,
           5, 0, H, t->id & 1023,
           (Part){WOOD_TWIG, GRAIN_X, t->id, 0}); // a wide crown shows that it stands on something
    if (leafy > .02f)
      crown(f, &q, t, leafy, 999);
    if (t->winter > .02f)
      bare_crown(f, &q, t, m, fmaxf(len(sub(t->foot, f->cam.o)), 170));
    return;
  }
  float away = len(sub(v3(t->foot.x, clamp(f->cam.o.y, t->foot.y, t->foot.y + H), t->foot.z),
                       f->cam.o)); // from the lens to its nearest part
  trunk(f, &q, t, H, away);
  float thin = t->bare ? 2.4f : smooth(84, 48, away) * (1 - t->limbed);
  if (t->winter > .02f) {
    bare_crown(f, &q, t, m, away);
    if (away >= 60)
      thin = 0;
  }
  if (t->kind != SPRUCE && thin > 0) {
    Part twig = {WOOD_TWIG, 0, t->bare ? 4095 : t->id & 2047, 0};
    for (int i = 0; i < m->boughs; i++) {
      const Bough *b = &m->bough[i];
      float o = opened(&q, b->a.y);
      if (o < .05f || (!b->leafy && (away > 16 || t->bare)))
        continue;
      V p[7];
      int steps = !b->leafy           ? (t->level == FINE ? 5 : 3)
                  : t->level == FINE  ? 6
                  : t->level == CLOSE ? 3
                                      : 2;
      float thick = t->size * b->r * fminf(o, 1) * thin,
            tip = b->leafy ? .002f * thin : .0012f * smooth(16, 11, away);
      for (int j = 0; j <= steps; j++)
        p[j] = put(&q, on_bough(b, (float)j / steps), o);
      for (int j = 0; j < steps; j++)
        tube(f, p[j], p[j + 1], thick * (1 - .85f * j / steps) + tip,
             thick * (1 - .85f * (j + 1) / steps) + tip, 3, 0, 1, 0, twig);
    }
  }
  if (t->bare)
    return;
  float frost = 1, year = t->kind == SPRUCE ? 9 : wood_year(t->foot.x, t->foot.z);
  if (year > 1.6f && year < 5.2f)
    frost = 1 - .5f * smooth(1.6f, 2.4f, year) * (1 - wood_spring((year - 4.1f) / 1.1f));
  // from 36 m on the leaves gather to clumps; a few stay loose at the edges
  float gather = t->kind == SPRUCE && now.T > 107
                     ? 1 // in the last winter calm cones of snow, no needles
                     : fmaxf(smooth(36, 68, away), smooth(.05f, .5f, t->tilt));
  if (gather > 0 && leafy > .02f)
    crown(f, &q, t, gather * lerp(1, frost, .5f) * leafy, away);
  // so many leaves as the distance asks for, larger the fewer they are; the last ones are just
  // opening
  float many = clamp(m->n * powf(13 / fmaxf(away, 1), 1.45f), 11, m->n),
        wider = fminf(sqrtf(m->n / many), 3.4f);
  int fine = t->level == FINE && away < 24, hue = t->hue << 12, skip = t->id * 7 & 1023;
  many = t->kind == SPRUCE
             ? many * (1 - gather)
             : lerp(many, 60 * powf(smooth(230, 60, away), 2) * smooth(.4f, .05f, t->tilt), gather);
  many *= fmaxf(leafy, away < 60 && t->winter > 0 ? .035f : 0); // single last leaves stay
  int last = (int)ceilf(many);
  float longer = t->kind == SPRUCE ? 1 + .10f * (wider - 1) : wider;
  if (t->kind == SPRUCE)
    wider = fminf(powf(wider, 1.45f) * 1.25f, 4.6f);
  for (int i = 0; i < last && i < m->n; i++) {
    const Leaf *l = &m->leaf[i];
    float o = opened(&q, l->p.y + .5f * clamp(.97f - t->grown, 0, .3f)); // later than its twig
    if (o < .04f)
      continue;
    float fresh = clamp((many - i) / (.15f * many), 0, 1), own = t->size * o * frost * fresh;
    float lng = l->l * own * longer,
          w = l->w * own * wider * (1 + .22f * sinf(now.wind * 5 + i * 1.7f + t->foot.x));
    V a = put(&q, l->p, fminf(o, 1.1f)), d = way(&q, l->d), e = way(&q, l->side), n = way(&q, l->n);
    float most = clamp(.021f * away + .16f, .2f, 1.25f);
    if (lng > most && t->kind != SPRUCE)
      w *= most / lng, lng = most;
    if (away < 24) { // right before the lens a leaf would be a plate
      float small = clamp(len(sub(a, f->cam.o)) / (fine ? 5 : 8), .16f, 1);
      lng *= small, w *= small;
    }
    if (gather >= .9f && l->open < 1)
      continue;
    if (l->open < 1 && away > 16 + 34 * rnd(i, t->id, 649))
      n = mul(n, l->open);
    V tip = mad(a, d, lng), g = cross(d, e);
    Part p = {fine ? WOOD_LEAF : WOOD_SPRAY, 0,
              hue | ((gather > .5f ? t->id * 8 + (i & 7) : i + skip) & 4095), 0};
    if (fine) {
      V m1 = mad(a, d, lng * .30f), m2 = mad(a, d, lng * .66f), r1 = mad(m1, e, w),
        r2 = mad(m2, e, w * .72f), l1 = mad(m1, e, -w), l2 = mad(m2, e, -w * .72f);
      tri(f, a, r1, l1, g, g, g, n, n, n, p);
      tri(f, r1, r2, l1, g, g, g, n, n, n, p);
      tri(f, r2, l2, l1, g, g, g, n, n, n, p);
      tri(f, r2, tip, l2, g, g, g, n, n, n, p);
    } else {
      V mid = mad(a, d, lng * .42f), r1 = mad(mid, e, w), l1 = mad(mid, e, -w);
      tri(f, a, r1, l1, g, g, g, n, n, n, p);
      tri(f, r1, tip, l1, g, g, g, n, n, n, p);
    }
  }
}

void wood_birch(Frame *f, V foot, float height, int seed) {
  float under = smooth(114.7f, 115.6f, now.T); // the last storm bends and buries it
  if (height < .3f || under >= 1 || !seen(f, foot, height * 1.2f))
    return;
  int level = wood_level(nearest(foot.x, foot.y, foot.z));
  Standing t = {.foot = v3(foot.x, foot.y - 1.15f * height * under, foot.z),
                .size = height,
                .grown = 1,
                .tilt = .6f * under,
                .way = atan2f(.809f, .588f),
                .kind = BIRCH,
                .level = level < COARSE ? COARSE : level,
                .id = seed & 4095,
                .hue = (int)(hash(seed, 1, 641) % 8),
                .winter = now.T > 105 ? smooth(109.4f, 110.8f, now.T) : 0};
  wood_draw(f, &t);
}
