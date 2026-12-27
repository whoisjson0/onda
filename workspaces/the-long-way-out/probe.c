// probe.c: see probe.h. Everything is built in the craft's own metres and put into the world by
// a Pose.
#include "story.h"

typedef struct { V o, X, Y, Z; } Pose; // a place and three directions at right angles

static V dir(const Pose *p, V q) {
  return add(mul(p->X, q.x), add(mul(p->Y, q.y), mul(p->Z, q.z)));
}
static V at(const Pose *p, V q) { return add(p->o, dir(p, q)); }
static Pose nest(const Pose *p, V o, V X, V Y, V Z) {
  return (Pose){at(p, o), dir(p, X), dir(p, Y), dir(p, Z)};
}
static Pose moved(const Pose *p, V o) { return (Pose){at(p, o), p->X, p->Y, p->Z}; }
// a pose whose Y runs along way
static Pose along(const Pose *p, V o, V way) {
  V y = norm(way), x = norm(cross(fabsf(y.y) < .8f ? v3(0, 1, 0) : v3(1, 0, 0), y));
  return nest(p, o, x, y, cross(x, y));
}

enum { BEFORE_DISH = 8, THEN = 8, DISH_EDGE = 99 }; // the last is a part id
static struct { // what paint and the shapes need to know in this frame
  float gleam;
  float plays, shines, name; // the light that runs round the record, and what it leaves bright
  float name_wide;   // see name_wide()
  float pixels; // to a metre, at the record
  float night;  // 0..1: how far the light has gone out
  V light;      // of the sun out here, 1 1 1 near the Earth
  Glow glow[GLOWS];
  int glows;
  int shaded;   // set for lines that lie in the shadow of the dish: a line gets no shadow itself
  int plain;    // set for edges in the light from behind: they keep their colour
  Pose craft;
  Pose then[THEN];  // its directions 0, 1, 2 ... times LATER ago, seen from how it lies now
  V sun, right, up; // towards the sun in the craft's own frame, and two directions across that
  float used;       // 0..1: how far the eye is used to the dark
  RimLight rim;
  V rim_in, rim_side; // where that comes from: in the craft's own frame; in the picture
  float nebula;     // 0..1: how much its light has taken over
  V onward, high;   // there: the way we fly, and up
  V star, cool;     // where its light comes from when one looks from near: gold, and teal
  V star_in;        // the star in the craft's own frame
  float near;       // 0..1: how much of its own colours one sees by that light
  float gold;       // 0..1: how far the record shines in it, from its middle outwards
  V wave;           // the way from which the star's own wave comes at last ...
  float waved;      // ... and how far it is: metres from the middle against that way
  struct { V a, b; float wide_a, wide_b; } before[BEFORE_DISH]; // see shade_in_dish()
} drawn;

// ---- what trails behind -----------------------------------------------------------
// When the craft sways, a long thin part follows it a moment later, the farther out the later. So
// it bends.
#define LATER .05f     // seconds
#define GIVES 1.8f     // it bends so much more than it should, or one would hardly see it ...
#define MOST_BENT .15f // ... but never more than this, in radians, while the craft turns round
#define MAST_SLOW .027f // seconds for each metre from where it is fixed
#define WHIP_SLOW .020f
#define ARM_SLOW .040f

static V in_pose(const Pose *p, V place) {
  V d = sub(place, p->o);
  return v3(dot(d, p->X), dot(d, p->Y), dot(d, p->Z));
}
static V in_craft(V place) { return in_pose(&drawn.craft, place); }

static void set_then(void) {
  const Pose now_ = {{0}, fly.X, fly.Y, fly.Z};
  for (int i = 0; i < THEN; i++) {
    Flight g = flight_at(fly.T - i * LATER);
    float same = dot(g.X, fly.X) + dot(g.Y, fly.Y) + dot(g.Z, fly.Z);
    float turned_by = acosf(clamp(.5f * (same - 1), -1, 1)); // radians
    float much = GIVES / (1 + GIVES * turned_by / MOST_BENT);
    drawn.then[i] = (Pose){{0},
                           mix(v3(1, 0, 0), in_pose(&now_, g.X), much),
                           mix(v3(0, 1, 0), in_pose(&now_, g.Y), much),
                           mix(v3(0, 0, 1), in_pose(&now_, g.Z), much)};
  }
}

// Where a place is if it hangs on `fixed` and is so many seconds late.
static V trailing(V place, V fixed, float late) {
  V q = in_craft(add(drawn.craft.o, sub(place, fixed)));
  float i = clamp(late / LATER, 0, THEN - 1.001f);
  int k = (int)i;
  q = mix(dir(&drawn.then[k], q), dir(&drawn.then[k + 1], q), i - k);
  return add(fixed, dir(&drawn.craft, q));
}

// The point q of a part that is fixed at its pose's origin and runs along its Y, in that pose.
static V bent(const Pose *p, V q, float slow) {
  return in_pose(p, trailing(at(p, q), p->o, slow * q.y));
}

static Pose turned_late(Pose p, V fixed, float late) { // something stiff that sits on such a part
  V o = trailing(p.o, fixed, late);
  return (Pose){o, sub(trailing(add(p.o, p.X), fixed, late), o),
                sub(trailing(add(p.o, p.Y), fixed, late), o),
                sub(trailing(add(p.o, p.Z), fixed, late), o)};
}

// ---- night over the craft ---------------------------------------------------------
// In the dark the craft is no hole in the sky: once the eye is used to it, starlight shows it a
// step lighter than the space behind it. Light that comes round the planet catches its edges.
#define STARLIT_LINE v3(.150f, .125f, .340f)
#define NOT_USED .5f // so much of it one sees at first

// Above 0 where the light is out. It goes from the dish's edge on, stroke by stroke. luck: a
// stroke's own random number, -.5 to .5
static float night_at(V p, float luck) {
  float way = clamp(dot(sub(p, drawn.craft.o), drawn.craft.X) / 5 + .5f, 0, 1);
  return drawn.night - .12f - .72f * way - .20f * luck;
}

// ---- the light of the nebula ----------------------------------------------------
// Out there the sun is only a star. Warm gold comes from ahead and above, teal from both sides, and
// what looks back at us is dark. So we see a dark shape with bright edges. n: where a surface looks
#define NEBULA_DARK v3(.17f, .085f, .245f)
static V nebula_light(V n) {
  float gold = .74f * dot(n, drawn.onward) + .67f * dot(n, drawn.high);
  float beside = dot(n, cross(drawn.onward, drawn.high));
  return gold > .66f                               ? v3(1, .84f, .50f)
         : gold > .34f                             ? v3(.86f, .52f, .30f)
         : gold > .10f                             ? v3(.44f, .22f, .32f)
         : fabsf(beside) > .55f && gold > -.45f    ? v3(.12f, .36f, .43f)
                                                   : NEBULA_DARK;
}

// 0..1: has the star's own wave of light been at p? Behind it the craft is lit as by a sun.
static float waved(V p, float luck) {
  return smooth(0, .5f, drawn.waved + dot(sub(p, drawn.craft.o), drawn.wave) - .25f - 1.2f * luck);
}

// A stroke's own random number in this light, -.5 to .5. The edge of the dish is only one stroke
// wide: with a number for each it would be a row of dashes.
static float own_luck(const Spot *s) { return s->id == DISH_EDGE ? 0 : s->jn; }

// From near the eye finds more in the dark: the craft's own colours, but in wine, plum and violet.
// The great star behind it gilds what looks there, and teal comes from the other side. c: the
// colour in the light of the sun, which is a star behind us there; lit: the same place in full
// light; hue: from 0, wine, over plum and purple to 1, violet.
static V nebula_near(V c, V lit, const Spot *s, float hue) {
  float luck = own_luck(s), gold = dot(s->n, drawn.star) + .16f * luck,
        teal = dot(s->n, drawn.cool) + .24f * luck;
  float gain = 1.40f / (1 + 1.3f * lit.y); // what is white takes less light than what is dark
  if (gold > .84f)
    return mulv(mix(lit, PAPER_WHITE, .45f), v3(1, .72f, .34f));
  if (gold > .64f)
    return mulv(mix(lit, PAPER_WHITE, .30f), v3(.80f, .40f, .27f));
  if (gold > .20f)
    return mulv(mix(c, lit, .25f), mul(v3(1.22f, .58f, .64f), gain));
  if (teal > .46f)
    return mulv(mix(c, mix(lit, PAPER_WHITE, .3f), .40f), v3(.20f, .56f, .62f));
  return mulv(c, mul(hue < .40f   ? v3(1.18f, .68f, .66f)
                     : hue < .60f ? v3(1.02f, .70f, .80f)
                     : hue < .82f ? v3(1.15f, .78f, 1)
                                  : v3(.86f, .74f, 1),
                     gain));
}

// Is it lit so for this stroke yet? 0..1
static float is_near(const Spot *s) {
  return smooth(0, .2f, 1.2f * drawn.near - .5f - own_luck(s));
}

// c in the light of the nebula, which takes over stroke by stroke. lit: the colour of the same
// place in full light
static V in_the_nebula(V c, V lit, const Spot *s, float hue) {
  float much = smooth(0, 1, 1.7f * drawn.nebula - .35f + .7f * s->jn) * (1 - waved(s->p, s->jn));
  float near = is_near(s);
  if (much <= 0)
    return c;
  V light = nebula_light(norm(mad(s->n, drawn.high, .22f * s->jn)));
  V dark = mulv(mix(lit, PAPER_WHITE, .3f), light);
  return mix(c, near > 0 ? mix(dark, nebula_near(c, lit, s, hue), near) : dark, much);
}

// ---- measures -------------------------------------------------------------------
#define BODY_IN .89f                  // from the middle of the body to a side
#define BODY_OUT (BODY_IN / .951057f) // ... to a corner
#define BODY_HIGH .235f               // half
#define DISH_R PROBE_DISH_R
#define DISH_LOW .72f
#define DISH_DEEP (PROBE_DISH_HIGH - DISH_LOW)
#define RING_LOW (BODY_HIGH + .385f) // the ring the dish stands on
#define RING_HIGH (RING_LOW + .24f)
#define RING_IN .86f
#define RING_OUT .935f
#define POWER_HINGE v3(-1.02f, 0, 0)
#define ARM_HINGE v3(1.0f, .66f, 0)
#define ARM_LONG 2.5f
#define FACE_ROUND .1f // of the record: metres of stroke to a radian, all over it
static const V MAST = {-.549f, -.100f, -.829f}, MAST_FOOT = {-.45f, 0, -.68f};
static const float CANISTER = .75f, MAST_LONG = 13;

static float dish_y(float r) { return DISH_LOW + DISH_DEEP * r * r / (DISH_R * DISH_R); }

// ---- surfaces -------------------------------------------------------------------
// The bowl and what stands before it cast no shadow into the map: see shade_in_dish().
static Part part(int mat, int id) {
  int in_dish = (id >= 64 && id < 80) || (id >= 84 && id < 96);
  return (Part){mat, .id = id, .flags = (in_dish ? 0 : CASTS) | NEARSIZE};
}

