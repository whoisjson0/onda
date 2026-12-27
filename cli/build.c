// build.c: compiles film and engine into one program.
#include "cli.h"
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdlib.h>
#include <string.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>
#ifdef __APPLE__
#include <sys/sysctl.h>
#endif

#if defined __aarch64__
#define CPU "-mcpu=native"
#else
#define CPU "-march=native"
#endif
#ifdef __APPLE__
#define LTO "-flto"
#else
#define LTO "-flto=auto" // gcc: parallel, and no warning about being serial
#endif
#if defined __APPLE__ && defined __aarch64__
// For the C made from Onda. There int() of a number that is too large is the nearest end, and C leaves
// that open. With this flag clang does not, and still does several at once. onda-run.h has to know of it.
char *const onda_casts[] = {"-fno-strict-float-cast-overflow", "-DONDA_CASTS_HOLD", 0};
#else
char *const onda_casts[] = {0};
#endif
// -fno-common: else a variable of the film and one of the engine with the same name become one
// without a word on a Mac.
static char *const flags[] = {"-std=gnu11", "-O3",   CPU,         "-ffast-math",
                              LTO,          "-Wall", "-fno-common"};
enum { FLAGS = sizeof flags / sizeof *flags };
// For what a film in Onda works out only once: the same digits in every build (onda-film.h, "worked
// out only once"). So no sum is put in another order, and a * b + c is rounded twice. Of a sine beside
// its cosine Apple's clang would make one call with other digits, and of a power a product.
char *const exact[] = {
    "-std=gnu11",          "-O3",                "-DONDA_ONCE=2",       CPU,
    "-ffp-contract=off",   "-fno-builtin-sinf",  "-fno-builtin-cosf",   "-fno-builtin-tanf",
    "-fno-builtin-asinf",  "-fno-builtin-acosf", "-fno-builtin-atanf",  "-fno-builtin-atan2f",
    "-fno-builtin-expf",   "-fno-builtin-exp2f", "-fno-builtin-logf",   "-fno-builtin-log2f",
    "-fno-builtin-powf",   "-fno-builtin-hypotf", 0};

#define BUILDS ".onda/build"
#define STORE BUILDS "/.objects" // of units, for later builds
#define MADE BUILDS "/.made"     // C that onda writes; always here, for cc sees the name

typedef struct {
  char *source, *object;
  const char *label; // engine/x.c or film/x.c
  char *id;          // of all that makes the object but for the files cc reads
  pid_t pid;
  FILE *messages;
  char *said, *crash; // once it has ended: all of them; how it crashed, or 0
  int status, ended;
  int stored;    // the object is in the store
  int unknown;   // cc did not say, or not so that onda understands it, what it read
  Names files;   // what it read
  uint64_t hash; // of the object
  int made; // from a file of the film, whose #include "..." are looked up beside that
  int onda; // the C that Onda's compiler made of the film
  int once; // the same C again, for what the film works out only once
  int glue; // the engine's: it includes the C made of the engine's .onda files
} Source;

int fast_cores(void) {
#ifdef __APPLE__
  int n = 0;
  size_t size = sizeof n;
  if ((!sysctlbyname("hw.perflevel0.physicalcpu", &n, &size, 0, 0) && n > 0) ||
      (!sysctlbyname("hw.physicalcpu", &n, &size, 0, 0) && n > 0))
    return n;
#endif
  long c = sysconf(_SC_NPROCESSORS_ONLN);
  return c > 0 ? (int)c : 1;
}

char *tool_version(const char *tool, const char *flag) {
  int status;
  char *s = output_of((char *[]){(char *)tool, (char *)flag, 0}, &status);
  if (status) // without the command line tools macOS has a cc that only complains
    fail(WRONG_USE, "%s does not work: \"%s %s\" %s", tool, tool, flag, how_it_ended(status));
  return s;
}

// not the hidden ones: editors and macOS leave ".#film.c" and "._film.c" behind
int is_c(const char *n) { return *n != '.' && ends_with(n, ".c"); }
static int is_chip_code(const char *n) { return *n != '.' && ends_with(n, ".m"); }
static int visible(const char *n) { return *n != '.'; }
static int any(const char *n) { return n != 0; }

// As one_more() and add_word() in ctext.c, which is empty off a Mac.
static void *room_for(void *list, int n, size_t size) { // for entry n of a list that doubles
  if (n & (n - 1))
    return list;
  list = realloc(list, size * (n ? n * 2 : 1));
  if (!list)
    fail(FAILED, "out of memory");
  return list;
}
static void add_name(Names *l, const char *s) { // if it is not in it
  for (int i = 0; i < l->n; i++)
    if (!strcmp(l->v[i], s))
      return;
  l->v = room_for(l->v, l->n, sizeof *l->v);
  l->v[l->n++] = text("%s", s);
}

// ---- files by their contents
typedef struct {
  char *path;        // of a folder: with a / behind it
  int number;        // the first that was read is 1; 0: not yet read, and what follows is not known
  uint64_t hash;     // 0: it cannot be read. Of a folder: which one it is
  long long changed; // when, in ns
  Names asks;        // the names that its text gives to __has_include
  int there;         // is it a file that cc could read? 0: not yet asked; 1: no; 2: yes
  int unclear;       // it asks in a way that only cc understands
  int chip;          // its text has the word ONDA_METAL
} File;
typedef struct { // each is read once
  File **v;
  int n, read, *slot, slots;
} Files;

static struct {
  const char *engine;
  const char *onda_own;   // the folder of what Onda's compiler reads besides the film
  Names onda;             // the film's .onda files; none: it is in C
  Names engine_onda;      // the engine's, for the processor
  Names engine_both;      // and those that the graphics chip uses, too
  uint64_t setup;         // compiler, flags, processor, engine
  uint64_t film;          // the C of a film whose numbers can change; 0: an ordinary build
  int is_other;           // the film's files do not give that C any more
  int once;               // does that C work something out only once?
  Files *before, *after;  // the files before cc began and after it ended
  long long began;        // when, by the clock of the disk...
  int early;              // ...and how many of before were read by then
  Files *used;            // by the build, only their names
  int unknown;            // cc did not say all that it read
  uint64_t program;       // all that the program is made of; 0: not to be used again
} now;

static uint64_t hash_data(const char *s, size_t n) { // never 0
  uint64_t h = hash_number(HASH_START, n), word;
  for (; n >= sizeof word; s += sizeof word, n -= sizeof word) {
    memcpy(&word, s, sizeof word);
    h = (h ^ word) * 0x9e3779b97f4a7c15u;
    h ^= h >> 32;
  }
  h = hash_bytes(h, s, n);
  return h ? h : 1;
}

static char *folder_of(const char *path) {
  const char *end = strrchr(path, '/');
  return !end ? "." : end == path ? "/" : text("%.*s", (int)(end - path), path);
}

static long long later(long long t, const char *path, int (*look)(const char *, struct stat *)) {
  struct stat st;
  if (look(path, &st))
    return t;
#ifdef __APPLE__
  struct timespec c = st.st_ctimespec;
#else
  struct timespec c = st.st_ctim;
#endif
  long long u = c.tv_sec * 1000000000LL + c.tv_nsec;
  return u > t ? u : t;
}
// Not the time that programs can set. A folder put in the place of another brings files along that
// are older than the change.
static long long last_change(const char *path) {
  long long t = later(later(0, path, lstat), path, stat);
  if (*path != '/')
    for (char *d = folder_of(path); strcmp(d, "."); d = folder_of(d))
      if (!ends_with(d, ".."))
        t = later(later(t, d, lstat), d, stat);
  return t;
}

static File *seen(Files *l, const char *path, int add) { // 0: not in it, and not added
  if (l->n * 2 >= l->slots) {
    l->slots = l->slots ? l->slots * 2 : 256;
    free(l->slot);
    l->slot = need(sizeof *l->slot * l->slots);
    for (int i = 0; i < l->n; i++) {
      unsigned k = hash_text(HASH_START, l->v[i]->path) % l->slots;
      while (l->slot[k])
        k = (k + 1) % l->slots;
      l->slot[k] = i + 1;
    }
  }
  unsigned k = hash_text(HASH_START, path) % l->slots;
  for (; l->slot[k]; k = (k + 1) % l->slots)
    if (!strcmp(l->v[l->slot[k] - 1]->path, path))
      return l->v[l->slot[k] - 1];
  if (!add)
    return 0;
  File *f = need(sizeof *f);
  f->path = text("%s", path);
  l->v = room_for(l->v, l->n, sizeof *l->v);
  l->v[l->n++] = f;
  l->slot[k] = l->n;
  return f;
}

