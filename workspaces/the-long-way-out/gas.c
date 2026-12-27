// gas.c: smoke as a fluid, see gas.h.
//
// Every point of a sheet carries its spin, how much smoke there is, how hot it is and a dye that
// shows the folds. One step:
//   1. the wind follows from the spin of all points: laplace(psi) = -spin, it blows along the lines
//      of equal psi. To that comes the wind away from hot smoke that swells: laplace(phi) = growth;
//   2. the engines, heat, weight and small whirls of its own change what the points carry;
//   3. the wind carries all of it on, and the strokes too.
#include "gas.h"
#include "flight.h"
#include <string.h>

enum { NX = GAS_X, NY = GAS_Y, LANES = 8 }; // row 1 is the ground, row 0 mirrors row 2
#define TURN 6.28319f
#define PICTURE (1 / 24.f) // seconds
#define T_LAST 14.8f // until here the nozzles feed the sheets
#define TRENCH 24.3f // metres from the middle of the pad to the two ends of its trench

// Few metres from point to point while the smoke is small, more when it spreads, few again as we
// come near; the last grid rises with the rocket and reaches so far below its nozzles.
static const struct { float from, cell; int cols; float below; int steps; } grids[] = {
    {T_FIRE, .3125f, 512, 0, 3}, {4.5f, .5f, 1024, 0, 1},
    {11.25f, .25f, 512, 124, 1}, {13.25f, .125f, 512, 62, 1}};
enum { GRIDS = sizeof grids / sizeof *grids };

typedef struct { float spin, smoke, heat, dye; } Lot;
typedef struct { float u, v; } Wind; // to the right and up, metres a second

Shine shine[SHEETS][GAS_POINTS];
Sheet sheet[SHEETS];
Grid grid;
static Lot air[SHEETS][NY][NX], next[NY][NX];
static Wind wind[SHEETS][NY][NX];
static float re[NY][NX], im[NY][NX]; // the two sheets, on their way through solve()
static float step;                   // seconds
static int stocked; // the sheets hold smoke in stock, which nobody sees swell
static float squeeze; // how much of the space between the two flames we see, 1: from the west

static float place_x(int i) { return grid.left + i * grid.cell; }
static float place_y(int j) { return grid.low + (j - 1) * grid.cell; }

float seen_from(float T) {
  Flight at = flight_at(T);
  V o = camera_place(T);
  return atan2f(dot(o, at.steady_south), dot(o, at.steady_back));
}

// How far the sun stands to the left behind the smoke, radians.
static float sun_at_left(float T) {
  Flight at = flight_at(T);
  return atan2f(-dot(at.sun, at.steady_south), -dot(at.sun, at.steady_back)) - seen_from(T);
}

// The smallest fold we draw, metres: about 13 lines of a picture 1080 lines high. So the smoke is
// as rough to the eye when it is far as when it is near. The first small puffs have smaller ones.
static float fold_size(float T) {
  float far = lerp(3.2f, 2.2f, smooth(5, 10, T)) * lerp(.4f, 1, smooth(2.8f, 5.2f, T));
  return far * lerp(1, .42f, smooth(10, 13.8f, T));
}

static float rough(float x, float y, int seed) { // as noise(), but looked up. It repeats after 256
  static float chance[256][256];
  if (chance[0][0] == 0)
    for (int j = 0; j < 256; j++)
      for (int i = 0; i < 256; i++)
        chance[j][i] = rnd(i, j, 29);
  int i = floori(x), j = floori(y);
  float u = x - i, v = y - j;
  u *= u * (3 - 2 * u), v *= v * (3 - 2 * v);
  i += 67 * seed, j += 151 * seed;
  const float *a = chance[j & 255], *b = chance[(j + 1) & 255];
  return lerp(lerp(a[i & 255], a[(i + 1) & 255], u), lerp(b[i & 255], b[(i + 1) & 255], u), v);
}

// ---- heads ----------------------------------------------------------------------
// What makes smoke heavy are its heads: lumps of all sizes that swell, push outwards, roll over and
// are covered by the next. Each is a place in the smoke that is carried along by the wind.
#define LUMPS 5.f  // so much more the smoke in the middle of a head swells ...
#define EVEN .1f   // ... than that between the heads
#define SHOVE 28.f // so hard a head of 4 m pushes outwards, metres a second, every second
#define SWELL .45f // so long a head with smoke of its own swells, in shares of its life
#define WELLS 14.f // at first it wells up out of nothing, no faster than that, metres a second
#define WILD 80.f  // how strong the small whirls in hot smoke are
enum { HEADS = 1000 }; // more than are ever alive at once
typedef struct {
  float x, y, r;     // metres; r: its radius when it has grown; 0: there is none
  float age, life;   // seconds
  float push_x, push_y; // which way it goes, length 1
  float speed; // m/s: it is thrown out, until the air has stopped it
  int own;     // it brings its own smoke while it swells; 0: it lies in the smoke of others
} Head;
static Head head[SHEETS][HEADS];
static float bulge[SHEETS][NY][NX]; // how much each place swells with them

typedef struct { float x, y; } Push; // metres a second, every second
static Push push[NY][NX];

static void act(int s, int swelling) { // all heads: either on `bulge`, or on what the smoke carries
  const float c = grid.cell;
  if (swelling)
    for (int j = 0; j < grid.rows; j++)
      memset(bulge[s][j], 0, grid.cols * sizeof(float));
  for (int n = 0; n < HEADS; n++) {
    const Head *h = &head[s][n];
    if (h->r <= 0)
      continue;
    float u = h->age / h->life, bell = 4 * u * (1 - u);
    float r = h->r * (.55f + .45f * u) * smooth(-.1f, .25f, h->age);
    if (h->own)
      r = h->r * lerp(.3f, 1, smooth(-.2f, SWELL, u));
    if (h->own && !stocked)
      r = fminf(r, WELLS * h->age);
    float shove = SHOVE * sqrtf(h->r / 4) * bell, fresh = smooth(.55f, .1f, u);
    float paint = fminf(1, step * lerp(3, 20, smooth(.3f, .05f, u))), box = 1.15f * r;
    int bring = h->own && u < SWELL && !swelling;
    int i0 = fmaxf((h->x - box - grid.left) / c, 2), j0 = fmaxf((h->y - box - grid.low) / c + 1, 1);
    int i1 = fminf((h->x + box - grid.left) / c + 1, grid.cols - 3);
    int j1 = fminf((h->y + box - grid.low) / c + 2, grid.rows - 3);
    for (int j = j0; j <= j1; j++)
      for (int i = i0; i <= i1; i++) {
        float dx = place_x(i) - h->x, dy = place_y(j) - h->y;
        float in = 1 - (dx * dx + dy * dy) / (r * r);
        if (bring) // knobs on its edge and folds of its own
          in += .9f * (rough(dx * 2.3f / h->r + 7 * n, dy * 2.3f / h->r, 45) - .5f);
        if (in <= 0)
          continue;
        if (swelling) {
          bulge[s][j][i] = fmaxf(bulge[s][j][i], in * (.2f + bell));
          continue;
        }
        Lot *a = &air[s][j][i];
        float full = smooth(0, .3f, in);
        if (bring) {
          a->smoke = fmaxf(a->smoke, full), a->heat = fmaxf(a->heat, full);
          a->dye = lerp(a->dye, clamp(.1f + .9f * in, 0, 1), paint * full);
        }
        if (h->speed > 0) {
          push[j][i].x += 16 * full * (h->push_x * h->speed - wind[s][j][i].u);
          push[j][i].y += 16 * full * (h->push_y * h->speed - wind[s][j][i].v);
        }
        float warm = fminf(1, 1.6f * a->heat); // cold smoke lies still
        push[j][i].x += shove * in * h->push_x * warm;
        push[j][i].y += shove * in * h->push_y * warm;
        a->dye = lerp(a->dye, a->smoke * in, fminf(1, step * 2.5f * fresh * smooth(0, .3f, in)));
      }
  }
}

