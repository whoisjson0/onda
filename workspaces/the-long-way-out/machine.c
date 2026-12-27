// machine.c: the craft on its way through the dark. How the sun lights it out there, the flash on
// its golden record, the light of the worlds, its night behind Neptune, and at last the light of
// the nebula. And its thrusters.
#include "story.h"
#include "keys.h" // blow[]; it needs the times in story.h

#define OUT_THERE T_MAST_OUT // from here on it is drawn here; before that in craft.c

// The light of the sun gets weaker, paler and cooler on the way out.
static V sunlight(void) {
  static const struct { float T; V c; } level[] = {
      {96, {1, 1, 1}},           {106, {.94f, .93f, .97f}}, {124, {.87f, .85f, .94f}},
      {133, {.80f, .78f, .92f}}, {146, {.72f, .69f, .88f}}};
  V c = level[0].c;
  for (int i = 1; i < COUNT(level); i++)
    c = mix(c, level[i].c, clamp((fly.T - level[i - 1].T) / (level[i].T - level[i - 1].T), 0, 1));
  return c;
}

// ---- the light of the worlds ----------------------------------------------------
// How large a world stands in the sky, and how much of its lit side one sees, says how strongly it
// lights the craft. Its light comes from the middle of that lit part, and from everywhere if the
// world fills much of the sky.
static Glow glow_of(V way, float size, V colour) {
  float far = len(way), wide = fminf(size / far, .98f);
  V to = mul(way, 1 / far), aside = mad(fly.sun, to, -dot(fly.sun, to));
  float lit = .5f - .5f * dot(to, fly.sun);
  return (Glow){norm(mad(to, aside, wide * (1 - lit))), colour,
                smooth(.14f, .50f, wide * sqrtf(lit)), wide, .48f * smooth(.10f, .34f, wide), 0};
}

// Io is small, but bright, and passes close behind the dish. One sees its light wander over it, for
// only what looks towards Io gets it. Half a yellow over the violet shade would be grey, so it
// comes stroke by stroke.
static Glow light_of_io(Glow g) {
  float lit = .5f - .5f * dot(norm(world_from(W_IO)), fly.sun);
  g.strength = smooth(.08f, .22f, g.wide) * smooth(.06f, .40f, lit);
  g.wide = fmaxf(g.wide, .26f);
  g.rest = 0;
  g.strokes = 1;
  return g;
}

// Over the lit side of Saturn's rings light comes from below, as from a long strip of ground.
static Glow glow_of_rings(void) {
  V place = mul(world_from(W_SATURN), -1), up = world_pole(W_SATURN);
  if (dot(fly.sun, up) < 0)
    up = mul(up, -1);
  float high = dot(place, up);
  V level = mad(place, up, -high);
  float out = len(level), a = C_IN - out, b = A_OUT - out, h = fmaxf(high, 1e-3f);
  float below = .5f * (b / hypotf(b, h) - a / hypotf(a, h)),
        beside = .5f * (h / hypotf(a, h) - h / hypotf(b, h));
  V to = norm(add(mul(up, -below - 1e-3f), mul(level, beside / out)));
  float strength = smooth(.15f, .85f, below) * smooth(0, .035f, high);
  return (Glow){to, {1, .84f, .58f}, strength, 1, .48f, 0};
}

// Each begins and ends at a strength of 0, so none pops.
static void add_glow(Glow g[GLOWS], int *n, Glow it) {
  if (it.strength > 1e-3f && *n < GLOWS)
    g[(*n)++] = it;
}

// ---- the last light ---------------------------------------------------------------
// The star's own wave clears the sky behind the craft, and where it has passed, the craft is lit as
// by a sun once more: from the right, a little from below, where the star stands. The water under
// the word sends some teal up to it.
#define WAVE_FAST 35.f // metres a second, as it seems to pass
#define WAVE_HERE (T_BLAST + .18f) // it is at the middle of the craft
static float wave_is_at(void) { return WAVE_FAST * (fly.T - WAVE_HERE); }

static V last_light(const Frame *f) {
  return norm(add(mul(f->cam.R, .80f), add(mul(f->cam.U, -.12f), mul(f->cam.F, -.58f))));
}

