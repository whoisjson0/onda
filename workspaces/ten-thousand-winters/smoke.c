// smoke.c: smoke and steam as one sees them. fluid.c makes them flow; here a sheet is cut out along
// its ragged edge, set up in the world behind its chimney or its engine, and painted in hard tones:
// bright where the sun comes through or strikes it, dark in the folds
#include "steam.h"
#include "build.h"
#include "fluid.h"
#include "sky.h"
#include "ice.h"
#include <string.h>

// one sheet for each big chimney, one for the train, from BURSTS on the heavy clouds of this moment
enum { SLOTS = 24, TRAIN = 15, BURSTS = 16 };
#define PLACES (FLUID_X * FLUID_Y)
#define THIN .30f // less smoke than this is not seen
static const V WIND = {.588f, 0, .809f}; // to the right, seen against the evening sun
// over the ironworks and between the roofs: never along our look
static const V WIND_AT_RIVER = {.985f, 0, .173f}, WIND_LOW = {.940f, 0, .342f};

// of this moment, for the paint; bytes, for the chip takes at most 10 MB of variables
static unsigned char smoke_full[SLOTS][PLACES], smoke_light[SLOTS][PLACES];
#define FULL(b) ((b) / 255.f)
#define LIGHT(b) ((b) / 85.f - 1) // -1..2
static struct { float T, slope; int picture, run; } ready[SLOTS];

// How old a chimney's smoke is in a column of the sheet: 0 fresh, 1 a veil
// there coal smoke stays dark and firm for longer
static float before_sun(float T) { return smooth(67, 68, T) * smooth(80, 78.5f, T); }
static float coal_age(float x, float T) {
  // over the street it is near and large: sooner a veil
  float age = (x - FLUID_COLUMN) / (24 * fluid_sheet[FLUID_COAL].blown), sun = before_sun(T),
        late = smooth(78.5f, 80.5f, T);
  return smooth(
      lerp(lerp(1.1f, 1.8f, sun), .5f, late), lerp(lerp(3.6f, 5.5f, sun), 1.9f, late), age);
}

// A chimney's smoke near its mouth: dense from the rim on, without little holes; and while it is
// young it ends in a small rolling head, front points from the mouth, that moves off with the wind
static const unsigned char *at_the_mouth(const unsigned char *c, float front) {
  static unsigned char out[PLACES], wide[PLACES], narrow[PLACES];
  enum { TO = 90, R = 3 };
  const float mx = FLUID_COLUMN, my = fluid_sheet[FLUID_COAL].row;
  memcpy(out, c, PLACES);
  // what is closer together than 2 R grows shut: first everything wider, along and up, then as much
  // narrower
  for (int pass = 0; pass < 4; pass++) {
    const unsigned char *from = pass == 0 ? c : pass & 1 ? wide : narrow;
    unsigned char *to = pass & 1 ? narrow : wide;
    const int step = pass & 1 ? FLUID_X : 1, least = pass > 1;
    for (int j = R; j < FLUID_Y - R; j++)
      for (int i = R; i < TO; i++) {
        const unsigned char *p = from + j * FLUID_X + i;
        int best = *p;
        for (int m = -R; m <= R; m++)
          best = (p[m * step] < best) == least ? p[m * step] : best;
        to[j * FLUID_X + i] = (unsigned char)best;
      }
  }
  for (int j = 2 * R; j < FLUID_Y - 2 * R; j++)
    for (int i = 2 * R; i < TO - R; i++)
      out[j * FLUID_X + i] = (unsigned char)lerp(
          narrow[j * FLUID_X + i], c[j * FLUID_X + i], smooth(TO - 26, TO - R, i));
  // the rim itself, as wide as the chimney, and the first metres over it
  for (int j = (int)my - 3; j < my + 9; j++)
    for (int i = 4; i < 40; i++) {
      float x = i - mx - .35f * (j - my),
            full = smooth(4.9f, 3.6f,
                       (x > 0 ? x / (1 + .12f * fmaxf(0, j - my)) : -x) +
                           1.2f * (noise(i / 2.5f, j / 2.5f - 5 * now.T, 866) - .5f)) *
                   smooth(my + 9, my + 4, j);
      out[j * FLUID_X + i] = (unsigned char)fmaxf(out[j * FLUID_X + i], 235 * full);
    }
  if (front > FLUID_X)
    return out;
  float sum = 0, sx = 0, sy = 0;
  int end = (int)fminf(FLUID_X, mx + front + 14);
  for (int j = 0; j < FLUID_Y; j++)
    for (int i = 0; i < FLUID_X; i++) {
      unsigned char *o = &out[j * FLUID_X + i];
      if (!*o)
        continue;
      float d2 = (i - mx) * (i - mx) + (j - my) * (j - my);
      if (d2 < (front - 12) * fabsf(front - 12))
        continue;
      if (d2 > (front + 9) * (front + 9)) {
        *o = 0;
        continue;
      }
      float d = sqrtf(d2),
            much = *o * smooth(front + 3, front - 6,
                            d + 9 * (noise(i / 4.5f, j / 4.5f - 1.2f * now.T, 867) - .5f));
      if (fabsf(d - front) < 5 && i < end)
        sum += *o, sx += *o * (float)i, sy += *o * (float)j;
      *o = (unsigned char)much;
    }
  float head = (5.4f + .07f * front) * smooth(110, 50, front);
  if (sum <= 0 || head < 1)
    return out;
  sx /= sum, sy /= sum;
  for (int k = 0; k < 9; k++) { // lumps that roll round each other, back under the wind
    float a = 2.4f * k - 2.6f * now.T, far = head * (k ? .55f + .5f * rnd(k, 1, 868) : 0),
          r = head * (k ? .32f + .32f * rnd(k, 2, 868) : .8f), x = sx + far * cosf(a),
          y = sy + .85f * far * sinf(a);
    for (int j = (int)fmaxf(1, y - r - 2); j < fminf(FLUID_Y - 1, y + r + 2); j++)
      for (int i = (int)fmaxf(1, x - r - 2); i < fminf(FLUID_X - 1, x + r + 2); i++) {
        float d = sqrtf((i - x) * (i - x) + (j - y) * (j - y)) +
                  2.2f * (noise(i / 2.6f, j / 2.6f, 869) - .5f),
              full = 225 * smooth(r + .8f, r - 1.4f, d);
        out[j * FLUID_X + i] = (unsigned char)fmaxf(out[j * FLUID_X + i], full);
      }
  }
  return out;
}

