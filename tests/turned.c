// turned.c PROGRAM [-chip] W H: asks a running film for pictures as the window of onda play does. What stands
// on standard input goes to the film, line by line; for each line "FRAME PASS 0" its picture goes to standard
// output as rgb24. After "what FRAME PASS X,Y..." the lines of the answer go to standard error. For
// tests/engine.sh.
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <unistd.h>

static void stop(const char *why) {
  fprintf(stderr, "turned: %s\n", why);
  exit(2);
}

static void hear(FILE *from, const char *wanted) { // reads until that line
  char line[4096];
  size_t n = strlen(wanted);
  while (fgets(line, sizeof line, from))
    if (!strncmp(line, wanted, n) && line[n] == '\n')
      return;
  stop("the film ended");
}

static void answer_to(FILE *from, const char *values) { // with nothing between its lines
  char line[4096], end[300];
  snprintf(end, sizeof end, "answered %s", values);
  while (fgets(line, sizeof line, from)) {
    if (!strcmp(line, end))
      return;
    if (strncmp(line, "what\t", 5))
      stop("something else than an answer");
    fputs(line + 5, stderr);
  }
  stop("the film ended");
}

int main(int argc, char **argv) {
  int chip = argc == 5 && !strcmp(argv[2], "-chip"), to[2], back[2];
  if (argc != 4 + chip)
    stop("usage: turned PROGRAM [-chip] W H");
  char *w = argv[2 + chip], *h = argv[3 + chip], number[16], line[256];
  size_t size = (size_t)atoi(w) * atoi(h) * 3, room = (size + 65535) / 65536 * 65536;
  FILE *shared = tmpfile();
  if (!shared || ftruncate(fileno(shared), room) || pipe(to) || pipe(back))
    stop("no memory or no pipe");
  void *picture = mmap(0, room, PROT_READ, MAP_SHARED, fileno(shared), 0);
  if (picture == MAP_FAILED)
    stop("no memory");
  snprintf(number, sizeof number, "%d", fileno(shared));
  pid_t film = fork();
  if (film < 0)
    stop("no process");
  if (!film) {
    dup2(to[0], 0);
    dup2(back[1], 1);
    close(to[0]), close(to[1]), close(back[0]), close(back[1]);
    char *with[] = {argv[1], "-chip", "-live", number, "1", w, h, 0},
         *without[] = {argv[1], "-live", number, "1", w, h, 0};
    execv(argv[1], chip ? with : without);
    _exit(127);
  }
  close(to[0]), close(back[1]);
  FILE *orders = fdopen(to[1], "w"), *answers = fdopen(back[0], "r");
  hear(answers, "open");
  while (fgets(line, sizeof line, stdin)) {
    fputs(line, orders);
    if (!strncmp(line, "what ", 5)) {
      fflush(orders);
      answer_to(answers, line + 5);
      continue;
    }
    if (line[0] < '0' || line[0] > '9')
      continue;
    fflush(orders);
    line[strcspn(line, "\n")] = 0;
    hear(answers, line);
    if (fwrite(picture, 1, size, stdout) != size)
      stop("cannot write the picture");
  }
  fclose(orders);
  int status;
  return waitpid(film, &status, 0) != film || status ? 2 : 0;
}
