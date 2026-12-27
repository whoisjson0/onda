// internal.h: what the engine's own files share. Films include only onda.h.
#pragma once
#include "onda.h"
#include <stdbool.h>
#include <stddef.h>

// ---- the picture being drawn ----------------------------------------------------
typedef struct {
  int w, h;
  float unit;    // one stroke unit in pixels: 1/1080 of the picture height
  float *near;   // 1 / distance ahead of the camera, times lifted(its layer); 0 where there is nothing
  uint32_t *tri; // number of the triangle seen + 1, 0 where there is none
  uint8_t *mat;  // its material
  V *colour;     // 0 while the graphics chip draws: then there are none of these four
  const Scene *scene; // whose triangles tri names
} Canvas;
extern Canvas canvas;

// ---- the world in one frame -----------------------------------------------------
typedef struct {
  V p[3], n[3], local[3];
  uint8_t mat, bits; // bits: grain, Part flags, HIDDEN
  uint16_t id;
} Tri;
enum { GRAIN_BITS = 3, PART_FLAGS = NEARSIZE | RIDES | CASTS, HIDDEN = 128 };
enum { TURNED = LOCAL }; // in bits: a LOCAL thing that lies otherwise in the world than in itself

typedef struct {
  V a, b, colour;
  float width;
  Pen pen;
  int layer;
} Line;
static inline Pen pen_defaults(Pen p) {
  if (p.min <= 0)
    p.min = 1;
  p.fade = clamp(p.fade, 0, 1);
  return p;
}

typedef struct {
  V centre;
  float r, density, turn;
  int seed;
  float x, y; // where it is in the picture
  int layer;
} Puff;

typedef struct { // triangles first..end-1, hidden or shown together
  int first, end, hidden;
  float x, z;
} Group;

struct Scene {
  Tri *tris;
  int n_tris, max_tris;
  Line *lines;
  int n_lines, max_lines;
  Puff *puffs;
  int n_puffs;
  Group *groups;
  int n_groups, max_groups;
  // the first so many are the ground mesh, which keeps its stroke size in local.x
  int mesh_tris;
  // the first so many stay for the whole shot
  int still_tris, still_lines, still_groups;
  // Frame.layer of each triangle, and of how many: all from there on lie in layer 0
  int8_t *layers;
  int n_layers, max_layers, still_layers;
  int top_layer, still_top; // the highest that has triangles
  int puff_layers;          // bit layer + MOST_LAYER: is there powder in it?

  int building;  // while scenery is made
  int see_all;   // nothing counts as out of sight
  int boil;      // which of the four paper and edge patterns this frame uses
  int twelfth;   // twelfths of a second since the film began
  V looks_at;    // what camera() was last pointed at
  float shutter; // seconds of travel blur, 0 for none
  V heading;     // the way the camera travels
  // strokes near a rushing camera run along the path if it does, otherwise along way
  int follows_path;
  V way;
};
// A film in Onda moves what stands in a place: it has a Tri of its own, and how a Scene begins.
_Static_assert(offsetof(Scene, tris) == 0 && offsetof(Scene, n_tris) == sizeof(Tri *) &&
                   offsetof(Tri, p) == 0 && offsetof(Tri, n) == 36 && offsetof(Tri, local) == 72 &&
                   offsetof(Tri, mat) == 108 && offsetof(Tri, bits) == 109 && sizeof(Tri) == 112,
               "change Tri_ and Tris_ in language/own/onda-film.h, too, with their numbers");

void *buffer(size_t size); // like malloc, but never 0
void *grow(void *list, int count, int *max, int first_max, size_t size);
_Noreturn void fail(const Frame *f, const char *what); // names the shot, exit status 1
// Not infinite, not NaN. With -ffast-math the compiler takes that for granted and drops isfinite()
// and any test of the bits, unless the number has been through memory it may not reason about.
static inline int is_number(float x) {
  volatile union {
    float f;
    uint32_t bits;
  } a;
  a.f = x;
  return (a.bits >> 23 & 255) != 255;
}
static inline int is_place(V p) { return is_number(p.x) && is_number(p.y) && is_number(p.z); }

