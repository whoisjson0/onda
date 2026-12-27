// play.c: onda play: opens the window (cli/window.m, a program of its own), and does for it what
// this command can do: build the film, save a still.
#include "cli.h"
#include <errno.h>
#include <signal.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

void play(Request r, long long microseconds) {
#ifndef __APPLE__
  (void)r, (void)microseconds;
  fail(WRONG_USE, "onda play needs a Mac, for its window and its graphics chip");
#else
  char *own = realpath(own_path(), 0);
  char *window = own ? text("%s-window", own) : 0;
  if (!window || access(window, X_OK))
    fail(WRONG_USE, "there is no program onda-window beside this command. Run make in %s", ROOT);
  const Settings *s = &r.set;
  char *argv[] = {window, own, s->title, text("%d", s->w), text("%d", s->h),
                  text("%d", drawn(s->w, s->quality)), text("%d", drawn(s->h, s->quality)),
                  text("%d", s->fps), text("%d", s->quality), text("%d", r.pass),
                  text("%lld", microseconds), 0};
  sigset_t none;
  sigemptyset(&none);
  signal(SIGCHLD, SIG_DFL);
  sigprocmask(SIG_SETMASK, &none, 0);
  execv(window, argv);
  fail(FAILED, "cannot start %s: %s", window, strerror(errno));
#endif
}

// The window's own commands. It reads what they print, so they are not in onda help.

// Prints the program's path, and in a second line why the chip cannot draw the film. Then waits
// until the window has locked the build itself: this command's lock ends with it.
static void build_for_window(void) {
  char *no_chip = 0, *program = build_film(1, &no_chip);
  printf("%s\n%s\n", program, no_chip ? no_chip : "");
  fclose(stdout);
  char c;
  while (read(0, &c, 1) > 0)
    ;
}

// The path of the program that can show the film with other numbers, or an empty line; then
// files.txt, which says of what text the places are; then a line for each number of the film as it
// is now: that of numbers.txt (numbers.onda), and behind it the value that the program was built
// with. program: only look whether this one can show the film.
static void numbers_for_window(char *program) {
  char *files = "", *list = "", *built = "";
  if (!program)
    nice(10); // nobody waits for that build
  program = build_with_numbers(program, &files, &list, &built);
  printf("%s\n%s", program ? program : "", program ? files : "");
  while (program && *list) {
    int length = strcspn(list, "\n"), n = strcspn(built, "\n"); // both have them in the same order
    printf("%.*s\t%.*s\n", length, list, n > 0 ? n - 1 : 0, built);
    list += length + (list[length] != 0);
    built += n + (built[n] != 0);
  }
  printf("done\n");
  fclose(stdout);
  char c;
  while (read(0, &c, 1) > 0) // as above
    ;
}

static void still_for_window(int n, char **v, Request r) { // of the very program it shows
  int number[6];
  if (n != 8)
    fail(WRONG_USE, "-play-still wants 8 arguments");
  for (int i = 0; i < 6; i++)
    if ((number[i] = whole_number(v[i + 1], 1 << 30)) < 0)
      fail(WRONG_USE, "-play-still: \"%s\" is no number", v[i + 1]);
  r.program = v[0];
  r.set.engine = number[0];
  r.set.w = number[1];
  r.set.h = number[2];
  r.set.fps = number[3];
  r.set.quality = number[4];
  r.pass = number[5];
  still(r, strtoll(v[7], 0, 10));
}

void play_helper(const char *command, int n, char **v) {
  Request r = {.pass = 4};
  enter_workspace(&r.set);
  if (!strcmp(command, "-play-build"))
    build_for_window();
  else if (!strcmp(command, "-play-numbers"))
    numbers_for_window(n > 0 ? v[0] : 0);
  else
    still_for_window(n, v, r);
}
