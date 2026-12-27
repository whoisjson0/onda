// The film of tests/cli.sh. It works with the stand-in engine and with the real one.
// ONDA_TEST=WHAT:SHOT makes one shot misbehave from its sixth frame on. A real film must not read
// the environment; here it lets a shot fail in one run and succeed in the next with one program.
#include "onda.h"
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static const Look looks[] = {{.ink = {{{.8f, .8f, .3f}, {.3f, .6f, .3f}, {.1f, .3f, .5f}}},
                              .haze = {.7f, .8f, 1},
                              .under = {1, .5f, .2f}}};
static const Material materials[] = {[GROUND] = {"grass", 0}};

static void scene(Frame *f) {
  camera(f, (V){0, 5, -20}, (V){0, 4, 0}, 40, 0, 0);
}
static const Shot shots[] = {{.5f, scene, "First, \"quoted\""},
                             {1, scene, "Zweite Größe"},
                             {1.5f, scene, "Third; $(touch hacked) %d"},
                             {.5f, scene, "Last", 2}};

static void world(Frame *f) {
  const char *test = getenv("ONDA_TEST"), *shot = test ? strchr(test, ':') : 0;
  if (!shot || f->shot != &shots[atoi(shot + 1) - 1])
    return;
  if (!strncmp(test, "slow:", 5))
    usleep(60000);
  if (f->t < .2f)
    return;
  if (!strncmp(test, "exit:", 5)) {
    for (int i = 1; i <= 12; i++)
      fprintf(stderr, "complaint %d.\n", i);
    exit(3);
  }
  if (!strncmp(test, "crash:", 6)) {
    signal(SIGSEGV, SIG_DFL);
    raise(SIGSEGV);
  }
  if (!strncmp(test, "hang:", 5))
    for (;;)
      pause();
  if (!strncmp(test, "wait:", 5)) // until the test makes this file
    while (access("go", F_OK))
      usleep(20000);
  if (!strncmp(test, "warn:", 5) && f->t < .24f)
    fprintf(stderr, "too much powder\n");
}

const Film film = {
    .shots = shots, .n_shots = COUNT(shots),
    .looks = looks, .n_looks = COUNT(looks),
    .materials = materials, .n_materials = COUNT(materials),
    .world = world,
};
