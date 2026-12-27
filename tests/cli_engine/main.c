// Stand-in for the engine, for tests/cli.sh. Same arguments and output as the real film program,
// but a frame is one flat colour: red, green, blue, white for shots 1 to 4. With -chip it draws
// the same without a graphics chip. ONDA_CALLS=FILE: the arguments of every run are added to it, ONDA_PICK before them.
// ONDA_TEST=memory:SHOT:MB: pieces of that shot, or with 0 of all, take so much for three seconds.
// ONDA_STOPPED=SHOT:TIMES: so many times the drawing of that shot ends after two pictures as when
// macOS stops the graphics chip. They are counted in the file `stopped`. With 0 as SHOT it is -check.
// ONDA_COST=FILE: the numbers that the real one writes there are always the same here; with
// ONDA_TEST=silent there are none, with nonsense they are no numbers.
// ONDA_TEST=box:SHOT: a grey box is in that shot from its 19th picture on, for onda sheet to find.
// A film whose camera has 41 degrees in a picture gets the same box there: so one version can differ from another.
#include "onda.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>

static float opened;
void camera(Frame *f, V from, V at, float degrees, float roll, float shake) {
  (void)f, (void)from, (void)at, (void)roll, (void)shake;
  opened = degrees;
}
static int start(int shot, int rate) {
  int n = 0;
  for (int i = 0; i < shot; i++)
    n += (int)(film.shots[i].seconds * rate + .5f);
  return n;
}
static void note_call(int c, char **v) {
  const char *path = getenv("ONDA_CALLS");
  FILE *f = path ? fopen(path, "a") : 0;
  if (!f)
    return;
  const char *pick = getenv("ONDA_PICK");
  if (pick)
    fprintf(f, "[%s] ", pick);
  for (int i = 1; i < c; i++)
    fprintf(f, "%s%s", v[i], i < c - 1 ? " " : "\n");
  fclose(f);
}

static void stop_as_macos(void) {
  int shot = 0, times = 0, been = 0;
  const char *wish = getenv("ONDA_STOPPED");
  FILE *f = wish && sscanf(wish, "%d:%d", &shot, &times) == 2 ? fopen("stopped", "a+") : 0;
  if (!f)
    return;
  rewind(f);
  while (fgetc(f) != EOF)
    been++;
  if (been >= times) {
    fclose(f);
    return;
  }
  fputc('x', f);
  fclose(f);
  fflush(stdout);
  fprintf(stderr, "film: macOS stopped a drawing on the graphics chip because the screen could not keep up\n");
  exit(75);
}


#ifdef ONDA_METAL
const char *gpu_name(void); // gpu_metal.m
extern const char onda_chip_text[];
size_t onda_film_state(void *to);

static _Noreturn void check_chip(void) {
  const char *test = getenv("ONDA_TEST"), *stopped = getenv("ONDA_STOPPED");
  if (stopped && !atoi(stopped))
    stop_as_macos();
  if (test && !strcmp(test, "nocheck"))
    fprintf(stderr, "film: the stand-in chip says no\n");
  else if (test && !strcmp(test, "badcode"))
    fprintf(stderr, "film: it did not compile:\n\nprogram_source:7:1: error: no such thing\nmore\n");
  else if (strcmp(gpu_name(), "stand-in") || !strstr(onda_chip_text, "film_paint") || !onda_film_state(0))
    fprintf(stderr, "film: the stand-in was not built as it should be\n");
  else
    exit(0);
  exit(1);
}
#endif

static int byte(double v) { return (int)(v + .5); }

// One frame in nv12, BT.709 limited range: what ffmpeg makes of the rgb24 frame of this colour.
static int write_nv12(const unsigned char *rgb, int w, int h) {
  double r = rgb[0] / 255., g = rgb[1] / 255., b = rgb[2] / 255.;
  double y = .2126 * r + .7152 * g + .0722 * b;
  unsigned char *p = malloc((size_t)w * h * 3 / 2);
  memset(p, byte(16 + 219 * y), (size_t)w * h);
  for (size_t i = (size_t)w * h; i < (size_t)w * h * 3 / 2; i += 2) {
    p[i] = byte(128 + 224 * (b - y) / 1.8556);
    p[i + 1] = byte(128 + 224 * (r - y) / 1.5748);
  }
  int good = fwrite(p, (size_t)w * h * 3 / 2, 1, stdout) == 1;
  free(p);
  return good;
}

