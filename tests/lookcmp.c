// lookcmp.c: says whether two drawings of the same moments look the same. Single pixels along the
// edges of strokes may flip; a wrong tone, a missing or moved thing and lost lines may not.
//
//   lookcmp [-limits LIST] [-middle LIST] [-worst OUT.ppm] [-places N] [-names FILE] [-keep KEPT]
//           W H A B
//   lookcmp [-limits LIST] [-middle LIST] [-worst OUT.ppm] [-places N] -sum KEPT...
//
// LIST is any of psnr=N,ssim=N,off=N,area=N,thing=N, with commas between.
//
// A and B are files or pipes of raw rgb24 frames of W x H, as many in one as in the other. A line
// is printed for each frame, named from FILE (one name per line) or by its number, then the worst
// value of each measure and the middle one (the median; of two middle ones the worse). A pixel
// "differs" if one of its channels is more than 24 of 255 apart.
//
//   psnr   over all channels, in dB
//   ssim   mean structural similarity of the luma in windows of 8x8, step 4
//   off    percent of pixels that differ
//   area   largest difference of the mean colour of a block: signed differences are averaged, then
//          the largest channel is taken (0..255). Flipped edges cancel out here, a tone does not.
//          The block is 16 pixels square at 1080 lines, grows with H, and is at least 8.
//   thing  for thin things that area misses. A pixel is lost if no pixel of the other picture, at
//          its place or next to it (3x3), is within 24 of it; this is asked both ways round, so a
//          shift of one pixel is forgiven. thing is the percent of lost pixels in the worst block,
//          twice as wide as the block of area.
//
// Blocks start every half block, and the last ones end on the picture's edge. The place printed
// after area and thing is the top left corner of its block.
//
// -limits  a frame below psnr or ssim, or above off, area or thing, is marked FAIL.
// -middle  the same for the middle values. Single frames of two good drawings can be far apart, so
//          their limits must be wide; the middle of many frames is steady and can be held tightly,
//          which finds a small fault that is everywhere. It means little for a few frames.
// -worst   writes a picture of the N worst blocks of all frames (6), worst first, no two of the
//          same spot. Each row shows 160x100 pixels at twice the size: A, B, their difference x4.
// -keep    writes what was found, so that runs made side by side can be put together.
// -sum     puts those together: the worst and the middle of all their frames, and the worst places
//          of all. The places keep the rank their own run gave them; -limits says nothing here.
//
// Exit status: 0 all is well, 1 a limit is broken, 2 wrong use or wrong input.
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { PSNR, SSIM, OFF, AREA, THING, MEASURES };
enum { APART = 24, CROP_W = 160, CROP_H = 100, ZOOM = 2, GAP = 6, MOST_PLACES = 64, NAME = 128 };

static const struct {
  const char *name, *format;
  int least_is_worst;
  double usual; // ranks the places of -worst when no limit is given
} measure[MEASURES] = {
    {"psnr", "%.2f", 1, 0},  {"ssim", "%.4f", 1, 0},  {"off", "%.3f", 0, 0},
    {"area", "%.2f", 0, 6},  {"thing", "%.2f", 0, 3},
};

typedef struct {
  char name[NAME];
  double value[MEASURES];
  int x[MEASURES], y[MEASURES]; // only for area and thing
} Result;

typedef struct {
  double value[MEASURES];
  int has[MEASURES];
} Limits;

typedef struct {
  double score;
  long frame;
  int x, y; // top left corner of the crop
  int filled;
  char name[NAME];
  uint8_t crop[2][CROP_W * CROP_H * 3];
} Place;

static struct {
  int w, h;
  Limits frame, middle;
  Place *place;
  int nplaces, used;
} run;

static _Noreturn void stop(const char *what, const char *arg) {
  fprintf(stderr, "lookcmp: %s%s\n", what, arg);
  exit(2);
}

