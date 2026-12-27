// pixels.c: measures raw rgb24 pictures for tests/engine.sh. X0 Y0 X1 Y1 are percent of the size.
//
//   pixels W H count COLOUR X0 Y0 X1 Y1 < picture   pixels nearest to that colour in the box
//   pixels W H edge x|y X0 Y0 X1 Y1 < picture       sharpest step along x or y, mean of all lines
//   pixels W H width x|y X0 Y0 X1 Y1 < picture      tenths of a pixel from one change of colour to
//                                                   the next along x or y, mean of the box
//   pixels W H differ A B [X0 Y0 X1 Y1]             pixels that differ visibly between two files
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const struct {
  const char *name;
  int c[3];
} colours[] = {
    {"red", {230, 26, 26}},     {"green", {26, 230, 26}},   {"blue", {26, 26, 230}},
    {"purple", {102, 13, 102}}, {"white", {250, 250, 250}}, {"yellow", {230, 230, 26}},
    {"black", {0, 0, 0}},
};

static _Noreturn void stop(const char *what) {
  fprintf(stderr, "pixels: %s\n", what);
  exit(2);
}

static unsigned char *load(FILE *file, size_t size) { // the last picture in the file
  unsigned char *p = malloc(size), *next = malloc(size);
  if (!file || !p || !next || fread(p, 1, size, file) != size)
    stop("no whole picture to read");
  while (fread(next, 1, size, file) == size)
    memcpy(p, next, size);
  return p;
}

static int nearest(const unsigned char *p) {
  int best = 0, least = 1 << 30;
  for (int i = 0; i < (int)(sizeof colours / sizeof *colours); i++) {
    int d = 0;
    for (int k = 0; k < 3; k++)
      d += (p[k] - colours[i].c[k]) * (p[k] - colours[i].c[k]);
    if (d < least) {
      least = d;
      best = i;
    }
  }
  return best;
}

static int step_between(const unsigned char *a, const unsigned char *b) {
  return abs(a[0] - b[0]) + abs(a[1] - b[1]) + abs(a[2] - b[2]);
}

static int edge(const unsigned char *p, int w, const int *box, int along_x) {
  int first = along_x ? box[1] : box[0], end = along_x ? box[3] : box[2];
  int from = along_x ? box[0] : box[1], to = along_x ? box[2] : box[3];
  long sum = 0;
  for (int line = first; line < end; line++) {
    int most = 0;
    for (int at = from; at < to - 1; at++) {
      size_t i = along_x ? (size_t)line * w + at : (size_t)at * w + line;
      int step = step_between(p + i * 3, p + (i + (along_x ? 1 : w)) * 3);
      if (step > most)
        most = step;
    }
    sum += most;
  }
  return sum / (end - first);
}

static int width(const unsigned char *p, int w, const int *box, int along_x) {
  long pixels = 0, changes = 0;
  for (int y = box[1]; y < box[3]; y++)
    for (int x = box[0]; x < box[2]; x++, pixels++) {
      size_t i = (size_t)y * w + x, before = along_x ? i - 1 : i - w;
      if (along_x ? x > box[0] : y > box[1])
        changes += nearest(p + i * 3) != nearest(p + before * 3);
    }
  return pixels * 10 / (changes + 1);
}

static void read_box(char **argv, int w, int h, int *box) {
  for (int k = 0; k < 4; k++)
    box[k] = atoi(argv[k]) * (k % 2 ? h : w) / 100;
}

int main(int argc, char **argv) {
  if (argc < 6)
    stop("see the top of pixels.c");
  int w = atoi(argv[1]), h = atoi(argv[2]), n = 0, box[4] = {0, 0, w, h};
  size_t size = (size_t)w * h * 3;
  if (!strcmp(argv[3], "differ")) {
    unsigned char *a = load(fopen(argv[4], "rb"), size), *b = load(fopen(argv[5], "rb"), size);
    if (argc == 10)
      read_box(argv + 6, w, h, box);
    for (int y = box[1]; y < box[3]; y++)
      for (size_t x = box[0], i = ((size_t)y * w + x) * 3; x < (size_t)box[2]; x++, i += 3)
        n += step_between(a + i, b + i) > 24;
    printf("%d\n", n);
    return 0;
  }
  if (argc != 9)
    stop("see the top of pixels.c");
  read_box(argv + 5, w, h, box);
  unsigned char *p = load(stdin, size);
  if (!strcmp(argv[3], "edge")) {
    printf("%d\n", edge(p, w, box, argv[4][0] == 'x'));
    return 0;
  }
  if (!strcmp(argv[3], "width")) {
    printf("%d\n", width(p, w, box, argv[4][0] == 'x'));
    return 0;
  }
  for (int y = box[1]; y < box[3]; y++)
    for (int x = box[0]; x < box[2]; x++)
      n += !strcmp(colours[nearest(p + ((size_t)y * w + x) * 3)].name, argv[4]);
  printf("%d\n", n);
  return 0;
}
