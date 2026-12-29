// glue.c: where the command's C and its Onda meet. What the .onda files here ask for (outside.onda), and
// what the C files call of them, by the names in cli.h.
//
// bin/onda-language makes cli-onda.c of the .onda files. It is compiled together with this file, which so
// knows its types: Str, L_Str, S_Shot.
#include "cli.h"
#define add add_vectors // the C from Onda has an add() for vectors
#include "../build/cli/cli-onda.c"
#undef add
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <signal.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/un.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

static Str as_text(const char *s) { // a text of its own for Onda, which gives it back
  size_t n = strlen(s);
  return (Str){memcpy(need(n + 1), s, n), (int)n, (int)n + 1};
}
static L_Str as_list(Names l) {
  L_Str all = {need(sizeof(Str) * (l.n + 1)), l.n, l.n + 1};
  for (int i = 0; i < l.n; i++)
    ((Str *)all.p)[i] = as_text(l.v[i]);
  return all;
}
static char *as_c(Str s) { return text("%.*s", s.n, s.n ? s.p : ""); }

Str part(Str s, int from, int end) {
  int n = end - from;
  char *p = need((size_t)n + 1);
  memcpy(p, n ? s.p + from : "", n);
  p[n] = 0;
  return (Str){p, n, n + 1};
}

void say(Str line) { printf("%.*s\n", line.n, line.n ? line.p : ""); }
bool is_terminal(void) { return isatty(STDOUT_FILENO); }
void warn(Str line) { complain("%s", as_c(line)); }
void give_up(Str why) { fail(FAILED, "%s", as_c(why)); }
void show_lines(Str lines) { fputs(as_c(lines), stderr); }

// ---- the system. What fails gives the reason
static R_nothing done_if(int good) {
  return good ? (R_nothing){.ok = 1} : (R_nothing){.why = as_text(strerror(errno))};
}
static R_Str text_or_reason(char *s) { // s: from malloc, or 0
  R_Str r = s ? (R_Str){.ok = 1, .v = as_text(s)} : (R_Str){.why = as_text(strerror(errno))};
  free(s);
  return r;
}
void wrong_use(Str why) { fail(WRONG_USE, "%s", as_c(why)); }
Str environment(Str name) {
  const char *s = getenv(as_c(name));
  return as_text(s ? s : "");
}
void set_environment(Str name, Str value) { setenv(as_c(name), as_c(value), 1); }
R_Str real_path(Str path) { return text_or_reason(realpath(as_c(path), 0)); }
R_Str own_file(void) { return text_or_reason(realpath(own_path(), 0)); }
R_Str current_folder(void) { return text_or_reason(getcwd(0, 0)); }
R_nothing enter_folder(Str path) { return done_if(!chdir(as_c(path))); }
bool is_file(Str path) {
  struct stat st;
  return !stat(as_c(path), &st) && S_ISREG(st.st_mode);
}
static bool has_kind(Str path, mode_t kind) { // links are not followed
  struct stat st;
  return !lstat(as_c(path), &st) && (st.st_mode & S_IFMT) == kind;
}
bool is_folder(Str path) { return has_kind(path, S_IFDIR); }
bool is_plain_file(Str path) { return has_kind(path, S_IFREG); }
bool is_there(Str path) {
  struct stat st;
  return !lstat(as_c(path), &st);
}
R_Str read_whole(Str path) { return text_or_reason(read_file(as_c(path), 0)); }
R_nothing write_new(Str path, Str content) {
  return done_if(!write_file(as_c(path), content.n ? content.p : "", content.n));
}
R_nothing copy_file(Str from, Str to) { // of any bytes
  size_t n;
  char *all = read_file(as_c(from), &n);
  R_nothing r = done_if(all && !write_file(as_c(to), all, n));
  free(all);
  return r;
}
R_Str new_folder(void) {
  char *name = text(".onda-new-XXXXXX");
  return text_or_reason(mkdtemp(name));
}
R_nothing make_link(Str to, Str path) { return done_if(!symlink(as_c(to), as_c(path))); }
R_nothing open_up(Str folder) { return done_if(!open_to_others(as_c(folder))); }
R_nothing rename_new(Str from, Str to) { return done_if(!rename_new_path(as_c(from), as_c(to))); }
void remove_folder(Str path) { remove_all(as_c(path)); }
int own_number(void) { return getpid(); }
int64_t size_of(Str path) {
  struct stat st;
  if (stat(as_c(path), &st))
    fail(FAILED, "cannot read %s: %s", shown(as_c(path)), strerror(errno));
  return st.st_size;
}
R_L_uint8_t read_bytes(Str path) {
  size_t n;
  char *s = read_file(as_c(path), &n);
  if (!s || n > INT32_MAX)
    return (R_L_uint8_t){.why = as_text(s ? "it is larger than 2 GB" : strerror(errno))};
  return (R_L_uint8_t){.ok = 1, .v = {(uint8_t *)s, (int)n, (int)n}};
}
void delete_file(Str path) { unlink(as_c(path)); }
void will_make(Str path) { promise(as_c(path)); }
void put_there(Str part, Str final) { place(as_c(part), as_c(final)); }
void begin_long(Str doing) { begin_work(as_c(doing)); }
void end_long(void) { end_work(); }
bool is_mac(void) {
#ifdef __APPLE__
  return true;
#else
  return false;
#endif
}