// The names in __has_include("x.h"), also _next, and in __has_embed. Unclear: a macro, a comment or a
// line break stands where the name should.
static Names asked(const char *text_of_it, int *unclear) {
  Names l = {0, 0};
  for (const char *s = text_of_it, *word; (word = strstr(s, "__has_"));) {
    s = word + strlen("__has_");
    if (strncmp(s, "include", 7) && strncmp(s, "embed", 5))
      continue;
    s += strspn(s, "abcdefghijklmnopqrstuvwxyz_");
    s += strspn(s, " \t");
    if (*s != '(') { // `#ifdef __has_include` does not ask for a file
      while (word > text_of_it && strchr(" \t(", word[-1]))
        word--;
      *unclear |= word - text_of_it < 5 || (strncmp(word - 5, "ifdef", 5) &&
                                            strncmp(word - 5, "fndef", 5) &&
                                            strncmp(word - 5, "fined", 5));
      continue;
    }
    s++;
    s += strspn(s, " \t");
    size_t n = strcspn(s + (*s != 0), *s == '<' ? ">\n" : "\"\n");
    if ((*s == '<' || *s == '"') && s[1 + n] && s[1 + n] != '\n')
      add_name(&l, text("%.*s", (int)n, s + 1));
    else
      *unclear = 1;
  }
  return l;
}

static File *look(Files *l, const char *path) {
  File *f = seen(l, path, 0);
  size_t n = strlen(path);
  struct stat st;
  if (f && f->number)
    return f;
  f = seen(l, path, 1);
  f->number = ++l->read;
  if (path[n - 1] == '/') {
    if (!stat(path, &st)) {
      f->hash = hash_number(hash_number(HASH_START, st.st_dev), st.st_ino) | 1;
      f->changed = last_change(text("%.*s", (int)n - 1, path));
    }
    return f;
  }
  char *data = read_file(path, &n);
  if (!data)
    return f;
  f->hash = hash_data(data, n);
  f->changed = last_change(path);
  f->asks = asked(data, &f->unclear);
  f->chip = strstr(data, "ONDA_METAL") != 0;
  free(data);
  return f;
}

static int starts_with(const char *s, const char *start) {
  return !strncmp(s, start, strlen(start));
}
static int is_own(const char *path) { // not of the system or the compiler
  return *path != '/' || starts_with(path, now.engine) || starts_with(path, now.onda_own) ||
         !(starts_with(path, "/usr/") || strstr(path, "/usr/include/") ||
           strstr(path, "/lib/clang/") || strstr(path, "/Library/Frameworks/"));
}

// ---- a file that comes to lie before one that cc read
// cc names a file by the folder it found it in and what stands after #include. So what stands there
// is one of the ends of the path, and any file with such a name in a folder that cc looks through
// is a rival: one more or one less, and cc may find another.
static void add_rival(Files *l, const char *dir, const char *name, Names *found, Files *folders) {
  if (!*name || *name == '/')
    return;
  char *path = strcmp(dir, ".") ? text("%s/%s", dir, name) : (char *)name;
  char *in = folder_of(path), *there = in;
  while (!look(l, text("%s/", there))->hash && strcmp(there, "."))
    there = folder_of(there);
  seen(folders, text("%s/", there), 1);
  if (there != in)
    return;
  File *f = seen(l, path, 1);
  if (!f->there) { // once, so that what is noted is what all_steady() judged
    struct stat st;
    f->there = 1 + (!stat(path, &st) && S_ISREG(st.st_mode) && !access(path, R_OK));
  }
  if (f->there == 1)
    return;
  found->v = room_for(found->v, found->n, sizeof *found->v);
  found->v[found->n++] = path;
}

// Of a film in Onda cc reads only the C. Its files may lie far from here (library_files).
static int is_for_cc(const char *path) {
  return !ends_with(path, ".onda") && !ends_with(path, "/library.conf");
}

// folders gets those in which a rival could come or go.
static Names rivals(Names all, Files *l, Files *folders) {
  Names files = {need(sizeof *files.v * (all.n + 1)), 0}, dirs = {0, 0}, found = {0, 0};
  for (int i = 0; i < all.n; i++)
    if (is_for_cc(all.v[i]))
      files.v[files.n++] = all.v[i];
  for (int i = 0; i < files.n; i++) {
    if (is_own(files.v[i]))
      add_name(&dirs, folder_of(files.v[i]));
    if (starts_with(files.v[i], MADE))
      add_name(&dirs, "."); // its -iquote
  }
  add_name(&dirs, now.engine);
#ifndef __APPLE__
  add_name(&dirs, "/usr/local/include");
#endif
  for (int k = 0; k < dirs.n; k++)
    for (int i = 0; i < files.n; i++) {
      File *f = look(l, files.v[i]);
      for (const char *end = files.v[i]; end; end = strchr(end, '/')) {
        end += *end == '/';
        add_rival(l, dirs.v[k], end, &found, folders);
      }
      for (int j = 0; j < f->asks.n; j++)
        add_rival(l, dirs.v[k], f->asks.v[j], &found, folders);
    }
  return found;
}

static uint64_t hash_names(uint64_t h, Names l) {
  for (int i = 0; i < l.n; i++)
    h = hash_text(h, l.v[i]);
  return hash_number(h, l.n);
}

// ---- did a file change while cc was at work?
enum { STEADY, UNKNOWN, CHANGED }; // UNKNOWN: there is no such file, though cc named it
static int steadiness(const char *path) {
  if (starts_with(path, MADE))
    return STEADY;
  // A folder's stamp must be younger than the look at what lies in it.
  File *b = seen(now.before, path, 0);
  File *a = look(ends_with(path, "/") ? &(Files){0} : now.after, path);
  if (b && (!b->number || b->number > now.early)) // the bridge may have read it before that
    b = 0;
  if (b ? b->hash != a->hash || b->changed != a->changed : !a->hash || a->changed >= now.began)
    return CHANGED;
  return a->hash && !(a->unclear && is_own(path)) ? STEADY : UNKNOWN;
}
static int all_steady(Names files) { // the worst of them and of the folders cc looked through
  int worst = STEADY;
  Files folders = {0};
  rivals(files, now.after, &folders);
  for (int i = 0; i < files.n + folders.n; i++) {
    int s = steadiness(i < files.n ? files.v[i] : folders.v[i - files.n]->path);
    worst = s > worst ? s : worst;
  }
  return worst;
}

static long long disk_time(void) { // the clock that stamps files may lag behind the system's
  char *path = text(STORE "/time.%d.part", getpid());
  remove(path);
  if (write_file(path, "", 0))
    fail(FAILED, "cannot write %s: %s", shown(path), strerror(errno));
  long long t = later(0, path, stat);
  remove(path);
  return t;
}

// ---- notes: what an object or a program was made from. They lie beside it.
typedef struct {
  uint64_t hash;
  char *text;
} Note;
typedef struct {
  Note *v;
  int n;
} Notes;
enum { SETUP, RIVALS, RESULT, READ }; // from READ on: a file each

static void add_note(Notes *l, uint64_t hash, const char *s) {
  l->v = room_for(l->v, l->n, sizeof *l->v);
  l->v[l->n++] = (Note){hash, (char *)s};
}

static char *as_text(Notes l) { // with the lengths, for a name may have a line break
  char *s;
  size_t n;
  FILE *f = open_memstream(&s, &n);
  if (!f)
    fail(FAILED, "out of memory");
  for (int i = 0; i < l.n; i++)
    fprintf(f, "%016llx %zu %s\n", (unsigned long long)l.v[i].hash, strlen(l.v[i].text),
            l.v[i].text);
  if (fclose(f))
    fail(FAILED, "out of memory");
  return s;
}

static void write_notes(const char *path, Notes l) {
  char *s = as_text(l), *part = text("%s.part", path);
  s = text("%016llx\n%s", (unsigned long long)hash_data(s, strlen(s)), s);
  remove(part);
  if (write_file(part, s, strlen(s)) || rename(part, path))
    fail(FAILED, "cannot write %s: %s", shown(path), strerror(errno));
}

