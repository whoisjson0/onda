// home.c: the Earth from above, from the clouds a kilometre up to the last crescent. One painter
// for all of it: a ray meets a cloud or the ground, or it passes through the air. What lies on the
// globe keeps its place, strokes too: they shrink with it while we rise, and larger ones take over
// one by one.
#include "story.h"
#include "earth_map.h"
#include "map.h"

#define KM 1000.f

// Until then the part "morning" paints the ground; in between our strokes are laid over its own,
// one by one. Near the pad they have the same shapes and tones, so it stays one landscape.
#define MINE_FROM 19.7f // seconds
#define MINE 22.4f
#define HEAPS_GONE 28.f // the clouds round the pad; hardly any ground is in the picture then

// ---- where we are ---------------------------------------------------------------
static struct {
  float high;          // metres from the sea to the camera
  V up;                // straight up there
  V ahead, top, south; // the chart's directions below the craft: along the flight, up, to the south
  V from;              // the camera, from the middle of the Earth, along those three
  V sun;               // direction to it, along those three
  float along;         // where `top` stands on the chart
  float dip;           // radians from the level down to the edge of the Earth
  float unit;          // pixels in 1/1080 of the picture's height
  float fine;          // a small globe takes finer strokes: their width as a share of the usual
  float pad_sin, pad_cos; // how far the chart is turned against the pad's map
} eye;

static void heap_up(const Frame *f); // the clouds round the pad

void earth_scene(Frame *f) {
  if (fly.T > EARTH_GONE)
    return;
  draw_map();
  V o = f->cam.o, from = sub(o, fly.middle);
  eye.up = norm(from);
  eye.high = fly.high < 1e5f ? o.y + fly.high + PROBE_UP + (o.x * o.x + o.z * o.z) / 1.27e7f
                             : len(from) - EARTH_RADIUS; // exact near the ground
  eye.ahead = fly.heading;
  eye.top = v3(0, 1, 0);
  eye.south = fly.steady_south;
  eye.from = v3(dot(from, eye.ahead), dot(from, eye.top), dot(from, eye.south));
  eye.sun = v3(dot(fly.sun, eye.ahead), dot(fly.sun, eye.top), dot(fly.sun, eye.south));
  eye.along = fly.down;
  eye.dip = acosf(clamp(EARTH_RADIUS / (EARTH_RADIUS + eye.high), 0, 1));
  eye.unit = f->cam.cy / 540;
  eye.fine = lerp(1, .5f, smooth(5.5f, 7, log10f(eye.high)));
  eye.pad_sin = fly.heading.x, eye.pad_cos = fly.heading.z;
  if (fly.T >= T_CLOUDS && fly.T < HEAPS_GONE)
    heap_up(f);
}

// ---- the globe and its chart ----------------------------------------------------
typedef struct {
  Chart at;           // which place
  V p;                // the same from the camera, metres
  V ahead, south, up; // the chart's directions there, and straight up
  float shrink;       // metres on the ground for one along the chart
} Hit;

static V to_world(V v) {
  return add(add(mul(eye.ahead, v.x), mul(eye.top, v.y)), mul(eye.south, v.z));
}

// Metres along the ray to the ball that stands `over` metres above the sea; 0: it does not get
// there.
static float way_to(V ray, float over) {
  float r = EARTH_RADIUS + over, high = eye.high - over, b = dot(ray, eye.up) * (r + high);
  float c = high * (2 * r + high), under = b * b - c;
  return high > 0 && b < 0 && under > 0 ? c / (sqrtf(under) - b) : 0;
}

static Hit hit_at(V ray, float far) {
  V p = mul(ray, far);
  V q = add(eye.from, v3(dot(p, eye.ahead), dot(p, eye.top), dot(p, eye.south)));
  float a = atan2f(q.x, q.y), sb = clamp(q.z / len(q), -1, 1), cb = sqrtf(1 - sb * sb);
  float sa = sinf(a), ca = cosf(a);
  return (Hit){.at = {eye.along + EARTH_RADIUS * a, EARTH_RADIUS * asinf(sb)},
               .p = p,
               .ahead = to_world(v3(ca, -sa, 0)),
               .south = to_world(v3(-sb * sa, -sb * ca, cb)),
               .up = to_world(v3(cb * sa, cb * ca, sb)),
               .shrink = cb};
}

static Chart shifted(Chart c, Chart d, float k) {
  return (Chart){c.along + d.along * k, c.aside + d.aside * k};
}

static V over_ground(const Hit *h, Chart d) { // a step on the chart, in the world
  return add(mul(h->ahead, d.along * h->shrink), mul(h->south, d.aside));
}

// ---- the sun over a place ---------------------------------------------------------
typedef struct {
  float high;   // degrees over the horizon there
  Chart to;     // the level way to it, one metre
  float slope;  // how steep it stands, for shadows: metres up for one along
} Sunlight;

static Sunlight sunlight_at(Chart c) {
  float a = (c.along - eye.along) / EARTH_RADIUS, b = c.aside / EARTH_RADIUS;
  float sa = sinf(a), ca = cosf(a), sb = sinf(b), cb = cosf(b);
  float x = eye.sun.x * ca - eye.sun.y * sa, down = eye.sun.x * sa + eye.sun.y * ca;
  float y = eye.sun.z * cb - sb * down, up = clamp(cb * down + sb * eye.sun.z, -1, 1);
  float l = sqrtf(x * x + y * y) + 1e-6f;
  // Near the ground no place is darker than dusk: a black one would tear a gap under the bright
  // air at the horizon.
  float least = lerp(-2.4f, -90, smooth(3e5f, 1.2e6f, eye.high));
  return (Sunlight){.high = fmaxf(asinf(up) / DEGREE, least), .to = {x / l, y / l},
                    .slope = fmaxf(up / sqrtf(fmaxf(1 - up * up, 1e-4f)), .11f)};
}

// ---- how the strokes lie --------------------------------------------------------
// Storms wind up the rows of strokes and the clouds with them, most in the middle.
typedef struct { Chart at; float size, wind; } Storm; // radians
static const Storm storms[] = {
    {{-70 * KM, -200 * KM}, 88 * KM, 5.4f},
    {{2360 * KM, 230 * KM}, 170 * KM, 5.2f},
};

typedef struct { Chart at, along, across; } Mark; // a place and two directions there

static Chart turned(Chart d, float c, float s) {
  return (Chart){d.along * c - d.aside * s, d.along * s + d.aside * c};
}

static Mark turned_round(Mark m, const Storm *w, float way) {
  Chart d = {m.at.along - w->at.along, m.at.aside - w->at.aside};
  float size2 = w->size * w->size, r2 = (d.along * d.along + d.aside * d.aside) / size2;
  if (r2 > 30) // so far does it reach
    return m;
  float less = 1 / (1 + r2), turn = way * w->wind * (less * less - 1 / (31 * 31.f));
  float c = cosf(turn), s = sinf(turn), bend = -4 * way * w->wind * less * less * less / size2;
  Chart to = turned(d, c, s), side = {-to.aside, to.along};
  float a = bend * (d.along * m.along.along + d.aside * m.along.aside),
        b = bend * (d.along * m.across.along + d.aside * m.across.aside);
  return (Mark){.at = shifted(w->at, to, 1),
                .along = shifted(turned(m.along, c, s), side, a),
                .across = shifted(turned(m.across, c, s), side, b)};
}

static Chart wound(Chart p) { // where the place would be without the storms
  Mark m = {.at = p};
  for (int i = 0; i < COUNT(storms); i++)
    m = turned_round(m, &storms[i], 1);
  return m.at;
}

static Mark unwound(Mark m) { // and back
  for (int i = COUNT(storms) - 1; i >= 0; i--)
    m = turned_round(m, &storms[i], -1);
  return m;
}

// Strokes come in sizes, each 2.8 times as large as the last. One belongs to its place: while we
// rise it shrinks with the ground, to a third, before a larger one takes over.
#define APART 1.5f // powers of two from one size to the next
static float size_of(int step) { return exp2f(APART * step); } // metres

typedef enum { LAND, WATER, CLOUDS, ICE } Lies; // on what: storms bend the rows of water and clouds

