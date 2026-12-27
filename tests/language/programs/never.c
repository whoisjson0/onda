// never.c: the C beside never.onda: one function that ends the program, and two that say so and do not.
#include "never.h"

void quit(Str last) {
  printf("%.*s\n", last.n, last.p);
  fflush(stdout);
  exit(0);
}
void comes_back(int n) { printf("back from %d\n", n); fflush(stdout); }
Str words_of(int n) {
  static char words[] = "a word of C";
  return (Str){words, n, PART_};
}
void in_trouble(void (*tell)(int), int n) {
  if (n > 5)
    ended(n);
  tell(n);
}