// ---- 1. the wind ----------------------------------------------------------------
typedef float Eight[LANES];

static void waves(Eight *xr, Eight *xi, int back) { // Stockham's Fourier transform of eight rows
  static Eight sr[NX], si[NX];
  static float turn_c[NX / 2], turn_s[NX / 2];
  if (turn_c[0] == 0)
    for (int k = 0; k < NX / 2; k++)
      turn_c[k] = cosf(TURN * k / NX), turn_s[k] = sinf(TURN * k / NX);
  Eight *ar = xr, *ai = xi, *br = sr, *bi = si;
  for (int n = grid.cols, s = 1; n > 1; n /= 2, s *= 2) {
    for (int p = 0; p < n / 2; p++) {
      float c = turn_c[p * (NX / n)], d = (back ? 1 : -1) * turn_s[p * (NX / n)];
      for (int q = 0; q < s; q++) {
        int a = q + s * p, b = a + s * n / 2, to = q + 2 * s * p;
        for (int l = 0; l < LANES; l++) {
          float r = ar[a][l] - ar[b][l], i = ai[a][l] - ai[b][l];
          br[to][l] = ar[a][l] + ar[b][l], bi[to][l] = ai[a][l] + ai[b][l];
          br[to + s][l] = r * c - i * d, bi[to + s][l] = r * d + i * c;
        }
      }
    }
    Eight *t = ar;
    ar = br, br = t;
    t = ai, ai = bi, bi = t;
  }
  if (ar != xr)
    memcpy(xr, ar, grid.cols * sizeof *xr), memcpy(xi, ai, grid.cols * sizeof *xi);
}

static void all_waves(int back) {
  static Eight xr[NX], xi[NX];
  float k = back ? 1.f / grid.cols : 1;
  for (int j = 0; j < grid.rows; j += LANES) {
    for (int i = 0; i < grid.cols; i++)
      for (int l = 0; l < LANES; l++)
        xr[i][l] = re[j + l][i], xi[i][l] = im[j + l][i];
    waves(xr, xi, back);
    for (int i = 0; i < grid.cols; i++)
      for (int l = 0; l < LANES; l++)
        re[j + l][i] = xr[i][l] * k, im[j + l][i] = xi[i][l] * k;
  }
}

// laplace(x) - calm * x = given, for both sheets at once, one in re, one in im; the answer comes in
// their place. At the ground x is 0, or, if `open`, level: then nothing flows through the ground.
// Above the rows in use the sky is open: each wave fades there on its own.
static void solve(int open, float calm) {
  static float left[NY][NX], bend[NX], fades[NX];
  int first = open ? 1 : 2, top = grid.rows - 2, cols = grid.cols;
  float hh = grid.cell * grid.cell;
  for (int k = 0; k < cols; k++) {
    float a = 1 - cosf(TURN * k / cols) + .5f * calm * hh;
    bend[k] = -2 - 2 * a;
    fades[k] = k ? 1 + a - sqrtf(2 * a + a * a) : 0;
  }
  all_waves(0);
  for (int j = 0; j < grid.rows; j++)
    if (j < first || j >= top)
      memset(re[j], 0, sizeof re[j]), memset(im[j], 0, sizeof im[j]);
  for (int j = first; j < top; j++) {
    float below = j > first, above = open && j == 1 ? 2 : 1;
    const float *l0 = left[j - 1], *r0 = re[j - 1], *i0 = im[j - 1];
    float *l1 = left[j], *r1 = re[j], *i1 = im[j];
    for (int k = 0; k < cols; k++) {
      float b = 1 / (bend[k] + (j == top - 1) * fades[k] - below * l0[k]);
      l1[k] = above * b;
      r1[k] = (r1[k] * hh - below * r0[k]) * b;
      i1[k] = (i1[k] * hh - below * i0[k]) * b;
    }
  }
  for (int j = top - 2; j >= first; j--)
    for (int k = 0; k < cols; k++)
      re[j][k] -= left[j][k] * re[j + 1][k], im[j][k] -= left[j][k] * im[j + 1][k];
  for (int j = top; j < grid.rows; j++)
    for (int k = 0; k < cols; k++)
      re[j][k] = re[j - 1][k] * fades[k], im[j][k] = im[j - 1][k] * fades[k];
  all_waves(1);
}

static void turning(Wind w[NY][NX], float psi[NY][NX]) { // the wind round all whirls
  const float k = .5f / grid.cell;
  int cols = grid.cols;
  for (int i = 0; i < cols; i++)
    psi[0][i] = -psi[2][i];
  for (int j = 1; j < grid.rows - 1; j++)
    for (int i = 0; i < cols; i++) {
      int a = i ? i - 1 : cols - 1, b = i < cols - 1 ? i + 1 : 0;
      w[j][i] = (Wind){(psi[j + 1][i] - psi[j - 1][i]) * k, (psi[j][a] - psi[j][b]) * k};
    }
}

static void away(Wind w[NY][NX], float phi[NY][NX]) { // the wind away from what swells
  const float k = .5f / grid.cell;
  int cols = grid.cols;
  for (int i = 0; i < cols; i++)
    phi[0][i] = phi[2][i];
  for (int j = 1; j < grid.rows - 1; j++)
    for (int i = 0; i < cols; i++) {
      int a = i ? i - 1 : cols - 1, b = i < cols - 1 ? i + 1 : 0;
      w[j][i].u += (phi[j][b] - phi[j][a]) * k, w[j][i].v += (phi[j + 1][i] - phi[j - 1][i]) * k;
    }
}

// How far out the front of the bank should be t seconds after the engines have lit, metres.
static float front_wanted(float t) { return t > 0 ? 34 * sqrtf(t) + 3.2f * t : 0; }

// Square metres of new smoke a second on the pad, on both sides together: what it takes for a bank
// .4 as high as it is long to have its front there.
static float growing(float T) {
  float t = fmaxf(0, T - T_FIRE);
  return (650 + 180 * sqrtf(t) + 11 * t) * smooth(0, 1, t) * smooth(11, 7, T);
}

