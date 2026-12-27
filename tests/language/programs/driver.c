// driver.c: runs each test of a file in a child of its own and shows what it prints.
// tests.inc holds X(name) for each; it is written by the script that runs this.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/resource.h>
#include <sys/wait.h>
#include <unistd.h>

#define X(name) void name(void);
#include "tests.inc"
#undef X

float given(float x) { // hands back x, and no compiler knows that
  volatile float y = x;
  return y;
}

// for back.onda and in_use.onda: C calls what it was handed, and what Onda exports
int ask_back(int (*h)(int), int k) { return h(k); }
static int (*kept)(int);
void keep_it(int (*h)(int)) { kept = h; }
int call_kept(int k) { return kept(k); }
__attribute__((weak)) int leave_none(int k) { return k; }
int call_back(int k) { return leave_none(k); }

// for "given fn poke" in stops.onda; the weak one is for the files without it
__attribute__((weak)) int default_poke(void) { return 0; }
int given_poke(void) { return default_poke(); }
// the same for "given fn give_up" in never.onda
__attribute__((weak)) void default_give_up(int code) { exit(code); }
void given_give_up(int code) { default_give_up(code); }

int main(int count, char **words) {
  struct { const char *name; void (*run)(void); } all[] = {
#define X(name) {#name, name},
#include "tests.inc"
#undef X
  };
  for (size_t i = 0; i < sizeof all / sizeof *all; i++) {
    if (count > 1 && strcmp(words[1], all[i].name))
      continue;
    printf("== %s\n", all[i].name);
    fflush(stdout);
    pid_t child = fork();
    if (!child) {
      setrlimit(RLIMIT_CPU, &(struct rlimit){60, 60}); // seconds of work; on a busy machine that is long
      alarm(900);
      dup2(1, 2);
      all[i].run();
      exit(0);
    }
    int end = 0;
    waitpid(child, &end, 0);
    if (WIFSIGNALED(end))
      printf("ended by signal %d\n", WTERMSIG(end));
    else if (WEXITSTATUS(end))
      printf("exit %d\n", WEXITSTATUS(end));
    fflush(stdout);
  }
  return 0;
}
