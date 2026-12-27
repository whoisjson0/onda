// How high a camera is above the land in the train film: in Onda as in C, to the last digit, at many
// places. C has it from `double`, Onda from two floats. film.c is the film in Onda; the film in C and the
// engine are linked to it.
#define film film_in_onda
#include "film.c"
#undef film

float above(float x, float z, float step, float clear); // of the film in C

__attribute__((constructor)) static void compare(void) { // before main(), which is the engine's
  int off = 0;
  for (int i = 0; i < 4000; i++) {
    float x = 800 - 2600 * rnd(i, 1, 7), z = 9000 * rnd(i, 2, 7);
    float step = i % 2 ? 10 : 32, clear = 20 + 75 * rnd(i, 3, 7);
    float want = above(x, z, step, clear), got = f_above(x, z, step, clear);
    if (got != want && off++ < 3)
      printf("above(%.9g, %.9g, %g, %.9g) is %a in C and %a in Onda\n", x, z, step, clear, want, got);
  }
  printf("%d of 4000 heights have another last digit\n", off);
  exit(off > 0);
}
