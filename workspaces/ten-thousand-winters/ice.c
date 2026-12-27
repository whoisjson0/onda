// ice.c: the glacier that fills the valley and the crowd of slabs it ends in.
// Every slab stands in one place for good. When the front of the ice passes it, it breaks down;
// when the ice comes back, it shoots up. So nothing slides, and T 120 is T 0.
#include "ice.h"
#include "sky.h"
#include "fluid.h"

#define FRONT ICE_REST  // where the ice ends while it rests; now.ice_front then
#define TOWER_X 156.f
#define FALLS_2 (at(4, 4)) // 4.4: a piece breaks out of the middle

// ---- light before the sun --------------------------------------------------------------
int ice_dawn(const Spot *s) {
  return now.T < 11.5f + .8f * s->jn || now.T > 115.2f + 1.2f * s->jn;
}

float ice_sky(V n) { return clamp(.42f + .58f * (.74f * n.x + .46f * n.y - .49f * n.z), 0, 1); }

V ice_cold(const Frame *f, V c, float light) {
  const V open = v3(.82f, .91f, 1.08f); // what looks into the open sky; f->lit[0] is for the sun
  V tint = light > .5f ? mix(f->lit[1], open, light * 2 - 1) : mix(f->lit[2], f->lit[1], light * 2);
  c = mulv(c, tint);
  return v3(clamp(c.x, 0, 1), clamp(c.y, 0, 1), clamp(c.z, 0, 1));
}

V ice_snow_light(const Frame *f, float light) {
  float day = clamp(f->lit[1].z / .95f, .35f, 1.02f), warm = now.T < 60 ? smooth(5, 9.5f, now.T)
      : 0;
  V c = light > .82f ? v3(.93f, .90f, 1) : light > .60f ? v3(.77f, .75f, .985f) : light > .40f
      ? v3(.62f, .60f, .94f) : v3(.44f, .42f, .82f);
  return mul(mix(c, mulv(c, v3(1.14f, 1.02f, .96f)), warm), day);
}

// ---- its shape ---------------------------------------------------------------------------
// q: metres north, counted along the bow of the front, so that a line q = const lies as the front
// does.
// At the right a lobe comes near and hangs over us; to the left the crest falls and the front
// draws back
static float lobe(float x) { return smooth(-190, 110, x); }

float ice_bow(float x) { // z of the resting front, less FRONT
  float z = lerp(-66, -192, lobe(x)) + 60 * smooth(200, 460, x) + 70 * smooth(-230, -480, x);
  return z - FRONT + 26 * (noise(x / 62 + 9, 3.3f, 401) - .5f);
}

static float bed(float x, float z) { return ground_at(x * .25f, fmaxf(z, 300)); }
static float thick(float x, float z) { // the height the slabs reach
  float crest = lerp(54, 117, smooth(-215, 165, x)) + 8 * smooth(-230, -420, x);
  float over = z > -105 && z < 110 ? ground_at(x, z) + 7 : 0; // it lies over the rock
  return fmaxf(over, bed(x, z) + lerp(crest, 172,
      smooth(250, 1900, z)) + 9 * (noise(x / 50 + 20, z / 90 + 20, 403) - .5f));
}

// The one deep crevasse, and at its foot the gate where the meltwater comes from
#define GATE_X 118.f
static float gate_wide(float x, float y) { // metres inside its walls; less than 0: outside
  float half = 3.2f + .085f * y + 1.5f * sinf(y * .16f),
      arch = 13 * sqrtf(fmaxf(0, 1 - y * y / (30 * 30.f)));
  return fmaxf(half, arch) - fabsf(x - GATE_X - .06f * y);
}

// The front goes in strides, one a beat, each a little less than half a second: {T, where it
// still stands then}
static const float NORTH[][2] = {{10, FRONT}, {10.625f, -30}, {11.25f, 130}, {11.875f, 430},
    {12.5f, 1000}, {13.125f, 2200}, {13.75f, 5000}};
// It comes back without a pause: from behind the pass between the peaks at 112.4, at the rock at
// 116.6
#define PASS 5700.f
static const float SOUTH[][2] = {{112.4f, PASS}, {114, 3614.3f}, {114.2f, 3300}, {115, 2050},
    {115.7f, 1050}, {116.2f, 520}, {116.6f, 190}, {117.1f, 70}, {117.6f, -30}, {118.1f, FRONT}};
#define STRIDE .46f

// The ice has a clock of its own: where T brakes and lingers, it runs out softly by itself and
// stands still until T has come as far. Else every small step of it would show while T creeps
#define HALTS 116.1f // as T brakes in film.c
#define STANDS 117.016f // T at 129.3 of the clock
static float ice_time(void) {
  if (now.T <= HALTS || now.T >= STANDS)
    return now.T;
  float x = now.run + SHOWN_SECONDS - HALTS, all = 2 * (STANDS - HALTS);
  return x < all ? HALTS + x - x * x / (2 * all) : STANDS;
}

static float front_at(float T) {
  if (T < 60) {
    int i = 0;
    while (i < COUNT(NORTH) - 1 && T >= NORTH[i + 1][0])
      i++;
    return i >= COUNT(NORTH) - 1 ? 9000 : lerp(NORTH[i][1], NORTH[i + 1][1],
        clamp((T - NORTH[i][0]) / STRIDE, 0, 1));
  }
  int i = 0;
  while (i < COUNT(SOUTH) - 1 && T >= SOUTH[i + 1][0])
    i++;
  if (T < SOUTH[0][0])
    return 9000;
  return i >= COUNT(SOUTH) - 1 ? FRONT : lerp(SOUTH[i][1], SOUTH[i + 1][1],
      (T - SOUTH[i][0]) / (SOUTH[i + 1][0] - SOUTH[i][0]));
}
static float front_now(void) { return front_at(ice_time()); }
// for the others: T is that of now
float ice_front(float T) { return T < 60 ? front_at(T) : front_now(); }
static float leaves_at(float q) { // T when the front passes on its way north
  int i = 0;
  while (i < COUNT(NORTH) - 2 && q > NORTH[i + 1][1])
    i++;
  return NORTH[i][0] + STRIDE * clamp((q - NORTH[i][1]) / (NORTH[i + 1][1] - NORTH[i][1]), 0, 1);
}
static float comes_at(float q) {
  int i = 0;
  while (i < COUNT(SOUTH) - 2 && q < SOUTH[i + 1][1])
    i++;
  return lerp(SOUTH[i][0], SOUTH[i + 1][0],
      clamp((q - SOUTH[i][1]) / (SOUTH[i + 1][1] - SOUTH[i][1]), 0, 1));
}
// the whole of it is lower by so many metres: it sinks with every stride, and comes back low
static float lowered(void) {
  float T = ice_time(), y = 0;
  if (T > 60)
    return 38 * smooth(118.1f, 116.4f, T);
  for (int i = 0; i < 5; i++)
    y += 9 * smooth(0, STRIDE, T - NORTH[i][0]);
  return y;
}

