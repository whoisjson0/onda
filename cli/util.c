// util.c: text, files and hashes.
#include "cli.h"
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <ftw.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <sys/stat.h>
#include <unistd.h>

static void say(const char *fmt, va_list a) {
  fflush(stdout);
  fputs("onda: ", stderr);
  vfprintf(stderr, fmt, a);
  fputc('\n', stderr);
}

void complain(const char *fmt, ...) {
  va_list a;
  va_start(a, fmt);
  say(fmt, a);
  va_end(a);
}

// The file that this command is to make. If it fails, the one of an earlier run must not pass for it.
static char *promised;
void promise(const char *path) { promised = path ? text("%s", path) : 0; }
static void tell_old_one(void) {
  struct stat st;
  char when[32];
  if (!promised || stat(promised, &st))
    return;
  strftime(when, sizeof when, "%Y-%m-%d %H:%M:%S", localtime(&st.st_mtime));
  complain("%s is still the old one, made %s", shown(promised), when);
}

void end_failed(void) {
  stop_children();
  tell_old_one();
  exit(FAILED);
}

void fail(int status, const char *fmt, ...) {
  va_list a;
  va_start(a, fmt);
  say(fmt, a);
  va_end(a);
  if (status == FAILED)
    end_failed();
  stop_children();
  exit(status);
}

void *need(size_t n) {
  void *p = calloc(1, n ? n : 1);
  if (!p)
    fail(FAILED, "out of memory");
  return p;
}

char *text(const char *fmt, ...) {
  va_list a;
  char *s;
  va_start(a, fmt);
  if (vasprintf(&s, fmt, a) < 0)
    fail(FAILED, "out of memory");
  va_end(a);
  return s;
}

int whole_number(const char *s, int most) {
  long v = 0;
  if (!*s)
    return -1;
  for (; *s; s++) {
    if (*s < '0' || *s > '9' || (v = v * 10 + *s - '0') > most)
      return -1;
  }
  return (int)v;
}

enum { AT_ONCE = 1 << 26 }; // macOS refuses to read or write 2 GB in one call
static size_t not_more(size_t n) { return n < AT_ONCE ? n : AT_ONCE; }

char *read_file(const char *path, size_t *n) {
  struct stat st;
  int fd = open(path, O_RDONLY | O_CLOEXEC);
  if (fd < 0)
    return 0;
  if (fstat(fd, &st) || !S_ISREG(st.st_mode)) {
    close(fd);
    errno = EINVAL;
    return 0;
  }
  char *data = need((size_t)st.st_size + 1);
  size_t got = 0;
  ssize_t r = 0;
  while (got < (size_t)st.st_size && (r = read(fd, data + got, not_more((size_t)st.st_size - got))) > 0)
    got += r;
  close(fd);
  if (r < 0)
    return 0;
  data[got] = 0;
  if (n)
    *n = got;
  return data;
}

int write_file(const char *path, const char *data, size_t n) {
  int fd = open(path, O_WRONLY | O_CREAT | O_EXCL | O_CLOEXEC, 0666);
  if (fd < 0)
    return -1;
  while (n) {
    ssize_t w = write(fd, data, not_more(n));
    if (w < 0) {
      int e = errno;
      close(fd);
      errno = e;
      return -1;
    }
    data += w;
    n -= w;
  }
  return close(fd);
}

void make_dir(const char *path) {
  struct stat st;
  if (!mkdir(path, 0777) || (errno == EEXIST && !stat(path, &st) && S_ISDIR(st.st_mode)))
    return;
  fail(FAILED, "cannot make the folder %s: %s", shown(path), strerror(errno));
}

int put_in_place(const char *part, const char *final) {
  int fd = open(part, O_RDONLY | O_CLOEXEC);
  if (fd < 0)
    return -1;
  int bad = fsync(fd), e = errno;
  close(fd);
  errno = e;
  return bad ? -1 : rename(part, final);
}

static int remove_one(const char *path, const struct stat *st, int kind, struct FTW *at) {
  (void)st, (void)kind, (void)at;
  remove(path);
  return 0;
}
void remove_all(const char *path) { nftw(path, remove_one, 16, FTW_DEPTH | FTW_PHYS); }

int ends_with(const char *s, const char *end) {
  size_t n = strlen(s), m = strlen(end);
  return n >= m && !strcmp(s + n - m, end);
}

static int by_name(const void *a, const void *b) {
  return strcmp(*(char *const *)a, *(char *const *)b);
}
Names list_dir(const char *path, int (*wanted)(const char *name)) {
  Names l = {need(sizeof(char *)), 0};
  DIR *d = opendir(path);
  if (!d)
    return l;
  for (struct dirent *e; (e = readdir(d));) {
    if (!strcmp(e->d_name, ".") || !strcmp(e->d_name, "..") || !wanted(e->d_name))
      continue;
    l.v = realloc(l.v, sizeof(char *) * (l.n + 1));
    if (!l.v)
      fail(FAILED, "out of memory");
    l.v[l.n++] = text("%s", e->d_name);
  }
  closedir(d);
  qsort(l.v, l.n, sizeof *l.v, by_name);
  return l;
}

uint64_t hash_bytes(uint64_t h, const void *data, size_t n) {
  const unsigned char *p = data;
  for (size_t i = 0; i < n; i++)
    h = (h ^ p[i]) * 0x100000001b3u;
  return h;
}
uint64_t hash_text(uint64_t h, const char *s) { return hash_bytes(h, s, strlen(s) + 1); }
uint64_t hash_number(uint64_t h, long long v) { return hash_text(h, text("%lld", v)); }
