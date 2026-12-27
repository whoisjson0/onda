// rings.c: the rings of Saturn, from their dark side, edge on, and from the sunlit one.
#include "story.h"

// ---- the parts ------------------------------------------------------------------
typedef enum { C_RING, B_RING, CASSINI, A_RING, N_PARTS } Ring;
static const float parts[N_PARTS][2] = {{C_IN, B_IN}, {B_IN, B_OUT}, {B_OUT, A_IN}, {A_IN, A_OUT}};

static Ring ring_at(float q) {
  return q < B_IN ? C_RING : q < B_OUT ? B_RING : q < A_IN ? CASSINI : A_RING;
}

// In the outer ring moons outside of it raise trains of ripples, ever narrower on their way out.
static float ripples(float q, float seen) {
  static const float from[] = {2.036f, 2.071f, 2.103f, 2.127f, 2.158f, 2.189f, 2.224f, 2.245f};
  float sum = 0;
  for (int i = 0; i < COUNT(from); i++) {
    float length = .020f + .012f * rnd(i, 1, 310), x = (q - from[i]) / length;
    if (x <= 0 || x >= 1)
      continue;
    float times = 6.5f, wave = length / (times * (1 + 2 * x)); // from crest to crest here
    sum += sinf(TURN * times * (x + x * x)) * smooth(0, .06f, x) * (1 - x) *
           smooth(.9f, 1.8f, wave / seen);
  }
  return sum;
}

// The pattern of the grooves at a radius q, as far as it can be seen; seen: the finest width that
// shows there. The coarse waves make groups and wide calm zones, the fine ones single grooves.
typedef struct { float v, hue; } Groove; // how much of it there is, about .5; which colours

static Groove groove_at(float q, float seen) {
  static const struct { float often, much; } layer[] = {
      {7, .36f}, {19, .40f}, {47, .46f}, {118, .50f}, {290, .46f}, {740, .42f}, {1900, .38f},
      {4600, .32f}};
  float calm = smooth(.38f, .62f, noise(q * 13 + 3.4f, .5f, 85)),
        still = smooth(.40f, .64f, noise(q * 95 + 1.7f, .5f, 84));
  Groove g = {.5f, .5f};
  int outer = ring_at(q) == A_RING;
  if (outer) // its last grooves are bright: a dark edge would make a board of it
    g.v += .24f * ripples(q, seen) + (q > 2.262f ? .20f : q > ENCKE ? -.10f : 0);
  for (int i = 0; i < COUNT(layer); i++) {
    float share = smooth(.4f, 1.3f, 1 / (layer[i].often * seen));
    if (share <= 0)
      break;
    share *= i < 2 ? 1 : i < 5 ? 1 - .45f * calm : 1 - .75f * still;
    share *= !outer ? 1 : i < 2 ? .62f : 2;
    float at = q * layer[i].often;
    g.v += share * layer[i].much * (noise(at + 7.3f * i, 3.7f * i + .4f, 86 + i) - .5f);
    if (i > 0 && i < 5)
      g.hue += .62f * share * (noise(at + 41, 5.1f * i + .2f, 186 + i) - .5f);
  }
  return g;
}

float ring_veil(float q, float seen) {
  static const float thick[N_PARTS] = {.28f, .85f, .18f, .62f};
  return thick[ring_at(q)] + .9f * (groove_at(q, seen).v - .5f);
}

// ---- colours --------------------------------------------------------------------
static V dark_zone(V c, float r) { // so that a wide one is not one flat colour
  return r > .38f && r < .56f ? mulv(c, v3(.84f, .80f, .96f))
         : r > .84f           ? add(c, v3(.10f, .06f, .05f))
                              : c;
}

