// triton.c: one world, from a pink pearl to a low flight over its ice.
#include "globe.h"

// Lengths on it are in its radii. Its near side is laid flat round a place on our way: equal areas
// (Lambert's map), u to the right in the picture, v ahead. We come from v -1, are lowest over .58,
// and the night begins at .83.
#define KM (1 / 1353.f)
#define CELL (36 * KM) // the width of a hollow

// x along u, y along v, z up from u = v = 0. Set by triton_scene(), read by the painting.
static Globe ice;
static V neptune; // the direction to it: by night it is the light

static V on_ice(float u, float v) { // the direction from its middle
  float r2 = fminf(u * u + v * v, 3.99f), k = sqrtf(1 - .25f * r2);
  return v3(u * k, v * k, 1 - .5f * r2);
}

static float bumps(float u, float v, float size, int seed) { // -.5 to .5, no grid shows
  return noise((u * .82f + v * .57f) / size + 70, (v * .82f - u * .57f) / size + 70, seed) - .5f;
}

// ---- light ----------------------------------------------------------------------
typedef struct {
  float high;   // sine of the sun's height over level ice; below 0 it is night, lit by Neptune
  float slope;  // the tangent of the light's height
  float du, dv; // the way to the light over the ground, length 1
} Light;

static Light light_at(float u, float v) {
  V d = on_ice(u, v), from = dot(d, ice.sun) < 0 ? neptune : ice.sun;
  float up = dot(d, from), a = from.x - d.x * up, b = from.y - d.y * up;
  float l = sqrtf(a * a + b * b) + 1e-6f;
  const float c = .50f, s = -.866f; // shadows fall more to the side than in life
  return (Light){dot(d, ice.sun), up / fmaxf(l, .05f), (a * c - b * s) / l, (b * c + a * s) / l};
}

enum { LIT, HALF, SHADE };
static V toned(V c, int tone) {
  return tone == LIT ? c : mulv(c, tone == HALF ? v3(.82f, .70f, .93f) : v3(.46f, .43f, .88f));
}

// Towards the night the light grows warm, in steps. By night Neptune shines on plum and blue ice.
static V evening(V c, int tone, float high) {
  if (high < 0) {
    V night = mix(v3(.176f, .082f, .212f), v3(.100f, .145f, .330f), smooth(.70f, .93f, c.y));
    return mul(night, tone == SHADE ? .55f : tone == HALF ? .80f : c.y > .94f ? 1.35f : 1);
  }
  if (high < .04f)
    return mulv(toned(c, SHADE), tone ? v3(.52f, .44f, .62f) : v3(.80f, .62f, .74f));
  if (high < .11f)
    return mulv(toned(c, tone ? SHADE : HALF), tone ? v3(.80f, .75f, .92f) : v3(1.02f, .86f, .98f));
  c = toned(c, tone);
  return high < .22f ? mulv(c, v3(1, .86f, .86f)) : high < .34f ? mulv(c, v3(1, .94f, .92f)) : c;
}

// ---- the ground -----------------------------------------------------------------
static const V CREST = {1, .945f, .885f}, FROST = {.82f, .93f, .94f};

// How far ahead of the edge of the polar cap; and of the pale ice of the north, which lies under
// the edge of night.
static float cap_edge(float u, float v) {
  return v + .60f - .26f * bumps(u, 0, .5f, 630) - .16f * bumps(u, v, .17f, 631) -
         .07f * bumps(u, v, .06f, 632) - .03f * bumps(u, v, .022f, 633);
}
static float north_edge(float u, float v) {
  return v - .40f + .22f * bumps(u, 0, .45f, 634) - .20f * bumps(u, v, .16f, 635) -
         .08f * bumps(u, v, .05f, 636);
}

// A band of darker ice under our way, so that the white dish stands clear of the ground.
static float under_us(float u, float v) {
  float off = (u + .057f + .048f * v - .02f * v * v) / .06f;
  return expf(-off * off);
}

