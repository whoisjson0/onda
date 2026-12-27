// herd.c: a bull, three cows, a young one and a calf stand in the lee behind the stone, walk off to
// the left, take fright at the falling tower and run out of the picture while time begins to race.
// All lengths of an animal are in heights of its own shoulder: x forwards, y up, z to its left.
#include "herd.h"
#include "ice.h"

// the film's first picture, which is also its last, is without them; the stone hides them still
#define APPEARS .02f
#define GONE 10.f    // they have run out of the picture
#define RACES 7.2f   // from here on time runs faster, gently

typedef struct {
  float high, x, z; // height of the shoulder, where it stands behind the stone, all facing west
  float starts, walks, startled, runs, fast, turns; // T, m/s, T, T, m/s, radians to the left
  float phase, tusks; // tusks: their size, 0 none
} Beast;
enum { BEASTS = 6 };
static const Beast herd[BEASTS] = {
    {3.50f, -1.20f, -404.6f, -.10f, 1.22f, .00f, 5.90f, 9.3f, 1.33f, .10f, 1.15f}, // the bull
    {2.85f, 2.2f, -407.0f, .35f, 1.45f, .12f, 6.02f, 8.9f, 1.35f, .55f, .74f},
    {2.85f, 3.9f, -404.2f, .85f, 1.30f, .24f, 6.16f, 9.2f, 1.37f, .30f, .70f},  // the mother
    {1.45f, 3.2f, -408.2f, 1.10f, 1.32f, .30f, 5.96f, 9.6f, 1.29f, .80f, 0},   // her calf
    {2.65f, 2.6f, -400.6f, .40f, 1.42f, .18f, 5.98f, 9.4f, 1.40f, .05f, .66f},
    {2.15f, 5.4f, -401.0f, 1.50f, 1.25f, .36f, 6.10f, 9.6f, 1.36f, .65f, .42f},
};

// ---- where they are ----------------------------------------------------------------------------
static float years(float T) { return expf(.45f * clamp(T - RACES, 0, 3)); }

// Never more than a third of its length from one picture to the next, else the eye loses it
static float speed(const Beast *b, float T) {
  float stops = ICE_CRACKS + .06f + b->startled;
  return b->walks * smooth(b->starts, b->starts + .8f, T) * (1 - smooth(stops, stops + .40f, T)) +
         fminf(b->fast * smooth(b->runs, b->runs + 1.0f, T) * years(T), 9.2f * b->high);
}

static float way_until(const Beast *b, float T) { // metres walked
  const float step = 1 / 48.f;
  float s = 0, t = 0;
  if (T <= b->starts)
    return 0;
  for (t = b->starts; t + step < T; t += step)
    s += speed(b, t + step / 2) * step;
  return s + speed(b, (t + T) / 2) * (T - t);
}

// The way: straight to the west until it stops, then a bend to the left, then straight on
#define BEND 5.5f
static V on_way(const Beast *b, float walked, float s, V *ahead_) {
  float r = s - walked, a = clamp(r / BEND, 0, b->turns), rest = fmaxf(0, r - BEND * b->turns);
  V p = v3(b->x - fminf(s, walked) - BEND * sinf(a) - rest * cosf(a), 0,
           b->z - BEND * (1 - cosf(a)) - rest * sinf(a));
  *ahead_ = v3(-cosf(a), 0, -sinf(a));
  return p;
}

static V to_left(V way) { return v3(-way.z, 0, way.x); } // way is level

// ---- one animal, ready to be drawn --------------------------------------------------------------
typedef struct {
  const Beast *b;
  int id;
  V o, x, y, z;                    // the place under its middle; its own directions
  float h, s, walked, v, stride;   // stride: counted in whole ones since the start
  // 0..1, 0..1, how far the trunk is up, radians to the left, radians up
  float run, alarm, trunk, look, nod;
} Animal;

static V place(const Animal *a, float x, float y, float z) {
  return add(a->o, add(mul(a->x, x * a->h), add(mul(a->y, y * a->h), mul(a->z, z * a->h))));
}

static V in_head(const Animal *a, float x, float y, float z) { // turned about the neck
  const float px = .40f, py = .82f;
  float dx = x - px, dy = y - py, cn = cosf(a->nod), sn = sinf(a->nod);
  float fx = dx * cn - dy * sn, fy = dx * sn + dy * cn, cl = cosf(a->look), sl = sinf(a->look);
  return v3(px + fx * cl - z * sl, py + fy, fx * sl + z * cl);
}
static V head_place(const Animal *a, V q) {
  V p = in_head(a, q.x, q.y, q.z);
  return place(a, p.x, p.y, p.z);
}

