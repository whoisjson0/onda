// layers.c: what lies in front of what in a picture, and where that looks like a mistake: a veil that
// goes through a body, and one whose strokes stand still. Only `film ... -layers`, -faults and
// -apart come here; an ordinary picture asks nothing of it.
#include "layers.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// ---- ways -----------------------------------------------------------------------
// A way is a place in the film from which something is made, and the one it was called from: so
// world at film.onda:99, in it curtains at sea.onda:55. Each has one number for the whole run.
typedef struct {
  int parent; // 0: nobody called it
  const char *thing, *line, *library; // line 0: any line of the thing
} Way;
static Way *ways;
static int n_ways = 1, max_ways;
static int *way_slots, n_way_slots; // by hash: numbers of ways, 0: free
int onda_asks_ways;

static uint32_t hash_of_way(const Way *w) {
  return hash(w->parent, (int)((uintptr_t)w->thing >> 1), (int)((uintptr_t)w->line >> 1));
}
static int *slot_of_way(const Way *w) {
  uint32_t h = hash_of_way(w);
  for (;; h++) {
    int *slot = &way_slots[h & (n_way_slots - 1)];
    const Way *a = &ways[*slot];
    if (!*slot || (a->parent == w->parent && a->thing == w->thing && a->line == w->line))
      return slot;
  }
}
int onda_way(int parent, const char *thing, const char *line, const char *library) {
  Way w = {parent, thing, line, library};
  if (2 * n_ways >= n_way_slots) {
    n_way_slots = n_way_slots ? 2 * n_way_slots : 1024;
    free(way_slots);
    way_slots = buffer(sizeof *way_slots * n_way_slots);
    memset(way_slots, 0, sizeof *way_slots * n_way_slots);
    for (int i = 1; i < n_ways; i++)
      *slot_of_way(&ways[i]) = i;
  }
  ways = grow(ways, n_ways, &max_ways, 1024, sizeof w);
  int *slot = slot_of_way(&w);
  if (!*slot) {
    ways[n_ways] = w;
    *slot = n_ways++;
  }
  return *slot;
}

typedef struct {
  int first[3]; // of the triangles, lines and puffs from here on, up to the next one's
  int way;
} Made;
static Made *made;
static int n_made, max_made;

void onda_made_way(const Frame *f, int way) { // before what it makes is made
  const Scene *s = f->scene;
  if (s->see_all) // only shapes for a shadow map
    return;
  int now[3] = {s->n_tris, s->n_lines, s->n_puffs};
  for (; n_made; n_made--) { // those that made nothing, or whose lists have begun anew
    const int *a = made[n_made - 1].first;
    if (a[0] <= now[0] && a[1] <= now[1] && a[2] <= now[2] &&
        (a[0] < now[0] || a[1] < now[1] || a[2] < now[2]))
      break;
  }
  made = grow(made, n_made, &max_made, 1024, sizeof *made);
  made[n_made++] = (Made){{now[0], now[1], now[2]}, way};
}
static int way_at(int list, int i) { // 0: nobody has said it, as in a film in C
  int low = 0, high = n_made;
  while (low < high) {
    int middle = (low + high) / 2;
    if (made[middle].first[list] <= i)
      low = middle + 1;
    else
      high = middle;
  }
  return low ? made[low - 1].way : 0;
}

void ways_sifted(int list, int from, int n, const int *to) {
  for (int i = 0; i < n_made; i++) {
    int *first = &made[i].first[list];
    if (*first >= from && *first <= n)
      *first = to[*first - from];
  }
}

static int is_own(int way) { return !*ways[way].library; }
// The body that a shape belongs to: all that one call of a thing makes, of a library's the call by the
// film; in a block such as world, which nobody calls, what is made at one line.
static int body_of(int way, int mat) {
  int top = 0;
  for (int w = way; w; w = ways[w].parent)
    if (!is_own(w))
      top = w;
  if (top)
    return onda_way(ways[top].parent, ways[top].thing, 0, ways[top].library);
  if (way && ways[way].parent)
    return onda_way(ways[way].parent, ways[way].thing, 0, ways[way].library);
  return way ? way : onda_way(0, materials[mat].name, 0, "");
}

// Parts of one thing may go through each other, as a cloud's heads, or the blur of a wheel and its
// hub. A block such as world is not one: nobody calls it.
static int is_one_thing(int veil, int mat, int body) {
  if (body_of(veil, mat) == body)
    return 1;
  const Way *a = &ways[veil], *b = &ways[body];
  return a->parent && a->parent == b->parent && a->thing == b->thing;
}

// ---- which points of the picture a triangle covers --------------------------------
static struct { // of the last one that was asked about
  int *at;
  float *metres;
  int n;
} points;
static size_t n_all(void) { return (size_t)canvas.w * canvas.h; }

static V ray_of(const Frame *f, int x, int y) { // through the middle of a pixel, one metre ahead
  const Cam *c = &f->cam;
  return add(ray_to(c, x, y), mul(sub(c->R, c->U), .5f / c->f));
}
static void find_points(const Frame *f, const Tri *t) {
  const Cam *cam = &f->cam;
  if (!points.at) {
    points.at = buffer(sizeof *points.at * n_all());
    points.metres = buffer(sizeof *points.metres * n_all());
  }
  points.n = 0;
  V q[3], c[4];
  int n = 0;
  for (int k = 0; k < 3; k++) {
    if (!is_place(t->p[k]))
      return;
    q[k] = to_camera(f, t->p[k]);
  }
  for (int k = 0; k < 3; k++) { // cut at the near plane
    V a = q[k], b = q[(k + 1) % 3];
    if (a.z > NEAR_PLANE)
      c[n++] = a;
    if ((a.z > NEAR_PLANE) != (b.z > NEAR_PLANE))
      c[n++] = mix(a, b, (NEAR_PLANE - a.z) / (b.z - a.z));
  }
  if (n < 3)
    return;
  double x[4], y[4], top = 1e30, bottom = -1e30;
  for (int k = 0; k < n; k++) {
    x[k] = cam->cx + (double)c[k].x * cam->f / c[k].z;
    y[k] = cam->cy - (double)c[k].y * cam->f / c[k].z;
    top = fmin(top, y[k]);
    bottom = fmax(bottom, y[k]);
  }
  V side = cross(sub(q[1], q[0]), sub(q[2], q[0])); // its plane: dot(side, place) = far
  double far = (double)side.x * q[0].x + (double)side.y * q[0].y + (double)side.z * q[0].z;
  if (far == 0)
    return;
  int first = ceil(fmax(top, 0) - .5), last = ceil(fmin(bottom, canvas.h) - .5);
  for (int row = first; row < last; row++) {
    double py = row + .5, lo = 1e30, hi = -1e30;
    for (int k = 0; k < n; k++) {
      int j = (k + 1) % n;
      if ((y[k] <= py) == (y[j] <= py))
        continue;
      double at = x[k] + (py - y[k]) / (y[j] - y[k]) * (x[j] - x[k]);
      lo = fmin(lo, at);
      hi = fmax(hi, at);
    }
    if (hi < lo)
      continue;
    int from = ceil(fmax(lo, 0) - .5), to = ceil(fmin(hi, canvas.w) - .5);
    double up = -(py - cam->cy) / cam->f;
    for (int i = from; i < to && points.n < (int)n_all(); i++) {
      double right = (i + .5 - cam->cx) / cam->f;
      double metres = far / (side.x * right + side.y * up + side.z);
      if (!(metres > NEAR_PLANE * .99))
        continue;
      points.at[points.n] = row * canvas.w + i;
      points.metres[points.n++] = metres;
    }
  }
}

