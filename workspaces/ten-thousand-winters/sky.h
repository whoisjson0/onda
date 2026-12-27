// sky.h: the light on everything, the sky with its clouds, stars and aurora, birds, falling snow.
#pragma once
#include "valley.h"

enum { SKY_DOME = SKY0 + 1, SKY_CRANE = SKY0 + 3 };
// f->ink[POWDER_INK] is set by daylight(): white, in the light of the moment
enum { POWDER_INK = 0, N_LOOKS = 14 };
extern const Look film_looks[N_LOOKS];
extern const V sky_cloud_inks[N_LOOKS][3]; // clouds: lit, half, shade
extern const V sky_hot_inks[N_LOOKS];      // the sky next to the sun

float sun_azimuth(float T); // degrees: the real sun, below the horizon too
float sun_height(float T);

// For all parts (including on the chip): broad sky colour with clouds and stars, for reflections
V sky_colour(V direction);
float cloud_shadow(float x, float z); // 0 open .. 1 under a cloud. coat() asks it itself

// ---- what daylight() has worked out for this moment (sky.c), read by the paints -----------------
enum { SKY_HEAPS = 14, SKY_HEM = 44, SKY_CRANES = 45, SKY_WORD = 330 };
// now.run at which the light begins to write; all its times count from here
#define SKY_WORDS -9.85f
#define SKY_HOLDS (116 - SHOWN_SECONDS) // now.run from which the thin clouds hold together
#define SKY_GO -3.6f     // ... and at which it lets go
typedef struct { // a heaped cloud in the sky: radians, high in widths; far: 0..1 lost in haze
  float az, base, wide, high, far;
  int seed;
} Heap;
typedef struct {
  V eye, band[7], disc, haze, under, cloud[3];
  V ahead;                  // where the camera looks
  V sun, light;             // direction to the real sun; to what lights the land
  float T, pixel;           // pixel: its size in radians
  V hot;                    // the sky next to the sun
  // reddening: 0 a white-gold sun, 1 a red one, on the way in bands, -1 its look's own colour
  float disc_size, reddening, glow, rays;
  // glow: how far the sky round the sun takes its colour
  // thin clouds: how many, between which heights, how drawn out
  float bars, bar_low, bar_high, bar_long;
  // while T lingers the thin clouds keep their strokes and only drift, all as one piece
  float held, held_turn;    // 1 so, 0 as always; how far they have drifted, radians
  float against;            // 0..1: they stand before a low sun
  float smoke;              // dark bands before the red sun
  float dying;              // 0..1 the city's light goes out of the clouds, from far to near
  float lid, lamps, blaze;  // rain cloud, how much the city lights it, and the great summit
  // heaped clouds: growth, how tall, where the wind has got them to
  float heap_size, tower, wind_x, wind_z;
  float shade;              // ... and their shadows
  float stars, river;       // how far they are to be seen
  float wave;               // 0..1 of the time in which they come out
  float aurora;
  float starlit;            // how far starlight shows the land
  float fray;               // 0..1 the evening eats the heaped clouds from their borders
  float mist, mist_top;
  // how far the light takes the colours of things over; more so in the shade
  float night, lilac;
  V mist_colour;
  int n_heaps;
  Heap heap[SKY_HEAPS];
  V hem[2][SKY_HEM + 1];    // the lower edges of the aurora's curtains (heaven.c); z: how strong
  float run;                // the film's own clock, now.run
  float word;               // how strongly the sky writes at the end, 0..1
  float clear;              // how far thin clouds and stars make room for the words
  float fewer;              // 1 while the curtains stand beside the words: broader rays
  float beside;             // ... and the curtains left and right of the words
  float breath, breath_at;  // how strongly the words breathe, and where on them
  float shine, swept;       // ... their light on the land, and how far it has come from the left
  int n_word, n_small;      // points of its line; the first n_small are the small words
  V word_line[SKY_WORD];    // x, y in heights of a small letter; z: the run at which it is written
  // the same points round the place the rays rise to; z: how long they grow
  V word_ray[SKY_WORD];
  int n_cranes;             // their shadows on the crowns (weather.c): x, z and which way they fly
  V crane[SKY_CRANES], crane_low, crane_high; // ... and the box all of them lie in
} Air;
extern Air sky_air;
// The share of a round that a thing has gone which goes round so many times in the story. While T
// lingers it goes on at its pace, and meets the loop: what the seconds more would shift is
// taken up a little at a time
static inline float now_crossed(float times) {
  if (now.T < 60 || now.T <= 116)
    return now.T < FILM_SECONDS ? now.T * times / 120 : 0;
  const float late = SHOWN_SECONDS - FILM_SECONDS;
  float shift = late * times / 120;
  return now.run * times / 120 + (shift - floorf(shift + .5f)) * smooth(-.4f,
      116 - SHOWN_SECONDS, now.run);
}
// The wind drops while the names are read. now_lull(): 0 it blows .. 1 its pace is a fifth.
// now_blown(): what now_crossed() is, for things that the wind carries along
static inline float now_lull(void) {
  return now.run < 0 ? smooth(-16, -14, now.run) * smooth(-1.8f, -3.6f, now.run) : 0;
}
// the area under smooth(from, from + takes)
static inline float now_risen(float from, float takes) {
  float u = clamp((now.run - from) / takes, 0, 1);
  return takes * u * u * u * (1 - .5f * u) + fmaxf(now.run - from - takes, 0);
}
static inline float now_blown(float times) {
  if (now.T < 60)
    return now.T * times / 120;
  float seconds = now.run;
  if (now.run < -1.8f) // counted back from the loop; 12.3 seconds of lull in all
    seconds += .8f * (12.3f - now_risen(-16, 2) + now_risen(-3.6f, 1.8f));
  return seconds * times / 120;
}
// the light that the words in the sky throw; coat() adds it itself
V sky_breath(const Spot *s, V c);
void sky_hang_curtains(Air *a);
void sky_write(Air *a);       // the words of light
// the cloud over cell (a, b) that throws a shadow
int sky_heap(int a, int b, float *x, float *z, float *r);
int sky_great_cloud(int a, int b, float *x, float *z, float *r); // ... and the one in the sky
#define SKY_CELL 1800.f      // metres from one heap to the next
#define SKY_GREAT 3900.f     // ... and between the great ones one sees
#define SKY_CLOUDS_AT 1150.f // height of their flat bottoms

void sky_weather(Frame *f); // weather.c: in the world
void sky_falling(Frame *f); // ... and over the picture
V sky_paint_dome(const Frame *f, Spot *s);
V sky_sun_colour(float step);
V sky_paint_crane(const Frame *f, Spot *s);

#define SKY_MATERIALS                                                                              \
  [SKY_DOME] = {.name = "sky",                                                                     \
                .flags = NEARSIZE | HAZENOW | NOEDGE | NOCREASE | STEADY | EVEN | OWNLIGHT |       \
                    RIDES,                                                                         \
                .gap = -1, .paint = sky_paint_dome},                                               \
  [SKY_CRANE] = {.name = "crane", .flags = LIFTS | CASTS | NOEDGE | NOCREASE, .nib = 5,            \
                 .length = 5, .gap = -1, .paint = sky_paint_crane}