// The chimneys of the ironworks, from 12 on, stand near to us, up to T 73: 1 for them. Their smoke
// wells up out of the mouth in lumps of two sizes, widens, and frays
// 10 begins just before the train comes
static float is_near(int slot) {
  return slot >= 12 && slot < TRAIN ? smooth(73.2f, 72, now.T)
         : slot == 10               ? smooth(78.4f, 77.2f, now.T)
                                    : 0;
}
static float near_lump[PLACES]; // light and shade of these lumps
static const unsigned char *near_smoke(const unsigned char *c, float age, float near_, int slot) {
  static unsigned char out[PLACES];
  static float inside[PLACES], along[PLACES], side[PLACES];
  enum { FAR = 130 };
  // there the wind blows across our look, else partly away from us: gaps would look like feathers,
  // so they are shorter and fewer
  const int river = slot >= 12;
  const float mx = FLUID_COLUMN, my = fluid_sheet[FLUID_COAL].row,
              front = 6 + 25 * age + 9 * smooth(0, .6f, age), wells = smooth(0, .8f, age),
              young = smooth(1.5f, .7f, age), luck = 31 * slot + 300, blow = 24 * now.T;
  for (int k = 0; k < PLACES; k++)
    inside[k] = -9, near_lump[k] = 0;
  // round every point of its way, which starts upwards
  for (int k = 0; k < FAR && k < front + 8; k++) {
    float a = k, w = (4.3f + 17 * (1 - expf(-a / 36))) * lerp(.5f, 1, wells);
    float x = mx + a * a / (a + 3), y = my - 2 + 10 * (1 - expf(-a / 5)) + .06f * a +
                                        2.4f * smooth(6, 40, a) * sinf((a - blow) / 9 + luck);
    int r = (int)(1.7f * w) + 1;
    for (int j = (int)y - r < 1 ? 1 : (int)y - r; j <= y + r && j < FLUID_Y - 1; j++)
      for (int i = (int)x - r < 1 ? 1 : (int)x - r; i <= x + r; i++) {
        float d = 1 - sqrtf((i - x) * (i - x) + (j - y) * (j - y)) / w;
        int at_ = j * FLUID_X + i;
        if (d > inside[at_])
          inside[at_] = d, along[at_] = a, side[at_] = (j - y) / w;
      }
  }
  for (int j = 0; j < FLUID_Y; j++)
    for (int i = 0; i < FLUID_X; i++) {
      const int at_ = j * FLUID_X + i;
      float full = 0;
      if (inside[at_] > -.8f) {
        // above it rolls upwards, below downwards
        const float a = along[at_], x = i - blow + 9000,
                    up = j - (side[at_] > 0 ? 1.f : -1.f) * 3 * now.T + luck;
        const float older = smooth(8, 45, a), size = lerp(7 - 2 * young, 16, older),
                    frays = fmaxf(older, young * smooth(2, 9, a));
        // round outwards, creased inwards
        float large = fabsf(2 * noise(x / size, up / size, 871) - 1),
              small = fabsf(2 * noise(x / (.45f * size), up / (.45f * size), 872) - 1);
        float lump = .85f * large + .34f * small - .42f,
              streak = noise(x / (river ? 22 : 11), (j + .15f * i) / 5 + luck, 873);
        full = .34f + 1.15f * inside[at_] + lerp(.35f, .95f, frays) * lump;
        // bays and gaps along the wind
        full -= (river ? 1.7f : 1.15f) * smooth(12, 40, a) * smooth(.54f, .78f, streak) *
                lerp(1, .75f, smooth(0, .8f, inside[at_]));
        full -=
            2.4f * smooth(front - 12 - 5 * young, front + 9,
                       a + (11 + 9 * young) *
                               (noise(x / (8 - 3 * young), j / (5.5f - 1.5f * young), 874) - .5f)) +
            .25f * (1 - wells) * smooth(2, 9, a);
        // rosier on the side of the sun
        near_lump[at_] = lerp(.35f, river ? .70f : 1.15f, frays) * lump - (river ? 0 : .14f) +
                         .30f * smooth(5, 25, a) * side[at_];
      }
      full = lerp(clamp(full, 0, 1), c[at_] / 255.f, smooth(95, FAR - 10, i - mx));
      out[at_] = (unsigned char)(255 * lerp(c[at_] / 255.f, full, near_) + .5f);
    }
  return out;
}

// Before the low sun the old end of a chimney's smoke thins out: 0 firm, 1 the last remains, for
// smoke as old as old_at says
static float thins_out(float old) {
  return smooth(73.5f, 75.5f, now.T) * smooth(80, 78.5f, now.T) * smooth(.30f, .72f, old);
}
// ... and its many small shreds run together, along the wind more than upwards
static const unsigned char *run_together(const unsigned char *c, float front) {
  static unsigned char out[PLACES];
  static float sums[FLUID_Y + 1][FLUID_X + 1];
  enum { ALONG = 9, UP = 3 };
  // no smoke has come further
  int from = FLUID_COLUMN + 40, end = FLUID_COLUMN + (int)front + 12 + ALONG;
  while (from < FLUID_X && thins_out(coal_age(from, now.T)) <= 0)
    from++;
  end = end < FLUID_X ? end : FLUID_X;
  if (from >= end)
    return c;
  memcpy(out, c, PLACES);
  for (int j = 0; j < FLUID_Y; j++) {
    float row = sums[j + 1][from - ALONG] = 0;
    for (int i = from - ALONG; i < end; i++)
      row += c[j * FLUID_X + i], sums[j + 1][i + 1] = sums[j][i + 1] + row;
  }
  for (int i = from; i < end; i++) {
    const float far = thins_out(coal_age(i, now.T));
    if (far <= 0)
      continue;
    const int i0 = i - ALONG, i1 = i + ALONG + 1 < end ? i + ALONG + 1 : end;
    for (int j = 0; j < FLUID_Y; j++) {
      const int j0 = j > UP ? j - UP : 0, j1 = j + UP + 1 < FLUID_Y ? j + UP + 1 : FLUID_Y;
      float mean = (sums[j1][i1] - sums[j0][i1] - sums[j1][i0] + sums[j0][i0]) /
                   ((2 * ALONG + 1) * (2 * UP + 1));
      out[j * FLUID_X + i] =
          (unsigned char)lerp(c[j * FLUID_X + i], fminf(255, 1.9f * mean), smooth(0, .6f, far));
    }
  }
  return out;
}

