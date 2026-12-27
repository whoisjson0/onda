// Runs two film programs with the same arguments and compares the raw frames
// they write. Used by compare.sh.
//
//   framecmp REF TEST SHOTS LOG W H PASS -s ID FRAME...   single moments of a shot
//   framecmp REF TEST SHOTS LOG W H PASS FIRST END        a range of film frames
//
// BY_PLACE=1: TEST knows its shots by their place in the film, from 1, not by ID.
//
// SHOTS: one line per shot, tab separated: id, first, end, fps, name.
// LOG:   where TEST's standard error goes.
// Exit status: 0 all bytes equal, 1 some frame differs, 2 a program failed or
// wrote too little or too much.
#include <fcntl.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

typedef struct {
  int id, first, end, fps;
  char name[80];
} Shot;
typedef struct {
  const char *what;
  pid_t pid;
  int fd;
  uint8_t *frame;
} Prog;

static Shot shots[256];
static int nshots;

static void die(const char *msg, const char *arg) {
  printf("ERROR %s%s\n", msg, arg);
  exit(2);
}
static int num(const char *s) {
  char *e;
  long v = strtol(s, &e, 10);
  if (e == s || *e || v < 0 || v > 1000000)
    die("not a number: ", s);
  return (int)v;
}
static void *need(size_t n) {
  void *p = malloc(n);
  if (!p)
    die("out of memory", "");
  return p;
}
static void readshots(const char *path) {
  FILE *f = fopen(path, "r");
  char line[256];
  if (!f)
    die("cannot read ", path);
  while (fgets(line, sizeof line, f)) {
    Shot *s = &shots[nshots];
    if (nshots == 256 || sscanf(line, "%d\t%d\t%d\t%d\t%79[^\n]", &s->id,
                                &s->first, &s->end, &s->fps, s->name) != 5)
      die("bad shot line: ", line);
    nshots++;
  }
  fclose(f);
}
static void start(Prog *p, char **argv, const char *log) {
  int fd[2];
  if (pipe(fd))
    die("pipe failed", "");
  fcntl(fd[0], F_SETFD, FD_CLOEXEC);
  p->pid = fork();
  if (p->pid < 0)
    die("fork failed", "");
  if (!p->pid) {
    int e = open(log, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (e < 0 || dup2(fd[1], 1) < 0 || dup2(e, 2) < 0)
      _exit(126);
    close(fd[1]);
    close(e);
    execv(argv[0], argv);
    _exit(127);
  }
  close(fd[1]);
  p->fd = fd[0];
}
static size_t fill(Prog *p, size_t n) {
  size_t got = 0;
  while (got < n) {
    ssize_t r = read(p->fd, p->frame + got, n - got);
    if (r <= 0)
      break;
    got += r;
  }
  return got;
}
static int finish(Prog *p) {
  int st, bad = 0;
  uint8_t c;
  if (read(p->fd, &c, 1) > 0) {
    printf("ERROR the %s program wrote more than was asked for\n", p->what);
    kill(p->pid, SIGKILL);
    bad = 1;
  }
  close(p->fd);
  waitpid(p->pid, &st, 0);
  if (!bad && st) {
    if (WIFSIGNALED(st))
      printf("ERROR the %s program was stopped by signal %d\n", p->what,
             WTERMSIG(st));
    else
      printf("ERROR the %s program ended with status %d\n", p->what,
             WEXITSTATUS(st));
    bad = 1;
  }
  return bad;
}

int main(int c, char **v) {
  if (c < 10)
    die("usage: framecmp REF TEST SHOTS LOG W H PASS (-s ID FRAME... | FIRST END)", "");
  readshots(v[3]);
  int W = num(v[5]), H = num(v[6]), single = !strcmp(v[8], "-s"), n;
  int *film; // film frame number of every picture that is due
  char **arg = need(sizeof(char *) * (c + 2));
  int na = 0;
  arg[na++] = 0;
  arg[na++] = v[5];
  arg[na++] = v[6];
  arg[na++] = v[7];
  int place = 0;
  if (single) {
    int id = num(v[9]), s = 0;
    while (s < nshots && shots[s].id != id)
      s++;
    if (s == nshots || c < 11)
      die("no such shot, or no frames given: ", v[9]);
    n = c - 10;
    place = getenv("BY_PLACE") ? s + 1 : 0;
    film = need(sizeof(int) * n);
    arg[na++] = "-s";
    for (int i = 0; i < n; i++) {
      int k = num(v[10 + i]), len = shots[s].end - shots[s].first;
      if (k >= len)
        die("frame past the end of the shot: ", v[10 + i]);
      film[i] = shots[s].first + k;
      // the middle of the frame, so rounding cannot land on a neighbour
      arg[na] = need(40);
      snprintf(arg[na++], 40, "%d:%.7f", id, (k + .5) / len);
    }
  } else {
    int a = num(v[8]), b = num(v[9]);
    if (b <= a || b > shots[nshots - 1].end)
      die("bad frame range", "");
    n = b - a;
    film = need(sizeof(int) * n);
    for (int i = 0; i < n; i++)
      film[i] = a + i;
    arg[na++] = v[8];
    arg[na++] = v[9];
  }
  arg[na] = 0;

  size_t bytes = (size_t)W * H * 3;
  if (!bytes)
    die("empty picture", "");
  Prog p[2] = {{"reference", 0, 0, need(bytes)}, {"tested", 0, 0, need(bytes)}};
  setvbuf(stdout, 0, _IOLBF, 0);
  for (int i = 0; i < 2; i++) {
    arg[0] = v[1 + i];
    for (int k = 5; i && place && k < na; k++) { // behind "-s": ID:SHARE
      char *share = strdup(strchr(arg[k], ':'));
      snprintf(arg[k], 40, "%d%s", place, share);
      free(share);
    }
    start(&p[i], arg, i ? v[4] : "/dev/null");
  }
  int differ = 0, dead = -1, done = 0;
  for (; done < n; done++) {
    size_t g0 = fill(&p[0], bytes), g1 = fill(&p[1], bytes);
    if (g0 != bytes || g1 != bytes) {
      printf("ERROR film frame %d: the %s program stopped writing\n",
             film[done], g0 != bytes ? "reference" : "tested");
      dead = g0 != bytes ? 0 : 1;
      break;
    }
    if (!memcmp(p[0].frame, p[1].frame, bytes))
      continue;
    size_t count = 0, first = 0;
    int most = 0;
    for (size_t i = 0; i < bytes; i += 3) {
      int d = 0;
      for (int k = 0; k < 3; k++) {
        int e = abs(p[0].frame[i + k] - p[1].frame[i + k]);
        d = e > d ? e : d;
      }
      if (d && !count++)
        first = i;
      most = d > most ? d : most;
    }
    int s = 0;
    while (film[done] >= shots[s].end)
      s++;
    uint8_t *a = p[0].frame + first, *b = p[1].frame + first;
    printf("DIFF shot %d \"%s\" (id %d) frame %d (film frame %d) pass %s "
           "%dx%d: %zu pixels differ, by up to %d; first at x=%zu y=%zu, "
           "reference %d,%d,%d got %d,%d,%d\n",
           s + 1, shots[s].name, shots[s].id, film[done] - shots[s].first,
           film[done], v[7], W, H, count, most, first / 3 % W, first / 3 / W,
           a[0], a[1], a[2], b[0], b[1], b[2]);
    differ++;
  }
  if (dead >= 0) {
    Prog *o = &p[!dead]; // may be blocked on its full pipe
    kill(o->pid, SIGKILL);
    close(o->fd);
    waitpid(o->pid, 0, 0);
    finish(&p[dead]);
    return 2;
  }
  if (finish(&p[0]) + finish(&p[1]))
    return 2;
  printf("DONE %d frames, %d differ\n", n, differ);
  return differ ? 1 : 0;
}
