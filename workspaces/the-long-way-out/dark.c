// dark.c: the lights of the dark: the sun when it comes out from behind Neptune, its rays, and the
// worlds and home as they are seen from there.
#include "story.h"

// ---- the light of the sun -------------------------------------------------------
// It stands behind us on the way out. In the look back it is a small sharp disc, and a few thin
// rays run away from it, as in mist: each a fine pale line, pointed at both ends, in a veil of long
// strokes that makes the violet round it a little lighter and lets it show through. While the
// camera then looks closer and closer, they all go but the one in which home stands, and that one
// opens into a broad beam.
#define RAY_ROW .0052f     // width of the veil's strokes, radians
#define RAY_LONG 34        // widths
#define HOME_FAR 2.0f      // degrees from the sun
#define HOME_ROUND -111.f  // and where round it: 0 is to the right in the look back, 90 up

static struct {
  V sun, right, up; // up and right in the picture when the camera looks back
  float grown;      // 0..1: how far the rays have grown
  float others;     // 0..1: how much there is of those that do not lead home
  float open;       // 0..1: how far home's ray has opened
  float unit;       // 1/1080 of the picture height, in radians
} rays;

typedef struct {
  float at, end; // degrees round the sun; where it ends, radians from the sun
  float line;    // half the width of its fine line
  float spread;  // how fast its veil widens
  float strong;
  V light, veil;
} Ray;
#define PALE_GOLD {1, .93f, .79f}, {.78f, .66f, 1}
#define COOL_WHITE {.87f, .90f, 1}, {.62f, .59f, 1}
#define PIECES 16 // of a fine line: each has one tone
static const Ray ray[] = { // the first one leads home
    {HOME_ROUND, .98f, .0015f, .060f, 1, PALE_GOLD},
    {-47, .40f, .0009f, .044f, .62f, COOL_WHITE},
    {-9, .74f, .0012f, .056f, .84f, COOL_WHITE},
    {57, .46f, .0012f, .052f, .80f, COOL_WHITE},
    {152, .66f, .0011f, .052f, .80f, PALE_GOLD}};

// The beam: a few very long strokes, each so thin that what lies below it shows through.
typedef struct {
  float at, half; // its middle line and half its width where home stands, in 1/1000 of a radian
  float from, to; // where it begins and ends, radians from the sun
  int tone;
  float much;     // how much of what is below it hides
  float comes;    // 0..1: when, while the beam opens
} Shaft;
enum { VIOLET, MAUVE, ROSE, WARM, PALE };
static const V shaft_tone[] = {[VIOLET] = {.40f, .32f, .82f}, [MAUVE] = {.68f, .50f, .90f},
                               [ROSE] = {1, .68f, .72f}, [WARM] = {1, .80f, .52f},
                               [PALE] = {1, .94f, .80f}};
static const Shaft shaft[] = {
    {-8.4f, 3.7f, .010f, .110f, VIOLET, .30f, .30f},
    {8.0f, 4.0f, .006f, .078f, VIOLET, .27f, .34f},
    {-2.9f, 4.3f, .001f, .16f, MAUVE, .30f, .10f},
    {3.5f, 4.1f, .003f, .16f, MAUVE, .27f, .14f},
    {11.4f, 1.7f, .018f, .052f, VIOLET, .17f, .48f},
    {-11.7f, 1.5f, .024f, .12f, VIOLET, .15f, .52f},
    {-4.7f, 2.1f, .008f, .061f, ROSE, .22f, .24f},
    {4.9f, 2.4f, .012f, .16f, ROSE, .19f, .28f},
    {-.3f, 3.1f, -.001f, .16f, ROSE, .27f, .04f},
    {1.3f, 2.0f, .002f, .083f, WARM, .26f, .06f},
    {-1.5f, 1.7f, .005f, .16f, WARM, .25f, .08f},
    {.1f, 1.0f, 0, .16f, PALE, .30f, 0},
    {-25, 4.6f, .009f, .16f, VIOLET, .19f, .40f}, // the second one beside it
    {-26.6f, 2.0f, .016f, .066f, MAUVE, .13f, .48f},
    {-22.8f, 1.4f, .026f, .16f, MAUVE, .11f, .52f}};
