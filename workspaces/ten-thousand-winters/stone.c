// stone.c: the stone that stays, the snow on it, and the ring round it. What is on its face:
// marks.c.
#include "stone.h"
#include "city.h"
#include "folk.h"
#include "ice.h"
#include "sky.h"

// ---- its body ------------------------------------------------------------------------
// A block cut by planes, as ice and frost cut it; the ridges between them are worn. Each row: the
// way a plane faces and how far from the middle it lies. The middle is 1.02 m above the foot
static const float CUT[][4] = {
    {.03f, .10f, -1, 1.10f},       // the face with the marks
    {-1, .16f, -.10f, 1.50f},      // the tall left side
    {-.74f, .22f, -.66f, 1.50f},   // the bevel between them
    {.30f, 1, -.06f, 1.00f},       // the back that slopes down to the right
    {-.46f, 1, .05f, 1.30f},       // the top on the left
    {-.08f, .82f, -.62f, 1.27f},   // the brow
    {.92f, .62f, -.50f, 1.56f},    // the broken corner
    {1, .10f, .05f, 1.74f},        // the right end
    {.72f, -.05f, -.74f, 1.76f},   // the bevel below it
    {.1f, .1f, 1, 1.18f},          {.72f, .2f, .72f, 1.36f}, {-.7f, .3f, .7f, 1.38f},
        {.05f, .8f, .62f, 1.15f}, {0, -1, 0, 1.3f}};

static V boulder(float up, float turn) { // up -1..1, turn in turns; from the middle
  float a = turn * 6.28319f, c = sqrtf(fmaxf(0, 1 - up * up));
  V d = v3(c * cosf(a), up, c * sinf(a));
  float sum = 0;
  for (int i = 0; i < COUNT(CUT); i++) {
    float k = dot(norm(v3(CUT[i][0], CUT[i][1], CUT[i][2])), d) / CUT[i][3];
    if (k > 0)
      sum += powf(k * 1.4f, 44);
  }
  float r = 1.4f * powf(sum, -1 / 44.f);
  V p = mul(d, r);
  // low on the face runs a ledge, falling to the right: what was above it has split off
  if (d.z < 0) {
    float edge = -.66f - .12f * p.x + .10f * (noise(p.x * 2.1f + 9, 3.5f, 503) - .5f);
    r += .085f * smooth(edge + .05f, edge - .02f, p.y) * smooth(-.25f, -.75f, d.z);
  }
  r *= 1 + .030f * (noise(3.1f * d.x + 9, 3.1f * d.y + 2.3f * d.z + 9,
      501) - .5f) + .012f * (noise(12 * d.x + 20, 12 * d.y + 9 * d.z + 20, 502) - .5f);
  return mul(d, r);
}

enum { UP = 88, TURN = 176 };
static V body_p[UP + 1][TURN + 1], body_n[UP + 1][TURN + 1];
static float snow_deep[UP + 1][TURN + 1]; // how much lies here at T 0; below 0: none

static float level(int j) { return -cosf(3.14159f * clamp((float)j / UP, .004f, .996f)); }

static void shape_body(void) {
  for (int j = 0; j <= UP; j++)
    for (int i = 0; i <= TURN; i++) {
      float v = level(j), u = (float)(i % TURN) / TURN;
      body_p[j][i] = add(add(STONE_AT, v3(0, 1.02f, 0)), boulder(v, u));
      V a = sub(boulder(v, u + .002f), boulder(v, u - .002f));
      V b = sub(boulder(fminf(.9999f, v + .004f), u), boulder(fmaxf(-.9999f, v - .004f), u));
      V n = norm(cross(b, a));
      body_n[j][i] = dot(n, sub(body_p[j][i], add(STONE_AT, v3(0, 1, 0)))) < 0 ? mul(n, -1) : n;
    }
  for (int j = 0; j <= UP; j++)
    for (int i = 0; i <= TURN; i++) { // it lies where a wide piece of stone faces up
      float up = 0;
      for (int b = -3; b <= 3; b++)
        for (int a = -3; a <= 3; a++)
          up += body_n[j + b < 0 ? 0 : j + b > UP ? UP : j + b][(i + a + TURN) % TURN].y / 49;
      V p = body_p[j][i];
      up += .34f * (noise(p.x * 2.2f + 30, p.z * 2.2f + p.y + 960,
          504) - .5f) + .10f * (noise(p.x * 9 + 90, p.z * 9 + 4600, 505) - .5f);
      snow_deep[j][i] = clamp((up - .64f) * 3.4f, -1, 1);
    }
}