// near: 0 from afar, 1 where hollows are drawn: there the ground between them is pale. Wide strokes
// leave out what is smaller than they are.
static V ground(float u, float v, float width, float near, float luck) {
  static const V cap[3] = {{1, .92f, .87f}, {1, .85f, .82f}, {.96f, .76f, .77f}};
  static const V rose[3] = {{.98f, .77f, .76f}, {.95f, .70f, .72f}, {.90f, .62f, .68f}};
  static const V plain[3] = {{1, .925f, .875f}, {1, .86f, .82f}, {.985f, .785f, .775f}};
  float edge = cap_edge(u, v), north = north_edge(u, v), mid = bumps(u, v, .09f, 641);
  float q = bumps(u, v, .26f, 640) + .6f * mid + lerp(.16f, .50f, near) * (luck - .5f);
  q += .35f * smooth(.06f, .02f, width) * bumps(u, v, .03f, 642);
  q = lerp(q, .32f + .5f * (luck - .5f), .85f * under_us(u, v));
  if ((edge > 0 && edge < .07f + .06f * mid) || (north > 0 && q < -.16f))
    return luck < .22f ? v3(.87f, .95f, .95f) : luck > .86f ? v3(.78f, .90f, .94f) : FROST;
  int i = q > .18f ? 2 : q > -.06f ? 1 : 0;
  return edge < 0 || north > 0 ? cap[i] : mix(rose[i], plain[i], near);
}

// How wide strokes have to be at u, v to look alike everywhere; somewhat thinner to the horizon.
static float width_wanted(float u, float v) {
  V d = on_ice(u, v), ray = sub(d, ice.eye), across = norm(mad(v3(0, 1, 0), d, -d.y));
  float far = len(ray), slant = dot(across, ray) / far;
  return globe_wide(ice.lens / far) / powf(fmaxf(1 - slant * slant, .05f), .25f);
}

static float bow(float u, float v) { // the rows are not straight
  return .10f * bumps(u, v, .55f, 650) + .030f * bumps(u, v, .13f, 651) +
         .012f * bumps(u, v, .05f, 652) + .06f * u;
}

// Each stroke belongs to a set of its width; the sets are twice as wide from one to the next. A
// wider one lies over the finer ones as long as we are far enough from its own middle.
static V ground_strokes(float u, float v, float scale) {
  float want = log2f(width_wanted(u, v)), near = smooth(9, 30, CELL * scale), left = 1;
  int set = floori(want + .95f);
  V sum = {0, 0, 0};
  for (int i = 0; i < 3 && left > .01f; i++, set--) {
    float width = ldexpf(1, set), t = v + bow(u, v);
    Stroke k = stroke_of(u, t, width, 6.5f, 0, .8f, 700 + 13 * (set + 20));
    float mid_v = k.t - bow(k.mid, v), luck = rnd(k.n, k.row, 648);
    float share = i == 2 ? 1 : globe_cover(width_wanted(k.mid, mid_v), set, k.r);
    if (share <= 0)
      continue;
    float own = smooth(60, 300, scale); // a small ball has a plain edge
    float su = lerp(u, k.s, own), sv = lerp(v, k.t - bow(u, v), own), high = light_at(su, sv).high;
    V c = evening(ground(k.s, k.t - bow(u, v), width, near, luck), LIT, high + .05f * (luck - .5f));
    sum = mad(sum, c, left * share * k.ink);
    left *= 1 - share;
  }
  return sum;
}