// ---- workspace.onda, for the files that are still C
char *ROOT, *WORKSPACE;
int FILM_RATE;
static char *came_from;
static Settings settings;
static const char *asked_words, *asked_picture_name;

const char *const quality_name[] = {"draft", "normal", "high", 0};
const char *const engine_name[] = {"c", "metal", 0};
const char *const encoder_name[] = {"x264", "hevc", 0};
const char *const language_name[] = {"c", "onda", 0};
const char SIZE_HELP[] = "480p, 720p, 1080p, 4k or WIDTHxHEIGHT, both even, from 16 to 12288";
const char QUALITY_HELP[] = "draft, normal or high";
const char ENGINE_HELP[] = "c or metal";
const char ENCODER_HELP[] = "x264 or hevc";
const char LANGUAGE_HELP[] = "c or onda";
int parse_name(const char *const *names, const char *s) {
  for (int i = 0; names[i]; i++)
    if (!strcmp(s, names[i]))
      return i;
  return -1;
}

Str asked_text(void) { return as_text(asked_words); }
Str asked_name(void) { return as_text(asked_picture_name); }
void give_shared(Str root, Str workspace, Str from) {
  ROOT = as_c(root);
  WORKSPACE = workspace.n ? as_c(workspace) : 0;
  came_from = as_c(from);
}
void give_settings(S_Settings s) {
  settings = (Settings){as_c(s.title), s.w, s.h, s.fps, s.quality, s.engine, s.encoder};
}
void find_root(void) {
  find_onda();
  give_folders();
}
void enter_workspace(Settings *s) {
  enter();
  give_folders();
  give_conf();
  *s = settings;
  FILM_RATE = s->fps;
}
int parse_size(const char *s, int *w, int *h) {
  asked_words = s;
  S_Size size = asked_size();
  *w = size.w;
  *h = size.h;
  return size.w > 0;
}
void help(const char *command) {
  asked_words = command;
  if (*command)
    tell_command();
  else
    tell_help();
}
void guide(const char *page) {
  asked_words = page;
  tell_guide();
}
void new_library(const char *name) {
  asked_words = name;
  make_library();
}
void add(const char *libraries, int is_replaced, int is_cut, const char *name) {
  asked_words = libraries;
  asked_picture_name = name;
  add_library(is_replaced, is_cut);
}
void new_workspace(const char *title, int language) {
  asked_words = title;
  make_workspace(language == IN_ONDA);
}
char *shown(const char *path) {
  if (!WORKSPACE || !strcmp(WORKSPACE, came_from))
    return text("%s", path);
  return text("%s/%s", WORKSPACE, path);
}