static void *need(size_t n) {
  void *p = malloc(n);
  if (!p)
    stop("out of memory", "");
  return p;
}

static int whole(const char *s, int most) {
  char *end;
  long v = strtol(s, &end, 10);
  if (end == s || *end || v < 1 || v > most)
    stop("not a usable number: ", s);
  return v;
}

static void read_limits(char *s, Limits *to) {
  for (char *part = strtok(s, ","); part; part = strtok(0, ",")) {
    char *eq = strchr(part, '='), *end;
    int m = 0;
    while (eq && m < MEASURES &&
           (strlen(measure[m].name) != (size_t)(eq - part) ||
            strncmp(part, measure[m].name, eq - part)))
      m++;
    if (!eq || m == MEASURES)
      stop("no such limit: ", part);
    to->value[m] = strtod(eq + 1, &end);
    if (end == eq + 1 || *end)
      stop("not a number: ", part);
    to->has[m] = 1;
  }
}

// ---- the worst places ----

static int same_spot(const Place *p, int x, int y) {
  return abs(p->x - x) < CROP_W && abs(p->y - y) < CROP_H;
}

// the new place, or 0 if it is not among the worst
static Place *offer(double score, long frame, int x, int y) {
  if (run.used == run.nplaces && score <= run.place[run.used - 1].score)
    return 0;
  for (int i = 0; i < run.used; i++)
    if (same_spot(&run.place[i], x, y) && run.place[i].score >= score)
      return 0;
  int n = 0;
  for (int i = 0; i < run.used; i++)
    if (!same_spot(&run.place[i], x, y))
      run.place[n++] = run.place[i];
  int at = n;
  while (at && run.place[at - 1].score < score)
    at--;
  if (at == run.nplaces)
    return 0;
  if (n == run.nplaces)
    n--;
  memmove(&run.place[at + 1], &run.place[at], (n - at) * sizeof *run.place);
  run.place[at] = (Place){.score = score, .frame = frame, .x = x, .y = y};
  run.used = n + 1;
  return &run.place[at];
}

// v held between 0 and most; 0 if the picture is smaller than a crop (most below 0)
static int within(int v, int most) {
  v = v > most ? most : v;
  return v < 0 ? 0 : v;
}

// a crop around the block, kept inside the picture if the picture is large enough
static void offer_block(int m, double value, long frame, int x, int y, int size) {
  if (!run.nplaces || value <= 0)
    return;
  int given = run.frame.has[m] && run.frame.value[m] > 0;
  double limit = given ? run.frame.value[m] : measure[m].usual;
  offer(value / limit, frame, within(x + size / 2 - CROP_W / 2, run.w - CROP_W),
        within(y + size / 2 - CROP_H / 2, run.h - CROP_H));
}

// frames are not kept, so the crops are copied while their frame is still here
static void fill_places(long frame, const char *name, const uint8_t *a, const uint8_t *b) {
  for (int i = 0; i < run.used; i++) {
    Place *p = &run.place[i];
    if (p->frame != frame || p->filled)
      continue;
    for (int y = 0; y < CROP_H && p->y + y < run.h; y++) {
      size_t from = ((size_t)(p->y + y) * run.w + p->x) * 3;
      size_t n = (run.w - p->x < CROP_W ? run.w - p->x : CROP_W) * 3;
      memcpy(p->crop[0] + y * CROP_W * 3, a + from, n);
      memcpy(p->crop[1] + y * CROP_W * 3, b + from, n);
    }
    p->filled = 1;
    strcpy(p->name, name);
  }
}