// The sunlit face. r: a stroke's own number. dusty: a spoke lies on it, 2 where it is thickest
static V by_day(Ring part, float q, float r, Groove g, int dusty) {
  float v = g.v + (r < .05f ? -.13f : r > .95f ? .13f : 0); // a few stray in tone
  if (part == C_RING) {                                     // thin and dusky
    static const V dusky[4] = {
        {.13f, .08f, .22f}, {.27f, .17f, .30f}, {.42f, .28f, .36f}, {.58f, .41f, .42f}};
    v -= .10f * smooth(B_IN, C_IN, q);
    return dusky[v < .45f ? 0 : v < .55f ? 1 : v < .68f ? 2 : 3];
  }
  if (part == CASSINI) {
    static const V open[3] = {{.13f, .08f, .22f}, {.20f, .125f, .30f}, {.33f, .22f, .38f}};
    return open[v < .52f ? 0 : v < .66f ? 1 : 2];
  }
  if (part == A_RING) { // cooler
    static const V cool[2][5] = {
        {{.46f, .33f, .52f}, {.68f, .53f, .72f}, {.82f, .68f, .84f}, {.95f, .82f, .82f},
         {1, .95f, .86f}},
        {{.50f, .32f, .46f}, {.78f, .54f, .58f}, {.92f, .70f, .66f}, {.98f, .84f, .74f},
         {1, .95f, .84f}}};
    const V *tone = cool[g.hue > .52f];
    return v < .30f ? dark_zone(tone[0], r) : tone[v < .43f ? 1 : v < .56f ? 2 : v < .70f ? 3 : 4];
  }
  static const V warm[3][6] = {
      {{.45f, .27f, .52f}, {.66f, .47f, .74f}, {.80f, .66f, .85f}, {.93f, .80f, .84f},
       {1, .91f, .76f}, {1, .97f, .86f}},
      {{.46f, .28f, .42f}, {.80f, .50f, .44f}, {.92f, .65f, .50f}, {.98f, .79f, .56f},
       {1, .90f, .66f}, {1, .97f, .84f}},
      {{.50f, .30f, .40f}, {.84f, .55f, .44f}, {.96f, .71f, .52f}, {1, .84f, .65f},
       {1, .92f, .75f}, {1, .97f, .83f}}};
  v += .08f - .15f * smooth(1.66f, B_IN, q); // its inner third is the darker one
  if (dusty)
    v = dusty > 1 ? .30f - .05f * (r > .5f) : fminf(v - .12f, .46f);
  const V *tone = warm[dusty || g.hue < .43f ? 0 : g.hue < .53f ? 1 : 2];
  return v < .27f ? dark_zone(tone[0], r)
                  : tone[v < .37f ? 1 : v < .47f ? 2 : v < .57f ? 3 : v < .70f ? 4 : 5];
}

// The other face: light that comes through. What is thin glows, what is dense is dark.
static V light_through(Ring part, float r, Groove g) {
  static const V tone[6] = {{.105f, .062f, .190f}, {.155f, .092f, .225f}, {.235f, .145f, .275f},
                            {.350f, .225f, .335f}, {.520f, .350f, .400f}, {.740f, .525f, .490f}};
  static const float glow[N_PARTS] = {.60f, .12f, .82f, .40f};
  float v = glow[part] - .9f * (g.v - .5f) + .10f * (r - .5f);
  return tone[v < .14f ? 0 : v < .28f ? 1 : v < .44f ? 2 : v < .60f ? 3 : v < .78f ? 4 : 5];
}

// Where there is so little that a stroke is left out, and one sees what lies behind.
static int is_open(Ring part, float r, Groove g) {
  static const float least[N_PARTS] = {.37f, -9, .42f, -9};
  return g.v + (part == CASSINI ? .12f : .4f) * (r - .5f) < least[part];
}

// ---- how wide, how long ---------------------------------------------------------
#define RING_STROKE 14.f // width of the strokes in the picture, in 1/1080 of its height
#define RING_LENGTH 24.f // in widths
#define RUSH .6f         // grooves finer than this share of their way in one picture are left out

typedef struct {
  float wide, stretch; // both as powers of two
  float across;        // radii across the grooves for one pixel
  V over;              // that way on the picture, length 1
  float rush;          // pixels that the grooves move sideways from picture to picture
} Size;

