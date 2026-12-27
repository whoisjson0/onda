// oak.c: the old oak. Its boughs are grown once towards the places where its leaves will be, so it
// is the same tree bare in winter and in full leaf.
#include "story.h"

// ---- how it has grown -----------------------------------------------------------
enum { MAX_NODES = 7000, BUDS = 1500, N_ROOTS = 9, CORE = 4096 };
typedef struct {
  V p;
  float r;    // thickness, metres to the middle
  int parent; // -1 for the first
  int next;   // the thickest child, which carries the bough on; -1 at a tip
} Node;
static Node node[MAX_NODES];
static int n_nodes;
static int perch, seat; // his branch begins at node `perch`; in the last shot he sits on `seat`
static V bud[BUDS];     // where the twigs end
static int bud_billow[BUDS];

// The crown is made of billows of leaves; the gaps between them show boughs and sky.
typedef struct {
  float x, y, z, r;
} Billow;
static const Billow billow[] = {
    // the outer ring, low and wide
    {-78, 66, -10, 25},
    {-60, 58, -46, 24},
    {-22, 60, -62, 25},
    {24, 57, -60, 26},
    {61, 63, -38, 26},
    {84, 68, 4, 25},
    {62, 60, 46, 25},
    {18, 58, 64, 26},
    {-28, 62, 60, 25},
    {-64, 60, 36, 25},
    // the shoulders
    {-58, 92, -20, 27},
    {-26, 95, -44, 28},
    {22, 92, -46, 28},
    {58, 96, -16, 28},
    {54, 92, 26, 27},
    {14, 95, 46, 27},
    {-34, 93, 40, 28},
    // the top
    {-32, 119, -10, 25},
    {4, 124, -22, 26},
    {34, 118, 2, 25},
    {6, 121, 22, 25},
    {-2, 134, -2, 21},
};

static float foot_of_oak(void) { return height(0, 0); }

static V in_ball(int i, int seed) { // evenly spread
  float a = 6.28318f * rnd(i, 1, seed), y = 2 * rnd(i, 2, seed) - 1, r = cbrtf(rnd(i, 3, seed));
  float s = sqrtf(1 - y * y);
  return v3(r * s * cosf(a), r * y, r * s * sinf(a));
}

static int add_node(V p, int parent) {
  if (n_nodes == MAX_NODES)
    return parent;
  node[n_nodes] = (Node){p, 0, parent, -1};
  return n_nodes++;
}

static V heading(int i) { // the way a bough runs at this node
  int p = node[i].parent;
  return p < 0 ? v3(0, 1, 0) : norm(sub(node[i].p, node[p].p));
}

static void place_buds(void) {
  float total = 0;
  for (int i = 0; i < COUNT(billow); i++)
    total += billow[i].r * billow[i].r;
  int n = 0;
  for (int i = 0; i < COUNT(billow); i++) {
    const Billow *b = &billow[i];
    int share = BUDS * b->r * b->r / total;
    for (int k = 0; k < share && n < BUDS; k++) {
      V q = in_ball(k, 500 + i);
      q = mul(q, 1 + .25f * (1 - len(q))); // more of them near the surface
      bud[n] = v3(b->x + q.x * b->r * 1.1f, b->y + q.y * b->r * .8f, b->z + q.z * b->r * 1.1f);
      bud_billow[n++] = i;
    }
  }
  while (n < BUDS) { // rounding leaves a few over
    bud[n] = bud[n / 2];
    bud_billow[n] = bud_billow[n / 2];
    n++;
  }
}

// Every bud pulls the nearest node towards it, and is content when a twig has come close.
static void grow_boughs(void) {
  const float reach = 46, content = 4.6f, step = 3.1f;
  static int nearest[BUDS];
  static float dist[BUDS];
  static V pull[MAX_NODES];
  for (int i = 0; i < BUDS; i++) {
    dist[i] = 1e9;
    nearest[i] = -1;
  }
  int seen_to = 0;
  for (int round = 0; round < 130; round++) {
    for (int i = 0; i < BUDS; i++)
      for (int k = seen_to; k < n_nodes && dist[i] >= 0; k++) {
        float d = len(sub(bud[i], node[k].p));
        if (d < content)
          dist[i] = -1;
        else if (d < dist[i]) {
          dist[i] = d;
          nearest[i] = k;
        }
      }
    seen_to = n_nodes;
    for (int k = 0; k < n_nodes; k++)
      pull[k] = v3(0, 0, 0);
    for (int i = 0; i < BUDS; i++)
      if (dist[i] >= 0 && dist[i] < reach * (1 + 2 * (round < 14)))
        pull[nearest[i]] = add(pull[nearest[i]], norm(sub(bud[i], node[nearest[i]].p)));
    int end = n_nodes;
    for (int k = 0; k < end; k++) {
      if (dot(pull[k], pull[k]) < 1e-6f)
        continue;
      V crook = v3(rnd(k, 1, 520) - .5f, rnd(k, 2, 520) - .5f, rnd(k, 3, 520) - .5f);
      V d = norm(add(add(norm(pull[k]), mul(heading(k), .55f)), mul(crook, .9f)));
      int taken = 0; // the same way twice would grow the same twig again
      for (int c = k + 1; c < end; c++)
        taken |= node[c].parent == k && dot(norm(sub(node[c].p, node[k].p)), d) > .93f;
      if (!taken)
        add_node(mad(node[k].p, d, step), k);
    }
    if (n_nodes == end)
      break;
  }
}

