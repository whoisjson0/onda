// glue.c: what outside.onda asks for. It is compiled together with the C that the compiler's own files
// become, so it knows their types: Str, L_Str, R_Str. The program frees what it gets from here.
#include <dirent.h>
#include <errno.h>
#include <sys/stat.h>

static int given_count;
static char **given_words;

static void *more_room(void *old, size_t size) {
  void *p = realloc(old, size);
  if (!p) {
    fprintf(stderr, "out of memory\n");
    exit(1);
  }
  return p;
}
static Str as_text(const char *s) {
  int n = (int)strlen(s);
  return (Str){memcpy(more_room(0, n + 1), s, n + 1), n, n + 1};
}
static void add_text(L_Str *all, const char *s) {
  if (all->n == all->room)
    all->p = more_room((void *)all->p, sizeof(Str) * (all->room = all->room * 2 + 16));
  ((Str *)all->p)[all->n++] = as_text(s);
}
static char *as_c(Str s) { // to be freed
  char *r = more_room(0, s.n + 1);
  memcpy(r, s.n ? s.p : "", s.n);
  r[s.n] = 0;
  return r;
}

L_Str arguments(void) {
  L_Str r = {0};
  for (int i = 1; i < given_count; i++)
    add_text(&r, given_words[i]);
  return r;
}

R_Str read_whole(Str path) {
  char *name = as_c(path), *all = 0;
  FILE *f = fopen(name, "rb");
  size_t n = 0, room = 0, got = 0;
  free(name);
  if (!f)
    return (R_Str){.why = as_text(strerror(errno))};
  do {
    if (room - n < 65536)
      all = more_room(all, room = room * 2 + 65536);
    n += got = fread(all + n, 1, room - n - 1, f);
  } while (got);
  int failed = ferror(f), why = errno;
  fclose(f);
  if (failed || n > INT32_MAX - 1) {
    free(all);
    return (R_Str){.why = as_text(failed ? strerror(why) : "it is larger than 2 GB")};
  }
  all[n] = 0;
  return (R_Str){.ok = 1, .v = {all, (int)n, (int)(room < INT32_MAX ? room : INT32_MAX)}};
}

R_nothing write_whole(Str path, Str content) {
  char *name = as_c(path);
  FILE *f = fopen(name, "wb");
  int good = f && fwrite(content.n ? content.p : "", 1, content.n, f) == (size_t)content.n;
  int why = errno;
  struct stat is;
  int is_file = f && !fstat(fileno(f), &is) && S_ISREG(is.st_mode); // and not /dev/full
  if (f && fclose(f) && good)
    good = 0, why = errno;
  if (!good && is_file) // half a text is worse than none
    remove(name);
  free(name);
  return good ? (R_nothing){.ok = 1} : (R_nothing){.why = as_text(strerror(why))};
}

static int by_bytes(const void *a, const void *b) { return strcmp(((Str *)a)->p, ((Str *)b)->p); }
R_L_Str names_in(Str folder) {
  char *name = as_c(folder);
  DIR *d = opendir(name);
  L_Str r = {0};
  free(name);
  if (!d)
    return errno == ENOENT ? (R_L_Str){.ok = 1} : (R_L_Str){.why = as_text(strerror(errno))};
  for (struct dirent *e; (e = readdir(d));)
    if (e->d_name[0] != '.')
      add_text(&r, e->d_name);
  closedir(d);
  if (r.n)
    qsort((void *)r.p, r.n, sizeof(Str), by_bytes);
  return (R_L_Str){.ok = 1, .v = r};
}

void say(Str line) { printf("%.*s\n", line.n, line.n ? line.p : ""); }
void complain(Str line) { fprintf(stderr, "%.*s\n", line.n, line.n ? line.p : ""); }

static double exactly(Str digits) {
  char *s = as_c(digits);
  double x = strtod(s, 0);
  free(s);
  return x;
}
float number_from(Str digits) {
  char *s = as_c(digits);
  float x = strtof(s, 0);
  free(s);
  return x;
}
float number_times(Str digits, float times, Str by) { return (float)(exactly(digits) * times / exactly(by)); }
Str digits_after(float x, int count) {
  char s[200];
  snprintf(s, sizeof s, "%.*f", count > 60 ? 60 : count, x);
  return as_text(s);
}
float from_degrees(Str digits) { return (float)(exactly(digits) * 3.14159265358979323846 / 180); }

#ifndef ONDA_RUN_ // the engine's own (engine/noise.c). What the compiler itself writes brings them along
static float eased(float x) { return x * x * (3 - 2 * x); }
static float within_ints(float x) { return clamp(x, -2147483520.f, 2147483520.f); }
float noise(float x, float y, int seed) {
  x = within_ints(x);
  y = within_ints(y);
  int i = floori(x), j = floori(y);
  float u = eased(x - i), v = eased(y - j);
  return lerp(lerp(rnd(i, j, seed), rnd(i + 1, j, seed), u),
              lerp(rnd(i, j + 1, seed), rnd(i + 1, j + 1, seed), u), v);
}
float wander(float t, int seed) { return 2 * noise(t, seed * 7.13f + .37f, 400u + seed) - 1; }
#endif

int main(int n, char **words) {
#ifdef ONDA_RUN_
  stop_status_ = 70; // stopped by one of its own checks: a fault of the compiler, not of the film
#endif
  given_count = n;
  given_words = words;
  return run_command();
}