// Rows of strokes run like the lanes of a race track: along a line that goes with the flight, and
// round the place off the coast where it begins. The widest have that place so far in the north
// that they follow the flight right round the globe. Small ones are only seen near the pad: there
// they run due south like those of the morning, whose place they take, but on clouds they run round
// the pad: we look outwards from it, and strokes into the depth would stripe the clouds' walls.
#define SMALL 7 // up to this step
static Chart middle_of(int step, Lies on) {
  if (step < SMALL)
    return on == CLOUDS ? (Chart){300, 0} : (Chart){557 * KM, -98 * KM};
  float k = fmaxf(0, APART * step - 13);
  return (Chart){560 * KM, -80 * KM - 250 * KM * (exp2f(1.6f * k) - 1)};
}

static float wave(float s, float t, float width) { // no hand draws a straight row
  return 1.7f * width * (noise(s / (19 * width) + 7, t / (8 * width), 470) - .5f);
}

typedef struct {
  float s, t, row;     // along the row and across, metres; the middle of the row on t
  Chart along, across; // one metre of s and of t on the chart
  Chart middle;        // where the line begins
  float width;
  int bent;            // by the storms
  int even;            // the rows are straight
} Lay;

static Lay lay_at(Chart p, int step, Lies lies) {
  Lay l = {.middle = middle_of(step, lies), .width = size_of(step), .even = lies == ICE,
           .bent = lies == CLOUDS || (lies == WATER && step >= SMALL)};
  if (l.even) // straight rows along the flight, so they only slide along themselves
    l.middle = (Chart){-3000 * KM, -900 * KM};
  Chart q = l.bent ? wound(p) : p;
  float x = q.along - l.middle.along, y = q.aside - l.middle.aside, side = y < 0 ? -1 : 1;
  float back = fminf(x, 0), r = sqrtf(back * back + y * y) + 1e-3f, angle = atan2f(y, -back);
  Mark m = {.at = q, .along = {y / r, -back / r}, .across = {back / r, y / r}};
  if (l.bent)
    m = unwound(m);
  l.along = m.along, l.across = m.across;
  float on = side * fmaxf(x, 0); // how far along the line; s is 0 at the back of the bend
  l.t = r + (l.even ? 0 : wave(angle * r + on, r, l.width));
  l.row = row_middle(&l.t, l.width);
  l.s = angle * l.row + on;
  return l;
}

static Chart place_on(const Lay *l, float s) { // on the middle line of the row
  float side = s < 0 ? -1 : 1, bend = .25f * TURN * l->row, on = fmaxf(side * s - bend, 0);
  float a = fminf(side * s, bend) / l->row, r = l->row;
  for (int i = 0; i < 4 && !l->even; i++)
    r = l->row - wave(side * (a * r + on), r, l->width);
  Mark m = {.at = {l->middle.along - r * cosf(a) + on, l->middle.aside + side * r * sinf(a)}};
  return l->bent ? unwound(m).at : m.at;
}

// ---- how wide the strokes are ---------------------------------------------------
typedef struct { float wide, longer; } Size; // wanted width and length unit, as steps of size

static float below_edge(V p) { // how far under the horizon, radians
  return -asinf(clamp(dot(norm(p), eye.up), -1, 1)) - eye.dip;
}

// along, across: one metre of each, in the world.
static Size size_at(const Frame *f, V p, V along, V across, float nib) {
  const Cam *c = &f->cam;
  float z = fmaxf(dot(p, c->F), .1f * len(p)), x = dot(p, c->R) / z, y = dot(p, c->U) / z;
  float ax = dot(along, c->R) - x * dot(along, c->F), ay = dot(along, c->U) - y * dot(along, c->F);
  float bx = dot(across, c->R) - x * dot(across, c->F),
        by = dot(across, c->U) - y * dot(across, c->F);
  float pixel = z / c->f, a = sqrtf(ax * ax + ay * ay) + 1e-6f;
  float area = fabsf(ax * by - ay * bx) + 1e-6f;
  nib *= eye.unit * fminf(1, .28f + .0035f * fmaxf(0, below_edge(p) * c->f / eye.unit));
  // at the horizon, where the ground is seen on edge, there is a limit to both
  float wide = fminf(nib * pixel * a / area, .1f * z);
  return (Size){log2f(wide) / APART, log2f(eye.fine * fminf(nib * pixel / a, 6 * wide)) / APART};
}

typedef struct {
  Chart at;     // its middle: there the whole stroke takes its colour
  Chart edge;   // the place itself, drawn to the stroke: shapes cut there are chopped a little
  Chart row;    // the same on the middle line of the stroke: shapes cut there end like strokes
  float r, ink; // its random number; its brightness
  float seen;   // metres: nothing smaller shows in it
  float scale;  // the width that would be right for its middle: grows steadily while we rise
  float on;     // how far along it we are: 0 in its middle, 1 at its ends
  float beside; // and how far from its middle line: 1 at its sides
} Dab;

// The stroke through a place on the ground. Wide ones lie over finer ones. One is there once the
// camera is so far off that it looks right; it comes from one end to the other, each at its time.
static Dab dab_at(const Frame *f, const Hit *h, float nib, float length, float ragged, int seed,
                  Lies lies) {
  nib *= eye.fine;
  Lay l = lay_at(h->at, 5, lies);
  V along = over_ground(h, l.along), across = over_ground(h, l.across);
  Size here = size_at(f, h->p, along, across, nib);
  int wide = floori(here.wide + .5f);
  for (int i = wide + 1;; i--) {
    l = lay_at(h->at, i, lies);
    along = over_ground(h, l.along), across = over_ground(h, l.across);
    V beside = mul(across, l.row - l.t);
    here = size_at(f, add(h->p, beside), along, across, nib);
    if (i >= wide && here.wide < i - 1)
      continue;
    int longer = floori(here.longer + .5f);
    float width = l.width;
    for (int j = longer + 1; j > longer - 2; j--) {
      float unit = size_of(j), own = seed + 7 * (i + 40) + 3 * (j + 40);
      Stroke k = stroke_of(l.s / unit * width, l.t, width, length, 0, ragged, own);
      float end = k.round / width * unit;
      Size a = size_at(f, add(h->p, mad(beside, along, -end)), along, across, nib),
           b = size_at(f, add(h->p, mad(beside, along, end)), along, across, nib);
      V middle = mad(add(h->p, beside), along, k.mid / width * unit - l.s);
      Size m = size_at(f, middle, along, across, nib);
      float later = .5f * k.r - .75f; // its middle counts more than its ends: so it comes swiftly
      if ((i >= wide && lerp(fminf(a.wide, b.wide), m.wide, .6f) < i + later) ||
          (j >= longer && lerp(fminf(a.longer, b.longer), m.longer, .6f) < j + later))
        continue;
      Chart near = place_on(&l, l.s + .5f * k.own / width * unit);
      // Its colour must not come from beyond the horizon. Else its place and scale are exactly the
      // same for all its pixels: if it hangs in the balance they must not decide each for itself.
      Chart mid = place_on(&l, (k.mid + k.own) / width * unit);
      Chart off = shifted(mid, h->at, -1);
      float reach = fmaxf(250 * KM, .35f * len(h->p)) / (hypotf(off.along, off.aside) + 1);
      float chop = lerp(.4f, .06f, smooth(60, 500, width));
      return (Dab){.at = reach < 1 ? shifted(h->at, off, reach) : mid,
                   .edge = {lerp(h->at.along, near.along, chop),
                            lerp(h->at.aside, near.aside, chop)},
                   .row = near,
                   .r = k.r,
                   .ink = k.ink,
                   .seen = fmaxf(width, unit),
                   .scale = exp2f(APART * floorf(24 * m.wide + .5f) / 24),
                   .on = fabsf(l.s / unit * width - k.mid) / (.5f * length * width),
                   .beside = fabsf(l.t - l.row) / (.5f * width)};
    }
  }
}

// ---- the weather ----------------------------------------------------------------
#define CLOUD_BASE 1100.f // metres: there they begin
#define CLOUD_HIGH 8000.f // and so high over it grow the greatest towers

typedef struct {
  float thick; // above 0 there is one
  float high;  // metres over the base
  float form;  // the same as if great ones were as steep as small ones, for light and shade
} Cloud;

// Round heaps in a field, each in its own cell: 0 between them, up to 1 in the middle of one.
static float puffs(Chart p, float size, int seed) {
  float turn = 1.9f * seed, c = cosf(turn), s = sinf(turn), most = 0;
  float x = (p.along * c + p.aside * s) / size, y = (p.aside * c - p.along * s) / size;
  int i0 = floori(x - .5f), j0 = floori(y - .5f);
  for (int i = i0; i < i0 + 2; i++)
    for (int j = j0; j < j0 + 2; j++) {
      float u = i + .5f + .6f * (rnd(i, j, seed) - .5f) - x;
      float v = j + .5f + .6f * (rnd(j, i, seed + 50) - .5f) - y;
      float wide = .49f * (.4f + .6f * rnd(i, j, seed + 90));
      most = fmaxf(most, 1 - (u * u + v * v) / wide);
    }
  return most;
}