// How wide a stroke has to be at a place, and how much longer than it looks, seen flat along it.
static Size size_at(const Frame *f, float q, float turn) {
  V out = v3(cosf(turn), sinf(turn), 0), way = v3(-out.y, out.x, 0);
  V to = sub(mul(out, q), saturn.eye), R = saturn.right, U = saturn.up, F = saturn.ahead;
  float z = fmaxf(dot(to, F), 1e-3f), x = dot(to, R) / z, y = dot(to, U) / z, zoom = f->cam.f / z,
        high = copysignf(fmaxf(fabsf(saturn.eye.z), 1e-5f * z), saturn.eye.z);
  float slip = dot(out, to) / high, unit = f->cam.cy / 540;
  V g = v3(out.x, out.y, slip);
  float gx = dot(g, R), gy = dot(g, U), steep = hypotf(gx, gy);
  // How many pixels one radius along the groove is long; where it comes straight towards us, a
  // stroke goes round its bend.
  float straight = hypotf(dot(way, R) - x * dot(way, F), dot(way, U) - y * dot(way, F)) * zoom,
        bend = hypotf(dot(out, R) - x * dot(out, F), dot(out, U) - y * dot(out, F)) * zoom / q;
  float along = 1 / fmaxf(straight, sqrtf(.5f * RING_LENGTH * RING_STROKE * unit * bend));
  float across = steep / zoom;
  // At the tips of flat rings a groove turns within a few pixels. There the strokes are wider than
  // elsewhere, or they would be as short as bricks.
  float flat = clamp(.2f * len(to) / fabsf(high), 1, 2.4f), wide = fmaxf(steep, flat) / zoom;
  float flown = dot(out, saturn.flying) + slip * saturn.flying.z;
  return (Size){log2f(RING_STROKE * unit * wide / 1.4142f),
                log2f(clamp(along / wide, .02f, 90) / 1.4142f), across,
                add(mul(R, gx / steep), mul(U, gy / steep)), fabsf(flown) / FPS / across};
}

// Sizes go in steps of two. Where one takes over from the next it does so stroke by stroke, with
// round ends. width: of the rows that take over.
static int step_at(const Frame *f, float q, float turn, float size, int stretch, float width) {
  int step = floori(size);
  if (size - step < .66f)
    return step;
  float row = floori(q / width), middle = (row + .5f) * width, off = q / width - row - .5f;
  float unit = width * exp2f(size_at(f, q, turn).stretch) / middle;
  Size a = size_at(f, middle, turn - .3f * unit), b = size_at(f, middle, turn + .3f * unit);
  float side = (stretch ? b.stretch > a.stretch : b.wide > a.wide) ? -1 : 1;
  Size s = size_at(f, middle, turn + side * .62f * unit * (1 - sqrtf(1 - 3.7f * off * off)));
  return (stretch ? s.stretch : s.wide) > step + .74f + .2f * rnd(row, step, 303) ? step + 1 : step;
}

// ---- light ----------------------------------------------------------------------
// How far a place in the rings is outside of the shadow of the globe; below 0 in it.
// *off: the way to it from the middle line of the shadow.
static float light_left(float q, float turn, V *off) {
  V p = v3(q * cosf(turn), q * sinf(turn), 0); // squeezed so that the globe is a ball
  V sun = norm(v3(saturn.sun.x, saturn.sun.y, saturn.sun.z / GLOBE_HIGH));
  float ahead = dot(p, sun);
  *off = mad(p, sun, -ahead);
  return ahead > 0 ? 1e6f : len(*off) - 1;
}

// Do we see the sunlit face? As we come up over the plane the light runs along the rings from the
// sun's side, stroke by stroke.
static int sun_is_up(float turn, float late) { // late: 0..1, how much later than the first
  float since = (saturn.T - T_PLANE) / .4f, far = clamp((.3f - turn) / 2.4f, 0, 1);
  return saturn.eye.z > 0 && since > .65f * far + .35f * late - .05f;
}

// ---- what lies across the grooves -----------------------------------------------
// Strokes that run along the rings do not tell how fast we fly over them. These things do.

// Moons pull at the edges of the rings, and the grooves next to them undulate. This is the radius
// that a place would have without it.
static float at_rest(float q, float turn) {
  float edge = q - B_OUT, gap = q - ENCKE, side = gap > 0 ? 1 : -1, past;
  if (fabsf(edge) < .05f) { // the broad ring's own: strongest where we fly over it
    if (saturn.eye.z < 0)   // from the dark side, far off and flat, it would only be a saw
      return q;
    float high = smooth(.05f, .01f, fabsf(edge)) * smooth(.75f, .25f, fabsf(turn + 1.35f));
    return q - high * (.0026f * sinf(83 * turn) + .0019f * sinf(131 * turn + 2));
  }
  // The small moon in the gap of the outer ring draws waves out of its edges, on one side of itself
  // out of the inner edge, on the other out of the outer one. They die away with the distance.
  past = side * (turn - PAN_TURN) * ENCKE;
  if (fabsf(gap) > .03f || past < 0)
    return q;
  float wave = smooth(0, .006f, past) * sinf(past * (TURN / .024f)) - .2f;
  return q - side * .0014f * wave * expf(-past / .13f) * smooth(.03f, .004f, fabsf(gap));
}