// In the last shot one bough has risen clear of the crown and bends over: his seat. It is laid out
// from where he sits. p: to his right, up, ahead of him; r: half as thick as it is there.
typedef struct {
  V p;
  float r;
} Knot;

static V as_he_sits(V p) { // from his directions to the film's
  V ahead = v3(sinf(LOOKOUT), 0, cosf(LOOKOUT));
  return add(add(mul(v3(ahead.z, 0, -ahead.x), p.x), mul(ahead, p.z)), v3(0, p.y, 0));
}

static Knot along_knots(const Knot *k, int n, float u) { // smoothly through all of them
  float x = clamp(u, 0, 1) * (n - 1);
  int i = fminf(x, n - 2);
  float t = x - i, t2 = t * t, t3 = t2 * t;
  V a = k[i > 0 ? i - 1 : 0].p, b = k[i].p, c = k[i + 1].p, d = k[i + 2 < n ? i + 2 : n - 1].p;
  V p = add(mul(b, 2), mul(sub(c, a), t));
  p = add(p, mul(add(sub(mul(a, 2), mul(b, 5)), sub(mul(c, 4), d)), t2));
  p = add(p, mul(add(sub(mul(b, 3), a), sub(d, mul(c, 3))), t3));
  return (Knot){mul(p, .5f), lerp(k[i].r, k[i + 1].r, t)};
}

// Makes on[1] to on[steps]; on[0] is the node it leaves.
static void grow_along(const Knot *k, int n, V him, int *on, int steps) {
  for (int i = 1; i <= steps; i++) {
    float u = (float)i / steps, w = u * n;
    Knot q = along_knots(k, n, u);
    V crook = v3(noise(w * 1.4f, n, 524) - .5f, noise(w * 1.4f, n + 8, 524) - .5f,
                 noise(w * 1.4f, n + 16, 524) - .5f);
    float much = .7f * smooth(0, .15f, u) * smooth(1, .85f, u) * smooth(1.5f, 4, len(q.p));
    on[i] = add_node(add(him, add(as_he_sits(q.p), mul(crook, much))), on[i - 1]);
    node[on[i]].r = q.r * (.92f + .2f * noise(w * 1.7f, n + 24, 524));
  }
}

static void grow_twig(int k, int at, V out, float l) {
  float thick = fminf(.13f, .8f * node[at].r);
  for (int i = 0; i < 4; i++) {
    out = norm(
        add(out, v3(.5f * (rnd(k, 10 + i, 524) - .5f), .10f, .5f * (rnd(k, 20 + i, 524) - .5f))));
    at = add_node(mad(node[at].p, out, l * .4f), at);
    node[at].r = lerp(thick, .05f, i / 3.f);
  }
}

static void grow_seat(void) {
  // It rises on the far side of him and forks. One arm goes on up and carries the leaves. The other
  // comes back, runs straight under both his feet, and then turns away: the acorn falls past it
  static const Knot stem[] = {{{-1.55f, -8.5f, .68f}, .80f},
                              {{.4f, -6.8f, -.7f}, .76f},
                              {{2.25f, -4.9f, -1.9f}, .71f},
                              {{3.2f, -3, -2.5f}, .67f},
                              {{3, -1.7f, -2.4f}, .63f}},
                    leafy[] = {{{3, -1.7f, -2.4f}, .46f},
                               {{4.1f, -.2f, -3}, .36f},
                               {{5.6f, 1, -3.9f}, .27f},
                               {{7.1f, 2, -5.2f}, .20f},
                               {{8.2f, 3.3f, -6.3f}, .14f}},
                    under[] = {{{3, -1.7f, -2.4f}, .56f},     {{2.3f, -.72f, -2.05f}, .50f},
                               {{1.15f, -.16f, -1.3f}, .46f}, {{.2f, 0, -.55f}, .43f},
                               {{0, 0, .1f}, .41f},           {{.04f, 0, .8f}, .34f},
                               {{.3f, 0, 1.4f}, .22f},        {{.75f, -.05f, 1.95f}, .17f},
                               {{1.25f, -.16f, 2.55f}, .13f}, {{1.6f, -.32f, 3.15f}, .09f}};
  enum { STEM = 24, LEAFY = 18, UNDER = 36, TWIGS = 6 };
  int top = 0, on[UNDER + 1], fork;
  for (int i = 0; i < n_nodes; i++)
    if (node[i].p.y > node[top].p.y)
      top = i;
  V him = sub(node[top].p, as_he_sits(stem[0].p));
  perch = n_nodes;
  on[0] = top;
  grow_along(stem, COUNT(stem), him, on, STEM);
  on[0] = fork = on[STEM];
  grow_along(leafy, COUNT(leafy), him, on, LEAFY);
  for (int k = 0; k < TWIGS; k++) {
    int at = on[6 + 2 * k];
    V d = heading(at), side = across_from(d), up = cross(side, d);
    float a = 2.4f * k + .8f;
    V out = add(mul(d, .8f), add(mul(side, cosf(a)), mul(up, .8f * sinf(a))));
    grow_twig(k, at, norm(add(out, v3(0, .35f, 0))), 1.3f + 1.3f * rnd(k, 5, 524));
  }
  on[0] = fork;
  grow_along(under, COUNT(under), him, on, UNDER);
  seat = on[4 * UNDER / (COUNT(under) - 1)]; // the fifth knot
  grow_twig(11, on[29], as_he_sits(v3(.70f, .12f, .50f)), .62f);
  grow_twig(12, on[32], as_he_sits(v3(-.25f, -.20f, 1)), .55f);
}

