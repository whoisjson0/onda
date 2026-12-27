// checks.c: one small scene for each thing that tests/engine.sh looks at.
#include "plain.h"

enum {
  STILL_LINE = 1,
  SUN_MOVES,
  WIDE,
  PAN,
  SMALL_MOVER,
  SMALL_STILL,
  FADING,
  SUN_UNIT,
  SUN_LONG,
  DOWN,
  UP,
  OVERHEAD,
  HIDES,
  GROUND_SHAPE,
  HAZE_NEAR,
  DEEP,
  CLIMB,
  SUNLINE,
  STANDS,
  SIDEWAYS,
  FOCUS,
  SMALL_POWDER,
  INSIDE_A,
  INSIDE_B,
  OWN_LIGHT,
  AIMED_BEFORE,
  AIMED_AFTER,
  CLOUDS,
  TINTS,
  LOOK_HIGH,
  FLARE_BEHIND,
  ZERO_LINE,
  FLAT_BOX,
  SIDEWAYS_RUN,
  PAPER,
  DISC_UNIT,
  DISC_SHORT,
  EVEN_WALL,
  ROUND_EDGE,
  SQUARE,
  LINE_BEHIND,
  LINE_ON,
  LOW_SUN,
  LOW_SUN_LIT,
  STUCK_HERE,
  STUCK_THERE,
  SAME_SEED,
  OTHER_SEED,
  FOG,
  FOG_OFF,
  CABLE,
  SLAT,
  LONG_WALL,
  WALL_PLACES,
  WALL_STROKES,
  WALL_NOISES,
  GREAT_SQUARE,
  UNDERFOOT,
  ONE_PIECE,
  IN_PIECES,
  HASHED_TREE,
  THIRD_SECOND,
  NEXT,
  SUN_STEPS,
  FAR_ENDS,
  GREAT_DISC,
  SUNLINE_ROUGH,
  CLOUDS_GO,
  RINGS_STAY,
  STARS_TURN,
  STARS_CLOSE,
  STARS_BEHIND,
  HIDES_MADE
};
static int id(const Frame *f) { return f->shot->id; }

static float height(float x, float z) {
  if (x > 30000)
    return -1800;                                    // DEEP
  return x < -30000 ? 1500 * smooth(0, 3000, z) : 0; // CLIMB
}

static void line_across(Frame *f, float y, Pen pen) {
  line(f, v3(-6, y, 0), v3(6, y, 0), .5f, v3(.9f, .1f, .1f), pen);
}

// ---- still things ----
static void house(Frame *f, float x) {
  int group = group_begin(f);
  block(f, v3(x, 2, 0), 1.5f, 2, 1.5f, POST);
  quad(f, v3(x - 1, 5, -1), v3(x + 1, 5, -1), v3(x + 1, 7, -1), v3(x - 1, 7, -1), v3(0, 0, -1),
       (Part){GLAD, GRAIN_Y, 2});
  group_end(f, group, x, 0);
}

static void ring_post(Frame *f, float angle) {
  V p = v3(30 * sinf(angle), 3, 30 * cosf(angle));
  if (seen_ever(f, p, 3))
    block(f, p, .6f, 3, .6f, LAMP);
}

static void scenery(Frame *f) {
  int i = id(f);
  if (i == STILL_LINE)
    line_across(f, 3, (Pen){0});
  if (i == SUN_MOVES)
    for (int k = 0; k < 5; k++)
      block(f, v3(-10 + 5 * k, 3, 0), 1, 3, 1, POST);
  if (i == PAN)
    for (int k = 0; k < 60; k++)
      ring_post(f, k * 6.2832f / 60);
  if (i == SMALL_STILL)
    block(f, v3(0, .15f, 0), .1f, .15f, .1f, POST);
  if (i == HIDES) {
    house(f, -4);
    house(f, 4);
  }
  if (i == HAZE_NEAR)
    block(f, v3(0, 5, 3000), 5, 5, 5, POST);
  if (i == SUNLINE || i == SUNLINE_ROUGH)
    block(f, v3(0, 20, 60), 30, 20, 1, POST);
  if (i == SIDEWAYS_RUN)
    for (int k = 0; k < 80; k++)
      if (seen_ever(f, v3(2.f * k, 1, 0), 1))
        block(f, v3(2.f * k, 1, 0), .4f, 1, .4f, POST);
  if (i == LONG_WALL)
    line(f, v3(110, 8, 0), v3(-10, 8, 0), .15f, v3(.9f, .1f, .1f), (Pen){0});
  if (i == ONE_PIECE)
    block(f, v3(-200, 5, 200), 200, .2f, 200, POST);
  if (i == IN_PIECES)
    for (int k = 0; k < 400; k++)
      block(f, v3(-10 - 20 * (k % 20), 5, 10 + 20 * (k / 20)), 10, .2f, 10, POST);
}

