// report.c: what the picture shows at a place, and why one sees a thing or not, in lines that a
// program can read: a word, a tab, its values, with tabs between them. Only `film ... -report` and
// -why come here; no picture is drawn by them.
//
// It asks the very functions that draw: which triangle is seen, whether a stroke of a veil covers
// the place, whether it lies in shadow. What it says of a place is so what the C engine paints there.
#include "layers.h"
#include "shadows.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static FILE *out;

// The names of all its things, 0 after the last. A film that tells what makes a triangle has it.
__attribute__((weak)) const char *const *onda_film_things(void) { return 0; }

// ---- who made a triangle --------------------------------------------------------
// A film in Onda that is built for these questions says it before it makes any (onda_made_by).
enum { TRIANGLES, LINES, PUFFS, LISTS };
typedef struct {
  int first[LISTS]; // of each list from here on, up to the next one's
  const char *thing, *line, *library, *from;
  int is_named; // it or a thing around it is one that --without or --only names
} Maker;
static struct { // the scenes there are: what is drawn, and two with casters
  const Scene *of;
  Maker *all;
  int n, max;
} makers[3];

static int is_over(const Maker *m, const Scene *s) { // it made nothing, or the lists began anew
  int a = s->n_tris - m->first[TRIANGLES], b = s->n_lines - m->first[LINES];
  int c = s->n_puffs - m->first[PUFFS];
  return a < 0 || b < 0 || c < 0 || (!a && !b && !c);
}
static const char *at_work; // the line of the film that is at work
const char *line_at_work(void) { return at_work; }
void onda_made_by(const Frame *f, const char *thing, const char *line, const char *library,
                  const char *from, int is_named) {
  at_work = line;
  const Scene *s = f->scene;
  int k = 0;
  while (k < COUNT(makers) - 1 && makers[k].of && makers[k].of != s)
    k++;
  makers[k].of = s;
  int n = makers[k].n;
  while (n && is_over(&makers[k].all[n - 1], s))
    n--;
  Maker m = {{s->n_tris, s->n_lines, s->n_puffs}, thing, line, library, from, is_named};
  makers[k].all = grow(makers[k].all, n, &makers[k].max, 1024, sizeof m);
  makers[k].all[n] = m;
  makers[k].n = n + 1;
}
static const Maker *maker_in(const Scene *s, int list, int i) { // 0: nobody has said it
  for (int k = 0; k < COUNT(makers); k++) {
    int low = 0, high = makers[k].of == s ? makers[k].n : 0;
    while (low < high) {
      int middle = (low + high) / 2;
      if (makers[k].all[middle].first[list] <= i)
        low = middle + 1;
      else
        high = middle;
    }
    if (low)
      return &makers[k].all[low - 1];
  }
  return 0;
}

static const Maker *maker_of(const Scene *s, int tri) { return maker_in(s, TRIANGLES, tri); }

static void tell_triangle(const char *word, const Scene *s, int i) {
  const Tri *t = &s->tris[i];
  fprintf(out, "%s\t%s\t%d\t%d", word, materials[t->mat].name, t->id, i);
  const Maker *m = i < s->mesh_tris ? 0 : maker_of(s, i);
  if (m)
    fprintf(out, "\t%s\t%s\t%s\t%s", m->thing, m->line, m->library, m->from);
  fputc('\n', out);
}
static void tell_place(const char *word, V p) {
  fprintf(out, "%s\t%.2f\t%.2f\t%.2f\n", word, p.x, p.y, p.z);
}

