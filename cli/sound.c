// sound.c: the film's sound, made once by the film program and kept as a wav; onda sound.
#include "cli.h"
#include <errno.h>
#include <fcntl.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

#define DIR_OF_SOUND ".onda/sound"
enum { RATE = 48000 }; // as ONDA_SOUND_RATE in onda.h

// As the engine counts, so that a cut in the sound is where the picture has it.
static long long sample_at(int frame, int fps) {
  return ((long long)frame * RATE + fps / 2) / fps;
}
char *sound_cut(const Span *s, int fps) {
  return text("atrim=start_sample=%lld:end_sample=%lld,asetpts=PTS-STARTPTS",
              sample_at(s->first, fps), sample_at(s->end, fps));
}

static int is_whole_wav(const char *path) { // as long as its first lines say; or empty: a silent film
  struct stat st;
  uint8_t h[44];
  int fd = open(path, O_RDONLY | O_CLOEXEC);
  if (fd < 0)
    return 0;
  ssize_t n = fstat(fd, &st) ? -1 : read(fd, h, sizeof h);
  close(fd);
  return n == 0 || (n == 44 && st.st_size == 44 + (h[40] | h[41] << 8 | h[42] << 16 | (long long)h[43] << 24));
}

// Whoever uses a wav holds a shared lock on it until the command ends: `onda sound` may make a newer
// one while a render still needs this.
static int held(const char *path) {
  struct stat a, b;
  int fd = open(path, O_RDONLY | O_CLOEXEC);
  if (fd < 0)
    return 0;
  if (!flock(fd, LOCK_SH) && !fstat(fd, &a) && !stat(path, &b) && a.st_ino == b.st_ino)
    return 1;
  close(fd);
  return 0;
}

static int is_wav(const char *n) { return ends_with(n, ".wav") && !ends_with(n, ".part.wav"); }

static void remove_unused(const char *engine) {
  Names old = list_dir(DIR_OF_SOUND, is_wav), left = list_dir(DIR_OF_SOUND, is_left);
  for (int i = 0; i < left.n; i++)
    unlink(text(DIR_OF_SOUND "/%s", left.v[i]));
  for (int i = 0; i < old.n; i++) {
    char *path = text(DIR_OF_SOUND "/%s", old.v[i]);
    if (strncmp(old.v[i], engine, strlen(engine)))
      continue;
    int fd = open(path, O_RDONLY | O_CLOEXEC);
    if (fd >= 0 && !flock(fd, LOCK_EX | LOCK_NB)) {
      unlink(text("%.*s.txt", (int)(strlen(path) - 4), path));
      unlink(path);
    }
    close(fd);
  }
}

static int new_file(const char *path) {
  int fd = open(path, O_WRONLY | O_CREAT | O_TRUNC | O_APPEND | O_CLOEXEC, 0666);
  if (fd < 0)
    fail(FAILED, "cannot write %s: %s", shown(path), strerror(errno));
  return fd;
}

static int make(const char *program, int fps, const char *wav, const char *log) { // the wait status
  int out = new_file(wav), err = new_file(log), status;
  pid_t p;
  long long begun = seconds_now();
  start((char *[]){(char *)program, "-sound", text("%d", fps), 0}, -1, out, err);
  close(out);
  close(err);
  alarm(SILENCE);
  while (!(p = wait_child_or_alarm(&status))) {
    int s = (int)(seconds_now() - begun);
    printf("making the sound for %d:%02d\n", s / 60, s % 60);
    alarm(SILENCE);
  }
  alarm(0);
  return status;
}