// ---- surfaces: each triangle also lays its shadow on the snow -----------------------------------
// It falls as the stone's does, away from the bright sky in the east
#define SHADOW_X (-1.75f)
#define SHADOW_Z (-.30f)
static V shaded(V p) {
  float up = fmaxf(0, p.y - ice_snow_at(p.x, p.z));
  up *= .15f + .85f * smooth(1.4f, 3.4f, now.T); // it must not betray them beside the stone
  V q = v3(p.x + SHADOW_X * up, 0, p.z + SHADOW_Z * up);
  q.y = ice_snow_at(q.x, q.z) + .035f;
  return q;
}

static void lay_shadow(Frame *f, V a, V b, V c) {
  const V up = v3(0, 1, 0);
  a = shaded(a), b = shaded(b), c = shaded(c);
  tri(f, a, b, c, up, up, up, a, b, c, (Part){HERD_SHADE, 0, 0, 0});
}

enum { AROUND = 14, LONGEST = 14 };
typedef struct { V p[LONGEST][AROUND + 1], l[LONGEST][AROUND + 1], mid[LONGEST]; int n; } Skin;

static void put_skin(Frame *f, const Skin *k, Part part, int shadow) {
  static V n[LONGEST][AROUND + 1];
  for (int j = 0; j < k->n; j++)
    for (int i = 0; i <= AROUND; i++) {
      int up = j < k->n - 1 ? j + 1 : j, down = j ? j - 1 : j;
      V c = cross(sub(k->p[up][i], k->p[down][i]),
          sub(k->p[j][(i + 1) % AROUND], k->p[j][(i + AROUND - 1) % AROUND]));
      V out = sub(k->p[j][i], k->mid[j]);
      n[j][i] = dot(c, c) < 1e-12f ? norm(add(out, v3(0, 1e-4f, 0)))
                                   : norm(dot(c, out) < 0 ? mul(c, -1) : c);
    }
  for (int j = 0; j + 1 < k->n; j++)
    for (int i = 0; i < AROUND; i++) {
      V a = k->p[j][i], b = k->p[j][i + 1], c = k->p[j + 1][i + 1], d = k->p[j + 1][i];
      tri(f, a, b, c, n[j][i], n[j][i + 1], n[j + 1][i + 1], k->l[j][i], k->l[j][i + 1],
          k->l[j + 1][i + 1], part);
      tri(f, a, c, d, n[j][i], n[j + 1][i + 1], n[j + 1][i], k->l[j][i], k->l[j + 1][i + 1],
          k->l[j + 1][i], part);
      if (shadow && !(i & 1)) { // half as fine
        V b2 = k->p[j][i + 2], c2 = k->p[j + 1][i + 2];
        lay_shadow(f, a, b2, c2);
        lay_shadow(f, a, c2, d);
      }
    }
}

// a limb through given points of the world, r thick (metres), with the place on the animal
static void limb(
    Frame *f, const V *p, const V *local, const float *r, int n, V side, Part part, int shadow) {
  static Skin k;
  k.n = n;
  for (int j = 0; j < n; j++) {
    V d = norm(sub(p[j < n - 1 ? j + 1 : j], p[j ? j - 1 : j])), u = norm(cross(side, d)),
      w = cross(d, u);
    k.mid[j] = p[j];
    for (int i = 0; i <= AROUND; i++) {
      float a = i * 6.2831853f / AROUND;
      k.p[j][i] = add(p[j], mul(add(mul(u, cosf(a)), mul(w, sinf(a))), r[j]));
      k.l[j][i] = add(local[j], v3(0, .1f * cosf(a), .1f * sinf(a)));
    }
  }
  put_skin(f, &k, part, shadow);
}

// a lock of hair: pointed, from two roots to a tip; it hangs and lags behind
static void lock_(Frame *f, const Animal *a, V root, V down, float wide, V n, float y0, float y1,
    int id, int shadow) {
  V e = mul(a->x, wide * a->h * .5f),
    mid = add(add(root, mul(down, .55f)), mul(a->x, -.01f * a->h)), tip = add(root, down);
  V l0 = v3(id * .37f, y0, .5f), lm = v3(id * .37f, lerp(y0, y1, .55f), .5f),
    l1 = v3(id * .37f, y1, .5f);
  const Part p = {HERD_HIDE, GRAIN_Y, 48 + (id & 15), 0};
  V A = sub(root, e), B = add(root, e), C = add(mid, mul(e, .85f)), D = sub(mid, mul(e, .85f));
  tri(f, A, B, C, n, n, n, l0, l0, lm, p);
  tri(f, A, C, D, n, n, n, l0, lm, lm, p);
  tri(f, D, C, tip, n, n, n, lm, lm, l1, p);
  if (shadow)
    lay_shadow(f, A, B, tip);
}