static int has_stroke(const Frame *f, const Tri *t, const Plane *plane, V p) { // of a veil, at p
  V n, local;
  float cover;
  on_plane(t, plane, p, &n, &local);
  veil_on(f, t, p, n, local, &cover);
  return cover != 0;
}
static int looks_up(const Tri *t) { // one stands on it, and does not go through it
  V n = cross(sub(t->p[1], t->p[0]), sub(t->p[2], t->p[0]));
  return fabsf(n.y) > .6f * len(n) && (t->n[0].y > 0 || t->mat == GROUND);
}
static int is_veil(const Tri *t) { return (materials[t->mat].flags & FADES) != 0; }

// ---- distances ------------------------------------------------------------------
enum { FINE = 64, BINS = 24 * FINE }; // bins of an octave; from .125 m on
typedef struct {
  int bin[BINS], n;
} Far;
static void note_far(Far *a, float metres) {
  int i = (log2f(fmaxf(metres, .125f)) + 3) * FINE;
  a->bin[i < BINS ? i : BINS - 1]++;
  a->n++;
}
static float far_at(const Far *a, float share) { // nearer than this is such a share of them
  float wanted = a->n * share, sum = 0;
  for (int i = 0; i < BINS; i++)
    if ((sum += a->bin[i]) > wanted)
      return exp2f((i + .5f) / FINE - 3);
  return 0;
}

// ---- faults ---------------------------------------------------------------------
enum { LEAST_THROUGH = 1000, LEAST_STILL = 100 }; // one in so many points of the picture
typedef struct { // a veil: what is made of one material at one place
  int way, mat;
  int n, first_tri; // triangles in this picture, and the first
  uint64_t form, there; // of its corners and its flow; of which strokes are there
  int since, since_look; // the picture from which on the form is the same, and which look that was
  uint64_t old_form, old_there, place; // place: of its corners alone
  int is_whole;    // it has most of its strokes, as a cloud with torn edges: so it is a body
  int was_whole, was_sheer; // at some time in this shot
  int is_changing; // `there` was another at least once since then
  float least;     // of the shares since then
  int last;        // the picture before this one, -1: there is none
  Far far;
} Veil;
typedef struct { // one piece of a veil and one body
  int body, before, behind, x0, y0, x1, y1;
} Pair;
typedef struct {
  int veil, body; // numbers of a Veil and of a way
  int fault;      // its place in the list
  uint64_t place; // of the veil when it was found first
  int before, behind, x0, y0, x1, y1; // of all its pieces that go through, in this picture
} Found;
static Veil *veils;
static Found *found; // in this shot
static Fault *faults;
static int n_veils, max_veils, n_found, max_found, n_faults, max_faults;
static int *veil_at, *body_at, max_at; // for each triangle: number of the veil, -1: none; the body's way

// What is a veil at one time of the shot and nearly whole at another, as dust that comes up, is
// neither for sure: nothing is said of it.
static int n_looked; // pictures in which there was a veil that one sees through
static int *sheer, n_sheer_ways, max_sheer; // ways of those veils, in the whole film
static void note_sheer(int way) {
  for (int i = 0; i < n_sheer_ways; i++)
    if (sheer[i] == way)
      return;
  sheer = grow(sheer, n_sheer_ways, &max_sheer, 64, sizeof *sheer);
  sheer[n_sheer_ways++] = way;
}
static void end_shot(void) {
  int first = n_found ? found[0].fault : 0;
  for (int k = 0; k < n_found; k++) {
    int is_unsure = veils[found[k].veil].was_whole;
    for (int i = 0; i < n_veils; i++)
      is_unsure |= veils[i].was_whole && veils[i].was_sheer &&
                   body_of(veils[i].way, veils[i].mat) == found[k].body;
    if (is_unsure)
      faults[found[k].fault].first = -1;
  }
  int n = first;
  for (int i = first; i < n_faults; i++)
    if (faults[i].first >= 0)
      faults[n++] = faults[i];
  if (n_found)
    n_faults = n;
  n_found = 0;
}
void layers_new_shot(void) {
  end_shot();
  n_veils = 0;
}
const Fault *layers_faults(int *n) {
  end_shot();
  *n = n_faults;
  return faults;
}
static Fault *new_fault(Fault a) {
  faults = grow(faults, n_faults, &max_faults, 16, sizeof a);
  faults[n_faults] = a;
  return &faults[n_faults++];
}

static int veil_of(int way, int mat) {
  for (int i = n_veils - 1; i >= 0; i--)
    if (veils[i].way == way && veils[i].mat == mat)
      return i;
  veils = grow(veils, n_veils, &max_veils, 64, sizeof *veils);
  veils[n_veils] = (Veil){.way = way, .mat = mat, .last = -1};
  return n_veils++;
}
static uint64_t mixed(uint64_t h, const void *data, size_t size) { // FNV-1a over whole numbers
  for (size_t i = 0; i < size / 4; i++) {
    uint32_t bits; // copied: data holds floats, too
    memcpy(&bits, (const char *)data + 4 * i, 4);
    h = (h ^ bits) * 0x100000001b3u;
  }
  return h;
}

static int name_all(const Scene *s) { // who made each triangle; gives how many are of a veil
  if (max_at < s->n_tris) {
    max_at = s->n_tris + s->n_tris / 4;
    free(veil_at), free(body_at);
    veil_at = buffer(sizeof *veil_at * max_at);
    body_at = buffer(sizeof *body_at * max_at);
  }
  for (int i = 0; i < n_veils; i++) {
    veils[i].n = 0;
    memset(&veils[i].far, 0, sizeof veils[i].far);
  }
  int all = 0, at = -1, way = 0, body = 0, last_mat = -1, last_veil = -1;
  for (int i = 0; i < s->n_tris; i++) {
    const Tri *t = &s->tris[i];
    int is_new = i == s->mesh_tris || !i;
    if (i >= s->mesh_tris)
      while (at + 1 < n_made && made[at + 1].first[0] <= i) {
        at++;
        is_new = 1;
      }
    if (is_new || t->mat != last_mat) {
      way = i < s->mesh_tris || at < 0 ? 0 : made[at].way;
      body = body_of(way, t->mat);
      last_veil = is_veil(t) && !(t->bits & HIDDEN) ? veil_of(way, t->mat) : -1;
      last_mat = t->mat;
    }
    body_at[i] = body;
    veil_at[i] = t->bits & HIDDEN ? -1 : last_veil < 0 && is_veil(t) ? veil_of(way, t->mat) : last_veil;
    if (veil_at[i] >= 0) {
      Veil *v = &veils[veil_at[i]];
      if (!v->n++)
        v->first_tri = i;
      all++;
    }
  }
  return all;
}

