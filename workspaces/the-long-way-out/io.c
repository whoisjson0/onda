// io.c: Io passes close by: sulphur yellow, cream and white with black lakes, never red like Mars.
// In its night the light of Jupiter shows the ground, lakes of lava glow in it, and a volcano
// throws an umbrella of gas up into the sun.
#include "jupiter.h"

// ---- places ---------------------------------------------------------------------
// In degrees: north, and east of the place that has noon. Its evening is at 90.
typedef struct {
  float north, east;
  float wide, high;  // half sizes, along and across the strokes
  int halo;          // what lies round it
  float seed;
} Lake;
enum { BARE, FROST, MOSS, HOT };
static const Lake lakes[] = {
    {13, 41, 7.6f, 4.4f, FROST, 0},    {-9, 65, 3.4f, 1.9f, MOSS, 1},
    {30, 62, 4.6f, 2.3f, HOT, 2},      {-24, 46, 2.4f, 1.5f, BARE, 3},
    {-42, 70, 4.8f, 2.6f, FROST, 4},   {5, 77, 1.7f, 1.1f, BARE, 5},
    {24, 18, 3.0f, 1.7f, MOSS, 6},     {46, 34, 3.6f, 1.6f, BARE, 7},
    {-16, 20, 2.2f, 1.2f, FROST, 8},   {-4, 88, 2.8f, 1.7f, MOSS, 9},
    {48, 74, 2.4f, 1.3f, BARE, 10},    {-56, 38, 3.4f, 1.8f, MOSS, 11},
    {-28, 90, 2.0f, 1.3f, BARE, 12},   {-1, 55, 1.4f, .9f, BARE, 13},
    {-37, 12, 4.6f, 2.5f, MOSS, 14},   {17, 80, 2.2f, 1.2f, BARE, 15},
    {-10, -8, 5.4f, 3.1f, FROST, 16},  {36, -6, 4.2f, 2.2f, MOSS, 17},
    {10, -36, 4.0f, 2.3f, HOT, 18},    {-34, -36, 4.0f, 2.2f, FROST, 19},
    {-15, 112, 4.4f, 2.5f, FROST, 25}, {8, 103, 2.6f, 1.5f, BARE, 26},
    {38, 104, 3.6f, 1.9f, MOSS, 27},   {9, 148, 4.6f, 2.6f, FROST, 28},
    {36, 153, 3.4f, 1.9f, MOSS, 29},   {54, 146, 3.0f, 1.5f, BARE, 30},
    {-32, 128, 3.6f, 2.0f, MOSS, 31},  {-20, 146, 2.8f, 1.6f, BARE, 32}};
enum { PELE = 3 };     // the lake with the red ring far round it
enum { N_CRACKS = 9 }; // in the ground of its night

typedef struct { float x, y, q; } Off; // from the middle of a lake; q is 1 at its shore

static float round_off(float a) { return a - 360 * floori(a / 360 + .5f); } // -180..180

static struct {
  V sun, jupiter; // where they stand, in Io's own directions
  float width;    // of the broad strokes, radians
  float finer;    // 0..1: how many of those half as wide lie over them
  float rim;      // width of the dark line round its day, in 1/1080 of the picture's height
  float size[COUNT(lakes)], speck, ring; // 0..1: from afar only the large lakes are to be seen
  float open;     // 0..1: how far the lakes of lava have opened and shine on the smoke
  struct { V from, way, side; float wide; } crack[N_CRACKS]; // side: to the east; wide: radians
} io;

static Off from_lake(int i, float north, float east) {
  const Lake *w = &lakes[i];
  float x = round_off(east - w->east) * cosf(DEG(w->north)) / w->wide;
  float y = (north - w->north) / w->high;
  if (x * x + y * y > 23 || io.size[i] <= 0) // there q is over 3
    return (Off){x, y, 9};
  float turn = atan2f(y, x), bays = ring_noise(turn, w->seed * 7.3f, 1.1f, 80),
        notches = ring_noise(turn, w->seed * 3.1f, 3.2f, 81);
  float k = 1 / ((.62f + .75f * bays + .30f * (notches - .5f)) * io.size[i]);
  return (Off){x * k, y * k, hypotf(x, y) * k};
}

