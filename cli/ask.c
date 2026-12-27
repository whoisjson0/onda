// ask.c: onda ask: a small program of the film and the engine that draws nothing. The compiler puts
// the question into the film (language/compiler/ask.onda), the engine sets the moments
// (engine/main.c, -ask), and ask.onda shows what comes back.
//
// It has a folder of its own, .onda/ask, in which no build looks: engine-KEY holds the engine's
// objects, made at the first question and again for another Onda or cc. What is made of a question
// goes with it.
#include "cli.h"
#include <errno.h>
#include <signal.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

#define ASK ".onda/ask"

static char *folder_now; // of this question

static void clean_up(void) {
  if (folder_now)
    remove_all(folder_now);
}

static int any(const char *name) { return *name != '.'; }
static int is_engine(const char *name) { return !strncmp(name, "engine-", 7); }
static int is_object(const char *name) { return ends_with(name, ".o"); }
static int is_deserted(const char *name) { // question-PID or objects-PID of a process that is gone
  const char *dash = strchr(name, '-');
  int pid = dash && !is_engine(name) ? atoi(dash + 1) : 0;
  return pid > 0 && kill(pid, 0) && errno == ESRCH;
}

static uint64_t hash_files(uint64_t h, const char *folder, int (*wanted)(const char *)) {
  Names l = list_dir(folder, wanted);
  for (int i = 0; i < l.n; i++) {
    size_t n = 0;
    char *all = read_file(text("%s/%s", folder, l.v[i]), &n);
    h = hash_bytes(hash_number(hash_text(h, l.v[i]), (long long)n), all ? all : "", all ? n : 0);
    free(all);
  }
  return h;
}

static char **with(char *const *some, char *const *more) {
  int n = 0, k = 0;
  while (some[n])
    n++;
  while (more[k])
    k++;
  char **all = need(sizeof *all * (n + k + 1));
  memcpy(all, some, sizeof *all * n);
  memcpy(all + n, more, sizeof *all * k);
  return all;
}

static void translate_part(const char *folder, const char *c) {
  Names l = list_dir(folder, is_onda);
  for (int i = 0; i < l.n; i++)
    l.v[i] = text("%s/%s", folder, l.v[i]);
  if (l.n)
    translate_system(l, c);
}

// -O2 and no optimizing across files: the engine only has to follow the camera, and is linked in no
// time.
static void compile_engine(const char *engine, const char *into) {
  char *const common[] = {"-O2", "-fno-lto", "-w", "-I", (char *)engine,
                          "-DONDA_ENGINE", "-isystem", (char *)into, "-isystem", own_folder(), 0};
  char **flags = with(common, onda_casts);
  Names l = list_dir(engine, is_c);
  FILE **said = need(sizeof *said * (l.n + 1));
  pid_t *pids = need(sizeof *pids * (l.n + 1));
  int cores = fast_cores(), next = 0, live = 0, status;
  translate_part(engine, text("%s/engine-onda.c", into));
  translate_part(text("%s/both", engine), text("%s/both-onda.c", into));
  while (next < l.n || live) {
    while (next < l.n && live < cores) {
      char *const own[] = {"-c", text("%s/%s", engine, l.v[next]), "-o",
                           text("%s/%s.o", into, l.v[next]), 0};
      said[next] = scratch_file();
      pids[next] = start(cc_with(with(flags, own)), -1, fileno(said[next]), fileno(said[next]));
      next++, live++;
    }
    pid_t p = wait_child(&status);
    live--;
    for (int i = 0; i < next; i++)
      if (pids[i] == p && status) {
        char *words = contents(said[i]);
        crashed(status, words);
        fputs(words, stderr);
        fail(FAILED, disk_is_full() ? "the disk is full" : "the engine did not compile");
      }
  }
}

// The folder with the objects. Whoever comes while they are made waits.
static char *engine_objects(void) {
  char *engine = text("%s/engine", ROOT);
  uint64_t h = hash_number(setup_here(), 1); // 1: the flags in compile_engine()
  h = hash_files(hash_files(h, engine, any), text("%s/both", engine), any);
  h = hash_files(h, own_folder(), any);
  char *folder = text(ASK "/engine-%016llx", (unsigned long long)h);
  if (!access(folder, F_OK))
    return folder;
  int lock = take_lock(ASK "/lock", 1);
  if (access(folder, F_OK)) {
    char *part = text(ASK "/objects-%d", getpid());
    Names old = list_dir(ASK, is_engine);
    fprintf(stderr, "making the engine ready for questions, only this once\n");
    make_dir(part);
    compile_engine(engine, part);
    for (int i = 0; i < old.n; i++) // of an older Onda
      remove_all(text(ASK "/%s", old.v[i]));
    if (put_in_place(part, folder))
      fail(FAILED, "cannot write %s", shown(folder));
  }
  close(lock);
  return folder;
}