static void thicken(void) { // a bough is as thick as all it carries together
  const float tip = .24f;
  static float area[MAX_NODES], most[MAX_NODES];
  for (int i = 0; i < n_nodes; i++)
    area[i] = most[i] = 0;
  for (int i = n_nodes - 1; i >= 0; i--) {
    if (area[i] <= 0)
      area[i] = tip * tip;
    if (i >= perch) // his branch has been given its own
      area[i] = node[i].r * node[i].r;
    node[i].r = sqrtf(area[i]);
    int p = node[i].parent;
    if (p < 0)
      continue;
    if (p < perch)
      area[p] += area[i];
    if (area[i] > most[p]) {
      most[p] = area[i];
      node[p].next = i;
    }
  }
}

static void grow_oak(void) { // at height 0, then set on its hill
  if (n_nodes)
    return;
  place_buds();
  int last = add_node(v3(0, 33, 0), -1); // clear of the hollow in the trunk
  for (int i = 1; i <= 3; i++)
    last = add_node(v3(.4f * i, 33 + 2.6f * i, -.2f * i), last);
  grow_boughs();
  grow_seat();
  thicken();
  for (int i = 0; i < n_nodes; i++)
    node[i].p.y += foot_of_oak();
  for (int i = 0; i < BUDS; i++)
    bud[i].y += foot_of_oak();
}

// ---- wood -----------------------------------------------------------------------
enum { MOST_AROUND = 20 };
typedef struct {
  V p[MOST_AROUND + 1], n[MOST_AROUND + 1], l[MOST_AROUND + 1];
} Ring;

static void join(Frame *f, const Ring *a, const Ring *b, int around, Part part) {
  for (int i = 0; i < around; i++) {
    int k = i + 1;
    tri(f, a->p[i], b->p[i], b->p[k], a->n[i], b->n[i], b->n[k], a->l[i], b->l[i], b->l[k], part);
    tri(f, a->p[i], b->p[k], a->p[k], a->n[i], b->n[k], a->n[k], a->l[i], b->l[k], a->l[k], part);
  }
}

// An oval ring round p: x and z are its half sizes, as directions. Strokes run along a bough: its
// local y is metres along it, its local x metres round it at a place of even thickness, and that
// thickness is its local z. On the trunk that is 0.
static void ring_at(Ring *to, V p, V x, V z, float along, float even, int around) {
  float rx = len(x), rz = len(z);
  for (int i = 0; i <= around; i++) {
    float a = i * 6.28318f / around, c = cosf(a), s = sinf(a);
    to->n[i] = norm(add(mul(x, c / (rx * rx)), mul(z, s / (rz * rz))));
    to->p[i] = add(p, add(mul(x, c), mul(z, s)));
    to->l[i] = v3(a * even, along, even);
  }
}

// How many sides a bough needs, by its thickness in the picture when the camera is nearest.
static int sides(const Frame *f, V p, float r) {
  return clamp(4 + .5f * r / stroke_size(f, p), 4, 16);
}

// Snow lies on the upper side of a bough where that is not too steep.
static void snow_on(Frame *f, V a, V b, float ra, float rb, int id) {
  enum { ACROSS = 6 };
  V d = norm(sub(b, a)), up = v3(0, 1, 0), p[2][ACROSS + 1], n[2][ACROSS + 1];
  float flat = 1 - fabsf(d.y);
  if (flat < .12f || ra < .12f)
    return;
  up = norm(mad(up, d, -dot(up, d)));
  V side = cross(d, up);
  for (int j = 0; j < 2; j++) {
    float r = j ? rb : ra, deep = fminf(.16f + .34f * r, .75f) * smooth(.12f, .5f, flat);
    for (int i = 0; i <= ACROSS; i++) {
      float w = (i - ACROSS / 2) * .40f;
      n[j][i] = add(mul(up, cosf(w)), mul(side, sinf(w)));
      p[j][i] = mad(j ? b : a, n[j][i], r * .98f + deep * cosf(w * 1.2f));
    }
  }
  Part part = {SNOW, 0, id, 0};
  for (int i = 0; i < ACROSS; i++) {
    tri(f, p[0][i], p[1][i], p[1][i + 1], n[0][i], n[1][i], n[1][i + 1], p[0][i], p[1][i],
        p[1][i + 1], part);
    tri(f, p[0][i], p[1][i + 1], p[0][i + 1], n[0][i], n[1][i + 1], n[0][i + 1], p[0][i],
        p[1][i + 1], p[0][i + 1], part);
  }
}

// The node after this one, -1 at a tip. His branch is there only in the last shot.
static int goes_on(int i) {
  int k = node[i].next;
  return k >= perch && !now.his_branch ? -1 : k;
}

static float swell(int from, int i) { // a bough is thicker where it leaves a much thicker one
  float d = len(sub(node[i].p, node[from].p));
  if (!from) // the first one goes on from the trunk itself
    return .72f;
  return 1 + .75f * smooth(1.2f, 4, node[from].r) * expf(-d / 5);
}