// The same, but drawn out by the wind, a little south of the flight.
static float long_puffs(Chart p, float size, int seed) {
  Chart c = {(.94f * p.along + .34f * p.aside) / 2.6f, .94f * p.aside - .34f * p.along};
  return puffs(c, size, seed);
}

static float share_of(float size, float seen) { return smooth(.9f, 2.2f, size / seen); }

static float north_at(Chart p) { // latitude, degrees
  float a = p.along / EARTH_RADIUS, b = p.aside / EARTH_RADIUS;
  return asinf(cosf(b) * (.4787f * cosf(a) - .1525f * sinf(a)) - .8646f * sinf(b)) / DEGREE;
}

static float drifts(Chart p, float size, int seed) { // -.5 to .5
  float x = p.along / size, y = p.aside / size;
  return noise(.55f * x + .3f * y + 3.7f * seed, 1.1f * y - .4f * x, 480 + seed) - .5f;
}

// Where the weather is made: banks of cloud (much above 0) and clear sky (below 0). In kilometres.
static const struct { float along, aside, half_long, half_wide, turn, much; } bank_of[] = {
    {5, -5, 90, 45, 1.0f, -.60f},        // the coast we come from
    {-10, 0, 10, 7, .2f, .38f},          // a flock beside the way up
    {150, 90, 110, 55, .9f, -.40f},      // calm sea before the banks
    {330, 300, 260, 150, .7f, -.30f},    // the pale banks
    {200, -140, 190, 75, -.35f, .45f},   // a sheet off the coast in the north
    {50, 130, 80, 46, 1.0f, .38f},       // flocks where we look along the coast
    {-50, 125, 110, 50, 1.2f, .34f},     // and over the land
    {-330, 120, 340, 48, -.75f, .55f},   // a front from the gulf to the storm
    {-300, 330, 170, 80, -.7f, -.35f},   // clear behind it
    {70, 480, 270, 60, .25f, .45f},      // over the far islands
    {190, 150, 50, 26, .8f, .36f},       // a flock on the edge of the first bank
    {5850, 2300, 800, 560, 1.2f, -.52f}, // the east of Brazil lies clear, with its lights
};

static float cover_at(Chart p) {
  float sum = 0;
  for (int i = 0; i < COUNT(bank_of); i++) {
    float x = p.along / KM - bank_of[i].along, y = p.aside / KM - bank_of[i].aside;
    float c = cosf(bank_of[i].turn), s = sinf(bank_of[i].turn);
    float u = (x * c + y * s) / bank_of[i].half_long, v = (y * c - x * s) / bank_of[i].half_wide;
    sum += bank_of[i].much * expf(-u * u - v * v);
  }
  return sum;
}

// Small clouds in long rows beside the flight, one after the other like the dashes on a road: by
// them one sees how fast the ground slides.
static float streets_at(Chart p) {
  float u = (p.along - 190 * KM) / (170 * KM), v = (p.aside - 62 * KM) / (52 * KM);
  float in = expf(-u * u * u * u - v * v * v * v);
  float row = (p.aside - .12f * p.along) / (15 * KM) + 1.1f * drifts(p, 90 * KM, 5);
  return in < .01f ? 0 : in * (.40f * cosf(TURN * row) - .02f);
}

// Round the pad only the heaps count that we climb past, see below: 0..1.
static float round_pad(Chart p) {
  return smooth(17 * KM, 13 * KM, hypotf(p.along + 3 * KM, p.aside - 2 * KM));
}

typedef struct { float cover, calm; } Swirl; // calm: 1 where only the storm counts

static Swirl swirl_at(Chart q) { // two arms, wound up with the rest, and an eye; q: from wound()
  Swirl a = {0, 0};
  for (int i = 0; i < COUNT(storms); i++) {
    float x = (q.along - storms[i].at.along) / storms[i].size,
          y = (q.aside - storms[i].at.aside) / storms[i].size, r2 = x * x + y * y;
    if (r2 > 16)
      continue;
    a.calm = fmaxf(a.calm, expf(-r2 / 3));
    a.cover += .62f * expf(-r2 / 4) * (x * x - y * y) / (r2 + .02f) + .20f * expf(-r2 / .25f) -
               2.4f * expf(-r2 / .012f);
  }
  return a;
}

// The clouds over a place. Nothing smaller than `seen` counts, metres. From large heaps to small
// ones: each works only on the edge that the larger ones left. Small ones are about as high as they
// are wide, great ones flatter.
static Cloud cloud_at(Chart p, float seen) {
  float pad = round_pad(p);
  if (pad >= 1)
    return (Cloud){-.7f, 0, 0};
  Chart q = wound(p), great = turned_round((Mark){.at = p}, &storms[1], 1).at;
  float near = expf(-(p.along * p.along + p.aside * p.aside) / (7e5f * 7e5f)), size = 50 * KM;
  float round = smooth(.2f, .5f, near); // of the heaps: near the coast they are
  float c = .7f * drifts(q, 2600 * KM, 0) + .8f * drifts(q, 1000 * KM, 1) + drifts(q, 380 * KM, 2);
  // a belt of cloud near the equator, dry seas north of it, and the weather of the north
  float north = north_at(q), belt = (north - 6) / 4, dry = (north - 20) / 9;
  c += expf(-belt * belt) * (.18f + 1.1f * drifts(q, 420 * KM, 4)) - .16f * expf(-dry * dry) +
       .06f * smooth(38, 52, north);
  c = -.13f + cover_at(p) + streets_at(p) + (1 - .6f * near) * c + .85f * drifts(q, 140 * KM, 3);
  Swirl storm = swirl_at(q);
  c = lerp(c, -.04f, .8f * storm.calm) + storm.cover;
  float high = 0, form = 0;
  c = lerp(c, -.7f, pad);
  for (int i = 0; i < 7; i++, size *= .36f) {
    float share = share_of(size, seen);
    if (share <= 0 || c < -.6f)
      break;
    // storms draw out what is large, each by its own size; the small heaps in them stay round
    Chart g = size > 30 * KM ? q : size > 5 * KM ? great : p;
    float heap = size < 5 * KM || round > 0 ? puffs(g, size, 3 + i) : 0;
    if (size > 5 * KM && round < 1)
      heap = lerp(long_puffs(g, size, 3 + i), heap, round);
    float least = .20f * smooth(7, 2.5f, size / seen); // the smallest only fray an edge
    float edge = size < 700 ? smooth(-.21f, .01f, c) : smooth(least - .45f, .4f * least - .05f, c);
    c += .46f * share * (heap - .42f) * edge * (1 - .75f * smooth(.08f, .4f, c));
    float body = clamp(c / .34f, 0, 1);
    body = share * (.35f + .65f * heap) * body * (2 - body);
    high += fminf(.32f * size, 900 + .05f * size) * body;
    form += .32f * size * body;
  }
  return (Cloud){c, c > 0 ? fminf(high, CLOUD_HIGH) : 0, form};
}

// The first cloud on the way of the ray.
static int meets_cloud(const Frame *f, V ray, Hit *h) {
  float from = way_to(ray, CLOUD_BASE + CLOUD_HIGH), to = way_to(ray, CLOUD_BASE);
  float down = dot(ray, eye.up);
  if (eye.high < CLOUD_BASE || down > 0 || (eye.high > CLOUD_BASE + CLOUD_HIGH && from <= 0))
    return 0;
  if (to <= 0) // it passes over the edge of the Earth
    to = -down * (EARTH_RADIUS + eye.high);
  Chart a = hit_at(ray, from).at, b = hit_at(ray, to).at;
  float seen = 4.5f * eye.fine * eye.unit * (from + to) / f->cam.f, flat = sqrtf(1 - down * down);
  // Through a flat layer the steps get long: smaller clouds than those would be hit by chance.
  seen = fmaxf(seen, .9f * (to - from) / 44);
  float least = fmaxf(.8f * seen, (to - from) / 44), before = from, now = from;
  for (int i = 0, found = 0, halves = 0; halves < 6; i++) {
    float far = found ? .5f * (before + now) : now, k = (far - from) / (to - from);
    float high = eye.high - CLOUD_BASE + down * far + .5f * flat * flat * far * far / EARTH_RADIUS;
    Chart p = {lerp(a.along, b.along, k), lerp(a.aside, b.aside, k)};
    Cloud c = cloud_at(p, seen);
    int in = c.thick > 0 && c.high > high;
    halves += found;
    if (in) {
      now = far;
      found = 1;
    } else {
      before = far;
      if (!found) { // no cloud is so steep that one could stand nearer than this
        if (far >= to || i > 60)
          return 0;
        now = fminf(to, far + fmaxf(least, (high - c.high) / (1.8f * flat - down)));
      }
    }
  }
  *h = hit_at(ray, now);
  return 1;
}

