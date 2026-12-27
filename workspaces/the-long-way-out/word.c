// word.c: a wave comes in from the left in four bands, rises and curls round the last star: an "o".
// The sea behind it throws up n, d and a. All of it is strokes with a head that runs. See word.h.
#include "word.h"
#include "flight.h"
#include "story.h"

#define BAND 11.5f // the width of a band
enum { BANDS = 4 };
#define HALF (.5f * BANDS * BAND)
#define RING 61.f          // the middle line of a round letter
#define TALL (RING + HALF) // half the height of a small letter
#define GAP 17.f
#define LETTER (2 * TALL + GAP) // from one letter to the next

// The way of the wave: a line, a swell that turns up from it, and round the star.
#define LINE_Y (-47.f)
#define SWELL 165.f
#define SWELL_X (-192.75f) // where the swell begins; there it meets the ring without a corner
#define SWELL_Y (LINE_Y + SWELL)
#define SWELL_TURN 1.0216f // so far it turns, radians
#define MEET 2.5923f       // there the ring begins, as seen from the star
#define LINE_LONG 640.f    // of the line, from where the heads start

#define T_WAVE (T_BLAST + .6f)     // the heads start
#define T_REST (T_END - 1.7f)      // the water begins to calm down
#define D_TOP 180.f                // the stem of the d, above the star
#define LIFT 22.f                  // so high the big wave lifts a letter
#define HIGHEST (D_TOP + LIFT + 8) // nothing of the word is above this

static const V gold[BANDS] = { // from the outer band to the inner one
    {1, .925f, .745f},
    {.985f, .765f, .385f},
    {.955f, .555f, .270f},
    {.865f, .335f, .275f}};
static const V water[BANDS] = { // the same bands below the water line
    {.770f, .925f, .815f},
    {.350f, .755f, .685f},
    {.165f, .590f, .620f},
    {.100f, .410f, .520f}};
static const V sea[] = {{.220f, .640f, .600f},
                        {.125f, .490f, .545f},
                        {.090f, .370f, .480f},
                        {.100f, .265f, .435f},
                        {.105f, .185f, .375f}};

// The time of the water: it comes to rest with the film.
static float water_time(void) {
  float u = clamp((fly.T - T_REST) / (T_END - T_REST), 0, 1);
  return fly.T < T_REST ? fly.T : T_REST + (T_END - T_REST) * (u - .5f * u * u);
}

// How far a head has come that starts at T and needs so long for its way: fast, then a soft end.
static float head(float T, float seconds, float way) {
  float left = 1 - clamp((fly.T - T) / seconds, 0, 1);
  return left < 1 ? way * (1 - powf(left, 1.9f)) : -1e6f;
}

// A place on a band: which band and stroke, how far along, and -.5 to .5 across.
typedef struct {
  int band, id; // band -1: none
  float s, across;
} Place;
static const Place nowhere = {-1, 0, 0, 0};

static float cap(float across) { // how far a round end reaches there, beyond its middle
  return BAND * sqrtf(fmaxf(0, .25f - across * across));
}
static int before(float s, float end, float across) { // with a round head
  return s < end - .5f * BAND + cap(across);
}
// u: away from the middle of the four, towards the outer band
static Place on_bands(float u, float s, int id) {
  u += 1.5f * (noise(s * .021f + 60, id * 3.7f + 9, 830) - .5f); // drawn by hand
  if (fabsf(u) >= HALF)
    return nowhere;
  int k = (int)((HALF - u) / BAND);
  k = k > BANDS - 1 ? BANDS - 1 : k;
  return (Place){k, id + k, s, (u - HALF) / BAND + k + .5f};
}

static Place the_wave(float x, float y) {
  float dx = x - SWELL_X, dy = y - SWELL_Y, a = atan2f(dx, -dy);
  Place p = nowhere;
  if (x <= SWELL_X)
    p = on_bands(y - LINE_Y, LINE_LONG + x - SWELL_X, 0);
  else if (a <= SWELL_TURN && dy < 0)
    p = on_bands(SWELL - hypotf(dx, dy), LINE_LONG + a * SWELL, 0);
  if (p.band < 0 && x > SWELL_X) {
    float turn = MEET - atan2f(y, x); // clockwise
    turn += turn < 0 ? TURN : 0;
    p = on_bands(hypotf(x, y) - RING, LINE_LONG + SWELL_TURN * SWELL + turn * RING, 0);
  }
  float way = LINE_LONG + SWELL_TURN * SWELL + (TURN + .3f) * RING;
  return p.band >= 0 && before(p.s, head(T_WAVE + .09f * p.band, 1.8f, way), p.across) ? p
                                                                                       : nowhere;
}