static Notes read_notes(const char *path) { // none if they are missing or damaged
  Notes l = {0, 0};
  size_t n;
  char *s = read_file(path, &n), *end;
  if (!s || n < 17 || strtoull(s, 0, 16) != hash_data(s + 17, n - 17))
    return l;
  for (s += 17; *s; s = end + 1) {
    uint64_t hash = strtoull(s, &s, 16);
    size_t length = strtoull(s, &s, 10);
    end = ++s + length;
    *end = 0;
    add_note(&l, hash, s);
  }
  return l;
}

static Names files_in(Notes l) {
  Names files = {need(sizeof *files.v * (l.n + 1)), 0};
  for (int i = READ; i < l.n; i++)
    files.v[files.n++] = l.v[i].text;
  return files;
}

static Notes notes_of(uint64_t setup, uint64_t result, const char *said, Names files) {
  Notes l = {0, 0};
  add_note(&l, setup, "");
  add_note(&l, hash_names(HASH_START, rivals(files, now.after, &(Files){0})), "");
  add_note(&l, result, said);
  for (int i = 0; i < files.n; i++)
    add_note(&l, look(now.after, files.v[i])->hash, files.v[i]);
  return l;
}

static int still_true(Notes l, uint64_t setup) {
  if (l.n <= READ || l.v[SETUP].hash != setup)
    return 0;
  for (int i = READ; i < l.n; i++)
    if (!l.v[i].hash || look(now.before, l.v[i].text)->hash != l.v[i].hash)
      return 0;
  return hash_names(HASH_START, rivals(files_in(l), now.before, &(Files){0})) == l.v[RIVALS].hash;
}

// ---- the units
static void add_units(Source *u, int *n, Names l, const char *from, const char *kind) {
  for (int i = 0; i < l.n; i++) {
    // cc would take a name that starts with - or @ for an option
    const char *before = strchr("-@", l.v[i][0]) ? "./" : "";
    u[(*n)++] = (Source){.source = text("%s%s", *from ? from : before, l.v[i]),
                         .label = text("%s/%s", kind, l.v[i])};
  }
}

static char **command(int n_flags, char *const more[]) {
  int n = 0, k = 1;
  while (more[n])
    n++;
  char **argv = need(sizeof *argv * (n_flags + n + 2));
  argv[0] = "cc";
  for (int i = 0; i < n_flags; i++)
    argv[k++] = flags[i];
  for (int i = 0; i < n; i++)
    argv[k++] = more[i];
  return argv;
}
char **cc_with(char *const more[]) { return command(FLAGS, more); }

// ---- a compiler that was killed
static int signal_named(const char *s) { // 0 if s does not begin with the name of one
  for (int i = 1; i < NSIG; i++) {
    const char *name = strsignal(i);
    size_t n = name ? strlen(name) : 0;
    if (n && !strncmp(s, name, n) && (!s[n] || s[n] == ' '))
      return i;
  }
  return 0;
}

static char *without_colours(const char *s, size_t n) {
  char *plain = need(n + 1), *p = plain;
  for (size_t i = 0; i < n; i++)
    if (s[i] == 27)
      i += strcspn(s + i, "mK\n"); // clang ends one with m, gcc with m or K
    else
      *p++ = s[i];
  return plain;
}

static int after(const char **s, const char *start) { // steps over it if it is there
  size_t n = strlen(start);
  int there = !strncmp(*s, start, n);
  *s += there ? n : 0;
  return there;
}

// cc starts the compiler proper and the linker as programs of their own. If one of them is killed,
// cc itself ends with status 1 and says so in a line that begins with its name and no file:
//   clang: error: unable to execute command: Killed: 9
//   clang: error: clang frontend command failed with exit code 139 (use -v to see invocation)
//   gcc: fatal error: Killed signal terminated program cc1
//   gcc: internal compiler error: Killed (program cc1)
//   gcc: internal compiler error: Segmentation fault signal terminated program lto1
//   collect2: fatal error: ld terminated with signal 9 [Killed]
static int killed_in_line(const char *s) { // the signal, or 0
  s += strcspn(s, ": ");
  if (!after(&s, ": ") || (!after(&s, "error: ") && !after(&s, "fatal error: ") &&
                           !after(&s, "internal compiler error: ")))
    return 0;
  if (after(&s, "unable to execute command: "))
    return signal_named(s);
  const char *with = strstr(s, " terminated with signal "), *code = strstr(s, " exit code ");
  if (with)
    return atoi(with + strlen(" terminated with signal "));
  if (code) {
    int n = atoi(code + strlen(" exit code ")) - 128;
    return n > 0 && n < NSIG ? n : 0;
  }
  return strstr(s, " signal terminated program ") || strstr(s, " (program ") ? signal_named(s) : 0;
}

static int is_crash(int sig) {
  return sig == SIGILL || sig == SIGTRAP || sig == SIGABRT || sig == SIGFPE || sig == SIGBUS ||
         sig == SIGSEGV;
}

// clang 23 on Linux says which of its programs was killed and then aborts, so for a cc that crashed
// its words count first.
static int killed_by(int status, const char *said) { // the signal, or 0
  int own = WIFSIGNALED(status) ? WTERMSIG(status) : 0, sig = 0;
  if (own && !is_crash(own))
    return own;
  int code = own ? 0 : WEXITSTATUS(status);
  if (code > 128 && code < 128 + NSIG) // so says a shell, if cc is a script
    return code - 128;
  while ((own || code) && !sig && *said) {
    size_t n = strcspn(said, "\n");
    sig = killed_in_line(without_colours(said, n));
    said += n + (said[n] == '\n');
  }
  return sig ? sig : own;
}

char *crashed(int status, const char *said) {
  int sig = killed_by(status, said);
  if (is_crash(sig))
    return text("the compiler crashed (%s)", strsignal(sig));
  if (!sig)
    return 0;
  stop_if_meant(sig);
  fail(FAILED, "the compiler was stopped by signal %d (%s). Try again", sig, strsignal(sig));
}

// What cc said. One that crashed itself says nothing, so then how it ended.
static char *words(FILE *messages, int status) {
  char *said = contents(messages);
  return *said || !status ? said : text("cc %s\n", how_it_ended(status));
}
static int arguments(const Source *u, int chip, char **more) { // but for the output; how many
  int n = 0;
  for (int i = 0; u->once && exact[i]; i++) // in place of the others
    more[n++] = exact[i];
  more[n++] = "-I";
  more[n++] = (char *)now.engine;
  chip = chip && !u->once; // it draws nothing: one for both engines
  if (chip) {
    more[n++] = "-DONDA_METAL";
    // The linker then does again only what changed. The C engine would draw with 5 to 9% more
    // instructions, so not without the chip.
    more[n++] = "-flto=thin";
  }
  if (ends_with(u->source, ".m"))
    more[n++] = "-fobjc-arc";
  // It calls the film's variables by their names for the linker, which are others before LTO.
  if (ends_with(u->source, "/chip-text.c"))
    more[n++] = "-fno-lto";
  if (u->made && !u->onda) { // Onda's C reads nothing in the film's folder
    more[n++] = "-iquote";
    more[n++] = ".";
  }
  if (u->onda) {
    more[n++] = "-I";
    more[n++] = (char *)now.onda_own;
    if (now.film) {
      more[n++] = "-I"; // for NUMBERS_H
      more[n++] = MADE;
    }
    more[n++] = "-w"; // nobody has written that C by hand
    if (now.once && !u->once)
      more[n++] = "-DONDA_ONCE=1";
    if (chip)
      more[n++] = "-DONDA_CHIP=1"; // the bridge gets 2
  }
  if (u->glue) { // -isystem: no warnings about that C
    more[n++] = "-DONDA_ENGINE";
    more[n++] = "-isystem";
    more[n++] = MADE;
    more[n++] = "-isystem";
    more[n++] = (char *)now.onda_own;
  }
  for (int i = 0; (u->onda || u->glue) && onda_casts[i]; i++)
    more[n++] = onda_casts[i];
#ifndef __APPLE__ // gcc puts a random number into an object, but not if it is given one
  more[n++] = text("-frandom-seed=%s", u->label);
#endif
  return n;
}
enum { MOST_ARGUMENTS = 48 };
static char **cc_for(const Source *u, char *const more[]) {
  return command(u->once ? 0 : FLAGS, more);
}

