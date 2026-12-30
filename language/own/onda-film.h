// onda-film.h: what the C of a film stands on beside onda-run.h: today's engine (onda.h) behind the words of
// film.onda.
//
// film.c says before it: RATE_, frames a second; looks_[], its looks; SHADOW_ONLY_(m), if a material has it;
// PLACES_, if there is a place (...) { ... } in it; HEIGHT_, PATH_X_ and PATH_Y_, its functions for the engine.
#pragma once
#define ONDA_FILM
#include "onda-run.h"

// ---- worked out only once
// What a let at the top is, the film works out only once, or once for a shot. A storm or a fall can take
// thousands of steps for that, each on top of the one before: one other last digit, and the end is another. So
// that the same numbers of the film give the same fall, whatever else stands in the film and whichever engine
// draws it, all that is done with exact arithmetic, without -ffast-math. For this the command compiles film.c
// twice (cli/build.c): with ONDA_ONCE 1 for the pictures, and with ONDA_ONCE 2 for what is worked out once, which
// the first calls. Each has a moment, dials and looks of its own; the lets are there once. Without ONDA_ONCE
// film.c does everything by itself.
#define HIDDEN_ __attribute__((visibility("hidden")))
#if ONDA_ONCE == 2
#define ONCE_ extern HIDDEN_
#elif ONDA_ONCE == 1
#define ONCE_ HIDDEN_
#else
#define ONCE_ static
#endif
#ifdef ONDA_ONCE
HIDDEN_ void once_prepare_(void);
HIDDEN_ void once_shot_(const Frame *f, bool is_new, bool in_moment); // is_new: only what the settings need
#endif
#if ONDA_ONCE == 1
#define PREPARE_ once_prepare_
#define STILLS_(f) once_shot_(f, false, in_moment_)
#else
#define PREPARE_ prepare_
#define STILLS_(f) stills_[shot_]()
#endif

_Noreturn void fail(const Frame *f, const char *what); // the engine's, as the next two
typedef struct { // to the last field as in engine/internal.h: with -flto the two are one variable for the C compiler
  int w, h;
  float unit, *near;
  uint32_t *tri;
  uint8_t *mat;
  V *colour;
  const Scene *scene;
} Canvas;
extern Canvas canvas;

// ---- the structs of film.onda that onda.h does not have
typedef struct { V from, to; float angle, roll, shake; } O_Camera; // angle: in degrees, as camera() wants it
typedef struct { float length, u, e, start; int number, frame, pass; } O_Shot;
typedef struct { float size; V c; float amount; } O_Ring;
typedef struct { V p, core, warm; float size, turn; } O_Flare;
typedef struct { V dark, mid, light; bool on; } O_Flash;
typedef struct { float amount, x, y; V c; } O_Focus;
typedef struct { float x, z, near; int a, b; } O_Cell;
typedef struct { int w, h; float unit; } O_Picture;
typedef struct { V v[2]; } A_V_2;
typedef struct { V v[3]; } A_V_3;
typedef struct { V v[7]; } A_V_7;
typedef struct { int n, at[LOOKS_]; float share[LOOKS_]; } LookMix; // of n looks: places in looks_, shares

#define COPIES_L_O_Cell_ COPY_PLAIN_
#define ENDS_L_O_Cell_ END_PLAIN_
#define COPIES_L_O_Ring_ COPY_PLAIN_
#define ENDS_L_O_Ring_ END_PLAIN_
#define COPIES_L_Cam_ COPY_PLAIN_
#define ENDS_L_Cam_ END_PLAIN_
typedef struct { O_Cell *p; int n, room; } L_O_Cell;
typedef struct { O_Ring *p; int n, room; } L_O_Ring;
typedef struct { Cam *p; int n, room; } L_Cam;
LIST_(O_Cell, L_O_Cell)
LIST_(O_Ring, L_O_Ring)
LIST_(Cam, L_Cam)
typedef struct { L_Cam cams; V mid; float zoom; } O_Plan;
HERE_ O_Plan copy_O_Plan_(O_Plan x) {
  x.cams = copy_L_Cam_(x.cams);
  return x;
}
HERE_ void free_O_Plan_(O_Plan *x) { free_L_Cam_(&x->cams); }
MOVES_(O_Plan)

// ---- this moment
static Frame *F;            // the frame in work; at another moment, a copy of it
static int shot_;           // its shot, a place in film.shots
static int first_;          // the first frame of that shot in the film
static float seconds_;      // how long the shot is
static bool new_shot_;      // its scene is asked for the first time
static bool new_plan_;      // the way of its camera is known now, and nobody has used that yet
static int pass_;           // 1 shapes, 2 flat colour, 3 strokes, 4 finished
static bool in_moment_;     // false while the engine asks for the camera's way and builds ground and scenery
static bool in_scenery_;
static bool casting_;       // casters { } draws: only the shadows of that are seen
static bool painting_;      // world is done: strokes follow; what goes wrong there is told after the picture
static float t_, u_, e_;    // seconds into the shot; the same as 0 to 1; and with soft ends
#ifdef PLACES_
static struct Place_ *in_place_; // the innermost place (...) { ... } that is open; 0: none
#endif
static struct Dials_ {      // the engine's dials, as this moment has them
  LookMix look;
  Cam cam;
  V ink[ONDA_INKS][3];
  A_V_3 lit;
  A_V_7 sky;
  A_V_2 opening;
  V haze, under, sun_colour, cloud_light, cloud_dark;
  V sun, shadow_at, inside_light, velocity;
  float sunline, sunline_rough, lit_from, half_from, shadow_size, sun_size, stars, cloud_drift, star_turn;
  float punch;
  Haze fog;
  bool shadows, all_cast, inside, clouds;
  O_Camera camera;
  O_Flare flare;
  O_Flash flash;
  O_Focus focus;
} dial_;
static L_O_Ring rings_;     // one more, but with a pointer

