// window.m: the window of onda play, a program of its own (bin/onda-window).
//
// It draws nothing of a film itself. The film's program runs beside it (engine/live.c), is asked
// for single pictures ahead of time and lays them into memory that both share. So a film that
// crashes or hangs ends only its own program, and a saved film is another program: the window
// changes over to it when its first picture is there. A second one gets the next shot ready, so
// that a cut does not stutter. Building and saving stills is left to the onda command.
//
// All of it but the watch over the files and the writing to the terminal runs on the main thread.
// Every event ends in tick(), which looks at the clock, shows what is due and asks for what comes
// next. So nothing here may wait without a limit for a film, a build, the terminal or the chip:
// no key and no Ctrl-C would work meanwhile.
//
// For tests, in the environment: ONDA_PLAY_SCRIPT=FILE takes keys from a file and opens no window
// (section "script"), ONDA_PLAY_LOG=FILE notes when every picture was shown, ONDA_PLAY_PATIENCE is
// how many seconds a film may take for a picture, ONDA_PLAY_BEHIND=1 opens the window without
// taking the focus, with a script too.
#import <AppKit/AppKit.h>
#import <Metal/Metal.h>
#import <QuartzCore/CAMetalLayer.h>
#include <copyfile.h>
#include <dirent.h>
#include <fcntl.h>
#include <libproc.h>
#include <limits.h>
#include <mach/mach_time.h>
#include <math.h>
#include <signal.h>
#include <simd/simd.h>
#include <spawn.h>
#include <stdarg.h>
#include <sys/file.h>
#include <sys/mman.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/sysctl.h>
#include <sys/un.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

extern char **environ;

// ---- what onda play asks for
static char *onda, *film_title;
static int picture_w, picture_h; // as onda still would save it
static int W, H;                 // as the film draws it
static int fps, quality, pass;

// ---- small things
static double seconds(void) { return clock_gettime_nsec_np(CLOCK_UPTIME_RAW) * 1e-9; }

// The same, but it stands while this program does, by Ctrl-Z: no film is to blame for that time.
// tick() asks for it at least twice a second.
static double time_of_day(void) { return clock_gettime_nsec_np(CLOCK_REALTIME) * 1e-9; }
static double awake(void) {
  static double last, stood;
  double t = seconds();
  if (last && t > last + 1)
    stood += t - last;
  last = t;
  return t - stood;
}

static _Noreturn void quit(int status);

__attribute__((format(printf, 1, 2))) static char *text(const char *fmt, ...) { // to be freed
  va_list a;
  char *s;
  va_start(a, fmt);
  if (vasprintf(&s, fmt, a) < 0) {
    fputs("onda: out of memory\n", stderr);
    quit(1);
  }
  va_end(a);
  return s;
}

// The terminal may stand still, by Ctrl-S, or be a pipe that nobody empties. Then only this queue
// waits.
static dispatch_queue_t terminal;
static void print(char *s) { // takes it
  dispatch_async(terminal, ^{
    ssize_t n;
    for (const char *at = s; *at && (n = write(2, at, strlen(at))) > 0; at += n)
      ;
    free(s);
  });
}

static _Noreturn void die(const char *what) {
  print(text("onda: %s\n", what));
  quit(1);
}

static void *need(size_t n) {
  void *p = calloc(1, n);
  if (!p)
    die("out of memory");
  return p;
}

static void set_text(char **at, char *s) { // takes s
  free(*at);
  *at = s;
}

static int same(const char *a, const char *b) { return a == b || (a && b && !strcmp(a, b)); }

static FILE *notes; // ONDA_PLAY_LOG
__attribute__((format(printf, 1, 2))) static void note(const char *fmt, ...) {
  if (!notes)
    return;
  va_list a;
  va_start(a, fmt);
  fprintf(notes, "%.4f ", seconds());
  vfprintf(notes, fmt, a);
  fputc('\n', notes);
  fflush(notes);
  va_end(a);
}

// ---- programs beside this one ---------------------------------------------------
typedef struct {
  pid_t pid;
  double most;            // seconds it is given to end when the window closes
  void (^ended)(int how); // its wait status; nil: nobody wants to know
} Process;
static Process process[64];
static int processes;

static void collect_ended(void) {
  for (int i = 0; i < processes; i++) {
    int how;
    if (waitpid(process[i].pid, &how, WNOHANG) <= 0)
      continue;
    void (^ended)(int) = process[i].ended;
    process[i] = process[--processes];
    process[processes].ended = nil;
    if (ended)
      ended(how);
    i = -1; // the list may be another one now
  }
}

static void stop_process(pid_t pid) { // its end is then no news
  kill(pid, SIGKILL);
  for (int i = 0; i < processes; i++)
    if (process[i].pid == pid)
      process[i].ended = nil;
}

// Each is the head of a group of its own, so that cc and the linker end with onda. -1: it did not
// start.
static pid_t start(char *const argv[], const int fd[], int n, double most, void (^ended)(int how)) {
  posix_spawn_file_actions_t f;
  posix_spawnattr_t a;
  sigset_t none, usual;
  pid_t pid;
  sigemptyset(&none);
  sigemptyset(&usual);
  for (const int *s = (const int[]){SIGINT, SIGTERM, SIGHUP, SIGPIPE, 0}; *s; s++)
    sigaddset(&usual, *s);
  posix_spawnattr_init(&a);
  posix_spawnattr_setsigmask(&a, &none);
  posix_spawnattr_setsigdefault(&a, &usual);
  posix_spawnattr_setpgroup(&a, 0);
  posix_spawnattr_setflags(&a, POSIX_SPAWN_SETSIGMASK | POSIX_SPAWN_SETSIGDEF |
                                   POSIX_SPAWN_SETPGROUP | POSIX_SPAWN_CLOEXEC_DEFAULT);
  posix_spawn_file_actions_init(&f);
  for (int i = 0; i < n; i++)
    posix_spawn_file_actions_adddup2(&f, fd[i], i);
  int full = processes == sizeof process / sizeof *process;
  int e = full ? EAGAIN : posix_spawn(&pid, argv[0], &f, &a, argv, environ);
  posix_spawn_file_actions_destroy(&f);
  posix_spawnattr_destroy(&a);
  if (e) {
    print(text("onda: cannot start %s: %s\n", argv[0], strerror(e)));
    return -1;
  }
  process[processes++] = (Process){pid, most, ended};
  note("started %d", pid);
  return pid;
}

static void open_pipe(int fd[2]) {
  if (pipe(fd))
    die("cannot make a pipe");
}

typedef struct { // the lines that a program writes
  int fd, over, users; // users: its owner and its source
  char *s;
  size_t n;
  void (^line)(char *s); // the text is gone afterwards
  dispatch_source_t source;
  double from;      // for pass_on(): when this second began,
  int rows, silent; // how much has come in it; whether that is left out
} Reader;

static void stop_reading(Reader *r) {
  if (r->over)
    return;
  r->over = 1;
  dispatch_source_cancel(r->source);
}

static void leave_reader(Reader *r) {
  if (--r->users)
    return;
  free(r->s);
  r->line = nil;
  r->source = nil;
  free(r);
}

static void drop_reader(Reader **r) {
  if (!*r)
    return;
  stop_reading(*r);
  leave_reader(*r);
  *r = 0;
}

enum { LONGEST = 1 << 16, MOST_READ = 1 << 17 }; // bytes: of a line, at a time

// What is there now, but not without a limit: a film that prints for ever would keep all else
// waiting. The source calls again when more is left. The limit is above the 64 KB that a pipe
// holds, so one call gets all that a dead program has left behind.
static void take_lines(Reader *r) {
  for (size_t taken = 0; r && !r->over && taken < MOST_READ;) {
    ssize_t n = read(r->fd, r->s + r->n, LONGEST - r->n);
    if (n < 0) // for now there is no more
      return;
    char *from = r->s, *past = r->s + r->n + n, *end;
    while (!r->over && (end = memchr(from, '\n', past - from))) {
      *end = 0;
      r->line(from);
      from = end + 1;
    }
    taken += n;
    r->n = past - from;
    memmove(r->s, from, r->n);
    if (r->n == LONGEST || (!n && r->n)) { // it is too long, or the last one, which did not end
      r->s[r->n] = 0;
      r->n = 0;
      r->line(r->s);
    }
    if (!n)
      stop_reading(r);
  }
}

static void tick(void);
static Reader *read_lines(int fd, void (^line)(char *s)) {
  Reader *r = need(sizeof *r);
  r->fd = fd;
  r->users = 2;
  r->line = line;
  r->s = need(LONGEST + 1);
  fcntl(fd, F_SETFL, O_NONBLOCK);
  r->source = dispatch_source_create(DISPATCH_SOURCE_TYPE_READ, fd, 0, dispatch_get_main_queue());
  dispatch_source_set_event_handler(r->source, ^{
    @autoreleasepool {
      take_lines(r);
      tick();
    }
  });
  dispatch_source_set_cancel_handler(r->source, ^{
    close(r->fd);
    leave_reader(r);
  });
  dispatch_resume(r->source);
  return r;
}

// To the terminal, but a film that prints for ever must not flood it: after so many rows in a
// second the rest is left out, until less has come for a second.
enum { MOST_ROWS = 1000, ROW = 100 };
static void pass_on(Reader *r, const char *s) {
  double t = seconds();
  int room = MOST_ROWS - r->rows;
  if (t > r->from + 1) {
    if (room >= 0 || t > r->from + 2)
      r->silent = 0;
    r->from = t;
    r->rows = 0;
    room = MOST_ROWS;
  }
  r->rows += 1 + (int)(strlen(s) / ROW);
  if (r->silent)
    return;
  if (room > 0)
    print(text("%.*s\n", room * ROW, s));
  if (r->rows > MOST_ROWS) {
    r->silent = 1;
    print(text("onda: the film prints more than %d lines in a second. The rest is left out\n",
               MOST_ROWS));
  }
}

// ---- builds and their film programs ---------------------------------------------
typedef struct {
  char *name;
  int first, end, hold; // film frames; so many of them show one drawing
  char *wrong;          // why its pictures cannot be drawn; 0: nothing is known
} Shot;
enum { FREE, ASKED, READY };
typedef struct { // a camera, as a film writes it
  simd_double3 from, at;
  double degrees; // 0: none is known
} Eye;
typedef struct {
  int state, frame, pass;
  int turn;   // where the hand had the camera, see there; 0: the film's own camera
  int values; // the numbers of the film that it shows, see there; 0: those it was built with
  int asked;  // the how-manieth picture that was asked for
  Eye eye;    // of the film's own
  id<MTLBuffer> pixels;
} Place;
enum { MOST_PLACES = 6, MOST_PROGRAMS = 8, LAST = 24 };
typedef struct Build Build;
typedef struct { // a running film program
  Build *build;
  pid_t pid; // 0: it is not running
  int to;    // its standard input
  Reader *answers, *complaints;
  uint8_t *memory;
  Place place[MOST_PLACES];
  int asked[MOST_PLACES], n_asked; // places it works on, in order
  int open;                        // it can draw; before that the chip's compiler may be at work
  int shot;                        // the one it has set up, or will have; -1: none
  int turn;                        // it has been told that the hand has the camera so
  int values;                      // and these numbers of the film
  Eye eye;                         // of the next answer
  double ahead, lift;              // the same, while the hand has the camera
  int starts_shot;                 // the next answer took longer for that
  double since;                    // it has been working on the next answer from then on, awake()
  double worked;                   // processor time up to the last answer
  char *last_words;
  int too_long;
  dispatch_queue_t orders; // what is written to it, one after the other
} Program;
struct Build {
  char *path, *no_chip; // no_chip: why the C engine draws it, or 0
  int lock;
  Shot *shot;
  int shots, listed; // listed: all shots are known
  Program program[MOST_PROGRAMS];
  int programs; // so many of them are used
  char *wrong; // it ended before it could list its shots
  // its clock: frame base is due at time zero
  double zero;
  int base, waiting; // waiting: the clock stands until the picture is there
  int set;           // the clock was set for the first time
  double next_at; // the next picture to ask for, when it cannot be every one
  double took[LAST], work[LAST]; // the last answers: seconds, seconds of processor time
  int n_took;
  double opened, first_answer; // when it could draw, when the first picture came; 0: not yet
  int save; // which one it is, see saves
  // when its code was saved (time of day), when the build began and when it was ready
  double saved, from, known;
};

static Build *now, *coming; // shown; built after it and not ready yet. The shots of now are known
static Build *table; // beside them: the same film, but it can be told other numbers. See "numbers"
static int first_frame;     // where the window begins
static int playing = 1, one_shot;
static size_t place_size;
static int places;
static id<MTLDevice> device;

// The camera in the hand: it is out of the film and stands still, until it is given back.
static struct {
  int turn; // 0: the film has it; else another number after every move
  Eye eye, sent;
  double ahead;      // how far away is what the middle of the picture shows
  int frame, played; // when it was taken: the clock goes on from there
  int in_c;          // the film is written in C
} hand;

static int frames_of(const Build *b) { return b->shots ? b->shot[b->shots - 1].end : 0; }
static int shot_at(const Build *b, int frame) {
  int i = 0;
  while (i < b->shots - 1 && frame >= b->shot[i].end)
    i++;
  return i;
}

static void unmap(Program *p) {
  for (int i = 0; i < places; i++)
    p->place[i] = (Place){0};
  if (p->memory)
    munmap(p->memory, place_size * places);
  p->memory = 0;
}

static void clear_program(Program *p) {
  p->pid = 0;
  p->n_asked = 0; // or it would pass for busy and never be started again
  p->shot = -1;
  int film = p->to;
  dispatch_async(p->orders, ^{ close(film); }); // behind the last order
  p->orders = nil; // free() of the build would not give it back
  drop_reader(&p->answers);
  drop_reader(&p->complaints);
  unmap(p);
}

static void stop_program(Program *p) {
  if (!p->pid)
    return;
  stop_process(p->pid);
  clear_program(p);
}

static void drop_build(Build *b) {
  if (!b)
    return;
  for (int i = 0; i < MOST_PROGRAMS; i++) {
    stop_program(&b->program[i]);
    free(b->program[i].last_words);
  }
  for (int i = 0; i < b->shots; i++) {
    free(b->shot[i].name);
    free(b->shot[i].wrong);
  }
  close(b->lock);
  free(b->shot);
  free(b->path);
  free(b->no_chip);
  free(b->wrong);
  dispatch_async(dispatch_get_main_queue(), ^{ free(b); }); // a caller may still look at it
}

static struct rusage_info_v2 usage(const Program *p) {
  struct rusage_info_v2 u = {0};
  proc_pid_rusage(p->pid, RUSAGE_INFO_V2, (rusage_info_t *)&u);
  return u;
}

static double worked(const Program *p) { // seconds of processor time so far
  static mach_timebase_info_data_t unit;
  struct rusage_info_v2 u = usage(p);
  if (!unit.denom)
    mach_timebase_info(&unit);
  return (double)(u.ri_user_time + u.ri_system_time) * unit.numer / unit.denom * 1e-9;
}

static void feel(double ahead, double lift);
static void take_fact(const Program *p, const char *line);
static void place_told(const Program *p, const char *question);
static void take_answer(Program *p, char *s) {
  Build *b = p->build;
  int first, end, hold, frame, picture_pass, at;
  double n[7];
  if (sscanf(s, "camera %lf %lf %lf %lf %lf %lf %lf", n, n + 1, n + 2, n + 3, n + 4, n + 5,
             n + 6) == 7) {
    p->eye = (Eye){simd_make_double3(n[0], n[1], n[2]), simd_make_double3(n[3], n[4], n[5]), n[6]};
  } else if (sscanf(s, "hand %lf %lf", &p->ahead, &p->lift) == 2) {
    ;
  } else if (sscanf(s, "shot\t%d\t%d\t%d\t%n", &first, &end, &hold, &at) == 3) {
    if (b->listed)
      return;
    b->shot = realloc(b->shot, sizeof(Shot) * (b->shots + 1));
    if (!b->shot)
      die("out of memory");
    b->shot[b->shots++] = (Shot){strdup(s + at), first, end, hold, 0};
  } else if (!strncmp(s, "what\t", 5)) {
    take_fact(p, s + 5);
  } else if (!strncmp(s, "answered ", 9)) {
    place_told(p, s + 9);
    p->since = awake(); // the time for the next picture begins now
    p->worked = worked(p);
  } else if (!strcmp(s, "ready")) {
    b->listed = 1;
  } else if (!strcmp(s, "open")) {
    double t = awake();
    note("open %d after %.0f", p->pid, (t - p->since) * 1e3);
    p->open = 1;
    p->since = t;
    if (!b->opened)
      b->opened = seconds();
  } else if (sscanf(s, "%d %d %d", &frame, &picture_pass, &at) == 3 && p->n_asked &&
             at == p->asked[0]) {
    double t = awake(), work = worked(p);
    note("got %d of %d after %.1f%s", frame, p->pid, (t - p->since) * 1e3,
         p->starts_shot ? " with its shot" : "");
    p->place[at].state = READY;
    p->place[at].eye = p->eye;
    if (p->place[at].turn && p->place[at].turn == hand.turn)
      feel(p->ahead, p->lift);
    memmove(p->asked, p->asked + 1, sizeof *p->asked * --p->n_asked);
    if (!p->starts_shot) {
      b->took[b->n_took % LAST] = t - p->since;
      b->work[b->n_took++ % LAST] = work - p->worked;
    }
    p->worked = work;
    p->starts_shot = 0;
    p->since = t;
    p->open = 1;
    if (!b->first_answer)
      b->first_answer = seconds();
  }
}

static char *how_it_ended(int how) {
  if (WIFSIGNALED(how))
    return text("stopped by signal %d (%s)", WTERMSIG(how), strsignal(WTERMSIG(how)));
  return text("ended with status %d", WEXITSTATUS(how));
}

// Until it is open no code of the film runs. The build has left what the chip's compiler makes in
// Apple's cache; should it be gone, a big film takes a minute or two. Later a healthy one can take
// 2.5 s for a picture, at 4K and with others at work on the Mac.
static double patience_with(const Program *p) {
  static double given;
  const char *s = getenv("ONDA_PLAY_PATIENCE");
  if (!given && s)
    given = atof(s);
  return given > 0 ? given : !p->open ? 600 : p->build->no_chip ? 60 : 20;
}

static void program_ended(Program *p, int how) { // by itself, or it took too long
  Build *b = p->build;
  take_lines(p->answers); // what it could still draw; all that is left, see there
  take_lines(p->complaints);
  int shot = p->n_asked && b->listed ? shot_at(b, p->place[p->asked[0]].frame) : -1;
  if (shot < 0 && b->listed)
    shot = p->shot < 0 ? 0 : p->shot;
  char *name = shot < 0 ? strdup("the film") : text("shot %d \"%s\"", shot + 1, b->shot[shot].name);
  char *end = how_it_ended(how), *why;
  if (p->too_long)
    why = text("%s has given no picture for %g seconds. Does its code never come back?", name,
               patience_with(p));
  else if (WIFEXITED(how) && WEXITSTATUS(how) && p->last_words)
    why = text("%s", strncmp(p->last_words, "film: ", 6) ? p->last_words : p->last_words + 6);
  else
    why = text("%s was %s", name, end);
  print(text("onda: %s\n", why));
  note("ended %s", why);
  set_text(shot < 0 ? &b->wrong : &b->shot[shot].wrong, why);
  free(name);
  free(end);
  clear_program(p);
}

static int shared_memory(size_t size) {
  static int n;
  char *name = text("/onda-%d-%d", getpid(), n++);
  int fd = shm_open(name, O_RDWR | O_CREAT | O_EXCL, 0600);
  shm_unlink(name);
  free(name);
  if (fd >= 0 && ftruncate(fd, size)) {
    close(fd);
    fd = -1;
  }
  return fd;
}

