// lathe.c: round bodies turned from a profile, for tests/engine.sh. Colours as in plain.h.
#include "onda.h"

enum { RED, YELLOW, BLUE }; // inks
enum { SKIN = GROUND + 1, CORE, SOFT, MARKS, SLOPE, CUT, RULER };
enum {
  BALL = 1,
  LUMP,
  SHELLS,
  CORES,
  PIPE,
  CUP,
  CORNER,
  BEND,
  TWICE,
  FLAT_SIDES,
  ROUND_SIDES,
  ON_AXIS,
  OFF_AXIS,
  ODD,
  SHRUNK,
  GONE,
  ROUND_IT,
  ALONG_IT,
  ELSEWHERE,
  POLE,
  MEASURED
};

static const Look looks[] = {
    {.ink = {[RED] = {{.9f, .1f, .1f}, {.9f, .1f, .1f}, {.4f, .05f, .4f}},
             [YELLOW] = {{.9f, .9f, .1f}, {.9f, .9f, .1f}, {.9f, .9f, .1f}},
             [BLUE] = {{.1f, .1f, .9f}, {.1f, .1f, .9f}, {.1f, .1f, .9f}}},
     .band = {{1, 1, 1}, {1, 1, 1}, {1, 1, 1}, {1, 1, 1}, {1, 1, 1}, {1, 1, 1}, {1, 1, 1}},
     .sun = {1, 1, 1},
     .haze = {1, 1, 1},
     .under = {1, 1, 1}},
};

static const V O = {0, 0, 0}, X = {1, 0, 0}, Y = {0, 1, 0}, Z = {0, 0, 1};

// ---- colours that show what lathe() has given -----------------------------------
static V paint_marks(const Frame *f, Spot *s) { return f->ink[s->jn > 0 ? RED : YELLOW][0]; }

static V paint_slope(const Frame *f, Spot *s) { // soft where the surface bends softly
  float k = .5f + .5f * dot(s->n, f->shot->id == FLAT_SIDES || f->shot->id == ROUND_SIDES ? X : Y);
  return v3(k, .1f, 1 - k);
}

// Bodies whose places are looked at, by Part.id. Strokes are measured on them as on the profile;
// where X Y Z make a body another size altogether, metres says how many a metre of it counts.
static const struct {
  V foot;
  float wide, high, metres; // how much X Z and Y stretch it
} measured[] = {
    {{-2.6f, -20, 0}, 1, 1, 1},       // a mast 40 m high, .4 m thick
    {{-.8f, -1.5f, 0}, 1.1f, .8f, 1}, // squashed
    {{1.6f, -1.5f, 0}, .9f, 3, 4},    // three times as high
};

// Red where Spot.local is what onda.h says: metres along the profile, and x / z the angle from X.
static V paint_ruler(const Frame *f, Spot *s) {
  V at = sub(s->p, measured[s->id].foot);
  float up = at.y / measured[s->id].high * measured[s->id].metres, angle = atan2f(at.z, at.x);
  if (angle < 0)
    angle += 6.2832f;
  int right = fabsf(s->local.y - up) < .02f && fabsf(s->local.x / s->local.z - angle) < .02f;
  return f->ink[right ? RED : BLUE][0];
}

#define PLAIN OWNLIGHT | EVEN | STEADY | NOEDGE | NOCREASE
#ifndef BALL_FLAGS // 0: a film without a LOCAL material
#define BALL_FLAGS LOCAL
#endif
static const Material materials[] = {
    [SKIN] = {"skin", RED, .gap = -1},
    [CORE] = {"core", BLUE, PLAIN, .gap = -1},
    [SOFT] = {"soft", RED, ROUND | BALL_FLAGS | OWNLIGHT, .nib = 60, .length = 4, .gap = -1,
              .paint = paint_marks},
    [MARKS] = {"marks", RED, OWNLIGHT, .nib = 60, .length = 4, .gap = -1, .paint = paint_marks},
    [SLOPE] = {"slope", RED, PLAIN, .gap = -1, .paint = paint_slope},
    [CUT] = {"cut", RED, PLAIN | FACETS, .gap = -1, .paint = paint_slope},
    [RULER] = {"ruler", RED, PLAIN, .gap = -1, .paint = paint_ruler},
};