static __attribute__((cold, noinline)) void mistake_(const char *where, const char *what) {
  char s[1200], at[40] = "";
  if (F && F->shot && F->plan && !in_moment_)
    snprintf(at, sizeof at, in_scenery_ ? " (in its scenery)" : " (before its first picture)");
  else if (F && F->shot)
    snprintf(at, sizeof at, " (at %.2f s of the shot)", (double)t_);
  snprintf(s, sizeof s, "%s%s%s%s", where, *where ? ": " : "", what, at);
  STOPPED_;
  fail(F, s);
}

HERE_ void set_time_(float t) {
  t_ = t;
  u_ = min_float_(max_float_(t / seconds_, 0), 1);
  e_ = .5f - .5f * cosf(u_ * 3.14159f);
}
HERE_ int frame_(void) { return first_ + (int)floorf(t_ * RATE_ + .01f); }
HERE_ O_Shot the_shot_(void) {
  return (O_Shot){.length = seconds_, .u = u_, .e = e_, .start = first_ / (float)RATE_, .number = shot_ + 1,
                  .frame = frame_(), .pass = pass_};
}
HERE_ L_Cam the_cams_(void) { return (L_Cam){(Cam *)F->plan->cam, COUNT(F->plan->cam), PART_}; }
HERE_ O_Plan the_plan_(void) { return (O_Plan){the_cams_(), F->plan->mid, F->plan->zoom}; }
HERE_ O_Picture the_picture_(void) { return (O_Picture){canvas.w, canvas.h, canvas.unit}; }

// ---- outlines, for shapes.onda
// The products of what two floats differ by fit into a double. So the sign is that of the true value, however the
// compiler rounds: -ffast-math and fused multiply-add give corners in one line a little of either sign. A step a line,
// for in one expression gcc may work it all out in float
HERE_ float turn_left_(V2 a, V2 b, V2 c) {
  double x = b.x, y = b.y, u = c.x, v = c.y;
  x -= a.x; y -= a.y; u -= a.x; v -= a.y;
  double left = x * v, right = y * u, turn = left - right;
  return (float)turn;
}

// ---- looks
HERE_ V vivid_(V c, float l) { // as in engine/looks.onda: half way between two looks colours turn grey
  float k = 1 + 1.1f * l * (1 - l) * 4 * .5f, g = .3f * c.x + .59f * c.y + .11f * c.z;
  return v3(clamp(g + (c.x - g) * k, .04f, 1), clamp(g + (c.y - g) * k, .03f, 1),
            clamp(g + (c.z - g) * k, .05f, 1));
}
HERE_ V or_else_(V c, V instead) { return dot(c, c) > 0 ? c : instead; }
HERE_ LookMix look_(int at) {
  LookMix m = {0};
  m.n = 1; m.at[0] = at; m.share[0] = 1;
  return m;
}
HERE_ LookMix mix_looks_(LookMix x, LookMix y, float k) { // each may be a mix itself
  LookMix m = {0};
  k = clamp(k, 0, 1);
  for (int i = 0; i < x.n + y.n; i++) {
    int at = i < x.n ? x.at[i] : y.at[i - x.n], j = 0;
    float share = i < x.n ? x.share[i] * (1 - k) : y.share[i - x.n] * k;
    while (j < m.n && m.at[j] != at)
      j++;
    if (j == m.n)
      m.at[m.n++] = at;
    m.share[j] += share;
  }
  return m;
}
// For vivid_(): two looks l and 1 - l; with more, as far between as two can be at most.
HERE_ float between_(LookMix m) {
  if (m.n < 3)
    return m.n == 2 ? m.share[1] : 0;
  float squares = 0;
  for (int i = 0; i < m.n; i++)
    squares += m.share[i] * m.share[i];
  float both = (1 - squares) / 2; // l * (1 - l), if they were two
  return both >= .25f ? .5f : (1 - sqrtf(1 - 4 * both)) / 2;
}
#define BLEND_(head, of, i)                                                                                  \
  HERE_ V head {                                                                                             \
    V c = of(looks_[m.at[0]], i);                                                                            \
    if (m.n == 2)                                                                                            \
      return mix(c, of(looks_[m.at[1]], i), m.share[1]);                                                     \
    if (m.n > 2)                                                                                             \
      c = mul(c, m.share[0]);                                                                                \
    for (int more = 1; more < m.n; more++)                                                                   \
      c = add(c, mul(of(looks_[m.at[more]], i), m.share[more]));                                             \
    return c;                                                                                                \
  }
#define HAZE_OF_(l, i) (l).haze
#define UNDER_OF_(l, i) (l).under
#define SUN_OF_(l, i) (l).sun
#define BAND_OF_(l, i) (l).band[i]
#define INK_OF_(l, i) (l).ink[(i) / 3][(i) % 3]
#define LIT_OF_(l, i) or_else_((l).lit[i], plain_lit_[i])
static const V plain_lit_[3] = {{1, 1, 1}, {.80f, .78f, .90f}, {.48f, .46f, .70f}};
BLEND_(look_haze_(LookMix m), HAZE_OF_, 0)
BLEND_(look_under_(LookMix m), UNDER_OF_, 0)
BLEND_(look_sun_(LookMix m), SUN_OF_, 0)
BLEND_(look_band_(LookMix m, int i), BAND_OF_, i)
BLEND_(look_ink_(LookMix m, int i), INK_OF_, i)
BLEND_(look_lit_of_(LookMix m, int i), LIT_OF_, i)
HERE_ A_V_7 look_sky_(LookMix m) {
  A_V_7 all;
  float l = between_(m);
  for (int i = 0; i < 7; i++)
    all.v[i] = l == 0 ? look_band_(m, i) : vivid_(look_band_(m, i), l);
  return all;
}
HERE_ A_V_3 look_lit_(LookMix m) {
  A_V_3 all;
  for (int i = 0; i < 3; i++)
    all.v[i] = look_lit_of_(m, i);
  return all;
}

// ---- dials: each lies in F for the engine and in dial_ for the film
#define DIAL_(T, name, place)                                                                                \
  HERE_ void set_##name##_(T x) { place = dial_.name = x; }
