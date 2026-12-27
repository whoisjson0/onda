// layers.h: answers for `film ... -layers` and -faults: what lies in front of what (layers.c).
#pragma once
#include "report.h"

typedef struct { // a veil that lies partly before a body and partly behind it, or one that stands still
  int is_still;
  int veil, body;        // ways; body: only of one that goes through
  int mat;               // the veil's material
  int first, last, most; // pictures of the film: where it begins and ends to be so, where most of it is
  float before, behind;  // shares of the picture at `most`: of the veil before the body, and behind it
  float seen;            // share of the picture that the veil covers, of one that stands still
  int comes_and_goes;    // ...and other strokes of it are there at other times
  int is_fixed;          // of one that goes through: all that time its corners are where they were
  float veil_near, veil_far, body_near, body_far; // metres, at `most`
  float x0, y0, x1, y1;  // where in the picture it lies before the body, in shares of it
} Fault;

enum { TELL_THROUGH = 1, TELL_STILL = 2 };
// One shot after the other: layers_new_shot(), then layers_look() at some of its pictures in order.
// Nothing need be drawn, but f->shadows is 0. layers_faults() gives what they had.
void layers_new_shot(void) OWN(layers_new_shot);
void layers_look(Frame *f, int number, int rate, int what) OWN(layers_look);
const Fault *layers_faults(int *n) OWN(layers_faults);
void layers_tell_faults(int what, Give *give) OWN(layers_tell_faults);

// All groups of one picture, from far to near. layers_remember() gets one shortly before or after it.
void layers_remember(Frame *f, int number) OWN(layers_remember);
void layers_tell(Frame *f, int number, int rate, Give *give) OWN(layers_tell);

// ---- who called what makes a triangle
// A film in Onda says it only if it is asked to: the whole way there, from `world` on.
extern int onda_asks_ways;
// Lines or puffs were taken out of the list: to[i - from] is the new number of i, for from <= i <= n
void ways_sifted(int list, int from, int n, const int *to) OWN(ways_sifted);
// Is what makes it one of a group? name: as layers_tell() writes it, "@film.onda:95>cumulus"
int is_in_group(const Scene *s, int list, int i, const char *name) OWN(is_in_group);
