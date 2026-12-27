// wood.h: the wood of every age, from the birch beside the lens to the bumps on the far ridges.
#pragma once
#include "valley.h"
enum { WOOD_BARK = WOOD0, WOOD_LEAF, WOOD_SPRAY, WOOD_FAR, WOOD_TWIG, WOOD_HERB };
V wood_paint_bark(const Frame *f, Spot *s);
V wood_paint_leaf(const Frame *f, Spot *s);
V wood_paint_far(const Frame *f, Spot *s);
V wood_paint_twig(const Frame *f, Spot *s);
V wood_paint_herb(const Frame *f, Spot *s);

// For the city after its end.
// A cheap young birch, height metres tall as it stands now (let the height grow); for roofs, ledges
void wood_birch(Frame *f, V foot, float height, int seed);

#define WOOD_SOFT (LIFTS | CASTS | NOCREASE)
#define WOOD_MATERIALS                                                                         \
  [WOOD_BARK] = {"birch bark", .flags = LIFTS | CASTS | NOCREASE | ROUND,                      \
                 .nib = 7,     .length = 4,                                                    \
                 .gap = -1,    .paint = wood_paint_bark},                                      \
  [WOOD_LEAF] = {"near leaves", .flags = WOOD_SOFT | EVEN | STEADY, .gap = -1, .outline = .9f, \
                 .paint = wood_paint_leaf},                                                    \
  [WOOD_SPRAY] = {"leaves", .flags = WOOD_SOFT | NOEDGE | EVEN, .gap = -1,                     \
                  .paint = wood_paint_leaf},                                                   \
  [WOOD_FAR] = {"far wood", .flags = WOOD_SOFT | NOEDGE | ROUND, .length = 3.5f, .gap = .12f,  \
                .paint = wood_paint_far},                                                      \
  [WOOD_TWIG] = {"twigs", .flags = WOOD_SOFT | NOEDGE, .gap = -1, .paint = wood_paint_twig},   \
  [WOOD_HERB] = {"herbs", .flags = WOOD_SOFT | EVEN | STEADY | NOEDGE, .gap = -1,              \
                 .paint = wood_paint_herb}
