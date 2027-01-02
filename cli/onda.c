// onda.c: the command line of onda.
#include "cli.h"
#include <stdlib.h>
#include <string.h>

typedef struct { // the arguments that follow the command's name
  char **v;
  int n, at;
} Rest;

static const char *value_of(Rest *a, const char *option) {
  if (a->at == a->n)
    fail(WRONG_USE, "%s needs a value after it", option);
  return a->v[a->at++];
}

static int number_of(Rest *a, const char *option, int most) {
  const char *s = value_of(a, option);
  int n = whole_number(s, most);
  if (n < 1)
    fail(WRONG_USE, "%s must be a whole number from 1 to %d, not \"%s\"", option, most, s);
  return n;
}

static int named(Rest *a, const char *option, const char *const *names, const char *allowed) {
  const char *s = value_of(a, option);
  int n = parse_name(names, s);
  if (n < 0)
    fail(WRONG_USE, "%s must be %s, not \"%s\"", option, allowed, s);
  return n;
}

static void read_crop(const char *s, int *crop) {
  const char *at = s;
  int good = 1;
  for (int i = 0; i < 4; i++) {
    int n = (int)strcspn(at, ",");
    crop[i] = whole_number(text("%.*s", n, at), 100000);
    good = good && crop[i] >= (i < 2 ? 0 : 16) && (at[n] == ',') == (i < 3);
    at += n + (at[n] == ',');
  }
  if (!good)
    fail(WRONG_USE, "--crop must be X,Y,WIDTH,HEIGHT in points of the picture, at least 16x16, not \"%s\"",
         s);
}

// --without NAME and --only NAME, each as often as one likes: "without\tNAME\tNAME" for the film
// program and all that this command starts (engine/report.c, "things left out").
static const char *picked;
static void read_pick(Rest *a, const char *option) {
  const char *how = option + 2, *name = value_of(a, option);
  if (!*name || name[strspn(name, "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_.")])
    fail(WRONG_USE, "%s takes the name of a thing or of a material, not \"%s\"", option, name);
  if (picked && strncmp(picked, how, strlen(how)))
    fail(WRONG_USE, "--without and --only do not go together: one leaves out what it names, the other all else");
  picked = text("%s\t%s", picked ? picked : how, name);
}

static void read_option(Rest *a, const char *o, const char *command, Request *r, int *count) {
  int all = !strcmp(command, "render"), draws = all || !strcmp(command, "still");
  int is_sheet = !strcmp(command, "sheet"), is_gif = !strcmp(command, "gif");
  int is_ask = !strcmp(command, "ask");
  int is_compare = !strcmp(command, "compare");
  int pictures = draws || is_sheet || is_compare || !strcmp(command, "play");
  // Every command takes --size, --quality, --encoder and --jobs, also where they change nothing, and all but
  // play --engine.
  if (!strcmp(o, "--size")) {
    const char *s = value_of(a, o);
    if (!parse_size(s, &r->set.w, &r->set.h))
      fail(WRONG_USE, "--size must be %s, not \"%s\"", SIZE_HELP, s);
  } else if (!strcmp(o, "--quality")) {
    r->set.quality = named(a, o, quality_name, QUALITY_HELP);
  } else if (strcmp(command, "play") && !strcmp(o, "--engine")) { // its window always has the chip draw
    r->set.engine = named(a, o, engine_name, ENGINE_HELP);
  } else if (!strcmp(o, "--encoder")) {
    r->set.encoder = named(a, o, encoder_name, ENCODER_HELP);
  } else if (pictures && !strcmp(o, "--pass")) {
    r->pass = number_of(a, o, 4);
  } else if (pictures && !is_compare && // its older program may not know what these say
             (!strcmp(o, "--without") ||
              !strcmp(o, "--only"))) {
    read_pick(a, o);
  } else if (!strcmp(o, "--jobs")) {
    r->jobs = number_of(a, o, 64);
  } else if (is_sheet && !strcmp(o, "--count")) {
    *count = number_of(a, o, 200);
  } else if ((is_sheet || is_ask) && !strcmp(o, "--every")) {
    r->every = number_of(a, o, 100000);
  } else if ((is_sheet || is_compare) && !strcmp(o, "--crop")) {
    read_crop(value_of(a, o), r->crop);
  } else if (is_sheet && !strcmp(o, "--all")) {
    r->all_jumps = 1;
  } else if ((all || is_gif) && !strcmp(o, "--fit")) {
    const char *s = value_of(a, o);
    if (!(r->fit = parse_limit(s, &r->fit_name)))
      fail(WRONG_USE, "--fit must be %s, not \"%s\"", LIMIT_HELP, s);
  } else if (is_gif && !strcmp(o, "--fps")) {
    const char *s = value_of(a, o);
    if ((r->set.fps = whole_number(s, 50)) < 5)
      fail(WRONG_USE, "--fps must be a whole number from 5 to 50, not \"%s\"", s);
  } else {
    fail(WRONG_USE, "onda %s has no option %s. See: onda help", command, o);
  }
}