void show_groups(Scene *s); // undoes hide_groups()

// ---- names ----------------------------------------------------------------------
// The linker knows what is OWN(name) as onda_name, so that a film may have a name like it.
#define TEXT_OF(x) #x
#define LINKED_AS(before, name) __asm__(TEXT_OF(before) "onda_" #name)
#define OWN(name) LINKED_AS(__USER_LABEL_PREFIX__, name)

enum { PASSING = 75 }; // exit status: nothing is wrong with the film, the same again may well work
_Noreturn void fail_with(int status, const Frame *f, const char *what) OWN(fail_with);

// ---- lost.c: what is no number
enum { LOST_CORNER, LOST_WAY, LOST_LINE, LOST_POWDER, LOST_POINTS };
void lost(const Frame *f, int kind, int mat, int id) OWN(lost); // mat -1: it has none
void lost_from_here(void) OWN(lost_from_here);
const char *line_at_work(void) OWN(line_at_work); // report.c: of the film, or 0
static inline float sum_of(V v) { return v.x + v.y + v.z; } // no number if one of them is none

// ---- layers ---------------------------------------------------------------------
// What decides which of two things is seen is 1 / distance times lifted(layer). It is a power of two,
// so no digit is lost, and of two layers the higher one wins as long as one thing is not a million
// times farther away than the other. More bits would not leave the chip's depth all its digits.
enum { MOST_LAYER = 2, LAYER_BITS = 20 };
static inline float lifted(int layer) { // the layers of a frame, or how far apart two of them are
  union {
    uint32_t bits;
    float f;
  } a = {.bits = (uint32_t)(127 + LAYER_BITS * layer) << 23};
  return a.f;
}
static inline int layer_of(const Scene *s, int tri) {
  return tri < s->n_layers ? s->layers[tri] : 0;
}
int checked_layer(const Frame *f) OWN(checked_layer); // Frame.layer, or it stops the film
// Metres ahead of what is seen in pixel i, where there is something.
float metres_ahead(size_t i) OWN(metres_ahead);

// ---- materials with their defaults filled in ------------------------------------
enum { POWDER = 255, FACES = 1 << 20 }; // FACES: strokes follow each flat face's grain
extern Material materials[256];
extern Haze haze_range;
int has_veils(void) OWN(has_veils); // has a material FADES?

// ---- main.c ---------------------------------------------------------------------
void write_out(const void *data, size_t size); // to the program's standard output, at once

// ---- sound.onda, by way of glue.c -----------------------------------------------
int sample_at(int frame, int rate); // the sample that sounds when a frame of the film begins
void give_sound(const int *begins, int n); // a wav to standard output; n: samples in the film

// ---- grain.onda, by way of glue.c --------------------------------------------------------------
enum { GRAIN_SIZE = 4096 };
extern int8_t *grain_fine OWN(grain_fine), *grain_mid OWN(grain_mid), *grain_wide OWN(grain_wide);
void make_grain(void);
static inline float grain(const int8_t *g, int x, int y) { // about -3..3, repeats
  return g[(y & (GRAIN_SIZE - 1)) * GRAIN_SIZE + (x & (GRAIN_SIZE - 1))] * (1.f / 32);
}
static inline float wide_grain(int x, int y) { return grain(grain_wide, x, y); }
static inline float mid_grain(int x, int y) { return grain(grain_mid, x, y); }
static inline float fine_grain(int x, int y) { return grain(grain_fine, x, y); }

// ---- camera.c -------------------------------------------------------------------
enum { PLAN_CAMS = COUNT(((Plan *)0)->cam) };
#define NEAR_PLANE .25f
static inline float path_x(float z) { return film.path.x ? film.path.x(z) : 0; }
typedef struct { // the cameras of the plan that may be the closest to a point in this ball
  V middle;
  float reach;
  int count, cam[PLAN_CAMS]; // count 0: not found yet
} Nearest;
static inline float path_y(float z) { return film.path.y ? film.path.y(z) : 0; }
static inline bool is_planned(const Frame *f) { return f->plan != 0; }