// ---- the body -----------------------------------------------------------------------------------
// x, top, bottom, half the width: hips, sloping back, hump, chest
enum { RINGS = 12 };
static const float barrel[RINGS][4] = {{-.665f, .62f, .56f, .02f}, {-.64f, .72f, .47f, .11f},
    {-.56f, .785f, .40f, .175f}, {-.44f, .83f, .36f, .215f}, {-.28f, .865f, .345f, .24f},
    {-.10f, .895f, .34f, .25f}, {.06f, .935f, .345f, .245f}, {.18f, .985f, .36f, .23f},
    {.28f, 1.01f, .38f, .215f}, {.38f, .985f, .42f, .19f}, {.47f, .93f, .50f, .155f},
    {.54f, .86f, .60f, .09f}};

// at_: 0..RINGS-1; turn: 0 the back, pi the belly
static V barrel_at(const Animal *a, float at_, float turn, V *local) {
  int j = (int)clamp(at_, 0, RINGS - 1.001f);
  float u = at_ - j, q[4];
  for (int c = 0; c < 4; c++)
    q[c] = lerp(barrel[j][c], barrel[j + 1][c], u);
  float mid = lerp(q[2], q[1], .46f), y = cosf(turn), z = sinf(turn);
  float wide = q[3] * (1 + .10f * (y < 0 ? -y : 0)) * z,
        high = y > 0 ? y * (q[1] - mid) : y * (mid - q[2]);
  *local = v3(q[0], mid + high, wide);
  return place(a, q[0], mid + high, wide);
}

static float swings(const Animal *a, float late) {
  return sinf(6.2831853f * (2 * a->stride - late));
}

static void body(Frame *f, const Animal *a) {
  static Skin k;
  k.n = RINGS;
  for (int j = 0; j < RINGS; j++) {
    V m = v3(0, 0, 0);
    for (int i = 0; i <= AROUND; i++) {
      k.p[j][i] = barrel_at(a, j, (i % AROUND) * 6.2831853f / AROUND, &k.l[j][i]);
      if (i < AROUND)
        m = mad(m, k.p[j][i], 1.f / AROUND);
    }
    k.mid[j] = m;
  }
  put_skin(f, &k, (Part){HERD_HIDE, GRAIN_Y, a->id, 0}, 1);
  // the skirt: ragged locks from flank and belly almost to the knee, in three rows
  float shorter = a->b->high < 2 ? .6f : 1, back = -.02f - .035f * a->run;
  for (int e = -1; e <= 1; e += 2)
    for (int row = 0; row < 3; row++)
      for (int i = 0; i < 30; i++) {
        int id = i + 40 * row + (e > 0) * 160;
        float at_ = 1.3f + 8.6f * (i + .8f * rnd(id, a->id, 960)) / 30,
              turn = (row == 0      ? 2.45f
                         : row == 1 ? 1.95f
                                    : 1.45f) +
                     .2f * rnd(id, a->id, 961);
        V l, root = barrel_at(a, at_, e * turn, &l),
             out = norm(add(mul(a->z, e * 1.f), mul(a->y, row == 2   ? .35f
                                                          : row == 1 ? .1f
                                                                     : -.1f)));
        float end = (row == 0      ? .175f
                        : row == 1 ? .25f
                                   : .38f) +
                    .10f * rnd(id, a->id, 962) + .05f * fabsf(at_ - 6) / 5,
              long_ = fmaxf(.06f, l.y - end) * shorter;
        float sway = (.022f + .03f * a->run) * swings(a, .12f + .02f * i) * clamp(a->v, 0, 1);
        V down =
            mul(add(mul(a->y, -long_), add(mul(a->x, back + sway + .03f * (rnd(id, 3, 963) - .5f)),
                                           mul(a->z, e * (.025f + .6f * sway)))),
                a->h);
        lock_(f, a, mad(root, out, .006f * a->h), down, .075f, out, l.y, l.y - long_, id,
            row == 0 && !(i % 3));
      }
  // the mane on the hump and along the back stands up a little and lies backwards
  for (int i = 0; i < 26; i++) {
    float at_ = 2.2f + 7.8f * (i + rnd(i, a->id, 964)) / 26,
          turn = .9f * (rnd(i, a->id, 965) - .5f);
    V l, root = barrel_at(a, at_, turn, &l), n = norm(add(a->y, mul(a->z, turn)));
    lock_(f, a, mad(root, n, -.01f * a->h),
        mul(add(mul(a->x, -.10f), mul(a->y, .022f + .02f * (at_ > 6.5f))), a->h), .06f, n, l.y, l.y,
        330 + i, 0);
  }
}