// and far up the valley by more, or a white hill would stand behind the rock
static float sunk(float z, float low) { return low * (1 + 1.5f * smooth(300, 1700, z)); }

// While it comes back its front stands so high that one always sees its crest over rock and castle;
// behind the front it falls off again. So many metres come on top of thick()
static float crest_over(float x, float z) {
  float high = .245f * (z + 440),
      rough = noise(x / 85 + 40, z / 900 + 40, 408);
  // highest where it comes over the pass, torn along the crest, falling to both valley sides
  float line = 14 + high * (.86f + .30f * rough) * (1 - .42f * smooth(90, 420, fabsf(x + 40)));
  return fmaxf(0, line - thick(x, z));
}
static float swell(float x, float z) {
  if (now.T < 60)
    return 0;
  return crest_over(x, z) * smooth(118, 116.3f, ice_time()) *
      smooth(900, 150, z - ice_bow(x) - front_now());
}

// 1 on the slope below the pass, where one sees the ice from its first top to its foot
static float on_slope(float q) { return now.T < 60 ? 0 : smooth(2800, 3200, q); }
// the ice behind this line is there only while it comes over the pass
#define OLD_END 4300
static int over_the_pass(void) { return now.T > 60 && now.T < 116; }

// ---- the slabs -----------------------------------------------------------------------------
enum { SIDES = 7, RINGS = 7, MOST = 5200, HOUSE = 3 };
typedef struct {
  float x, z, q, high; // foot, its line, height of its top above the foot
  float foot, wide, deep, luck;
  int id, row, sides, rings, block;
  // for one that stands on the castle's rock near its edge: the way out over the edge, how far
  // below its foot the valley lies (0: not at an edge), and how far out the face of the rock is,
  // from its foot down to there in eight steps
  float ox, oz, drop, face[9];
} Slab;
static Slab slabs[MOST];
static int n_slabs, first_far; // the row with which the ice behind OLD_END begins

static float step_at(float q) { return 19 + .021f * (q - FRONT); }

static void at_the_edge(Slab *s) {
  float x = s->x / (130 * 130.f), z = s->z / (106 * 106.f), l = sqrtf(x * x + z * z) + 1e-9f;
  float top = s->foot + 3, least = top, far = 0;
  s->ox = x / l, s->oz = z / l;
  for (float out = 0; out <= 96; out += 2) {
    float y = ground_at(s->x + s->ox * out, s->z + s->oz * out);
    if (y < least - .5f)
      least = y, far = out;
  }
  if (top - least < 12)
    return;
  s->drop = top - least;
  for (float out = 0; out <= far; out += 2) // not along the low apron of the rock
    if (ground_at(s->x + s->ox * out, s->z + s->oz * out) < least + .2f * s->drop)
      far = out;
  for (int i = 0; i < 9; i++) { // the outermost place at which the rock is still so high
    s->face[i] = i ? s->face[i - 1] : 0;
    for (float out = 0; out <= far; out += 2)
      if (ground_at(s->x + s->ox * out, s->z + s->oz * out) > top - s->drop * i / 8.f)
        s->face[i] = fmaxf(s->face[i], out);
  }
  s->face[8] = far;
}
static float face_at(const Slab *s, float down) { // metres out, so far below its foot
  float u = clamp(down / s->drop * 8, 0, 7.999f);
  int i = (int)u;
  return lerp(s->face[i], s->face[i + 1], u - i);
}

static void set_slabs(void) {
  const float tx = TOWER_X; // the tower that falls first
  // three columns, close together: the great mass, one on the side it falls to, one before it
  static const float column[HOUSE][5] = {
      // x, z, high, wide, deep
      {5, 0, 112, 15.5f, 13}, {-15, -4, 84, 9.5f, 10}, {-3, -15, 58, 9, 7}};
  for (int i = 0; i < HOUSE; i++) {
    float x = tx + column[i][0], z = FRONT + ice_bow(tx) - 13 + column[i][1];
    slabs[n_slabs++] = (Slab){.id = 77 + 5 * i, .row = i, .x = x, .q = FRONT, .z = z,
        .foot = ground_at(x, z) - 3, .high = column[i][2], .wide = column[i][3],
        .deep = column[i][4], .luck = .5f, .sides = SIDES - (i > 0), .rings = i ? 4 : 5,
            .block = 1};
  }
  float q = FRONT;
  for (int row = 0; q < PASS && n_slabs < MOST; row++) {
    float each = step_at(q);
    if (q < OLD_END)
      first_far = row + 1;
    int half = (int)(800 / each) + 1;
    for (int i = -half; i <= half && n_slabs < MOST; i++) {
      Slab s = {.id = row * 256 + i + 128, .row = row};
      float r1 = rnd(s.id, 1, 410), r2 = rnd(s.id, 2, 410), r3 = rnd(s.id, 3, 410),
          r4 = rnd(s.id, 4, 410);
      s.x = (i + (row & 1) * .5f + .55f * (r1 - .5f)) * each;
      s.q = q + .5f * each * (r2 - .5f);
      s.z = s.q + ice_bow(s.x);
      float ground = ground_at(s.x, s.z), top = thick(s.x, s.z);
      s.luck = r4;
      s.foot = ground - 3;
      s.high = (top - s.foot) * (1 + .20f * (r3 - .45f));
      if (r4 > .86f)
        s.high *= 1.10f; // a tooth
      if (row == 0) // the outermost have broken off at many heights
        s.high *= lerp(.40f, .62f, lobe(s.x)) + .42f * rnd(s.id, 5, 410);
      if (row == 1)
        s.high *= .80f + .20f * rnd(s.id, 5, 410);
      if (s.high < 9 || (fabsf(s.x) > 330 && ground > top - 8))
        continue;
      s.wide = each * (.48f + .42f * rnd(s.id, 6, 410) * rnd(s.id, 9, 410));
      s.deep = each * (.60f + .30f * rnd(s.id, 7, 410));
      s.sides = q > 700 ? 5 : SIDES;
      s.rings = q > 700 ? 3 : s.x > 40 ? RINGS : 5;
      s.block = row <= 2 && s.x > 0 && s.x < 78 ? 2 : 0;
      if (row == 0 && fabsf(s.x - tx) < 24)
        continue;
      if (q < 40)
        s.wide *= lerp(.95f, 1.25f, lobe(s.x));
      if (row <= 2 && gate_wide(s.x, 60) > -s.wide * .45f)
        continue; // the crevasse
      if (s.x * s.x / (150 * 150.f) + s.z * s.z / (126 * 126.f) < 1 && s.z < 60)
        at_the_edge(&s);
      slabs[n_slabs++] = s;
    }
    q += each * .92f;
  }
}