static void compile(Source *u, int number, int chip) {
  char *more[MOST_ARGUMENTS] = {0};
  int n = arguments(u, chip, more);
  if (isatty(2) && !ends_with(u->source, ".m")) // the messages take a detour through a file
    more[n++] = "-fdiagnostics-color=always";
  // A cc whose onda was killed may still be writing: a name that no other process uses.
  u->object = text(STORE "/%d-%d.part.o", getpid(), number);
  char *own[] = {"-MD", "-MT", "x", "-MF", text("%s.d", u->object), "-c", u->source, "-o",
                 u->object};
  remove(own[4]);
  for (int i = 0; i < 9; i++)
    more[n++] = own[i];
  u->messages = scratch_file();
  u->pid = start(cc_for(u, more), -1, fileno(u->messages), fileno(u->messages));
}

// cc's list for make: `x: film.c a\ b.h \`
static Names read_list(const char *s) {
  Names l = {0, 0};
  s = s && starts_with(s, "x:") ? s + 2 : "";
  while (*(s += strspn(s, " \t\r\n\\"))) {
    char *name = need(strlen(s) + 1), *p = name;
    for (; *s && !strchr(" \t\r\n", *s); s++) {
      if ((*s == '\\' && s[1] && strchr(" #\\", s[1])) || (*s == '$' && s[1] == '$'))
        s++;
      *p++ = *s;
    }
    add_name(&l, name);
  }
  return l;
}

// What cc would read, without compiling: of one that does not compile, or without the chip's word.
static void ask_what_it_reads(Source *u, int chip) {
  char *more[MOST_ARGUMENTS] = {0};
  int n = arguments(u, chip, more), status;
  more[n++] = "-M";
  more[n++] = "-MT";
  more[n++] = "x";
  more[n++] = u->source;
  FILE *out = scratch_file(), *said = scratch_file();
  status = run(cc_for(u, more), fileno(out), fileno(said));
  crashed(status, contents(said));
  Names l = read_list(contents(out));
  u->unknown |= status || !l.n;
  for (int i = 0; i < l.n; i++)
    add_name(&u->files, l.v[i]);
}

static void find_what_it_read(Source *u, int chip) {
  char *list = text("%s.d", u->object);
  u->files = (Names){0, 0};
  add_name(&u->files, u->source);
  if (u->status) {
    ask_what_it_reads(u, chip);
  } else {
    Names l = read_list(read_file(list, 0));
    u->unknown = !l.n;
    for (int i = 0; i < l.n; i++)
      add_name(&u->files, l.v[i]);
  }
  remove(list);
  // The bridge reads the C without that word, and may be led to other files.
  if (!chip || ends_with(u->source, ".m"))
    return;
  for (int i = 0; i < u->files.n; i++)
    if (is_own(u->files.v[i]) && look(now.after, u->files.v[i])->chip) {
      ask_what_it_reads(u, 0);
      return;
    }
}

static char *notes_beside(const char *object) {
  return text("%.*s.txt", (int)strlen(object) - 2, object);
}

// Puts what was compiled into the store. 0: a file changed meanwhile.
static int keep(Source *u, int n, int chip) {
  int good = 1;
  now.after = need(sizeof *now.after);
  for (int i = 0; i < n; i++) {
    if (!u[i].ended || u[i].stored || (u[i].status && !chip))
      continue;
    find_what_it_read(&u[i], chip);
    int s = all_steady(u[i].files);
    good &= s != CHANGED;
    u[i].unknown |= s != STEADY;
    if (u[i].status || u[i].unknown)
      continue;
    size_t size;
    char *data = read_file(u[i].object, &size);
    if (!data)
      fail(FAILED, "cannot read %s: %s", shown(u[i].object), strerror(errno));
    u[i].hash = hash_data(data, size);
    free(data);
    Notes l = notes_of(hash_text(now.setup, u[i].id), u[i].hash, u[i].said, u[i].files);
    uint64_t made_from = l.v[RIVALS].hash;
    for (int k = READ; k < l.n; k++)
      made_from = hash_number(made_from, l.v[k].hash);
    const char *name = strchr(u[i].label, '/') + 1;
    char *place = text(STORE "/%s-%016llx-%s.o", u[i].id, (unsigned long long)made_from,
                       strlen(name) > 200 ? "" : name);
    for (char *c = place; *c; c++)
      if (*c == '@') // gcc's -flto crashes on name@1: it reads it as a place in an archive
        *c = '+';
    if (rename(u[i].object, place))
      fail(FAILED, "cannot write %s: %s", shown(place), strerror(errno));
    write_notes(notes_beside(place), l);
    u[i].object = place;
    u[i].stored = 1;
  }
  return good;
}

static int find_object(Source *u, Names store) {
  for (int i = 0; i < store.n; i++) {
    if (!starts_with(store.v[i], u->id) || !ends_with(store.v[i], ".o"))
      continue;
    char *object = text(STORE "/%s", store.v[i]), *notes = notes_beside(object), *data;
    Notes l = read_notes(notes);
    size_t size;
    if (!still_true(l, hash_text(now.setup, u->id)) || !(data = read_file(object, &size)))
      continue;
    u->hash = hash_data(data, size);
    free(data);
    if (u->hash != l.v[RESULT].hash) // damaged
      continue;
    utimensat(AT_FDCWD, notes, 0, 0); // for tidy()
    u->object = object;
    u->said = l.v[RESULT].text;
    u->files = files_in(l);
    return u->stored = 1;
  }
  return 0;
}

// Three times as many objects as this film has units stay, those used last: enough for both
// engines and for going back a few changes.
typedef struct {
  char *path;
  long long used;
} Kept;
static int last_used_first(const void *a, const void *b) {
  long long x = ((const Kept *)a)->used, y = ((const Kept *)b)->used;
  return (x < y) - (x > y);
}
static int is_notes(const char *n) { return ends_with(n, ".txt"); }
// where Apple's linker keeps what it made of the objects of a build for the chip; it prunes that
static char *linked(void) { return text(BUILDS "/.linked-%016llx", (unsigned long long)now.setup); }

static void tidy(int units) {
  Names l = list_dir(STORE, is_notes);
  Kept *kept = need(sizeof *kept * (l.n + 1));
  for (int i = 0; i < l.n; i++) {
    struct stat st = {0};
    kept[i].path = text(STORE "/%s", l.v[i]);
    stat(kept[i].path, &st);
#ifdef __APPLE__
    struct timespec t = st.st_mtimespec;
#else
    struct timespec t = st.st_mtim;
#endif
    kept[i].used = t.tv_sec * 1000000000LL + t.tv_nsec;
  }
  qsort(kept, l.n, sizeof *kept, last_used_first);
  for (int i = 3 * units; i < l.n; i++)
    remove(kept[i].path);
  l = list_dir(STORE, any);
  for (int i = 0; i < l.n; i++) { // and what one that was stopped has left
    char *path = text(STORE "/%s", l.v[i]);
    if (!is_notes(path) && (!ends_with(path, ".o") || access(notes_beside(path), F_OK)))
      remove(path);
  }
  l = list_dir(BUILDS, any);
  for (int i = 0; i < l.n; i++) { // of another compiler
    char *path = text(BUILDS "/%s", l.v[i]);
    if (starts_with(l.v[i], ".linked") && strcmp(path, linked()))
      remove_all(path);
  }
}

static int compile_all(Source *u, int n, int chip) { // 0: a file changed meanwhile
  int cores = fast_cores(), next = 0, live = 0, status;
  tidy(n);
  Names store = list_dir(STORE, visible);
  for (int i = 0; i < n; i++) {
    char *more[MOST_ARGUMENTS] = {0};
    uint64_t h = hash_text(now.setup, u[i].source);
    for (int k = arguments(&u[i], chip, more); k--;)
      h = hash_text(h, more[k]);
    u[i].id = text("%016llx", (unsigned long long)h);
    find_object(&u[i], store);
  }
  for (;;) {
    for (; next < n && live < cores; next++)
      if (!u[next].stored) {
        compile(&u[next], next, chip);
        live++;
      }
    if (!live)
      break;
    pid_t p = wait_child(&status);
    live--;
    for (int i = 0; i < n; i++)
      if (!u[i].stored && u[i].pid == p) {
        char *said = words(u[i].messages, status);
        int sig = killed_by(status, said);
        if (sig && !is_crash(sig)) // the end, but the others need not be compiled again
          keep(u, n, chip);
        u[i].crash = crashed(status, said);
        u[i].status = status;
        u[i].said = said;
        u[i].ended = 1;
      }
  }
  int good = keep(u, n, chip);
  for (int i = 0; i < n; i++) {
    now.unknown |= u[i].unknown;
    for (int k = 0; k < u[i].files.n; k++)
      if (!starts_with(u[i].files.v[k], MADE))
        seen(now.used, u[i].files.v[k], 1);
  }
  return good;
}