// ---- where dust has fallen ------------------------------------------------------
// All winds blow one way. Dust has fallen in long fans, torn at their ends; over the first ones a
// geyser stands today, a column that the wind bends into a long flat trail.
static const float WIND_U = .955f, WIND_V = .297f;
typedef struct { float u, v, length, half; } Fan;
enum { GEYSERS = 5 };
static const Fan fans[] = { // the geysers first, the fifth is the great one beside our way
    {-.225f, .600f, .125f, .0125f}, {.060f, .505f, .110f, .0110f}, {-.150f, .800f, .105f, .0100f},
    {.120f, .705f, .110f, .0110f}, {-.120f, .300f, .190f, .0170f},
    // old ones, on the polar cap and in the north
    {-.33f, -.86f, .16f, .020f}, {-.10f, -.78f, .13f, .016f}, {.12f, -.97f, .17f, .020f},
    {-.48f, -1.05f, .15f, .018f}, {.30f, -.80f, .14f, .017f}, {-.12f, -1.14f, .16f, .020f},
    {.02f, -.70f, .09f, .012f}, {.44f, -1.08f, .15f, .019f}, {-.60f, -.80f, .13f, .016f},
    {-.27f, -.70f, .08f, .011f}, {.22f, -1.27f, .14f, .018f}, {-.36f, .505f, .07f, .008f},
    {.31f, .555f, .09f, .009f}, {-.02f, .765f, .08f, .008f},
};
#define TALL (12 * KM) // a geyser, half as high again as in life
static const float tall_of[GEYSERS] = {TALL, TALL, TALL, TALL, 2.2f * TALL};

// ---- hollows --------------------------------------------------------------------
// The skin of a melon. The wall of each is a ring of strokes that run round it.
typedef struct {
  float in;    // how deep inside, in cells: 0 at its edge, about .4 in its middle
  float turn;  // the way round it, radians
  int a, b;    // which one
} Hollow;

static float least_of(float a, float b, float round) { // the smaller one, rounded where they meet
  float h = fmaxf(round - fabsf(a - b), 0) / round;
  return fminf(a, b) - .25f * h * h * round;
}

static Hollow hollow_at(float u, float v) {
  float x = u / CELL + .50f * bumps(u, v, 1.3f * CELL, 622),
        y = v / CELL + .50f * bumps(u + 5, v, 1.3f * CELL, 623);
  int i = floori(x), j = floori(y);
  float first = 9, second = 9;
  Hollow h = {0};
  for (int b = j - 1; b <= j + 1; b++)
    for (int a = i - 1; a <= i + 1; a++) {
      float dx = x - (a + .5f + .74f * (rnd(a, b, 624) - .5f)),
            dy = y - (b + .5f + .74f * (rnd(a, b, 625) - .5f)),
            d = sqrtf(dx * dx + dy * dy) + 1e-6f;
      if (d < first)
        second = first, first = d, h = (Hollow){0, atan2f(dy, dx), a, b};
      else if (d < second)
        second = d;
    }
  h.in = least_of(.40f + .22f * rnd(h.a, h.b, 626) - first, .5f * (second - first) - .035f, .16f);
  return h;
}

// How many hollows are missing round here, 0..1: none lie in the cap or beside a geyser, few in the
// north.
static float bare(int a, int b) {
  float u = (a + .5f) * CELL, v = (b + .5f) * CELL, edge = cap_edge(u, v);
  if (edge < .09f + .06f * bumps(u, v, .09f, 641))
    return 1;
  for (int i = 0; i < GEYSERS; i++)
    if (fabsf(u - fans[i].u) < .035f && fabsf(v - fans[i].v) < .035f)
      return 1;
  float north = smooth(-.03f, .03f, north_edge(u, v));
  return .6f * fmaxf(north, smooth(.20f, .32f, bumps(u, v, .16f, 648)));
}