DIAL_(float, sunline, F->sunline)
DIAL_(float, sunline_rough, F->sunline_rough)
DIAL_(float, lit_from, F->lit_from)
DIAL_(float, half_from, F->half_from)
DIAL_(bool, shadows, F->shadows)
DIAL_(V, shadow_at, F->shadow_at)
DIAL_(float, shadow_size, F->shadow_size)
DIAL_(bool, all_cast, F->all_cast)
DIAL_(bool, inside, F->inside)
DIAL_(V, velocity, F->velocity)
DIAL_(float, punch, F->punch)
DIAL_(V, haze, F->haze)
DIAL_(V, under, F->under)
DIAL_(V, sun_colour, F->sky.disc)
DIAL_(float, sun_size, F->sky.disc_size)
DIAL_(bool, clouds, F->sky.clouds)
DIAL_(V, cloud_light, F->sky.cloud[0])
DIAL_(V, cloud_dark, F->sky.cloud[1])
DIAL_(float, stars, F->sky.stars)
DIAL_(float, cloud_drift, F->sky.drift)
DIAL_(float, star_turn, F->sky.turn)
#undef DIAL_
HERE_ void set_lit_(A_V_3 x) { memcpy(F->lit, x.v, sizeof x.v); dial_.lit = x; }
HERE_ void set_sky_(A_V_7 x) { memcpy(F->sky.band, x.v, sizeof x.v); dial_.sky = x; }
HERE_ void set_opening_(A_V_2 x) { memcpy(F->sky.opening, x.v, sizeof x.v); dial_.opening = x; }
HERE_ V to_length_1_(V v, const char *what, const char *where) {
  float l = len(v);
  if (!(l > 0))
    mistake_(where, what);
  return fabsf(l - 1) > 1e-6f ? mul(v, 1 / l) : v;
}
HERE_ void set_sun_(V v, const char *where) {
  F->sun = dial_.sun = to_length_1_(v, "the sun has no direction: sun = (x, y, z) points to it", where);
}
HERE_ void set_inside_light_(V v, const char *where) {
  if (!(v.x == .3f && v.y == .8f && v.z == .5f)) // the engine's own value is not one long
    v = to_length_1_(v, "inside_light has no direction: inside_light = (x, y, z) points to it", where);
  F->inside_light = dial_.inside_light = v;
}
HERE_ void set_rings_(L_O_Ring x, const char *where) { // takes it over
  if (x.n > 4)
    mistake_(where, "the sun can have 4 rings");
  memset(F->sky.ring, 0, sizeof F->sky.ring);
  for (int i = 0; i < x.n; i++) {
    F->sky.ring[i].size = x.p[i].size;
    F->sky.ring[i].amount = x.p[i].amount;
    F->sky.ring[i].c = x.p[i].c;
  }
  free_L_O_Ring_(&rings_);
  rings_ = x;
}
HERE_ void set_flare_(O_Flare x) {
  F->flare.at = x.p; F->flare.core = x.core; F->flare.warm = x.warm;
  F->flare.size = x.size; F->flare.turn = x.turn;
  dial_.flare = x;
}
HERE_ void set_flash_(O_Flash x) {
  F->flash.on = x.on; F->flash.dark = x.dark; F->flash.mid = x.mid; F->flash.light = x.light;
  dial_.flash = x;
}
HERE_ void set_fog_(Haze h) { // to the engine a 0 says nothing, and -1 is no haze
  F->fog = (Haze){fmaxf(h.near, 1e-3f), h.far, h.most > 0 ? h.most : -1};
  dial_.fog = h;
}
HERE_ void set_focus_(O_Focus x) {
  F->focus.amount = x.amount; F->focus.x = x.x; F->focus.y = x.y; F->focus.c = x.c;
  dial_.focus = x;
}
HERE_ void set_camera_(O_Camera x, const char *where) {
  if (x.angle > 360) {
    char s[160];
    snprintf(s, sizeof s, "the angle of the camera is more than a full turn. Do you mean %g°?",
             (double)(x.angle / 57.2958f));
    mistake_(where, s);
  }
  camera(F, x.from, x.to, x.angle, x.roll, x.shake);
  dial_.camera = x;
  dial_.cam = F->cam;
  dial_.shadow_at = F->shadow_at;
}
HERE_ void set_look_(LookMix m) { // as use_look() of the engine, for any mix of looks
  const V white = v3(1, 1, 1);
  float l = between_(m);
  for (int k = 0; k < ONDA_INKS; k++)
    for (int t = 0; t < 3; t++)
      dial_.ink[k][t] = vivid_(look_ink_(m, k * 3 + t), l);
  memcpy(F->ink, dial_.ink, sizeof F->ink);
  A_V_7 sky;
  for (int k = 0; k < 7; k++)
    sky.v[k] = vivid_(look_band_(m, k), l);
  set_sky_(sky);
  set_lit_(look_lit_(m));
  set_haze_(look_haze_(m));
  set_under_(look_under_(m));
  set_sun_colour_(look_sun_(m));
  set_cloud_light_(mix(sky.v[1], white, .75f));
  set_cloud_dark_(mix(sky.v[3], white, .45f));
  dial_.look = m;
}
HERE_ void take_dials_(void) { // what the engine has put into a fresh frame
  dial_ = (struct Dials_){
      .cam = F->cam, .haze = F->haze, .under = F->under, .sun_colour = F->sky.disc,
      .cloud_light = F->sky.cloud[0], .cloud_dark = F->sky.cloud[1], .sun = F->sun,
      .shadow_at = F->shadow_at, .inside_light = F->inside_light, .velocity = F->velocity,
      .sunline = F->sunline, .sunline_rough = F->sunline_rough, .lit_from = F->lit_from,
      .half_from = F->half_from, .shadow_size = F->shadow_size,
      .fog = {F->fog.near, F->fog.far, fmaxf(F->fog.most, 0)},
      .sun_size = F->sky.disc_size, .stars = F->sky.stars, .cloud_drift = F->sky.drift,
      .star_turn = F->sky.turn, .punch = F->punch, .shadows = F->shadows, .all_cast = F->all_cast,
      .inside = F->inside, .clouds = F->sky.clouds, .focus = {.x = F->focus.x, .y = F->focus.y}};
  memcpy(dial_.ink, F->ink, sizeof dial_.ink);
  memcpy(dial_.lit.v, F->lit, sizeof dial_.lit);
  memcpy(dial_.sky.v, F->sky.band, sizeof dial_.sky);
  memcpy(dial_.opening.v, F->sky.opening, sizeof dial_.opening);
  free_L_O_Ring_(&rings_);
  rings_ = (L_O_Ring){0};
}