static void body(Frame *f) {
  const Part part = {.mat = STONE_BODY};
  for (int j = 0; j < UP; j++)
    for (int i = 0; i < TURN; i++) {
      V a = body_p[j][i], b = body_p[j][i + 1], c = body_p[j + 1][i + 1], d = body_p[j + 1][i];
      V na = body_n[j][i], nb = body_n[j][i + 1], nc = body_n[j + 1][i + 1], nd = body_n[j + 1][i];
      tri(f, a, b, c, na, nb, nc, a, b, c, part);
      tri(f, a, c, d, na, nc, nd, a, c, d, part);
    }
}

static void cap(Frame *f) { // the snow on it: the stone's own skin, lifted
  enum { LOW = UP / 3 };
  float much = now.snow;
  if (much < .03f || !seen(f, STONE_AT, 4))
    return;
  static V p[UP + 1][TURN + 1], n[UP + 1][TURN + 1];
  static float lies[UP + 1][TURN + 1];
  for (int j = LOW; j <= UP; j++)
    for (int i = 0; i <= TURN; i++) {
      float k = snow_deep[j][i % TURN] - 1.6f * (1 - much);
      lies[j][i] = k;
      p[j][i] = add(body_p[j][i], add(mul(body_n[j][i], k > 0 ? .02f + .05f * sqrtf(k) : -.02f),
          v3(0, k > 0 ? .10f * k : 0, 0)));
    }
  for (int j = LOW; j <= UP; j++)
    for (int i = 0; i <= TURN; i++) {
      int up = j < UP ? j + 1 : j, down = j > LOW ? j - 1 : j;
      V m = cross(sub(p[up][i], p[down][i]), sub(p[j][(i + 1) % TURN],
          p[j][(i + TURN - 1) % TURN]));
      n[j][i] = j > UP - 2 ? v3(0, 1, 0) : norm(dot(m, body_n[j][i]) < 0 ? mul(m, -1) : m);
    }
  const Part part = {.mat = STONE_SNOW};
  for (int j = LOW; j < UP; j++)
    for (int i = 0; i < TURN; i++) {
      if (lies[j][i] <= 0 && lies[j][i + 1] <= 0 && lies[j + 1][i] <= 0 && lies[j + 1][i + 1] <= 0)
        continue;
      V a = p[j][i], b = p[j][i + 1], c = p[j + 1][i + 1], d = p[j + 1][i];
      tri(f, a, b, c, n[j][i], n[j][i + 1], n[j + 1][i + 1], a, b, c, part);
      tri(f, a, c, d, n[j][i], n[j + 1][i + 1], n[j + 1][i], a, c, d, part);
    }
}

// ---- colours ---------------------------------------------------------------------------------
static float first_ray(void) { return now.T < 60 ? smooth(3.4f, 7, now.T) : 0; }

V stone_lamps(V p, V n, float jn, V c, V lit) {
  if (now.T < 88 || now.T > 103 || !city_lit(STONE_AT))
    return lit;
  float much = 0;
  for (int e = -1; e <= 1; e += 2) {
    V to = sub(add(STONE_AT, v3(4.3f * e, 4.6f, -2.4f)), p);
    float r = len(to);
    much += fmaxf(0, .85f * dot(n, to) / r + .15f) * 38 / (r * r + 4);
  }
  much = floorf(clamp(much, 0, 1.4f) * 5 + .5f + .7f * jn) / 5 * .62f * smooth(88, 88.3f, now.T);
  lit = add(lit, mulv(c, mul(v3(1, .84f, .52f), much)));
  return v3(fminf(lit.x, 1), fminf(lit.y, 1), fminf(lit.z, 1));
}