static void casters(Frame *f) { // a wall that is somewhere else in each frame
  if (id(f) == SUN_STEPS)
    block(f, v3(12 * f->t - 3 + len(f->velocity), 2, -8), 2, 2, .2f, POST);
}

// ---- things drawn every frame ----
static int left(float x, float z) { return x < 0; }

static V from_there(const Frame *f, V p) { // .7 radians round y, and moved
  const float c = .76484f, s = .64422f;
  if (id(f) != STUCK_THERE && id(f) != SLAT)
    return p;
  return v3(c * p.x + s * p.z + 7.3f, p.y, c * p.z - s * p.x - 3.1f);
}

static void world(Frame *f) {
  const V red = v3(.9f, .1f, .1f);
  int i = id(f);
  if (i == SMALL_MOVER)
    block(f, v3(0, .15f, 0), .1f, .15f, .1f, MOVER);
  if (i == FADING)
    for (int k = 0; k <= 4; k++)
      line(f, v3(-8 + 4 * k, 0, 0), v3(-8 + 4 * k, 6, 0), .8f, red, (Pen){.fade = k * .25f});
  if (i == DOWN)
    block(f, v3(3, .1f, 6), 1, .1f, 1, POST); // to the right and up
  if (i == UP)
    block(f, v3(6, 30, -10), 1, 1, 1, LAMP);
  if (i == OVERHEAD)
    block(f, v3(0, 3, 0), 3, .1f, 3, MOVER);
  if (i == HIDES && f->t >= 1 && f->t < 2)
    hide_groups(f, left);
  if (i == HIDES_MADE) {
    int group = group_begin(f);
    block(f, v3(-4 + f->t, 2, 0), 1.5f, 2, 1.5f, POST);
    group_end(f, group, -4, 0);
    block(f, v3(5, 2, 0), 1.5f, 2, 1.5f, GLAD);
    if (f->t < 1)
      hide_groups(f, left);
  }
  if (i == GROUND_SHAPE)
    block(f, v3(-4, 9, 0), 3, 2, 2, GROUND);
  if (i == STANDS || i == SIDEWAYS)
    block(f, v3(0, 4, 0), 1.5f, 3, 1.5f, POST);
  if (i == SMALL_POWDER)
    for (int k = 0; k < 9; k++)
      powder(f, v3(-1 + .25f * k, .3f, 0), .1f, 1, k, 0);
  if (i == INSIDE_A || i == INSIDE_B) {
    block(f, v3(0, -.1f, 0), 6, .1f, 6, POST);
    block(f, v3(0, 2, 0), .7f, 1, .7f, MOVER);
  }
  if (i == OWN_LIGHT)
    block(f, v3(0, 2, 0), 2, 2, 2, LAMP);
  if (i == AIMED_BEFORE || i == AIMED_AFTER)
    block(f, v3(0, 2, 0), 1, 2, 1, MOVER);
  if (i == TINTS)
    block(f, v3(0, 3, 0), 3, 3, 3, GLAD);
  if (i == ZERO_LINE)
    for (int k = 0; k < 3; k++)
      line(f, v3(4 * k - 4, 3, 0), v3(4 * k - 4, 3, 0), .5f, red, (Pen){.min = 20, .taper = k});
  if (i == FOG || i == FOG_OFF)
    block(f, v3(0, 3, 0), 3, 3, 3, POST);
  if (i >= STUCK_HERE && i <= OTHER_SEED) {
    V o = from_there(f, v3(0, 0, 0)), x = sub(from_there(f, v3(1, 0, 0)), o),
      z = sub(from_there(f, v3(0, 0, 1)), o);
    box(f, from_there(f, v3(0, 3, 0)), mul(x, 5), v3(0, 3, 0), mul(z, 3),
        (Part){i == SAME_SEED ? AS_STUCK : i == OTHER_SEED ? NOT_AS_STUCK : STUCK, GRAIN_X, 1});
    box(f, from_there(f, v3(-3, 7, -5)), x, v3(0, .2f, 0), z, (Part){MOVER, .id = 1});
  }
  if (i == SLAT) // 200 m long and 14 cm thick, and not along an axis; only its front is seen
    box(f, from_there(f, v3(0, 3, -6)), v3(76.484f, 0, -64.422f), v3(0, .07f, 0),
        v3(.0451f, 0, .0535f), (Part){STROKE_PROBE, GRAIN_X, .id = ON_SLAT});
  if (i == LINE_BEHIND || i == LINE_ON) {
    block(f, v3(0, 3, 0), 6, 3, .1f, LAMP);
    float z = i == LINE_ON ? -.1f : 1;
    line(f, v3(-5, 3, z), v3(5, 3, z), .15f, v3(.1f, .1f, .9f), (Pen){.min = 2});
    if (i == LINE_ON)
      line(f, v3(-5, 0, -4), v3(5, 0, -4), .15f, v3(.1f, .1f, .9f), (Pen){.min = 2});
  }
  if (i == SQUARE) // its diagonal runs through the middles of pixels; behind it is only white
    for (int k = 0; k < 2; k++) {
      float r = k ? 5 : 6 + f->t;
      quad(f, v3(-r, 2 - k, -r), v3(r, 2 - k, -r), v3(r, 2 - k, r), v3(-r, 2 - k, r), v3(0, 1, 0),
           (Part){k ? GLAD : LAMP, .id = 1});
    }
  if (i == ROUND_EDGE)
    lump(f, v3(0, 60, 0), 5, 1, 0, 1, 0, v3(0, 1, 0), 8, 6, (Part){POST, .id = 1});
  if (i == CABLE) // 200 m long and 6 cm thick
    box(f, v3(0, 3.6f, -18), v3(100, 0, 0), v3(0, .03f, 0), v3(0, 0, .03f),
        (Part){PROBE, .id = ON_THING});
  if (i == LONG_WALL)
    block(f, v3(50, 2, 0), 60, 2, .2f, MOVER);
  if (i == HASHED_TREE)
    tree(f, v3(0, 0, 0), 8, 1234567890, 9, (Part){LAMP, .id = 1});
  if (i == THIRD_SECOND)
    block(f, v3(0, 3, 0), 3, 3, 3, LAMP);
  if (i >= WALL_PLACES && i <= WALL_NOISES)
    quad(f, v3(-20, 40, 0), v3(20, 40, 0), v3(20, 80, 0), v3(-20, 80, 0), v3(0, 0, -1),
         (Part){PROBE, .id = IN_PIXEL + i - WALL_PLACES});
  if (i == GREAT_SQUARE || i == UNDERFOOT) { // the land lies far below it
    const V o = v3(40000, 0, 0), x = v3(9000, 0, 0), z = v3(0, 0, 9000);
    quad(f, sub(o, add(x, z)), sub(add(o, x), z), add(o, add(x, z)), sub(add(o, z), x),
         v3(0, 1, 0), (Part){i == UNDERFOOT ? FLAT : PROBE, .id = AT_ZERO});
  }
  if (i == EVEN_WALL)
    block(f, v3(0, 4, 0), 6, 4, .1f, FLAT);
  if (i == FLAT_BOX)
    box(f, v3(0, 3, 0), v3(3, 0, 0), v3(0, 2, 0), v3(0, 0, 0), (Part){POST, GRAIN_Y, 1});
}

