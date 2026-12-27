// sides.c: one question, asked of C and of the graphics chip. tests/bridge.sh puts it in the place
// of marker.c, shadowed.c and camera.c, which it holds, so that their static functions can be asked.
// answer() is C here; the bridge takes it, and all it calls, for the chip (probe.metal).
#include "sides.h"
#include <stdlib.h>
#include <string.h>
#define draw_surfaces draw_surfaces_in_c
#include "parts/marker.c"
#undef draw_surfaces
#include "parts/camera.c"
#include "parts/shadowed.c"

// Four keys from second 0 on, and a moment. Every eighth time the first two stand at one moment: a jump.
static float keys_of(Case c, V *key) {
  float wide = (c.i & 7) * .5f;
  key[0] = v3(0, c.a * .001f, 0);
  key[1] = v3(wide, c.b * .001f, 0);
  key[2] = v3(wide + 1 + (c.i >> 3 & 3), c.i * .001f, 0);
  key[3] = v3(wide + 9, c.a * .002f, 0);
  return c.j * .004f - 1;
}

static Answer answer(const Frame *f, int what, Case c) {
  Answer r = {{0, 0, 0}, {0, 0}};
  Stroke k = {0, 0, 0, 0};
  int cloud;
  last_slope = .5f; // in an early film the pixel before leaves it behind
  switch (what) {
  case SURFACE:
    r.v = surface(f, c.number, c.spot.p, c.a);
    break;
  case SKY_ABOVE:
    r.v = sky(f, c.i, c.j, c.spot.n);
    break;
  case PAINT:
    r.v = film_paint(f, &c.spot);
    r.more[0] = c.spot.glow;
    r.more[1] = c.spot.plain;
    break;
  case LIGHT:
    r.v = film_light(f, &c.spot, c.colour);
    break;
  case KIND:
    r.v.x = has_kinds() ? film_kind(c.spot.p, c.spot.n) : -1;
    break;
  case THE_PATH:
    r.v = path_dir(c.spot.p.z);
    r.more[0] = path_x(c.spot.p.z);
    r.more[1] = path_y(c.spot.p.z);
    break;
  case NOISES:
    r.v = v3(noise(c.a, c.b, c.i), wander(c.a, c.j & 255), rnd(c.i, c.j, 7));
    break;
  case STROKES:
    k = stroke_at(c.a, c.b, c.spot.dist, 5, c.i & 1023);
    break;
  case SKY_TURN:
    k = sky_stroke_at(c.spot.n.x * 3, c.spot.n.y);
    break;
  case SKY_COLOUR:
    r.v = sky_colour(f, c.spot.n, c.a * .001f, &cloud);
    r.more[0] = cloud;
    break;
  case GONE_ROUND: { // from anywhere and from both ends of a turn, by small and large angles
    const float turn = 6.2832f, pi = 3.14159274f;
    const float by[8] = {c.a * .002f, c.a,     1048576 * turn + 1.5f, -1048576 * turn - 1.5f,
                         turn,        -2 * pi, pi,                    -pi};
    r.v = v3(gone_round(c.b * .001f, by[c.i & 7]), gone_round(pi, by[c.i & 7]),
             gone_round(-pi, by[c.i & 7]));
    break;
  }
  case SIZES:
    r.v = to_camera(f, c.spot.p);
    r.more[0] = stroke_size(f, c.spot.p);
    r.more[1] = haze_distance(f, c.spot.p, c.spot.p, 0, c.spot.dist);
    break;
  case SHADOWS:
    r.v.x = shadowed(f, c.spot.p, c.spot.n, c.i & 1);
    r.v.y = shadowed_early(f, c.spot.p, .55f, c.spot.nl);
    break;
  case MARKS:
    r.v = mark_colour(f, &c.mark, c.mark.px / canvas.unit * f->plan->zoom, 0);
    break;
  }
  if (what == KEYS) {
    V key[4];
    float t = keys_of(c, key);
    r.v = v3(tween(t, STRAIGHT, key, 4), tween(t, EASED, key, 4), tween(t, SMOOTH, key, 4));
  }
  if (what == STROKES || what == SKY_TURN) {
    r.v = v3(k.across, k.along, k.ink);
    r.more[0] = k.gap;
  }
  return r;
}

// ---- tween() as it was in C -------------------------------------------------------
// Onda never joins a * b + c into one step, so C must not do it here either.
#pragma STDC FP_CONTRACT OFF
static float rise(const V *key, int i) { // in a second, from key i to the next
  float h = key[i + 1].x - key[i].x;
  return h > 0 ? (key[i + 1].y - key[i].y) / h : 0;
}

// How fast SMOOTH passes key i. It rests where it turns round, so it never swings past a key, and
// at both ends, beyond which the value stands.
static float pace(const V *key, int n, int i) {
  if (i == 0 || i == n - 1)
    return 0;
  float before = rise(key, i - 1), after = rise(key, i);
  return before * after > 0 ? 2 * before * after / (before + after) : 0;
}