int glows_now(const Frame *f, Glow g[GLOWS]) {
  static const struct { Which world; V colour; } them[] = {
      {W_JUPITER, {1, .68f, .32f}},   {W_IO, {1, .76f, .20f}},
      {W_SATURN, {1, .77f, .40f}},    {W_URANUS, {.55f, .95f, .90f}},
      {W_NEPTUNE, {.33f, .50f, 1}},   {W_TRITON, {1, .67f, .69f}}};
  int n = 0;
  if (fly.T < T_JUPITER) { // the Earth's light begins when the probe comes free
    Glow earth = glow_of(mul(fly.middle, 1 / EARTH_RADIUS), 1, v3(.42f, .64f, 1));
    earth.strength *= smooth(T_BURNT, T_TURN + .6f, fly.T);
    add_glow(g, &n, earth);
  }
  for (int i = 0; i < COUNT(them); i++) {
    Which w = them[i].world;
    V at;
    float r;
    if (!world_place(f, w, &at, &r)) // not in this part of the flight
      continue;
    Glow it = glow_of(world_from(w), world_size(w), them[i].colour);
    add_glow(g, &n, w == W_IO ? light_of_io(it) : it);
    if (w == W_SATURN)
      add_glow(g, &n, glow_of_rings());
  }
  // At last the river of stars lights the side that looks away from the sun.
  float river = .60f * smooth(140, 146, fly.T);
  add_glow(g, &n, (Glow){space_dir(0, 0), {.70f, .46f, 1}, river, .8f, .48f, 0});
  if (fly.T > T_BLAST)
    add_glow(g, &n, (Glow){norm(add(mul(f->cam.U, -.85f), mul(f->cam.F, -.45f))),
                           {.20f, .62f, .90f}, .62f, .25f, 0, 1});
  return n;
}

static float night(void) { // Neptune hides the sun. Later its light is back at once
  return fly.T + 1e-3f < T_ECLIPSE_OVER ? smooth(T_ECLIPSE - .10f, T_ECLIPSE + .26f, fly.T) : 0;
}

// The first time the gold jumps up in one picture and then sinks a little; the last time it comes
// softly and goes slowly.
static float gleam(void) {
  float t = fly.T - T_RECORD + 1e-3f;
  float first = t < 0 ? 0 : 1 - .55f * smooth(.4f, 1.6f, t);
  float last = smooth(T_GLINT - .9f, T_GLINT, fly.T) * smooth(T_GLINT + 2.2f, T_GLINT + .5f, fly.T);
  return fly.T < T_ECLIPSE ? first : last;
}

// ---- the name on the record -------------------------------------------------------
// Among the pillars the camera comes so near that one can read who made the film. As if the record
// were played, light runs once round it, and the letters stay bright where it has been.
static float shining(void) { // the light swells up as it starts and dies away after its turn
  float comes = (fly.T - T_NAME) / .5f, goes = (fly.T - T_NAME_LIT) / .7f;
  return clamp(comes, 0, 1) * (1 - clamp(goes, 0, 1));
}

static float playing(void) { // radians; it starts and ends slowly
  float u = clamp((fly.T - T_NAME) / (T_NAME_LIT - T_NAME), 0, 1);
  return TURN * u - .6f * sinf(TURN * u);
}

// How near the camera is, 0 at `far` metres and 1 at `near`, as the eye counts them: by their
// share.
static float near_by(const Frame *f, float far, float near) {
  return smooth(logf(far), logf(near), logf(len(f->cam.o)));
}

static void add_edge(Probe *p, DishEdge it) {
  if (it.pen.fade < 1 && p->edges < EDGES)
    p->edge[p->edges++] = it;
}

