// system.c: what the command's files in Onda ask of the system, as C. glue.c hands it on.
#include "cli.h"
#include <errno.h>
#include <signal.h>
#include <fcntl.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>
#ifdef __APPLE__
#include <libproc.h>
#include <mach-o/dyld.h>
#include <sys/sysctl.h>
#endif

char *own_path(void) {
#ifdef __APPLE__
  uint32_t n = 0;
  _NSGetExecutablePath(0, &n);
  char *p = need(n);
  _NSGetExecutablePath(p, &n);
  return p;
#else
  return "/proc/self/exe";
#endif
}

int take_lock(const char *path, int wait) {
  int fd = open(path, O_RDWR | O_CREAT | O_CLOEXEC, 0666);
  if (fd < 0)
    fail(FAILED, "cannot write %s: %s", shown(path), strerror(errno));
  while (flock(fd, LOCK_EX | LOCK_NB)) {
    if (errno != EWOULDBLOCK)
      fail(FAILED, "cannot lock %s: %s", shown(path), strerror(errno));
    if (!wait) {
      close(fd);
      return -1;
    }
    nap(); // not a blocking flock: Ctrl-C would not end it, signals are blocked
  }
  return fd;
}

int rename_new_path(const char *from, const char *to) { // never replaces anything
  struct stat st;
#ifdef __APPLE__
  int bad = renamex_np(from, to, RENAME_EXCL);
#else
  int bad = renameat2(AT_FDCWD, from, AT_FDCWD, to, RENAME_NOREPLACE);
#endif
  if (!bad || (errno != ENOTSUP && errno != EINVAL))
    return bad;
  // This disk cannot do it in one step (exFAT; Linux says EINVAL). What could come in between and
  // be replaced is an empty folder.
  if (!lstat(to, &st)) {
    errno = EEXIST;
    return -1;
  }
  return rename(from, to);
}

int open_to_others(const char *folder) { // as mkdir() would have made it; mkdtemp() does not
  mode_t mask = umask(0);
  umask(mask);
  return chmod(folder, 0777 & ~mask);
}

// ---- work that takes long
static const char *doing;
static long long begun;

void begin_work(const char *what) {
  doing = what;
  begun = seconds_now();
  alarm(SILENCE);
}
void end_work(void) {
  alarm(0);
  doing = 0;
}

int run_long(char *const argv[]) { // like run(), with a sign of life
  int status;
  pid_t p = start(argv, -1, -1, -1), ended;
  while ((ended = wait_child_or_alarm(&status)) != p)
    if (!ended && doing) { // an alarm from before may come when nothing is timed
      int s = (int)(seconds_now() - begun);
      printf("%s for %d:%02d\n", doing, s / 60, s % 60);
      alarm(SILENCE);
    }
  return status;
}

long long memory_size(void) {
  const char *less = getenv("ONDA_MEMORY"); // for the tests
  if (less)
    return atoll(less);
#ifdef __APPLE__
  uint64_t n = 0;
  size_t size = sizeof n;
  if (!sysctlbyname("hw.memsize", &n, &size, 0, 0))
    return (long long)n;
  return 0;
#else
  return (long long)sysconf(_SC_PHYS_PAGES) * sysconf(_SC_PAGESIZE);
#endif
}

long long memory_of(pid_t pid) {
#ifdef __APPLE__
  struct rusage_info_v0 now;
  return proc_pid_rusage(pid, RUSAGE_INFO_V0, (rusage_info_t *)&now) ? 0 : (long long)now.ri_phys_footprint;
#else
  char line[256];
  long long all = 0, n;
  FILE *f = fopen(text("/proc/%d/smaps_rollup", (int)pid), "re");
  while (f && fgets(line, sizeof line, f))
    if (sscanf(line, "Pss: %lld", &n) == 1 || sscanf(line, "SwapPss: %lld", &n) == 1)
      all += n * 1024;
  if (f)
    fclose(f);
  if (all)
    return all;
  f = fopen(text("/proc/%d/statm", (int)pid), "re"); // an older Linux
  if (f && fscanf(f, "%*d %lld", &n) == 1)
    all = n * sysconf(_SC_PAGESIZE);
  if (f)
    fclose(f);
  return all;
#endif
}