static void swell(int s, float room[NY][NX], float T, float foot) { // hot smoke, most in its heads
  float all = 0;
  for (int j = 0; j < grid.rows; j++)
    for (int i = 0; i < grid.cols; i++) {
      float x = fabsf(place_x(i)), hot = air[s][j][i].smoke * air[s][j][i].heat;
      room[j][i] = j ? hot * clamp((x - 4) / 12, 0, 1) * (EVEN + LUMPS * bulge[s][j][i]) : 0;
      all += room[j][i];
    }
  float most = lerp(.5f, 3, smooth(.8f, 2.2f, T - T_FIRE)); // at first the mouths deliver it
  float k = fminf(growing(T) / (all * grid.cell * grid.cell + 1), most);
  for (int j = 1; j < grid.rows; j++) {
    float behind = foot - place_y(j); // the column swells as well, not before its flames end
    float more = .2f * smooth(25, 70, behind) * smooth(60, 90, foot);
    for (int i = 0; i < grid.cols; i++)
      room[j][i] = room[j][i] * k + more * air[s][j][i].smoke * air[s][j][i].heat *
                                        (EVEN + LUMPS * bulge[s][j][i]);
  }
}

// Its weight presses the bank flat and wide: a wind down and out, on each side as strong as it
// takes for the front to be where it should. None of it near the rocket's way up.
static float front_of(int s, int side) { // how far out the smoke reaches without a gap, metres
  float out = 0, gap = 26; // at first only the mouths smoke
  for (int i = 1; i < grid.cols / 2 - 4 && i * grid.cell < out + gap; i++) {
    float sum = 0;
    for (int j = 1; j < grid.rows; j++)
      sum += air[s][j][grid.cols / 2 + side * i].smoke;
    if (sum * grid.cell > 4)
      out = i * grid.cell, gap = out > 14 ? 5 : gap;
  }
  return out;
}

static void pressing(int s, float T) {
  const float deep = 45, c = 25;
  Wind (*w)[NX] = wind[s];
  float a[2];
  for (int side = 0; side < 2; side++) {
    float is = front_of(s, side ? 1 : -1), want = front_wanted(T - T_FIRE);
    a[side] = is > 20 ? clamp(2.5f * (want - is) / is + .06f, -.05f, .8f) : 0;
  }
  for (int j = 1; j < grid.rows - 1; j++) {
    float y = place_y(j), up = deep * tanhf(y / deep), slope = 1 - (up / deep) * (up / deep);
    for (int i = 0; i < grid.cols; i++) {
      float x = place_x(i), o = fabsf(x), k = a[x > 0];
      w[j][i].u += k * o * x / (o + c) * slope;
      w[j][i].v -= k * o * (o + 2 * c) / ((o + c) * (o + c)) * up;
    }
  }
}

static void find_wind(float T, float foot, int on_ground) {
  const float calm = .2f; // the wider a whirl, the sooner it tires: flat air feeds only wide ones
  for (int j = 0; j < grid.rows; j++)
    for (int i = 0; i < grid.cols; i++)
      re[j][i] = -air[0][j][i].spin, im[j][i] = -air[1][j][i].spin;
  solve(0, step * calm);
  for (int j = 0; j < grid.rows; j++)
    for (int i = 0; i < grid.cols; i++) {
      air[0][j][i].spin -= step * calm * re[j][i];
      air[1][j][i].spin -= step * calm * im[j][i];
    }
  turning(wind[0], re), turning(wind[1], im);
  swell(0, re, T, foot), swell(1, im, T, foot);
  solve(1, 0);
  away(wind[0], re), away(wind[1], im);
  for (int s = 0; s < SHEETS; s++) {
    if (on_ground)
      pressing(s, T);
    for (int i = 0; i < grid.cols; i++) {
      wind[s][0][i] = (Wind){wind[s][2][i].u, -wind[s][2][i].v};
      wind[s][grid.rows - 1][i] = wind[s][grid.rows - 2][i];
    }
  }
}

// ---- 2. what changes the air ----------------------------------------------------
static float within(float x, float a, float b, float soft) {
  return smooth(a - soft, a + soft, x) * smooth(b + soft, b - soft, x);
}

// Half the width of the trail so many metres behind the nozzles.
static float column(float behind) {
  return 1.4f + 2 * squeeze + 10.5f * (1 - expf(-behind / 34));
}

static float whirl(float x, float y, float size, float T, int s, int seed) { // -1..1
  return rough(x / size + 7 * s, y / size - T, seed) +
         rough(x / size - .9f * T, y / size + 9 * s, seed + 1) - 1;
}

// Under the deck a trench leads the flames out to both sides. First two thin jets of steam shoot
// from its ends, one can see through them; they get thicker, and it wells up on the deck as well.
static void from_pad(int s, float T) {
  float t = T - T_FIRE - .08f, off = smooth(9.5f, 6.5f, T);
  float jet = smooth(.3f, 1, t) * off, deck = smooth(1.1f, 2.3f, t) * off;
  float dense = smooth(.5f, 2.2f, t), reach = lerp(12, 3, dense); // so far it is blown on
  for (int j = 1; j < grid.rows && place_y(j) < 18; j++)
    for (int i = 0; i < grid.cols; i++) {
      float x = place_x(i), y = place_y(j), o = fabsf(x), side = x < 0 ? -1 : 1, run = o - TRENCH;
      if (o < 12 || run > reach + 1)
        continue;
      float beat = rough(T * 2.6f + 40 * s, side * 3, 11) - .5f;
      float up = rough(T * 3.4f, side * 5 + 9 * s, 12) - .5f;
      float slope = lerp(.42f, .1f, dense) + .3f * up; // they shoot up over the bushes
      float off_axis = fabsf(y - lerp(2.6f, 3.2f, dense) - slope * run);
      float half = lerp(2.4f, 3.8f, dense) + .07f * run;
      float in = jet * smooth(half + .6f, half - .6f, off_axis);
      float m = fmaxf(in * within(run, 0, 3, .6f),
                      deck * within(o, 14, 21, 1.5f) * smooth(9.5f, 6.5f, y));
      float blow = fmaxf(m, in * within(run, 0, reach, .6f));
      if (blow <= 0)
        continue;
      float fast = lerp(60, 45, dense) * (1 + .6f * beat); // metres a second
      // it comes out mixed: lumps and whirls of several sizes that move with it
      float at = run - .5f * fast * T, big = rough(at / 3.4f, y / 2.6f + 40 * s + 9 * side, 28);
      float small = rough(at / 1.3f, y / 1.1f + 40 * s + 9 * side, 32);
      float full = lerp(smooth(.22f, .34f, big), 1, dense);
      Lot *a = &air[s][j][i];
      Wind w = wind[s][j][i];
      a->smoke = lerp(a->smoke, full, m), a->heat = lerp(a->heat, full, m);
      a->dye = lerp(a->dye, full * smooth(.3f, .7f, .6f * big + .4f * small), m);
      a->spin += step * 260 * blow * (big - .5f + .8f * (small - .5f));
      fast *= (1 + .7f * (big - .5f)) * (1 - .4f * run / 22);
      push[j][i].x += blow * 20 * (side * fast - w.u);
      push[j][i].y += blow * 20 * (slope * fast + 20 * dense * up - w.v);
    }
}