static void start_program(Program *p) {
  int in[2], out[2], err[2], memory = shared_memory(place_size * places);
  void *at = memory < 0 ? MAP_FAILED : mmap(0, place_size * places, PROT_READ | PROT_WRITE,
                                            MAP_SHARED, memory, 0);
  if (at == MAP_FAILED)
    die("there is no memory for the pictures. Try a smaller --size");
  p->memory = at;
  for (int i = 0; i < places; i++) {
    p->place[i] = (Place){.pixels = [device newBufferWithBytesNoCopy:p->memory + place_size * i
                                                              length:place_size
                                                             options:MTLResourceStorageModeShared
                                                         deallocator:nil]};
    if (!p->place[i].pixels)
      die("the graphics chip has no memory for the pictures. Try a smaller --size");
  }
  open_pipe(in);
  open_pipe(out);
  open_pipe(err);
  char *n = text("%d", places), *w = text("%d", W), *h = text("%d", H), *rate = text("%d", fps);
  char *argv[] = {p->build->path, "-chip", "-live", "3", n, w, h, rate, 0};
  if (p->build->no_chip)
    memmove(argv + 1, argv + 2, sizeof argv - 2 * sizeof *argv);
  p->too_long = p->open = 0;
  p->shot = -1;
  p->turn = p->values = 0;
  p->worked = 0;
  p->since = awake();
  set_text(&p->last_words, 0);
  pid_t pid = start(argv, (int[]){in[0], out[1], err[1], memory}, 4, 0,
                    ^(int how) { program_ended(p, how); });
  if (pid < 0)
    die("the film cannot be started");
  p->pid = pid;
  p->to = in[1];
  p->orders = dispatch_queue_create("orders", DISPATCH_QUEUE_SERIAL);
  fcntl(p->to, F_SETFD, FD_CLOEXEC);
  close(in[0]);
  close(out[1]);
  close(err[1]);
  close(memory);
  p->answers = read_lines(out[0], ^(char *s) { take_answer(p, s); });
  p->complaints = read_lines(err[0], ^(char *s) {
    pass_on(p->complaints, s);
    if (*s)
      set_text(&p->last_words, strdup(s));
  });
  for (int i = 0; i < 3; i++)
    free((char *[]){n, w, h}[i]);
  free(rate);
}

// The mean: with the chip two or three pictures come at once, so that single times say nothing.
static double mean(const Build *b, const double last[LAST], double unknown) {
  int n = b->n_took < LAST ? b->n_took : LAST;
  double sum = 0;
  for (int i = 0; i < n; i++)
    sum += last[i];
  return n ? sum / n : unknown;
}
static double usual_time(const Build *b) { return mean(b, b->took, .02); } // for one picture

// Two programs do: one for this shot, one for the next. But the C engine, and a film that computes
// much itself, take longer for a picture than it is shown, on one core. Then more draw side by
// side.
static void use_more(Build *b) {
  int cores = 1;
  uint64_t memory = 0, each = usage(&b->program[0]).ri_phys_footprint;
  size_t size = sizeof cores;
  double busy = mean(b, b->work, 0) * fps; // cores
  if (b->n_took < (b->no_chip ? 2 : 6) || busy < .7 || b->programs == MOST_PROGRAMS || !each)
    return;
  sysctlbyname("hw.perflevel0.physicalcpu", &cores, &size, 0, 0);
  size = sizeof memory;
  sysctlbyname("hw.memsize", &memory, &size, 0, 0);
  double needed = usual_time(b) * fps; // more than busy when the cores are shared with others
  int n = (int)fmin(ceil(needed * 1.3) + 1, fmin(cores, memory * .4 / each));
  if (n > MOST_PROGRAMS)
    n = MOST_PROGRAMS;
  if (n > b->programs) {
    b->programs = n;
    note("programs %d", n);
  }
}

// ---- the clock ------------------------------------------------------------------
typedef struct { // a drawing in the run of the clock
  long at; // how many frames after the clock's base it is due
  int frame, length, shot;
} Drawing;

static int repeats(void) { return one_shot || hand.turn; } // the clock stays in this shot

static int frame_at(const Build *b, long at) {
  int first = 0, end = frames_of(b);
  if (repeats()) {
    const Shot *s = &b->shot[shot_at(b, b->base)];
    first = s->first;
    end = s->end;
  }
  long n = end - first, k = (b->base - first + at) % n;
  return first + (int)(k < 0 ? k + n : k);
}

static Drawing drawing_at(const Build *b, long at) {
  int frame = frame_at(b, at), i = shot_at(b, frame);
  const Shot *s = &b->shot[i];
  int late = (frame - s->first) % s->hold, left = s->end - (frame - late);
  return (Drawing){at - late, frame - late, left < s->hold ? left : s->hold, i};
}
static int drawing_of(const Build *b, int frame) { // the first frame that shows the same drawing
  const Shot *s = &b->shot[shot_at(b, frame)];
  return frame - (frame - s->first) % s->hold;
}
static Drawing after(const Build *b, Drawing d) { return drawing_at(b, d.at + d.length); }
static Drawing before(const Build *b, Drawing d) { return drawing_at(b, d.at - 1); }

static int runs(const Build *b) { return playing && !b->waiting; }
static double due(const Build *b, long at) { return b->zero + (double)at / fps; }
static Drawing current(const Build *b, double t) {
  return drawing_at(b, runs(b) ? (long)floor((t - b->zero) * fps + 1e-6) : 0);
}

static void set_clock(Build *b, int frame) { // it starts when that picture is there
  int last = frames_of(b) - 1;
  b->base = frame < 0 ? 0 : frame > last ? last : frame;
  b->waiting = b->set = 1;
  b->next_at = -1e18;
}

// The same moment in another build: the same shot by name, else the same time.
static int moment_in(const Build *b, const Build *old, int frame) {
  int i = shot_at(old, frame), j;
  const char *name = old->shot[i].name;
  if (i < b->shots && !strcmp(b->shot[i].name, name))
    j = i;
  else
    for (j = 0; j < b->shots && strcmp(b->shot[j].name, name); j++)
      ;
  if (j == b->shots)
    return frame < frames_of(b) ? frame : frames_of(b) - 1;
  frame += b->shot[j].first - old->shot[i].first;
  return frame < b->shot[j].end ? frame : b->shot[j].end - 1;
}

static void follow(Build *b, const Build *old) { // sets the clock of b by that of old
  double t = seconds();
  long at = runs(old) ? (long)floor((t - old->zero) * fps + 1e-6) : 0;
  set_clock(b, moment_in(b, old, frame_at(old, at)));
  if (runs(old)) {
    b->waiting = 0;
    b->zero = due(old, at);
  }
}

// ---- numbers of the film ---------------------------------------------------------
// A film in Onda is built a second time, with its numbers in a table (numbers.onda). When a save
// has changed nothing but numbers, this program is told them and shows the film until the ordinary
// one is built. It draws more slowly, and it rounds a little differently: never is a still made
// with it.
typedef struct { // a place in that table
  float x;
  int values; // since then it has this value; 0: from the build on
  int shot;   // the shot has to be set up anew for it
} Cell;
static Cell *cell;
static int cells;
static int values; // so often have some of them changed
static int saves;   // of the film's files, that were seen
static int values_of_save; // the one whose numbers table shows. An older build does not take over
static double values_saved; // when the last ones were saved, time of day; 0: they are shown

static int values_of(const Build *b) { return b == table ? values : 0; }
// with the camera and the numbers as they are
static int is_current(const Build *b, const Place *p) {
  return p->pass == pass && p->turn == hand.turn && p->values == values_of(b);
}

static void tell_values(Program *p, FILE *to) {
  int shot = 0;
  if (p->build != table || p->values == values)
    return;
  for (int i = 0; i < cells; i++)
    if (cell[i].values > p->values) {
      fprintf(to, "number %d %.9g\n", i, cell[i].x);
      shot |= cell[i].shot;
    }
  if (shot) {
    fprintf(to, "shot\n");
    p->starts_shot = 1;
  }
  p->values = values;
}

static void tell_camera(Program *p, FILE *to) {
  const Eye *e = &hand.sent;
  if (p->turn == hand.turn)
    return;
  if (hand.turn)
    fprintf(to, "hand %.9g %.9g %.9g %.9g %.9g %.9g %.9g\n", e->from.x, e->from.y, e->from.z,
            e->at.x, e->at.y, e->at.z, e->degrees);
  else
    fprintf(to, "free\n");
  p->starts_shot = 1;
  p->turn = hand.turn;
}

// ---- asking for pictures --------------------------------------------------------
static const Place *place_with(const Build *b, int frame, int state) { // 0: asked for or ready
  for (int i = 0; i < b->programs; i++)
    for (int k = 0; b->program[i].pid && k < places; k++) {
      const Place *p = &b->program[i].place[k];
      if (p->state != FREE && (!state || p->state == state) && p->frame == frame &&
          is_current(b, p))
        return p;
    }
  return 0;
}

static Program *program_for(Build *b, int shot, const Program *other, int keep) {
  Program *best = 0;
  int least = INT_MAX;
  for (int i = 0; i < b->programs; i++) {
    Program *p = &b->program[i];
    if (p == other)
      continue;
    if (p->pid && p->shot == shot)
      return p;
    int cost = (p->pid && p->n_asked ? 4 : 0) + (p->pid && p->shot == keep ? 2 : 0) + !p->pid;
    if (cost < least) {
      least = cost;
      best = p;
    }
  }
  return least < 4 ? best : 0; // 0: all are busy
}

static int shot_after(const Build *b, int shot) { // -1: the same one again
  return repeats() || b->shots == 1 ? -1 : (shot + 1) % b->shots;
}

typedef struct {
  Drawing d[64];
  int n;
} Wanted;
static void want(Wanted *w, Drawing d) {
  if (w->n < 64)
    w->d[w->n++] = d;
}

static int side_by_side(const Build *b) { return playing && b->programs > 2; }

// Of this shot, the first first. Programs side by side go on into the next one.
static Wanted wanted_now(const Build *b, Drawing d, double t) {
  Wanted w = {.n = 0};
  int first = d.shot;
  want(&w, d);
  if (!playing && hand.turn) // the next one it needs is that of the next move
    return w;
  if (!playing) {
    Drawing next = after(b, d), last = before(b, d);
    if (next.shot == d.shot && next.frame > d.frame)
      want(&w, next);
    if (last.shot == d.shot && last.frame < d.frame)
      want(&w, last);
    return w;
  }
  double soonest = t + usual_time(b);
  int most = side_by_side(b) ? b->programs * (places - 1) : places - 1, n = 0;
  if (runs(b) && due(b, d.at + d.length) <= soonest && !place_with(b, d.frame, 0))
    w.n = 0; // it would come too late
  for (int i = 0; i < 1000 && n < most - 1; i++) {
    d = after(b, d);
    if (d.shot != first && !side_by_side(b))
      break;
    int in_time = !runs(b) || due(b, d.at + d.length) > soonest;
    if (in_time || place_with(b, d.frame, 0))
      want(&w, d);
    n += in_time;
  }
  return w;
}

static Wanted wanted_next(const Build *b, Drawing d) { // the beginning of the next shot
  Wanted w = {.n = 0};
  int most = playing ? places - 1 : 1;
  d = drawing_at(b, d.at + b->shot[d.shot].end - d.frame);
  for (int i = 0, shot = d.shot; i < most && d.shot == shot; i++, d = after(b, d))
    want(&w, d);
  return w;
}

static int is_wanted(const Build *b, const Wanted *w, const Place *p) {
  for (int i = 0; i < w->n; i++)
    if (w->d[i].frame == p->frame && is_current(b, p))
      return 1;
  return 0;
}

static int room_for_one(Program *p, const Wanted *a, const Wanted *b) { // -1: none
  if (!p->pid)
    return 0;
  for (int i = 0; i < places; i++)
    if (p->place[i].state == FREE)
      return i;
  for (int i = 0; i < places; i++)
    if (p->place[i].state == READY && !is_wanted(p->build, a, &p->place[i]) &&
        !is_wanted(p->build, b, &p->place[i]))
      return i;
  return -1;
}

static void send_order(Program *p, char *order, size_t n) { // takes it
  int film = p->to;
  // thousands of numbers do not fit into the pipe of a film that is busy
  dispatch_async(p->orders, ^{
    for (size_t done = 0; done < n;) {
      ssize_t more = write(film, order + done, n - done);
      if (more < 0 && errno != EINTR)
        break; // it has ended, which is noticed elsewhere
      done += more > 0 ? more : 0;
    }
    free(order);
  });
}

static void ask(Program *p, int at, Drawing d) {
  static int asked;
  if (!p->pid)
    start_program(p);
  if (!p->n_asked)
    p->since = awake();
  if (p->shot != d.shot)
    p->starts_shot = 1;
  p->shot = d.shot;
  p->asked[p->n_asked++] = at;
  Place *place = &p->place[at];
  place->state = ASKED;
  place->frame = d.frame;
  place->pass = pass;
  place->turn = hand.turn;
  place->values = values_of(p->build);
  place->asked = ++asked;
  char *order;
  size_t n;
  FILE *to = open_memstream(&order, &n);
  if (!to)
    die("out of memory");
  tell_camera(p, to);
  tell_values(p, to);
  fprintf(to, "%d %d %d\n", d.frame, pass, at);
  fclose(to);
  send_order(p, order, n);
}

// Film programs that start at the same moment get in each other's way at Apple's cache: one of them
// misses what the build has left there, and the chip's compiler does all its work again.
static int one_opens(const Build *b) {
  for (int i = 0; b && i < b->programs; i++)
    if (b->program[i].pid && !b->program[i].open)
      return 1;
  return 0;
}

static void ask_for_pictures(Build *b, double t) {
  if (!b || b->wrong || !b->listed)
    return;
  if (b == now)
    use_more(b);
  Drawing d = current(b, t);
  int next = shot_after(b, d.shot);
  Program *front = program_for(b, d.shot, 0, next);
  Program *back = next < 0 ? 0 : program_for(b, next, front, -1);
  Wanted here = wanted_now(b, d, t), there = {.n = 0};
  if (next >= 0)
    there = wanted_next(b, d);
  // A slow engine leaves out pictures evenly.
  double each = usual_time(b) / (side_by_side(b) ? b->programs : 1);
  double step = fmax(1, each * fps);
  for (int i = 0; i < b->programs; i++) {
    Program *p = &b->program[i];
    const Wanted *w = side_by_side(b) || p == front ? &here : p == back ? &there : 0;
    int most = b->no_chip || !playing ? 1 : side_by_side(b) ? 2 : 3, at;
    for (int k = 0; w && k < w->n && p->n_asked < most; k++) {
      Drawing x = w->d[k];
      if (b->shot[x.shot].wrong || place_with(b, x.frame, 0))
        continue;
      if (w == &here && runs(b) && x.at < floor(b->next_at))
        continue;
      if ((at = room_for_one(p, &here, &there)) < 0)
        break;
      if (!p->pid && (one_opens(now) || one_opens(coming))) // it is started after that one
        break;
      ask(p, at, x);
      if (w == &here && playing)
        b->next_at = fmax(b->next_at, x.at) + step;
    }
  }
}

static int is_shown(const Build *b, Drawing d);
static int fits = 1; // the program in table can show the film as it was saved last

// While all rests it sets up the shot, so that the next number is seen sooner.
static void warm_table(double t) {
  Program *p = table ? &table->program[0] : 0;
  if (!p || !fits || table == now || !now || !now->listed || playing || hand.turn || !p->open ||
      p->n_asked)
    return;
  Drawing d = current(now, t);
  if (p->shot == d.shot || table->wrong || !table->listed || !is_shown(now, d) ||
      d.shot >= table->shots || table->shot[d.shot].wrong)
    return;
  ask(p, 0, d);
}

// ---- the picture on the screen --------------------------------------------------
static const char shader[] =
    "#include <metal_stdlib>\n"
    "using namespace metal;\n"
    "kernel void unpack(device const packed_uchar3 *from [[buffer(0)]],\n"
    "                   texture2d<float, access::write> to [[texture(0)]],\n"
    "                   uint2 at [[thread_position_in_grid]]) {\n"
    "  to.write(float4(float3(uchar3(from[at.y * to.get_width() + at.x])) / 255, 1), at);\n"
    "}\n"
    "struct Box { float4 at, colour; };\n" // at: left, top, right, bottom
    "struct Point { float4 at [[position]]; float2 place; float4 colour [[flat]]; };\n"
    "vertex Point corner(device const Box *box [[buffer(0)]],\n"
    "                    constant float2 &size [[buffer(1)]],\n"
    "                    uint i [[vertex_id]], uint n [[instance_id]]) {\n"
    "  float2 c = float2(i & 1, i >> 1 & 1), p = mix(box[n].at.xy, box[n].at.zw, c);\n"
    "  return {float4(p.x / size.x * 2 - 1, 1 - p.y / size.y * 2, 0, 1), c, box[n].colour};\n"
    "}\n"
    "fragment float4 plain(Point p [[stage_in]]) { return p.colour; }\n"
    // The mean over the area of a point of the screen, but over one pixel of the picture at least.
    // colour.xy: how many of its pixels a point of the screen covers.
    "fragment float4 scaled(Point p [[stage_in]], texture2d<float> t [[texture(0)]]) {\n"
    "  float2 size = float2(t.get_width(), t.get_height()), half_ = max(p.colour.xy, 1) / 2;\n"
    "  float2 lo = p.place * size - half_, hi = p.place * size + half_;\n"
    "  float4 sum = 0;\n"
    "  for (float y = floor(lo.y); y < hi.y; y++)\n"
    "    for (float x = floor(lo.x); x < hi.x; x++) {\n"
    "      float2 part = min(hi, float2(x, y) + 1) - max(lo, float2(x, y));\n"
    "      float2 at = clamp(float2(x, y), 0, size - 1);\n"
    "      sum += part.x * part.y * t.read(uint2(at));\n"
    "    }\n"
    "  return float4(sum.rgb / sum.a, 1);\n"
    "}\n";
typedef struct {
  simd_float4 at, colour;
} Box;

static id<MTLCommandQueue> queue;
static id<MTLComputePipelineState> unpack;
static id<MTLRenderPipelineState> plain, scaled;
static id<MTLTexture> picture; // the last one, in the film's own size
static id<MTLTexture> bar;     // a line of text, or nil
static id<MTLTexture> paper;   // what the window would show, when there is none
static CGSize view_size;       // in points of the screen
static double scale = 1;       // of those in a point of AppKit

static struct {
  const Build *build; // 0: one that is gone
  Drawing d;
  int pass, turn, values, asked;
  Eye eye;
} shown;

static int pictures; // so many were shown; 0: the window is empty

static NSWindow *window;
static CAMetalLayer *layer;

static id<MTLRenderPipelineState> painter(id<MTLLibrary> l, NSString *point) {
  MTLRenderPipelineDescriptor *d = [MTLRenderPipelineDescriptor new];
  d.vertexFunction = [l newFunctionWithName:@"corner"];
  d.fragmentFunction = [l newFunctionWithName:point];
  MTLRenderPipelineColorAttachmentDescriptor *c = d.colorAttachments[0];
  c.pixelFormat = MTLPixelFormatBGRA8Unorm;
  c.blendingEnabled = YES;
  c.sourceRGBBlendFactor = MTLBlendFactorSourceAlpha;
  c.destinationRGBBlendFactor = MTLBlendFactorOneMinusSourceAlpha;
  c.sourceAlphaBlendFactor = c.destinationAlphaBlendFactor = MTLBlendFactorOne;
  return [device newRenderPipelineStateWithDescriptor:d error:nil];
}

static id<MTLTexture> image(MTLPixelFormat format, NSUInteger w, NSUInteger h) {
  MTLTextureDescriptor *d = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:format
                                                                               width:w
                                                                              height:h
                                                                           mipmapped:NO];
  d.usage = MTLTextureUsageShaderRead | MTLTextureUsageShaderWrite | MTLTextureUsageRenderTarget;
  d.storageMode = MTLStorageModeShared;
  return [device newTextureWithDescriptor:d];
}

static void open_chip(void) {
  NSError *why = nil;
  device = MTLCreateSystemDefaultDevice();
  id<MTLLibrary> l = [device newLibraryWithSource:@(shader) options:nil error:&why];
  if (!l)
    die(device ? why.localizedDescription.UTF8String
               : "this Mac has no graphics chip for a window");
  queue = [device newCommandQueue];
  unpack = [device newComputePipelineStateWithFunction:[l newFunctionWithName:@"unpack"] error:nil];
  plain = painter(l, @"plain");
  scaled = painter(l, @"scaled");
  picture = image(MTLPixelFormatRGBA8Unorm, W, H);
  if (!queue || !unpack || !plain || !scaled || !picture)
    die("the graphics chip cannot draw the window");
}