// A profile (radius, height) turned round the pose's Y. ring: metres of a full turn / 6.28, where
// strokes run round it; 0 lets them run along the profile.
static void turned(Frame *f, const Pose *p, const float (*rim)[2], int n, float ring, int sides,
                   Part part) {
  float gone = part.id * 1.37f;
  for (int j = 0; j < n - 1; j++) {
    float r0 = rim[j][0], y0 = rim[j][1], r1 = rim[j + 1][0], y1 = rim[j + 1][1];
    float step = hypotf(r1 - r0, y1 - y0), out = (y1 - y0) / step, up = -(r1 - r0) / step;
    for (int i = 0; i < sides; i++) {
      float a = i * 6.28319f / sides, b = (i + 1) * 6.28319f / sides;
      V u = v3(sinf(a), 0, cosf(a)), w = v3(sinf(b), 0, cosf(b));
      V A = at(p, v3(u.x * r0, y0, u.z * r0)), B = at(p, v3(w.x * r0, y0, w.z * r0)),
        C = at(p, v3(w.x * r1, y1, w.z * r1)), D = at(p, v3(u.x * r1, y1, u.z * r1));
      V na = dir(p, v3(u.x * out, up, u.z * out)), nb = dir(p, v3(w.x * out, up, w.z * out));
      float mid = fmaxf(r0, r1);
      V la, lb, lc, ld;
      if (ring > 0) {
        la = v3(a * ring, gone, 0), lb = v3(b * ring, gone, 0);
        lc = v3(b * ring, gone + step, 0), ld = v3(a * ring, gone + step, 0);
      } else {
        la = v3(gone, a * mid, 0), lb = v3(gone, b * mid, 0);
        lc = v3(gone + step, b * mid, 0), ld = v3(gone + step, a * mid, 0);
      }
      if (r0 > 0)
        tri(f, A, B, C, na, nb, nb, la, lb, lc, part);
      if (r1 > 0)
        tri(f, A, C, D, na, nb, na, la, lc, ld, part);
    }
    gone += step;
  }
}

static void tube(Frame *f, const Pose *p, float r, float y0, float y1, int sides, Part part) {
  turned(f, p, (const float[][2]){{r, y0}, {r, y1}}, 2, 0, sides, part);
}
static void disc(Frame *f, const Pose *p, float r, float y, int sides, Part part) {
  turned(f, p, (const float[][2]){{0, y}, {r, y}}, 2, r * .6f, sides, part);
}
static void drum(Frame *f, const Pose *p, float r, float y0, float y1, int sides, Part part) {
  tube(f, p, r, y0, y1, sides, part);
  disc(f, p, r, y0, sides, part);
  disc(f, p, r, y1, sides, part);
}

// one flat piece; its strokes run from a to b
static void sheet(Frame *f, const Pose *p, V a, V b, V c, V d, Part part) {
  V n = norm(cross(sub(b, a), sub(d, a))), u = norm(sub(b, a)), w = cross(n, u);
  V q[4] = {a, b, c, d}, l[4];
  for (int i = 0; i < 4; i++) {
    V k = sub(q[i], a);
    l[i] = v3(dot(k, u) + part.id * 1.37f, dot(k, w) + part.id * .73f, 0);
    q[i] = at(p, q[i]);
  }
  n = dir(p, n);
  tri(f, q[0], q[1], q[2], n, n, n, l[0], l[1], l[2], part);
  tri(f, q[0], q[2], q[3], n, n, n, l[0], l[2], l[3], part);
}

static void brick(Frame *f, const Pose *p, V centre, V half, Part part) { // strokes the long way
  V e[3] = {v3(half.x, 0, 0), v3(0, half.y, 0), v3(0, 0, half.z)};
  for (int k = 0; k < 3; k++) {
    V u = e[(k + 1) % 3], w = e[(k + 2) % 3];
    if (dot(w, w) > dot(u, u)) {
      V t = u;
      u = w;
      w = t;
    }
    for (int side = -1; side <= 1; side += 2) {
      V o = mad(centre, e[k], side);
      sheet(f, p, sub(sub(o, u), w), sub(add(o, u), w), add(add(o, u), w), add(sub(o, u), w), part);
      part.id++;
    }
  }
}

// ---- thin members ---------------------------------------------------------------
// Close by a thin member is a square bar with a lit and a shaded side; further off it is a single
// line that keeps a least width and gets paler. Those too short to be seen as lines fade away.
#define LEAST_BAR 4.5f // the least width of a bar, in 1/1080 of the picture height

static float way_off(V o, V a, V b) { // from o to the nearest point of a member
  V d = sub(b, a);
  return len(sub(o, mad(a, d, clamp(dot(sub(o, a), d) / (dot(d, d) + 1e-9f), 0, 1))));
}

static float in_picture(const Frame *f, float metres, float away) { // in 1/1080 of its height
  return metres * f->cam.f / fmaxf(away, .25f) / (f->cam.cy / 540);
}

// The engine draws lines through what is up to about 2 m before them, so here a line ends where
// the dish, its ring or the body hides it.
static int hidden(V eye, V p) {
  V d = sub(p, eye);
  float k = DISH_DEEP / (DISH_R * DISH_R);
  float a = k * (d.x * d.x + d.z * d.z), b = 2 * k * (eye.x * d.x + eye.z * d.z) - d.y,
        c = k * (eye.x * eye.x + eye.z * eye.z) + DISH_LOW - eye.y;
  float root = b * b - 4 * a * c;
  for (int i = -1; i <= 1 && root > 0; i += 2) {
    float u = fabsf(a) > 1e-7f ? (-b + i * sqrtf(root)) / (2 * a) : -c / b;
    V q = mad(eye, d, u);
    if (u > 0 && u < .999f && q.x * q.x + q.z * q.z < DISH_R * DISH_R)
      return 1;
  }
  for (int i = 0; i < 4; i++) { // the ring: into and out of its outer and its inner wall
    float r = i < 2 ? RING_OUT : RING_IN, across = d.x * d.x + d.z * d.z + 1e-9f;
    float half = (eye.x * d.x + eye.z * d.z) / across;
    float square = half * half - (eye.x * eye.x + eye.z * eye.z - r * r) / across;
    float u = -half + (i % 2 ? 1 : -1) * sqrtf(fmaxf(square, 0)), y = eye.y + u * d.y;
    if (square > 0 && u > 0 && u < .999f && y > RING_LOW && y < RING_HIGH)
      return 1;
  }
  float in = 0, out = .995f; // the part of the way that lies inside the ten-sided body
  for (int i = 0; i < 12; i++) {
    float t = i * .628319f;
    V n = i < 10 ? v3(sinf(t), 0, cosf(t)) : v3(0, i == 10 ? 1 : -1, 0);
    float over = (i < 10 ? BODY_IN : BODY_HIGH) - dot(eye, n), way = dot(d, n);
    if (way < 0)
      in = fmaxf(in, over / way);
    else if (way > 0)
      out = fminf(out, over / way);
    else if (over < 0)
      return 0;
  }
  return in < out;
}

static float rim_at(V q) { // 0..1: how much of the light from behind the dish lets through to q
  V to = drawn.rim_in;
  float up = (DISH_LOW + .5f * DISH_DEEP - q.y) / fmaxf(to.y, .05f);
  if (to.y < .05f || up < 0)
    return 1;
  return smooth(DISH_R - .10f, DISH_R + .10f, hypotf(q.x + up * to.x, q.z + up * to.z));
}

static V lighter(V a, V b) { return v3(fmaxf(a.x, b.x), fmaxf(a.y, b.y), fmaxf(a.z, b.z)); }

// A thin member by night shines a little more the squarer the light from behind meets it.
static V night_line(V a, V b) {
  V way = norm(sub(b, a)), from = drawn.rim.from;
  float catches = len(mad(from, way, -dot(from, way)));
  float light = drawn.rim.strength * rim_at(in_craft(mix(a, b, .5f)));
  return mix(mul(STARLIT_LINE, lerp(NOT_USED, 1, drawn.used)), drawn.rim.colour,
             light * (.18f + .42f * catches * catches));
}

// Where the night has come over a part of it, that part is dark. After the night nothing is darker
// than it was before the sun came back, as long as the eye is used to the dark.
static void lit_line(Frame *f, V a, V b, float width, V c, Pen pen) {
  float from = night_at(a, 0), to = night_at(b, 0);
  if (drawn.plain || (from <= 0 && to <= 0 && drawn.used <= 0)) {
    line(f, a, b, width, c, pen);
    return;
  }
  V dark = night_line(a, b), lit = mix(c, lighter(c, dark), drawn.used);
  if ((from > 0) == (to > 0)) {
    line(f, a, b, width, from > 0 ? dark : lit, pen);
    return;
  }
  V edge = mix(a, b, from / (from - to));
  line(f, a, edge, width, from > 0 ? dark : lit, pen);
  line(f, edge, b, width, to > 0 ? dark : lit, pen);
}

// How much of the light from there one sees on a round bar that runs along way: 0..1.
static float on_bar(const Frame *f, V way, V from) {
  V eye = norm(sub(f->cam.o, drawn.craft.o));
  V l = mad(from, way, -dot(from, way)), e = mad(eye, way, -dot(eye, way));
  return len(l) * (.5f + .5f * dot(norm(l), norm(e)));
}

// Its tone changes softly while craft and camera turn. at: a place on it
static V line_colour(const Frame *f, V at, V way, int ink) {
  const V *k = f->ink[ink];
  float light = drawn.shaded ? 0 : on_bar(f, way, norm(f->sun));
  V c = mix(k[2], k[1], smooth(.07f, .17f, light));
  for (int i = 0; i < drawn.glows; i++) {
    const Glow *g = &drawn.glow[i];
    float much = g->strength * smooth(.20f, .70f, on_bar(f, way, g->to));
    c = mix(c, mulv(k[0], mul(g->colour, .85f)), much * smooth(.5f, .1f, light));
  }
  c = mulv(mix(c, k[0], smooth(.36f, .50f, light)), drawn.light);
  float nebula = drawn.nebula * (1 - waved(at, 0));
  if (nebula <= 0)
    return c;
  float gold = on_bar(f, way, add(mul(drawn.onward, .74f), mul(drawn.high, .67f)));
  return mix(c, mix(NEBULA_DARK, v3(1, .80f, .46f), smooth(.12f, .45f, gold)), nebula);
}

static int shows(V eye, V q) { // to the eye, and an edge also to the light from behind
  return !hidden(eye, q) && !(drawn.plain == 1 && rim_at(q) < .5f);
}

static void thin_line(Frame *f, V a, V b, float width, V c, Pen pen) {
  enum { STEPS = 24 };
  V o = in_craft(f->cam.o), A = in_craft(a), B = in_craft(b);
  float from = -1, before = 0;
  int was = 0;
  for (int i = 0; i <= STEPS; i++) {
    float u = (float)i / STEPS;
    int see = shows(o, mix(A, B, u));
    if (i && see != was) { // find the place where it goes behind
      float lo = before, hi = u;
      for (int k = 0; k < 9; k++) {
        float m = (lo + hi) / 2;
        if (shows(o, mix(A, B, m)) == was)
          lo = m;
        else
          hi = m;
      }
      if (was)
        lit_line(f, mix(a, b, from), mix(a, b, lo), width, c, pen);
      from = hi;
    } else if (!i)
      from = 0;
    was = see;
    before = u;
  }
  if (was && from < 1)
    lit_line(f, mix(a, b, from), b, width, c, pen);
}