// What a veil's strokes are held by: its corners and its flow; and which of them are there.
static void take_form(const Frame *f, Veil *v, int number) {
  enum { LOOKS = 240 };
  int some = 0, whole = 0; // places with strokes, and those where none is missing
  const Scene *s = f->scene;
  const Material *m = &materials[v->mat];
  int each = LOOKS / v->n + 1, step = v->n / LOOKS + 1, k = 0;
  v->form = v->there = v->place = 0xcbf29ce484222325u;
  for (int i = v->first_tri; i < s->n_tris && k < v->n; i++) {
    if (veil_at[i] < 0 || &veils[veil_at[i]] != v)
      continue;
    const Tri *t = &s->tris[i];
    v->place = mixed(v->place, t->p, sizeof t->p);
    v->form = mixed(v->form, t->local, sizeof t->local);
    v->form = mixed(v->form, &(int){t->id}, sizeof(int));
    if (k++ % step)
      continue;
    Plane plane = plane_of(t);
    for (int j = 0; j < each; j++) {
      float a = rnd(j, 1, 5), b = rnd(j, 2, 5);
      if (a + b > 1)
        a = 1 - a, b = 1 - b;
      Spot p = {.p = add(mul(t->p[0], 1 - a - b), add(mul(t->p[1], a), mul(t->p[2], b))),
                .id = t->id, .mat = t->mat};
      on_plane(t, &plane, p.p, &p.n, &p.local);
      p.dist = len(sub(p.p, f->cam.o));
      if (m->flow) {
        Course w = {.width = 1, .length = m->length};
        m->flow(f, &p, &w);
        float held[] = {w.s, w.t, w.around, w.length, w.along.x, w.along.y, w.along.z};
        v->form = mixed(v->form, held, sizeof held);
        v->form = mixed(v->form, &w.seed, sizeof w.seed);
      }
      if (m->paint)
        m->paint(f, &p);
      v->there = mixed(v->there, &p.fade, sizeof p.fade);
      some += p.fade < .95f;
      whole += p.fade < .02f;
    }
  }
  v->is_whole = whole > .3f * some;
  v->was_whole |= v->is_whole;
  v->was_sheer |= !v->is_whole;
  v->form = mixed(v->form, &v->place, sizeof v->place);
  int is_same = v->last >= 0 && v->form == v->old_form;
  if (!is_same) {
    v->since = number;
    v->since_look = 0;
    v->is_changing = 0;
    v->least = 1;
  } else {
    v->since_look++;
    v->is_changing |= v->there != v->old_there;
  }
  v->old_form = v->form;
  v->old_there = v->there;
}

// ---- the bodies in the picture ----------------------------------------------------
// What is solid, and before it the veils that are whole. Only where another veil lies: else nothing
// asks for them.
static struct {
  int *tri; // number of the triangle + 1, 0: the sky
  float *near; // as in canvas
} bodies;
static int is_sheer(int tri) { return veil_at[tri] >= 0 && !veils[veil_at[tri]].is_whole; }
static void find_bodies(const Frame *f) {
  static uint8_t *is_asked;
  const Scene *s = f->scene;
  if (!is_asked) {
    is_asked = buffer(n_all());
    bodies.tri = buffer(sizeof *bodies.tri * n_all());
    bodies.near = buffer(sizeof *bodies.near * n_all());
  }
  int has_whole = 0;
  for (int i = 0; i < n_veils; i++)
    has_whole |= veils[i].n && veils[i].is_whole;
  for (size_t i = 0; i < n_all(); i++) {
    bodies.tri[i] = canvas.tri[i];
    bodies.near[i] = canvas.near[i];
  }
  if (!has_whole)
    return;
  memset(is_asked, 0, n_all());
  for (int i = 0; i < s->n_tris; i++)
    if (is_sheer(i)) {
      find_points(f, &s->tris[i]);
      for (int k = 0; k < points.n; k++)
        is_asked[points.at[k]] = 1;
    }
  for (int i = 0; i < s->n_tris; i++) {
    if (veil_at[i] < 0 || is_sheer(i))
      continue;
    const Tri *t = &s->tris[i];
    find_points(f, t);
    Plane plane = plane_of(t);
    for (int k = 0; k < points.n; k++) {
      int at = points.at[k];
      float near = depth_of(t, points.metres[k]);
      if (!is_asked[at] || !(near > bodies.near[at]) ||
          !has_stroke(f, t, &plane, mad(f->cam.o, ray_of(f, at % canvas.w, at / canvas.w), points.metres[k])))
        continue;
      bodies.tri[at] = i + 1;
      bodies.near[at] = near;
    }
  }
}
static float metres_to_body(size_t at) { // near is as in canvas, so metres_at() is asked
  float near = canvas.near[at];
  uint32_t tri = canvas.tri[at];
  canvas.near[at] = bodies.near[at];
  canvas.tri[at] = bodies.tri[at];
  float metres = metres_at(at);
  canvas.near[at] = near;
  canvas.tri[at] = tri;
  return metres;
}

// ---- does it go through?
// Where the segment from a to b meets a triangle
static int meets(V a, V b, const Tri *t, V *where) {
  V n = cross(sub(t->p[1], t->p[0]), sub(t->p[2], t->p[0]));
  float da = dot(sub(a, t->p[0]), n), db = dot(sub(b, t->p[0]), n);
  if ((da > 0) == (db > 0))
    return 0;
  V p = mix(a, b, da / (da - db));
  for (int k = 0; k < 3; k++) {
    V side = cross(n, sub(t->p[(k + 1) % 3], t->p[k]));
    if (dot(side, sub(p, t->p[k])) < 0)
      return 0;
  }
  *where = p;
  return 1;
}
static int is_in_picture(const Frame *f, V p) {
  V q = to_camera(f, p);
  float x = f->cam.cx + q.x * f->cam.f / q.z, y = f->cam.cy - q.y * f->cam.f / q.z;
  return q.z > NEAR_PLANE && x >= 0 && y >= 0 && x < canvas.w && y < canvas.h;
}
typedef struct {
  V low, high;
} Room;
static Room room_of(const Tri *t) {
  Room r = {t->p[0], t->p[0]};
  for (int k = 1; k < 3; k++) {
    r.low = v3(fminf(r.low.x, t->p[k].x), fminf(r.low.y, t->p[k].y), fminf(r.low.z, t->p[k].z));
    r.high = v3(fmaxf(r.high.x, t->p[k].x), fmaxf(r.high.y, t->p[k].y), fmaxf(r.high.z, t->p[k].z));
  }
  return r;
}
static int touch(const Room *a, const Room *b) {
  return a->low.x <= b->high.x && b->low.x <= a->high.x && a->low.y <= b->high.y &&
         b->low.y <= a->high.y && a->low.z <= b->high.z && b->low.z <= a->high.z;
}
// Do the surfaces of a piece of a veil, triangles first..end-1, and of a body meet somewhere in the
// picture where the veil has a stroke? It can lie before one tree and behind the next without
// touching either.
static int is_cut(const Frame *f, int first, int end, int body) {
  const Scene *s = f->scene;
  int is = 0, veil = veil_at[first];
  Room *rooms = buffer(sizeof *rooms * (end - first));
  Room all = {{1e30f, 1e30f, 1e30f}, {-1e30f, -1e30f, -1e30f}};
  for (int i = first; i < end; i++) {
    Room r = rooms[i - first] = room_of(&s->tris[i]);
    all.low = v3(fminf(all.low.x, r.low.x), fminf(all.low.y, r.low.y), fminf(all.low.z, r.low.z));
    all.high = v3(fmaxf(all.high.x, r.high.x), fmaxf(all.high.y, r.high.y), fmaxf(all.high.z, r.high.z));
  }
  for (int i = 0; i < s->n_tris && !is; i++) {
    const Tri *t = &s->tris[i];
    if (body_at[i] != body || is_sheer(i) || t->bits & HIDDEN)
      continue;
    Room r = room_of(t);
    if (!touch(&r, &all) || looks_up(t))
      continue;
    for (int j = first; j < end && !is; j++) {
      if (veil_at[j] != veil || !touch(&r, &rooms[j - first]))
        continue;
      const Tri *w = &s->tris[j];
      Plane plane = plane_of(w);
      for (int k = 0; k < 6 && !is; k++) {
        const Tri *edge = k < 3 ? t : w, *face = k < 3 ? w : t;
        V p;
        is = meets(edge->p[k % 3], edge->p[(k + 1) % 3], face, &p) && is_in_picture(f, p) &&
             has_stroke(f, w, &plane, p);
      }
    }
  }
  free(rooms);
  return is;
}

