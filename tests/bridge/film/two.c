// two.c: the other file of the odd film.
#include "odd.h"
#include <stdlib.h>

static V shade(V c, float k) { return v3(c.x * k, c.y, c.z * (1 - k)); } // not the one in one.c

const Step steps[4] = {
    {.from = .0, .colour = {.2f, .1f, .6f}, .next = 1},
    {.3, {.8f, .3f, .1f}, 3, "a name"},
    [3] = {.from = .9f, .colour = {1, 1, .5f}},
    [2] = {.6f, {.1f, .7f, .3f}, .next = COUNT(steps) - 1},
};
static const char rows[2][5] = {"x  x", " xx "};

static int device(Hour hour, float t) { // Metal keeps the word device for itself
  switch (hour) {
  case MORNING: return t > .5;
  case EVENING: {
    int k = t < 1 ? 1 : 0;
    return k;
  }
  default: break;
  }
  return 2;
}

V paint_striped(const Frame *f, Spot *s) {
  const long long many = 3ull;
  float at = s->local.y * 2 - floor(s->local.y * 2);
  int i = 3;
  while (i > 0 && steps[i].from > at)
    i--;
  V c = steps[i].colour;
  const Step *step = &steps[i], *next = step->next ? steps + step->next : NULL;
  if (next && rows[i & 1][s->id >> 1 & 3] == 'x')
    c = mix(c, next->colour, .5f);
  c = now.band.inner[device(now.hour, now.t)].on ? shade(c, now.band.wide) : c;
  return now.small > 30000 && abs(s->id - 44) < many ? c : mulv(c, f->ink[half][s->tone]);
}

V film_light(const Frame *f, const Spot *s, V c) { // the bridge makes one of this name, too
  const struct Lamp *lamp = &now.lamps[1];
  if (!now.lit)
    return c;
  float away = len(sub(s->p, lamp->at));
  return away < lamp->constant ? mix(c, lamp->sampler, .6f * (1 - away / lamp->constant)) : c;
}

int kind(V p, V n) {
  float state = noise(p.x / 5, p.z / 5, 11); // the name of a member of Code
  return state > .6f ? half : state > .3f && n.y > .5f ? GRASS : BLUE;
}