// ---- veils ----------------------------------------------------------------------
// 1 / distance ahead where the ray through the middle of a pixel meets the triangle, else 0.
static float met_by(const Tri *t, V from, V ray) {
  V a = sub(t->p[1], t->p[0]), b = sub(t->p[2], t->p[0]), c = sub(from, t->p[0]);
  V across = cross(ray, b), up = cross(c, a);
  float size = dot(a, across), far = dot(b, up) / size;
  float u = dot(c, across) / size, v = dot(ray, up) / size;
  return size != 0 && u >= 0 && v >= 0 && u + v <= 1 && far > NEAR_PLANE ? 1 / far : 0;
}
static void put_veils(const Frame *f, int x, int y) {
  const Cam *cam = &f->cam;
  const Scene *s = f->scene;
  V ray = ray_to(cam, x, y);
  ray = add(ray, mul(sub(cam->R, cam->U), .5f / cam->f));
  for (int i = 0; i < s->n_tris; i++) {
    const Tri *t = &s->tris[i];
    float near = t->bits & HIDDEN || !(materials[t->mat].flags & FADES) ? 0 : met_by(t, cam->o, ray);
    if (near > 0)
      draw_veil(f, i + 1, y, x, x + 1, depth_of(t, 1 / near), 0);
  }
}

// ---- who throws the shadow ------------------------------------------------------
typedef struct { // the nearest to the sun of what covers a point of a map
  const Scene *in;
  int tri;     // -1: it is a line
  float depth; // towards the sun
} Thrower;
typedef struct {
  const ShadowMap *map;
  float x, y, least; // the point, and how far towards the sun a thing must be to cover it
} Under;

static Under under(const ShadowMap *m, V p, float bias) {
  Under u = {.map = m};
  float d;
  project(m, p, &u.x, &u.y, &d);
  u.least = d + bias;
  return u;
}
static void try_corners(Thrower *best, const Under *u, const Scene *s, int tri, const V *p) {
  float x[3], y[3], d[3], beyond[3], there;
  for (int k = 0; k < 3; k++)
    project(u->map, p[k], &x[k], &y[k], &d[k]);
  float area = (x[1] - x[0]) * (y[2] - y[0]) - (x[2] - x[0]) * (y[1] - y[0]);
  if (!is_number(area) || fabsf(area) < 1e-6f)
    return;
  margins(x, y, area, beyond);
  if (casts_on(x, y, d, area, beyond, (int)u->x, (int)u->y, &there) && there > u->least &&
      there > best->depth)
    *best = (Thrower){s, tri, there};
}
static void try_lines(Thrower *best, const Under *u, const Scene *s, int first, int end) {
  const ShadowMap *m = u->map; // as cast_lines() of raster.onda
  float least = film.early ? .2f : m->half / m->size;
  for (int i = first; i < end; i++) {
    const Line *l = &s->lines[i];
    if (l->width <= least || l->pen.fade > 0 ||
        (film.early && len(sub(l->a, m->centre)) > m->half * 2))
      continue;
    V side = mul(norm(cross(sub(l->b, l->a), m->sun)), l->width * .5f + least * .5f);
    V a = add(l->a, side), b = sub(l->a, side), c = sub(l->b, side), d = add(l->b, side);
    try_corners(best, u, s, -1, (V[]){a, b, d});
    try_corners(best, u, s, -1, (V[]){b, c, d});
  }
}
static void try_big(Thrower *best, const Under *u, const Scene *s, const Scene *casters) {
  for (int i = 0; i < s->still_tris; i++)
    if (!(materials[s->tris[i].mat].flags & FADES))
      try_corners(best, u, s, i, s->tris[i].p);
  for (int i = 0; i < casters->n_tris; i++)
    try_corners(best, u, casters, i, casters->tris[i].p);
  try_lines(best, u, s, 0, s->still_lines);
  try_lines(best, u, casters, 0, casters->n_lines);
}
static void try_small(Thrower *best, const Under *u, const Frame *f) {
  const Scene *s = f->scene;
  for (int i = film.early ? s->still_tris : 0; i < s->n_tris; i++)
    if (casts_now(f, &s->tris[i], i < s->still_tris))
      try_corners(best, u, s, i, s->tris[i].p);
  if (!film.early)
    try_lines(best, u, s, 0, s->still_lines);
  if (f->all_cast)
    try_lines(best, u, s, s->still_lines, s->n_lines);
}