// light falls into the sheet along rows, from above and from where the sun stands in the picture:
// slope points aside for each row
static void make_ready(int slot, int run, int picture, float slope, float front) {
  if (ready[slot].T == now.T && ready[slot].run == run && ready[slot].picture == picture &&
      ready[slot].slope == slope)
    return;
  ready[slot].T = now.T, ready[slot].run = run, ready[slot].picture = picture,
  ready[slot].slope = slope;
  const unsigned char *c = fluid_smoke(run, picture), *d = fluid_dye(run, picture);
  const float near_ = front > 0 ? is_near(slot) : 0;
  c = front > 0 ? run_together(at_the_mouth(c, front), front) : c;
  c = near_ > 0 ? near_smoke(c, (front - 5) / 26, near_, slot) : c;
  static float deep[2][FLUID_X];
  const float k = fluid_sheet[run].cell * (run == FLUID_TRAIN      ? .26f
                                              : run == FLUID_BURST ? .17f
                                                                   : .13f);
  for (int i = 0; i < FLUID_X; i++)
    deep[0][i] = deep[1][i] = 0;
  // coal smoke is dull
  const float bright = run == FLUID_COAL ? .90f : 1.08f, own = run == FLUID_TRAIN ? .5f : .26f,
              folds = run == FLUID_TRAIN ? 1 : .42f;
  slope = clamp(slope, -1.4f, 1.4f);
  int whole = floori(slope);
  float part_ = slope - whole;
  for (int j = FLUID_Y - 1; j >= 0; j--) {
    const float *above = deep[j & 1];
    float *here = deep[(j + 1) & 1];
    unsigned char *full = smoke_full[slot] + j * FLUID_X, *light = smoke_light[slot] + j * FLUID_X;
    const unsigned char *a = c + j * FLUID_X, *b = d + j * FLUID_X;
    for (int i = 0; i < FLUID_X; i++) {
      int m = i + whole;
      float from = m < 0 || m > FLUID_X - 2 ? 0 : lerp(above[m], above[m + 1], part_),
            much = a[i] / 255.f;
      here[i] = .87f * from + k * much;
      full[i] = a[i];
      // sooty where it leaves the chimney
      float fresh = 1, lump = 0,
            dark = run == FLUID_COAL
                       ? .55f * smooth(20, 5, i - FLUID_COLUMN + .6f * (j - fluid_sheet[run].row))
                       : 0;
      // its folds would show every roll of the flow: soon small lumps of the air itself take their
      // place
      if (run == FLUID_TRAIN && much > .01f) {
        float x = i - 3.f * picture;
        fresh = smooth(26, 8, i - FLUID_COLUMN);
        lump = (1 - fresh) * (.95f * (noise(x / 6.5f + 900, j / 5.5f, 861) - .5f) +
                                 .5f * (noise(x / 3 + 900, j / 2.7f, 862) - .5f));
      }
      if (near_ > 0)
        fresh = 1 - near_, lump = near_ * near_lump[j * FLUID_X + i];
      // a fold: what lies three rows nearer to the light came out at another time
      int m3 = i + (int)(3 * slope), fold = 0;
      if (j < FLUID_Y - 3 && m3 >= 0 && m3 < FLUID_X && a[3 * FLUID_X + m3] > 60)
        fold = b[i] - b[3 * FLUID_X + m3];
      float lit = much < .01f ? .56f
                              : bright - here[i] +
                                    fresh * (own * (b[i] / 255.f - .5f) + folds * fold / 255.f) +
                                    lump - dark;
      lit = near_ > 0 ? lerp(lit, fminf(lit, .84f), near_) : lit; // no brighter than rose
      light[i] = (unsigned char)(85 * (1 + clamp(lit, -1, 2)) + .5f);
    }
  }
}

// ---- cut out ------------------------------------------------------------------------------------
typedef struct Sheet Sheet;
struct Sheet {
  int slot, run, picture, step;
  float first, last; // columns between which there is any
  float thin;        // dissolves it
  float ink;         // 0 coal, 1 steam, 2 snow, 3 dust; a single stroke 4 more
  V o, along;        // the mouth; where the wind goes
  float size, lift;  // scale; metres it rises further
  float tall;        // a heavy cloud only: times as high
  float T;
  float front; // of a chimney: so many points from the mouth the smoke has come
  float age; // a heavy cloud only: seconds since the blow
  const unsigned char *dye; // of this picture
};
// How old the smoke of a column is: 0 fresh, with folds and firm edges; 1 a veil of one tone, full
// of holes, that hardly differs from the sky
static float old_at(const Sheet *s, float x) {
  if (s->run == FLUID_BURST)
    return s->ink > 2.5f ? smooth(.1f, 1.5f, s->age) : smooth(.4f, 2.0f, s->age);
  return s->run == FLUID_TRAIN
             ? smooth(.7f, 2.4f, (x - FLUID_COLUMN) / (24 * fluid_sheet[s->run].blown))
             : coal_age(x, s->T);
}
#define INK(s, x) ((s)->ink + .45f * old_at(s, x)) // the fraction tells the paint the age
static V set_up(const Sheet *s, float x, float y) { // the place of a point of the sheet
  const FluidSheet *S = &fluid_sheet[s->run];
  float a = (x - FLUID_COLUMN) * S->cell, h = (y - S->row) * S->cell;
  if (s->run == FLUID_BURST)
    return add(mad(s->o, s->along, (x - FLUID_MIDDLE) * S->cell * s->size),
        v3(0, h * s->size * s->tall, 0));
  if (s->run == FLUID_TRAIN)
    return steam_train_left(s->T, a / 30, h);
  // over the mouth it stands level, then it bends up
  const float on_ = fmaxf(a, 0), away = on_ * on_ / (on_ + 9);
  // the sheet bends as the plume does
  float rest = expf(-away / 70), steep = s->lift * rest / 70 * (1 - 81 / ((on_ + 9) * (on_ + 9))),
        k = 1 / sqrtf(1 + steep * steep);
  V p = mad(s->o, s->along, (a - .8f * h * steep * k) * s->size);
  p.y += (h * k + s->lift * (1 - rest)) * s->size;
  return p;
}
static void piece(Frame *f, const Sheet *s, const float (*p)[2], int n) {
  V at_[6], local[6], face_ = norm(sub(f->cam.o, set_up(s, p[0][0], p[0][1])));
  Part q = part(STEAM_SMOKE, GRAIN_X, s->slot);
  for (int k = 0; k < n; k++)
    at_[k] = set_up(s, p[k][0], p[k][1]), local[k] = v3(p[k][0], p[k][1], INK(s, p[k][0]));
  for (int k = 2; k < n; k++)
    tri(f, at_[0], at_[k - 1], at_[k], face_, face_, face_, local[0], local[k - 1], local[k], q);
}
static float seen_at(const Sheet *s, int i, int j) { // above 0: smoke
  const int at_ = j * FLUID_X + i;
  float full = FULL(smoke_full[s->slot][at_]), old = old_at(s, i), hole = 0;
  if (full <= 0 && s->run == FLUID_COAL)
    return -THIN - s->thin;
  const float far = s->run == FLUID_COAL ? thins_out(old) : 0;
  // the bands in which it came out are drawn long by the flow: every other one opens
  if (old > 0 && far < .6f && full > THIN + s->thin) {
    float d = s->dye[at_] / 255.f;
    if (s->run == FLUID_COAL) // torn along the wind, not along its rolls
      d = .12f * d + .62f * noise((i - (float)s->picture) / 24 + 900, j / 7.f, 863);
    if (s->run == FLUID_TRAIN)
      d = .12f * d + .42f * noise((i - 3.f * s->picture) / 11 + 900, j / 4.5f, 863) +
          .20f * noise((i - 3.f * s->picture) / 4 + 900, j / 2.5f, 864);
    hole = old *
           (s->run == FLUID_COAL ? .45f
               : s->ink > 2.5f   ? .6f
                                 : 1) *
           (.06f + 1.0f * smooth(.40f - .35f * old, .85f,
                              .5f + .5f * sinf((s->run == FLUID_COAL ? 13 : 26) * d + .05f * i +
                                               .11f * j)));
  }
  if (far > 0) // few remains, long along the wind, with soft bays
    hole = lerp(hole,
        fmaxf(0, noise((i - (float)s->picture) / 26 + 900, j / 7.f, 863) - .70f + .36f * old),
        smooth(0, .6f, far));
  if (s->front > 0)
    hole *= 1 - is_near(s->slot);
  if (s->run == FLUID_BURST && s->ink < 2.5f) // snow that stands high goes first
    hole += old * smooth(8, 30, j - 14 * (1 - old));
  return full - THIN - s->thin - hole -
         1.0f * smooth(.55f, 1, i / s->last) * (s->last < FLUID_X - 40);
}
static void cut_out(Frame *f, Sheet *s) {
  const int e = s->step;
  s->dye = fluid_dye(s->run, s->picture);
  int i0 = (int)fmaxf(2, s->first) / e * e, i1 = (int)fminf(FLUID_X - 4 - e, s->last);
  for (int j = e; j + e < FLUID_Y - 1; j += e)
    for (int i = i0 + e; i < i1; i += e) {
      float v[4] = {
          seen_at(s, i, j), seen_at(s, i + e, j), seen_at(s, i + e, j + e), seen_at(s, i, j + e)};
      int in = (v[0] > 0) + (v[1] > 0) + (v[2] > 0) + (v[3] > 0);
      if (!in)
        continue;
      if (in == 4) { // as many full squares as lie side by side
        // where the sheet bends, small ones, or slits would open
        int end = i + e, most = i + (s->front > 0 && i < FLUID_COLUMN + 32 ? 1 : 10) * e;
        most = most < i1 ? most : i1;
        while (end < most && seen_at(s, end + e, j) > 0 && seen_at(s, end + e, j + e) > 0)
          end += e;
        float y0 = j - .06f * e, y1 = j + 1.06f * e;
        piece(f, s,
            (const float[][2]){{(float)i, y0}, {(float)end, y0}, {(float)end, y1}, {(float)i, y1}},
            4);
        i = end - e;
        continue;
      }
      static const float corner[4][2] = {{0, 0}, {1, 0}, {1, 1}, {0, 1}};
      float p[8][2];
      int n = 0;
      for (int k = 0; k < 4; k++) {
        int m = (k + 1) & 3;
        if (v[k] > 0)
          p[n][0] = i + corner[k][0] * e, p[n++][1] = j + corner[k][1] * e;
        if ((v[k] > 0) != (v[m] > 0) && n < 6) {
          float u = v[k] / (v[k] - v[m]);
          p[n][0] = i + lerp(corner[k][0], corner[m][0], u) * e,
          p[n++][1] = j + lerp(corner[k][1], corner[m][1], u) * e;
        }
      }
      if (n > 2)
        piece(f, s, (const float(*)[2])p, n > 6 ? 6 : n);
    }
}