// In flight it comes out round both flames and gets wider and thicker along them.
static void from_nozzles(int s, float T, float foot) {
  float still = smooth(T_LAST, T_LAST - .3f, T), fast = smooth(12, 14.5f, T);
  for (int j = 1; j < grid.rows && place_y(j) < foot; j++) {
    float behind = foot - place_y(j), wide = column(behind);
    if (behind > 70 || still <= 0)
      continue;
    for (int i = 1; i < grid.cols - 1; i++) {
      float x = place_x(i), o = fabsf(x), side = x < 0 ? -1 : 1;
      if (o > 1.5f * wide)
        continue;
      Lot *a = &air[s][j][i];
      Wind w = wind[s][j][i];
      float gust = rough(behind / 11 - T * 6 + 40 * s, side * 5, 14);
      // it comes in long shreds at first: the faster the rocket flies, the longer
      float torn = lerp(rough(x * .9f + 40 * s, behind / 13 - T * 5, 24),
                        rough(x * 1.3f + 40 * s, behind / 34 - T * 3, 25), fast);
      float n = smooth(wide + 1, wide - 1.5f, o * (1.35f - .7f * gust)) * smooth(70, 45, behind);
      n *= lerp(smooth(.52f - .09f * fast, .68f - .09f * fast, torn) * smooth(1, 6, behind), 1,
                smooth(14 + 10 * fast, 48 + 26 * fast, behind));
      float k = still * fminf(1, step * 14 * n);
      a->smoke = lerp(a->smoke, 1, k), a->heat = lerp(a->heat, 1, k);
      // the folds stay where they were made, they do not fly with the rocket
      float y = place_y(j), dye = .65f * rough(x / 4.2f + 40 * s, y / 5.5f, 15) +
                                  .35f * rough(x / 1.6f + 40 * s, y / 2.2f, 16);
      a->dye = lerp(a->dye, smooth(.3f, .7f, dye), k);
      // it is in turmoil from the first metre on; the pattern runs back along the flames
      float mad = smooth(2, 14, behind) * smooth(60, 30, behind);
      mad *= still * smooth(1.3f * wide, .8f * wide, o) * lerp(1, .5f, fast);
      a->spin += step * 900 * mad * whirl(x, behind, 1.7f, T * 30, s, 26);
      float blast = still * smooth(18, 8, behind) * smooth(9, 6, o) * 12;
      float sway = 40 * (rough(T * 5 + 40 * s, 4 + side, 16) - .5f);
      push[j][i].x += blast * (sway - w.u), push[j][i].y += blast * (-50 - w.v);
    }
  }
}

// Heat, weight and whirls of its own. wild: how strong these are; light: does hot smoke rise?
static void churn(int s, float T, float wild, int light) {
  const float melting = .3f; // metres a second
  float close = .35f + .87f * grid.cell; // on a fine grid we see smaller whirls
  float cooling = expf(-step / 1.6f), tiring = expf(-step / 6);
  int cols = grid.cols, rows = grid.rows;
  Lot (*q)[NX] = air[s];
  Wind (*w)[NX] = wind[s];
  for (int j = 1; j < rows - 1; j++) {
    float y = place_y(j);
    for (int i = 1; i < cols - 1; i++) {
      Lot *a = &q[j][i];
      float ex = q[j][i + 1].smoke - q[j][i - 1].smoke, ey = q[j + 1][i].smoke - q[j - 1][i].smoke;
      float r = a->smoke, squared = ex * ex + ey * ey;
      a->spin *= tiring / (1 + .4f * step * fabsf(a->spin)); // a whirl breaks after a turn
      if (r + squared <= 0)
        continue;
      push[j][i].y += light * r * (6 * a->heat - 3); // hot it rises, cold it is heavy
      float x = place_x(i), edge = sqrtf(squared) * .75f / grid.cell;
      if (a->heat * r > .02f)
        a->spin += step * wild * a->heat * r * whirl(x, y, 5 * close, .9f * T, s, 17);
      if (edge > .05f) { // where it meets the air it frays
        float fast = sqrtf(w[j][i].u * w[j][i].u + w[j][i].v * w[j][i].v);
        float k = fminf(1, .1f + fast / 14 / close) * 100 / close;
        a->spin += step * k * edge * whirl(x, y, 3.2f * close, 1.6f * T, s, 19);
      }
      a->heat *= cooling;
      // it dissolves from its edges, so scraps and tongues are soon gone; the thick gets thicker
      float gain = 4 * r * (1 - r) * (r - .45f) - .04f - melting * edge;
      a->smoke = clamp(r + step * gain, 0, 1);
    }
  }
  for (int j = 2; j < rows - 2; j++)
    for (int i = 2; i < cols - 2; i++)
      q[j][i].spin += step * .5f / grid.cell *
                      (push[j][i + 1].y - push[j][i - 1].y - push[j + 1][i].x + push[j - 1][i].x);
}

static void at_rest(void) {
  for (int j = 0; j < grid.rows; j++)
    memset(push[j], 0, grid.cols * sizeof(Push));
}

static void stir(int s, float T, float foot) {
  at_rest();
  if (T < 9.5f)
    from_pad(s, T);
  if (T > T_LIFT)
    from_nozzles(s, T, foot);
  act(s, 0);
  churn(s, T, WILD, 1);
}

// ---- 3. carried by the wind -----------------------------------------------------
static inline Wind wind_at(const Wind *w, float x, float y) {
  int i = x, j = y;
  float a = x - i, b = y - j;
  const Wind *p = w + j * NX + i, *q = p + NX;
  float k0 = (1 - a) * (1 - b), k1 = a * (1 - b), k2 = (1 - a) * b, k3 = a * b;
  return (Wind){p[0].u * k0 + p[1].u * k1 + q[0].u * k2 + q[1].u * k3,
                p[0].v * k0 + p[1].v * k1 + q[0].v * k2 + q[1].v * k3};
}

static inline void weights(float f, float w[4]) { // Catmull and Rom's curve through four points
  float g = f * f, h = g * f;
  w[0] = -.5f * f + g - .5f * h, w[1] = 1 - 2.5f * g + 1.5f * h;
  w[2] = .5f * f + 2 * g - 1.5f * h, w[3] = -.5f * g + .5f * h;
}

