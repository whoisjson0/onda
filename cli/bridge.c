// bridge.c: makes the text for the graphics chip from engine/chip.metal, the engine and the film.
//
// chip.metal is written by hand. What it uses and does not declare is taken from the C code, with
// all that needs in turn, so that how things look is written once. Every declaration is written
// twice (metal.c): the first time only to see what it needs. Then names are given out, and the
// second time counts.
#include "cli.h"
#ifdef __APPLE__ // only a Mac has a chip to translate for
#include <limits.h>
#include <setjmp.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
  const Decl *a, *b;
} Pair;

// All that changes while the bridge works. bridge() empties it, for a build that starts again asks
// a second time: nothing else in this file may be a variable of the file.
static struct {
  Unit **units; // the film's, then the engine's
  int n_units;
  const char *engine_path;   // as cc writes it, with a / at the end
  Names hand, words;         // chip.metal's own names; the words of the engine's C, sorted
  Names given, far;          // names given out; pointers in the film's state
  int macros;                // the first so many of hand are macros
  Decl **taken, **variables; // taken: each after all it needs
  int n_taken, n_variables;
  int paint_own, paint_call; // film_paint(): as own and call of a Decl
  int is_onda;      // the film is C from Onda
  const char *ours; // how the names begin that the bridge makes
  Pair *seen;       // by is_same(): pairs that are being compared, or are the same
  int n_seen;
  jmp_buf cannot;
  char *reason;
} now;

// The bridge writes these, and they are called by name: int_ by the language's header, the others
// by chip.metal. So a name of the film that is the same becomes another (free_name). All else that
// the bridge adds is written by mine().
static const char asked_for[] = "|film_paint|film_flow|film_light|film_kind|film_path_x|"
                                "film_path_y|FilmState|Code|state|int_|";

int chip_has(const char *name) { return in_list(&now.hand, name) || one_of(name, asked_for); }
int is_far(const char *field) { return in_list(&now.far, field); }

static char *string(Text *o) {
  o->s = one_more(o->s, o->n, 1);
  o->s[o->n] = 0;
  return o->s;
}

// Text with names of the bridge's own: each @ becomes `onda1_`, which begins no word of the film.
// So no name in a film can hide one of these, whatever is added here later. Those that begin with
// @the are the film's own (fixed, free_name): call nothing else so.
char *mine(const char *fmt, ...) {
  Text o = {0};
  char *made;
  va_list a;
  for (; *fmt; fmt++)
    put(&o, *fmt == '@' ? now.ours : (char[]){*fmt, 0});
  va_start(a, fmt);
  if (vasprintf(&made, string(&o), a) < 0)
    fail(FAILED, "out of memory");
  va_end(a);
  return made;
}

// ---- what cannot be done --------------------------------------------------------
const char *name_of(const Decl *d) {
  if (d->kind != TYPE)
    return d->unit->t[declared(d->unit, d->at, d->end)].s;
  return d->n_names ? d->unit->names[d->name].name : "a type";
}

static _Noreturn void give_up(char *why) {
  now.reason = why;
  longjmp(now.cannot, 1);
}

void refuse(Walk *w, const char *fmt, ...) {
  const Token *t = &w->u->t[w->i];
  char *what;
  va_list a;
  va_start(a, fmt);
  if (vasprintf(&what, fmt, a) < 0)
    fail(FAILED, "out of memory");
  va_end(a);
  what = text("%s:%d: %s %s", t->file, t->line, name_of(w->d), what);
  for (Decl *d = w->d; d->by && d->by->kind != VALUE; d = d->by)
    what = text("%s; %s needs %s (%s:%d)", what, name_of(d->by), name_of(d), d->by_at->file,
                d->by_at->line);
  give_up(what);
}

// ---- names ----------------------------------------------------------------------
static int is_reserved(const char *s) { // free in C, but not in Metal
  if (one_of(s, "|as_type|half|vertex|fragment|kernel|device|constant|constexpr|thread|"
                "threadgroup|threadgroup_imageblock|ray_data|object_data|sampler|class|new|"
                "delete|template|typename|this|operator|private|public|protected|friend|"
                "using|namespace|virtual|explicit|mutable|try|catch|throw|and|or|not|xor|"
                "bitand|bitor|compl|and_eq|or_eq|xor_eq|not_eq|decltype|nullptr|export|"
                "noexcept|static_cast|const_cast|dynamic_cast|reinterpret_cast|typeid|"
                "wchar_t|char16_t|char32_t|alignas|alignof|static_assert|thread_local|"
                "visible|stitchable|intersection|metal|bool|true|false|uint|ushort|uchar|"
                "ulong|bfloat|vec|matrix|texture|"))
    return 1;
  static const char *const base[] = {"bool", "char",  "uchar", "short", "ushort", "int",
                                     "uint", "long", "ulong", "half",  "float",  "bfloat"};
  if (!strncmp(s, "packed_", 7))
    s += 7;
  for (int i = 0; i < 12; i++) { // float3, half4x4
    size_t n = strlen(base[i]);
    const char *size = s + n;
    if (!strncmp(s, base[i], n) && *size && strchr("234", *size) &&
        (!size[1] || (size[1] == 'x' && size[2] && strchr("234", size[2]) && !size[3])))
      return 1;
  }
  return 0;
}

static int by_text(const void *a, const void *b) {
  return strcmp(*(char *const *)a, *(char *const *)b);
}
static void list_engine_words(void) {
  for (int k = 0; k < now.n_units; k++)
    for (int i = 0; i < now.units[k]->n; i++)
      if (now.units[k]->t[i].kind == WORD && is_engines(now.units[k], i))
        add_word(&now.words, now.units[k]->t[i].s);
  qsort(now.words.v, now.words.n, sizeof *now.words.v, by_text);
}

// What a field, a parameter or a local is called. The film's own words may be macros in Metal
// (LONG_MAX) or belong to its language (half), and nobody has a list of them all. What the engine
// calls something keeps its name, for the two share structs.
const char *fixed(const char *name) {
  if (!bsearch(&name, now.words.v, now.words.n, sizeof *now.words.v, by_text))
    return mine("@the_%s", name);
  int changed = is_reserved(name);
  for (int i = 0; i < now.macros; i++)
    changed |= same(now.hand.v[i], name);
  return changed ? text("%s_", name) : name;
}

// They begin like nothing in the film, or a parameter would hide a variable of it.
static void choose_ours(void) {
  int k = 0, clash = 1;
  while (clash) {
    now.ours = text("onda%d_", ++k);
    clash = 0;
    for (int f = 0; f < now.n_units; f++) {
      for (int i = 0; i < now.units[f]->n; i++)
        clash |= !strncmp(now.units[f]->t[i].s, now.ours, strlen(now.ours));
      for (int i = 0; i < now.units[f]->macros.n; i++)
        clash |= !strncmp(now.units[f]->macros.v[i], now.ours, strlen(now.ours));
    }
  }
}

static int is_anywhere(const char *s) {
  for (int k = 0; k < now.n_units; k++)
    for (int i = 0; i < now.units[k]->n; i++)
      if (same(now.units[k]->t[i].s, s))
        return 1;
  return 0;
}

// What something is called in the Metal text and in the glue. chip.metal calls the engine's things
// by name, so they keep theirs. The film's get names that nothing else has, `onda1_the1_tree`:
// Metal's library is large, and a film may call a table `min` or a type `conditional_t`.
const char *free_name(const char *name, int engines) {
  const char *s = engines ? fixed(name) : mine("@the1_%s", name);
  int clash = engines && chip_has(s);
  for (int k = 2; clash || in_list(&now.given, s); k++) {
    s = engines ? text("%s_%d", name, k) : mine("@the%d_%s", k, name);
    clash = engines && (chip_has(s) || is_anywhere(s));
  }
  add_word(&now.given, s);
  return s;
}

