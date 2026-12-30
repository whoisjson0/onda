// glue.c: joins the engine's C and Onda (answers outside.onda, exposes internal.h).
// Compiled with -DONDA_ENGINE and the folders of engine-onda.c and onda-run.h; empty without
// ONDA_ENGINE so cli/bridge.c can read it (nothing here runs on the graphics chip).
#ifdef ONDA_ENGINE
#define BORDER_ static // a film may have a function of the same name
#include "engine-onda.c"
#include "shadows.h"

_Static_assert(PLAN_CAMS == 13 && ONDA_INKS == 64 && GRAIN_SIZE == 4096 &&
                   GROUND == 1 && GRAIN_Y == 1 && ONDA_SOUND_RATE == 48000,
               "the .onda files have these, too");

bool is_early(void) { return film.early; }

void refuse(int64_t f, Str what) {
  char s[200];
  snprintf(s, sizeof s, "%.*s", what.n, what.p);
  fail((const Frame *)f, s);
}

// ---- views.onda -----------------------------------------------------------------
static S_Eye eye_of(const Cam *c) {
  return (S_Eye){c->o, c->R, c->U, c->F, {c->f, c->cx, c->cy}};
}
static Cam cam_of(S_Eye e) {
  return (Cam){e.o, e.ahead, e.right, e.up, e.lens.zoom, e.lens.cx, e.lens.cy};
}
typedef Cam CamAt(Frame *f, float u);
S_Eye cam_at(int64_t f, int64_t make, float u) {
  Cam c = ((CamAt *)make)((Frame *)f, u);
  return eye_of(&c);
}
bool is_in_view(S_Eye e, V p, float r) {
  Cam c = cam_of(e);
  return in_view(&c, p, r);
}
void plan_views(Frame *f, const Plan *p, CamAt *make) {
  A_S_Eye_13 cams;
  for (int i = 0; i < PLAN_CAMS; i++)
    cams.v[i] = eye_of(&p->cam[i]);
  look_ahead((int64_t)f, (int64_t)make, cams);
}
void plan_way(Frame *f, CamAt *make, float seconds) { follow((int64_t)f, (int64_t)make, seconds); }
int seen_ever(const Frame *f, V p, float r) { return f->plan && is_ever_seen(p, r); }
float camera_near(const Frame *f, float x, float z) { return f->plan ? nearest(x, z) : 1e9f; }

// ---- looks.onda, grain.onda -----------------------------------------------------
void use_look(Frame *f, float l) {
  if (!is_number(l))
    fail(f, "use_look() was given something that is not a number");
  l = clamp(l, 0, film.n_looks - 1);
  int i = l;
  if (i > film.n_looks - 2)
    i = film.n_looks > 1 ? film.n_looks - 2 : 0;
  const Look *a = &film.looks[i];
  set_look(f, a, film.n_looks > 1 ? a + 1 : a, l - i);
}
uint8_t signed_byte(float x) { return (uint8_t)(int8_t)x; }
int8_t *grain_fine, *grain_mid, *grain_wide;
void show_grain(L_uint8_t fine, L_uint8_t mid, L_uint8_t broad) {
  grain_fine = (int8_t *)fine.p;
  grain_mid = (int8_t *)mid.p;
  grain_wide = (int8_t *)broad.p;
}
void make_grain(void) { make_tables(); }