static int least_through(void) { return n_all() / LEAST_THROUGH + 1; }
static void add_piece(int veil, const Pair *a) {
  int i = 0;
  while (i < n_found && (found[i].veil != veil || found[i].body != a->body))
    i++;
  if (i == n_found) {
    new_fault((Fault){.veil = veils[veil].way, .body = a->body, .mat = veils[veil].mat, .first = -2, .is_fixed = 1});
    found = grow(found, n_found, &max_found, 64, sizeof *found);
    found[n_found++] = (Found){veil, a->body, n_faults - 1, veils[veil].place, 0, 0, a->x0, a->y0, a->x1, a->y1};
  }
  Found *b = &found[i];
  if (!b->before) {
    b->x0 = a->x0, b->y0 = a->y0;
    b->x1 = a->x1, b->y1 = a->y1;
  }
  b->before += a->before;
  b->behind += a->behind;
  b->x0 = a->x0 < b->x0 ? a->x0 : b->x0;
  b->x1 = a->x1 > b->x1 ? a->x1 : b->x1;
  b->y0 = a->y0 < b->y0 ? a->y0 : b->y0;
  b->y1 = a->y1 > b->y1 ? a->y1 : b->y1;
}
static void note_through(const Found *a, int number) {
  static Far far;
  const Veil *v = &veils[a->veil];
  Fault *b = &faults[a->fault];
  float all = n_all(), before = a->before / all, behind = a->behind / all;
  if (b->first == -2)
    b->first = number;
  b->last = number;
  b->is_fixed &= v->place == a->place;
  if (fminf(before, behind) <= fminf(b->before, b->behind))
    return;
  memset(&far, 0, sizeof far);
  for (size_t at = 0; at < n_all(); at++)
    if (bodies.tri[at] && body_at[bodies.tri[at] - 1] == a->body)
      note_far(&far, metres_to_body(at));
  b->most = number;
  b->before = before;
  b->behind = behind;
  b->veil_near = far_at(&v->far, .02f);
  b->veil_far = far_at(&v->far, .98f);
  b->body_near = far_at(&far, .02f);
  b->body_far = far_at(&far, .98f);
  b->x0 = a->x0 / (float)canvas.w;
  b->x1 = (a->x1 + 1) / (float)canvas.w;
  b->y0 = a->y0 / (float)canvas.h;
  b->y1 = (a->y1 + 1) / (float)canvas.h;
}
// Triangles first..end-1: one piece of a veil, by its number as a part
static void look_at_piece(const Frame *f, int first, int end) {
  enum { MOST = 64 };
  static int *stamp, last_stamp; // of the last piece and body that was counted at each point
  static Pair all[MOST];
  const Scene *s = f->scene;
  int n = 0, veil = veil_at[first];
  if (!stamp || last_stamp > 1 << 30) {
    if (!stamp)
      stamp = buffer(sizeof *stamp * n_all());
    memset(stamp, 0, sizeof *stamp * n_all());
    last_stamp = 0;
  }
  for (int i = first; i < end; i++) {
    const Tri *t = &s->tris[i];
    if (veil_at[i] != veil)
      continue;
    find_points(f, t);
    Plane plane = plane_of(t);
    for (int k = 0; k < points.n; k++) {
      int at = points.at[k], x = at % canvas.w, y = at / canvas.w, there = bodies.tri[at], j = 0;
      if (!there || looks_up(&s->tris[there - 1]))
        continue;
      int body = body_at[there - 1];
      if (is_one_thing(veils[veil].way, t->mat, body) ||
          !has_stroke(f, t, &plane, mad(f->cam.o, ray_of(f, x, y), points.metres[k])))
        continue;
      while (j < n && all[j].body != body)
        j++;
      if (j == MOST)
        continue; // so many bodies behind one piece: none of them is large
      if (j == n)
        all[n++] = (Pair){.body = body, .x0 = canvas.w, .y0 = canvas.h};
      if (stamp[at] == last_stamp + j + 1)
        continue;
      stamp[at] = last_stamp + j + 1;
      note_far(&veils[veil].far, points.metres[k]);
      Pair *a = &all[j];
      if (!(depth_of(t, points.metres[k]) > bodies.near[at])) {
        a->behind++;
        continue;
      }
      a->before++;
      a->x0 = x < a->x0 ? x : a->x0;
      a->x1 = x > a->x1 ? x : a->x1;
      a->y0 = y < a->y0 ? y : a->y0;
      a->y1 = y > a->y1 ? y : a->y1;
    }
  }
  last_stamp += MOST;
  for (int j = 0; j < n; j++)
    if (all[j].before >= least_through() && all[j].behind >= least_through() &&
        is_cut(f, first, end, all[j].body))
      add_piece(veil, &all[j]);
}
static void look_through(const Frame *f, int number) {
  const Scene *s = f->scene;
  for (int i = 0; i < n_found; i++)
    found[i].before = found[i].behind = 0;
  for (int i = 0, end; i < s->n_tris; i = end) {
    const Tri *t = &s->tris[i];
    end = i + 1;
    if (veil_at[i] < 0 || !is_sheer(i) || materials[t->mat].flags & THROUGH)
      continue;
    while (end < s->n_tris && veil_at[end] == veil_at[i] && s->tris[end].id == t->id)
      end++;
    look_at_piece(f, i, end);
  }
  for (int i = 0; i < n_found; i++)
    if (found[i].before)
      note_through(&found[i], number);
}