#define PIECE 1.5f // metres: so long are the straight pieces of a part that bends

// ---- edges in the light from behind ------------------------------------------------
// Only the side of a thing that looks towards the light in the picture shines, or it would look
// like a drawing of wire. out: from the middle of the thing towards the edge.
static void edge_line(Frame *f, V a, V b, V out, float light) {
  V eye = norm(sub(f->cam.o, mix(a, b, .5f)));
  out = norm(mad(out, eye, -dot(out, eye)));
  light *= drawn.rim.strength * smooth(-.25f, .45f, dot(out, drawn.rim_side));
  if (light < .02f)
    return;
  drawn.plain = 1;
  thin_line(f, a, b, .012f, mix(drawn.rim.colour, PAPER_WHITE, .2f),
            (Pen){.min = 1.8f, .fade = 1 - .96f * light});
  drawn.plain = 0;
}

// Both sides of a long thing along its pose's Y, from y0 to y1. r: its radius; a lattice beam ends
// at the outermost of its three rods, and bends if it is slow.
static void bright_sides(Frame *f, const Pose *p, float r, float y0, float y1, int beam,
                         float slow) {
  V across = norm(cross(p->Y, sub(at(p, v3(0, .5f * (y0 + y1), 0)), f->cam.o)));
  int pieces = slow > 0 ? ceilf((y1 - y0) / PIECE) : 1;
  for (int side = -1; side <= 1; side += 2) {
    V out = mul(across, side);
    float reach = beam ? 0 : r;
    for (int i = 0; i < 3 && beam; i++)
      reach = fmaxf(reach, r * dot(out, dir(p, v3(sinf(i * 2.0944f), 0, cosf(i * 2.0944f)))));
    for (int i = 0; i < pieces; i++) {
      V a = bent(p, v3(0, lerp(y0, y1, (float)i / pieces), 0), slow),
        b = bent(p, v3(0, lerp(y0, y1, (i + 1.f) / pieces), 0), slow);
      edge_line(f, mad(at(p, a), out, reach), mad(at(p, b), out, reach), out, 1);
    }
  }
}

// The edge from a to b, where two flat sides of a thing meet that look to n and m: it shines if the
// light reaches only one of them.
static void bright_fold(Frame *f, V a, V b, V n, V m, V middle) {
  V eye = norm(sub(f->cam.o, mix(a, b, .5f)));
  float one = dot(n, drawn.rim.from), other = dot(m, drawn.rim.from);
  float seen_ = smooth(0, .15f, fmaxf(dot(n, eye), dot(m, eye)));
  edge_line(f, a, b, sub(mix(a, b, .5f), middle),
            seen_ * smooth(0, .3f, fmaxf(one, other)) * smooth(.3f, 0, fminf(one, other)));
}

static void bright_box(Frame *f, const Pose *p, V centre, V half) {
  V e[3] = {v3(half.x, 0, 0), v3(0, half.y, 0), v3(0, 0, half.z)}, axis[3] = {p->X, p->Y, p->Z};
  for (int k = 0; k < 3; k++) // the four edges along each axis
    for (int i = 0; i < 4; i++) {
      int u = (k + 1) % 3, w = (k + 2) % 3, a = i & 1 ? 1 : -1, b = i & 2 ? 1 : -1;
      V m = add(centre, add(mul(e[u], a), mul(e[w], b)));
      bright_fold(f, at(p, sub(m, e[k])), at(p, add(m, e[k])), mul(axis[u], a), mul(axis[w], b),
                  at(p, centre));
    }
}

static void bright_body(Frame *f, const Pose *p) { // its ten sides and the borders of both lids
  for (int k = 0; k < 10; k++) {
    float a = (k + .5f) * .628319f, n = k * .628319f, next = n + .628319f;
    V A = v3(sinf(a) * BODY_OUT, 0, cosf(a) * BODY_OUT), up = v3(0, BODY_HIGH, 0);
    V B = v3(sinf(a - .628319f) * BODY_OUT, 0, cosf(a - .628319f) * BODY_OUT);
    V side = dir(p, v3(sinf(n), 0, cosf(n)));
    bright_fold(f, at(p, sub(A, up)), at(p, add(A, up)), side,
                dir(p, v3(sinf(next), 0, cosf(next))), p->o);
    for (int lid = -1; lid <= 1; lid += 2)
      bright_fold(f, at(p, mad(A, up, lid)), at(p, mad(B, up, lid)), side, mul(p->Y, lid), p->o);
  }
}

static void dish_edge(Frame *f, const DishEdge *e) {
  enum { STEPS = 60 };
  const Pose *c = &drawn.craft;
  V to = norm(mad(e->from, c->Y, -dot(e->from, c->Y))), side = cross(c->Y, to), last = {0};
  drawn.plain = 2; // the edge itself throws no shadow on it
  for (int i = 0; i <= STEPS; i++) {
    float a = 2.f * i / STEPS - 1, turn = a * e->half;
    V out = add(mul(to, cosf(turn)), mul(side, sinf(turn)));
    V q = add(c->o, add(mul(c->Y, PROBE_DISH_HIGH - .018f), mul(out, DISH_R)));
    if (i)
      thin_line(f, last, q, e->thick * powf(fmaxf(1 - a * a, 0), .8f), e->colour, e->pen);
    last = q;
  }
  drawn.plain = 0;
}

// fade: how much of it is gone when it is a line
static void rod(Frame *f, const Pose *p, V a, V b, float width, int mat, int id, float fade) {
  static const int ink[] = {[PROBE_STRUT] = PROBE_PALE, [PROBE_BLACK] = PROBE_FRAME};
  V A = at(p, a), B = at(p, b), y = sub(b, a);
  float away = way_off(f->cam.o, A, B), bars = in_picture(f, width, away) / LEAST_BAR;
  if (bars >= 1) // over a bar that comes nearer the line fades away
    fade = fmaxf(fade, smooth(1, 1.9f, bars));
  fade = fmaxf(fade, 1 - smooth(9, 28, in_picture(f, len(y), away)));
  if (fade < 1)
    thin_line(f, A, B, width, line_colour(f, mix(A, B, .5f), norm(sub(B, A)), ink[mat]),
              (Pen){.min = 1.7f, .fade = fade});
  if (bars < 1)
    return;
  Pose bar = along(p, mix(a, b, .5f), y);
  float half = width / 2, l = len(y) / 2;
  Part k = part(mat, id);
  for (int i = 0; i < 4; i++) {
    float c = i % 2 ? 0 : i ? -1 : 1, s = i % 2 ? i - 2 : 0;
    V n = v3(c * half, 0, s * half), t = v3(-s * half, 0, c * half), e = v3(0, l, 0);
    V q[4] = {sub(sub(n, t), e), add(sub(n, t), e), add(add(n, t), e), sub(add(n, t), e)};
    float u = id * 1.37f, w = id * .73f + i * half * 2;
    V L[4] = {v3(u, w, 0), v3(u + 2 * l, w, 0), v3(u + 2 * l, w + 2 * half, 0),
              v3(u, w + 2 * half, 0)};
    for (int j = 0; j < 4; j++)
      q[j] = at(&bar, q[j]);
    V N = dir(&bar, v3(c, 0, s));
    tri(f, q[0], q[1], q[2], N, N, N, L[0], L[1], L[2], k);
    tri(f, q[0], q[2], q[3], N, N, N, L[0], L[2], L[3], k);
  }
}

// A three-sided lattice beam from y = 0 to long, r from its middle to each of the three rods. From
// afar its bars fade one by one, then the rods too, and one clear line is left in its middle.
static void lattice(Frame *f, const Pose *p, float r, float long_, float bay, float width, int mat,
                    int id, float slow) {
  if (long_ < .02f)
    return;
  int bays = ceilf(long_ / bay), pieces = ceilf(long_ / PIECE);
  V c[3];
  for (int i = 0; i < 3; i++)
    c[i] = v3(r * sinf(i * 2.0944f), 0, r * cosf(i * 2.0944f));
  float away = way_off(f->cam.o, p->o, at(p, v3(0, long_, 0))), wide = in_picture(f, 2 * r, away);
  float one = smooth(19, 9, wide), rods = smooth(5, 12, wide);
  for (int k = 0; k < pieces && rods > 0; k++)
    for (int i = 0; i < 3; i++) {
      V a = add(c[i], v3(0, k * PIECE, 0)), b = add(c[i], v3(0, fminf((k + 1) * PIECE, long_), 0));
      rod(f, p, bent(p, a, slow), bent(p, b, slow), width, mat, id + i, 1 - rods);
    }
  // with a darker one below it, or it would be lost before a bright planet
  int ink = mat == PROBE_STRUT ? PROBE_PALE : PROBE_FRAME;
  V dark = mulv(f->ink[ink][2], drawn.light);
  float fade = fmaxf(1 - one, .025f);
  for (int k = 0; k < 2 * pieces && one > 0; k++) {
    float y = k % pieces * PIECE;
    V a = at(p, bent(p, v3(0, y, 0), slow)),
      b = at(p, bent(p, v3(0, fminf(y + PIECE, long_), 0), slow));
    if (k < pieces)
      thin_line(f, a, b, 2.2f * r * one, mix(dark, NEBULA_DARK, drawn.nebula * (1 - waved(a, 0))),
                (Pen){.min = 4.6f * one, .fade = fmaxf(fade, .35f)});
    else
      thin_line(f, a, b, 1.1f * r * one, line_colour(f, a, norm(sub(b, a)), ink),
                (Pen){.min = 2.6f * one, .fade = fade});
  }
  for (int k = 0; k < bays; k++) {
    float a = k * bay, b = fminf(a + bay, long_);
    float pitch = in_picture(f, bay, len(sub(at(p, v3(0, a, 0)), f->cam.o)));
    fade = 1 - smooth(8, 24, pitch); // from afar they would only be a grey web
    for (int i = 0; i < 3 && fade < 1; i++) {
      int from = k % 2 ? i : (i + 1) % 3, to = k % 2 ? (i + 1) % 3 : i;
      rod(f, p, bent(p, add(c[from], v3(0, a, 0)), slow), bent(p, add(c[to], v3(0, b, 0)), slow),
          width * .7f, mat, id + 3 + i, fade);
    }
  }
}

// ---- the pieces -----------------------------------------------------------------
#define BOLD 1.7f // the strokes on the blankets are so much wider than elsewhere

