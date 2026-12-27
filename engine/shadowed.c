// shadowed.c: keeps the two shadow maps and looks into them. They are drawn in raster.onda, or by the
// graphics chip; both/shadowed.onda asks.
#include "shadows.h"

ShadowMap still = {.size = BIG_SHADOWS, .half = 900}, moving = {.size = SMALL_SHADOWS};
int still_ready;

const ShadowMap *big_shadow_map(void) { return still_ready ? &still : 0; }
const ShadowMap *small_shadow_map(void) { return &moving; }

void set_shadow_map(int big, ShadowMap m) {
  ShadowMap *to = big ? &still : &moving;
  m.times_aimed = to->times_aimed + 1;
  *to = m;
  still_ready |= big;
}

void shadows_new_shot(void) { still_ready = 0; }

int still_shadows_fit(const Frame *f) { return still_ready && len(sub(still.sun, f->sun)) == 0; }

int covered(const ShadowMap *m, V p, float bias, float step) {
  float x, y, d;
  project(m, p, &x, &y, &d);
  return x > 1 && y > 1 && x < m->size - 1 && y < m->size - 1 &&
         m->depth[(size_t)y * m->size + (size_t)x] > d + bias + step;
}