static void bough(Frame *f, int first, int from) { // from: the node it leaves its parent at
  V d = norm(sub(node[first].p, node[from].p)), x = across_from(d);
  float r = node[first].r * swell(from, from), along = 0;
  int around = sides(f, node[first].p, node[first].r);
  Ring ring[2];
  Part part = {BARK, 0, first & 0xffff, 0};
  V start = mad(node[from].p, d, node[from].r * .15f);
  ring_at(&ring[0], start, mul(x, r), mul(cross(x, d), r), 0, node[first].r, around);
  int odd = 1;
  for (int i = first, before = from; i >= 0; before = i, i = goes_on(i), odd ^= 1) {
    int after = goes_on(i);
    V way = after >= 0 ? norm(sub(node[after].p, node[before].p)) : d;
    x = norm(mad(x, way, -dot(x, way))); // carried along without twisting
    along += len(sub(node[i].p, node[before].p));
    float thick = after >= 0 ? node[i].r * swell(from, i) : .04f;
    ring_at(&ring[odd], node[i].p, mul(x, thick), mul(cross(x, way), thick), along, node[i].r,
            around);
    join(f, &ring[!odd], &ring[odd], around, part);
    if (now.snow > .5f)
      snow_on(f, before == from ? start : node[before].p, node[i].p, r, thick, first & 0xffff);
    d = way;
    r = thick;
  }
}

static void boughs(Frame *f) {
  bough(f, node[0].next, 0);
  for (int i = 1; i < (now.his_branch ? n_nodes : perch); i++) {
    int p = node[i].parent;
    if (p >= 0 && node[p].next != i)
      bough(f, i, p);
  }
}

static void twigs(Frame *f) { // the finest ones, where there are no leaves to hide them
  V ink = mix(f->ink[INK_BARK][1], f->ink[INK_BARK][2], .6f), white = f->ink[INK_SNOW][1];
  for (int i = 0; i < perch; i++) {
    if (goes_on(i) >= 0 && (i % 3 || node[i].r > .6f))
      continue;
    V d = heading(i), a = across_from(d), b = cross(a, d), from = node[i].p;
    for (int k = 0; k < 3; k++) {
      float w = k * 2.1f + 6.28f * rnd(i, 1, 521), l = 2.2f + 3.4f * rnd(i, k, 522);
      V way =
          norm(add(add(d, mul(a, .75f * cosf(w))), add(mul(b, .75f * sinf(w)), v3(0, .15f, 0))));
      V mid = mad(from, way, l * .5f), end = add(mid, mul(norm(add(way, v3(0, .35f, 0))), l * .5f));
      line(f, from, mid, .17f, ink, (Pen){.min = 1.1f});
      line(f, mid, end, .11f, ink, (Pen){.min = .9f});
      if (now.snow > .5f && fabsf(way.y) < .8f)
        line(f, add(from, v3(0, .16f, 0)), add(mid, v3(0, .14f, 0)), .13f, white,
             (Pen){.min = .9f});
      if (now.buds > 0 && rnd(i, k, 523) < now.buds)
        line(f, end, mad(end, way, .9f), .75f, f->ink[k == 1 ? INK_SPROUT : INK_LEAF2][k > 0],
             (Pen){.min = 1.6f, .fade = .01f, .taper = 1});
    }
  }
}

// ---- trunk and roots ------------------------------------------------------------
#define HOLE_ANGLE -1.62f // looks to where the first shot comes from
#define HOLE_HEIGHT 26.5f
#define HOLE_WIDE 2.55f // half
#define HOLE_HIGH 2.6f

static const float root_at[N_ROOTS] = {-2.24f, -1.08f, -.12f,  .55f, 1.20f,
                                       1.86f,  2.55f,  -2.82f, 3.05f};

static float turn_between(float a, float b) { return remainderf(a - b, 6.28318f); }

// Long ridges in the bark: 1 on a ridge, 0 in the furrow between two. x: metres round, y: up.
static float bark_ridge(float x, float y) {
  float v = noise(x / 1.5f + 1.1f * noise(x / 5, y / 17, 551), y / 13, 550);
  return smooth(0, .17f, fabsf(v - .5f));
}

static float trunk_radius(float a, float y) {
  float c = cosf(a), s = sinf(a);
  float r = 7.1f + 1.3f * smooth(18, 33, y) - 4.2f * smooth(36, 46, y);
  for (int i = 0; i < N_ROOTS; i++) { // every root runs up the trunk as a rib
    float d = turn_between(a, root_at[i]) / (.15f + .012f * fmaxf(y, 0));
    if (fabsf(d) < 3)
      r += expf(-d * d) * (2.4f + 1.2f * rnd(i, 1, 530)) * expf(-fmaxf(y, 0) / 10);
  }
  r += 1.5f * (noise(c * 1.7f + 5, s * 1.7f + y * .045f, 531) - .5f);
  r += .7f * (noise(c * 4.5f + 9, s * 4.5f + y * .05f, 532) - .5f);
  return r + .34f * bark_ridge(a * 8, y);
}

static V trunk_at(float a, float y) {
  float r = trunk_radius(a, y);
  return v3(cosf(a) * r, foot_of_oak() + y, sinf(a) * r);
}

static float in_hole(float a, float y) { // 1 at its edge, less inside
  float u = turn_between(a, HOLE_ANGLE) * 8 / HOLE_WIDE, v = (y - HOLE_HEIGHT) / HOLE_HIGH;
  return sqrtf(u * u + v * v);
}