static _Noreturn void no_shot(const char *s) {
  fail(WRONG_USE, "\"%s\" is no shot. Write 5 for one shot, 5-9 for several or 1:21-1:31 for a stretch", s);
}

static void read_range(const char *s, Request *r) {
  const char *dash = strchr(s, '-');
  r->from = whole_number(dash ? text("%.*s", (int)(dash - s), s) : s, 1000000);
  r->to = dash ? whole_number(dash + 1, 1000000) : r->from;
  if (r->from < 1 || r->to < r->from)
    no_shot(s);
}

static long long read_time(const char *s) { // in microseconds, so that no rounding moves a frame
  const char *colon = strchr(s, ':'), *sec = colon ? colon + 1 : s, *dot = strchr(sec, '.');
  int m = colon ? whole_number(text("%.*s", (int)(colon - s), s), 100000) : 0;
  int n = dot == sec ? 0 : whole_number(dot ? text("%.*s", (int)(dot - sec), sec) : sec, 1000000); // .5, too
  size_t digits = dot ? strspn(dot + 1, "0123456789") : 0;
  int good = m >= 0 && n >= 0 && (!colon || n < 60) && (!dot || (digits && !dot[1 + digits]));
  long long part = 0;
  for (size_t i = 0; i < 6; i++)
    part = part * 10 + (i < digits ? dot[1 + i] - '0' : 0);
  if (!good)
    fail(WRONG_USE, "\"%s\" is no time. Write seconds or minutes:seconds, such as 1:18.5", s);
  return (m * 60ll + n) * 1000000 + part;
}

static void read_stretch(const char *s, Request *r) {
  const char *dash = strchr(s, '-');
  if (!dash)
    no_shot(s);
  r->since = read_time(text("%.*s", (int)(dash - s), s));
  r->until = read_time(dash + 1);
  if (r->until <= r->since)
    fail(WRONG_USE, "\"%s\" ends before it begins", s);
}

static void new_command(Rest a) {
  const char *name = 0;
  int language = IN_ONDA;
  int is_library = a.n && !strcmp(a.v[0], "library");
  if (!a.n || (!is_library && strcmp(a.v[0], "workspace")))
    fail(WRONG_USE, "write: onda new workspace -n \"Name\", or onda new library -n name");
  for (a.at = 1; a.at < a.n;) {
    const char *o = a.v[a.at++];
    if (!strcmp(o, "-n"))
      name = value_of(&a, o);
    else if (!is_library && !strcmp(o, "--language"))
      language = named(&a, o, language_name, LANGUAGE_HELP);
    else
      fail(WRONG_USE, "\"%s\" is not expected here. Write: onda new %s -n \"Name\"", o, a.v[0]);
  }
  if (!name)
    fail(WRONG_USE, "the %s needs a name. Write: onda new %s -n \"Name\"", is_library ? "library" : "film",
         a.v[0]);
  if (is_library)
    new_library(name);
  else
    new_workspace(name, language);
}

static void add_command(Rest a) {
  const char *given = "", *name = "";
  int is_replaced = 0, is_cut = 0;
  while (a.at < a.n) {
    const char *o = a.v[a.at++];
    if (!strcmp(o, "--replace"))
      is_replaced = 1;
    else if (!strcmp(o, "--cut"))
      is_cut = 1;
    else if (!strcmp(o, "--name"))
      name = value_of(&a, o);
    else if (*o == '-')
      fail(WRONG_USE, "onda add has no option %s. See: onda help add", o);
    else
      given = *given ? text("%s\n%s", given, o) : o;
  }
  add(given, is_replaced, is_cut, name);
}

static void live_command(Rest a) {
  const char *word = a.n ? a.v[0] : "", *name = a.n > 1 ? a.v[1] : "";
  static const char *const words[] = {"stop", "go", "picture", "changes", 0};
  int is_word = parse_name(words, word) >= 0, most = strcmp(word, "picture") ? 1 : 2;
  long long time = 0;
  if (a.n && !is_word && !strchr("0123456789:.", *word))
    fail(WRONG_USE, "onda live knows a time, stop, go, picture and changes, not \"%s\"", word);
  if (a.n > most)
    fail(WRONG_USE, "\"%s\" is one argument too many. See: onda help", a.v[most]);
  if (a.n == 2 && !*name)
    fail(WRONG_USE, "the picture needs a name, or leave it out");
  if (a.n && !is_word)
    time = read_time(word);
  Settings conf;
  enter_workspace(&conf);
  live(!a.n ? "" : !is_word ? "go" : strcmp(word, "go") ? word : "go on", name, time);
}