// One slab: rings of corners, narrower towards the top, every corner a little off, so that the
// faces between them lie like broken flakes. pose: how far it has gone down (0..1), or how a
// falling piece hangs
typedef struct {
  float sink, tip; // metres down; radians outward
  float dx, dz;    // the way it tips
  float apart;     // seconds since it broke in pieces; 0: whole
  float melt;      // 0..1
  float back;      // so far behind the edge over which it goes its middle stands
  float aside;     // metres to our side of the way it tips
  int pieces;      // into which it breaks
  int free;        // out of the wall
  int slides;      // down the face of the rock, its foot in the valley
} Pose;

static void put_slab(Frame *f, const Slab *s, Pose pose) {
  V p[RINGS + 1][SIDES], l[RINGS + 1][SIDES];
  int id = s->id, S = s->sides, R = s->rings;
  const int house = s->block == 1; // straight, hewn; the others bend outwards
  float leanx = house ? 0 : s->wide * .8f * (rnd(id, 10, 411) - .5f),
      leanz = house ? 0 : -s->deep * (.10f + .45f * rnd(id, 11, 411)) - (s->q < 60
      ? .19f * s->high * smooth(20, 130, s->x) : 0);
  float slant = s->wide * 1.5f * (rnd(id, 12, 411) - .5f),
      slantz = s->deep * .9f * rnd(id, 13, 411);
  float sharp = house ? .62f : .12f + .60f * rnd(id, 14, 411), rough = house ? .30f : .20f;
  for (int k = 0; k <= R; k++) {
    float v = k == R ? 1 : (k + .55f * (rnd(id, 20 + k, 411) - .5f) * (k > 0)) / R;
    float size = lerp(1.06f, house ? .90f : .80f, v) * (1 - (1 - sharp) * smooth(.72f, 1.02f, v));
    for (int i = 0; i < S; i++) {
      float a = (i + .5f + .55f * (rnd(id, 40 + i, 411) - .5f)) * 6.28319f / S;
      float r = size * (1 + .26f * (rnd(id * 8, i, 414) - .5f) + rough * (rnd(id * 8 + k,
          i, 412) - .5f));
      float ca = cosf(a), sa = sinf(a);
      // squarer than an egg: broad fronts
      float sq = 1 / powf(ca * ca * ca * ca + sa * sa * sa * sa, .25f);
      V o = v3(ca * sq * r * s->wide, 0, sa * sq * r * s->deep);
      float y = v * s->high + v * v * (slant * o.x / s->wide + slantz * o.z / s->deep) * .5f;
      l[k][i] = v3(o.x + leanx * v * v, y, o.z + leanz * v * v);
    }
  }
  int mat = house ? ICE_TOWER : pose.free ? ICE_FALL : ICE_WALL;
  V in_house = v3(house ? s->x - TOWER_X : 0, 0, 0); // for the crack that runs over all of it
  V foot = v3(s->x, s->foot, s->z);
  int pieces = pose.apart <= 0 ? 1 : pose.pieces;
  float shrinks = smooth(.45f, 1, pose.melt);
  for (int piece = 0; piece < pieces; piece++) {
    int from = piece * R / pieces, to = (piece + 1) * R / pieces;
    float half = pieces > 1 ? s->high * (from + to) / (2.f * R) : 0, tip = pose.tip;
    // the blow throws the pieces a little apart and turns them, then they lie
    float jolt = pieces > 1 ? smooth(0, .30f, pose.apart) : 0;
    float yaw = jolt * .55f * (rnd(id, 60 + piece, 411) - .5f), hop = pieces > 1
        ? 5 * expf(-5 * pose.apart) * fabsf(sinf(11 * pose.apart)) * (piece + 1) / pieces : 0;
    V d = v3(pose.dx * cosf(yaw) - pose.dz * sinf(yaw), 0, pose.dx * sinf(yaw) +
        pose.dz * cosf(yaw)), way = v3(pose.dx, 0, pose.dz);
    V low = mad(foot, way, half * sinf(tip) + jolt * (7 * piece + 4 * rnd(id, 65 + piece, 411)));
    // it turns over its lower edge, not over its middle
    float edge = pose.back > 0 ? pose.back : .72f * s->deep * pose.free;
    low.y += half * cosf(tip) - pose.sink + edge * sinf(tip) + hop;
    low = mad(mad(low, way, pose.back * (1 - cosf(tip))), v3(pose.dz, 0, -pose.dx), -pose.aside);
    tip += jolt * .16f * (rnd(id, 70 + piece, 411) - .5f);
    float c = cosf(tip), sn = sinf(tip), floor_ = pose.free ? ground_at(low.x, low.z) : 0;
    for (int k = from; k <= to; k++)
      for (int i = 0; i < S; i++) {
        V o = l[k][i];
        o.y -= half;
        float out = o.x * d.x + o.z * d.z, side = o.z * d.x - o.x * d.z, far = out * c + o.y * sn;
        V q = add(low, v3(far * d.x - side * d.z, o.y * c - out * sn, far * d.z + side * d.x));
        if (pose.melt > 0) { // what lies there sinks together to low floes
          q.y = floor_ + (q.y - floor_) * (1 - .88f * smooth(0, .75f, pose.melt)) - 2 * shrinks;
          q.x = lerp(q.x, low.x, .85f * shrinks), q.z = lerp(q.z, low.z, .85f * shrinks);
        }
        if (pose.slides) {
          q.y -= k ? 0 : s->drop;
          // each ring as one; the block pushes out over the edge while it sinks
          float down = pose.sink - (k ? s->high * k / R : -s->drop);
          float goes = smooth(0, .6f * s->high, pose.sink);
          float out = (lerp(face_at(s, down), s->face[8], .8f * goes) + .5f * s->deep) *
              fmaxf(smooth(0, 10, down), goes);
          q.x += s->ox * out, q.z += s->oz * out;
        }
        p[k][i] = q;
      }
    for (int k = from; k < to; k++)
      for (int i = 0; i < S; i++) {
        int j = (i + 1) % S, turn = rnd(id * 8 + k, i, 413) > .5f;
        int ka[2] = {k, k}, ia[2] = {i, turn ? j : i}, kb[2] = {k, turn ? k + 1 : k},
            ib[2] = {j, j}, kc[2] = {k + 1, k + 1}, ic[2] = {turn ? i : j, i};
        if (!turn)
          ka[1] = k, ia[1] = i, kb[1] = k + 1, ib[1] = j;
        for (int h = 0; h < 2; h++) {
          V A = p[ka[h]][ia[h]], B = p[kb[h]][ib[h]], C = p[kc[h]][ic[h]],
              n = cross(sub(B, A), sub(C, A));
          // on the slab itself: which side is out
          V a = l[ka[h]][ia[h]], g = cross(sub(l[kb[h]][ib[h]], a), sub(l[kc[h]][ic[h]], a));
          if (dot(n, n) < 1e-6f)
            continue;
          n = norm(n);
          if (g.x * (a.x - leanx * .3f) + g.z * (a.z - leanz * .3f) < 0)
            n = mul(n, -1);
          tri(f, A, B, C, n, n, n, add(l[ka[h]][ia[h]], in_house),
              add(l[kb[h]][ib[h]], in_house), add(l[kc[h]][ic[h]], in_house),
                  (Part){mat, GRAIN_Y, (id * 16 + k * 3 + i) & 65535, 0});
        }
      }
    for (int end = 0; end < 2; end++) { // closed on top, and where pieces have parted
      int k = end ? to : from;
      if (!end && (pieces == 1 || !piece))
        continue;
      V n = norm(cross(sub(p[k][2], p[k][0]), sub(p[k][4], p[k][0])));
      n = n.y < 0 ? mul(n, -1) : n;
      for (int i = 1; i + 1 < S; i++)
        tri(f, p[k][0], p[k][i], p[k][i + 1], n, n, n, add(l[k][0], in_house),
            add(l[k][i], in_house), add(l[k][i + 1], in_house),
                (Part){mat, GRAIN_X, (id * 16 + 15) & 65535, 0});
    }
  }
}