// Does a cloud stand between a place and the sun? high: metres over the base of the clouds, below 0
// on the ground; slope: of the light. It looks where the light passes certain heights: the first is
// the base, so even a small cloud throws its outline on the sea, well apart from itself.
static int in_shadow(Chart p, float high, Chart to, float slope, float seen) {
  static const float over[] = {0, 220, 700, 1600, 3200, 5600};
  for (int i = 0; i < COUNT(over); i++) {
    float z = fmaxf(high, 0) + over[i], d = (z - high) / slope;
    Cloud c = cloud_at(shifted(p, to, d), fmaxf(seen, .07f * d));
    if (c.thick > 0 && c.high > z)
      return 1;
  }
  return 0;
}

// ---- colours --------------------------------------------------------------------
#define NIGHT -4.f // degrees: when the sun stands lower it throws neither shadows nor a glint
enum { LIT, HALF, SHADE, SEA, BRIGHT, DEEP, SHOAL, SANDBANK, SUNNY, FIELD, WOOD, BEACHES, COLOURS };
static const struct { float sun; V c[COLOURS]; } hours[] = { // sun: degrees over the horizon
    // the night, by a little light of the Moon: darkest just behind the edge of day
    {-50, {{.175f, .235f, .52f}, {.145f, .20f, .465f}, {.115f, .16f, .40f}, {.05f, .13f, .38f},
           {.062f, .155f, .425f}, {.04f, .108f, .33f}, {.065f, .16f, .42f}, {.07f, .17f, .43f},
           {.09f, .108f, .235f}, {.068f, .086f, .20f}, {.054f, .07f, .175f}, {.08f, .10f, .225f}}},
    {-12, {{.115f, .145f, .375f}, {.098f, .125f, .335f}, {.08f, .103f, .295f}, {.037f, .083f, .27f},
           {.046f, .10f, .305f}, {.03f, .068f, .235f}, {.05f, .105f, .30f}, {.055f, .11f, .31f},
           {.068f, .076f, .18f}, {.052f, .062f, .155f}, {.04f, .05f, .135f}, {.06f, .072f, .17f}}},
    {-6, {{.21f, .13f, .40f}, {.17f, .11f, .36f}, {.13f, .09f, .31f}, {.075f, .065f, .255f},
          {.09f, .08f, .29f}, {.06f, .055f, .225f}, {.09f, .085f, .29f}, {.10f, .09f, .30f},
          {.14f, .08f, .26f}, {.105f, .065f, .23f}, {.085f, .055f, .20f}, {.12f, .08f, .26f}}},
    {-1.5f, {{.62f, .30f, .56f}, {.44f, .22f, .53f}, {.30f, .16f, .45f}, {.16f, .10f, .36f},
             {.19f, .12f, .41f}, {.13f, .08f, .31f}, {.20f, .13f, .42f}, {.22f, .14f, .44f},
             {.48f, .21f, .44f}, {.28f, .14f, .38f}, {.20f, .10f, .33f}, {.40f, .20f, .46f}}},
    {1, {{1, .66f, .52f}, {.88f, .44f, .56f}, {.50f, .30f, .62f}, {.25f, .17f, .52f},
         {.30f, .20f, .58f}, {.20f, .13f, .45f}, {.32f, .24f, .62f}, {.36f, .28f, .66f},
         {.92f, .46f, .44f}, {.54f, .27f, .46f}, {.34f, .17f, .43f}, {.88f, .52f, .56f}}},
    {3.3f, {{1, .90f, .73f}, {1, .69f, .60f}, {.62f, .45f, .78f}, {.29f, .23f, .63f},
            {.36f, .28f, .70f}, {.23f, .17f, .53f}, {.38f, .33f, .74f}, {.46f, .42f, .78f},
            {1, .66f, .48f}, {.71f, .41f, .52f}, {.44f, .26f, .49f}, {1, .82f, .68f}}},
    {12, {{1, .95f, .85f}, {1, .82f, .76f}, {.66f, .58f, .86f}, {.17f, .30f, .72f},
          {.22f, .38f, .80f}, {.13f, .22f, .62f}, {.22f, .50f, .80f}, {.36f, .68f, .84f},
          {1, .78f, .54f}, {.72f, .57f, .48f}, {.38f, .41f, .45f}, {1, .89f, .75f}}},
    {32, {{1, .985f, .94f}, {.90f, .91f, .98f}, {.66f, .73f, .94f}, {.08f, .34f, .78f},
          {.13f, .45f, .88f}, {.06f, .24f, .62f}, {.14f, .60f, .82f}, {.38f, .84f, .85f},
          {.93f, .81f, .50f}, {.60f, .67f, .41f}, {.28f, .52f, .38f}, {1, .93f, .78f}}}};

static V colour_of(int what, float sun, float luck) { // sun: degrees
  int i = 0;
  sun += .5f * luck;
  while (i < COUNT(hours) - 2 && sun > hours[i + 1].sun)
    i++;
  float u = clamp((sun - hours[i].sun) / (hours[i + 1].sun - hours[i].sun), 0, 1);
  return mix(hours[i].c[what], hours[i + 1].c[what], u);
}

// The sun over a stroke. At the edge of night, once we see it from afar, day and night reach into
// each other: each stroke judges the height of the sun a little differently, and over them lie
// long thin ones that carry their own hour far to both sides.
static Sunlight sun_over(const Frame *f, const Hit *h, const Dab *k, Lies lies) {
  Sunlight sun = sunlight_at(k->at);
  float edge = smooth(1e6f, 3e6f, eye.high) * smooth(21, 9, fabsf(sun.high + 1));
  if (edge <= 0)
    return sun;
  Dab thin = dab_at(f, h, 8, 26, 4, 660, lies);
  if (thin.r < .42f * edge && thin.beside < .5f + thin.r)
    sun = sunlight_at(thin.at);
  float r = 2 * rnd(k->r * 1e5f, 5, 642) - 1;
  sun.high += 4 * edge * r * (.4f + .6f * r * r);
  return sun;
}

// The air before a place, in a few steps, each stroke by itself.
static V veiled(V c, V p, float sun, float luck) {
  float far = len(p), sink = fmaxf(-dot(p, eye.up) / far, 0);
  float edge = below_edge(p), low = fminf(eye.high, 9000);
  float air = low / (sink * .35f + .65f * fmaxf(edge, 0) + .012f); // metres of thick air
  float share = 1 - expf(-air / 1.6e5f);
  share = floorf(share / .11f + luck + .5f) * .11f;
  V low_sun = mix(v3(.62f, .36f, .66f), v3(.98f, .62f, .62f), smooth(0, 3, sun));
  V veil = mix(low_sun, v3(.60f, .78f, .98f), smooth(6, 20, sun));
  return mix(c, veil, clamp(share, 0, .75f) * smooth(-5, -1, sun));
}

// ---- clouds, sea and land -------------------------------------------------------
typedef struct { float south, east, from; } Near; // metres from the pad, on the morning's map

static Near near_pad(Chart p) {
  float south = p.along * eye.pad_sin + p.aside * eye.pad_cos,
        east = p.along * eye.pad_cos - p.aside * eye.pad_sin;
  return (Near){south, east, hypotf(south, east)};
}

// How far a shore wanders from the line on the map, metres: capes and bays of all sizes.
static float ragged_shore(Chart p, float seen, float most) {
  float sum = 0;
  for (float size = 90 * KM; size > 2 * seen && size > 300; size *= .4f)
    sum += fminf(.34f * size, most) * smooth(1.5f, 3, size / seen) *
           (noise(p.along / size + 7, p.aside / size + 3, 505) - .5f);
  return sum;
}

// Round the pad the land and the water are the morning's: up to the first distance only they, from
// the second on only what the map of the globe shows.
#define PAD_MAP (15 * KM)
#define OWN_MAP (40 * KM)