// The parts of the other letters, x and y from the letter's middle.
static Place bow(float x, float y, float T, int id) { // round, from the right and clockwise
  float turn = -.2f - atan2f(y, x);
  turn += turn < 0 ? TURN : 0;
  Place p = on_bands(hypotf(x, y) - RING, turn * RING, id);
  return p.band >= 0 && before(p.s, head(T + .06f * p.band, .65f, TURN * RING + 20), p.across)
             ? p
             : nowhere;
}
static Place stem(float x, float y, float top, float T, int id) { // from its top down
  static const float lower[BANDS] = {0, 11, 14, 27}, foot[BANDS] = {0, 6, 0, 4}; // like organ pipes
  Place p = on_bands(-x, 0, id);
  if (p.band < 0)
    return p;
  p.s = top - lower[p.band] - y;
  float way = top - lower[p.band] + TALL - foot[p.band];
  return p.s > .5f * BAND - cap(p.across) &&
                 before(p.s, head(T + .06f * p.band, .5f, way), p.across)
             ? p
             : nowhere;
}
static Place arch(float x, float y, float T, int id) { // the n: up, over and down again
  static const float foot[BANDS] = {0, 5, 2, 7};
  float bend = (.5f * TURN) - atan2f(y, x);
  Place p = y > 0   ? on_bands(hypotf(x, y) - RING, TALL + bend * RING, id)
            : x < 0 ? on_bands(-x - RING, TALL + y, id)
                    : on_bands(x - RING, TALL + (.5f * TURN) * RING - y, id);
  if (p.band < 0 || y < -TALL + foot[p.band] + .5f * BAND - cap(p.across))
    return nowhere;
  return before(p.s, head(T + .06f * p.band, .8f, 2 * TALL + (.5f * TURN) * RING + 20), p.across)
             ? p
             : nowhere;
}

// ---- the water ------------------------------------------------------------------
static float big_wave(float x, float wide) { // 0..1: the one that runs through the word
  float at = -520 + 640 * (fly.T - T_SWELL), off = (x - at) / wide;
  return expf(-off * off);
}
static float water_line(float x) {
  return -30 + 5 * sinf(x * .017f - water_time() * 2) +
         2.5f * sinf(x * .041f + water_time() * 1.3f) + 34 * big_wave(x, 120);
}
static float lifted(float x) {
  return LIFT * big_wave(x, 150);
}

static Place the_letters(float x, float y) {
  if (x < TALL || x > 3 * LETTER + TALL + 10)
    return nowhere;
  int i = (int)((x - TALL - .5f * GAP) / LETTER); // 0 n, 1 d, 2 a
  i = i > 2 ? 2 : i;
  float mid = (i + 1) * LETTER;
  x -= mid, y -= lifted(mid);
  if (i == 0)
    return arch(x, y, T_WAVE + .75f, 10);
  float T = T_WAVE + (i == 1 ? 1 : 1.3f);
  Place p = stem(x - RING, y, i == 1 ? D_TOP : 90, T + .20f, 14 + 8 * i);
  return p.band >= 0 ? p : bow(x, y, T, 10 + 8 * i);
}

// ---- how it is painted ------------------------------------------------------------
static V stroke_on(V c, float s, float across, int id, float length) {
  Stroke k = stroke_of(s + 2000, (id + 4.5f + across) * BAND, BAND, length, 0, .8f, 831);
  c = mix(c, k.r > .5f ? v3(1, .965f, .84f) : v3(.48f, .13f, .24f), .26f * fabsf(k.r - .5f));
  if (k.gap)
    c = mix(c, v3(.20f, .08f, .24f), .22f);
  return mul(c, k.ink);
}

// Five long strokes of the sea that run on before the feet of the letters.
static V sea_strokes(float x, float y, V c) {
  for (int n = 0; n < COUNT(sea); n++) {
    float mid = -75 - 12.5f * n + 5 * sinf(x * .013f + n * .9f - water_time() * 1.6f) +
                10 * big_wave(x, 130),
          s = x + 230 - 46 * n, across = (y - mid) / BAND;
    float way = 1150 + 60 * n;
    if (fabsf(across) > .5f || s < .5f * BAND - cap(across) ||
        !before(s, head(T_WAVE + .5f + .1f * n, 2.2f, way), across))
      continue;
    Stroke k = stroke_of(s + 700, (n + 4.5f + across) * BAND, BAND, 16, 0, .8f, 832);
    if (n < 1 || k.r > .22f)
      c = mul(sea[n], k.ink * lerp(.92f, 1.08f, k.r));
  }
  return c;
}