// ---- what was asked for
const char LIMIT_HELP[] = "a size such as 10MB, 9.5MB or 8MiB";
static Request request;
static long long limit;
static char *limit_name;
static Span span;

void give_limit(int64_t bytes, Str name) {
  limit = bytes;
  limit_name = as_c(name);
}
long long parse_limit(const char *s, char **name) {
  asked_words = s;
  limit = 0;
  read_limit();
  *name = limit_name;
  return limit;
}
S_Request asked(void) {
  const Request *r = &request;
  const Settings *s = &r->set;
  return (S_Request){
      .set = {as_text(s->title ? s->title : ""), s->w, s->h, s->fps, s->quality, s->engine, s->encoder},
      .stage = r->pass, .jobs = r->jobs, .from = r->from, .to = r->to,
      .program = as_text(r->program ? r->program : ""),
      .limit = {r->fit, as_text(r->fit_name ? r->fit_name : "")},
      .since = r->since, .until = r->until, .all_jumps = r->all_jumps,
      .every = r->every, .crop = {r->crop[0], r->crop[1], r->crop[2], r->crop[3]}};
}
void render(Request r) {
  request = r;
  make_video();
}
static char *const *places;
static int n_places;
L_Str asked_places(void) {
  Str *all = need(sizeof *all * (n_places + 1));
  for (int i = 0; i < n_places; i++)
    all[i] = as_text(places[i]);
  return (L_Str){all, n_places, n_places + 1};
}
bool is_in_onda(void) { return onda_files().n > 0; }
void why(Request r, const char *name, long long microseconds) {
  request = r;
  asked_words = name;
  tell_why(microseconds);
}
void what(Request r, long long microseconds, char *const *at, int n) {
  request = r;
  places = at;
  n_places = n;
  tell_what(microseconds);
}
void layers(Request r, long long microseconds) {
  request = r;
  tell_layers(microseconds);
}
void still(Request r, long long microseconds) {
  request = r;
  make_still(microseconds);
}
void show_shots(Request r) {
  request = r;
  list_shots();
}
void sheet(Request r, int sized, int count) {
  request = r;
  make_whole_sheet(sized, count);
}
void gif(Request r, int sized, int rated) {
  request = r;
  make_gif(sized, rated);
}
static const char *moments_asked, *answers_got;
Str asked_moments(void) { return as_text(moments_asked); }
Str asked_answers(void) { return as_text(answers_got); }
void show_answers(Request r, const char *moments, const char *answers) {
  moments_asked = moments;
  answers_got = answers;
  tell_answers(r.set.fps, r.until > 0);
}
static S_Compare compared;
void compare(Request r, const char *with, long long microseconds, int is_moment, int sized) {
  request = r;
  compared = (S_Compare){as_text(with ? with : ""), microseconds, is_moment, sized};
  make_compare();
}
void mark_version(Request r) {
  request = r;
  keep_film();
}
S_Compare asked_compare(void) { return compared; }
static S_Earlier as_earlier(Version v) {
  char when[40] = "";
  time_t made = v.made, now = time(0);
  struct tm then = *localtime(&made), today = *localtime(&now);
  int is_today = then.tm_year == today.tm_year && then.tm_yday == today.tm_yday;
  strftime(when, sizeof when, is_today ? "%H:%M:%S today" : "%Y-%m-%d %H:%M:%S", &then);
  return (S_Earlier){as_text(v.program ? v.program : ""), as_text(when), as_list(v.changed),
                     v.is_kept, v.is_same, v.is_onda_changed, v.is_known};
}
S_Earlier version_before_now(Str program) { return as_earlier(version_before(as_c(program))); }
S_Earlier version_elsewhere(Str other, Str program) {
  return as_earlier(version_of(as_c(other), as_c(program)));
}
bool keep_this(Str program) { return keep_version(as_c(program)); }
void give_span(S_Span s, Str program) {
  span = (Span){s.first, s.end, as_c(s.range)};
  request.program = as_c(program);
}
Span open_span(Request *r) {
  request = *r;
  open_for_sound();
  r->program = request.program;
  return span;
}