// ---- bodies ---------------------------------------------------------------------
enum { ROWS = 24 };
static void ball_of(V profile[ROWS + 1], float r) { // as lump() goes: from the top down
  for (int j = 0; j <= ROWS; j++)
    profile[j] = v3(r * sinf(j * 3.1416f / ROWS), r * cosf(j * 3.1416f / ROWS), 0);
}

static V turn_by(V v, V axis, float a) {
  return add(add(mul(v, cosf(a)), mul(cross(axis, v), sinf(a))),
             mul(axis, dot(axis, v) * (1 - cosf(a))));
}

// Skins with a blue core close under them: wherever there is a crack, blue shows.
static void shells(Frame *f, int with_skins) {
  V axis = norm(v3(.5f, .6f, .62f)), way[3] = {X, Y, Z}, ball[ROWS + 1], tyre[13], inner[13];
  static const V can[] = {{0, -1.2f}, {1.2f, -1.2f}, {1.2f, 1.2f}, {0, 1.2f}},
                 stalk[] = {{0, -1.3f}, {.9f, -1.2f}, {.7f, 0, .3f}, {.5f, 1, .8f}, {0, 1.2f, 1}},
                 thin[] = {
                     {0, -1.2f}, {.75f, -1.1f}, {.55f, 0, .3f}, {.36f, .9f, .74f}, {0, 1, .8f}};
  for (int k = 0; k < 3; k++)
    way[k] = turn_by(way[k], axis, f->t * 6.2832f);
  V x = way[0], y = way[1], z = way[2], leans = add(y, mul(x, .4f));
  ball_of(ball, 1.5f);
  for (int i = 0; i < COUNT(tyre); i++) { // its last point is its first only to six digits
    float a = i * 6.2832f / 12;
    tyre[i] = v3(1.1f + .45f * cosf(a), .45f * sinf(a), 0);
    inner[i] = v3(1.1f + .38f * cosf(a), .38f * sinf(a), 0);
  }
  Part skin = {with_skins ? SKIN : CORE, GRAIN_X, 1}, core = {CORE, GRAIN_X, 2};
  V at[4] = {{-3.6f, 1.9f, 0}, {0, 1.9f, 0}, {3.6f, 1.9f, 0}, {-1.8f, -1.9f, 0}};
  lathe(f, at[0], x, y, z, ball, COUNT(ball), 24, skin);
  lathe(f, at[0], mul(x, .97f), mul(y, .97f), mul(z, .97f), ball, COUNT(ball), 24, core);
  lathe(f, at[1], x, y, z, can, COUNT(can), 24, skin);
  lathe(f, at[1], mul(x, .97f), mul(y, .97f), mul(z, .97f), can, COUNT(can), 24, core);
  lathe(f, at[2], x, y, z, tyre, COUNT(tyre), 24, skin);
  lathe(f, at[2], x, y, z, inner, COUNT(inner), 24, core);
  lathe(f, at[3], x, leans, mul(z, 1.3f), stalk, COUNT(stalk), 24, skin);
  lathe(f, at[3], x, leans, mul(z, 1.3f), thin, COUNT(thin), 24, core);
}

// Two beads and a disc. Their profiles also run along the axis, before, between and after them:
// that must change neither their shape nor the light on them. It does move strokes, see shrunk().
static void beads(Frame *f, int along_axis) {
  static const V two[] = {{0, -3},      {0, -2.6f}, {.9f, -2.3f}, {1.3f, -1.6f},
                          {.8f, -.5f},  {0, -.2f},  {0, .3f},     {1.4f, .6f},
                          {1.1f, 1.8f}, {0, 2.2f},  {1e-6f, 2.8f}},
                 disc[] = {{0, 0}, {0, 1}, {1, 1}};
  // seen from the side, and the disc aslant: a tip in the wrong place would show
  V at = {1.8f, 0, 0}, out = {.8f, -.6f, 0}, up = {.6f, .8f, 0};
  V there = {-2.5f, 0, 0}, lean = {0, .8f, -.6f}, side = {0, .6f, .8f};
  if (along_axis) {
    lathe(f, at, out, up, Z, two, COUNT(two), 24, (Part){SLOPE});
    lathe(f, there, X, lean, side, disc, COUNT(disc), 24, (Part){SLOPE});
  } else {
    lathe(f, at, out, up, Z, &two[1], 5, 24, (Part){SLOPE});
    lathe(f, at, out, up, Z, &two[6], 4, 24, (Part){SLOPE});
    lathe(f, there, X, lean, side, &disc[1], 2, 24, (Part){SLOPE});
  }
}