// Is it open there? In that gap, and in a narrow one near the outer edge. pixel: radii across the
// grooves
static int in_gap(float q, float pixel) {
  return (pixel < .006f && fabsf(q - ENCKE) < fmaxf(.5f * ENCKE_WIDE, .7f * pixel)) ||
         (pixel < .0016f && fabsf(q - 2.2648f) < fmaxf(.0008f, .6f * pixel));
}

// The shadow of a small body in the rings. The sun stands low, and so it reaches five of the body's
// radii far. r: that radius
static int in_long_shadow(float q, float turn, float q0, float turn0, float r) {
  float x = q * cosf(turn) - q0 * cosf(turn0), y = q * sinf(turn) - q0 * sinf(turn0);
  float along = -x * saturn.sun.z / r, across = y / r;
  return along > 0 && along * along + across * across < 1;
}

// Boulders too small to clear a gap open two short blades: one ahead of them and nearer to the
// planet, one behind and farther out, each with a bright bank of what was pushed aside.
typedef enum { NO_PROPELLER, BLADE, BANK, BOULDER, ITS_SHADOW } Propeller;

static Propeller propeller(float q, float turn, float pixel) {
  const float from = 2.046f, wide = .030f, cell = .043f; // radii; radii; radians
  int i = floori(turn / cell), j = floori((q - from) / wide);
  if (j < 0 || j > 4 || pixel > .0016f || rnd(i, j, 320) < .42f)
    return NO_PROPELLER;
  float size = lerp(.55f, 1, rnd(i, j, 321)) * smooth(.0016f, .0009f, pixel), r = .0011f * size;
  float q0 = from + (j + .5f + .5f * (rnd(i, j, 322) - .5f)) * wide,
        turn0 = (i + .5f + .16f * (rnd(i, j, 323) - .5f)) * cell;
  float x = (turn - turn0) * q, y = q - q0; // along the grooves, and outwards
  if (x * x + y * y < r * r)
    return BOULDER;
  if (in_long_shadow(q, turn, q0, turn0, r))
    return ITS_SHADOW;
  float u = (y > 0 ? -x : x) / (.040f * size); // from the boulder to the tip of the blade
  if (u < 0 || u > 1)
    return NO_PROPELLER;
  float half = .0017f * size * sqrtf(1 - u), bank = .0011f * size * (1 - u);
  float beside = fabsf(y) - .0026f * size - .0010f * u;
  if (fabsf(beside) < half)
    return BLADE;
  return beside > 0 && beside < half + bank && bank > .8f * pixel ? BANK : NO_PROPELLER;
}

// Some zones are clumpy: there strokes are short, and each has a tone of its own.
static int is_clumpy(float q) {
  static const float zone[][2] = {
      {1.572f, 1.602f}, {1.706f, 1.738f}, {1.900f, 1.950f}, {2.078f, 2.106f}, {2.166f, 2.192f}};
  int in = 0;
  for (int i = 0; i < COUNT(zone); i++)
    in += q > zone[i][0] && q < zone[i][1];
  return in;
}

// Dark spokes stand on the broad ring: fingers of raised dust, thin at both ends, that lean a
// little, alone or in groups. Each groove has its own piece of one, a stroke with round ends, here
// short and there long. As angles along the groove: least, the width of a stroke; round, how far
// its end draws back. 0: none; 1: its rim; 2: its middle
static int spoke(float q, float turn, int row, float least, float round) {
  static const float cell[2] = {.121f, .058f}, broad[2] = {.150f, .215f}, often[2] = {.55f, .80f};
  float far = rnd(row, 1, 306), longer = lerp(.78f, 1.75f, far * far * far),
        stray = rnd(row, 2, 306) - .5f;
  int dust = 0;
  for (int k = 0; k < 2; k++) {
    float at = (turn - (k ? .30f : .48f) * (q - 1.78f)) / cell[k];
    int i = floori(at), seed = 99 + 7 * k;
    float inner = 1.60f + .10f * rnd(i, 3, seed), outer = 1.81f + .11f * rnd(i, 4, seed);
    float group = k ? smooth(.42f, .52f, noise(i * .23f, 4.5f, 107)) : 1;
    if (q < inner || q > outer || rnd(i, 5, seed) > often[k] * group || rnd(row, i, 307) < .07f)
      continue;
    float along = (q - inner) / (outer - inner), middle = .5f + .20f * (rnd(i, 1, seed) - .5f);
    float half = broad[k] * (.75f + .5f * rnd(i, 2, seed)) * sinf(TURN / 2 * powf(along, .7f));
    half *= longer * cell[k];
    float beside = fabsf(at - i - middle - (.05f + .10f * longer) * stray) * cell[k] + round;
    if (half < 2.6f * least || beside > half)
      continue;
    if (beside < half - fmaxf(.30f * half, least))
      return 2;
    dust = 1;
  }
  return dust;
}

