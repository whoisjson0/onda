// marks.c: what every age leaves on the south face of the stone. x to the right, y up from its
// foot, metres.
#include "stone.h"

static float seg(float x, float y, float ax, float ay, float bx, float by) { // distance from a line
  float dx = bx - ax, dy = by - ay, k = clamp(((x - ax) * dx + (y - ay) * dy) / (dx * dx + dy *
      dy + 1e-9f), 0, 1);
  dx = x - ax - k * dx;
  dy = y - ay - k * dy;
  return sqrtf(dx * dx + dy * dy);
}
static float ringed(float x, float y, float cx, float cy, float r) { // distance from a circle
  return fabsf(sqrtf((x - cx) * (x - cx) + (y - cy) * (y - cy)) - r);
}
static float born(float bar, float beat, float takes) { return clamp((now.T - at(bar,
    beat)) / takes, 0, 1); }

// ---- one shape each: distance from its line, or less than 0 inside ------------------------------
float hand_shape(float x, float y) {
  static const float finger[5][5] = {{-.060f, .03f, -.115f, .185f, .024f},
      {-.024f, .06f, -.040f, .245f, .025f}, {.018f, .06f, .030f, .255f, .025f},
                                     {.056f, .04f, .095f, .215f, .023f},
                                         {.05f, -.05f, .165f, .035f, .026f}};
  float d = sqrtf(x * x * 1.15f + (y + .02f) * (y + .02f)) - .098f;
  for (int i = 0; i < 5; i++)
    d = fminf(d, seg(x, y, finger[i][0], finger[i][1], finger[i][2], finger[i][3]) - finger[i][4]);
  return d;
}
static float spiral(float x, float y, float k) { // k: how much of it is cut
  float r = sqrtf(x * x + y * y), turn = atan2f(y, x) / 6.28319f + .5f, least = 9;
  for (int i = 0; i < 4; i++) {
    float t = i + turn;
    if (t < 3.3f * k)
      least = fminf(least, fabsf(r - .012f - .066f * t));
  }
  return least;
}
static float runes(float x, float y, float k) { // seven signs in a bow; x, y from its middle
  static const float rune[7][3][4] = {
      {{0, 0, 0, 1}, {0, 1, .5f, .7f}, {0, .62f, .5f, .32f}},
          {{0, 0, 0, 1}, {0, 1, .5f, .62f}, {.5f, .62f, .5f, 0}},
          {{.1f, 0, .1f, 1}, {.1f, .8f, .55f, .5f}, {.55f, .5f, .1f, .25f}},
      {{.05f, 0, .05f, 1}, {.05f, 1, .5f, .72f}, {.05f, .7f, .5f, .42f}},
          {{0, 0, 0, 1}, {0, 1, .45f, .74f}, {0, .5f, .5f, 0}},
          {{.5f, 1, .05f, .5f}, {.05f, .5f, .5f, 0}, {.5f, 0, .5f, .01f}},
      {{.28f, 0, .28f, 1}, {.28f, 1, 0, .66f}, {.28f, 1, .56f, .66f}}};
  float u = atan2f(x, y) / .178f + 3.5f, r = sqrtf(x * x + y * y);
  int i = floori(u);
  if (i < 0 || i > 6 || i >= 7 * k || fabsf(r - 1.02f) > .16f)
    return 9;
  float px = (u - i) * .178f * 1.02f, py = r - .94f, least = 9;
  for (int j = 0; j < 3; j++)
    least = fminf(least, seg(px, py, .04f + .17f * rune[i][j][0], .165f * rune[i][j][1],
        .04f + .17f * rune[i][j][2], .165f * rune[i][j][3]));
  return least;
}
static float cross_(float x, float y) { // its arms widen to their ends
  float wide = .020f + .055f * fabsf(y), tall = .020f + .10f * fabsf(x);
  float a = fmaxf(fabsf(x) - wide, fabsf(y + .02f) - .21f),
      b = fmaxf(fabsf(y - .045f) - tall, fabsf(x) - .135f);
  return fminf(a, b);
}
static float date(float x, float y) { // 1683, .15 high
  float d = fminf(seg(x, y, .035f, 0, .035f, .15f), seg(x, y, .010f, .12f, .035f, .15f));
  d = fminf(d, fminf(ringed(x, y, .130f, .045f, .040f), seg(x, y, .092f, .055f, .140f, .152f)));
  d = fminf(d, fminf(ringed(x, y, .240f, .042f, .040f), ringed(x, y, .240f, .114f, .032f)));
  if (x > .335f || (x > .29f && (y > .125f || y < .025f)))
    d = fminf(d, fminf(ringed(x, y, .335f, .042f, .040f), ringed(x, y, .335f, .114f, .034f)));
  return d;
}