static void trunk(Frame *f) {
  enum { AROUND = 224, UP = 84 };
  static V p[UP + 1][AROUND + 1], n[UP + 1][AROUND + 1], l[UP + 1][AROUND + 1];
  int step = stroke_size(f, on_ground(0, 0, 20)) > .10f ? 4 : 1; // far away the ribs are enough
  for (int j = 0; j <= UP; j += step)
    for (int i = 0; i <= AROUND; i += step) {
      float a = 1.5708f + i * 6.28318f / AROUND; // the seam is at the back
      float y = -1.5f + 47 * powf((float)j / UP, 1.35f), e = .012f * step, h = .12f * step;
      p[j][i] = trunk_at(a, y);
      V along = sub(trunk_at(a, y + h), trunk_at(a, y - h)),
        round = sub(trunk_at(a + e, y), trunk_at(a - e, y));
      n[j][i] = norm(cross(along, round));
      l[j][i] = v3(a * 8, y, 0);
    }
  Part part = {BARK, 0, 1, 0};
  for (int j = 0; j < UP; j += step)
    for (int i = 0; i < AROUND; i += step) {
      int J = j + step, I = i + step;
      V middle = mul(add(l[j][i], l[J][I]), .5f);
      if (in_hole(middle.x / 8, middle.y) < .96f)
        continue;
      tri(f, p[j][i], p[J][i], p[J][I], n[j][i], n[J][i], n[J][I], l[j][i], l[J][i], l[J][I], part);
      tri(f, p[j][i], p[J][I], p[j][I], n[j][i], n[J][I], n[j][I], l[j][i], l[J][I], l[j][I], part);
    }
}

V oak_hole_faces(void) { return v3(cosf(HOLE_ANGLE), 0, sinf(HOLE_ANGLE)); }

V oak_hole(void) { return trunk_at(HOLE_ANGLE, HOLE_HEIGHT); }

static void bed(Frame *f, V back, V out) { // dry leaves he has carried in, and what he still has
  V side = v3(-out.z, 0, out.x);
  for (int i = 0; i < 90; i++) {
    float deep = .5f + 3 * rnd(i, 2, 535);
    float x = lerp(1.7f, 3, smooth(.5f, 1.8f, deep)) * (2 * rnd(i, 1, 535) - 1);
    float low = -HOLE_HIGH * .93f * sqrtf(fmaxf(0, 1 - x * x / 11)), pile = .75f * rnd(i, 3, 535);
    V p = add(add(back, mul(side, x)), add(mul(out, .9f - deep), v3(0, low + pile, 0)));
    float w = 6.28f * rnd(i, 4, 535);
    V d = norm(
        add(add(mul(side, cosf(w)), mul(out, sinf(w))), v3(0, .5f * (rnd(i, 5, 535) - .3f), 0)));
    V n = norm(add(v3(0, 1, 0), mul(out, .7f)));
    n = norm(mad(n, d, -dot(n, d)));
    float l = 1 + .5f * rnd(i, 6, 535);
    p = mad(p, out, -l * fmaxf(0, dot(d, out))); // or its tip comes out through the rim
    flat_leaf(f, p, d, n, l, v3(0, pile / .75f, 0), LEAF_OAK, (Part){HOLLOW, 0, 100 + i, 0});
  }
}

static void hole(Frame *f) { // a swollen rim, and the hollow behind it
  enum { AROUND = 28, DEEP = 9, RIM = 8 };
  V out = oak_hole_faces(), back = mad(oak_hole(), out, -1);
  Ring ring[2];
  V p[DEEP + 1][AROUND + 1];
  for (int i = 0; i <= AROUND; i++) {
    float w = i * 6.28318f / AROUND - 1.5708f; // its seam is under the snow on the sill
    float swollen = .62f + .34f * noise(cosf(w) * 2 + 3, sinf(w) * 2 + 3, 534);
    float a = HOLE_ANGLE + cosf(w) * HOLE_WIDE / 8, y = HOLE_HEIGHT + sinf(w) * HOLE_HIGH;
    V edge = trunk_at(a, y),
      away = norm(add(mul(v3(-sinf(a), 0, cosf(a)), cosf(w)), v3(0, sinf(w), 0)));
    ring_at(&ring[i & 1], mad(mad(edge, out, -.1f), away, .22f), mul(away, swollen),
            mul(out, swollen * .95f), 9 * fabsf(2.f * i / AROUND - 1), .8f, RIM);
    if (i)
      join(f, &ring[~i & 1], &ring[i & 1], RIM, (Part){BARK, 0, 3, 0});
    if (i && now.snow > .5f && sinf(w) < -.55f) // a cushion on its sill
      egg(f, add(edge, add(mul(out, .25f), v3(0, .62f, 0))), mul(cross(away, out), .75f),
          v3(0, .30f, 0), mul(out, .62f), 9, 6, (Part){SNOW, 0, SILL + i, 0});
    for (int j = 0; j <= DEEP; j++) { // wider inside than at its mouth, and it ends in a point
      float u = (float)j / DEEP, wide = j < DEEP ? sqrtf(1 - .92f * u * u) * (1 + .5f * u) : 0;
      V middle = mad(add(back, out), out, -5.6f * u);
      p[j][i] = j ? add(middle, mul(sub(edge, add(back, out)), wide)) : edge;
    }
  }
  for (int j = 0; j < DEEP; j++)
    for (int i = 0; i < AROUND; i++) {
      V a = p[j][i], b = p[j][i + 1], c = p[j + 1][i + 1], d = p[j + 1][i];
      V n = norm(cross(sub(b, a), sub(j < DEEP - 1 ? d : c, a)));
      V u = v3(i, 0, (float)j / DEEP), v = v3(i, 0, (j + 1.f) / DEEP);
      tri(f, a, b, c, n, n, n, u, u, v, (Part){HOLLOW, 0, 4, 0});
      tri(f, a, c, d, n, n, n, u, v, v, (Part){HOLLOW, 0, 4, 0});
    }
  if (now.glow > 0)
    bed(f, back, out);
}