static void over(Frame *f) {
  const V red = v3(.9f, .1f, .1f);
  if (id(f) == GREAT_DISC)
    draw_disc(f, v3(0, 4, 0), 100, red, 0);
  if (id(f) == FAR_ENDS) { // billions of pixels to the side
    draw_line(f, v3(-1e7f, 3.9f, -19.7f), v3(1e7f, 4, -19.7f), .1f, red, (Pen){0});
    draw_disc(f, v3(1e7f, 4, -19.7f), .1f, red, 0);
  }
}

// ---- the shots ----
static void plain(Frame *f) { view(f); }

static void near_by(Frame *f) { // a scene for something the size of a squirrel
  view(f);
  camera(f, v3(0, 1.5f, -2.5f), v3(0, .1f, 0), 30, 0, 0);
  f->shadow_size = 5;
}

static void sun_moves(Frame *f) { // by one degree each second
  view(f);
  camera(f, v3(0, 9, -40), v3(0, 2, 0), 40, 0, 0);
  float a = (f->t - 1.5f) * .01745f;
  f->sun = norm(v3(-.5f * cosf(a) - .4f * sinf(a), .6f, -.4f * cosf(a) + .5f * sinf(a)));
}

static void wide(Frame *f) {
  view(f);
  camera(f, v3(5, 4, -8), v3(5, 2, 0), 90, 0, 0);
}