// ---- in the shadow of the globe -------------------------------------------------
// The edge of the shadow is torn along the grooves: the light reaches differently far in on each,
// first in a coat of half tone, then in a dim one. row: which groove; width of a stroke and how far
// its round end draws back are angles along it. 0: lit; 1, 2: the coats; 3: dark
static int into_shadow(float q, float turn, float middle, int row, float width, float round) {
  static const float least[3] = {-3, -1, 1}, more[3] = {5, 8, 13}; // reach, in widths
  V off, way = v3(-sinf(turn), cosf(turn), 0);
  if (light_left(middle, turn, &off) > .3f)
    return 0;
  // Where strokes run along the shadow it cuts them; else their ends are round.
  float into = dot(norm(off), way), across = smooth(.25f, .7f, fabsf(into));
  float at = lerp(q, middle, across), out = into > 0 ? across : -across;
  for (int i = 0; i < 3; i++) {
    float far = rnd(row, i, 311), reach = least[i] + more[i] * far * far;
    if (light_left(at, turn + out * (reach * width - round), &off) >= 0)
      return i;
  }
  return 3;
}

// Thin lines round the planet that come and go, and how much of a pixel they cover.
// pixel: its size in radii. lines: 0 those in the shadow, 1 those that shine against the light
static float thin_lines(float q, float turn, float pixel, int lines) {
  static const struct { float q, wide; } at[2][16] = {
      {{1.268f, .0020f}, {1.352f, .0014f}, {1.452f, .0030f}, {1.531f, .0040f}, {1.598f, .0016f},
       {1.683f, .0028f}, {1.722f, .0014f}, {1.808f, .0034f}, {1.874f, .0018f}, {1.947f, .0050f},
       {1.988f, .0020f}, {2.033f, .0040f}, {2.092f, .0018f}, {2.143f, .0030f}, {2.208f, .0024f},
       {2.266f, .0040f}},
      {{1.243f, .0020f}, {1.292f, .0024f}, {1.352f, .0014f}, {1.452f, .0036f}, {1.496f, .0018f},
       {1.529f, .0044f}, {1.588f, .0018f}, {1.634f, .0022f}, {1.718f, .0016f}, {1.955f, .0050f},
       {1.988f, .0024f}, {2.022f, .0036f}, {2.080f, .0014f}, {2.132f, .0016f}, {2.2125f, .0028f},
       {2.265f, .0016f}}};
  float most = 0;
  for (int i = 0; i < COUNT(at[0]); i++) {
    float beside = fabsf(q - at[lines][i].q);
    if (beside > .5f * at[lines][i].wide + 1.5f * pixel)
      continue;
    float there = smooth(.30f, .52f, ring_noise(turn, 7.7f * i, 2.2f, 102 + lines));
    float half = there * fmaxf(.5f * at[lines][i].wide, .6f * pixel);
    most = fmaxf(most, there > 0 ? clamp(.5f + (half - beside) / pixel, 0, 1) : 0);
  }
  return most;
}

// In the shadow the rings go on as dim bands of their own colours. A few thin lines still catch the
// light of the sunlit part. c: the colour by day
static V in_the_dark(V c, float q, float turn, float pixel) {
  c = add(mulv(c, v3(.185f, .122f, .175f)), v3(.045f, .022f, .080f));
  return mix(c, v3(.370f, .240f, .470f), .8f * thin_lines(q, turn, pixel, 0));
}