static char *full_path(const char *folder) { // before the command goes to the film's folder
  char *path = realpath(folder, 0);
  if (!path)
    fail(WRONG_USE, "cannot find the folder %s", folder);
  return path;
}

// Its two arguments; the first may begin with a minus: onda ask "-wind.x" 0:12
static void ask_command(Rest a) {
  Request r = {.set = {.quality = -1, .engine = -1, .encoder = -1}, .pass = 4};
  const char *question = a.at < a.n && strncmp(a.v[a.at], "--", 2) ? a.v[a.at++] : 0, *when = 0;
  int count = 0;
  while (a.at < a.n) {
    const char *s = a.v[a.at++];
    if (*s == '-')
      read_option(&a, s, "ask", &r, &count);
    else if (when)
      fail(WRONG_USE, "\"%s\" is one argument too many. What is asked stands in quotation marks: "
                      "onda ask \"height(0, 4)\" 0:12", s);
    else
      when = s;
  }
  if (!question || !question[strspn(question, " \t\r\n,")] || !when)
    fail(WRONG_USE, "what, and at which moment? Write for example: onda ask \"height(0, 4)\" 0:12");
  if (strchr(when, '-'))
    read_stretch(when, &r);
  else
    r.since = read_time(when);
  if (r.every && !r.until)
    fail(WRONG_USE, "--every is for a stretch, such as 0:40-0:50");
  Settings conf;
  enter_workspace(&conf);
  conf.w = r.set.w ? r.set.w : conf.w;
  conf.h = r.set.h ? r.set.h : conf.h;
  conf.quality = r.set.quality >= 0 ? r.set.quality : conf.quality;
  r.set = conf;
  ask(r, question);
}

static void film_command(const char *command, Rest a) {
  Request r = {.set = {.quality = -1, .engine = -1, .encoder = -1}, .pass = 4};
  const char *given = 0;
  Names names = {need(sizeof *names.v * (a.n + 1)), 0}; // for explain
  long long time = 0;
  int is_still = !strcmp(command, "still"), is_render = !strcmp(command, "render");
  int is_play = !strcmp(command, "play"), is_gif = !strcmp(command, "gif");
  int is_sound = !strcmp(command, "sound"), is_sheet = !strcmp(command, "sheet");
  int is_compare = !strcmp(command, "compare"), is_moment = 0, is_kept = 0;
  int takes_shots = is_render || is_gif || is_sound || is_sheet || is_compare, count = 0;
  const char *with = 0;
  int is_explain = !strcmp(command, "explain"), is_what = !strcmp(command, "what"), n_at = 0;
  int is_why = !strcmp(command, "why"), is_layers = !strcmp(command, "layers");
  char **at = need(sizeof *at * (a.n + 1)); // the places that `what` is asked about
  while (a.at < a.n) {
    const char *s = a.v[a.at++], *o = s;
    if (is_compare && !strcmp(o, "--keep"))
      is_kept = 1;
    else if (is_compare && !strcmp(o, "--with"))
      with = full_path(value_of(&a, o));
    else if (*s == '-')
      read_option(&a, s, command, &r, &count);
    else if ((is_what || (is_why && !n_at)) && given)
      at[n_at++] = a.v[a.at - 1];
    else if (is_explain)
      given = names.v[names.n++] = (char *)s;
    else if (given || (!is_still && !takes_shots && !is_play && !is_what && !is_why && !is_layers))
      fail(WRONG_USE, "\"%s\" is one argument too many. See: onda help", s);
    else
      given = s;
  }
  if (picked)
    setenv("ONDA_PICK", picked, 1);
  else
    unsetenv("ONDA_PICK");
  if (r.every && count)
    fail(WRONG_USE, "--every and --count do not go together: one says how far apart, the other how many");
  if (is_still && !given)
    fail(WRONG_USE, "which moment? Write for example: onda still 1:18.5");
  if (is_layers && !given)
    fail(WRONG_USE, "which moment? Write for example: onda layers 1:18.5");
  if (is_why && !n_at)
    fail(WRONG_USE, "which thing or material, and when? Write for example: onda why cloud 1:18.5");
  if (is_what && !n_at)
    fail(WRONG_USE, "which moment, and where in the picture? Write for example: onda what 1:18.5 640,360");
  if (is_explain && !given)
    fail(WRONG_USE, "which name? Write for example: onda explain wind");
  if (is_kept && (given || with))
    fail(WRONG_USE, "--keep stands alone: from then on onda compare shows what has changed since");
  is_moment = given && is_compare && strpbrk(given, ":.") && !strchr(given, '-');
  if (given && (is_still || is_play || is_moment || is_what || is_layers))
    time = read_time(given);
  else if (given && takes_shots && strpbrk(given, ":."))
    read_stretch(given, &r);
  else if (given && takes_shots)
    read_range(given, &r);

  Settings conf;
  enter_workspace(&conf);
  int sized = r.set.w != 0, rated = r.set.fps != 0;
  conf.fps = rated ? r.set.fps : conf.fps;
  conf.w = r.set.w ? r.set.w : conf.w;
  conf.h = r.set.h ? r.set.h : conf.h;
  conf.quality = r.set.quality >= 0 ? r.set.quality : conf.quality;
  conf.engine = r.set.engine >= 0 ? r.set.engine : conf.engine;
  conf.encoder = r.set.encoder >= 0 ? r.set.encoder : conf.encoder;
  r.set = conf;
  if (is_render)
    render(r);
  else if (is_still)
    still(r, time);
  else if (is_what)
    what(r, time, at, n_at);
  else if (is_layers)
    layers(r, time);
  else if (is_why)
    why(r, given, read_time(at[0]));
  else if (is_play)
    play(r, time);
  else if (is_gif)
    gif(r, sized, rated);
  else if (is_sound)
    sound(r);
  else if (is_sheet)
    sheet(r, sized, count);
  else if (is_kept)
    mark_version(r);
  else if (is_compare)
    compare(r, with, time, is_moment, sized);
  else if (is_explain)
    explain(names);
  else if (!strcmp(command, "check"))
    check_film(r);
  else
    show_shots(r);
}