// ---- does it stand still?
static float seen_of(const Frame *f, int veil) { // the share of the picture that its strokes cover
  static uint8_t *is_there;
  const Scene *s = f->scene;
  int n = 0;
  if (!is_there)
    is_there = buffer(n_all());
  memset(is_there, 0, n_all());
  for (int i = veils[veil].first_tri; i < s->n_tris; i++) {
    const Tri *t = &s->tris[i];
    if (veil_at[i] != veil)
      continue;
    find_points(f, t);
    Plane plane = plane_of(t);
    for (int k = 0; k < points.n; k++) {
      int at = points.at[k];
      if (is_there[at] || !(depth_of(t, points.metres[k]) > bodies.near[at]))
        continue;
      V ray = ray_of(f, at % canvas.w, at / canvas.w);
      n += is_there[at] = has_stroke(f, t, &plane, mad(f->cam.o, ray, points.metres[k]));
    }
  }
  return n / (float)n_all();
}
static Fault *still_fault(const Veil *v) { // the one that has begun with this form, or 0
  for (int i = n_faults - 1; i >= 0; i--)
    if (faults[i].is_still && faults[i].veil == v->way && faults[i].mat == v->mat)
      return faults[i].first == v->since ? &faults[i] : 0;
  return 0;
}
static void look_still(const Frame *f, int veil, int number, float seconds) {
  Veil *v = &veils[veil];
  if (!v->since_look)
    return;
  float seen = seen_of(f, veil);
  if (seen * LEAST_STILL < 1) { // it begins anew where it is large enough
    v->since = number;
    v->since_look = v->is_changing = 0;
    v->least = 1;
    return;
  }
  v->least = fminf(v->least, seen);
  if (seconds < 1 || v->since_look < 3)
    return;
  Fault *a = still_fault(v);
  if (!a)
    a = new_fault((Fault){.is_still = 1, .veil = v->way, .mat = v->mat, .first = v->since});
  a->last = number;
  a->comes_and_goes = v->is_changing;
  if (seen > a->seen) {
    a->seen = seen;
    a->most = number;
  }
}

void layers_look(Frame *f, int number, int rate, int what) {
  if (!name_all(f->scene)) {
    for (int i = 0; i < n_veils; i++)
      veils[i].last = -1;
    return;
  }
  int n_sheer = 0;
  for (int i = 0; i < n_veils; i++)
    if (veils[i].n) {
      take_form(f, &veils[i], number);
      if (veils[i].is_whole)
        continue;
      n_sheer++;
      note_sheer(onda_way(veils[i].way, materials[veils[i].mat].name, 0, ""));
    }
  if (n_sheer) {
    n_looked++;
    rasterize(f);
    find_bodies(f);
  }
  if (what & TELL_THROUGH && n_sheer)
    look_through(f, number);
  for (int i = 0; i < n_veils && what & TELL_STILL; i++) {
    Veil *v = &veils[i];
    if (!v->n) {
      v->last = -1;
      continue;
    }
    if (!v->is_whole)
      look_still(f, i, number, (number - v->since) / (float)rate);
    v->last = number;
  }
}

// ---- in lines -------------------------------------------------------------------
static FILE *out;
static char *said;
static size_t said_size;
static void open_lines(void) {
  out = open_memstream(&said, &said_size);
  if (!out)
    fail(0, "out of memory");
}
static void close_lines(Give *give) {
  fclose(out);
  if (said_size)
    give(said, said_size);
  free(said);
}
// Its name, and where: the film's own line, or that from which a library's thing was called; for a
// library's, the library.
static void tell_way(int way) {
  const Way *w = &ways[way];
  if (!way) {
    fprintf(out, "\t\t\t");
    return;
  }
  if (is_own(way)) {
    const char *line = w->line ? w->line : w->parent ? ways[w->parent].line : "";
    fprintf(out, "\t%s\t%s\t", w->thing, line);
    return;
  }
  int up = way;
  while (ways[up].parent && !is_own(ways[up].parent))
    up = ways[up].parent;
  const char *from = ways[ways[up].parent].line;
  fprintf(out, "\t%s\t%s\t%s", w->thing, from ? from : "", w->library);
}
void layers_tell_faults(int what, Give *give) {
  end_shot();
  open_lines();
  fprintf(out, "looked\t%d\t%d\n%s", n_sheer_ways, n_looked, film.early ? "early\n" : "");
  for (int i = 0; i < n_faults; i++) {
    const Fault *a = &faults[i];
    if (!(what & (a->is_still ? TELL_STILL : TELL_THROUGH)))
      continue;
    fprintf(out, "%s\t%d\t%d\t%d\t%s", a->is_still ? "still" : "through", a->first, a->last, a->most,
            materials[a->mat].name);
    tell_way(a->veil);
    if (a->is_still)
      fprintf(out, "\t%.5f\t%d\t%d\n", a->seen, a->comes_and_goes, materials[a->mat].flow != 0);
    else {
      tell_way(a->body);
      fprintf(out, "\t%.5f\t%.5f\t%.2f\t%.2f\t%.2f\t%.2f\t%.4f\t%.4f\t%.4f\t%.4f\t%d\n", a->before, a->behind,
              a->veil_near, a->veil_far, a->body_near, a->body_far, a->x0, a->y0, a->x1, a->y1, a->is_fixed);
    }
  }
  close_lines(give);
}

// ---- groups ---------------------------------------------------------------------
// A group is what the film calls at one line of `world`, `scenery` or a shot. If nearly all that is
// seen is in one, as after world { all() }, it is taken apart one step further.
enum { MOST_DEEP = 8, MOST_GROUPS = 400, WAYS_KEPT = 4096 };
enum { KIND_LINES = 256, KIND_POWDER = 257 }; // in the place of a material, for what has none
typedef struct {
  int way, kind;    // of the first that belongs to it: how it is called
  int deep;         // so many steps of the way count
  int seen, all, veil; // points; all: also where something else covers it; veil: a material, or 0
  int n_shapes, is_picked;
  Far far;
  float moves; // metres a second, all of it as one; -1: its shapes are not the same ones
  float stirs; // the middle one of how fast its shapes move against that
  int flows;
  int x, y; // where most of it is seen
} Heap;
static Heap *heaps;
static int n_heaps;
static int opened[MOST_GROUPS], n_opened; // ways that are taken apart

