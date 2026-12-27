// lists.c: the lists a frame is built from. The shapes made of triangles are in shapes.onda.
#include "internal.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { MAX_PUFFS = 60000 };

void *buffer(size_t size) {
  void *p = malloc(size);
  if (!p)
    fail(0, "out of memory");
  return p;
}

void *grow(void *list, int count, int *max, int first_max, size_t size) {
  if (count < *max)
    return list;
  *max = *max ? *max * 2 : first_max;
  list = realloc(list, *max * size);
  if (!list)
    fail(0, "out of memory");
  return list;
}

// ---- triangles ------------------------------------------------------------------
static int is_turned(V a, V b, V la, V lb) { // is the way from a to b another one there?
  V way = sub(b, a), off = sub(way, sub(lb, la));
  return dot(off, off) > 1e-6f * dot(way, way);
}

static void put_in_layer(const Frame *f, int tri);
void tri(Frame *f, V a, V b, V c, V na, V nb, V nc, V la, V lb, V lc, Part p) {
  if (p.mat <= SKY || p.mat >= POWDER || !materials[p.mat].name)
    fail(f, "a shape has a material that is not in film.materials");
  float corners = sum_of(a) + sum_of(b) + sum_of(c), ways = sum_of(na) + sum_of(nb) + sum_of(nc);
  if (!is_number(corners + ways + (sum_of(la) + sum_of(lb) + sum_of(lc))))
    lost(f, is_number(corners) ? LOST_WAY : LOST_CORNER, p.mat, p.id);
  int turned = materials[p.mat].flags & LOCAL && !film.early &&
               (is_turned(a, b, la, lb) || is_turned(a, c, la, lc));
  Scene *s = f->scene;
  s->tris = grow(s->tris, s->n_tris, &s->max_tris, 400000, sizeof(Tri));
  s->tris[s->n_tris++] = (Tri){
      .p = {a, b, c},
      .n = {na, nb, nc},
      .local = {la, lb, lc},
      .mat = p.mat,
      .bits = (p.grain & GRAIN_BITS) | (p.flags & PART_FLAGS) | (turned ? TURNED : 0),
      .id = p.id,
  };
  if (f->layer)
    put_in_layer(f, s->n_tris - 1);
}

// ---- layers ---------------------------------------------------------------------
int checked_layer(const Frame *f) {
  if (f->layer < -MOST_LAYER || f->layer > MOST_LAYER) {
    static char what[80];
    snprintf(what, sizeof what, "f->layer must be a whole number from -2 to 2, and it is %d", f->layer);
    fail(f, what);
  }
  return f->layer;
}

static void put_in_layer(const Frame *f, int tri) {
  Scene *s = f->scene;
  int layer = checked_layer(f);
  while (s->max_layers <= tri)
    s->layers = grow(s->layers, s->max_layers, &s->max_layers, 1 << 16, sizeof *s->layers);
  memset(s->layers + s->n_layers, 0, tri - s->n_layers);
  s->layers[tri] = layer;
  s->n_layers = tri + 1;
  if (layer > s->top_layer)
    s->top_layer = layer;
}

// ---- lines and powder -----------------------------------------------------------
void line(Frame *f, V a, V b, float width, V colour, Pen pen) {
  Scene *s = f->scene;
  if (!is_number(sum_of(a) + sum_of(b) + sum_of(colour) + width))
    lost(f, LOST_LINE, -1, 0);
  if (len(sub(b, a)) == 0)
    return;
  s->lines = grow(s->lines, s->n_lines, &s->max_lines, 20000, sizeof(Line));
  s->lines[s->n_lines++] = (Line){a, b, colour, width, pen_defaults(pen), checked_layer(f)};
}

void powder(Frame *f, V centre, float r, float density, int seed, float turn) {
  Scene *s = f->scene;
  if (s->building)
    fail(f, "powder() belongs in the scene function or in film.world: it is made anew every frame");
  if (!is_number(sum_of(centre) + r + density + turn)) {
    lost(f, LOST_POWDER, -1, 0);
    return;
  }
  if (r <= 0)
    return;
  // thins out as the camera flies into it
  density *= smooth(.9f, 2.6f, len(sub(centre, f->cam.o)) / r);
  if (density < .02f || !seen(f, centre, r * 1.3f))
    return;
  if (s->n_puffs == MAX_PUFFS) {
    static int told;
    if (!told++)
      fprintf(stderr, "film: more than %d puffs of powder in one frame, the rest are left out\n",
              MAX_PUFFS);
    return;
  }
  if (!s->puffs)
    s->puffs = buffer(sizeof(Puff) * MAX_PUFFS);
  s->puffs[s->n_puffs++] = (Puff){centre, r, density, turn, seed, 0, 0, checked_layer(f)};
  s->puff_layers |= 1 << (f->layer + MOST_LAYER);
}

// ---- groups ---------------------------------------------------------------------
int group_begin(Frame *f) { return f->scene->n_tris; }

void group_end(Frame *f, int begin, float x, float z) {
  Scene *s = f->scene;
  if (s->n_tris == begin)
    return;
  s->groups = grow(s->groups, s->n_groups, &s->max_groups, 20000, sizeof(Group));
  s->groups[s->n_groups++] = (Group){begin, s->n_tris, 0, x, z};
}

void hide_groups(Frame *f, int (*gone)(float x, float z)) {
  Scene *s = f->scene;
  for (int i = 0; i < s->n_groups; i++) {
    Group *g = &s->groups[i];
    if (g->hidden || !gone(g->x, g->z))
      continue;
    g->hidden = 1;
    for (int k = g->first; k < g->end; k++)
      s->tris[k].bits |= HIDDEN;
  }
}

void show_groups(Scene *s) {
  for (int i = 0; i < s->still_groups; i++) {
    Group *g = &s->groups[i];
    if (!g->hidden)
      continue;
    g->hidden = 0;
    for (int k = g->first; k < g->end; k++)
      s->tris[k].bits &= ~HIDDEN;
  }
}