// ---- finding a declaration ------------------------------------------------------
int follows_tag(const Unit *u, int i) {
  return is(u, i - 1, "struct") || is(u, i - 1, "union") || is(u, i - 1, "enum");
}

int is_engines(const Unit *u, int i) {
  return !u->film || !strncmp(u->t[i].file, now.engine_path, strlen(now.engine_path));
}
int from_engine(const Decl *d) { return is_engines(d->unit, d->from); }

Decl *around(const Unit *u, int i) {
  int k = 0;
  while (u->decls[k]->from > i || i >= u->decls[k]->end)
    k++;
  return u->decls[k];
}

// The pointers in the engine's structs. chip.c gives the first ones an address of the chip. The
// others keep that of the Mac's memory: there the chip reads 0 without a word, so Metal gets them
// as numbers, which cannot be followed. Whoever adds a pointer has to decide.
int engine_pointer(Unit *u, int i, const char **of) {
  static const char followed[] = "|Frame.shot|Frame.plan|Frame.scene|Scene.tris|Scene.puffs|"
                                 "ShadowMap.depth|"; // chip.metal has its own, the tests take C's
  static const char numbers[] = "|Shot.name|Material.name|Scene.lines|Scene.groups|Canvas.near|"
                                "Canvas.tri|Canvas.mat|Canvas.colour|Canvas.scene|Scene.layers|"
                                "ShadowMap.casters|";
  const char *file = u->t[i].file, *slash = strrchr(file, '/');
  *of = name_of(around(u, i));
  if (!u->film && same(slash ? slash + 1 : file, "both-onda.c"))
    give_up(text("engine/both/ hands on a list or an address (%s.%s), which the graphics chip "
                 "cannot follow. Those files may only take and give values", *of, u->t[i].s));
  if (!one_of(slash ? slash + 1 : file, "|onda.h|internal.h|"))
    return FOLLOWED; // chip.h: made for the chip
  const char *field = text("%s.%s", *of, u->t[i].s);
  if (!one_of(field, followed) && !one_of(field, numbers))
    give_up(text("engine_pointer() in cli/bridge.c does not know whether the chip can follow the "
                 "engine's %s", field));
  return one_of(field, followed) ? FOLLOWED : A_NUMBER;
}

void mark_far(Unit *u, int i, int end) {
  for (; i < end; i++) {
    Named *n = u->t[i].kind == WORD ? find(u, u->t[i].s, follows_tag(u, i)) : 0;
    if (!n || n->decl->kind != TYPE || n->decl->far)
      continue;
    n->decl->far = 1;
    mark_far(n->decl->unit, n->decl->from, n->decl->end);
  }
}

static int same_text(const Decl *a, const Decl *b) {
  const Token *s = &a->unit->t[a->from], *t = &b->unit->t[b->from];
  int n = a->end - a->from;
  if (a == b)
    return 1;
  if (a->kind != b->kind || n != b->end - b->from || s->line != t->line ||
      (a->kind != TYPE && a->at - a->from != b->at - b->from) || !same(s->file, t->file))
    return 0;
  for (int i = 0; i < n; i++)
    if (!same(s[i].s, t[i].s))
      return 0;
  return 1;
}

// Marks the names that a declaration makes only for itself: fields and parameters.
static void mark_fields(const Unit *u, int open, int first, char *own) {
  for (int i = open + 1, close = closing(u, open), stop; i < close; i = stop + 1) {
    int spec = after_specifiers(u, i);
    stop = find_sign(u, i, close, "|;|");
    for (int k = spec, next; k < stop; k = next + 1) {
      next = find_sign(u, k, stop, "|,|");
      own[declared(u, k, next) - first] = 1;
    }
  }
}
static char *own_names(const Decl *d) { // one for each token
  const Unit *u = d->unit;
  char *own = need(d->end - d->from + 1);
  for (int i = d->from; i < d->end; i++)
    if (is(u, i, "{") && (one_of(u->t[i - 1].s, "|struct|union|") || is(u, i - 2, "struct") ||
                          is(u, i - 2, "union")))
      mark_fields(u, i, d->from, own);
  if (d->kind != FUNCTION)
    return own;
  int open = d->at + 1, close = closing(u, open);
  for (int i = open + 1, end; i < close; i = end + 1) {
    end = find_sign(u, i, close, "|,|");
    int name = declared(u, after_specifiers(u, i), end);
    own[name - d->from] = name < end;
    for (int k = close; k < d->end && name < end; k++)
      own[k - d->from] |= same(u->t[k].s, u->t[name].s);
  }
  return own;
}

static Decl *meant(Unit *u, const char *name, int tag) { // by that name in that file; or 0
  Named *n = named_in(u, name, tag, 0);
  for (int k = 0; (!n || n->decl->kind == PROMISE) && !tag && k < now.n_units; k++) {
    Named *other = now.units[k]->film == u->film ? named_in(now.units[k], name, 0, 1) : 0;
    if (other && other->decl->kind != PROMISE)
      n = other;
  }
  return n ? n->decl : 0;
}

// A header is read through every file that includes it. Its function is the same in two files only
// if all it uses is the same, all the way down: `tone()` may be another one in each. And a static
// variable is another one in each.
static int is_same(const Decl *a, const Decl *b) {
  if (a == b)
    return 1;
  for (int i = 0; i < now.n_seen; i++)
    if (now.seen[i].a == a && now.seen[i].b == b)
      return 1;
  if (!same_text(a, b) || (a->kind == VALUE && !is_const(a)))
    return 0;
  if (from_engine(a)) // its headers know nothing of a film or of the names in a .c file
    return 1;
  now.seen = one_more(now.seen, now.n_seen, sizeof *now.seen);
  now.seen[now.n_seen++] = (Pair){a, b};
  char *own = own_names(a);
  for (int i = 0; i < a->end - a->from; i++) {
    int k = a->from + i;
    const Token *t = &a->unit->t[k];
    if (t->kind != WORD || own[i] || is(a->unit, k - 1, ".") || is(a->unit, k - 1, "->") ||
        is_type_word(t->s) || is_type_mark(t->s))
      continue;
    int tag = follows_tag(a->unit, k);
    Decl *one = meant(a->unit, t->s, tag), *two = meant(b->unit, t->s, tag);
    if (tag && (!one || !two)) // one file does not know what is in it
      continue;
    if (one != two && (!one || !two || !is_same(one, two)))
      return 0;
  }
  return 1;
}

static Decl *first_of(Decl *d) {
  const char *name = d->n_names ? d->unit->names[d->name].name : 0;
  for (int k = 0; !d->first; k++) {
    Unit *u = now.units[k];
    Named *n = 0;
    for (int i = 0; !d->first && (name ? !!(n = next_named(u, name, n)) : i < u->n_decls); i++) {
      now.n_seen = 0;
      if (is_same(name ? n->decl : u->decls[i], d))
        d->first = name ? n->decl : u->decls[i];
    }
  }
  return d->first;
}

static Named *first_named(Named *n) { // the same name where its text was read first
  Decl *d = first_of(n->decl);
  Named *f = d->unit->names;
  while (f->decl != d || f->tag != n->tag || !same(f->name, n->name))
    f++;
  return f;
}

Named *named_in(Unit *u, const char *name, int tag, int shared) { // shared: seen by other files
  Named *promise = 0;
  for (Named *n = 0; (n = next_named(u, name, n));) {
    if (n->tag != tag ||
        (shared && (n->decl->local || n->decl->kind == TYPE)))
      continue;
    if (n->decl->kind != PROMISE)
      return n;
    promise = n;
  }
  return promise;
}

static int is_real(const Named *n) { return n && n->decl->kind != PROMISE; }

