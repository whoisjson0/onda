// fluid.c: every point of the sheet carries spin, smoke, heat and dye. One picture on:
//   1. the wind takes the whole sheet along by whole points, so that nothing blurs;
//   2. fresh hot smoke comes out of the mouth; heat lifts it, small whirls of its own tear at it;
//   3. the flow follows from the spin (laplace(psi) = -spin) and from smoke that swells
//   (laplace(phi) = growth);
//   4. it carries everything on; what is thin dissolves.
// It is worked out from its beginning, always in the same steps: a picture depends on its moment
// only.
#include "fluid.h"
#include "valley.h"
#include <stdlib.h>
#include <string.h>

enum { NX = FLUID_X, NY = FLUID_Y };
#define STEP (1 / 24.f)
typedef struct {
  // radius, m; m/s^2 up at the mouth; and by heat; strength and size of small whirls
  float mouth, jet, lift, wild, whirl;
  // growth 1/s and for how long; seconds
  float swell, swells, cools, calms, thins, thins_from, lasts;
  float puffs, uneven; // a second; 0..1
  // metres: beyond that one whirl does not move another, so none grows as large as the sheet
  float far;
} Kind;
static const Kind kinds[FLUID_BURST] = {
    {.mouth = 3.2f, .jet = 25, .lift = 2.6f, .wild = 74, .whirl = 2.6f, .swell = 1.25f,
     .swells = 2.6f, .cools = 6, .calms = .55f, .thins = .042f, .thins_from = 5, .lasts = 18,
     .puffs = 1.7f, .uneven = .3f, .far = 5},
    {.mouth = 1.2f, .jet = 46, .lift = 3.4f, .wild = 210, .whirl = 1.05f, .swell = 2.7f,
     .swells = .9f, .cools = 1.1f, .calms = .34f, .thins = .20f, .thins_from = 1.2f, .lasts = 6.4f,
     .puffs = 4.2f, .uneven = .6f, .far = 2}};
const FluidSheet fluid_sheet[FLUID_RUNS] = {
    {.79166667f, 1, 480, 40}, {.41666667f, 3, 172, 34}, {.5f, 0, 78, 2}};

typedef float Field[NY][NX];
typedef struct {
  Field spin, smoke, heat, dye;
  float sx[FLUID_STROKES], sy[FLUID_STROKES];
  int fresh; // the next speck to be sent out
  int done;  // so many pictures are kept
  unsigned char *smokes, *dyes;
  FluidSpot *spots;
} Run;
static Run runs[FLUID_RUNS];
static Field re, im, u, v, was;