// ---- both/*.onda, by way of both.c, for both engines ------------------------------
// Each of them is OWN.
float between_keys(float t, int how, V last, V a, V b, V next, bool is_first, bool is_last)
    OWN(between_keys);
typedef struct { // what finding a place on a triangle needs of the two sides from its first corner
  V a, b;        // dot(way, a) is how much of the first side is in a way on the triangle; b: second
  float aa, ab, bb, d; // only in an early film, whose a and b are the sides themselves
} Plane;
typedef struct { // how strokes run over one spot
  V along, across;
  float s, t, nib, length;
} Run;
Cam camera_at(const Frame *f, V from, V at, float half, float roll, float shake) OWN(camera_at);
bool in_view(const Cam *c, V p, float r) OWN(in_view);
// the same as stroke_size()
float stroke_size_kept(const Frame *f, V p, Nearest *n) OWN(stroke_size_kept);
Plane plane_between(V a, V b) OWN(plane_between);
V in_world(const Tri *t, V step) OWN(in_world);
V local_normal(const Tri *t, V n) OWN(local_normal);
Run run_of(const Material *m, const Tri *t, int flags, V p, V local, V n) OWN(run_of);
bool along_path(const Frame *f, V p, bool rushing, Run *r) OWN(along_path); // does it?
void lie_down(Run *r, V n) OWN(lie_down);
bool on_bed(V p, Run *r) OWN(on_bed); // is it on it?
typedef struct { // one pixel's place in the stroke it belongs to
  float across;  // way to the middle line of the stroke
  float along;   // this stroke's own shift
  float ink;     // brightness: overlaps, streaks of the nib
  int gap;       // the paper shows here
} Stroke;
typedef struct { // what one pixel leaves for the next: it changes nothing but the time
  int step;      // of the last width, and the power of two that belongs to it
  float nib;
} Kept;
typedef struct { // LIFTS: the stroke a spot lies in
  int row, n;    // which one
  float t, mid;  // where on the course its middle is
  float r;       // its own random number, 0..1
  float f, e;    // where in it the spot is: across and along, 0..1
  float bend;    // how much its ends are rounded here, in metres
} Whole;
enum { SKY_ROWS = 36, SKY_STROKES = 9 };
#define SKY_NIB .030f // radians
Stroke stroke_at(float s, float t, float nib, float length, int seed) OWN(stroke_at);
Stroke sky_stroke_at(float s, float t) OWN(sky_stroke_at);
float width_of(float wide, Kept *k) OWN(width_of);
Whole whole_stroke(const Course *w, int seed) OWN(whole_stroke);
float colour_from(const Whole *k, const Course *w, int seed) OWN(colour_from);
float ink_of(const Whole *k, int seed) OWN(ink_of);
bool shows_paper(const Whole *k, int seed) OWN(shows_paper);
int tone_of(const Frame *f, float nl, bool shadow, float y, float jn) OWN(tone_of);
float sunline_strays(const Frame *f, V p) OWN(sunline_strays);
float gone_round(float az, float by) OWN(gone_round);
V sky_colour(const Frame *f, V d, float shift, int *cloud) OWN(sky_colour);
V sky(const Frame *f, int x, int y, V d) OWN(sky);
typedef struct { // one stroke lying on the ground
  V p, n;
  float size, alpha, px;
  int seed, kind;
} Mark;
Plane plane_of(const Tri *t) OWN(plane_of);
void on_plane(const Tri *t, const Plane *s, V p, V *normal, V *local) OWN(on_plane);
int flags_of(const Tri *t) OWN(flags_of);
bool asks_size(const Tri *t, bool mesh) OWN(asks_size);
bool surface_shadowed(const Frame *f, V middle, V p, V n, int flags, bool mesh)
    OWN(surface_shadowed);