// The map has straight lines between its points. Here they get bent.
static float bent_coast(Chart p) { // metres to the nearest shore, above 0 on land
  const float most = 2600;
  float x = p.along / (8 * KM), y = p.aside / (8 * KM);
  return coast_at((Chart){p.along + most * (noise(x + 5, y, 506) - .5f),
                          p.aside + most * (noise(x, y + 8, 508) - .5f)});
}

static float shore_of(Chart p, float seen) { // the same with capes and bays
  Near n = near_pad(p);
  float d = 0;
  if (n.from > PAD_MAP)
    d = bent_coast(p) + ragged_shore(p, seen, lerp(220, 9 * KM, smooth(2e4f, 5e5f, n.from)));
  if (n.from < OWN_MAP) { // creeks and pools are too fine for the strokes from high up
    float least = fmaxf(seen, fminf(.016f * eye.high, 420));
    d = lerp(shore_at(n.south, n.east, least), d, smooth(PAD_MAP, OWN_MAP, n.from));
  }
  return d;
}

// Hills and woods of the land, currents of the sea: patches of all sizes from 240 km down to
// `seen`, about -.4 to .4. They lie on the map, so a new stroke agrees with those that it covers.
static float patches(Chart p, float seen, float flat, int seed) { // flat: how much longer than wide
  float sum = 0, all = .01f;
  for (float size = 240 * KM; size > seen; size *= .33f) {
    float share = share_of(size, seen) * fminf(1, sqrtf(30 * seen / size));
    sum += share * (noise(p.along / size + 11, p.aside / size * flat, seed) - .5f);
    all += share;
  }
  return sum / sqrtf(all);
}

static int land_colour(const Dab *k, const Sunlight *sun) {
  float luck = k->r - .5f;
  Chart to = shifted(k->at, sun->to, 1.4f * k->scale);
  float high = patches(k->at, k->scale, 1.7f, 507), falls = high - patches(to, k->scale, 1.7f, 507);
  float few = .13f + .16f * smooth(300, 3000, k->scale); // from afar the land is one quiet tone
  return falls + .10f * luck > few ? SUNNY : high + .08f * luck > .04f ? WOOD : FIELD;
}

// The mirror image of the sun, scattered by the waves: how far it is from there, radians.
static float from_glint(const Hit *h) {
  V ray = norm(h->p);
  return acosf(clamp(dot(mad(ray, h->up, -2 * dot(ray, h->up)), fly.sun), -1, 1));
}

// Metres to the edge of the nearest shallow bank, above 0 on it. Tongues of the sea reach in.
static float bank_at(Chart p, float seen) {
  float x = p.along / (170 * KM), y = p.aside / (170 * KM), most = 90 * KM;
  float d = shoal_at((Chart){p.along + most * (noise(x, y + 4, 510) - .5f),
                             p.aside + most * (noise(x + 6, y, 511) - .5f)});
  return d < -90 * KM ? d : d + ragged_shore(p, seen, 26 * KM);
}

static int shoal_colour(const Dab *k, float bank) { // palest where the sand is swept up at the rim
  float luck = k->r - .5f;
  float streak = noise(k->at.along / 38e3f, k->at.aside / 12e3f, 509) + .3f * luck;
  return streak > .66f - .20f * smooth(20 * KM, 4 * KM, bank) ? SANDBANK
         : streak < .30f || bank < 5 * KM * luck ? BRIGHT : SHOAL;
}

static int water_colour(const Dab *k, float shore) {
  float luck = k->r - .5f;
  if (bank_at(k->at, k->seen) > -26 * KM + 60 * KM * luck)
    return BRIGHT;
  if (shore > -fminf(1.3f * k->seen, 3 * KM))
    return BRIGHT;
  float run = patches(k->at, .7f * k->scale, 2.2f, 501) + .14f * luck;
  return run > .10f ? BRIGHT : run < -.12f ? DEEP : SEA;
}

// Fine strokes near the pad look like those of the morning, whose place they take, until we are
// high above them.
static int like_morning(const Dab *k) {
  float luck = rnd(k->r * 1e5f, 6, 643);
  return k->seen < 700 && near_pad(k->at).from < lerp(9, 22, luck) * KM &&
         eye.high < lerp(8, 14, luck) * KM;
}

static V morning_stroke(const Dab *k, float shore, float seen, float length) {
  Near middle = near_pad(k->at), n = near_pad(k->edge), row = near_pad(k->row);
  Land kind = shore > 0 ? land_at(n.south, n.east, seen) : OPEN_WATER;
  Ground_stroke g = {.south = middle.south, .east = middle.east, .x = row.south, .z = row.east,
                     .wide = k->scale, .seen = .4f * length * k->seen, .r = k->r};
  return morning_tone(shore > 0 && kind == OPEN_WATER ? MARSHLAND : kind, &g);
}

// Is this stroke already laid over the painting of the morning? Each has its own time, neighbours
// about the same, and grows from its middle.
static int is_laid(const Dab *k) {
  float region = noise(k->at.along / 900 + 3, k->at.aside / 900, 486);
  float own = .9f * clamp(lerp(1.5f * region - .25f, rnd(k->r * 1e5f, 4, 644), .4f), 0, 1);
  // far off all of them before one sees anything of it
  float all = lerp(MINE, 21.8f, smooth(8 * KM, 13 * KM, near_pad(k->at).from));
  float u = (fly.T - MINE_FROM) / (all - MINE_FROM);
  return u > own + .1f || k->on < 1.4f * smooth(own, own + .1f, u);
}

// The beach, where the land ends at the open sea and not at a lagoon: a bright line that one can
// see from afar, until it gets too thin.
static int on_beach(const Frame *f, const Hit *h, Chart p, float shore) {
  float pixel = len(h->p) / f->cam.f * eye.unit;
  if (shore > fmaxf(130, 1.8f * pixel) * smooth(300, 170, pixel))
    return 0;
  const float step = 220, out = 8000;
  float x = bent_coast((Chart){p.along + step, p.aside}) -
            bent_coast((Chart){p.along - step, p.aside}),
        y = bent_coast((Chart){p.along, p.aside + step}) -
            bent_coast((Chart){p.along, p.aside - step}), l = out / (hypotf(x, y) + 1);
  return coast_at((Chart){p.along - x * l, p.aside - y * l}) < -.6f * out;
}

// How steeply a cloud falls towards the sun. here: what stands at p.
static float falls_to(Cloud here, Chart p, Chart to, float seen) {
  float step = 1.6f * seen;
  return (here.form - cloud_at(shifted(p, to, step), seen).form) / step;
}

static V cloud_colour(const Frame *f, const Hit *h) {
  Dab k = dab_at(f, h, 20, 6, 1.4f, 700, CLOUDS);
  Sunlight sun = sun_over(f, h, &k, CLOUDS);
  sun.high += lerp(.7f, 2, smooth(1e6f, 3e6f, eye.high)); // it reaches them before the sea
  // Judged at a scale that grows steadily, so the next stroke, wider or finer, agrees with this
  // one; and half of it by great forms, so that light and shade stand in great shapes. Strokes that
  // run into the depth are long and their middles far apart: they need greater forms to agree.
  float luck = k.r - .5f, fine = fmaxf(1.2f * k.scale, 1.1f * k.seen), great = 2 * fine;
  Cloud here = cloud_at(k.at, great);
  float falls = .5f * (falls_to(cloud_at(k.at, fine), k.at, sun.to, fine) +
                       falls_to(here, k.at, sun.to, great));
  // from afar small ones and edges are bright
  falls += .22f * smooth(.25f, 0, here.thick) * smooth(80, 400, k.seen);
  float up = clamp(sinf(sun.high * DEGREE), .03f, 1);
  float light = up + sqrtf(1 - up * up) * (falls + .10f * luck);
  // so much higher another cloud must be to throw its shadow here: near the pad none does
  float free = lerp(600, 160, smooth(6000, 14000, eye.high));
  V c = colour_of(HALF, sun.high, luck), lit = colour_of(LIT, sun.high, luck);
  if (light > .22f + .56f * up)
    c = lit;
  else if (light > .09f + .58f * up)
    c = mix(c, lit, .5f);
  if (light < .56f * up - .13f ||
      (sun.high > NIGHT && in_shadow(k.at, here.high + free, sun.to, sun.slope, great)))
    c = colour_of(SHADE, sun.high, luck);
  return veiled(mul(c, k.ink), h->p, sun.high, luck);
}