// drawn_out: this is the colour for a stroke of globe_rush(). Between those the hollows lose stroke
// after stroke where they rush past.
static V with_hollow(V c, float u, float v, float scale, const Light *l, int drawn_out) {
  const float wide = .085f, size = .38f; // of the rows, and half a hollow, in cells
  float seen = smooth(8, 26, CELL * scale);
  Hollow h = hollow_at(u, v);
  if (seen <= 0 || h.in < -wide || rnd(h.a, h.b, 645) < bare(h.a, h.b))
    return c;
  int seed = 720 + ((h.a * 5 + h.b * 11) & 63);
  Stroke k = stroke_of(h.turn * size, h.in, wide, 3.6f, TURN * size, .7f, seed);
  if (!drawn_out && rnd(k.n, k.row, seed + 70) <
                        1.4f * globe_hurry(&ice, on_ice((h.a + .5f) * CELL, (h.b + .5f) * CELL)))
    return c;
  float turn = lerp(k.mid, k.s, .3f) / size;
  float away = cosf(turn) * l->du + sinf(turn) * l->dv; // 1 on the side of the sun, in the shade
  float deep = clamp(.050f / fmaxf(l->slope, .03f), .07f, .36f);
  float high = l->high + .05f * (k.r - .5f);
  float down = k.t / fmaxf(deep * away, .001f);
  int dark = l->slope < .40f + .55f * k.r ? SHADE : HALF; // under a high sun shades are pale
  V floor = h.in > 0 ? mulv(c, v3(.985f, .925f, .945f)) : c, got = floor;
  if (k.row < 0 && away < .15f)
    return c;
  if (k.row < 0)
    got = evening(CREST, LIT, high);
  else if (away > .1f && down < 1)
    got = evening(v3(.98f, .77f, .77f), dark, high);
  else if (away > .1f && down < 1.9f && dark == SHADE)
    got = evening(v3(.98f, .77f, .77f), HALF, high);
  else if (k.t < -.17f * away)
    got = evening(CREST, LIT, high);
  return mix(c, k.row >= 0 && got.x == floor.x ? floor : mul(got, k.ink), seen);
}

// ---- cracks ---------------------------------------------------------------------
typedef struct {
  float u, v, du, dv, length, half; // where it begins, its way, half its width
} Crack;
static const Crack cracks[] = {
    {-.34f, .02f, .36f, .93f, 1.2f, .0068f},  {.62f, -.52f, -.80f, .60f, 1.5f, .0060f},
    {-.75f, -.30f, .97f, .26f, 1.6f, .0058f}, {.30f, -.62f, .20f, .98f, 1.0f, .0052f},
    {-.55f, .55f, .90f, -.44f, 1.1f, .0050f},
};

// Two ridges side by side, for hundreds of kilometres: six rows of long strokes, from the sun's
// side a bright slope, a dark one, the groove, a bright one, a dark one and its shadow. Those that
// lie across our way, which is v, lose stroke after stroke where they rush past.
static V with_cracks(V c, float u, float v, float scale, const Light *l) {
  static const V side = {.95f, .70f, .72f}, groove = {.90f, .62f, .68f};
  for (int i = 0; i < COUNT(cracks); i++) {
    const Crack *w = &cracks[i];
    float x = u - w->u, y = v - w->v, along = x * w->du + y * w->dv;
    float across = x * w->dv - y * w->du + .09f * bumps(along, i * 3.f, .42f, 620) +
                   .014f * bumps(along, i * 3.f, .07f, 621) +
                   .0035f * bumps(along, i * 3.f, .018f, 622);
    float half = w->half * (.85f + .6f * bumps(along, i * 3.f + 1, .05f, 623)) *
                 smooth(-.06f, .10f, along) * smooth(w->length + .06f, w->length - .10f, along);
    float broad = half * scale; // in the picture; from afar it is one thin line
    if (broad < .6f || fabsf(across) > lerp(.55f, 1.3f, smooth(3, 7, broad)) * half)
      continue;
    float turned = w->dv * l->du - w->du * l->dv;     // how squarely the sun meets it
    float t = (turned > 0 ? across : -across) / half; // + is the side of the sun
    float shaky = t + .16f * bumps(along, i * 3.f, .006f, 624);
    Stroke k = stroke_of(along / w->half, shaky, .4f, 10, 0, 2, 740 + i);
    float mid = k.mid * w->half, crosses = smooth(.1f, .5f, fabsf(w->du));
    float hurry = globe_hurry(&ice, on_ice(w->u + mid * w->du, w->v + mid * w->dv));
    if (rnd(k.n, k.row, 750 + i) < 1.4f * hurry * crosses)
      continue;
    float high = l->high + .05f * (k.r - .5f);
    int dark = fabsf(turned) > .22f && k.r > .12f ? SHADE : HALF;
    V got = c;
    switch (k.row) {
    case 2: got = k.r > .4f && t < 1.15f ? evening(CREST, LIT, high) : c; break;
    case 1: got = evening(side, dark, high); break;
    case 0: got = evening(groove, k.r < .6f ? HALF : dark, high); break;
    case -1: got = k.r > .15f ? evening(CREST, LIT, high) : evening(groove, LIT, high); break;
    case -2: got = evening(side, dark, high); break;
    case -3:
      if (k.r < .55f && -t < 1 + clamp(.10f / fmaxf(l->slope, .03f), 0, .25f))
        got = evening(side, SHADE, high);
    }
    if (got.x != c.x)
      got = mul(got, k.ink);
    got = mix(evening(v3(.80f, .55f, .74f), LIT, high), got, smooth(3, 7, broad));
    c = mix(c, got, smooth(.6f, 2, broad));
  }
  return c;
}