static float settle(float x) { // the slabs beside a crack drop a little with it: 4.2, 4.3, 4.4
  static const float where[3] = {-120, 210, 46};
  float y = 0;
  for (int i = 0; i < 3; i++) {
    float u = clamp((now.T - at(4, 2 + i)) / .16f, 0, 1);
    y += 2.6f * u * (2 - u) * (1 - smooth(20, 64, fabsf(x - where[i])));
  }
  return now.T < 60 ? y : 0;
}

// A piece out of the wall goes over whole, slowly, then faster and faster, lies flat after `flat`
// seconds and breaks then
static Pose topples(float t, float hangs, float flat) {
  Pose p = {.dz = -1, .free = 1, .pieces = 3};
  const float lean = .062f, most = 1.5708f;
  float k = 3.93f / (flat - hangs); // cosh(3.93) * lean = a right angle
  p.tip = lean * smooth(0, .6f * hangs, t);
  if (t > hangs)
    p.tip = fminf(most, lean * coshf(k * (t - hangs)));
  p.apart = fmaxf(0, t - flat);
  return p;
}

// The house of ice leans as one, across the picture, over its lower edge. At PARTS it breaks along
// its crack: each column goes on for itself, and the great mass is the last to land
#define PARTS 7.4f
#define TO_X -.9284767f // the way it falls: a unit vector, or it would stand larger than it is
#define TO_Z -.3713907f
static Pose house_falls(const Slab *s) {
  static const float lands[HOUSE] = {ICE_LANDS, 7.80f, 7.96f}, aside[HOUSE] = {0, 9, 26};
  static const int breaks[HOUSE] = {4, 3, 2};
  const float k = 1.4f, most = 1.5708f, scale = most / (coshf(k * (ICE_LANDS - ICE_LEANS)) - 1);
  float t = now.T - ICE_LEANS, whole = PARTS - ICE_LEANS, down = lands[s->row];
  float own = .72f * s->deep, stands = 17 - TO_X * (s->x - TOWER_X) - TO_Z * (s->z - slabs[0].z);
  Pose p = {.dx = TO_X, .dz = TO_Z, .free = 1, .pieces = breaks[s->row]};
  if (t > 0)
    p.tip = scale * (coshf(k * fminf(t, whole)) - 1);
  float u = clamp((now.T - PARTS) / (down - PARTS), 0, 1);
  if (u > 0) {
    float turns = scale * k * sinhf(k * whole) * (down - PARTS);
    p.tip += turns * u + (most - p.tip - turns) * u * u;
  }
  p.back = lerp(stands, own, u * u); // what lay on the others comes down to the ground
  p.aside = aside[s->row] * u * (2 - u);
  p.apart = fmaxf(0, now.T - down);
  return p;
}

