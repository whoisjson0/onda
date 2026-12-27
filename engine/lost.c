// lost.c: what has a place, a size or a direction that is no number is not drawn, or drawn wrongly,
// and one does not see why. It is found while the lists are filled, and told once in a shot for each
// line of the film (in a film in C for each material). With -ffast-math only is_number() sees it.
#include "internal.h"
#include <stdio.h>
#include <string.h>

static const char *const what[] = {
    [LOST_CORNER] = "a corner of a triangle is no number, and it is not drawn",
    [LOST_WAY] = "a triangle has a direction, or a place for its strokes, that is no number: "
                 "its colours are wrong",
    [LOST_LINE] = "a line has a place, a width or a colour that is no number: it is not drawn",
    [LOST_POWDER] = "powder has a place, a size or a density that is no number: it is not drawn",
};
static const char advice[] = "Often it is pow() or sqrt() of something below 0, acos() beyond 1, "
                             "or 0 / 0: max(..., 0) helps";
typedef struct {
  const char *line; // of the film, or 0
  int kind, mat;
} Lost;
static Lost told[256];
static int n_told;

static int is_new(Lost l) {
  for (int i = 0; i < n_told; i++)
    if (told[i].kind == l.kind && (l.line ? told[i].line && !strcmp(told[i].line, l.line)
                                          : !told[i].line && told[i].mat == l.mat))
      return 0;
  if (n_told == COUNT(told))
    return 0;
  told[n_told++] = l;
  return 1;
}
void lost_from_here(void) { n_told = 0; } // another shot

static void begin(const Frame *f, const char *line) {
  fprintf(stderr, "film: shot %d \"%s\": ", (int)(f->shot - film.shots) + 1, f->shot->name);
  if (line)
    fprintf(stderr, "%s", line);
}
void lost(const Frame *f, int kind, int mat, int id) {
  const char *line = line_at_work();
  // of a line whose points are told of, the triangles are no news
  if (line && !is_new((Lost){line, LOST_POINTS, 0}))
    return;
  if (line)
    n_told--;
  if (!is_new((Lost){line, kind, mat}))
    return;
  begin(f, line);
  if (mat >= 0)
    fprintf(stderr, "%s%s, id %d", line ? ", " : "", materials[mat].name, id);
  fprintf(stderr, "%s%s. %s\n", line || mat >= 0 ? ": " : "", what[kind], advice);
}

// The points of one surface, row after row, wide in each; wide 0: one after the other along a way.
void onda_check_points(const Frame *f, const char *shape, int length, const V *p, int n, int wide) {
  V all = {0, 0, 0};
  for (int i = 0; i < n; i++)
    all = add(all, p[i]);
  if (is_place(all))
    return;
  int none = 0, first = -1;
  for (int i = 0; i < n; i++)
    if (!is_place(p[i])) {
      none++;
      first = first < 0 ? i : first;
    }
  const char *line = line_at_work();
  if (!none || !is_new((Lost){line, LOST_POINTS, 0}))
    return;
  begin(f, line);
  fprintf(stderr, "%s%.*s: some of its points are no numbers, and it is not drawn there ",
          line ? ", " : "", length, shape);
  fprintf(stderr, "(%d of %d, the first ", none, n);
  if (wide)
    fprintf(stderr, "in row %d, column %d). %s\n", first / wide, first % wide, advice);
  else
    fprintf(stderr, "is number %d, counted from 0). %s\n", first, advice);
}
