// proc.c: starting programs, waiting for them, and ending them when the user stops the command.
#include "cli.h"
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <spawn.h>
#include <stdlib.h>
#include <string.h>
#include <sys/select.h>
#include <sys/wait.h>
#include <unistd.h>

extern char **environ;

static pid_t *child;
static int children, room;
// The watched signals are blocked but for the moments in which let_in() or sigsuspend lets them in.
// So none can come between a look round and the wait. Not sigwait: on macOS it now and then
// returns signal 0, and the signal that woke it is lost.
static sigset_t watched, open_mask; // open_mask: what stays blocked in those moments
static const int stops[] = {SIGINT, SIGTERM, SIGHUP};
static volatile sig_atomic_t stop_signal, time_over;

static void note(int sig) { // SIGCHLD only has to end the wait
  if (sig == SIGALRM)
    time_over = 1;
  else if (sig != SIGCHLD)
    stop_signal = sig;
}

void signals_init(void) {
  // Without this a pipe could become a program's standard input by accident.
  int fd;
  while ((fd = open("/dev/null", O_RDWR)) >= 0 && fd <= 2)
    ;
  if (fd > 2)
    close(fd);
  sigemptyset(&watched);
  sigaddset(&watched, SIGCHLD);
  sigaddset(&watched, SIGALRM);
  for (int i = 0; i < 3; i++) {
    struct sigaction now;
    sigaction(stops[i], 0, &now);
    if (now.sa_handler != SIG_IGN) // nohup asks for that
      sigaddset(&watched, stops[i]);
  }
  sigprocmask(SIG_BLOCK, &watched, &open_mask);
  struct sigaction a = {.sa_handler = note};
  sigfillset(&a.sa_mask);
  sigaction(SIGCHLD, &a, 0);
  sigaction(SIGALRM, &a, 0);
  sigdelset(&open_mask, SIGCHLD); // whoever started onda may have blocked them
  sigdelset(&open_mask, SIGALRM);
  for (int i = 0; i < 3; i++)
    if (sigismember(&watched, stops[i])) {
      sigaction(stops[i], &a, 0);
      sigdelset(&open_mask, stops[i]);
    }
  signal(SIGPIPE, SIG_IGN); // `onda render | head` must not leave programs behind
}

static void let_in(void) { // what is pending gets to note()
  sigset_t blocked;
  sigprocmask(SIG_SETMASK, &open_mask, &blocked);
  sigprocmask(SIG_SETMASK, &blocked, 0);
}

static const char *advice(const char *program) {
#ifndef __APPLE__
  if (!strcmp(program, "ffmpeg") || !strcmp(program, "cc"))
    return ". Install it with your package manager";
#endif
  if (!strcmp(program, "ffmpeg"))
    return ". Install it with: brew install ffmpeg";
  if (!strcmp(program, "cc"))
    return ". Install Apple's command line tools with: xcode-select --install";
  return "";
}

pid_t start(char *const argv[], int in, int out, int err) {
  posix_spawn_file_actions_t f;
  posix_spawnattr_t a;
  sigset_t none, usual;
  pid_t pid;
  sigemptyset(&none);
  sigemptyset(&usual);
  sigaddset(&usual, SIGPIPE);
  posix_spawnattr_init(&a);
  posix_spawnattr_setsigmask(&a, &none);
  posix_spawnattr_setsigdefault(&a, &usual);
  posix_spawnattr_setflags(&a, POSIX_SPAWN_SETSIGMASK | POSIX_SPAWN_SETSIGDEF);
  posix_spawn_file_actions_init(&f);
  if (in < 0)
    posix_spawn_file_actions_addopen(&f, 0, "/dev/null", O_RDONLY, 0);
  else
    posix_spawn_file_actions_adddup2(&f, in, 0);
  posix_spawn_file_actions_adddup2(&f, out < 0 ? 2 : out, 1);
  if (err >= 0)
    posix_spawn_file_actions_adddup2(&f, err, 2);
  int e = posix_spawnp(&pid, argv[0], &f, &a, argv, environ);
  posix_spawn_file_actions_destroy(&f);
  posix_spawnattr_destroy(&a);
  if (e == ENOENT)
    fail(WRONG_USE, "%s is missing%s", argv[0], advice(argv[0]));
  if (e)
    fail(FAILED, "cannot start %s: %s", argv[0], strerror(e));
  if (children == room) {
    room += 16;
    child = realloc(child, sizeof *child * room);
    if (!child)
      fail(FAILED, "out of memory");
  }
  child[children++] = pid;
  return pid;
}