static int all_good(Source *u, int n) { // prints what cc said, also of units from the store
  int good = 1;
  for (int i = 0; i < n; i++) {
    fputs(isatty(2) ? u[i].said : without_colours(u[i].said, strlen(u[i].said)), stderr);
    good &= u[i].status == 0;
  }
  return good;
}

// Another build made of the same objects has the same program.
static int same_program(const char *program) {
  Names l = list_dir(BUILDS, visible);
  for (int i = 0; i < l.n && now.program; i++) {
    Notes notes = read_notes(text(BUILDS "/%s/made-from.txt", l.v[i]));
    if (notes.n > READ && notes.v[RESULT].hash == now.program &&
        !link(text(BUILDS "/%s/film", l.v[i]), program))
      return 1;
  }
  return 0;
}

static char *try_link(char **more, int *status, char **crash) { // what cc said
  FILE *f = scratch_file();
  *status = run(cc_with(more), fileno(f), fileno(f));
  char *said = words(f, *status);
  *crash = crashed(*status, said);
  return said;
}

static char *link_all(Source *u, int n, const char *program, int chip) { // what went wrong, or 0
  static char *const frameworks[] = {"-framework", "Foundation", "-framework", "Metal"};
  enum { FRAMEWORKS = sizeof frameworks / sizeof *frameworks };
  char **more = need(sizeof *more * (n + FRAMEWORKS + 6));
  int k = 0, status, cached = chip && !access(linked(), F_OK);
  more[k++] = text("-Wl,-cache_path_lto,%s", linked()); // the first, to be left out
  if (chip)
    more[k++] = "-flto=thin";
  for (int i = 0; i < n; i++)
    more[k++] = u[i].object;
  more[k++] = "-lm";
  for (int i = 0; chip && i < FRAMEWORKS; i++)
    more[k++] = frameworks[i];
  more[k++] = "-o";
  more[k++] = (char *)program;
  now.program = hash_number(now.setup, chip);
  for (int i = 0; i < n; i++)
    now.program = hash_number(now.program, u[i].hash);
  if (now.unknown)
    now.program = 0;
  if (same_program(program))
    return 0;
  if (chip)
    make_dir(linked());
  char *crash, *said = try_link(more + !chip, &status, &crash);
  if (status && cached) {
    said = try_link(more + 1, &status, &crash);
    if (!status) // so it was not the film
      remove_all(linked());
  }
  if (!status) {
    fputs(said, stderr);
    now.program = *said ? 0 : now.program; // so that it is said again
    return 0;
  }
  return chip && crash ? crash : said;
}

// Whoever uses a build holds a shared lock on its folder until the command ends, because a render
// starts programs from it for a long time. Called with the build lock held.
static void hold(const char *dir) {
  int fd = open(dir, O_RDONLY | O_CLOEXEC);
  if (fd < 0 || flock(fd, LOCK_SH))
    fail(FAILED, "cannot lock %s: %s", shown(dir), strerror(errno));
}

// ---- versions: what `onda compare` sets side by side
// For each engine a file names three programs, which lie beside it, each in a folder with its notes. NOW is the
// last that was built. BEFORE was that until the film changed: its own files, and what the compiler made of them;
// so neither a comment nor a newer Onda makes a version. KEPT: marked by --keep. All of this is done with the
// build lock held.
#define KEEP ".onda/versions"
enum { NOW, BEFORE, KEPT, VERSIONS };
typedef struct {
  char *v[VERSIONS]; // names of folders in KEEP; "": none
} Versions;

static Notes notes_of_version(const char *name) { return read_notes(text(KEEP "/%s/made-from.txt", name)); }
static Versions read_versions(int chip) {
  const char *s = read_file(text(KEEP "/%s.txt", engine_name[chip]), 0);
  Versions all;
  for (int i = 0; i < VERSIONS; i++) {
    int n = s ? (int)strcspn(s, "\n") : 0;
    char *name = text("%.*s", n, s ? s : "");
    int is_there = n && !access(text(KEEP "/%s/film", name), X_OK) && notes_of_version(name).n > READ;
    all.v[i] = is_there ? name : "";
    s = s && s[n] ? s + n + 1 : 0;
  }
  return all;
}
static void write_versions(int chip, Versions all) {
  char *path = text(KEEP "/%s.txt", engine_name[chip]), *part = text("%s.part", path);
  char *s = text("%s\n%s\n%s\n", all.v[NOW], all.v[BEFORE], all.v[KEPT]);
  unlink(part);
  if (write_file(part, s, strlen(s)) || put_in_place(part, path))
    fail(FAILED, "cannot write %s: %s", shown(path), strerror(errno));
}
// The same file under a second name, or where the disk cannot do that a copy.
static void share_file(const char *from, const char *to) {
  size_t n;
  char *data;
  unlink(to);
  if (!link(from, to))
    return;
  if (!(data = read_file(from, &n)) || write_file(to, data, n) || chmod(to, 0755))
    fail(FAILED, "cannot write %s: %s", shown(to), strerror(errno));
  free(data);
}
static void remove_old_versions(int chip, Versions all) {
  Names l = list_dir(KEEP, visible);
  for (int i = 0; i < l.n; i++) {
    if (!starts_with(l.v[i], text("%s-", engine_name[chip])) || !strcmp(l.v[i], all.v[NOW]) ||
        !strcmp(l.v[i], all.v[BEFORE]) || !strcmp(l.v[i], all.v[KEPT]))
      continue;
    char *path = text(KEEP "/%s", l.v[i]);
    int fd = open(path, O_RDONLY | O_CLOEXEC); // a comparison may be at work with it
    if (fd >= 0 && !flock(fd, LOCK_EX | LOCK_NB))
      remove_all(path);
    close(fd);
  }
}

static uint64_t hash_in(Notes l, const char *path) { // 0: it is not there
  for (int i = READ; i < l.n; i++)
    if (!strcmp(l.v[i].text, path))
      return l.v[i].hash;
  return 0;
}
// The film's own files that differ. Their names are relative, those of Onda and of the system are not.
static Names changed_files(Notes a, Notes b, int *others) {
  Names all = {0, 0};
  *others = 0;
  for (int side = 0; side < 2; side++) {
    Notes one = side ? b : a, two = side ? a : b;
    for (int i = READ; i < one.n; i++) {
      uint64_t there = hash_in(two, one.v[i].text);
      if (side ? there != 0 : there == one.v[i].hash)
        continue;
      if (*one.v[i].text == '/')
        *others = 1;
      else
        add_name(&all, one.v[i].text);
    }
  }
  return all;
}
static int same_code(Notes a, Notes b) { return a.v[RESULT].hash && a.v[RESULT].hash == b.v[RESULT].hash; }

static void note_version(const char *dir, int chip) {
  const char *name = strrchr(dir, '/') + 1;
  Versions all = read_versions(chip);
  Notes new = read_notes(text("%s/made-from.txt", dir)), old = notes_of_version(all.v[NOW]);
  int others;
  if (new.n > READ && !strcmp(all.v[NOW], name))
    return;
  if (new.n > READ) {
    make_dir(KEEP);
    make_dir(text(KEEP "/%s", name));
    share_file(text("%s/film", dir), text(KEEP "/%s/film", name));
    share_file(text("%s/made-from.txt", dir), text(KEEP "/%s/made-from.txt", name));
  } else if (!*all.v[NOW]) {
    return;
  }
  if (new.n <= READ || !*all.v[NOW]) // nobody can say what came before the next, or this one
    all.v[BEFORE] = "";
  else if (!same_code(old, new) && changed_files(old, new, &others).n) {
    all.v[BEFORE] = all.v[NOW];
    // what Metal made of the program's text lies beside it; else it is made again
    link(text(BUILDS "/%s/film.chip", all.v[NOW]), text(KEEP "/%s/film.chip", all.v[NOW]));
  }
  all.v[NOW] = new.n > READ ? (char *)name : "";
  if (!strcmp(all.v[BEFORE], all.v[NOW]))
    all.v[BEFORE] = "";
  write_versions(chip, all);
  remove_old_versions(chip, all);
}