float haze_share(const Frame *f, const Material *m, float away) OWN(haze_share);
float haze_distance(const Frame *f, V p, V middle, int flags, float dist) OWN(haze_distance);
V surface_on(const Frame *f, const Tri *t, bool mesh, V p, float depth, V n, V local, float size,
             Kept *kept) OWN(surface_on);
V lifting(const Frame *f, const Tri *t, const Material *m, int flags, bool mesh, V p, V local, V n,
          float *cover) OWN(lifting);
V veil_on(const Frame *f, const Tri *t, V p, V n, V local, float *cover) OWN(veil_on);
float mark_lifts(const Frame *f, const Mark *m, float *dist) OWN(mark_lifts);
V paint(const Frame *f, Spot *s, float away) OWN(paint);
int ground_kind(const Frame *f, V p, V n) OWN(ground_kind);
typedef struct {      // a single brush stroke on the picture
  float x, y, dx, dy; // middle and direction
  float length, width, alpha, near;
  V colour;
  int seed;
} Brush;
V mark_colour(const Frame *f, const Mark *m, float dist, int plain) OWN(mark_colour);
bool brush_of(const Frame *f, const Mark *mark, Brush *b) OWN(brush_of); // is it to be seen?
void look_aside(const Frame *f, int x, int y, int *px, int *py) OWN(look_aside);
V ray_to(const Cam *cam, int x, int y) OWN(ray_to);
V model_pixel(const Frame *f, int x, int y) OWN(model_pixel);
// and what they ask of marker.c, of land.c, and through these two of the film. chip.metal has its
// own of those that look at the picture or at the ground's kinds; the bridge writes the film_ ones
typedef struct {
  int number, mat; // number of the triangle seen + 1, 0 where there is none; its material
} Seen;
static inline int cut(float x) { return (int)x; }
static inline Seen seen_at(int x, int y) {
  size_t i = (size_t)y * canvas.w + x;
  return (Seen){canvas.tri[i], canvas.mat[i]};
}
static inline float near_at(int x, int y) { return canvas.near[(size_t)y * canvas.w + x]; }
static inline V flat_normal(const Frame *f, int number) { return f->scene->tris[number - 1].n[0]; }
static inline bool has_paint(const Material *m) { return m->paint != 0; }
static inline bool has_flow(const Material *m) { return m->flow != 0; }
V film_paint(const Frame *f, Spot *s) OWN(film_paint);
V film_light(const Frame *f, const Spot *s, V c) OWN(film_light);
void film_flow(const Frame *f, const Spot *s, Course *w) OWN(film_flow);
bool has_kinds(void) OWN(has_kinds);
int film_kind(V p, V n) OWN(film_kind);
bool has_lie(int kind) OWN(has_lie);
Lie lie_of(int kind) OWN(lie_of);
int wrong_kind(const Frame *f, int mistake) OWN(wrong_kind);
int surface_shadowed_early(const Frame *f, V middle, V n, int flags, float slope, int ground,
                           float nib) OWN(surface_shadowed_early);

// ---- views.onda, by way of glue.c; also seen_ever() and camera_near() ------------
void plan_views(Frame *f, const Plan *p, Cam (*cam_at)(Frame *f, float u)); // for seen_ever()
// The whole way of the camera, for a take: 13 cameras are too few for minutes. Without it
// camera_near() makes do with the plan.
void plan_way(Frame *f, Cam (*cam_at)(Frame *f, float u), float seconds); // 0 seconds: none

// ---- land.c; build_ground() and place_marks(): ground.onda, by way of glue.c ----
float land(const Frame *f, float x, float z); // the film's ground.height, checked
enum { NO_INK, NO_LIE };
extern const char *const kind_mistakes[2]; // what is said when a kind is wrong
void build_ground(Frame *f);
void place_marks(Frame *f);
extern Mark *marks;
extern int n_marks;