long long seconds_now(void) { // of a clock that nobody sets back
  struct timespec t;
  clock_gettime(CLOCK_MONOTONIC, &t);
  return t.tv_sec;
}

int disk_is_full(void) {
  struct statvfs v;
  return !statvfs(".onda", &v) && (double)v.f_bavail * v.f_frsize < 200e3;
}

char *how_ffmpeg_ended(int status) { // it ends with the low byte of -errno
  int code = WIFEXITED(status) ? 256 - WEXITSTATUS(status) : 0;
  return code == ENOSPC || (status && disk_is_full()) ? text("found the disk full")
         : code == EACCES                             ? text("may not write there")
                                                      : how_it_ended(status);
}

char *log_end(const char *path, const char *all) {
  size_t n;
  char *s = read_file(path, &n), *left_out = "";
  int lines = 0, before = 0;
  if (!s || !n)
    return "";
  char *p = s + n - (s[n - 1] == '\n');
  while (p > s && (p[-1] != '\n' || ++lines < 10))
    p--;
  for (char *c = s; c < p; c++)
    before += *c == '\n';
  if (before)
    left_out = text("(%d %s left out here. All of it: %s)\n", before, before == 1 ? "line is" : "lines are",
                    shown(all));
  return text("%s%s%s", left_out, p, s[n - 1] == '\n' ? "" : "\n");
}
// A shot is drawn in pieces, by several programs: what the engine has said of it is not shown again. Where it
// differs from piece to piece stands in brackets at the end.
static int is_said_again(const char *line, size_t n) {
  static char *said[200];
  static int n_said;
  for (size_t i = n; i > 1; i--)
    if (line[i - 2] == ' ' && line[i - 1] == '(') {
      n = i;
      break;
    }
  if (strncmp(line, "film: ", 6))
    return 0;
  for (int i = 0; i < n_said; i++)
    if (!strncmp(said[i], line, n) && !said[i][n])
      return 1;
  if (n_said < 200)
    said[n_said++] = text("%.*s", (int)n, line);
  return 0;
}
void show_log(const char *path, const char *all) {
  for (const char *line = log_end(path, all); *line;) {
    size_t n = strcspn(line, "\n") + 1;
    if (!is_said_again(line, n - 1))
      fwrite(line, 1, n, stderr);
    line += n;
  }
}

void place(const char *part, const char *final) {
  if (!put_in_place(part, final)) {
    promise(0);
    return;
  }
  int e = errno;
  unlink(part);
  fail(FAILED, "cannot write %s: %s", shown(final), strerror(e));
}

// ---- cleaning
// A part's name ends in .PID.part.TYPE, so it belongs to one process.
int is_part(const char *n) {
  static const char *const ends[] = {".part.mp4", ".part.png", ".part.txt",
                                     ".part.wav", ".part.gif", ".part.raw"};
  for (int i = 0; i < 6; i++)
    if (ends_with(n, ends[i]))
      return 1;
  return 0;
}
static int maker(const char *n) { // the process in a part's name; 0 if there is none
  if (!is_part(n))
    return 0;
  const char *end = n + strlen(n) - strlen(".part.png"), *dot = end;
  while (dot > n && dot[-1] >= '0' && dot[-1] <= '9')
    dot--;
  return dot > n && dot[-1] == '.' && dot < end ? atoi(dot) : 0;
}
int is_left(const char *n) {
  int pid = maker(n);
  return pid > 0 && kill(pid, 0) && errno == ESRCH;
}

const char *folder(void) { return strrchr(WORKSPACE, '/') + 1; }
