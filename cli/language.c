// language.c: films and files of the engine written in Onda. Their compiler is a program of its own,
// bin/onda-language: so a fault in it cannot take this command along.
#include "cli.h"
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

int is_onda(const char *n) { return *n != '.' && ends_with(n, ".onda"); }
int is_onda_own(const char *n) { return is_onda(n) || (*n != '.' && ends_with(n, ".h")); }

Names onda_files(void) {
  Names onda = list_dir(".", is_onda), c = list_dir(".", is_c);
  if (onda.n && c.n)
    fail(FAILED, "%s and %s lie side by side in %s. A film is written in one language: "
                 "take one or the other away", onda.v[0], c.v[0], WORKSPACE);
  return onda;
}

char *own_folder(void) { return text("%s/language/own", ROOT); }
char *language_program(void) { return text("%s/bin/onda-language", ROOT); }

// what: film, check, explain, ask or system. how: --chip for check, --numbers for film, or 0. more:
// stand before the files; ends with 0. Its status 1 and the mistakes it tells are the film's, or
// with system the engine's; any other end is a fault of its own. 0: it knows no such name, or
// cannot read the question, and has said so.
static int start_with(char *what, char *how, char *const *more, Names files, int out) {
  char *program = language_program();
  int n = 0, is_question = !strcmp(what, "ask");
  while (more[n])
    n++;
  char **argv = need(sizeof *argv * (files.n + n + 7));
  n = 0;
  if (access(program, X_OK))
    fail(WRONG_USE, "there is no compiler for Onda at %s. Run make in %s", program, ROOT);
  argv[n++] = program;
  argv[n++] = what;
  if (how)
    argv[n++] = how;
  argv[n++] = "--rate";
  argv[n++] = text("%d", FILM_RATE);
  argv[n++] = own_folder();
  while (*more)
    argv[n++] = *more++;
  for (int i = 0; i < files.n; i++)
    argv[n++] = files.v[i];
  fflush(stdout);
  int status = run(argv, out, -1), is_film = strcmp(what, "system") != 0;
  int is_fault = crashed(status, "") != 0; // from a signal of the user this does not come back
  if (!is_fault && WEXITSTATUS(status) == WRONG_USE && (is_question || !strcmp(what, "explain")))
    return 0;
  if (is_fault || (status && WEXITSTATUS(status) != 1))
    fail(FAILED, "the compiler for Onda %s. " IS_ONDAS_FAULT,
         how_it_ended(status));
  int writes = !is_film || is_question || !strcmp(what, "film");
  if (status && writes && disk_is_full()) // it has said what it could not write
    fail(FAILED, "the disk is full");
  if (status && is_question)
    fail(FAILED, "so there is no answer");
  if (status)
    fail(FAILED, "the %s did not compile", is_film ? "film" : "engine");
  return 1;
}

void translate(Names files, const char *folder, int with_numbers) {
  start_with("film", with_numbers ? "--numbers" : 0, (char *[]){(char *)folder, 0}, files, -1);
}
void translate_system(Names files, const char *c) {
  start_with("system", 0, (char *[]){(char *)c, 0}, files, -1);
}
void translate_question(Names files, char *const *more) {
  if (!start_with("ask", 0, more, files, -1))
    exit(WRONG_USE);
}

// What the graphics chip cannot draw, the compiler writes into the C (write_engine.onda):
// "// no chip: film.onda:57: REASON". 0: it knows nothing against it.
char *chip_refusal(const char *film_c) {
  static const char mark[] = "\n// no chip: ";
  char *s = read_file(film_c, 0);
  if (!s || !(s = strstr(s, mark)))
    return 0;
  s += strlen(mark);
  return text("%.*s", (int)strcspn(s, "\n"), s);
}

// Is there something that the film works out only once? Then that C has functions for it (onda-film.h).
int works_out_once(const char *film_c) {
  char *s = read_file(film_c, 0);
  return s && strstr(s, "\nvoid once_");
}

void check_film(Request r) {
  Names files = onda_files();
  int for_chip = r.set.engine == ENGINE_METAL;
  if (files.n)
    start_with("check", for_chip ? "--chip" : 0, (char *[]){0}, files, STDOUT_FILENO);
  else
    build_film(for_chip, 0);
  if (files.n)
    tell_prints();
  printf("all is right\n");
}

void explain(Names names) {
  Names files = onda_files();
  int are_there = 1;
  if (!files.n)
    fail(WRONG_USE, "onda explain is for films written in Onda, and this one is not");
  for (int i = 0; i < names.n; i++) {
    if (i)
      printf("\n");
    are_there &= start_with("explain", 0, (char *[]){names.v[i], 0}, files, STDOUT_FILENO);
  }
  if (!are_there)
    exit(WRONG_USE);
}