static void put_slabs(Frame *f) {
  float T = ice_time(), front = front_now(), reach = front + 5.2f * step_at(front), low = lowered();
  for (int i = 0; i < n_slabs; i++) {
    const Slab *s = &slabs[i];
    if (s->q > reach + 40 && T < 9)
      break;
    if (s->q > reach || (s->row >= first_far && !over_the_pass()))
      continue;
    // on the slope: no lone tips beside the wall, and every foot deep in the ground
    float slope = s->block ? 0 : on_slope(s->q), deeper = 90 * slope;
    if (slope >= 1 && s->high + crest_over(s->x, s->z) < 150)
      continue;
    Pose pose = {.dz = -1};
    if (T < 60) {
      float starts = leaves_at(s->q) + .22f * s->luck;
      float lets_go = FALLS_2 + .10f * s->row + .16f * s->luck;
      pose.sink = settle(s->x) * (s->row < 4);
      if (s->block == 1 || (s->block && T > lets_go)) {
        pose = s->block == 1 ? house_falls(s) : topples(T - lets_go, .12f, .95f);
        pose.melt = smooth(10.4f, 12.1f + .3f * s->luck, T);
        if (pose.melt >= 1)
          continue;
      } else if (T > starts) {
        float u = (T - starts) / .6f;
        if (u >= 1)
          continue;
        pose.slides = s->drop > 0;
        pose.sink += (s->high + s->drop + 6) * u * u;
        pose.tip = pose.slides ? 0 : .55f * u * u * (.4f + s->luck);
      }
    } else {
      if (s->block == 1)
        pose.dx = TO_X, pose.dz = TO_Z; // so that T 120 is T 0 to the last bit
      float u = (T - comes_at(s->q) + .20f * s->luck * (1 - .7f * slope)) / .42f,
          b = clamp(u, 0, 1) - 1;
      if (u <= 0)
        continue;
      pose.slides = s->drop > 0 && T < 118.75f; // by then the wall before it hides its foot
      float all = s->high + deeper + slope * swell(s->x, s->z);
      pose.sink = (all + (pose.slides ? s->drop : 0) + 3) * -(2.f * b * b * b + 1.f * b * b);
      // behind the edge the snow closes over them, or their heads would stand there singly
      pose.sink += slope * 170 * smooth(130, 400, s->q - front);
    }
    if (!pose.free)
      pose.sink += sunk(s->z, low);
    if (seen(f, v3(s->x, s->foot + s->high * .5f, s->z),
        s->high * .6f + s->wide + (pose.free ? s->high : 0)))
      {
        Slab now_ = *s;
        now_.high += swell(s->x, s->z) + deeper, now_.foot -= deeper;
        put_slab(f, &now_, pose);
      }
  }
}

// ---- cracks: lines on the wall, painted ---------------------------------------------------------
static const float WAY[3][7][2] = { // x, y
    {{-206, 58}, {-178, 44}, {-160, 47}, {-128, 29}, {-108, 33}, {-78, 14}, {-60, 5}},
    {{252, 112}, {232, 84}, {214, 88}, {186, 55}, {170, 60}, {146, 26}, {136, 6}},
    {{-8, 92}, {4, 70}, {-4, 54}, {14, 36}, {8, 24}, {46, 12}, {86, 17}}};

// metres to the nearest one, as far as they have run; less than 0: inside
static float to_crack(float x, float y) {
  float least = 99;
  for (int c = 0; c < 3; c++) {
    float run = (now.T - at(4, 2 + c)) / .34f * 6;
    for (int i = 0; i < 6; i++) {
      float part = clamp(run - i, 0, 1);
      if (part <= 0)
        break;
      float ax = WAY[c][i][0], ay = WAY[c][i][1], ex = WAY[c][i + 1][0] - ax,
          ey = WAY[c][i + 1][1] - ay;
      float u = clamp(((x - ax) * ex + (y - ay) * ey) / (ex * ex + ey * ey), 0, part),
          dx = x - ax - u * ex, dy = y - ay - u * ey;
      least = fminf(least, sqrtf(dx * dx + dy * dy) - 2.7f + .28f * (i + u));
    }
  }
  return least;
}

// ---- colours ------------------------------------------------------------------------------------
// The crack in the house of ice: jagged, with branches, from the top to the foot in half a second.
// x, y in the house while it stood; how far from it, less than 0 inside
static float house_crack(float x, float y) {
  static const float way[12][5] = { // from x, y to x, y; wide
      {3, 113, -3, 99, .85f}, {-3, 99, 5, 88, .85f}, {5, 88, -5, 71, .80f}, {-5, 71, 0, 62, .75f},
      {0, 62, -9, 44, .70f}, {-9, 44, -4, 33, .60f}, {-4, 33, -11, 16, .50f},
          {-11, 16, -8, 2, .40f},
      {5, 88, 13, 77, .55f}, {13, 77, 11, 63, .40f}, {0, 62, 8, 50, .45f}, {-9, 44, -17, 34, .45f}};
  float least = 99, front = 116 - 120 * clamp((now.T - ICE_CRACKS) / .5f, 0, 1);
  for (int i = 0; i < 12; i++) {
    float ax = way[i][0], ay = way[i][1], ex = way[i][2] - ax, ey = way[i][3] - ay;
    float part = clamp((ay - front) / -ey, 0, 1);
    if (part <= 0)
      continue;
    float u = clamp(((x - ax) * ex + (y - ay) * ey) / (ex * ex + ey * ey), 0, part),
        dx = x - ax - u * ex, dy = y - ay - u * ey;
    least = fminf(least, sqrtf(dx * dx + dy * dy) - way[i][4]);
  }
  return least;
}

// Clear ice in sky light: brightest where thin, dark in depth (light 0..1)
static V clear_ice(const Frame *f, float light) {
  float day = clamp(f->lit[1].z / .95f, .35f, 1.02f);
  V c = light > .86f ? v3(.86f, .985f, .98f) : light > .66f ? v3(.60f, .93f, .95f)
      : light > .47f ? v3(.30f, .76f, .89f)
      : light > .28f ? v3(.13f, .54f, .80f) : light > .12f ? v3(.06f, .31f, .66f)
          : v3(.04f, .16f, .46f);
  return mul(c, day);
}