// ---- legs ---------------------------------------------------------------------------------------
#define WALK_STRIDE(b) (.70f * (b)->high) // metres
#define RUN_STRIDE(b) (2.05f * (b)->high)
// left hind, left fore, right hind, right fore: one after the other
static const float LEG_X[4] = {-.42f, .27f, -.42f, .27f}, LEG_Z[4] = {.125f, .125f, -.125f, -.125f},
                   LEG_LATE[4] = {0, .25f, .5f, .75f};

static float strides(const Beast *b, float walked, float s) {
  return b->phase +
         (s < walked ? s / WALK_STRIDE(b) : walked / WALK_STRIDE(b) + (s - walked) / RUN_STRIDE(b));
}
static float way_of(const Beast *b, float walked, float n) { // the inverse
  float w = (n - b->phase) * WALK_STRIDE(b);
  return w < walked ? w : walked + (n - b->phase - walked / WALK_STRIDE(b)) * RUN_STRIDE(b);
}

// Where foot g stands after its n-th step, for as long as it stands. *rests: share of the stride
static V foothold(const Animal *a, int g, float n, float *rests) {
  const Beast *b = a->b;
  float s = way_of(b, a->walked, n + LEG_LATE[g]);
  int runs = s > a->walked;
  *rests = runs ? .29f : .68f;
  V way, p = on_way(b, a->walked,
             s + .5f * *rests * (runs ? RUN_STRIDE(b) : WALK_STRIDE(b)) + LEG_X[g] * b->high, &way);
  p = mad(p, to_left(way), LEG_Z[g] * b->high * (runs ? .8f : 1));
  p.y = ice_snow_at(p.x, p.z);
  return p;
}

static void leg(Frame *f, const Animal *a, int g) {
  float h = a->h, n = a->stride - LEG_LATE[g], whole = floorf(n), u = n - whole, rests, r2;
  V foot = foothold(a, g, whole, &rests);
  float bent = 0;
  if (u > rests) {
    float w = (u - rests) / (1 - rests), moving = clamp(a->v / .7f, 0, 1);
    foot = mix(foot, foothold(a, g, whole + 1, &r2), smooth(0, 1, w));
    foot.y = ice_snow_at(foot.x, foot.z);
    bent = sinf(3.14159f * w) * moving;
    foot.y += (.085f + .13f * a->run) * h * bent;
  }
  int fore = g & 1;
  V hip = place(a, LEG_X[g], fore ? .615f : .63f, LEG_Z[g]), ankle = add(foot, v3(0, .055f * h, 0));
  V d = sub(ankle, hip);
  float l = len(d), upper = (fore ? .335f : .35f) * h, lower = (fore ? .262f : .262f) * h;
  if (l > (upper + lower) * .999f)
    ankle = add(hip, mul(d, (upper + lower) * .999f / l)), l = (upper + lower) * .999f;
  float along = (l * l + upper * upper - lower * lower) / (2 * l),
        off = sqrtf(fmaxf(0, upper * upper - along * along));
  V dn = norm(d), front = norm(sub(a->x, mul(dn, dot(a->x, dn)))),
    knee = add(add(hip, mul(dn, along)), mul(front, off));
  V sole = foot, toe = mad(a->x, a->y, -.7f * bent);
  sole = mad(sole, toe, .012f * h);
  V p[7] = {mad(hip, a->y, .07f * h), mix(hip, knee, .5f), knee, mix(knee, ankle, .5f), ankle,
      add(sole, v3(0, .018f * h, 0)), sole};
  float thick_f[7] = {.105f, .098f, .078f, .070f, .073f, .088f, .080f},
        thick_h[7] = {.135f, .125f, .085f, .068f, .070f, .086f, .078f};
  V local[7];
  for (int j = 0; j < 7; j++) {
    thick_f[j] *= h, thick_h[j] *= h;
    local[j] = v3(LEG_X[g], .55f - .09f * j, LEG_Z[g] * 2);
  }
  limb(f, p, local, fore ? thick_f : thick_h, 7, a->z, (Part){HERD_HIDE, GRAIN_Y, 16 + g, 0}, 1);
  float e = LEG_Z[g] > 0 ? 1 : -1;
  for (int i = 0; i < 9; i++) { // hair hangs over the knee
    float t = (i + rnd(i, g, 966)) / 9 * 6.28f, up = .3f + .6f * rnd(i, g + 9, 967);
    V out = norm(add(mul(a->x, cosf(t)), mul(a->z, sinf(t)))),
      root = mad(mix(hip, knee, up), out, (fore ? .085f : .10f) * h);
    lock_(f, a, root, add(mul(norm(sub(ankle, hip)), .17f * h), mul(out, .012f * h)), .07f,
        add(mul(out, .95f), mul(a->z, .05f * e)), .4f, .25f, 400 + i + 10 * g, 0);
  }
}

