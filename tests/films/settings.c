// settings.c: a plain land with AT and HAZE given with -D.
#include "plain.h"

static float height(float x, float z) { return 0; }

static void far_view(Frame *f) {
  view(f);
  camera(f, v3(AT, 9, 0), v3(AT, 2, 60), 45, 0, 0);
}

static const Shot shots[] = {{2, far_view, "far view"}};

const Film film = {FILM_BASICS, .ground = {.height = height}, .haze = {HAZE}};
