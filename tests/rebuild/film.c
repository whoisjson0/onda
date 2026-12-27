// The film of tests/build.sh: the name of its shot tells which files it was made from.
#include "onda.h"
#include "all.h"
#include "parts/tree.h"
#include "parts/a $shape#.inc"
#include "parts/tones.h"
#if __has_include("extra.h")
#include "extra.h"
#else
#define EXTRA "none"
#endif

static const Look looks[] = {{.under = {1, .5f, .2f}}};
static const Material materials[] = {[GROUND] = {"grass", 0}};
static void scene(Frame *f) { camera(f, (V){0, 5, -20}, (V){0, 4, 0}, 40, 0, 0); }
static const Shot shots[] = {{1, scene, TREE " " SHAPE " " FROM_ENGINE " " EXTRA}};

const Film film = {
    .shots = shots, .n_shots = COUNT(shots),
    .looks = looks, .n_looks = COUNT(looks),
    .materials = materials, .n_materials = COUNT(materials),
};