// ---- head, trunk, tusks, ears -------------------------------------------------------------------
static void head(Frame *f, const Animal *a) {
  enum { SKULL = 7, TRUNK = 9 };
  // x, y, half height, half width: from the neck over the high dome down to the root of the trunk
  static const float skull[SKULL][4] = {{.36f, .77f, .19f, .165f}, {.47f, .815f, .205f, .165f},
      {.565f, .875f, .245f, .160f}, {.645f, .880f, .245f, .155f}, {.715f, .815f, .175f, .140f},
      {.765f, .725f, .118f, .112f}, {.795f, .635f, .078f, .082f}};
  int young = a->b->high < 2;
  static Skin k;
  k.n = SKULL;
  // how far each ring looks down
  static const float lean[SKULL] = {0, .1f, .1f, -.25f, -.75f, -1.1f, -1.35f};
  for (int j = 0; j < SKULL; j++) {
    const float *q = skull[j];
    k.mid[j] = head_place(a, v3(q[0], q[1], 0));
    for (int i = 0; i <= AROUND; i++) {
      float t = (i % AROUND) * 6.2831853f / AROUND,
            up = q[2] * cosf(t) * (young && j < 5 ? .95f : 1), w = q[3] * sinf(t);
      V l = v3(q[0] - up * sinf(lean[j]), q[1] + up * cosf(lean[j]), w);
      k.l[j][i] = l, k.p[j][i] = head_place(a, l);
    }
  }
  put_skin(f, &k, (Part){HERD_HIDE, GRAIN_Y, 20 + a->id, 0}, 1);
  // the trunk: angle from hanging down, forwards; it sweeps the snow, or goes up when they are
  // afraid
  V p[TRUNK], local[TRUNK];
  float r[TRUNK], x = .800f, y = .665f, z = 0, T = now.T, own = a->id * 1.7f;
  float sweep = sinf(T * 1.5f + own), up = a->trunk;
  for (int j = 0; j < TRUNK; j++) {
    float u = j / (TRUNK - 1.f),
          hang = .30f - .62f * u + 1.25f * u * u * u + .16f * sweep * u +
                 (.10f + .22f * a->run) * swings(a, .2f * u) * clamp(a->v, 0, 1) +
                 a->run * (.35f * u + .5f * u * u);
    float high = 1.45f + 2.1f * u - 1.5f * u * u * u + .10f * sinf(T * 5 + own - 2 * u),
          angle = lerp(hang, high, up);
    V q = v3(x, y, z);
    local[j] = q, p[j] = head_place(a, q);
    r[j] = lerp(.080f, .026f, powf(u, .75f)) * a->h;
    float step = (young ? .055f : .076f);
    x += step * sinf(angle), y -= step * cosf(angle),
        z += step * .35f * sinf(T * 1.1f + own * 2 + 1.5f * u) * u;
  }
  float floor_ = ice_snow_at(p[TRUNK - 1].x, p[TRUNK - 1].z) + r[TRUNK - 1];
  for (int j = 0; j < TRUNK; j++)
    p[j].y = fmaxf(p[j].y, floor_);
  limb(f, p, local, r, TRUNK, a->z, (Part){HERD_HIDE, GRAIN_X, 28 + a->id, 0}, 1);
  // tusks: down and out, forwards, up and in again
  if (a->b->tusks > 0) {
    enum { BENDS = 11 };
    static const float curve[6][3] = {{.735f, .655f, .075f}, {.805f, .50f, .135f},
        {.93f, .375f, .205f}, {1.08f, .355f, .245f}, {1.20f, .47f, .215f}, {1.20f, .63f, .115f}};
    for (int e = -1; e <= 1; e += 2) {
      V q[BENDS], loc[BENDS];
      float thick[BENDS], g = a->b->tusks;
      for (int j = 0; j < BENDS; j++) {
        float t = j * 5.f / (BENDS - 1), w = t - floorf(fminf(t, 4.999f)), c[3];
        int m = (int)fminf(t, 4.999f), m0 = m ? m - 1 : 0, m2 = m + 1, m3 = m < 4 ? m + 2 : 5;
        for (int i = 0; i < 3; i++) {
          float A = curve[m0][i], B = curve[m][i], C = curve[m2][i], D = curve[m3][i];
          c[i] =
              B + .5f * w * (C - A + w * (2 * A - 5 * B + 4 * C - D + w * (3 * (B - C) + D - A)));
          c[i] = curve[0][i] + g * (c[i] - curve[0][i]);
        }
        loc[j] = v3(j / (BENDS - 1.f), c[1], e * c[2]);
        q[j] = head_place(a, v3(c[0], c[1], e * c[2]));
        thick[j] = .036f * a->h * powf(g, .6f) * (1 - .80f * powf(j / (BENDS - 1.f), 1.6f));
      }
      limb(f, q, loc, thick, BENDS, a->z, (Part){HERD_TUSK, GRAIN_X, e > 0, 0}, 1);
    }
  }
  for (int e = -1; e <= 1; e += 2) {
    // small ears; they stand out when it listens, and beat now and then
    float open = .30f + .95f * a->alarm + .16f * sinf(T * 2.3f + own + e) * (1 - a->alarm);
    V root = v3(.525f, .90f, e * .150f), in = head_place(a, root),
      n = norm(add(mul(a->z, e * 1.f), mul(a->x, .5f * open)));
    static const float rim[7][2] = {{.02f, .055f}, {-.07f, .065f}, {-.13f, .02f}, {-.145f, -.06f},
        {-.10f, -.135f}, {-.04f, -.15f}, {.01f, -.08f}};
    V last = in, l0 = v3(.5f, .5f, 0);
    for (int i = 0; i < 7; i++) {
      float out = -rim[i][0];
      V w = head_place(
          a, add(root, v3(-out * cosf(open), rim[i][1], e * (out * sinf(open) + .012f))));
      if (i)
        tri(f, in, last, w, n, n, n, l0, l0, l0, (Part){HERD_HIDE, GRAIN_Y, 40, 0});
      last = w;
    }
    V eye = head_place(a, v3(.705f, .775f, e * .138f));
    lump(f, eye, .013f * a->h, 1, 0, 1, 0, v3(0, 1, 0), 6, 4, (Part){HERD_HIDE, 0, 41, 0});
  }
  for (int i = 0; i < 34; i++) { // the tuft on the crown, the hair of cheeks and throat
    int crown = i < 12, e = i & 1 ? 1 : -1;
    float u = rnd(i, a->id, 969), w = rnd(i, a->id, 970);
    V q = crown ? v3(.54f + .13f * u, 1.085f + .02f * w, e * .06f * w)
                : v3(.40f + .28f * u, .72f - .05f * w - .04f * u, e * (.10f + .055f * w));
    V root = head_place(a, q),
      n = norm(add(mul(a->z, crown ? .3f * e : e * 1.f), mul(a->y, crown ? 1 : .05f)));
    V down = crown ? add(mul(a->x, -.075f), mul(a->y, .040f * w))
                   : add(mul(a->y, -(.20f + .13f * w) * (1 - .5f * u)),
                         mul(a->x, -.03f + .02f * swings(a, .3f) * clamp(a->v, 0, 1)));
    lock_(f, a, root, mul(down, a->h), .06f, n, q.y, q.y + dot(down, a->y), 460 + i, 0);
  }
}

