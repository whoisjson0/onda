// wild.c: a film made up out of a number, for tests/wild.sh. SEED: which film. WILD: 1 tame, 2 with
// numbers far too large or small, 3 also with some that are none.
#define film film_as_const // here it is filled in before main()
#include "onda.h"
#undef film
#include <stdio.h>
#include <stdlib.h>

// ---- numbers --------------------------------------------------------------------
static unsigned long long state, seed;
static int wild;

static unsigned next(void) {
  state ^= state << 13;
  state ^= state >> 7;
  state ^= state << 17;
  return (unsigned)(state >> 20);
}
static float real(float a, float b) { return a + (b - a) * (next() % 1000003) / 1000003.f; }
static int whole(int a, int b) { return a + (int)(next() % (unsigned)(b - a + 1)); }
static int often(int percent) { return whole(0, 99) < percent; }
static float any(float a, float b) { // mostly from a to b
  static const float odd[] = {0,     -0.f,   1e-30f, 1e9f, -1e9f, 3e12f,
                              1e20f, -1e20f, 1e-9f,  -1,   1e6f};
  if (wild >= 2 && often(4))
    return odd[whole(0, COUNT(odd) - 1)];
  if (wild >= 3 && often(2))
    return often(50) ? NAN : often(50) ? INFINITY : -INFINITY;
  return real(a, b);
}
static V place(float r) { return v3(real(-r, r), real(-r, r), real(-r, r)); }
static V any_place(float r) { return v3(any(-r, r), any(-r, r), any(-r, r)); }
static V colour(void) { return v3(real(0, 1), real(0, 1), real(0, 1)); }
static V way(void) { return norm(place(1)); }

// ---- the film -------------------------------------------------------------------
Film film;
static Shot shots[4];
static Look looks[3];
static Material kinds[24];
static Lie lies[ONDA_INKS];
static struct { int shape, inks; float high, often, bend; } land; // of the ground and the path

static float height(float x, float z) {
  float y = land.high * sinf(x * land.often) * cosf(z * land.often * 1.3f);
  return land.shape == 1   ? y + 3 * land.high * noise(x * .01f, z * .01f, 7)
         : land.shape == 2 ? y + (x > 50 ? 200 : 0)
         : land.shape == 3 ? y + 20000
                           : y;
}
static int kind(V p, V n) { return floori(p.x * .05f + p.z * .031f) & 3 ? 0 : land.inks; }
static int hole(V a, V b, V c, V d, float cell) { return a.x > 5 && a.x < 40 && cell < 50; }
static float path_side(float z) { return land.bend * sinf(z * .01f); }
static float path_height(float z) { return .2f * land.bend * cosf(z * .013f); }

static V paint_all(const Frame *f, Spot *s) { // shows most of what a spot is told
  float k = noise(s->local.x, s->local.z + s->p.y, s->mat);
  s->glow = s->mat % 5 == 3 && k > .7f;
  s->plain = s->mat % 5 == 1;
  return mix(mulv(f->ink[s->id & 3][s->tone], f->lit[s->tone]),
             v3(k, .5f + s->jn, s->shadow),
             .3f + .1f * wander(s->s * .1f + s->t, s->id) + .05f * sinf(s->dist + s->nl));
}
static V lamp(const Frame *f, const Spot *s, V c) {
  return mix(c, v3(1, .9f, .5f), clamp(1 - len(sub(s->p, f->cam.o)) * .01f, 0, .5f));
}
static void round_flow(const Frame *f, const Spot *s, Course *w) {
  float r = hypotf(s->p.x, s->p.z) + .01f, row = fmaxf(mid_row(r, w->width), .01f);
  V p = v3(s->p.x / r, 0, s->p.z / r);
  w->s = atan2f(p.z, p.x) * row;
  w->t = r;
  w->around = 6.2832f * row;
  w->across = p;
  w->along = mul(v3(-p.z, 0, p.x), r / row);
  w->seed = s->id & 3;
}
static void straight_flow(const Frame *f, const Spot *s, Course *w) {
  w->s = s->p.x;
  w->t = s->p.y + s->p.z * .3f;
  w->along = v3(1, 0, 0);
  w->across = v3(0, 1, .3f);
  w->length = 3;
}