#define FAN .085f // they spread from a point so far behind the sun, radians

static V in_the_beam(float x, float y, V c) {
  float cs = cosf(HOME_ROUND * DEGREE), sn = sinf(HOME_ROUND * DEGREE);
  float along = x * cs + y * sn, across = y * cs - x * sn;
  float wider = (along + FAN) / (HOME_FAR * DEGREE + FAN);
  if (wider < .2f)
    return c;
  float t = 1000 * across / wider;
  for (int i = 0; i < COUNT(shaft); i++) {
    const Shaft *k = &shaft[i];
    float out = smooth(k->comes, k->comes + .45f, rays.open), half = k->half * lerp(.25f, 1, out);
    float q = (t - k->at - .06f * k->half * sinf(along * 70 + i * 2.4f)) / half;
    if (out <= 0 || fabsf(q) >= 1)
      continue;
    float round = .0007f * half * wider * (1 - sqrtf(1 - q * q));
    float in = fminf(along - k->from, k->to * lerp(.35f, 1, out) - along) - round;
    in = fminf(in, (1 - fabsf(q)) * .001f * half * wider); // radians from its edge
    float streak = .92f + .16f * rnd(floori(q * 5 + 9), i, 337);
    c = mix(c, shaft_tone[k->tone], k->much * out * streak * clamp(in / rays.unit, 0, 1));
  }
  return c;
}

// The light over the dark c in direction d.
V in_the_rays(V d, V c) {
  if (rays.grown <= 0)
    return c;
  float x = dot(d, rays.right), y = dot(d, rays.up), z = dot(d, rays.sun);
  float wide = hypotf(x, y), far = atan2f(wide, z);
  if (far > 1 || far < 1e-5f)
    return c;
  x *= far / wide, y *= far / wide;
  if (rays.open > 0 && far < .2f)
    c = in_the_beam(x, y, c);
  for (int i = 0; i < COUNT(ray); i++) {
    const Ray *r = &ray[i];
    float cs = cosf(r->at * DEGREE), sn = sinf(r->at * DEGREE);
    float along = x * cs + y * sn, across = y * cs - x * sn;
    float end = r->end * rays.grown, u = along / end;
    float spread = r->spread * (1 - .5f * u); // the veil closes again towards its end
    float strong = r->strong * (i ? rays.others : 1 - rays.open);
    if (strong < .01f || u <= 0 || u >= 1 || fabsf(across) > r->line + spread * along + RAY_ROW)
      continue;
    Stroke k = stroke_of(along, across + .5f * RAY_ROW, RAY_ROW, RAY_LONG, 0, 3, 310 + 3 * i);
    float line = fminf(r->line, 3 * rays.unit) * sqrtf(fminf(u / .12f, 1)) * powf(1 - u, .6f);
    if (fabsf(across) < line) { // gold that thins out over violet would be grey: it goes to lilac
      int piece = floori(u * PIECES);
      float thin = (piece + .5f) / PIECES + .12f * (rnd(piece, i, 333) - .5f);
      V lilac = v3(.80f, .77f, 1);
      return thin < .18f   ? mix(c, r->light, .76f * strong)
             : thin < .44f ? mix(c, mix(r->light, lilac, .45f), .56f * strong)
                           : mix(c, lilac, .40f * strong);
    }
    float row = fabsf(k.t - .5f * RAY_ROW), own = k.r - .5f;
    float start = row / spread + .06f * rnd(k.row + 50, i, 331); // where there is room for it
    if (along - k.round < start || along + k.round > end * (1 - .30f * rnd(k.row + 50, i, 332)))
      continue;
    float side = row / (spread * fmaxf(k.mid, along - .1f));
    float light = r->strong * (1.05f - .60f * side) * (1 - .80f * k.mid / end) + .30f * own;
    float much = light > .62f ? .30f : light > .38f ? .20f : light > .18f ? .11f : 0;
    return mix(c, mul(r->veil, k.ink), much * strong / r->strong);
  }
  return c;
}

static V from_sun(float far, float round) { // degrees; see HOME_ROUND
  float a = round * DEGREE, f = far * DEGREE;
  V aside = add(mul(rays.right, cosf(a)), mul(rays.up, sinf(a)));
  return add(mul(rays.sun, cosf(f)), mul(aside, sinf(f)));
}