// 12.3 to 13.1: a red hand, .8 m high, on the side towards the fire. It runs a little while it is
// wet, and the rain of the ages takes it off again
#define HAND_SIDE v3(-.8645f, 0, -.5026f)
static V red_hand(V c, V p, V n, float jn, int *flat) {
  float T = now.T;
  if (T < 28.2f || T > 60 || dot(n, HAND_SIDE) < .62f)
    return c;
  // metres to the right as one stands before it, and up from its middle, in the hand's own size
  float x = (.5026f * p.x - .8645f * p.z) / 2.15f, y = (p.y - 1.44f) / 2.15f + .07f;
  float worn = noise(p.z * 6 + 60, p.y * 6 + 60, 528);
  if (worn < 1.1f * smooth(33, 60, T))
    return c;
  float d = hand_shape(x, y), press = smooth(28.2f, 28.8f, T), wet = smooth(33, 32, T);
  float run = .20f * smooth(28.8f, 31.5f, T);
  if (T > 28.8f)
    for (int i = 0; i < 3; i++) { // drops run down from the heel of the hand
      float at_ = -.055f + .05f * i, to = -.10f - run * (.4f + .6f * rnd(i, 1, 529));
      if (y < -.08f && y > to)
        d = fminf(d, fabsf(x - at_) - .007f);
      d = fminf(d, sqrtf((x - at_) * (x - at_) + (y - to) * (y - to)) - .011f);
    }
  if (d > .010f * jn - .10f * (1 - press))
    return c;
  *flat = 1;
  if (wet > 0 && hand_shape(x - .012f, y + .014f) > -.010f && hand_shape(x + .008f, y - .010f) < 0)
    return mix(v3(.86f, .10f, .09f), v3(1.1f, .42f, .34f), wet); // its wet edge shines
  return jn > .25f ? v3(1, .20f, .13f) : v3(.92f, .11f, .09f);
}

V stone_paint_snow(const Frame *f, Spot *s) {
  const V white = v3(.97f, .98f, 1);
  if (!ice_dawn(s))
    return coat(f, s, white);
  float light = ice_sky(s->n) + .1f * s->jn;
  V c = ice_snow_light(f, light > .74f ? 1 : light > .56f ? .78f : .45f);
  return sky_breath(s, mix(c, v3(1, .76f, .74f), s->n.x > .45f ? .5f * first_ray() : 0));
}