// Blankets: the piece a b c d in crooked patches, each with its own tilt and way of stroking. Its
// border is straight, so that it closes with its neighbours.
static void blanket(Frame *f, const Pose *p, V a, V b, V c, V d, int across, int up, float puff,
                    int id) {
  enum { MOST = 6 };
  V q[MOST + 1][MOST + 1], n = norm(cross(sub(b, a), sub(d, a)));
  for (int j = 0; j <= up; j++)
    for (int i = 0; i <= across; i++) {
      int inner_i = i > 0 && i < across, inner_j = j > 0 && j < up;
      float u = (i + (inner_i ? .5f * (rnd(i, j, id) - .5f) : 0)) / across,
            w = (j + (inner_j ? .5f * (rnd(i, j, id + 1) - .5f) : 0)) / up;
      q[j][i] = mad(mix(mix(a, b, u), mix(d, c, u), w), n,
                    inner_i && inner_j ? puff * (.2f + rnd(i, j, id + 2)) : 0);
    }
  for (int j = 0; j < up; j++)
    for (int i = 0; i < across; i++) {
      V k[4] = {q[j][i], q[j][i + 1], q[j + 1][i + 1], q[j + 1][i]}, l[4];
      float turn = (rnd(i, j, id + 3) - .5f) * 1.1f, co = cosf(turn), si = sinf(turn);
      V u = norm(sub(b, a)), w = cross(n, u);
      for (int m = 0; m < 4; m++) {
        float x = dot(sub(k[m], a), u), y = dot(sub(k[m], a), w);
        l[m] = v3((x * co + y * si) / BOLD + id, (y * co - x * si) / BOLD + id * .73f, 0);
        k[m] = at(p, k[m]);
      }
      Part s = part(PROBE_BLANKET, id + j * MOST + i);
      V n1 = norm(cross(sub(k[1], k[0]), sub(k[2], k[0]))),
        n2 = norm(cross(sub(k[2], k[0]), sub(k[3], k[0])));
      if (dot(n1, dir(p, n)) < 0)
        n1 = mul(n1, -1);
      if (dot(n2, dir(p, n)) < 0)
        n2 = mul(n2, -1);
      tri(f, k[0], k[1], k[2], n1, n1, n1, l[0], l[1], l[2], s);
      tri(f, k[0], k[2], k[3], n2, n2, n2, l[0], l[2], l[3], s);
    }
}

static Pose side_of(const Pose *p, int k) { // the body's side k: Z out of it, X along it, Y up
  float a = k * .628319f;
  V z = v3(sinf(a), 0, cosf(a));
  return nest(p, mul(z, BODY_IN), v3(cosf(a), 0, -sinf(a)), v3(0, 1, 0), z);
}

// What stands out from the sides of the body. Its shadows on the blankets are worked out in
// in_their_shadow(), not taken from the shadow map: close by one would see the map's steps.
#define RIM_R .175f // round the record
#define BOX_OUT .064f
static const struct { int side; float wide, high; } LOUVERS[2] = {{1, .45f, .35f}, {8, .30f, .24f}};

static Part no_shadow(Part p) {
  p.flags &= ~CASTS;
  return p;
}

static void louvers(Frame *f, const Pose *p, int which, int id) {
  float wide = LOUVERS[which].wide, high = LOUVERS[which].high;
  Pose s = side_of(p, LOUVERS[which].side);
  enum { SLATS = 6 };
  float slat = high / SLATS;
  // from afar and from the side they close up: a grid of bars would make a pattern of dots
  V eye = sub(s.o, f->cam.o);
  float far = len(eye), flat = fabsf(dot(eye, s.Z)) / far;
  float open = smooth(5, 12, in_picture(f, slat, far) * smooth(.05f, .35f, flat));
  brick(f, &s, v3(0, 0, .03f), v3(wide / 2, high / 2, BOX_OUT - .03f),
        no_shadow(part(PROBE_BOX, id)));
  for (int i = 0; i < SLATS; i++) { // each leans out at its lower edge
    float y = high * ((i + .5f) / SLATS - .5f), h = slat * lerp(.70f, .5f, open), x = wide * .44f;
    float lean = .005f * open;
    V a = v3(-x, y - h * .7f, .071f + lean), b = v3(x, y - h * .7f, .071f + lean);
    V c = v3(x, y + h * .8f, .071f - lean), d = v3(-x, y + h * .8f, .071f - lean);
    sheet(f, &s, a, b, c, d, no_shadow(part(PROBE_PANEL, id + 7 + i)));
  }
}

static void body(Frame *f, const Pose *p) {
  for (int k = 0; k < 10; k++) {
    float a = (k - .5f) * .628319f, b = (k + .5f) * .628319f;
    V A = v3(sinf(a) * BODY_OUT, 0, cosf(a) * BODY_OUT),
      B = v3(sinf(b) * BODY_OUT, 0, cosf(b) * BODY_OUT), h = v3(0, BODY_HIGH, 0), i = v3(0, 0, 0);
    blanket(f, p, sub(A, h), sub(B, h), add(B, h), add(A, h), 4, 3, .04f, 100 + 40 * k);
    for (int top = -1; top <= 1; top += 2) { // lids, a little domed
      V y = mul(h, top), m = mad(y, h, top * .25f);
      V a2 = mad(m, A, .45f), b2 = mad(m, B, .45f);
      blanket(f, p, add(A, y), add(B, y), b2, a2, 2, 2, top * -.02f, 520 + 40 * k + top);
      blanket(f, p, a2, b2, add(i, m), add(i, m), 1, 1, 0, 920 + 40 * k + top);
    }
  }
  louvers(f, p, 0, 21);
  louvers(f, p, 1, 41);
  // Below: the collar that held it to its motor, and in it the round end of the tank.
  static const float collar[][2] = {{.57f, -.22f}, {.57f, -.38f}, {.51f, -.38f}, {.51f, -.25f}};
  static const float tank[][2] = {
      {0, -.57f}, {.15f, -.55f}, {.28f, -.49f}, {.37f, -.39f}, {.40f, -.27f}};
  turned(f, p, collar, COUNT(collar), 0, 40, part(PROBE_BOX, 360));
  turned(f, p, tank, COUNT(tank), .3f, 32, part(PROBE_POWER, 364));

  const V record = PROBE_RECORD_AT;
  const float R = PROBE_RECORD_R;
  // its Y is out of the side, 0 is its face
  Pose r = nest(p, record, v3(1, 0, 0), v3(0, 0, 1), v3(0, -1, 0));
  drum(f, &r, RIM_R, -.082f, -.017f, 64, no_shadow(part(PROBE_BOX, 61)));
  tube(f, &r, R, -.022f, 0, 64, no_shadow(part(PROBE_RECORD, 62)));
  // behind the hairline cracks of the face
  disc(f, &r, .15f, -.004f, 27, no_shadow(part(PROBE_RECORD, 62)));
  Part gold = no_shadow(part(PROBE_RECORD, 63));
  enum { SIDES = 96, GROOVES = 4 };
  for (int k = 0; k < GROOVES; k++) // its strokes run round it; local.z marks the face
    for (int i = 0; i < SIDES; i++) {
      float a = i * 6.28319f / SIDES, b = (i + 1) * 6.28319f / SIDES, in = R * k / GROOVES,
            out = R * (k + 1) / GROOVES;
      V u = v3(cosf(a), 0, -sinf(a)), w = v3(cosf(b), 0, -sinf(b)), n = dir(&r, v3(0, 1, 0));
      V A = at(&r, mul(u, in)), B = at(&r, mul(w, in)), C = at(&r, mul(w, out)),
        D = at(&r, mul(u, out));
      V la = v3(a * FACE_ROUND, in, 1), lb = v3(b * FACE_ROUND, in, 1),
        lc = v3(b * FACE_ROUND, out, 1), ld = v3(a * FACE_ROUND, out, 1);
      if (k)
        tri(f, A, B, C, n, n, n, la, lb, lc, gold);
      tri(f, A, C, D, n, n, n, la, lc, ld, gold);
    }
}

#define REFLECTOR_AT 2.045f // the small one before the dish: its height over the body
#define REFLECTOR_R .30f
#define DISH_STRUT .034f

// one of the six struts that hold it
static V strut_foot(int k) {
  float a = k / 2 * 2.0944f + .52f + (k % 2 ? .2f : -.2f), r = 1.05f;
  return v3(r * sinf(a), dish_y(r) + .03f, r * cosf(a));
}
static V strut_head(int k) {
  float a = k / 2 * 2.0944f + .52f + (k % 2 ? .1f : -.1f);
  return v3(.27f * sinf(a), 2.05f, .27f * cosf(a));
}

static V along_light(V q) { return v3(dot(q, drawn.right), dot(q, drawn.up), dot(q, drawn.sun)); }

// What stands before the dish, as seen from the sun: the struts, the horn on top, the feed.
static void set_shades(const Frame *f) {
  drawn.sun = in_craft(add(drawn.craft.o, f->sun));
  drawn.right = norm(cross(fabsf(drawn.sun.y) < .99f ? v3(0, 1, 0) : v3(1, 0, 0), drawn.sun));
  drawn.up = cross(drawn.sun, drawn.right);
  for (int k = 0; k < 6; k++) {
    drawn.before[k].a = along_light(strut_foot(k));
    drawn.before[k].b = along_light(strut_head(k));
    drawn.before[k].wide_a = drawn.before[k].wide_b = DISH_STRUT * .55f;
  }
  drawn.before[6].a = along_light(v3(0, 2.10f, 0));
  drawn.before[6].b = along_light(v3(0, 2.36f, 0));
  drawn.before[6].wide_a = .05f, drawn.before[6].wide_b = .11f;
  drawn.before[7].a = along_light(v3(0, DISH_LOW, 0));
  drawn.before[7].b = along_light(v3(0, 1.13f, 0));
  drawn.before[7].wide_a = .20f, drawn.before[7].wide_b = .11f;
}

static void dish(Frame *f, const Pose *p) {
  enum { ZONES = 4, RINGS = 4, SIDES = 72 };
  static const float zone[ZONES + 1] = {0, .42f, .92f, 1.40f, DISH_R};
  Pose q = nest(p, v3(0, 0, 0), v3(.6f, 0, -.8f), v3(0, 1, 0), v3(.8f, 0, .6f));
  for (int back = 0; back < 2; back++)
    for (int z = 0; z < ZONES; z++) { // strokes keep their length within a zone
      float rim[RINGS + 1][2];
      for (int i = 0; i <= RINGS; i++) {
        float r = lerp(zone[z], zone[z + 1], (float)i / RINGS);
        rim[i][0] = r;
        rim[i][1] = dish_y(r) - back * .035f;
      }
      turned(f, &q, rim, RINGS + 1, lerp(zone[z], zone[z + 1], .6f), SIDES,
             part(PROBE_DISH, 64 + 16 * back + z));
    }
  tube(f, &q, DISH_R, dish_y(DISH_R) - .036f, dish_y(DISH_R), SIDES,
       part(PROBE_PANEL, DISH_EDGE));

  static const float feed[][2] = {
      {.20f, .72f}, {.17f, .92f}, {.11f, 1.10f}, {.11f, 1.16f}, {0, 1.16f}};
  turned(f, p, feed, COUNT(feed), .15f, 20, part(PROBE_DISH, 84));
  static const float reflector[][2] = {
      {0, 1.99f}, {.16f, 2.00f}, {REFLECTOR_R, 2.04f}, {REFLECTOR_R, 2.07f}, {.10f, 2.11f},
      {0, 2.11f}};
  turned(f, p, reflector, COUNT(reflector), .2f, 28, part(PROBE_DISH, 85));
  static const float horn[][2] = {{.05f, 2.10f}, {.05f, 2.24f}, {.12f, 2.38f}, {0, 2.34f}};
  turned(f, p, horn, COUNT(horn), .08f, 16, part(PROBE_DISH, 86));
  for (int k = 0; k < 6; k++)
    rod(f, p, strut_foot(k), strut_head(k), DISH_STRUT, PROBE_STRUT, 90 + k, 0);

  const float low = RING_LOW, high = RING_HIGH; // the ring it stands on
  tube(f, p, RING_OUT, low, high, 48, part(PROBE_BLACK, 110));
  tube(f, p, RING_IN, low, high, 48, part(PROBE_BLACK, 111));
  turned(f, p, (const float[][2]){{RING_IN, low}, {RING_OUT, low}}, 2, .9f, 48,
         part(PROBE_BLACK, 112));
  drawn.shaded = 1;
  for (int k = 0; k < 10; k++) {
    float a = (k + .5f) * .628319f, b = (k / 2 * 2 + 1) * .628319f;
    rod(f, p, v3(RING_IN * sinf(a), BODY_HIGH - .01f, RING_IN * cosf(a)),
        v3(.90f * sinf(b), low + .02f, .90f * cosf(b)), .045f, PROBE_BLACK, 113 + k, 0);
  }
  drawn.shaded = 0;
}