static inline Lot lot_at(const Lot *q, float x, float y) { // between its neighbours, never beyond
  int i = x, j = y;
  float a = x - i, b = y - j;
  const Lot *n = &q[j * NX + i], *m = n + NX;
  if (n[0].smoke + n[1].smoke + m[0].smoke + m[1].smoke <= 0) // only air
    return (Lot){(1 - b) * ((1 - a) * n[0].spin + a * n[1].spin) +
                     b * ((1 - a) * m[0].spin + a * m[1].spin), 0, 0, 0};
  float wx[4], wy[4], sum[4] = {0};
  weights(a, wx), weights(b, wy);
  const float *p = &n[-NX - 1].spin;
  for (int v = 0; v < 4; v++, p += 4 * NX)
    for (int u = 0; u < 4; u++)
      for (int k = 0; k < 4; k++)
        sum[k] += p[4 * u + k] * (wx[u] * wy[v]);
  const float *c = &n->spin, *d = &m->spin;
  for (int k = 0; k < 4; k++) {
    float least = fminf(fminf(c[k], c[4 + k]), fminf(d[k], d[4 + k]));
    float most = fmaxf(fmaxf(c[k], c[4 + k]), fmaxf(d[k], d[4 + k]));
    sum[k] = fminf(fmaxf(sum[k], least), most);
  }
  return (Lot){sum[0], sum[1], sum[2], sum[3]};
}

static void put_back(int s) { // from `next`
  for (int j = 1; j < grid.rows - 1; j++)
    memcpy(&air[s][j][1], &next[j][1], (grid.cols - 3) * sizeof(Lot));
  for (int i = 0; i < grid.cols; i++)
    air[s][0][i] = air[s][2][i], air[s][0][i].spin = -air[s][2][i].spin, air[s][1][i].spin = 0;
}

static void carry(int s, float rise) { // rise: how far the grid goes up meanwhile, in cells
  const Wind *w = &wind[s][0][0];
  const float k = step / grid.cell, far = grid.cols - 3, top = grid.rows - 3;
  for (int j = 1; j < grid.rows - 1; j++)
    for (int i = 1; i < grid.cols - 2; i++) {
      float y0 = fminf(j + rise, top);
      Wind a = wind_at(w, i, y0);
      float x = clamp(i - .5f * k * a.u, 1, far), y = clamp(y0 - .5f * k * a.v, 1, top);
      a = wind_at(w, x, y);
      x = clamp(i - k * a.u, 1, far), y = clamp(y0 - k * a.v, 1, top);
      next[j][i] = lot_at(&air[s][0][0], x, y);
    }
  put_back(s);
}

// ---- the strokes ----------------------------------------------------------------
static float to_x(float x) { return clamp((x - grid.left) / grid.cell, 1, grid.cols - 3); }
static float to_y(float y) { return clamp((y - grid.low) / grid.cell + 1, 1, grid.rows - 3); }

static Wind blows(int s, float x, float y) { return wind_at(&wind[s][0][0], to_x(x), to_y(y)); }

static float smoke_at(int s, float x, float y) {
  int i = to_x(x) + .5f, j = to_y(y) + .5f;
  return air[s][j][i].smoke;
}

static void carry_streaks(int s) {
  for (int n = 0; n < STREAKS; n++) {
    Strand *a = &sheet[s].streak[n];
    if (!a->seed)
      continue;
    float length = 0, bent = 1, inside = 0;
    for (int k = 0; k < LINE; k++) {
      Wind w = blows(s, a->x[k], a->y[k]);
      w = blows(s, a->x[k] + .5f * step * w.u, a->y[k] + .5f * step * w.v);
      a->x[k] += step * w.u, a->y[k] = fmaxf(a->y[k] + step * w.v, grid.low);
      inside += smoke_at(s, a->x[k], a->y[k]) > .3f;
      if (k)
        length += hypotf(a->x[k] - a->x[k - 1], a->y[k] - a->y[k - 1]);
      if (k > 1) {
        float ax = a->x[k] - a->x[k - 1], ay = a->y[k] - a->y[k - 1];
        float bx = a->x[k - 1] - a->x[k - 2], by = a->y[k - 1] - a->y[k - 2];
        bent = fminf(bent, (ax * bx + ay * by) / (hypotf(ax, ay) * hypotf(bx, by) + 1e-6f));
      }
    }
    a->age += step;
    // it ends when it is old, drawn out too far, bent too sharply or no longer in the smoke
    if (!a->ending && (a->age > 1.2f + 2.2f * rnd(a->seed, 1, 22) || length > 1.8f * a->born ||
                       bent < .55f || inside < LINE / 2))
      a->ending = 1e-3f;
    if (a->ending)
      a->ending += step;
    if (a->ending > .35f)
      a->seed = 0;
  }
}

static void burst(int s, const Head *h, int seed) { // the front of a jet swells into three knobs
  int free = 0;
  for (int n = 0; n < 3; n++) {
    while (free < HEADS && head[s][free].r > 0)
      free++;
    if (free == HEADS)
      return;
    float way = atan2f(h->push_y, h->push_x) + 1.1f * (n - 1) + .7f * (rnd(seed, n, 81) - .5f);
    float r = h->r * lerp(.4f, 1.05f, rnd(seed, n, 83)), c = cosf(way), d = sinf(way);
    head[s][free] = (Head){h->x + .7f * h->r * c, fmaxf(h->y + .7f * h->r * d, 1), r, 1e-3f,
                           .6f + .2f * r, c, d, 9, 1};
  }
}

static void carry_heads(int s) {
  for (int n = 0; n < HEADS; n++) {
    Head *h = &head[s][n];
    if (h->r <= 0)
      continue;
    Wind w = blows(s, h->x, h->y);
    if (h->speed > 0) { // the air brakes it, then it floats on like the others
      w = (Wind){h->push_x * h->speed, h->push_y * h->speed};
      int fast = h->speed > 20;
      h->speed *= expf(-step / .34f);
      if (fast && h->speed <= 20)
        burst(s, h, n + 997 * (int)(h->x * 8));
      if (h->speed < 6)
        h->speed = 0;
    }
    h->x += step * w.u, h->y = fmaxf(h->y + step * w.v, grid.low), h->age += step;
    int wells = h->own && !stocked && h->age < .1f; // it has hardly any smoke yet
    if (h->age >= h->life || (!wells && smoke_at(s, h->x, h->y) < .3f))
      h->r = 0;
  }
}

// The radius of the largest: a good third of the bank's height; less again when we come near.
static float largest_head(float T) {
  float bank = .11f * front_wanted(T - T_FIRE);
  float share = lerp(.7f, 1.5f, smooth(3.5f, 6, T)); // and less at first, while it is small
  return share * lerp(fmaxf(bank, 1.5f), 4.5f, smooth(9.5f, 13, T));
}

// The first steam bursts out of both ends of the trench: heads of all sizes, up over the bushes.
static void throw_heads(int s, int clock, float t) {
  enum { AT_ONCE = 4 }; // on each side, with each picture
  int free = 0;
  for (int n = 0; n < 2 * AT_ONCE && t < 1.7f; n++) {
    while (free < HEADS && head[s][free].r > 0)
      free++;
    if (free == HEADS || rnd(clock, n, 61 + s) > smooth(1.7f, .9f, t))
      continue;
    float gust = rough(t * 9 + 40 * s, n % 2 * 5, 46); // now it shoots up, now it hugs the ground
    float luck = rnd(clock, n, 63 + s);
    float way = lerp(.05f, .62f * (.45f + gust), rnd(clock, n, 65 + s)); // radians up
    float r = (.8f + 1.9f * luck * luck) * lerp(.7f, 1.3f, smooth(0, 1, t)), side = n % 2 ? 1 : -1;
    // large ones lead
    float speed = 72 * (.35f + .35f * rnd(clock, n, 67 + s) + .45f * luck) * (.6f + .8f * gust);
    head[s][free] = (Head){side * (TRENCH + .3f * r), 1 + 3.2f * rnd(clock, n, 69 + s), r, 1e-3f,
                           .8f + .2f * r, side * cosf(way), sinf(way), speed, 1};
  }
}

