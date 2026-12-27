// pull.c: runs the bridge alone, for tests/bridge.sh and tests/chip.sh.
//   pull ENGINE_FOLDER METAL_FILE GLUE_FILE FILM_FILE...   status 1 and the reason if it refuses
// CALLS=n: film_paint() and every function of the film is a real call for the chip if it is above n
// words, whatever the size of the film.
// FILM_OWN: the folder of onda-run.h, for a film that Onda has turned into C.
// OWN and MADE: the folders of onda-run.h and both-onda.c, for an engine that has both/*.onda.
// A film file that has to be compiled in another form is written to METAL_FILE.d/.
#include "../../cli/cli.h"
#include <stdlib.h>
#include <string.h>

static int write_text(const char *path, const char *s) {
  remove(path);
  return write_file(path, s, strlen(s));
}

// A build that starts again, for a file was saved meanwhile, asks the bridge twice.
static int is_equal(const Bridge *a, const Bridge *b, int files) {
  if (!a->reason != !b->reason)
    return 0;
  if (a->reason)
    return !strcmp(a->reason, b->reason);
  int equal = !strcmp(a->metal, b->metal) && !strcmp(a->glue, b->glue);
  for (int i = 0; i < files; i++)
    equal &= !a->film[i] == !b->film[i] && (!a->film[i] || !strcmp(a->film[i], b->film[i]));
  return equal;
}

int main(int argc, char **argv) {
  if (argc < 5)
    fail(WRONG_USE, "pull ENGINE_FOLDER METAL_FILE GLUE_FILE FILM_FILE...");
  signals_init();
  Names film = {argv + 4, argc - 4};
  if (getenv("CALLS"))
    bridge_calls = atoi(getenv("CALLS"));
  const char *film_own = getenv("FILM_OWN"), *own = getenv("OWN"), *from = getenv("MADE");
  int is_onda = film_own && *film_own;
  own = is_onda ? film_own : own;
  from = from && *from ? from : 0;
  Bridge b = bridge(film, is_onda, argv[1], own, from),
         again = bridge(film, is_onda, argv[1], own, from);
  if (!is_equal(&b, &again, film.n))
    fail(FAILED, "a second run of the bridge in one program gives something else");
  if (b.reason) {
    printf("%s\n", b.reason);
    return FAILED;
  }
  char *made = text("%s.d", argv[2]);
  remove_all(made);
  for (int i = 0; i < argc - 4; i++)
    if (b.film[i]) {
      make_dir(made);
      if (write_text(text("%s/%s", made, argv[4 + i]), b.film[i]))
        return FAILED;
    }
  return write_text(argv[2], b.metal) || write_text(argv[3], b.glue);
}