// ---- things ---------------------------------------------------------------------
static Part part(void) {
  return (Part){whole(2, film.n_materials - 1), whole(0, 2), whole(0, 70000),
                (often(20) ? NEARSIZE : 0) | (often(20) ? RIDES : 0) | (often(30) ? CASTS : 0)};
}
static void grown(Frame *f, float x, float z, float near, int a, int b) {
  int group = group_begin(f);
  if (often(50))
    tree(f, v3(x, film.ground.height ? height(x, z) : 0, z), real(1, 9), hash(a, b, 1),
         whole(3, 7), part());
  else
    line(f, v3(x, 0, z), v3(x, 6, z), .3f, colour(), (Pen){0});
  group_end(f, group, x, z);
}
static int is_gone(float x, float z) { return floori(x) & 1; }

static void turned(Frame *f) { // the profile has no more than large numbers: lathe() refuses others
  V profile[12];
  int n = whole(2, COUNT(profile)), before = wild;
  float y = 0, r = often(30) ? 0 : real(0, 5);
  if (wild == 3)
    wild = 1;
  for (int i = 0; i < n; i++) {
    profile[i] = v3(r, y, often(20) ? real(-1, 1) : 0);
    y += often(80) ? any(-2, 4) : 0;
    r = often(15) ? 0 : often(10) ? r : any(0, 5);
    r = often(10) ? -r : r;
  }
  if (often(20))
    profile[n - 1] = profile[0];
  V x = often(60) ? v3(1, 0, 0) : place(2), y_axis = often(60) ? v3(0, 1, 0) : place(2),
    z = often(60) ? v3(0, 0, 1) : place(2);
  lathe(f, place(20), often(3) ? v3(0, 0, 0) : x, y_axis, z, profile, n,
        often(5) ? 1000 : whole(3, 40), part());
  wild = before;
}
static void thing(Frame *f, int each_frame) {
  V c = any_place(often(70) ? 20 : 200);
  switch (whole(0, 9)) {
  case 0:
    box(f, c, any_place(6), any_place(6), any_place(6), part());
    break;
  case 1:
    box(f, c, v3(any(0, 8), 0, 0), v3(0, any(0, 8), 0), v3(0, 0, often(20) ? 0 : any(0, 8)),
        part());
    break;
  case 2:
    lump(f, c, any(0, 8), any(0, 2), any(0, 1), often(50) ? whole(0, 9) : (int)next(), any(-9, 9),
         way(), whole(3, 32), whole(2, 24), part());
    break;
  case 3:
    tree(f, c, any(0, 20), (int)next(), whole(0, 9), part());
    break;
  case 4:
    tri(f, c, add(c, any_place(9)), add(c, any_place(9)), way(), way(), way(), place(3), place(3),
        place(3), part());
    break;
  case 5:
    quad(f, c, add(c, place(9)), add(c, place(9)), add(c, place(9)), way(), part());
    break;
  case 6:
    line(f, c, add(c, any_place(20)), any(0, 3), colour(),
         (Pen){real(-1, 6), often(50) ? 0 : real(-1, 2), often(30), often(50)});
    break;
  case 7:
  case 8:
    turned(f);
    break;
  case 9:
    if (each_frame)
      powder(f, c, any(0, 9), any(0, 1), (int)next(), any(-7, 7));
    else if (often(60))
      scatter(f, real(4, 40), real(5, 90), whole(-5, 5), grown);
  }
}

// ---- the frame ------------------------------------------------------------------
enum { SCENE = 1, WORLD, SCENERY, CASTERS, OVER };

static void begin(const Frame *f, int what) { // the same numbers for the same shot and moment
  int ms = f->t * 1000;
  state = seed * 2654435761ull + what * 7919 + (f->shot - film.shots) * 104729 +
          (what == WORLD ? ms * 31 : 0) + 88172645463325252ull;
  for (int i = 0; i < 8; i++)
    next();
}
static void things(Frame *f, int what, int percent) {
  begin(f, what);
  if (what == WORLD && often(20))
    hide_groups(f, is_gone);
  if (often(percent))
    for (int left = whole(1, 14); left > 0; left--)
      thing(f, what == WORLD);
}
static void scenery(Frame *f) { things(f, SCENERY, 85); }
static void casters(Frame *f) { things(f, CASTERS, 100); }
static void world(Frame *f) {
  things(f, WORLD, 85);
  if (often(40))
    for (int i = 0; i < 20; i++)
      powder(f, place(12), real(.5f, 7), real(.05f, .9f), i * 977 + whole(0, 999), real(0, 6));
}