static void pan(Frame *f) {
  view(f);
  float a = 6.2832f * f->u;
  camera(f, v3(0, 6, 0), v3(30 * sinf(a), 3, 30 * cosf(a)), 14, 0, 0);
}

static void long_sun(Frame *f) {
  view(f);
  f->sun = mul(f->sun, id(f) == SUN_LONG ? 90 : 1);
}

static void down(Frame *f) {
  view(f);
  camera(f, v3(0, 30, 0), v3(0, 0, 0), 45, 0, .3f);
}

static void up(Frame *f) {
  view(f);
  camera(f, v3(0, 2, 0), v3(0, 40, 0), 60, 0, 0);
}

static void overhead(Frame *f) {
  view(f);
  f->sun = v3(0, 1, 0);
}

static void approach(Frame *f) { // from 3 km away
  view(f);
  float z = 2960 * smooth(0, .9f, f->u);
  camera(f, v3(0, 8, z), v3(0, 5, z + 40), 45, 0, 0);
}

static void deep(Frame *f) {
  view(f);
  camera(f, v3(40000, -1780, 0), v3(40000, -1790, 40), 45, 0, 0);
}

static void climb(Frame *f) {
  view(f);
  float z = 3000 * f->u, y = height(-40000, z) + 30;
  camera(f, v3(-40000, y, z), v3(-40000, y - 30, z + 30), 45, 0, 0);
}

static void sunline(Frame *f) {
  view(f);
  camera(f, v3(0, 20, -20), v3(0, 20, 60), 30, 0, 0);
  f->sun = norm(v3(-.7f, .6f, -.4f)); // so flat that the wall below the line is in full shade
  f->sunline = 20;
  if (id(f) == SUNLINE_ROUGH)
    f->sunline_rough = 1e-9f;
}

static void rush(Frame *f) {
  view(f);
  camera(f, v3(0, 5, -20), v3(0, 5, 0), 45, 0, 0);
  if (id(f) == SIDEWAYS)
    f->velocity = v3(60, 0, 0);
}

static void sideways_run(Frame *f) {
  view(f);
  camera(f, v3(75 * f->t, 1.5f, -3), v3(75 * f->t, 1, 0), 45, 0, 0);
}

static void focus(Frame *f) {
  view(f);
  f->focus.amount = 1;
  f->focus.c = v3(.9f, .1f, .1f);
}

static void lit_from_behind(Frame *f) {
  view(f);
  f->sun = norm(v3(.5f, .6f, .6f));
}

static void inside(Frame *f) {
  view(f);
  f->inside = 1;
  if (id(f) == INSIDE_B)
    f->sun = norm(v3(.9f, .4f, -.4f));
}

static void aimed(Frame *f) {
  const V elsewhere = v3(2000, 0, 0);
  if (id(f) == AIMED_BEFORE)
    f->shadow_at = elsewhere;
  view(f);
  if (id(f) == AIMED_AFTER)
    f->shadow_at = elsewhere;
}