V stone_paint_body(const Frame *f, Spot *s) {
  float x = s->p.x - STONE_AT.x, y = s->p.y - STONE_AT.y, z = s->p.z - STONE_AT.z, T = now.T;
  int face = s->n.z < -.60f && z < -.5f, flat = 0;
  float light = .30f + .56f * (.80f * s->n.x + .52f * s->n.y - .02f * s->n.z) + .13f * s->jn;
  // old breaks: flat pieces, each a little otherwise to the light
  float u = x * 1.5f + y * .75f + .5f * noise(x * 2 + 30, y * 2 + 30, 524),
      v = y * 2.1f - x * .55f + .5f * noise(x * 2 + 70, y * 2 + 70, 525);
  light += .17f * (rnd(floori(u), floori(v), 526) - .45f) * (s->n.z < -.3f);
  float cloud = .12f * s->jn + noise(x * 1.1f + 5, y * 1.9f + z + 5, 510),
      fine = noise(x * 7 + 40, (y + z) * 7 + 40, 511);
  V c = cloud > .56f ? v3(.76f, .62f, .64f) : cloud > .30f ? v3(.68f, .55f, .61f)
      : v3(.58f, .47f, .57f);
  if (face && y < .36f - .12f * x) // the wall below the ledge is fresher stone
    c = mix(c, v3(.70f, .62f, .60f), .5f), light += .05f;
  if (fine > .84f && noise(x * 2 + 80, y * 2 + 80, 518) > .44f)
    c = v3(.86f, .74f, .50f); // lichen
  float crack = y - .98f + .9f * (x - 1.24f) + .16f * (noise(x * 5 + 30, 7.5f, 527) - .5f);
  if (face && x > 1.24f && x < 1.46f && fabsf(crack) < .004f + .05f * (1.46f - x))
    c = v3(.26f, .20f, .32f);
  // metres into the face
  float edge = fminf(fminf(x + 1.35f, 1.52f - x), fminf(y - .12f, 2.10f - .28f * (x + .4f) - y));
  // moss creeps in from the edges
  float green = T > 60 ? now.moss * (1 - smooth(114.9f, 116.3f, T)) : 0;
  if (green > 0 && !(face && edge > .02f + .13f * noise(x * 4 + 90, y * 4 + 90, 519)) &&
      fine * .5f + cloud * .5f + .3f * s->n.y + .2f * s->jn < .12f + .75f * green)
    c = fine > .5f ? v3(.50f, .64f, .28f) : v3(.36f, .54f, .26f);
  else if (face)
    c = stone_marks(c, x, y, s->jn, &flat);
  int red = 0;
  c = red_hand(c, v3(x, y, z), s->n, s->jn, &red);
  flat = red ? 1 : flat;
  if (ice_dawn(s)) {
    float step = light > .58f ? .86f : light > .40f ? .56f : light > .20f ? .34f : .14f;
    V out = ice_cold(f, c, flat ? fmaxf(step, .60f) : step);
    if (flat) // paint and brass keep their own colour in the blue light
      out = mix(out, mul(c, .80f), flat == 2 ? .60f : .70f);
    if (flat == 2) // a very little of the light of the words in the sky
      out = mix(out, sky_breath(s, out), .35f);
    return mix(out, v3(1, .62f, .58f), s->n.x > .55f && light > .4f ? .55f * first_ray() : 0);
  }
  float bare = s->n.y;
  s->n.y = face ? fminf(bare, .2f) : bare; // no snow or moss of coat() on the face
  if (T < 60 && !flat) // three tones of its own, also where all of it lies in the shade
    c = mulv(c, light > .52f ? v3(1.55f, 1.32f, 1.02f) : light > .33f ? v3(1.04f, 1, 1)
        : v3(.62f, .62f, .80f));
  V lit = coat(f, s, c);
  s->n.y = bare;
  if (red) // the red hand must be seen from the huts, in the shade too
    lit = mix(lit, mul(c, .88f), .55f);
  if (T < 60 || T > 103)
    return lit;
  // in the lamplight the stone is a cool grey, so that brass and paint stand out from it
  if (flat != 1)
    c = mix(c, flat ? v3(1, .80f, .36f) : mul(v3(.62f, .66f, .78f), .32f * c.x + .8f * c.y),
        flat ? .4f : .8f);
  lit = stone_lamps(s->p, s->n, s->jn, c, lit);
  return flat == 1 && city_lit(STONE_AT) ? mix(lit, c, .6f * smooth(88, 88.3f, T)) : lit;
}

// ---- the ring ----------------------------------------------------------------------------------
enum { STONES = 8 }; // one a beat, 12.1 to 13.4
V stone_paint_ring(const Frame *f, Spot *s) {
  float luck = rnd(s->id >> 4, 1, 520), old = noise(s->local.x * 1.6f + 20 + 7 * luck,
      s->local.y * 1.1f + s->local.z + 20, 522);
  V c = mix(v3(.62f, .58f, .60f), v3(.76f, .70f, .62f), luck);
  if (old > .62f)
    c = v3(.62f, .64f, .42f); // lichen
  else if (old < .33f)
    c = mul(c, .86f);
  if (s->local.y < .5f + .4f * s->jn)
    c = mix(c, v3(.46f, .58f, .28f), .6f); // green at its foot
  return coat(f, s, c);
}