static void fourier(float *xr, float *xi, int back) { // Stockham, one row
  static float sr[NX], si[NX], c_[NX / 2], s_[NX / 2];
  if (c_[0] == 0)
    for (int k = 0; k < NX / 2; k++)
      c_[k] = cosf(6.2831853f * k / NX), s_[k] = sinf(6.2831853f * k / NX);
  float *ar = xr, *ai = xi, *br = sr, *bi = si;
  for (int n = NX, s = 1; n > 1; n /= 2, s *= 2) {
    for (int p = 0; p < n / 2; p++) {
      float c = c_[p * (NX / n)], d = (back ? 1 : -1) * s_[p * (NX / n)];
      for (int q = 0; q < s; q++) {
        int a = q + s * p, b = a + s * n / 2, to = q + 2 * s * p;
        float r = ar[a] - ar[b], i = ai[a] - ai[b];
        br[to] = ar[a] + ar[b], bi[to] = ai[a] + ai[b];
        br[to + s] = r * c - i * d, bi[to + s] = r * d + i * c;
      }
    }
    float *t = ar;
    ar = br, br = t, t = ai, ai = bi, bi = t;
  }
  if (ar != xr)
    memcpy(xr, ar, NX * sizeof(float)), memcpy(xi, ai, NX * sizeof(float));
}
// laplace(x) - x / far^2 = given, for re and im at once; 0 above and below, or with floor_ 1 level
// at the ground
static void solve(float h, float far, float floor_) {
  static Field e;
  for (int j = 0; j < NY; j++)
    fourier(re[j], im[j], 0);
  for (int j = 0; j < NY; j++)
    for (int k = 0; k < NX; k++) {
      float b = 2 * cosf(6.2831853f * k / NX) - 4 - h * h / (far * far) + (j ? 0 : floor_),
            below = j ? e[j - 1][k] : 0, m = 1 / (b - below);
      e[j][k] = m;
      re[j][k] = (re[j][k] * h * h - (j ? re[j - 1][k] : 0)) * m,
      im[j][k] = (im[j][k] * h * h - (j ? im[j - 1][k] : 0)) * m;
    }
  for (int j = NY - 2; j >= 0; j--)
    for (int k = 0; k < NX; k++)
      re[j][k] -= e[j][k] * re[j + 1][k], im[j][k] -= e[j][k] * im[j + 1][k];
  for (int j = 0; j < NY; j++) {
    fourier(re[j], im[j], 1);
    for (int i = 0; i < NX; i++)
      re[j][i] /= NX, im[j][i] /= NX;
  }
}
static float between(const Field a, float x, float y) {
  int i = (int)x, j = (int)y;
  float s = x - i, t = y - j;
  return lerp(lerp(a[j][i], a[j][i + 1], s), lerp(a[j + 1][i], a[j + 1][i + 1], s), t);
}
// Catmull and Rom, never beyond the four points round it
static float sharply(const Field a, float x, float y) {
  int i = (int)x, j = (int)y;
  float s = x - i, t = y - j, sum = 0;
  float p[4] = {.5f * s * (-1 + s * (2 - s)), .5f * (2 + s * s * (3 * s - 5)),
      .5f * s * (1 + s * (4 - 3 * s)), .5f * s * s * (s - 1)};
  float q[4] = {.5f * t * (-1 + t * (2 - t)), .5f * (2 + t * t * (3 * t - 5)),
      .5f * t * (1 + t * (4 - 3 * t)), .5f * t * t * (t - 1)};
  for (int m = 0; m < 4; m++) {
    const float *r = &a[j + m - 1][i - 1];
    sum += q[m] * (p[0] * r[0] + p[1] * r[1] + p[2] * r[2] + p[3] * r[3]);
  }
  float a0 = a[j][i], a1 = a[j][i + 1], a2 = a[j + 1][i], a3 = a[j + 1][i + 1];
  return clamp(sum, fminf(fminf(a0, a1), fminf(a2, a3)), fmaxf(fmaxf(a0, a1), fmaxf(a2, a3)));
}
static void blow(Field a, int n) {
  for (int j = 0; j < NY; j++)
    memmove(a[j] + n, a[j], (NX - n) * sizeof(float)), memset(a[j], 0, n * sizeof(float));
}
static void carry(Field a, float k) {
  memcpy(was, a, sizeof(Field));
  for (int j = 2; j < NY - 3; j++)
    for (int i = 2; i < NX - 3; i++) {
      float x = i - .5f * k * u[j][i], y = j - .5f * k * v[j][i];
      x = clamp(x, 1, NX - 3), y = clamp(y, 1, NY - 3);
      float dx = between(u, x, y), dy = between(v, x, y);
      if (dx == 0 && dy == 0)
        continue;
      a[j][i] = sharply(
          was, clamp(i - k * dx, 1.001f, NX - 3.001f), clamp(j - k * dy, 1.001f, NY - 3.001f));
    }
}

// Old smoke hangs in fewer, larger scraps: what is kept of it is drawn together, more with every
// column. The flow itself stays as fine as it is
static void gather(Field a, const float *share) {
  static Field b;
  for (int s = 1; s <= 4; s *= 2) {
    for (int j = 0; j < NY; j++)
      for (int i = 0; i < NX; i++)
        b[j][i] = i < s || i >= NX - s
                      ? a[j][i]
                      : a[j][i] + share[i] * .25f * (a[j][i - s] - 2 * a[j][i] + a[j][i + s]);
    for (int j = 0; j < NY; j++)
      for (int i = 0; i < NX; i++)
        a[j][i] = j < s || j >= NY - s
                      ? b[j][i]
                      : b[j][i] + share[i] * .25f * (b[j - s][i] - 2 * b[j][i] + b[j + s][i]);
  }
}