static Named *in_files(int film, const char *name, int tag, int shared) {
  for (int k = 0; k < now.n_units; k++) {
    Named *n = now.units[k]->film == film ? named_in(now.units[k], name, tag, shared) : 0;
    if (is_real(n))
      return first_named(n);
  }
  return 0;
}

// A film's name is looked up in the film first. A function of the engine sees only the engine, and
// there what chip.metal declares comes first.
Named *find(Unit *u, const char *name, int tag) {
  Named *own = named_in(u, name, tag, 0), *other = 0;
  if (u->film && is_real(own) && !from_engine(own->decl))
    return first_named(own);
  if (u->film && !tag && (other = in_files(1, name, 0, 1)) && !from_engine(other->decl))
    return other;
  if (chip_has(name))
    return 0;
  if (is_real(own))
    return first_named(own);
  other = in_files(0, name, tag, !tag); // a film sees `struct Scene` without what is in it
  return other ? other : own;
}

// ---- taking declarations --------------------------------------------------------
static void add_taken(Decl *d) {
  now.taken = one_more(now.taken, now.n_taken, sizeof *now.taken);
  now.taken[now.n_taken++] = d;
}

// The glue repeats some of the film's text and needs all the names in it, also those that Metal can
// do without: of an enum that only stands among the values of a table, of a `const double` there.
static void know(Decl *d) {
  if (d->state || from_engine(d))
    return;
  d->state = 2;
  d->only_glue = 1;
  add_taken(d);
}
static void forget(Decl *d) { // for take(), after which it is taken once more, behind what it needs
  int k = 0;
  while (now.taken[k] != d)
    k++;
  now.n_taken--;
  memmove(now.taken + k, now.taken + k + 1, sizeof *now.taken * (now.n_taken - k));
  d->state = d->only_glue = 0;
}

// Metal puts all that paints into one function, so in a large film everything takes up its few
// registers, even where it never runs. From LARGE_FILM on, large functions become real calls
// (smaller films are quicker without; LARGE_FILM is where both take about as long): those of the
// film, and film_paint(), which the engine calls in three places. The engine's are quicker without.
enum { LARGE_FILM = 200000, LARGE_FUNCTION = 8000, A_CALL = 10 }; // words of C
int bridge_calls = -1;

static int add_words(int a, int b) { return a < INT_MAX / 2 - b ? a + b : INT_MAX / 2; }

static int own_words(const Decl *d) { return d->call ? A_CALL : d->own; }
static void count_words(Decl *in, const Decl *d) { // d stands once more in this function or table
  in->words = add_words(in->words, d->words);
  in->own = add_words(in->own, own_words(d));
}

static int is_large(int own) { return own > (bridge_calls < 0 ? LARGE_FUNCTION : bridge_calls); }

// After the first writing: the second counts everything once more.
static void choose_calls(const Decl *film, const Decl *materials) {
  int all = add_words(film->words, materials ? materials->words : 0);
  int small = bridge_calls < 0 && all < LARGE_FILM;
  for (int i = 0; i < now.n_taken && small; i++)
    now.taken[i]->call = 0;
  now.paint_call = !small && is_large(now.paint_own);
}

void take(Walk *w, Decl *d) {
  if (d->state == 1 && d->kind == FUNCTION)
    refuse(w, "comes back to %s: on the graphics chip no function can call itself", name_of(d));
  int early = d->kind == VALUE && (w->d->kind == TYPE || w->d->early);
  Text nowhere = {0}, tables = {0};
  if (d->only_glue)
    forget(d);
  if (early && !d->early) {
    d->early = 1;
    if (d->state) // so is all that it needs
      write_decl(d, name_of(d), &nowhere, &tables);
  }
  if (!d->state) { // types may point at each other
    d->state = 1;
    if (w->d != d) {
      d->by = w->d;
      d->by_at = &w->u->t[w->i];
    }
    d->words = d->own = d->kind == FUNCTION ? d->end - d->at : 0;
    write_decl(d, name_of(d), &nowhere, &tables);
    d->call = !from_engine(d) && is_large(d->own);
    d->state = 2;
    add_taken(d);
  }
  if (d->kind == FUNCTION && w->d != d)
    count_words(w->d, d);
}

static int type_mark(const Decl *d) { // place of the word struct, union or enum; else its end
  int i = d->from, spec = after_specifiers(d->unit, i);
  while (i < spec && !one_of(d->unit->t[i].s, "|struct|union|enum|"))
    i++;
  return i;
}
static int type_end(const Decl *d) { // of `struct Place {...}` only the name is the type
  int mark = type_mark(d), spec = after_specifiers(d->unit, d->from);
  return mark < spec && is(d->unit, mark + 2, "{") ? mark + 2 : spec;
}

static int is_nameless(const Decl *d) { // `struct {...} now;`
  return is(d->unit, type_mark(d) + 1, "{");
}

static Decl *type_of_nameless(const Decl *d) { // `struct {...} rows[3]`: of the struct; or 0
  const Unit *u = d->unit;
  for (int k = 0; k < u->n_decls && !d->inside; k++)
    if (u->decls[k]->kind == TYPE && u->decls[k]->from == d->from && is_nameless(d))
      return first_of(u->decls[k]);
  return 0;
}

// The glue has to know the table that the size of a list is made from, `lit[COUNT(table)]`, and a
// table that it hands to the chip.
static void share(Walk *w, const char *name, Decl *of, int from, int end);
static void count_with(Walk *w, const char *name, Decl *d, int misread) {
  if (d->counted || d->kind != VALUE)
    return;
  d->counted = 1;
  know(d);
  if (type_of_nameless(d))
    type_of_nameless(d)->shared = 1, know(type_of_nameless(d));
  char *own = own_names(d);
  own[declared(d->unit, d->at, d->end) - d->from] = 1;
  for (int i = d->from; i < d->end; i++) {
    const Unit *u = d->unit;
    Named *n = u->t[i].kind != WORD || is(u, i - 1, ".") || own[i - d->from]
                   ? 0 : find(d->unit, u->t[i].s, follows_tag(u, i));
    if (n && (n->decl->kind == FUNCTION || (n->decl->kind == VALUE && !is_const(n->decl))))
      refuse(w, misread ? "uses %s, a table with numbers smaller than an int. The graphics chip "
                          "can have it only if %s names no functions or variables: make them int"
                        : "uses %s, whose size is made from %s, a list that names functions or "
                          "variables: write the size as a number",
             name, name_of(d));
    if (n && n->decl->kind == TYPE && !n->decl->shared) {
      n->decl->shared = 1;
      know(n->decl);
      share(w, name, n->decl, n->decl->from, n->decl->end);
    } else if (n)
      count_with(w, name, n->decl, misread);
  }
}

// The state is copied to the chip as it lies in memory, so all of it must mean the same there.
static void share(Walk *w, const char *name, Decl *of, int from, int end) {
  Unit *u = of->unit;
  for (int i = from, size = 0; i < end; i++) {
    size = is(u, i, "[") ? closing(u, i) : size; // up to there a * multiplies
    if (is(u, i, "double"))
      refuse(w, "uses %s, which has a double in it (%s:%d): make it a float", name,
             u->t[i].file, u->t[i].line);
    if (one_of(u->t[i].s, "|_Alignas|__attribute__|"))
      refuse(w, "uses %s, which has %s in it (%s:%d): the graphics chip would look for the film's "
                "variables in the wrong places", name,
             is(u, i, "_Alignas") ? "_Alignas" : u->t[i + 2].s, u->t[i].file, u->t[i].line);
    if (is(u, i, "*") && i > size)
      add_word(&now.far, u->t[declared(u, i, end)].s);
    if (u->t[i].kind == WORD && i > size && names_pointer(u, i, i + 1))
      for (int k = i, stop = find_sign(u, i, end, "|;|"); k < stop;) { // `Ref next, last;`
        add_word(&now.far, u->t[declared(u, k + 1, stop)].s);
        k = find_sign(u, k + 1, stop, "|,|");
      }
    if (u->t[i].kind != WORD)
      continue;
    Named *n = find(u, u->t[i].s, follows_tag(u, i));
    if (n && n->decl->kind == TYPE && !n->decl->shared) {
      n->decl->shared = 1;
      know(n->decl);
      share(w, name, n->decl, n->decl->from, n->decl->end);
    } else if (n && i < size)
      count_with(w, name, n->decl, 0);
  }
}

