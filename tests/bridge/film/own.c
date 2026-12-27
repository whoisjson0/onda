// own.c: of the odd film: variables that only this file sees. sums.c has another count, two.c a now
// for all files, and the engine a function called land.
#include "onda.h"

enum { ROWS = 5 };
static struct {
  int answer;
  V at[2];
  enum { LEFT = 5, RIGHT } side;
} now, before[2];
static struct Point {
  float high;
  uint8_t kind;
} spare;
typedef struct Point Corner;
static Corner land[3][ROWS];
static volatile int count;
static const float steps[2] = {.5f, 2};
#define spare spare // so that the copy has to cope with a macro of the name

// Names that the bridge could want for itself, or that Metal's part of it has.
typedef struct {
  float a;
} State;
static State kept;
float to, s, zero, film_0, film_state, chip_text; // seen by all files

static const int late[3], early[]; // their values come later
static float lit[COUNT(steps) + 1];
static const int late[3] = {5, 6, 7}, early[] = {8, 9};
extern float sized[COUNT(early)];
float sized[COUNT(early)];

typedef struct {
  uint8_t r, g, b;
} Rgb;
static const Rgb inks[] = {{91, 92, 93}, {94, 95, 96}};
extern const Rgb shared_inks[];
const Rgb shared_inks[] = {{71, 72, 73}, {74, 75, 76}, {77, 78, 79}};

static float tone(float x) { return x + 100; }
static const float BASE[1] = {7};
typedef struct {
  short unused;
  int b;
} Row;
#include "each.h"

void own_begin(void);
void own_begin(void) {
  kept.a = 3, to = 4, s = 5, zero = 6, film_0 = 7, film_state = 8, chip_text = 9;
  lit[2] = 8, sized[1] = 9;
  hits[0] = 1000;
  now.answer = 42, now.at[1] = v3(1, 2, 3), now.side = RIGHT;
  before[1].at[0].y = 9;
  land[2][3] = (Corner){7.5f, 200};
  spare.kind = 3;
  count = 4;
}

float own_state(int question);
float own_state(int question) {
  int row = count - 1;
  switch (question) {
  case 0: return now.answer + now.at[1].z * 100 + now.side;
  case 1: return land[2][row].high * steps[1] + land[2][row].kind * 10 + spare.kind * 10000;
  case 3: return inks[row & 1].b;
  case 2: return before[1].at[0].y + count * 100 + sizeof land;
  }
  return 0;
}

float own_names(int question, float x);
float own_names(int question, float x) {
  switch (question) {
  case 0: return kept.a + to * 10 + s * 100 + zero * 1000 + film_0 * 10000 + film_state * chip_text;
  case 1: return late[1] + early[1] * 10 + lit[2] * 100 + sized[1] * 1000;
  case 2: return look(0) + open_box((Boxed){{1, 2}, 3});
  }
  return x;
}