// Single strokes: each lies along the way that a speck of the smoke has gone in the air, so they
// curl with it and fray its edge
static void strokes(Frame *f, const Sheet *s, int many, int steps) {
  const FluidSpot *at_[FLUID_BACK];
  const FluidSheet *S = &fluid_sheet[s->run];
  int back = s->picture < FLUID_BACK - 1 ? s->picture : FLUID_BACK - 1;
  if (back < 2)
    return;
  for (int k = 0; k <= back; k++)
    at_[k] = fluid_spots(s->run, s->picture - k);
  for (int n = 0; n < many; n++) {
    float x[FLUID_BACK], y[FLUID_BACK];
    int have = 0;
    for (int k = 0; k <= back; k++, have++) {
      const FluidSpot *p = &at_[k][n];
      if (p->x < 0)
        break;
      x[k] = p->x / 32.f + S->blown * k, y[k] = p->y / 32.f;
      if (k && fabsf(x[k] - x[k - 1]) + fabsf(y[k] - y[k - 1]) > 6)
        break;
    }
    if (have < 4 ||
        (s->front > 0 && (x[0] - FLUID_COLUMN > s->front - 9 || x[0] < FLUID_COLUMN + 22)) ||
        x[0] < s->first || x[0] > s->last - 6 || x[0] > FLUID_X - 30 || y[0] < 4 ||
        y[0] > FLUID_Y - 5)
      continue;
    float much = FULL(smoke_full[s->slot][(int)y[0] * FLUID_X + (int)x[0]]) - s->thin,
          age = s->run == FLUID_BURST ? .7f : (x[0] - FLUID_COLUMN) / (FLUID_X * .6f);
    // far down the wind few, and broad
    if (much < .07f || (much > .8f && n % 3) || (s->run == FLUID_COAL && age > .45f && n % 5 > 1))
      continue;
    // while it bursts out it is one mass
    if (s->run == FLUID_BURST &&
        (old_at(s, x[0]) < .25f || (s->ink < 2.5f && y[0] > lerp(60, 9, old_at(s, x[0])))))
      continue;
    if (s->front > 0 && rnd(n, 5, 78) < is_near(s->slot))
      continue;
    if (s->run == FLUID_COAL && rnd(n, 4, 78) < 1.6f * thins_out(old_at(s, x[0])))
      continue;
    // old strokes are long and broad and lie along the way the smoke goes
    const float old = old_at(s, x[0]), longer = 1 + 2.2f * old;
    float wide = (1 + 1.3f * old) * (.55f + 1.0f * rnd(n, 1, 78)) * (.5f + .8f * fminf(age, 1)) *
                 smooth(.05f, .28f, much) * smooth(3, 7, (float)have) *
                 (s->run == FLUID_COAL ? 1 + .8f * smooth(.3f, .7f, age) : 1);
    V eye = f->cam.o, last0 = v3(0, 0, 0), last1 = last0, l = v3(x[0], y[0], INK(s, x[0]) + 4);
    Part q = part(STEAM_SMOKE, GRAIN_X, s->slot + 32 * (n & 2047));
    for (int k = 0; k <= steps; k++) {
      float u = (float)k / steps * (have - 1.001f), t = (float)k / steps;
      int a = (int)u;
      float px = lerp(x[a], x[a + 1], u - a), py = lerp(y[a], y[a + 1], u - a),
            dx = x[a + 1] - x[a], dy = y[a + 1] - y[a], d = sqrtf(dx * dx + dy * dy) + 1e-3f;
      // what has fallen lies flat
      px = x[have / 2] + (px - x[have / 2]) * longer,
      py = y[have / 2] + (py - y[have / 2]) * (s->run == FLUID_BURST ? .25f : longer);
      float w = wide * powf(4 * fmaxf(t, .02f) * (1.02f - t), .5f);
      V p0 = set_up(s, px - dy / d * w, py + dx / d * w),
        p1 = set_up(s, px + dy / d * w, py - dx / d * w), to = norm(sub(eye, p0));
      float off = (.3f + .5f * rnd(n, 2, 78)) * s->size;
      p0 = mad(p0, to, off), p1 = mad(p1, to, off);
      if (k)
        tri(f, last0, last1, p1, to, to, to, l, l, l, q),
            tri(f, last0, p1, p0, to, to, to, l, l, l, q);
      last0 = p0, last1 = p1;
    }
  }
}

