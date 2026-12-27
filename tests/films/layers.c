// layers.c: one veil and one ball in each shot, for `film ... -faults`. The name of a shot says what is
// right: "through", "still", or "clean".
#include "onda.h"

enum { INK };
enum { BALL = GROUND + 1, SHEET, ALLOWED, FLOWING, SOLID };
static const Look looks[] = {{.ink = {[INK] = {{.9f, .3f, .2f}, {.6f, .2f, .2f}, {.3f, .1f, .4f}}},
                              .band = {{1, 1, 1}, {1, 1, 1}, {1, 1, 1}, {1, 1, 1}, {1, 1, 1}, {1, 1, 1}, {1, 1, 1}},
                              .sun = {1, 1, 1},
                              .haze = {1, 1, 1},
                              .under = {1, 1, 1}}};
static V half_there(const Frame *f, Spot *s) {
  s->fade = .5f;
  return f->ink[INK][0];
}
static void falls(const Frame *f, const Spot *s, Course *w) { w->s = s->p.y + 6 * f->t, w->t = s->p.x; }
static const Material materials[] = {
    [GROUND] = {"ground", INK, .gap = -1},
    [BALL] = {"ball", INK, ROUND, .gap = -1},
    [SHEET] = {"sheet", INK, FADES, .gap = -1, .paint = half_there},
    [ALLOWED] = {"allowed", INK, FADES | THROUGH, .gap = -1, .paint = half_there, .flow = falls},
    [FLOWING] = {"flowing", INK, FADES, .gap = -1, .paint = half_there, .flow = falls},
    [SOLID] = {"solid", INK, .gap = -1},
};
static float height(float x, float z) { return 0; }

static void sheet(Frame *f, float z, float low, int material) { // upright, across the picture
  quad(f, v3(-5, low, z), v3(5, low, z), v3(5, low + 7, z), v3(-5, low + 7, z), v3(0, 0, -1),
       (Part){material, .id = 1});
}
static void look(Frame *f) {
  f->sun = norm(v3(-.5f, .9f, -.35f));
  camera(f, v3(0, 5, -20), v3(0, 5, 0), 40, 0, 0);
}
static void ball(Frame *f) { lump(f, v3(0, 5, 0), 2.5f, 1, 0, 1, 0, v3(0, 1, 0), 24, 16, (Part){BALL, .id = 2}); }
static void cuts(Frame *f) { look(f), ball(f), sheet(f, -1.5f, 2, FLOWING); }
static void ends_before(Frame *f) { look(f), ball(f), sheet(f, -4, 2, FLOWING); }
static void on_the_ground(Frame *f) { look(f), sheet(f, 0, -1, FLOWING); }
static void meant(Frame *f) { look(f), ball(f), sheet(f, -1.5f, 2, ALLOWED); }
static void stays(Frame *f) { look(f), sheet(f, 0, 2, SHEET); }
static void moves(Frame *f) { look(f), sheet(f, 2 * f->t, 2, SHEET); }
static void solid(Frame *f) { look(f), ball(f), sheet(f, -1.5f, 2, SOLID); }
static const Shot shots[] = {{2, cuts, "through"},      {2, ends_before, "clean"}, {2, on_the_ground, "clean"},
                             {2, meant, "clean"},       {2, stays, "still"},       {2, moves, "clean"},
                             {2, solid, "clean"}};
#ifndef EARLY
#define EARLY 0
#endif
const Film film = {.shots = shots, .n_shots = COUNT(shots), .looks = looks, .n_looks = 1, .early = EARLY,
                   .materials = materials, .n_materials = COUNT(materials), .ground = {.height = height}};