// Behind the flames the column boils out to its sides: closed heads that come to sit on each other,
// so many on each metre of its height.
static void shed_heads(int s, int clock, float T) {
  Flight at = flight_at(T);
  float many = .5f * at.rising * PICTURE; // one on two metres, on each sheet
  many *= smooth(20, 45, at.high) * smooth(T_LAST, T_LAST - .5f, T);
  float size = lerp(1, .6f, smooth(11, 14, T));
  int free = 0;
  for (int n = 0; n < many + rnd(clock, 1, 71 + s) - 1; n++) {
    while (free < HEADS && head[s][free].r > 0)
      free++;
    if (free == HEADS)
      return;
    float luck = rnd(clock, n, 73 + s), behind = lerp(16, 58, rnd(clock, n, 75 + s));
    float r = size * lerp(2.5f, 12, powf(luck, 1.5f)) * lerp(.6f, 1, smooth(16, 45, behind));
    float out = (2 * rnd(clock, n, 77 + s) - 1) * (column(behind) + .2f * r);
    float way = 1.2f * (rnd(clock, n, 79 + s) - .5f), side = out < 0 ? -1 : 1;
    if (at.high - behind > 6)
      head[s][free] = (Head){out, at.high - behind, r, 1e-3f, .7f + .2f * r,
                             side * cosf(way), sinf(way), 11, 1};
  }
}

static void new_heads(int s, int clock, float least, float most) { // where there is smoke without
  enum { TRIES = 500 };
  int free = 0;
  for (int t = 0; t < TRIES; t++) {
    float x = grid.left + rnd(clock, t, 51 + s) * grid.cols * grid.cell;
    float y = grid.low + rnd(clock, t, 53 + s) * (grid.rows - 4) * grid.cell;
    int i = to_x(x), j = to_y(y);
    if (air[s][j][i].smoke < .5f || bulge[s][j][i] > .25f)
      continue;
    while (free < HEADS && head[s][free].r > 0)
      free++;
    if (free == HEADS)
      return;
    float luck = rnd(clock, t, 55), size = lerp(least, most, powf(luck, 1.4f));
    float ox = 0, oy = 0; // away from the smoke round it
    for (int k = 0; k < 8; k++) {
      float c = cosf(k * TURN / 8), d = sinf(k * TURN / 8);
      float there = smoke_at(s, x + 1.4f * size * c, y + 1.4f * size * d);
      ox -= there * c, oy -= there * d;
    }
    if (hypotf(ox, oy) < .8f)
      ox = x < 0 ? -.8f : .8f, oy = 1.6f * rnd(clock, t, 57) - .4f;
    float k = 1 / hypotf(ox, oy);
    head[s][free] = (Head){x, y, size, 1e-3f, .45f + .16f * size, ox * k, oy * k, 0, 0};
    bulge[s][j][i] = 1;
  }
}

static int draw_streak(int s, Strand *a, float x, float y, float size) { // along the wind there
  float apart = size / (LINE - 1);
  for (int way = -1; way <= 1; way += 2) {
    float px = x, py = y;
    for (int k = LINE / 2; k >= 0 && k < LINE; k += way) {
      a->x[k] = px, a->y[k] = py;
      Wind w = blows(s, px, py);
      float fast = hypotf(w.u, w.v);
      if (fast < .2f)
        return 0;
      px += way * apart * w.u / fast, py = fmaxf(py + way * apart * w.v / fast, grid.low + .2f);
    }
  }
  return 1;
}

static void new_streaks(int s, int clock) { // where there are too few
  enum { TRIES = 700, WIDE = 64, HIGH = 64, MANY = 3 };
  static uint8_t many[HIGH][WIDE];
  float size = grid.cell > .4f ? 8 : 10.7f * grid.cell; // of a field, metres
  memset(many, 0, sizeof many);
  for (int n = 0; n < STREAKS; n++) {
    Strand *a = &sheet[s].streak[n];
    int i = (a->x[LINE / 2] - grid.left) / size, j = (a->y[LINE / 2] - grid.low) / size;
    if (a->seed && !a->ending && i >= 0 && i < WIDE && j >= 0 && j < HIGH)
      many[j][i]++;
  }
  int free = 0;
  for (int t = 0; t < TRIES; t++) {
    float x = grid.left + rnd(clock, t, 23 + s) * grid.cols * grid.cell;
    float y = grid.low + rnd(clock, t, 25 + s) * (grid.rows - 4) * grid.cell;
    int i = (x - grid.left) / size, j = (y - grid.low) / size;
    if (i >= WIDE || j >= HIGH || many[j][i] >= MANY || smoke_at(s, x, y) < .4f)
      continue;
    while (free < STREAKS && sheet[s].streak[free].seed)
      free++;
    if (free == STREAKS)
      return;
    Strand *a = &sheet[s].streak[free];
    float length = size * (1.1f + 1.3f * rnd(clock, t, 27));
    if (draw_streak(s, a, x, y, length)) {
      a->age = a->ending = 0, a->born = length, a->seed = 1 + (hash(clock, t, s) & 0xffffff);
      many[j][i]++;
    }
  }
}

// ---- light ----------------------------------------------------------------------
static void blur(float a[NY][NX], float metres) { // a running mean both ways, twice
  static float t[NY][NX], sum[NX];
  int r = metres / grid.cell + .5f, cols = grid.cols, rows = grid.rows;
  float k = 1.f / (2 * r + 1);
  for (int turn = 0; turn < 2; turn++) {
    for (int j = 0; j < rows; j++) {
      float one = 0;
      for (int i = -r; i <= r; i++)
        one += a[j][i < 0 ? 0 : i];
      for (int i = 0; i < cols; i++) {
        t[j][i] = one * k;
        one += a[j][i + r + 1 < cols ? i + r + 1 : cols - 1] - a[j][i > r ? i - r : 0];
      }
    }
    memset(sum, 0, sizeof sum);
    for (int j = -r; j <= r; j++)
      for (int i = 0; i < cols; i++)
        sum[i] += t[j < 0 ? -j : j][i];
    for (int j = 0; j < rows; j++) {
      int up = j + r + 1 < rows ? j + r + 1 : rows - 1, low = j < r ? r - j : j - r;
      for (int i = 0; i < cols; i++) {
        a[j][i] = sum[i] * k;
        sum[i] += t[up][i] - t[low][i];
      }
    }
  }
}