static void boxes(id<MTLRenderCommandEncoder> e, id<MTLRenderPipelineState> how,
                  id<MTLTexture> with, const Box *b, int n) {
  id<MTLBuffer> list = [device newBufferWithBytes:b
                                           length:sizeof *b * n
                                          options:MTLResourceStorageModeShared];
  simd_float2 size = {view_size.width, view_size.height};
  [e setRenderPipelineState:how];
  [e setVertexBuffer:list offset:0 atIndex:0];
  [e setVertexBytes:&size length:sizeof size atIndex:1];
  [e setFragmentTexture:with atIndex:0];
  [e drawPrimitives:MTLPrimitiveTypeTriangleStrip vertexStart:0 vertexCount:4 instanceCount:n];
}

static CGRect picture_place(void) { // as large as it goes, in its own proportions
  double k = fmin(view_size.width / W, view_size.height / H);
  double w = round(W * k), h = round(H * k);
  return CGRectMake(floor((view_size.width - w) / 2), floor((view_size.height - h) / 2), w, h);
}

// ---- the timeline
enum { LINE_HEIGHT = 32, LINE_MARGIN = 16 }; // points of AppKit
static double line_until; // it shows until then
static int dragging;

static Box box(double x, double y, double w, double h, float light, float alpha) {
  double s = scale, l = round(x * s), t = round(y * s);
  double r = l + fmax(1, round(w * s)), b = t + fmax(1, round(h * s));
  return (Box){{l, t, r, b}, {light, light, light, alpha}};
}

static void draw_line(id<MTLRenderCommandEncoder> e, const Build *b, int frame) {
  double w = view_size.width / scale, h = view_size.height / scale, y = h - LINE_HEIGHT / 2;
  double long_ = w - 2 * LINE_MARGIN, a_frame = long_ / frames_of(b);
  Box *list = need(sizeof *list * (b->shots + 5));
  int n = 0;
  list[n++] = box(0, h - LINE_HEIGHT, w, LINE_HEIGHT, 0, .5);
  list[n++] = box(LINE_MARGIN, y - 1.5, long_, 3, 1, .3);
  if (one_shot) {
    const Shot *s = &b->shot[shot_at(b, frame)];
    list[n++] = box(LINE_MARGIN + s->first * a_frame, y - 1.5, (s->end - s->first) * a_frame, 3, 1,
                    .4);
  }
  list[n++] = box(LINE_MARGIN, y - 1.5, frame * a_frame, 3, 1, .8);
  for (int i = 0; i < b->shots; i++)
    list[n++] = box(LINE_MARGIN + b->shot[i].first * a_frame, y - 5, 1, 10, 1, .6);
  list[n++] = box(LINE_MARGIN + frame * a_frame - 1.5, y - 8, 3, 16, 1, 1);
  boxes(e, plain, nil, list, n);
  free(list);
}

// ---- all of it
static void draw_view(id<MTLCommandBuffer> c, id<MTLTexture> onto) {
  MTLRenderPassDescriptor *d = [MTLRenderPassDescriptor new];
  d.colorAttachments[0].texture = onto;
  d.colorAttachments[0].loadAction = MTLLoadActionClear;
  d.colorAttachments[0].storeAction = MTLStoreActionStore;
  d.colorAttachments[0].clearColor = MTLClearColorMake(0, 0, 0, 1);
  id<MTLRenderCommandEncoder> e = [c renderCommandEncoderWithDescriptor:d];
  if (pictures) {
    CGRect r = picture_place();
    Box b = {{r.origin.x, r.origin.y, CGRectGetMaxX(r), CGRectGetMaxY(r)},
             {W / r.size.width, H / r.size.height, 0, 0}};
    boxes(e, scaled, picture, &b, 1);
  }
  if (now && now->listed && (dragging || line_until > seconds()))
    draw_line(e, now, current(now, seconds()).frame);
  if (bar) {
    Box b = {{0, 0, bar.width, bar.height}, {1, 1, 0, 0}};
    boxes(e, scaled, bar, &b, 1);
  }
  [e endEncoding];
}

static FILE *script; // 0: there is none
// By the script: nobody sees the window; how often the chip fails; how often there is no drawable.
static int covered, refusals, absences;
static int is_seen(void) {
  return window ? (window.occlusionState & NSWindowOcclusionStateVisible) != 0 : !covered;
}

static int stale; // the window does not show the view as it should be now

static int went_well(NSString *fault) { // nil: it did. A fault that lasts is told once
  static int told;
  stale = fault != nil;
  if (stale && !told)
    print(text("onda: the window could not be drawn: %s\n", fault.UTF8String));
  told = stale;
  return !stale;
}

// Draws the view. new: this picture replaces the one that is there. 0: the chip did not do it.
static int draw(const Place *new) {
  static id<MTLCommandBuffer> late;
  stale = 1; // until all has gone well
  if (refusals > 0 && refusals--)
    return went_well(@"the script says so");
  if (late && late.status < MTLCommandBufferStatusCompleted) // the chip gets no more to do
    return 0;
  late = nil;
  @autoreleasepool {
    id<MTLCommandBuffer> c = [queue commandBuffer];
    if (!c)
      return went_well(@"the graphics chip takes no work");
    if (new) {
      id<MTLComputeCommandEncoder> e = [c computeCommandEncoder];
      [e setComputePipelineState:unpack];
      [e setBuffer:new->pixels offset:0 atIndex:0];
      [e setTexture:picture atIndex:0];
      [e dispatchThreads:MTLSizeMake(W, H, 1) threadsPerThreadgroup:MTLSizeMake(32, 16, 1)];
      [e endEncoding];
    }
    int absent = 0; // there was nothing to draw the view on
    // The drawables of a window that is covered do not come back, and asking for one takes a
    // second.
    if (is_seen() && view_size.width >= 1 && view_size.height >= 1) {
      id<CAMetalDrawable> screen = layer ? [layer nextDrawable] : nil;
      absent = layer ? !screen : absences > 0 && absences--;
      if (!absent)
        draw_view(c, screen ? screen.texture : paper);
      if (screen)
        [c presentDrawable:screen];
    }
    dispatch_semaphore_t done = dispatch_semaphore_create(0);
    [c addCompletedHandler:^(id<MTLCommandBuffer> it) {
      (void)it;
      dispatch_semaphore_signal(done);
    }];
    [c commit];
    // Once it is done the film may use the place again. waitUntilCompleted would wait for as long
    // as a chip hangs.
    if (dispatch_semaphore_wait(done, dispatch_time(DISPATCH_TIME_NOW, 3 * NSEC_PER_SEC))) {
      late = c;
      return went_well(@"the graphics chip does not answer");
    }
    int good = went_well(c.error.localizedDescription);
    stale |= absent;
    return good;
  }
}

static void set_view(double w, double h, double s) { // w, h in points of the screen
  view_size = CGSizeMake(w, h);
  scale = s;
  if (layer) {
    layer.contentsScale = s;
    layer.drawableSize = view_size;
  } else
    paper = image(MTLPixelFormatBGRA8Unorm, w, h);
}

// ---- the bar with a message, and the title --------------------------------------
typedef struct { // a build at work
  pid_t pid;
  int to;
  char *path, *no_chip, *first; // first: the line with the first error
  FILE *saying;                 // all that it says goes into said...
  char *said;                   // ...which is there once saying is closed
  size_t n_said;
  int done, dropped; // dropped: a newer one runs
  int save;
  double from, saved;
  Reader *out, *err;
} Job;
static Job *job;

static char *build_error;  // the first line of it
static struct { // S, while the ordinary build of what is shown is not there yet
  int wanted, frame, pass;
} still;
static char *remark;       // for a moment: a picture was saved
static double remark_until;
static int remark_first; // it is said before a mistake of the film
static int left_out; // pictures in this second
static double second_from;
static int behind, behind_of;    // the last second had so many of so many; 0 0: all

// the first is missing now and then, when the Mac has too much to do
static NSFont *bar_font(void) {
  return [NSFont monospacedSystemFontOfSize:13 * scale weight:NSFontWeightRegular]
             ?: [NSFont userFixedPitchFontOfSize:13 * scale]
             ?: [NSFont systemFontOfSize:13 * scale];
}
static void draw_bar(const char *s, int bad) {
  bar = nil;
  if (!s || view_size.width < 1)
    return;
  int w = view_size.width, h = round(30 * scale);
  NSMutableParagraphStyle *cut = [NSMutableParagraphStyle new];
  cut.lineBreakMode = NSLineBreakByTruncatingTail;
  NSFont *font = bar_font();
  if (!font)
    return; // the next message tries again
  NSDictionary *look = @{
    NSFontAttributeName : font,
    NSForegroundColorAttributeName : NSColor.whiteColor,
    NSParagraphStyleAttributeName : cut,
  };
  uint8_t *pixels = need((size_t)w * h * 4);
  CGColorSpaceRef rgb = CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
  CGContextRef c = CGBitmapContextCreate(pixels, w, h, 8, (size_t)w * 4, rgb,
                                         (CGBitmapInfo)kCGImageAlphaPremultipliedLast);
  CGContextSetRGBFillColor(c, bad ? .55 : .2, bad ? .1 : .2, bad ? .1 : .2, 1);
  CGContextFillRect(c, CGRectMake(0, 0, w, h));
  [NSGraphicsContext saveGraphicsState];
  NSGraphicsContext.currentContext = [NSGraphicsContext graphicsContextWithCGContext:c flipped:NO];
  NSString *line = [NSString stringWithUTF8String:s] ?: @"(a message that is no text)";
  [line drawInRect:NSMakeRect(12 * scale, 0, w - 24 * scale, h - 6 * scale) withAttributes:look];
  [NSGraphicsContext restoreGraphicsState];
  bar = image(MTLPixelFormatRGBA8Unorm, w, h);
  [bar replaceRegion:MTLRegionMake2D(0, 0, w, h) mipmapLevel:0 withBytes:pixels bytesPerRow:4 * w];
  CGContextRelease(c);
  CGColorSpaceRelease(rgb);
  free(pixels);
}

static const char *film_error(void) { // of the shot the window is at
  if (!now)
    return 0;
  if (now->wrong || !now->listed)
    return now->wrong;
  return now->shot[current(now, seconds()).shot].wrong;
}

// What a version still waits for, whose build began at `from`. b: it is built; 0: it is not.
static const char *progress(const Build *b, double from) {
  static char s[60];
  if (b && b->opened) // from here on it is the film that takes long
    snprintf(s, sizeof s, "waiting for the first picture: %d s", (int)(seconds() - b->opened));
  else
    snprintf(s, sizeof s, "building the film: %d s", (int)(seconds() - from));
  return s;
}

// While the last save is on its way to the screen, once that takes long: a big film keeps the
// chip's compiler busy for a minute or more. Else 0.
static int has_onda(void);
static const char *at_work(void) {
  int builds = job && !job->done;
  if (now && now == table) // what was saved is shown, though it is not built yet
    return 0;
  double from = builds ? job->from : coming ? coming->from : 0;
  if (!from || seconds() < from + 2)
    return 0;
  const char *s = progress(builds ? 0 : coming, from);
  static double told; // at this build of a film in C, and at no other
  static char both[120];
  if (builds && !told && now)
    told = has_onda() ? -1 : from;
  if (!builds || told != from)
    return s;
  snprintf(both, sizeof both, "%s   (a film in Onda shows changed numbers at once)", s);
  return both;
}

// ---- the camera in the hand
static double least_way(void) { return fmin(hand.ahead, simd_length(hand.eye.at - hand.eye.from)); }
static int decimals_for(double way) { // so many that nobody sees the rest in the picture
  double n = ceil(log10(5000 / way));
  return n < 0 ? 0 : n > 5 ? 5 : n;
}
static int decimals(void) { return decimals_for(least_way()); }
static double cut(double x, int places) {
  double k = pow(10, places);
  return round(x * k) / k;
}
static simd_double3 cut3(simd_double3 v, int n) {
  return simd_make_double3(cut(v.x, n), cut(v.y, n), cut(v.z, n));
}

static void moved(void) { // the film draws it with the numbers that the line has
  static int turns;
  int n = decimals();
  hand.turn = ++turns;
  hand.sent = (Eye){cut3(hand.eye.from, n), cut3(hand.eye.at, n), cut(hand.eye.degrees, 2)};
}

static void feel(double ahead, double lift) { // what the film says of where the camera is now
  if (ahead > 0)
    hand.ahead = fmax(ahead, .01);
  if (lift > 0) { // the ground is in the way
    lift += pow(10, -decimals());
    hand.eye.from.y += lift;
    hand.eye.at.y += lift;
    moved();
  }
}

static char *digits(double x, int in_c) { // 0.50 is .5, in C .5f
  char s[60];
  snprintf(s, sizeof s, "%.5f", x);
  char *end = s + strlen(s);
  while (end[-1] == '0')
    *--end = 0;
  if (end[-1] == '.')
    *--end = 0;
  char *whole = s + (*s == '-');
  if (!strcmp(whole, "0"))
    return strdup("0");
  if (*whole == '0')
    memmove(whole, whole + 1, strlen(whole));
  return text("%s%s", s, in_c && strchr(s, '.') ? "f" : "");
}

static char *line_of(const Eye *e, int in_c) { // for the film
  double x[] = {e->from.x, e->from.y, e->from.z, e->at.x, e->at.y, e->at.z, e->degrees};
  char *d[7];
  for (int i = 0; i < 7; i++)
    d[i] = digits(x[i], in_c);
  char *s = text(in_c ? "camera(f, v3(%s, %s, %s), v3(%s, %s, %s), %s, 0, 0);"
                           : "camera = Camera(from: (%s, %s, %s), to: (%s, %s, %s), angle: %s°)",
                 d[0], d[1], d[2], d[3], d[4], d[5], d[6]);
  for (int i = 0; i < 7; i++)
    free(d[i]);
  return s;
}
static char *camera_line(void) { return line_of(&hand.sent, hand.in_c); }
static const char *camera_words(void) {
  static char *words;
  char *line = camera_line();
  set_text(&words, text("%s   K copies it, C gives the camera back", line));
  free(line);
  return words;
}

// ---- the number in the hand
typedef struct { // a line of numbers.txt
  int place;     // in the table
  char *file, *name, *written;
  char *was;     // before the hand took it for the first time; 0: it never did
  int start, end, line; // bytes of the file
  int64_t of;           // hash_of() the text of the file for which they are right
  double unit;          // what 1 there is worth; 0: two digits of #ADCC52
  int is_colour;        // from 0 to 1
  int is_whole, least;  // a whole number, and how small it may be
  int shot;             // in whose block it stands, from 1; 0: in none
} Number;
typedef struct {
  Number *v;
  int n;
} List;
static List all;               // as the film's files are now
static List coming_in;         // while they are read
static int changed_last = -1;  // by a save: its place in the table

static struct { // of the files that the compiler has read, while a list comes in
  char *name;
  int64_t hash;
} *text_read;
static int texts_read;

static struct {
  int on, place;
  double x, step;  // as it is written
  int is_chosen;   // by nobody: no number was changed yet, so N took one of the shot
  double wheel;    // less than a step of it
  double unsaved;  // since then it stands still; 0: the file has it
  char *was, *is;  // before the hand took it for the first time; now
  char *file_says; // what it said then, what the hand wrote last, or what an editor has saved
} turned;

static const double STANDS = .6; // seconds; then the number goes into the file

static struct { // the first picture of this moment since the number was taken
  int frame, pass, turn, set;
  uint64_t hash;
  char *is;    // the number then
  int no_use;  // the number is another one now, and the picture is the same
} effect;

static Number *number_at(int place) {
  for (int i = 0; i < all.n; i++)
    if (all.v[i].place == place)
      return &all.v[i];
  return 0;
}
// library/cumulus/cloud.onda, or ../../cumulus/cloud.onda for the example of a library: the name
// cumulus and how long it is. 0: a file of the film itself
static const char *library_of(const char *file, int *n) {
  const char *end = strrchr(file, '/'), *name = end;
  if (!end)
    return 0;
  while (name > file && name[-1] != '/')
    name--;
  *n = (int)(end - name);
  return name;
}
static const char *number_words(void) {
  static char *words;
  const Number *z = number_at(turned.place);
  int long_ = 0;
  const char *library = library_of(z->file, &long_);
  char *whose = library ? text("   In the library %.*s: for all that use it.", long_, library)
                        : strdup("");
  int same = !strcmp(turned.was, turned.is);
  if (turned.is_chosen) {
    set_text(&words, text("%s:%d  %s  %s%s   Up, down or the wheel turn it. "
                          "Another one: Tab, or change it in the file, then N",
                          z->file, z->line, z->name, turned.is, whose));
    free(whose);
    return words;
  }
  const char *no_use =
      effect.no_use ? "   Nothing in this picture changes. Tab takes the next one." : "";
  set_text(&words, text("%s:%d  %s  %s%s%s%s%s   Up, down or the wheel turn it, Z brings %s "
                        "back, N lays it down",
                        z->file, z->line, z->name, turned.was, same ? "" : " -> ",
                        same ? "" : turned.is, whose, no_use, turned.was));
  free(whose);
  return words;
}

static const char *message(int *bad) {
  const char *busy = at_work();
  *bad = 0;
  if (busy) // before what was wrong with the version before
    return busy;
  if (remark && remark_first && remark_until > seconds())
    return remark;
  *bad = 1;
  if (build_error)
    return build_error;
  if (film_error())
    return film_error();
  *bad = 0;
  if (still.wanted)
    return "the picture is saved when the film is built with these numbers";
  if (remark && remark_until > seconds())
    return remark;
  if (turned.on)
    return number_words();
  if (hand.turn)
    return camera_words();
  return pictures ? 0 : now ? progress(now, now->from) : "building the film";
}

static int renew_bar(void) { // 1 if it is another one now
  static char *drawn;
  static double w, s;
  int bad;
  const char *what = message(&bad);
  if (same(what, drawn) && w == view_size.width && s == scale)
    return 0;
  set_text(&drawn, what ? strdup(what) : 0);
  w = view_size.width;
  s = scale;
  draw_bar(what, bad);
  return 1;
}

static void say(char *what, double how_long) { // takes it
  remark_first = 0;
  set_text(&remark, what);
  remark_until = seconds() + how_long;
}

static void say_first(char *what, double how_long) { // even if the film has a mistake
  say(what, how_long);
  remark_first = 1;
}

static long long hundredths(int frame) { // rounded up, so that `onda still` finds this very frame
  return ((long long)frame * 100 + fps - 1) / fps;
}

static char *title_now(void) {
  if (!now || !now->listed)
    return strdup(film_title);
  Drawing d = current(now, seconds());
  if (shown.build == now && !film_error())
    d = shown.d;
  long long h = hundredths(d.frame);
  char *late = behind_of ? text(" — %d of %d pictures a second", behind, behind_of) : strdup("");
  char *s = text("%s — %d %s — %lld:%02lld.%02lld%s%s%s%s", film_title, d.shot + 1,
                 now->shot[d.shot].name, h / 6000, h / 100 % 60, h % 100,
                 pass == 4   ? ""
                 : pass == 3 ? " — pass 3, marks"
                 : pass == 2 ? " — pass 2, colour"
                             : " — pass 1, model",
                 one_shot ? " — repeats this shot" : "",
                 now->no_chip ? " — drawn by the C engine, not live" : "", late);
  free(late);
  return s;
}

static void renew_title(void) {
  static char *there;
  char *s = title_now();
  if (window && !same(s, there))
    window.title = [NSString stringWithUTF8String:s] ?: @"onda";
  set_text(&there, s);
}

// ---- building -------------------------------------------------------------------
static void forget_faults(Build *b) { // so that the shots are tried again
  for (int i = 0; i < b->shots; i++)
    set_text(&b->shot[i].wrong, 0);
}

static char *without_colour(const char *s) {
  char *out = need(strlen(s) + 1), *o = out;
  while (*s)
    if (*s == 27) {
      s += strcspn(s, "mK");
      s += *s != 0;
    } else
      *o++ = *s++;
  return out;
}

static void take_complaint(Job *j, const char *s) { // looks for the line to show
  char *line = without_colour(s);
  int error = strstr(line, "error:") != 0, had_one = j->first && strstr(j->first, "error:");
  int of_use = *line && strcmp(line, "building the film") && !strstr(line, "warning:");
  if ((error && !had_one) || (of_use && !j->first))
    set_text(&j->first, strdup(line));
  free(line);
  fprintf(j->saying, "%s\n", s);
}

