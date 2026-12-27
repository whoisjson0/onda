// flakes.c: needles high over the ground, out of sight, each far thinner than a point of the big
// shadow map. So a good part of the map's points are filled or left empty by one needle, and what
// lies on the ground shows each of those decisions as a square of shade.
#include "plain.h"

enum { NEEDLES = 200000 };
static const float LENGTH = .35f, WIDTH = .004f, HEIGHT = 30;

static V to_sun(void) { return norm(v3(.15f, 1, .1f)); }

static float height(float x, float z) { return 0; }

static void scenery(Frame *f) {
  V up = v3(0, 1, 0), shift = mul(to_sun(), HEIGHT / to_sun().y);
  for (int i = 0; i < NEEDLES; i++) {
    V at = add(v3(-10 + 20 * rnd(i, 1, 7), 0, -4 + 22 * rnd(i, 2, 7)), shift);
    float turn = 6.2832f * rnd(i, 3, 7);
    V along = v3(sinf(turn) * LENGTH / 2, 0, cosf(turn) * LENGTH / 2);
    V a = sub(at, along), b = add(at, along),
      c = add(at, v3(cosf(turn) * WIDTH, 0, -sinf(turn) * WIDTH));
    tri(f, a, b, c, up, up, up, a, b, c, (Part){POST, GRAIN_Y, i});
  }
}

static void over_them(Frame *f) {
  view(f); // then camera and sun are set anew
  camera(f, v3(0, 14, -7), v3(0, 0, 7), 40, 0, 0);
  f->sun = to_sun();
  f->shadow_at = v3(2000, 0, 0); // the small map is finer and would fill in what the big one drops
  f->shadow_size = 5;
}

static const Shot shots[] = {{2, over_them, "needles over the ground"}};

const Film film = {FILM_BASICS, .ground = {.height = height}, .scenery = scenery};