// Where the flow alone would leave a puff as smooth as an egg (the first ones of a chimney, and the
// train's steam) small whirls that go along with the air roll its edge into lobes, more and more as
// it grows older. Only what is kept is changed, not the flow
static float whirl_at(float x, float y, float L, int seed) {
  return noise(x / L + 700, y / L + 60, seed);
}
static void lobes(int which, int n, Field a) {
  static Field b;
  const int train = which == FLUID_TRAIN, blown = fluid_sheet[which].blown;
  const float L = train ? 6.5f : 5.5f, most = train ? 4.5f : 4.5f * smooth(170, 110, n);
  if (most <= 0)
    return;
  memcpy(b, a, sizeof b);
  for (int i = 4; i < NX - 4; i++) {
    float m = i - (float)blown * n; // the same for the same air
    float k = most * (train ? smooth(30, 80, i) : smooth(-55, -30, m) * smooth(14, 25, i));
    if (k < .05f)
      continue;
    for (int j = 4; j < NY - 4; j++) {
      if (b[j][i] + b[j - 4][i] + b[j + 4][i] + b[j][i - 4] + b[j][i + 4] <= 0)
        continue; // far from any smoke
      float x = m, y = j;
      for (int s = 0; s < 4; s++) {
        float e = .25f * L,
              dx = (whirl_at(x, y + e, L, 850) - whirl_at(x, y - e, L, 850)) / (2 * e),
              dy = (whirl_at(x - e, y, L, 850) - whirl_at(x + e, y, L, 850)) / (2 * e);
        x -= .25f * k * L * dx, y -= .25f * k * L * dy;
      }
      a[j][i] = between(b, clamp(x - m + i, 1, NX - 3), clamp(y, 1, NY - 3));
    }
  }
}
static void keep(Run *r, const Field much, const Field dyed) {
  unsigned char *c = r->smokes + (size_t)r->done * NX * NY,
                *d = r->dyes + (size_t)r->done * NX * NY;
  for (int j = 0; j < NY; j++)
    for (int i = 0; i < NX; i++)
      *c++ = (unsigned char)(255 * clamp(much[j][i], 0, 1)),
      *d++ = (unsigned char)(255 * clamp(dyed[j][i], 0, 1));
  FluidSpot *p = r->spots + (size_t)r->done * FLUID_STROKES;
  for (int s = 0; s < FLUID_STROKES; s++)
    p[s] = r->sy[s] > 0 ? (FluidSpot){(short)(32 * r->sx[s]), (short)(32 * r->sy[s])}
                        : (FluidSpot){-1, -1};
  r->done++;
}
static void velocities(float h) { // from psi in re and phi in im
  memset(u, 0, sizeof u), memset(v, 0, sizeof v);
  for (int j = 1; j < NY - 1; j++)
    for (int i = 1; i < NX - 1; i++) {
      u[j][i] = (re[j + 1][i] - re[j - 1][i] + im[j][i + 1] - im[j][i - 1]) / (2 * h);
      v[j][i] = (-re[j][i + 1] + re[j][i - 1] + im[j + 1][i] - im[j - 1][i]) / (2 * h);
    }
}