// ---- how the strokes run --------------------------------------------------------
typedef struct {
  float north, east; // of the pattern, degrees
  int lake;          // from 1 on; 0 for none
} Place;

static Place place_of(float north, float east) {
  Place p = {north, east, 0};
  for (int i = 0; i < COUNT(lakes); i++) {
    const Lake *w = &lakes[i];
    Off o = from_lake(i, north, east);
    if (o.q < 1)
      return (Place){north, east, i + 1};
    if (o.q > 3)
      continue;
    // like water round a stone, and nothing any more at three times its size
    float reach = smooth(3, 1.4f, o.q), part = reach / (o.q * o.q) * io.size[i];
    p.north = lerp(p.north, w->north + w->high * o.y * (1 - part), reach);
    p.east += w->wide * o.x * part;
  }
  p.north += 1.3f * sinf(DEG(5 * east + 9 * north)) + .6f * sinf(DEG(13 * east - 7 * north) + 1);
  // the rows are not all alike: they swell and thin out
  p.north += .8f * sinf(DEG(28 * p.north + 3 * east)) + .3f * sinf(DEG(51 * p.north - 4 * east));
  return p;
}

static Flow flow_at(const Place *p, float width) {
  float t = DEG(p->north), shrink = fmaxf(cosf(row_middle(&t, width)), .08f);
  return (Flow){.s = DEG(p->east) * shrink,
                .t = t,
                .around = TURN * shrink,
                .length = p->lake ? 6 : 8,
                .ragged = p->lake ? .5f : 2.2f,
                .seed = p->lake ? 200 + 10 * p->lake : 0,
                .width = width};
}

// ---- colours --------------------------------------------------------------------
// noise() does not meet itself. This does: from 160 to 200 degrees east one end passes over into
// the other. fine: how many bumps to a degree.
static float closed_noise(float east, float fine, float t, float shift, int seed) {
  east -= 360 * floori((east + 160) / 360);
  float here = noise(east * fine + shift, t + shift, seed);
  if (east < 160)
    return here;
  return lerp(here, noise((east - 360) * fine + shift, t + shift, seed), smooth(160, 200, east));
}

static V ground_colour(const Stroke *k, float north, float east) {
  static const V sulphur = {.97f, .86f, .34f}, lemon = {1, .94f, .60f}, cream = {1, .97f, .84f},
                 white = {1, 1, .95f}, moss = {.80f, .73f, .36f}, olive = {.58f, .51f, .24f},
                 amber = {.95f, .67f, .26f}, red = {.82f, .40f, .22f};
  float own = k->r - .5f, stray = .13f * own;
  // rings of colour round some of the lakes
  for (int i = 0; i < COUNT(lakes); i++) {
    int halo = lakes[i].halo;
    if (!halo)
      continue;
    float q = from_lake(i, north, east).q + .5f * own;
    if (q < 1.9f)
      return halo == FROST ? (q < 1.6f ? white : cream)
             : halo == HOT ? (q < 1.35f ? amber : lemon)
                           : (q < 1.5f ? olive : moss);
  }
  // what a great volcano has thrown out lies round it in a red ring, open to one side
  float x = round_off(east - lakes[PELE].east) * cosf(DEG(north)), y = north - lakes[PELE].north;
  float turn = atan2f(y, x), ring = hypotf(x, y) - 10 - 4 * (ring_noise(turn, 0, 1.5f, 82) - .5f);
  if (fabsf(ring) < 2 * io.ring * smooth(.30f, .54f, ring_noise(turn, 5, .8f, 83) + stray))
    return k->r < .75f ? amber : red;
  float big = closed_noise(east, .062f, north * .085f, 40, 84) + stray,
        small = closed_noise(east, .10f, north * .24f, 70, 85) + stray;
  if (fabsf(north) + 16 * own > 64) // the poles are darker
    return small > .5f ? moss : olive;
  if (big > .67f)
    return small > .55f ? white : cream;
  if (big > .56f || k->r < .10f)
    return lemon;
  if (big < .34f)
    return small > .56f ? moss : small > .40f ? olive : amber;
  return small > .74f ? lemon : sulphur;
}