// An arm that swings down about its hinge. Its Y runs out along the arm; side is where that is.
static Pose arm(const Pose *p, V hinge, float side, float open) {
  float a = (1 - clamp(open, 0, 1.1f)) * 1.5708f, c = cosf(a), s = sinf(a);
  return nest(p, hinge, v3(side * s, c, 0), v3(side * c, -s, 0), v3(0, 0, 1));
}

static void power_arm(Frame *f, const Pose *p, float open) {
  Pose a = arm(p, POWER_HINGE, -1, open); // a's X is up when it is out
  static const V foot[4] = {
      {.17f, -.1f, .24f}, {.17f, -.1f, -.24f}, {-.17f, -.1f, -.24f}, {-.17f, -.1f, .24f}};
  for (int i = 0; i < 4; i++) {
    V b = foot[i], t = v3(b.x * .75f, .86f, b.z * .5f), next = foot[(i + 1) % 4];
    rod(f, &a, b, t, .04f, PROBE_STRUT, 130 + i, 0);
    rod(f, &a, t, v3(next.x * .75f, .86f, next.z * .5f), .035f, PROBE_STRUT, 134 + i, 0);
    rod(f, &a, b, v3(next.x * .75f, .86f, next.z * .5f), .025f, PROBE_STRUT, 138 + i, 0);
  }
  for (int k = 0; k < 3; k++) {
    float y = .90f + k * .545f;
    Pose g = moved(&a, v3(0, y, 0));
    static const float can[][2] = {
        {0, 0}, {.17f, 0}, {.205f, .03f}, {.205f, .48f}, {.17f, .51f}, {0, .51f}};
    turned(f, &g, can, COUNT(can), 0, 28, part(PROBE_POWER, 150 + k));
    tube(f, &g, .10f, .50f, .56f, 14, part(PROBE_BLACK, 153 + k));
    // from afar the fins would only make the outline crumble, so they sink into the can
    float fins = smooth(4, 9, in_picture(f, .13f, len(sub(g.o, f->cam.o))));
    for (int i = 0; i < 6 && fins > 0; i++) {
      float t = i * 1.0472f + .3f, c = cosf(t), s = sinf(t);
      Pose fin = nest(&g, v3(0, 0, 0), v3(c, 0, s), v3(0, 1, 0), v3(-s, 0, c));
      brick(f, &fin, v3(.125f + .130f * fins, .255f, 0), v3(.065f, .235f, .013f),
            part(PROBE_POWER, 160 + 8 * i));
      V eye = norm(sub(f->cam.o, g.o)); // the can hides the fins behind it
      float edge = .205f + .115f * fins, seen_ = smooth(-.8f, -.6f, dot(fin.X, eye));
      edge_line(f, at(&fin, v3(edge, .03f, 0)), at(&fin, v3(edge, .48f, 0)), fin.X,
                seen_ * smooth(-.05f, .25f, dot(fin.X, drawn.rim.from)));
    }
  }
  Pose e = moved(&a, v3(0, .90f + 3 * .545f, 0));
  static const float end[][2] = {{.13f, -.04f}, {.12f, .03f}, {.07f, .08f}, {0, .095f}};
  turned(f, &e, end, COUNT(end), .1f, 20, part(PROBE_STRUT, 157));
}

// The end of the science arm; the post's axis is its Y, and its Z is where the cameras look at rest
static Pose arm_end(const Pose *p, float open) {
  Pose a = arm(p, ARM_HINGE, 1, open);
  float roll = (1 - clamp(open, 0, 1)) * 3.14159f, c = cosf(roll), s = sinf(roll);
  // folded, the arm is rolled half round, so that the platform hangs on its outer side
  V Y = v3(c, 0, s), Z = v3(-s, 0, c);
  return nest(&a, v3(0, 0, 0), v3(0, 1, 0), Y, Z);
}

static void cameras(Frame *f, const Pose *p, float turn) { // p: the end of the arm
  float c = cosf(turn), s = sinf(turn);
  Pose t = nest(p, v3(ARM_LONG, -.51f, 0), v3(c, 0, -s), v3(0, 1, 0), v3(s, 0, c));
  brick(f, &t, v3(0, -.05f, 0), v3(.20f, .16f, .16f), part(PROBE_BOX, 250));
  Pose narrow = along(&t, v3(.24f, .22f, -.42f), v3(0, 0, 1)),
       wide = along(&t, v3(-.12f, .26f, -.18f), v3(0, 0, 1));
  drum(f, &narrow, .125f, 0, .84f, 22, part(PROBE_STRUT, 256));
  tube(f, &narrow, .14f, .80f, 1.0f, 22, part(PROBE_PANEL, 257));
  disc(f, &narrow, .11f, .845f, 22, part(PROBE_BLACK, 258));
  drum(f, &wide, .10f, 0, .46f, 18, part(PROBE_STRUT, 259));
  tube(f, &wide, .115f, .44f, .56f, 18, part(PROBE_PANEL, 260));
  disc(f, &wide, .09f, .465f, 18, part(PROBE_BLACK, 261));
  Pose glass = along(&t, v3(-.20f, -.24f, .10f), v3(0, 0, 1));
  static const float bowl[][2] = {{0, .06f}, {.12f, .08f}, {.25f, .15f}, {.265f, .15f}};
  turned(f, &glass, bowl, COUNT(bowl), .17f, 32, part(PROBE_MIRROR, 262));
  static const float shell[][2] = {{0, -.24f}, {.15f, -.24f}, {.17f, .02f}, {.265f, .15f}};
  turned(f, &glass, shell, COUNT(shell), 0, 32, part(PROBE_BOX, 263));
  drum(f, &glass, .035f, .05f, .10f, 12, part(PROBE_BLACK, 264));
  brick(f, &t, v3(.25f, -.20f, .06f), v3(.10f, .13f, .24f), part(PROBE_BOX, 266));
  brick(f, &t, v3(.06f, -.40f, -.04f), v3(.13f, .08f, .15f), part(PROBE_BOX, 272));
  bright_sides(f, &narrow, .13f, 0, 1, 0, 0);
  bright_sides(f, &wide, .105f, 0, .56f, 0, 0);
  bright_box(f, &t, v3(0, -.05f, 0), v3(.20f, .16f, .16f));
  bright_box(f, &t, v3(.25f, -.20f, .06f), v3(.10f, .13f, .24f));
}

static void science_arm(Frame *f, const Pose *p, const Probe *q) {
  Pose a = arm_end(p, q->science);
  Pose beam = nest(&a, v3(0, 0, 0), v3(0, 1, 0), norm(v3(ARM_LONG, .12f, 0)), v3(0, 0, 1));
  lattice(f, &beam, .105f, ARM_LONG, .25f, .026f, PROBE_BLACK, 210, ARM_SLOW);
  bright_sides(f, &beam, .105f, 0, ARM_LONG, 1, ARM_SLOW);
  float braced = smooth(.85f, 1, q->science); // braces reach out from the body to the open arm
  for (int i = -1; i <= 1 && braced > 0; i += 2) {
    V foot = v3(.80f, BODY_HIGH, i * .30f), head = v3(1.62f, .64f, i * .05f);
    head = in_craft(trailing(at(p, head), a.o, ARM_SLOW * (head.x - ARM_HINGE.x)));
    rod(f, p, foot, mix(foot, head, braced), .035f, PROBE_BLACK, 220 + i, 0);
  }

  Pose near = turned_late(a, a.o, ARM_SLOW * 1.2f), far = turned_late(a, a.o, ARM_SLOW * 1.9f),
       end = turned_late(a, a.o, ARM_SLOW * ARM_LONG);
  brick(f, &near, v3(1.2f, .22f, 0), v3(.13f, .09f, .11f), part(PROBE_BOX, 230));
  bright_box(f, &near, v3(1.2f, .22f, 0), v3(.13f, .09f, .11f));
  for (int i = 0; i < 2; i++) {
    Pose t = along(&near, v3(1.13f + .14f * i, .26f, .06f), v3(i ? .35f : -.2f, .35f, 1));
    drum(f, &t, .05f, 0, .20f, 14, part(PROBE_STRUT, 236 + i));
  }
  Pose plasma = along(&far, v3(1.9f, -.02f, 0), v3(.2f, .55f, .8f));
  static const float cup[][2] = {{0, -.13f}, {.13f, -.10f}, {.19f, .02f}, {.10f, .15f}, {0, .15f}};
  turned(f, &plasma, cup, COUNT(cup), 0, 6, part(PROBE_BOX, 240));
  rod(f, &end, v3(ARM_LONG, .22f, 0), v3(ARM_LONG, -.98f, 0), .06f, PROBE_STRUT, 244, 0);
  cameras(f, &end, q->turn);
}

static void mast(Frame *f, const Pose *p, float out) {
  Pose m = along(p, MAST_FOOT, MAST);
  drum(f, &m, .17f, 0, CANISTER, 20, part(PROBE_POWER, 280));
  Pose l = moved(&m, v3(0, CANISTER, 0));
  float long_ = MAST_LONG * clamp(out, 0, 1);
  lattice(f, &l, .16f, long_, .30f, .020f, PROBE_STRUT, 290, MAST_SLOW);
  bright_sides(f, &m, .17f, 0, CANISTER, 0, 0);
  bright_sides(f, &l, .16f, 0, long_, 1, MAST_SLOW);
  for (int i = 0; i < 2; i++) { // the sensor at three fifths rides on the growing mast
    float y = long_ * (i ? 1 : .6f);
    Pose here = turned_late(moved(&l, v3(0, y, 0)), l.o, MAST_SLOW * y);
    brick(f, &here, v3(0, .06f, 0), v3(.12f, .09f, .12f), part(PROBE_PANEL, 300 + 6 * i));
  }
}