static V root_place(int i, float u, int fork) { // u: 0 inside the trunk, 1 at its end
  float far = lerp(5.5f, 32 + 22 * rnd(i, 2, 530), u);
  float a = root_at[i] + .20f * sinf(u * 5 + i * 2.1f) * u;
  if (fork)
    a += (rnd(i, 3, 530) > .5f ? .50f : -.50f) * smooth(.22f, 1, u);
  float x = cosf(a) * far, z = sinf(a) * far;
  return v3(x, height(x, z), z);
}

// A root leaves the trunk as a high narrow wall and sinks into the ground far out.
static void root(Frame *f, int i, int fork) {
  enum { STEPS = 64, AROUND = 26 };
  static V p[STEPS + 1][AROUND + 1], l[STEPS + 1][AROUND + 1], n[STEPS + 1][AROUND + 1];
  float along = 0, first = fork ? .24f : 0, size = fork ? .5f : 1;
  V before = root_place(i, first, fork);
  for (int k = 0; k <= STEPS; k++) {
    float u = lerp(first, 1, (float)k / STEPS), knots = .86f + .40f * noise(u * 6, i * 3.3f, 533);
    float crest = size * (6.8f * powf(1 - u, 4) + 2.1f * (1 - u)) + .05f;
    float wide = size * 1.75f * powf(1 - u, .7f) + .10f, even = 1.6f * size;
    V c = root_place(i, u, fork), after = root_place(i, u + .02f, fork);
    V d = norm(sub(after, root_place(i, u - .02f, fork))), side = norm(cross(v3(0, 1, 0), d));
    V up = cross(d, side);
    along += len(sub(c, before));
    before = c;
    crest *= knots;
    wide *= knots;
    float high = crest * .62f + .25f;
    c.y += crest - high - 1.1f * smooth(.82f, 1, u);
    for (int a = 0; a <= AROUND; a++) { // three ribs run along it, winding a little
      float w = (a % AROUND) * 6.28318f / AROUND;
      float rib = 1 + .09f * cosf(3 * w + 5 * noise(u * 3, i * 2.7f, 536));
      p[k][a] = add(c, add(mul(side, wide * rib * cosf(w)), mul(up, high * rib * sinf(w))));
      l[k][a] = v3(a * 6.28318f / AROUND * even, along, even);
    }
  }
  for (int k = 0; k <= STEPS; k++)
    for (int a = 0; a <= AROUND; a++) {
      int ahead = k < STEPS ? k + 1 : k, back = k ? k - 1 : 0, b = a % AROUND;
      n[k][a] = norm(
          cross(sub(p[k][b + 1], p[k][(b + AROUND - 1) % AROUND]), sub(p[ahead][a], p[back][a])));
    }
  Part part = {BARK, 0, 40 + i * 2 + fork, 0};
  for (int k = 0; k < STEPS; k++)
    for (int a = 0; a < AROUND; a++) {
      int K = k + 1, A = a + 1;
      tri(f, p[k][a], p[K][a], p[K][A], n[k][a], n[K][a], n[K][A], l[k][a], l[K][a], l[K][A], part);
      tri(f, p[k][a], p[K][A], p[k][A], n[k][a], n[K][A], n[k][A], l[k][a], l[K][A], l[k][A], part);
    }
}

// ---- leaves ---------------------------------------------------------------------
// A clump's own form gives its outline; light falls on the billow it belongs to, so the crown
// breaks into a few big masses. That direction travels in the local coordinates. It is bent a
// little from place to place, or the shaded sides of all billows would meet in one straight line.
static V billow_light(V p, V n, int b) {
  const Billow *w = &billow[b];
  float low = foot_of_oak();
  V out = norm(sub(p, v3(w->x, low + w->y - w->r * .25f, w->z)));
  V crown = norm(v3(p.x / 90, (p.y - low - 84) / 52, p.z / 80));
  V bent =
      v3(noise(p.y / 15 + b, p.z / 19, 542) - .5f, 0, noise(p.y / 13, p.x / 19 + b, 543) - .5f);
  return norm(add(add(mul(n, .28f), mul(out, .50f)), add(mul(crown, .45f), mul(bent, .9f))));
}

static void clump(Frame *f, V c, float r, int seed, int b, Part part) {
  enum { AROUND = 8, DOWN = 5 };
  V p[DOWN + 1][AROUND + 1], n[DOWN + 1][AROUND + 1];
  float spin = 6.28f * rnd(seed, 0, 541);
  for (int j = 0; j <= DOWN; j++)
    for (int i = 0; i <= AROUND; i++) {
      int k = j == 0 || j == DOWN ? 0 : i % AROUND;
      float w = j * 3.14159f / DOWN, a = spin + k * 6.28318f / AROUND;
      V u = v3(sinf(w) * cosf(a), cosf(w), sinf(w) * sinf(a));
      float out = r * (.72f + .56f * rnd(seed, j * 16 + k, 540));
      n[j][i] = u;
      p[j][i] = add(c, v3(u.x * out, u.y * out * .78f, u.z * out));
    }
  for (int j = 0; j < DOWN; j++)
    for (int i = 0; i < AROUND; i++) {
      V a = p[j][i], q = p[j][i + 1], s = p[j + 1][i + 1], t = p[j + 1][i];
      V la = billow_light(a, n[j][i], b), lq = billow_light(q, n[j][i + 1], b),
        ls = billow_light(s, n[j + 1][i + 1], b), lt = billow_light(t, n[j + 1][i], b);
      if (j > 0)
        tri(f, a, q, s, n[j][i], n[j][i + 1], n[j + 1][i + 1], la, lq, ls, part);
      if (j < DOWN - 1)
        tri(f, a, s, t, n[j][i], n[j + 1][i + 1], n[j + 1][i], la, ls, lt, part);
    }
}