int is_copied(const Decl *d) { return d->variable && is_const(d); }

// The C from Onda has tables with room for all there can be: X_, and the whole number X_n_ says how
// many entries are in use. Only these are copied for a picture; they lie behind the state.
const char *filled(const Decl *d) {
  int name = declared(d->unit, d->at, d->end);
  if (!now.is_onda || !d->unit->film || is_copied(d) || d->inside || !ends_with(name_of(d), "_") ||
      !is(d->unit, name + 1, "[") || closing(d->unit, name + 1) + 1 != d->end)
    return 0;
  const char *count = text("%sn_", name_of(d));
  Named *n = named_in(d->unit, count, 0, 0);
  return n && n->decl->kind == VALUE ? count : 0;
}

int place_in_state(const Decl *d) {
  int i = 0;
  while (now.variables[i] != d)
    i++;
  return i;
}

// `Lie lies[] = {...}` does not say its size in a way that both sides can copy; perhaps
// `extern Lie lies[N]` does.
static Decl *sized(Decl *d) {
  const Unit *u = d->unit;
  int name = declared(u, d->at, d->end);
  if (is_copied(d) || !is(u, name + 1, "[") || !is(u, name + 2, "]"))
    return d;
  for (int k = 0; k < now.n_units && !d->local; k++)
    for (Named *n = 0; (n = next_named(now.units[k], u->t[name].s, n));) {
      Decl *e = n->decl;
      int at = e->kind == PROMISE ? declared(now.units[k], e->at, e->end) : 0;
      if (at && now.units[k]->film && is(now.units[k], at + 1, "[") &&
          !is(now.units[k], at + 2, "]"))
        return e;
    }
  return 0;
}

void take_variable(Walk *w, Decl *d) {
  if (d->variable)
    return;
  if (is_const(d)) { // is_misread() in whole.c
    if (from_engine(d))
      refuse(w, "uses %s, a table of the engine that the graphics chip reads wrongly", name_of(d));
    d->variable = 1;
    share(w, name_of(d), d, d->from, d->spec);
    count_with(w, name_of(d), d, 1);
    now.variables = one_more(now.variables, now.n_variables, sizeof *now.variables);
    now.variables[now.n_variables++] = d;
    return;
  }
  if (first_star(d) >= 0 || names_pointer(d->unit, d->from, d->spec))
    refuse(w, "uses the variable %s, a pointer: the graphics chip cannot follow it", name_of(d));
  Decl *e = sized(d);
  if (!e)
    refuse(w, "uses %s[], which changes: write its size between the [ ]", name_of(d));
  d->variable = 1;
  if (type_of_nameless(e))
    type_of_nameless(e)->shared = 1, know(type_of_nameless(e));
  share(w, name_of(d), e, e->from, e->spec);
  share(w, name_of(d), e, e->at, find_sign(e->unit, e->at, e->end, "|=|"));
  take(w, d);
  now.variables = one_more(now.variables, now.n_variables, sizeof *now.variables);
  now.variables[now.n_variables++] = d;
}

// The film is read twice, and both times this is the same declaration.
Decl *take_inside(Walk *w, int from, int spec, int at, int end) {
  const char *name = w->u->t[declared(w->u, at, end)].s;
  Decl *d = 0;
  for (int i = 0; i < now.n_variables && !d; i++)
    if (now.variables[i]->inside && now.variables[i]->unit == w->u && now.variables[i]->at == at)
      d = now.variables[i];
  if (!d) {
    d = need(sizeof *d);
    *d = (Decl){.unit = w->u, .kind = VALUE, .from = from, .spec = spec, .at = at, .end = end,
                .local = 1, .state = 2, .inside = w->d, .by = w->d, .by_at = &w->u->t[from]};
    d->first = d;
    Text nowhere = {0};
    write_decl(d, name, &nowhere, &nowhere); // takes its type
    take_variable(w, d);
    add_taken(d);
  }
  d->out = free_name(name, 0);
  return d;
}

// ---- what `const Film film = {...}` names ---------------------------------------
typedef struct {
  int from, end; // tokens
} Range;

static int field_number(Unit *u, const char *type, const char *field, const char **its_type) {
  Named *n = named_in(u, type, 0, 0);
  int i = n ? n->decl->from : u->n, number = 0;
  while (i < u->n && !is(u, i, "{"))
    i++;
  for (int close = closing(u, i++), stop; i < close; i = stop + 1) {
    int spec = after_specifiers(u, i);
    stop = find_sign(u, i, close, "|;|");
    for (int k = spec; k < stop; k = find_sign(u, k, stop, "|,|") + 1, number++)
      if (is(u, declared(u, k, stop), field)) {
        *its_type = u->t[spec - 1].s;
        return number;
      }
  }
  return -1;
}

// The value for a field, with a dot or by its place in the list; the last one counts. An empty
// range if there is none. path: { "ground", "kind", 0 }
static Range value(Unit *u, Range r, const char *type, const char *const *path) {
  const char *inner = "", *unused;
  int wanted = field_number(u, type, path[0], &inner), number = 0;
  Range found = {0, 0};
  if (is(u, r.from, "{"))
    r = (Range){r.from + 1, r.end - 1};
  for (int end; r.from < r.end; r.from = end + 1, number++) {
    end = find_sign(u, r.from, r.end, "|,|");
    Range v = {r.from, end};
    if (is(u, r.from, ".")) {
      number = field_number(u, type, u->t[r.from + 1].s, &unused);
      v.from += is(u, r.from + 2, "=") ? 3 : 2;
    }
    if (number != wanted)
      continue;
    Range deep = path[1] ? value(u, v, inner, path + 1) : v;
    if (deep.from < deep.end || is(u, v.from, "{"))
      found = deep;
  }
  return found;
}

static Named *function_in(Walk *w, Range r) { // taken; 0 if there is none
  Unit *u = w->u;
  if (is_nothing(u, r.from, r.end))
    return 0;
  while (is(u, r.from, "(") && closing(u, r.from) == r.end - 1)
    r = (Range){r.from + 1, r.end - 1};
  w->i = r.from += is(u, r.from, "&");
  Named *n = r.end == r.from + 1 ? find(u, u->t[r.from].s, 0) : 0;
  if (!n || n->decl->kind != FUNCTION)
    refuse(w, "gives something here that is not the name of a function");
  take(w, n->decl);
  return n;
}

static Walk walk_in(Decl *d) { return (Walk){.u = d->unit, .d = d, .i = d->from}; }
static Range list_of(const Decl *d) { // {...} of a table
  int from = find_sign(d->unit, d->at, d->end, "|=|") + 1;
  return (Range){from, d->end};
}
static const char *out_of(const Named *n) { return n->out ? n->out : n->name; }

static Named *film_function(Decl *film, const char *a, const char *b) {
  Walk w = walk_in(film);
  return function_in(&w, value(w.u, list_of(film), "Film", (const char *[]){a, b, 0}));
}