static void write_places(const char *path) {
  int cw = CROP_W * ZOOM, ch = CROP_H * ZOOM, width = 3 * cw + 2 * GAP;
  int rows = run.used ? run.used : 1;
  FILE *f = fopen(path, "wb");
  uint8_t *line = need(width * 3);
  if (!f)
    stop("cannot write ", path);
  fprintf(f, "P6\n%d %d\n255\n", width, rows * (ch + GAP) - GAP);
  for (int i = 0; i < rows; i++)
    for (int y = i ? -GAP : 0; y < ch; y++) {
      memset(line, 128, width * 3);
      for (int x = 0; run.used && y >= 0 && x < cw; x++) {
        size_t from = ((size_t)(y / ZOOM) * CROP_W + x / ZOOM) * 3;
        for (int k = 0; k < 3; k++) {
          int a = run.place[i].crop[0][from + k], b = run.place[i].crop[1][from + k];
          int d = 4 * abs(a - b);
          line[x * 3 + k] = a;
          line[(cw + GAP + x) * 3 + k] = b;
          line[(2 * (cw + GAP) + x) * 3 + k] = d > 255 ? 255 : d;
        }
      }
      fwrite(line, 3, width, f);
    }
  if (ferror(f) | fclose(f))
    stop("cannot write ", path);
  free(line);
}

// ---- the measures ----

static int apart(const uint8_t *a, const uint8_t *b) {
  int r = abs(a[0] - b[0]), g = abs(a[1] - b[1]), l = abs(a[2] - b[2]);
  int most = r > g ? r : g;
  return l > most ? l : most;
}

// is there a pixel like this one in the other picture, at x y or next to it?
static int near_by(const uint8_t *pixel, const uint8_t *other, int x, int y) {
  for (int v = y > 0 ? y - 1 : 0; v <= y + 1 && v < run.h; v++)
    for (int u = x > 0 ? x - 1 : 0; u <= x + 1 && u < run.w; u++)
      if (apart(pixel, other + ((size_t)v * run.w + u) * 3) <= APART)
        return 1;
  return 0;
}

// psnr and off; marks the lost pixels on the way
static void pixels(const uint8_t *a, const uint8_t *b, uint8_t *lost, Result *r) {
  uint64_t squares = 0;
  size_t off = 0, all = (size_t)run.w * run.h;
  for (int y = 0; y < run.h; y++)
    for (int x = 0; x < run.w; x++) {
      size_t i = (size_t)y * run.w + x;
      const uint8_t *p = a + i * 3, *q = b + i * 3;
      for (int k = 0; k < 3; k++)
        squares += (p[k] - q[k]) * (p[k] - q[k]);
      lost[i] = 0;
      if (apart(p, q) <= APART)
        continue;
      off++;
      // only a pixel that differs in place can be lost, which keeps the search cheap
      lost[i] = !near_by(p, b, x, y) || !near_by(q, a, x, y);
    }
  r->value[PSNR] = squares ? 10 * log10(255. * 255. * 3 * all / squares) : INFINITY;
  r->value[OFF] = 100. * off / all;
}

typedef struct {
  int a, b, aa, bb, ab;
} Sums;

static int luma(const uint8_t *p) { return (77 * p[0] + 150 * p[1] + 29 * p[2]) >> 8; }

static void cell_row(const uint8_t *a, const uint8_t *b, Sums *row, int cells) {
  memset(row, 0, cells * sizeof *row);
  for (int y = 0; y < 4; y++)
    for (int x = 0; x < cells * 4; x++) {
      size_t i = ((size_t)y * run.w + x) * 3;
      int p = luma(a + i), q = luma(b + i);
      Sums *s = &row[x / 4];
      s->a += p;
      s->b += q;
      s->aa += p * p;
      s->bb += q * q;
      s->ab += p * q;
    }
}