// ---- the clouds round the pad ---------------------------------------------------
// We climb past them so closely that one sees what they are made of: each is a heap of round lobes
// on a flat base. They come into the picture at its edges and fall away below, the nearer the
// faster. They stand in flocks with wide gaps, on both sides of our way: none is behind the rocket
// in the picture. Kilometres: the place on the chart, the height of the base, half the width; then
// how high it is for that, and how many lobes it has.
enum { HEAPS = 26, MOST_LOBES = 410 };

static const struct { float along, aside, base, half, high; int lobes; } heap[HEAPS] = {
    // two small ones and a third, close by on the right
    {-.36f, -.66f, 1.66f, .15f, .9f, 26}, {-.62f, -.60f, 1.62f, .06f, .9f, 10},
    {-.20f, -.86f, 1.70f, .08f, .9f, 14},
    // one on the left with a small one beside it
    {-.42f, 1.12f, 1.62f, .24f, .8f, 30}, {-.76f, 1.42f, 1.60f, .09f, .9f, 10},
    // the first of the large ones, in the north-west
    {-4.70f, -2.55f, 1.40f, .95f, .45f, 70}, {-3.20f, -1.95f, 1.45f, .16f, .8f, 8},
    {-2.75f, -2.30f, 1.46f, .10f, .9f, 6},
    // a flock over the lagoon
    {-1.55f, 2.90f, 1.45f, .28f, .8f, 16}, {-1.05f, 3.15f, 1.44f, .15f, .8f, 8},
    {-1.95f, 3.45f, 1.46f, .13f, .9f, 7}, {-1.35f, 3.70f, 1.43f, .20f, .8f, 10},
    {-.75f, 3.60f, 1.45f, .11f, .9f, 6}, {-2.40f, 3.95f, 1.44f, .10f, .9f, 6},
    // the second large one, in the south
    {-1.50f, 6.30f, 1.35f, 1.00f, .42f, 46}, {-2.75f, 5.55f, 1.38f, .20f, .8f, 9},
    {-.10f, 5.10f, 1.40f, .17f, .8f, 8}, {.70f, 5.00f, 1.42f, .40f, .6f, 18},
    // and small ones far off
    {-8.20f, -1.90f, 1.35f, .40f, .6f, 16}, {-9.10f, -1.30f, 1.35f, .20f, .8f, 8},
    {-7.60f, -2.70f, 1.36f, .22f, .8f, 8}, {-9.90f, -2.40f, 1.34f, .30f, .7f, 12},
    {-10.8f, -1.60f, 1.34f, .18f, .8f, 7}, {-4.60f, 11.6f, 1.35f, .55f, .5f, 20},
    {-5.80f, 11.2f, 1.36f, .22f, .8f, 7}, {-3.20f, 12.2f, 1.36f, .30f, .7f, 9}};
static struct { V at; float reach; int first, end; } mass[HEAPS]; // from the camera, metres
static struct { V at; float r; } lobe[MOST_LOBES];

static void heap_up(const Frame *f) {
  float left = smooth(HEAPS_GONE, 25.5f, fly.T);
  for (int i = 0, n = 0; i < HEAPS; i++) {
    float x = heap[i].along * KM - eye.along, z = heap[i].aside * KM, size = heap[i].half * KM;
    V foot = sub(add(mul(eye.ahead, x), mul(eye.south, z)), f->cam.o);
    foot.y += heap[i].base * KM - fly.high - PROBE_UP - (x * x + z * z) / (2 * EARTH_RADIUS);
    mass[i].at = foot, mass[i].reach = 1.4f * size * left;
    mass[i].first = n, mass[i].end = n + heap[i].lobes;
    float turn = TURN * rnd(i, 0, 670), c = cosf(turn), s = sinf(turn);
    float usual = 1.75f / sqrtf(heap[i].lobes); // the more there are, the smaller is each
    for (int k = 0; n < mass[i].end; k++, n++) { // the largest in the middle, piled up there
      float share = sqrtf((k + .3f) / heap[i].lobes), a = 2.39996f * k;
      float r = usual * lerp(1.1f, .6f, share) * (.75f + .5f * rnd(i, k, 671));
      float u = .95f * share * cosf(a), v = .62f * share * sinf(a);
      float up = heap[i].high * (1 - share * share) * (.35f + .75f * rnd(i, k, 672));
      V off = add(mul(eye.ahead, u * c - v * s), mul(eye.south, u * s + v * c));
      lobe[n].at = mad(foot, mad(off, eye.top, up), size * left);
      lobe[n].r = r * size * left;
    }
  }
}

// What they show in this direction; 0: none stands there. Strokes bend round each lobe: a bright
// cap towards the sun, half light, and shade on its back.
static int on_heap(const Frame *f, V ray, V *c) {
  int on = -1, of = 0;
  float near = 1e9f;
  for (int i = 0; i < HEAPS; i++) {
    if (dot(mass[i].at, ray) < 0 || len(cross(mass[i].at, ray)) > mass[i].reach)
      continue;
    for (int k = mass[i].first; k < mass[i].end; k++) {
      float far = dot(lobe[k].at, ray), r = lobe[k].r;
      V off = mul(sub(mul(ray, far), lobe[k].at), 1 / r); // from its middle to the ray, in radii
      float edge = .75f + .5f * noise(2.3f * off.x + 7 * k, 2.3f * (off.y - off.z), 673);
      float in = edge - dot(off, off), way = far - r * sqrtf(fmaxf(in, 0));
      if (in > 0 && way < near && dot(sub(mul(ray, way), mass[i].at), eye.top) > 0)
        near = way, on = k, of = i;
    }
  }
  if (on < 0)
    return 0;
  V p = mul(ray, near), n = norm(sub(p, lobe[on].at)), to_us = norm(mul(mass[of].at, -1));
  // The sun stands behind us. Seen like that they would be flat, so its light comes from the side.
  V light = norm(mad(mad(fly.sun, to_us, .45f - dot(fly.sun, to_us)), eye.up, .1f));
  V side = norm(cross(light, to_us)), over = cross(side, light);
  float size = lobe[on].r / near * f->cam.f / eye.unit; // in the picture, 1/1080 of its height
  float wide = .36f * exp2f(ceilf(fmaxf(log2f(24 / size), 0))); // of a stroke, radians
  float a = acosf(clamp(dot(n, light), -1, 1)) / wide, middle = floorf(a) + .5f;
  float round = fmaxf(TURN * sinf(fminf(middle * wide, 3)) / wide, 1); // in widths
  float turn = atan2f(dot(n, side), dot(n, over)) / TURN + .5f;
  Stroke k = stroke_of(turn * round, a, 1, 5, round, 1, 680 + 7 * on);
  float luck = k.r - .5f, falls = cosf(clamp((middle + .9f * luck) * wide, 0, 3.1f));
  V whole = mul(sub(p, mass[of].at), 1.4f / mass[of].reach);
  float folds = noise(2.6f * n.x + 5 * on, 2.6f * (n.y + n.z), 674) - .5f;
  falls = .45f * falls + .75f * dot(whole, light) + .9f * folds;
  float sun = asinf(clamp(dot(fly.sun, eye.up), -1, 1)) / DEGREE + .7f;
  int tone = falls > .34f ? LIT : falls > -.12f ? HALF : SHADE;
  *c = veiled(mul(colour_of(tone, sun, luck), k.ink), p, sun, luck);
  return 1;
}