// Fire, dancers and the red hand stand free from the way of 27.5 to 32, which comes from the
// south-west: no stone there, two at the edges of the picture
static V ring_foot(int i, float *way) {
  static const float turn[STONES] = {196, 302, 324, 347, 12, 101, 120, 147}; // degrees from north
  float a = (turn[i] + 5 * (rnd(i, 1, 521) - .5f)) * .01745329f,
      r = 15 + .9f * (rnd(i, 2, 521) - .5f);
  *way = a;
  float x = STONE_AT.x + r * sinf(a), z = STONE_AT.z + r * cosf(a);
  return v3(x, ground_at(x, z), z);
}

static void standing(Frame *f, int i) {
  enum { S = 7, R = 5 };
  float a, start = at(12, 1 + i), s = now.T - start,
      k = rise(start, .35f) * (1 - ease(65 + .15f * i, 66.6f + .15f * i));
  V foot = ring_foot(i, &a);
  if (k <= 0 || !seen(f, foot, 8))
    return;
  float h = (3.1f + 1.1f * rnd(i, 3, 521)) * (i < 2 ? .86f : 1), w = .62f + .40f * rnd(i, 4, 521),
      d = .30f + .18f * rnd(i, 5, 521);
  // rocks to and fro and settles
  float lean = .16f * (rnd(i, 6, 521) - .5f) + .20f * expf(-4.5f * s) * cosf(13 * s);
  // two of them lie in the later fields
  lean += 1.42f * (i == 2 ? ease(38.7f, 39.4f) : i == 5 ? ease(42.6f, 43.3f) : 0);
  V out = v3(sinf(a), 0, cosf(a)), side = v3(cosf(a), 0, -sinf(a));
  float twist = .5f * (rnd(i, 7, 521) - .5f);
  V X = add(mul(side, cosf(twist)), mul(out, sinf(twist))), Z0 = cross(X, v3(0, 1, 0));
  V Y = add(mul(v3(0, 1, 0), cosf(lean)), mul(Z0, sinf(lean))), Z = cross(X, Y);
  V p[R + 1][S], l[R + 1][S];
  foot.y -= .45f - .25f * fabsf(sinf(lean)) + h * 1.02f * (1 - k);
  float slant = .9f * (rnd(i, 8, 521) - .5f), bent = .3f * (rnd(i, 9, 521) - .5f);
  for (int r = 0; r <= R; r++)
    for (int q = 0; q < S; q++) {
      float v = (float)r / R, t = (q + .5f + .5f * (rnd(i, 20 + q, 521) - .5f)) * 6.28319f / S;
      float c = cosf(t), sn = sinf(t), sq = 1 / powf(c * c * c * c + sn * sn * sn * sn, .25f);
      float size = (1 + .10f * sinf(v * 5 + i)) * lerp(1, .60f + .25f * rnd(i, 10, 521),
          smooth(.45f, 1, v)) * (1 + .36f * (rnd(i * 8 + r, q, 523) - .5f));
      V o = v3(c * sq * size * w + bent * v * v, 0, sn * sq * size * d);
      o.y = v * (h + .45f) + v * v * slant * o.x;
      l[r][q] = o;
      p[r][q] = add(foot, add(mul(X, o.x), add(mul(Y, o.y), mul(Z, o.z))));
    }
  for (int r = 0; r <= R; r++)
    for (int q = 0; q < S; q++)
      for (int half = 0; half < 2; half++) {
        V A, B, C, LA, LB, LC, n;
        int e = (q + 1) % S;
        if (r == R) { // the top
          if (half || q < 1 || q + 1 >= S)
            continue;
          A = p[R][0], B = p[R][q], C = p[R][q + 1], LA = l[R][0], LB = l[R][q], LC = l[R][q + 1];
          n = norm(cross(sub(p[R][2], p[R][0]), sub(p[R][4], p[R][0])));
          n = dot(n, Y) < 0 ? mul(n, -1) : n;
        } else {
          A = p[r][q], LA = l[r][q];
          B = half ? p[r + 1][e] : p[r][e], LB = half ? l[r + 1][e] : l[r][e];
          C = half ? p[r + 1][q] : p[r + 1][e], LC = half ? l[r + 1][q] : l[r + 1][e];
          n = norm(cross(sub(B, A), sub(C, A)));
          if (dot(n, sub(A, mad(foot, Y, dot(sub(A, foot), Y)))) < 0)
            n = mul(n, -1);
        }
        tri(f, A, B, C, n, n, n, LA, LB, LC, (Part){STONE_RING, GRAIN_Y,
            i * 16 + ((r * 3 + q) & 15), 0});
      }
  folk_clods(f, ring_foot(i, &a), s, i); // earth thrown up as it breaks through
}

