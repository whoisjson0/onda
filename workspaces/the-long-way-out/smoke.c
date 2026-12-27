// smoke.c: how smoke is drawn; gas.c moves it. It is cut out along its edges and painted in hard
// tones: the two sheets of the launch, and puffs from the stock, of which trail.c builds all that
// the rocket leaves behind or passes.
#include "story.h"
#include "gas.h"
#include <string.h>

// ---- how it is painted ----------------------------------------------------------
static const V cream = {1, .94f, .82f}, rose = {1, .68f, .61f}, coral = {.90f, .50f, .66f},
               white_hot = {1, .97f, .80f}, gold = {1, .82f, .38f}, orange = {1, .56f, .30f};
static const V shade[3] = {{.61f, .44f, .86f}, {.47f, .32f, .79f}, {.36f, .24f, .68f}};

#define STROKE_BITS 12 // of a part's id: the number of the stroke, above it the sheet
_Static_assert(STREAKS <= 1 << STROKE_BITS, "a stroke's number needs more bits");

typedef struct { float light, fire, fold; } Lit; // a Shine

static Lit shine_at(int s, float x, float y) { // smooth between the points of the grid
  x = clamp(x, 1, grid.cols - 3.01f); // it needs a point beyond each
  y = clamp(y, 1, grid.rows - 3.01f);
  int i = (int)x, j = (int)y;
  float a = x - i, b = y - j, u[4], v[4];
  u[0] = (1 - a) * (1 - a) * (1 - a) / 6, u[3] = a * a * a / 6;
  u[1] = (3 * a * a * a - 6 * a * a + 4) / 6, u[2] = 1 - u[0] - u[1] - u[3];
  v[0] = (1 - b) * (1 - b) * (1 - b) / 6, v[3] = b * b * b / 6;
  v[1] = (3 * b * b * b - 6 * b * b + 4) / 6, v[2] = 1 - v[0] - v[1] - v[3];
  Lit sum = {0, 0, 0};
  for (int m = 0; m < 4; m++)
    for (int n = 0; n < 4; n++) {
      Shine q = shine[s][(j + m - 1) * grid.cols + i + n - 1];
      float k = u[n] * v[m] / SHINES;
      sum.light += q.light * k, sum.fire += q.fire * k, sum.fold += q.fold * k;
    }
  return sum;
}

static V tone(Lit q) { // a fold is a step, so that light stands hard against shade
  float step = q.fold > .10f ? 1 : q.fold < -.10f ? -1 : 0;
  float light = q.light + .26f * step, fire = q.fire * (1 + .6f * step);
  if (fire > .95f)
    return white_hot;
  if (fire > .55f)
    return gold;
  if (fire > .32f)
    return orange;
  if (light > .80f)
    return cream;
  if (light > .55f)
    return rose;
  if (light > .42f)
    return coral;
  return shade[light > .25f ? 0 : light > .02f ? 1 : 2];
}

// local: its place on the sheet, in points of the grid; z: above 0 the flames shine into it, below
// it lies in the shade
V smoke_paint(const Frame *f, Spot *s) {
  s->glow = 1;
  Lit q = shine_at(s->id, s->local.x, s->local.y);
  q.fire += fmaxf(0, s->local.z), q.light += fminf(0, s->local.z);
  return even(f, s, tone(q));
}

// local: the same for the stroke's middle line, so that its tones end squarely; 0..1 across it
V stroke_paint(const Frame *f, Spot *s) {
  s->glow = 1;
  Lit q = shine_at(s->id >> STROKE_BITS, s->local.x, s->local.y);
  float luck = rnd(s->id, 1, 730) - .5f, ink = .97f + .07f * rnd(s->id, 2, 730);
  float own = lerp(.36f, .16f, smooth(.12f, .5f, grid.cell)); // more, the nearer we are
  q.light += own * luck, q.fire += own * luck, q.fold += .09f * luck;
  if (s->local.z < .14f)
    ink *= .95f;
  return even(f, s, mul(tone(q), ink));
}

V streak_paint(const Frame *f, Spot *s) { // local: its colour
  s->glow = 1;
  return even(f, s, s->local);
}

// ---- the sheets -----------------------------------------------------------------
#define THIN .30f // less smoke than this is not seen

static float full[SHEETS][GAS_Y][GAS_X]; // the smoke, smoothed as painting sees it