// The last light before the night, on the edge of the dish. In the night the ring of light round
// Neptune draws cold lines along all edges that look there. Then the sun comes back on the beat:
// everything flashes up, strongest in the first picture, and the sun stays behind the dish.
static void light_from_behind(const Frame *f, Probe *p) {
  float gone = fly.T - T_ECLIPSE, back = fly.T - T_ECLIPSE_OVER + 1e-3f;
  float left = gone < 0 ? 0 : smooth(.42f, .10f, gone);
  float cold = smooth(.10f, .60f, gone) * smooth(.30f, 0, back);
  float first = back < 0 ? 0 : powf(fmaxf(1 - back, 0), 3);
  // a solid line would get a shaded side, so each is a little faded
  if (left > 0)
    add_edge(p, (DishEdge){fly.sun, PAPER_WHITE, lerp(.10f, 1.5f, left), lerp(.010f, .038f, left),
                           {.min = 1.2f * left, .fade = .025f}});
  if (cold > 0) {
    V from = norm(world_from(W_NEPTUNE));
    p->rim = (RimLight){from, {.56f, .68f, 1}, cold};
    add_edge(p, (DishEdge){from, {.40f, .46f, .86f}, 3.05f, 0, {1.6f, 1 - .80f * cold, 0, 0}});
    add_edge(p, (DishEdge){from, {.82f, .92f, 1}, 2.1f, .036f, {2, 1 - .97f * cold, 0, 0}});
  }
  float behind = smooth(.05f, .35f, -dot(norm(f->cam.o), fly.Y));
  float lit = back < 0 ? 0 : behind * smooth(147, 143, fly.T);
  if (first > 0)
    p->rim = (RimLight){fly.sun, {1, .93f, .80f}, first};
  if (lit > 0)
    add_edge(p, (DishEdge){fly.sun, PAPER_WHITE, lerp(1.35f, 1.7f, first),
                           lerp(.024f, .070f, first),
                           {.min = lerp(1, 2.2f, first) * lit, .fade = 1 - .975f * lit}});
}

static Probe craft_now(const Frame *f) {
  Probe p = probe_at(v3(0, 0, 0), fly.Y, fly.X);
  p.light = sunlight();
  p.night = night();
  p.used = smooth(T_ECLIPSE + .1f, T_ECLIPSE + .8f, fly.T) * smooth(138, 134, fly.T);
  p.gleam = gleam();
  p.nebula = smooth(T_PILLARS - 3.5f, T_PILLARS - .5f, fly.T);
  p.star = space_dir(6, 9); // the great star of pillars.c, as it rises
  p.near = p.nebula * near_by(f, 15, 4);
  p.gold = p.nebula * near_by(f, 30, 20);
  if (p.near > 0)
    add_edge(&p, (DishEdge){p.star, {1, .76f, .38f}, 1.9f, .022f,
                            {1.6f, 1 - .975f * p.near, 0, 0}});
  p.plays = playing();
  p.shines = shining();
  p.wave = f->cam.R;
  p.waved = wave_is_at();
  p.name = smooth(T_BACK + 2.8f, T_BACK + 1.9f, fly.T);
  light_from_behind(f, &p);
  return p;
}

// ---- thrusters --------------------------------------------------------------------
// After a blow the craft swings, see blow[] in keys.h. Two or three short puffs stop it, each from
// that corner of the body where it works against the swing and where we see it well.
#define PUFF (5 / FPS)  // seconds from its first picture to its last
#define FIRST_PUFF .10f // seconds after the blow
#define NEXT_PUFF .34f
static const float CORNER = .936f, LOWER = -.235f; // of the body, in metres from its middle

typedef struct { V at, way; } Nozzle; // way: where the gas goes

// How fast the craft swings t seconds after a blow, as an axis. g: how it lies then
static V swinging(int i, float t, const Flight *g) {
  float turn = TURN * (float)blow[i].rate, fades = (float)blow[i].fades;
  float fast = expf(-t / fades) * (turn * cosf(turn * t) - sinf(turn * t) / fades);
  return mul(add(mul(g->X, (float)blow[i].pitch),
                 add(mul(g->Z, (float)blow[i].yaw), mul(g->Y, (float)blow[i].roll))), fast);
}