static int is_speck(float north, float east) { // small lakes, too small for strokes
  float a = north / 9, scale = cosf(DEG(9 * (floori(a) + .5f))) / 9, b = east * scale;
  int i = floori(a), j = floori(b);
  if (j < -180 * scale || j + 1 > 180 * scale) // this square does not close behind the ball
    return 0;
  float x = b - j - .25f - .5f * rnd(i, j, 88), y = a - i - .25f - .5f * rnd(i, j, 89),
        r = (.06f + .09f * rnd(i, j, 90)) * io.speck;
  return rnd(i, j, 87) < .42f && x * x + 1.8f * y * y < r * r;
}

// By night Jupiter lights it, from low in the east: olive where the ground is yellow, rust brown
// where it is orange. Just behind the edge of day not even Jupiter has risen.
static V toned(V c, int tone, float shine) {
  switch (tone) {
  case LATE: return mulv(c, v3(.94f, .86f, .70f));
  case SHADE: return mulv(c, v3(.62f, .53f, .42f));
  case DUSK: return add(mulv(c, v3(.30f, .17f, .17f)), v3(.03f, .01f, .07f));
  case NIGHT:
    return mul(add(mulv(c, v3(.160f, .138f, .125f)), v3(.014f, .008f, .026f)),
               shine < .03f ? .60f : shine < .34f ? .85f : 1.08f);
  default: return c;
  }
}

// ---- the lava of its night ------------------------------------------------------
// One long rift bends over the ball from the volcano down: a chain of lakes, cracks between them.
#define VENT_NORTH 60.f // where the volcano stands: in the night, but its gas rises into the sun
#define VENT_EAST 120.f
enum { GREAT = 1, N_POOLS = 4 }; // the first of them lies at the volcano
static const struct { float north, east, wide, high, seed; } pools[N_POOLS] = {
    {VENT_NORTH - .5f, VENT_EAST, 3.4f, 2.4f, 22}, {23, 121, 9.5f, 5.8f, 21},
    {41, 129, 3, 1.9f, 23}, {3, 131, 3.6f, 2.1f, 24}};
// From where to where, always southwards, and half the width in the middle, all in degrees.
static const struct { float north, east, to_north, to_east, wide; } cracks[N_CRACKS] = {
    {58.5f, 121, 53, 124.5f, .42f},   {54, 122.5f, 47.5f, 127.5f, .50f}, {49, 125, 43, 128, .65f},
    {39, 126.5f, 33, 124, .60f},      {34.5f, 126.5f, 29, 121, .85f},
    {18.5f, 125, 12.5f, 126, .75f},   {14, 128, 7.5f, 129, .60f},
    {1, 131, -6, 131.5f, .60f},       {-4, 133.5f, -11, 132, .45f}};

// In half sizes of a lake: 1 at its shore. It grows from its middle.
static float in_pool(int i, float north, float east) {
  float x = round_off(east - pools[i].east) * cosf(DEG(north)) / pools[i].wide;
  float y = (north - pools[i].north) / pools[i].high;
  float bays = ring_noise(atan2f(y, x), pools[i].seed * 7.3f, 1.1f, 80);
  return hypotf(x, y) / (.62f + .75f * bays) + .45f * (1 - io.open);
}

static float off_crack(int i, V d, float *u) { // radians east of its line, and how far along: 0..1
  V p = sub(d, io.crack[i].from);
  *u = dot(p, io.crack[i].way) / dot(io.crack[i].way, io.crack[i].way);
  return dot(p, io.crack[i].side);
}