static void whips(Frame *f, const Pose *p, float out) {
  const float a = 1 / sqrtf(2);
  // m halves the right angle between the two, d lies across it
  V m = norm(v3(-.62f, -1.22f, 1.14f)), d = v3(-.82f, .38f, -.04f), foot = v3(-.60f, -.26f, .66f);
  d = norm(mad(d, m, -dot(d, m)));
  brick(f, p, foot, v3(.07f, .07f, .07f), part(PROBE_BOX, 310));
  // when the camera looks far past us through a narrow view, they get thin and are gone
  float near = smooth(6.5f, 4.2f, f->cam.f / f->cam.cy);
  for (int i = -1; i <= 1; i += 2) {
    Pose w = along(p, foot, add(mul(m, a), mul(d, i * a)));
    float long_ = 10 * fminf(out, 1), away = way_off(f->cam.o, w.o, at(&w, v3(0, long_, 0)));
    // from afar they fade away: as faint lines they would look like legs
    float shown = near * smooth(12, 40, in_picture(f, .7f, away));
    for (float y = 0; y < long_ && shown > 0; y += PIECE) {
      V a = bent(&w, v3(0, y, 0), WHIP_SLOW), b = v3(0, fminf(y + PIECE, long_), 0);
      rod(f, &w, a, bent(&w, b, WHIP_SLOW), .016f * near, PROBE_STRUT, 318 + i, 1 - shown);
    }
  }
}

static void feet(Frame *f, const Pose *p) {
  for (int k = 0; k < 3; k++) {
    float a = k * 2.0944f + 2.62f;
    V foot = v3(.62f * sinf(a), -1.27f, .62f * cosf(a));
    // from afar they go with the legs, see rod(): alone they would be three dots
    float wide = .08f * smooth(14, 28, in_picture(f, 1.1f, len(sub(at(p, foot), f->cam.o))));
    for (int i = -1; i <= 1; i += 2) {
      float b = a + i * .5f;
      rod(f, p, v3(.80f * sinf(b), -BODY_HIGH + .02f, .80f * cosf(b)), foot, .045f, PROBE_BLACK,
          330 + 2 * k + i, 0);
    }
    Pose q = moved(p, foot);
    if (wide > 0)
      drum(f, &q, wide, -.03f, .03f, 14, part(PROBE_BLACK, 340 + k));
  }
  Pose plate = along(p, v3(-.05f, -.62f, -.66f), v3(-.25f, .30f, -.90f)); // its Y out of it
  brick(f, &plate, v3(0, 0, 0), v3(.30f, .015f, .20f), part(PROBE_PANEL, 350));
  for (int i = -1; i <= 1; i += 2)
    rod(f, p, v3(-.05f + i * .16f, -BODY_HIGH + .02f, -.60f), v3(-.05f + i * .16f, -.52f, -.63f),
        .03f, PROBE_BLACK, 357 + i, 0);
}

// ---- the engraving on the record ----------------------------------------------------
static float off_line(float x, float y, float ax, float ay, float bx, float by) {
  float dx = bx - ax, dy = by - ay;
  float u = clamp(((x - ax) * dx + (y - ay) * dy) / (dx * dx + dy * dy), 0, 1);
  return hypotf(x - ax - u * dx, y - ay - u * dy);
}

static float off_circle(float x, float y, float cx, float cy, float r) {
  return fabsf(hypotf(x - cx, y - cy) - r);
}
static float off_frame(float x, float y, float cx, float cy, float w, float h) { // half sizes
  float a = fabsf(x - cx) - w, b = fabsf(y - cy) - h;
  return a > 0 || b > 0 ? hypotf(fmaxf(a, 0), fmaxf(b, 0)) : -fmaxf(a, b);
}

// The engraving on the record, after the idea of the real cover. Its middle: how far x, y is from
// the nearest bold line; *fine: from the nearest of the small ones. The disc's radius is 1.
static float drawing(float x, float y, float *fine) {
  // the record from above, and the needle on it
  float d = off_circle(x, y, -.40f, .40f, .31f), e = 9;
  d = fminf(d, hypotf(x + .40f, y - .40f) - .035f);
  e = fminf(e, off_circle(x, y, -.40f, .40f, .13f));
  d = fminf(d, off_line(x, y, -.03f, .74f, -.24f, .50f));
  d = fminf(d, hypotf(x + .03f, y - .74f) - .025f);
  // three rows of waves in frames, each quicker than the one before
  for (int i = 0; i < 3; i++) {
    float cy = .53f - .20f * i, w = .26f + .045f * i, cx = .10f + w;
    d = fminf(d, off_frame(x, y, cx, cy, w, .070f));
    if (fabsf(x - cx) < w - .03f) {
      const float high = .036f;
      float k = 22 + 16 * i, a = (x - cx) * k, steep = high * k * cosf(a);
      e = fminf(e, fabsf(y - cy - high * sinf(a)) / sqrtf(1 + steep * steep));
    }
  }
  // a star of rays of different lengths, each with a small tick across it
  const float sx = -.33f, sy = -.36f;
  for (int i = 0; i < 14; i++) {
    float a = (i + .5f * (rnd(i, 1, 7) - .5f)) * .448799f, c = cosf(a), s = sinf(a);
    float most = i % 2 ? .24f : .40f, l = most * (.72f + .28f * rnd(i, 2, 7)), t = l * .78f;
    d = fminf(d, off_line(x, y, sx, sy, sx + l * c, sy + l * s));
    e = fminf(e, off_line(x, y, sx + t * c - .028f * s, sy + t * s + .028f * c,
                          sx + t * c + .028f * s, sy + t * s - .028f * c));
  }
  // two circles joined by a line
  for (int i = 0; i < 2; i++) {
    d = fminf(d, off_circle(x, y, .30f + .34f * i, -.42f, .10f));
    e = fminf(e, hypotf(x - .30f - .34f * i, y + .42f) - .012f);
  }
  d = fminf(d, off_line(x, y, .40f, -.42f, .54f, -.42f));
  *fine = e;
  return d;
}

// Round its rim stands who made the film, in letters of plain strokes, as an engraver's machine
// cuts them. A letter is 1 high. A stroke with a radius r is the arc round x, y from the angle a to
// b, in degrees against the clock; one without is the line from x, y to a, b.
typedef struct { float x, y, a, b, r; } LetterStroke;
typedef struct { float wide; int strokes; LetterStroke stroke[6]; } Letter;
static const Letter letter[] = {
    {.72f, 3, {{.40f, .60f, 36, 180, .40f}, {0, .60f, 0, .40f, 0}, {.40f, .40f, 180, 324, .40f}}},
    {.65f, 5, {{0, 0, 0, 1, 0}, {0, 1, .37f, 1, 0}, {.37f, .735f, -90, 90, .265f},
               {.37f, .47f, 0, .47f, 0}, {.35f, .47f, .65f, 0, 0}}},
    {.54f, 4, {{0, 0, 0, 1, 0}, {0, 1, .54f, 1, 0}, {0, .52f, .46f, .52f, 0}, {0, 0, .54f, 0, 0}}},
    {.78f, 3, {{0, 0, .39f, 1, 0}, {.39f, 1, .78f, 0, 0}, {.13f, .33f, .65f, .33f, 0}}},
    {.68f, 2, {{0, 1, .68f, 1, 0}, {.34f, 1, .34f, 0, 0}}},
    {.71f, 4, {{0, 0, 0, 1, 0}, {0, 1, .21f, 1, 0}, {.21f, .50f, -90, 90, .50f},
               {.21f, 0, 0, 0, 0}}},
    {.62f, 6, {{0, 0, 0, 1, 0}, {0, 1, .35f, 1, 0}, {.35f, .755f, -90, 90, .245f},
               {0, .51f, .365f, .51f, 0}, {.365f, .255f, -90, 90, .255f}, {.365f, 0, 0, 0, 0}}},
    {.74f, 3, {{0, 1, .37f, .46f, 0}, {.74f, 1, .37f, .46f, 0}, {.37f, .46f, .37f, 0, 0}}},
    {.50f, 2, {{.50f, 1, .50f, .25f, 0}, {.25f, .25f, 180, 360, .25f}}},
    {.56f, 2, {{.28f, .74f, 25, 270, .26f}, {.28f, .24f, -155, 90, .24f}}},
    {.80f, 4, {{.40f, .60f, 0, 180, .40f}, {0, .60f, 0, .40f, 0}, {.40f, .40f, 180, 360, .40f},
               {.80f, .40f, .80f, .60f, 0}}},
    {.70f, 3, {{0, 0, 0, 1, 0}, {0, 1, .70f, 0, 0}, {.70f, 0, .70f, 1, 0}}},
    {1.02f, 4, {{0, 1, .27f, 0, 0}, {.27f, 0, .51f, .80f, 0}, {.51f, .80f, .75f, 0, 0},
                {.75f, 0, 1.02f, 1, 0}}}}; // C R E A T D B Y J S O N W
static const int name[] = {0, 1, 2, 3, 4, 2, 5, -1, 6, 7, -1, 8, 3, 9, 10, 11, -1, 12};
#define NAME_AT .9687f  // the middle of the line is at the top as the camera passes at T 187.5
#define NAME_HIGH .145f
#define NAME_RIM .840f  // the middle of the letters
#define NAME_GAP .23f   // between two letters, in heights
#define NAME_SPACE .30f // between words, besides two gaps
#define WEDGE 2.36f     // light lies on the grooves here, just before the name
#define RIM_FROM .735f  // the band of the rim lies between two lines
#define RIM_TO .945f

static float name_wide(void) { // in heights
  float wide = -NAME_GAP;
  for (int i = 0; i < COUNT(name); i++)
    wide += NAME_GAP + (name[i] < 0 ? NAME_SPACE : letter[name[i]].wide);
  return wide;
}

static float off_letter(int k, float x, float y) {
  float d = 9;
  for (int i = 0; i < letter[k].strokes; i++) {
    LetterStroke l = letter[k].stroke[i];
    if (l.r <= 0) {
      d = fminf(d, off_line(x, y, l.x, l.y, l.a, l.b));
      continue;
    }
    float dx = x - l.x, dy = y - l.y, a = l.a * .0174533f, b = l.b * .0174533f, w = atan2f(dy, dx);
    if (w < a)
      w += TURN;
    float ends = fminf(hypotf(dx - l.r * cosf(a), dy - l.r * sinf(a)),
                       hypotf(dx - l.r * cosf(b), dy - l.r * sinf(b)));
    d = fminf(d, w <= b ? fabsf(hypotf(dx, dy) - l.r) : ends);
  }
  return d;
}

// The rim at the angle a, clockwise from the middle of the name. How far r, a is from the nearest
// letter; *fine: from the nearest of the marks that fill the rest, bars and dashes as on the real
// cover, where they are ones and noughts. Here too: they spell ONDA.
static float off_name(float r, float a, float wide, float *fine) {
  float x = a * NAME_RIM / NAME_HIGH + .5f * wide, y = (r - NAME_RIM) / NAME_HIGH + .5f, d = 9;
  for (int i = 0; i < COUNT(name); i++) {
    float w = name[i] < 0 ? NAME_SPACE : letter[name[i]].wide;
    if (name[i] >= 0 && x > -.2f && x < w + .2f)
      d = fminf(d, off_letter(name[i], x, y));
    x -= w + NAME_GAP;
  }
  static const int word[] = {79, 78, 68, 65};
  enum { MARKS = 32 };
  float half = .5f * wide * NAME_HIGH / NAME_RIM, step = (TURN - 2 * half) / (MARKS + 1);
  float along = (a < 0 ? a + TURN : a) - half - .5f * step;
  int k = floori(along / step);
  *fine = 9;
  if (k >= 0 && k < MARKS) {
    float off = (along - (k + .5f) * step) * NAME_RIM, up = r - NAME_RIM;
    int one = word[k / 8] >> (7 - k % 8) & 1;
    *fine = one ? hypotf(off, fmaxf(fabsf(up) - .042f, 0))
                : hypotf(up, fmaxf(fabsf(off) - .024f, 0));
  }
  return d * NAME_HIGH;
}