// What a film may ask for while a body grows from nothing or is squashed flat, and the fewest and
// the most sides.
static void odd(Frame *f) {
  static const V can[] = {{0, -1}, {1, -1}, {1, 1}, {0, 1}}, needle[] = {{0, -2}, {0, 2}},
                 one_place[] = {{1, 1}, {1, 1}, {1, 1}}, nothing[3];
  const Part part = {SKIN};
  lathe(f, v3(-4.5f, 0, 0), X, Y, Z, can, COUNT(can), 3, part);
  lathe(f, v3(-1.5f, 0, 0), X, Y, Z, can, COUNT(can), 1000, part);
  lathe(f, v3(1.5f, 0, 0), X, Y, O, can, COUNT(can), 24, part); // a square
  lathe(f, v3(4.5f, 0, 0), O, Y, Z, can, COUNT(can), 24, part); // the same, seen from its edge
  lathe(f, O, X, O, Z, can, COUNT(can), 24, part);
  lathe(f, O, O, O, O, can, COUNT(can), 24, part);
  lathe(f, O, X, Y, Z, needle, COUNT(needle), 24, part);
  lathe(f, O, X, Y, Z, one_place, COUNT(one_place), 24, part);
  lathe(f, O, X, Y, Z, nothing, COUNT(nothing), 24, part);
}

// A plate with a thin foot behind it, and a can pressed flat. When foot and depth are gone
// altogether, strokes must lie where they lay just before. So metres along the axis count as well.
static void shrunk(Frame *f, int gone) {
  float r = gone ? 0 : 1e-4f, deep = gone ? 0 : 1e-12f;
  const V plate[] = {{r, -1.3f}, {r, 0}, {0, 0}, {2, 0}},
          can[] = {{0, -1.5f}, {1.5f, -1.5f}, {1.5f, 1.5f}, {0, 1.5f}};
  lathe(f, v3(-2.5f, 0, 0), X, mul(Z, -1), Y, plate, COUNT(plate), 32, (Part){MARKS});
  lathe(f, v3(2.5f, 0, 0), X, Y, mul(Z, deep), can, COUNT(can), 32, (Part){MARKS});
}

// Where the camera looks, and where the body is.
static V middle(const Frame *f) { return f->shot->id == ELSEWHERE ? v3(130, 41, -77) : O; }

// One body for each of the other shots. A quarter turn makes X look away from the camera, so that
// the ends of the strokes meet at the back.
static const V pipe[] = {{2, 0}, {2, 3}}, cup[] = {{2, 0}, {2, 3}, {0, 3}},
               disc[] = {{0, 0}, {3, 0}}, corner[] = {{1.5f, -3}, {1.5f, -1}, {0, -1}},
               roll[] = {{2, -4}, {2, 4}},
               bend[] = {{1.5f, -3}, {1.5f, 0}, {.5f, 1.2f}}, // by 39.8 degrees
    twice[] = {{1.5f, -3}, {1.5f, 0}, {1.5f, 0}, {.5f, 1.2f}};
static const struct {
  const V *profile;
  int n, around;
  V X, Y, Z;
  Part part;
} body[] = {
    [PIPE] = {pipe, COUNT(pipe), 24, {1, 0, 0}, {0, 0, 1}, {0, 1, 0}, {SKIN}},
    [CUP] = {cup, COUNT(cup), 24, {1, 0, 0}, {0, 0, 1}, {0, 1, 0}, {SKIN}},
    [CORNER] = {corner, COUNT(corner), 24, {1, 0, 0}, {0, 1, 0}, {0, 0, 1}, {SLOPE}},
    [BEND] = {bend, COUNT(bend), 24, {1, 0, 0}, {0, 1, 0}, {0, 0, 1}, {SLOPE}},
    [TWICE] = {twice, COUNT(twice), 24, {1, 0, 0}, {0, 1, 0}, {0, 0, 1}, {SLOPE}},
    [FLAT_SIDES] = {roll, COUNT(roll), 6, {1, 0, 0}, {0, 1, 0}, {0, 0, 1}, {CUT}},
    [ROUND_SIDES] = {roll, COUNT(roll), 6, {1, 0, 0}, {0, 1, 0}, {0, 0, 1}, {SLOPE}},
    [ROUND_IT] = {roll, COUNT(roll), 32, {0, 0, 1}, {0, 1, 0}, {-1, 0, 0}, {MARKS, GRAIN_X}},
    [ALONG_IT] = {roll, COUNT(roll), 32, {0, 0, 1}, {0, 1, 0}, {-1, 0, 0}, {MARKS, GRAIN_Y}},
    [ELSEWHERE] = {roll, COUNT(roll), 32, {0, 0, 1}, {0, 1, 0}, {-1, 0, 0}, {MARKS, GRAIN_Y}},
    [POLE] = {disc, COUNT(disc), 48, {1, 0, 0}, {0, 0, -1}, {0, 1, 0}, {MARKS, GRAIN_Y}},
};