// Melted rock with dark crust floating on it, cracks, and round them the ground in their light.
// c: the colour by day. Returns 0 where no light of the lava falls.
static int in_lava(V d, float north, float east, V *c) {
  static const V yellow = {1, .90f, .46f}, orange = {1, .60f, .12f}, red = {.90f, .29f, .09f};
  float shrink = cosf(DEG(pools[GREAT].north)), to_east = 1 / shrink / DEGREE;
  Flow w = {.s = (DEG(east) - .05f * (fly.T - 71)) * shrink, .t = DEG(north), .length = 4,
            .ragged = .6f, .seed = 900, .width = .0221f};
  Stroke k = stroke_on(&w);
  float up = k.t / DEGREE, on = east + k.own * to_east, q = 9;
  int crust = noise(k.mid * 9, up * .45f, 905) + .16f * (k.r - .5f) > .55f; // whole strokes
  for (int i = 0; i < N_POOLS; i++) { // the round ends point away from the fire
    float here = in_pool(i, up, on + (on > pools[i].east ? k.round : -k.round) * to_east);
    if (here < 1.1f && i != GREAT)
      crust = 0;
    q = fminf(q, here);
  }
  q += .30f * (k.r - .5f);
  if (q < 1) {
    *c = crust && q < .92f ? (k.r < .5f ? (V){.40f, .09f, .13f} : (V){.26f, .07f, .16f})
         : q < .60f        ? yellow
         : q < .86f        ? orange
                           : red;
    *c = mul(*c, k.ink);
    return 1;
  }
  V place = own_place(k.t, DEG(on));
  q += .25f * (k.r - .5f);
  int near = q < 1.35f ? 2 : q < 1.85f; // 2: bright ground, 1: dim ground
  for (int i = 0; i < N_CRACKS; i++) {
    float u, wide = io.crack[i].wide, off = off_crack(i, d, &u);
    off = fabsf(off + 2 * wide * (noise(u * 3 + 7 * i, 0, 902) - .5f)) / (4 * wide * u * (1 - u));
    if (u > 0 && u < 1 && off < 1) {
      *c = off < .5f ? orange : red;
      return 1;
    }
    if (up < cracks[i].north + .6f && up > cracks[i].to_north - .6f &&
        fabsf(off_crack(i, place, &u)) + k.round < DEG(1.2f + .7f * k.r))
      near = near > 1 ? 2 : 1;
  }
  if (near)
    *c = mulv(*c, near > 1 ? v3(.64f, .20f, .12f) : v3(.40f, .12f, .11f));
  return near;
}

// ---- its surface ----------------------------------------------------------------
static int painted(V d, V *c) { // returns its tone
  float north = asinf(clamp(d.z, -1, 1)) / DEGREE, east = atan2f(d.y, d.x) / DEGREE;
  Place p = place_of(north, east);
  float width = io.width;
  Flow w = flow_at(&p, width);
  Stroke k = stroke_on(&w);
  if (io.finer > 0) {
    Flow w2 = flow_at(&p, .5f * width);
    Stroke k2 = stroke_on(&w2);
    if (is_drawn(&w2, &k2, io.finer, 1))
      w = w2, k = k2;
  }
  float shrink = w.around / TURN, up = (k.t - w.t) / DEGREE, on = (k.s - w.s) / shrink / DEGREE;
  if (p.lake)
    *c = k.r < .3f ? (V){.17f, .09f, .18f} : (V){.11f, .06f, .13f};
  else if (is_speck(north, east))
    *c = (V){.22f, .13f, .15f};
  else
    *c = ground_colour(&k, north + up, east + on);
  *c = mul(*c, k.ink);
  // the lit end of a stroke is the round one: its sides reach the night first
  float shift = reach_of(&w, &k) - k.round;
  V place = own_place(DEG(north + up), DEG(east) + shift / shrink);
  int tone = tone_at(dot(place, io.sun), &k);
  if (tone < DUSK || !in_lava(d, north, east, c))
    *c = toned(*c, tone, dot(place, io.jupiter) + .16f * (rnd(k.row, 5, 78) - .5f));
  return tone;
}

V paint_io(const Frame *f, Spot *s) {
  Hit h = hit_on(f, s, &now.ball[s->id >> 4]);
  V c;
  s->glow = 1;
  if (painted(h.d, &c) < DUSK && h.rim < io.rim)
    c = mulv(c, v3(.86f, .78f, .70f));
  return even(f, s, c);
}

// ---- the volcano ----------------------------------------------------------------
// Lengths are radii of Io here: the gas climbs some 360 km and falls back 500 km away.
#define PLUME_HIGH .20f
#define PLUME_WIDE .29f
enum { JOINTS = 13 };
typedef struct { V p[JOINTS]; float w[JOINTS]; } Bend; // places and widths of one stroke

