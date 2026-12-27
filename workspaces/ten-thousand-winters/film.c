// film.c: ten thousand winters. One valley, one take, one day of light. SHOTS.md tells the course
// of it.
#include "castle.h"
#include "city.h"
#include "folk.h"
#include "herd.h"
#include "ice.h"
#include "land.h"
#include "minster.h"
#include "sky.h"
#include "steam.h"
#include "stone.h"
#include "town.h"
#include "wood.h"

Now now;

static float returning(float T) { return clamp((T - 115) / 5, 0, 1); }

// The story lingers while the names are read: T is the film's clock up to BRAKES, brakes for a
// second, creeps from 116.62 to 116.98, gathers way for a second; from GOES on it is
// LATE seconds behind.
#define BRAKES 116.1f
#define GOES 130.f
#define LATE (SHOWN_SECONDS - FILM_SECONDS)
static float story(float clock) {
  const float creep = 1 - LATE / (GOES - BRAKES - 1); // T's pace meanwhile: it loses just LATE
  if (clock <= BRAKES)
    return clock;
  if (clock >= GOES)
    return FILM_SECONDS + (clock - SHOWN_SECONDS);
  int late = clock > (BRAKES + GOES) / 2; // the second half is the first one backwards
  float x = late ? GOES - clock : clock - BRAKES, u = fminf(x, 1);
  float gone = x - (1 - creep) * (u * u * u * (1 - .5f * u) + x - u);
  return late ? GOES - LATE - gone : BRAKES + gone;
}

// For things that sway: it turns back at 60, and twice while T lingers. No sway shows it.
static float turning(float x) { return sqrtf(x * x + .25f); }
static float there_and_back(float clock) { // falls, rises for six seconds, falls
  return turning(clock - 119.925f) - turning(clock - 126.175f) - clock;
}
static float once_back(float T) { return 60.5f - sqrtf((60 - T) * (60 - T) + .25f); }
static float wind_at(float clock) {
  if (clock <= BRAKES || clock >= GOES)
    return once_back(story(clock));
  float from = once_back(BRAKES), to = once_back(GOES - LATE),
        u = (clock - BRAKES) / (GOES - BRAKES);
  float a = there_and_back(BRAKES), b = there_and_back(GOES);
  return from + there_and_back(clock) - a + u * (to - from - (b - a));
}

static void set_clock(float clock) {
  float T = story(clock);
  now = (Now){.T = T, .run = clock < SHOWN_SECONDS / 2 ? clock : clock - SHOWN_SECONDS};
  now.ice_front = ice_front(T);
  now.snow = fmaxf(1 - smooth(9.2f, 12, T), smooth(112.5f, 117, T));
  now.wet = smooth(84.8f, 86.4f, T) * (1 - smooth(102.5f, 109, T));
  now.night = T < 11 ? .6f * (1 - T / 11) : T < 100 ? smooth(79, 88, T) : 1 - .4f * returning(T);
  now.lamps = T < 102.5f ? clamp((T - 82.5f + BEAT) / (8 * BEAT), 0, 1) : 0;
  now.moss = smooth(107.5f, 115, T) * (1 - smooth(117.6f, 119.5f, T));
  now.wind = wind_at(clock);
}

static void begin(Frame *f) { set_clock(f->clock); }

static void the_take(Frame *f) {
  flight(f);
  daylight(f);
}

static void scenery(Frame *f) {
  land_scenery(f);
  ice_scenery(f);
  stone_scenery(f);
  wood_scenery(f);
  folk_scenery(f);
  castle_scenery(f);
  town_scenery(f);
  city_scenery(f);
}

static void world(Frame *f) {
  land_world(f);
  ice_world(f);
  herd_world(f);
  stone_world(f);
  wood_world(f);
  folk_world(f);
  castle_world(f);
  minster_world(f);
  town_world(f);
  steam_world(f);
  city_world(f);
  sky_world(f);
}

static void over(Frame *f) {
  ice_over(f);
  minster_over(f);
  town_over(f);
  steam_over(f);
  city_over(f);
  sky_over(f);
}

static V lamp(const Frame *f, const Spot *s, V c) {
  // the shadow of a cloud lies on the hill behind the spire while that is finished
  float quiet = s->p.x < -430 && !s->glow
                    ? smooth(-430, -620, s->p.x) * smooth(55, 57, now.T) * smooth(61, 59, now.T)
                    : 0;
  if (quiet > 0)
    c = mix(c, mulv(mix(c, v3(.40f, .30f, .40f), .35f), v3(.70f, .66f, .84f)), quiet);
  return folk_light(f, s, c);
}

static const Material film_materials[] = {
    LAND_MATERIALS,
    ICE_MATERIALS,
    STONE_MATERIALS,
    WOOD_MATERIALS,
    FOLK_MATERIALS,
    CASTLE_MATERIALS,
    MINSTER_MATERIALS,
    TOWN_MATERIALS,
    STEAM_MATERIALS,
    CITY_MATERIALS,
    SKY_MATERIALS,
    HERD_MATERIALS,
};

// One take. It is cut into chapters only so that several processes can draw it; no join shows.
#define CHAPTER(bars, name) {(bars) * BAR, the_take, name, .take = 1}
static const Shot shots[] = {
    CHAPTER(5, "Ice"),        CHAPTER(4, "Wood"),  CHAPTER(4, "Fire"),  CHAPTER(5, "Fields"),
    CHAPTER(3, "Castle"),     CHAPTER(3, "Cathedral"), CHAPTER(3, "Sails"), CHAPTER(3, "Steam"),
    CHAPTER(3, "Train"),      CHAPTER(4, "Light"), CHAPTER(4, "Canyon"), CHAPTER(4, "Dark"),
    CHAPTER(3, "Ice again"),  CHAPTER(5, "The names"),
};

const Film film = {
    .shots = shots,
    .n_shots = COUNT(shots),
    .looks = film_looks,
    .n_looks = N_LOOKS,
    .materials = film_materials,
    .n_materials = COUNT(film_materials),
    .powder_ink = POWDER_INK,
    .begin = begin,
    .scenery = scenery,
    .world = world,
    .over = over,
    .light = lamp,
};