// ---- "powered by" -----------------------------------------------------------------
// One line letters on the back of the wave. Units: the height of an o, from the text's beginning.
#define TEXT_SIZE 21.f
#define TEXT_X (SWELL_X - 20 - 12.6f * TEXT_SIZE)
#define TEXT_Y (LINE_Y + HALF + 14)
#define PEN 2.5f // half its width
static float to_line(float x, float y, float x0, float y0, float x1, float y1) {
  x -= x0, y -= y0, x1 -= x0, y1 -= y0;
  float t = clamp((x * x1 + y * y1) / (x1 * x1 + y1 * y1), 0, 1);
  return hypotf(x - t * x1, y - t * y1);
}
static float powered_by(float x, float y) {           // how far the nearest line is
  static const float o[] = {0, 1.34f, 8.10f, 10.33f}; // round ones: p, o, d, b
  static const float e[] = {4.30f, 6.76f};
  static const float line[][4] = {{0, .5f, 0, -.55f}, // p
                                  {2.68f, 1, 3, 0},   // w
                                  {3, 0, 3.32f, 1},          {3.32f, 1, 3.64f, 0},
                                  {3.64f, 0, 3.96f, 1},      {4.30f, .5f, 5.30f, .5f}, // e
                                  {5.64f, 0, 5.64f, 1},                                // r
                                  {6.76f, .5f, 7.76f, .5f},                            // e
                                  {9.10f, 0, 9.10f, 1.6f},                             // d
                                  {10.33f, 0, 10.33f, 1.6f},                           // b
                                  {11.67f, 1, 12.12f, 0},                              // y
                                  {12.57f, 1, 11.91f, -.55f}};
  float d = 9;
  for (int i = 0; i < COUNT(o); i++)
    d = fminf(d, fabsf(hypotf(x - o[i] - .5f, y - .5f) - .5f));
  for (int i = 0; i < COUNT(e); i++) { // open at the lower right
    float u = x - e[i] - .5f, v = y - .5f;
    if (v > 0 || v < -.67f * u)
      d = fminf(d, fabsf(hypotf(u, v) - .5f));
    d = fminf(d, hypotf(u - .41f, v + .28f));
  }
  float u = x - 6.09f, v = y - .52f; // the arm of the r
  if (v > 0 && v > u)
    d = fminf(d, fabsf(hypotf(u, v) - .45f));
  d = fminf(d, hypotf(u - .32f, v - .32f));
  for (int i = 0; i < COUNT(line); i++)
    d = fminf(d, to_line(x, y, line[i][0], line[i][1], line[i][2], line[i][3]));
  return d;
}

static V the_text(float x, float y, V c) {
  float u = (x - TEXT_X) / TEXT_SIZE, v = (y - TEXT_Y) / TEXT_SIZE;
  float written = head(T_WAVE + .8f, 1.4f, 13.2f); // from left to right, as a hand does it
  if (u < -.3f || u > 13 || v < -.8f || v > 1.9f || u + .12f * v > written)
    return c;
  if (powered_by(u, v) * TEXT_SIZE > PEN)
    return c;
  Stroke k = stroke_of(x + 900, y + 90, 5, 6, 0, .6f, 833);
  return mul(v3(1, .955f, .845f), k.ink);
}

V word_glow(float x, float y, V c) {
  static const V ink[] = {{.215f, .650f, .610f}, {.950f, .565f, .300f}, {.850f, .375f, .290f}};
  int row = floori((-136 - y) / 15), i = floori(x / LETTER + .5f);
  if (row < 0 || row > 5 || i < 0 || i > 3)
    return c;
  float late = fly.T - T_WAVE - .25f * i - .07f * row, come = smooth(1.5f, 2.4f, late);
  float mid = i * LETTER + 26 * (rnd(i, row, 841) - .5f) +
              5 * sinf(water_time() * 1.1f + row * 1.7f + i),
        half = (62 - 7 * row) * lerp(.7f, 1.2f, rnd(row, i, 842)) * come;
  float u = fmaxf(fabsf(x - mid) - half, 0), v = y + 136 + 15 * (row + .5f);
  if (come <= .05f || hypotf(u, v) > 3.7f)
    return c;
  return mul(ink[row / 2], stroke_of(x + 900, y + 900, 7.4f, 7, 0, .5f, 843).ink);
}