// windows of 8x8 are put together from four cells of 4x4, so each pixel is summed once
static double ssim(const uint8_t *a, const uint8_t *b) {
  const double n = 64, c1 = 6.5025 * n * n, c2 = 58.5225 * n * n;
  int cols = run.w / 4, rows = run.h / 4;
  Sums *above = need(cols * sizeof *above), *below = need(cols * sizeof *below);
  double sum = 0;
  cell_row(a, b, above, cols);
  for (int j = 1; j < rows; j++) {
    size_t start = (size_t)j * 4 * run.w * 3;
    cell_row(a + start, b + start, below, cols);
    for (int i = 0; i + 1 < cols; i++) {
      double sa = above[i].a + above[i + 1].a + below[i].a + below[i + 1].a;
      double sb = above[i].b + above[i + 1].b + below[i].b + below[i + 1].b;
      double saa = above[i].aa + above[i + 1].aa + below[i].aa + below[i + 1].aa;
      double sbb = above[i].bb + above[i + 1].bb + below[i].bb + below[i + 1].bb;
      double sab = above[i].ab + above[i + 1].ab + below[i].ab + below[i + 1].ab;
      double va = n * saa - sa * sa, vb = n * sbb - sb * sb, cov = n * sab - sa * sb;
      sum += (2 * sa * sb + c1) * (2 * cov + c2) / ((sa * sa + sb * sb + c1) * (va + vb + c2));
    }
    Sums *t = above;
    above = below;
    below = t;
  }
  free(above);
  free(below);
  return sum / ((double)(cols - 1) * (rows - 1));
}

// where the block after the one at `at` starts; the last one ends on the edge
static int next_block(int at, int size, int length) {
  int end = length - size, next = at + size / 2;
  return at >= end ? length : next > end ? end : next;
}

// area or thing: the worst block of one size
static void blocks(int m, int size, const uint8_t *a, const uint8_t *b, const uint8_t *lost,
                   long frame, Result *r) {
  int bw = size < run.w ? size : run.w, bh = size < run.h ? size : run.h;
  int (*column)[3] = need(run.w * sizeof *column);
  r->value[m] = 0;
  r->x[m] = r->y[m] = 0;
  for (int y = 0; y < run.h; y = next_block(y, bh, run.h)) {
    memset(column, 0, run.w * sizeof *column);
    for (int v = y; v < y + bh; v++)
      for (int x = 0; x < run.w; x++) {
        size_t i = (size_t)v * run.w + x;
        if (m == THING)
          column[x][0] += lost[i];
        else
          for (int k = 0; k < 3; k++)
            column[x][k] += a[i * 3 + k] - b[i * 3 + k];
      }
    for (int x = 0; x < run.w; x = next_block(x, bw, run.w)) {
      int sum[3] = {0, 0, 0};
      for (int u = x; u < x + bw; u++)
        for (int k = 0; k < 3; k++)
          sum[k] += column[u][k];
      int most = 0;
      for (int k = 0; k < 3; k++)
        most = abs(sum[k]) > most ? abs(sum[k]) : most;
      double value = (m == THING ? 100. : 1.) * most / (bw * bh);
      if (value > r->value[m]) {
        r->value[m] = value;
        r->x[m] = x;
        r->y[m] = y;
      }
      offer_block(m, value, frame, x, y, size);
    }
  }
  free(column);
}

// ---- frames and lines ----

// 1: a whole frame was read; 0: the file has ended between two frames
static int read_frame(FILE *f, uint8_t *frame, size_t bytes, const char *path) {
  size_t got = fread(frame, 1, bytes, f);
  if (got == bytes)
    return 1;
  if (ferror(f))
    stop("cannot read ", path);
  if (got)
    stop("a frame is cut short in ", path);
  return 0;
}

static void frame_name(FILE *names, long frame, char *name, int size) {
  if (names && fgets(name, size, names)) {
    if (!strchr(name, '\n')) // the rest of a long line is not the next name
      for (int c = 0; c != '\n' && c != EOF;)
        c = getc(names);
    name[strcspn(name, "\r\n")] = 0;
    if (*name)
      return;
  }
  snprintf(name, size, "%ld", frame);
}

static int breaks(const Limits *limits, int m, double value) {
  return limits->has[m] &&
         (measure[m].least_is_worst ? value < limits->value[m] : value > limits->value[m]);
}

static void print_value(int m, double value) {
  printf("  %s ", measure[m].name);
  printf(measure[m].format, value);
}