static int chain_of(int way, int *all) { // from the outermost on; gives how many
  int n = 0, deep = 0;
  for (int w = way; w; w = ways[w].parent)
    n++;
  for (int w = way; w; w = ways[w].parent, deep++)
    if (n - 1 - deep < MOST_DEEP)
      all[n - 1 - deep] = w;
  return n < MOST_DEEP ? n : MOST_DEEP;
}
// The way that stands for the group, and by *kind the material of a shape that is made right there.
static int group_way(int way, int *kind, int *deep) {
  int chain[MOST_DEEP], n = chain_of(way, chain), k = 1;
  *deep = 1;
  if (!n)
    return 0;
  for (;; k++) {
    if (k >= n)
      return *deep = n, chain[n - 1];
    int called = onda_way(chain[k - 1], ways[chain[k]].thing, 0, ways[chain[k]].library), is_open = 0;
    for (int i = 0; i < n_opened; i++)
      is_open |= opened[i] == called;
    if (!is_open) {
      *kind = -1;
      *deep = k + 1;
      return called;
    }
  }
}
static int heap_of(int way, int kind) {
  int deep, g = group_way(way, &kind, &deep);
  for (int i = 0; i < n_heaps; i++)
    if (heaps[i].way == g && heaps[i].kind == kind)
      return i;
  if (n_heaps == MOST_GROUPS)
    return MOST_GROUPS - 1; // the rest are counted as one: they are told as "more" anyhow
  heaps[n_heaps] = (Heap){.way = g, .kind = kind, .deep = deep};
  return n_heaps++;
}

typedef struct { // of each list: the group of each of its things; and all of them, group by group
  int *of[3], n[3], *sorted[3], *begins[3]; // begins: of each group in `sorted`, and the end of the last
} Belongs;
static Belongs belongs;
static void take_groups(const Scene *s) {
  int n[3] = {s->n_tris, s->n_lines, s->n_puffs};
  if (!heaps)
    heaps = buffer(sizeof *heaps * MOST_GROUPS);
  n_heaps = 0;
  for (int list = 0; list < 3; list++) {
    free(belongs.of[list]);
    int *of = belongs.of[list] = buffer(sizeof *of * (n[list] + 1)), last = -1, last_kind = -1, g = 0;
    belongs.n[list] = n[list];
    for (int i = 0, at = -1; i < n[list]; i++) {
      while (at + 1 < n_made && made[at + 1].first[list] <= i)
        at++;
      int is_mesh = !list && i < s->mesh_tris, way = is_mesh || at < 0 ? 0 : made[at].way;
      int kind = list == 1 ? KIND_LINES : list ? KIND_POWDER : s->tris[i].mat;
      if (way != last || kind != last_kind)
        g = heap_of(way, kind);
      last = way;
      last_kind = kind;
      of[i] = g;
      heaps[g].n_shapes++;
      if (!list && is_veil(&s->tris[i]) && !heaps[g].veil)
        heaps[g].veil = s->tris[i].mat;
    }
  }
  for (int list = 0; list < 3; list++) {
    free(belongs.sorted[list]), free(belongs.begins[list]);
    int *begins = belongs.begins[list] = buffer(sizeof *begins * (n_heaps + 2));
    int *sorted = belongs.sorted[list] = buffer(sizeof *sorted * (n[list] + 1));
    memset(begins, 0, sizeof *begins * (n_heaps + 2));
    for (int i = 0; i < n[list]; i++) // two places on: the next loop moves them down by one
      begins[belongs.of[list][i] + 2]++;
    for (int g = 0; g < n_heaps; g++)
      begins[g + 1] += begins[g];
    for (int i = 0; i < n[list]; i++)
      sorted[begins[belongs.of[list][i] + 1]++] = i;
  }
}

// ---- what is seen of each
static uint16_t *who;   // of each point: number of the group + 1, 0: the sky
static float *who_far;  // metres to it
static void count_triangles(Frame *f) {
  const Scene *s = f->scene;
  int *stamp = buffer(sizeof *stamp * n_all());
  memset(stamp, 0, sizeof *stamp * n_all());
  for (int g = 0; g < n_heaps; g++) // of one after the other, so that a point counts once for each
    for (int j = belongs.begins[0][g]; j < belongs.begins[0][g + 1]; j++) {
      const Tri *t = &s->tris[belongs.sorted[0][j]];
      if (t->bits & HIDDEN)
        continue;
      find_points(f, t);
      Plane plane = plane_of(t);
      for (int k = 0; k < points.n; k++) {
        int at = points.at[k];
        if (stamp[at] == g + 1)
          continue;
        if (is_veil(t) && !has_stroke(f, t, &plane, mad(f->cam.o, ray_of(f, at % canvas.w, at / canvas.w),
                                                         points.metres[k])))
          continue;
        stamp[at] = g + 1;
        heaps[g].all++;
      }
    }
  free(stamp);
  for (size_t i = 0; i < n_all(); i++) {
    who[i] = canvas.tri[i] ? belongs.of[0][canvas.tri[i] - 1] + 1 : 0;
    who_far[i] = canvas.tri[i] ? metres_at(i) : 0;
  }
}
static int differs(V a, V b) {
  return fabsf(a.x - b.x) + fabsf(a.y - b.y) + fabsf(a.z - b.z) > .02f;
}
// Lines and powder have no triangles. The engine draws those of one group alone: where the colour
// changes they are seen; and once more over nothing, for all there is of them.
static void count_drawn(Frame *f, int list) {
  Scene *s = f->scene;
  int n = list == 1 ? s->n_lines : s->n_puffs;
  if (!n)
    return;
  size_t size = sizeof *canvas.colour * n_all();
  V *before = buffer(size);
  float *near = buffer(sizeof *near * n_all()); // powder leaves its marks in all three
  uint32_t *tri = buffer(sizeof *tri * n_all());
  uint8_t *mat = buffer(n_all());
  size_t each = list == 1 ? sizeof *s->lines : sizeof *s->puffs;
  char *all = list == 1 ? (char *)s->lines : (char *)s->puffs, *kept = buffer(each * (n + 1));
  memcpy(kept, all, each * n);
  memcpy(near, canvas.near, sizeof *near * n_all());
  memcpy(tri, canvas.tri, sizeof *tri * n_all());
  memcpy(mat, canvas.mat, n_all());
  for (int g = 0; g < n_heaps; g++) {
    int some = 0;
    static Far far;
    memset(&far, 0, sizeof far);
    for (int i = 0; i < n; i++)
      if (belongs.of[list][i] == g) {
        memcpy(all + each * some++, kept + each * i, each);
        V p = list == 1 ? mix(((Line *)kept)[i].a, ((Line *)kept)[i].b, .5f) : ((Puff *)kept)[i].centre;
        V q = is_place(p) ? to_camera(f, p) : v3(0, 0, 0);
        if (is_place(p) && is_in_picture(f, p))
          note_far(&far, q.z);
      }
    if (!some)
      continue;
    *(list == 1 ? &s->n_lines : &s->n_puffs) = some;
    for (int alone = 0; alone < 2; alone++) {
      memcpy(before, canvas.colour, size);
      if (alone)
        for (size_t i = 0; i < n_all(); i++)
          canvas.near[i] = 0;
      if (list == 1)
        draw_lines(f);
      else
        draw_powder(f);
      for (size_t i = 0; i < n_all(); i++) {
        if (!differs(before[i], canvas.colour[i]))
          continue;
        if (alone)
          heaps[g].all++;
        else {
          who[i] = g + 1;
          who_far[i] = 0;
        }
      }
      memcpy(canvas.near, near, sizeof *near * n_all());
      memcpy(canvas.tri, tri, sizeof *tri * n_all());
      memcpy(canvas.mat, mat, n_all());
      if (alone)
        memcpy(canvas.colour, before, size);
    }
    for (int i = 0; i < BINS; i++) // where it is drawn no distance is kept: so by where they stand
      heaps[g].far.bin[i] += far.bin[i];
    heaps[g].far.n += far.n;
  }
  memcpy(all, kept, each * n);
  *(list == 1 ? &s->n_lines : &s->n_puffs) = n;
  free(kept), free(before), free(near), free(tri), free(mat);
}