static void tail(Frame *f, const Animal *a) {
  V p[5], l[5];
  float r[5];
  for (int j = 0; j < 5; j++) {
    float u = j / 4.f, wag = .05f * sinf(now.T * 2.1f + a->id * 2 - u) * u;
    l[j] =
        v3(-.655f - .055f * sqrtf(u) - .10f * a->run * u, .68f - .27f * u + .10f * a->run * u, wag);
    p[j] = place(a, l[j].x, l[j].y, l[j].z), r[j] = (.024f - .008f * u + .012f * (j == 3)) * a->h;
  }
  limb(f, p, l, r, 5, a->z, (Part){HERD_HIDE, GRAIN_Y, 42, 0}, 0);
}

// ---- what they leave: tracks, flying snow, breath -----------------------------------------------
static void print_(Frame *f, V p, float r, int id) {
  const V up = v3(0, 1, 0);
  V last = {0, 0, 0};
  float y = ice_snow_at(p.x, p.z) + .045f;
  for (int i = 0; i <= 7; i++) {
    float t = i * 6.2831853f / 7, w = r * (.85f + .3f * rnd(i % 7, id & 1023, 971));
    V q = v3(p.x + 1.15f * w * cosf(t), 0, p.z + w * sinf(t));
    q.y = ice_snow_at(q.x, q.z) + .045f;
    if (i)
      tri(f, v3(p.x, y, p.z), last, q, up, up, up, p, last, q, (Part){HERD_SHADE, 0, 1, 0});
    last = q;
  }
}