// The small map first, then the big one, each looked into where shadowed() of both/shadowed.onda
// does, or in an early film shadowed_early() by way of surface_shadowed_early().
static void tell_thrower(const Frame *f, const Scene *casters, V p, V n, float slope, int ground) {
  Thrower best = {.depth = -1e9f};
  float bias = 0, step = 0;
  V small = mad(p, n, moving.half / moving.size * 2), big = mad(p, n, still.half / still.size * 2);
  if (film.early) {
    small = big = mad(p, n, .35f);
    bias = ground ? .9f : .55f;
    step = .9f * still.half / still.size * 2 / fmaxf(.12f, slope);
  }
  Under u = under(&moving, small, bias);
  try_small(&best, &u, f);
  if (!best.in) {
    u = under(&still, big, bias + step);
    try_big(&best, &u, f->scene, casters);
  }
  if (!best.in)
    fprintf(out, "thrower\t-\n");
  else if (best.tri < 0)
    fprintf(out, "thrower\tline\n");
  else
    tell_triangle(best.in == f->scene ? "thrower" : "caster", best.in, best.tri);
}

// ---- one place of the picture ----------------------------------------------------
static int byte_of(float x) { return (int)(clamp(x, 0, 1) * 255 + .5f); }
static void tell_colour(V c) {
  fprintf(out, "colour\t#%02X%02X%02X\n", byte_of(c.x), byte_of(c.y), byte_of(c.z));
}
static int same(V a, V b) { return a.x == b.x && a.y == b.y && a.z == b.z; }

static V place_of(const Frame *f, int x, int y, float depth) {
  const Cam *cam = &f->cam;
  return mad(cam->o, add(ray_to(cam, x, y), mul(sub(cam->R, cam->U), .5f / cam->f)), depth);
}
static void tell_light(const Frame *f, const Scene *casters, const Tri *t, int mesh, V p) {
  int flags = materials[t->mat].flags | t->bits, is_ground = t->mat == GROUND;
  Plane plane = plane_of(t);
  V n, local;
  on_plane(t, &plane, p, &n, &local);
  if (dot(n, sub(f->cam.o, p)) < 0)
    n = mul(n, -1);
  float slope = f->inside ? dot(n, f->inside_light) : dot(n, f->sun);
  int shadow = 0;
  if (!(flags & OWNLIGHT) && !f->inside && f->shadows && slope > 0)
    shadow = film.early ? surface_shadowed_early(f, p, n, flags, slope, is_ground, 0)
                        : surface_shadowed(f, p, p, n, flags, mesh);
  static const char *const names[] = {"lit", "half", "shade"};
  int tone = flags & OWNLIGHT ? 0 : tone_of(f, slope, shadow, p.y - sunline_strays(f, p), 0);
  fprintf(out, "tone\t%s\t%s\t%.3f\n", names[tone],
          flags & OWNLIGHT ? "glows" : shadow ? "shadow" : slope > 0 ? "sun" : "away", slope);
  if (shadow)
    tell_thrower(f, casters, p, n, slope, is_ground);
}
static void tell_seen(const char *word, const Frame *f, size_t i) {
  tell_triangle(word, f->scene, canvas.tri[i] - 1);
  fprintf(out, "distance\t%.2f\n", metres_at(i));
}

static void tell_at(const Frame *f, const Scene *casters, int x, int y, V *before) {
  const Scene *s = f->scene;
  size_t i = (size_t)y * canvas.w + x;
  fprintf(out, "at\t%d\t%d\n", x, y);
  uint32_t solid = canvas.tri[i];
  float solid_near = canvas.near[i], solid_far = metres_at(i);
  uint8_t solid_mat = canvas.mat[i];
  if (solid)
    canvas.colour[i] = surface(f, solid, place_of(f, x, y, solid_far), solid_far);
  else
    canvas.colour[i] = sky(f, x, y, norm(ray_to(&f->cam, x, y)));
  if (f->pass > 1)
    put_veils(f, x, y);
  *before = canvas.colour[i];
  if (!canvas.tri[i]) {
    fprintf(out, "sky\n");
    tell_colour(canvas.colour[i]);
    return;
  }
  tell_seen("seen", f, i);
  const Tri *t = &s->tris[canvas.tri[i] - 1];
  V p = place_of(f, x, y, metres_at(i));
  tell_place("place", p);
  tell_light(f, casters, t, (int)canvas.tri[i] <= s->mesh_tris, p);
  tell_colour(canvas.colour[i]);
  if (canvas.tri[i] != solid && solid) {
    tell_triangle("behind", s, solid - 1);
    fprintf(out, "distance\t%.2f\n", solid_far);
  } else if (canvas.tri[i] != solid)
    fprintf(out, "behind\t-\n");
  if (canvas.tri[i] != solid) { // the same place may be asked about again
    canvas.tri[i] = solid;
    canvas.near[i] = solid_near;
    canvas.mat[i] = solid_mat;
  }
}