// ---- how they move
typedef struct {
  V at;
  float course; // of its strokes
  int way, kind, id;
} Was;
static struct { // the other picture
  Was *all[3];
  int n[3], number;
} old;
static V middle_of(const Scene *s, int list, int i) {
  if (list == 1)
    return mix(s->lines[i].a, s->lines[i].b, .5f);
  if (list == 2)
    return s->puffs[i].centre;
  const V *p = s->tris[i].p;
  return mul(add(add(p[0], p[1]), p[2]), 1 / 3.f);
}
static float course_at(const Frame *f, int i) { // where the strokes of a triangle are
  const Tri *t = &f->scene->tris[i];
  const Material *m = &materials[t->mat];
  if (!m->flow || t->bits & HIDDEN)
    return 0;
  Plane plane = plane_of(t);
  Spot p = {.p = middle_of(f->scene, 0, i), .id = t->id, .mat = t->mat};
  on_plane(t, &plane, p.p, &p.n, &p.local);
  p.dist = len(sub(p.p, f->cam.o));
  Course w = {.width = 1, .length = m->length};
  m->flow(f, &p, &w);
  return w.s + w.t;
}
static int id_of(const Scene *s, int list, int i) {
  return list == 2 ? s->puffs[i].seed : list ? 0 : s->tris[i].id;
}
void layers_remember(Frame *f, int number) {
  const Scene *s = f->scene;
  int n[3] = {s->n_tris, s->n_lines, s->n_puffs};
  old.number = number;
  for (int list = 0; list < 3; list++) {
    old.n[list] = n[list];
    old.all[list] = buffer(sizeof(Was) * (n[list] + 1));
    for (int i = 0, at = -1; i < n[list]; i++) {
      while (at + 1 < n_made && made[at + 1].first[list] <= i)
        at++;
      int is_mesh = !list && i < s->mesh_tris;
      old.all[list][i] = (Was){middle_of(s, list, i), list ? 0 : course_at(f, i),
                               is_mesh || at < 0 ? 0 : made[at].way,
                               list == 1 ? KIND_LINES : list ? KIND_POWDER : s->tris[i].mat, id_of(s, list, i)};
    }
  }
}
static int by_size(const void *a, const void *b) {
  float x = *(const float *)a, y = *(const float *)b;
  return (x > y) - (x < y);
}
static int old_group(const Was *a) { // -1: there is none like it now
  int kind = a->kind, deep, way = group_way(a->way, &kind, &deep);
  for (int g = 0; g < n_heaps; g++)
    if (heaps[g].way == way && heaps[g].kind == kind)
      return g;
  return -1;
}
typedef struct {
  int group, id, at;
} Same;
static int by_id(const void *a, const void *b) {
  const Same *x = a, *y = b;
  if (x->group != y->group)
    return x->group < y->group ? -1 : 1;
  if (x->id != y->id)
    return x->id < y->id ? -1 : 1;
  return (x->at > y->at) - (x->at < y->at);
}
static int end_of_run(const Same *a, int from, int n) { // of one group and id
  int i = from;
  while (i < n && a[i].group == a[from].group && a[i].id == a[from].id)
    i++;
  return i;
}
static float middle_one(float *all, int n) {
  qsort(all, n, sizeof *all, by_size);
  return n ? all[n / 2] : 0;
}
// How a group moves: the middle one of the ways of all its shapes, along x, y and z. Shapes come and
// go, so each is held against the one that had the same number as a part and the same place among those.
static void find_moves(const Frame *f, float seconds) {
  const Scene *s = f->scene;
  V **ways_gone = buffer(sizeof *ways_gone * (n_heaps + 1));
  int *done = buffer(sizeof *done * (n_heaps + 1));
  for (int g = 0; g < n_heaps; g++) {
    ways_gone[g] = buffer(sizeof **ways_gone * (heaps[g].n_shapes + 1));
    done[g] = 0;
  }
  for (int list = 0; list < 3; list++) {
    int n = belongs.n[list], m = 0;
    Same *now = buffer(sizeof *now * (n + 1)), *was = buffer(sizeof *was * (old.n[list] + 1));
    for (int i = 0; i < n; i++)
      now[i] = (Same){belongs.of[list][i], id_of(s, list, i), i};
    for (int i = 0, g = -1; i < old.n[list]; i++) {
      const Was *a = &old.all[list][i];
      if (!i || a->way != a[-1].way || a->kind != a[-1].kind)
        g = old_group(a);
      if (g >= 0)
        was[m++] = (Same){g, a->id, i};
    }
    qsort(now, n, sizeof *now, by_id);
    qsort(was, m, sizeof *was, by_id);
    for (int i = 0, k = 0; i < n && k < m;) {
      Same a = now[i], b = was[k];
      a.at = b.at = 0;
      int order = by_id(&a, &b), i_end = end_of_run(now, i, n), k_end = end_of_run(was, k, m);
      if (!order && i_end - i == k_end - k)
        for (int j = 0; j < i_end - i; j++) {
          const Was *then = &old.all[list][was[k + j].at];
          int at = now[i + j].at, g = a.group;
          ways_gone[g][done[g]++] = mul(sub(middle_of(s, list, at), then->at), 1 / seconds);
          if (!list)
            heaps[g].flows |= course_at(f, at) != then->course;
        }
      if (order <= 0)
        i = i_end;
      if (order >= 0)
        k = k_end;
    }
    free(now), free(was);
  }
  for (int g = 0; g < n_heaps; g++) {
    int n = done[g];
    float *all = buffer(sizeof *all * (n + 1)), along[3];
    for (int k = 0; k < 3; k++) {
      for (int i = 0; i < n; i++)
        all[i] = k == 0 ? ways_gone[g][i].x : k == 1 ? ways_gone[g][i].y : ways_gone[g][i].z;
      along[k] = middle_one(all, n);
    }
    V way = v3(along[0], along[1], along[2]);
    for (int i = 0; i < n; i++)
      all[i] = len(sub(ways_gone[g][i], way));
    heaps[g].stirs = middle_one(all, n);
    heaps[g].moves = 2 * n < heaps[g].n_shapes ? -1 : len(way);
    free(all), free(ways_gone[g]);
  }
  free(done), free(ways_gone);
}