V ice_paint_wall(const Frame *f, Spot *s) {
  float x = s->p.x, y = s->p.y, luck = rnd(s->id, 7, 1) - .5f;
  float in = s->p.z - ice_bow(x) - front_now(); // metres behind the front
  float top = thick(x, s->p.z) + swell(x, s->p.z), v = clamp(y / top, 0, 1.1f), a = lobe(x);
  if (now.T > 60 && s->p.z > 2800) { // on the slope below the pass: from its foot, not the valley
    float foot = bed(x, s->p.z) - 60;
    v = lerp(v, clamp((y - foot) / fmaxf(top - 95 - foot, 1), 0, 1.1f) *
        lerp(.86f, .72f, smooth(3500, 4300, s->p.z)), // the farther, the darker its crest
        on_slope(s->p.z));
  }
  // what looks out over the valley is bright, what looks into a cleft is dark, most of all away
  // from the east
  float light = .14f - .34f * s->n.z + .40f * s->n.y + .26f * s->n.x + .20f * luck + .05f * s->jn;
  light += .34f * smooth(.70f, 1, v + .05f * s->jn); // thin at the crest
  light -= .62f * smooth(4, 30, in) * (1 - smooth(.55f, .95f, v)) + .22f * (1 - smooth(0, .30f, v));
  // dark behind the stone and under the overhang
  light -= .16f * a * (1 - v) + .14f * smooth(110, 20,
      fabsf(x - 20)) * (1 - smooth(.6f, .95f, v));
  float bands = noise(x / 70 + 50, y / 5 + x / 38 + 50, 407); // the layers of a thousand winters
  if (bands > .70f)
    light -= .17f;
  float gate = s->p.z < 0 ? gate_wide(x, y) : -9;
  if (gate > -1.5f && in > 2) // dark turquoise in there, darker inwards
    light = gate > 5 ? 0 : gate > 1.5f ? .16f : .36f;
  if (now.T > ICE_LANDS && now.T < 11 && s->p.z < 40 && to_crack(x, y) < .5f * s->jn)
    light = 0;
  if (now.T > 60 && !ice_dawn(s)) { // at night: a dark wall, its crest pale, with the aurora on it
    float crest = v + .10f * s->jn + .10f * luck;
    int pale = crest > .90f || (s->n.y > .6f && (s->p.z < 2800 || crest > .6f));
    V c = pale ? v3(.72f, .86f, .98f) : crest > .74f ? v3(.27f, .47f, .78f)
        : light > .30f ? v3(.13f, .24f, .55f) : v3(.07f, .13f, .38f);
    float green = noise(x / 160 + now.T * .5f + 40, 2.5f, 409) * smooth(115.6f, 114.4f, now.T);
    return crest > .80f && green > .42f ? mix(c, v3(.30f, .92f, .62f), .45f) : c;
  }
  // the wound left by the tower: bright fresh ice in upright splinters, opening downwards as it leans
  float open = smooth(.55f, 1.25f, now.T - ICE_LEANS);
  float wound = (19 + 7 * (noise(y / 13 + 40, 6.5f, 437) - .5f)) *
      clamp(2.2f * open - 1.2f * (1 - y / 108), 0, 1) - fabsf(x - TOWER_X + .05f * y);
  if (s->mat == ICE_WALL && s->p.z < 60 && open > 0 && now.T < 12 && wound > 0 &&
      y < 108) {
    float splinter = noise(x / 2.6f + 80, y / 34 + 40, 439), rim = y - 84 + 10 * splinter;
    float chip = noise(x / 3.2f + 60, y / 5 + 60, 440);
    light = rim > 0 && chip > .70f ? .92f : splinter > .60f ? .70f : splinter > .36f ? .50f : .36f;
    light += .06f * s->n.x;
  }
  if (!ice_dawn(s))
    return mix(clear_ice(f, light + .06f), coat(f, s, light > .6f ? v3(.93f, .985f, 1)
        : light > .36f ? v3(.62f, .94f, .97f) : light > .16f ? v3(.36f, .80f, .92f)
        : v3(.16f, .50f, .80f)), .45f);
  if (now.T < 60 && (s->mat == ICE_FALL || s->mat == ICE_TOWER)) {
    if (s->mat == ICE_TOWER && house_crack(s->local.x, s->local.y) < .12f * s->jn)
      return clear_ice(f, 0);
    // out of the wall it has light on all sides
    float open = .46f - .22f * s->n.z + .30f * s->n.y + .24f * s->n.x + .22f * luck -
        (bands > .70f ? .17f : 0);
    light = lerp(light, open, smooth(.1f, .9f,
        now.T - (s->mat == ICE_TOWER ? ICE_LEANS : FALLS_2)));
  }
  V c = clear_ice(f, light);
  // snow lies on the heads until the morning is warm, and again when the ice returns
  float snow = now.T < 60 ? smooth(10.8f, 9.2f, now.T) : 1;
  if ((s->mat == ICE_WALL || s->mat == ICE_TOWER) && s->n.y > .62f && light > .30f && v > .62f &&
      snow > 0)
    c = mix(c, ice_snow_light(f, .95f), snow);
  // the rose of the eastern sky on the teeth, before the sun is there
  float rose = smooth(4.6f, 7.5f, now.T) * (now.T < 60) * smooth(.70f, 1,
      v + .12f * s->jn) * smooth(.1f, .6f, s->n.x);
  return sky_breath(s, mix(c, v3(1, .72f, .66f), .8f * rose));
}

V ice_paint_block(const Frame *f, Spot *s) {
  float light = ice_sky(s->n) + .14f * (rnd(s->id, 3, 1) - .5f);
  return ice_dawn(s) ? light > .62f ? ice_snow_light(f, .95f) : clear_ice(f, light + .1f)
                     : coat(f, s, light > .55f ? v3(.95f, .98f, 1) : light > .32f
                         ? v3(.70f, .88f, .99f) : v3(.36f, .62f, .95f));
}

// two ribbons of rubble come down from the notch and part
static float stripe(float x, float z, float side) {
  float middle = side * lerp(150, 26, smooth(200, 3600,
      z)) + 46 * sinf(z / 520 + side) * smooth(3600, 1500, z);
  return fabsf(x - middle) / lerp(26, 12, smooth(0, 3600, z));
}