static void clouds(Frame *f) {
  view(f);
  camera(f, v3(0, 4, -20), v3(0, 16, 0), 60, 0, 0);
  f->sky.clouds = 1;
}

static void look_high(Frame *f) {
  view(f);
  use_look(f, 7);
}

static void flare_behind(Frame *f) {
  view(f);
  f->flare.at = v3(3, 2, -60);
  f->flare.core = f->flare.warm = v3(.9f, .1f, .1f);
  f->flare.size = 1;
}

static void paper(Frame *f) { // the flash hides all the rest
  view(f);
  f->flash.on = 1;
  f->flash.dark = f->flash.mid = f->flash.light = v3(.5f, .5f, .5f);
}

static void fog(Frame *f) {
  view(f);
  if (id(f) == FOG)
    f->fog = (Haze){.near = 2, .far = 15, .most = 1};
}

static void stuck(Frame *f) { // the same thing from another side of the world
  view(f);
  camera(f, from_there(f, v3(0, 3, -9)), from_there(f, v3(0, 3, 0)), 45, 0, 0);
  f->sun = sub(from_there(f, f->sun), from_there(f, v3(0, 0, 0)));
}

static void low_sun(Frame *f) {
  view(f);
  f->sun = norm(v3(-.9f, .2f, -.4f));
  f->ink[GRASS][1] = v3(.9f, .9f, .1f); // half is yellow here
  if (id(f) == LOW_SUN_LIT)
    f->lit_from = .1f;
}

static void straight(Frame *f) {
  view(f);
  camera(f, v3(0, 30, 0), v3(0, 0, 0), 45, 0, 0);
}

static void round_edge(Frame *f) { // the sun shines from the right: the right edge is lit
  view(f);
  camera(f, v3(0, 60, -14), v3(0, 60, 0), 45, 0, 0);
  f->sun = v3(1, .05f, 0);
}

static void sun_disc(Frame *f) { // the camera looks at it
  view(f);
  V to = norm(v3(.62f, .2f, .78f));
  camera(f, v3(0, 30, 0), add(v3(0, 30, 0), to), 30, 0, 0);
  f->sky.disc_size = .048f;
  f->sky.disc = v3(1, 0, 0);
  f->sun = mul(to, id(f) == DISC_SHORT ? .9995f : 1);
}

static void at_wall(Frame *f) {
  view(f);
  camera(f, v3(0, 60, -20), v3(0, 60, 0), 45, 0, 0);
}

static void on_square(Frame *f) { // which is so large that all its corners are out of the picture
  view(f);
  float a = 6.2832f * f->u;
  V o = v3(40000 + 3 * f->u, id(f) == GREAT_SQUARE ? 300 : 1.7f, 2 * f->u);
  camera(f, o, add(o, v3(cosf(a), -.7f, sinf(a))), 60, 0, 0);
  f->fog.most = -1;
}

static void roof_corner(Frame *f) { // where the shadow of a roof of 400 m ends
  view(f);
  camera(f, v3(20, 25, -20), v3(4, 0, 4), 45, 0, 0);
}

static void from_behind(Frame *f) {
  view(f);
  f->sun = norm(v3(.5f, .6f, .6f));
  f->shadow_size = 20;
}

static void sun_steps(Frame *f) {
  view(f);
  f->sun = norm(v3(.5f, .6f, f->t < .25f ? .6f : .5f));
  f->velocity = v3(0, 0, 5);
}