// ---- the answer
static void tell_name(int g) { // by which is_in_group() finds it again
  const Heap *a = &heaps[g];
  int chain[MOST_DEEP + 1], n = 0;
  if (!a->way) {
    fputs(a->kind == KIND_LINES ? "lines" : a->kind == KIND_POWDER ? "powder" : materials[a->kind].name, out);
    return;
  }
  for (int w = a->way; w && n < MOST_DEEP; w = ways[w].parent)
    chain[n++] = w;
  fputc('@', out);
  for (int i = n - 1; i >= 0; i--) {
    const Way *w = &ways[chain[i]];
    fprintf(out, "%s%s", i < n - 1 ? ">" : "", w->line ? w->line : w->thing);
  }
  if (a->kind >= 0)
    fprintf(out, ">=%s", a->kind == KIND_LINES ? "lines" : a->kind == KIND_POWDER ? "powder"
                                                                                 : materials[a->kind].name);
}
int is_in_group(const Scene *s, int list, int i, const char *name) {
  if (*name++ != '@' || (!list && i < s->mesh_tris))
    return 0;
  int chain[MOST_DEEP], n = chain_of(way_at(list, i), chain);
  for (int k = 0; *name; k++) {
    size_t size = strcspn(name, ">");
    int is_last = !name[size];
    const char *mine;
    if (*name == '=') {
      mine = list == 1 ? "lines" : list == 2 ? "powder" : materials[s->tris[i].mat].name;
      return k == n && !strcmp(mine, name + 1);
    }
    if (k >= n)
      return 0;
    mine = is_last ? ways[chain[k]].thing : ways[chain[k]].line;
    if (strlen(mine) != size || strncmp(mine, name, size))
      return 0;
    if (is_last)
      return 1;
    name += size + 1;
  }
  return 0;
}
static void tell_heap(int g) {
  const Heap *a = &heaps[g];
  const Way *w = &ways[a->way];
  const char *kind = a->kind < 0 ? "" : a->kind == KIND_LINES ? "lines" : a->kind == KIND_POWDER
                                                               ? "powder" : materials[a->kind].name;
  const char *line = !a->way ? "" : w->line ? w->line : ways[w->parent].line;
  fprintf(out, "layer\t%s\t%s\t%s\t", a->way && !w->line ? w->thing : a->kind == GROUND ? "the ground" : kind,
          line, a->veil ? materials[a->veil].name : "");
  tell_name(g);
  fprintf(out, "\t%.5f\t%.5f\t%.2f\t%.2f\t%.2f\t%.3f\t%.3f\t%d\t%d\t%.4f\t%.4f\n", a->seen / (float)n_all(),
          a->all / (float)n_all(), far_at(&a->far, .02f), far_at(&a->far, .98f), far_at(&a->far, .5f),
          a->moves, a->stirs, a->flows, g,
          a->x / (float)canvas.w, a->y / (float)canvas.h);
}
static void count_all(Frame *f) {
  take_groups(f->scene);
  count_triangles(f);
}
static int open_largest(void) { // nearly all is in one: is there a step to go into it?
  int most = -1, sum = 0;
  for (int g = 0; g < n_heaps; g++) {
    if (!heaps[g].way)
      continue;
    sum += heaps[g].seen;
    if (most < 0 || heaps[g].seen > heaps[most].seen)
      most = g;
  }
  if (most < 0 || heaps[most].seen < .8f * sum || heaps[most].kind >= 0 || !is_own(heaps[most].way) ||
      n_opened == MOST_GROUPS || heaps[most].deep >= MOST_DEEP - 1)
    return 0;
  opened[n_opened++] = heaps[most].way;
  return 1;
}
// The middle of that part of the picture, a tenth of it wide and high, where one sees most of it.
static void find_places(void) {
  const int W = canvas.w, H = canvas.h, w = W / 10, h = H / 10;
  int *sum = buffer(sizeof *sum * (W + 1) * (H + 1)); // of all above and to the left
  for (int g = 0; g < n_heaps; g++) {
    int most = 0;
    if (!heaps[g].seen)
      continue;
    memset(sum, 0, sizeof *sum * (W + 1));
    for (int y = 0; y < H; y++) {
      int row = 0, *at = &sum[(y + 1) * (W + 1)];
      at[0] = 0;
      for (int x = 0; x < W; x++) {
        row += who[(size_t)y * W + x] == g + 1;
        at[x + 1] = at[x - W] + row;
      }
    }
    float best = 1e30f;
    double mx = 0, my = 0;
    for (int y = 0; y < H; y++)
      for (int x = 0; x < W; x++)
        if (who[(size_t)y * W + x] == g + 1)
          mx += x, my += y;
    mx /= heaps[g].seen, my /= heaps[g].seen;
    for (int y = 0; y + h <= H; y += 2)
      for (int x = 0; x + w <= W; x += 2) {
        const int *a = &sum[y * (W + 1) + x], *b = a + h * (W + 1);
        int n = b[w] - b[0] - a[w] + a[0];
        float away = hypotf(x + w / 2 - mx, y + h / 2 - my); // of equal ones the one nearest its middle
        if (n < most || (n == most && away >= best))
          continue;
        most = n;
        best = away;
        heaps[g].x = x + w / 2;
        heaps[g].y = y + h / 2;
      }
  }
  free(sum);
}
static void see_all_groups(Frame *f, V *colour) {
  memcpy(canvas.colour, colour, sizeof *colour * n_all());
  count_all(f);
  count_drawn(f, 2);
  count_drawn(f, 1);
  for (size_t i = 0; i < n_all(); i++)
    if (who[i]) {
      heaps[who[i] - 1].seen++;
      if (who_far[i] > 0)
        note_far(&heaps[who[i] - 1].far, who_far[i]);
    }
  for (int g = 0; g < n_heaps; g++)
    if (heaps[g].all < heaps[g].seen) // by a point or two, where drawing lines rounds otherwise
      heaps[g].all = heaps[g].seen;
}
void layers_tell(Frame *f, int number, int rate, Give *give) {
  who = buffer(sizeof *who * n_all());
  who_far = buffer(sizeof *who_far * n_all());
  rasterize(f);
  memset(canvas.colour, 0, sizeof *canvas.colour * n_all());
  draw_veils(f);
  V *colour = buffer(sizeof *colour * n_all());
  memcpy(colour, canvas.colour, sizeof *colour * n_all());
  do
    see_all_groups(f, colour);
  while (open_largest());
  find_places();
  if (number != old.number)
    find_moves(f, abs(number - old.number) / (float)rate);
  int sky = 0;
  for (size_t i = 0; i < n_all(); i++)
    sky += !who[i];
  open_lines();
  fprintf(out, "sky\t%.5f\n", sky / (float)n_all());
  for (int g = 0; g < n_heaps; g++)
    if (heaps[g].all)
      tell_heap(g);
  // which group a fault belongs to
  end_shot();
  for (int i = 0; i < n_faults; i++) {
    int veil = -1, body = -1;
    for (int k = 0; k < f->scene->n_tris; k++) {
      const Tri *t = &f->scene->tris[k];
      int way = k < f->scene->mesh_tris ? 0 : way_at(0, k);
      if (veil < 0 && t->mat == faults[i].mat && way == faults[i].veil)
        veil = belongs.of[0][k];
      if (body < 0 && !faults[i].is_still && body_of(way, t->mat) == faults[i].body)
        body = belongs.of[0][k];
    }
    fprintf(out, "fault\t%d\t%d\n", veil, body);
  }
  close_lines(give);
  free(who), free(who_far), free(colour);
}