// ---- shapes.onda, bodies.onda ---------------------------------------------------
void add_tri(int64_t f, V a, V b, V c, V na, V nb, V nc, V la, V lb, V lc, S_Piece p) {
  tri((Frame *)f, a, b, c, na, nb, nc, la, lb, lc, (Part){p.mat, p.grain, p.id, p.flags});
}
bool sticks_to_itself(int mat) { return (materials[mat & 255].flags & LOCAL) != 0; }
bool has_facets(int mat) { return (materials[mat & 255].flags & FACETS) != 0; }
bool is_round(int mat) { return (materials[mat & 255].flags & ROUND) != 0; }
bool follows_faces(int mat) { return (materials[mat & 255].flags & FACES) != 0; }
bool has_directions(int mat) {
  return mat > 0 && mat < film.n_materials && len(film.materials[mat].along) > 0;
}
void stick_last(int64_t f) {
  Scene *s = ((Frame *)f)->scene;
  s->tris[s->n_tris - 1].bits |= TURNED;
}
float less_turns(int seed) { return fmod(seed, 6.283185307179586); }
bool has_plan(int64_t f) { return ((const Frame *)f)->plan != 0; }
typedef void Put(Frame *f, float x, float z, float near, int a, int b);
void put_one(int64_t f, int64_t put, float x, float z, float near, int a, int b) {
  ((Put *)put)((Frame *)f, x, z, near, a, b);
}
L_V points_of(int64_t profile, int n) { return (L_V){(V *)profile, n, PART_}; }
__attribute__((noinline))
V place_on_ring(V middle, V x, V z, float cosine, float sine, float radius) {
  return add(middle, mul(add(mul(x, cosine), mul(z, sine)), radius));
}

// ---- ground.onda ----------------------------------------------------------------
V land_centre(void) { return v3(film.ground.x, 0, film.ground.z); }
float land_width(void) { return film.ground.size > 0 ? film.ground.size : 12288; }
float land_at(int64_t f, float x, float z) { return land((const Frame *)f, x, z); }
V normal_at(float x, float z, float e) { return ground_normal(x, z, e); }
int kind_at(int64_t f, V p, V n) { return ground_kind((const Frame *)f, p, n); }
bool is_hole(V a, V b, V c, V d, float cell) {
  return film.ground.hole && film.ground.hole(a, b, c, d, cell);
}
bool is_on_path(float x, float z) {
  return film.path.bed > 0 && fabsf(x - path_x(z)) < film.path.bed + .5f;
}
bool is_lifted(void) { return (materials[GROUND].flags & LIFTS) != 0; }
float stroke_unit(void) { return canvas.unit; }
float size_of_stroke(int64_t f, V p) { return stroke_size((const Frame *)f, p); }

static int max_marks;
void add_mark(V p, V n, float size, float alpha, float px, int seed, int kind) {
  marks = grow(marks, n_marks, &max_marks, 100000, sizeof(Mark));
  marks[n_marks++] = (Mark){p, n, size, alpha, px, seed, kind};
}
void build_ground(Frame *f) { add_ground((int64_t)f); }
void place_marks(Frame *f) {
  n_marks = 0;
  if (!film.ground.height)
    return;
  add_marks((int64_t)f);
}

// ---- sound.onda -----------------------------------------------------------------
void tell(Str what) { fprintf(stderr, "film: %.*s\n", what.n, what.p); }
int whole(float x) { return lrintf(x); }
void write_bytes(L_uint8_t what) { write_out(what.p, what.n); }
void fill_sound(L_float all, int from, int n, int64_t begins) {
  film.sound((float(*)[2])(all.p + from), n, (const int *)begins);
}
int sample_at(int frame, int rate) { return first_sample(frame, rate); }
void give_sound(const int *begins, int n) { write_sound((int64_t)begins, n); }

// ---- shapes.onda and bodies.onda, as the films call them -------------------------
static S_Piece piece(Part p) { return (S_Piece){p.mat, p.grain, p.id, p.flags}; }
void quad(Frame *f, V a, V b, V c, V d, V n, Part p) {
  add_quad((int64_t)f, a, b, c, d, n, piece(p));
}
void box(Frame *f, V centre, V X, V Y, V Z, Part p) {
  add_box((int64_t)f, centre, X, Y, Z, piece(p));
}
void lump(Frame *f, V centre, float r, float squash, float rough, int seed, float turn, V axis,
          int around, int down, Part p) {
  add_lump((int64_t)f, centre, r, squash, rough, seed, turn, axis, around, down, piece(p));
}
void tree(Frame *f, V foot, float height, int seed, int sides, Part p) {
  add_tree((int64_t)f, foot, height, seed, sides, piece(p));
}
void lathe(Frame *f, V foot, V X, V Y, V Z, const V *profile, int n, int around, Part p) {
  turn_body((int64_t)f, foot, X, Y, Z, (int64_t)profile, n, around, piece(p));
}
void scatter(Frame *f, float cell, float reach, int seed, Put *put) {
  scatter_over((int64_t)f, cell, reach, seed, (int64_t)put);
}