static Decl *materials_of(Decl *film) { // 0 if there are none
  Walk w = walk_in(film);
  Range r = value(w.u, list_of(film), "Film", (const char *[]){"materials", 0});
  if (is_nothing(w.u, r.from, r.end))
    return 0;
  w.i = r.from;
  Named *n = r.end == r.from + 1 ? find(w.u, w.u->t[r.from].s, 0) : 0;
  if (!n || n->decl->kind != VALUE || !is_const(n->decl) ||
      !is(n->decl->unit, list_of(n->decl).from, "{"))
    refuse(&w, "needs materials that are a const list: the graphics chip has to know their paint "
               "functions beforehand");
  if (n->decl != film) {
    n->decl->by = film;
    n->decl->by_at = &w.u->t[w.i];
  }
  return n->decl;
}

// Calls the function that each material has in this field, or gives the other thing. One line for
// each entry. The last of two with one number counts, so the last comes first. Returns the words of
// all it calls, without those of real calls.
static int write_calls(Decl *film, Text *o, const char *field, const char *given,
                       const char *other) {
  const char *const path[] = {field, 0};
  Decl *table = materials_of(film);
  char *lines = "";
  int own = 0;
  if (table) {
    Walk w = walk_in(table);
    Range all = list_of(table);
    char *number = "0";
    int more = 0; // entries since the one that gave its number
    for (int i = all.from + 1, end; i < all.end - 1; i = end + 1, more++) {
      end = find_sign(w.u, i, all.end - 1, "|,|");
      int whole = 1;
      if (is(w.u, i, "[")) {
        int close = closing(w.u, i);
        Text t = {.of = table};
        w.i = i;
        if (has(w.u, i, close, "..."))
          refuse(&w, "gives one entry to several materials: write an entry for each");
        write_expression(table, i + 1, close, &t);
        number = text("%.*s", t.n, t.s);
        more = 0;
        whole = is(w.u, close + 1, "=");
        i = close + 1 + whole;
      }
      Named *n = function_in(&w, value(w.u, (Range){i, end}, "Material", path));
      if (n)
        own = add_words(own, own_words(n->decl));
      if (n || whole)
        lines = mine("  if (@s->mat == (%s) + %d)\n    return %s;\n%s", number, more,
                     n ? mine("%s(%s)", out_of(n), given) : other, lines);
    }
  }
  put(o, lines);
  put(o, mine("  return %s;\n}\n", other));
  return own;
}

static void write_paint_and_flow(Decl *film, Text *o) {
  put(o, mine("template <typename @F, typename @S>\n"
              "%sV film_paint(@F @f, @S @s) {\n",
              now.paint_call ? "__attribute__((noinline)) " : ""));
  now.paint_own = write_calls(film, o, "paint", mine("@f, @s"), mine("@f->ink[0][0]"));
  put(o, mine("template <typename @F, typename @S, typename @W>\n"
              "void film_flow(@F @f, @S @s, @W @w) {\n"));
  write_calls(film, o, "flow", mine("@f, @s, @w"), "");
}

static void write_film(Decl *film, Text *o) { // these are there whether the film has them or not
  Named *light = film_function(film, "light", 0), *kind = film_function(film, "ground", "kind"),
        *x = film_function(film, "path", "x"), *y = film_function(film, "path", "y");
  write_paint_and_flow(film, o);
  put(o, mine("template <typename @F, typename @S>\n"
              "V film_light(@F @f, @S @s, V @c) { return %s; }\n",
              light ? mine("%s(@f, @s, @c)", out_of(light)) : mine("@c")));
  put(o, mine("int film_kind(V @p, V @n) { return %s; }\n",
              kind ? mine("%s(@p, @n)", out_of(kind)) : "-1"));
  put(o, mine("float film_path_x(float @z) { return %s; }\n",
              x ? mine("%s(@z)", out_of(x)) : "0"));
  put(o, mine("float film_path_y(float @z) { return %s; }\n",
              y ? mine("%s(@z)", out_of(y)) : "0"));
}

// ---- reading --------------------------------------------------------------------
char *as_cc_writes(const char *path) {
  Text o = {0};
  for (; *path; path++)
    put(&o, *path == '"' || *path == '\\' ? text("\\%c", *path) : (char[]){*path, 0});
  return string(&o);
}

// The macros stand in the text already, and cc would put them in a second time. So it forgets each
// where it is defined, also its own: `#define __weak` only takes another's place.
static FILE *without_macros(const char *s) {
  FILE *f = scratch_file();
  for (int n; *s; s += n) {
    n = strcspn(s, "\n");
    if (strncmp(s, "#define ", 8))
      fwrite(s, 1, n, f);
    else
      fprintf(f, "#undef %.*s", (int)strcspn(s + 8, " (\n"), s + 8);
    n += s[n] != 0;
    fputc('\n', f);
  }
  rewind(f);
  return f;
}

// Runs cc for each file, some at a time, with the text of read[i] if there are any, and gives back
// what each writes. A text that is no C ends here.
static char **ask_cc(char **argv[], char *const read[], int n) {
  struct { pid_t pid; FILE *out, *said; } *file = need(sizeof *file * n);
  char **out = need(sizeof *out * n), *crash = 0, *c;
  int most = 2 * fast_cores(), next = 0, live = 0, bad = 0, i;
  for (int status; next < n || live; live--) {
    for (; next < n && live < most; next++, live++) {
      FILE *in = read ? without_macros(read[next]) : 0;
      file[next].out = scratch_file(), file[next].said = scratch_file();
      file[next].pid = start(cc_with(argv[next]), in ? fileno(in) : -1, fileno(file[next].out),
                             fileno(file[next].said));
      if (in)
        fclose(in);
    }
    pid_t p = wait_child(&status);
    for (i = 0; file[i].pid != p; i++)
      ;
    out[i] = contents(file[i].out); // closes it: a film may have more files than a program may open
    char *words = contents(file[i].said);
    file[i].pid = 0;
    if ((c = crashed(status, status ? words : "")))
      crash = c;
    bad |= status;
  }
  if (bad)
    give_up(crash ? text("cc does not understand its code: %s", crash)
                  : "cc does not understand its code");
  return out;
}

// Through cc -E. What follows may rely on it that the text is C, for cc is asked that as well: of
// this text and not of the file, which may be saved in between.
static void read_c(Names film, int is_onda, const char *engine, const char *own_headers,
                   const char *made) {
  Names own = list_dir(engine, is_c);
  int n = film.n + own.n;
  char ***argv = need(sizeof *argv * n);
  now.units = need(sizeof *now.units * n);
  for (int i = 0; i < n; i++) {
    char *file = i < film.n ? film.v[i] : text("%s/%s", engine, own.v[i - film.n]);
    char *more[] = {"-E", "-dD", "-I", (char *)engine, file, 0, 0, 0, 0, 0, 0};
    int is_both = i >= film.n && made && same(own.v[i - film.n], "both.c");
    if (i < film.n ? is_onda : is_both) {
      more[5] = "-DONDA_CHIP=2";
      more[6] = "-I";
      more[7] = (char *)own_headers;
    }
    if (is_both) {
      more[8] = "-I";
      more[9] = (char *)made;
    }
    argv[i] = memcpy(need(sizeof more), more, sizeof more);
  }
  char **read = ask_cc(argv, 0, n);
  for (int i = 0; i < n; i++) {
    static char *more[] = {"-fsyntax-only", "-w", "-x", "cpp-output", "-", 0};
    argv[i] = more;
  }
  ask_cc(argv, read, n);
  for (int i = 0; i < n; i++) {
    now.units[i] = read_unit(i < film.n ? film.v[i] : own.v[i - film.n], read[i], i < film.n);
    if (!now.units[i])
      give_up("cc does not understand its code");
  }
  now.n_units = n;
  choose_ours();
  list_engine_words();
}

// ---- writing --------------------------------------------------------------------
// `typedef struct Place Place;`: are the type and the struct of that name one?
static int is_twin(const Named *type, const char *tag) {
  const Decl *d = type->decl;
  for (int i = d->from; i < d->end; i++)
    if (d->kind == TYPE && follows_tag(d->unit, i) && same(d->unit->t[i].s, tag))
      return 1;
  return 0;
}