// The outline of half an oak leaf: how far along, how far out.
static const float lobe[][2] = {{0, .02f},    {.10f, .05f}, {.20f, .19f}, {.28f, .17f},
                                {.33f, .10f}, {.44f, .27f}, {.54f, .26f}, {.59f, .15f},
                                {.70f, .27f}, {.80f, .24f}, {.86f, .14f}, {.95f, .12f},
                                {1, 0}};

static const float coin[][2] = {{0, .03f}, {.16f, .27f}, {.42f, .40f}, {.72f, .31f}, {1, 0}};

// A flat leaf that faces n. shape: far away two triangles are enough.
void flat_leaf(Frame *f, V foot, V d, V n, float l, V light, int shape, Part part) {
  V side = norm(cross(n, d));
  if (shape == LEAF_FAR) {
    V tip = mad(foot, d, l), a = add(mad(foot, d, l * .5f), mul(side, l * .32f)),
      b = add(mad(foot, d, l * .5f), mul(side, -l * .32f));
    tri(f, foot, a, tip, n, n, n, light, light, light, part);
    tri(f, foot, tip, b, n, n, n, light, light, light, part);
    return;
  }
  const float (*edge)[2] = shape == LEAF_OAK ? lobe : coin;
  int steps = (shape == LEAF_OAK ? COUNT(lobe) : COUNT(coin)) - 1;
  for (int s = -1; s <= 1; s += 2)
    for (int i = 0; i < steps; i++) {
      float u = edge[i][0], v = edge[i + 1][0], bent = .22f * l; // the tip hangs
      V m0 = add(mad(foot, d, u * l), mul(n, -bent * u * u)),
        m1 = add(mad(foot, d, v * l), mul(n, -bent * v * v));
      V e0 = add(m0, add(mul(side, s * edge[i][1] * l), mul(n, .22f * edge[i][1] * l))),
        e1 = add(m1, add(mul(side, s * edge[i + 1][1] * l), mul(n, .22f * edge[i + 1][1] * l)));
      V face = norm(mad(n, side, -.35f * s));
      tri(f, m0, e0, e1, face, face, face, light, light, light, part);
      tri(f, m0, e1, m1, face, face, face, light, light, light, part);
    }
}

// Leaves of a ball of radius r round p, set about its middle at `from` to `to` of its radius.
typedef struct {
  float r, from, to, l, loose; // l: length of a leaf. loose: how freely each takes its own light
  int count, shape, billow;    // billow: whose light they share; -1: only their own
  float own;                   // how much of its own light a clump of a billow has
} Tuft;

static void tuft(Frame *f, V p, const Tuft *t, int seed, Part part) {
  V out = t->billow < 0 ? v3(0, 0, 0)
                        : sub(p, v3(billow[t->billow].x, foot_of_oak() + billow[t->billow].y,
                                    billow[t->billow].z));
  for (int k = 0; k < t->count; k++) {
    V u = in_ball(seed * 128 + k, 546), stray = in_ball(seed * 128 + k, 544);
    float far = t->r * lerp(t->from, t->to, len(u));
    u = norm(u);
    if (!t->own && dot(u, out) < -5) // from outside nobody sees the inner side of a billow
      continue;
    V at = add(p, v3(u.x * far, u.y * .78f * far, u.z * far)), a = across_from(u), c = cross(a, u);
    V light = t->billow < 0 ? add(u, v3(0, .35f, 0)) : billow_light(at, u, t->billow);
    light = norm(add(light, add(mul(stray, t->loose), mul(u, t->own))));
    float spin = k * 2.4f + seed, tilt = .55f + .5f * rnd(seed, k, 548);
    V d =
        norm(add(add(add(mul(a, cosf(spin)), mul(c, sinf(spin))), mul(u, tilt)), v3(0, -.30f, 0)));
    flat_leaf(f, at, d, norm(mad(u, d, -dot(u, d))), t->l * (1 + .7f * rnd(seed, k, 547)), light,
              t->shape, part);
  }
}

static void leaves(Frame *f, float share) {
  for (int i = 0; i < BUDS; i++) {
    int b = bud_billow[i];
    const Billow *w = &billow[b];
    V p = bud[i], out = sub(p, v3(w->x, foot_of_oak() + w->y, w->z));
    float depth = len(v3(out.x / 1.1f, out.y / .8f, out.z / 1.1f)) / w->r;
    float unit = stroke_size(f, p); // metres that one stroke unit covers when the camera is nearest
    int close = unit < .075f;
    if (rnd(i, 1, 545) > share || depth < .45f || (!close && i % 3 && depth < .8f))
      continue;
    if (unit < .009f) // it would hang before the lens
      continue;
    V to_him = sub(p, node[seat].p); // none may stand in his light or before his view
    if (now.his_branch && hypotf(to_him.x, to_him.z) < 15 && to_him.y > -7.5f)
      continue;
    float r = 3.6f + 3.2f * rnd(i, 2, 545);
    clump(f, p, r * (close ? .34f : 1), i, b, (Part){OAK_LEAF, 0, close ? i | CORE : i, 0});
    Tuft t =
        close ? (Tuft){r, .36f, .80f, 1.15f, .25f, 220, unit < .046f ? LEAF_OAK : LEAF_FAR, b, .9f}
        : unit < .2f ? (Tuft){r, .84f, .86f, 1.6f, .45f, 30, LEAF_FAR, b}
                     : (Tuft){r, .90f, .98f, 2.6f, .75f, 12, LEAF_FAR, b};
    tuft(f, p, &t, i, (Part){OAK_LEAF, 0, i, 0});
  }
}

