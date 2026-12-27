// city.c: the parts of the city in their order, and the ground between the houses
#include "city.h"

float city_front_height(int side, int lot) { // of the towers that stand on the avenue
  float h =
      40 + 80 * rnd(side + 3, lot, 81) + 60 * smooth(5, 0, fabsf(lot - 5.f)) - (lot > 9 ? 16 : 0);
  return CITY_STOREY * floorf(h / CITY_STOREY);
}
float city_lot_born(int side, int lot) {
  if (lot < 4)
    return at(37, 1) + lot * BEAT; // behind the camera
  return at(36, 1) + BEAT * floorf((lot - 4) * .8f) + (side > 0 ? .5f * BEAT : 0);
}
float city_front_born(float z) { // the steel comes a beat before the first floor
  return city_lot_born(-1, (int)clamp(floorf((z - CITY_FIRST_Z) / CITY_LOT), 0, CITY_LOTS - 1)) -
         BEAT;
}
float city_out_at(float x, float z) {
  if (fabsf(x) < 62 && z < -290)
    return at(41, 4) + .47f;
  float cx = (floorf(x / 380) + .5f) * 380, cz = (floorf(z / 380) + .5f) * 380,
        d = sqrtf(cx * cx + (cz + 560) * (cz + 560));
  return at(41, 4) + .04f + .36f * (1 - clamp(d / 3000, 0, 1)) +
         .03f * rnd(floori(x / 380), floori(z / 380), 170);
}
// the asphalt runs up the avenue, and its lamps with it
float city_road_born(float z) { return 84.7f + (z + 846) / 179.2f; }
// its front, uneven like something poured
float city_road_end(float x) {
  return -846 + 179.2f * (now.T - 84.7f) + 9 * (noise(x * .11f, now.T * 1.5f, 220) - .5f) +
         3 * (noise(x * .7f, now.T * 2, 222) - .5f);
}
// one after the other, as the asphalt reaches them
float city_lamp_born(float z) { return fmaxf(at(35, 1), city_road_born(z) + .12f); }

V city_as_light(const Frame *f, const Spot *s, V c) {
  V t = f->lit[s->tone];
  return v3(c.x / fmaxf(.05f, t.x), c.y / fmaxf(.05f, t.y), c.z / fmaxf(.05f, t.z));
}

static void flood(Frame *f) { // the river comes back into the lower streets
  // and sinks back under the snow
  float up = smooth(at(44, 1), at(45, 2), now.T) * (1 - smooth(114.8f, 116.9f, now.T));
  if (up <= 0)
    return;
  float y = -1.6f + 4.2f * up;
  for (int i = -20; i < 12; i++)
    for (int j = 0; j < 23; j++) {
      float x = i * 24.f, z = -850 + j * 24.f;
      if (!seen(f, v3(x + 12, y, z + 12), 18) || ground_at(x + 12, z + 12) > 9)
        continue;
      // the river's own water, material 1 of the land's block
      quad(f, v3(x, y, z), v3(x + 24, y, z), v3(x + 24, y, z + 24), v3(x, y, z + 24), v3(0, 1, 0),
          (Part){LAND0 + 1, GRAIN_X, 1, 0});
    }
}

void city_scenery(Frame *f) {
  (void)f;
  city_plan_towers();
  city_plan_carpet();
}
void city_world(Frame *f) {
  if (now.T < at(34, 1) || now.T > 118)
    return;
  city_towers(f);
  city_street(f);
  city_carpet(f);
  flood(f);
}
void city_over(Frame *f) {
  if (!city_burning())
    city_towers_over(f); // the dust of the falls
  if (now.T < at(34, 1) || !city_burning())
    return;
  city_carpet_over(f);
  city_towers_over(f);
  city_fireworks(f);
  city_street_over(f);
}

V city_floor(const Frame *f, const Spot *s, V c) {
  float x = s->p.x, z = s->p.z, T = now.T, ax = fabsf(x);
  if (T < at(34, 1) || T > 117.5f)
    return c;
  int in_plan = x > -480 && x < 278 && z > -852 && z < -322 && river_at(x, z) > 22 && s->p.y < 60;
  if (in_old_town(x, z)) { // amber light between the old houses
    if (s->n.y < .9f || x * x / (124 * 124.f) + z * z / (99 * 99.f) < 1)
      return c;
    if (T >= city_out_at(x, z))
      return T < CITY_OUT ? add(c, city_as_light(f, s, mul(city_flash(s->p), .3f))) : c;
    float on = smooth(at(34, 1), at(35, 1), T);
    return add(mul(c, 1 - .72f * on),
        city_as_light(f, s,
            add(mul(v3(.74f, .34f, .06f), on * (.7f + .6f * noise(x * .06f, z * .06f, 158))),
                mul(city_flash(s->p), .3f))));
  }
  if (!in_plan)
    return city_carpet_floor(f, s, c);
  // one front runs over the ground of the lots too
  float lot = (z - CITY_FIRST_Z) / CITY_LOT,
        laid = lot < 4 ? at(37, 1) + lot * BEAT : at(36, 1) + BEAT * .8f * (lot - 4);
  if (T < laid - 1.62f + .10f * (noise(x * .12f, z * .12f, 221) + s->jn))
    return c;
  float cz = (z - CITY_FIRST_Z) / (2 * CITY_LOT), nz = fabsf(cz - roundf(cz)) * 2 * CITY_LOT;
  float col = (ax - CITY_FRONT_X - 22 - .5f * CITY_COLUMN) / CITY_COLUMN,
        nx = fabsf(col - roundf(col)) * CITY_COLUMN;
  int street = nz < 5.2f || (ax > 50 && nx < 5),
      walk = ax < CITY_FRONT_X + .5f || nz < 7.5f || (ax > 50 && nx < 7.5f);
  V a = street ? v3(.27f, .26f, .36f) : walk ? v3(.48f, .44f, .54f) : v3(.36f, .34f, .44f);
  if (now.moss > 0 && noise(x * .12f, z * .12f, 110) < .1f + .75f * now.moss)
    a = mix(v3(.36f, .52f, .26f), v3(.50f, .64f, .30f), rnd(floori(x), floori(z), 111));
  if (T >= city_out_at(x, z)) // for half a second only the last fireworks light it
    return T < CITY_OUT ? add(a, city_as_light(f, s, city_flash(s->p))) : a;
  // lamps of the side streets
  float along = street && nz < 5.2f ? x : z, spot = fabsf(along / 26 - roundf(along / 26)) * 26;
  V light = street || walk ? mul(v3(.86f, .50f, .22f), spot < 4   ? .85f
                                                       : spot < 8 ? .5f
                                                                  : .28f)
                           : v3(.10f, .06f, .10f);
  return add(a, city_as_light(f, s, add(light, city_flash(s->p))));
}