V ice_paint_top(const Frame *f, Spot *s) {
  float x = s->p.x, z = s->p.z, q = z - ice_bow(x);
  float cut = noise(x / 85 + 7, q / 15 + 30, 405), old = noise(x / 60 + 30, z / 170 + 30, 406);
  float light = ice_sky(s->n);
  V c = old + .2f * s->jn > .56f ? v3(.80f, .92f, 1) : v3(.95f, .98f, 1);
  // crevasses run across; far off they and the bands of stones would be a grid of dots
  if (cut > .70f + .08f * s->jn + .4f * smooth(500, 1300, z))
    c = v3(.28f, .56f, .93f), light *= .5f;
  // the far ice goes into the blue, as the snow of the mountains beside it does
  c = mix(c, v3(.74f, .72f, .90f), .85f * smooth(500, 1300, z)),
      light -= .22f * smooth(500, 1300, z);
  float m = fminf(stripe(x, z, -1), stripe(x, z, 1)) + .5f * s->jn + smooth(500, 1300, z);
  if (m < 1)
    c = m < .55f ? v3(.36f, .34f, .46f) : v3(.56f, .56f, .68f);
  return ice_dawn(s) ? ice_cold(f, c, light > .60f ? .9f : light > .4f ? .7f : .4f) : coat(f, s, c);
}

// ---- the surface behind the slabs ---------------------------------------------------------------
enum { ACROSS = 64, BACK = 100 };
static void surface(Frame *f) {
  static V p[BACK][ACROSS + 1], n[BACK][ACROSS + 1];
  static float line[BACK];
  static int all, old;
  const float T = ice_time();
  if (!all)
    for (float q = FRONT; q < PASS + 300 && all < BACK; q += step_at(q) * 1.15f) {
      line[all++] = q;
      if (q < 4900)
        old = all;
    }
  int lines = over_the_pass() ? all : old;
  float front = front_now(), low = lowered();
  // Far up the valley it lies high. While the rock is bare that would stand behind it like a hill
  float away = 170 * (T < 60 ? smooth(10, 11.2f, T) : smooth(118.1f, 117.5f, T));
  // what fills the pass sinks out of sight again, slowly, before the lines there end
  float settles = over_the_pass() ? 420 * smooth(114.4f, 115.9f, T) : 0;
  int first = 0;
  while (first < lines && line[first] < front + 2.2f * step_at(front))
    first++;
  if (lines - first < 2)
    return;
  for (int j = first; j < lines; j++) {
    // it comes up with the slabs that carry its edge, a little after them
    float late = T < 60 ? 0 : clamp((T - comes_at(line[j]) - .08f) / .42f, 0, 1) - 1;
    float under = T < 60 ? 0 : -(2.f * late * late * late + late * late);
    for (int i = 0; i <= ACROSS; i++) {
      float x = 780 * (2.f * i / ACROSS - 1), z = line[j] + ice_bow(x), d = line[j] - front;
      float y = thick(x, z) - 9 + (34 * (1 - expf(-d / 260)) + .02f * d + 14 * (noise(x / 80 + 20,
          z / 60 + 20, 404) - .5f)) * smooth(4600, 3400, z) - sunk(z, low) -
          away * smooth(250, 1100, z) * (T < 60 ? 1 : smooth(200, 900, d)) + swell(x, z) -
          settles * (j >= old);
      p[j][i] = v3(x, y - under * (fmaxf(0, y) + 12), z);
    }
  }
  for (int j = first; j < lines; j++)
    for (int i = 0; i <= ACROSS; i++) {
      int end = j < old ? old : lines; // the fold where it sinks shades nothing before it
      V n0 = cross(sub(p[j < end - 1 ? j + 1 : j][i], p[j > first ? j - 1 : j][i]),
          sub(p[j][i < ACROSS ? i + 1 : i], p[j][i > 0 ? i - 1 : i]));
      n[j][i] = norm(n0);
    }
  const Part part = {ICE_TOP, 0, 1, 0};
  for (int j = first; j + 1 < lines; j++)
    for (int i = 0; i < ACROSS; i++) {
      V m = mul(add(p[j][i], p[j + 1][i + 1]), .5f);
      if (!seen(f, m, len(sub(p[j][i], p[j + 1][i + 1]))))
        continue;
      tri(f, p[j][i], p[j][i + 1], p[j + 1][i + 1], n[j][i], n[j][i + 1], n[j + 1][i + 1],
          p[j][i], p[j][i + 1], p[j + 1][i + 1], part);
      tri(f, p[j][i], p[j + 1][i + 1], p[j + 1][i], n[j][i], n[j + 1][i + 1], n[j + 1][i],
          p[j][i], p[j + 1][i + 1], p[j + 1][i], part);
    }
}

// ---- what has fallen from it lies at its foot ---------------------------------------------------
// deep: share of it in the ground
static void put_block(Frame *f, float x, float z, float r, float deep, int i) {
  V p = v3(x, 0, z);
  // in the thaw they lie low and wet
  float flat = now.T < 60 ? smooth(10.2f, 11.2f, now.T) : 0;
  p.y = ground_at(x, z) + r * (.35f - deep) * (1 - .7f * flat);
  if (r > .15f && seen(f, p, r * 1.5f))
    lump(f, p, r, .8f - .55f * flat, .5f, i, rnd(i, 4, 416) * 6.28f, v3(0, 1, 0), 6, 4,
        (Part){ICE_BLOCK, 0, i, 0});
}