// Older builds for this engine, and what a stopped one left. The last for the other engine stays:
// `onda shots` and `onda render --engine metal` may take turns.
// So do those with other numbers; one of those in turn removes only its like.
#define NUMBERS "numbers-"
static void remove_unused(int chip) {
  const char *other = text("%s-", engine_name[!chip]);
  Names l = list_dir(BUILDS, visible);
  for (int i = 0; i < l.n; i++) {
    if (starts_with(l.v[i], other) || (now.film == 0) == starts_with(l.v[i], NUMBERS))
      continue;
    char *path = text(BUILDS "/%s", l.v[i]);
    int fd = open(path, O_RDONLY | O_CLOEXEC);
    if (fd >= 0 && !flock(fd, LOCK_EX | LOCK_NB))
      remove_all(path);
    close(fd);
  }
}

static const char *no_chip_here(const char *engine) { // 0 if the chip can be tried
#ifdef __APPLE__
  if (access(text("%s/chip.metal", engine), R_OK) || access(text("%s/gpu_metal.m", engine), R_OK))
    return "this engine has nothing to draw with it";
  return 0;
#else
  (void)engine;
  return "only a Mac has one that onda can use";
#endif
}

static void write_whole(const char *path, const char *s) {
  if (write_file(path, s, strlen(s)))
    fail(FAILED, "cannot write %s: %s", shown(path), strerror(errno));
}

// ---- a film in Onda
#define ONDA_C "film.c" // so the compiler calls what it writes
#define FROM_ONDA MADE "/" ONDA_C
#define NUMBERS_H "numbers.h" // which that C includes, if its numbers can change

static uint64_t hash_film(const char *folder) { // never 0
  size_t n;
  char *c = read_file(text("%s/" ONDA_C, folder), &n);
  return hash_data(c ? c : "", c ? n : 0);
}

// Of the libraries beside the film, all that the compiler may read. The film may be the example of one: then
// the folder of that lies above it, among the others.
static int is_of_library(const char *n) { return is_onda(n) || !strcmp(n, "library.conf"); }
static Names library_files(void) {
  const char *all = access("../library.conf", F_OK) ? "library" : "../..";
  Names files = {0, 0}, folders = list_dir(all, visible);
  for (int i = 0; i < folders.n; i++) {
    Names l = list_dir(text("%s/%s", all, folders.v[i]), is_of_library);
    for (int k = 0; k < l.n; k++)
      add_name(&files, text("%s/%s/%s", all, folders.v[i], l.v[k]));
  }
  return files;
}

// Its C is made anew for each build: that is done sooner than looking whether it must be.
// 0: a film whose numbers can change is no more the one that was asked for.
static int translate_film(void) {
  Names given = list_dir(now.onda_own, is_onda_own);
  // If onda was killed, its compiler may still be writing: into a folder no other process uses.
  char *folder = text(MADE "/%d", getpid());
  make_dir(MADE);
  make_dir(folder);
  translate(now.onda, folder, now.film != 0);
  now.is_other = now.film && hash_film(folder) != now.film;
  if (now.is_other)
    return 0;
  if (now.film && rename(text("%s/" NUMBERS_H, folder), MADE "/" NUMBERS_H))
    fail(FAILED, "cannot write %s: %s", MADE "/" NUMBERS_H, strerror(errno));
  if (rename(text("%s/" ONDA_C, folder), FROM_ONDA))
    fail(FAILED, "the compiler for Onda has written no " ONDA_C " (%s). "
                 IS_ONDAS_FAULT, strerror(errno));
  remove_all(folder);
  now.once = works_out_once(FROM_ONDA);
  for (int i = 0; i < now.onda.n && !now.film; i++) // else what counts is the C made of them
    seen(now.used, now.onda.v[i], 1);
  Names libraries = now.film ? (Names){0, 0} : library_files();
  for (int i = 0; i < libraries.n; i++)
    seen(now.used, libraries.v[i], 1);
  for (int i = 0; i < given.n; i++)
    seen(now.used, text("%s/%s", now.onda_own, given.v[i]), 1);
  seen(now.used, language_program(), 1);
  return 1;
}

// ---- the engine's files in Onda
#define ENGINE_C "engine-onda.c" // engine/glue.c includes it by this name
#define BOTH_C "both-onda.c"     // engine/both.c

static void translate_part(Names names, const char *folder, const char *c) {
  if (!names.n)
    return;
  Names files = {need(sizeof *files.v * names.n), 0};
  for (int i = 0; i < names.n; i++) {
    files.v[files.n++] = text("%s/%s", folder, names.v[i]);
    seen(now.used, files.v[i], 1);
  }
  char *part = text(MADE "/%s.%d", c, getpid());
  make_dir(MADE);
  translate_system(files, part);
  if (rename(part, text(MADE "/%s", c)))
    fail(FAILED, "the compiler for Onda has written no %s (%s). "
                 IS_ONDAS_FAULT, c, strerror(errno));
}
static void translate_engine(void) { // as translate_film(), also for a film in C
  if (!now.engine_onda.n && !now.engine_both.n)
    return;
  seen(now.used, text("%s/system.onda", now.onda_own), 1); // the only own file that it reads
  seen(now.used, language_program(), 1);
  translate_part(now.engine_onda, now.engine, ENGINE_C);
  translate_part(now.engine_both, text("%s/both", now.engine), BOTH_C);
}
// The names of those that are translated together: for both engines, or the others.
static Names engine_part(int both) {
  return list_dir(both ? text("%s/both", now.engine) : now.engine, is_onda);
}

static int no_space(const char *said) { return strstr(said, strerror(ENOSPC)) != 0; }

// full: cc found no more space; by_onda: what it refuses is not the film's.
static _Noreturn void not_compiled(int full, int by_onda) {
  if (full || (by_onda && disk_is_full()))
    fail(FAILED, "the disk is full");
  if (by_onda)
    fail(FAILED, "Onda's compiler took the film, but cc refuses the C that it wrote, %s. "
                 IS_ONDAS_FAULT, shown(FROM_ONDA));
  fail(FAILED, "the film did not compile");
}

static void stop_if_refused(Source *u, int n) {
  int full = 0;
  if (all_good(u, n))
    return;
  for (int i = 0; i < n; i++)
    full |= u[i].status && no_space(u[i].said);
  for (int i = 0; i < n && !full; i++)
    if (u[i].glue && u[i].status)
      fail(FAILED, "cc refuses the C made of the engine's files in Onda, " MADE "/%s. "
                   IS_ONDAS_FAULT,
           ends_with(u[i].source, "/both.c") ? BOTH_C : ENGINE_C);
  int by_onda = 0;
  for (int i = 0; i < n; i++)
    by_onda |= u[i].onda && u[i].status;
  not_compiled(full, by_onda);
}

// Film and engine as text for the graphics chip. Returns why it cannot be, or 0.
static char *cross(Source *film, int n) {
#ifdef __APPLE__
  Names files = {need(sizeof(char *) * n), n};
  for (int i = 0; i < n; i++)
    files.v[i] = film[i].source;
  Bridge b = bridge(files, now.onda.n > 0, now.engine, now.onda_own, now.engine_both.n ? MADE : 0);
  if (b.reason)
    return b.reason;
  make_dir(MADE);
  write_whole(MADE "/chip.metal", b.metal); // for whoever looks for a fault
  write_whole(MADE "/chip-text.c", b.glue);
  for (int i = 0; i < n; i++)
    if (b.film[i]) {
      make_dir(MADE "/film.d");
      film[i].source = text(MADE "/film.d/%s", film[i].onda ? ONDA_C : film[i].source);
      film[i].made = 1;
      write_whole(film[i].source, b.film[i]);
    }
#else // never asked: see no_chip_here
  (void)film, (void)n;
#endif
  return 0;
}

// The line with the first error; without one, the first line.
static char *error_line(char *said) {
  char *line = strstr(said, "error:");
  while (line && line > said && line[-1] != '\n')
    line--;
  if (!line)
    line = said + strspn(said, "\n");
  line[strcspn(line, "\n")] = 0;
  return line;
}