void report_places(Frame *f, const Scene *casters, const int *at, int n, Give *give) {
  V *before = buffer(sizeof *before * (n + 1));
  char *said = 0;
  size_t size = 0;
  for (int k = 0; k < n; k++) {
    out = open_memstream(&said, &size);
    if (!out)
      fail(0, "out of memory");
    tell_at(f, casters, at[2 * k], at[2 * k + 1], &before[k]);
    // What has no triangles lies over them: is another colour there after it is drawn?
    size_t i = (size_t)at[2 * k + 1] * canvas.w + at[2 * k];
    if (f->pass > 2) {
      draw_powder(f);
      if (!same(before[k], canvas.colour[i]))
        fprintf(out, "over\tpowder\n");
      V now = canvas.colour[i];
      draw_lines(f);
      if (!same(now, canvas.colour[i]))
        fprintf(out, "over\tline\n");
    }
    fclose(out);
    give(said, size);
    free(said);
  }
  free(before);
}

// ---- all things of a picture -----------------------------------------------------
enum { MOST_KINDS = 1024 };
typedef struct { // what is of one material and made by one thing
  int mat;
  const Maker *maker; // one of those that are alike, or 0
  int all, seen, off, outside, hidden, faded, small;
  long pixels;
} Kind;
static Kind kinds[MOST_KINDS];
static int n_kinds;

static int same_name(const char *a, const char *b) { return a == b || !strcmp(a, b); }
static int kind_of(int mat, const Maker *m) {
  for (int k = 0; k < n_kinds; k++) {
    const Maker *o = kinds[k].maker;
    if (kinds[k].mat == mat && (o == m || (o && m && same_name(o->thing, m->thing) &&
                                           same_name(o->library, m->library))))
      return k;
  }
  if (n_kinds == MOST_KINDS)
    fail(0, "there are more than 1024 kinds of things in this picture");
  kinds[n_kinds] = (Kind){.mat = mat, .maker = m};
  return n_kinds++;
}

// Where is the middle of a triangle of which nothing is seen? by: whose is what hides it, or -1
static void note_unseen(const Frame *f, const Tri *t, Kind *kind, int *by, const uint16_t *of) {
  V q = to_camera(f, mul(add(add(t->p[0], t->p[1]), t->p[2]), 1 / 3.f));
  float x = f->cam.cx + q.x * f->cam.f / q.z, y = f->cam.cy - q.y * f->cam.f / q.z;
  if (!(q.z > NEAR_PLANE && x >= 0 && y >= 0 && x < canvas.w && y < canvas.h)) {
    kind->outside++;
    return;
  }
  size_t i = (size_t)y * canvas.w + (size_t)x;
  if (canvas.tri[i] && canvas.near[i] > 1.0001f * depth_of(t, q.z)) {
    kind->hidden++;
    *by = of[canvas.tri[i] - 1];
  } else if (materials[t->mat].flags & FADES)
    kind->faded++;
  else
    kind->small++;
}