static void point_camera(Frame *f) {
  V from = v3(real(-60, 60), real(1, 40), real(-60, 60)), at = place(15);
  V move = place(often(50) ? 1 : 30);
  if (often(10)) { // straight up or down
    at = add(from, v3(0, often(50) ? 5 : -5, 0));
    move = v3(0, 0, 0);
  }
  if (often(10))
    from.y = often(50) ? -50 : 3000;
  if (often(5))
    from = mul(from, 1000);
  float degrees = often(10) ? 1 : often(10) ? 170 : real(5, 120), turn = often(50) ? 3 : 0;
  float roll = often(50) ? 0 : real(-4, 4), shake = often(70) ? 0 : real(0, 5);
  camera(f, add(from, mul(move, f->u * 3)), add(at, mul(move, f->u * turn)), degrees, roll, shake);
}
static void light(Frame *f) {
  if (often(40))
    f->sun = often(30) ? v3(0, often(70) ? 1 : -1, 0) : place(3);
  if (often(10))
    f->sun = v3(sinf(f->t), .5f, cosf(f->t));
  f->inside = often(20);
  f->shadows = !often(15);
  if (often(30))
    f->shadow_size = often(20) ? 1e-3f : often(20) ? 1e5f : real(1, 300);
  if (often(10))
    f->shadow_at = place(100);
  f->all_cast = often(20);
  if (often(30)) {
    f->sunline = real(-10, 20);
    f->sunline_rough = any(0, 9);
    f->lit_from = real(-.5f, 1);
    f->half_from = real(-1, .4f);
  }
  if (often(40))
    f->fog = (Haze){any(0, 60), any(0, 400), often(20) ? -1 : real(0, 1)};
}
static void sky(Frame *f) {
  if (often(40)) {
    f->sky.clouds = 1;
    f->sky.drift = any(-9, 9);
  }
  if (often(40)) {
    f->sky.stars = real(0, 1);
    f->sky.turn = any(-9, 9);
  }
  for (int left = often(30) ? whole(1, 4) : 0; left > 0; left--) {
    f->sky.ring[left - 1].size = real(0, 1.2f);
    f->sky.ring[left - 1].amount = real(0, 1);
    f->sky.ring[left - 1].c = colour();
  }
  if (often(10))
    f->sky.disc_size = any(0, 1);
  f->sky.opening[0] = colour();
  f->sky.opening[1] = colour();
}
static void lens(Frame *f) {
  if (often(30))
    f->velocity = often(50) ? mul(way(), real(30, 90)) : v3(0, 0, 80);
  if (often(20)) {
    f->flare.at = place(20);
    f->flare.core = colour();
    f->flare.warm = colour();
    f->flare.size = any(0, 1.4f);
    f->flare.turn = any(-4, 4);
  }
  if (often(12)) {
    f->flash.on = 1;
    f->flash.dark = colour();
    f->flash.mid = colour();
    f->flash.light = colour();
  }
  if (often(15)) {
    f->focus.amount = any(0, 2);
    f->focus.x = any(0, 1);
    f->focus.c = colour();
  }
  if (often(20))
    f->punch = real(0, 1.2f);
}
static void scene(Frame *f) {
  begin(f, SCENE);
  if (often(40))
    use_look(f, wild == 3 ? real(-1, 4) : any(-1, 4)); // it refuses what is no number
  point_camera(f);
  light(f);
  sky(f);
  lens(f);
}
static void over(Frame *f) {
  begin(f, OVER);
  for (int left = whole(0, 5); left > 0; left--)
    switch (whole(0, 3)) {
    case 0:
      draw_line(f, place(20), any_place(20), any(0, 2), colour(),
                (Pen){real(0, 4), often(50) ? 0 : real(0, 1), often(50)});
      break;
    case 1:
      draw_disc(f, any_place(20), any(0, 6), colour(), real(0, 4));
      break;
    case 2:
      draw_star(f, any_place(20), any(0, 2), colour(), colour());
      break;
    case 3:
      draw_streaks(f, (Streaks){whole(0, 60), real(0, 1), real(1, 30), real(0, 4), real(0, 4),
                                colour()});
    }
}

static void sound(float (*out)[2], int n, const int *begins) {
  state = seed + 99;
  for (int i = 0; i < 9; i++)
    next();
  for (int i = 0; i < n; i++) {
    out[i][0] = sinf(i * .01f) * (often(1) ? 1.7f : .9f);
    out[i][1] = often(1) ? any(-1, 1) : real(-1, 1);
  }
  if (often(30)) // one place too far, which the engine must notice
    out[often(50) ? n : -1][0] = 1;
}