// ends a line with the names of the measures that break their limits
static int verdict(const Limits *limits, const double *value) {
  int bad = 0;
  for (int m = 0; m < MEASURES; m++)
    if (breaks(limits, m, value[m]))
      printf("%s %s", bad++ ? "" : "  FAIL", measure[m].name);
  printf("\n");
  return bad > 0;
}

static int print_frame(const Result *r) {
  printf("%s", r->name);
  for (int m = 0; m < MEASURES; m++) {
    print_value(m, r->value[m]);
    if ((m == AREA || m == THING) && r->value[m] > 0)
      printf(" at %d %d", r->x[m], r->y[m]);
  }
  return verdict(&run.frame, r->value);
}

static int rising(const void *a, const void *b) {
  double x = *(const double *)a, y = *(const double *)b;
  return (x > y) - (x < y);
}

// the worst value of each measure with its frame, and the middle value; 1 if that breaks a limit
static int print_summary(const Result *all, long n) {
  double *sorted = need(n * sizeof *sorted), middle[MEASURES];
  printf("WORST of %ld frames:", n);
  for (int m = 0; m < MEASURES; m++) {
    int lower = measure[m].least_is_worst;
    long at = 0;
    for (long i = 0; i < n; i++) {
      sorted[i] = all[i].value[m];
      if (lower ? sorted[i] < all[at].value[m] : sorted[i] > all[at].value[m])
        at = i;
    }
    qsort(sorted, n, sizeof *sorted, rising);
    middle[m] = sorted[lower ? (n - 1) / 2 : n / 2];
    print_value(m, all[at].value[m]);
    printf(" (%s)", all[at].name);
  }
  printf("\nMIDDLE of %ld frames:", n);
  for (int m = 0; m < MEASURES; m++)
    print_value(m, middle[m]);
  free(sorted);
  return verdict(&run.middle, middle);
}

// ---- runs made side by side ----

static void keep(const char *path, const Result *all, long n) {
  FILE *f = fopen(path, "wb");
  if (!f)
    stop("cannot write ", path);
  fwrite(&n, sizeof n, 1, f);
  fwrite(all, sizeof *all, n, f);
  fwrite(&run.used, sizeof run.used, 1, f);
  if (run.used)
    fwrite(run.place, sizeof *run.place, run.used, f);
  if (ferror(f) | fclose(f))
    stop("cannot write ", path);
}

static void take(void *to, size_t size, size_t n, FILE *f, const char *path) {
  if (fread(to, size, n, f) != n)
    stop("not a whole kept run: ", path);
}

// adds the frames of one kept run to all, and its places to the worst places
static Result *add_kept(const char *path, Result *all, long *n) {
  FILE *f = fopen(path, "rb");
  long more;
  int used;
  if (!f)
    stop("cannot open ", path);
  take(&more, sizeof more, 1, f, path);
  if (more < 1 || more > 1000000)
    stop("not a whole kept run: ", path);
  all = realloc(all, (*n + more) * sizeof *all);
  if (!all)
    stop("out of memory", "");
  take(all + *n, sizeof *all, more, f, path);
  *n += more;
  take(&used, sizeof used, 1, f, path);
  Place *from = need(sizeof *from);
  while (used-- > 0) {
    take(from, sizeof *from, 1, f, path);
    Place *to = run.nplaces ? offer(from->score, 0, from->x, from->y) : 0;
    if (to)
      *to = *from;
  }
  free(from);
  fclose(f);
  return all;
}

static void show_places(const char *path) {
  write_places(path);
  for (int k = 0; k < run.used; k++)
    printf("place %d: %s, %dx%d from %d %d\n", k + 1, run.place[k].name, CROP_W, CROP_H,
           run.place[k].x, run.place[k].y);
}

static void end_report(void) {
  if (fflush(stdout) || ferror(stdout))
    stop("cannot write the report", "");
}