// ---- strokes round the planet ---------------------------------------------------
// The stroke at a place. 0: there is none, one sees through.
// behind: the colour of the globe, where it stands behind that place, or 0, 0, 0
static int ring_stroke(const Frame *f, float place, float turn, V behind, V *c) {
  float q = at_rest(place, turn);
  Ring part = ring_at(q);
  if (q < C_IN || q > A_OUT)
    return 0;
  Size size = size_at(f, q, turn);
  if (in_gap(q, size.across))
    return 0;
  const float most = .10f;
  int step = floori(size.wide), base = step;
  step = step_at(f, q, turn, size.wide, 0, fminf(ldexpf(1.4142f, step + 1), most));
  float width = fminf(ldexpf(1.4142f, step), most);
  float seen = fmaxf(ldexpf(1.4142f, step), RUSH * size.rush * size.across);
  float stretch = ldexpf(1.4142f, step_at(f, q, turn, size.stretch, 1, width));

  float t = q, row = row_middle(&t, width) / width;
  float middle = clamp(row * width, parts[part][0], parts[part][1]);
  float unit = middle / stretch; // s of one radian
  int clumpy = is_clumpy(middle);
  Stroke k = stroke_of(turn * unit, t, width, clumpy ? 9 : RING_LENGTH, TURN * unit, 1.1f, 300);

  // where strokes of two widths meet, both go by the row of the wider one, or chips would be left
  float wider = fminf(ldexpf(1.4142f, base + (size.wide - base > .66f)), most);
  float one = 2 * exp2f(size.wide + size.stretch) / middle; // a stroke's width, as an angle
  int shade = into_shadow(q, turn, middle, floori(middle / wider), one, k.round / unit);
  Groove g = groove_at(middle, seen);
  if (is_open(part, shade == 3 ? .5f : k.r, g)) {
    if (part != C_RING || behind.x <= 0 || saturn.eye.z < 0)
      return 0;
    // the globe behind it only shimmers through, or bright chips of it would lie about
    *c = mul(add(mulv(behind, v3(.20f, .13f, .20f)), v3(.085f, .045f, .160f)), k.ink);
    return 1;
  }
  if (clumpy)
    g.v += .36f * (k.r - .5f);
  // each stroke at its own moment; rows of a pixel or two together, or they would glitter
  float late = lerp(rnd(k.n, k.row, 305), .5f, smooth(.12f, .45f, size.across / width));
  if (sun_is_up(turn, late)) {
    int dusty = part == B_RING && !shade && width < .04f // else a spoke would be two or three rows
                    ? spoke(middle, turn, k.row, width / unit, k.round / unit)
                    : 0;
    *c = by_day(part, middle, k.r, g, dusty);
    Propeller p = part == A_RING ? propeller(q, turn, size.across) : NO_PROPELLER;
    if (p == ITS_SHADOW || (part == A_RING && in_long_shadow(q, turn, ENCKE, PAN_TURN, PAN)))
      *c = v3(.17f, .09f, .27f);
    else if (p != NO_PROPELLER)
      *c = p == BLADE ? v3(.27f, .16f, .38f) : v3(1, .97f, .90f);
    if (shade)
      *c = shade == 1   ? half_tone(*c)
           : shade == 2 ? shadow_tone(*c)
                        : in_the_dark(*c, q, turn, size.across);
  } else {
    *c = light_through(part, k.r, g);
    V shine = {1, .80f, .62f};
    if (behind.x > .45f) { // so bright, it shows through all but the dense ring
      static const float thin[N_PARTS] = {.55f, -9, .80f, .38f};
      float through = thin[part] - .7f * (g.v - .5f) + .24f * (k.r - .5f);
      if (through > .30f)
        *c = through > .62f ? behind
                            : add(mulv(behind, v3(.42f, .29f, .40f)), v3(.07f, .02f, .11f));
      shine = behind;
    }
    *c = mix(*c, shine, thin_lines(q, turn, size.across, 1));
  }
  if (k.gap)
    *c = mulv(*c, v3(.84f, .74f, .84f));
  *c = mul(*c, k.ink);
  return 1;
}

// ray: from the camera, 1 long along the way it looks
static V through_rings(const Frame *f, V ray) {
  V c, behind = {0, 0, 0}, way = norm(from_saturn(ray));
  V p = mad(saturn.eye, ray, -saturn.eye.z / ray.z);
  int globe = globe_colour(f, way, &behind);
  if (saturn.eye.z * ray.z < 0 && ring_stroke(f, hypotf(p.x, p.y), atan2f(p.y, p.x), behind, &c))
    return c;
  return globe ? behind : space_colour(f, way);
}

