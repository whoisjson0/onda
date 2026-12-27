// marker.c: the marker look. Every surface, the sky and the marks on the ground are drawn as
// strokes that belong to the thing they lie on, not to the screen.
#include "internal.h"

// ---- the film's own functions ---------------------------------------------------
V film_paint(const Frame *f, Spot *s) { return materials[s->mat].paint(f, s); }
V film_light(const Frame *f, const Spot *s, V c) { return film.light ? film.light(f, s, c) : c; }
void film_flow(const Frame *f, const Spot *s, Course *w) { materials[s->mat].flow(f, s, w); }

// ---- surfaces -------------------------------------------------------------------
static void on_triangle(const Tri *t, V p, V *normal, V *local) {
  Plane plane = plane_of(t);
  on_plane(t, &plane, p, normal, local);
}

// In an early film an OWNLIGHT surface has shadows too, tested with the slope of the pixel before.
static float last_slope;

int surface_shadowed_early(const Frame *f, V middle, V n, int flags, float slope, int ground,
                           float nib) {
  if (!(flags & OWNLIGHT) && !f->inside)
    last_slope = slope;
  return shadowed_early(f, mad(middle, n, .35f + (ground ? nib * .30f : 0)),
                        ground ? .9f + nib * .9f : .55f, last_slope);
}

// The same for one pixel by itself: the chip knows nothing of the pixel before.
V surface(const Frame *f, uint32_t number, V p, float depth) {
  const Tri *t = &f->scene->tris[number - 1];
  Kept kept = {0};
  int mesh = (int)number <= f->scene->mesh_tris;
  V n, local;
  on_triangle(t, p, &n, &local);
  float size = asks_size(t, mesh) ? stroke_size(f, p) : 0;
  return surface_on(f, t, mesh, p, depth, n, local, size, &kept);
}

// ---- every pixel ----------------------------------------------------------------
static float outline(const Frame *f, int x, int y) { // how dark the edge of a shape makes it here
  const int W = canvas.w, H = canvas.h, r = (int)(2.4f * canvas.unit);
  size_t i = (size_t)y * W + x;
  int mat = canvas.mat[i];
  const Material *m = &materials[mat];
  if (m->flags & NOEDGE)
    return 1;
  float behind = canvas.near[i] * (mat == GROUND ? .80f : .94f);
  int left = x - r < 0 ? 0 : x - r, right = x + r >= W ? W - 1 : x + r,
      above = y - r < 0 ? 0 : y - r, below = y + r >= H ? H - 1 : y + r;
  size_t around[4] = {(size_t)y * W + left, (size_t)y * W + right, (size_t)above * W + x,
                      (size_t)below * W + x};
  int edge = 0, others = 0;
  for (int k = 0; k < 4; k++) {
    edge |= (canvas.mat[around[k]] != mat) | (canvas.near[around[k]] < behind);
    others |= canvas.tri[around[k]] != canvas.tri[i];
  }
  if (edge)
    return m->outline;
  if (mat == GROUND || m->flags & NOCREASE)
    return 1;
  V n = flat_normal(f, canvas.tri[i]);
  if (!others)
    return dot(n, n) < .7f ? .90f : 1;
  for (int k = 0; k < 4; k++)
    if (dot(n, flat_normal(f, canvas.tri[around[k]])) < .7f)
      return .90f;
  return 1;
}

static int within(int v, int size) { return v < 0 ? 0 : v >= size ? size - 1 : v; }

static void draw_model(const Frame *f) {
  for (int y = 0; y < canvas.h; y++)
    for (int x = 0; x < canvas.w; x++)
      canvas.colour[(size_t)y * canvas.w + x] = model_pixel(f, x, y);
}