// ---- what raster.onda draws -----------------------------------------------------
static const Frame *frame;
static const Scene *scenes[2]; // by Scene of outside.onda

S_Counts counts(int of) {
  const Scene *s = scenes[of];
  return (S_Counts){s->n_tris, s->n_lines, s->still_tris, s->still_lines};
}
A_V_3 corners(int of, int tri) {
  const V *p = scenes[of]->tris[tri].p;
  return (A_V_3){{p[0], p[1], p[2]}};
}
S_Beam beam(int of, int line) {
  const Line *l = &scenes[of]->lines[line];
  return (S_Beam){l->a, l->b, l->width, l->pen.fade};
}
bool is_hidden(int tri) { return frame->scene->tris[tri].bits & HIDDEN; }
bool is_veil(int tri) {
  return materials[frame->scene->tris[tri].mat].flags & FADES && frame->pass > 1;
}
void veil_row(int number, int y, int from, int to, float near, float step) {
  draw_veil(frame, number, y, from, to, near, step);
}
float lift_of(int tri) { return lifted(layer_of(frame->scene, tri)); }
uint8_t material_of(int tri) { return frame->scene->tris[tri].mat; }
bool casts_shadow(int tri, bool is_still) {
  return casts_now(frame, &frame->scene->tris[tri], is_still);
}

A_float_3 margins_of(A_float_3 x, A_float_3 y, float area) {
  A_float_3 beyond;
  margins(x.v, y.v, area, beyond.v);
  return beyond;
}
float cast_there(A_float_3 x, A_float_3 y, A_float_3 d, float area, A_float_3 beyond, int col,
                 int row) {
  float depth = -1e9;
  casts_on(x.v, y.v, d.v, area, beyond.v, col, row, &depth);
  return depth;
}

void show_picture(L_float near, L_int seen, L_uint8_t mats) {
  canvas.near = near.p;
  canvas.tri = (uint32_t *)seen.p;
  canvas.mat = mats.p;
}
void show_shadows(S_ShadowMap m, bool is_big) {
  _Static_assert(sizeof(Caster) == sizeof *m.casters.p, "a Caster is three places in a row");
  set_shadow_map(is_big, (ShadowMap){.size = m.size,
                                     .depth = m.depth.p,
                                     .half = m.half,
                                     .sun = m.sun,
                                     .right = m.right,
                                     .up = m.up,
                                     .centre = m.centre,
                                     .casters = (Caster *)m.casters.p,
                                     .n_casters = m.casters.n});
}

static void give(const Frame *f, const Scene *more) {
  frame = f;
  scenes[E_Scene_drawn] = f->scene;
  scenes[E_Scene_casters] = more;
}
void rasterize(const Frame *f) {
  give(f, 0);
  canvas.scene = f->scene;
  find_seen(eye_of(&f->cam));
}
void draw_veils(const Frame *f) {
  if (!has_veils() || f->pass == 1)
    return;
  give(f, 0);
  find_veils(eye_of(&f->cam));
}
void shadow_still(const Frame *f, V centre, const Scene *more) {
  give(f, more);
  cast_still(f->sun, centre);
}
void shadow_moving(const Frame *f) {
  give(f, 0);
  cast_moving(f->sun, f->shadow_at, f->shadow_size, f->all_cast);
}
void drop_buffers(void) {
  give_room_back();
  free(canvas.colour);
  canvas.colour = 0;
  canvas.near = 0;
  canvas.tri = 0;
  canvas.mat = 0;
  canvas.scene = 0;
}
void make_buffers(void) {
  canvas.colour = buffer(sizeof *canvas.colour * canvas.w * canvas.h);
  make_room(canvas.w, canvas.h);
}
#endif