// ---- the whole ------------------------------------------------------------------
Probe probe_at(V o, V axis, V science) {
  V Y = norm(axis), X = norm(mad(science, Y, -dot(science, Y)));
  // the engine's x, y, z are left-handed, the craft's are right-handed
  return (Probe){.o = o, .X = X, .Y = Y, .Z = cross(Y, X),
                 .power = 1, .science = 1, .mast = 1, .whips = 1, .turn = -.5f};
}

// The small shadow map lies round the craft. One point of it must not be finer than a pixel, or
// flat light makes a pattern of dots; it grows in steps of two, where nobody can see the change.
static void take_shadows(Frame *f, V o) {
  const float half = 3.9f, point = half / 1024; // metres; this one still holds both arms
  float pixel = len(sub(f->cam.o, o)) / f->cam.f;
  f->shadows = 1;
  f->shadow_at = o;
  f->shadow_size = ldexpf(half, clamp(ceilf(log2f(pixel / point)), 0, 9));
}

static Pose pose_of(const Probe *p) { return (Pose){p->o, p->X, p->Y, p->Z}; }

void probe(Frame *f, const Probe *p) {
  Pose c = pose_of(p);
  drawn.craft = c;
  drawn.gleam = p->gleam;
  drawn.plays = p->plays;
  drawn.shines = p->shines;
  drawn.name = p->name;
  drawn.name_wide = name_wide();
  drawn.night = p->night;
  set_then();
  drawn.used = p->used;
  drawn.rim = p->rim;
  drawn.rim_in = in_craft(add(c.o, p->rim.from));
  V eye = norm(sub(f->cam.o, c.o)), side = mad(p->rim.from, eye, -dot(p->rim.from, eye));
  drawn.rim_side = mul(side, 1 / fmaxf(len(side), .12f)); // short: it comes from right behind
  drawn.light = p->light.x > 0 ? p->light : v3(1, 1, 1);
  drawn.nebula = p->nebula;
  drawn.onward = space_dir(0, 0);
  drawn.high = space_dir(0, 90);
  drawn.star = p->star;
  drawn.star_in = in_craft(add(c.o, p->star));
  drawn.cool = dir(&c, norm(v3(-.92f, .30f, 0)));
  drawn.near = p->near;
  drawn.gold = p->gold;
  drawn.wave = p->wave;
  drawn.waved = p->waved;
  drawn.glows = glows_now(f, drawn.glow);
  drawn.pixels = f->cam.f / fmaxf(len(sub(f->cam.o, at(&c, PROBE_RECORD_AT))), .1f);
  take_shadows(f, c.o);
  set_shades(f);
  body(f, &c);
  dish(f, &c);
  for (int i = 0; i < p->edges; i++)
    dish_edge(f, &p->edge[i]);
  bright_body(f, &c);
  power_arm(f, &c, p->power);
  science_arm(f, &c, p);
  feet(f, &c);
  mast(f, &c, p->mast);
  whips(f, &c, p->whips);
}

ProbePlaces probe_places(const Probe *p) {
  Pose c = pose_of(p);
  float a = WEDGE - p->plays, r = NAME_RIM * PROBE_RECORD_R;
  V light = at(&c, add(PROBE_RECORD_AT, v3(r * cosf(a), r * sinf(a), .004f)));
  return (ProbePlaces){at(&c, PROBE_RECORD_AT), light};
}

// ---- paint ----------------------------------------------------------------------
// Gold in the sun: deep until it gleams. Gold in the shade too, only darker.
static V record_colour(const V *ink, const Spot *s, int tone, float gleam) {
  V c = tone ? ink[2] : mix(ink[1], ink[0], gleam);
  V line = mix(mul(ink[2], .62f), mul(ink[2], .80f), tone ? 0 : gleam);
  if (s->local.z < .5f)
    return tone ? mul(c, .86f) : mix(ink[2], ink[1], gleam);
  float a = s->local.x / FACE_ROUND, r = s->local.y / PROBE_RECORD_R;
  float px = drawn.pixels * PROBE_RECORD_R, near = smooth(60, 200, px);
  int rim = r > RIM_FROM && r < RIM_TO;
  if (!tone && r < RIM_FROM) { // two bright wedges, as light lies on grooves
    float wedge = cosf(2 * (a - WEDGE + drawn.plays)) + .30f * s->jn;
    if (wedge > .80f)
      c = mix(c, v3(1, .92f, .48f), .7f * gleam + .15f);
    else if (wedge < -.45f || s->jn > .36f)
      c = mix(c, ink[1], .34f);
  }
  if (rim) // its rim is of a deeper gold
    c = mix(c, line, .42f);
  // Where the light has been, going round with the clock, the name stays bright.
  float behind = WEDGE - a;
  behind -= TURN * floorf(behind / TURN);
  float since = drawn.plays - behind; // radians since it was here; below 0 it has not come yet
  if (drawn.shines > 0 && r > RIM_FROM) { // the light: a bright head, and a tail that gets darker
    float off = since + (since > TURN / 2 ? -TURN : since < -TURN / 2 ? TURN : 0) + .44f * s->jn;
    float step = off + .76f * (1 - drawn.shines); // it goes out from its tail to its head
    if (off > -.24f && step < .52f)
      c = fabsf(step) < .13f ? v3(1, .97f, .78f) : step < .33f ? v3(1, .88f, .42f) : ink[0];
  }
  // the lines are as wide as the picture allows: too small to be seen they fade away
  float x = r * cosf(a), y = r * sinf(a), fine, letters = 9, d;
  if (r < RIM_FROM - .02f) {
    d = drawing(x / .77f, y / .77f, &fine) * .77f;
    fine *= .77f;
  } else {
    float from = NAME_AT - a;
    from -= TURN * floorf(from / TURN + .5f);
    letters = off_name(r, from, drawn.name_wide, &fine);
    d = fminf(fabsf(r - RIM_FROM), fabsf(r - RIM_TO));
  }
  float bold = clamp((.0095f - d) * px + .5f, 0, 1) * smooth(16, 40, px);
  float small = clamp((.0070f - fine) * px + .5f, 0, 1) * smooth(45, 90, px);
  c = mix(c, line, fmaxf(bold, small));
  if (letters > .05f)
    return c;
  float cut = clamp((.0125f - letters) * px + .5f, 0, 1) * smooth(30, 70, px);
  float lit = since > 0 ? drawn.name : 0, edge = clamp((.0225f - letters) * px + .5f, 0, 1);
  c = mix(c, v3(.34f, .15f, .10f), edge * lit * near);
  return mix(c, mix(line, v3(1, .985f, .90f), lit), cut);
}

// Does the record or a panel stand between this place on a blanket and the sun?
static int in_their_shadow(V p, V sun) {
  const V r = PROBE_RECORD_AT;
  V q = in_craft(p), u = in_craft(add(drawn.craft.o, sun));
  for (int i = 0; i < 2; i++) { // the rim, then the record on it
    float t = (r.z - (i ? 0 : .017f) - q.z) / u.z, R = i ? PROBE_RECORD_R : RIM_R;
    if (u.z > 0 && t > 0 && off_line(r.x, r.y, q.x, q.y, q.x + t * u.x, q.y + t * u.y) < R)
      return 1;
  }
  for (int i = 0; i < 2; i++) {
    float a = LOUVERS[i].side * .628319f, c = cosf(a), s = sinf(a);
    float from[3] = {q.x * c - q.z * s, q.y, q.x * s + q.z * c - BODY_IN},
          go[3] = {u.x * c - u.z * s, u.y, u.x * s + u.z * c},
          low[3] = {-LOUVERS[i].wide / 2, -LOUVERS[i].high / 2, 0},
          high[3] = {LOUVERS[i].wide / 2, LOUVERS[i].high / 2, BOX_OUT}, in = 0, out = 9;
    for (int k = 0; k < 3; k++) {
      float w = fabsf(go[k]) > 1e-6f ? 1 / go[k] : 1e6f;
      float t0 = (low[k] - from[k]) * w, t1 = (high[k] - from[k]) * w;
      in = fmaxf(in, fminf(t0, t1));
      out = fminf(out, fmaxf(t0, t1));
    }
    if (in < out)
      return 1;
  }
  return 0;
}

// 0..1: how much of the place q in the dish lies in the shadow of what stands before it. This is
// worked out and not taken from the shadow map: there thin struts fall apart into dots. px: pixels
// to a metre.
static float shade_in_dish(V q, float px) {
  V at = along_light(q);
  float dark = 0, least = .6f / px;
  for (int i = 0; i < BEFORE_DISH; i++) {
    V a = drawn.before[i].a, way = sub(drawn.before[i].b, a);
    float x = at.x - a.x, y = at.y - a.y;
    float u = clamp((x * way.x + y * way.y) / (way.x * way.x + way.y * way.y + 1e-6f), 0, 1);
    float half = lerp(drawn.before[i].wide_a, drawn.before[i].wide_b, u);
    float off = hypotf(x - u * way.x, y - u * way.y) - fmaxf(half, least);
    if (a.z + u * way.z > at.z + .01f)
      dark = fmaxf(dark, clamp(.5f - off * px, 0, 1) * fminf(half / least, 1));
  }
  if (drawn.sun.y > .1f) { // the small reflector is a flat disc
    float up = (REFLECTOR_AT - q.y) / drawn.sun.y;
    float off = hypotf(q.x + up * drawn.sun.x, q.z + up * drawn.sun.z) - REFLECTOR_R;
    dark = fmaxf(dark, clamp(.5f - off * px, 0, 1));
  }
  return dark;
}

// What the sun does not reach takes the colour of a world that stands large in the sky, in steps
// with the hard ends of strokes. shade: the colour there without it; lit: in full light, a little
// paler on the dark parts, or it would not be seen on them.
static V in_the_glow(V shade, V lit, const Spot *s, float much) {
  lit = mix(lit, PAPER_WHITE, .2f);
  for (int i = 0; i < drawn.glows; i++) {
    const Glow *g = &drawn.glow[i];
    float faces = (dot(s->n, g->to) + g->wide) / (1 + g->wide) + .14f * s->jn;
    float step = faces > .66f ? 1 : faces > .30f ? .72f : g->rest, strong = g->strength;
    if (g->strokes)
      step = faces > .30f, strong = smooth(0, .15f, 1.15f * strong - .5f - s->jn);
    shade = mix(shade, mulv(lit, mul(g->colour, .92f)), much * step * strong);
  }
  return shade;
}