// ---- before main() --------------------------------------------------------------
static void make_look(Look *l) {
  for (int i = 0; i < ONDA_INKS; i++)
    for (int tone = 0; tone < 3; tone++)
      l->ink[i][tone] = colour();
  for (int i = 0; i < COUNT(l->band); i++)
    l->band[i] = colour();
  l->sun = colour();
  l->haze = colour();
  l->under = colour();
  if (often(50))
    for (int tone = 0; tone < 3; tone++)
      l->lit[tone] = colour();
}
static void make_material(Material *m) {
  static const unsigned flags[] = {NEARSIZE, RIDES,    CASTS,     ROUND,  LOCAL,    STEADY, HAZENOW,
                                   NOEDGE,   NOCREASE, UNSMEARED, FACETS, OWNLIGHT, GLEAMS, EVEN};
  m->name = "made up";
  m->ink = whole(0, ONDA_INKS - 1);
  for (int i = 0; i < COUNT(flags); i++)
    if (often(22))
      m->flags |= flags[i];
  if (often(20))
    m->flags |= LIFTS;
  if (often(20)) {
    m->along = mul(way(), real(.3f, 3));
    m->across = mul(way(), real(.3f, 3));
  }
  m->nib = often(40) ? real(1, 80) : 0;
  m->length = often(40) ? real(.5f, 20) : 0;
  m->gap = often(40) ? real(-1, 1) : 0;
  m->outline = often(20) ? real(0, 1) : 0;
  m->haze = often(20) ? real(0, 1) : 0;
  m->paint = often(45) ? paint_all : 0;
  m->flow = !often(10) ? 0 : often(50) ? round_flow : straight_flow;
}
static void make_ground(void) {
  Ground *g = &film.ground;
  land.shape = whole(0, 3);
  land.high = often(20) ? 0 : real(0, 30);
  land.often = real(.001f, .05f);
  land.inks = whole(0, 5);
  g->height = height;
  g->kind = often(60) ? kind : 0;
  g->hole = often(20) ? hole : 0;
  if (often(60)) {
    g->lie = lies;
    g->n_lies = COUNT(lies);
    for (int i = 0; i < COUNT(lies); i++)
      lies[i] = (Lie){often(30) ? way() : v3(0, 0, 0), often(50) ? real(1, 9) : 0, often(30),
                      often(30)};
  }
  g->size = often(30)   ? 48 << whole(0, 8)
            : often(30) ? real(20, 9000)
            : often(10) ? real(.5f, 30)
                        : 768;
  g->x = often(20) ? real(-500, 500) : 0;
  g->z = often(20) ? real(-500, 500) : 0;
}
static int number(const char *name) {
  const char *text = getenv(name);
  if (!text)
    fprintf(stderr, "wild.c needs %s\n", name), exit(2);
  return atoi(text);
}
__attribute__((constructor)) static void make_film(void) {
  static const char *names[] = {"a", "b", "c", "d"};
  seed = number("SEED");
  wild = number("WILD");
  state = seed * 11400714819323198485ull + 88172645463325252ull;
  for (int i = 0; i < 20; i++)
    next();
  film.shots = shots;
  film.n_shots = whole(1, COUNT(shots));
  int one_take = often(25);
  for (int i = 0; i < film.n_shots; i++)
    shots[i] = (Shot){often(20) ? .05f : real(.1f, 2), scene, names[i],
                      .hold = often(30) ? whole(2, 5) : 0, .take = one_take ? 7 : 0};
  film.looks = looks;
  film.n_looks = whole(1, COUNT(looks));
  for (int i = 0; i < film.n_looks; i++)
    make_look(&looks[i]);
  film.materials = kinds;
  film.n_materials = whole(3, COUNT(kinds));
  for (int i = 1; i < film.n_materials; i++)
    make_material(&kinds[i]);
  film.early = often(25);
  film.powder_ink = whole(0, ONDA_INKS - 1);
  if (often(65))
    make_ground();
  if (often(50)) {
    land.bend = real(0, 40);
    film.path.x = path_side;
    film.path.y = often(60) ? path_height : 0;
    film.path.bed = often(60) ? real(0, 10) : 0;
  }
  if (often(40))
    film.haze = (Haze){real(0, 100), real(0, 1000), often(20) ? -1 : real(0, 1)};
  film.scenery = scenery;
  film.casters = often(40) ? casters : 0;
  film.world = often(85) ? world : 0;
  film.over = often(60) ? over : 0;
  film.light = often(30) ? lamp : 0;
  film.sound = often(30) ? sound : 0;
}