// The heavy cloud: no wind, the lowest row is the ground. For .4 s what was struck shoots up; its
// weight pulls it down and throws it out to both sides, and where it slides under the still air the
// spin between them rolls it up. Here heat is weight
static void burst_on(Run *r) {
  const float h = fluid_sheet[FLUID_BURST].cell, t = r->done * STEP, G = 210, whirl = 4.2f;
  static Field out;
  memset(re, 0, sizeof re), memset(im, 0, sizeof im), memset(out, 0, sizeof out);
  if (t < .42f) { // it shoots up first
    float left = 1 - t / .42f, half = 8 + 20 * t, high = 5 + 24 * (1 - left * left);
    for (int j = 1; j < NY - 2; j++)
      for (int i = 2; i < NX - 2; i++) {
        float x = (i - FLUID_MIDDLE) * h, y = j * h,
              ragged = noise(x / 6 + 90, y / 6 + 9, 830) +
                       .5f * noise(x / 2.6f + 90, y / 2.6f + 9, 831) - .75f;
        float fill =
            smooth(0, .25f, 1 - x * x / (half * half) - y * y / (high * high) + .9f * ragged);
        if (fill > r->smoke[j][i])
          r->dye[j][i] =
              lerp(r->dye[j][i], smooth(.25f, .75f, noise(x / 5 + 60, y / 4 + 60, 832)), fill),
          r->smoke[j][i] = fill;
        r->heat[j][i] = fmaxf(r->heat[j][i], fill);
      }
  }
  // the small whirls; as many turn one way as the other on each side, or the whole cloud would
  // wander off
  static Field wild;
  float sum[2] = {0, 0}, all[2] = {0, 0};
  for (int j = 2; j < NY - 2; j++)
    for (int i = 2; i < NX - 2; i++)
      if (r->smoke[j][i] > .002f) {
        float x = (i - FLUID_MIDDLE) * h, y = j * h;
        wild[j][i] = noise(x / whirl + 90, y / whirl + 50 + .5f * t, 833) +
                     .7f * noise(x / whirl * 2.3f + 200, y / whirl * 2.3f + 70 - .8f * t, 834);
        sum[x > 0] += r->smoke[j][i] * wild[j][i], all[x > 0] += r->smoke[j][i];
      }
  for (int j = 2; j < NY - 2; j++)
    for (int i = 2; i < NX - 2; i++) {
      float c = r->smoke[j][i], x = (i - FLUID_MIDDLE) * h, y = j * h;
      r->spin[j][i] -= STEP * G * (r->heat[j][i + 1] - r->heat[j][i - 1]) / (2 * h);
      if (c > .002f) {
        r->spin[j][i] +=
            STEP * 230 * c * (wild[j][i] - sum[x > 0] / fmaxf(all[x > 0], 1)) * expf(-t / 1.1f);
      }
      re[j][i] = -r->spin[j][i];
      // it swells: at the ground at once and hard, so it shoots out there; then in lumps, wherever
      // air gets in
      if (c > .002f)
        out[j][i] = c * (t < .35f ? 15 * smooth(8, 0, y) : 0) +
                    c * expf(-t / .9f) * 3.4f *
                        smooth(.42f, .75f, noise(x / 5 + 120, y / 5 + 90 - .6f * t, 837));
    }
  solve(h, 60, 0);
  static Field psi;
  memcpy(psi, re, sizeof psi), memcpy(re, out, sizeof re), memset(im, 0, sizeof im);
  solve(h, 60, 1);
  memcpy(im, re, sizeof im), memcpy(re, psi, sizeof re);
  velocities(h);
  for (int j = 1; j < NY - 1; j++)
    for (int i = 1; i < NX - 1; i++)
      v[j][i] -= 2.2f * smooth(.9f, 2, t); // it lies down again
  const float k = STEP / h;
  carry(r->spin, k), carry(r->smoke, k), carry(r->heat, k), carry(r->dye, k);
  float cool = expf(-STEP / 1.5f), calm = expf(-STEP / .9f);
  for (int j = 0; j < NY; j++)
    for (int i = 0; i < NX; i++) {
      float *c = &r->smoke[j][i];
      r->heat[j][i] *= cool, r->spin[j][i] *= calm;
      if (*c > 0) {
        *c = fmaxf(0, *c - STEP * smooth(.7f, 2.4f, t) *
                               (.12f + 1.1f * smooth(.45f, .75f, r->dye[j][i])) *
                               (.6f + .8f * smooth(0, 14, j * h)));
      }
    }
  for (int i = 0; i < NX; i++) // the row in the ground is as full as the one on it
    r->smoke[1][i] = r->smoke[2][i] = r->smoke[3][i], r->dye[1][i] = r->dye[2][i] = r->dye[3][i],
    r->heat[1][i] = r->heat[2][i] = r->heat[3][i];
  for (int s = 0; s < FLUID_STROKES; s++) {
    if (r->done == 2) { // all specks at once, more of them near its skin
      float a = 3.14159265f * rnd(s, 1, 836), q = sqrtf(.35f + .75f * rnd(s, 2, 836));
      r->sx[s] = FLUID_MIDDLE + 12 * q * cosf(a) / h, r->sy[s] = 4 + 27 * q * sinf(a) / h;
    }
    if (r->sy[s] <= 0)
      continue;
    float x = clamp(r->sx[s], 2, NX - 4), y = clamp(r->sy[s], 2, NY - 4);
    r->sx[s] += k * between(u, x, y), r->sy[s] = fmaxf(3.2f, r->sy[s] + k * between(v, x, y));
    if (r->sx[s] > NX - 6 || r->sx[s] < 6 || r->sy[s] > NY - 6)
      r->sy[s] = 0;
  }
  static Field much, dyed;
  float share[NX];
  for (int i = 0; i < NX; i++)
    share[i] = .30f + .35f * smooth(.6f, 2.2f, t);
  memcpy(much, r->smoke, sizeof much), memcpy(dyed, r->dye, sizeof dyed);
  gather(much, share), gather(dyed, share);
  keep(r, much, dyed);
}