static void crumbs(Frame *f) { // they trickle out of the crack before the house leans
  for (int i = 0; i < 26; i++) {
    float t = now.T - ICE_CRACKS - .10f - 1.5f * rnd(i, 1, 418), high = 100 * sqrtf(rnd(i, 2, 418)),
        r = .45f + .9f * rnd(i, 3, 418) * rnd(i, 4, 418), y = high - 34 * t * t;
    if (t < 0 || y < -r)
      continue;
    float x = TOWER_X - 3 + 14 * (rnd(i, 5, 418) - .5f) - 3 * t,
        z = FRONT + ice_bow(x) - 27 - 5 * t;
    lump(f, v3(x, ground_at(x, z) + y, z), r, .8f, .5f, i, 5 * t + i, v3(0, 1, 0), 6, 4,
        (Part){ICE_BLOCK, 0, i, 0});
  }
}
static void blocks(Frame *f) {
  float T = ice_time();
  if (T > 14 && T < 117.5f)
    return;
  for (int i = 0; i < 240; i++) {
    float x = 1000 * (rnd(i, 1, 416) - .5f), out = rnd(i, 2, 416), big = rnd(i, 3, 416);
    float r = (1.4f + 5.2f * big * big * big) * (1.15f - .6f * out);
    if (T < 60) // they stay when the ice goes, and melt away
      put_block(f, x, FRONT + ice_bow(x) - 7 - 34 * out * out,
          r * (1 - smooth(10.8f, 12.2f + 1.4f * big, T)), .1f, i);
    else
      put_block(f, x, FRONT + ice_bow(x) - 7 - 34 * out * out, r,
          lerp(1.6f, .1f, smooth(117.6f, 118.3f, T + .3f * out)), i); // as deep as at T 0
  }
  if (T > 9 && T < 14)
    for (int i = 300; i < 400; i++) { // what it leaves lying on its way north
      float x = 620 * (rnd(i, 1, 416) - .5f), q = FRONT + 20 + 230 * rnd(i, 2, 416),
          z = q + ice_bow(x), big = rnd(i, 3, 416);
      if (x * x / (130 * 130.f) + z * z / (106 * 106.f) < 1) // the rock
        continue;
      put_block(f, x, z, (2 + 7 * big * big) * smooth(0, .25f,
          T - leaves_at(q) - .3f) * (1 - smooth(11.9f, 12.8f + 1.2f * big, T)), .05f, i);
    }
}

// ---- powder ------------------------------------------------------------------------------------
static void dust(Frame *f) {
  if (now.T > 60) {
    ice_bank(f, front_now()); // cloud.c
    return;
  }
  // out from under the tower as it hits, along all of its length
  const V along = {TO_X, 0, TO_Z}, foot = {TOWER_X, 0, ICE_REST + ice_bow(TOWER_X)};
  V middle = mad(foot, along, 58);
  middle.z -= 6, middle.y = fminf(ground_at(middle.x, middle.z), 7);
  fluid_burst(f, middle, along, ICE_LANDS - .12f, 1.7f, BURST_SNOW);
  V first = mad(foot, along, 48); // a little where the first piece hits
  first.z -= 34, first.y = fminf(ground_at(first.x, first.z), 7);
  fluid_burst(f, first, along, 7.70f, .9f, BURST_SNOW);
  // the second fall raises none: it comes down on snow that is already wet
}

// ---- the last trees: firs under snow on both sides of the rock, pushed over by the front --------
V ice_paint_fir(const Frame *f, Spot *s) { return coat(f, s, s->jn > .1f ? v3(.20f, .42f, .34f)
    : v3(.13f, .32f, .32f)); }

static void firs(Frame *f) {
  float T = ice_time();
  if (T < 112.5f || T > 118.4f)
    return;
  for (int i = 0; i < 130; i++) {
    float x = (i & 1 ? 1 : -1) * (125 + 260 * rnd(i, 1, 437)),
        q = -75 + 1000 * rnd(i, 2, 437) * rnd(i, 2, 437), z = q + ice_bow(x), y = ground_at(x, z);
    if (y > 60 || y < .5f)
      continue;
    float born = 112.6f + 1.2f * rnd(i, 3, 437),
        high = (11 + 10 * rnd(i, 4, 437)) * smooth(0, .5f, T - born),
        s = T - comes_at(q - 16) + .06f;
    float tip = s > 0 ? fminf(1.4f, 9 * s * s) : .04f * (rnd(i, 5, 437) - .5f),
        side = .5f * (rnd(i, 6, 437) - .5f);
    if (s > .9f || high < .3f || !seen(f, v3(x, y + high / 2, z), high))
      continue;
    V foot = v3(x, y - .3f, z - 14 * fmaxf(0, s)),
        up = v3(sinf(side) * sinf(tip), cosf(tip), -cosf(side) * sinf(tip));
    V a = norm(cross(up, v3(0, .1f, 1))), b = cross(a, up);
    for (int k = 0; k < 4; k++) {
      float from = high * (.10f + .21f * k), to = high * (k == 3 ? 1 : .46f + .21f * k),
          r = high * (.21f - .045f * k);
      V tipp = mad(foot, up, to);
      for (int e = 0; e < 7; e++) {
        float u = e * .8976f + k + i, w = u + .8976f,
            ru = r * (.85f + .3f * rnd(i * 4 + k, e, 438)),
            rw = r * (.85f + .3f * rnd(i * 4 + k, (e + 1) % 7, 438));
        V A = add(mad(foot, up, from), add(mul(a, ru * cosf(u)), mul(b, ru * sinf(u)))),
            B = add(mad(foot, up, from), add(mul(a, rw * cosf(w)), mul(b, rw * sinf(w))));
        V n = norm(cross(sub(B, A), sub(tipp, A)));
        n = dot(n, sub(A, foot)) < dot(n, mul(up, from)) ? mul(n, -1) : n;
        tri(f, A, B, tipp, n, n, n, A, B, tipp, (Part){ICE_FIR, GRAIN_Y, i & 15, 0});
      }
    }
  }
}

void ice_scenery(Frame *f) {
  (void)f;
  if (!n_slabs)
    set_slabs();
}

void ice_world(Frame *f) {
  if (front_now() < (now.T < 60 ? 4400 : PASS)) {
    put_slabs(f);
    surface(f);
  }
  blocks(f);
  crumbs(f);
  if (now.T < 11.5f || now.T > 115.5f) // snow dust before the sun is there
    for (int t = 0; t < 3; t++)
      f->ink[0][t] = ice_snow_light(f, t == 0 ? 1 : t == 1 ? .5f : .3f);
  if (now.T < 14 || now.T > 113)
    dust(f);
  firs(f);
  ice_snow_world(f);
}

void ice_over(Frame *f) { ice_snow_over(f); }