// Along a bent line, with round ends. front: metres it is pulled towards the camera,
// to lie over another.
static void ribbon(Frame *f, const Bend *b, int colour, float front) {
  V o = {0}, old[2], across = {0};
  float way[JOINTS] = {0};
  for (int i = 1; i < JOINTS; i++)
    way[i] = way[i - 1] + len(sub(b->p[i], b->p[i - 1]));
  for (int i = 0; i < JOINTS; i++) {
    V along = norm(sub(b->p[i + (i < JOINTS - 1)], b->p[i - (i > 0)]));
    V to = norm(sub(f->cam.o, b->p[i])), turned = cross(along, to);
    // A stroke that bends over towards us keeps its sides where they were.
    if (dot(turned, turned) > .07f || !i)
      across = mul(norm(turned), i && dot(turned, across) < 0 ? -1 : 1);
    float half = .5f * b->w[i], end = fminf(way[i], way[JOINTS - 1] - way[i]),
          in = clamp(1 - end / half, 0, 1);
    V mid = mad(b->p[i], to, front), side = mul(across, half * sqrtf(1.02f - in * in));
    V edge[2] = {sub(mid, side), add(mid, side)};
    if (i) {
      Part part = FLAT_PART(colour);
      tri(f, old[0], old[1], edge[1], to, to, to, o, o, o, part);
      tri(f, old[0], edge[1], edge[0], to, to, to, o, o, o, part);
    }
    old[0] = edge[0], old[1] = edge[1];
  }
}

typedef struct { V foot, up, x, y, rift; float r; } Vent; // r: metres to a radius of Io
typedef struct { float turn, high, wide; } Arc;      // gas flies along it from 0 to 1
#define TOP .4f // of its way: from the vent straight up to there, then outwards and down

static V flown(const Vent *v, const Arc *w, float at) {
  float climb = fminf(at / TOP, 1);
  float out = .16f * climb * climb + .84f * fmaxf(at - TOP, 0) / (1 - TOP);
  float up = w->high * sqrtf(1.001f - out * out) * climb * (2 - climb);
  out *= w->wide;
  up -= .5f * out * out; // the ground falls away below it
  V p = add(mul(v->x, cosf(w->turn) * out), mul(v->y, sinf(w->turn) * out));
  return add(v->foot, mul(add(p, mul(v->up, up)), v->r));
}

// The part of an arc from a to b as one stroke.
static void arc(Frame *f, const Vent *v, const Arc *w, float a, float b, float wide, int colour,
                float front) {
  if (b - a < .02f)
    return;
  Bend s;
  for (int i = 0; i < JOINTS; i++) { // joints lie close together at the round ends
    float at = lerp(a, b, .5f - .5f * cosf(TURN / 2 * i / (JOINTS - 1)));
    s.p[i] = flown(v, w, at);
    s.w[i] = v->r * wide * (.55f + .45f * smooth(.1f, TOP, at)) * (1 - .35f * smooth(.6f, 1, at));
  }
  ribbon(f, &s, colour, front * v->r);
}

typedef enum { CROWN, INNER, OUTER } Coat;