// film -live FD PLACES W H [RATE], as engine/live.c does it. The first bytes tell frame and pass.
static int live(int c, char **v, const unsigned char colour[4][3]) {
  int places = atoi(v[2]), W = atoi(v[3]), H = atoi(v[4]), rate = c > 5 ? atoi(v[5]) : 24;
  size_t size = ((size_t)W * H * 3 + 16383) / 16384 * 16384;
  unsigned char *memory = mmap(0, size * places, PROT_READ | PROT_WRITE, MAP_SHARED, atoi(v[1]), 0);
  int n, pass, place;
  if (memory == MAP_FAILED)
    return 1;
  for (int i = 0; i < film.n_shots; i++)
    printf("shot\t%d\t%d\t%d\t%s\n", start(i, rate), start(i + 1, rate),
           film.shots[i].hold == 2 ? 2 : 1, film.shots[i].name);
  printf("ready\nopen\n");
  fflush(stdout);
  while (scanf("%d %d %d", &n, &pass, &place) == 3) {
    int s = 0;
    while (n >= start(s + 1, rate))
      s++;
    Frame now = {(float)(n - start(s, rate)) / rate, &film.shots[s]};
    film.shots[s].scene(&now);
    if (film.world)
      film.world(&now);
    unsigned char *to = memory + size * place;
    for (int i = 0; i < 3 * W * H; i++)
      to[i] = colour[s % 4][i % 3];
    to[0] = n % 256;
    to[1] = pass;
    printf("%d %d %d\n", n, pass, place);
    fflush(stdout);
  }
  return 0;
}

static void take_memory(int megabytes) { // slowly, so that onda can see it grow
  for (int i = 0; i < megabytes; i += 10) {
    volatile unsigned char *some = malloc(10 << 20);
    for (int k = 0; some && k < 10 << 20; k += 512)
      some[k] = (unsigned char)(k >> 9);
    usleep(10000);
  }
  sleep(3);
}

// W H PASS -report NUMBER RATE X,Y...: another answer for each X from 1 to 4. ONDA_TEST=mute: none.
static int report(int c, char **v) {
  static const char *const answers[] = {
      "seen\tGround\t1\t5\ndistance\t9.50\nplace\t1.00\t0.00\t-2.50\ntone\tlit\tsun\t0.600\n"
      "colour\t#A0B0C0\n",
      "sky\ncolour\t#102030\nover\tline\n",
      "seen\tVeil\t7\t8\tcurtain\tfilm.onda:7\t\tfilm.onda:9\ndistance\t3.00\nplace\t0.00\t1.00\t2.00\ntone\tshade\tshadow\t0.300\n"
      "thrower\tRoof\t2\t9\troof\tlibrary/hut/hut.onda:3\thut\t\ncolour\t#000000\nbehind\tWall\t4\t3\ndistance\t12.00\n",
      "seen\tWall\t4\t3\ndistance\t8.00\nplace\t0.00\t1.00\t2.00\ntone\tshade\tshadow\t0.300\n"
      "caster\tHill\t6\t0\ncolour\t#000000\n",
      "seen\tWall\t4\t3\ndistance\t8.00\nplace\t0.00\t1.00\t2.00\ntone\tshade\taway\t-0.300\n"
      "colour\t#000000\n"};
  const char *test = getenv("ONDA_TEST");
  int slow = test && !strcmp(test, "slow");
  int end = start(film.n_shots, atoi(v[6]));
  printf("prepared\t%s\nframes\t%d\n", slow ? "7.1" : "0.0", end);
  if (atoi(v[5]) >= end)
    return 0;
  for (int i = 7; i < c && !(test && !strcmp(test, "mute")); i++) {
    int x = atoi(v[i]);
    printf("at\t%d\t%d\n%s", x, atoi(strchr(v[i], ',') + 1), answers[x > 0 && x < 5 ? x : 0]);
  }
  return 0;
}