static void job_ended(Job *j, int how) {
  if (!j->dropped)
    take_lines(j->err);
  fclose(j->saying);
  if (j->dropped)
    free(j->said);
  else {
    print(j->said);
    if (!j->done) {
      char *end = how_it_ended(how);
      set_text(&build_error, j->first ? strdup(j->first) : text("the build was %s", end));
      note("error %s", build_error);
      still.wanted = 0;
      free(end);
    }
    job = 0;
  }
  if (!j->done)
    close(j->to);
  free(j->path);
  free(j->no_chip);
  free(j->first);
  drop_reader(&j->out);
  drop_reader(&j->err);
  dispatch_async(dispatch_get_main_queue(), ^{ free(j); });
}

static int hold(const char *path) { // the folder of a program. -1: somebody deletes it
  char *folder = strdup(path);
  *strrchr(folder, '/') = 0;
  int lock = open(folder, O_RDONLY | O_CLOEXEC);
  free(folder);
  if (lock >= 0 && flock(lock, LOCK_SH | LOCK_NB)) {
    close(lock);
    lock = -1;
  }
  return lock;
}

static Build *new_build(const char *path, int lock) {
  Build *b = need(sizeof *b);
  b->path = strdup(path);
  b->lock = lock;
  b->known = seconds();
  b->programs = 2;
  for (int i = 0; i < MOST_PROGRAMS; i++) {
    b->program[i].build = b;
    b->program[i].shot = -1;
  }
  return b;
}

static void take_build(Job *j) { // it is ready: start it beside the one that is shown
  int lock = hold(j->path);
  if (lock < 0) {
    set_text(&build_error,
             text("the build is gone (%s). Save the film once more", strerror(errno)));
    note("error %s", build_error);
    return;
  }
  set_text(&build_error, 0);
  note("built %.3f", seconds() - j->from);
  // Only the time of the file is new, or an old text is back: it runs already.
  Build *there = now && !strcmp(now->path, j->path)            ? now
                 : coming && !strcmp(coming->path, j->path) ? coming
                                                               : 0;
  if (there) {
    forget_faults(there);
    if (there == now)
      drop_build(coming), coming = 0;
    close(lock);
    return;
  }
  if (*j->no_chip && !(now && same(now->no_chip, j->no_chip)))
    print(text("onda: the graphics chip cannot draw this film: %s\n"
               "onda: the C engine draws it instead, as fast as it can\n",
               j->no_chip));
  Build *b = new_build(j->path, lock);
  b->no_chip = *j->no_chip ? strdup(j->no_chip) : 0;
  b->saved = j->saved;
  b->save = j->save;
  b->from = j->from;
  drop_build(coming);
  coming = b;
  start_program(&b->program[0]); // it lists the shots
}

static void build(double saved) {
  int in[2], out[2], err[2];
  if (job) {
    job->dropped = 1;
    kill(-job->pid, SIGTERM);
  }
  open_pipe(in);
  open_pipe(out);
  open_pipe(err);
  Job *j = need(sizeof *j);
  j->from = seconds();
  j->saved = saved;
  j->save = saves;
  if (!(j->saying = open_memstream(&j->said, &j->n_said)))
    die("out of memory");
  char *argv[] = {onda, "-play-build", 0};
  pid_t pid = start(argv, (int[]){in[0], out[1], err[1]}, 3, 3, ^(int how) { job_ended(j, how); });
  if (pid < 0)
    die("the film cannot be built");
  j->pid = pid;
  j->to = in[1];
  fcntl(j->to, F_SETFD, FD_CLOEXEC);
  close(in[0]);
  close(out[1]);
  close(err[1]);
  j->out = read_lines(out[0], ^(char *s) {
    if (j->dropped || j->done)
      return;
    if (!j->path) {
      j->path = strdup(s);
      return;
    }
    j->no_chip = strdup(s);
    j->done = 1;
    take_build(j);
    close(j->to); // it may end now
  });
  j->err = read_lines(err[0], ^(char *s) { take_complaint(j, s); });
  job = j;
}

// ---- the second build, with the numbers in a table, and the quick look after a save
typedef struct { // onda -play-numbers
  pid_t pid;
  int to;
  int looks;   // whether the program that is there can show what was saved; else it makes one
  int dropped; // a newer one runs
  int lines, found, changed, done;
  int save; // which one it reads, see saves
  double saved;
  Reader *out;
} Numbers;
static Numbers *numbers;
static void drop_table(void) {
  if (table && table != now)
    drop_build(table);
  if (table != now)
    table = 0;
}

static void set_cell(int i, float x, float built, int shot, int is_new) {
  if (i >= cells) {
    cell = realloc(cell, sizeof *cell * (i + 1));
    if (!cell)
      die("out of memory");
    memset(cell + cells, 0, sizeof *cell * (i + 1 - cells));
    cells = i + 1;
  }
  Cell *c = &cell[i];
  if (is_new)
    *c = (Cell){built, 0, 0};
  c->shot = shot;
  if (c->x == x)
    return;
  c->x = x;
  c->values = values + 1;
  numbers->changed = 1;
  changed_last = i;
}

static void drop_list(List *l) {
  for (int i = 0; i < l->n; i++) {
    free(l->v[i].file);
    free(l->v[i].name);
    free(l->v[i].written);
    free(l->v[i].was);
  }
  free(l->v);
  *l = (List){0, 0};
}
static void add_number(Number z) {
  if (!(coming_in.n & (coming_in.n - 1)) &&
      !(coming_in.v = realloc(coming_in.v, sizeof z * (coming_in.n ? 2 * coming_in.n : 1))))
    die("out of memory");
  coming_in.v[coming_in.n++] = z;
}
static int is_one(const Number *a, const Number *b) { // the same number can have two places
  return a && b && a->start == b->start && !strcmp(a->file, b->file);
}
static double worth(const Number *z, const char *written) {
  return z->unit ? strtod(written, 0) * z->unit : strtol(written, 0, 16) / 255.;
}

static int64_t hash_of(NSData *d) { // as hash_of_file() in numbers.onda
  uint64_t h = 1469598103934665603u;
  const uint8_t *c = d.bytes;
  for (size_t i = 0; i < d.length; i++)
    h = (h ^ c[i]) * 1099511628211u;
  return h;
}
static void take_text(char *s) { // NAME and hash of a file
  char *hash = strchr(s, '\t');
  if (!hash || !(text_read = realloc(text_read, sizeof *text_read * (texts_read + 1))))
    die("out of memory");
  *hash++ = 0;
  text_read[texts_read].name = strdup(s);
  text_read[texts_read++].hash = strtoll(hash, 0, 10);
}
static int64_t text_of(const char *file) {
  for (int i = 0; i < texts_read; i++)
    if (!strcmp(text_read[i].name, file))
      return text_read[i].hash;
  return 0;
}
static int is_as_listed(const Number *z) { // nobody has changed its file since
  return hash_of([NSData dataWithContentsOfFile:@(z->file)]) == z->of;
}

static void take_number(char *s) { // a line of numbers.txt, and the value that was built
  char *part[13];
  for (int i = 0; i < 13; i++)
    if (!(part[i] = strsep(&s, "\t")))
      return;
  int place = atoi(part[0]), is_hex = !strcmp(part[9], "hex");
  int is_colour = !strcmp(part[9], "colour"), least = 0;
  int is_whole = sscanf(part[9], "whole %d", &least) == 1;
  // what the hand has done since the save goes before what the file says, unless that is new, too
  int ahead = turned.on && turned.unsaved && numbers->looks &&
              is_one(number_at(turned.place), number_at(place)) &&
              !strcmp(part[11], turned.file_says);
  add_number((Number){place, strdup(part[2]), strdup(part[7]), strdup(part[11]), 0, atoi(part[3]),
                      atoi(part[4]), atoi(part[5]), text_of(part[2]),
                      is_hex ? 0 : is_colour || is_whole ? 1 : strtod(part[9], 0),
                      is_hex || is_colour, is_whole, least, atoi(part[10])});
  if (!ahead)
    set_cell(place, strtof(part[8], 0), strtof(part[12], 0), !strcmp(part[1], "shot"),
             !numbers->looks);
}

// The next build takes from the last one what was compiled for the graphics chip. So its folder has
// to stay, though the build is shown no more.
static int last_build = -1;
static void keep_last(int lock) {
  if (last_build >= 0)
    close(last_build);
  last_build = lock;
}

static void show_table(void) { // instead of the ordinary build, which has other numbers
  Build *was = now;
  if (table == now || !table->listed || table->wrong || !now || !now->listed)
    return;
  follow(table, was);
  shown.build = 0; // the picture stays
  now = table;
  keep_last(fcntl(was->lock, F_DUPFD_CLOEXEC, 0));
  drop_build(was);
}

static void renew_list(int is_new) { // and finds the number in the hand again
  Number *old = turned.on ? number_at(turned.place) : 0, *z = 0;
  for (int i = 0; old && !z && i < coming_in.n; i++) // is_new: the places are other ones
    if (is_new ? is_one(&coming_in.v[i], old) : coming_in.v[i].place == old->place)
      z = &coming_in.v[i];
  if (!z)
    turned.on = turned.unsaved = 0;
  else {
    turned.place = z->place;
    if (strcmp(z->written, turned.file_says)) { // an editor has changed it
      set_text(&turned.file_says, strdup(z->written));
      set_text(&turned.is, strdup(z->written));
      set_text(&turned.was, strdup(z->written));
      set_text(&z->was, strdup(z->written)); // and that is now what Z brings back
      turned.x = z->unit ? strtod(z->written, 0) : strtol(z->written, 0, 16);
      turned.unsaved = 0;
      effect.set = effect.no_use = 0;
    }
  }
  if (is_new) {
    const Number *last = number_at(changed_last);
    changed_last = -1;
    for (int i = 0; last && i < coming_in.n; i++)
      if (is_one(&coming_in.v[i], last))
        changed_last = coming_in.v[i].place;
  }
  for (int i = 0; i < all.n; i++) // unless an editor has given it another value
    for (int k = is_new ? 0 : i; all.v[i].was && k < (is_new ? coming_in.n : i + 1); k++)
      if (k < coming_in.n && !coming_in.v[k].was &&
          !strcmp(coming_in.v[k].written, all.v[i].written) &&
          (is_new ? is_one(&coming_in.v[k], &all.v[i]) : coming_in.v[k].place == all.v[i].place)) {
        coming_in.v[k].was = all.v[i].was;
        all.v[i].was = 0;
      }
  drop_list(&all);
  all = coming_in;
  coming_in = (List){0, 0};
}

static void numbers_saved(void);
static void numbers_known(Numbers *n) {
  if (n->found && n->looks)
    numbers_saved();
  if (n->found)
    renew_list(!n->looks);
  if (!n->found) {
    fits = 0;
    note("numbers do not do");
    return;
  }
  fits = 1;
  values_of_save = n->save;
  if (!n->changed)
    return;
  values++;
  note("numbers changed");
  if (n->looks) {
    values_saved = n->saved;
    show_table();
  }
}

static void look_ended(Numbers *n) {
  if (!n->dropped) {
    numbers = 0;
    if (!n->done) // the film cannot be read as it is now
      fits = 0;
  }
  close(n->to);
  drop_reader(&n->out);
  dispatch_async(dispatch_get_main_queue(), ^{ free(n); });
}

static void take_table(Numbers *n, const char *path) {
  n->found = *path != 0;
  if (!n->found || n->looks)
    return;
  int lock = hold(path);
  if (lock < 0) {
    n->found = 0;
    return;
  }
  drop_table();
  cells = 0;
  values = 0;
  table = new_build(path, lock);
}

static Build *tried; // the ordinary build beside which it was made, or cannot be made

static void stop_numbers(void) {
  if (!numbers)
    return;
  numbers->dropped = 1;
  kill(-numbers->pid, SIGTERM);
  numbers = 0;
  tried = 0;
}

static void start_numbers(const char *program, double saved) {
  int in[2], out[2];
  stop_numbers();
  open_pipe(in);
  open_pipe(out);
  int nowhere = open("/dev/null", O_WRONLY | O_CLOEXEC);
  drop_list(&coming_in);
  while (texts_read)
    free(text_read[--texts_read].name);
  Numbers *n = need(sizeof *n);
  n->looks = program != 0;
  n->saved = saved;
  n->save = saves;
  char *argv[] = {onda, "-play-numbers", (char *)program, 0};
  pid_t pid = start(argv, (int[]){in[0], out[1], nowhere}, 3, 3, ^(int how) {
    (void)how;
    if (!n->dropped)
      take_lines(n->out);
    look_ended(n);
  });
  close(in[0]);
  close(out[1]);
  close(nowhere);
  if (pid < 0) {
    close(in[1]);
    close(out[0]);
    free(n);
    return;
  }
  n->pid = pid;
  n->to = in[1];
  fcntl(n->to, F_SETFD, FD_CLOEXEC);
  numbers = n;
  n->out = read_lines(out[0], ^(char *s) {
    if (n->dropped)
      return;
    if (!n->lines++)
      take_table(n, s);
    else if (!strncmp(s, "file\t", 5))
      take_text(s + 5);
    else if (!strcmp(s, "done")) {
      n->done = 1;
      numbers_known(n);
      if (n->found && !n->looks)
        start_program(&table->program[0]); // it lists the shots, and is ready for the first change
      close(n->to); // it may end now
      n->to = -1;
    } else if (n->found)
      take_number(s);
  });
}

static uint64_t built_files, last_files; // the hashes of the film's files
static void files_saved(int by_hand);

static void keep_table(void) { // builds it when nothing else is to do
  if (last_files != built_files || numbers || job || coming || !now || now == table ||
      now->no_chip || !now->first_answer || (table && fits) || tried == now || !has_onda())
    return;
  tried = now;
  start_numbers(0, 0);
}

// ---- the film's files
static int is_watched(const char *name) { // onda.conf: a mistake in it stops the build as well
  const char *dot = strrchr(name, '.');
  return !strcmp(name, "onda.conf") ||
         (dot && *name != '.' &&
          (!strcmp(dot, ".c") || !strcmp(dot, ".h") || !strcmp(dot, ".onda")));
}

static int is_of_library(const char *name) { // the same ones as in build.c
  const char *dot = strrchr(name, '.');
  return *name != '.' && dot && (!strcmp(dot, ".onda") || !strcmp(name, "library.conf"));
}
typedef void (^Take)(const char *path, const struct stat *st);
static void files_in(const char *folder, int is_library, Take take) {
  DIR *d = opendir(folder);
  for (struct dirent *e; d && (e = readdir(d));) {
    struct stat st;
    if (!(is_library ? is_of_library(e->d_name) : is_watched(e->d_name)))
      continue;
    char *path = is_library ? text("%s/%s", folder, e->d_name) : strdup(e->d_name);
    if (!stat(path, &st))
      take(path, &st);
    free(path);
  }
  if (d)
    closedir(d);
}
// The film's own files, and those of the libraries beside it. The example film of a library has
// them above itself (library_files() in build.c).
static void each_file(Take take) {
  const char *all_ = access("../library.conf", F_OK) ? "library" : "../..";
  files_in(".", 0, take);
  DIR *d = opendir(all_);
  for (struct dirent *e; d && (e = readdir(d));) {
    if (*e->d_name == '.')
      continue;
    char *folder = text("%s/%s", all_, e->d_name);
    files_in(folder, 1, take);
    free(folder);
  }
  if (d)
    closedir(d);
}

typedef struct {
  uint64_t hash;
  double saved; // the newest
} Files;

// Done 20 times a second: that sees every way an editor saves, and costs next to nothing.
static Files look_at_files(void) {
  __block Files f = {0, 0};
  each_file(^(const char *path, const struct stat *st) {
    uint64_t h = 0xcbf29ce484222325u;
    for (const char *s = path; *s; s++)
      h = (h ^ (uint8_t)*s) * 0x100000001b3u;
    int64_t facts[] = {st->st_mtimespec.tv_sec, st->st_mtimespec.tv_nsec, st->st_size,
                       st->st_ino};
    for (int i = 0; i < 4; i++)
      h = (h ^ (uint64_t)facts[i]) * 0x9e3779b97f4a7c15u, h ^= h >> 29;
    f.hash += h; // the order of a folder's names is not fixed
    f.saved = fmax(f.saved, st->st_mtimespec.tv_sec + st->st_mtimespec.tv_nsec * 1e-9);
  });
  return f;
}

static int own_save; // the hand has written its number, and that was not seen yet
static void compare_files(Files f) {
  // Whether only numbers were changed is asked at once. If the file is still being written, it is
  // asked again.
  if (f.hash != last_files && f.hash != built_files) {
    saves++;
    files_saved(own_save);
    if (own_save) // by the hand, not by an editor
      own_save = 0;
    else if (still.wanted) {
      still.wanted = 0;
      say(strdup("not saved: the film was changed again before it was built"), 3);
    }
    stop_numbers(); // it may hold up the build
    if (table)
      start_numbers(table->path, f.saved);
  }
  if (f.hash == last_files && f.hash != built_files) { // no longer being written
    built_files = f.hash;
    if (numbers && !numbers->looks)
      stop_numbers(); // of two builds in a folder the second has to wait
    build(f.saved);
  }
  last_files = f.hash;
}

// The ordinary program comes back when no number is in the hand any more, and if a picture is to be
// saved. If the hand has changed nothing, no save brings it.
static void back_from_table(void) {
  if (now != table || !now || job || coming || numbers || own_save || turned.unsaved ||
      last_files != built_files || (turned.on && !still.wanted))
    return;
  if (!build_error)
    build(look_at_files().saved);
  else if (still.wanted) {
    still.wanted = 0;
    say_first(strdup("not saved: the film has a mistake and cannot be built"), 4);
  }
}

static dispatch_source_t watch_files(void) { // beside the main thread: a busy disk can take a while
  dispatch_queue_t beside = dispatch_queue_create("files", DISPATCH_QUEUE_SERIAL);
  dispatch_source_t t = dispatch_source_create(DISPATCH_SOURCE_TYPE_TIMER, 0, 0, beside);
  dispatch_source_set_timer(t, DISPATCH_TIME_NOW, .03 * 1e9, 0);
  dispatch_source_set_event_handler(t, ^{
    Files f = look_at_files();
    dispatch_async(dispatch_get_main_queue(), ^{ @autoreleasepool { compare_files(f); } });
  });
  dispatch_resume(t);
  return t;
}

static int has_onda(void) { // is the film written in Onda?
  int found = 0;
  DIR *d = opendir(".");
  for (struct dirent *e; d && (e = readdir(d));) {
    const char *dot = strrchr(e->d_name, '.');
    found |= dot && dot != e->d_name && !strcmp(dot, ".onda");
  }
  if (d)
    closedir(d);
  return found;
}

// ---- showing --------------------------------------------------------------------
static double asked_at; // a key asked for another picture then; 0: that picture is there

static int is_shown(const Build *b, Drawing d) {
  return shown.build == b && shown.d.frame == d.frame && shown.pass == pass &&
         shown.turn == hand.turn && shown.values == values_of(b);
}

static void count_again(double t) {
  left_out = 0;
  second_from = t;
}

static void see_effect(const Place *p) { // of the number in the hand
  if (!turned.on || playing || shown.build != table || p->values != values)
    return;
  uint64_t h = 0xcbf29ce484222325u;
  const uint8_t *s = p->pixels.contents;
  for (size_t i = 0; i < (size_t)W * H * 3 / 8; i++) {
    uint64_t x;
    memcpy(&x, s + 8 * i, 8);
    h = (h ^ x) * 0x100000001b3u;
    h ^= h >> 32;
  }
  if (!effect.set || effect.frame != p->frame || effect.pass != p->pass || effect.turn != p->turn) {
    effect.set = 1;
    effect.frame = p->frame;
    effect.pass = p->pass;
    effect.turn = p->turn;
    effect.hash = h;
    set_text(&effect.is, strdup(turned.is));
  }
  effect.no_use = effect.hash == h && strcmp(effect.is, turned.is);
}

