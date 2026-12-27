// land.c: the bare hill of the oak, the hills around it, the mountains, and what covers them.
#include "story.h"

// ---- the shape of the land ------------------------------------------------------
static float waves(float x, float z, float size, int seed) { // -.5 to .5, turned so no grid shows
  return noise((x * .82f + z * .57f) / size, (z * .82f - x * .57f) / size, seed) - .5f;
}

static float ridges(float x, float z) {
  float size = 1, fine = 1, sum = 0, weight = 1;
  for (int i = 0; i < 4; i++) {
    float n = 1 - fabsf(2 * noise(x * fine + i * 17.3f, z * fine - i * 9.1f, 60 + i) - 1);
    n *= n;
    sum += size * n * weight;
    weight = clamp(n * 1.6f, 0, 1); // detail grows on ridges, not in valleys
    size *= .5f;
    fine *= 2.1f;
  }
  return sum * .55f;
}

float height(float x, float z) {
  float r = hypotf(x, z);
  // the oak's hill gets steeper all the way up, so its foot is seen from everywhere below
  float h = 58 * expf(-(sqrtf(r * r + 60 * 60) - 60) / 190);
  h += 34 * waves(x, z, 480, 1) * smooth(180, 700, r);
  h += 9 * waves(x, z, 150, 2) * smooth(60, 260, r);
  h += 1.7f * waves(x, z, 37, 3) * smooth(14, 60, r);
  float far = smooth(650, 1900, r);
  if (far > 0) { // the next hills
    float hill =
        noise(x / 760 + 3.3f, z / 760, 4) * .72f + noise(x / 330, z / 330 + 1.7f, 5) * .28f;
    h += far * (190 * hill * hill + 60 * hill);
  }
  float peaks = smooth(3000, 7200, r);
  if (peaks > 0)
    h += peaks * (90 + 950 * ridges(x / 2700 + 1.4f, z / 2700 + .6f));
  return h;
}

V on_ground(float x, float z, float up) { return v3(x, height(x, z) + up, z); }

// ---- what covers it -------------------------------------------------------------
static float from_the_thaw(V p) { // 1 is about where its edge runs
  return hypotf(p.x - now.thaw.x, p.z - now.thaw.z) / now.thaw_r;
}

// How far a place is from the edge of the snow: above 0 it lies there, below 0 it has melted.
// Patches stay in hollows and on slopes that look away from the spring sun.
static float snow_at(V p, V n) {
  if (now.snow >= 1)
    return 1;
  if (now.snow <= 0)
    return -1;
  float wavy = .45f * waves(p.x, p.z, 17, 22) + .10f * waves(p.x, p.z, 5, 23);
  float lies = waves(p.x, p.z, 64, 21) + wavy + .9f * n.x - .5f + now.snow;
  if (now.thaw_r > 0) { // round this spot it has melted already, with a ragged edge
    float d = from_the_thaw(p);
    float rag = .70f * waves(p.x, p.z, 2.9f, 27) + .34f * waves(p.x, p.z, .8f, 29) +
                .16f * waves(p.x, p.z, .27f, 31);
    lies = fminf(lies, d > 1.7f ? 1 : .42f * (d - 1) + rag * smooth(.2f, .8f, d));
  }
  return lies;
}

int kind(V p, V n) {
  if (p.y > 330 + 160 * waves(p.x, p.z, 420, 11) && n.y < .93f)
    return p.y > 640 + 300 * waves(p.x, p.z, 260, 12) - 500 * (1 - n.y) ? INK_SNOW : INK_ROCK;
  int slanted = waves(p.x, p.z, 75, 25) + .4f * waves(p.x, p.z, 14, 26) > 0; // one way or the other
  if (snow_at(p, n) > 0)
    return slanted ? INK_SNOW_A : INK_SNOW_B;
  float g = waves(p.x, p.z * 1.9f, 120, 13) + .5f * waves(p.x, p.z * 1.6f, 31, 14);
  float off = hypotf(p.x - now.eye.x, p.z - now.eye.z) + 30 * waves(p.x, p.z, 60, 24);
  if (off < 130 && now.eye.y - p.y < 40) // close to a low camera grass is seen to stand
    return g > .19f ? INK_PATCH : INK_GRASS;
  return g > .19f ? (slanted ? INK_PATCH_A : INK_PATCH_B) : slanted ? INK_GRASS_A : INK_GRASS_B;
}

Lie lies[N_INKS] = {
    [INK_GRASS] = {.tuft = 1, .length = 1.9f}, [INK_PATCH] = {.tuft = 1, .length = 1.5f},
    [INK_GRASS_A] = {.length = 2.3f},          [INK_GRASS_B] = {.length = 1.9f},
    [INK_PATCH_A] = {.length = 1.8f},          [INK_PATCH_B] = {.length = 2.2f},
    [INK_SNOW_A] = {.length = 3, .plain = 1},  [INK_SNOW_B] = {.length = 2.4f, .plain = 1},
};