static V ground_colour(const Frame *f, V ray, const Hit *h) {
  Near here = near_pad(h->at);
  float pixel = len(h->p) / f->cam.f * eye.unit; // metres in 1/1080 of the picture's height
  Road road = {0, 0};
  if (here.from < 7 * KM)
    road = road_here(here.south, here.east, pixel / fmaxf(-dot(ray, eye.up), .1f));
  if (road.line >= 1)
    return road_colour(here.south, here.east);

  Dab k = dab_at(f, h, 15, 8, .9f, 900, LAND);
  float own = fmaxf(smooth(PAD_MAP, OWN_MAP, here.from), smooth(4500, 9000, eye.high));
  float seen = lerp(48 * pixel, .4f * k.seen, own); // for shapes, first the same as the morning's
  float shore = road.dam ? DAM : shore_of(k.edge, seen), length = 8;
  float bank = shore <= 0 && shoal_at(h->at) > -120 * KM ? 1 : 0;
  if (bank > 0) { // shallow water takes finer strokes; at its edge they are few and lie far apart
    k = dab_at(f, h, 20, 8, 1.4f, 640, WATER);
    bank = bank_at(k.at, .4f * k.seen) + 44 * KM * (rnd(k.r * 1e4f, 3, 641) - .6f);
    bank -= 200 * KM * smooth(6.5f, 4.5f, sunlight_at(k.at).high); // low sun shows no bottom
  }
  if (shore <= 0 && bank <= 0) {
    length = 14;
    k = dab_at(f, h, 30, length, 1.8f, 600, WATER);
  }
  if (fly.T < MINE && !is_laid(&k))
    return morning_colour(f, ray);
  float luck = k.r - .5f;
  V c;
  if (like_morning(&k)) {
    c = mul(morning_stroke(&k, shore, seen, length), k.ink);
  } else {
    Sunlight sun = sun_over(f, h, &k, shore > 0 ? LAND : WATER);
    int what = shore > 0 ? land_colour(&k, &sun)
               : bank > 0 ? shoal_colour(&k, bank) : water_colour(&k, shore);
    if (shore > 0 && !road.dam && on_beach(f, h, k.edge, shore))
      what = BEACHES;
    c = colour_of(what, sun.high, luck);
    // From high up, small wet islands round the pad are hardly land any more.
    if (shore > 0 && here.from < PAD_MAP && eye.high > 9000 && shore_of(k.edge, 1500) <= 0)
      c = mix(c, colour_of(BRIGHT, sun.high, luck), .6f * smooth(9000, 14000, eye.high));
    float glint = shore <= 0 && sun.high > NIGHT ? from_glint(h) + .14f * luck : 1;
    if (glint < .28f)
      c = glint < .15f ? v3(1, .95f, .80f) : mix(c, v3(1, .93f, .84f), .5f);
    // the shadows of clouds come in one by one
    if (sun.high > NIGHT && rnd(k.r * 1e5f, 9, 645) < smooth(5000, 12000, eye.high) &&
        in_shadow(k.edge, -CLOUD_BASE, sun.to, fmaxf(sun.slope, .24f), .5f * k.scale))
      c = mulv(c, v3(.66f, .56f, .78f));
    c = veiled(mul(c, k.ink), h->p, sun.high, luck);
  }
  return road.line > 0 ? mix(c, road_colour(here.south, here.east), road.line) : c;
}

// ---- the Moon -------------------------------------------------------------------
// As large as it is from here, half a degree, and lit by the same sun: a thin sickle. One sees the
// rest of the ball in the light of the Earth.
static int on_moon(V ray, V *c) {
  const float wide = .0044f; // radians, half of it
  const V at = {.136f, -.432f, -.892f};
  V to = norm(at), off = mul(sub(ray, to), 1 / wide);
  float r2 = dot(off, off);
  if (r2 >= 1)
    return 0;
  V n = mad(off, to, -sqrtf(1 - r2));
  float day = dot(n, fly.sun), sea = noise(3 * n.x + 5, 3 * n.y + 3 * n.z, 457);
  *c = day > .25f ? PAPER_WHITE : day > 0 ? v3(.80f, .72f, .82f)
       : sea > .52f ? v3(.13f, .125f, .32f) : v3(.18f, .17f, .40f);
  return 1;
}

// ---- the air --------------------------------------------------------------------
// From the thickest air to none; after the last comes the dark. In low sun, and by day.
enum { BANDS = 10 };
static const V band[2][BANDS] = {
    {{1, .87f, .52f}, {1, .73f, .46f}, {1, .55f, .47f}, {.92f, .43f, .61f}, {.70f, .41f, .79f},
     {.52f, .35f, .82f}, {.36f, .29f, .76f}, {.22f, .18f, .58f}, {.13f, .095f, .36f},
     {.095f, .066f, .25f}},
    {{.90f, .97f, 1}, {.72f, .91f, 1}, {.52f, .81f, 1}, {.35f, .67f, .97f}, {.25f, .51f, .89f},
     {.18f, .38f, .79f}, {.14f, .27f, .66f}, {.11f, .19f, .50f}, {.09f, .12f, .36f},
     {.08f, .07f, .24f}}};

typedef struct {
  float at;  // which band
  float sun; // over the place where the ray comes lowest, as a sine
} Air;

// How near the ray comes to the sea, metres. Below 0 it meets the ground.
static float lowest(V ray) {
  float up = dot(ray, eye.up), level = sqrtf(fmaxf(1 - up * up, 0));
  return up > 0 ? eye.high : eye.high * level - EARTH_RADIUS * up * up / (1 + level);
}

// By the amount of air along the ray, a step for each 1.25th power of two, and later the farther
// from the sun. Below the horizon the ray first goes down to where the air is thick; where that is
// in the night it is dark.
static Air air_at(V ray) {
  float up = dot(ray, eye.up), long_way = fminf(1 / (fabsf(up) + .03f), 34);
  if (up < 0)
    long_way = 68 - long_way;
  float halvings = fmaxf(lowest(ray), 0) / 5545 - log2f(long_way); // it halves with every 5.5 km
  float from_sun = acosf(clamp(dot(ray, fly.sun), -1, 1));
  float sun = dot(up > 0 ? eye.up : norm(mad(eye.up, ray, -up)), fly.sun);
  float night = 1.6f * smooth(.03f, -.10f, sun) + 10 * smooth(-.16f, -.42f, sun);
  return (Air){1.25f * (5 + halvings) + fminf(1.3f * from_sun, 1.6f) - .4f + night, sun};
}

// By night the air shines faintly by itself: a dim blue rim round the ball, and over it a thin
// line of green, drawn by an uneven hand.
static int airglow(V ray, float sun, V *c) { // sun: a sine
  float low = lowest(ray) / KM;
  if (low > 130 || sun > -.04f)
    return 0;
  float az = atan2f(dot(ray, eye.south), dot(ray, eye.ahead));
  Stroke k = stroke_of(az * 14, .5f, 1, 1, 0, 2.5f, 455);
  float line = lerp(76, 92, k.r), thin = lerp(11, 23, rnd(k.r * 1e5f, 1, 456));
  float dark = smooth(-.04f, -.12f, sun + .05f * (k.r - .5f));
  if (fabsf(low - line) < thin * dark)
    *c = mix(v3(.16f, .33f, .56f), v3(.28f, .55f, .64f), rnd(k.r * 1e5f, 2, 456));
  else if (low < 46 + 22 * k.r)
    *c = mix(v3(.10f, .09f, .29f), v3(.085f, .17f, .44f), dark);
  else
    return 0;
  return 1;
}

// Rows of strokes are parts of a band, a half, a quarter or an eighth, or a whole one; so they sink
// with it and get narrow with it. The zoom of the lens does not count: in the picture where it
// passed a step, all strokes of the sky would change at once.
static V sky_strokes(const Frame *f, V ray) {
  const float nib = .022f; // radians
  float up = dot(ray, eye.up);
  V level = norm(mad(ray, eye.up, -up)), high = norm(mad(eye.up, ray, -up));
  Air air = air_at(ray);
  float az = atan2f(dot(level, eye.south), dot(level, eye.ahead));
  float grow = (air_at(norm(mad(ray, high, .1f * nib))).at - air.at) / .1f; // bands for one nib
  float want = log2f(fmaxf(grow, 1e-3f));
  int wide = clamp(floorf(want + .5f), -6, 0);
  float shrink = sqrtf(fmaxf(1 - up * up, .0025f)), width = exp2f(wide), t = air.at;
  row_middle(&t, width);
  Stroke k = stroke_of(az * shrink / nib * width, t, width, 20, 0, 2.5f, 460 + 7 * (wide + 20));
  float bend = .5f * (noise(k.mid / width * nib * 5 + 40, k.t * .7f, 461) - .5f);
  float at = k.t + (width < .9f ? bend + .30f * (k.r - .5f) : 0);
  V moon;
  if (at >= BANDS)
    return airglow(ray, air.sun, &moon) || on_moon(ray, &moon) ? moon : space_colour(f, ray);
  int i = fmaxf(at, 0);
  float day = floorf(4 * smooth(.10f, .36f, air.sun) + k.r) / 4;
  return mul(mix(band[0][i], band[1][i], fminf(day, 1)), k.ink);
}

// ---- the veil -------------------------------------------------------------------
// The highest clouds there are, of ice, 83 km up and lit by the low sun: thin shreds in bands and
// ripples with wide gaps. We climb through them. Then they lie between us and the ground, and so
// near below us they rush by much faster than that, but slower and slower as we leave them.
#define VEIL_HIGH 83e3f