// Compiles all there is. *reason: why the program will not have the graphics chip in it.
// *good: 0 if a file changed meanwhile.
static Source *compiled(int chip, int *n, char **reason, int *good) {
  static char *from_onda[] = {ONDA_C};
  Names film = now.onda.n ? (Names){from_onda, 1} : list_dir(".", is_c);
  Names own = list_dir(now.engine, is_c);
  Names objc = chip ? list_dir(now.engine, is_chip_code) : (Names){0, 0};
  const char *engine = text("%s/", now.engine);
  Source *u = need(sizeof *u * (film.n + own.n + objc.n + 2));
  *n = 0;
  add_units(u, n, film, now.onda.n ? MADE "/" : "", "film");
  add_units(u, n, own, engine, "engine");
  u->onda = now.onda.n > 0;
  for (int i = film.n; i < *n; i++)
    u[i].glue = (now.engine_onda.n && ends_with(u[i].source, "/glue.c")) ||
                (now.engine_both.n && ends_with(u[i].source, "/both.c"));
  if (now.onda.n && now.once)
    u[(*n)++] = (Source){.source = FROM_ONDA, .label = "film/once.c", .onda = 1, .once = 1};
  for (int i = 0; i < *n; i++) // the bridge reads them, too
    if (!u[i].onda)            // for that translate_film() has named the sources
      seen(now.used, u[i].source, 1);
  if (chip) {
    seen(now.used, text("%schip.metal", engine), 1);
    if ((u->onda && (*reason = chip_refusal(FROM_ONDA))) || (*reason = cross(u, film.n)))
      chip = 0;
  }
  if (chip) {
    add_units(u, n, objc, engine, "engine");
    u[(*n)++] = (Source){.source = MADE "/chip-text.c", .label = "made/chip-text.c"};
  }
  *good = compile_all(u, *n, chip);
  return u;
}

// A safety net: what onda makes for the chip, or the engine's part for it, does not compile here.
// Returns the reason, or 0.
static char *chip_code_fault(Source *u, int n) {
  for (int i = 0; i < n; i++) {
    int engines = ends_with(u[i].source, ".m"), ours = ends_with(u[i].source, "/chip-text.c");
    if (!u[i].status || !(engines || ours || u[i].made || u[i].onda))
      continue;
    char *limit = ours && u[i].said ? strstr(u[i].said, "the film's variable ") : 0;
    if (limit) // write_limit() in bridge.c
      return text("%.*s", (int)strcspn(limit, "\"\n"), limit);
    return text("%s does not compile: %s",
                engines ? "the engine's part for it" : "what onda makes of the film for it",
                u[i].crash ? u[i].crash : error_line(u[i].said));
  }
  return 0;
}

// With the names of all files that are compiled. onda: those of a film in Onda.
static uint64_t setup_of_build(int chip, Names onda) {
  uint64_t h = hash_text(now.setup, chip ? "chip" : "");
  if (now.film)
    h = hash_number(h, now.film);
  h = hash_names(hash_names(h, list_dir(".", is_c)), list_dir(now.engine, is_c));
  if (onda.n)
    h = hash_names(hash_names(hash_names(hash_number(h, FILM_RATE), onda), library_files()),
                   list_dir(now.onda_own, is_onda_own));
  for (int both = 0; both < 2; both++) {
    Names l = engine_part(both);
    if (l.n)
      h = hash_names(hash_number(h, both), l);
  }
  return hash_names(h, chip ? list_dir(now.engine, is_chip_code) : (Names){0, 0});
}

// A film that cannot have the chip gets the plain program, byte for byte that of a build without
// it, and the reason in no-chip.txt. If the fault is in the film's own C after all, the plain build
// finds it, too, and says so. 0: a file changed meanwhile.
static int build_in(const char *part, int chip, uint64_t setup, Notes *notes) {
  char *reason = 0, *fault = 0, *said, *program = text("%s/film", part);
  int n, good;
  if (!now.onda.n && !list_dir(".", is_c).n)
    fail(FAILED, "there is no .c file and no .onda file in %s, so there is no film", WORKSPACE);
  fprintf(stderr, "building the film\n");
  make_dir(part);
  remove_all(MADE);
  if (now.onda.n && !translate_film())
    return 0;
  translate_engine();
  Source *u = compiled(chip, &n, &reason, &good);
  chip = chip && !reason;
  if (chip)
    fault = chip_code_fault(u, n);
  if (!fault)
    stop_if_refused(u, n);
  if (!good)
    return 0;
  if (chip && !fault && (said = link_all(u, n, program, 1)))
    fault = text("the program with it cannot be put together: %.*s", (int)strcspn(said, "\n"),
                 said);
  if (fault) {
    u = compiled(chip = 0, &n, &reason, &good);
    reason = fault;
    stop_if_refused(u, n);
    if (!good)
      return 0;
  }
  if (!chip && (said = link_all(u, n, program, 0))) {
    fputs(said, stderr);
    if (u->onda || no_space(said))
      not_compiled(no_space(said), u->onda);
    complain("the film did not compile");
    if (strstr(said, "\"_film\"") || strstr(said, "to `film'")) // Apple's words, GNU's words
      complain("some .c file must define \"const Film film\"");
    if (strstr(said, "duplicate symbol") || strstr(said, "multiple definition")) // the same two
      complain("two files, or the film and the engine, have something of the same name. "
               "Write static before it");
    end_failed();
  }
  if (now.film && rename(MADE "/" NUMBERS_H, text("%s/" NUMBERS_H, part)))
    fail(FAILED, "cannot write %s: %s", shown(part), strerror(errno));
  for (int i = 0; i < n; i++)
    if (!u[i].stored) // of no use to a later build
      remove(u[i].object);
  if (reason)
    write_whole(text("%s/no-chip.txt", part), reason);
  // for whoever looks for a fault
  if ((now.onda.n && rename(FROM_ONDA, text("%s/" ONDA_C, part))) ||
      (now.engine_onda.n && rename(MADE "/" ENGINE_C, text("%s/" ENGINE_C, part))) ||
      (now.engine_both.n && rename(MADE "/" BOTH_C, text("%s/" BOTH_C, part))))
    fail(FAILED, "cannot write %s: %s", shown(part), strerror(errno));
  if (chip) {
    static const char *const made[] = {"chip.metal", "chip-text.c", "film.d"};
    for (int i = 0; i < 3; i++)
      if (rename(text(MADE "/%s", made[i]), text("%s/%s", part, made[i])) && errno != ENOENT)
        fail(FAILED, "cannot write %s: %s", shown(part), strerror(errno));
  }
  remove_all(MADE);

  Names files = {need(sizeof *files.v * now.used->n), 0};
  for (int i = 0; i < now.used->n; i++)
    files.v[files.n++] = now.used->v[i]->path;
  now.after = need(sizeof *now.after); // the linker took its time
  int s = all_steady(files);
  *notes = notes_of(setup, now.program, "", files);
  now.unknown |= s != STEADY;
  return s != CHANGED;
}

static char *finished_build(uint64_t setup) { // of the files as they are, or 0
  Names l = list_dir(BUILDS, visible);
  for (int i = 0; i < l.n; i++) {
    char *dir = text(BUILDS "/%s", l.v[i]);
    if (!ends_with(dir, ".part") && !access(text("%s/film", dir), X_OK) &&
        still_true(read_notes(text("%s/made-from.txt", dir)), setup))
      return dir;
  }
  return 0;
}

// The folder of the build, made if it is not there, and held. Called with the build lock held.
// 0: the film is not the one of now.film any more, and trying again would not bring that back.
static char *built(int chip) {
  char *dir;
  Files *known = 0;
  for (;;) {
    Notes notes;
    now.onda = onda_files();
    now.engine_onda = engine_part(0);
    now.engine_both = engine_part(1);
    uint64_t setup = setup_of_build(chip, now.onda);
    now.before = need(sizeof *now.before);
    for (int i = 0; known && i < known->n; i++) // what the last round found out
      if (!starts_with(known->v[i]->path, MADE))
        look(now.before, known->v[i]->path);
    if ((dir = finished_build(setup)))
      break;
    char *part = text(BUILDS "/%d.part", getpid());
    make_dir(STORE);
    remove_all(part);
    now.used = need(sizeof *now.used);
    now.unknown = 0;
    look(now.before, "./");
    look(now.before, text("%s/", now.engine));
    now.early = now.before->read;
    now.began = disk_time();
    // Code saved while cc was at work must not end up beside notes of the code before.
    if (!build_in(part, chip, setup, &notes) || setup != setup_of_build(chip, onda_files())) {
      remove_all(part);
      if (now.is_other)
        return 0;
      known = now.after;
      continue;
    }
    uint64_t key = hash_text(HASH_START, as_text(notes));
    if (now.unknown) // cannot be found again, and is not in the way of one that can
      key = hash_number(key, getpid());
    else
      write_notes(text("%s/made-from.txt", part), notes);
    dir = text(BUILDS "/%s%016llx", now.film ? NUMBERS : text("%s-", engine_name[chip]),
               (unsigned long long)key);
    remove_all(dir);
    if (rename(part, dir))
      fail(FAILED, "cannot write %s: %s", shown(dir), strerror(errno));
    break;
  }
  hold(dir);
  if (!now.film)
    note_version(dir, chip);
  remove_unused(chip);
  return dir;
}