// What one sees of its make when it is near: the seams between its twelve pieces and round its
// middle, and in front the feet of the struts, each on a small plate, and the window through which
// a sensor looks for the sun. c: the colour there; px: pixels to a metre.
static V dish_marks(V c, V q, float px, int back) {
  const float piece = TURN / 12, middle = .46f, border = DISH_R - .065f;
  float r = hypotf(q.x, q.z), a = atan2f(q.x, q.z), wide = back ? .011f : .0065f;
  float seam = r > middle ? r * fabsf(sinf(a - piece * floorf(a / piece + .5f))) : 9;
  seam = fminf(seam, fminf(fabsf(r - middle), fabsf(r - border)));
  V line = mulv(c, v3(.62f, .54f, .76f));
  c = mix(c, line, clamp((wide - seam) * px + .5f, 0, 1) * smooth(.7f, 2, wide * px) * .55f);
  if (back || px < 60)
    return c;
  float near = smooth(60, 120, px);
  for (int k = 0; k < 6; k++) {
    V foot = strut_foot(k);
    float off = hypotf(q.x - foot.x, q.z - foot.z);
    c = mix(c, line, clamp((.058f - off) * px + .5f, 0, 1) * .45f * near);
    c = mix(c, line, clamp((.007f - fabsf(off - .058f)) * px + .5f, 0, 1) * .8f * near);
  }
  float x = r * sinf(a - 2.35f), y = r * cosf(a - 2.35f) - 1.40f;
  float in = fminf(.095f - fabsf(x), .065f - fabsf(y));
  c = mix(c, line, clamp(in * px + .5f, 0, 1) * near);
  return mix(c, mulv(line, v3(.34f, .28f, .46f)), clamp((in - .014f) * px + .5f, 0, 1) * near);
}

// The dish has finer steps of light than the engine's three. How squarely a place faces the sun is
// taken from the bowl as it is meant, not from the flat rings that it is made of, so that the
// borders of light and shade are plain curves. Its back gets no shadows: the sun only grazes it.
static V dish_colour(const Frame *f, const V *ink, const Spot *s) {
  float light = dot(s->n, f->sun), bend = 2 * DISH_DEEP / (DISH_R * DISH_R);
  int bowl = s->id < 84, back = bowl && dot(s->n, drawn.craft.Y) < 0;
  V q = in_craft(s->p);
  if (bowl)
    light = dot(norm(v3(bend * q.x, -1, bend * q.z)), drawn.sun) * (back ? 1 : -1);
  float px = f->cam.f / s->dist;
  V shade = light < -.60f ? mulv(ink[2], v3(.70f, .66f, .82f)) : ink[2];
  shade = in_the_glow(shade, ink[0], s, 1);
  if (light < .06f || (s->shadow && !back))
    return bowl ? dish_marks(shade, q, px, back) : shade;
  V c = light < .30f   ? in_the_glow(ink[1], ink[0], s, 1)
        : light < .50f ? in_the_glow(mix(ink[1], ink[0], .40f), ink[0], s, .8f)
        : light < .76f ? in_the_glow(mix(ink[1], ink[0], .74f), ink[0], s, .4f)
                       : ink[0];
  if (!bowl)
    return c;
  return dish_marks(back ? c : mix(c, shade, shade_in_dish(q, px)), q, px, back);
}

// Tape along the edges of the ten sides and lids, with buttons on it, and a strip or two across.
static V blanket_colour(const Frame *f, const V *ink, const Spot *s, int tone, float lean) {
  V c = ink[tone], q = in_craft(s->p);
  if (!tone && lean > .62f) // foil that catches the sun
    c = mix(c, f->ink[PROBE_PALE][1], lean > .86f ? .52f : .24f);
  int side = floori(atan2f(q.x, q.z) / .628319f + .5f), lid = fabsf(q.y) > BODY_HIGH + .002f;
  float a = side * .628319f, x = q.x * cosf(a) - q.z * sinf(a), px = drawn.pixels;
  float edge = BODY_IN * .32492f, wide = .017f; // half a side; the tape
  float off = fminf(edge - fabsf(x), BODY_HIGH - fabsf(q.y));
  float run = fabsf(x) > edge - wide ? q.y : x;
  if (lid) {
    float out = q.x * sinf(a) + q.z * cosf(a); // towards the middle of its side
    float seam = .95106f * (.32492f * out - fabsf(x));
    off = fminf(BODY_IN - out, seam), run = BODY_IN - out < seam ? x : out;
  } else if (rnd(side, 3, 31) < .7f) {
    float across = rnd(side, 1, 31) * .22f - .11f + .16f * (rnd(side, 2, 31) - .5f) * x / edge;
    off = fminf(off, fabsf(q.y - across) + .006f);
  }
  float shown = clamp((wide - off) * px + .5f, 0, 1) * smooth(3, 9, wide * px);
  V tape = mix(f->ink[PROBE_FOIL][tone], f->ink[PROBE_PALE][tone], tone < 2 ? .42f : .30f);
  c = mix(c, tape, shown);
  float step = run / .052f, button = hypotf((step - floorf(step) - .5f) * .052f, off - .5f * wide);
  return mix(c, mix(tape, ink[2], .75f), clamp((.0042f - button) * px + .5f, 0, 1) *
                                             smooth(3, 7, .0042f * px * 2) * shown);
}

// The edges of what is flat that look to the great star: the tape on the body, the lower lips of
// the louvers, the ring round the record. px: pixels to a metre
static float gilded(const Spot *s, float px) {
  V q = in_craft(s->p), to = drawn.star_in;
  float off = 9;
  if (s->mat == PROBE_BLANKET) {
    int side = floori(atan2f(q.x, q.z) / .628319f + .5f);
    float a = side * .628319f, x = q.x * cosf(a) - q.z * sinf(a), way = x > 0 ? 1 : -1;
    float here = to.x * sinf(a) + to.z * cosf(a), b = a + way * .628319f;
    if (fabsf(q.y) > BODY_HIGH + .002f)
      return 0;
    if (to.x * sinf(b) + to.z * cosf(b) > fmaxf(here, -.3f))
      off = BODY_IN * .32492f - fabsf(x);
    if (q.y * to.y > 0)
      off = fminf(off, BODY_HIGH - fabsf(q.y));
  } else if (s->mat == PROBE_PANEL && ((s->id >= 28 && s->id < 34) || (s->id >= 48 && s->id < 54)))
    off = s->local.y - s->id * .73f;
  else if (s->mat == PROBE_BOX && s->id == 61) {
    const V r = PROBE_RECORD_AT;
    float x = q.x - r.x, y = q.y - r.y, far = hypotf(x, y);
    float faces = (x * to.x + y * to.y) / (far * hypotf(to.x, to.y) + 1e-6f);
    off = fabsf(RIM_R - far) + .0045f * smooth(.75f, .30f, faces); // it gets thin at both ends
  }
  return clamp((.0042f - off) * px + .5f, 0, 1) * smooth(.8f, 2, .0042f * px);
}

// What the stars alone show of a place.
static V starlit(const Frame *f, const Spot *s) {
  static const V dish = {.205f, .178f, .435f}, foil = {.150f, .122f, .335f},
                 other = {.112f, .090f, .262f};
  int bowl = s->mat == PROBE_DISH;
  V c = bowl || s->mat == PROBE_PANEL ? dish : s->mat == PROBE_BLANKET ? foil : other;
  c = mul(c, (s->jn > .12f ? 1.16f : 1) * lerp(NOT_USED, 1, drawn.used));
  if (!bowl || s->id >= 84)
    return c;
  return dish_marks(c, in_craft(s->p), f->cam.f / s->dist, dot(s->n, drawn.craft.Y) < 0);
}

static V by_night(const Frame *f, const Spot *s, int sliver) {
  V c = starlit(f, s);
  float catches = dot(s->n, drawn.rim.from) + .06f * s->jn;
  if (catches < .02f || sliver || rim_at(in_craft(s->p)) < .5f)
    return c;
  float step = catches > .36f ? .52f : catches > .17f ? .30f : .13f;
  return mix(c, drawn.rim.colour, step * drawn.rim.strength);
}

V probe_paint(const Frame *f, Spot *s) {
  static const int inks[] = {PROBE_WHITE, PROBE_FOIL, PROBE_PALE, PROBE_STEEL, PROBE_COPPER,
                             PROBE_GOLD, PROBE_FRAME, PROBE_WHITE, PROBE_FRAME};
  // The side of a fin or a box that we see almost along is narrower than a pixel. In the light it
  // would be a row of dots, so it takes the shade.
  int sliver = s->mat != PROBE_DISH && s->mat != PROBE_RECORD &&
               fabsf(dot(s->n, norm(sub(s->p, f->cam.o)))) < .06f;
  if (night_at(s->p, s->jn) > 0) {
    s->glow = 1;
    return by_night(f, s, sliver);
  }
  const V *ink = f->ink[inks[s->mat - PROBE_DISH]];
  if (sliver)
    return mix(mulv(ink[2], drawn.light), NEBULA_DARK, drawn.nebula * (1 - waved(s->p, 0)));
  int tone = s->tone;
  if (s->mat != PROBE_RECORD && s->nl < .20f)
    tone = 2; // in light that flat the shadow map would leave a pattern of dots
  float lean = s->nl;
  if (s->mat == PROBE_BLANKET && tone < 2) { // each patch leans its own way, more than it is built
    lean += .55f * (rnd(s->id, 4, 11) - .5f);
    tone = s->nl < .15f || lean < .20f || in_their_shadow(s->p, f->sun) ? 2 : lean < .42f ? 1 : 0;
  }
  int blanket = s->mat == PROBE_BLANKET;
  V c = blanket ? blanket_colour(f, ink, s, tone, lean) : ink[tone];
  if (s->mat == PROBE_DISH)
    c = dish_colour(f, ink, s);
  else if (s->mat == PROBE_RECORD) {
    c = record_colour(ink, s, tone, drawn.gleam);
    if (drawn.gold > 0 && (s->local.z < .5f ? RIM_R : s->local.y) < drawn.gold * RIM_R &&
        waved(s->p, 0) <= 0)
      return record_colour(ink, s, 0, 1);
  }
  else if (tone)
    c = in_the_glow(c, blanket ? blanket_colour(f, ink, s, 0, lean) : ink[0], s,
                    tone == 2 ? 1 : .6f);
  if (s->mat != PROBE_RECORD && s->jn > .33f) // here and there a stroke of the next marker
    c = mix(c, ink[tone < 2 ? tone + 1 : 1], tone < 2 ? .30f : .22f);
  c = mulv(c, drawn.light);
  if (drawn.used > 0) // the night is just over: nothing is darker than it was in it
    c = mix(c, lighter(c, starlit(f, s)), drawn.used);
  if (drawn.nebula <= 0)
    return c;
  V r = sub(in_craft(s->p), PROBE_RECORD_AT); // warm patches near the record, cooler ones above
  float hue = blanket ? rnd(s->id, 6, 11) - smooth(.34f, .16f, hypotf(r.x, r.y))
                      : .5f + .5f * s->n.y;
  c = in_the_nebula(c, ink[0], s, hue);
  float near = is_near(s);
  if (near <= 0)
    return c;
  return mix(c, v3(.96f, .58f, .26f), near * gilded(s, f->cam.f / s->dist));
}