// where the sun stands in the picture, seen from the middle of the sheet
static float slope_to_sun(const Frame *f, V middle, V along) {
  V sun = f->sun, r = f->cam.R;
  V d = norm(sub(middle, f->cam.o));
  float aside = dot(sub(sun, d), r) * (dot(along, r) < 0 ? -1.f : 1.f),
        up = fmaxf(.25f, sun.y - d.y + .45f);
  return clamp(aside / up, -1.2f, 1.2f);
}
// so many points in one step, by how large they are in the picture
static int fineness(const Frame *f, V p, float cell) {
  float size = cell * f->cam.f / fmaxf(8, len(sub(p, f->cam.o))) * 540 / f->cam.cy;
  return size > 1.7f ? 1 : size > .8f ? 2 : size > .35f ? 4 : 8;
}

#define COAL_FROM(slot) (STEAM_STACK_BORN(slot) + STEAM_STACK_TAKES)
enum { FLOWS_BEFORE = 60 }; // pictures: the flow has long settled when the smoke is first seen
static int coal_picture(int slot) {
  return FLOWS_BEFORE + floori((now.T - COAL_FROM(slot)) * 24 + .5f);
}
static float dissolves(void) { return .75f * smooth(82.5f, 86.5f, now.T); }

void steam_smoke(
    Frame *f, float x, float y, float z, int slot, float to, float layer, float strength) {
  float T = now.T, from = COAL_FROM(slot);
  if (T < from || T > 89.6f)
    return;
  Sheet s = {.slot = slot,
      .run = FLUID_COAL, .picture = coal_picture(slot),
      .last = lerp(FLUID_X, 85, smooth(78.8f, 81, T)), .thin = dissolves(), .o = v3(x, y + 1, z),
      .along = slot < 12 ? WIND : WIND_AT_RIVER, .size = .42f + .5f * strength, .lift = layer - 12,
      .T = T};
  s.first = T > to ? FLUID_COLUMN + 24 * (T - to) : 0;
  s.front = 5 + 26 * (T - from);
  float reach = fminf(T - from, 17) * 19 * s.size;
  V middle = add(mad(s.o, s.along, .45f * reach), v3(0, .6f * layer, 0));
  if (!seen(f, middle, .6f * reach + 45))
    return;
  make_ready(slot, FLUID_COAL, s.picture, slope_to_sun(f, middle, s.along), s.front);
  s.step = fineness(f, mad(s.o, s.along, .3f * reach), fluid_sheet[0].cell * s.size);
  s.step = s.step > 2 ? 2 : s.step;
  cut_out(f, &s);
  strokes(f, &s, s.step == 1 ? 420 : 260, 4);
}

