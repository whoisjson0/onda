// moons.c: the moons of Saturn, and the blocks of ice that fly past us in the plane of its rings.
#include "story.h"

// ---- moons ----------------------------------------------------------------------
// The large ones, at their true distances and sizes. While we fall in, four stand in line behind
// the rings like pearls on a string, and one goes behind the globe.
typedef struct { float q, turn, size; V lit; } Moon; // turn: degrees from the sun's side

static const Moon moons[] = {
    {3.08f, -140, .0033f, {.98f, .92f, .90f}},  // Mimas
    {3.95f, 100, .0042f, {1, 1, .98f}},         // Enceladus
    {4.89f, -167, .0088f, {1, .95f, .86f}},     // Tethys
    {6.26f, -180, .0093f, {.98f, .90f, .84f}},  // Dione
    {8.74f, -161, .0127f, {.96f, .86f, .80f}},  // Rhea
    {20.3f, -176, .0427f, {1, .78f, .42f}},     // Titan
    {2.51f, -50, .0045f, {.98f, .93f, .90f}},   // Janus, three times as large as in life
};
enum { JANUS = 6 };

// Janus is a lump full of craters. In each the wall nearer to the sun is dark, the other one light.
#define LUMP v3(1.10f, 1, .86f) // its half axes

static V cratered(V local, float deep) { // the way its surface looks there
  static const struct { V at; float r; } crater[] = {
      {{.80f, -.35f, -.48f}, .46f}, {{.62f, -.78f, .06f}, .30f},  {{.90f, .30f, -.30f}, .27f},
      {{.45f, -.62f, -.64f}, .25f}, {{.86f, -.12f, .50f}, .33f},  {{.30f, -.95f, -.10f}, .22f},
      {{.60f, .10f, -.79f}, .28f},  {{.97f, .02f, .05f}, .16f},   {{.10f, -.86f, .50f}, .30f},
      {{.72f, -.55f, .43f}, .15f},  {{.55f, .62f, -.56f}, .24f},  {{.05f, -.70f, -.71f}, .33f}};
  const V a = LUMP;
  V d = norm(local);
  V n = norm(v3(local.x / (a.x * a.x), local.y / (a.y * a.y), local.z / (a.z * a.z)));
  for (int i = 0; i < COUNT(crater); i++) {
    V off = sub(d, norm(crater[i].at));
    float out = len(off) / crater[i].r;
    if (out < 1)
      n = sub(n, mul(off, deep * smooth(.15f, .75f, out) / (crater[i].r * out + 1e-6f)));
  }
  return norm(from_saturn(n));
}

// s->local: from its middle, as a share of its radius
V paint_moonlet(const Frame *f, Spot *s) {
  s->glow = 1;
  int id = (s->id >> 4) % COUNT(moons), rough = id == JANUS;
  V lit = moons[id].lit, to = sub(s->p, f->cam.o);
  // while it is small it has no craters: they would only be specks
  float pixels = moons[id].size * saturn.r / len(to) * f->cam.f / (f->cam.cy / 540);
  float light = dot(rough ? cratered(s->local, 1.2f * smooth(9, 24, pixels)) : s->n, f->sun);
  if (light < .02f)
    return shadow_tone(lit); // the dark side is a body too
  return light < .30f ? half_tone(lit) : s->jn > .2f ? mulv(lit, v3(.93f, .87f, .92f)) : lit;
}

static V on_moon(int id, int i, int j, int around, int down) {
  float th = j * TURN / 2 / down, ph = (i % around) * TURN / around;
  V d = v3(sinf(th) * cosf(ph), sinf(th) * sinf(ph), cosf(th));
  if (id != JANUS)
    return d;
  float bumps = noise(d.x * 1.3f + 5, d.y * 1.3f + 1.1f * d.z + 9, 341) +
                .5f * noise(d.x * 3 + 2, d.y * 3 + 2.4f * d.z + 4, 342) - .75f;
  return mulv(mul(d, 1 + .20f * bumps), LUMP);
}

