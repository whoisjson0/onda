// onda-ask.h: for the C of a film that answers a question (onda ask) and draws nothing. Values are said as
// they are written in a film; a list that is long, only its beginning and how many there are.
#pragma once
#include <signal.h>
#include <unistd.h>

void write_out(const void *data, size_t size); // the engine's: standard output

HERE_ void no_flow_(const Frame *f, const Spot *s, Course *w) { (void)f, (void)s, (void)w; }

static Str told_; // of this moment, a tab between two values
static int rows_deep_;

HERE_ void tell_(const char *s) { put_Str_(&told_, s, (int)strlen(s), ""); }
HERE_ void next_told_(void) { tell_("\t"); }
HERE_ void end_told_(void) {
  if (told_.n)
    write_out(told_.p, told_.n - 1);
  write_out("\n", 1);
  told_.n = 0;
}
HERE_ void tell_long_(int64_t x) {
  char s[32];
  snprintf(s, sizeof s, "%lld", (long long)x);
  tell_(s);
}
// Six digits, more only where they are a whole number. What the film works out has not many more that count.
HERE_ void tell_float_(float x) {
  char s[80];
  if (!is_number_(x)) {
    tell_(bits_(x) & 0x7fffff ? "no number (nan)"
          : bits_(x) < 0      ? "below all numbers (-inf)"
                              : "without end (inf)");
    return;
  }
  if (x > -16777216.f && x < 16777216.f && x == (float)(int)x) {
    tell_long_((int)x);
    return;
  }
  snprintf(s, sizeof s, "%.6g", (double)x);
  float_text_(s, sizeof s, strtof(s, 0), -1);
  tell_(s);
}
HERE_ void tell_floats_(const char *before, const float *x, int n) {
  tell_(before);
  for (int i = 0; i < n; i++) {
    tell_(i ? ", " : "(");
    tell_float_(x[i]);
  }
  tell_(")");
}
HERE_ void tell_text_(Str s) {
  tell_("\"");
  for (int i = 0; i < s.n; i++) {
    char c = s.p[i];
    if (c == '\n' || c == '\t' || c == '\r')
      tell_(c == '\n' ? "\\n" : c == '\t' ? "\\t" : " ");
    else {
      if (c == '"' || c == '\\' || c == '{')
        tell_("\\");
      put_Str_(&told_, &c, 1, "");
    }
  }
  tell_("\"");
}
HERE_ void tell_name_(const char *before, const char *const *names, int n, int which) {
  if (which < 0 || which >= n || !names[which]) {
    tell_("none");
    return;
  }
  tell_(before);
  tell_(names[which]);
}
HERE_ void tell_traits_(const char *const *names, int n, int bits) { // as c_traits writes them
  const char *between = "[.";
  for (int i = 0; i < n; i++)
    if (bits >> (i + 2) & 1) {
      tell_(between);
      tell_(names[i]);
      between = ", .";
    }
  tell_(*between == '[' ? "[]" : "]");
}
HERE_ void tell_look_(const char *const *names, int n, LookMix m) { // day, or mix(day, dusk, .3)
  float all = m.n ? m.share[0] : 0;
  for (int i = 1; i < m.n; i++)
    tell_("mix(");
  tell_name_("", names, n, m.n ? m.at[0] : -1);
  for (int i = 1; i < m.n; i++) {
    all += m.share[i];
    tell_(", ");
    tell_name_("", names, n, m.at[i]);
    tell_(", ");
    tell_float_(all > 0 ? m.share[i] / all : 0);
    tell_(")");
  }
}
HERE_ int few_(int n) { // so many of a row are said; in a row of rows fewer
  int most = rows_deep_++ ? 4 : 12;
  return n <= most ? n : most * 2 / 3;
}
HERE_ void end_row_(int few, int n) {
  char s[60];
  rows_deep_--;
  snprintf(s, sizeof s, ", ... %d in all]", n);
  tell_(few < n ? s : "]");
}

// ---- a let that takes long to be worked out: its name is said, so that nobody thinks that onda hangs
ONCE_ const char *volatile slow_now_, *volatile slow_told_; // most lets are worked out in the other one
static void tell_slow_(int sig) { // in a signal: only write()
  const char *name = slow_now_;
  (void)sig;
  if (!name)
    return;
  if (name != slow_told_) {
    char s[200] = "onda: working out ";
    size_t n = strlen(s), k = strlen(name);
    k = k > 150 ? 150 : k;
    memcpy(s + n, name, k);
    memcpy(s + n + k, " ...\n", 5);
    if (write(2, s, n + k + 5) < 0)
      _exit(1);
  }
  slow_told_ = name;
  alarm(1);
}
HERE_ void slow_(const char *name) { // 0: that was the last
  if (name && !slow_now_) {
    struct sigaction a = {.sa_handler = tell_slow_, .sa_flags = SA_RESTART};
    sigaction(SIGALRM, &a, 0);
    alarm(1);
  } else if (!name)
    alarm(0);
  slow_now_ = name;
}