// ---- sprayed from 93.6 to 95.3 with one swing of the arm: a wave that curls over twice ----------
enum { WAVE = 44 };
static V wave_at(float k) { // k: 0 where it begins, 1 where it ends
  float a = 14.6f * k - .9f, high = .040f + .034f * smooth(0, .35f, k) + .075f * smooth(.62f,
      .95f, k);
  return v3(.03f + .083f * a - 1.25f * high * sinf(a),
      .515f - high * cosf(a) + .10f * smooth(.70f, 1, k), 0);
}
static float sprayed(float T) { return clamp((T - 93.6f) / 1.7f, 0, 1); }
static float wave_line(float x, float y, float k) { // distance from what is there of it
  float least = 9;
  V a = wave_at(0);
  for (int i = 1; i <= WAVE && i <= WAVE * k + 1; i++) {
    V b = wave_at(fminf(k, (float)i / WAVE));
    least = fminf(least, seg(x, y, a.x, a.y, b.x, b.y));
    a = b;
  }
  return least;
}
void stone_spray_at(float T, float *x, float *y) {
  V p = wave_at(sprayed(T));
  *x = p.x;
  *y = p.y;
}

// ---- the plate: the film's credit, engraved ----------------------------------------------------
#define PLATE_X .10f // its middle
#define PLATE_Y 1.10f
#define PLATE_W .92f // half its size
#define PLATE_H .405f

// Letters 1 high, as wide as each needs, their lines round where a pen would go round. Distance
// from the middle of the line
static float arc(float x, float y, float cx, float cy, float r, float from, float to) { // degrees
  float half = (to - from) * .00872665f, mid = (from + to) * .00872665f;
  float u = x - cx, v = y - cy, a = u * cosf(mid) + v * sinf(mid),
      b = v * cosf(mid) - u * sinf(mid);
  if (fabsf(atan2f(b, a)) <= half)
    return fabsf(sqrtf(u * u + v * v) - r);
  a -= r * cosf(half), b = fabsf(b) - r * sinf(half);
  return sqrtf(a * a + b * b);
}
static float bowl(float x, float y, float from, float to, float straight) { // of B, D, P and R
  float r = (to - from) / 2;
  return fminf(arc(x, y, straight, from + r, r, -90, 90),
      fminf(seg(x, y, 0, from, straight, from), seg(x, y, 0, to, straight, to)));
}
static float letter(int which, float x, float y) {
  float stem = seg(x, y, 0, 0, 0, 1);
  if (which == 'A')
    return fminf(fminf(seg(x, y, 0, 0, .37f, 1), seg(x, y, .37f, 1, .74f, 0)),
        seg(x, y, .125f, .33f, .615f, .33f));
  if (which == 'B')
    return fminf(stem, fminf(bowl(x, y, 0, .54f, .30f), bowl(x, y, .54f, 1, .28f)));
  if (which == 'C')
    return fminf(seg(x, y, 0, .36f, 0, .64f), fminf(arc(x, y, .36f, .64f, .36f, 28, 180),
        arc(x, y, .36f, .36f, .36f, 180, 332)));
  if (which == 'D')
    return fminf(fminf(stem, seg(x, y, .68f, .40f, .68f, .60f)),
        fminf(fminf(seg(x, y, 0, 0, .28f, 0), seg(x, y, 0, 1, .28f, 1)),
        fminf(arc(x, y, .28f, .60f, .40f, 0, 90), arc(x, y, .28f, .40f, .40f, -90, 0))));
  if (which == 'E')
    return fminf(fminf(stem, seg(x, y, 0, .52f, .44f, .52f)),
        fminf(seg(x, y, 0, 0, .52f, 0), seg(x, y, 0, 1, .52f, 1)));
  if (which == 'J')
    return fminf(seg(x, y, .46f, .24f, .46f, 1), arc(x, y, .22f, .24f, .24f, 195, 360));
  if (which == 'N')
    return fminf(fminf(stem, seg(x, y, .68f, 0, .68f, 1)), seg(x, y, 0, 1, .68f, 0));
  if (which == 'O')
    return fabsf(seg(x, y, .38f, .38f, .38f, .62f) - .38f);
  if (which == 'R')
    return fminf(fminf(stem, bowl(x, y, .46f, 1, .30f)), seg(x, y, .30f, .46f, .60f, 0));
  if (which == 'S')
    return fminf(arc(x, y, .285f, .74f, .26f, 25, 262), arc(x, y, .285f, .25f, .25f, -158, 82));
  if (which == 'T')
    return fminf(seg(x, y, 0, 1, .64f, 1), seg(x, y, .32f, 1, .32f, 0));
  if (which == 'W')
    return fminf(fminf(seg(x, y, 0, 1, .27f, 0), seg(x, y, .27f, 0, .52f, .86f)),
        fminf(seg(x, y, .52f, .86f, .77f, 0), seg(x, y, .77f, 0, 1.04f, 1)));
  return fminf(fminf(seg(x, y, 0, 1, .34f, .46f), seg(x, y, .68f, 1, .34f, .46f)),
      seg(x, y, .34f, .46f, .34f, 0)); // Y
}
// Each letter and where its box begins, in letter heights: spaced by eye, not by a rule
static const float CREATED_BY[9][2] = {{'C', 0}, {'R', 1.13f}, {'E', 2.13f}, {'A', 2.98f},
    {'T', 3.96f}, {'E', 5.04f}, {'D', 5.98f}, {'B', 7.76f}, {'Y', 8.66f}};
