// share.c: the films of tests/video.sh. KIND, given with a #define before this text:
//   0   a thing goes once round in 2 s, so what follows the last picture is the first; then the same
//       but only half a round; then the whole round on twos; more that nearly are loops, see below
//   1   shapes that jump about in every picture, which no encoder likes
//   2   from half a second into its second shot on it is white
//   4   as 2, but the shot before is so long that it is drawn in many pieces of 32 pictures
//   5   shots of one and two pictures, at 25 a second, between longer ones
//   3   a long hold, a hold that does not go into 24, a name of two lines
// SOUND: a click half a second into the second shot.
// ONDA_TEST=WHAT makes it misbehave, so that one program does for several tests; a real film must not
// read the environment. talk: 3 prints in each picture. exit: 3 ends in picture 82. Of the sound:
// values that cannot be, exit in it, crash in it, past its end, before it.
#include "plain.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static inline int test(const char *what) {
  const char *s = getenv("ONDA_TEST");
  return s && !strcmp(s, what);
}

static float height(float x, float z) { return 0; }

static void trip(Frame *f, float turn) {
  view(f);
  float a = 6.2831853f * turn;
  block(f, v3(6 * cosf(a), 3 + 2 * sinf(a), 0), 1.2f, 1.2f, 1.2f, MOVER);
}

#if KIND == 0
static void whole_round(Frame *f) { trip(f, f->t / 2); }
static void half_round(Frame *f) { trip(f, f->t / 4); }
static void still_round(Frame *f) { trip(f, 0); }
// The usual mistake: the last picture, at 25 a second, is the first one again.
static void counted_short(Frame *f) { trip(f, f->t / (2 - 1 / 25.f)); }
static void small_jump(Frame *f) { // a small thing does not come back; a large one hides it
  trip(f, f->t / 2);
  block(f, v3(f->t, .5f, -6), .2f, .2f, .2f, LAMP);
}
static void flash_there(Frame *f) { // neighbours differ much just where it begins again
  trip(f, f->t / 4);
  f->flash.on = f->t > 1.85f && f->t < 1.99f;
  f->flash.dark = f->flash.mid = f->flash.light = v3(1, 1, 1);
}
static void restless(Frame *f) { // a loop, though chance moves something in every picture
  trip(f, f->t / 2);
  block(f, v3(rnd(f->n, 1, 2) * 8 - 4, 1, 0), .5f, .5f, .5f, LAMP);
}
static void no_end(Frame *f) { // nobody thought of f->t = f->seconds
  if (f->t < 1.999f)
    trip(f, f->t / 2);
}
static const Shot shots[] = {
    {2, whole_round, "round"},     {2, half_round, "half"},     {2, whole_round, "round on twos", 2},
    {2, counted_short, "short"},   {2, small_jump, "small"},    {2, flash_there, "flash"},
    {2, restless, "restless"},     {2, no_end, "no end"},       {2, still_round, "nothing moves"},
    {1 / 25.f, half_round, "one picture"}, {1, half_round, "one drawing", 60},
};
#elif KIND == 1
static void jumps(Frame *f) {
  view(f);
  for (int i = 0; i < 400; i++)
    block(f, v3(rnd(i, f->n, 1) * 24 - 12, rnd(i, f->n, 2) * 12, rnd(i, f->n, 3) * 6), .3f, .3f, .3f,
          i % 2 ? MOVER : LAMP);
}
static const Shot shots[] = {{2, jumps, "noise"}};
#elif KIND == 3
static void talks(Frame *f) {
  trip(f, 0);
  if (test("talk"))
    printf("picture %d\n", f->n);
  if (test("exit") && f->n == 82)
    exit(0);
}
static const Shot shots[] = {{1, talks, "talks"}, {2, talks, "long hold", 60}, {1, talks, "by\nfives", 5}};
#else
static void still_life(Frame *f) { trip(f, 0); }
static void flash(Frame *f) {
  trip(f, 0);
  f->flash.on = f->t >= .4999f;
  f->flash.dark = f->flash.mid = f->flash.light = v3(1, 1, 1);
}

#if KIND == 4
static void turning(Frame *f) { trip(f, f->t / 2); } // where nothing moves all pieces end evenly
#endif
static const Shot shots[] = {
#if KIND == 4
    {6.4f, turning, "long"}, {1, flash, "flash"},
#elif KIND == 5
    {1, still_life, "long"},     {1 / 25.f, flash, "one"},   {1, still_life, "long"},
    {2 / 25.f, flash, "two"},    {1, still_life, "long"},    {1 / 25.f, flash, "one"},
    {1 / 25.f, still_life, "one more"},
#else
    {1.02f, still_life, "still"}, {1.02f, flash, "flash"}, {1, still_life, "still again"},
#endif
};
#endif

#ifdef SOUND
// Quiet noise, and on the left a click where the second shot turns white: .5 for a hundredth of a second.
static void click(float (*track)[2], int n, const int *begins) {
  for (int i = 0; i < n; i++)
    track[i][0] = track[i][1] = (rnd(i, 0, 5) - .5f) * .002f;
  for (int i = 0; i < 480; i++)
    track[begins[1] + ONDA_SOUND_RATE / 2 + i][0] = .5f * (i / 24 % 2 ? -1 : 1);
  if (test("values")) {
    volatile float nothing = 0;
    track[begins[2]][0] = nothing / nothing;
    track[begins[2] + 48][1] = -1.5f;
    track[begins[2] + 49][1] = 1.25f;
  }
  if (test("past its end"))
    for (int i = 0; i < 700; i++)
      track[n + i][0] += .1f;
  if (test("before it"))
    track[-3][1] = 0;
  if (test("exit in it"))
    exit(0);
  if (test("crash in it"))
    abort();
}
#endif

const Film film = {FILM_BASICS, .ground = {.height = height}
#ifdef SOUND
                   , .sound = click
#endif
};