// ---- values that a part brings along for its paint: in a table for each material, by the id of the part
// The table has pages of 64 ids, given out as they are needed: only so much is copied for the graphics chip
// (filled() in cli/bridge.c). X_page_ says where the page of an id begins. The one at 0 stays empty.
#define ID_PAGES_ 1024
#define ID_ROOM_ (65536 + 64)
#define BY_ID_(X, id) X##_[X##_page_[((id) & 65535) / 64] + ((id) & 63)]
// When they were put there: with the scenery of this shot, or for this picture.
static long rounds_, still_round_, drawn_round_;
typedef struct {
  long still, drawn; // the rounds for which its pages are given out
  int still_n;       // up to there they hold something of the scenery
} Pages_;
static __attribute__((unused)) int place_for_(int id, int *page, int *n, Pages_ *of, char *values,
                                              size_t size) {
  if (of->still != still_round_)
    *of = (Pages_){still_round_, 0, 64};
  if (of->drawn != drawn_round_) { // what only the last picture needed is given back
    of->drawn = drawn_round_;
    *n = of->still_n;
    for (int i = 0; i < ID_PAGES_; i++)
      page[i] = page[i] < *n ? page[i] : 0;
  }
  int *at = &page[id / 64];
  if (!*at) {
    *at = *n;
    *n += 64;
    memset(values + *at * size, 0, 64 * size);
  }
  if (in_scenery_ && *at >= of->still_n)
    of->still_n = *at + 64;
  return *at + id % 64;
}
static __attribute__((unused)) void enter_(void *to, long *round, const void *from, size_t size, int id,
                                           const char *name, const char *differ, const char *where) {
  if ((*round == drawn_round_ || *round == still_round_) && memcmp(to, from, size)) {
    char s[200];
    snprintf(s, sizeof s, "two parts of %s have the id %d and %s: give each its own id", name, id, differ);
    mistake_(where, s);
  }
  if (*round != still_round_ || in_scenery_) {
    memcpy(to, from, size);
    *round = in_scenery_ ? still_round_ : drawn_round_;
  }
}
HERE_ const char *said_(const char *where) { return where ? where : ""; }
HERE_ void check_id_(int id, const char *where) {
  if (id < 0 || id > 65535)
    mistake_(where, "the id of a part goes from 0 to 65535");
}
#define BY_ID_TABLE_(T, X)                                                                                   \
  static T X##_[ID_ROOM_];                                                                                   \
  static int X##_n_ = 64, X##_page_[ID_PAGES_];                                                              \
  static long X##_rounds_[ID_ROOM_];                                                                         \
  static Pages_ X##_pages_;