static void give_names(int film, int tags) {
  for (int k = 0; k < now.n_taken; k++) {
    Decl *d = now.taken[k];
    Unit *u = d->unit;
    for (int i = d->name; i < d->name + d->n_names; i++) {
      Named *n = &u->names[i], *twin;
      if (n->tag != tags || from_engine(n->decl) == film)
        continue;
      twin = tags ? named_in(u, n->name, 0, 0) : 0;
      if (twin && is_twin(twin, n->name) && film && from_engine(twin->decl)) {
        Walk w = walk_in(n->decl);
        refuse(&w, "has the name of a struct of the engine: call it something else");
      }
      if (twin && is_twin(twin, n->name) && first_named(twin)->out)
        n->out = first_named(twin)->out;
      else
        n->out = free_name(n->name, !film);
    }
  }
}

static const char *own_out(const Decl *d) { // of a function or a variable
  if (d->inside)
    return d->out;
  return d->n_names ? out_of(&d->unit->names[d->name]) : "";
}

// These keep the order of the files, for C wants each before it is used, as Metal does: types, and
// the tables that they need.
static void write_types(Text *o, void (*write)(Decl *d, Text *o)) {
  char *done = need(now.n_taken);
  for (int k = 0; k < now.n_units; k++)
    for (int i = 0; i < now.units[k]->n_decls; i++) {
      Decl *d = now.units[k]->decls[i];
      if (d->kind == PROMISE || first_of(d)->state != 2)
        continue;
      for (int t = 0; t < now.n_taken; t++)
        if ((now.taken[t] == d->first || now.taken[t]->inside == d->first) && !done[t]) {
          done[t] = 1;
          write(now.taken[t], o);
        }
    }
}
static void as_metal(Decl *d, Text *o) {
  if (!d->only_glue && (d->kind == TYPE || d->early))
    write_decl(d, own_out(d), o, o);
}

// The same in C for the glue, which gets the engine's types from onda.h. Of the film's tables it
// knows only those that sizes are made from, and names of values stand between [ ] or in them.
static void as_c(Decl *of, int from, int end, Text *o) {
  Unit *u = of->unit;
  int itself = of->inside ? declared(u, of->at, of->end) : -1; // no other declaration knows it
  char *own = own_names(of);
  for (int i = from, size = 0; i < end; i++) {
    if (one_of(u->t[i].s, "|static|extern|"))
      continue;
    size = is(u, i, "[") && i > size ? closing(u, i) : size;
    int field = is(u, i - 1, ".") || is(u, i - 1, "->") || own[i - of->from];
    Named *n = u->t[i].kind == WORD && !field ? find(u, u->t[i].s, follows_tag(u, i)) : 0;
    int known = n && n->out && !from_engine(n->decl) &&
                (n->decl->kind == TYPE || (n->decl->counted && (i < size || of->counted)));
    put(o, i == itself ? of->out : known ? n->out : u->t[i].s);
    put(o, is(u, i, ";") || is(u, i, "{") ? "\n" : " ");
  }
}
static const char *name_of_nameless(const Decl *type) { // the same for all that is made of it
  int file = 0;
  while (now.units[file] != type->unit)
    file++;
  return mine("@type_%d_%d ", file, type->from);
}
static void type_as_c(Decl *d, Text *o) {
  Decl *type = d->kind == VALUE ? type_of_nameless(d) : 0;
  if (from_engine(d) || d->kind == FUNCTION || !(d->shared || d->counted))
    return;
  if (d->counted) {
    put(o, "static __attribute__((unused)) ");
    if (type)
      put(o, name_of_nameless(type));
    else
      as_c(d, d->from, type_end(d), o);
    as_c(d, d->at, d->end, o);
  } else {
    int nameless = is_nameless(d) && !is(d->unit, d->from, "typedef");
    put(o, nameless ? "typedef " : "");
    as_c(d, d->from, d->end, o);
    put(o, nameless ? name_of_nameless(d) : "");
  }
  put(o, ";\n");
}

static void tell_calls(Text *o) {
  const char *before = "// real calls: ";
  for (int i = 0; i < now.n_taken; i++)
    if (now.taken[i]->call) {
      put(o, text("%s%s", before, name_of(now.taken[i])));
      before = ", ";
    }
  if (now.paint_call)
    put(o, text("%sfilm_paint", before));
  put(o, *before == ',' || now.paint_call ? "\n" : "");
}

static void write_functions(Text *o, Text *tables) {
  for (int i = 0; i < now.n_taken; i++)
    if (now.taken[i]->kind == FUNCTION)
      write_decl(now.taken[i], own_out(now.taken[i]), o, tables);
}

// The glue knows where cc puts the variables and defines these names (write_places). Should Metal
// put one elsewhere, its text does not compile: better than a film in wrong colours.
static void write_checks(Text *o) {
  const char *why = "does not lie in the same place in C and on the graphics chip";
  put(o, mine("#line 1 \"the film's state\"\n#ifdef @size\n"));
  put(o, mine("static_assert(sizeof(FilmState) == @size, "
              "\"the film's state %s\");\n", why));
  for (int i = 0; i < now.n_variables; i++)
    put(o, mine("static_assert(__builtin_offsetof(FilmState, %s) == @%d, \"%s %s\");\n",
                own_out(now.variables[i]), i, name_of(now.variables[i]), why));
  put(o, "#endif\n");
}

// Does this pointer point at what was said? (check_pointer in metal.c)
static void write_points(Text *o) {
  static const char *const before[] = {"const", "volatile", "const volatile", "device", "constant",
                                       "thread"};
  put(o, mine("template <typename @T> struct @bare { typedef @T type; };\n"));
  for (int i = 0; i < 6; i++)
    put(o, mine("template <typename @T> struct @bare<%s @T%s> {\n"
                "  typedef typename @bare<@T>::type type;\n};\n", before[i], i < 3 ? "" : " *"));
  put(o, mine("template <typename @P, typename @T> constexpr bool @points() {\n"
              "  typedef typename @bare<@P>::type @A;\n  typedef typename @bare<@T>::type @B;\n"
              "  if (metal::is_same_v<@A, ulong>) // an address of the Mac's memory\n"
              "    return false;\n"
              "  return !metal::is_pointer_v<@P> || metal::is_same_v<@A, @B> ||\n"
              "         (metal::is_arithmetic_v<@A> && metal::is_arithmetic_v<@B> &&\n"
              "          sizeof(@A) == sizeof(@B) &&\n"
              "          metal::is_signed_v<@A> == metal::is_signed_v<@B> &&\n"
              "          metal::is_floating_point_v<@A> == metal::is_floating_point_v<@B>);\n}\n"));
}

// Metal divides an unsigned constant from 2^32 - 128 up wrongly: 4294967289u % b, or -7 % b with an
// unsigned b. So it must not know what is divided either. An operator for that leaves the order,
// the types and the text as in C, and works out nothing twice.
static void write_dividing(Text *o) {
  put(o, mine("template <typename @T> struct @Divisor {\n  @T @n;\n  int @zero;\n};\n"
              "template <typename @A>\n"
              "inline auto @hidden(@A @a, int @zero) { return @a ^ @zero; }\n"
              "inline float @hidden(float @a, int) { return @a; }\n"));
  for (const char *sign = "/%"; *sign; sign++)
    put(o, mine("template <typename @A, typename @T>\n"
                "inline auto operator%c(@A @a, @Divisor<@T> @d) {\n"
                "  return @hidden(@a, @d.@zero) %c @d.@n;\n}\n"
                "template <typename @A, typename @T>\n"
                "inline thread @A &operator%c=(thread @A &@a, @Divisor<@T> @d) {\n"
                "  return @a = @a %c @d;\n}\n", *sign, *sign, *sign, *sign));
}