static void smoothed(int s) {
  static float row[GAS_Y][GAS_X];
  int cols = grid.cols, rows = grid.rows;
  for (int j = 0; j < rows; j++)
    for (int i = 1; i < cols - 1; i++) {
      const float *a = &sheet[s].smoke[j][i];
      row[j][i] = (a[-1] + 4 * a[0] + a[1]) / 6;
    }
  for (int j = 1; j < rows - 1; j++)
    for (int i = 1; i < cols - 1; i++)
      full[s][j][i] = (row[j - 1][i] + 4 * row[j][i] + row[j + 1][i]) / 6;
}

// The upper edge of the smoke, for its mirror in the water: metres over the sea, one value for
// every .75 m from 192 m north of the pad to 192 m south of it.
enum { TOPS = 512 };
#define TOP_APART .75f
static float top[TOPS];

static void look_for_top(void) {
  memset(top, 0, sizeof top);
  for (int s = 0; s < SHEETS; s++)
    for (int n = 0; n < TOPS; n++) {
      int i = ((n - TOPS / 2 + .5f) * TOP_APART - grid.left) / grid.cell, j = grid.rows - 2;
      if (i < 1 || i > grid.cols - 2)
        continue;
      while (j > 0 && full[s][j][i] <= THIN)
        j--;
      if (j > 0)
        top[n] = fmaxf(top[n], grid.low + (j - 1) * grid.cell);
    }
}

static float shown = -1; // the moment that the sheets show, or IN_STOCK
#define IN_STOCK 0.f

static void show(float moment) {
  if (shown == moment)
    return;
  shown = moment;
  if (moment == IN_STOCK)
    gas_stock();
  else
    gas_to(moment);
  for (int s = 0; s < SHEETS; s++)
    smoothed(s);
}

// Whoever asks first moves the smoke on to fly.T: the water does, before the smoke is drawn.
static int flows(void) { // is there any?
  if (fly.T <= T_FIRE || fly.T > T_GAS_ENDS)
    return 0;
  if (shown != fly.T)
    show(fly.T), look_for_top();
  return 1;
}

float smoke_top(float south) {
  int n = floori(south / TOP_APART) + TOPS / 2;
  return !flows() || n < 0 || n >= TOPS ? 0 : top[n];
}

// ---- cut out --------------------------------------------------------------------
static struct { V right, away; } facing; // the launch's sheets, level directions of the world

// One sheet stands before the rocket, one behind it, close to it in the middle and farther off on
// both sides. i, j count points; the answer is from the craft.
static V on_sheet(int s, float i, float j, float nearer) {
  float x = grid.left + i * grid.cell, y = grid.low + (j - 1) * grid.cell;
  float off = (s ? 1 : -1) * (5 + 12 * smooth(10, 50, fabsf(x))) - nearer;
  return on_map(add(add(mul(facing.right, x), mul(facing.away, off)), v3(0, y, 0)));
}

typedef struct { // what is cut out
  int s, i0, j0, i1, j1; // of which sheet, from which point to which
  int step;              // it looks at every so many points
  float thin;            // less smoke than this is not seen
  float shine;           // for painting, local.z
  int flat;              // 1: a flat piece with its own directions; else a sheet
  float ci, cj;          // of a flat one: the point that lies at `middle`
  V middle, x, y, face;  // x, y: from one point to the next
} Cut;

static void facet(Frame *f, const Cut *c, const float (*p)[2], int n) { // a piece with n corners
  V at[6], local[6];
  Part part = {.mat = LAUNCH_SMOKE, .id = c->s};
  for (int k = 0; k < n; k++) {
    float i = p[k][0], j = p[k][1];
    at[k] = mad(mad(c->middle, c->x, i - c->ci), c->y, j - c->cj);
    if (!c->flat)
      at[k] = on_sheet(c->s, i, j, 0);
    local[k] = v3(i, j, c->shine);
  }
  V face = c->face;
  for (int k = 2; k < n; k++)
    tri(f, at[0], at[k - 1], at[k], face, face, face, local[0], local[k - 1], local[k], part);
}