// Every bit of a thread keeps the luck of the moment it left the fire, so curls and gaps travel up
// with it
static float sways(float e, float a) {
  return sinf(1.5f * e + a) + .45f * sinf(3.3f * e + 2.3f * a);
}
// moves: how fast the fire itself goes; wide: times as thick, with softer bends
void steam_wisp(Frame *f, V foot, V moves, float size, float wide, float born, float gone, int id) {
  const float T = now.T, lasts = 5;
  if (T < born || T > gone + lasts || !seen(f, add(foot, v3(4 * size, 7 * size, 0)), 11 * size))
    return;
  // metres to a pixel of 1080p
  const float far = len(sub(foot, f->cam.o)), pixel = far / f->cam.f * f->cam.cy / 540;
  const int steps = size / pixel > 9 ? 56 : 32, strands = size / pixel > 5 ? 5 : 3;
  // when the fire is out all of it gets thinner, nothing is cut off below
  const float dying = 1 - smooth(gone, gone + 2, T);
  if (dying <= 0)
    return;
  V wind = WIND_LOW, aside = norm(v3(f->cam.R.x, 0, f->cam.R.z));
  for (int k = 0; k < strands; k++) {
    V last0 = foot, last1 = foot;
    float width0 = 0;
    for (int i = 0; i <= steps; i++) {
      // more steps near the fire
      float u = (float)i / steps, a = lasts * u * (.35f + .65f * u),
            e = (T - a) * (wide > 1 ? .62f : 1), own = id * 1.7f + k * 2.4f;
      float curl = .24f * a + .030f * a * a,
            apart = k ? .10f * a + .22f * a * a / (1 + .25f * a) : 0;
      V p = add(mad(foot, moves, -a), mul(wind, size * (.25f * a + .20f * a * a)));
      p.y += size * 4.4f * powf(a, .80f);
      p = mad(p, aside, size * (curl * sways(e, id * 1.7f) + .45f * apart * sways(.8f * e, own)));
      p.y += size *
             (.6f * curl * sways(e + 1.1f, id * 2.9f) + .35f * apart * sways(.9f * e + 2, own + 1));
      float beat = e * (1.5f + .23f * k) + 7.3f * k, n = floorf(beat), in = beat - n;
      // gaps, more of them higher up
      float there_ = rnd((int)n & 4095, 40 * (id & 255) + k, 79) >
                     ((k ? .28f : .10f) + .10f * a) * (wide > 1 ? .45f : 1);
      float w = there_ * powf(4 * in * (1 - in), .6f) * size *
                (k ? .05f + .045f * a : .07f + .050f * a) * wide *
                smooth(1, .4f, a / (lasts * (1 - .13f * ((k * 3 + id) % 5)))) * (T - a > born) *
                dying;
      w = w > .02f * size ? fmaxf(w, .55f * fminf(wide, 1.7f) * pixel) : 0;
      V q0 = p, q1 = p, to = norm(sub(f->cam.o, p));
      V way = sub(p, mul(add(last0, last1), .5f)), across = cross(way, to);
      across = dot(across, across) > 1e-8f ? norm(across) : aside;
      q0 = mad(p, across, -w), q1 = mad(p, across, w);
      if (i && (w > 0 || width0 > 0)) {
        V l = v3(u, 0, 9);
        Part part_ = part(STEAM_SMOKE, GRAIN_X, 8 * (id & 255) + k);
        tri(f, last0, last1, q1, to, to, to, l, l, l, part_),
            tri(f, last0, q1, q0, to, to, to, l, l, l, part_);
      }
      last0 = q0, last1 = q1, width0 = w;
    }
  }
}
// One tongue that flares upwards; its two edges bulge each in its own way, and the bulges travel up
// with the steam
void steam_jet(Frame *f, V foot, V moves, float size, float born, float gone, int id) {
  const float T = now.T, lasts = .75f;
  enum { UP = 44 };
  // once the valve is shut it melts into the sky
  const float pale = smooth(gone - .05f, gone + .30f, T), z = 10 + .9f * pale;
  if (T < born || pale >= 1 || !seen(f, foot, 14 * size))
    return;
  V side = norm(v3(f->cam.R.x, 0, f->cam.R.z)), old[3] = {foot, foot, foot};
  for (int i = 0; i <= UP; i++) {
    float u = (float)i / UP, a = lasts * u * (.4f + .6f * u), e = T - a, luck = 1.9f * id;
    float open =
        smooth(born, born + .10f, e) * smooth(gone, gone - .10f, e) * smooth(lasts, .4f * lasts, a);
    float w = size * (.28f + 1.9f * powf(a, .7f)) * sqrtf(open) * (1 - .7f * pale),
          bend = size * .9f * a * sinf(6 * e + luck);
    V p = add(mad(mad(foot, moves, -a), side, bend),
        v3(1.2f * a, size * 12.5f * (1 - expf(-2.2f * a)), .9f * a));
    float bulge = .38f * smooth(.04f, .30f, a), left = w * (1 + bulge * sinf(17 * e + luck)),
          right = w * (1 + bulge * sinf(21 * e + 2.2f * luck));
    V row[3] = {mad(p, side, -left), p, mad(p, side, right)}, to = norm(sub(f->cam.o, p));
    Part q = part(STEAM_SMOKE, GRAIN_X, id);
    float u0 = (float)(i - 1) / UP;
    for (int k = 0; i && k < 2; k++) {
      V l0 = v3(u0, k - 1.f, z), l1 = v3(u0, k, z), l2 = v3(u, k, z), l3 = v3(u, k - 1.f, z);
      tri(f, old[k], old[k + 1], row[k + 1], to, to, to, l0, l1, l2, q),
          tri(f, old[k], row[k + 1], row[k], to, to, to, l0, l2, l3, q);
    }
    for (int k = 0; k < 3; k++)
      old[k] = row[k];
  }
}
// A great fire: a plume of single strokes that taper to points, with air between them. All that
// bends, swells and turns it hangs on the moment e at which the smoke left the fire, so every bend,
// neck and belly climbs
void fluid_column(Frame *f, V foot, float size, float born, float gone, int id) {
  const float T = now.T, lasts = 5, dying = 1 - smooth(gone, gone + 1.6f, T);
  enum { STRANDS = 44, STEPS = 72 };
  if (T < born || dying <= 0 || !seen(f, add(foot, v3(4 * size, 7 * size, 0)), 11 * size))
    return;
  // the old smoke high up is the first to go
  const float top = lerp(.30f, 1.35f, smooth(0, 1, dying));
  V wind = WIND_LOW, aside = norm(v3(f->cam.R.x, 0, f->cam.R.z)), Y = v3(0, 1, 0),
    near_ = cross(aside, Y);
  near_ = dot(near_, sub(f->cam.o, foot)) < 0 ? mul(near_, -1) : near_;
  V axis[STEPS + 1];
  float broad[STEPS + 1], puffs[STEPS + 1];
  for (int i = 0; i <= STEPS; i++) {
    float u = (float)i / STEPS, a = lasts * u * (.30f + .70f * u), e = T - a,
          high = size * 4.4f * powf(a, .80f);
    // about one puff a second, none like the last
    float breath = 1.05f * e + .22f * sinf(2.1f * e), n = floorf(breath), in = breath - n,
          swell = sinf(3.14159265f * in);
    puffs[i] = .48f + (.35f + .55f * rnd((int)n & 4095, id, 89)) * swell * swell;
    broad[i] = size * (.07f + .47f * a + .015f * a * a) * puffs[i];
    float bend = 1.5f * size * (.07f + .47f * a + .015f * a * a) * .9f * (1 - expf(-high / 5)) *
                 (.72f * sinf(3.7f * e + id) + .38f * sinf(7.0f * e + 1.3f * id));
    axis[i] =
        add(mad(mad(foot, wind, size * (.25f * a + .20f * a * a)), aside, bend), v3(0, high, 0));
  }
  for (int k = 0; k < STRANDS; k++) {
    // one stroke after the other goes, the broad ones last
    const float goes = .75f * (1 - rnd(k, id, 86)), stays = smooth(goes, goes + .25f, dying);
    if (stays <= .1f)
      continue;
    const float out = sqrtf(rnd(k, id, 81)), luck = 6.28f * rnd(k, id, 83),
                pace = 1.1f + 1.0f * rnd(k, id, 84),
                turns = (k & 1 ? 1 : -1) * (2.6f + 1.6f * rnd(k, id, 82));
    const float broad_ = .45f + 1.7f * rnd(k, id, 86) * rnd(k, id, 86);
    V last = foot, last0 = foot, last1 = foot;
    float width0 = 0;
    for (int i = 0; i <= STEPS; i++) {
      float u = (float)i / STEPS, a = lasts * u * (.30f + .70f * u), e = T - a;
      // some roll out of a belly and back in
      float angle = luck + turns * e + .8f * a,
            curl = k % 4 ? 0 : .55f * (puffs[i] - .48f) * fmaxf(0, sinf(8 * e + luck));
      float side = sinf(angle) * (out + curl), deep = cosf(angle) * out;
      V p = mad(mad(axis[i], aside, broad[i] * side), near_, broad[i] * deep);
      p.y += .35f * broad[i] * sinf(5 * e + 2 * luck);
      float beat = pace * e + luck, n = floorf(beat), in = beat - n;
      // above the trees only torn veils and single curls
      int there = rnd((int)n & 4095, 64 * (id & 255) + k, 85) > .48f + .14f * smooth(.9f, 2.2f, a);
      float w = there * powf(4 * in * (1 - in), 1.2f) * size * (.009f + .036f * a) * broad_ *
                (deep < 0 ? .75f : 1) * smooth(1, .55f, u) * smooth(born, born + .4f, e) *
                smooth(0, .03f, a) * stays * smooth(top, top - .3f, u);
      V to = norm(sub(f->cam.o, p)), across = cross(sub(p, last), to);
      across = dot(across, across) > 1e-8f ? norm(across) : aside;
      V q0 = mad(p, across, -w), q1 = mad(p, across, w), l = v3(u, deep, 12.9f - .9f * dying);
      if (i && (w > 0 || width0 > 0)) {
        Part q = part(STEAM_SMOKE, GRAIN_X, 64 * (id & 31) + k);
        tri(f, last0, last1, q1, to, to, to, l, l, l, q),
            tri(f, last0, q1, q0, to, to, to, l, l, l, q);
      }
      last = p, last0 = q0, last1 = q1, width0 = w;
    }
  }
}
void fluid_thread(Frame *f, V foot, float size, float born, float gone, int id) {
  steam_wisp(f, foot, v3(0, 0, 0), size, 1, born, gone, id);
}