// ---- gravel and grass at its foot, when the snow has gone ---------------------------------------
V stone_paint_foot(const Frame *f, Spot *s) {
  if (s->id >= 64)
    return coat(f, s, s->id & 1 ? v3(.50f, .68f, .26f) : v3(.34f, .54f, .24f));
  float wet = smooth(13.5f, 12, now.T);
  V c = s->id & 1 ? v3(.66f, .56f, .52f) : v3(.52f, .48f, .54f);
  return coat(f, s, s->n.y > .75f && s->jn > .1f ? mix(c, v3(1, .90f, .74f), .6f * wet) : c);
}
static void around_foot(Frame *f) {
  float T = now.T;
  if (T < 10.6f || (T > 84 && T < 110) || T > 116 || !seen(f, STONE_AT, 5))
    return;
  float under = smooth(114.9f, 115.8f, T); // the last snow closes over it
  for (int i = 0; i < 90; i++) {
    float a = 6.28319f * rnd(i, 1, 542), far = rnd(i, 2, 542), big = rnd(i, 3, 542);
    float k = 1.0f + .75f * far * far, x = STONE_AT.x + 1.50f * k * cosf(a),
        z = STONE_AT.z + 1.15f * k * sinf(a), r = .05f + .16f * big * big;
    V p = v3(x, ground_at(x, z) + .3f * r - .5f * under, z);
    lump(f, p, r, .7f, .4f, i, a, v3(0, 1, 0), 6, 4, (Part){STONE_FOOT, 0, i & 63, 0});
  }
  float grown = smooth(11.9f, 13.2f, T) * (1 - under);
  if (grown > 0)
    for (int i = 0; i < 260; i++) { // blades in tufts, close to the stone
      int tuft = i / 10;
      float a = 6.28319f * rnd(tuft, 1, 543), k = 1.03f + .5f * rnd(tuft, 2, 543) * rnd(tuft, 3,
          543);
      float x = STONE_AT.x + 1.50f * k * cosf(a) + .22f * (rnd(i, 4, 543) - .5f),
          z = STONE_AT.z + 1.15f * k * sinf(a) + .22f * (rnd(i, 5, 543) - .5f);
      float high = grown * (.16f + .30f * rnd(i, 6, 543)), bend = high * (rnd(i, 7, 543) - .5f) +
          .03f * sinf(now.wind * 2 + tuft);
      V o = v3(x, ground_at(x, z) - .02f, z), tip = add(o, v3(bend, high, .4f * bend)),
        n = v3(0, .6f, -.8f);
      tri(f, add(o, v3(-.018f, 0, 0)), add(o, v3(.018f, 0, 0)), tip, n, n, n, o, o, tip,
          (Part){STONE_FOOT, GRAIN_Y, 64 + (i & 1), 0});
    }
}

void stone_scenery(Frame *f) {
  shape_body();
  body(f);
}
void stone_world(Frame *f) {
  cap(f);
  around_foot(f);
  stone_sprayer(f);
  if (now.T > at(12, 1) && now.T < 69)
    for (int i = 0; i < STONES; i++)
      standing(f, i);
}
