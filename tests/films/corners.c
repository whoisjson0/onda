// corners.c: what a picture shows only roughly, the triangles that lathe() makes. Says how many of
// their normals are right, how many bodies have a crack, and the first fault of each kind.
#include "internal.h"
#include <stdio.h>
#include <stdlib.h>

enum { SKIN = GROUND + 1, CUT };
static const Look looks[] = {{.under = {1, 1, 1}}};
static const Material skins[] = {[SKIN] = {"skin"}, [CUT] = {"cut", .flags = FACETS}};

// ---- cracks: in a closed body each edge belongs to two triangles, the same to the last digit ----
typedef struct {
  V from, to;
} Edge;
static int bodies, cracked;

static int by_place(V a, V b) {
  return a.x != b.x   ? (a.x > b.x) - (a.x < b.x)
         : a.y != b.y ? (a.y > b.y) - (a.y < b.y)
                      : (a.z > b.z) - (a.z < b.z);
}

static int by_edge(const void *a, const void *b) {
  const Edge *e = a, *g = b;
  int from = by_place(e->from, g->from);
  return from ? from : by_place(e->to, g->to);
}

static void look_for_cracks(const char *body, const Tri *t, const Tri *end) {
  Edge *edge = malloc((end - t) * 3 * sizeof *edge);
  int n = 0;
  for (; t < end; t++)
    for (int k = 0; k < 3; k++) {
      V a = t->p[k], b = t->p[(k + 1) % 3];
      edge[n++] = by_place(a, b) < 0 ? (Edge){a, b} : (Edge){b, a};
    }
  qsort(edge, n, sizeof *edge, by_edge);
  bodies++;
  for (int i = 0; i < n; i += 2)
    if (i + 1 == n || by_edge(&edge[i], &edge[i + 1])) {
      if (!cracked++)
        fprintf(stderr, "%s: a crack at %g %g %g\n", body, edge[i].from.x, edge[i].from.y,
                edge[i].from.z);
      break;
    }
  free(edge);
}

// ---- normals --------------------------------------------------------------------
static int right, wrong;

static void judge(const char *body, const char *what, V n, V p) {
  if (!what)
    right++;
  else if (!wrong++)
    fprintf(stderr, "%s: a normal %s: %g %g %g at %g %g %g\n", body, what, n.x, n.y, n.z, p.x, p.y,
            p.z);
}

// Turns a closed body and looks at every corner of it. inside: a point in its middle; ring: or, for
// a tyre, the radius of the circle in the middle of it.
static void look_at(Frame *f, const char *body, V X, V Y, V Z, const V *profile, int n, int around,
                    int mat, V inside, float ring) {
  int first = f->scene->n_tris;
  lathe(f, v3(0, 0, 0), X, Y, Z, profile, n, around, (Part){mat});
  look_for_cracks(body, &f->scene->tris[first], &f->scene->tris[f->scene->n_tris]);
  for (const Tri *t = &f->scene->tris[first]; t < &f->scene->tris[f->scene->n_tris]; t++)
    for (int k = 0; k < 3; k++) {
      V face = norm(cross(sub(t->p[1], t->p[0]), sub(t->p[2], t->p[0])));
      V p = t->p[k], out = sub(p, inside);
      if (ring > 0)
        out = sub(out, mul(norm(v3(out.x, 0, out.z)), ring));
      judge(body,
            fabsf(len(t->n[k]) - 1) > 1e-5f                    ? "has not length 1"
            : dot(t->n[k], out) <= 0                           ? "looks inwards"
            : fabsf(dot(t->n[k], face)) < .7f                  ? "leans too far"
            : mat == CUT && fabsf(dot(t->n[k], face)) < .9999f ? "is not that of a flat side"
                                                               : 0,
            t->n[k], p);
    }
}

static void look_at_ellipsoid(Frame *f, V half) { // here a formula gives them
  enum { ROWS = 24 };
  V ball[ROWS + 1];
  for (int j = 0; j <= ROWS; j++)
    ball[j] = v3(sinf(j * 3.1416f / ROWS), cosf(j * 3.1416f / ROWS), 0);
  int first = f->scene->n_tris;
  lathe(f, v3(0, 0, 0), v3(half.x, 0, 0), v3(0, half.y, 0), v3(0, 0, half.z), ball, ROWS + 1, 48,
        (Part){SKIN});
  look_for_cracks("ellipsoid", &f->scene->tris[first], &f->scene->tris[f->scene->n_tris]);
  for (const Tri *t = &f->scene->tris[first]; t < &f->scene->tris[f->scene->n_tris]; t++)
    for (int k = 0; k < 3; k++) {
      V p = t->p[k],
        wanted = norm(v3(p.x / half.x / half.x, p.y / half.y / half.y, p.z / half.z / half.z));
      judge("ellipsoid", dot(t->n[k], wanted) < .9999f ? "is not the right one" : 0, t->n[k], p);
    }
}

static void scenery(Frame *f) { // it is called once, and tri() keeps all it is given
  static const V can[] = {{0, 0}, {1, 0}, {1, 2}, {0, 2}},
                 down[] = {{0, 2}, {1, 2}, {1, 0}, {0, 0}},
                 spire[] = {{0, 0}, {.5f, 0}, {.1f, 30}, {0, 31}},
                 bent[] = {{0, 0}, {1, .2f}, {.8f, 1, .3f}, {0, 2, .6f}};
  const V X = {1, 0, 0}, Y = {0, 1, 0}, Z = {0, 0, 1}, inside = {0, 1, 0};
  enum { STEPS = 16 };
  V tyre[STEPS + 1];
  for (int i = 0; i <= STEPS; i++)
    tyre[i] = v3(2 + .5f * cosf(i * 6.2832f / STEPS), .5f * sinf(i * 6.2832f / STEPS), 0);
  look_at(f, "can", X, Y, Z, can, COUNT(can), 12, SKIN, inside, 0);
  look_at(f, "can from the top down", X, Y, Z, down, COUNT(down), 12, SKIN, inside, 0);
  look_at(f, "mirrored can", Z, Y, X, can, COUNT(can), 12, SKIN, inside, 0);
  look_at(f, "nut", X, Y, Z, can, COUNT(can), 6, CUT, inside, 0);
  look_at(f, "spire", X, Y, Z, spire, COUNT(spire), 24, SKIN, inside, 0);
  look_at(f, "bent body", X, Y, Z, bent, COUNT(bent), 24, SKIN, inside, 0);
  look_at(f, "leaning can", X, v3(.5f, 1, 0), mul(Z, 2), can, COUNT(can), 24, SKIN, v3(.5f, 1, 0),
          0);
  look_at(f, "tyre", X, Y, Z, tyre, COUNT(tyre), 24, SKIN, v3(0, 0, 0), 2);
  look_at_ellipsoid(f, v3(1.2f, .4f, 3));
  fprintf(stderr, "normals: %d right, %d wrong\ncracks: in %d of %d bodies\n", right, wrong,
          cracked, bodies);
}

static void scene(Frame *f) { camera(f, v3(0, 4, -20), v3(0, 2, 0), 45, 0, 0); }

static const Shot shots[] = {{1, scene, "corners", .id = 1}};
const Film film = {
    .shots = shots,
    .n_shots = COUNT(shots),
    .looks = looks,
    .n_looks = COUNT(looks),
    .materials = skins,
    .n_materials = COUNT(skins),
    .scenery = scenery,
};
