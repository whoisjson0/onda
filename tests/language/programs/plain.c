// plain.c: the C beside plain.onda: shows what a loop has done when it stops in the middle.
#include "plain.h"
#include <sys/mman.h>
#include <sys/wait.h>

void until_it_stops(int *to, int k); // what Onda exports: to is a list of 9

void seen_until_it_stops(int k) {
  int *kept = mmap(NULL, 9 * sizeof *kept, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANON, -1, 0);
  int said[2];
  if (kept == MAP_FAILED || pipe(said))
    exit(2);
  fflush(NULL);
  pid_t child = fork();
  if (!child) {
    dup2(said[1], 2);
    close(said[0]);
    until_it_stops(kept, k);
    exit(0);
  }
  close(said[1]);
  int end = 0;
  waitpid(child, &end, 0);
  for (int i = 0; i < 9; i++)
    printf("%s%d", i ? " " : "", kept[i]);
  printf("\n");
  char text[200];
  fflush(stdout);
  for (ssize_t n; (n = read(said[0], text, sizeof text)) > 0;)
    write(2, text, (size_t)n);
  exit(WEXITSTATUS(end));
}