// ---- pieces.onda, render.onda
static char **as_arguments(L_Str words) {
  char **v = need(sizeof *v * (words.n + 1));
  for (int i = 0; i < words.n; i++)
    v[i] = as_c(words.p[i]);
  return v;
}
R_nothing run_program(L_Str command) {
  int status = run_long(as_arguments(command));
  return status ? (R_nothing){.why = as_text(how_ffmpeg_ended(status))} : (R_nothing){.ok = 1};
}
S_Built built_film(bool chip, bool draws) {
  char *no_chip = 0, *program = build_film(chip, draws ? &no_chip : 0);
  return (S_Built){as_text(program), as_text(no_chip ? no_chip : "")};
}
R_Str output_from(L_Str command) {
  int status;
  char *all = output_of(as_arguments(command), &status);
  return status ? (R_Str){.why = as_text(how_it_ended(status))} : (R_Str){.ok = 1, .v = as_text(all)};
}
bool is_quiet(L_Str command) {
  FILE *said = scratch_file();
  int status = run(as_arguments(command), fileno(said), fileno(said));
  return !*contents(said) && !status;
}
Str ffmpeg_version(void) { return as_text(tool_version("ffmpeg", "-version")); }
Str sound_of(Str program, int engine, int fps) {
  char *wav = film_sound(as_c(program), &(Settings){.engine = engine, .fps = fps});
  return as_text(wav ? wav : "");
}
Str sound_part(int first, int end, int fps) { return as_text(sound_cut(&(Span){first, end, ""}, fps)); }
int start_pair(L_Str film, L_Str ffmpeg, Str log) {
  return start_two(as_arguments(film), as_arguments(ffmpeg), as_c(log));
}
int next_pair(void) { return next_two(); }
int64_t memory_of_pair(int pair) { return memory_of_two(pair); }
void end_pair(int pair) { end_two(pair); }
bool pair_may_again(int pair) { return two_may_again(pair); }
Str how_pair_went(int pair) {
  char *wrong = how_two_ended(pair);
  return as_text(wrong ? wrong : "");
}
int64_t memory(void) { return memory_size(); }
int seconds(void) { return (int)seconds_now(); }
void expect_silence(void) { alarm(SILENCE); }
void end_silence(void) { alarm(0); }
bool lock(Str path) { return take_lock(as_c(path), 0) >= 0; }
void make_folder(Str path) { make_dir(as_c(path)); }
R_nothing may_write_in(Str folder) { return done_if(!access(as_c(folder), W_OK | X_OK)); }
R_nothing move_there(Str part, Str final) { return done_if(!put_in_place(as_c(part), as_c(final))); }
void tell_log(Str path, Str all) { show_log(as_c(path), as_c(all)); }
bool is_left_file(Str name) { return is_left(as_c(name)); }
bool is_part_file(Str name) { return is_part(as_c(name)); }
bool is_disk_full(void) { return disk_is_full(); }
static int any(const char *name) { return name != 0; }
// macOS puts "._film.onda" beside film.onda where a disk or an archive cannot keep all it knows of a file
static int visible(const char *name) { return *name != '.'; }
L_Str names_in(Str folder) { return as_list(list_dir(as_c(folder), visible)); }
L_Str all_names_in(Str folder) { return as_list(list_dir(as_c(folder), any)); }
R_L_uint8_t read_at(Str path, int64_t from, int count) {
  uint8_t *p = need(count);
  int fd = open(as_c(path), O_RDONLY | O_CLOEXEC);
  ssize_t n = fd < 0 ? -1 : pread(fd, p, count, from);
  int e = errno;
  if (fd >= 0)
    close(fd);
  return n < 0 ? (R_L_uint8_t){.why = as_text(strerror(e))} : (R_L_uint8_t){.ok = 1, .v = {p, (int)n, count}};
}