// ---- dark dust ------------------------------------------------------------------
static V with_dust(V c, float u, float v, float scale, const Light *l) {
  static const V dust[3] = {{.64f, .39f, .60f}, {.75f, .49f, .64f}, {.86f, .61f, .69f}};
  for (int i = 0; i < COUNT(fans); i++) {
    const Fan *g = &fans[i];
    float x = u - g->u, y = v - g->v;
    float along = x * WIND_U + y * WIND_V, beside = x * WIND_V - y * WIND_U;
    float width = .36f * g->half, seen = smooth(1.2f, 4, width * scale * 2.7f);
    if (seen <= 0 || along < -.01f || along > 1.1f * g->length || fabsf(beside) > 1.6f * g->half)
      continue;
    Stroke k = stroke_of(along, beside, width, 8, 0, 2.5f, 760 + i);
    float far = k.s / g->length + .04f, off = fabsf(k.t) / (g->half * (.30f + .9f * far));
    if (far < 0 || far > 1.05f - .55f * k.r * off || off > 1 - .3f * k.r)
      continue;
    int pale = far + .5f * off + .5f * (k.r - .5f) > .80f ? 2 : far + .5f * off + .4f * k.r > .62f;
    c = mix(c, mul(evening(dust[pale], LIT, l->high + .05f * (k.r - .5f)), k.ink), seen);
  }
  return c;
}

static V with_shadows(V c, float u, float v, const Light *l) { // of the geysers and their trails
  static const V pink = {1, .85f, .82f};
  if (l->high < 0)
    return c;
  for (int i = 0; i < GEYSERS; i++) {
    const Fan *g = &fans[i];
    float x = u - g->u, y = v - g->v, big = tall_of[i] / TALL;
    float off = fminf(tall_of[i] / fmaxf(l->slope, .02f), .055f);
    float down = -(x * l->du + y * l->dv) / off, side = x * l->dv - y * l->du; // from its foot
    if (down > 0 && down < 1 && fabsf(side) < big * (.0010f + .0016f * down))
      return evening(pink, SHADE, l->high);
    x += l->du * off, y += l->dv * off; // from where the bend throws it
    float along = x * WIND_U + y * WIND_V, beside = x * WIND_V - y * WIND_U;
    if (along < -.01f || along > g->length || fabsf(beside) > .012f * big)
      continue;
    Stroke k = stroke_of(along, beside, .0028f * big, 11, 0, 3, 790 + i);
    float end = globe_end(&k, beside, .0028f * big, .010f * big, 790 + i, -1);
    float far = (along + end) / g->length;
    float last = .95f - .4f * rnd(k.row, i, 619);
    if (far > -.02f && far < last && fabsf(k.t) < big * (.0024f + .0060f * far))
      return mul(evening(pink, SHADE, l->high + .05f * (k.r - .5f)), k.ink);
  }
  return c;
}

