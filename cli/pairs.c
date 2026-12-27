// pairs.c: a film program and the ffmpeg that it writes to; several such pairs at a time.
#include "cli.h"
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

typedef struct {
  pid_t film, ffmpeg;       // 0: it has ended
  int film_end, ffmpeg_end; // wait statuses
} Pair;
static Pair *pairs;
static int n_pairs;

int start_two(char *const film[], char *const ffmpeg[], const char *path) {
  int fd[2], log = open(path, O_WRONLY | O_CREAT | O_TRUNC | O_APPEND | O_CLOEXEC, 0666);
  if (log < 0)
    fail(FAILED, "cannot write %s: %s", shown(path), strerror(errno));
  pairs = realloc(pairs, sizeof *pairs * (n_pairs + 1));
  if (!pairs)
    fail(FAILED, "out of memory");
  open_pipe(fd);
  // macOS holds on to freed memory, and ffmpeg frees whole raw frames: at 4K a third of its memory
  // was such frames. This switch is Apple's own and undocumented; elsewhere it does nothing.
  setenv("MallocSpaceEfficient", "1", 0);
  Pair *p = &pairs[n_pairs];
  *p = (Pair){.ffmpeg = start(ffmpeg, fd[0], log, log)};
  p->film = start(film, -1, fd[1], log);
  close(fd[0]);
  close(fd[1]);
  close(log);
  return n_pairs++;
}

static int pair_ended(Pair *p, pid_t pid, int status) { // 1 once both have ended
  if (pid == p->film) {
    p->film = 0;
    p->film_end = status;
  } else if (pid == p->ffmpeg) {
    p->ffmpeg = 0;
    p->ffmpeg_end = status;
    if (status && p->film) // it draws for nobody, and may not notice for a long time
      kill(p->film, SIGKILL);
  }
  return !p->film && !p->ffmpeg;
}

int next_two(void) {
  for (;;) {
    int status;
    pid_t ended = wait_child_a_second(&status);
    if (ended < 0)
      return -2;
    if (!ended) {
      alarm(SILENCE);
      return -1;
    }
    for (int i = 0; i < n_pairs; i++)
      if ((ended == pairs[i].film || ended == pairs[i].ffmpeg) && pair_ended(&pairs[i], ended, status))
        return i;
  }
}

// The number of a program that has ended stays its own until wait_child_a_second() has told of it.
long long memory_of_two(int i) {
  const Pair *p = &pairs[i];
  return (p->film ? memory_of(p->film) : 0) + (p->ffmpeg ? memory_of(p->ffmpeg) : 0);
}
void end_two(int i) {
  if (pairs[i].film)
    kill(pairs[i].film, SIGKILL);
  if (pairs[i].ffmpeg)
    kill(pairs[i].ffmpeg, SIGKILL);
}

int is_passing(int status) { return WIFEXITED(status) && WEXITSTATUS(status) == PASSING; }
int two_may_again(int i) { return is_passing(pairs[i].film_end); }

char *how_two_ended(int i) { // 0 if both did well
  const Pair *p = &pairs[i];
  char *ffmpeg = p->ffmpeg_end ? how_ffmpeg_ended(p->ffmpeg_end) : 0;
  if (ffmpeg && strcmp(ffmpeg, how_it_ended(p->ffmpeg_end))) // then the film ended for no other reason
    return text("ffmpeg %s", ffmpeg);
  if (p->ffmpeg_end && p->film_end)
    return text("ffmpeg %s; the film %s", how_it_ended(p->ffmpeg_end), how_it_ended(p->film_end));
  if (p->ffmpeg_end)
    return text("ffmpeg %s", how_it_ended(p->ffmpeg_end));
  return p->film_end ? text("the film %s", how_it_ended(p->film_end)) : 0;
}