static void show(Build *b, Drawing d, const Place *p, double t) {
  if (!draw(p)) // the next tick tries again
    return;
  pictures++;
  shown.build = b;
  shown.d = d;
  shown.pass = pass;
  shown.turn = p->turn;
  shown.values = p->values;
  shown.asked = p->asked;
  shown.eye = p->eye;
  if (runs(b) && t > due(b, d.at + d.length)) // it was counted as left out, but here it is
    left_out--;
  double end = seconds();
  if (runs(b))
    note("show %d late %.2f shot %d took %.2f", d.frame, (t - due(b, d.at)) * 1e3, d.shot + 1,
         (end - t) * 1e3);
  else
    note("show %d stopped shot %d took %.2f", d.frame, d.shot + 1, (end - t) * 1e3);
  see_effect(p);
  if (values_saved && b == table && p->values == values) {
    note("numbers %.3f after the save", time_of_day() - values_saved);
    values_saved = 0;
  }
  if (asked_at && is_shown(b, current(b, t))) {
    note("answer %.2f", (end - asked_at) * 1e3);
    asked_at = 0;
  }
}

// For the title, and the notes. Called before d is shown.
static void count_due(const Build *b, Drawing d, double t) {
  static Drawing last;
  static const Build *of;
  static double zero;
  static int seen;
  if (!runs(b))
    return;
  if (of != b || zero != b->zero || !seen) { // the clock was set, or nobody was looking
    of = b;
    zero = b->zero;
    last = d;
    count_again(t);
  }
  seen = is_seen();
  while (last.at < d.at) {
    if (shown.build != b || last.at > shown.d.at) {
      left_out++;
      note("drop %d shot %d", last.frame, last.shot + 1);
    }
    last = after(b, last);
  }
  if (t < second_from + 1)
    return;
  int full = (int)round((double)fps / b->shot[d.shot].hold);
  behind_of = left_out > 0 ? full : 0;
  behind = full - left_out < 0 ? 0 : full - left_out;
  if (behind_of)
    note("behind %d of %d", behind, behind_of);
  count_again(t);
}

// While camera or numbers change faster than the film draws: the newest picture of this moment.
static const Place *on_the_way(const Build *b, int frame) {
  const Place *best = 0;
  int least = shown.build == b && shown.d.frame == frame && shown.pass == pass ? shown.asked : 0;
  for (int i = 0; i < b->programs; i++)
    for (int k = 0; b->program[i].pid && k < places; k++) {
      const Place *p = &b->program[i].place[k];
      if (p->state == READY && p->frame == frame && p->pass == pass && !p->turn == !hand.turn &&
          p->asked > least) {
        best = p;
        least = p->asked;
      }
    }
  return best;
}

static void show_what_is_due(double t) {
  Build *b = now;
  if (!b || !b->listed || b->wrong)
    return;
  Drawing d = current(b, t);
  if (b->shot[d.shot].wrong) {
    if (runs(b)) // the clock stands until the film is repaired, or the user goes elsewhere
      set_clock(b, d.frame);
    return;
  }
  const Place *p = place_with(b, d.frame, READY);
  if (b->waiting && p) {
    b->waiting = 0;
    b->zero = t;
    count_again(t);
  }
  count_due(b, d, t);
  if (!is_shown(b, d)) {
    Drawing x = d;
    if (!p && (hand.turn || b == table))
      p = on_the_way(b, d.frame);
    // a slow engine: the last one that is there and newer than what is shown
    for (int i = 0; !p && runs(b) && i < 100; i++) {
      x = before(b, x);
      if (shown.build == b && shown.pass == pass && x.at <= shown.d.at)
        break;
      p = place_with(b, x.frame, READY);
    }
    if (p)
      show(b, x, p, t);
  }
}

static void save_still(int frame, int of_pass);
static void change_over(double t) { // to the new build, once it can go on
  Build *b = coming;
  if (!b)
    return;
  if (now == table && now && turned.unsaved) // the hand is ahead of it
    return;
  if (now == table && now && b->save < values_of_save) { // its numbers are older
    coming = 0;
    drop_build(b);
    return;
  }
  if (b->wrong) { // what is shown goes on
    set_text(&build_error, strdup(b->wrong));
    coming = 0;
    drop_build(b);
    return;
  }
  if (!b->listed)
    return;
  if (!b->set) { // it has just told its shots
    if (now)
      follow(b, now);
    else if (first_frame < frames_of(b))
      set_clock(b, first_frame);
    else {
      long long h = frames_of(b) * 100ll / fps;
      print(text("onda: the film ends at %lld:%02lld.%02lld\n", h / 6000, h / 100 % 60, h % 100));
      quit(2);
    }
  }
  Drawing d = current(b, t);
  int ready = place_with(b, d.frame, READY) || b->shot[d.shot].wrong ||
              (b->first_answer && t > b->first_answer + 1);
  if (now && !ready)
    return;
  shown.build = 0; // the picture stays
  if (now && hand.turn)
    hand.frame = moment_in(b, now, hand.frame);
  if (now && still.wanted)
    still.frame = moment_in(b, now, still.frame);
  if (now && now->programs > b->programs && !b->no_chip == !now->no_chip)
    b->programs = now->programs;
  if (now != table)
    drop_build(now);
  now = b;
  keep_last(-1);
  coming = 0;
  count_again(t);
  if (ready)
    note("changed %.3f after the save, %.3f after the build", time_of_day() - b->saved,
         t - b->known);
  if (still.wanted) {
    still.wanted = 0;
    save_still(still.frame, still.pass);
  }
}

static void check_patience(Build *b, double t) { // a film that hangs is stopped. t: awake()
  for (int i = 0; b && i < b->programs; i++) {
    Program *p = &b->program[i];
    if (p->pid && !p->too_long && (p->n_asked || !b->listed) && t > p->since + patience_with(p)) {
      p->too_long = 1;
      kill(p->pid, SIGKILL);
    }
  }
}

static dispatch_source_t timer;
static void set_timer(double t) {
  double next = t + .5;
  if (now && now->listed && !now->wrong && runs(now) && is_seen())
    next = fmin(next, due(now, after(now, current(now, t)).at));
  if (remark && remark_until > t)
    next = fmin(next, remark_until);
  if (line_until > t)
    next = fmin(next, line_until);
  if (turned.unsaved && !numbers)
    next = fmin(next, turned.unsaved + STANDS);
  double wait = fmax(0, next - seconds());
  dispatch_source_set_timer(timer, dispatch_time(DISPATCH_TIME_NOW, wait * 1e9 + 1000),
                            DISPATCH_TIME_FOREVER, 0);
}

static int write_number(int at_once);
static int callers_wait; // so many that asked by onda live wait for a picture
static void answer_callers(void);
static int ticked; // since the last line of the script: only then does the next one come
static void run_script(void);
static void tick(void) {
  static double line_was;
  static int running;
  if (running) // an event from inside one of the calls below
    return;
  running = 1;
  double t = seconds(), at = awake();
  check_patience(now, at);
  check_patience(coming, at);
  if (table != now)
    check_patience(table, at);
  if (turned.unsaved && t > turned.unsaved + STANDS)
    write_number(0);
  change_over(t);
  keep_table();
  Drawing was = shown.d;
  int redraw = stale;
  stale = 0; // only a draw in this tick makes it 1 again
  show_what_is_due(t);
  redraw |= renew_bar();
  if (line_was && line_until <= t && !dragging) {
    line_was = 0;
    redraw = 1;
  } else if (line_until > t || dragging) {
    redraw |= !line_was || (dragging && was.frame == shown.d.frame);
    line_was = 1;
  }
  if (redraw && !stale) // one try in a tick: without a drawable each takes a second
    draw(0);
  // the clock goes on, but pictures that nobody sees only cost the battery
  if (is_seen() || callers_wait)
    ask_for_pictures(now, t);
  ask_for_pictures(coming, t); // it takes over with its first one, or tells what is wrong with it
  back_from_table();
  if (!job && !coming)
    warm_table(t);
  answer_callers();
  renew_title();
  set_timer(t);
  running = 0;
  ticked = 1;
  run_script();
}

// ---- what the user does ---------------------------------------------------------
enum { SAVING = 10 }; // seconds that it may take when the window closes
static int saving(void) { // so many pictures are being saved
  int n = 0;
  for (int i = 0; i < processes; i++)
    n += process[i].most == SAVING;
  return n;
}

static void save_picture(void) {
  if (!now || shown.build != now) {
    say(strdup("there is no picture of this version to save"), 3);
    return;
  }
  if (shown.turn) {
    say(strdup("this camera is not the film's: put its line into the film, or give it back with C"), 4);
    return;
  }
  if (saving() > 3) { // the key is held down
    say(strdup("the pictures before this one are still being saved"), 3);
    return;
  }
  if (now == table) { // its pictures are not those of a render to the last digit
    still.wanted = 1;
    still.frame = shown.d.frame;
    still.pass = shown.pass;
    return;
  }
  save_still(shown.d.frame, shown.pass);
}

static void save_still(int frame, int of_pass) {
  int out[2];
  open_pipe(out);
  int nothing = open("/dev/null", O_RDONLY | O_CLOEXEC);
  char *v[] = {onda, "-play-still", now->path, text("%d", !now->no_chip),
               text("%d", picture_w), text("%d", picture_h), text("%d", fps), text("%d", quality),
               text("%d", of_pass), text("%lld", hundredths(frame) * 10000), 0};
  __block char *last = 0;
  __block Reader *r = 0;
  pid_t pid = start(v, (int[]){nothing, out[1], out[1]}, 3, SAVING, ^(int how) {
    take_lines(r);
    drop_reader(&r);
    int good = WIFEXITED(how) && !WEXITSTATUS(how);
    say(text("%s", good && last ? last : "the picture could not be saved: see the terminal"), 2.5);
    note("saved %s", last ? last : "nothing");
    set_text(&last, 0);
  });
  for (int i = 3; i < 10; i++)
    free(v[i]);
  close(nothing);
  close(out[1]);
  if (pid < 0) {
    close(out[0]);
    return;
  }
  r = read_lines(out[0], ^(char *s) {
    pass_on(r, s);
    set_text(&last, strncmp(s, "done: ", 6) ? strdup(s) : text("saved %s", s + 6));
  });
}

static void go_to(int frame) {
  if (!now || !now->listed)
    return;
  forget_faults(now);
  if (hand.turn && shot_at(now, frame) != shot_at(now, current(now, seconds()).frame))
    hand.turn = 0; // it belongs to its shot
  set_clock(now, frame);
  if (coming && coming->listed)
    follow(coming, now);
  behind_of = 0;
  asked_at = seconds();
}

static void stop_or_play(int play) {
  if (!now || !now->listed) {
    playing = play;
    return;
  }
  Drawing d = current(now, seconds());
  playing = play;
  go_to(shown.build == now && !play && shown.d.shot == d.shot ? shown.d.frame : d.frame);
}

static void take_camera(void) {
  if (shown.build != now || !shown.eye.degrees || shown.turn) {
    say(strdup("there is no picture whose camera could be taken"), 3);
    return;
  }
  int played = playing;
  if (playing)
    stop_or_play(0);
  hand.eye = shown.eye;
  hand.ahead = simd_length(hand.eye.at - hand.eye.from); // until the film says more
  hand.frame = shown.d.frame;
  hand.played = played;
  hand.in_c = !has_onda();
  moved();
  go_to(hand.frame);
}

static void give_back(void) {
  hand.turn = 0;
  playing = hand.played;
  go_to(hand.frame);
}

// ---- turning a number
static double power_of_ten(double x) { return pow(10, floor(log10(x) + 1e-9)); }
static int points(const char *s) { // digits behind the point; -1: there is none
  const char *dot = strchr(s, '.');
  return dot ? (int)strspn(dot + 1, "0123456789") : -1;
}

// A step is .5 to 5 in a hundred of the number. It stays so while the number is in the hand.
static double step_of(const Number *z) {
  double x = fabs(strtod(z->written, 0));
  if (!z->unit)
    return 1;
  if (z->is_colour)
    return .01;
  if (z->is_whole)
    return x < 1 ? 1 : fmax(1, power_of_ten(x / 2) / 10);
  if (x == 0)
    return z->unit == 1 ? .01 : 1;
  return power_of_ten(x / 2) / 10;
}

// As the file has it: .60 stays with two digits, 1.5 becomes 2.0 and not 2, a whole number.
static char *as_written(const Number *z, double x, int digits) {
  if (!z->unit) {
    int big = strpbrk(z->written, "ABCDEF") != 0;
    return text(big ? "%02X" : "%02x", (int)x);
  }
  int least = points(turned.was);
  char *s = text("%.*f", digits, x), *end = s + strlen(s);
  for (int n = points(s); n > (least < 0 ? 0 : least) && end[-1] == '0'; n--)
    *--end = 0;
  if (end[-1] == '.')
    *--end = 0;
  char *digit = s + (*s == '-');
  if (strtod(s, 0) == 0)
    memmove(s, digit, strlen(digit) + 1); // no -0
  else if (*digit == '0' && turned.was[*turned.was == '-'] != '0')
    memmove(digit, digit + 1, strlen(digit));
  return s;
}

static NSData *all_of(const char *file) { return [NSData dataWithContentsOfFile:@(file)]; }

// Files that onda has made of the text of a film, or that were the film until a moment ago, lie
// here under the name of the film's file and six letters. git does not see the folder. In the name
// of a library's file / is %2F: library/cumulus/cloud.onda is another one than cloud.onda.
#define PUT ".onda/put-"
static char *path_as_name(const char *path) {
  char *s = need(3 * strlen(path) + 1), *to = s;
  for (; *path; path++)
    if (*path == '/' || *path == '%')
      to += sprintf(to, "%%%02X", *path);
    else
      *to++ = *path;
  return s;
}
static void name_as_path(char *s) { // in its place
  char *to = s;
  for (; *s; s++) {
    int is_slash = !strncmp(s, "%2F", 3), is_coded = is_slash || !strncmp(s, "%25", 3);
    *to++ = is_slash ? '/' : *s;
    s += is_coded ? 2 : 0;
  }
  *to = 0;
}

// A library is written only in the film's own copy. A link may lead to one that other films read,
// and the example of a library reads the library itself.
static int is_elsewhere(const char *file, const char *place) {
  int n;
  char *home = library_of(file, &n) ? realpath(".", 0) : 0;
  size_t long_ = home ? strlen(home) : 0;
  int is_here = !home || (!strncmp(place, home, long_) && place[long_] == '/');
  free(home);
  return !is_here;
}

// Such a file goes only if its text is one of these two; anything else may be all that is left of
// what somebody has written. Returns if it is gone.
static int drop_copy(const char *copy, int64_t a, int64_t b) {
  NSData *d = all_of(copy);
  return d && (hash_of(d) == a || hash_of(d) == b) && !unlink(copy);
}

// The one place where onda changes a file of the user's. The new text is first written whole into
// another file, with all that belongs to the old one (rights, tags, attributes), and flushed to the
// disk. Then the two change places in one step, and only now is the old one looked at for the last
// time: if somebody has saved in between, they change back. seen: hash_of() what it is made from.
// Returns 0, or in plain words why it was not done, and where another text lies that was found.
static char *put_in_file(const char *file, int64_t seen, const char *s, size_t n) {
  char *place = realpath(file, 0);
  struct stat st;
  if (!place || stat(place, &st)) {
    free(place);
    return text("not written: %s cannot be read: %s", file, strerror(errno));
  }
  int64_t ours = hash_of([NSData dataWithBytesNoCopy:(void *)s length:n freeWhenDone:NO]);
  char *name = strrchr(place, '/') + 1, *coded = path_as_name(file), *why = 0;
  char *copy = text(PUT "%s-XXXXXX", coded);
  free(coded);
  char *said = 0;
  int old = -1, new = -1, swapped = 0;
  if (is_elsewhere(file, place))
    why = text("lies outside of the film's folder, and other films may use it: "
               "change it in an editor");
  else if (access(place, W_OK) ||
           st.st_flags & (UF_IMMUTABLE | SF_IMMUTABLE | UF_APPEND | SF_APPEND))
    why = text("is protected against writing");
  else if (st.st_nlink > 1) // the other name would keep the old text
    why = text("has a second name on the disk (a hard link), so only an editor should change it");
  else if ((old = open(place, O_RDONLY | O_CLOEXEC)) < 0)
    why = text("cannot be read: %s", strerror(errno));
again:
  if (!why && (new = mkstemp(copy)) < 0)
    why = text("cannot be written: %s", strerror(errno));
  if (!why) {
    fcntl(new, F_SETFD, FD_CLOEXEC);
    int good = write(new, s, n) == (ssize_t)n && !fcopyfile(old, new, 0, COPYFILE_METADATA) &&
               !futimens(new, 0) && (!fcntl(new, F_FULLFSYNC) || !fsync(new));
    if (!good)
      why = text("cannot be written: %s", strerror(errno));
    else if (hash_of(all_of(place)) != seen)
      why = text("was changed just now");
    else if (!renamex_np(copy, place, RENAME_SWAP)) {
      swapped = 1;
      if (hash_of(all_of(copy)) != seen) {
        if (!renamex_np(copy, place, RENAME_SWAP))
          why = text("was changed just now");
      }
    } else if (errno == EXDEV && !strncmp(copy, PUT, strlen(PUT))) { // a link to another disk
      unlink(copy);
      close(new);
      free(copy);
      copy = text("%.*s.onda-%s-XXXXXX", (int)(name - place), place, name);
      goto again;
    } else if (errno != ENOTSUP || rename(copy, place)) // a disk that cannot do that
      why = text("cannot be written: %s", strerror(errno));
    if (!swapped)
      unlink(copy); // nobody else has ever had it
    else if (!drop_copy(copy, seen, ours)) {
      said = text(why ? "%s has what somebody saved into %s just after another save"
                      : "%s has what somebody saved just now, %s the number of the hand",
                  copy, file);
      print(text("onda: %s\n", said));
    }
  }
  if (why && !said)
    said = text("not written: %s %s", file, why);
  free(why);
  if (old >= 0)
    close(old);
  if (new >= 0)
    close(new);
  free(copy);
  free(place);
  return said;
}

// What a window left that was stopped while it wrote. A copy of what the film's file says goes.
static void look_for_copies(void) {
  DIR *d = opendir(".onda");
  char *first = 0;
  int found = 0;
  for (struct dirent *e; d && (e = readdir(d));) {
    char *copy = text(".onda/%s", e->d_name);
    int long_ = (int)strlen(copy) - (int)strlen(PUT) - 7; // of the name of the film's file
    if (!strncmp(copy, PUT, strlen(PUT)) && long_ > 0) {
      char *file = text("%.*s", long_, copy + strlen(PUT));
      name_as_path(file);
      NSData *now_ = all_of(file);
      if (!now_ || !drop_copy(copy, hash_of(now_), hash_of(now_))) {
        found++;
        if (!first)
          first = strdup(copy);
      }
      free(file);
    }
    free(copy);
  }
  if (d)
    closedir(d);
  if (!found)
    return;
  char *more = found > 1 ? text(" and %d more", found - 1) : strdup("");
  char *what = text("%s%s: another text of the film, left when a window was stopped. "
                    "Look into it, then delete it", first, more);
  print(text("onda: %s\n", what));
  say_first(what, 10);
  free(more);
  free(first);
}

static void take_file(void) { // what the file says goes before the hand
  turned.unsaved = 0;
  turned.on = 0;
  if (table)
    start_numbers(table->path, time_of_day());
}