// ---- raster.onda, by way of glue.c ----------------------------------------------
enum { BIG_SHADOWS = 4096, SMALL_SHADOWS = 2048 }; // points along one side
typedef struct { // a triangle that throws a shadow, noted for the graphics chip
  V p[3];
} Caster;
typedef struct {
  int size;
  float *depth; // toward the sun; larger is nearer to it. 0 while the graphics chip draws
  float half;   // metres from the middle to the edge
  V sun, right, up, centre;
  Caster *casters; // for the chip: all it cannot find among the still and the new triangles
  int n_casters;
  int times_aimed; // tells the chip that the map must be drawn anew
} ShadowMap;
void make_buffers(void);
void drop_buffers(void) OWN(drop_buffers); // what make_buffers() took
void rasterize(const Frame *f);
void shadow_still(const Frame *f, V centre, const Scene *more); // the big map: still things, more
void shadow_moving(const Frame *f);

// ---- shadowed.c -----------------------------------------------------------------
void set_shadow_map(int big, ShadowMap m) OWN(set_shadow_map); // it was aimed and drawn just now
const ShadowMap *big_shadow_map(void); // 0 until shadow_still() has made it
const ShadowMap *small_shadow_map(void);
void shadows_new_shot(void);
int still_shadows_fit(const Frame *f); // were they made for this light?
int covered(const ShadowMap *m, V p, float bias, float step) OWN(covered);
// what both/shadowed.onda makes of them
extern ShadowMap still OWN(still), moving OWN(moving); // the big one, the small one
extern int still_ready OWN(still_ready);
void project(const ShadowMap *m, V p, float *x, float *y, float *d) OWN(project);
int shadowed(const Frame *f, V p, V n, int ground) OWN(shadowed);
int shadowed_early(const Frame *f, V p, float bias, float slope) OWN(shadowed_early);

// ---- marker.c -------------------------------------------------------------------
void draw_surfaces(const Frame *f);
// One point of triangle number - 1. Only the chip asks for points one by one.
V surface(const Frame *f, uint32_t number, V p, float depth);
void draw_marks(const Frame *f);
void draw_veils(const Frame *f) OWN(draw_veils); // glue.c: what FADES, over all that is there
// from..to of a row lie in triangle number - 1. near: as in canvas.near, at from; step: how it changes
void draw_veil(const Frame *f, uint32_t number, int y, int from, int to, float near, float step)
    OWN(draw_veil);

// ---- after.c --------------------------------------------------------------------
typedef struct { // a line or a disc on the picture, in pixels
  int layer;
  float x, y;               // where the line starts; the middle of the disc
  float dx, dy, l2, l, inv; // to its end, that length squared, itself, 1 / itself
  float near0, near1;       // 1 / distance at both ends
  float w0, w1, least;      // width at both ends, thinnest it may get; w0: radius of the disc
  float margin;             // how far from its middle line it can reach
  float solid, zoom;        // how much it covers; pixels of a metre at a metre
  int taper, disc;
  float lamp_x, lamp_y, lamp_near; // for the chip: only if nothing hides this point; near 0: none
  V colour;
} PenMark;
typedef struct {
  PenMark *list;
  int n, max;
} PenMarks;
extern PenMarks pen_marks; // what the draw_ functions noted while the graphics chip draws

typedef struct { // one puff in the half-size picture that powder is gathered in
  float x, y, r;
  float cos, sin; // how it is turned
  int gx, gy;
  float z, metres; // distance and true radius
  float density;
  int number; // its place in Scene.puffs
} Ball;
typedef struct { // the surface of a ball at one point
  float u, v, h, h2, z;
  float g, m; // the grain that makes its edge rough, and where that was read
  int gx, gy, fx, fy;
} Bulge;
typedef struct { // one point of the half-size picture
  float weight;
  V normal;
  float thickness, z, best;
  int puff; // the one that weighs most here
} Cloud;
typedef struct { // of powder, from light to dark
  V v[4];
} Tones;
typedef struct { // in pixels
  float x, y;
} Move;
// in both/after.onda and both/powder.onda
float line_cover(const PenMark *m, int x, int y, float unit, float *near, float *through, V *c)
    OWN(line_cover);