#define WIDE_1 9.34f
#define HIGH_1 .130f
static const float JASON_W[6][2] = {{'J', 0}, {'A', .67f}, {'S', 1.62f}, {'O', 2.42f},
    {'N', 3.49f}, {'W', 4.80f}};
#define WIDE_2 5.84f
#define HIGH_2 .252f

// Less than 0 in the cut. x, y from the middle of the plate
static float credit(float x, float y) {
  float d = 9;
  if (y > .115f) {
    float u = x / HIGH_1 + WIDE_1 / 2, v = (y - .160f) / HIGH_1;
    for (int i = 0; i < 9; i++)
      if (u > CREATED_BY[i][1] - .2f && u < CREATED_BY[i][1] + 1)
        d = fminf(d, letter((int)CREATED_BY[i][0], u - CREATED_BY[i][1], v));
    return d * HIGH_1 - .0100f;
  }
  if (y > -.235f) {
    float u = x / HIGH_2 + WIDE_2 / 2, v = (y + .190f) / HIGH_2;
    for (int i = 0; i < 6; i++)
      if (u > JASON_W[i][1] - .2f && u < JASON_W[i][1] + 1.3f)
        d = fminf(d, letter((int)JASON_W[i][0], u - JASON_W[i][1], v));
    return d * HIGH_2 - .0205f;
  }
  if (fabsf(x) < .30f) // a small wave below the name
    d = fabsf(y + .291f - .012f * sinf(x * 52.36f)) * .85f - .0042f * smooth(.30f, .16f, fabsf(x));
  return d;
}
static float framed(float x, float y) { // the fine line round it, its corners cut in small bows
  float ax = fabsf(x) - (PLATE_W - .050f), ay = fabsf(y) - (PLATE_H - .050f);
  float bow = sqrtf(ax * ax + ay * ay) - .062f;
  return fabsf(bow < 0 || (ax > -.062f && ay > -.062f) ? bow : fmaxf(ax, ay)) - .0042f;
}
static float engraved(float x, float y) { return fminf(credit(x, y), framed(x, y)); }