// How much of the sun comes through the smoke before a point, 0..1. It stands low on that side.
// apart: so many columns belong together, none lies in the shade of others.
static void sunlight(int s, int side, int apart, float through[NX][NY]) {
  const float slope = .55f;
  int first = side < 0 ? 0 : grid.cols - 1;
  for (int n = 0; n < grid.cols; n++) {
    int i = first - side * n;
    for (int j = 0; j < grid.rows; j++) {
      int a = j + slope;
      float before = 1;
      if (n % apart && a + 1 < grid.rows)
        before = lerp(through[i + side][a], through[i + side][a + 1], j + slope - a);
      through[i][j] = before * (1 - fminf(air[s][j][i].smoke * grid.cell * 1.14f / 16, 1));
    }
  }
}

static short packed(float v) { return clamp(v, -7.9f, 7.9f) * SHINES; }

// The sun, and at the launch the flames above `foot`; without them, for smoke in stock, the sun
// stands on the left. fine: the smallest fold, metres.
static void light_up(int s, float T, float foot, int flames, float fine) {
  static float soft[NY][NX], much[NY][NX], from_left[NX][NY], from_right[NX][NY];
  static float fold[NY][NX], tint[NY][NX]; // only what lies inside, so that it draws no rim
  Lot (*q)[NX] = air[s];
  int cols = grid.cols, rows = grid.rows;
  for (int j = 0; j < rows; j++)
    for (int i = 0; i < cols; i++) {
      const Lot *a = &q[j][i];
      soft[j][i] = much[j][i] = a->smoke;
      tint[j][i] = a->dye / fmaxf(a->smoke, .25f);
      fold[j][i] = .5f * a->heat / fmaxf(a->smoke, .25f) + tint[j][i];
    }
  blur(soft, lerp(1.2f, 2.25f, smooth(3.6f, 5, T))), blur(much, 6.75f);
  blur(fold, .7f * fine), blur(tint, .2f * fine); // the large folds and the small ones
  int apart = flames ? cols : PUFF;
  sunlight(s, -1, apart, from_left), sunlight(s, 1, apart, from_right);
  float leftish = flames ? smooth(-.24f, .24f, sun_at_left(T)) : 1, beam = .8f * (2 * leftish - 1);
  float low = fmaxf(foot - 50, 6), k = .75f / grid.cell, reach = lerp(14, 6, smooth(7, 11, T));
  float deep = k * fine / 2.2f; // a fold is as deep as it is wide
  float lit = flames * smooth(0, .3f, T - T_FIRE) * (.75f + .5f * noise(T * 4.2f, 3, 21));
  float middle = .9f + 3.1f * squeeze, open = 7 * squeeze;
  float scraps = flames ? smooth(3.6f, 5, T) * lerp(1, .2f, smooth(12.6f, 13.6f, T)) : 0;
  for (int j = 0; j < rows; j++) {
    float y = place_y(j), oy = y - clamp(y, low, foot);
    float before = s || !flames ? 0 : smooth(foot - 50, foot - 22, y) * smooth(3.2f, 5.2f, T);
    for (int i = 0; i < cols; i++) {
      const Lot *a = &q[j][i];
      Shine *o = &shine[s][j * cols + i];
      float thick = soft[j][i], fx = 0, fy = 0, gx = 0, gy = 0;
      if (thick <= 0) {
        *o = (Shine){0, 0, 0}, sheet[s].smoke[j][i] = 0;
        continue;
      }
      float x = place_x(i), ox = fmaxf(fabsf(x) - middle, 0) * (x < 0 ? -1 : 1);
      float far = sqrtf(ox * ox + oy * oy) + .01f;
      if (i > 1 && i < cols - 2 && j > 1 && j < rows - 2) {
        fx = (fold[j][i + 1] - fold[j][i - 1]) * deep;
        fy = (fold[j + 1][i] - fold[j - 1][i]) * deep;
        gx = (soft[j][i + 1] - soft[j][i - 1]) * k, gy = (soft[j + 1][i] - soft[j - 1][i]) * k;
      }
      float sun = lerp(from_right[i][j], from_left[i][j], leftish);
      float facing = (gx * ox + gy * oy) / (far + 2), dye = tint[j][i] - .5f;
      // the dye bends the steps between the tones, else they would run straight
      float near = far < 5 * reach ? lit * expf(-far / reach) * (1 + .9f * dye) : 0;
      float relief = 3.5f * (beam * fx - .6f * fy) * smooth(.35f, .8f, thick); // wisps are flat
      float light = flames ? .76f + .85f * sun - .75f * thick : .46f + .62f * sun - .18f * thick;
      o->light = packed(fminf(light + .35f * near + .16f * dye, .97f));
      o->fire = packed(near * (1.3f - 1.1f * thick + 3 * facing));
      o->fold = packed(lerp(relief + .2f * dye, 2 * relief, fminf(near, 1)));
      // before the rocket and its flames it is torn along its folds, and they show through
      float shut = before > 0 ? before * smooth(7 + open, open, fabsf(x)) : 0;
      // what is thin ends in points, nothing ends round; scraps far from the rest are soon gone
      float alone = smooth(.45f, .05f, thick) + scraps * smooth(.26f, .10f, much[j][i]) - .5f * dye;
      // inside the bank there are no holes
      sheet[s].smoke[j][i] = a->smoke + .6f * smooth(.5f, .72f, much[j][i]) - .8f * alone -
                             shut * clamp(1.5f - 1.3f * a->dye, 0, 1.2f);
    }
  }
}

// ---- the clock ------------------------------------------------------------------
static void begin(void) {
  memset(air, 0, sizeof air), memset(sheet, 0, sizeof sheet), memset(head, 0, sizeof head);
  grid = (Grid){grids[0].cell, -grids[0].cols / 2 * grids[0].cell, 0, grids[0].cols, 64};
}

static Lot between(Lot a, Lot b) {
  return (Lot){.5f * (a.spin + b.spin), .5f * (a.smoke + b.smoke), .5f * (a.heat + b.heat),
               .5f * (a.dye + b.dye)};
}

static Lot lot_in(int s, const Grid *g, float x, float y) { // at that place; beyond the grid: none
  float i = (x - g->left) / g->cell, j = (y - g->low) / g->cell + 1;
  if (i < 1 || i > g->cols - 3 || j > g->rows - 3)
    return (Lot){0, 0, 0, 0};
  return lot_at(&air[s][0][0], i, fmaxf(j, 1));
}

static void change_grid(float cell, int cols, float low) { // the same smoke, seen on another grid
  Grid old = grid;
  float o = .25f * cell; // each point becomes the middle of four
  int rows = fminf((old.rows * old.cell + old.low - low) / cell + LANES, NY);
  rows = rows * cols > GAS_POINTS ? GAS_POINTS / cols : rows;
  grid = (Grid){cell, -cols / 2 * cell, low, cols, rows / LANES * LANES};
  for (int s = 0; s < SHEETS; s++) {
    for (int j = 1; j < grid.rows - 1; j++)
      for (int i = 1; i < cols - 2; i++) {
        float x = place_x(i), y = place_y(j);
        next[j][i] = between(between(lot_in(s, &old, x - o, y - o), lot_in(s, &old, x + o, y - o)),
                             between(lot_in(s, &old, x - o, y + o), lot_in(s, &old, x + o, y + o)));
      }
    memset(air[s], 0, sizeof air[s]);
    put_back(s);
  }
}