// W H PASS -layers NUMBER RATE and -faults FIRST END RATE. ONDA_TEST=layers: with two faults, else none;
// early: such a film; plain: nothing see-through in it; mute: no answer.
static int layers(int c, char **v) {
  const char *test = getenv("ONDA_TEST");
  int is_one = !strcmp(v[4], "-layers"), is_wrong = test && !strcmp(test, "layers");
  if (c < 7 + !is_one || (test && !strcmp(test, "mute")))
    return 0;
  if (is_one)
    printf("sky\t0.20000\n"
           "layer\tthe ground\t\t\tgrass\t0.50000\t0.50000\t4.00\t900.00\t20.00\t0.000\t0.000\t0\t0\t0.5000\t0.8000\n"
           "layer\train\tfilm.onda:9\tVeil\tveil\t0.02000\t0.08000\t2900.00\t3200.00\t3100.00\t0.000\t0.000\t0\t1\t0.2000\t0.2000\n"
           "layer\tcloud\tfilm.onda:8\t\tcloud\t0.10000\t0.10000\t2500.00\t4300.00\t3000.00\t32.000\t1.000\t0\t2\t0.3000\t0.2000\n"
           "layer\tbird\tfilm.onda:7\t\tbird\t0.00040\t0.00040\t30.00\t31.00\t30.00\t-1.000\t2.000\t0\t3\t0.7000\t0.3000\n");
  if (is_one && is_wrong)
    printf("fault\t1\t2\nfault\t1\t-1\n");
  if (test && !strcmp(test, "early"))
    printf("looked\t0\t0\nearly\n");
  else
    printf("looked\t%s\n", test && !strcmp(test, "plain") ? "0\t0" : "2\t14");
  if (is_wrong && !is_one)
    printf("through\t36\t38\t37\tVeil\train\tfilm.onda:9\t\tbird\tfilm.onda:7\t\t0.00150\t0.00150\t"
           "29.00\t32.00\t30.00\t31.00\t0.7000\t0.3000\t0.8000\t0.4000\t0\n");
  if (is_wrong)
    printf("through\t0\t35\t12\tVeil\train\tfilm.onda:9\t\tcloud\tlibrary/sky/sky.onda:3\tsky\t0.01500\t0.00200\t"
           "2900.00\t3200.00\t2500.00\t4300.00\t0.1000\t0.1000\t0.4000\t0.3000\t1\n"
           "still\t0\t47\t24\tVeil\train\tfilm.onda:9\t\t0.02000\t1\t0\n");
  return 0;
}