static void tracks(Frame *f, const Animal *a) {
  float blown = smooth(9.55f, 10.2f, now.T);
  for (int g = 0; g < 4; g++) {
    int from = (int)floorf(a->b->phase - LEG_LATE[g]), to = (int)floorf(a->stride - LEG_LATE[g]);
    for (int n = from; n <= to && n < from + 60; n++) {
      float rests, own = rnd(n - from, a->id * 4 + g, 972),
                   left = 1 - smooth(own * .6f, own * .6f + .4f, blown);
      V p = foothold(a, g, n, &rests);
      if (left > .05f && seen(f, p, 1))
        print_(f, p, .095f * a->h * left, n * 7 + g + a->id * 31);
    }
  }
  if (a->id == 0) // where they stood together the snow is trodden
    for (int i = 0; i < 46; i++) {
      float left = 1 - smooth(.6f * rnd(i, 4, 973), .4f + .6f * rnd(i, 4, 973), blown);
      V p = v3(-6 + 14 * rnd(i, 1, 973), 0, -403.5f + 7 * rnd(i, 2, 973));
      if (left > .05f && seen(f, p, 1))
        print_(f, p, (.22f + .12f * rnd(i, 3, 973)) * left, 700 + i);
    }
}

static void breath(Frame *f, const Animal *a) {
  float every = 2.1f + .3f * rnd(a->id, 1, 974),
        clock = now.T / every + (a->id ? rnd(a->id, 2, 974) : .92f),
        age = (clock - floorf(clock)) * every;
  int first = !a->id && now.T < 2;
  float far_ = first ? .95f : .32f; // the first one shows beside the stone before the bull does
  if (now.T > RACES || age > 1.5f || clock < 1)
    return;
  V o = head_place(a, v3(.79f, .56f, 0)), way = norm(add(a->x, mul(a->y, -.15f)));
  for (int i = 0; i < 6; i++) {
    float t = age - .07f * i;
    if (t <= 0)
      continue;
    V p = add(mad(o, way, .9f * (1 - expf(-2.2f * t)) * a->h * far_),
        v3(.25f * t, .16f * t, .05f * (i - 2.5f) * t));
    powder(f, p, (.06f + (first ? .34f : .20f) * sqrtf(t)) * (a->h / 3),
        (first ? .11f : .20f) * (1 - smooth(.5f, 1.45f, t)) * smooth(0, .1f, t),
        40 * a->id + i + (int)floorf(clock) * 7, t);
  }
}

// Snow that the feet throw up: a clod from every step, which bursts, hangs and sinks while they run
// on
static void flying_snow(Frame *f, const Animal *a, int g) {
  float n = a->stride - LEG_LATE[g], first = strides(a->b, a->walked, a->walked) - LEG_LATE[g],
        rests, heavy = sqrtf(a->h / 3);
  for (int back = 0; back < 4; back++) {
    float step = floorf(n) - back;
    V from = foothold(a, g, step, &rests);
    // w: 0..1, its life
    float w = (n - step - rests) / 1.9f, wild = smooth(first - .3f, first + .9f, step);
    if (w <= 0 || w >= 1 || wild <= 0 || !seen(f, from, a->h))
      continue;
    float rise = (1 - expf(-5 * w)) - .55f * w * w, out = 1 - expf(-4 * w);
    for (int i = 0; i < 15; i++) {
      int id = (i + 15 * g + 60 * a->id + 97 * (int)step) & 1023;
      float k = rnd(id, 1, 975), side = rnd(id, 2, 976) - .5f, big = rnd(id, 3, 984);
      V p =
          add(mad(mad(from, a->x, (.25f - .75f * k) * out * a->h), a->z, 1.1f * side * out * a->h),
              v3(0, a->h * (.04f + .62f * k * rise), 0));
      powder(f, p, (.10f + .24f * out) * heavy * (.45f + 1.2f * big),
          .62f * wild * (1 - smooth(.35f, 1, w)) * smooth(0, .06f, w), id, 2 * w * side);
    }
  }
}