static void number_written(const Number *z, const char *from, const char *to);
// At exactly its place, and only into the very text for which that place was told.
// Returns whether the file now says what the hand says. If not, the bar says why, and the number is
// out of the hand.
static int write_number(int at_once) {
  Number *z = turned.on && turned.unsaved ? number_at(turned.place) : 0;
  if (!z)
    return 1;
  if (numbers && !at_once) // the places are being read anew
    return 0;
  if (!strcmp(turned.is, turned.file_says)) {
    turned.unsaved = 0;
    return 1;
  }
  NSData *d = all_of(z->file);
  const char *s = d.bytes;
  int n = (int)d.length, long_ = z->end - z->start;
  if (hash_of(d) != z->of) {
    say_first(text("not written: %s was changed just now. N takes the number again", z->file), 4);
    take_file();
    return 0;
  }
  int before = z->start - 1; // x - .5 becomes x - (-.5)
  while (before >= 0 && s[before] == ' ')
    before--;
  int in_brackets = *turned.is == '-' && *z->written != '-' && before >= 0 &&
                    strchr("+-*/%", s[before]);
  char *new = text(in_brackets ? "(%s)" : "%s", turned.is), *all_of_it = need(n + strlen(new) + 1);
  int m = (int)strlen(new);
  memcpy(all_of_it, s, z->start);
  memcpy(all_of_it + z->start, new, m);
  memcpy(all_of_it + z->start + m, s + z->end, n - z->end);
  int long_now = n - long_ + m;
  char *why = put_in_file(z->file, z->of, all_of_it, long_now);
  if (why) {
    note("%s", why);
    say_first(why, 5);
    free(new);
    free(all_of_it);
    take_file();
    return 0;
  }
  int64_t of = hash_of([NSData dataWithBytesNoCopy:all_of_it length:long_now freeWhenDone:YES]);
  free(new);
  note("wrote %s:%d %s", z->file, z->line, turned.is);
  number_written(z, turned.file_says, turned.is);
  stop_numbers(); // it has read the file as it was before; the new one is read at once
  int start = z->start, longer = m - long_;
  char *file = z->file;
  for (int i = 0; i < all.n; i++) {
    Number *o = &all.v[i];
    if (strcmp(o->file, file))
      continue;
    o->of = of;
    if (o->start < start)
      continue;
    if (o->start > start) {
      o->start += longer;
      o->end += longer;
    } else {
      set_text(&o->written, strdup(turned.is));
      o->start += in_brackets;
      o->end = o->start + (int)strlen(turned.is);
    }
  }
  set_text(&turned.file_says, strdup(turned.is));
  turned.unsaved = 0;
  own_save = 1;
  values_of_save = saves + 1; // a build of before has another number
  return 1;
}

static void number_moved(void) { // the film draws what is written in turned.is
  const Number *z = number_at(turned.place);
  remark_until = 0;
  turned.is_chosen = 0;
  if (still.wanted) {
    still.wanted = 0;
    say(strdup("not saved: the number was turned before the film was built"), 3);
  }
  for (int i = 0; i < all.n; i++)
    if (is_one(&all.v[i], z)) {
      Cell *c = &cell[all.v[i].place];
      c->x = worth(&all.v[i], turned.is);
      c->values = values + 1;
    }
  values++;
  turned.unsaved = seconds();
  show_table();
  forget_faults(now);
  now->next_at = -1e18;
  asked_at = seconds();
  note("turned %s", turned.is);
}

static int taken; // so often has a number been taken
static void take_place(int place) {
  Number *z = number_at(place);
  taken++;
  turned.on = 1;
  turned.place = place;
  turned.x = z->unit ? strtod(z->written, 0) : strtol(z->written, 0, 16);
  turned.step = step_of(z);
  turned.wheel = turned.unsaved = 0;
  turned.is_chosen = 0;
  if (!z->was)
    z->was = strdup(z->written);
  set_text(&turned.was, strdup(z->was));
  set_text(&turned.is, strdup(z->written));
  set_text(&turned.file_says, strdup(z->written));
  effect.set = effect.no_use = 0;
  remark_until = 0;
  changed_last = place;
}


static int lay_down(void) { // 0: it could not be written
  int is_written = write_number(1);
  turned.on = 0;
  return is_written;
}

static void turn_by(double steps) {
  const Number *z = number_at(turned.place);
  char *end;
  if (!table || !fits || !is_as_listed(z)) {
    say_first(strdup(build_error ? "the film has a mistake: "
                                   "its numbers can be turned when that is put right"
                                 : "this version is being made ready: a moment"), 2);
    return;
  }
  strtod(z->written, &end);
  if (z->unit && (*end || strpbrk(z->written, "xXe"))) {
    say(text("%s is written so that it can be changed only in the file", z->written), 3);
    return;
  }
  if (z->is_whole && fabs(steps) * turned.step < 1)
    steps = (steps < 0 ? -1 : 1) / turned.step; // there is nothing finer
  double x = turned.x + steps * turned.step, least = turned.step * fmin(1, fabs(steps));
  int digits = least < 1 ? (int)round(-log10(least)) : 0; // behind the point
  digits = MAX(digits, MAX(points(turned.is), points(turned.was)));
  x = round(x * pow(10, digits)) / pow(10, digits);
  if (z->is_colour)
    x = fmax(0, fmin(x, z->unit ? fmax(1, turned.x) : 255));
  if (z->is_whole)
    x = fmax(z->least, fmin(x, 1e6));
  if (x == turned.x)
    return;
  turned.x = x;
  set_text(&turned.is, as_written(z, x, digits));
  number_moved();
}

static void number_back(void) {
  const Number *z = number_at(turned.place);
  if (!table || !fits || !is_as_listed(z) || !strcmp(turned.is, turned.was))
    return;
  turned.x = z->unit ? strtod(turned.was, 0) : strtol(turned.was, 0, 16);
  set_text(&turned.is, strdup(turned.was));
  number_moved();
}

static int order(const Number *a, const Number *b) { // in the film, and behind it the libraries
  int n, files = strcmp(a->file, b->file);
  int libraries = (library_of(a->file, &n) != 0) - (library_of(b->file, &n) != 0);
  return libraries ? libraries : files ? files : a->start - b->start;
}
// z 0: the very first; shot 0: any
static const Number *neighbour(const Number *z, int back, int shot) {
  const Number *best = 0;
  for (int i = 0; i < all.n; i++) {
    const Number *o = &all.v[i];
    int from_z = z ? order(o, z) : 1, from_best = best ? order(o, best) : 0;
    if ((!shot || o->shot == shot) && (back ? from_z < 0 : from_z > 0) &&
        (!best || (back ? from_best > 0 : from_best < 0)))
      best = o;
  }
  return best;
}
// sun or camera, for these surely show in the picture
static const Number *first_of_shot(int shot) {
  static const char *const names[] = {"sun", "from", "to", "angle"};
  for (int k = 0; k < 4; k++)
    for (const Number *z = 0; (z = neighbour(z, 0, shot));)
      if (!strcmp(z->name, names[k]))
        return z;
  const Number *z = neighbour(0, 0, shot);
  return z ? z : neighbour(0, 0, 0);
}
static void grasp_number(void) {
  const char *why = 0;
  if (!now || !now->listed)
    return;
  if (!has_onda())
    why = "only the numbers of a film in Onda can be turned here";
  else if (now->no_chip)
    why = "the graphics chip cannot draw this film, so its numbers cannot be turned here";
  else if (!table || !fits || (numbers && !numbers->looks) || !table->listed)
    why = "the numbers of this version can be turned in a moment: they are being made ready";
  else if (table->wrong || !all.n)
    why = "this film has no numbers that can be turned";
  if (why) {
    say(strdup(why), 4);
    return;
  }
  const Number *z = number_at(changed_last);
  int is_chosen = !z;
  if (!z)
    z = first_of_shot(current(now, seconds()).shot + 1);
  take_place(z->place);
  turned.is_chosen = is_chosen;
  show_table();
  shown.build = 0; // the picture stays, but comes once more: to compare with
  asked_at = seconds();
}

static void next_number(int back) {
  if (turned.on) {
    if (!lay_down())
      return; // the bar says why
    const Number *z = neighbour(number_at(turned.place), back, 0);
    if (z)
      changed_last = z->place;
  }
  grasp_number();
}

static void copy_line(void) {
  if (!hand.turn) {
    say(strdup("K copies the line of a camera in your hand. C takes it"), 3);
    return;
  }
  char *line = camera_line();
  note("copied %s", line);
  if (!script) { // what the user has copied is no business of a test
    [NSPasteboard.generalPasteboard clearContents];
    [NSPasteboard.generalPasteboard setString:@(line) forType:NSPasteboardTypeString];
  }
  say(text("copied: %s", line), 3);
  free(line);
}

// Which way is ahead, right and up, and how many points of AppKit the picture has for the angle
// whose tangent is 1.
typedef struct {
  simd_double3 ahead, right, up;
  double size;
} Aim;
static Aim aim(void) {
  Aim a = {.ahead = simd_normalize(hand.eye.at - hand.eye.from)};
  double flat = hypot(a.ahead.x, a.ahead.z);
  // straight up or down: as the engine has it
  simd_double3 up = simd_make_double3(0, 1, 0);
  if (flat <= 1e-3)
    up = simd_make_double3(0, 0, a.ahead.y > 0 ? -1 : 1);
  a.right = simd_normalize(simd_cross(up, a.ahead));
  a.up = simd_cross(a.ahead, a.right);
  a.size = picture_place().size.height / scale / 2 / tan(hand.eye.degrees * M_PI / 360);
  return a;
}

// x, y: the mouse has moved by so many points, y upwards. What it has grabbed goes with it.
static void look_round(double x, double y) {
  Aim a = aim();
  double far = simd_length(hand.eye.at - hand.eye.from);
  simd_double3 way = simd_normalize(a.ahead - a.right * (x / a.size) - a.up * (y / a.size));
  if (fabs(way.y) > .99) // over the top everything would stand on its head
    way = simd_normalize(a.ahead - a.right * (x / a.size));
  hand.eye.at = hand.eye.from + way * far;
}
static void go_aside(double x, double y) { // and up or down
  Aim a = aim();
  simd_double3 way = (a.right * x + simd_make_double3(0, y, 0)) * (-hand.ahead / a.size);
  hand.eye.from += way;
  hand.eye.at += way;
}
static void go_nearer(double n) { // each step is a share of the way that is left; less than 0: away
  double way = hand.ahead * (1 - exp(-n));
  simd_double3 step = aim().ahead * way;
  if (hand.ahead - way < .01)
    return;
  hand.eye.from += step;
  hand.eye.at += step;
  hand.ahead -= way;
}
static void hand_moved(void) {
  moved();
  now->next_at = -1e18; // what was asked for ahead is no use any more
  asked_at = seconds();
}

enum { KEY_LEFT = 1, KEY_RIGHT, KEY_UP, KEY_DOWN, KEY_ESCAPE, KEY_TAB };

static void step_back(void);
static double touched; // when the user last did something here

static void press(int key, int shift, int fine) { // fine: with the option key
  touched = seconds();
  int full = window && (window.styleMask & NSWindowStyleMaskFullScreen);
  if (key >= 'A' && key <= 'Z')
    key += 'a' - 'A';
  note("key %d", key);
  if (key == KEY_ESCAPE && turned.on && !full) {
    lay_down();
    return;
  }
  if (key == KEY_ESCAPE && hand.turn && !full) {
    give_back();
    return;
  }
  if (key == 'q' || (key == KEY_ESCAPE && !full))
    quit(0);
  if (key == 'f' || key == KEY_ESCAPE)
    [window toggleFullScreen:nil];
  if (key == ' ')
    stop_or_play(!playing);
  if (key == 's') {
    write_number(1); // what is saved is what the file says
    save_picture();
  }
  if (key >= '1' && key <= '4') {
    pass = key - '0';
    if (now && now->listed) {
      now->next_at = -1e18;
      if (!runs(now) || now->shot[current(now, seconds()).shot].wrong)
        go_to(current(now, seconds()).frame);
    }
    if (coming)
      coming->next_at = -1e18;
    asked_at = seconds();
  }
  if (!now || !now->listed)
    return;
  if (key == 'c') {
    if (hand.turn)
      give_back();
    else
      take_camera();
  }
  if (key == 'k')
    copy_line();
  if (key == 'n') {
    if (turned.on)
      lay_down();
    else
      grasp_number();
  }
  if (key == KEY_TAB)
    next_number(shift);
  if (turned.on && key == 'z')
    number_back();
  if (key == 'u')
    step_back();
  if (turned.on && (key == KEY_UP || key == KEY_DOWN)) {
    turn_by((key == KEY_UP ? 1 : -1) * (shift ? 10 : fine ? .1 : 1));
    return;
  }
  if (key == KEY_LEFT || key == KEY_RIGHT) {
    if (playing)
      stop_or_play(0);
    Drawing d = current(now, seconds());
    int to = d.frame + (key == KEY_LEFT ? -fps : fps), last = frames_of(now) - 1;
    if (!shift && key == KEY_RIGHT)
      to = d.frame + d.length;
    else if (!shift)
      to = d.frame - 1; // the last frame of the drawing before
    go_to(to < 0 ? 0 : drawing_of(now, to > last ? last : to));
  }
  if (key == KEY_UP || key == KEY_DOWN) {
    int i = current(now, seconds()).shot + (key == KEY_UP ? -1 : 1);
    if (i < now->shots)
      go_to(now->shot[i < 0 ? 0 : i].first);
  }
  if (key == 'l') {
    int frame = current(now, seconds()).frame;
    one_shot = !one_shot;
    if (runs(now)) { // the clock goes on, in another range
      long at = (long)floor((seconds() - now->zero) * fps + 1e-6);
      now->zero = due(now, at);
      now->base = frame;
      now->next_at -= at;
      shown.d.at -= at;
      if (coming && coming->listed)
        follow(coming, now);
    }
  }
}

static void to_line(double x) { // x: points of AppKit from the left edge
  double share = (x - LINE_MARGIN) / (view_size.width / scale - 2 * LINE_MARGIN);
  int frame = share * frames_of(now);
  if (frame != current(now, seconds()).frame)
    go_to(frame);
}

static void mouse_moved(void) { line_until = seconds() + 2; }

static int played_before, grabbed; // grabbed: the picture, by the hand that has the camera
static double mouse_x, mouse_y;
static struct { // the last click into the picture
  int x, y; // points of a still, from the upper left corner
  int frame, set;
  char *question; // what the film program was asked about it: FRAME PASS X,Y; 0: nothing
  char *facts;    // its answer, a line for each (engine/report.c); 0: none yet
} click;
static char *facts_coming; // of the question that is being answered
static pid_t told_by;      // the program that was asked last

static void take_fact(const Program *p, const char *line) {
  if (p->pid != told_by)
    return;
  set_text(&facts_coming, text("%s%s\n", facts_coming ? facts_coming : "", line));
}
// The word at place i, behind the name of the fact. "": there is no such fact or word
static char *word_in(const char *facts, const char *name, int i) {
  size_t n = strlen(name);
  while (facts && (strncmp(facts, name, n) || !strchr("\t\n", facts[n])))
    facts = (facts = strchr(facts, '\n')) && facts[1] ? facts + 1 : 0;
  for (; facts && i >= 0; i--) {
    facts += strcspn(facts, "\t\n");
    facts = *facts == '\t' ? facts + 1 : 0;
  }
  return facts ? text("%.*s", (int)strcspn(facts, "\t\n"), facts) : strdup("");
}
static void say_place(void) { // what lies there, in the bar; all of it says onda live
  enum { MATERIAL, ID, NUMBER, THING, LINE, LIBRARY, FROM, FAR, LIGHT, WORDS };
  char *w[WORDS], *error = word_in(click.facts, "error", 0);
  for (int i = 0; i <= FROM; i++)
    w[i] = word_in(click.facts, "seen", i);
  w[FAR] = word_in(click.facts, "distance", 0);
  w[LIGHT] = word_in(click.facts, "tone", 1);
  if (*error)
    say(text("%d,%d: %s", click.x, click.y, error), 5);
  else if (!*w[MATERIAL])
    say(text("%d,%d: the sky", click.x, click.y), 5);
  else
    say(text("%d,%d: %s, %s m away%s%s%s%s%s%s%s%s%s", click.x, click.y, w[MATERIAL], w[FAR],
             !strcmp(w[LIGHT], "shadow") ? ", in shadow" : "", *w[THING] ? "   " : "", w[THING],
             *w[THING] ? " at " : "", w[LINE], *w[LIBRARY] ? ", in the library " : "", w[LIBRARY],
             *w[FROM] ? ", called at " : "", w[FROM]),
        8);
  for (int i = 0; i < WORDS; i++)
    free(w[i]);
  free(error);
}
static void place_told(const Program *p, const char *question) {
  if (p->pid != told_by)
    return;
  char *facts = facts_coming;
  facts_coming = 0;
  if (!click.question || strcmp(question, click.question)) { // another click came after it
    free(facts);
    return;
  }
  set_text(&click.facts, facts);
  note("told %s", question);
  say_place();
}
// The film program says what is there, with the camera and the numbers of the picture. While the
// film runs it has pictures to draw.
static void ask_about_click(void) {
  set_text(&click.question, 0);
  set_text(&click.facts, 0);
  if (!now || !now->listed || playing || !is_shown(now, current(now, seconds())))
    return;
  Program *p = 0;
  for (int i = 0; i < now->programs && !p; i++)
    if (now->program[i].pid && now->program[i].open && now->program[i].shot == shown.d.shot)
      p = &now->program[i];
  if (!p)
    return;
  if (p->pid != told_by)
    set_text(&facts_coming, 0);
  told_by = p->pid;
  // the film draws larger than the still: the pixel under the middle of the still's
  click.question = text("%d %d %d,%d", shown.d.frame, shown.pass,
                        (2 * click.x + 1) * W / (2 * picture_w),
                        (2 * click.y + 1) * H / (2 * picture_h));
  char *order;
  size_t n;
  FILE *to = open_memstream(&order, &n);
  if (!to)
    die("out of memory");
  tell_camera(p, to);
  tell_values(p, to);
  fprintf(to, "what %s\n", click.question);
  fclose(to);
  send_order(p, order, n);
}
static void clicked(double x, double y) {
  CGRect r = picture_place();
  double across = (x * scale - r.origin.x) / r.size.width;
  double down = (view_size.height - y * scale - r.origin.y) / r.size.height;
  if (!pictures || across < 0 || across >= 1 || down < 0 || down >= 1)
    return;
  click.x = across * picture_w;
  click.y = down * picture_h;
  click.frame = shown.d.frame;
  click.set = 1;
  ask_about_click();
}
static struct { // the button is down, and the mouse has not moved since
  double x, y;
  int is_click;
} pressed;
static void mouse_down(double x, double y) { // y from the lower edge
  touched = seconds();
  pressed.x = x;
  pressed.y = y;
  pressed.is_click = y > LINE_HEIGHT;
  if (y > LINE_HEIGHT && hand.turn) {
    grabbed = 1;
    mouse_x = x;
    mouse_y = y;
    return;
  }
  mouse_moved();
  if (y > LINE_HEIGHT || !now || !now->listed)
    return;
  dragging = 1;
  played_before = playing;
  if (playing)
    stop_or_play(0);
  to_line(x);
}
static void mouse_dragged(double x, double y, int shift) {
  touched = seconds();
  if (hypot(x - pressed.x, y - pressed.y) > 3) // a hand is never quite still
    pressed.is_click = 0;
  if (grabbed) {
    if (hand.turn && (x != mouse_x || y != mouse_y)) {
      (shift ? go_aside : look_round)(x - mouse_x, y - mouse_y);
      hand_moved();
    }
    mouse_x = x;
    mouse_y = y;
    return;
  }
  mouse_moved();
  if (dragging && now && now->listed)
    to_line(x);
}
static void wheel_turned(double n) { // 1: a tenth of the way
  touched = seconds();
  if (turned.on && !hand.turn && n) {
    turned.wheel += n;
    double whole = trunc(turned.wheel);
    turned.wheel -= whole;
    if (whole)
      turn_by(whole);
    return;
  }
  if (!hand.turn || !n)
    return;
  go_nearer(fmax(-1, fmin(1, n * .1)));
  hand_moved();
}
static void mouse_up(void) {
  if (pressed.is_click)
    clicked(pressed.x, pressed.y);
  pressed.is_click = 0;
  if (dragging && played_before)
    stop_or_play(1);
  dragging = grabbed = 0;
}

// ---- what was changed since the window opened -------------------------------------
typedef struct {
  double at;   // time of day
  int by_hand; // how often a number had been taken then; 0: an editor has saved it
  int is_back; // U has taken it back
  char *file;  // or several
  int line;    // 0: a save that changed something else than numbers
  char *name, *from, *to;
} Change;
enum { MOST_CHANGES = 1000 }; // the oldest are forgotten
static Change change[MOST_CHANGES];
static int changes;
static double opened_at; // time of day