static void write_top(Text *o) { // types, tables, state
  put(o, mine("static inline int @abs(int @x) { return @x < 0 ? -@x : @x; }\n"));
  write_points(o);
  write_dividing(o);
  put(o, mine("template <typename @T> struct @Filled { // its table begins so far behind it\n"
              "  int @from;\n  constant @T *@at() constant {\n"
              "    return (constant @T *)((constant char *)this + @from);\n  }\n};\n"));
  write_types(o, as_metal);
  for (int i = 0; i < now.n_taken; i++)
    if (now.taken[i]->kind == VALUE && !now.taken[i]->early && !now.taken[i]->inside &&
        !now.taken[i]->only_glue && (!now.taken[i]->variable || is_const(now.taken[i])))
      write_decl(now.taken[i], own_out(now.taken[i]), o, o);
  put(o, "struct FilmState {\n");
  for (int i = 0; i < now.n_variables; i++)
    write_field(sized(now.variables[i]), own_out(now.variables[i]), o);
  put(o, mine("  int @zero;\n};\n"));
  write_checks(o);
}

// What / and % divide by (write_division in metal.c). That zero is 0, only the running film knows.
static void write_divisor(Text *o) {
  static const char *const types[] = {"int", "uint", "long", "ulong"};
  put(o, mine("#line 1 \"division\"\nfloat @divisor(float @n) { return @n; }\n"));
  for (int i = 0; i < 4; i++)
    put(o, mine("@Divisor<%s> @divisor(%s @n) {\n"
                "  return {@n ^ %s(this->state.@zero), this->state.@zero};\n}\n",
                types[i], types[i], types[i]));
}

// int(x) of the language (onda-run.h). The chip's cast stops at the ends and makes 0 of NaN, as
// tests/bridge/maths.m asks it for every float. But what Metal's compiler works out by itself does
// not: int(1e10) becomes 0. So it must not know x, whose bits go through that zero, too.
static void write_whole(Text *o) {
  put(o, mine("#line 1 \"int\"\nint int_(float @x) {\n"
              "  return int(as_type<float>(as_type<int>(@x) ^ this->state.@zero));\n}\n"));
}

// What was taken from C, in place of the line that starts with mark.
static char *insert(char *chip, const char *mark, const char *taken_text) {
  char *at = strstr(chip, mark);
  int line = 2; // of what follows
  if (!at)
    give_up(text("engine/chip.metal has no line %s", mark));
  for (char *p = chip; p < at; p++)
    line += *p == '\n';
  return text("%.*s#pragma clang diagnostic push\n"
              "#pragma clang diagnostic ignored \"-Wunused\"\n"
              // C lets an int start a float
              "#pragma clang diagnostic ignored \"-Wc++11-narrowing\"\n"
              "%s\n#pragma clang diagnostic pop\n#line %d \"chip.metal\"\n%s",
              (int)(at - chip), chip, taken_text, line, at + strcspn(at, "\n") + 1);
}

// `#define onda1_0 (10000048 - 10000000)` for each variable, letter by letter: only cc knows
// the numbers, and it cannot make a string of them. Returns how many letters.
static int write_number(const char *name, const char *number, Text *o) {
  const char *before = mine("#define @%s (1", name), *behind = " - 10000000)";
  put(o, "\n    ");
  for (const char *p = before; *p; p++)
    put(o, text("'%c', ", *p));
  put(o, mine("@DIGITS(%s),", number));
  for (const char *p = behind; *p; p++)
    put(o, text(" '%c',", *p));
  put(o, " '\\n',");
  return strlen(before) + strlen(behind) + 8; // seven digits and the end of the line
}
static int write_places(Text *o) {
  int n = write_number("size", mine("sizeof(@State)"), o);
  for (int i = 0; i < now.n_variables; i++) {
    const Decl *d = now.variables[i];
    const char *out = own_out(d);
    n += write_number(text("%d", i), mine("__builtin_offsetof(@State, @v%d)", i), o);
    if (is_copied(d) && is(d->unit, declared(d->unit, d->at, d->end) + 2, "]"))
      n += write_number(text("count_%d", i), text("sizeof %s / sizeof *%s", out, out), o);
  }
  return n;
}

static void write_variable_as_c(int number, const char *as, const char *behind, Text *o) {
  Decl *d = sized(now.variables[number]);
  int name = declared(d->unit, d->at, d->end);
  if (type_of_nameless(d))
    put(o, name_of_nameless(type_of_nameless(d)));
  else // type_as_c() has written what is in it
    as_c(d, d->from, type_end(d), o);
  as_c(d, d->at, name, o);
  put(o, as);
  as_c(d, name + 1, find_sign(d->unit, d->at, d->end, "|=|"), o);
  put(o, text("%s;\n", behind));
}

static void write_state_as_c(Text *o) { // as many bytes, at the places the chip expects
  for (int i = 0; i < now.n_variables; i++) {
    Decl *d = sized(now.variables[i]);
    if (is_copied(d) || filled(d))
      continue;
    if (!d->local) {
      put(o, "extern "); // under a name of ours, for the film's may be that of a type here
      write_variable_as_c(i, mine("@v%d", i), text(" __asm__(\"_%s\")", name_of(d)), o);
    }
  }
  put(o, "typedef struct {\n");
  for (int i = 0; i < now.n_variables; i++)
    if (is_copied(now.variables[i]))
      put(o, mine("__typeof__(%s) @v%d;\n", own_out(now.variables[i]), i));
    else if (filled(now.variables[i]))
      put(o, mine("int @v%d;\n", i));
    else
      write_variable_as_c(i, mine("@v%d", i), "", o);
  put(o, mine("  int @zero;\n} @State;\n"));
}

static int is_handed_out(int number, int file) { // by that file of the film
  const Decl *d = now.variables[number];
  return d->local && !is_copied(d) && d->unit == now.units[file];
}

static int hands_out(int file) {
  for (int i = 0; i < now.n_variables; i++)
    if (is_handed_out(i, file))
      return 1;
  return 0;
}

// The film's file and behind it `void onda1_state_2(const void **onda1_at, ...)`, which tells where
// its static variables lie, and how many bytes of a filled table are in use. What cc says still
// names the film's file and line.
static char *write_film_file(int file) {
  Text o = {0};
  char *own = read_file(now.units[file]->file, 0);
  if (!own)
    give_up(text("cannot read %s", now.units[file]->file));
  put(&o, text("#line 1 \"%s\"\n", as_cc_writes(now.units[file]->file)));
  put(&o, own);
  put(&o, "\n#line 1 \"made by onda\"\n");
  for (int i = 0; i < now.n_variables; i++)
    if (is_handed_out(i, file))
      put(&o, text("#undef %s\n", name_of(now.variables[i])));
  const char *head = mine("void @state_%d(const void **@at, __SIZE_TYPE__ *@bytes)", file);
  put(&o, text("%s;\n%s {\n", head, head));
  for (int i = 0; i < now.n_variables; i++)
    if (is_handed_out(i, file))
      put(&o, mine("  @at[%d] = (const void *)&%s;\n", i, name_of(now.variables[i])));
  for (int i = 0; i < now.n_variables; i++)
    if (is_handed_out(i, file) && filled(now.variables[i]))
      put(&o, mine("  @bytes[%d] = %s * sizeof *%s;\n", i, filled(now.variables[i]),
                   name_of(now.variables[i])));
  put(&o, mine("  (void)@bytes;\n}\n"));
  return string(&o);
}

