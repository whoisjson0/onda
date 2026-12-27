// Stand-in for engine/onda.h, for tests/cli.sh: just what tests/cli_film.c uses.
#pragma once
typedef struct { float x, y, z; } V;
enum { SKY = 0, GROUND = 1 };
typedef struct { V ink[32][3], band[7], sun, haze, under, lit[3]; } Look;
typedef struct Shot Shot;
typedef struct Frame {
  float t;
  const Shot *shot;
} Frame;
typedef struct { int tone; } Spot;
typedef struct {
  const char *name;
  int ink;
  V (*paint)(const Frame *f, Spot *s);
} Material;
struct Shot {
  float seconds;
  void (*scene)(Frame *f);
  const char *name;
  int hold;
};
typedef struct {
  const Shot *shots;         int n_shots;
  const Look *looks;         int n_looks;
  const Material *materials; int n_materials;
  void (*world)(Frame *f);
} Film;
void camera(Frame *f, V from, V at, float degrees, float roll, float shake);
#define COUNT(a) ((int)(sizeof(a) / sizeof *(a)))
extern const Film film;