static float tween_by_hand(float t, int how, const V *key, int n) {
  if (n <= 0)
    return 0;
  int i = 0; // the first key after t
  while (i < n && t >= key[i].x)
    i++;
  if (i == 0 || i == n)
    return key[i ? n - 1 : 0].y;
  V a = key[i - 1], b = key[i];
  float h = b.x - a.x, u = (t - a.x) / h, v = 1 - u;
  if (how == STRAIGHT)
    return lerp(a.y, b.y, u);
  float value = lerp(a.y, b.y, u * u * (3 - 2 * u));
  if (how == EASED)
    return value;
  return value + h * u * v * (pace(key, n, i - 1) * v - pace(key, n, i) * u);
}
static int is_as_by_hand(Case c, V v) {
  V key[4];
  float t = keys_of(c, key);
  V by_hand = v3(tween_by_hand(t, STRAIGHT, key, 4), tween_by_hand(t, EASED, key, 4),
                 tween_by_hand(t, SMOOTH, key, 4));
  return !memcmp(&v, &by_hand, sizeof v);
}

void answer_in_c(const Frame *f, int what, const Case *cases, int n, Answer *out) {
  for (int i = 0; i < n; i++) {
    out[i] = answer(f, what, cases[i]);
    if (what == KEYS && !is_as_by_hand(cases[i], out[i].v))
      fail(f, "tween() out of Onda differs from the C written by hand");
  }
}

Sides sides(const Frame *f) {
  return (Sides){f,      materials,   canvas,     haze_range,       still,
                 moving, still_ready, grain_fine, film.powder_ink, film.early, has_kinds(),
                 film.path.bed};
}

// ---- cases ----------------------------------------------------------------------
static float any(float from, float to) { return lerp(from, to, rand() / (float)RAND_MAX); }

static Spot spot_on(const Frame *f, int number) { // somewhere on that triangle
  const Tri *t = &f->scene->tris[number];
  float u = any(0, 1), v = any(0, 1 - u);
  Spot s = {.mat = t->mat, .id = t->id};
  V p = add(t->p[0], add(mul(sub(t->p[1], t->p[0]), u), mul(sub(t->p[2], t->p[0]), v)));
  s.p = p;
  on_triangle(t, p, &s.n, &s.local);
  return s;
}

static void light_up(const Frame *f, Spot *s) {
  s->dist = len(sub(s->p, f->cam.o));
  s->jn = any(-.5f, .5f);
  s->nl = dot(s->n, f->sun) + s->jn * .16f;
  s->shadow = s->nl > 0 && rand() % 3 == 0;
  s->tone = s->shadow ? 2 : s->nl > .36f ? 0 : s->nl > .06f ? 1 : 2;
}

// Notes the triangles of a material for any_case(); 0: of all. Returns how many there are.
static int *standing, n_standing;
int look_for(const Frame *f, int mat) {
  const Scene *s = f->scene;
  standing = realloc(standing, sizeof *standing * (s->n_tris + 1));
  n_standing = 0;
  for (int i = 0; i < s->n_tris; i++)
    if (!mat || s->tris[i].mat == mat)
      standing[n_standing++] = i;
  return n_standing;
}

// Places on what look_for() found, half of them near the camera; anywhere if it found nothing.
Case any_case(const Frame *f, int mat) {
  Case c = {.a = any(-3000, 3000), .b = any(-3000, 3000), .i = rand() % 4096, .j = rand() % 4096};
  int found = -1, near = rand() % 2;
  for (int tries = 0; tries < 60 && n_standing; tries++) {
    found = standing[((unsigned)rand() * 2147483648u + rand()) % n_standing];
    if (!near || len(sub(f->scene->tris[found].p[0], f->cam.o)) < 300)
      break;
  }
  if (found >= 0)
    c.spot = spot_on(f, found);
  else {
    c.spot.p = add(f->cam.o, v3(any(-60, 60), any(-9, 9), any(-60, 60)));
    c.spot.local = v3(any(-2, 2), any(-1, 4), any(-1, 200));
    c.spot.n = norm(v3(any(-1, 1), any(-1, 1), any(-1, 1)));
    c.spot.id = rand() % 6000;
  }
  c.spot.mat = mat;
  light_up(f, &c.spot);
  c.colour = v3(any(0, 1), any(0, 1), any(0, 1));
  if (n_marks)
    c.mark = marks[rand() % n_marks];
  return c;
}

Case case_at_pixel(const Frame *f, int x, int y) { // number 0: there is only sky
  const Cam *cam = &f->cam;
  size_t i = (size_t)y * canvas.w + x;
  V right = mul(cam->R, (x - cam->cx) / cam->f), up = mul(cam->U, -(y - cam->cy) / cam->f);
  V ray = add(cam->F, add(right, up));
  Case c = {.i = x, .j = y, .number = canvas.tri[i], .spot.n = norm(ray)};
  if (c.number) {
    c.a = 1 / canvas.near[i];
    c.spot.p = mad(cam->o, ray, c.a);
  }
  return c;
}

void draw_surfaces(const Frame *f) {
  draw_surfaces_in_c(f);
  compare_sides(f);
}