#define ENTER_BY_ID_(X, value, name, differ)                                                                 \
  check_id_(p.id, said_(p.where));                                                                           \
  if (!casting_) { /* else nobody paints this part */                                                        \
    int at = place_for_(p.id, X##_page_, &X##_n_, &X##_pages_, (char *)X##_, sizeof *X##_);                  \
    enter_(&X##_[at], &X##_rounds_[at], &value, sizeof value, p.id, name, differ, said_(p.where));           \
  }
#define ENTER_(M, name)                                                                                      \
  if (p.by != M##_mat_)                                                                                      \
    mistake_(said_(p.where),                                                                                 \
             name " has values of its own, and this part was made without them: write " name "(...)");       \
  ENTER_BY_ID_(M##_parts, p.with.M, name, "carry different values")
// the same for how the place turns it in which the part stands, if a paint asks: turned(way)
#define TURNS_(M, name)                                                                                      \
  {                                                                                                          \
    V4 turn = turn_now_();                                                                                   \
    ENTER_BY_ID_(M##_turns, turn, name, "are turned differently")                                            \
  }

// ---- a mistake in a stroke: the nearest place is taken, and the first one is told when the picture is done
static char noted_[1200];
HERE_ void tell_noted_(void) {
  if (!noted_[0])
    return;
  char s[1200];
  memcpy(s, noted_, sizeof s);
  noted_[0] = 0;
  STOPPED_;
  fail(0, s); // not F: that may be in the next shot already
}
HERE_ void tell_at_exit_(void) { // the last picture has no next frame
  if (!noted_[0])
    return;
  fflush(stdout);
  fprintf(stderr, "film: %s\n", noted_);
  _exit(1);
}
RARE_ void note_(const char *where, const char *what) {
  static bool asked;
  if (noted_[0])
    return;
  if (!asked)
    atexit(tell_at_exit_);
  asked = true;
  snprintf(noted_, sizeof noted_, "shot %d \"%s\": %s: %s (in a stroke, at %.2f s of the shot)", shot_ + 1,
           film.shots[shot_].name, where, what, (double)t_);
}

// What strokes work out, too: there nothing stops, but a function that the world calls stops at once.
#if ONDA_CHIP == 2
#define place_(i, n, where) near_(i, n)
#define div_near_(a, b, where) ((b) == 0 ? 0 : div_by_(a, b))
#define mod_near_(a, b, where) ((b) == 0 ? 0 : mod_by_(a, b))
#define ROUND_(rounds, where) (rounds++ < 10000)
#define gets_nowhere_(step, where) (!(step))
#define has_an_end_(rounds, where) is_number_(rounds)
HERE_ int part_from_(int from, UNUSED_ int to, int n, UNUSED_ const char *where) {
  return clamp_(from, 0, n);
}
#else
HERE_ int part_from_(int from, int to, int n, const char *where) {     // of [from..to] in a list of n
  if (UNLIKELY_(from < 0 || to > n || from > to)) {
    if (!painting_)
      no_part_(from, to, n, "list", where);
    char s[100];
    snprintf(s, sizeof s, "there is no part [%d..%d]: the list has %d", from, to, n);
    note_(where, s);
  }
  return clamp_(from, 0, n);
}
HERE_ int place_(int i, int n, const char *where) {
  if (UNLIKELY_((unsigned)i >= (unsigned)n)) {
    if (!painting_ || !n)
      no_place_(i, n, where);
    char s[100];
    snprintf(s, sizeof s, "there is no [%d]: the list has %d, counted from 0", i, n);
    note_(where, s);
    return near_(i, n);
  }
  return i;
}
HERE_ bool no_divisor_(int b, const char *where) {
  if (UNLIKELY_(b == 0)) {
    if (!painting_)
      mistake_(where, "a whole number is divided by 0");
    note_(where, "a whole number is divided by 0");
  }
  return b == 0;
}
HERE_ bool gets_nowhere_(bool step, const char *where) {
  if (UNLIKELY_(!step)) {
    if (!painting_)
      no_step_(where);
    note_(where, "a step of 0 gets nowhere");
  }
  return !step;
}
HERE_ bool has_an_end_(float rounds, const char *where) {              // false, too, if it is not a number
  if (UNLIKELY_(bits_(rounds) == 0x7f800000)) {
    if (!painting_)
      mistake_(where, "this would go round without end");
    note_(where, "this would go round without end");
  }
  return is_number_(rounds);
}
HERE_ int div_near_(int a, int b, const char *where) { return no_divisor_(b, where) ? 0 : div_by_(a, b); }
HERE_ int mod_near_(int a, int b, const char *where) { return no_divisor_(b, where) ? 0 : mod_by_(a, b); }
RARE_ bool too_many_(const char *where) {
  if (painting_)
    note_(where, "this loop has gone round more than 10000 times, and in a stroke that is too many");
  return painting_;
}
#define ROUND_(rounds, where) ((rounds) < 10000 ? ++(rounds) : !too_many_(where))
#endif

HERE_ int64_t steps_near_(int from, int to, int step, bool and_to, UNUSED_ const char *where) {
  return gets_nowhere_(step != 0, where) ? 0 : rounds_of_(from, to, step, and_to);
}
HERE_ int steps_float_near_(float from, float to, float step, bool and_to, UNUSED_ const char *where) {
  float all = gets_nowhere_(step != 0, where) ? 0 : whole_steps_(from, to, step, and_to) + and_to;
  return has_an_end_(all, where) ? int_(clamp_float_(all, 0, 2147483648.f)) : 0;
}

// A list, copied into the plain table that the chip reads.
#define FLAT_(name, list, where)                                                                             \
  if ((list).n > COUNT(name##_flat_))                                                                        \
    mistake_(where, #name " is read for each stroke and is too long for the graphics chip, which takes "     \
                          "65536 things: make it shorter, or draw with engine = c");                         \
  name##_flat_n_ = (list).n;                                                                                 \
  for (int i = 0; i < (list).n; i++)                                                                         \
    name##_flat_[i] = (list).p[i];

// ---- before every scene, and at another moment
HERE_ bool one_take_(const Shot *a, const Shot *b) { // two pieces of it? Then they stand in one scenery
  const Shot *to = a > b ? a : b;
  for (const Shot *s = a < b ? a : b; s <= to; s++)
    if (!s->take || s->take != to->take)
      return false;
  return true;
}
static const Shot *last_shot_; // 0: what is worked out once for a shot has to be done anew
#if ONDA_ONCE != 2 // the engine calls it, for a camera in the hand or a number
void onda_film_set_up_anew(void) { last_shot_ = 0; }
#endif
HERE_ void begin_(Frame *f) {
  in_moment_ = f->plan != 0;
  F = f;
  tell_noted_();
  t_ = f->t; u_ = f->u; e_ = f->e;
  pass_ = f->pass;
  quiet_ = !f->plan; // the engine is only asking where the camera goes
  painting_ = false;
#ifdef PLACES_
  in_place_ = 0;
#endif
  new_shot_ = f->shot != last_shot_;
  drawn_round_ = ++rounds_;
  if (new_shot_) {
    new_plan_ = true;
    if (!last_shot_ || !one_take_(last_shot_, f->shot))
      still_round_ = ++rounds_;
    last_shot_ = f->shot;
    shot_ = (int)(f->shot - film.shots);
    seconds_ = f->seconds;
    first_ = 0;
    for (int i = 0; i < shot_; i++)
      first_ += (int)(film.shots[i].seconds * RATE_ + .5f);
  }
  take_dials_();
}
HERE_ void go_on_(Frame *f) { // the engine may have moved the camera since the scene
  F = f;
  dial_.cam = f->cam;
  quiet_ = false;
  painting_ = false;
}
#if ONDA_ONCE == 2
#include <fenv.h>
static Frame moment_; // a copy: the engine's stays as it is
HERE_ void take_moment_(const Frame *f, bool is_new, bool in_moment) {
  moment_ = *f;
  if (is_new)
    last_shot_ = 0;
  begin_(&moment_);
  in_moment_ = in_moment;
  quiet_ = true; // the other one asks for the scene as well: what it prints is said once
}
HERE_ Frame *meet_camera_(const Frame *f) { // the engine may have moved it since the scene
  moment_.cam = f->cam;
  return &moment_;
}
// -ffast-math also changes the processor on some machines: numbers next to 0 become 0 there.
HERE_ fenv_t exact_(void) {
  fenv_t was;
  fegetenv(&was);
  fesetenv(FE_DFL_ENV);
  return was;
}
HERE_ void as_before_(const fenv_t *was) { fesetenv(was); }
#define EXACT_ __attribute__((cleanup(as_before_), unused)) fenv_t was_ = exact_()
#endif
typedef struct { float t, u, e; } Time_;
HERE_ Time_ go_(float t) {
  Time_ was = {t_, u_, e_};
  set_time_(t);
  return was;
}
HERE_ void back_(Time_ was) { t_ = was.t; u_ = was.u; e_ = was.e; }
static int moments_open_;
HERE_ void deeper_(const char *where) {
  if (++moments_open_ == 64)
    mistake_(where, "moments inside moments, 64 deep: does something ask for itself with at, without end?");
}

// ---- place (p, turn: a, axis: d, size: k) { ... }: what stands in it is given as if it stood at (0, 0, 0).
// Its triangles are moved when the block ends, or before another one begins in it; all else at once.
//   placed_(p), size_()   where p of the thing stands in the world, and how large the thing is there. No
//                         stroke is in a place, and on the chip nothing else asks
//   own_(metres)          metres of the world, as the thing measures
#ifdef PLACES_
typedef struct Place_ {
  V at, x, y, z;         // of the world: where its (0, 0, 0) is, and where its own directions point
  float size;
  V4 turn;               // the same turn as a quaternion; all 0: none
  int first;             // the first triangle that is not moved yet
  struct Place_ *around; // the place that it stands in
} Place_;
typedef struct { V p[3], n[3], local[3]; uint8_t mat, bits; uint16_t id; } __attribute__((may_alias)) Tri_;
typedef struct { Tri_ *tris; int n; } __attribute__((may_alias)) Tris_; // how the engine's Scene begins
_Static_assert(offsetof(Tris_, tris) == 0 && offsetof(Tris_, n) == sizeof(Tri_ *) && offsetof(Tri_, p) == 0 &&
                   offsetof(Tri_, n) == 36 && offsetof(Tri_, local) == 72 && offsetof(Tri_, mat) == 108 &&
                   offsetof(Tri_, bits) == 109 && sizeof(Tri_) == 112,
               "Tri and Scene in engine/internal.h stand with the same numbers");
HERE_ V way_of_(const Place_ *p, V d) { return add(add(mul(p->x, d.x), mul(p->y, d.y)), mul(p->z, d.z)); }
HERE_ V point_of_(const Place_ *p, V q) { return add(p->at, way_of_(p, mul(q, p->size))); }
HERE_ V4 turn_now_(void) { return in_place_ ? in_place_->turn : (V4){0}; }
HERE_ void settle_(Place_ *p) {
  Tris_ *all = (Tris_ *)F->scene;
  for (; p->first < all->n; p->first++) {
    Tri_ *t = &all->tris[p->first];
    for (int i = 0; i < 3; i++) {
      t->p[i] = point_of_(p, t->p[i]);
      t->n[i] = way_of_(p, t->n[i]);
      t->local[i] = mul(t->local[i], p->size);
    }
    t->bits |= LOCAL; // the strokes lie on the thing, wherever it is
  }
}
HERE_ V turn_by_(V d, V axis, float turn) { // as lump() turns
  float c = cosf(turn), s = sinf(turn);
  return add(add(mul(d, c), mul(cross(axis, d), s)), mul(axis, dot(axis, d) * (1 - c)));
}
HERE_ V4 turn_after_(V4 a, V4 b) { // first b, then a
  V u = v3(a.x, a.y, a.z), v = v3(b.x, b.y, b.z);
  V w = add(add(mul(v, a.w), mul(u, b.w)), cross(u, v));
  return (V4){w.x, w.y, w.z, a.w * b.w - dot(u, v)};
}
static __attribute__((unused)) Place_ place_begins_(V at, float turn, V axis, float size, const char *where) {
  if (!(size >= 0))
    mistake_(where, "the size of a place is 0 or more");
  float l = len(axis);
  if (!(l > 0) && fabsf(turn) > .01f)
    mistake_(where, "the axis of this place has no direction: axis: (x, y, z) is what it is turned round");
  axis = l > 0 ? mul(axis, 1 / l) : v3(0, 1, 0);
  turn = l > 0 ? turn : 0;
  float s = sinf(turn / 2);
  Place_ p = {at, turn_by_(v3(1, 0, 0), axis, turn), turn_by_(v3(0, 1, 0), axis, turn),
              turn_by_(v3(0, 0, 1), axis, turn), size, {0, 0, 0, 0}, 0, in_place_};
  if (s != 0)
    p.turn = (V4){axis.x * s, axis.y * s, axis.z * s, cosf(turn / 2)};
  Place_ *a = in_place_;
  if (a) {
    settle_(a);
    p = (Place_){point_of_(a, at), way_of_(a, p.x), way_of_(a, p.y), way_of_(a, p.z), size * a->size,
                 a->turn.w == 0 && a->turn.x == 0 && a->turn.y == 0 && a->turn.z == 0 ? p.turn
                 : s == 0 ? a->turn : turn_after_(a->turn, p.turn), 0, a};
  }
  p.first = ((Tris_ *)F->scene)->n;
  return p;
}
static __attribute__((unused)) void place_ends_(Place_ *p) {
  settle_(p);
  in_place_ = p->around;
  if (in_place_)
    in_place_->first = p->first;
}
#define PLACE_(...)                                                                                          \
  __attribute__((cleanup(place_ends_))) Place_ here_ = place_begins_(__VA_ARGS__);                           \
  in_place_ = &here_
HERE_ V by_turn_(V4 q, V way) { // turned by a quaternion; all 0: as it is
  V u = v3(q.x, q.y, q.z), v = mul(cross(u, way), 2);
  return add(way, add(mul(v, q.w), cross(u, v)));
}
#else
#define turned_(spot, ...) (__VA_ARGS__) // a vector that is written out has commas
#endif
#if defined PLACES_ && ONDA_CHIP != 2
HERE_ V placed_(V p) { return in_place_ ? point_of_(in_place_, p) : p; }
HERE_ float size_(void) { return in_place_ ? in_place_->size : 1; }
HERE_ float own_(float metres) { return size_() > 0 ? metres / size_() : metres; }
#else
#define placed_(...) (__VA_ARGS__)
#define size_() 1.f
#define own_(metres) (metres)
#endif

// ---- who makes what: before anything is made the engine is told by which thing it is made, at which line and
// from where that was called (engine/report.c). onda what and onda why say it.
void onda_made_by(const Frame *f, const char *thing, const char *line, const char *library, const char *from,
                  int is_named);
extern int onda_asks_ways; // onda layers and onda sheet do: then the engine gets the whole way (engine/layers.c)
int onda_way(int parent, const char *thing, const char *line, const char *library); // its number
void onda_made_way(const Frame *f, int way);
int onda_is_named(const char *thing, const char *library); // by --without or --only
const char *const *onda_film_things(void); // their names, 0 after the last
typedef struct Does_ {
  const char *thing, *library, *line; // library: "", if it is the film's own
  struct Does_ *around;
  int is_named; // it or one around it
} Does_;
static Does_ *does_;
static int way_to_(const Does_ *d) {
  return d ? onda_way(way_to_(d->around), d->thing, d->line, d->library) : 0;
}
static void tell_line_(const char *line) {
  does_->line = line;
  const Does_ *from = does_->around; // of a library's thing: where the library was called
  while (from && *does_->library && !strcmp(from->library, does_->library))
    from = from->around;
  onda_made_by(F, does_->thing, line, does_->library, from ? from->line : "", does_->is_named);
  if (onda_asks_ways)
    onda_made_way(F, way_to_(does_));
}
static void does_end_(Does_ *d) {
  does_ = d->around;
  if (does_ && does_->line)
    tell_line_(does_->line);
}
#define DOES_(thing, library)                                                                                \
  __attribute__((cleanup(does_end_))) Does_ now_ = {                                                         \
    thing, library, 0, does_, onda_is_named(thing, library) || (does_ && does_->is_named)};                  \
  does_ = &now_
#define AT_(line) tell_line_(line)

// ---- shapes. What only throws a shadow is drawn when the engine asks for shadows alone
static bool shadow_round_;
#ifndef SHADOW_ONLY_
#define SHADOW_ONLY_(m) false
#endif
#define NOW_(p) if (casting_ || SHADOW_ONLY_((p).mat) == shadow_round_)
HERE_ void box_(V o, V half, Part p) {
  NOW_(p) box(F, o, v3(half.x, 0, 0), v3(0, half.y, 0), v3(0, 0, half.z), p);
}
HERE_ void slab_(V o, V x, V y, V z, Part p) { NOW_(p) box(F, o, x, y, z, p); }
HERE_ void quad_(V a, V b, V c, V d, V n, Part p) { NOW_(p) quad(F, a, b, c, d, n, p); }
HERE_ void tri_(V a, V b, V c, V na, V nb, V nc, V la, V lb, V lc, Part p) {
  NOW_(p) tri(F, a, b, c, na, nb, nc, la, lb, lc, p);
}
HERE_ void lump_(V o, float r, Part p, float squash, float rough, int seed, float turn, V axis, int around,
                 int down) {
  NOW_(p) lump(F, o, r, squash, rough, seed, turn, axis, around, down, p);
}
HERE_ void tree_(V foot, float tall, Part p, int seed, int sides) {
  NOW_(p) tree(F, foot, tall, seed, sides, p);
}
void onda_check_points(const Frame *f, const char *shape, int length, const V *p, int n, int wide);
#define check_points_(shape, points, wide) /* lists of places have their type only in film.c */               \
  do {                                                                                                       \
    __auto_type name__ = (shape);                                                                            \
    __auto_type list__ = (points);                                                                           \
    onda_check_points(F, name__.p, name__.n, list__.p, list__.n, (wide));                                    \
  } while (0)
HERE_ void line_(V a, V b, float width, V c, Pen pen) {
  if (!shadow_round_)
    line(F, placed_(a), placed_(b), width * size_(), c, pen);
}
HERE_ void powder_(V o, float r, float density, int seed, float turn) {
  powder(F, placed_(o), r * size_(), density, seed, turn);
}

// casters { }: all of it throws a shadow, as if the camera stood still
HERE_ void cast_(const Frame *f, void (*draw)(void)) {
  V was = dial_.velocity;
  dial_.velocity = f->velocity;
  casting_ = true;
  draw();
  casting_ = false;
  dial_.velocity = was;
}
// group (x, z) { ... }: ends with its block, however that is left
typedef struct { int begin; V2 at; } Group_;
HERE_ void group_ends_(Group_ *g) {
  V at = placed_(v3(g->at.x, 0, g->at.y));
  group_end(F, g->begin, at.x, at.z);
}
#define GROUP_(...)                                                                                          \
  __attribute__((cleanup(group_ends_), unused)) Group_ group_ = {group_begin(F), __VA_ARGS__}
static bool (*gone_)(float, float);
HERE_ int is_gone_(float x, float z) { return gone_(x, z); }
HERE_ void hide_groups_(bool (*gone)(float, float)) {
  gone_ = gone;
  hide_groups(F, is_gone_);
}

// layer n { ... }: what is made in it covers all lower layers; it ends with its block, however that is left
static __attribute__((unused)) int layer_begins_(int n, const char *where) {
  if (n < -2 || n > 2) {
    char what[100];
    snprintf(what, sizeof what, "a layer is a whole number from -2 to 2, and this is %d", n);
    mistake_(where, what);
  }
  int was = F->layer;
  F->layer = n;
  return was;
}
static __attribute__((unused)) void layer_ends_(int *was) { F->layer = *was; }
#define LAYER_(...) __attribute__((cleanup(layer_ends_), unused)) int layer_ = layer_begins_(__VA_ARGS__)

// ---- strokes that bend. In flow the spot has no place on its Course yet: there its s is free for spot.width
HERE_ Spot with_width_(const Spot *spot, float width) {
  Spot at = *spot;
  at.s = width;
  return at;
}
HERE_ void flows_(Course *w, Course is) { // what the film does not say stays as the engine gave it
  is.width = w->width;
  if (!(is.length > 0))
    is.length = w->length;
  *w = is;
}

// a ~> b from 1s to gone: what of b there is at the time x. If the ends are not in order, b comes at once
HERE_ float even_part_(float from, float to, float x) {
  return from < to ? clamp((x - from) / (to - from), 0, 1) : x < from ? 0 : 1;
}
HERE_ float soft_part_(float from, float to, float x) {
  return from < to ? smooth(from, to, x) : x < from ? 0 : 1;
}

HERE_ float at_least_(float x, float least) { return x > 0 ? x : least; } // 0 in a material: nothing is said
// ---- asking the engine
#if ONDA_ONCE != 2
#define path_at_ path_at
#define path_dir_ path_dir
#define ground_normal_ ground_normal
#else // the same as in engine/both/camera.onda and engine/land.c, but exactly
HERE_ float straight_(UNUSED_ float z) { return 0; } // for a path that says nothing of it
#ifndef PATH_X_
#define PATH_X_ straight_
#endif
#ifndef PATH_Y_
#define PATH_Y_ straight_
#endif
#ifndef HEIGHT_
#define HEIGHT_ film.ground.height
#endif
HERE_ V way_by_(float (*x)(float), float (*y)(float), float z) {
  return norm(v3((x(z + 4) - x(z - 4)) / 8, (y(z + 4) - y(z - 4)) / 8, 1));
}
HERE_ V place_by_(float (*x)(float), float (*y)(float), float z, float side, float up) {
  V way = way_by_(x, y, z), right = norm(v3(way.z, 0, -way.x));
  return v3(x(z) + right.x * side, y(z) + up, z + right.z * side);
}
HERE_ V normal_by_(float (*height)(float, float), float x, float z, float e) {
  return norm(v3(height(x - e, z) - height(x + e, z), 2 * e, height(x, z - e) - height(x, z + e)));
}
#define path_dir_(z) way_by_(PATH_X_, PATH_Y_, z)
#define path_at_(z, side, up) place_by_(PATH_X_, PATH_Y_, z, side, up)
#define ground_normal_(x, z, e) normal_by_(HEIGHT_, x, z, e)
#endif
HERE_ V to_camera_(V p) {
  V d = sub(placed_(p), dial_.cam.o);
  return v3(own_(dot(d, dial_.cam.R)), own_(dot(d, dial_.cam.U)), own_(dot(d, dial_.cam.F)));
}
#if ONDA_CHIP == 2
HERE_ bool seen_(V p, float r) { // as in_view() of the engine
  V q = to_camera_(p);
  float tx = dial_.cam.cx / dial_.cam.f, ty = dial_.cam.cy / dial_.cam.f;
  float rx = r * fmaxf(1.5f, sqrtf(1 + tx * tx)), ry = r * fmaxf(1.5f, sqrtf(1 + ty * ty));
  return q.z >= -r && fabsf(q.x) < q.z * tx + rx && fabsf(q.y) < q.z * ty + ry;
}
#else
HERE_ bool seen_(V p, float r) { return seen(F, placed_(p), r * size_()); }
#endif
#ifdef GROUND_INK_
HERE_ int no_kind_(UNUSED_ V p, UNUSED_ V n) { return GROUND_INK_; }
#endif
HERE_ bool seen_ever_(V p, float r) { return seen_ever(F, placed_(p), r * size_()); }
HERE_ float camera_near_(float x, float z) {
  V p = placed_(v3(x, 0, z));
  return own_(camera_near(F, p.x, p.z));
}
HERE_ float stroke_size_(V p) { return own_(stroke_size(F, placed_(p))); }
HERE_ int darker_(int tone) { return tone < 2 ? tone + 1 : 2; }
HERE_ L_O_Cell cells_(float size, float reach, int seed, const char *where) { // scatter(), as a list
  L_O_Cell all = {0};
  float x0 = 1e9, x1 = -1e9, z0 = 1e9, z1 = -1e9;
  if (size <= 0)
    mistake_(where, "cells need a size");
  for (int i = 0; F->plan && i < COUNT(F->plan->cam); i++) {
    V o = F->plan->cam[i].o;
    x0 = fminf(x0, o.x); x1 = fmaxf(x1, o.x);
    z0 = fminf(z0, o.z); z1 = fmaxf(z1, o.z);
  }
  if (x0 > x1)
    return all;
  if ((x1 - x0 + 2 * reach) / size * ((z1 - z0 + 2 * reach) / size) > 2e9f)
    mistake_(where, "these cells are too small: more than 2000000000 lie around the way of the camera");
  for (int b = floori((z0 - reach) / size); b <= floori((z1 + reach) / size); b++)
    for (int a = floori((x0 - reach) / size); a <= floori((x1 + reach) / size); a++) {
      float x = (a + rnd(a, b, seed)) * size, z = (b + rnd(a, b, seed + 1)) * size;
      float near = camera_near(F, x, z);
      if (near <= reach)
        add_L_O_Cell_(&all, (O_Cell){x, z, near, a, b}, where);
    }
  return all;
}

// ---- the finished picture. What is asked for in over waits, so that higher layers lie on top (engine/after.c);
// whoever looks at the picture gets it drawn first
void onda_draw_held(void);
float onda_metres_ahead(size_t pixel);
HERE_ void draw_line_(V a, V b, float width, V c, Pen pen) {
  if (size_() > 0)
    draw_line(F, placed_(a), placed_(b), width * size_(), c, pen);
}
HERE_ void draw_disc_(V p, float r, V c, float min) {
  if (size_() > 0)
    draw_disc(F, placed_(p), r * size_(), c, min);
}
HERE_ void draw_star_(V p, float size, V core, V glow) {
  if (size_() > 0)
    draw_star(F, placed_(p), size * size_(), core, glow);
}
HERE_ void draw_streaks_(int count, V c, float fade, float radius, float w, float h) {
  draw_streaks(F, (Streaks){count, fade, radius, w, h, c});
}
static V *before_; // what a pass reads while it writes the new picture
HERE_ size_t pixel_(int x, int y) {
  return (size_t)clamp_(y, 0, canvas.h - 1) * canvas.w + clamp_(x, 0, canvas.w - 1);
}
HERE_ V colour_at_(int x, int y) {
  if (!before_)
    onda_draw_held();
  return (before_ ? before_ : canvas.colour)[pixel_(x, y)];
}
HERE_ float distance_at_(int x, int y) { // powder lies in the way, too
  if (!before_)
    onda_draw_held();
  size_t i = pixel_(x, y);
  return canvas.near[i] > 0 ? onda_metres_ahead(i) : 1e9f;
}
HERE_ void run_pass_(V (*point)(int x, int y)) {
  static V *copy;
  onda_draw_held();
  size_t n = (size_t)canvas.w * canvas.h;
  if (!copy)
    copy = memory_(n * sizeof(V));
  before_ = memcpy(copy, canvas.colour, n * sizeof(V));
  for (int y = 0; y < canvas.h; y++)
    for (int x = 0; x < canvas.w; x++)
      canvas.colour[(size_t)y * canvas.w + x] = point(x, y);
  before_ = 0;
}