// Far strokes lie across the picture, one patch slanting a little up and the next a little down.
void lay_strokes(V view) {
  float a = atan2f(view.x, view.z) + 1.5708f;
  V up = v3(sinf(a - .20f), .02f, cosf(a - .20f)), down = v3(sinf(a + .27f), .02f, cosf(a + .27f));
  lies[INK_GRASS_A].along = lies[INK_PATCH_A].along = lies[INK_SNOW_A].along = up;
  lies[INK_GRASS_B].along = lies[INK_PATCH_B].along = lies[INK_SNOW_B].along = down;
}

void copy_land_inks(Frame *f) {
  for (int t = 0; t < 3; t++) {
    f->ink[INK_GRASS_A][t] = f->ink[INK_GRASS_B][t] = f->ink[INK_GRASS][t];
    f->ink[INK_PATCH_A][t] = f->ink[INK_PATCH_B][t] = f->ink[INK_PATCH][t];
    f->ink[INK_SNOW_A][t] = f->ink[INK_SNOW_B][t] = f->ink[INK_SNOW][t];
  }
}

static int is_grass(int k) { return k == INK_GRASS || k == INK_GRASS_A || k == INK_GRASS_B; }
static int is_snow(int k) { return k == INK_SNOW || k == INK_SNOW_A || k == INK_SNOW_B; }

// The sun stands low, so level ground counts as lit and slopes are judged against it.
static int ground_tone(const Frame *f, const Spot *s) {
  float level = fmaxf(f->sun.y, .02f), nl = s->nl;
  if (s->shadow || nl < level * .10f || s->p.y < f->sunline)
    return 2;
  return nl < level * .62f ? 1 : 0;
}

V paint_ground(const Frame *f, Spot *s) {
  int k = kind(s->p, s->n), t = ground_tone(f, s);
  V p = s->p, c = f->ink[k][t];
  float edge = now.snow > 0 && now.snow < 1 && s->dist < 400 ? snow_at(p, s->n) : 9;
  if (is_snow(k)) {
    if (t < 2 && noise(p.x / 34 + p.z / 60, p.z / 15, 16) > .63f)
      c = mix(c, f->ink[INK_SNOW][1], .55f);
    if (edge < .022f) // the lip where it ends is thick enough to have a shaded side
      c = f->ink[INK_SNOW][t < 2 ? t + 1 : 2];
    return c;
  }
  if (is_grass(k) && t < 2) { // wind has combed it in wide bands
    float g = noise(p.x / 210 + p.z / 95, p.z / 62, 15);
    if (g > .66f)
      c = mix(c, f->ink[INK_GRASS][t + 1], .38f);
    else if (g < .30f)
      c = mix(c, v3(1, .97f, .84f), .35f);
  }
  if (now.thaw_r > 0 && from_the_thaw(p) < 2.5f) // bare wet earth
    c = noise(p.x / 1.1f, p.z / .7f, 28) > .62f
            ? mix(f->ink[INK_EARTH][t], f->ink[INK_EARTH][2], .3f)
            : f->ink[INK_EARTH][t];
  else if (edge > -.13f && edge < 0) // it is wet round the melting snow too
    c = mix(c, f->ink[INK_EARTH][t], edge > -.05f ? .85f : .5f);
  return c;
}

// ---- grass close to the camera --------------------------------------------------
static float off_the_bare(float x, float z) { // metres from the bare spot, or from its track
  V d = v3(x - now.bare.x, 0, z - now.bare.z), w = now.bare_way;
  return w.x || w.z ? fabsf(d.x * w.z - d.z * w.x) : hypotf(d.x, d.z);
}

// The engine's own strokes do not come closer than eleven metres or so. Here grass is built.
static void blade(Frame *f, V foot, V lean, float l, float wide, Part part) {
  V mid = add(foot, add(v3(0, l * .55f, 0), mul(lean, l * .22f)));
  V tip = add(foot, add(v3(0, l * .92f, 0), mul(lean, l * .80f)));
  // it turns its flat side half to us and half to the sun, or its shadow would be a dotted line
  V to = norm(add(norm(sub(now.eye, foot)), norm(v3(f->sun.x, 0, f->sun.z)))), up = v3(0, 1, 0);
  V side = mul(norm(cross(up, to)), wide), thin = mul(side, .4f);
  V low = v3(0, 0, 0), half = v3(0, .55f, 0), high = v3(0, 1, 0); // local: how far up it is
  tri(f, sub(foot, thin), add(foot, thin), add(mid, side), up, up, up, low, low, half, part);
  tri(f, sub(foot, thin), add(mid, side), sub(mid, side), up, up, up, low, half, half, part);
  tri(f, sub(mid, side), add(mid, side), tip, up, up, up, half, half, high, part);
}