// Three bodies that paint_ruler() knows.
static void measures(Frame *f) {
  static const V mast[] = {{.2f, 0}, {.2f, 40}}, drum[] = {{.8f, 0}, {.8f, 3}},
                 unit[] = {{1, 0}, {1, 1}};
  static const struct {
    const V *profile;
    int around;
  } made[] = {{mast, 12}, {drum, 48}, {unit, 48}};
  for (int i = 0; i < COUNT(measured); i++)
    lathe(f, measured[i].foot, mul(X, measured[i].wide), mul(Y, measured[i].high),
          mul(Z, measured[i].wide), made[i].profile, 2, made[i].around, (Part){RULER, .id = i});
}

static void world(Frame *f) {
  int id = f->shot->id;
  V ball[ROWS + 1];
  ball_of(ball, 3);
  if (id == BALL)
    lathe(f, O, X, Y, Z, ball, COUNT(ball), 32, (Part){SOFT, .id = 1});
  else if (id == LUMP)
    lump(f, O, 3, 1, 0, 1, 0, Y, 32, ROWS, (Part){SOFT, .id = 1});
  else if (id == SHELLS || id == CORES)
    shells(f, id == SHELLS);
  else if (id == ON_AXIS || id == OFF_AXIS)
    beads(f, id == ON_AXIS);
  else if (id == ODD)
    odd(f);
  else if (id == SHRUNK || id == GONE)
    shrunk(f, id == GONE);
  else if (id == MEASURED)
    measures(f);
  else
    lathe(f, middle(f), body[id].X, body[id].Y, body[id].Z, body[id].profile, body[id].n,
          body[id].around, body[id].part);
}

static void scene(Frame *f) { // 21.7 pixels to the metre at the middle, in a picture 180 high
  f->sun = norm(v3(-.5f, .6f, -.4f));
  f->shadows = 0;
  camera(f, add(middle(f), v3(0, 0, -10)), middle(f), 45, 0, 0);
}

static const Shot shots[] = {
    {1, scene, "a ball", .id = BALL},
    {1, scene, "the same by lump()", .id = LUMP},
    {1, scene, "shells", .id = SHELLS},
    {1, scene, "their cores", .id = CORES},
    {1, scene, "a pipe seen through", .id = PIPE},
    {1, scene, "a cup seen from above", .id = CUP},
    {1, scene, "a corner", .id = CORNER},
    {1, scene, "a bend", .id = BEND},
    {1, scene, "a point twice", .id = TWICE},
    {1, scene, "flat sides", .id = FLAT_SIDES},
    {1, scene, "the same six, round", .id = ROUND_SIDES},
    {1, scene, "profiles along the axis", .id = ON_AXIS},
    {1, scene, "the same without that", .id = OFF_AXIS},
    {1, scene, "flat, empty, many sides", .id = ODD},
    {1, scene, "a foot and a depth of nearly 0", .id = SHRUNK},
    {1, scene, "both 0", .id = GONE},
    {1, scene, "strokes round it", .id = ROUND_IT},
    {1, scene, "strokes along it", .id = ALONG_IT},
    {1, scene, "the same elsewhere", .id = ELSEWHERE},
    {1, scene, "strokes at a pole", .id = POLE},
    {1, scene, "places on it", .id = MEASURED},
};

const Film film = {
    .shots = shots,
    .n_shots = COUNT(shots),
    .looks = looks,
    .n_looks = COUNT(looks),
    .materials = materials,
    .n_materials = COUNT(materials),
    .haze = {.most = -1},
    .world = world,
};