static char *build_answer(const char *objects) { // the program
  char *engine = text("%s/engine", ROOT), *program = text("%s/film", folder_now), *crash;
  char *film_c = text("%s/film.c", folder_now), *once_o = text("%s/once.o", folder_now);
  char *const common[] = {"-w", "-I", engine, "-I", own_folder(), film_c, 0};
  char *const once[] = {"-c", "-o", once_o, 0}, *const cc[] = {"cc", 0};
  char *const other[] = {once_o, "-DONDA_ONCE=1", 0};
  // once.o has flags of its own (exact): the last -O would count
  char *const into[] = {"-O1", "-fno-lto", "-o", program, 0};
  char **flags = with(common, onda_casts), *said = "";
  Names l = list_dir(objects, is_object);
  for (int i = 0; i < l.n; i++)
    l.v[i] = text("%s/%s", objects, l.v[i]);
  char **files = need(sizeof *files * (l.n + 2));
  memcpy(files, l.v, sizeof *files * l.n);
  files[l.n] = "-lm";
  files = with(into, files);
  int status = 0;
  if (works_out_once(film_c)) { // as in every build, or a fall ends elsewhere than in the film
    FILE *f = scratch_file();
    status = run(with(with(cc, exact), with(flags, once)), fileno(f), fileno(f));
    said = contents(f);
    files = with(other, files);
  }
  if (!status) {
    FILE *f = scratch_file();
    status = run(cc_with(with(flags, files)), fileno(f), fileno(f));
    said = contents(f);
  }
  if (!status)
    return program;
  crash = crashed(status, said);
  fputs(said, stderr);
  if (disk_is_full())
    fail(FAILED, "the disk is full");
  fail(FAILED, "Onda's compiler took the question, but cc %s. "
               "This is a fault of Onda, not of the film",
       crash ? "crashed over it" : "refuses the C that it wrote");
}

static char **words_of(char *line) { // SHOT:PICTURE of each line up to the empty one
  int n = 0;
  char **all = need(sizeof *all * (strlen(line) / 4 + 2));
  while (*line && *line != '\n') {
    all[n++] = text("%.*s", (int)strcspn(line, " \n"), line);
    line += strcspn(line, "\n");
    line += *line == '\n';
  }
  return all;
}

void ask(Request r, const char *question) {
  Names files = onda_files(), left;
  if (!files.n)
    fail(WRONG_USE, "onda ask is for films written in Onda, and this one is not. "
                    "In C a line with printf says it");
  make_dir(".onda");
  make_dir(ASK);
  left = list_dir(ASK, is_deserted);
  for (int i = 0; i < left.n; i++)
    remove_all(text(ASK "/%s", left.v[i]));
  folder_now = text(ASK "/question-%d", getpid());
  atexit(clean_up);
  make_dir(folder_now);
  char *const more[] = {folder_now, (char *)question, text("%lld", r.since), text("%lld", r.until),
                        text("%d", r.every), 0};
  translate_question(files, more);
  char *moments = read_file(text("%s/moments", folder_now), 0);
  if (!moments)
    fail(FAILED, "the compiler for Onda has not said which pictures are meant. "
                 "This is a fault of Onda, not of the film");
  char *pictures = moments + strcspn(moments, "\n"), *answers = "";
  pictures += *pictures == '\n';
  int status = 0;
  if (*pictures) {
    char *program = build_answer(engine_objects());
    char *const first[] = {program, text("%d", drawn(r.set.w, r.set.quality)),
                           text("%d", drawn(r.set.h, r.set.quality)), "4", "-ask",
                           text("%d", r.set.fps), 0};
    answers = output_of(with(first, words_of(pictures)), &status);
  }
  show_answers(r, moments, answers);
  if (status)
    fail(FAILED, "the film %s", WIFSIGNALED(status) ? how_it_ended(status) : "stopped there");
}