static void on(int which) { // one picture further
  Run *r = &runs[which];
  const Kind *K = &kinds[which];
  const FluidSheet *S = &fluid_sheet[which];
  const float h = S->cell, time = r->done * STEP, column = S->blown * h / STEP;
  const int n = S->blown, seed = 700 + 40 * which;
  blow(r->spin, n), blow(r->smoke, n), blow(r->heat, n), blow(r->dye, n);
  for (int k = 0; k < FLUID_STROKES; k++)
    r->sx[k] += r->sy[k] > 0 ? n : 0;
  // the mouth: it puffs
  float beat = time * K->puffs, in = beat - floorf(beat),
        much = 1 - K->uneven * smooth(.45f, 1, in) * (.55f + .45f * rnd(floori(beat), 1, seed));
  float rad = K->mouth * (.72f + .4f * rnd(floori(beat), 2, seed)) * sqrtf(fmaxf(much, .05f)),
        wide = rad + .5f * n * h;
  float side = K->mouth * .5f * (noise(time * 3.1f, 1, seed) - .5f);
  memset(re, 0, sizeof re), memset(im, 0, sizeof im);
  for (int j = 2; j < NY - 2; j++)
    for (int i = 2; i < NX - 2; i++) {
      float x = (i - FLUID_COLUMN) * h, y = (j - S->row) * h, age = x / column;
      float dx = (x - side) / wide, dy = (y - .5f * rad) / (1.2f * rad),
            at_ = 1 - dx * dx - dy * dy;
      float c = r->smoke[j][i];
      if (at_ > 0 && much > .1f) {
        float fill = smooth(0, .35f, at_);
        r->smoke[j][i] = c = fmaxf(c, fill), r->heat[j][i] = fmaxf(r->heat[j][i], fill);
        r->dye[j][i] = lerp(r->dye[j][i],
            clamp(.5f + 1.1f * dx * (floori(beat) & 1 ? 1 : -1) + .5f * dy, 0, 1), fill);
      }
      if (c > .002f) {
        float hot = r->heat[j][i];
        float jet = -2 * dx / wide * (at_ > 0 ? K->jet * much : 0); // d/dx of the push upwards
        float ax = (i - (float)n * r->done) * h; // the whirls stand in the air that blows by
        float w = noise(ax / K->whirl + 900, y / K->whirl + 50 + .5f * time, seed + 1) +
                  .6f * noise(ax / K->whirl * 2.3f + 900, y / K->whirl * 2.3f + 70 - .8f * time,
                            seed + 2) -
                  .8f;
        r->spin[j][i] +=
            STEP * (jet + K->wild * c * w * (.25f + .75f * hot) * smooth(-.1f, .5f, age));
        im[j][i] = K->swell * c * smooth(0, .15f, age) * expf(-fmaxf(age, 0) / K->swells) *
                   (.15f + 2.6f * smooth(.38f, .8f,
                                      noise(ax / (.9f * K->whirl) + 900,
                                          y / (.9f * K->whirl) + 90 - .7f * time, seed + 3)));
      }
    }
  for (int j = 2; j < NY - 2; j++)
    for (int i = 2; i < NX - 2; i++) {
      r->spin[j][i] += STEP * K->lift * (r->heat[j][i + 1] - r->heat[j][i - 1]) / (2 * h);
      re[j][i] = -r->spin[j][i] * smooth(NX - 3, NX - 60, i);
    }
  solve(h, K->far, 0);
  velocities(h);
  const float k = STEP / h;
  carry(r->spin, k), carry(r->smoke, k), carry(r->heat, k), carry(r->dye, k);
  // cooling, dissolving: first where it is thin, in patches
  float cool = expf(-STEP / K->cools), calm = expf(-STEP / K->calms);
  for (int j = 0; j < NY; j++)
    for (int i = 0; i < NX; i++) {
      float *c = &r->smoke[j][i];
      r->heat[j][i] *= cool, r->spin[j][i] *= calm;
      if (*c <= 0)
        continue;
      float age = (i - FLUID_COLUMN) * h / column, ax = (i - (float)n * r->done) * h, y = j * h;
      float patch = noise(ax / (1.1f * K->whirl) + 900, y / (.6f * K->whirl) + 20, seed + 5);
      *c -= STEP * K->thins * smooth(K->thins_from * .5f, K->thins_from * 1.6f, age) *
            (.25f + 2.2f * smooth(.35f, .8f, patch)) *
            (1 + 3 * smooth(.6f * K->lasts, K->lasts, age));
      if (*c < 0 || j < 3 || j > NY - 5)
        *c = 0;
    }
  // specks
  for (int s = 0; s < FLUID_STROKES; s++)
    if (r->sy[s] > 0) {
      float x = clamp(r->sx[s], 2, NX - 4), y = clamp(r->sy[s], 2, NY - 4);
      r->sx[s] += k * between(u, x, y), r->sy[s] += k * between(v, x, y);
      if (r->sx[s] > NX - 6 || r->sy[s] > NY - 6 || r->sy[s] < 3)
        r->sy[s] = 0;
    }
  float need = FLUID_STROKES / (K->lasts * 24);
  for (int m = 0; m < need; m++) {
    int s = r->fresh++ % FLUID_STROKES;
    float a = 6.2831853f * rnd(r->fresh, 3, seed), q = .95f * sqrtf(rnd(r->fresh, 4, seed));
    r->sx[s] = FLUID_COLUMN + (side + wide * q * cosf(a)) / h,
    r->sy[s] = S->row + rad * (.5f + 1.2f * q * sinf(a)) / h;
  }
  static Field kept, dyed;
  memcpy(kept, r->smoke, sizeof kept), memcpy(dyed, r->dye, sizeof dyed);
  if (which == FLUID_COAL) {
    float share[NX];
    for (int i = 0; i < NX; i++)
      share[i] = smooth(.22f * NX, .62f * NX, i);
    gather(kept, share), gather(dyed, share);
  }
  lobes(which, r->done, kept), lobes(which, r->done, dyed);
  keep(r, kept, dyed);
}
static int reach(int which, int picture) {
  Run *r = &runs[which];
  int most = fluid_sheet[which].pictures;
  picture = picture < 0 ? 0 : picture >= most ? most - 1 : picture;
  if (!r->smokes) {
    r->smokes = calloc((size_t)most, NX * NY), r->dyes = calloc((size_t)most, NX * NY),
    r->spots = calloc((size_t)most, FLUID_STROKES * sizeof(FluidSpot));
    if (!r->smokes || !r->dyes || !r->spots)
      abort();
  }
  while (r->done <= picture)
    which == FLUID_BURST ? burst_on(r) : on(which);
  return picture;
}
const unsigned char *fluid_smoke(int run, int picture) {
  picture = reach(run, picture);
  return runs[run].smokes + (size_t)picture * NX * NY;
}
const unsigned char *fluid_dye(int run, int picture) {
  picture = reach(run, picture);
  return runs[run].dyes + (size_t)picture * NX * NY;
}
const FluidSpot *fluid_spots(int run, int picture) {
  picture = reach(run, picture);
  return runs[run].spots + (size_t)picture * FLUID_STROKES;
}
