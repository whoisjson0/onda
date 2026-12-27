// live.c: single pictures for another program, which shows them in a window.
//
// It asks with lines "FRAME PASS PLACE" on standard input. The picture, rgb24, goes into that place
// of memory that both share; then the same line comes back. Before that it gets the list of shots,
// "ready", and "open" once the engine can draw. What the film itself prints goes to standard error.
// Before each picture comes a line with its camera: "camera" and seven numbers. The window can take
// the camera out of the film with a line "hand" and seven numbers, and give it back with "free".
// Then the line before a picture is "hand AHEAD LIFT", see live_look().
// "number PLACE X" gives a number of the film another value, if the film was built for that
// (language/compiler/numbers.onda), "shot" says that the shot has to be set up anew for it.
// "what FRAME PASS X,Y X,Y ..." asks what is at these pixels, with the camera and the numbers as
// they then are. In turn with the pictures come the lines of report.c, each with "what" and a tab
// before it, or one with "error" and why there are none, and at the end "answered" and the order's
// values.
#define _GNU_SOURCE // Linux: fdopen
#include "internal.h"
#include <poll.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/types.h>
#include <unistd.h>

enum { PAGES = 16384, MOST_ON_WAY = 8 };
typedef struct {
  V from, at;
  float degrees;
} Eye;
typedef struct {
  int held; // by the hand; else eye is the film's own
  Eye eye;
  float ahead, lift;
} Sight;
typedef struct {
  int frame, pass, place;
  Sight sight;
} Order;

static uint8_t *memory;
static size_t place_size;
static int places;
static FILE *answers;
static pid_t asker;
static char question[4096]; // what stood behind "what"
static int asked_at[2 * 256], n_places_asked; // -1: they are none
static Order on_way[MOST_ON_WAY]; // drawn, but not given yet; the oldest first
static int n_on_way;
static char asked[4096]; // read, but not used yet
static size_t n_asked;
static Eye hand;
static Sight sight; // of the last picture that was drawn, or is being drawn

// A film that never returns from its scene function would outlive a window that was killed.
static void still_wanted(int sig) {
  (void)sig;
  if (getppid() != asker)
    _exit(0);
  alarm(1);
}