// From T 80 on the smoke of all chimneys together is one long veil over the town: flat strokes that
// lie along the wind, grow longer and paler, let the mountain through between them and are gone,
// one after the other, by 85
void steam_veil(Frame *f) {
  const float T = now.T;
  if (T < 79 || T > 85.2f)
    return;
  const V from = {-430, 0, -650}, to_ = {250, 0, -190}, way = norm(sub(to_, from)), Y = v3(0, 1, 0);
  const float whole = len(sub(to_, from));
  for (int i = 0; i < 90; i++) {
    float u = rnd(i, 1, 88), v = rnd(i, 2, 88) - .5f, luck = rnd(i, 3, 88);
    float up = smooth(0, 1.4f, T - 79 - 1.0f * luck - .7f * u) *
               smooth(0, 1.2f, 85.1f - 1.9f * rnd(i, 4, 88) * (.4f + .6f * u) - T);
    if (up <= .02f)
      continue;
    float half = (32 + 60 * luck) * (.7f + .11f * (T - 79)),
          thick = (1.7f + 3.4f * rnd(i, 5, 88)) * (.8f + .5f * u) * up;
    V m = add(mad(from, way, whole * u + 13 * (T - 82)),
        v3(0, 44 + 10 * u + 5 * sinf(5 * u + 1) + (18 + 16 * u) * v, 0));
    m = mad(m, beside(way), 60 * (rnd(i, 6, 88) - .5f));
    if (!seen(f, m, half + 10))
      continue;
    V a0 = m, a1 = m, n = norm(sub(f->cam.o, m)), l = v3(0, 0, 8);
    for (int k = 0; k <= 10; k++) {
      float t = -1 + .2f * k, w = thick * powf(fmaxf(1 - t * t, 0), .35f);
      V p = add(mad(m, way, half * t),
          mul(Y, 3.2f * sinf(2.2f * t + 6 * luck + .35f * T) + .05f * half * t));
      V q0 = mad(p, Y, -w), q1 = mad(p, Y, w);
      if (k) {
        Part part_ = part(STEAM_SMOKE, GRAIN_X, i);
        tri(f, a0, a1, q1, n, n, n, l, l, l, part_), tri(f, a0, q1, q0, n, n, n, l, l, l, part_);
      }
      a0 = q0, a1 = q1;
    }
  }
}

void fluid_burst(Frame *f, V place, V along, float born, float size, int kind) {
  // clouds of the same age and the same light share a slot
  static struct { float T, slope; int picture; } shows[SLOTS - BURSTS];
  float T = now.T, t = (T - born) * (kind == BURST_DUST ? 1.7f : 1.3f);
  int picture = floori(t * 24 + .5f), slot = -1;
  if (picture < 1 || t > FLUID_BURST_LASTS || !seen(f, add(place, v3(0, 12 * size, 0)), 125 * size))
    return;
  along = norm(v3(along.x, 0, along.z));
  // as in the middle of the picture, so it does not hang on which cloud comes first
  const float slope = slope_to_sun(f, add(f->cam.o, f->cam.F), along);
  for (int k = 0; k < COUNT(shows) && slot < 0; k++)
    if (shows[k].T == T && shows[k].picture == picture && shows[k].slope == slope)
      slot = k;
  for (int k = 0; k < COUNT(shows) && slot < 0; k++)
    if (shows[k].T != T)
      slot = k, shows[k].T = T, shows[k].picture = picture, shows[k].slope = slope;
  if (slot < 0)
    return;
  V near_ = beside(along); // the side of the sheet on which we are
  near_ = dot(near_, sub(f->cam.o, place)) < 0 ? mul(near_, -1) : near_;
  slot += BURSTS;
  make_ready(slot, FLUID_BURST, picture, slope, 0);
  // more sheets run before the first towards us, each turned a little and the other way round,
  // lower and thinner; a great fall of snow, and dust, runs far
  const int great = kind == BURST_DUST || size > 1.15f;
  for (int k = 0; k < (great ? 4 : 2); k++) {
    static const float ahead_[4] = {0, 26, 50, 72}, aside_[4] = {0, 10, -12, 5},
                       tall[4] = {1, .74f, .52f, .38f};
    float far = 1 - expf(-1.1f * t);
    Sheet s = {.slot = slot,
        .run = FLUID_BURST, .picture = picture, .last = FLUID_X,
        .thin = .65f * smooth(1.9f, FLUID_BURST_LASTS - .1f, t) + .07f * k * far, .ink = 2 + kind,
        .size = size * (great || !k ? 1 + .06f * k : .72f),
        .tall = great ? tall[k] * (kind == BURST_DUST ? .8f : 1) : 1, .T = T, .age = T - born};
    s.tall *= 1 - .3f * old_at(&s, 0); // the veil sinks
    s.o = great ? mad(mad(place, near_, ahead_[k] * size * far + k), along, aside_[k] * size)
          : k   ? mad(mad(place, near_, 5 * size + 16 * size * far), along, 14 * size)
                : place;
    s.o.y = great && k ? fminf(ground_at(s.o.x, s.o.z), place.y) - .4f : place.y;
    s.along = k ? norm(mad(mul(along, k & 1 ? -1.f : 1.f), near_, great ? .08f : .22f)) : along;
    s.step = fineness(f, s.o, fluid_sheet[FLUID_BURST].cell * s.size);
    s.step = s.step > 4 ? 4 : s.step;
    cut_out(f, &s);
    strokes(f, &s, kind == BURST_SNOW ? 170 : s.step == 1 ? 600 : 300, 4);
  }
}

void steam_from_train(Frame *f) {
  float T = now.T;
  int picture = floori((T - STEAM_TRAIN_COMES) * 24 + .5f);
  if (picture < 1 || picture >= fluid_sheet[FLUID_TRAIN].pictures)
    return;
  // thins out before its last picture
  Sheet s = {.slot = TRAIN,
      .run = FLUID_TRAIN, .picture = picture, .step = 1, .last = FLUID_X,
      .thin = .95f * smooth(fluid_sheet[FLUID_TRAIN].pictures - 20,
                         fluid_sheet[FLUID_TRAIN].pictures - 3, (T - STEAM_TRAIN_COMES) * 24),
      .ink = 1, .size = 1, .T = T};
  V middle = steam_train_left(T, 2, 6);
  make_ready(TRAIN, FLUID_TRAIN, picture, slope_to_sun(f, middle, v3(.97014f, 0, .24254f)), 0);
  cut_out(f, &s);
  strokes(f, &s, FLUID_STROKES, 6);
}