static void drop_change(int i) {
  Change *c = &change[i];
  free(c->file);
  free(c->name);
  free(c->from);
  free(c->to);
  memmove(c, c + 1, sizeof *c * (--changes - i));
}
static void add_change(Change c) {
  if (changes == MOST_CHANGES)
    drop_change(0);
  c.at = time_of_day();
  change[changes++] = c;
}
static int goes_back; // U writes: that is no change of its own
static void number_written(const Number *z, const char *from, const char *to) { // by the hand
  Change *c = changes ? &change[changes - 1] : 0;
  if (goes_back)
    return;
  if (!c || c->is_back || c->by_hand != taken || c->line != z->line || strcmp(c->file, z->file)) {
    add_change((Change){.by_hand = taken, .file = strdup(z->file), .line = z->line,
                        .name = strdup(z->name), .from = strdup(from), .to = strdup(to)});
    return;
  }
  set_text(&c->to, strdup(to)); // it has not been laid down since
  c->at = time_of_day();
  if (!strcmp(c->from, to))
    drop_change(changes - 1);
}

typedef struct { // a file of the film
  char *name;
  struct timespec at;
  off_t size;
  ino_t number;
  int is_there;
} Known;
static void files_saved(int by_hand) { // which are other ones than at the last call?
  static Known *known;
  static int n, asked;
  __block char *names = strdup("");
  for (int i = 0; i < n; i++)
    known[i].is_there = 0;
  each_file(^(const char *path, const struct stat *st) {
    int i = 0;
    while (i < n && strcmp(known[i].name, path))
      i++;
    if (i == n) {
      if (!(known = realloc(known, sizeof *known * ++n)))
        die("out of memory");
      known[i] = (Known){.name = strdup(path)};
    }
    Known *k = &known[i];
    if (k->number != st->st_ino || k->size != st->st_size ||
        k->at.tv_sec != st->st_mtimespec.tv_sec || k->at.tv_nsec != st->st_mtimespec.tv_nsec)
      set_text(&names, text("%s%s%s", names, *names ? ", " : "", k->name));
    k->at = st->st_mtimespec;
    k->size = st->st_size;
    k->number = st->st_ino;
    k->is_there = 1;
  });
  for (int i = 0; i < n; i++)
    if (!known[i].is_there) {
      set_text(&names, text("%s%s%s (gone)", names, *names ? ", " : "", known[i].name));
      free(known[i].name);
      known[i--] = known[--n];
    }
  Change *c = changes ? &change[changes - 1] : 0;
  int again = c && !c->line && !strcmp(c->file, names) && time_of_day() < c->at + 1;
  if (!asked++ || by_hand || again || !*names) // again: an editor may write a file in two steps
    free(names);
  else
    add_change((Change){.file = names});
}

// Only numbers were changed by the last save: then they stand in the list in the place of the file.
static void numbers_saved(void) {
  int n = 0;
  for (int i = 0; i < coming_in.n && i < all.n; i++) {
    const Number *a = &all.v[i], *b = &coming_in.v[i];
    int twice = 0; // one that has two places in the table
    if (a->place != b->place || !strcmp(a->written, b->written))
      continue;
    for (int k = 0; k < i && !twice; k++)
      twice = is_one(b, &coming_in.v[k]);
    if (twice)
      continue;
    add_change((Change){.file = strdup(b->file), .line = b->line, .name = strdup(b->name),
                        .from = strdup(a->written), .to = strdup(b->written)});
    n++;
  }
  int first = changes - n;
  if (n && first > 0 && !change[first - 1].line)
    drop_change(first - 1);
}

// Takes back the last change of a number that still stands in the film as it was written then.
static void step_back(void) {
  if (!write_number(1))
    return; // the bar says why
  for (int i = changes - 1; i >= 0; i--) {
    Change *c = &change[i];
    const Number *best = 0;
    if (!c->line || c->is_back)
      continue;
    for (int k = 0; k < all.n; k++) {
      const Number *z = &all.v[k];
      if (!strcmp(z->file, c->file) && !strcmp(z->name, c->name) && !strcmp(z->written, c->to) &&
          (!best || abs(z->line - c->line) < abs(best->line - c->line)))
        best = z;
    }
    if (!best)
      continue;
    if (!table || !fits || !is_as_listed(best)) {
      say_first(strdup("this version is being made ready: a moment"), 2);
      return;
    }
    take_place(best->place);
    set_text(&turned.is, strdup(c->from));
    turned.x = best->unit ? strtod(c->from, 0) : strtol(c->from, 0, 16);
    number_moved();
    goes_back = 1;
    int is_written = write_number(1);
    goes_back = 0;
    if (!is_written)
      return;
    turned.on = 0;
    c->is_back = 1;
    say(text("taken back: %s:%d  %s  %s -> %s", best->file, best->line, c->name, c->to, c->from),
        3);
    return;
  }
  say(strdup("no number was changed that could be taken back"), 3);
}

// ---- onda live: others ask what is shown --------------------------------------------
//
// A program of the same user connects to the socket .onda/live and writes one line: state, go and a
// time in microseconds, stop, play, picture and a name, or changes, with a tab between the words.
// The answer: "ok", or "no" and the reason; then what is shown, one fact in each line (tell_facts);
// then "done". cli/live.onda makes sentences of it. Nothing that comes in is run, and the only file
// that is written for it is a picture in out/. The window neither moves nor comes to the front.
#define DOOR ".onda/live" // relative: a socket's name has 103 bytes at most, a folder's more
enum { LONGEST_ORDER = 400, MOST_CALLERS = 8 };
static int listens; // to nobody but this window: it holds the lock
typedef struct {
  int to;
  char *name; // the picture that shall be saved; "": any name; 0: only the facts are wanted
  double since, until;
  int pictures; // so many had been shown then
} Caller;
static Caller caller[MOST_CALLERS]; // those that wait, callers_wait of them
static dispatch_queue_t answers;

static void send_answer(int to, char *s) { // takes both. Who asks may be slow to read
  dispatch_async(answers, ^{
    ssize_t n;
    for (const char *at = s; *at && (n = write(to, at, strlen(at))) > 0; at += n)
      ;
    close(to);
    free(s);
  });
}

static void fact(FILE *to, const char *name, int n, ...) { // n texts, with a tab before each
  va_list a;
  va_start(a, n);
  fputs(name, to);
  while (n--) {
    fputc('\t', to);
    for (const char *s = va_arg(a, const char *); *s; s++)
      fputc((uint8_t)*s < ' ' || *s == 127 ? ' ' : *s, to);
  }
  fputc('\n', to);
  va_end(a);
}
static const char *in_words(long long n) { // good for the next eight calls
  static char s[8][24];
  static int i;
  i = (i + 1) % 8;
  snprintf(s[i], sizeof s[i], "%lld", n);
  return s[i];
}

static char *eye_line(void) { // the camera of the picture that is shown, or 0
  if (hand.turn)
    return camera_line();
  if (!shown.build || shown.build != now || !shown.eye.degrees ||
      (!runs(now) && !is_shown(now, current(now, seconds())))) // it is that of another moment
    return 0;
  Eye e = shown.eye;
  int n = decimals_for(simd_length(e.at - e.from));
  e = (Eye){cut3(e.from, n), cut3(e.at, n), cut(e.degrees, 2)};
  return line_of(&e, !has_onda());
}

static void tell_facts(FILE *to) {
  fact(to, "film", 1, film_title);
  if (now && now->listed) {
    Drawing d = current(now, seconds());
    fact(to, "shot", 3, in_words(d.shot + 1), in_words(now->shots), now->shot[d.shot].name);
    fact(to, "moment", 2, in_words(hundredths(d.frame)), in_words(hundredths(frames_of(now))));
  }
  fact(to, "clock", 2, playing ? "runs" : "stands", one_shot ? "repeats" : "");
  fact(to, "pass", 1, in_words(pass));
  fact(to, "size", 2, in_words(picture_w), in_words(picture_h));
  char *line = eye_line();
  if (line)
    fact(to, "camera", 2, hand.turn ? "hand" : "film", line);
  free(line);
  const Number *z = turned.on ? number_at(turned.place) : 0;
  if (z)
    fact(to, "number", 6, z->file, in_words(z->line), z->name, turned.was, turned.is,
         strcmp(turned.is, turned.file_says) ? "not saved" : "saved");
  if (click.set)
    fact(to, "click", 3, in_words(click.x), in_words(click.y), in_words(hundredths(click.frame)));
  for (const char *s = click.set ? click.facts : 0; s && *s; s += strcspn(s, "\n") + 1)
    fprintf(to, "there\t%.*s\n", (int)strcspn(s, "\n"), s);
  const char *error = build_error ? build_error : film_error();
  int looks = numbers && numbers->looks;
  int builds = (job && !job->done) || coming || last_files != built_files || looks;
  int is_new = now && !build_error &&
               (now == table ? values_of_save >= saves && !values_saved && !looks : !builds);
  fact(to, "save", 1, is_new ? "shown" : builds ? "being built" : "not shown");
  if (error)
    fact(to, "error", 1, error);
}

static void answer(int to, const char *no, const char *file) { // no: why it was not done, or 0
  char *s = 0;
  size_t n;
  FILE *f = open_memstream(&s, &n);
  if (!f)
    die("out of memory");
  if (no)
    fact(f, "no", 1, no);
  else
    fact(f, "ok", 0);
  if (file)
    fact(f, "saved", 1, file);
  tell_facts(f);
  fact(f, "done", 0);
  fclose(f);
  send_answer(to, s);
}

static const char *clock_time(double at) { // good until the next call
  static char s[20];
  time_t t = (time_t)at;
  strftime(s, sizeof s, "%H:%M:%S", localtime(&t));
  return s;
}
static void answer_changes(int to) {
  char *s = 0;
  size_t n;
  FILE *f = open_memstream(&s, &n);
  if (!f)
    die("out of memory");
  fact(f, "ok", 0);
  fact(f, "opened", 1, clock_time(opened_at));
  for (int i = 0; i < changes; i++) {
    const Change *c = &change[i];
    fact(f, "change", 8, clock_time(c->at), c->by_hand ? "hand" : "file", c->is_back ? "back" : "",
         c->file, in_words(c->line), c->name ? c->name : "", c->from ? c->from : "",
         c->to ? c->to : "");
  }
  fact(f, "done", 0);
  fclose(f);
  send_answer(to, s);
}

// Into out/, as large as a still. Never over a file that is there: with a name of the window's own
// it takes the next one that is free.
static void save_view(int to, const char *name) {
  size_t n = (size_t)W * H * 4;
  uint8_t *pixels = need(n);
  [picture getBytes:pixels bytesPerRow:W * 4 fromRegion:MTLRegionMake2D(0, 0, W, H) mipmapLevel:0];
  long long h = hundredths(shown.d.frame);
  char *own = *name ? 0 : text("live-%02lld%02lld.%02lld", h / 6000, h / 100 % 60, h % 100);
  char *asked = strdup(name);
  static int files;
  // onda still removes those that a stopped window left
  char *part = text("out/still-live-%d.%d.part.png", files++, getpid());
  dispatch_async(dispatch_get_global_queue(QOS_CLASS_UTILITY, 0), ^{
    @autoreleasepool {
      CGColorSpaceRef rgb = CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
      CGContextRef from = CGBitmapContextCreate(pixels, W, H, 8, W * 4, rgb,
                                                (CGBitmapInfo)kCGImageAlphaNoneSkipLast);
      CGImageRef all_of_it = CGBitmapContextCreateImage(from);
      if (W != picture_w || H != picture_h) {
        CGContextRef small = CGBitmapContextCreate(0, picture_w, picture_h, 8, 0, rgb,
                                                   (CGBitmapInfo)kCGImageAlphaNoneSkipLast);
        CGContextSetInterpolationQuality(small, kCGInterpolationHigh);
        CGContextDrawImage(small, CGRectMake(0, 0, picture_w, picture_h), all_of_it);
        CGImageRelease(all_of_it);
        all_of_it = CGBitmapContextCreateImage(small);
        CGContextRelease(small);
      }
      NSData *png = [[[NSBitmapImageRep alloc] initWithCGImage:all_of_it]
          representationUsingType:NSBitmapImageFileTypePNG
                       properties:@{}];
      CGImageRelease(all_of_it);
      CGContextRelease(from);
      CGColorSpaceRelease(rgb);
      free(pixels);
      NSError *fault = nil;
      mkdir("out", 0777);
      char *final = 0, *no = 0;
      int bad = ![png writeToFile:@(part) options:0 error:&fault];
      if (bad)
        no = text("the picture cannot be written: %s", fault.localizedDescription.UTF8String);
      for (int i = 1; !bad && i < 1000; i++) {
        set_text(&final, own && i > 1 ? text("out/%s-%d.png", own, i)
                                      : text("out/%s.png", own ? own : asked));
        bad = link(part, final) != 0;
        if (!bad || errno != EEXIST || !own || i == 999)
          break;
        bad = 0;
      }
      if (bad && !no)
        no = errno == EEXIST ? text("%s is there already. Give another name", final)
                             : text("%s cannot be written: %s", final, strerror(errno));
      unlink(part);
      dispatch_async(dispatch_get_main_queue(), ^{
        answer(to, no, no ? 0 : final);
        free(no);
        free(final);
      });
      free(own);
      free(asked);
      free(part);
    }
  });
}

static int is_file_name(const char *s) { // of a picture in out/, without its .png
  size_t n = strlen(s);
  if (n > 200 || *s == '.' || *s == '-')
    return 0;
  for (; *s; s++)
    if ((uint8_t)*s < ' ' || *s == 127 || *s == '/')
      return 0;
  return 1;
}

static void answer_callers(void) { // those whose picture is there, and those that waited too long
  double t = seconds();
  for (int i = 0; i < callers_wait; i++) {
    Caller c = caller[i];
    const char *error = film_error();
    int is_there = now && now->listed &&
                   (is_shown(now, current(now, t)) ||
                    (runs(now) && pictures > c.pictures && t > c.since + .5));
    if (!error && !is_there && t < c.until)
      continue;
    caller[i--] = caller[--callers_wait];
    if (!c.name)
      answer(c.to, 0, 0);
    else if (error || !is_there)
      answer(c.to, error ? error : "the picture is not drawn yet", 0);
    else
      save_view(c.to, c.name);
    free(c.name);
  }
}
static void wait_for_picture(int to, const char *name, double most) {
  double t = seconds();
  if (callers_wait == MOST_CALLERS) {
    answer(to, "too many ask at once", 0);
    return;
  }
  caller[callers_wait++] = (Caller){to, name ? strdup(name) : 0, t, t + most, pictures};
}

// The user works in the window: then nobody else may take the moment away.
static const char *hand_on_it(void) {
  if (turned.on)
    return "a number is in the hand there";
  if (hand.turn)
    return "the camera is in the hand there";
  return dragging || (touched && seconds() < touched + 2) ? "somebody uses the window just now" : 0;
}

static void take_order(int to, char *s) { // s: one line, without its end
  char *rest = strchr(s, '\t'), *end = "";
  if (rest)
    *rest++ = 0;
  int moves = !strcmp(s, "go") || !strcmp(s, "stop") || !strcmp(s, "play");
  int saves_it = !strcmp(s, "picture");
  note("asked by onda live");
  if (!strcmp(s, "changes")) {
    answer_changes(to);
    return;
  }
  const char *no = !strcmp(s, "state") ? 0
                   : !moves && !saves_it ? "the window does not know that order"
                   : !now || !now->listed ? "the film is being built, and nothing is shown yet"
                   : moves ? hand_on_it() : 0;
  if (no) {
    answer(to, no, 0);
    return;
  }
  if (!strcmp(s, "state")) { // a film that is being built has no picture to wait for
    wait_for_picture(to, 0, now && now->listed ? 2 : 0);
    return;
  }
  if (saves_it) {
    if (rest && !is_file_name(rest))
      answer(to, "that is no name for a picture in out/", 0);
    else
      wait_for_picture(to, rest ? rest : "", 15);
    return;
  }
  if (*s == 'g') {
    long long at = rest ? strtoll(rest, &end, 10) : -1;
    if (at < 0 || *end || at > 4000000000000ll) {
      answer(to, "that is no time", 0);
      return;
    }
    long long frame = at * fps / 1000000, h = hundredths(frames_of(now));
    if (frame >= frames_of(now)) {
      char *why = text("the film ends at %lld:%02lld.%02lld", h / 6000, h / 100 % 60, h % 100);
      answer(to, why, 0);
      free(why);
      return;
    }
    go_to((int)frame);
    h = hundredths((int)frame);
    say(text("onda live went to %lld:%02lld.%02lld", h / 6000, h / 100 % 60, h % 100), 2);
  } else {
    stop_or_play(*s == 'p');
    say(strdup(*s == 'p' ? "onda live lets it run" : "onda live stopped it"), 2);
  }
  wait_for_picture(to, 0, 10);
}

// Beside the main thread: who connects and then says nothing has two seconds.
static void hear(int from) {
  uid_t user;
  gid_t group;
  int to = accept(from, 0, 0), on = 1;
  if (to < 0)
    return;
  fcntl(to, F_SETFD, FD_CLOEXEC);
  fcntl(to, F_SETFL, 0); // as the socket that it came from, it would not wait
  setsockopt(to, SOL_SOCKET, SO_NOSIGPIPE, &on, sizeof on);
  setsockopt(to, SOL_SOCKET, SO_SNDTIMEO, &(struct timeval){2, 0}, sizeof(struct timeval));
  char s[LONGEST_ORDER + 1], *end = 0;
  size_t n = 0;
  double until = seconds() + 2;
  int good = !getpeereid(to, &user, &group) && user == geteuid();
  while (good && !end && n < LONGEST_ORDER && seconds() < until) {
    setsockopt(to, SOL_SOCKET, SO_RCVTIMEO, &(struct timeval){0, 200000}, sizeof(struct timeval));
    ssize_t more = read(to, s + n, LONGEST_ORDER - n);
    if (!more || (more < 0 && errno != EAGAIN && errno != EINTR))
      break;
    if (more > 0) {
      end = memchr(s + n, '\n', more);
      n += more;
    }
  }
  if (!end) {
    close(to);
    return;
  }
  *end = 0;
  char *line = strdup(s);
  dispatch_async(dispatch_get_main_queue(), ^{
    @autoreleasepool {
      if (line)
        take_order(to, line);
      free(line);
      tick();
    }
  });
}

static int open_door(void) { // 0: another window has it, 1: it is open, -1: it cannot be
  static dispatch_source_t kept;
  static int lock = -1;
  struct sockaddr_un name = {.sun_family = AF_UNIX, .sun_path = DOOR};
  mkdir(".onda", 0777);
  if (lock < 0)
    lock = open(".onda/live.lock", O_RDWR | O_CREAT | O_CLOEXEC, 0600);
  if (lock < 0)
    return -1;
  if (flock(lock, LOCK_EX | LOCK_NB))
    return errno == EWOULDBLOCK ? 0 : -1;
  unlink(DOOR); // whose window is gone
  int s = socket(AF_UNIX, SOCK_STREAM, 0);
  // Nobody can connect before listen(), and then the socket is the user's alone.
  if (s < 0 || bind(s, (struct sockaddr *)&name, sizeof name) || chmod(DOOR, 0600) ||
      listen(s, 16)) {
    int e = errno;
    if (s >= 0)
      close(s);
    errno = e;
    return -1;
  }
  fcntl(s, F_SETFD, FD_CLOEXEC);
  fcntl(s, F_SETFL, O_NONBLOCK);
  listens = 1;
  kept = dispatch_source_create(DISPATCH_SOURCE_TYPE_READ, s, 0,
                                dispatch_queue_create("callers", DISPATCH_QUEUE_SERIAL));
  dispatch_source_set_event_handler(kept, ^{ hear(s); });
  dispatch_resume(kept);
  return 1;
}

static dispatch_source_t every(double s, void (^what)(void));
static void let_others_ask(void) {
  static dispatch_source_t again;
  answers = dispatch_queue_create("answers", DISPATCH_QUEUE_CONCURRENT);
  int how = open_door();
  if (how < 0)
    print(text("onda: `onda live` cannot ask this window: %s\n", strerror(errno)));
  if (how)
    return;
  print(text("onda: another window shows this film. `onda live` asks that one\n"));
  again = every(2, ^{ // until that one is closed
    if (open_door())
      dispatch_source_cancel(again);
  });
}