// Another picture in each half second, after which edges are drawn alike again.
static void moving_sky(Frame *f) {
  const float quarter = 1.5708f, later = 6.2832f * (1 << 20) + 1.5f; // a million turns, exactly
  const struct { float at, up, degrees, drift, turn; } pictures[][5] = {
      {{1.6f, .6f, 45}, {1.6f + quarter, .6f, 45, quarter}, {1.6f, .6f, 45, 6.2832f},
       {1.6f + 1.5f, .6f, 45, later}, {1.6f, .6f, 45, quarter}},
      {{.6f, .5f, 45}, {.6f, .5f, 45, 2}, {.6f, .5f, 45, 5}, {.6f, .5f, 45, 3}, {.6f, .5f, 45, 4}},
      {{1.6f, .5f, 6}, {1.6f + quarter, .5f, 6, 0, quarter}, {1.6f, .5f, 6, 2, 0},
       {1.6f + 1.5f, .5f, 6, 0, later}, {1.6f, .5f, 6, 0, quarter}},
      // the last column of cells, which is not a whole one, is about 3.1344
      {{3.1344f, .507f, 6}, {3.1344f, .507f, 6, 0, 6.2832f}, {4.1344f, .507f, 6, 0, 1},
       {3.1344f, .507f, 6, 0, 6.2831853f}, {2.1344f, .507f, 6, 0, -1}},
  }, now = pictures[id(f) - CLOUDS_GO][(int)(f->u * 5)];
  const V black = v3(0, 0, 0), red = v3(.9f, .1f, .1f), blue = v3(.1f, .1f, .9f);
  float level = cosf(now.up);
  V from = v3(0, 4, 0), to = v3(sinf(now.at) * level, sinf(now.up), cosf(now.at) * level);
  view(f);
  camera(f, from, add(from, to), now.degrees, 0, 0);
  f->sun = id(f) == RINGS_STAY ? to : v3(0, 1, 0);
  f->sky.drift = now.drift;
  f->sky.turn = now.turn;
  f->sky.clouds = id(f) < STARS_TURN;
  f->sky.cloud[0] = f->haze; // yellow
  f->sky.cloud[1] = v3(.1f, .9f, .1f);
  f->sky.stars = id(f) >= STARS_TURN;
  for (int i = 0; i < 7; i++)
    f->sky.band[i] = f->sky.stars ? black : id(f) == RINGS_STAY ? v3(1, 1, 1) : i % 2 ? red : blue;
  if (f->sky.stars)
    f->under = black;
  if (id(f) == RINGS_STAY) {
    f->sky.disc = blue;
    f->sky.ring[0].size = .11f; // no cloud comes that near
    f->sky.ring[0].amount = 1;
    f->sky.ring[0].c = red;
  }
}

static void stars_behind(Frame *f) { // all of it, then without stars, then without what hides them
  const int part = f->u * 5;
  const float at = 4;
  const V black = v3(0, 0, 0), from = v3(0, 4, 0);
  view(f);
  f->sun = v3(sinf(at), .55f, cosf(at));
  camera(f, from, add(from, v3(sinf(at + .16f), .62f, cosf(at + .16f))), 14, 0, 0);
  f->under = black;
  for (int i = 0; i < 7; i++)
    f->sky.band[i] = black;
  f->sky.stars = part != 1;
  f->sky.clouds = part != 2;
  f->sky.cloud[0] = f->sky.cloud[1] = f->haze; // yellow
  f->sky.disc = v3(.9f, .1f, .1f);
  f->sky.disc_size = part == 2 ? -1 : .1f;
}