static void put_tussock(Frame *f, float x, float z, float near, int a, int b) {
  float dense = noise(x / 21, z / 13, 30) * .7f + noise(x / 6, z / 6, 31) * .3f;
  if (near > now.grass_reach || near < 3.4f + now.grass || hypotf(x, z) < 15 ||
      off_the_bare(x, z) < now.bare_r * (.8f + .5f * dense))
    return;
  V p = on_ground(x, z, -.05f);
  int in_snow = snow_at(p, v3(0, 1, 0)) > -.04f; // there only a few dry stalks look out
  if (in_snow ? rnd(a, b, 35) > .045f
              : dense < .36f + .20f * smooth(.4f, 1, near / now.grass_reach))
    return;
  if (!seen_ever(f, p, 3))
    return;
  int blades = in_snow ? 4 : near < 25 ? 9 : 6;
  float tall = now.grass * (in_snow ? .75f : .5f + dense);
  for (int i = 0; i < blades; i++) {
    float w = 6.28f * rnd(a * 16 + i, b, 32), l = tall * (.45f + .85f * rnd(a * 16 + i, b, 33));
    V foot = add(p, v3(.35f * cosf(w), 0, .35f * sinf(w)));
    V lean = v3(.45f + .75f * cosf(w), 0, .15f + .75f * sinf(w)); // the wind comes from -x
    blade(f, foot, lean, l, .035f + .030f * l, (Part){BLADE, 0, (a * 7 + b * 3 + i) & 1023, 0});
  }
}

static void put_leaf(Frame *f, float x, float z, float near, int a, int b) {
  float r = hypotf(x, z);
  if (near > 45 || r < 8 || rnd(a, b, 45) > now.fallen * smooth(190, 60, r))
    return;
  V p = on_ground(x, z, .10f), n = norm(v3(rnd(a, b, 46) - .5f, 1.3f, rnd(a, b, 47) - .5f));
  if (!seen_ever(f, p, 1))
    return;
  float w = 6.28f * rnd(a, b, 48);
  V d = v3(cosf(w), 0, sinf(w));
  d = norm(mad(d, n, -dot(d, n)));
  flat_leaf(f, p, d, n, .8f + .5f * rnd(a, b, 49), n,
            stroke_size(f, p) < .03f ? LEAF_OAK : LEAF_FAR,
            (Part){LOOSE_LEAF, 0, (a * 7 + b) & 1023, 0});
}

// ---- stones ---------------------------------------------------------------------
static int his_ground(float x, float z) { // no stone lies where he digs
  for (int i = 0; i < ACORNS; i++) {
    Place p = place(i);
    if (hypotf(p.x - x, p.z - z) < 9)
      return 1;
  }
  return 0;
}

static void put_stone(Frame *f, float x, float z, float near, int a, int b) {
  float r = .7f + 3.4f * powf(rnd(a, b, 40), 5);
  if (rnd(a, b, 41) < .72f || near < 7 + 3 * r || hypotf(x, z) < 45 || his_ground(x, z) ||
      hypotf(x - FIRST_X, z - FIRST_Z) < 55 || !seen_ever(f, on_ground(x, z, 0), r))
    return;
  lump(f, on_ground(x, z, r * .22f), r, .72f, .5f, a * 31 + b, 0, v3(0, 1, 0), 9, 6,
       (Part){STONE, .id = (a * 7 + b) & 1023});
}

// ---- his tracks in the snow -----------------------------------------------------
static void print(Frame *f, V p, V d, float l, float wide) { // a flat oval on the snow
  V side = v3(d.z, 0, -d.x), n = v3(0, 1, 0), rim[11];
  if (snow_at(on_ground(p.x, p.z, 0), n) < .03f)
    return;
  for (int i = 0; i <= 10; i++) {
    float a = i * .628318f;
    V q = add(p, add(mul(d, l * cosf(a)), mul(side, wide * sinf(a) * (1.15f - .3f * cosf(a)))));
    rim[i] = on_ground(q.x, q.z, .07f);
  }
  V c = on_ground(p.x, p.z, .07f);
  for (int i = 0; i < 10; i++)
    tri(f, c, rim[i], rim[i + 1], n, n, n, c, rim[i], rim[i + 1], (Part){PRINT, .id = i});
}

// A hop leaves two long prints of the hind feet and, behind them, two small ones.
static void tracks(Frame *f, V from, V to) {
  V d = norm(v3(to.x - from.x, 0, to.z - from.z)), side = v3(d.z, 0, -d.x);
  float whole = hypotf(to.x - from.x, to.z - from.z);
  for (float at = 0; at < whole; at += 3.3f)
    for (int k = 0; k < 4; k++) {
      int hind = k < 2, left = k & 1 ? 1 : -1;
      float ahead = at + (hind ? 0 : -1.35f) + .3f * (rnd((int)at, k, 43) - .5f);
      V p = add(mad(from, d, ahead), mul(side, left * (hind ? .62f : .26f)));
      print(f, add(p, mul(side, .8f * sinf(at / 7))), d, hind ? .55f : .27f, hind ? .21f : .18f);
    }
}

void land_scenery(Frame *f) {
  if (now.grass > 0)
    scatter(f, 1.7f, now.grass_reach, 34, put_tussock);
  if (now.fallen > 0)
    scatter(f, 1.3f, 45, 44, put_leaf);
  scatter(f, 34, 700, 42, put_stone);
  for (int i = 0; i + 1 < now.steps; i++)
    tracks(f, now.step[i], now.step[i + 1]);
}
