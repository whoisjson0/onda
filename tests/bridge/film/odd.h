// odd.h: what the files of the odd film share.
#pragma once
#include "onda.h"

enum { GRASS, RED, BLUE, half, N_INKS };                              // half is a type in Metal
enum { BALL = GROUND + 1, CUBE, STRIPED, PLAIN_ONE, AFTER_IT, LAST_ONE, SUMS, N_MATERIALS };

typedef enum { MORNING, EVENING } Hour; // a type of its own in C++, a number in C
struct Lamp {
  V at, sampler; // a word of Metal's
  float constant;
  const char *name; // nothing on the chip may follow it
};
typedef struct {
  float t;
  Hour hour;
  struct {
    float wide;
    struct {
      V colour;
      int on;
    } inner[2];
  } band;
  struct Lamp lamps[3];
  _Bool lit;
  uint16_t small;
} Story;
extern Story now;                 // state as a struct
extern float heights[N_INKS + 1]; // state as a list

typedef struct Step Step;
struct Step {
  float from;
  V colour;
  int next;
  const char *name;
};
extern const Step steps[4];
typedef struct {
  uint8_t r, g, b;
} Rgb; // Apple's compiler reads a table of these wrongly out of the chip's own text
extern const Rgb shared_inks[];

V paint_striped(const Frame *f, Spot *s);
V paint_sums(const Frame *f, Spot *s); // sums.c
void begin_sums(void);
float own_state(int question);          // own.c
int rows_by_name(int question, int i);  // rows.c
void begin_rows(void);
int more_rows(int i);                   // more.c
float own_names(int question, float x); // own.c
void own_begin(void);
V film_light(const Frame *f, const Spot *s, V c);
int kind(V p, V n);