static void tell_kind(int k, const int *hidden_by) {
  const Kind *a = &kinds[k];
  const Maker *m = a->maker;
  fprintf(out, "kind\t%s\t%s\t%s\t%d\t%d\t%ld\t%d\t%d\t%d\t%d\t%d\n", materials[a->mat].name,
          m ? m->thing : "", m ? m->library : "", a->all, a->seen, a->pixels, a->off, a->outside,
          a->hidden, a->faded, a->small);
  for (int j = 0; j < n_kinds; j++)
    if (hidden_by[j])
      fprintf(out, "by\t%s\t%s\t%s\t%d\n", materials[kinds[j].mat].name,
              kinds[j].maker ? kinds[j].maker->thing : "",
              kinds[j].maker ? kinds[j].maker->library : "", hidden_by[j]);
}

void report_shares(const Frame *f, Give *give) {
  const Scene *s = f->scene;
  char *said = 0;
  size_t size = 0;
  out = open_memstream(&said, &size);
  if (!out)
    fail(0, "out of memory");
  for (int i = GROUND; i < 256; i++)
    if (materials[i].name)
      fprintf(out, "material\t%s\n", materials[i].name);
  for (const char *const *t = onda_film_things(); t && *t; t++)
    fprintf(out, "thing\t%s\n", *t);
  if (f->pass > 1) {
    memset(canvas.colour, 0, sizeof *canvas.colour * canvas.w * canvas.h);
    draw_veils(f);
  }
  uint16_t *of = buffer(sizeof *of * (s->n_tris + 1));
  uint8_t *is_seen = buffer(s->n_tris + 1);
  memset(is_seen, 0, s->n_tris + 1);
  const Maker *last = 0;
  for (int i = 0, k = -1; i < s->n_tris; i++) {
    const Maker *m = i < s->mesh_tris ? 0 : maker_of(s, i);
    if (k < 0 || m != last || kinds[k].mat != s->tris[i].mat)
      k = kind_of(s->tris[i].mat, m);
    last = m;
    of[i] = k;
    kinds[k].all++;
  }
  for (size_t i = 0; i < (size_t)canvas.w * canvas.h; i++)
    if (canvas.tri[i]) {
      is_seen[canvas.tri[i] - 1] = 1;
      kinds[of[canvas.tri[i] - 1]].pixels++;
    }
  int *hidden_by = buffer(sizeof *hidden_by * (n_kinds * n_kinds + 1));
  memset(hidden_by, 0, sizeof *hidden_by * (n_kinds * n_kinds + 1));
  for (int i = 0; i < s->n_tris; i++) {
    int by = -1;
    Kind *kind = &kinds[of[i]];
    if (s->tris[i].bits & HIDDEN)
      kind->off++;
    else if (is_seen[i])
      kind->seen++;
    else
      note_unseen(f, &s->tris[i], kind, &by, of);
    if (by >= 0)
      hidden_by[of[i] * n_kinds + by]++;
  }
  for (int k = 0; k < n_kinds; k++)
    tell_kind(k, &hidden_by[k * n_kinds]);
  fclose(out);
  give(said, size);
  free(said), free(of), free(is_seen), free(hidden_by);
}

// ---- things left out ------------------------------------------------------------
// ONDA_PICK holds "without" or "only" and names, a tab before each: of things, of materials, or
// "lines" and "powder", which have no material; and from onda layers "@..." of a group (layers.c).
// What is left out casts no shadow either.
static struct {
  char **names;
  int n, is_only;
} picked;

static int is_named(const char *name) {
  for (int i = 0; name && i < picked.n; i++)
    if (!strcmp(picked.names[i], name))
      return 1;
  return 0;
}
int onda_is_named(const char *thing, const char *library) { // "post", or "posts.post"
  if (!picked.n || is_named(thing))
    return picked.n > 0;
  size_t n = strlen(library);
  for (int i = 0; n && i < picked.n; i++)
    if (!strncmp(picked.names[i], library, n) && picked.names[i][n] == '.' &&
        !strcmp(picked.names[i] + n + 1, thing))
      return 1;
  return 0;
}