// ---- pictures from film programs
typedef struct {
  pid_t pid; // 0: it has ended
  int status;
  int fd; // -1: all that it wrote is read
  char *log;
  uint8_t *picture;
  int size, got;
} Program;
static Program *programs;
static int n_programs, shown_last = -1; // whose picture Onda has just had

int start_film(L_Str command, int size) {
  programs = realloc(programs, sizeof *programs * (n_programs + 1));
  if (!programs)
    fail(FAILED, "out of memory");
  Program *p = &programs[n_programs];
  *p = (Program){.log = text(".onda/log/still-sheet-%d.%d.part.txt", n_programs, getpid()),
                 .size = size,
                 .picture = need(size)};
  int fd[2], log = open(p->log, O_WRONLY | O_CREAT | O_TRUNC | O_APPEND | O_CLOEXEC, 0666);
  if (log < 0)
    fail(FAILED, "cannot write %s: %s", shown(p->log), strerror(errno));
  open_pipe(fd);
  p->pid = start(as_arguments(command), -1, fd[1], log);
  p->fd = fd[0];
  close(fd[1]);
  close(log);
  return n_programs++;
}

static void wait_for_end(Program *p) {
  while (p->pid) {
    int status;
    pid_t ended = wait_child(&status);
    for (int i = 0; i < n_programs; i++)
      if (programs[i].pid == ended) {
        programs[i].pid = 0;
        programs[i].status = status;
      }
  }
}

static int read_some(Program *p) { // 1 once the picture is whole, or nothing more comes
  ssize_t n = read(p->fd, p->picture + p->got, p->size - p->got);
  if (n > 0)
    return (p->got += n) == p->size;
  if (n < 0 && (errno == EINTR || errno == EAGAIN))
    return 0;
  close(p->fd);
  p->fd = -1;
  p->got = 0; // of a picture that was cut short nothing is of use
  wait_for_end(p);
  return 1;
}

int64_t memory_of_film(int i) { return programs[i].pid ? memory_of(programs[i].pid) : 0; }
void end_film(int i) {
  if (programs[i].pid)
    kill(programs[i].pid, SIGKILL);
}

int next_picture(void) {
  struct pollfd *all = need(sizeof *all * n_programs);
  static long long began, told;
  long long now = seconds_now(), entered = now;
  if (!began)
    began = told = now;
  if (shown_last >= 0)
    programs[shown_last].got = 0;
  for (;;) {
    stop_if_wanted();
    for (int i = 0; i < n_programs; i++)
      all[i] = (struct pollfd){.fd = programs[i].fd, .events = POLLIN}; // poll passes over -1
    if (poll(all, n_programs, 100) > 0) // signals are let in above only
      for (int k = 1; k <= n_programs; k++) {
        int i = (shown_last + k) % n_programs;
        if (all[i].fd >= 0 && all[i].revents && read_some(&programs[i])) {
          free(all);
          return shown_last = i;
        }
      }
    now = seconds_now();
    if (now - told >= SILENCE) {
      printf("drawing for %d:%02d\n", (int)(now - began) / 60, (int)(now - began) % 60);
      told = now;
    }
    if (now != entered) {
      free(all);
      return shown_last = -1; // so that what has been read of a picture stays
    }
  }
}
L_uint8_t picture_of(int i) {
  return (L_uint8_t){programs[i].picture, programs[i].fd < 0 ? 0 : programs[i].size, PART_};
}
bool film_may_again(int i) { return is_passing(programs[i].status); }
Str how_it_went(int i) {
  int status = programs[i].status;
  return as_text(status ? text("the film %s", how_it_ended(status)) : "");
}
Str log_of(int i) {
  static const char all[] = ".onda/log/sheet.txt"; // what all of these programs have said, one after the other
  static int is_begun;
  char *said = log_end(programs[i].log, all);
  int to = open(all, O_WRONLY | O_CREAT | O_CLOEXEC | (is_begun ? O_APPEND : O_TRUNC), 0666);
  size_t n = 0;
  const char *whole = read_file(programs[i].log, &n);
  if (to < 0 || (n && write(to, whole, n) != (ssize_t)n))
    fail(FAILED, "cannot write %s: %s", shown(all), strerror(errno));
  close(to);
  is_begun = 1;
  unlink(programs[i].log);
  free(programs[i].picture);
  programs[i].picture = 0;
  return as_text(said);
}