// Ground, hollows and dust are drawn out where they rush past; cracks and shadows keep their place.
V paint_land(const Frame *f, Spot *s) {
  s->glow = 1;
  V ray = norm(sub(s->p, f->cam.o)), at = globe_hit(&ice, f, ray);
  Rush rush = globe_rush(&ice, at);
  V d = rush.d;
  float k = sqrtf(2 / fmaxf(1 + d.z, .02f)), u = d.x * k, v = d.y * k;
  float scale = globe_units(&ice, d);
  V plain = ground_strokes(u, v, scale);
  Light l = light_at(u, v);
  V c = with_dust(with_hollow(plain, u, v, scale, &l, rush.share > 0), u, v, scale, &l);
  if (rush.share > 0) {
    c = mul(mix(c, plain, .4f), rush.ink); // in a hurry one sees less of the hollows
    k = sqrtf(2 / fmaxf(1 + at.z, .02f)), u = at.x * k, v = at.y * k;
    l = light_at(u, v);
  }
  c = with_cracks(c, u, v, scale, &l);
  return even(f, s, with_shadows(c, u, v, &l));
}

// ---- geysers --------------------------------------------------------------------
static V over_ice(float u, float v, float high) { // a place in the world, so far above the ice
  return mad(ice.at, globe_world(&ice, on_ice(u, v)), ice.r * (1 + high));
}

// One closed body of dust: a column, a rolled shoulder and a long flat trail. It is made of LANES
// side by side, which end at different places down the wind. Local place: metres along it, moving
// with the gas; metres across; the same as 0..1, 1 on top.
enum { LANES = 4, PLUME_STEPS = 220, PLUME_PARTS = 1024 };

static void plume_piece(Frame *f, const V *p, const V *l, int id) {
  V n = norm(sub(f->cam.o, p[0]));
  Part part = {PLUME, .id = id};
  tri(f, p[0], p[1], p[3], n, n, n, l[0], l[1], l[3], part);
  tri(f, p[0], p[3], p[2], n, n, n, l[0], l[3], l[2], part);
}

// Round billows, one behind the other, large and small; they run with the gas. 0 to about 1.
static float billow(float flow, float size, int seed) {
  float sum = 0;
  for (int i = 0; i < 2; i++) {
    float x = flow / size + .9f * noise(flow / (2.7f * size) + 300, seed, 662);
    sum += (i ? .38f : .8f) * fabsf(sinf(x * 3.14159f)) *
           (.55f + .6f * rnd(floori(x), seed + i, 663));
    size *= .41f;
  }
  return sum;
}