static void find_top(float foot) { // the rows in use: a little more than up to the highest smoke
  enum { MORE = 20 };
  int top = fmaxf((foot - grid.low) / grid.cell, 1);
  for (int s = 0; s < SHEETS; s++)
    for (int j = grid.rows - 1; j > top; j--)
      for (int i = 0; i < grid.cols; i++)
        if (air[s][j][i].smoke > .02f)
          top = j;
  int rows = (top + MORE + LANES - 1) / LANES * LANES, most = GAS_POINTS / grid.cols;
  most = most < NY ? most : NY, rows = rows > most ? most : rows;
  for (int s = 0; s < SHEETS; s++) // rows that come back into use hold nothing old
    for (int j = grid.rows - 1; j < rows; j++)
      memset(air[s][j], 0, sizeof air[s][j]);
  grid.rows = rows;
}

static void one_step(float at, float below) {
  float foot = flight_at(at).high;
  int along = below > 0 && foot > below; // the grid goes up with the rocket
  float rise = along ? flight_at(at + step).high - foot : 0;
  squeeze = fabsf(cosf(seen_from(at)));
  find_top(foot);
  for (int s = 0; s < SHEETS; s++)
    act(s, 1);
  find_wind(at, foot, !along);
  for (int s = 0; s < SHEETS; s++)
    stir(s, at, foot), carry(s, rise / grid.cell), carry_streaks(s), carry_heads(s);
  grid.low += rise;
}

static void next_picture(int now) {
  float at = T_FIRE + now * PICTURE;
  int g = 0;
  for (int n = 1; n < GRIDS; n++) {
    if (now == (int)((grids[n].from - T_FIRE) / PICTURE + .5f))
      change_grid(grids[n].cell, grids[n].cols,
                  fmaxf(0, flight_at(at).high - grids[n].below) * (n > 1));
    if (at + .001f > grids[n].from)
      g = n;
  }
  step = PICTURE / grids[g].steps;
  for (int k = 0; k < grids[g].steps; k++)
    one_step(at + k * step, grids[g].below);
  for (int s = 0; s < SHEETS; s++)
    new_streaks(s, now), throw_heads(s, now, at - T_FIRE),
        shed_heads(s, now, at), new_heads(s, now, .45f * fold_size(at), largest_head(at));
}

static int now = -1; // the picture at which the sheets stand; -1: at none

void gas_to(float T) {
  int want = (T - T_FIRE) / PICTURE + .01f;
  if (now < 0 || want < now)
    begin(), now = stocked = 0;
  for (; now < want; now++)
    next_picture(now);
  float foot = flight_at(T).high;
  squeeze = fabsf(cosf(seen_from(T)));
  for (int s = 0; s < SHEETS; s++)
    light_up(s, T, foot, 1, fold_size(T));
}

// ---- smoke in stock -------------------------------------------------------------
// SMOKE_HEAP: heads that have swollen over each other, a large one, round it smaller ones, the
// later before the earlier. SMOKE_ROLL: one great head; at the edge of every other one small knobs
// come out. SMOKE_SCRAPS: small heads, far apart.
#define ROLL_SIZE 5.4f // metres

static Head head_of(int kind, int p, int k) { // number k of puff p; its place from the middle
  float a = TURN * (k * .382f + .1f * rnd(p, k, 91)), luck = rnd(p, k, 92), out = rnd(p, k, 93);
  Head h = {.r = 1.9f + 1.9f * luck, .speed = 5, .own = 1};
  float way = 2.6f + 1.8f * out, flat = .9f;
  if (kind == SMOKE_SCRAPS)
    h.r = 1 + 1.7f * luck, way = 1.5f + 4.2f * out, flat = .6f;
  if (kind == SMOKE_HEAP && k == 0)
    h.r = 5, way = 0;
  if (kind == SMOKE_ROLL) {
    h.r = k ? 1.1f + 1.1f * luck : ROLL_SIZE, way = k ? ROLL_SIZE - .9f + .8f * out : 0, flat = 1;
    if (k > (p & 1 ? 7 : 2))
      h.r = 0;
  }
  h.push_x = cosf(a), h.push_y = sinf(a), h.x = way * h.push_x, h.y = way * h.push_y * flat;
  h.age = 1e-3f, h.life = .75f + .12f * h.r;
  return h;
}

static void heap_up(int now) { // the heads that begin to swell at this step
  enum { HEADS_OF = 9 };
  for (int p = 0; now < HEADS_OF && p < PUFFS; p++) {
    Head h = head_of(p / PUFFS_WIDE, p, now);
    h.x += grid.left + (p % PUFFS_WIDE + .5f) * PUFF * grid.cell;
    h.y += (p / PUFFS_WIDE + .5f) * PUFF * grid.cell;
    head[0][p * HEADS_OF + now] = h;
  }
}

// A great roll has one lit side and one in the shade: its light goes by its own round shape, and
// its folds only bend the line between the two.
static void round_light(int s) {
  for (int j = 1 + SMOKE_ROLL * PUFF; j <= (SMOKE_ROLL + 1) * PUFF; j++)
    for (int i = 0; i < grid.cols; i++) {
      Shine *o = &shine[s][j * grid.cols + i];
      float x = i % PUFF + .5f - PUFF / 2, y = (j - 1) % PUFF + .5f - PUFF / 2;
      float fold = o->fold / SHINES;
      float turned = (SUN_ABOVE * y - SUN_LEFT * x) * grid.cell / ROLL_SIZE; // to the sun, -1..1
      o->light = packed(.62f + .52f * turned + .30f * clamp(fold, -.6f, .6f));
      o->fold = packed(.5f * fold);
    }
}

void gas_stock(void) {
  enum { STEPS = 20 };
  if (stocked)
    return;
  begin(), now = -1, stocked = 1, step = PICTURE;
  grid = (Grid){.3125f, 0, 0, GAS_X, PUFFS_HIGH * PUFF + LANES};
  for (int n = 0; n < STEPS; n++) {
    heap_up(n);
    find_wind(T_GAS_ENDS, 0, 0);
    at_rest(), act(0, 0), churn(0, n * step, .6f * WILD, 0);
    carry(0, 0), carry_heads(0);
  }
  memcpy(air[1], air[0], sizeof air[0]);
  light_up(0, T_GAS_ENDS, 0, 0, 1.7f), light_up(1, T_GAS_ENDS, 0, 0, 3.4f);
  round_light(0), round_light(1);
  for (int s = 0; s < SHEETS; s++) // no arm of a puff may reach its neighbour
    for (int j = 1; j < grid.rows; j++)
      for (int i = 0; i < grid.cols; i++) {
        float x = i % PUFF + .5f - PUFF / 2, y = (j - 1) % PUFF + .5f - PUFF / 2;
        sheet[s].smoke[j][i] -= 3 * smooth(.78f, .98f, hypotf(x, y) * 2 / PUFF);
      }
}