static const Shot shots[] = {
    {2, plain, "plain", .id = 100},
    {2, plain, "still line", .id = STILL_LINE},
    {3, sun_moves, "sun moves", .id = SUN_MOVES},
    {2, wide, "wide lens", .id = WIDE},
    {2, pan, "pan", .id = PAN},
    {2, near_by, "small mover", .id = SMALL_MOVER},
    {2, near_by, "small still thing", .id = SMALL_STILL},
    {2, near_by, "small powder", .id = SMALL_POWDER},
    {2, plain, "fades", .id = FADING},
    {2, long_sun, "sun of length 1", .id = SUN_UNIT},
    {2, long_sun, "sun of length 90", .id = SUN_LONG},
    {2, down, "straight down", .id = DOWN},
    {2, up, "straight up", .id = UP},
    {2, overhead, "sun overhead", .id = OVERHEAD},
    {3, plain, "groups", .id = HIDES},
    {2, plain, "groups made every frame", .id = HIDES_MADE},
    {2, plain, "ground shape", .id = GROUND_SHAPE},
    {4, approach, "approach", .id = HAZE_NEAR},
    {2, deep, "deep", .id = DEEP},
    {4, climb, "climb", .id = CLIMB},
    {2, sunline, "sunline", .id = SUNLINE},
    {2, rush, "stands", .id = STANDS},
    {2, rush, "sideways", .id = SIDEWAYS},
    {2, sideways_run, "sideways run", .id = SIDEWAYS_RUN},
    {2, focus, "focus", .id = FOCUS},
    {2, inside, "inside", .id = INSIDE_A},
    {2, inside, "inside, other sun", .id = INSIDE_B},
    {2, lit_from_behind, "own light", .id = OWN_LIGHT},
    {2, aimed, "shadow_at before camera()", .id = AIMED_BEFORE},
    {2, aimed, "shadow_at after camera()", .id = AIMED_AFTER},
    {2, clouds, "clouds", .id = CLOUDS},
    {2, plain, "tints", .id = TINTS},
    {2, look_high, "look too high", .id = LOOK_HIGH},
    {2, flare_behind, "flare behind", .id = FLARE_BEHIND},
    {2, plain, "zero line", .id = ZERO_LINE},
    {2, plain, "flat box", .id = FLAT_BOX},
    {2, paper, "paper", .id = PAPER},
    {2, sun_disc, "sun of length 1", .id = DISC_UNIT},
    {2, sun_disc, "sun a little shorter", .id = DISC_SHORT},
    {2, plain, "even wall", .id = EVEN_WALL},
    {2, round_edge, "round thing", .id = ROUND_EDGE},
    {2, straight, "square seen straight", .id = SQUARE},
    {2, plain, "line behind a wall", .id = LINE_BEHIND},
    {2, plain, "line on a wall and on the ground", .id = LINE_ON},
    {2, low_sun, "low sun", .id = LOW_SUN},
    {2, low_sun, "low sun, land lit", .id = LOW_SUN_LIT},
    {2, stuck, "stuck strokes", .id = STUCK_HERE},
    {2, stuck, "stuck strokes, all turned and moved", .id = STUCK_THERE},
    {2, stuck, "another material with their seed", .id = SAME_SEED},
    {2, stuck, "and one with its own", .id = OTHER_SEED},
    {2, fog, "fog", .id = FOG},
    {2, fog, "no fog", .id = FOG_OFF},
    {2, plain, "cable", .id = CABLE},
    {2, stuck, "slat", .id = SLAT},
    {2, from_behind, "long wall", .id = LONG_WALL},
    {2, at_wall, "the places a paint is given", .id = WALL_PLACES},
    {2, at_wall, "a paint without strokes", .id = WALL_STROKES},
    {2, at_wall, "noise far out", .id = WALL_NOISES},
    {2, on_square, "square of 18 km", .id = GREAT_SQUARE},
    {2, on_square, "just above that square", .id = UNDERFOOT},
    {2, roof_corner, "great roof in one piece", .id = ONE_PIECE},
    {2, roof_corner, "great roof in pieces", .id = IN_PIECES},
    {2, plain, "tree with a large seed", .id = HASHED_TREE},
    {.35f, plain, "a third of a second", .id = THIRD_SECOND}, // 8.4 frames at 24 a second
    {2, plain, "the shot after it", .id = NEXT},
    {.5f, sun_steps, "sun in steps", .id = SUN_STEPS},
    {.1f, plain, "ends far away", .id = FAR_ENDS},
    {2, plain, "disc larger than the picture", .id = GREAT_DISC},
    {2, sunline, "sunline as rough as can be", .id = SUNLINE_ROUGH},
    {2.5f, moving_sky, "clouds that go round", .id = CLOUDS_GO},
    {2.5f, moving_sky, "a ring round the sun", .id = RINGS_STAY},
    {2.5f, moving_sky, "stars that turn", .id = STARS_TURN},
    {2.5f, moving_sky, "where their turn ends", .id = STARS_CLOSE},
    {2.5f, stars_behind, "stars behind clouds and disc", .id = STARS_BEHIND},
};

const Film film = {
    FILM_BASICS,
    .ground = {.height = height, .size = 98304},
    .haze = {.near = 300, .far = 900, .most = .8f},
    .scenery = scenery,
    .casters = casters,
    .world = world,
    .over = over,
};