char *film_sound(const char *program, const Settings *set) {
  size_t size;
  struct stat st;
  char *bytes = read_file(program, &size);
  if (!bytes)
    fail(FAILED, "cannot read %s: %s", shown(program), strerror(errno));
  const char *engine = engine_name[set->engine];
  uint64_t key = hash_number(hash_bytes(HASH_START, bytes, size), set->fps);
  char *name = text(DIR_OF_SOUND "/%s-%016llx", engine, (unsigned long long)key);
  char *wav = text("%s.wav", name), *log = text("%s.txt", name);
  free(bytes);
  make_dir(DIR_OF_SOUND);
  if (!access(wav, F_OK) && !is_whole_wav(wav)) {
    complain("the finished sound is damaged. It is made again");
    unlink(wav);
  }
  while (!held(wav)) {
    char *part = text("%s.%d.part.wav", name, getpid());
    char *said = text("%s.%d.part.txt", name, getpid());
    int status = make(program, set->fps, part, said);
    int cut = !status && !is_whole_wav(part);
    if (status || cut || stat(part, &st) || !st.st_size) {
      if (status && disk_is_full())
        complain("the sound failed: the disk is full");
      else if (status)
        complain("the sound failed: the film %s", how_it_ended(status));
      else if (cut)
        complain("the sound failed: the film ended by itself. Does its code call exit()?");
      make_dir(".onda/log");
      show_log(said, ".onda/log/sound.txt");
      unlink(part);
      if (status || cut) {
        rename(said, ".onda/log/sound.txt");
        end_failed();
      }
      unlink(said);
      remove_unused(engine);
      return 0;
    }
    if (rename(said, log) || put_in_place(part, wav))
      fail(FAILED, "cannot write %s: %s", shown(wav), strerror(errno));
  }
  show_log(log, log); // each time: what is wrong with the sound still is
  remove_unused(engine);
  return wav;
}

// ---- onda sound
static const char *number_after(const char *s, const char *word) { // the last one; "" if none
  const char *found = "";
  for (; (s = strstr(s, word)); s += strlen(word))
    found = s + strlen(word);
  return found;
}

static void measure(const char *wav, Span s, int fps) {
  FILE *f = scratch_file();
  int status = run((char *[]){"ffmpeg", "-hide_banner", "-nostats", "-i", (char *)wav, "-af",
                              "ebur128=peak=true:framelog=quiet", "-f", "null", "-", 0},
                   fileno(f), fileno(f));
  char *said = contents(f);
  const char *loud = number_after(said, " I: "), *peak = number_after(said, " Peak: ");
  if (status || !*loud || !*peak)
    fail(FAILED, "cannot measure the sound: ffmpeg %s\n%s", how_it_ended(status), said);
  long long ms = (sample_at(s.end, fps) - sample_at(s.first, fps)) * 1000 / RATE;
  double dB = strtod(peak, 0); // "-inf" if all is silent
  printf("%lld:%02lld.%03lld long, ", ms / 60000, ms / 1000 % 60, ms % 1000);
  if (isinf(dB)) {
    printf("silent\n");
    return;
  }
  if (ms < 400) // EBU R 128 measures blocks of that length
    printf("too short for a loudness, ");
  else
    printf("loudness %.1f LUFS, ", strtod(loud, 0));
  printf("true peak %.1f dB\n", dB);
  if (dB > 0)
    complain("the true peak is above 0 dB: between its samples the sound goes beyond 1, and players "
             "may distort it. Make it a little quieter");
}

void sound(Request r) {
  if (onda_files().n)
    fail(WRONG_USE, "a film in Onda is silent. Only a film in C can have sound");
  tool_version("ffmpeg", "-version");
  Span s = open_span(&r);
  char *all = film_sound(r.program, &r.set);
  if (!all)
    fail(WRONG_USE, "this film has no sound. Its `const Film film` needs a function .sound");
  char *wav = text("out/%s%s.wav", folder(), s.range), *part = text("%s.%d.part.wav", wav, getpid());
  int status = run((char *[]){"ffmpeg", "-v", "error", "-y", "-i", all, "-af", sound_cut(&s, r.set.fps),
                              "-c:a", "pcm_s24le", "-bitexact", part, 0}, -1, -1);
  if (status) {
    unlink(part);
    fail(FAILED, "cannot cut the sound: ffmpeg %s", how_ffmpeg_ended(status));
  }
  measure(part, s, r.set.fps);
  place(part, wav);
  printf("done: %s\n", shown(wav));
}