V paint_rings(const Frame *f, Spot *s) {
  s->glow = 1;
  // s->p lies on the upper left corner of its pixel; seen so flat, the half to its middle counts
  V to = in_saturn(sub(s->p, f->cam.o));
  V ray = mad(mul(to, 1 / dot(to, saturn.ahead)), sub(saturn.right, saturn.up), .5f / f->cam.f);
  V p = mul(in_saturn(sub(s->p, saturn.at)), 1 / saturn.r), sum = {0, 0, 0};
  // Far off and flat many grooves lie on one pixel: some of them are mixed.
  Size size = size_at(f, hypotf(p.x, p.y), atan2f(p.y, p.x));
  int n = size.across > .008f ? 8 : size.across > .0013f ? 4 : 1;
  for (int i = 0; i < n; i++)
    sum = add(sum, through_rings(f, mad(ray, size.over, ((i + .5f) / n - .5f) / f->cam.f)));
  return even(f, s, mul(sum, 1.f / n));
}

// ---- shapes ---------------------------------------------------------------------
V in_ring_plane(float q, float turn) {
  V d = add(mul(saturn.x, q * cosf(turn)), mul(saturn.y, q * sinf(turn)));
  return mad(saturn.at, d, saturn.r);
}

// How far out the sheet goes there: a pixel farther than the rings, so that the paint can mix them
// with what lies behind and their edge is no stair.
static float out_to(const Frame *f, int part, float turn) {
  float out = parts[part][1];
  if (part != A_RING)
    return out;
  float far = len(sub(v3(out * cosf(turn), out * sinf(turn), 0), saturn.eye));
  return out + fminf(size_at(f, out, turn).across, .25f * far);
}

// under: a second one just behind shuts the hairline cracks between triangles.
static void band(Frame *f, int part, int under) {
  enum { AROUND = 720 };
  const V up = saturn.z, o = {0, 0, 0}, down = mul(up, -.0015f * saturn.eye.z * saturn.r * under);
  float in = parts[part][0];
  Part ring = {.mat = RINGS, .id = part * 16};
  for (int i = 0; i < AROUND; i++) {
    float a = (i - AROUND / 2 + .37f * under) * TURN / AROUND, b = a + TURN / AROUND;
    V p = add(in_ring_plane(in, a), down), q = add(in_ring_plane(out_to(f, part, a), a), down),
      r = add(in_ring_plane(out_to(f, part, b), b), down), s = add(in_ring_plane(in, b), down);
    if (!seen(f, mul(add(p, r), .5f), len(sub(r, p))))
      continue;
    tri(f, p, q, r, up, up, up, o, o, o, ring);
    tri(f, p, r, s, up, up, up, o, o, o, ring);
  }
}

static int before_globe(V p) { // does the globe stand behind this place in the plane?
  V e = v3(saturn.eye.x, saturn.eye.y, saturn.eye.z / GLOBE_HIGH);
  V to = mul(in_saturn(sub(p, saturn.at)), 1 / saturn.r), way = sub(to, e);
  float u = clamp(-dot(e, way) / dot(way, way), 0, 1e6f);
  return u > 1 && len(mad(e, way, u)) < .995f;
}

enum { LINES = 540 }; // straight pieces of a line round the planet

// How far beside the outer edge of the rings a place lies in the picture, measured across that
// edge, in 1/1080 of the picture's height.
static float beside_edge(const Frame *f, V at, float turn) {
  V p = to_camera(f, at), a = to_camera(f, in_ring_plane(A_OUT, turn)),
    b = to_camera(f, in_ring_plane(A_OUT, turn + TURN / LINES));
  if (p.z < 1 || a.z < 1 || b.z < 1)
    return 1e6f;
  float dx = b.x / b.z - a.x / a.z, dy = b.y / b.z - a.y / a.z, x = p.x / p.z - a.x / a.z,
        y = p.y / p.z - a.y / a.z;
  return fabsf(x * dy - y * dx) / (hypotf(dx, dy) + 1e-9f) * f->cam.f / (f->cam.cy / 540);
}

// A straight piece of a line. colour: before the sky, and before the globe
static void piece_of_line(Frame *f, V a, V b, float width, const V *colour, float fade) {
  int over = before_globe(a);
  if (before_globe(b) != over) { // it crosses the edge of the globe: find the place
    V from = a, to = b;
    for (int i = 0; i < 8; i++) {
      V m = mul(add(from, to), .5f);
      if (before_globe(m) == over)
        from = m;
      else
        to = m;
    }
    line(f, a, from, width, colour[over], (Pen){.fade = fade});
    a = from;
    over = !over;
  }
  line(f, a, b, width, colour[over], (Pen){.fade = fade});
}