static pid_t collect(int *status) { // one that has ended, or 0
  for (int i = 0; i < children; i++) {
    pid_t p = waitpid(child[i], status, WNOHANG);
    if (p == 0 || (p < 0 && errno == EINTR))
      continue;
    if (p < 0) // cannot happen: only this file waits for children
      *status = 255 << 8;
    p = child[i];
    child[i] = child[--children];
    return p;
  }
  return 0;
}

static void signal_all(int sig) {
  for (int i = 0; i < children; i++)
    kill(child[i], sig);
}

static void end_children(void) {
  int status;
  if (!children)
    return;
  alarm(0);
  let_in(); // what came before now is no reason to hurry
  stop_signal = time_over = 0;
  signal_all(SIGTERM); // lets cc remove its temporary files
  alarm(2);
  while (children) {
    if (collect(&status))
      continue;
    if (stop_signal || time_over) // the user insists, or two seconds are over
      signal_all(SIGKILL);
    sigsuspend(&open_mask);
  }
  alarm(0);
}

static _Noreturn void stopped(int sig) {
  end_children();
  if (isatty(2))
    fputc('\n', stderr); // the terminal has just printed ^C
  complain("stopped. What is finished is kept; the same command goes on from here");
  exit(128 + sig);
}

void stop_if_wanted(void) {
  let_in();
  if (stop_signal)
    stopped(stop_signal);
}

void stop_children(void) { // a stop that comes meanwhile counts more than the failure
  stop_if_wanted();
  end_children();
  stop_if_wanted();
}

// The group's signal can reach a child before it reaches onda, which itself ends children in
// no other place than end_children(), or with SIGKILL.
void stop_if_meant(int sig) {
  for (int i = 0; i < 3; i++)
    if (sig == stops[i] && sigismember(&watched, sig))
      stopped(sig);
}

static pid_t wait_for(int *status, const struct timespec *most) { // most 0: as long as it takes
  for (;;) {
    stop_if_wanted(); // before collect(), for it may let in the SIGCHLD of a child as well
    pid_t p = collect(status);
    if (p) { // a stop goes to the whole group: then this end is not a failure to report
      stop_if_wanted();
      if (WIFSIGNALED(*status))
        stop_if_meant(WTERMSIG(*status));
      return p;
    }
    if (time_over) {
      time_over = 0;
      return 0;
    }
    if (!pselect(0, 0, 0, 0, most, &open_mask)) // a signal ends it with -1
      return -1;
  }
}

pid_t wait_child_or_alarm(int *status) { return wait_for(status, 0); }
pid_t wait_child_a_second(int *status) { return wait_for(status, &(struct timespec){.tv_sec = 1}); }

pid_t wait_child(int *status) {
  pid_t p;
  while (!(p = wait_child_or_alarm(status)))
    ;
  return p;
}

void nap(void) {
  stop_if_wanted();
  usleep(50000);
}

void open_pipe(int fd[2]) {
  if (pipe(fd))
    fail(FAILED, "cannot make a pipe: %s", strerror(errno));
  // A child that kept a copy of the other end would keep a dead partner's pipe open.
  fcntl(fd[0], F_SETFD, FD_CLOEXEC);
  fcntl(fd[1], F_SETFD, FD_CLOEXEC);
}

FILE *scratch_file(void) {
  FILE *f = tmpfile();
  if (!f)
    fail(FAILED, "cannot make a temporary file: %s", strerror(errno));
  fcntl(fileno(f), F_SETFD, FD_CLOEXEC);
  return f;
}

int run(char *const argv[], int out, int err) {
  int status;
  pid_t p = start(argv, -1, out, err);
  while (wait_child(&status) != p)
    ;
  return status;
}

char *contents(FILE *f) {
  fseek(f, 0, SEEK_END);
  long n = ftell(f);
  char *s = need((size_t)n + 1);
  rewind(f);
  s[fread(s, 1, n, f)] = 0;
  fclose(f);
  return s;
}

char *output_of(char *const argv[], int *status) {
  FILE *f = scratch_file(); // not a pipe: waiting for the end then also sees Ctrl-C
  *status = run(argv, fileno(f), -1);
  return contents(f);
}

char *how_it_ended(int status) {
  if (WIFSIGNALED(status))
    return text("was stopped by signal %d (%s)", WTERMSIG(status), strsignal(WTERMSIG(status)));
  return text("ended with status %d", WEXITSTATUS(status));
}