// The numbers of write_places have seven digits. If the state is larger, what takes more than its
// share is named, and there is always such a variable.
static void write_limit(Text *o) {
  for (int i = 0; i < now.n_variables; i++)
    put(o, mine("_Static_assert(sizeof(@State) < 10000000 || sizeof ((@State *)0)->@v%d < "
                "sizeof(@State) / %d,\n  \"the film's variable %s is too large: all that is read "
                "for each stroke may take 10 MB together. Make it smaller, or draw with "
                "engine = c\");\n", i, now.n_variables + 1, name_of(now.variables[i])));
}

static char *write_glue(const char *metal) {
  Text o = {0}, places = {0};
  int n_places = write_places(&places);
  metal = text("#line 1 \"chip.metal\"\n%s", metal);
  put(&o, "// Made by onda: the text for the graphics chip, and the film's variables it reads.\n"
          "#include \"onda.h\"\n\n");
  write_types(&o, type_as_c);
  write_state_as_c(&o);
  for (int k = 0; k < now.n_units; k++)
    if (hands_out(k))
      put(&o, mine("void @state_%d(const void **@at, __SIZE_TYPE__ *@bytes);\n", k));
  // The engine calls these two onda_film_state and onda_chip_text. Only the linker needs to know.
  put(&o, mine("\n__SIZE_TYPE__ @film_state(void *@to) __asm__(\"_onda_film_state\");\n"
               "__SIZE_TYPE__ @film_state(void *@to) { // to 0: only the size\n"
               "  @State *@s = @to;\n  __SIZE_TYPE__ @end = sizeof(@State);\n"));
  if (now.n_variables)
    put(&o, mine("  const void *@at[%d];\n  __SIZE_TYPE__ @bytes[%d];\n", now.n_variables,
                 now.n_variables));
  for (int k = 0; k < now.n_units; k++)
    if (hands_out(k))
      put(&o, mine("  @state_%d(@at, @bytes);\n", k));
  put(&o, now.n_variables ? mine("  (void)@bytes;\n") : "");
  put(&o, mine("  if (@s)\n    @s->@zero = 0;\n"));
  for (int i = 0; i < now.n_variables; i++) // each table begins at a multiple of 16
    if (filled(now.variables[i]))
      put(&o, mine("  @end = (@end + 15) / 16 * 16;\n  if (@s) {\n"
                   "    @s->@v%d = (int)(@end - __builtin_offsetof(@State, @v%d));\n"
                   "    __builtin_memcpy((char *)@to + @end, @at[%d], @bytes[%d]);\n  }\n"
                   "  @end += @bytes[%d];\n", i, i, i, i, i));
  put(&o, mine("  if (!@s)\n    return @end;\n"));
  for (int i = 0; i < now.n_variables; i++) {
    const Decl *d = now.variables[i];
    if (filled(d))
      continue;
    put(&o, d->local && !is_copied(d) ? "" // one may be volatile
            : mine("  @at[%d] = (const void *)&%s;\n", i,
                   is_copied(d) ? own_out(d) : mine("@v%d", i)));
    put(&o, mine("  __builtin_memcpy((void *)&@s->@v%d, @at[%d], sizeof @s->@v%d);\n", i, i, i));
  }
  put(&o, mine("  return @end;\n}\n\n"
               "#define @DIGIT(n, ten) '0' + (n) / (ten) %% 10\n#define @DIGITS(n) "));
  for (int ten = 1000000; ten; ten /= 10)
    put(&o, mine("@DIGIT(n, %d)%s", ten, ten > 1 ? ", " : "\n"));
  write_limit(&o);
  put(&o, mine("// Read as one text: first where cc puts the variables.\n"
               "typedef const struct {\n  char @places[%d], @text[];\n} @Text;\n"
               "extern @Text @chip_text __asm__(\"_onda_chip_text\");\n"
               "@Text @chip_text = {\n    {", n_places));
  put(&o, string(&places));
  put(&o, "\n    }, {");
  for (int open = 0; *metal; metal++) {
    if (!open)
      put(&o, "\n    \"");
    open = *metal != '\n';
    char c[3] = {*metal, 0, 0};
    put(&o, !open ? "\\n\"" : *metal == '"' ? "\\\"" : *metal == '\\' ? "\\\\" : c);
    if (open && !metal[1])
      put(&o, "\"");
  }
  put(&o, "}};\n");
  return string(&o);
}

// ---- names a film cannot have ---------------------------------------------------
// Those of types are read as types everywhere (is_type_word). A film may have such a name where C
// does not know the type, as for ptrdiff_t without <stddef.h>.
static void check_film_names(void) {
  for (int k = 0; k < now.n_units && now.units[k]->film; k++) {
    Unit *u = now.units[k];
    for (int i = 0; i < u->n_names; i++) {
      Named *n = &u->names[i];
      Walk w = walk_in(n->decl);
      if (n->decl->kind != TYPE && n->decl->kind != PROMISE && !n->decl->local &&
          one_of(n->name, "|onda_film_state|onda_chip_text|")) // write_glue()
        refuse(&w, "has a name that the engine needs for the graphics chip: call it something "
                   "else, or make it static");
      if (is(u, n->decl->from, "typedef") && !n->tag && is_type_word(n->name))
        refuse(&w, CALLED_LIKE_A_TYPE, n->name);
    }
    for (int i = 0; i < u->n_decls; i++) {
      Walk w = walk_in(u->decls[i]);
      if (!is(u, u->decls[i]->from, "typedef"))
        check_names(&w, 0);
    }
  }
}

// ---- the whole ------------------------------------------------------------------
Bridge bridge(Names film_files, int is_onda, const char *engine, const char *own,
              const char *made) {
  Names used;
  Text top = {0}, functions = {0}, tables = {0}, nowhere = {0};
  memset(&now, 0, sizeof now);
  now.is_onda = is_onda;
  if (setjmp(now.cannot))
    return (Bridge){.reason = now.reason};
  now.engine_path = as_cc_writes(text("%s/", engine));
  char *path = text("%s/chip.metal", engine), *chip = read_file(path, 0);
  if (!chip)
    give_up(text("cannot read %s", path));
  now.macros = read_metal(chip, &now.hand, &used);
  read_c(film_files, is_onda, engine, own, made);
  Named *film = in_files(1, "film", 0, 1);
  if (!film || film->decl->kind != VALUE || !is(film->decl->unit, list_of(film->decl).from, "{"))
    give_up("no .c file defines `const Film film = {...}`");
  check_film_names();
  add_word(&used, "V"); // the film's functions have it
  for (int i = 0; i < used.n; i++) {
    Named *n = chip_has(used.v[i]) ? 0 : in_files(0, used.v[i], 0, 1);
    if (!n && !chip_has(used.v[i]))
      n = in_files(0, used.v[i], 0, 0);
    if (!n)
      continue; // Metal has it
    Walk w = walk_in(n->decl);
    if (n->decl->kind == VALUE && !is_const(n->decl))
      refuse(&w, "is a variable of the engine that chip.metal uses and does not declare");
    take(&w, n->decl);
  }
  write_film(film->decl, &nowhere);
  choose_calls(film->decl, materials_of(film->decl));

  now.given = (Names){0, 0};
  give_names(0, 0), give_names(0, 1), give_names(1, 0), give_names(1, 1);
  tell_calls(&functions);
  write_divisor(&functions);
  write_whole(&functions);
  write_functions(&functions, &tables);
  write_film(film->decl, &functions);
  write_top(&top);
  char *metal = insert(chip, "#pragma onda functions\n", string(&functions)); // the lower one first
  metal = insert(metal, "#pragma onda types\n", text("%s%s", string(&top), string(&tables)));
  char **replaced = need(sizeof *replaced * (film_files.n + 1));
  for (int k = 0; k < film_files.n; k++)
    replaced[k] = hands_out(k) ? write_film_file(k) : 0;
  return (Bridge){.metal = metal, .glue = write_glue(metal), .film = replaced};
}
#endif