static void small_ball(Frame *f, V at, float r, int id) {
  const int around = id == JANUS ? 48 : 24, down = around / 2;
  for (int j = 0; j < down; j++)
    for (int i = 0; i < around; i++) {
      V n[4], p[4], l[4];
      for (int k = 0; k < 4; k++) {
        l[k] = on_moon(id, i + (k == 1 || k == 2), j + (k > 1), around, down);
        n[k] = norm(from_saturn(l[k]));
        p[k] = mad(at, from_saturn(l[k]), r);
      }
      Part part = {.mat = MOONLET, .id = id * 16};
      if (j)
        tri(f, p[0], p[1], p[2], n[0], n[1], n[2], l[0], l[1], l[2], part);
      if (j < down - 1)
        tri(f, p[0], p[2], p[3], n[0], n[2], n[3], l[0], l[2], l[3], part);
    }
}

// Saturn has left the picture, and while we fall towards Uranus its moons shrink and grow faint,
// most of them hidden behind that disc. All must be gone before one of them would stand before
// Triton, which is nearer, and before Saturn's place ends (flight.c).
static float still_there(void) { return smooth(T_URANUS - .75f, T_URANUS - 3.5f, fly.T); }

static void moon(Frame *f, V at, float r, int id) {
  r *= before_sky(f, &at); // the farthest are nearer than they should be, and as much smaller
  V p = to_camera(f, at);
  float unit = f->cam.cy / 540, pixels = r * f->cam.f / fmaxf(p.z, 1) / unit; // of 1080
  float there = still_there();
  if (p.z < 1 || there <= 0 || !seen(f, at, 1.2f * r))
    return;
  if (pixels > 4.5f) {
    small_ball(f, at, r, id);
    return;
  }
  // Too small for a shape: a dot as large as its lit part. Four short lines across each other have
  // eight sides together.
  float lit = .5f + .5f * dot(norm(sub(f->cam.o, at)), f->sun);
  float w = fmaxf(pixels * sqrtf(lit) * there, .9f) * unit * p.z / f->cam.f;
  V c = mul(moons[id].lit, 1.05f); // as bright as the strokes of a ball
  Pen pen = {.fade = 1 - .98f * fminf(1, 2.5f * there)};
  for (int k = 0; k < 4; k++) {
    V way = add(mul(f->cam.R, w * cosf(k * TURN / 8)), mul(f->cam.U, w * sinf(k * TURN / 8)));
    line(f, sub(at, way), add(at, way), .8284f * w, c, pen);
  }
}

// The sheet of the rings is closed, its gaps are only painted, and it would cut the small moon in
// half. In front of the sheet that shows as far down as the near bank of its gap.
static void moon_in_gap(Frame *f) {
  V at = in_ring_plane(ENCKE, PAN_TURN), to = sub(f->cam.o, at), way = norm(to);
  float across = fabsf(dot(way, from_saturn(v3(cosf(PAN_TURN), sinf(PAN_TURN), 0))));
  float nearer = ENCKE_WIDE / 2 * saturn.r / fmaxf(across, .2f);
  moon(f, mad(at, way, nearer), PAN * saturn.r * (1 - nearer / len(to)), 0);
}

// ---- blocks of ice --------------------------------------------------------------
// Where we pass the plane a thin belt goes round, far fainter than the rings; Janus goes in it.
// Blocks of ice, from pebbles to the size of a house. They fly by metres away from us, and so they
// have a scale of their own; seen from here everything has its true direction.
#define BLOCK_SCALE 215.f // metres to a radius
#define EXPOSED .62f      // each is drawn out along its way in this share of a picture

static const V ice[3] = {ICE_INKS};

V paint_ice_block(const Frame *f, Spot *s) { // sunlit above, dark below
  s->glow = 1;
  float light = .80f * dot(s->n, saturn.z) + .45f * dot(s->n, f->sun);
  V c = ice[light > .34f ? 0 : light > .02f ? 1 : 2];
  return s->jn > .25f ? mulv(c, v3(.90f, .88f, .97f)) : c;
}