static V plate(V c, float x, float y, int *flat) {
  float px = x - PLATE_X, py = y - PLATE_Y, ax = fabsf(px), ay = fabsf(py), run = now.run;
  if (ax > PLATE_W + .05f || ay > PLATE_H + .05f)
    return c;
  if (ax > PLATE_W || ay > PLATE_H) { // its shadow on the stone, below and to the left
    float left = -PLATE_W - px, below = -PLATE_H - py, out = fmaxf(left, below);
    return px < PLATE_W - .03f && py < PLATE_H - .03f && out < .034f ? mul(c, out < .018f ? .42f
        : .62f) : c;
  }
  *flat = 2;
  const V cut = v3(.17f, .08f, .11f);
  if (py > PLATE_H - .013f || px > PLATE_W - .012f)
    return v3(1.12f, .98f, .66f); // the edge that has the light
  if (py < .015f - PLATE_H || px < .013f - PLATE_W)
    return v3(.46f, .28f, .15f);
  // brass: brushed along, a paler sheen across it, darker towards the lower left
  float brushed = noise(px * 3 + 60, py * 70 + 60, 534) - .5f,
      sheen = px * .55f + py * 1.0f + .10f * brushed;
  V brass = sheen > .10f && sheen < .30f ? v3(1, .81f, .41f) : sheen < -.38f + .1f * brushed
      ? v3(.80f, .56f, .23f) : v3(.91f, .69f, .29f);
  // ten thousand winters: green in the corners
  float corner = (PLATE_W - ax) + 1.5f * (PLATE_H - ay) + .22f * (noise(x * 9 + 60, y * 9 + 60,
      535) - .5f) + .08f * (noise(x * 31 + 60, y * 31 + 60, 536) - .5f);
  if (corner < .20f)
    brass = mix(brass, v3(.42f, .66f, .48f), corner < .11f ? .62f : .34f);
  if (now.T > 100) // a glint runs over it when the lens has come to rest, a fainter one later
    for (int i = 0; i < 2; i++) {
      float at_ = lerp(-1.45f, 1.45f, i ? (run + 12.6f) / .9f : (run + 15.1f) / 1.2f);
      float off = fabsf(px + .45f * py - at_ + .05f * (noise(py * 34 + 60, 4.5f, 537) - .5f));
      if (off < .10f || (off > .135f && off < .16f))
        brass = mix(brass, v3(1.16f, 1.02f, .72f), (off < .10f ? .62f : .45f) * (i ? .5f : 1));
    }
  float bx = ax - (PLATE_W - .050f), by = ay - (PLATE_H - .050f), bolt = sqrtf(bx * bx + by * by);
  if (bolt < .034f) { // round heads, each with its own light and shade
    float sx = px > 0 ? bx : -bx, sy = py > 0 ? by : -by, lit = (sx * .6f + sy * .8f) / .034f;
    return bolt > .029f ? v3(.36f, .20f, .13f) : lit > .42f ? v3(1.16f, 1.02f, .72f) : lit > -.25f
        ? v3(.88f, .64f, .27f) : v3(.60f, .38f, .17f);
  }
  float d = engraved(px, py);
  if (d < 0) // a cut with two walls: the upper one dark, the lower one has a little light
    return engraved(px + .003f, py - .007f) < 0 ? cut : v3(.42f, .23f, .14f);
  // its lower lip shines
  return engraved(px - .003f, py + .0075f) < 0 ? v3(1.14f, .98f, .62f) : brass;
}

// ---- all of them --------------------------------------------------------------------------------
// Worn away at random spots, the more the older it is
static int kept(float x, float y, float wear) { return noise(x * 9 + 60, y * 9 + 60,
    513) * .7f + .3f * noise(x * 27 + 60, y * 27 + 60, 514) > wear; }

// Cut into the stone: dark, with a bright lower lip. d: from the line, e: the same a little higher
static V groove(V c, float d, float e, float half) { return d < half ? mul(c, .46f) : e < half
    ? mix(c, v3(1, 1, 1), .55f) : c; }

// Ice flowers: fine needles that point inwards from the edge of the face, with side needles; 0 on
// the middle line of one, 1 between them
static float needle_at(float x, float y) {
  float dx = x - .1f, dy = (y - 1.0f) * 1.3f, r = sqrtf(dx * dx + dy * dy), a = atan2f(dy, dx) * 9;
  float bent = .5f * noise(x * 6 + 60, y * 6 + 60, 530);
  float long_ = fabsf(2 * noise(a * 2.2f + bent + 40, r * 1.6f + 40, 531) - 1);
  float cross__ = fabsf(2 * noise(a * 1.3f + r * 21 + 60, r * 17 - a + 60, 532) - 1);
  return fminf(1.5f * long_, .35f + 1.1f * cross__);
}
// In one layer of frost: deep 0 at its tips, 1 where it leaves the stone bare again
static V frosted(V c, float x, float y, float deep, int *flat) {
  float n = needle_at(x, y), full = smooth(0, .45f, deep) * smooth(1, .6f, deep);
  if (n > .10f + .50f * full)
    return c;
  *flat = 1;
  return n < .05f + .10f * full ? v3(.88f, 1.02f, 1.20f) : mix(c, v3(.50f, .70f, 1.02f), .75f);
}