static void cut_out(Frame *f, const Cut *c) {
  const int step = c->step;
  const float thin = c->thin;
  for (int j = c->j0; j < c->j1; j += step) {
    const float *low = full[c->s][j], *high = full[c->s][j + step];
    for (int i = c->i0; i < c->i1; i += step) {
      float v[4] = {low[i], low[i + step], high[i + step], high[i]};
      int in = (v[0] > thin) + (v[1] > thin) + (v[2] > thin) + (v[3] > thin);
      if (!in)
        continue;
      if (in == 4) { // as many full squares as lie side by side
        int end = i + step, most = i + 24 * step < c->i1 ? i + 24 * step : c->i1;
        while (end < most && low[end + step] > thin && high[end + step] > thin)
          end += step;
        // the rows overlap a little, so that nothing shows between them
        float a = i - .02f * step, b = end + .02f * step, y0 = j - .1f * step, y1 = j + 1.1f * step;
        facet(f, c, (const float[][2]){{a, y0}, {b, y0}, {b, y1}, {a, y1}}, 4);
        i = end - step;
        continue;
      }
      static const float corner[4][2] = {{0, 0}, {1, 0}, {1, 1}, {0, 1}};
      float p[6][2];
      int n = 0;
      for (int k = 0; k < 4; k++) { // round the square: corners inside, and where the edge crosses
        int m = (k + 1) & 3;
        if (v[k] > thin)
          p[n][0] = i + corner[k][0] * step, p[n++][1] = j + corner[k][1] * step;
        if ((v[k] > thin) != (v[m] > thin)) {
          float u = (thin - v[k]) / (v[m] - v[k]);
          p[n][0] = i + lerp(corner[k][0], corner[m][0], u) * step;
          p[n++][1] = j + lerp(corner[k][1], corner[m][1], u) * step;
        }
      }
      facet(f, c, (const float(*)[2])p, n);
    }
  }
}

static void stroke(Frame *f, int s, int n) {
  const Strand *a = &sheet[s].streak[n];
  float px[LINE], py[LINE], x[LINE], y[LINE], length = 0;
  for (int k = 0; k < LINE; k++) {
    px[k] = (a->x[k] - grid.left) / grid.cell, py[k] = (a->y[k] - grid.low) / grid.cell + 1;
    length += k ? hypotf(px[k] - px[k - 1], py[k] - py[k - 1]) : 0;
    if (px[k] < 3 || py[k] < 2 || px[k] > grid.cols - 4 || py[k] > grid.rows - 4)
      return;
  }
  // it is drawn from one end to the other, and goes the same way
  float from = smooth(0, .35f, a->ending) * (LINE - 1), to = smooth(0, .3f, a->age) * (LINE - 1);
  if (to - from < .5f)
    return;
  for (int k = 0; k < LINE; k++) {
    float at = lerp(from, to, (float)k / (LINE - 1));
    int i = at < LINE - 2 ? at : LINE - 2;
    x[k] = lerp(px[i], px[i + 1], at - i), y[k] = lerp(py[i], py[i + 1], at - i);
  }
  // it holds the same smoke all the time: the longer, the thinner. In points of the grid
  float thin = sqrtf(a->born / (length * grid.cell + .1f));
  float wide = (.7f + .8f * rnd(a->seed, 3, 731)) * thin;
  Part part = {.mat = SMOKE_STROKE, .id = n | s << STROKE_BITS};
  V last[2] = {{0}}, l0[2] = {{0}}, face = mul(facing.away, -1);
  for (int k = 0; k < LINE; k++) {
    int b = k ? k - 1 : 0, c = k < LINE - 1 ? k + 1 : k;
    float dx = x[c] - x[b], dy = y[c] - y[b], d = hypotf(dx, dy) + 1e-4f, u = (float)k / (LINE - 1);
    int i = x[k], j = y[k];
    float gx = full[s][j][i + 1] - full[s][j][i - 1], gy = full[s][j + 1][i] - full[s][j - 1][i];
    float across = fabsf(dx * gx + dy * gy) / (d * (hypotf(gx, gy) + .02f)); // the edge, not along
    float w = wide * powf(4 * u * (1 - u), .45f) *
              smooth(THIN - .06f, THIN + .20f, full[s][j][i] - .35f * smooth(.3f, .7f, across));
    float ox = -dy / d * w, oy = dx / d * w, off = .25f + .5f * rnd(n, 4, 731);
    V now[2] = {on_sheet(s, x[k] - ox, y[k] - oy, off), on_sheet(s, x[k] + ox, y[k] + oy, off)};
    V l[2] = {v3(x[k], y[k], 0), v3(x[k], y[k], 1)};
    if (k) {
      tri(f, last[0], last[1], now[1], face, face, face, l0[0], l0[1], l[1], part);
      tri(f, last[0], now[1], now[0], face, face, face, l0[0], l[1], l[0], part);
    }
    last[0] = now[0], last[1] = now[1], l0[0] = l[0], l0[1] = l[1];
  }
}