static void leaves_of_his_branch(Frame *f) { // clusters at the ends of its twigs, as in the crown
  int shape = stroke_size(f, node[seat].p) < .034f ? LEAF_OAK : LEAF_FAR;
  for (int i = perch; i < n_nodes; i++) {
    if (node[i].next >= 0)
      continue;
    float luck = rnd(i, 3, 549);
    Tuft t = {.80f + .55f * luck, .10f, 1, .80f, .30f, 40, shape, -1};
    if (i > seat) // before him: a few, for he wants to see his land
      t = (Tuft){.48f + .20f * luck, .10f, 1, .62f, .30f, 11, shape, -1};
    tuft(f, mad(node[i].p, heading(i), .3f * t.r), &t, i, (Part){OAK_LEAF, 0, i & (CORE - 1), 0});
  }
}

float oak_seat_height(float x, float z) { // the round top of his branch, for his feet
  grow_oak();
  V side = as_he_sits(v3(1, 0, 0)), ahead = as_he_sits(v3(0, 0, 1)), at = v3(x, 0, z);
  int i = seat - 3; // it gets thinner ahead of him, so look up the piece that he stands on
  while (i < seat + 8 && dot(sub(at, node[i + 1].p), ahead) > 0)
    i++;
  const Node *a = &node[i], *b = &node[i + 1];
  float t = clamp(dot(sub(at, a->p), ahead) / dot(sub(b->p, a->p), ahead), 0, 1);
  V p = mix(a->p, b->p, t);
  float r = lerp(a->r, b->r, t), off = fminf(fabsf(dot(sub(at, p), side)), .8f * r);
  return p.y + .94f * sqrtf(r * r - off * off);
}

V oak_seat(void) {
  grow_oak();
  V p = node[seat].p;
  return v3(p.x, oak_seat_height(p.x, p.z), p.z);
}

void oak(Frame *f) {
  grow_oak();
  trunk(f);
  hole(f);
  for (int i = 0; i < N_ROOTS; i++) {
    root(f, i, 0);
    if (rnd(i, 4, 530) > .3f)
      root(f, i, 1);
  }
  boughs(f);
  if (now.his_branch)
    leaves_of_his_branch(f);
  if (now.leaf > 0)
    leaves(f, now.leaf);
  else
    twigs(f);
}

// ---- paint ----------------------------------------------------------------------
// Furrows in the bark of a bough run along it; each opens and closes on its way. Their number
// doubles where the bough is twice as thick: the old ones go on, and new ones begin between them.
// round: 0 to 1. Returns 0 in a furrow, 1 beside it. wide: metres from one to the next
static float bough_ridge(float round, float along, float thick, float *wide) {
  float lanes = exp2f(clamp(roundf(log2f(5 * thick * now.bark)), 2, 7)), y = along * now.bark;
  *wide = 6.28318f * thick / lanes;
  float c = 1.9f * cosf(6.28318f * round), s = 1.9f * sinf(6.28318f * round);
  float u = (round + .055f * (noise(c + .07f * y, s + .05f * y, 551) - .5f)) * lanes,
        lane = roundf(u);
  // the same for a furrow at every number of lanes
  float share = lane / lanes - floorf(lane / lanes);
  float open = smooth(.32f, .55f, noise(share * 941, y / 13, 552));
  return open > 0 ? smooth(.10f * open, .34f * open, fabsf(u - lane)) : 1;
}

V paint_bark(const Frame *f, Spot *s) {
  V q = s->local;
  // where light only grazes it the shadow map is too coarse, so there it is in shade
  int t = s->nl < (q.z > 0 ? .18f : .30f) ? 2 : s->tone;
  V c = f->ink[INK_BARK][t];
  float ridge, wide = 1.5f / now.bark;
  if (q.z > 0)
    ridge = bough_ridge(q.x / (6.28318f * q.z), q.y, q.z, &wide);
  else
    ridge = bark_ridge(q.x * now.bark, q.y * (.6f + .4f * now.bark));
  float near = 1 - smooth(80, 210, s->dist / wide); // from afar the ridges would only be noise
  if (ridge < .42f)
    c = mix(c, f->ink[INK_BARK][t < 2 ? t + 1 : 2], (t < 2 ? .85f : 0) * near);
  if (now.glow > 0 && s->id == 3 && in_hole(atan2f(s->p.z, s->p.x), s->p.y - foot_of_oak()) < .95f)
    return ridge < .42f ? v3(.62f, .26f, .32f) : v3(.88f, .46f, .28f); // the rim in the warm light
  if (t == 2 && ridge < .42f)
    c = mix(c, mulv(c, v3(.72f, .68f, .84f)), near);
  else if (ridge > .92f && noise(q.x / 2.6f, q.y / 5, 553) > .58f)
    c = mix(c, f->ink[INK_BARK][t > 0 ? t - 1 : 0], (t == 2 ? .38f : .6f) * near);
  return c;
}

V paint_oak_leaf(const Frame *f, Spot *s) { // light shines through leaves, so little is in shade
  float nl = dot(norm(s->local), f->sun) + s->jn * .22f;
  int t = nl > .12f ? 0 : nl > -.30f ? 1 : 2;
  if (s->id & CORE) // the core lies deep under leaves
    t = 2;
  else if (s->shadow && t < 2 && nl < .5f)
    t++;
  V c = f->ink[rnd(s->id, 3, 551) > .68f ? INK_LEAF2 : INK_LEAF][t];
  return s->id & CORE ? mulv(c, v3(.86f, .74f, .88f)) : c;
}