// ---- the end --------------------------------------------------------------------
static _Noreturn void quit(int status) {
  [window orderOut:nil];
  if (!write_number(1)) // nobody sees the bar any more
    print(text("onda: %s\n", remark));
  if (listens)
    unlink(DOOR);
  if (job)
    kill(-job->pid, SIGTERM); // it ends cc and tidies up
  if (numbers)
    kill(-numbers->pid, SIGTERM);
  for (int i = 0; i < processes; i++)
    if (!process[i].most)
      kill(process[i].pid, SIGKILL);
  double from = seconds();
  while (processes) {
    int how;
    Process *p = &process[processes - 1];
    double late = seconds() - from - p->most;
    if (late > 0)
      kill(-p->pid, SIGKILL);
    if (waitpid(p->pid, &how, WNOHANG) || late > 2) // the disk or the chip may keep it from dying
      processes--;
    else
      usleep(2000);
  }
  dispatch_semaphore_t said = dispatch_semaphore_create(0);
  dispatch_async(terminal, ^{ dispatch_semaphore_signal(said); });
  dispatch_semaphore_wait(said, dispatch_time(DISPATCH_TIME_NOW, NSEC_PER_SEC));
  exit(status);
}

static void on_signal(int sig, void (^what)(void)) {
  static dispatch_source_t kept[8];
  static int n;
  if (sig != SIGCHLD)
    signal(sig, SIG_IGN);
  dispatch_source_t s =
      dispatch_source_create(DISPATCH_SOURCE_TYPE_SIGNAL, sig, 0, dispatch_get_main_queue());
  dispatch_source_set_event_handler(s, ^{ @autoreleasepool { what(); } });
  dispatch_resume(s);
  kept[n++] = s;
}

// ---- the window -----------------------------------------------------------------
static void keep_proportions(void) {
  window.contentAspectRatio = NSMakeSize(picture_w, picture_h);
}

@interface View : NSView <NSWindowDelegate, NSApplicationDelegate>
@end
@implementation View
- (CALayer *)makeBackingLayer {
  layer = [CAMetalLayer layer];
  layer.device = device;
  layer.pixelFormat = MTLPixelFormatBGRA8Unorm;
  CGColorSpaceRef rgb = CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
  layer.colorspace = rgb;
  CGColorSpaceRelease(rgb);
  return layer;
}
- (BOOL)acceptsFirstResponder {
  return YES;
}
- (BOOL)acceptsFirstMouse:(NSEvent *)e {
  (void)e;
  return YES;
}
- (void)measure {
  NSSize s = [self convertSizeToBacking:self.bounds.size];
  if (!self.window || !layer)
    return;
  set_view(s.width, s.height, self.window.backingScaleFactor);
  renew_bar();
  draw(0);
}
- (void)setFrameSize:(NSSize)s {
  [super setFrameSize:s];
  [self measure];
}
- (void)viewDidChangeBackingProperties {
  [super viewDidChangeBackingProperties];
  [self measure];
}
// The screen has other proportions. Setting the increments is how AppKit takes the ratio off.
- (void)windowWillEnterFullScreen:(NSNotification *)n {
  (void)n;
  window.contentResizeIncrements = NSMakeSize(1, 1);
}
- (void)windowDidExitFullScreen:(NSNotification *)n {
  (void)n;
  keep_proportions();
}
- (void)windowDidFailToEnterFullScreen:(NSWindow *)w {
  (void)w;
  keep_proportions();
}
- (void)windowDidChangeOcclusionState:(NSNotification *)n {
  (void)n;
  if (is_seen()) {
    draw(0);
    tick();
  }
}
- (void)updateTrackingAreas {
  [super updateTrackingAreas];
  for (NSTrackingArea *a in self.trackingAreas)
    [self removeTrackingArea:a];
  [self addTrackingArea:[[NSTrackingArea alloc]
                            initWithRect:NSZeroRect
                                 options:NSTrackingMouseMoved | NSTrackingActiveInKeyWindow |
                                         NSTrackingInVisibleRect
                                   owner:self
                                userInfo:nil]];
}
- (void)keyDown:(NSEvent *)e {
  if (e.modifierFlags & (NSEventModifierFlagCommand | NSEventModifierFlagControl)) {
    [super keyDown:e];
    return;
  }
  NSString *s = e.charactersIgnoringModifiers;
  int c = s.length ? [s characterAtIndex:0] : 0;
  c = c == NSLeftArrowFunctionKey    ? KEY_LEFT
      : c == NSRightArrowFunctionKey ? KEY_RIGHT
      : c == NSUpArrowFunctionKey    ? KEY_UP
      : c == NSDownArrowFunctionKey  ? KEY_DOWN
      : c == 27                      ? KEY_ESCAPE
      : c == '\t' || c == NSBackTabCharacter ? KEY_TAB
      : c < ' '                      ? 0
                                     : c;
  if (c)
    press(c, (e.modifierFlags & NSEventModifierFlagShift) != 0,
          (e.modifierFlags & NSEventModifierFlagOption) != 0);
  if ((c == ' ' || c >= '1') && (window.styleMask & NSWindowStyleMaskFullScreen))
    [NSCursor setHiddenUntilMouseMoves:YES];
  tick();
}
- (NSPoint)place:(NSEvent *)e {
  return [self convertPoint:e.locationInWindow fromView:nil];
}
- (void)mouseMoved:(NSEvent *)e {
  (void)e;
  mouse_moved();
  tick();
}
- (void)mouseDown:(NSEvent *)e {
  mouse_down([self place:e].x, [self place:e].y);
  tick();
}
- (void)mouseDragged:(NSEvent *)e {
  mouse_dragged([self place:e].x, [self place:e].y, (e.modifierFlags & NSEventModifierFlagShift) != 0);
  tick();
}
- (void)scrollWheel:(NSEvent *)e { // away from oneself, or two fingers upwards: nearer
  double n = e.scrollingDeltaY * (e.hasPreciseScrollingDeltas ? .025 : 1);
  wheel_turned(e.directionInvertedFromDevice ? -n : n);
  tick();
}
- (void)mouseUp:(NSEvent *)e {
  (void)e;
  mouse_up();
  tick();
}
- (BOOL)windowShouldClose:(NSWindow *)w {
  (void)w;
  quit(0);
}
- (NSApplicationTerminateReply)applicationShouldTerminate:(NSApplication *)a {
  (void)a;
  quit(0);
}
@end

static void add_menu(void) {
  NSMenu *all = [NSMenu new], *app = [NSMenu new];
  NSMenuItem *item = [all addItemWithTitle:@"" action:nil keyEquivalent:@""];
  [app addItemWithTitle:@"Close" action:@selector(performClose:) keyEquivalent:@"w"];
  [app addItemWithTitle:@"Quit" action:@selector(terminate:) keyEquivalent:@"q"];
  item.submenu = app;
  NSApp.mainMenu = all;
}

static void open_window(void) {
  static View *view;
  int behind_others = getenv("ONDA_PLAY_BEHIND") != 0;
  [NSApplication sharedApplication];
  [NSApp setActivationPolicy:behind_others ? NSApplicationActivationPolicyAccessory
                                           : NSApplicationActivationPolicyRegular];
  add_menu();
  NSRect room = NSScreen.mainScreen.visibleFrame;
  double k = fmin(1, fmin(room.size.width / picture_w, (room.size.height - 28) / picture_h));
  NSRect r = NSMakeRect(0, 0, floor(picture_w * k), floor(picture_h * k));
  window = [[NSWindow alloc]
      initWithContentRect:r
                styleMask:NSWindowStyleMaskTitled | NSWindowStyleMaskClosable |
                          NSWindowStyleMaskMiniaturizable | NSWindowStyleMaskResizable
                  backing:NSBackingStoreBuffered
                    defer:NO];
  window.releasedWhenClosed = NO;
  keep_proportions();
  window.contentMinSize = NSMakeSize(240, 240. * picture_h / picture_w);
  window.collectionBehavior = NSWindowCollectionBehaviorFullScreenPrimary;
  window.backgroundColor = NSColor.blackColor;
  view = [[View alloc] initWithFrame:r];
  view.wantsLayer = YES;
  view.layerContentsRedrawPolicy = NSViewLayerContentsRedrawNever;
  window.delegate = view;
  NSApp.delegate = view;
  window.contentView = view;
  [window makeFirstResponder:view];
  [window center];
  [view measure];
  renew_title();
  if (behind_others)
    [window orderFrontRegardless];
  else {
    [window makeKeyAndOrderFront:nil];
    [NSApp activateIgnoringOtherApps:YES];
  }
}

// ---- script: keys from a file, and no window --------------------------------------
//
//   at S, wait S             go on S seconds after the start; after S seconds
//   until WHAT               picture: that of the moment is shown; built: the last save is shown or
//                            has failed; saved: no still is being saved; error; frame N; building:
//                            the bar says that a save takes long; drawn: the view is up to date;
//                            table: the program with the numbers is ready; numbers: it shows those
//                            of the last save; written: the file has the number of the
//                            hand; file NAME: it is there
//   key K [N]                N times: left right up down space escape tab, a letter or digit;
//                            shift+K, option+K
//   move, press X Y, drag X Y, shift+drag X Y, release      the mouse; X Y are shares of the view,
//                            Y from below
//   wheel N                  so many steps, away from oneself; below 0 towards oneself
//   size W H                 of the view
//   cover, uncover           nobody sees the window, as if it were minimised; somebody does again
//   refuse N                 the chip fails to draw the window N times
//   absent N                 N times the window has nothing to draw on
//   view FILE, raw FILE      what the window would show, as PNG; the picture in it, as rgb24
//   state                    prints title, frame, shown frame, play or stop, message
//   do COMMAND               a line for the shell
//   note TEXT                a line for ONDA_PLAY_LOG
//   quit
static double script_from, script_wait;
static char *script_until;

static void write_view(const char *path) {
  if (window)
    die("view works without a window only");
  NSUInteger w = paper.width, h = paper.height;
  uint8_t *pixels = need(w * h * 4);
  [paper getBytes:pixels bytesPerRow:w * 4 fromRegion:MTLRegionMake2D(0, 0, w, h) mipmapLevel:0];
  for (NSUInteger i = 0; i < w * h * 4; i += 4) {
    uint8_t blue = pixels[i];
    pixels[i] = pixels[i + 2];
    pixels[i + 2] = blue;
  }
  NSBitmapImageRep *r = [[NSBitmapImageRep alloc] initWithBitmapDataPlanes:&pixels
                                                                pixelsWide:w
                                                                pixelsHigh:h
                                                             bitsPerSample:8
                                                           samplesPerPixel:4
                                                                  hasAlpha:YES
                                                                  isPlanar:NO
                                                            colorSpaceName:NSDeviceRGBColorSpace
                                                               bytesPerRow:w * 4
                                                              bitsPerPixel:32];
  NSData *png = [r representationUsingType:NSBitmapImageFileTypePNG properties:@{}];
  if (![png writeToFile:@(path) atomically:NO])
    die("cannot write the view");
  free(pixels);
}

static void write_raw(const char *path) {
  size_t n = (size_t)W * H;
  uint8_t *pixels = need(n * 4);
  [picture getBytes:pixels bytesPerRow:W * 4 fromRegion:MTLRegionMake2D(0, 0, W, H) mipmapLevel:0];
  for (size_t i = 0; i < n; i++)
    memmove(pixels + 3 * i, pixels + 4 * i, 3);
  FILE *f = fopen(path, "w");
  if (!f || fwrite(pixels, 3, n, f) != n || fclose(f))
    die("cannot write the picture");
  free(pixels);
}

static int is_so(const char *what) {
  double t = seconds();
  int bad, n;
  if (!strcmp(what, "picture"))
    return now && now->listed && !now->waiting && is_shown(now, current(now, t));
  if (!strcmp(what, "built"))
    return !job && !coming && look_at_files().hash == built_files &&
           (build_error || film_error() || (now && shown.build == now));
  if (!strcmp(what, "numbers"))
    return now && now == table && !numbers && !values_saved && is_shown(now, current(now, t)) &&
           last_files == look_at_files().hash;
  if (!strcmp(what, "written"))
    return !turned.unsaved && !own_save && last_files == look_at_files().hash;
  if (!strcmp(what, "table"))
    return table && fits && !numbers && table->program[0].open && !table->program[0].n_asked;
  if (!strcmp(what, "building"))
    return at_work() != 0;
  if (!strcmp(what, "drawn"))
    return !stale;
  if (!strcmp(what, "error"))
    return message(&bad) && bad;
  if (!strcmp(what, "saved"))
    return !saving() && !still.wanted;
  if (sscanf(what, "frame %d", &n) == 1)
    return pictures && shown.d.frame >= n;
  if (!strncmp(what, "file ", 5))
    return !access(what + 5, F_OK);
  die("the script waits for something unknown");
}

static void type_key(int key, int shift, int fine) { // as the keyboard would
  static const unichar special[] = {[KEY_LEFT] = NSLeftArrowFunctionKey,
                                    [KEY_RIGHT] = NSRightArrowFunctionKey,
                                    [KEY_UP] = NSUpArrowFunctionKey,
                                    [KEY_DOWN] = NSDownArrowFunctionKey,
                                    [KEY_ESCAPE] = 27,
                                    [KEY_TAB] = 9};
  unichar c = key <= KEY_TAB ? special[key] : key;
  NSString *s = [NSString stringWithCharacters:&c length:1];
  [window.firstResponder keyDown:[NSEvent keyEventWithType:NSEventTypeKeyDown
                                                  location:NSZeroPoint
                                             modifierFlags:shift  ? NSEventModifierFlagShift
                                                           : fine ? NSEventModifierFlagOption
                                                                  : 0
                                                 timestamp:0
                                              windowNumber:window.windowNumber
                                                   context:nil
                                                characters:s
                               charactersIgnoringModifiers:s
                                                 isARepeat:NO
                                                   keyCode:0]];
}

static void script_key(const char *name, int n) {
  static const char *const names[] = {"left", "right", "up", "down", "escape", "tab"};
  int shift = !strncmp(name, "shift+", 6), fine = !strncmp(name, "option+", 7);
  name += shift ? 6 : fine ? 7 : 0;
  int key = *name;
  for (int i = 0; i < 6; i++)
    if (!strcmp(name, names[i]))
      key = KEY_LEFT + i;
  if (!strcmp(name, "space"))
    key = ' ';
  for (; n > 0; n--)
    if (window)
      type_key(key, shift, fine);
    else
      press(key, shift, fine);
}

static void print_state(void) {
  int bad;
  const char *m = message(&bad);
  char *s = title_now();
  int listed = now && now->listed;
  printf("%s | at %d shown %d pass %d %s | %s\n", s,
         listed ? current(now, seconds()).frame : -1, pictures ? shown.d.frame : -1, shown.pass,
         playing ? "plays" : "stops", m ? m : "");
  fflush(stdout);
  free(s);
}

static void script_line(char *s) {
  char a[1024] = "", b[1024] = "";
  double x = 0, y = 0;
  int n = 0;
  s[strcspn(s, "\n")] = 0;
  if (sscanf(s, "%1023s %n%1023s", a, &n, b) < 1 || *a == '#')
    return;
  sscanf(s + n, "%lf %lf", &x, &y);
  double w = view_size.width / scale, h = view_size.height / scale;
  if (!strcmp(a, "at"))
    script_wait = script_from + x;
  else if (!strcmp(a, "wait"))
    script_wait = seconds() + x;
  else if (!strcmp(a, "until"))
    set_text(&script_until, strdup(s + n));
  else if (!strcmp(a, "key"))
    script_key(b, sscanf(s + n, "%*s %d", &n) == 1 ? n : 1);
  else if (!strcmp(a, "move"))
    mouse_moved();
  else if (!strcmp(a, "press"))
    mouse_down(x * w, y * h);
  else if (!strcmp(a, "drag"))
    mouse_dragged(x * w, y * h, 0);
  else if (!strcmp(a, "shift+drag"))
    mouse_dragged(x * w, y * h, 1);
  else if (!strcmp(a, "wheel"))
    wheel_turned(x);
  else if (!strcmp(a, "release"))
    mouse_up();
  else if (!strcmp(a, "size") && window)
    [window setContentSize:NSMakeSize(x, y)];
  else if (!strcmp(a, "size"))
    set_view(x, y, 1), renew_bar(), draw(0);
  else if (!strcmp(a, "cover") || !strcmp(a, "uncover"))
    covered = *a == 'c', stale |= !covered; // nothing was drawn while it was covered
  else if (!strcmp(a, "refuse"))
    refusals = x;
  else if (!strcmp(a, "absent"))
    absences = x;
  else if (!strcmp(a, "view"))
    write_view(b);
  else if (!strcmp(a, "raw"))
    write_raw(b);
  else if (!strcmp(a, "state"))
    print_state();
  else if (!strcmp(a, "note"))
    note("%s", s + n);
  else if (!strcmp(a, "do")) {
    if (system(s + n))
      die("a command of the script failed");
  } else if (!strcmp(a, "quit"))
    quit(0);
  else
    die("the script has an unknown line");
}

static void run_script(void) {
  char s[1100];
  if (!script || !ticked)
    return;
  if (script_wait > seconds() || (script_until && !is_so(script_until)))
    return;
  set_text(&script_until, 0);
  if (!fgets(s, sizeof s, script))
    quit(0);
  ticked = 0;
  script_line(s);
  dispatch_async(dispatch_get_main_queue(), ^{ @autoreleasepool { tick(); } });
}

// ---- the program ----------------------------------------------------------------
static dispatch_source_t every(double s, void (^what)(void)) {
  dispatch_source_t t = dispatch_source_create(DISPATCH_SOURCE_TYPE_TIMER, 0, DISPATCH_TIMER_STRICT,
                                               dispatch_get_main_queue());
  dispatch_source_set_timer(t, DISPATCH_TIME_NOW, s * 1e9, 0);
  dispatch_source_set_event_handler(t, ^{ @autoreleasepool { what(); } });
  dispatch_resume(t);
  return t;
}

int main(int argc, char **argv) {
  static id kept[3]; // or they would end
  const char *file = getenv("ONDA_PLAY_SCRIPT"), *log = getenv("ONDA_PLAY_LOG");
  int n[8];
  if (argc != 11) {
    fprintf(stderr, "onda-window: this is the window of `onda play`. Start that\n");
    return 2;
  }
  onda = argv[1];
  film_title = argv[2];
  for (int i = 0; i < 7; i++)
    n[i] = atoi(argv[3 + i]);
  picture_w = n[0], picture_h = n[1], W = n[2], H = n[3], fps = n[4], quality = n[5], pass = n[6];
  first_frame = (int)fmin(1e9, (double)(strtoll(argv[10], 0, 10) * fps / 1000000));
  @autoreleasepool {
    terminal = dispatch_queue_create("terminal", DISPATCH_QUEUE_SERIAL);
    signal(SIGPIPE, SIG_IGN);
    if ((file && !(script = fopen(file, "r"))) || (log && !(notes = fopen(log, "w"))))
      die("cannot open the script or its log");
    FILE *own[] = {script, notes};
    for (int i = 0; i < 2; i++)
      if (own[i])
        fcntl(fileno(own[i]), F_SETFD, FD_CLOEXEC);
    place_size = ((size_t)W * H * 3 + 16383) / 16384 * 16384; // as in engine/live.c
    places = W * H > 8000000 ? 4 : MOST_PLACES;
    open_chip();
    on_signal(SIGCHLD, ^{
      collect_ended();
      tick();
    });
    on_signal(SIGINT, ^{ quit(130); });
    on_signal(SIGTERM, ^{ quit(143); });
    on_signal(SIGHUP, ^{ quit(129); });
    timer = every(3600, ^{ tick(); });
    // Without this macOS lets the clocks of a window behind others run late.
    kept[0] = [NSProcessInfo.processInfo
        beginActivityWithOptions:NSActivityUserInitiatedAllowingIdleSystemSleep |
                                 NSActivityLatencyCritical
                          reason:@"shows a film"];
    built_files = last_files = look_at_files().hash;
    build(time_of_day());
    opened_at = time_of_day();
    files_saved(0);
    let_others_ask();
    kept[1] = watch_files();
    look_for_copies();
    if (script) {
      script_from = seconds();
      kept[2] = every(.005, ^{ run_script(); });
    }
    if (script && !getenv("ONDA_PLAY_BEHIND")) {
      set_view(picture_w, picture_h, 1);
      CFRunLoopRun();
    } else {
      open_window();
      [NSApp run];
    }
  }
  return 0;
}