// ---- the herd -----------------------------------------------------------------------------------
static Animal alive(int id, float T) {
  const Beast *b = &herd[id];
  Animal a = {.b = b, .id = id, .h = b->high};
  a.walked = way_until(b, b->runs), a.s = way_until(b, T), a.v = speed(b, T),
  a.stride = strides(b, a.walked, a.s);
  a.run = smooth(b->runs, b->runs + .9f, T);
  // head and trunk go up at once, then it looks round
  float hears = ICE_CRACKS + .03f + b->startled, jerk = T - hears;
  a.alarm = smooth(hears, hears + .30f, T) * (1 - .75f * a.run);
  a.trunk = smooth(hears + .04f, hears + .42f, T) * (id == 3 ? .8f : 1) * (1 - .95f * a.run) +
            (jerk > 0 ? .16f * expf(-3 * jerk) * sinf(9 * jerk) : 0);
  V w0, w1, hind = on_way(b, a.walked, a.s - .42f * a.h, &w0),
            fore = on_way(b, a.walked, a.s + .27f * a.h, &w1);
  hind.y = ice_snow_at(hind.x, hind.z), fore.y = ice_snow_at(fore.x, fore.z);
  float moves = clamp(a.v, 0, 1), step = 6.2831853f * a.stride;
  // it turns a little on its feet
  float shy = id == 0 ? -.20f : .06f * (id - 3),
        still = smooth(hears + .1f, hears + .9f, T) * (1 - a.run);
  V way = norm(sub(fore, hind)), level = norm(v3(way.x, 0, way.z)), left = to_left(level);
  level = norm(add(mul(level, cosf(shy * still)), mul(left, sinf(shy * still)))),
  left = to_left(level);
  float roll = .022f * sinf(step) * moves,
        pitch = way.y * .7f + .012f * sinf(2 * step) * moves * (1 + a.run) + .03f * a.alarm;
  a.x = norm(add(level, v3(0, pitch, 0)));
  a.z = norm(add(left, v3(0, roll, 0)));
  a.y = cross(a.z, a.x);
  if (a.y.y < 0)
    a.y = mul(a.y, -1);
  a.o = mad(mix(hind, fore, .42f / .69f), left, .018f * a.h * sinf(step) * moves);
  a.o.y += a.h * (-.012f - .025f * a.run + (.008f + .012f * a.run) * cosf(2 * step) * moves);
  float quiet = 1 - a.alarm;
  // running the head is low
  a.nod = -.10f * quiet + (.045f + .055f * a.run) * sinf(2 * step + .6f) * moves + .36f * a.alarm -
          .20f * a.run;
  a.look = quiet * .16f * sinf(T * .55f + id * 2.1f) -
           (1 - a.run) * smooth(hears + .32f, hears + .75f, T) *
               (id == 0      ? .95f
                   : id == 1 ? .75f
                             : .35f + .4f * rnd(id, 7, 982)) +
           .10f * a.run * sinf(step);
  return a;
}

void herd_world(Frame *f) {
  if (now.T < APPEARS || now.T > 10.25f)
    return;
  for (int i = 0; i < BEASTS; i++) {
    Animal a = alive(i, now.T);
    tracks(f, &a);
    for (int g = 0; g < 4 && a.run > 0; g++)
      flying_snow(f, &a, g);
    if (now.T > GONE || !seen(f, mad(a.o, a.y, .5f * a.h), 1.6f * a.h + 2))
      continue;
    body(f, &a);
    head(f, &a);
    tail(f, &a);
    for (int g = 0; g < 4; g++)
      leg(f, &a, g);
    breath(f, &a);
  }
}

// ---- colours ------------------------------------------------------------------------------------
V herd_paint_hide(const Frame *f, Spot *s) {
  V l = s->local;
  float light = ice_sky(s->n) + .16f * s->jn,
        own = noise(l.x * 9 + 40, l.y * 3 + l.z * 5 + 40, 983);
  int hair = s->id >= 48;
  if (s->id == 41)
    return v3(.05f, .03f, .07f);
  // snow on back and head
  if (!hair && s->n.y > .62f + .25f * s->jn && l.y > .74f && own + .3f * s->jn > .36f)
    return ice_snow_light(f, light > .66f ? .92f : .66f);
  light -= .20f * smooth(.60f, .22f, l.y) - (hair ? .16f * (own - .5f) : 0);
  if (s->id == 40) // the ear
    light -= .22f;
  V c = light > .90f   ? v3(.76f, .47f, .37f)
        : light > .70f ? v3(.53f, .29f, .23f)
        : light > .50f ? v3(.38f, .20f, .20f)
        : light > .32f ? v3(.27f, .145f, .20f)
                       : v3(.19f, .11f, .22f);
  if (own > .72f)
    c = mul(c, 1.18f);
  float warm = smooth(5, 9.5f, now.T);
  c = mulv(c, mix(v3(.86f, .84f, 1.04f), v3(.96f, .88f, 1.02f), warm));
  return v3(clamp(c.x, 0, 1), clamp(c.y, 0, 1), clamp(c.z, 0, 1));
}

V herd_paint_tusk(const Frame *f, Spot *s) {
  (void)f;
  float light = ice_sky(s->n) + .1f * s->jn;
  return light > .50f   ? v3(1, .95f, .84f)
         : light > .28f ? v3(.90f, .80f, .78f)
                        : v3(.66f, .56f, .74f);
}

V herd_paint_shade(const Frame *f, Spot *s) {
  if (s->id == 1)
    return ice_snow_light(f, s->jn > .3f ? .50f : .30f);
  return ice_snow_light(f, s->jn > .36f ? .50f : .30f);
}