static const char *build_of(const char *program) { return strrchr(folder_of(program), '/') + 1; }
static int is_for_chip(const char *name) { return starts_with(name, text("%s-", engine_name[ENGINE_METAL])); }

static Version version_from(const char *dir, const char *program) { // dir: perhaps in another film's folder
  Notes old = read_notes(text("%s/made-from.txt", dir));
  Notes new = read_notes(text("%s/made-from.txt", folder_of(program)));
  Version is = {.program = text("%s/film", dir)};
  struct stat st = {0};
  if (old.n <= READ || new.n <= READ)
    return is;
  is.changed = changed_files(old, new, &is.is_onda_changed);
  is.is_same = same_code(old, new);
  is.is_known = 1;
  stat(text("%s/made-from.txt", dir), &st);
  is.made = st.st_mtime;
  return is;
}
Version version_before(const char *program) {
  int lock = take_lock(".onda/build.lock", 1), chip = is_for_chip(build_of(program));
  Versions all = read_versions(chip);
  Version is = {.program = 0};
  int which = *all.v[KEPT] ? KEPT : BEFORE;
  if (*all.v[which] && !strcmp(all.v[NOW], build_of(program))) {
    char *dir = text(KEEP "/%s", all.v[which]);
    hold(dir);
    is = version_from(dir, program);
    is.is_kept = which == KEPT;
  }
  close(lock);
  return is;
}
Version version_of(const char *other, const char *program) {
  hold(folder_of(other)); // since the command that built it has ended, another one may have removed it
  if (access(other, X_OK))
    fail(FAILED, "the film in %s was built anew just now. Try again", folder_of(other));
  return version_from(folder_of(other), program);
}
int keep_version(const char *program) {
  int lock = take_lock(".onda/build.lock", 1), chip = is_for_chip(build_of(program));
  Versions all = read_versions(chip);
  int is_known = !strcmp(all.v[NOW], build_of(program));
  if (is_known) {
    all.v[KEPT] = all.v[NOW];
    write_versions(chip, all);
    remove_old_versions(chip, all);
  }
  close(lock);
  return is_known;
}

// Asks the film program, every time, for the answer can change with the system. 0: it can draw.
// If macOS stopped the chip just then, that is no answer: it is asked again after two seconds.
static char *check_chip(const char *program) {
  FILE *f;
  int status;
  for (int again = 3;; again--) {
    f = scratch_file();
    status = run((char *[]){(char *)program, "-chip", "-check", 0}, fileno(f), fileno(f));
    if (!is_passing(status) || !again)
      break;
    fclose(f);
    for (int i = 0; i < 40; i++)
      nap();
  }
  if (!status) {
    fclose(f);
    return 0;
  }
  char *line = error_line(contents(f)); // of what may be a long complaint of the chip's compiler
  if (!strncmp(line, "film: ", 6))
    line += 6;
  return *line ? line : text("its check %s", how_it_ended(status));
}

// What -mcpu=native means here: a program built for another processor may die on this one.
static uint64_t hash_processor(uint64_t h) {
#ifdef __APPLE__
  char name[256] = "";
  size_t size = sizeof name - 1;
  sysctlbyname("machdep.cpu.brand_string", name, &size, 0, 0);
  return hash_text(h, name);
#else
  static const char *const told[] = {"model name", "flags", // x86
                                     "CPU implementer", "CPU variant", "CPU part", "Features"};
  FILE *f = fopen("/proc/cpuinfo", "re"); // not read_file(): its size is said to be 0
  char *line = 0;
  size_t room = 0;
  while (f && getline(&line, &room, f) > 1) // the first processor ends with an empty line
    for (size_t i = 0; i < sizeof told / sizeof *told; i++)
      if (starts_with(line, told[i]))
        h = hash_text(h, line);
  free(line);
  if (f)
    fclose(f);
  return h;
#endif
}

static uint64_t hash_setup(const char *version) {
  // what cc and the linker ask for besides
  static const char *const settings[] = {"CPATH", "C_INCLUDE_PATH", "OBJC_INCLUDE_PATH", "SDKROOT",
                                         "DEVELOPER_DIR", "MACOSX_DEPLOYMENT_TARGET",
                                         "COMPILER_PATH", "GCC_EXEC_PREFIX", "LIBRARY_PATH"};
  uint64_t h = hash_text(HASH_START, version);
  for (int i = 0; i < FLAGS; i++)
    h = hash_text(h, flags[i]);
  for (size_t i = 0; i < sizeof settings / sizeof *settings; i++)
    h = hash_text(h, getenv(settings[i]) ? getenv(settings[i]) : "");
  return hash_text(hash_processor(h), now.engine);
}

static int prepare_build(int chip, const char **reason) { // 1: with the chip, which can be tried
  char *engine = text("%s/engine", ROOT), *version = tool_version("cc", "--version");
  if (access(text("%s/onda.h", engine), R_OK))
    fail(WRONG_USE, "there is no engine at %s. Set ONDA_HOME to the folder of Onda", engine);
  *reason = chip ? no_chip_here(engine) : 0;
  make_dir(".onda");
  make_dir(BUILDS);
  now.engine = engine;
  now.onda_own = own_folder();
  now.setup = hash_setup(version);
  return chip && !*reason;
}

uint64_t setup_here(void) {
  const char *reason;
  prepare_build(0, &reason);
  return now.setup;
}

char *build_film(int chip, char **no_chip) {
  const char *reason;
  chip = prepare_build(chip, &reason);
  int lock = take_lock(".onda/build.lock", 1);
  char *dir = built(chip);
  if (chip && no_chip && !(reason = read_file(text("%s/no-chip.txt", dir), 0)) &&
      (reason = check_chip(text("%s/film", dir))))
    dir = built(0); // the pieces of the C engine are then of use
  if (no_chip)
    *no_chip = reason ? text("%s", reason) : 0;
  close(lock);
  return text("%s/film", dir);
}

static int same_text(const char *a, const char *b) {
  char *x = read_file(a, 0), *y = read_file(b, 0);
  return x && y && !strcmp(x, y);
}

char *build_with_numbers(char *program, char **files, char **list, char **built_with) {
  // left behind, it goes with the next build
  char *folder = text(BUILDS "/look-%d.part", getpid()), *dir = program ? folder_of(program) : 0;
  int looks = program != 0;
  now.onda = onda_files();
  if (!now.onda.n)
    return 0;
  make_dir(".onda");
  make_dir(BUILDS);
  make_dir(folder);
  int in_use = open(folder, O_RDONLY | O_CLOEXEC); // else another build takes it for left behind
  if (in_use < 0 || flock(in_use, LOCK_SH))
    fail(FAILED, "cannot lock %s: %s", shown(folder), strerror(errno));
  translate(now.onda, folder, 1);
  *files = read_file(text("%s/files.txt", folder), 0);
  *list = read_file(text("%s/numbers.txt", folder), 0);
  now.film = hash_film(folder);
  // Only the C is compared: looking at all that a build is made of takes too long.
  if (looks && !same_text(text("%s/" ONDA_C, dir), text("%s/" ONDA_C, folder)))
    program = 0;
  remove_all(folder);
  close(in_use);
  const char *no_chip;
  if (!looks && prepare_build(1, &no_chip)) {
    // The caller goes on for as long as the window likes: the lock must not stay with it.
    int lock = take_lock(".onda/build.lock", 1);
    dir = built(1);
    program = dir ? text("%s/film", dir) : 0;
    if (dir && (!access(text("%s/no-chip.txt", dir), F_OK) || check_chip(program)))
      program = 0;
    close(lock);
  }
  *built_with = program ? read_file(text("%s/" NUMBERS_H, dir), 0) : 0;
  return *files && *list && *built_with ? program : 0;
}
