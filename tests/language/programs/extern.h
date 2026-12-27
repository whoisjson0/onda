// extern.h: what C declares for extern.onda. tests/language.sh puts it before the C
// that the compiler writes.
#pragma once
#define ONDA_PASSES
#include "onda-run.h" // for V

typedef struct {
  V p[3], local[3];
  uint8_t mat, bits;
  uint16_t id;
} Face;
typedef struct {
  Face *faces;
  int n_faces, most;
  const float *heights;
  int n_heights;
  uint32_t *marks;
  unsigned n_marks;
} Things;
typedef struct {
  V o, F, R;
  float f;
} Eye;
typedef struct Moment { // more fields than Onda names, and in another order
  float t;
  void (*ask)(struct Moment *m);
  V ink[4][3];
  const char *name;
  int inside;
  Eye eye, eyes[2];
  const Things *things;
  unsigned bits, counts[3];
  int64_t seed;
  bool open;
  double unknown;
} Moment;
typedef struct {
  V along;
  float s, t;
} Way; // Onda makes these two
typedef struct {
  Way there, back;
  int64_t number;
  bool on;
  uint8_t gap[7];
} Trip;
typedef struct {
  float a[2][2];
  int n[3];
  uint8_t tail[4];
} Grid;
typedef struct {
  V place;
  int tone;
  unsigned seen;
  float far[2], more;
} Point;
typedef struct Material {
  const char *name;
  unsigned flags;
  float nib;
} Material;

extern Moment moment;
extern Things all_things;
enum { LOCAL = 64, WIDE = -1 };
#define NEAR_PLANE .25f
extern Material stock[4], samples[2];
extern const int primes[4];
extern const float half;
extern int counter, limits[3];
extern float scale[2][2];

int count_up(void);
void set_counter(int n);
void change_all(void);
Way way_of(const Moment *m, float s);
float reach_of(const Way *w);
void move_point(Point *p, float by);
Str lent_text(void);
void set_faces(int n);
Str no_text(void);
struct R_L_int perhaps(int k);
void spoil(void);
Point one_point(void), counted_point(void);
void ask_onda(void);
int given_taken(void);
int default_taken(void); // ours
// what Onda exports: here, too, so that cc holds the two heads against each other
float asked(const Moment *m, Point *p, const Way *w);
Way turned(const Way *w);