int main(int c, char **v) {
  alarm(180); // one that a test hangs and leaves behind ends by itself
  static const unsigned char colour[4][3] = {{200, 0, 0}, {0, 200, 0}, {0, 0, 200}, {200, 200, 200}};
  int out_w = 0, out_h = 0;
  note_call(c, v);
  if (c > 1 && !strcmp(v[1], "-sound"))
    return 0; // its films are silent
  if (c > 1 && !strcmp(v[1], "-chip")) {
#ifdef ONDA_METAL
    if (c > 2 && !strcmp(v[2], "-check"))
      check_chip();
    int words = 1;
    if (c > 4 && !strcmp(v[2], "-nv12")) {
      out_w = atoi(v[3]);
      out_h = atoi(v[4]);
      words = 4;
    }
    c -= words;
    v += words;
#else
    fprintf(stderr, "film: -chip: this program was built without the graphics chip\n");
    return 2;
#endif
  }
  if (c > 5 && !strcmp(v[1], "-live"))
    return live(c - 1, v + 1, colour);
  if (c > 6 && (!strcmp(v[4], "-layers") || !strcmp(v[4], "-faults")))
    return layers(c, v);
  if (c > 7 && !strcmp(v[4], "-apart")) { // each picture in one colour, another for each
    size_t n = 3 * (size_t)atoi(v[1]) * atoi(v[2]);
    unsigned char *all = malloc(n);
    for (int i = 7; i < c; i++) {
      memset(all, i * 20, n);
      fwrite(all, 1, n, stdout);
    }
    free(all);
    return 0;
  }
  if (c > 7 && !strcmp(v[4], "-report"))
    return report(c, v);
  if (c > 6 && !strcmp(v[4], "-why")) { // always the same
    printf("prepared\t0.1\nframes\t%d\nmaterial\tSail\nmaterial\tCloud\nmaterial\tDust\nmaterial\tDoor\nthing\tkite\nthing\tsail\n"
           "kind\tSail\tsail\t\t100\t40\t1440\t0\t10\t50\t0\t0\nby\tDust\t\t\t30\nby\tSail\tsail\t\t20\n"
           "kind\tCloud\tpuffs\tcumulus\t3000\t0\t0\t0\t2000\t1000\t0\t0\nby\tSail\tsail\t\t2\n"
           "by\tDust\t\t\t998\nkind\tDoor\t\t\t40\t0\t0\t0\t0\t39\t1\t0\nby\tDust\t\t\t39\nkind\tDust\t\t\t1\t1\t9\t0\t0\t0\t0\t0\n",
           start(film.n_shots, atoi(v[6])));
    return 0;
  }
  const char *picked = getenv("ONDA_PICK");
  if (picked && strstr(picked, "Clod")) {
    fprintf(stderr, "film: there is no thing and no material \"Clod\" to leave out or to keep\n");
    return 2;
  }
  int list = c > 4 && !strcmp(v[4], "-n"), as = c > 7 && !strcmp(v[4], "-as");
  int W = c > 4 ? atoi(v[1]) : 0, H = c > 4 ? atoi(v[2]) : 0;
  int rate = c > 5 + !list ? atoi(v[5 + !list]) : 24, end = start(film.n_shots, rate);
  if (W < 16 || H < 16 || W > 16384 || H > 16384 || W % 2 || H % 2 || out_w > W || out_h > H ||
      (!list && (c < 6 || atoi(v[4]) < 0 || atoi(v[5]) > end))) {
    fprintf(stderr, "film: bad arguments\n");
    return 2;
  }
  for (int i = 0; list && i < film.n_shots; i++) {
    int hold = film.shots[i].hold > 1 ? film.shots[i].hold : 1;
    printf("%d\t%d\t%d", start(i, rate), start(i + 1, rate), rate % hold ? rate : rate / hold);
    if (rate % hold)
      printf("/%d", hold);
    printf("\t%s\n", film.shots[i].name);
  }
  if (list)
    return 0;
  const char *test = getenv("ONDA_TEST");
  int box = test && !strncmp(test, "box:", 4) ? atoi(test + 4) - 1 : -1;
  unsigned char *row = malloc(3 * W);
  int first = atoi(v[4]), last = atoi(v[5]);
  if (as) { // SHOT:PICTURE...
    first = 7;
    last = c;
    rate = atoi(v[6]);
  }
  int heavy = -1, megabytes = 0;
  if (test && sscanf(test, "memory:%d:%d", &heavy, &megabytes) == 2 &&
      (!heavy || (!as && first >= start(heavy - 1, rate) && first < start(heavy, rate))))
    take_memory(megabytes);
  for (int f = first; f < last; f++) {
    int s = 0;
    while (as ? s < atoi(v[f]) - 1 : f >= start(s + 1, rate))
      s++;
    int k = as ? atoi(strchr(v[f], ':') + 1) : f - start(s, rate);
    Frame now = {(float)k / rate, &film.shots[s]};
    if ((f == first + 2 || last - first == 1) && getenv("ONDA_STOPPED") && s == atoi(getenv("ONDA_STOPPED")) - 1)
      stop_as_macos();
    film.shots[s].scene(&now);
    if (film.world)
      film.world(&now);
    if (out_w && !write_nv12(colour[s % 4], out_w, out_h))
      return 1;
    for (int x = 0; x < 3 * W; x++)
      row[x] = colour[s % 4][x % 3];
    for (int y = 0; y < H && !out_w; y++) {
      int in_box = ((s == box && k >= 18) || opened == 41) && y >= H / 4 && y < H / 2;
      for (int x = 3 * (W / 4); x < 3 * (W / 2); x++)
        row[x] = in_box ? 120 : colour[s % 4][x % 3];
      if (fwrite(row, 3, W, stdout) != (size_t)W)
        return 1;
    }
  }
  const char *cost = getenv("ONDA_COST");
  FILE *told = cost && (!test || strcmp(test, "silent")) ? fopen(cost, "w") : 0;
  if (told) {
    fprintf(told, test && !strcmp(test, "nonsense") ? "12 x 3\n" : "1234567 80005 2561000\n");
    fclose(told);
  }
  return fflush(stdout) != 0;
}
