// refused.c: a film with two gaps, which tests/bridge.sh fills with what the chip cannot do.
#include "onda.h"
#include <stdio.h>

static const Look looks[] = {{.haze = {1, 1, 1}}};

// TOP

static V paint(const Frame *f, Spot *s) { V c = {0, 0, 0};
  // BODY
  return c;
}
static const Material materials[] = {[GROUND] = {"ground", .paint = paint}};

static void scene(Frame *f) { camera(f, v3(0, 5, -20), v3(0, 0, 0), 45, 0, 0); }
static const Shot shots[] = {{1, scene, "one"}};
const Film film = {.shots = shots, .n_shots = 1, .looks = looks, .n_looks = 1,
                   .materials = materials, .n_materials = COUNT(materials)};