static int is_known(const char *name) {
  if (*name == '@')
    return 1;
  const char *const *things = onda_film_things(), *dot = strchr(name, '.');
  for (int i = GROUND; i < 256; i++)
    if (materials[i].name && !strcmp(materials[i].name, name))
      return 1;
  for (const char *const *t = things; t && *t; t++)
    if (!strcmp(*t, name) || (dot && !strcmp(*t, dot + 1)))
      return 1;
  const char *others[] = {"lines", "powder", things ? "world" : "lines", things ? "scenery" : "lines"};
  for (int i = 0; i < COUNT(others); i++)
    if (!strcmp(others[i], name))
      return 1;
  return 0;
}

void pick(const char *all) {
  picked.n = 0;
  if (!*all)
    return;
  char *text = buffer(strlen(all) + 1), *rest = strcpy(text, all), *word = strsep(&rest, "\t");
  picked.is_only = !strcmp(word, "only");
  if ((!picked.is_only && strcmp(word, "without")) || !rest)
    fail(0, "ONDA_PICK must be \"without\" or \"only\" and names, a tab before each");
  picked.names = buffer(sizeof *picked.names * strlen(all));
  while ((word = strsep(&rest, "\t"))) {
    if (!is_known(word)) {
      char *why = buffer(2 * strlen(word) + 200);
      sprintf(why, "there is no %smaterial \"%s\" to leave out or to keep. `onda why %s 0:00` says "
              "which names are near", onda_film_things() ? "thing and no " : "", word, word);
      fail_with(2, 0, why);
    }
    onda_asks_ways |= *word == '@';
    picked.names[picked.n++] = word;
  }
}
void read_pick(void) {
  const char *all = getenv("ONDA_PICK");
  pick(all ? all : "");
}
static int is_grouped(const Scene *s, int list, int i) {
  for (int k = 0; k < picked.n; k++)
    if (is_in_group(s, list, i, picked.names[k]))
      return 1;
  return 0;
}

static int is_out(int named) { return picked.is_only ? !named : named; }
int is_ground_out(void) { return picked.n && is_out(is_named(materials[GROUND].name)); }

// Which number each line or puff from `from` on has once the others are out, and at the end how many
// there are then. The makers count by the new numbers, too.
static int *sift(const Scene *s, int list, int from, int n, const char *all_of_them) {
  int *to = buffer(sizeof *to * (n - from + 1)), now = from;
  for (int i = from; i < n; i++) {
    const Maker *m = maker_in(s, list, i);
    to[i - from] = now;
    now += !is_out((m && m->is_named) || is_named(all_of_them) || is_grouped(s, list, i));
  }
  to[n - from] = now;
  for (int k = 0; k < COUNT(makers); k++)
    for (int i = 0; makers[k].of == s && i < makers[k].n; i++) {
      int *first = &makers[k].all[i].first[list];
      if (*first >= from && *first <= n)
        *first = to[*first - from];
    }
  ways_sifted(list, from, n, to);
  return to;
}

// Takes them out of what was added to a scene from these places on. A triangle stays in the list as
// a point, which nothing draws: groups and marks know triangles by their numbers.
void leave_out(Scene *s, int tri, int line, int puff) {
  if (!picked.n)
    return;
  for (int i = tri; i < s->n_tris; i++) {
    const Maker *m = i < s->mesh_tris ? 0 : maker_of(s, i);
    Tri *t = &s->tris[i];
    if (is_out((m && m->is_named) || is_named(materials[t->mat].name) || is_grouped(s, TRIANGLES, i))) {
      t->p[1] = t->p[2] = t->p[0];
      t->bits &= ~CASTS;
    }
  }
  int *to = sift(s, LINES, line, s->n_lines, "lines");
  for (int i = line; i < s->n_lines; i++)
    s->lines[to[i - line]] = s->lines[i]; // one that goes is written over by the next that stays
  s->n_lines = to[s->n_lines - line];
  free(to);
  to = sift(s, PUFFS, puff, s->n_puffs, "powder");
  for (int i = puff; i < s->n_puffs; i++)
    s->puffs[to[i - puff]] = s->puffs[i];
  s->n_puffs = to[s->n_puffs - puff];
  free(to);
}