// One that has a shape. Its front keeps it, its back is dragged out into points. at: its front;
// drag: from there to where it was when the picture began, in metres
static void block(Frame *f, V at, float r, V drag, int which) {
  enum { AROUND = 7, DOWN = 5 };
  V p[DOWN + 1][AROUND + 1], l[DOWN + 1][AROUND + 1], way = norm(drag);
  V axis = norm(v3(rnd(which, 6, 320) - .5f, rnd(which, 7, 320) - .5f, rnd(which, 8, 320) - .5f));
  float turn = TURN * rnd(which, 9, 320) + 2.4f * (rnd(which, 10, 320) - .5f) * fly.T;
  for (int j = 0; j <= DOWN; j++)
    for (int i = 0; i <= AROUND; i++) {
      int side = j == 0 || j == DOWN ? 0 : i % AROUND;
      float th = j * TURN / 2 / DOWN, ph = side * TURN / AROUND;
      V q = mul(v3(sinf(th) * cosf(ph), cosf(th), sinf(th) * sinf(ph)),
                r * (1 + .62f * (rnd(side, j, 330 + which) - .5f)));
      l[j][i] = q;
      q = add(mul(q, cosf(turn)), add(mul(cross(axis, q), sinf(turn)),
                                      mul(axis, dot(axis, q) * (1 - cosf(turn)))));
      float along = dot(q, way);
      float back = smooth(-.2f, .9f, along / r) * lerp(.3f, 1, rnd(side, j, 343));
      q = mad(mad(q, mad(q, way, -along), -.8f * back * fminf(1, len(drag) / (3 * r))), drag, back);
      p[j][i] = add(at, q);
    }
  for (int j = 0; j < DOWN; j++)
    for (int i = 0; i < AROUND; i++) {
      V a = p[j][i], b = p[j][i + 1], c = p[j + 1][i + 1], d = p[j + 1][i];
      V n = norm(cross(sub(c, a), sub(d, b)));
      V middle = sub(mul(add(add(a, b), add(c, d)), .25f), at);
      if (dot(n, mad(middle, way, -clamp(dot(middle, way), 0, len(drag)))) < 0)
        n = mul(n, -1);
      Part part = {.mat = ICE_BLOCK, .id = which};
      if (j)
        tri(f, a, b, c, n, n, n, l[j][i], l[j][i + 1], l[j + 1][i + 1], part);
      if (j < DOWN - 1)
        tri(f, a, c, d, n, n, n, l[j][i], l[j + 1][i + 1], l[j + 1][i], part);
    }
}

// A pebble is only its way: a pointed streak, light above and dark below.
static void pebble(Frame *f, V at, float r, V drag, int which) {
  V low = mul(saturn.z, -.5f * r);
  Pen pen = {.min = 1.1f, .taper = 1};
  line(f, add(at, low), add(add(at, drag), low), 1.7f * r, ice[2], pen);
  line(f, at, add(at, drag), 1.5f * r, ice[rnd(which, 11, 320) < .3f], pen);
}

static void blocks(Frame *f) {
  enum { BLOCKS = 2000 };
  float grown = smooth(T_PLANE - 3.5f, T_PLANE - 1.8f, fly.T); // they come out of the distance
  if (grown <= 0 || fly.T > T_PLANE + 3)
    return;
  const float unit = f->cam.cy / 540;
  V here = over_rings(T_PLANE), way = norm(saturn.flying);
  V along = norm(v3(way.x, way.y, 0)), aside = v3(-along.y, along.x, 0);
  V drag = from_saturn(mul(saturn.flying, EXPOSED * BLOCK_SCALE / FPS));
  V eye = in_saturn(f->cam.o); // metres from the craft
  for (int i = 0; i < BLOCKS; i++) {
    float r = .05f * powf(64, powf(rnd(i, 5, 320), 11)); // very few are large
    float high = 2 * rnd(i, 3, 320) - 1; // most pebbles lie close to the plane
    V place = add(add(mul(along, 230 * rnd(i, 1, 320) - 175),
                      mul(aside, 130 * (rnd(i, 2, 320) - .5f))),
                  v3(0, 0, 24 * high * powf(fabsf(high), r < .25f ? 1.9f : .6f)));
    V p = sub(place, mul(sub(saturn.eye, here), BLOCK_SCALE)), beside = sub(p, eye);
    // none may come too close to the craft or to the lens
    if (len(mad(p, way, -dot(p, way))) < 4 * r + 3 ||
        len(mad(beside, way, -dot(beside, way))) < 3.2f * r + 2.4f)
      continue;
    float far = len(beside);
    r *= grown * smooth(150, 60, far);
    p = from_saturn(p);
    if (r * f->cam.f < .3f * unit * far || !seen(f, p, r + len(drag)))
      continue;
    if (r * f->cam.f < 3 * unit * far)
      pebble(f, p, r, drag, i);
    else
      block(f, p, r, drag, i);
  }
}

void moons_and_ice(Frame *f) {
  for (int i = 0; i < COUNT(moons); i++)
    moon(f, in_ring_plane(moons[i].q, DEG(moons[i].turn)), moons[i].size * saturn.r, i);
  moon_in_gap(f);
  blocks(f);
}