// ---- gas before the feet ----------------------------------------------------------
// Heads of dark gas that the star's wave piles up. Some of them hide the feet of the letters.
// The outline of a head, q: from its middle, in radii. A round top; its sides run on steep, but
// never upright. 1 at the top.
static float head_of_gas(float q) {
  const float bend = .86f, there = .5103f; // here the circle ends and a straight side begins
  q = fabsf(q);
  return q < bend ? sqrtf(1 - q * q) : there - (q - bend) * bend / there;
}

static V foam(float x, float y, V c) {
  static const V ink[] = {
      {.085f, .085f, .250f}, {.090f, .115f, .300f}, {.080f, .150f, .335f}, {.080f, .215f, .380f}};
  const float wide = 92;
  float rough =
      9 * noise(x * .045f + 90, y * .045f + 90, 844) + 4 * noise(x * .12f + 90, y * .12f + 90, 845);
  y += 260 * powf(1 - clamp((fly.T - T_BLAST - .2f) / 2.4f, 0, 1), 2);
  if (y > -40)
    return c;
  Stroke k = stroke_of(x + 3000, 1.5f * y + 14 * noise(x * .02f + 90, y * .02f + 90, 835) + 2000,
                       13, 5, 0, .8f, 836);
  for (int row = 3; row >= 0; row--) { // from the front one to the back
    int at = floori(x / wide + .5f * row);
    // Of the heads that cover this place the lowest is the front one. Where there is none, the row
    // is an even bank.
    float bank = -178 - 34 * row + rough - 7, top = bank, mx = x, my = y, mr = 60, lowest = 1e6f;
    for (int n = at - 2; n <= at + 2; n++) {
      float r = lerp(44, 88, rnd(n, row, 837)), u = (n - .5f * row + rnd(n, row, 838)) * wide;
      float high = -128 + 66 * powf(rnd(n, row, 839), 1.5f) - 40 * row - (u < -90 ? 24 : 0);
      float edge = high - r + r * head_of_gas((x - u) / r) + rough - 7;
      if (y <= edge && high < lowest)
        lowest = high, top = edge, mx = u, my = high - r, mr = r;
    }
    if (y > top)
      continue;
    float u = (k.s - 3000 - mx) / mr, v = clamp((y - my) / mr, -1, 1);
    float lit = .55f * v - .30f * u + .5f * (k.r - .5f) - .10f * row;
    if (top - y < 2.4f && v > .25f && noise(x * .03f + 90, row * 5 + 9, 840) > .46f)
      return row < 2 ? v3(.30f, .66f, .62f) : v3(.24f, .52f, .58f);
    c = mul(ink[(int)clamp(2 + 2.4f * lit, 0, COUNT(ink) - 1)], k.ink);
    // the light of the letters bends over the head and ends at its rim
    float down = 14 * (1 - head_of_gas((x - mx) / mr));
    if (top - y < 6)
      return c;
    return word_glow(x, y - 4 + down + 6 * (rnd((int)mr, row, 846) - .5f), c);
  }
  return c;
}

int word_covers(float x, float y) {
  return x < 3 * LETTER + TALL + 20 && y < (fabsf(x - 2 * LETTER - RING) < 36 ? D_TOP + 15 : 100) &&
         (x > -110 || y < 40);
}

static V one_point(float x, float y, V c) {
  Place p = the_wave(x, y);
  if (p.band < 0)
    p = the_letters(x, y);
  if (p.band >= 0) {
    float ragged = 5 * (rnd(p.id, 3, 834) - .5f);
    int wet = (p.id > 3 || p.s > LINE_LONG + SWELL_TURN * SWELL) && y < water_line(x) + ragged;
    c = stroke_on(wet ? water[p.band] : gold[p.band], p.s, p.across, p.id, 8);
  }
  c = sea_strokes(x, y, c);
  c = the_text(x, y, c);
  return foam(x, y, c);
}

V word_colour(float x, float y, float pixel, V c) {
  if (fly.T < T_BLAST || y > HIGHEST)
    return c;
  V sum = {0};
  for (int i = 0; i < 4; i++) // four points of the pixel, for clean edges
    sum = add(sum, one_point(x + (i % 2 - .5f) * .5f * pixel, y + (i / 2 - .5f) * .5f * pixel, c));
  return mul(sum, .25f);
}
