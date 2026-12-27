// keys.c: prints what the engine's tween() gives for the stops of keys.onda: a second file of that
// film, in which keys() has to give the same numbers. It is linked with the whole engine, but ends
// before that begins.
#include "onda.h"
#include <stdio.h>
#include <stdlib.h>

const Film film = {0};

static const V tide[] = {{0, 5.5f},     {1.9f, 4},     {3.1f, 2.3f},  {5.4f, -.4f},
                         {7.2f, -2.3f}, {8.9f, -2.3f}, {14.3f, 4.2f}};
static const V jump[] = {{-1, 0}, {1, 1}, {1, -3}, {1.5f, -3}, {2.25f, 40}};
static const V one[] = {{2, 7}};

static void print(const char *stops, const V *key, int n) {
  static const char *const way[] = {"straight", "eased", "smooth"}; // as in onda.h
  for (int how = STRAIGHT; how <= SMOOTH; how++)
    for (int i = -4; i < 60 + n; i++) { // at last at the stops themselves
      float x = i < 60 ? key[0].x + (key[n - 1].x - key[0].x) * i / 55 : key[i - 60].x;
      printf("  Same(%s, .%s, %.9g, %.9g),\n", stops, way[how], x, tween(x, how, key, n));
    }
}

__attribute__((constructor)) static void print_all(void) {
  printf("let from_c = [\n");
  print("tide", tide, COUNT(tide));
  print("jump", jump, COUNT(jump));
  print("one", one, COUNT(one));
  printf("]\n");
  exit(0);
}