static int sum_up(char **path, int paths, const char *worst_path) {
  Result *all = 0;
  long n = 0;
  if (paths < 1)
    stop("-sum needs a kept run", "");
  for (int i = 0; i < paths; i++)
    all = add_kept(path[i], all, &n);
  int bad = print_summary(all, n);
  if (worst_path)
    show_places(worst_path);
  end_report();
  return bad;
}

int main(int argc, char **argv) {
  const char *worst_path = 0, *names_path = 0, *keep_path = 0;
  int i = 1, places = 6;
  for (; i + 1 < argc && argv[i][0] == '-' && strcmp(argv[i], "-sum"); i += 2)
    if (!strcmp(argv[i], "-limits"))
      read_limits(argv[i + 1], &run.frame);
    else if (!strcmp(argv[i], "-middle"))
      read_limits(argv[i + 1], &run.middle);
    else if (!strcmp(argv[i], "-worst"))
      worst_path = argv[i + 1];
    else if (!strcmp(argv[i], "-places"))
      places = whole(argv[i + 1], MOST_PLACES);
    else if (!strcmp(argv[i], "-names"))
      names_path = argv[i + 1];
    else if (!strcmp(argv[i], "-keep"))
      keep_path = argv[i + 1];
    else
      stop("unknown option ", argv[i]);
  if (worst_path) {
    run.nplaces = places;
    run.place = need(places * sizeof *run.place);
  }
  if (i < argc && !strcmp(argv[i], "-sum"))
    return sum_up(argv + i + 1, argc - i - 1, worst_path);
  if (argc - i != 4)
    stop("see the top of lookcmp.c", "");
  run.w = whole(argv[i], 16384);
  run.h = whole(argv[i + 1], 16384);
  if (run.w < 8 || run.h < 8)
    stop("the picture must be at least 8x8", "");
  int block = (run.h * 16 + 540) / 1080;
  block = block < 8 ? 8 : block;

  const char *path[2] = {argv[i + 2], argv[i + 3]};
  FILE *in[2], *names = 0;
  uint8_t *frame[2];
  size_t bytes = (size_t)run.w * run.h * 3;
  for (int k = 0; k < 2; k++) {
    if (!(in[k] = fopen(path[k], "rb")))
      stop("cannot open ", path[k]);
    frame[k] = need(bytes);
  }
  if (names_path && !(names = fopen(names_path, "r")))
    stop("cannot open ", names_path);
  uint8_t *lost = need(bytes / 3);

  Result *all = 0;
  long n = 0, room = 0, failed = 0;
  setvbuf(stdout, 0, _IOLBF, 0);
  for (;; n++) {
    int more = read_frame(in[0], frame[0], bytes, path[0]);
    if (more != read_frame(in[1], frame[1], bytes, path[1]))
      stop("fewer frames than in the other input: ", path[more]);
    if (!more)
      break;
    if (n == room) {
      room = room ? room * 2 : 256;
      all = realloc(all, room * sizeof *all);
      if (!all)
        stop("out of memory", "");
    }
    Result *r = &all[n];
    pixels(frame[0], frame[1], lost, r);
    r->value[SSIM] = ssim(frame[0], frame[1]);
    blocks(AREA, block, frame[0], frame[1], lost, n, r);
    blocks(THING, 2 * block, frame[0], frame[1], lost, n, r);
    frame_name(names, n, r->name, sizeof r->name);
    fill_places(n, r->name, frame[0], frame[1]);
    failed += print_frame(r);
  }
  if (!n)
    stop("no frames in ", path[0]);
  int middle_bad = print_summary(all, n);
  if (worst_path)
    show_places(worst_path);
  if (keep_path)
    keep(keep_path, all, n);
  for (int m = 0; m < MEASURES; m++)
    if (run.frame.has[m]) {
      printf("%ld of %ld frames break a limit\n", failed, n);
      break;
    }
  end_report();
  return failed > 0 || middle_bad;
}