bool line_hidden(float near, float there, float through) OWN(line_hidden);
float disc_cover(int px, int py, float x, float y, float r) OWN(disc_cover);
bool disc_hidden(float near, float there) OWN(disc_hidden);
bool rides(const Tri *t) OWN(rides);
float speed_of(const Move *m) OWN(speed_of);
Move move_at(const Cam *cam, V velocity, float shutter, int x, int y, float z, float *speed)
    OWN(move_at);
bool as_fast_as(const Move *m, float speed) OWN(as_fast_as);
V flash_at(const Frame *f, V c) OWN(flash_at);
V focus_at(const Frame *f, V c, int x, int y) OWN(focus_at);
V flare_at(const Frame *f, V c, int mat, int x, int y, float cx, float cy) OWN(flare_at);
float paper_at(const Frame *f, int x, int y) OWN(paper_at);
float ball_reach(const Ball *b) OWN(ball_reach);
bool bulge_at(const Ball *b, int x, int y, Bulge *a) OWN(bulge_at);
bool makes_front(const Ball *b) OWN(makes_front);
void gather(const Ball *b, const Bulge *a, float front, Cloud *c) OWN(gather);
Tones powder_tones(const Frame *f) OWN(powder_tones);
float among_points(int x, int points, int *first) OWN(among_points);
float cloud_over(const Frame *f, const Tones *tones, const Cloud *a, const Cloud *b, const Cloud *c,
                 const Cloud *d, float fx, float fy, int x, int y, float near, V *out)
    OWN(cloud_over);
static inline void puff_of(const Frame *f, int number, Puff *p) { *p = f->scene->puffs[number]; }

// 0 if it is not to be seen. Tells the puff where in the picture it is.
int ball_of(const Frame *f, int number, Ball *b);
int flare_place(const Frame *f, float *x, float *y); // 0: there is none in the picture
int blur_tile(void); // the travel blur looks for the fastest move in squares of so many pixels
void blur_travel(const Frame *f);
void draw_powder(const Frame *f);
void draw_lines(Frame *f);
// Powder, lines and what film.over draws, layer by layer: between these two the draw_ functions only
// note what they are asked for. A film that looks at the picture meanwhile gets it drawn before.
void hold_over(Frame *f) OWN(hold_over);
void draw_held(void) OWN(draw_held);
void end_over(void) OWN(end_over); // draws what is left
void draw_flare(const Frame *f);
void draw_flash(const Frame *f);
void draw_focus(const Frame *f);
void draw_paper(const Frame *f, uint8_t *out); // adds the grain and writes rgb24

// ---- live.c ---------------------------------------------------------------------
void live_open(int fd, int places); // the memory for the pictures; both sides see it
void live_shot(int first, int end, int hold, const char *name);
void live_ready(void); // that was the last shot
// The next picture that is asked for; 0: there will be none. settle() must give what is drawn.
// anew: what cannot stay since the last one, for the camera or a number of the film was changed.
enum { PICTURE_ANEW = 1, SHOT_ANEW };
// changed: is called if some have changed for which the shot is set up anew.
int live_order(int *frame, int *pass, int *anew, void (*settle)(void), void (*changed)(void));
// It was no picture that was asked for, but what is at these places (x, y of each); 0: it was one
int live_places(const int **at) OWN(live_places);
void live_say(const char *lines, size_t size) OWN(live_say);
void live_answered(void) OWN(live_answered);
// 1: it is in the user's hand, and now it is that one
int live_camera(V *from, V *at, float *degrees) OWN(live_camera);
void live_look(const Frame *f) OWN(live_look); // how far the hand can move it: what is ahead?
void live_give(const void *picture, size_t size); // in the order they were asked for