static void geyser(Frame *f, int which) { // lengths along it in heights of its column
  static const float ends[LANES] = {.62f, .97f, .78f, .52f}; // from below
  const Fan *g = &fans[which];
  float high = tall_of[which], tall = high * ice.r, length = 1 + .86f * g->length / high;
  V foot = over_ice(g->u, g->v, 0), p[LANES][4], l[LANES][4]; // two corners and the next two
  float least = .7f * (f->cam.cy / 360) * len(sub(foot, f->cam.o)) / f->cam.f; // metres of a pixel
  if (tall < 1.5f * least)
    return;
  float x = 0, y = -.02f;
  for (int k = 0; k <= PLUME_STEPS; k++) {
    float share = (float)k / PLUME_STEPS, s = length * share * (.25f + .75f * share); // finer below
    float next = length * (share + 1.f / PLUME_STEPS) * (.25f + .75f * (share + 1.f / PLUME_STEPS));
    float bent = smooth(.62f, 1.25f, s), slope = lerp(1.50f, .012f, bent), flow = s - 1.1f * fly.T;
    float cloud = clamp((s - 1) / (length - 1), 0, 1);
    V at = over_ice(g->u + WIND_U * x * high, g->v + WIND_V * x * high, y * high);
    float xn = x + .1f * cosf(slope), yn = y + .1f * sinf(slope); // a little further on
    V on = over_ice(g->u + WIND_U * xn * high, g->v + WIND_V * xn * high, yn * high);
    V side = cross(norm(sub(at, f->cam.o)), norm(sub(on, at)));
    float lumps = lerp(.25f, 1, fminf(1.2f * len(side), 1)); // seen along the trail they are flat
    side = norm(side);
    if (dot(side, globe_world(&ice, on_ice(g->u, g->v))) < 0 && s > .8f)
      side = mul(side, -1);
    float wide = powf(cloud, .6f);
    float column = lerp(.05f, .13f, fminf(s * s, 1)) + .07f * expf(-s / .07f);
    float above = lerp(column, .20f + .42f * wide, bent);
    float below = lerp(column, .12f + .34f * wide, bent);
    float rolls = lumps * smooth(.45f, 1.1f, s) * smooth(8, 1.4f, s);
    above += .46f * rolls * billow(flow, 1.15f, which);
    rolls = lumps * smooth(.2f, .7f, s) * smooth(3.5f, 1, s);
    below += .14f * rolls * billow(flow, .8f, which + 20);
    for (int i = 0; i < LANES; i++) {
      float end = ends[i] * length, left = clamp((end - s) / (.22f * length), 0, 1);
      float shut = .5f * (1 - sqrtf(left * (2 - left))), lap = .1f * (1 - 2 * shut);
      float from = (i + shut - (i ? lap : 0)) / LANES;
      float to = (i + 1 - shut + (i < LANES - 1 ? lap : 0)) / LANES;
      for (int j = 0; j < 2; j++) {
        float v = j ? to : from;
        float across = lerp(-fmaxf(below * tall, least), fmaxf(above * tall, least), v);
        p[i][2 + j] = mad(at, side, across), l[i][2 + j] = v3(flow * tall, across, v);
      }
      if (k && left > 0)
        plume_piece(f, p[i], l[i], PLUME_PARTS + which * 16);
      for (int j = 0; j < 2; j++)
        p[i][j] = p[i][j + 2], l[i][j] = l[i][j + 2];
    }
    x += (next - s) * cosf(slope), y += (next - s) * sinf(slope);
  }
}

V paint_plume(const Frame *f, Spot *s) { // plum in three neighbours, and the side to the sun
  static const V plum[3] = {{.27f, .145f, .35f}, {.37f, .205f, .42f}, {.52f, .31f, .49f}},
                 rose = {.93f, .64f, .65f};
  int which = (s->id - PLUME_PARTS) >> 4;
  float flow = s->local.x / (tall_of[which] * ice.r), v = s->local.z;
  float h = flow + 1.1f * fly.T;
  (void)f;
  float rows = lerp(3, 5, smooth(.6f, 1.5f, h)), row = .15f;
  Stroke k = stroke_of(flow, v * rows * row, row, 6, 0, 1.2f, 670 + 11 * which);
  float up = v + .30f * (k.r - .5f) + .10f * (billow(flow + 3, .55f, which + 40) - .5f);
  if (up > .86f - .10f * smooth(5, 1, h))
    return mul(rose, k.ink);
  return mul(plum[up > .60f ? 2 : up > .30f ? 1 : 0], k.ink);
}

// ---- the flight past it ---------------------------------------------------------
void triton_scene(Frame *f) {
  V at;
  float r;
  if (!world_place(f, W_TRITON, &at, &r))
    return;
  const float lat = 17.6f * DEGREE, lon = -10.6f * DEGREE; // of the middle of the map, from noon
  V pole = world_pole(W_TRITON), noon = norm(mad(fly.sun, pole, -dot(fly.sun, pole)));
  V level = add(mul(noon, cosf(lon)), mul(cross(noon, pole), sinf(lon)));
  V out = add(mul(level, cosf(lat)), mul(pole, sinf(lat)));
  V ahead = norm(mad(pole, out, -dot(pole, out)));
  ice = globe_of(f, at, r, cross(out, ahead), ahead, out);
  globe_passed(&ice, W_TRITON, T_TRITON);
  neptune = globe_own(&ice, norm(sub(world_from(W_NEPTUNE), world_from(W_TRITON))));
  if (seen(f, at, r))
    globe_mesh(f, &ice, (Part){.mat = PINK_ICE});
  for (int i = 0; i < GEYSERS; i++)
    geyser(f, i);
}