static const char *const film_commands[] = {"render", "still", "play",  "gif",     "sound",
                                            "sheet",  "shots", "check", "explain", "compare", "what",
                                            "why",    "layers", 0};

// For compare --with: builds the film in this folder, and says where the program is and why the chip cannot
// draw it.
static void build_other(const char *engine) {
  Settings conf;
  char *no_chip;
  enter_workspace(&conf);
  char *program = build_film(parse_name(engine_name, engine) == ENGINE_METAL, &no_chip);
  printf("%s/%s\n%s\n", WORKSPACE, program, no_chip ? no_chip : "");
}

static int is_help(const char *s) { return !strcmp(s, "--help") || !strcmp(s, "-h"); }
static int is_version(const char *s) { return !strcmp(s, "--version") || !strcmp(s, "-v"); }

int main(int argc, char **argv) {
  signals_init();
  setvbuf(stdout, 0, _IOLBF, 0);
  const char *command = argc > 1 ? argv[1] : "";
  Rest a = {argv + 2, argc > 2 ? argc - 2 : 0, 0};
  if (!strcmp(command, "help") || is_help(command)) {
    help(!a.n ? "" : is_help(a.v[0]) ? "help" : a.v[0]);
    return DONE;
  }
  if (is_version(command)) {
    if (a.n)
      fail(WRONG_USE, "\"%s\" is one argument too many. Write: onda --version", a.v[0]);
    printf("onda %s\n", ONDA_VERSION);
    return DONE;
  }
  for (int i = 0; i < a.n && *command != '-'; i++)
    if (is_help(a.v[i])) {
      help(command);
      return DONE;
    }
  if (!*command)
    fail(WRONG_USE, "what shall I do? For example: onda render, or onda still 1:18.5. All there is: onda help");
  find_root();
  if (!strcmp(command, "guide")) {
    if (a.n > 1)
      fail(WRONG_USE, "\"%s\" is one argument too many. Write: onda guide NAME", a.v[1]);
    guide(a.n ? a.v[0] : "");
  } else if (!strcmp(command, "add"))
    add_command(a);
  else if (!strcmp(command, "new"))
    new_command(a);
  else if (!strcmp(command, "live"))
    live_command(a);
  else if (!strcmp(command, "ask"))
    ask_command(a);
  else if (parse_name(film_commands, command) >= 0)
    film_command(command, a);
  else if (!strcmp(command, "-build") && a.n == 1)
    build_other(a.v[0]);
  else if (!strcmp(command, "-play-build") || !strcmp(command, "-play-numbers") ||
           !strcmp(command, "-play-still"))
    play_helper(command, a.n, a.v);
  else
    fail(WRONG_USE, "there is no command \"%s\". See: onda help", command);
  return DONE;
}