static void fountain(Frame *f, const Vent *v) {
  enum { ARCS = 56 };
  static const struct { float high, wide, stroke; } coats[] = {
      [CROWN] = {.97f, .34f, .024f}, [INNER] = {.82f, .60f, .022f}, [OUTER] = {1, 1, .030f}};
  float grown = lerp(.2f, 1.1f, smooth(T_JUPITER, T_IO, fly.T)); // it comes up over the edge
  for (int i = 0; i < ARCS; i++) {
    Coat coat = i % 4 == 0 ? CROWN : i % 4 == 2 ? INNER : OUTER;
    float r = rnd(i, 3, 86), wide = coats[coat].stroke;
    Arc w = {TURN * (i + .6f * rnd(i, 2, 86)) / ARCS,
             PLUME_HIGH * grown * coats[coat].high * (1 - .06f * r),
             PLUME_WIDE * grown * coats[coat].wide * (1 - .12f * r)};
    V out = add(mul(v->x, cosf(w.turn)), mul(v->y, sinf(w.turn)));
    // Those that come down before the stem end early. The side to the sun stays white longer.
    float before = smooth(.35f, .95f, dot(out, norm(sub(f->cam.o, v->foot))));
    float end = lerp(.76f + .18f * rnd(i, 5, 86), .60f, before);
    float lit = .16f * dot(out, fly.sun) + .08f * (rnd(i, 6, 86) - .5f) - .10f * (coat == INNER);
    // the lava shines on what comes down: most of all inside the umbrella, and towards the rift
    float glow = io.open * smooth(.5f, .75f, end) *
                 (coat == INNER ? .28f : .02f + .12f * smooth(-.2f, .9f, dot(out, v->rift)));
    float limit[N_GASES] = {0, .55f + lit, .68f + lit, .82f + .5f * lit, 2};
    for (int k = 0; k < N_GASES - WHITE; k++) // each colour lies with its round end on the next
      if (end - glow > limit[k])
        arc(f, v, &w, fmaxf(limit[k] - .04f, 0), fminf(end - glow, limit[k + 1]), wide, WHITE + k,
            .003f * (3 - k));
    arc(f, v, &w, end - glow - .04f, end - .4f * glow, wide, ROSE, -.001f);
    arc(f, v, &w, end - .4f * glow - .04f, end, wide, EMBER, -.002f);
    // white pieces fly outwards along the arcs without end
    float flight = .45f * (fly.T - T_JUPITER) + rnd(i, 4, 86), at = flight - floori(flight);
    if (coat == OUTER && at > .3f && at < end)
      arc(f, v, &w, at - .07f * smooth(end, end - .10f, at), at, wide * smooth(end, end - .10f, at),
          at < limit[2] ? WHITE : ICE, .012f);
  }
  for (int i = 0; i < 4; i++) { // fire at its foot
    Arc w = {TURN * i / 4 + .4f, .040f + .014f * sinf(9 * fly.T + 2 * i), .06f};
    arc(f, v, &w, 0, .9f * TOP, .015f, FIRE, .02f);
  }
}

// ---- the scene ------------------------------------------------------------------
void io_scene(Frame *f) {
  Ball b = {.sun = fly.sun, .mat = SULPHUR};
  if (!world_place(f, W_IO, &b.at, &b.r))
    return;
  ball_axes(&b, world_pole(W_IO), fly.sun, 0);
  // Its rows keep to a few pixels: the ball is drawn with ever finer ones as we come closer.
  float zoom = zoom_on(f, &b), step = clamp(floori(log2f(20 / (zoom * .0442f))), 0, 4);
  io.sun = own_way(&b, fly.sun);
  io.jupiter = own_way(&b, norm(sub(world_from(W_JUPITER), world_from(W_IO))));
  io.width = ldexpf(.0442f, step);
  io.finer = step > 0 ? smooth(14, 20, zoom * io.width) : 0;
  io.rim = fminf(4.5f, .025f * zoom); // finer round a small disc
  io.speck = smooth(1.8f, 3.6f, DEG(zoom)), io.ring = smooth(3.5f, 5.5f, DEG(zoom));
  for (int i = 0; i < COUNT(lakes); i++)
    io.size[i] = smooth(1.8f, 3.2f, DEG(zoom) * lakes[i].high);
  io.open = smooth(70.8f, 71.9f, fly.T);
  for (int i = 0; i < N_CRACKS; i++) {
    V from = own_place(DEG(cracks[i].north), DEG(cracks[i].east)),
      way = sub(own_place(DEG(cracks[i].to_north), DEG(cracks[i].to_east)), from);
    io.crack[i].from = from, io.crack[i].way = way, io.crack[i].side = norm(cross(way, from));
    io.crack[i].wide = DEG(cracks[i].wide);
  }
  ball(f, &b);

  Vent v = {.up = on_ball(&b, DEG(VENT_NORTH), DEG(VENT_EAST)), .r = b.r};
  v.foot = mad(b.at, v.up, b.r);
  v.x = norm(cross(v.up, b.north));
  v.y = cross(v.up, v.x);
  v.rift = norm(sub(on_ball(&b, DEG(pools[GREAT].north), DEG(pools[GREAT].east)), v.up));
  if (fly.T > T_JUPITER && seen(f, v.foot, 2 * PLUME_HIGH * b.r))
    fountain(f, &v);
}