static void set_rays(const Frame *f) {
  V high = space_dir(0, 90);
  rays.sun = fly.sun;
  rays.right = norm(cross(fly.sun, high));
  if (dot(rays.right, space_dir(90, 0)) < 0)
    rays.right = mul(rays.right, -1);
  rays.up = norm(mad(mul(high, -1), rays.sun, dot(high, rays.sun)));
  float view = f->cam.cy / f->cam.f; // half of what it sees
  rays.unit = view / 540;
  rays.open = smooth(.085f, .036f, view);
  rays.others = smooth(T_HOME - .1f, T_FAMILY + .4f, fly.T);
  // They grow from the end of the eclipse on, and draw back when the sun has left the picture.
  float grown = smooth(T_ECLIPSE_OVER + .3f, T_HOME - 1, fly.T);
  rays.grown = powf(grown, 1.5f) * smooth(142.4f, 140.5f, fly.T);
}

// ---- points of light -------------------------------------------------------------
float flash_at(float T, float opens, float closes) {
  float t = fly.T - T + 1e-3f; // the picture on the beat is the brightest
  return t < 0 ? smooth(-opens, 0, t) : powf(clamp(1 - t / closes, 0, 1), 1.4f);
}

// Metres to 1/1080 of the picture height, at that place.
static float unit_at(const Frame *f, V at) {
  return to_camera(f, at).z / f->cam.f * f->cam.cy / 540;
}

void drawn_star(Frame *f, V at, float size, V core, V glow) {
  float unit = unit_at(f, at);
  if (size < 2 || unit <= 0)
    return;
  V up = add(mul(f->cam.U, .97f), mul(f->cam.R, .24f)),
    side = add(mul(f->cam.R, .97f), mul(f->cam.U, -.24f));
  for (int k = 0; k < 2; k++) {
    float l = (k ? .62f : 1) * size * unit, w = (k ? .055f : .095f) * size * unit;
    V c = k ? core : glow;
    draw_line(f, mad(at, up, -l), mad(at, up, l), w, c, (Pen){.min = 1.5f, .taper = 1});
    draw_line(f, mad(at, side, -.7f * l), mad(at, side, .7f * l), w, c,
              (Pen){.min = 1.5f, .taper = 1});
  }
}

static V far_off(const Frame *f, V d) { // as far as the sheet of the sky lets one see
  V p = mad(f->cam.o, d, 1e7f);
  before_sky(f, &p);
  return p;
}

static void the_sun(Frame *f) { // it grows a little when the camera looks closely
  if (dot(f->cam.F, fly.sun) < .3f)
    return;
  V at = far_off(f, fly.sun);
  float open = flash_at(T_ECLIPSE_OVER, 1 / FPS, 1.5f);
  // It comes out on the beat, right at Neptune's edge, which does not cut its star in two.
  if (open > 0)
    drawn_star(f, mad(f->cam.o, fly.sun, 500), 250 * open, PAPER_WHITE, v3(1, .93f, .82f));
  drawn_star(f, at, 13 + 24 * rays.open, PAPER_WHITE, v3(1, .93f, .82f));
  draw_disc(f, at, 0, PAPER_WHITE, 3 + 4 * open + 6 * rays.open);
}

// ---- the worlds we met, and home ------------------------------------------------
// They are drawn on the finished picture, in sizes of 1/1080 of its height, and grow while the
// camera looks closer.
static V askew(const Frame *f, V at, float x, float y) { // a step in the picture, a little tilted
  return add(at, add(mul(f->cam.R, .94f * x - .34f * y), mul(f->cam.U, .34f * x + .94f * y)));
}

static void half_ring(Frame *f, V at, float size, V colour, int near) { // round Saturn
  enum { STEPS = 12 };
  V last = {0};
  for (int i = 0; i <= STEPS; i++) {
    float a = (.5f * i / STEPS + .5f * near) * TURN;
    V p = askew(f, at, size * cosf(a), .26f * size * sinf(a));
    if (i)
      draw_line(f, last, p, .10f * size, colour, (Pen){.min = 1.1f, .fade = .15f});
    last = p;
  }
}

