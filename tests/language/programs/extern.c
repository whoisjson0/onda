// extern.c: the C beside extern.onda: what it lends, and functions of both sides that call each other.
#include "extern.h"

static Face faces[3] = {
    {{{0, 0, 0}, {3, 0, 0}, {0, 3, 0}}, {{0, 0, 0}, {1, 0, 0}, {0, 1, 0}}, 1, 128, 60000},
    {{{1, 1, 1}, {4, 1, 1}, {1, 4, 1}}, {{5, 0, 0}, {6, 0, 0}, {5, 1, 0}}, 2, 7, 11},
    {{{2, 2, 2}, {2, 2, 5}, {2, 5, 2}}, {{7, 7, 7}, {8, 8, 8}, {9, 9, 9}}, 3, 0, 12},
};
static const float heights[] = {.5f, 1.5f, 2.5f};
static uint32_t marks[] = {4294967295u, 7, 8, 9};
Things all_things = {faces, 3, 2, heights, 3, marks, 4};
Moment moment = {
    .t = 1.5f,
    .ink = {{{1, 1, 1}, {2, 2, 2}, {3, 3, 3}}, {{4, 4, 4}, {5, 5, 5}, {6, 6, 6}}, {{0, 0, 0}, {.5f, .25f, .125f}}},
    .inside = -3,
    .eye = {{1, 2, 3}, {0, 0, 1}, {1, 0, 0}, 50},
    .eyes = {{{9, 0, 0}, {0, 0, 0}, {0, 0, 0}, 1}, {{8, 0, 0}, {0, 0, 0}, {0, 0, 0}, 2}},
    .things = &all_things,
    .bits = 4294967295u,
    .counts = {4294967294u, 5, 6},
    .seed = (int64_t)1 << 40,
    .open = true,
};
Material stock[4] = {{"a", 1, .5f}, {"b", 4294967295u, 1.5f}, {"c", 3, 2.5f}, {"d", 4, 3.5f}};
Material samples[2] = {{"s", 10, 1}, {"t", 20, 2}};
const int primes[4] = {2, 3, 5, 7};
const float half = .5f;
int counter, limits[3] = {3, 4, 5};
float scale[2][2] = {{1, 2}, {3, 4}};

int count_up(void) { return ++counter; }
void set_counter(int n) { counter = n; }
void change_all(void) { // of what is an extern var in Onda
  for (int i = 0; i < 4; i++)
    stock[i].flags += 100;
  for (int i = 0; i < 3; i++) {
    faces[i].mat += 100;
    limits[i] += 100;
    moment.ink[1][i].x += 100;
  }
  moment.eye.f += 100;
  all_things.n_faces = 2;
}
Way way_of(const Moment *m, float s) { return (Way){m->eye.o, s, m->t}; }
float reach_of(const Way *w) { return w->along.x + 10 * w->s + 100 * w->t; }
void move_point(Point *p, float by) {
  p->place.x += by;
  p->tone++;
}
void ask_onda(void) { // calls back with structs of its own
  Moment m = moment;
  Point p = {.place = {1, 2, 3}, .tone = 4, .seen = 5, .far = {6, 7}, .more = 8};
  m.t = 20;
  float x = asked(&m, &p, &(Way){{1, 0, 0}, 2, 3});
  Way w = {{1, 2, 3}, 4, 5}, r = turned(&w);
  printf("C: %g, %g %d %u %g %g, %g %g %g\n", x, p.place.y, p.tone, p.seen, p.far[1], p.more, r.along.x, r.s, r.t);
}

// lists that stay C's own: the room says it
static int numbers[] = {1, 2, 3};
static Str names[] = {{"wren", 4, LITERAL_}, {"owl", 3, LITERAL_}};
typedef struct { int *p; int n, room; } Numbers;
typedef struct { Str *p; int n, room; } Names;
Numbers lent_numbers(void) { return (Numbers){numbers, 3, PART_}; }
Names lent_names(void) { return (Names){names, 2, PART_}; }
Str lent_text(void) {
  static char text[] = "lent";
  return (Str){text, 4, PART_};
}
// "none", as many a C library says it
void set_faces(int n) { all_things.n_faces = n; }
Numbers no_numbers(void) { return (Numbers){numbers, -1, PART_}; }
Str no_text(void) { return (Str){"gone", -1, PART_}; }
struct R_L_int { // as Onda has it: [int]?
  bool ok;
  Numbers v;
  Str why;
};
struct R_L_int perhaps(int k) { return (struct R_L_int){.ok = k > 0, .v = no_numbers()}; }
void spoil(void) { // what Onda has kept must not show it
  for (int i = 0; i < 3; i++)
    numbers[i] = -1;
  names[0] = (Str){"spoiled", 7, LITERAL_};
}
int given_taken(void) { return default_taken(); }
Point one_point(void) { return (Point){.far = {3, 0}}; }
Point counted_point(void) { return (Point){.far = {(float)++counter, 2}}; }