static void flowing(Frame *f) {
  static const V south = {.985f, 0, -.174f}, east = {.174f, 0, .985f}; // as rocket and pad stand
  float c = cosf(seen_from(fly.T)), d = sinf(seen_from(fly.T));
  facing.right = add(mul(south, c), mul(east, d)), facing.away = add(mul(east, c), mul(south, -d));
  for (int s = 0; s < SHEETS; s++) {
    cut_out(f, &(Cut){.s = s, .i0 = 1, .j0 = 1, .i1 = grid.cols - 2, .j1 = grid.rows - 2, .step = 1,
                      .thin = THIN, .face = mul(facing.away, -1)});
    for (int n = 0; n < STREAKS; n++)
      if (sheet[s].streak[n].seed)
        stroke(f, s, n);
  }
}

// ---- pieces for trail.c ---------------------------------------------------------
#define COARSE .8f // pixels of 720 lines: where its points stand closer, only large folds show
void smoke_puff(Frame *f, const Puff *p) {
  V ray = sub(p->at, f->cam.o), to_us = norm(mul(ray, -1));
  if (dot(ray, f->cam.F) < .2f * p->r || !seen(f, p->at, 1.8f * p->r))
    return;
  show(IN_STOCK);
  float apart = p->r / PUFF_RADIUS * grid.cell; // two points, metres; and in pixels of 720 lines
  float size = apart * f->cam.f / len(ray) * 360 / f->cam.cy;
  if (size * PUFF < 2)
    return;
  // its bright side turns to the sun; every other one is seen in a mirror
  V light = norm(mad(mad(fly.sun, to_us, -dot(fly.sun, to_us)), f->cam.U, .05f));
  V aside = mul(cross(to_us, light), p->seed & 1 ? 1 : -1);
  int one = (p->seed >> 1) % (p->kind == SMOKE_HEAP ? SMOKE_ROLL * PUFFS_WIDE : PUFFS_WIDE);
  int step = size > 1.6f ? 1 : size > .8f ? 2 : size > .4f ? 4 : 8, wide = PUFF - step;
  int i = one % PUFFS_WIDE * PUFF, j = (p->kind + one / PUFFS_WIDE) * PUFF + 1; // its first point
  int i0 = i + step / 2, j0 = j + step / 2;
  cut_out(f, &(Cut){.s = size < COARSE, .i0 = i0, .j0 = j0, .i1 = i0 + wide, .j1 = j0 + wide,
                    .step = step, .thin = THIN + p->less, .shine = p->shine, .flat = 1,
                    .ci = i + PUFF / 2, .cj = j + PUFF / 2, .middle = p->at, .face = to_us,
                    .x = mul(add(mul(light, -SUN_LEFT), mul(aside, SUN_ABOVE)), apart),
                    .y = mul(add(mul(light, SUN_ABOVE), mul(aside, SUN_LEFT)), apart)});
}

// It turns its broad side to us, and ends where it gets thinner than a pixel, else it would fall
// apart into dots.
void smoke_ribbon(Frame *f, const V *p, const float *wide, int n, V colour, int seed) {
  Part part = {.mat = SMOKE_WISP, .id = seed & 1023};
  V last[2] = {{0}};
  int drawn = 0;
  for (int k = 0; k < n; k++) {
    V along = sub(p[k + 1 < n ? k + 1 : k], p[k ? k - 1 : 0]), ray = sub(p[k], f->cam.o);
    V side = mul(norm(cross(along, ray)), wide[k]), now[2] = {sub(p[k], side), add(p[k], side)};
    V face = norm(mul(ray, -1));
    int seen = wide[k] * f->cam.f > .55f * dot(ray, f->cam.F);
    if (seen && drawn) {
      tri(f, last[0], last[1], now[1], face, face, face, colour, colour, colour, part);
      tri(f, last[0], now[1], now[0], face, face, face, colour, colour, colour, part);
    }
    last[0] = now[0], last[1] = now[1], drawn = seen;
  }
}

void smoke_scene(Frame *f) {
  if (flows())
    flowing(f);
  trail_scene(f);
}