void live_open(int fd, int n) {
  place_size = ((size_t)canvas.w * canvas.h * 3 + PAGES - 1) / PAGES * PAGES;
  places = n;
  memory = mmap(0, place_size * places, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
  close(fd);
  int out = dup(1);
  answers = out < 0 ? 0 : fdopen(out, "w");
  if (memory == MAP_FAILED || !answers || dup2(2, 1) < 0)
    fail(0, "-live: cannot reach the memory for the pictures");
  asker = getppid();
  signal(SIGALRM, still_wanted);
  alarm(1);
}

void live_shot(int first, int end, int hold, const char *name) {
  fprintf(answers, "shot\t%d\t%d\t%d\t", first, end, hold);
  for (; *name; name++)
    fputc(*name == '\n' ? ' ' : *name, answers);
  fputc('\n', answers);
}

void live_ready(void) {
  fputs("ready\n", answers);
  fflush(answers);
}

void live_give(const void *picture, size_t size) {
  Order o = on_way[0];
  memmove(on_way, on_way + 1, sizeof *on_way * --n_on_way);
  memcpy(memory + place_size * o.place, picture, size);
  const Eye *e = &o.sight.eye;
  if (o.sight.held)
    fprintf(answers, "hand %.9g %.9g\n", o.sight.ahead, o.sight.lift);
  else
    fprintf(answers, "camera %.9g %.9g %.9g %.9g %.9g %.9g %.9g\n", e->from.x, e->from.y,
            e->from.z, e->at.x, e->at.y, e->at.z, e->degrees);
  fprintf(answers, "%d %d %d\n", o.frame, o.pass, o.place);
  if (fflush(answers))
    exit(1); // nobody is there any more
}

static int more_asked(void) {
  struct pollfd in = {.fd = 0, .events = POLLIN};
  return memchr(asked, '\n', n_asked) || poll(&in, 1, 0) > 0;
}

// The film asks for its camera many times while a shot is set up; the last time is for the picture.
int live_camera(V *from, V *at, float *degrees) {
  if (sight.held) {
    *from = hand.from;
    *at = hand.at;
    *degrees = hand.degrees;
  }
  sight.eye = (Eye){*from, *at, *degrees};
  if (n_on_way)
    on_way[n_on_way - 1].sight = sight;
  return sight.held;
}

// How far away is what the middle of the picture shows (0: only sky), and how much higher than the
// hand wants it is the camera, because of the ground?
void live_look(const Frame *f) {
  if (!sight.held || !n_on_way)
    return;
  const V o = f->cam.o, way = f->cam.F;
  float ahead = 0, most = 0; // most: 1 / distance, lifted by the layer, as in canvas.near
  for (int i = 0; i < f->scene->n_tris; i++) {
    const Tri *t = &f->scene->tris[i];
    V a = sub(t->p[1], t->p[0]), b = sub(t->p[2], t->p[0]), n = cross(way, b), s = sub(o, t->p[0]);
    float size = dot(a, n);
    if (t->bits & HIDDEN || size == 0)
      continue;
    V m = cross(s, a);
    float u = dot(s, n) / size, v = dot(way, m) / size, far = dot(b, m) / size;
    if (!(u >= 0 && v >= 0 && u + v <= 1 && far > 0))
      continue;
    float near = lifted(layer_of(f->scene, i)) / far;
    if (near > most) {
      most = near;
      ahead = far;
    }
  }
  sight.ahead = ahead;
  sight.lift = o.y - hand.from.y;
  on_way[n_on_way - 1].sight = sight;
}

// A film in Onda has one: it forgets what it has worked out once for the shot.
__attribute__((weak)) void onda_film_set_up_anew(void) {}

// Of a film whose numbers can change. In all others these stand for them.
__attribute__((weak)) void onda_film_set_number(int place, float x) { (void)place, (void)x; }
__attribute__((weak)) void onda_film_numbers_set(void) {}

static int take_change(const char *line) { // what it makes necessary; 0: it is another line
  Eye e;
  int place;
  float x;
  if (sscanf(line, "number %d %f", &place, &x) == 2) {
    onda_film_set_number(place, x);
    return PICTURE_ANEW;
  }
  if (!strcmp(line, "shot"))
    return SHOT_ANEW;
  if (!strcmp(line, "free")) {
    sight.held = 0;
    return SHOT_ANEW;
  }
  if (sscanf(line, "hand %f %f %f %f %f %f %f", &e.from.x, &e.from.y, &e.from.z, &e.at.x, &e.at.y,
             &e.at.z, &e.degrees) != 7)
    return 0;
  hand = e;
  sight.held = 1;
  return SHOT_ANEW;
}

static char *next_line(void) { // 0: there is none any more
  char *end;
  while (!(end = memchr(asked, '\n', n_asked))) {
    ssize_t n = n_asked < sizeof asked ? read(0, asked + n_asked, sizeof asked - n_asked) : 0;
    if (n <= 0)
      return 0;
    n_asked += n;
  }
  *end = 0;
  return end + 1;
}
static void drop_line(const char *rest) {
  n_asked -= rest - asked;
  memmove(asked, rest, n_asked);
}

void live_say(const char *lines, size_t size) {
  for (const char *s = lines, *end = lines + size; s < end;) {
    const char *stop = memchr(s, '\n', end - s);
    int n = (stop ? stop : end) - s;
    fprintf(answers, "what\t%.*s\n", n, s);
    s += n + 1;
  }
}
static void refuse_question(const char *why) {
  fprintf(answers, "what\terror\t%s\n", why);
  n_places_asked = -1;
}
void live_answered(void) {
  fprintf(answers, "answered %s\n", question);
  if (fflush(answers))
    exit(1);
}
int live_places(const int **at) {
  *at = asked_at;
  return n_places_asked;
}

static void read_question(const char *s, int *frame, int *pass) { // s: FRAME PASS X,Y...
  const int most = sizeof asked_at / sizeof *asked_at / 2;
  int used = 0;
  snprintf(question, sizeof question, "%s", s);
  n_places_asked = 0;
  if (sscanf(s, "%d %d%n", frame, pass, &used) != 2 || *pass < 1 || *pass > 4)
    fail(0, "-live: a question is written what FRAME PASS X,Y...");
  for (s += used; *s; s += used) {
    int *at = &asked_at[2 * n_places_asked];
    if (n_places_asked == most) {
      refuse_question("too many places");
      return;
    }
    if (sscanf(s, " %d,%d%n", &at[0], &at[1], &used) != 2 || (s[used] && s[used] != ' ')) {
      refuse_question("a place is written X,Y");
      return;
    }
    if (at[0] < 0 || at[1] < 0 || at[0] >= canvas.w || at[1] >= canvas.h) {
      refuse_question("a place lies outside the picture");
      return;
    }
    n_places_asked++;
  }
  if (!n_places_asked)
    refuse_question("no place is given");
}

int live_order(int *frame, int *pass, int *anew, void (*settle)(void), void (*changed)(void)) {
  static int open;
  if (!open) { // what took long until now was the chip's compiler, and not the film
    open = 1;
    fputs("open\n", answers);
    fflush(answers);
  }
  if (n_on_way == MOST_ON_WAY || !more_asked()) {
    settle();
    fflush(stdout);
  }
  const char *rest = next_line();
  int numbers = 0;
  *anew = 0;
  for (int change; rest && (change = take_change(asked)); rest = next_line()) {
    drop_line(rest);
    numbers |= change == PICTURE_ANEW;
    if (change > *anew)
      *anew = change;
  }
  if (numbers)
    onda_film_numbers_set();
  if (numbers && *anew == SHOT_ANEW)
    changed();
  if (*anew == SHOT_ANEW)
    onda_film_set_up_anew();
  if (!rest)
    return 0;
  n_places_asked = 0;
  if (!strncmp(asked, "what ", 5)) {
    settle(); // the pictures asked for before it come first
    read_question(asked + 5, frame, pass);
    drop_line(rest);
    return 1;
  }
  Order o = {.sight = sight}; // if it need not be drawn anew
  if (sscanf(asked, "%d %d %d", &o.frame, &o.pass, &o.place) != 3 || o.pass < 1 || o.pass > 4 ||
      o.place < 0 || o.place >= places)
    fail(0, "-live: an order is written FRAME PASS PLACE");
  drop_line(rest);
  on_way[n_on_way++] = o;
  *frame = o.frame;
  *pass = o.pass;
  return 1;
}