static void two_bands(Frame *f, V at, float size, V colour, float shown) { // of Jupiter
  for (int i = 0; i < 2 && shown > 0; i++) {
    float y = i ? -.34f : .30f, x = .94f * sqrtf(1 - y * y);
    draw_line(f, askew(f, at, -x * size, y * size), askew(f, at, x * size, y * size),
              (i ? .20f : .26f) * size, colour, (Pen){.min = .5f, .fade = 1 - shown});
  }
}

// In one line that leads from Neptune to the sun: on its beat each lights up as a small drawn star,
// then it stays in its colour. far: degrees from the sun, all of them inside the near rim of
// Neptune, which stands 10 degrees off when Uranus lights up and then draws away.
static void family(Frame *f) {
  static const struct { float far, size; V colour; } them[] = {
      {7.9f, 4.2f, {.62f, .95f, .88f}},
      {5.9f, 4.4f, {1, .84f, .48f}},
      {3.9f, 5, {1, .66f, .38f}}};
  if (fly.T < T_FAMILY - .2f || fly.T > T_LEAVING)
    return;
  V way = world_from(W_NEPTUNE), neptune = norm(way);
  float line = atan2f(dot(neptune, rays.up), dot(neptune, rays.right)) / DEGREE;
  float edge = asinf(fminf(1 / len(way), 1)) / DEGREE;
  float to = acosf(clamp(dot(neptune, rays.sun), -1, 1)) / DEGREE - .95f * edge;
  float grow = sqrtf(fmaxf(.28f * f->cam.f / f->cam.cy, 1));
  V before_it = mad(f->cam.o, from_sun(to, line), 500);
  drawn_star(f, before_it, 72 * grow * flash_at(T_FAMILY, 1 / FPS, .55f), v3(.85f, .93f, 1),
             v3(.36f, .56f, 1));
  for (int i = 0; i < COUNT(them); i++) {
    float T = T_FAMILY + (i + 1) * BEAT, there = smooth(T - 1 / FPS, T, fly.T);
    V at = far_off(f, from_sun(them[i].far, line)), c = them[i].colour;
    float size = them[i].size * grow * there, metres = size * unit_at(f, at);
    if (there > 0) {
      if (i == 1)
        half_ring(f, at, 2.4f * metres, mulv(c, v3(.90f, .80f, .92f)), 0);
      draw_disc(f, at, 0, c, size);
      if (i == 1)
        half_ring(f, at, 2.4f * metres, mix(c, PAPER_WHITE, .35f), 1);
      if (i == 2)
        two_bands(f, at, metres, v3(.80f, .36f, .24f), smooth(6, 8.5f, size));
    }
    drawn_star(f, at, 72 * grow * flash_at(T, 1 / FPS, .55f), PAPER_WHITE, c);
  }
}

// Home: a point that one could overlook, but for its colour. On the pale beam it is a deeper blue
// than on the dark, or it would be lost there.
static void home(Frame *f) {
  const V core = {.94f, .98f, 1};
  if (fly.T < T_ECLIPSE_OVER || fly.T > T_LEAVING || dot(f->cam.F, fly.sun) < .3f)
    return;
  V at = far_off(f, from_sun(HOME_FAR, HOME_ROUND));
  V blue = mix(v3(.45f, .80f, 1), v3(.13f, .42f, .95f), rays.open);
  float open = flash_at(T_HOME, 1 / FPS, .6f), there = smooth(T_HOME - 1 / FPS, T_HOME, fly.T);
  draw_disc(f, at, 0, mix(v3(.70f, .60f, .74f), blue, there), lerp(1.6f, 5.6f, there));
  draw_disc(f, at, 0, core, 1.7f * there);
  drawn_star(f, at, 180 * open, core, v3(.45f, .80f, 1));
  if (open > .1f)
    draw_disc(f, at, 0, core, 1 + 10 * open);
}

// ---- the parts of the flight ----------------------------------------------------
void dark_scene(Frame *f) {
  set_rays(f);
  craft_out_there(f);
}

void dark_over(Frame *f) {
  the_sun(f);
  family(f);
  home(f);
  craft_lights(f);
}