void draw_surfaces(const Frame *f) {
  static int *aside; // of one row
  const int W = canvas.w, H = canvas.h;
  const Cam cam = f->cam;
  if (f->pass == 1) {
    draw_model(f);
    return;
  }
  if (!aside)
    aside = buffer(sizeof *aside * W * 2);
  int *X = aside, *Y = aside + W; // where each pixel of the row takes its colour from
  const V to_middle = mul(sub(cam.R, cam.U), .5f / cam.f);
  last_slope = .5f;
  uint32_t number = 0; // the triangle these belong to
  Plane plane = {0};
  int mesh = 0, sized = 0;
  float own = 1; // takes the layer out of 1 / distance
  Kept kept = {0};
  Nearest nearest = {.count = 0};
  for (int y = 0; y < H; y++) {
    V *out = &canvas.colour[(size_t)y * W];
    for (int x = 0; x < W; x++)
      look_aside(f, x, y, &X[x], &Y[x]);
    for (int x = 0; x < W; x++) {
      size_t i = (size_t)Y[x] * W + X[x];
      if (x && X[x] == X[x - 1] && Y[x] == Y[x - 1] && canvas.tri[i]) {
        out[x] = out[x - 1];
        continue;
      }
      V ray = ray_to(&cam, X[x], Y[x]);
      if (!canvas.tri[i]) {
        out[x] = sky(f, x, y, norm(ray));
        continue;
      }
      if (!film.early) // the depth was taken in the middle of the pixel
        ray = add(ray, to_middle);
      const Tri *t = &f->scene->tris[canvas.tri[i] - 1];
      if (number != canvas.tri[i]) {
        number = canvas.tri[i];
        plane = plane_of(t);
        mesh = (int)number <= f->scene->mesh_tris;
        sized = asks_size(t, mesh);
        own = lifted(-layer_of(f->scene, number - 1));
      }
      float depth = 1 / (canvas.near[i] * own);
      V p = mad(cam.o, ray, depth), n, local;
      on_plane(t, &plane, p, &n, &local);
      float size = sized ? stroke_size_kept(f, p, &nearest) : 0;
      V c = surface_on(f, t, mesh, p, depth, n, local, size, &kept);
      out[x] = mul(c, outline(f, X[x], Y[x]));
    }
  }
}

// Each pixel is there or not, so near veils and far ones need no order: the nearest stroke wins.
void draw_veil(const Frame *f, uint32_t number, int y, int from, int to, float near, float step) {
  const Tri *t = &f->scene->tris[number - 1];
  const Cam *cam = &f->cam;
  const Plane plane = plane_of(t);
  const float own = lifted(-layer_of(f->scene, number - 1));
  V row = add(cam->F, mul(cam->U, -(y + .5f - cam->cy) / cam->f));
  for (int x = from; x < to; x++, near += step) {
    size_t i = (size_t)y * canvas.w + x;
    if (!(near > canvas.near[i]))
      continue;
    V p = mad(cam->o, add(row, mul(cam->R, (x + .5f - cam->cx) / cam->f)), 1 / (near * own)), n, local;
    on_plane(t, &plane, p, &n, &local);
    float cover;
    V c = veil_on(f, t, p, n, local, &cover);
    if (cover == 0)
      continue;
    canvas.colour[i] = c;
    canvas.near[i] = near;
    canvas.tri[i] = number;
    canvas.mat[i] = t->mat;
  }
}

// ---- marks on the ground --------------------------------------------------------
static void brush_on_ground(const Brush *b) {
  const int W = canvas.w, H = canvas.h;
  const float unit = canvas.unit;
  float l = b->length * .5f, w = b->width * .5f;
  float ex = fabsf(b->dx) * l + fabsf(b->dy) * w * 1.3f + 2,
        ey = fabsf(b->dy) * l + fabsf(b->dx) * w * 1.3f + 2;
  int x0 = b->x - ex, x1 = b->x + ex, y0 = b->y - ey, y1 = b->y + ey;
  if (x0 < 0)
    x0 = 0;
  if (y0 < 0)
    y0 = 0;
  if (x1 >= W)
    x1 = W - 1;
  if (y1 >= H)
    y1 = H - 1;
  float bow = (rnd(b->seed, 1, 111) - .5f) * .14f / l;
  int jx = (int)((rnd(b->seed, 3, 111) - .5f) * 6 * unit),
      jy = (int)((rnd(b->seed, 4, 111) - .5f) * 6 * unit);
  for (int y = y0; y <= y1; y++)
    for (int x = x0; x <= x1; x++) {
      float px = x - b->x, py = y - b->y;
      float u = px * b->dx + py * b->dy, v = -px * b->dy + py * b->dx;
      v -= bow * (u * u - l * l * .4f);
      float side = fabsf(v) / w;
      float cover = fminf(w - fabsf(v), l - fabsf(u) - w * .7f * side * side) + .5f;
      if (cover <= 0)
        continue;
      if (cover > 1)
        cover = 1;
      // only over ground at about its own distance, and never over a shape in front
      size_t under = (size_t)within(y + jy, H) * W + within(x + jx, W), i = (size_t)y * W + x;
      float depth = canvas.near[under] / b->near;
      if (canvas.mat[under] != GROUND || depth < .6f || depth > 1.7f)
        continue;
      if (canvas.mat[i] != GROUND && canvas.mat[i] != SKY)
        continue;
      float ink = 1 + .07f * (rnd((int)((v + w) / (b->width * .14f)), b->seed, 112) - .5f) +
                  (w - fabsf(v) < 1.4f * unit ? (v < 0 ? .05f : -.06f) : 0);
      canvas.colour[i] = mix(canvas.colour[i], mul(b->colour, ink), cover * b->alpha);
    }
}

void draw_marks(const Frame *f) {
  Brush b;
  for (int i = 0; i < n_marks; i++)
    if (brush_of(f, &marks[i], &b))
      brush_on_ground(&b);
}