static float veil_left(void) { // how much of it there is, 0..1. The opening nose wants calm
  return lerp(1, .42f, smooth(43.8f, 45.3f, fly.T)) * smooth(50.5f, 46, fly.T);
}

// How solid it is in this direction, 0..1, and its colour.
static float veil_at(const Frame *f, V ray, V *c) {
  float far = way_to(ray, VEIL_HIGH), much = veil_left();
  if (far <= 0 || much <= 0)
    return 0;
  Hit h = hit_at(ray, far);
  much *= smooth(.24f, .52f, -dot(ray, h.up)); // towards the horizon it would be a white line
  if (much <= 0)
    return 0;
  Dab k = dab_at(f, &h, 6, 46, 3, 990, ICE);
  float x = k.at.along / KM, y = k.at.aside / KM;
  float band = noise(x / 110, y / 15, 991) + .5f * noise(x / 31, y / 4.3f, 992) - .75f;
  float there = expf(-(x - 215) * (x - 215) / 800 - y * y / 130); // a thick one where we come out
  float ripple = cosf(TURN * (x + .35f * y + 5 * noise(x / 40, y / 25, 993)) / 14);
  float torn = noise(h.at.along / (13 * k.seen), k.r * 90, 995); // pointed ends, ragged sides
  float tone = rnd(k.r * 1e5f, 7, 994), wide = lerp(.3f, .85f, rnd(k.r * 1e5f, 8, 994));
  if (k.r > much * fminf(.05f + 1.3f * band + .14f * ripple + .5f * there, .42f) ||
      k.beside > wide * (1.1f - k.on * k.on) * (.35f + 1.1f * torn))
    return 0;
  *c = mul(tone < .3f ? v3(.92f, .97f, 1) : v3(.72f, .85f, 1), k.ink);
  return tone < .3f ? .9f : .55f;
}

// While we climb through the veil, shreds of it shoot past the lens and along the rocket. They are
// so fast that each is seen in one picture only.
static void shreds(Frame *f) {
  const V pale = {.92f, .97f, 1}, blue = {.70f, .83f, 1};
  int picture = floori(fly.T * 24 + .5f);
  int many = 54 * smooth(41.12f, 41.36f, fly.T) * smooth(41.78f, 41.5f, fly.T);
  float level = 10 * (flight_at(fly.T + .05f).down - flight_at(fly.T - .05f).down);
  V way = norm(add(mul(eye.ahead, level), mul(eye.up, fly.rising)));
  float half = f->cam.cy / f->cam.f; // the picture's half height, one metre ahead
  for (int i = 0; i < many; i++) {
    float r = rnd(i, picture, 996), far = 3 + 42 * r * r;
    float x = 3.8f * (rnd(i, picture, 997) - .5f), y = 2.2f * (rnd(i, picture, 998) - .5f);
    V at = add(f->cam.F, add(mul(f->cam.R, x * half), mul(f->cam.U, y * half)));
    V p = mad(f->cam.o, at, far), l = mul(way, far * lerp(.3f, 1.5f, rnd(i, picture, 999)));
    float tone = rnd(i, picture, 1000);
    draw_line(f, sub(p, l), add(p, l), far * lerp(.003f, .009f, tone * tone),
              tone < .4f ? pale : blue,
              (Pen){.min = 1.3f, .fade = lerp(.1f, .5f, tone), .taper = 1});
  }
}

// ---- the lights of the towns ----------------------------------------------------
// One light, `wide` metres and at least `least` dots of a picture 1080 high. The edge of day, a
// cloud over it or the edge of the globe makes it smaller, down to nothing. Returns its place in
// the picture's world, and whether one sees it.
static int light(Frame *f, Chart c, float wide, float least, V colour, V *p) {
  float a = (c.along - eye.along) / EARTH_RADIUS, b = c.aside / EARTH_RADIUS;
  V up = v3(cosf(b) * sinf(a), cosf(b) * cosf(a), sinf(b));
  V way = sub(mul(up, EARTH_RADIUS), eye.from);
  float far = len(way), flat = -dot(way, up) / far;
  float clear = smooth(.02f, .22f, flat) * smooth(-5, -8, sunlight_at(c).high);
  if (clear <= .1f)
    return 0;
  clear *= smooth(.25f, -.03f, cloud_at(c, 4.5f * eye.unit * eye.fine * far / f->cam.f).thick);
  if (clear <= .1f)
    return 0;
  *p = add(f->cam.o, to_world(way));
  float k = before_sky(f, p);
  draw_disc(f, *p, wide * k * clear, colour, least * clear);
  return clear > .3f;
}

// The map is coarser than the list of towns: those on a coast move inland, at most by 55 km.
static Chart on_land(Chart c) {
  const float step = 40 * KM, in = 14 * KM;
  const Chart e = {step, 0}, s = {0, step};
  for (int i = 0; i < 3; i++) {
    float d = shore_of(c, in);
    if (d > in)
      break;
    Chart up = {coast_at(shifted(c, e, 1)) - coast_at(shifted(c, e, -1)),
                coast_at(shifted(c, s, 1)) - coast_at(shifted(c, s, -1))}; // to the inland
    c = shifted(c, up, (in - d) / (hypotf(up.along, up.aside) + 1));
  }
  return c;
}

static void town_lights(Frame *f) {
  const V gold = {1, .74f, .34f}, pale = {1, .92f, .66f}, dim = {.80f, .52f, .24f};
  const V flame = {1, .52f, .20f};
  V p = {0, 0, 0}, q = p;
  Town t, next = town_at(0);
  if (eye.high < 1000 * KM) // from here no night is to be seen
    return;
  for (int i = 0; (t = next).bright; i++) {
    next = town_at(i + 1);
    Chart at = on_land(t.at);
    if (t.bright == 5) {
      if (light(f, at, 22 * KM, 1.9f, flame, &p))
        light(f, at, 10 * KM, 1, pale, &p);
      continue;
    }
    for (int j = 0; j < 4 * (t.bright - 1); j++) { // what lies round about
      float a = TURN * rnd(i, j, 650), r = (20 + 26 * t.bright * rnd(i, j, 651)) * KM;
      light(f, (Chart){at.along + r * cosf(a), at.aside + r * sinf(a)}, 6 * KM, .85f, dim, &p);
    }
    int on = light(f, at, (5 + 6 * t.bright) * KM, .9f + .5f * t.bright, gold, &p);
    if (t.bright > 1)
      light(f, at, (1 + 3.6f * t.bright) * KM, .4f + .3f * t.bright, pale, &p);
    if (!t.thread)
      continue;
    Chart to = shifted(on_land(next.at), at, -1), beside = {-to.aside, to.along};
    float l = hypotf(to.along, to.aside);
    int n = l / (46 * KM) + 1;
    for (int j = 1; j <= n; j++) {
      float u = (j - .5f * rnd(i, j, 652)) / n, off = j < n ? rnd(i, j, 653) - .5f : 0;
      Chart c = shifted(shifted(at, to, u), beside, 26 * KM / l * off);
      int here = light(f, c, 5.5f * KM, .85f, dim, &q);
      if (on && here)
        draw_line(f, p, q, 0, dim, (Pen){.min = .9f, .fade = .45f});
      p = q, on = here;
    }
  }
}

// From film.over.
void earth_over(Frame *f) {
  if (fly.T > T_CLOUDS && fly.T < EARTH_GONE) {
    shreds(f);
    town_lights(f);
  }
}

// ---- all of it ------------------------------------------------------------------
static V under_veil(const Frame *f, V ray) {
  Hit h;
  V c;
  if (fly.T < T_CLOUDS)
    return morning_colour(f, ray);
  if (fly.T < HEAPS_GONE && on_heap(f, ray, &c))
    return c;
  if (meets_cloud(f, ray, &h))
    return cloud_colour(f, &h);
  float far = way_to(ray, 0);
  if (far <= 0) // no sky was in the picture just then
    return sky_strokes(f, ray);
  if (fly.T < MINE_FROM)
    return morning_colour(f, ray);
  h = hit_at(ray, far);
  return ground_colour(f, ray, &h);
}

V outside(const Frame *f, V ray) {
  V ice = {0, 0, 0};
  float solid = veil_at(f, ray, &ice);
  return mix(under_veil(f, ray), ice, solid);
}

float dark_sky(V ray) {
  if (fly.T > EARTH_GONE)
    return 1;
  float up = dot(ray, eye.up);
  return up < -sinf(eye.dip) ? 0 : smooth(BANDS - 1, BANDS + 1, air_at(ray).at);
}