static Nozzle best_nozzle(int i, float since) {
  Flight g = flight_at((float)blow[i].T + since);
  V swing = norm(swinging(i, since, &g)), eye = norm(camera_place(g.T));
  Nozzle best = {0};
  float most = -9;
  for (int k = 0; k < 30; k++) { // ten corners; from each it goes down or to one of two sides
    float a = (k / 3 + .5f) * .628319f;
    V out = add(mul(g.X, sinf(a)), mul(g.Z, cosf(a))), round = cross(g.Y, out);
    V way = k % 3 ? mul(round, k % 3 == 1 ? 1 : -1) : mul(g.Y, -1);
    V at = add(mul(out, CORNER), mul(g.Y, LOWER));
    way = norm(mad(way, out, .5f));
    // The push goes against the gas, and it should turn the craft against its swing. In the
    // picture the gas should go sideways, and away from the craft.
    V aside = mad(way, eye, -dot(way, eye)), edge = norm(mad(at, eye, -dot(at, eye)));
    float good = dot(cross(at, way), swing) + 1.5f * dot(aside, edge) - fabsf(dot(at, eye));
    if (good > most)
      most = good, best = (Nozzle){at, way};
  }
  return best;
}

// Gas that shoots out into nothing spreads at once: pale strokes in a wide fan, white ones in its
// middle that are gone sooner. age: 0..1
static void puff(Frame *f, Nozzle n, float age, int seed) {
  enum { WHITE = 4, ALL = 13 };
  float metre = f->cam.f / len(sub(f->cam.o, n.at)) / (f->cam.cy / 540); // in 1/1080 of the height
  float reach = clamp(80 / metre, 1.5f, 4), grown = 1 - (1 - age) * (1 - age);
  V side = norm(cross(n.way, sub(n.at, f->cam.o)));
  for (int i = ALL - 1; i >= 0; i--) {
    int white = i < WHITE;
    float r = rnd(i, 1, seed), row = white ? (i + .5f) / WHITE : (i - WHITE + .5f) / (ALL - WHITE);
    float a = (2 * row - 1) * (white ? .13f : .36f) + .06f * (r - .5f);
    float far = reach * lerp(.5f, 1, grown) * (white ? .62f : 1 - fabsf(a)) * lerp(.7f, 1, r);
    float from = far * .9f * smooth(white ? .1f : .3f, white ? .9f : 1.15f, age);
    V way = norm(mad(n.way, side, a)), c = white ? PAPER_WHITE : v3(.76f, .77f, .98f);
    draw_line(f, mad(n.at, way, from), mad(n.at, way, far), reach * (white ? .06f : .10f), c,
              (Pen){.min = 1.8f, .fade = lerp(white ? .05f : .35f, .85f, age * age), .taper = 1});
  }
}

static void thrusters(Frame *f) {
  for (int i = 0; i < COUNT(blow); i++) {
    float since = fly.T + 1e-3f - (float)blow[i].T - FIRST_PUFF;
    int k = floori(since / NEXT_PUFF), puffs = 2 + i % 2;
    float age = (since - k * NEXT_PUFF) / PUFF;
    if (blow[i].T < T_FREE || k < 0 || k >= puffs || age >= 1)
      continue;
    puff(f, best_nozzle(i, FIRST_PUFF + k * NEXT_PUFF), age, 410 + 3 * i + k);
  }
}

void craft_out_there(Frame *f) {
  if (fly.T < OUT_THERE)
    return;
  Probe p = craft_now(f);
  if (fly.T > T_BLAST) { // before the wave comes nothing of it is lit so
    float lit = smooth(WAVE_HERE - .05f, WAVE_HERE + .10f, fly.T);
    f->sun = last_light(f);
    p.light = v3(1, .92f, .76f);
    p.rim = (RimLight){f->sun, {1, .78f, .36f}, lit};
    add_edge(&p, (DishEdge){f->sun, {1, .82f, .42f}, 1.5f, .02f, {2, 1 - .975f * lit, 0, 0}});
  }
  probe(f, &p);
}

void craft_lights(Frame *f) {
  thrusters(f);
  Probe p = craft_now(f);
  V spot = add(probe_places(&p).record, add(mul(p.X, .06f), mul(p.Y, .07f)));
  const V core = {1, .99f, .90f}, gold = f->ink[PROBE_GOLD][0];
  drawn_star(f, spot, 220 * flash_at(T_RECORD, 2 / FPS, 8 / FPS), core, gold);
  drawn_star(f, spot, 170 * flash_at(T_GLINT, .35f, 1.1f), core, gold);
  float runs = smooth(T_NAME, T_NAME + .25f, fly.T) * smooth(T_NAME_LIT, T_NAME_LIT - .5f, fly.T);
  drawn_star(f, probe_places(&p).light, 150 * runs, core, gold);
}