void write_png(Str name, int w, int h, L_uint8_t points) {
  char *part = text("%s.%d.part.png", as_c(name), getpid());
  FILE *raw = scratch_file();
  if (fwrite(points.p, 1, points.n, raw) != (size_t)points.n || fflush(raw))
    fail(FAILED, "cannot write a temporary file: %s", strerror(errno));
  rewind(raw);
  int status;
  pid_t p = start((char *[]){"ffmpeg", "-v", "error", "-y", "-f", "rawvideo", "-pix_fmt", "rgb24", "-s",
                             text("%dx%d", w, h), "-i", "-", "-frames:v", "1", "-update", "1", part, 0},
                  fileno(raw), -1, -1);
  while (wait_child(&status) != p)
    ;
  fclose(raw);
  if (status) {
    unlink(part);
    fail(FAILED, "cannot make the picture: ffmpeg %s", how_ffmpeg_ended(status));
  }
  place(part, text("%s.png", as_c(name)));
}

// ---- live.onda: the window of onda play (cli/window.m, "onda live")
static S_Order order;
void live(const char *word, const char *name, long long microseconds) {
  order = (S_Order){as_text(word), as_text(name), microseconds};
  ask_live();
}
S_Order asked_live(void) { return order; }
void no_window(Str why) { fail(NO_WINDOW, "%s", as_c(why)); }

static R_Str no_answer(int s, const char *why) {
  if (s >= 0)
    close(s);
  return (R_Str){.why = as_text(why)};
}
R_Str ask_window(Str order) {
  enum { PATIENCE = 30, MOST = 1 << 20 }; // seconds; bytes
  // Relative, for the name of a socket has 100 bytes at most. The command stands in the workspace.
  struct sockaddr_un name = {.sun_family = AF_UNIX, .sun_path = ".onda/live"};
  const char *line = text("%.*s\n", order.n, order.p);
  int s = socket(AF_UNIX, SOCK_STREAM, 0), from = seconds();
  if (s < 0)
    return no_answer(s, strerror(errno));
  if (connect(s, (struct sockaddr *)&name, sizeof name)) {
    int nobody = errno == ENOENT || errno == ECONNREFUSED || errno == ENOTSOCK;
    return no_answer(s, nobody ? "" : strerror(errno));
  }
  if (write(s, line, strlen(line)) != (ssize_t)strlen(line))
    return no_answer(s, "it was closed just now");
  fcntl(s, F_SETFL, O_NONBLOCK);
  char *all = need(MOST);
  int n = 0;
  for (;;) {
    stop_if_wanted();
    ssize_t more = read(s, all + n, MOST - n);
    if (more > 0 && (n += more) < MOST)
      continue;
    if (more >= 0) // it has said all, or far too much
      break;
    if (errno != EAGAIN && errno != EINTR)
      return no_answer(s, strerror(errno));
    if (seconds() > from + PATIENCE)
      return no_answer(s, "it gives no answer");
    poll(&(struct pollfd){s, POLLIN, 0}, 1, 50);
  }
  close(s);
  if (n < 5 || memcmp(all + n - 5, "done\n", 5))
    return no_answer(-1, "it was closed before it had answered");
  return (R_Str){.ok = 1, .v = {all, n - 5, MOST}};
}