// How far the frost has come over the face, and how far in from its edge a place lies
static float rime(float x, float y) {
  float in = fminf(fminf((x + 1.35f) * .8f, (1.42f - x) * .8f),
      fminf((y - .12f) * .9f, (1.98f - .34f * (x + .4f) - y) * .9f));
  float needle = fabsf(2 * noise(x * 5 + y * 2.4f + 50, y * 5 - x * 2.4f + 50,
      516) - 1) * .22f + .12f * noise(x * 19 + 50, y * 19 + 50, 517);
  return clamp(in, 0, 1) + needle - .06f;
}

V stone_marks(V c, float x, float y, float jn, int *flat) {
  const float up = .017f, side = -.008f;
  float T = now.T, k, rimed = rime(x, y);
  if (T < 20)
    return c;
  // each layer goes under the needles of its own frost, which leave the face bare behind them
  float old = T < 60 ? 0 : 1.5f * smooth(114.4f, 116.1f, T);
  // the last frost waits at the rim while the names are read, then it blooms over all
  float young = T < 60 ? 0 : .17f * smooth(115.4f, 116.3f, T) + 1.55f * smooth(117.35f, 118.5f, T);
  if (T > 60 && fabsf(x - PLATE_X) < PLATE_W + .05f && fabsf(y - PLATE_Y) < PLATE_H + .05f)
    young -= .17f * smooth(115.4f, 116.3f, T) * smooth(117.7f, 117.35f, T); // off the plate
  if (rimed > old || old <= 0) {
    k = born(12, 1, .12f); // a hand in ochre
    if (k > 0 && hand_shape((x + .92f + .12f * (y - .38f)) / .92f,
        (y - .38f) / .92f) < .006f * k + .008f * jn &&
        kept(x, y, .15f + .08f * smooth(28, 100, T)))
      c = v3(.90f, .42f, .13f), *flat = 1;
    k = born(13, 3, .5f); // a spiral
    if (k > 0 && fabsf(x + .30f) < .24f && fabsf(y - .44f) < .24f && kept(x, y, .15f))
      c = groove(c, spiral((x + .30f) / .78f, (y - .44f) / .78f, k),
          spiral((x + .30f + side) / .78f, (y - .44f - up) / .78f, k), .019f);
    k = born(17, 1, .6f); // runes
    if (k > 0 && y > 1.2f && kept(x, y, .14f))
      c = groove(c, runes(x + .46f, y - .57f, k), runes(x + .46f + side, y - .57f - up, k), .0125f);
    // the cross and the year give way to the plate
    if (born(21, 1, .1f) > 0 && T < at(31, 1) && fabsf(x - .36f) < .2f && kept(x, y, .11f))
      c = groove(c, cross_((x - .36f) / .78f, (y - 1.50f) / .78f),
          cross_((x - .36f + side) / .78f, (y - 1.50f - up) / .78f), 0);
    if (born(26, 1, .1f) > 0 && T < at(31, 1) && fabsf(x - .78f) < .3f) // the year
      c = groove(c, date((x - .60f) / .98f, (y - 1.43f + .16f * (x - .60f)) / .98f),
          date((x - .60f + side) / .98f, (y - 1.43f + .16f * (x - .60f) - up) / .98f), .0115f);
  } else if (rimed > old - .34f)
    c = frosted(c, x, y, (old - rimed) / .34f, flat);
  k = sprayed(T);
  if (k > 0 && T < 114 && y < .95f && x > -.2f && kept(x, y, .9f * smooth(103, 113.5f, T))) {
    float d = wave_line(x, y, k), speck = noise(x * 70 + 60, y * 70 + 60, 515);
    if (d < .026f || (d < .046f && speck > .74f))
      c = d < .010f ? v3(1.10f, .36f, .70f) : v3(1.06f, .16f, .55f), *flat = 1;
  }
  // The names go last: hoar frost grows over them in needles from the edges, and when it lies on
  // all of them the wind takes it off in streaks. Below it the stone is bare
  if (T >= at(31, 1) && (young <= 0 || rimed > young - .22f))
    c = plate(c, x, y, flat);
  if (young > 0) {
    float deep = (young - rimed) / .75f, wind = noise(x * 1.1f - 5 * T + 900, y * 13 + 60, 533);
    if (deep > 0 && deep < 1 && wind > 1.5f * smooth(.45f, 1, deep) - .25f)
      c = frosted(c, x, y, .62f * deep, flat);
  }
  return c;
}