// ---- how it is painted --------------------------------------------------------------------------
// between the points, without corners
static float smooth_at(int light, int slot, float x, float y) {
  x = clamp(x, 1, FLUID_X - 3.01f), y = clamp(y, 1, FLUID_Y - 3.01f);
  int i = (int)x, j = (int)y;
  float a = x - i, b = y - j, p[4], q[4], sum = 0;
  p[0] = (1 - a) * (1 - a) * (1 - a) / 6, p[3] = a * a * a / 6,
  p[1] = (3 * a * a * a - 6 * a * a + 4) / 6, p[2] = 1 - p[0] - p[1] - p[3];
  q[0] = (1 - b) * (1 - b) * (1 - b) / 6, q[3] = b * b * b / 6,
  q[1] = (3 * b * b * b - 6 * b * b + 4) / 6, q[2] = 1 - q[0] - q[1] - q[3];
  for (int m = 0; m < 4; m++)
    for (int n = 0; n < 4; n++) {
      int k = (j + m - 1) * FLUID_X + i + n - 1;
      sum += p[n] * q[m] * (light ? LIGHT(smoke_light[slot][k]) : FULL(smoke_full[slot][k]));
    }
  return sum;
}
V steam_paint_smoke(const Frame *f, Spot *s) {
  static const V coal[2][4] = {
      {{1, .62f, .36f}, {.70f, .34f, .44f}, {.43f, .23f, .45f}, {.28f, .16f, .37f}},
      {{.60f, .38f, .56f}, {.41f, .27f, .52f}, {.29f, .20f, .44f}, {.20f, .14f, .35f}}};
  static const V steam[2][4] = {
      {{1, .88f, .66f}, {1, .67f, .50f}, {.82f, .45f, .52f}, {.55f, .31f, .53f}},
      {{.84f, .60f, .66f}, {.60f, .44f, .64f}, {.44f, .32f, .56f}, {.31f, .23f, .46f}}};
  // the veil and the threads: one colour to a stroke, between smoke and sky
  if (s->local.z > 7.5f) {
    int thread = s->local.z > 8.5f;
    // over dark roofs: lilac-grey, duller upwards in three steps
    int coal_age = thread && now.T > 65 && now.T < 90;
    float dark = smooth(.02f, .28f, now.night), r = rnd(s->id, 6, 88);
    V c = thread     ? mix(v3(.82f, .87f, .96f), v3(.46f, .33f, .54f), dark)
          : r < .45f ? v3(.36f, .25f, .50f)
          : r < .8f  ? v3(.44f, .30f, .54f)
                     : v3(.55f, .36f, .56f);
    s->glow = 1;
    // the plume over a great fire: warm at the flames, then white to blue, those behind bluer
    if (s->local.z > 11.5f) {
      float pale = clamp(
          .10f + .75f * s->local.x + .5f * (s->local.z - 12) + .25f * (rnd(s->id, 7, 88) - .5f), 0,
          .9f);
      V own = s->local.y < -.15f ? v3(.50f, .60f, .80f)
              : r < .45f         ? v3(.90f, .92f, .95f)
                                 : v3(.70f, .77f, .90f);
      own = mix(own, v3(1, .74f, .46f), .75f * smooth(.10f, .03f, s->local.x));
      // at the end it hangs before a dark hill, where sky blue would shine
      V sky = mix(sky_colour(norm(sub(s->p, f->cam.o))), own, .8f * smooth(12, 12.3f, s->local.z));
      return mix(mix(own, v3(.46f, .33f, .54f), dark), sky, pale);
    }
    if (s->local.z > 9.5f) { // a jet of steam: white towards the sun, which stands at the left
      float shade = s->local.y + .8f * s->local.x + .25f * sinf(17 * s->local.x) + .15f * s->jn;
      int k = shade < .45f ? 0 : shade < 1.0f ? 1 : 2;
      return mix(mix(steam[0][k], steam[1][k], smooth(.05f, .55f, now.night)),
          sky_colour(norm(sub(s->p, f->cam.o))), clamp((s->local.z - 10) / .9f, 0, 1));
    }
    if (coal_age)
      return mix(mix(v3(.56f, .43f, .56f), v3(.36f, .27f, .47f),
                     .5f * floorf(clamp(s->local.x + .04f * s->jn, 0, .99f) * 3)),
          v3(.40f, .32f, .54f), .6f * dark);
    return mix(c, sky_colour(norm(sub(s->p, f->cam.o))),
        thread ? .45f : .35f + .4f * smooth(81.5f, 84.5f, now.T));
  }
  int slot = s->id & 31, own = s->id >> 5, kind = (int)(s->local.z + .02f) & 3, white = kind == 1;
  // with age its light and shade come together
  float old = clamp((s->local.z - (int)(s->local.z + .02f)) / .45f, 0, 1),
        even = fminf(1, 1.5f * old);
  float q = smooth_at(1, slot, s->local.x, s->local.y) + .10f * s->jn,
        full = smooth_at(0, slot, s->local.x, s->local.y);
  if (own)
    q += .42f * (rnd(own, 3, 78) - .45f);
  if (kind == 2)
    q = own ? .75f : .18f + .92f * q; // snow is bright right through
  if (even > 0)
    q = lerp(q, .8f, even);
  int step = q > .98f ? 0 : q > .68f ? 1 : q > .34f ? 2 : 3;
  // a heavy cloud: powder snow in the light the ice has, or the dust of a dead city
  if (kind >= 2) {
    V c = kind == 2   ? ice_snow_light(f, step == 0   ? 1
                                          : step == 1 ? .7f
                                          : step == 2 ? .5f
                                                      : .2f)
          : step == 0 ? v3(.40f, .49f, .69f)
          : step == 1 ? v3(.33f, .42f, .62f)
          : step == 2 ? v3(.15f, .20f, .39f)
                      : v3(.09f, .12f, .28f);
    s->glow = 1;
    return mix(c,
        kind == 2 ? mul(ice_snow_light(f, .45f), 1.04f) : sky_colour(norm(sub(s->p, f->cam.o))),
        (kind == 2 ? .6f : .30f) * old);
  }
  float night = smooth(.05f, .55f, now.night);
  V c =
      white ? mix(steam[0][step], steam[1][step], night) : mix(coal[0][step], coal[1][step], night);
  // thin smoke lets the sky through, in two steps
  float veil = own ? 0 : smooth(.62f, .34f, full + .06f * s->jn);
  float firm = white ? 0 : before_sun(now.T);
  if (veil > .3f)
    c = mix(
        c, sky_colour(norm(sub(s->p, f->cam.o))), (veil > .75f ? .5f : .25f) * (1 - .7f * firm));
  if (old > 0) { // paler in four steps, a single stroke by its own luck
    V flat =
        white ? mix(mix(steam[0][1], steam[0][2], .5f), mix(steam[1][1], steam[1][2], .5f), night)
              : mix(mix(mix(coal[0][1], coal[0][2], .6f), mix(coal[0][2], coal[0][3], .25f), firm),
                    mix(coal[1][1], coal[1][2], .6f), night);
    float pale =
        .25f *
        floorf(clamp(old + (own ? .35f * (rnd(own, 5, 78) - .5f) : .06f * s->jn), 0, .999f) * 5);
    // coal less, for before a mountain the sky would look like a hole
    c = mix(mix(c, flat, even), sky_colour(norm(sub(s->p, f->cam.o))),
        (white ? .66f : lerp(.40f, .15f, firm)) * pale);
    float far = white ? 0 : thins_out(old);
    if (far > 0) { // the last of it goes towards the evening sky in two steps
      far += .7f * (noise(s->local.x / 22, s->local.y / 6, 870) - .5f) + .5f * (.45f - full) +
             .04f * s->jn;
      c = far > .85f   ? mix(v3(.90f, .42f, .36f), sky_colour(norm(sub(s->p, f->cam.o))), .35f)
          : far > .40f ? v3(.66f, .30f, .42f)
                       : c;
    }
  }
  s->glow = 1;
  return c;
}