// Seen so flat that they are only a few pixels high, the rings are a line; in the plane itself a
// hair is left of them. It lies along the near side of their outer edge and goes where they have
// opened. (On the far side the sheet of the rings would leave only dashes of it.)
static void hair(Frame *f, const V *colour) {
  const float unit = f->cam.cy / 540;
  V off;
  for (int i = 0; i < LINES; i++) {
    float turn = i * TURN / LINES;
    V a = mix(in_ring_plane(A_OUT, turn), f->cam.o, .2f), // nearer than the sheet
      b = mix(in_ring_plane(A_OUT, turn + TURN / LINES), f->cam.o, .2f);
    float far = to_camera(f, mul(add(a, b), .5f)).z;
    int near_side = cosf(turn) * saturn.eye.x + sinf(turn) * saturn.eye.y > A_OUT;
    if (far < 1 || !near_side || light_left(A_OUT, turn, &off) < 0)
      continue;
    float open = smooth(4, 14, beside_edge(f, in_ring_plane(B_IN, turn), turn));
    if (open < 1)
      piece_of_line(f, a, b, 2.2f * unit * far / f->cam.f, colour, open);
  }
}

// Beyond the edge goes a thin ring of its own: strands of dust, bent by the small moons beside
// them. From far away they are one line; from close by one flies over each of them.
static void thin_ring(Frame *f, const V *colour) {
  static const struct { float q, wide, bend; } strand[] = {
      {2.3262f, .00100f, .0005f}, {2.3231f, .00028f, .0008f}, {2.3246f, .00042f, .0007f},
      {2.3282f, .00046f, .0008f}, {2.3309f, .00024f, .0009f}};
  const float unit = f->cam.cy / 540;
  V off, last = {0, 0, 0};
  for (int k = 0; k < COUNT(strand); k++) {
    // the first is whole, the others come and go, with ends that run out thin
    const int pieces = k ? 4 * LINES : LINES;
    for (int i = 0; i <= pieces; i++) {
      float turn = i * TURN / pieces, own = 9.1f * k;
      float q = strand[k].q + strand[k].bend * (sinf(17 * turn + own) + sinf(31 * turn + 2 * own));
      V p = in_ring_plane(q, turn), from = last;
      float far = to_camera(f, p).z, pixel = unit * far / f->cam.f;
      // far away its pieces are longer, or their joints would show as dots
      if (i && i % 4 && far > 1 && len(sub(p, from)) < 9 * pixel)
        continue;
      last = p;
      float there = k ? smooth(.36f, .50f, ring_noise(turn, own, 60, 101)) : 1;
      if (!i || far < 1 || there < .02f || light_left(q, turn, &off) < 0)
        continue;
      float wide = strand[k].wide * there * saturn.r;
      // so near the bright edge that it would only fray it, it goes
      float shows = smooth(2, 6, beside_edge(f, p, turn));
      if (k)
        shows *= smooth(0, 2, wide / pixel);
      if (shows > .02f)
        piece_of_line(f, from, p, fmaxf(wide, (k ? .7f : 1.1f) * pixel), colour, 1 - shows);
    }
  }
}

// ---- all of it ------------------------------------------------------------------
void rings(Frame *f) {
  for (int under = 0; under < 2; under++)
    for (int i = 0; i < N_PARTS; i++)
      band(f, i, under);
  const V dusk[2] = {{.36f, .235f, .345f}, {.30f, .17f, .32f}},
          day[2] = {{1, .90f, .80f}, {.56f, .34f, .50f}};
  float risen = smooth(T_PLANE - .30f, T_PLANE, saturn.T);
  V edge[2], thin[2];
  for (int i = 0; i < 2; i++) {
    edge[i] = mix(dusk[i], day[i], risen);
    thin[i] = mix(mul(dusk[i], .85f), mulv(day[i], v3(.90f, .80f, .98f)), risen);
  }
  // at first dark before the bright belts; soon wide enough for its own colour
  thin[1] = mix(thin[1], thin[0], smooth(T_PLANE + .05f, T_PLANE + .30f, saturn.T));
  hair(f, edge);
  thin_ring(f, thin);
}
