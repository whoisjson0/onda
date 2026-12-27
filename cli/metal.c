// metal.c: writes one declaration of a C file as Metal, the C++ of the graphics chip.
//
// The two languages are close, so most words go through as they are. The rest: a pointer must say
// which memory it points into, which C does not know. So pointer parameters become template types
// and local pointers `auto`. Enums become whole numbers, tables `constant`, and the film's
// variables are read from `state`. Metal has no double: constants such as .5 become float, which no
// shade shows, and variables are refused. What cannot be said in Metal, or would mean something
// else there, is refused in words a film's author can use.
#include "cli.h"
#ifdef __APPLE__ // only a Mac has a chip to translate for
#include <ctype.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>

// ---- text -----------------------------------------------------------------------
void put(Text *o, const char *s) {
  while (*s) {
    o->s = one_more(o->s, o->n, 1);
    o->s[o->n++] = *s++;
  }
}

static const char *here(Walk *w) { return w->u->t[w->i].s; }
static int at(Walk *w, int step, const char *s) { return is(w->u, w->i + step, s); }

// The text is a part of the program, and a program that changes makes all shots be drawn again. So
// nothing in it tells of comments, spaces or line numbers of the C code; a complaint of Metal's
// names the file and the function instead.
static void say(Walk *w, const char *s) {
  Text *o = w->out;
  if (o->of != w->d) {
    const char *file = w->u->t[w->d->from].file, *slash = strrchr(file, '/');
    put(o, text("\n#line 1 \"%s: %s\"\n", slash ? slash + 1 : file, name_of(w->d)));
    o->of = w->d;
  }
  char last = o->n ? o->s[o->n - 1] : '\n';
  int tight = strchr("([.\n", last) || (last == '>' && o->s[o->n - 2] == '-') || !*s ||
              one_of(s, "|)|]|[|,|;|.|->|") || (same(s, "(") && isalnum((unsigned char)last));
  if (!tight)
    put(o, " ");
  put(o, s);
  if (one_of(s, "|;|{|}|"))
    put(o, "\n");
}
static void swap(Walk *w, const char *s) { // s instead of this word
  say(w, s);
  w->i++;
}
static void copy(Walk *w) { swap(w, here(w)); }

// ---- names inside a function ----------------------------------------------------
Local *local(const Walk *w, const char *name, int tag) {
  for (int i = w->n_locals; i--;)
    if (same(w->locals[i].name, name) && !w->locals[i].tag == !tag)
      return &w->locals[i];
  return 0;
}
static void add_local(Walk *w, Local l) {
  w->locals = one_more(w->locals, w->n_locals, sizeof *w->locals);
  w->locals[w->n_locals++] = l;
}

int is_type(const Walk *w, int i) {
  const char *s = w->u->t[i].s;
  if (is_type_word(s) || is_type_mark(s))
    return 1;
  Named *n = w->u->t[i].kind != WORD || local(w, s, 0) ? 0 : named_in(w->u, s, 0, 0);
  if (!n || n->decl->kind != TYPE || !is(w->u, n->decl->from, "typedef"))
    return 0;
  int k = after_specifiers(w->u, n->decl->from); // what is before that may be `enum { ASH, ELM }`
  while (k < n->decl->end && !same(w->u->t[k].s, s))
    k++;
  return k < n->decl->end;
}

// ---- expressions ----------------------------------------------------------------
static void write_until(Walk *w, int end);
static void write_specifiers(Walk *w, int end, int table);

int is_change(const Token *t) {
  const char *s = t->s;
  return t->kind == SIGN && (same(s, "++") || same(s, "--") ||
                             (s[strlen(s) - 1] == '=' && !one_of(s, "|==|!=|<=|>=|")));
}

// A paint function runs for thousands of strokes at once and may only read. And what a pointer in
// the film's variables points at is not in the memory of the graphics chip.
static void check_use(Walk *w, const Decl *d) {
  const Unit *u = w->u;
  int i = w->i + 1;
  while (is(u, i, "[") || is(u, i, ".") || is(u, i, "->")) {
    int far = is(u, i, "[") ? 0 : leads_away(w, i + 2);
    if (is(u, i, "["))
      i = closing(u, i) + 1;
    else if (far > 0 || (far < 0 && is_far(u->t[i + 1].s)))
      refuse(w, "follows the pointer %s in %s, which the graphics chip cannot do", u->t[i + 1].s,
             name_of(d));
    else
      i += 2;
  }
  if (is_change(&u->t[i]) || at(w, -1, "++") || at(w, -1, "--"))
    refuse(w, "changes %s: a function that paints may only read the film's variables", name_of(d));
}

static int is_measured(Walk *w) { // sizeof(table), sizeof *(table)
  int i = -1;
  while (at(w, i, "(") || at(w, i, "*"))
    i--;
  return at(w, i, "sizeof");
}

static void write_variable(Walk *w, Decl *d, const char *out) {
  const char *name = name_of(d);
  if (from_engine(d))
    refuse(w, "uses %s, a variable of the engine that chip.metal does not declare", name);

  if (w->d->kind != FUNCTION)
    refuse(w, "holds the address of %s, which is not const", name);
  take_variable(w, d);
  check_use(w, d);
  if (filled(d) && is_measured(w))
    refuse(w, "asks for the size of %s, of which the graphics chip has only a part", name);
  swap(w, text("this->state.%s%s", out, filled(d) ? mine(".@at()") : ""));
}

// Not the film's and not taken from the engine: something that chip.metal has, or a stranger.
static void write_stranger(Walk *w) {
  const char *s = here(w), *with_f = text("%sf", s);
  Named *stranger;
  if (same(s, "abs")) // Metal's leaves a float as it is, C's cuts it to a whole number first
    swap(w, mine("::@abs"));
  else if (chip_has(s) || is_type_word(s) ||
           one_of(s, "|__builtin_huge_valf|__builtin_inff|__builtin_nanf|"))
    copy(w);
  else if (at(w, 1, "(") && chip_has(with_f)) // C's sin is for double, sinf for float
    swap(w, with_f);
  else if ((stranger = named_in(w->u, s, 0, 0)) && from_engine(stranger->decl))
    refuse(w, "uses %s, which the engine has only for the processor: ask in the scene function and "
              "keep the answer", s);
  else if (stranger)
    refuse(w, "uses %s, which is declared but not defined anywhere", s);
  else
    refuse(w, "uses %s, which the graphics chip does not have", s);
}

// 'a', 1.5 and a < b have another size in Metal. So only the size of a type or of a thing with a
// name may be asked.
static void check_size(Walk *w) {
  const Unit *u = w->u;
  int i = w->i + 1, end;
  while (is(u, i, "*"))
    i++;
  end = is(u, i, "(") ? closing(u, i) : i + 1;
  for (; i < end && !is(u, i, "{"); i++) {
    const Token *t = &u->t[i];
    int call = t->kind == WORD && is(u, i + 1, "(") && !is_type(w, i);
    int number = t->kind == NUMBER && !is(u, i - 2, "*"); // not that of `((Plan *)0)->cam`
    if (call || number || (t->kind == QUOTED && *t->s == '\'') ||
        (t->kind == SIGN && !one_of(t->s, "|(|)|[|*|&|.|->|")))
      refuse(w, "asks for the size of something it works out, which is another in Metal: ask for "
                "the size of a type");
    if (is(u, i, "["))
      i = closing(u, i);
  }
}

static void write_name(Walk *w) {
  const char *s = here(w);
  int tag = at(w, -1, "struct") || at(w, -1, "union");
  Local *own = local(w, s, tag);
  if (own) {
    if (at(w, 1, "(") && !tag)
      refuse(w, "calls %s, a pointer to a function: the graphics chip has none", s);
    swap(w, own->out);
    return;
  }
  if (at(w, 1, "(") && !tag)
    check_call(w);
  Named *n = find(w->u, s, tag);
  if (!n || n->decl->kind == PROMISE) {
    if (tag) // only ever pointed at, or of this function
      copy(w);
    else
      write_stranger(w);
    return;
  }
  Decl *d = n->decl;
  const char *out = n->out ? n->out : fixed(s);
  if (d->kind == VALUE && has(d->unit, d->from, d->spec, "Shot"))
    refuse(w, "uses %s, a list of shots. The graphics chip has only a copy of the shot it draws: "
              "tell shots apart by f->shot->id", s);
  if (d->kind == VALUE && !is_const(d)) {
    write_variable(w, d, out);
    return;
  }
  if (d->kind == FUNCTION && !at(w, 1, "("))
    refuse(w, "uses %s without calling it: the graphics chip has no pointers to functions", s);
  if (d->kind == VALUE && w->in_table && !is_measured(w))
    refuse(w, "holds a pointer to %s. On the graphics chip pointers in tables are lost: use the "
              "number of the entry instead", s);
  take(w, d);
  if (!is_misread(d)) {
    swap(w, out);
    return;
  }
  take_variable(w, d);
  if (w->d->kind != FUNCTION || is_measured(w)) {
    swap(w, out); // its size is all that is known there
    return;
  }
  check_use(w, d);
  swap(w, text("this->state.%s", out));
}

static void write_word(Walk *w) {
  const char *s = here(w);
  if (at(w, -1, ".") || at(w, -1, "->")) {
    if (at(w, 1, "("))
      refuse(w, "calls through %s: the graphics chip has no pointers to functions", s);
    if (is_far(s) && counts_with_pointer(w))
      refuse(w, "counts with the pointer %s in the film's variables, which is only a number on the "
                "graphics chip", s);
    check_field_pointer(w);
    swap(w, fixed(s));
  } else if (one_of(s, "|struct|union|enum|"))
    write_specifiers(w, w->i + 2, 0);
  else if (one_of(s, "|double|_Bool|long|_Alignas|"))
    write_specifiers(w, w->i + 1, 0);
  else if (one_of(s, "|goto|_Generic|__typeof__|__typeof|typeof|__auto_type|_Complex|_Atomic|"))
    refuse(w, "uses %s, which Metal does not have", s);
  else if (same(s, "_Static_assert"))
    swap(w, "static_assert");
  else if (one_of(s, "|sizeof|const|volatile|return|break|continue|case|default|char|short|int|"
                     "float|void|unsigned|signed|else|")) {
    if (same(s, "sizeof"))
      check_size(w);
    copy(w);
  }
  else
    write_name(w);
}

// `((void *)0)` is NULL. `((Plan *)0)->cam` only asks for a type. Others are refused.
static int write_cast(Walk *w) {
  const Unit *u = w->u;
  int close = closing(u, w->i), first = w->i + 1;
  if (!is_type(w, first))
    return 0;
  if (!is(u, close - 1, "*")) {
    if (!at(w, -1, "sizeof"))
      check_cast(w);
    return 0;
  }
  if (!is(u, close + 1, "0"))
    refuse(w, "makes a pointer with a cast: the graphics chip has several memories and must know "
              "which one is meant");
  if (is(u, first, "void")) {
    say(w, "nullptr");
    w->i = close + 2;
    return 1;
  }
  say(w, "(constant");
  w->i += 1 + is(u, first, "const");
  write_until(w, close + 1);
  return 1;
}

int is_whole(const char *s) {
  return !strpbrk(s, s[1] == 'x' || s[1] == 'X' ? ".pP" : ".eE");
}

int is_value(const Unit *u, int i) {
  return u->t[i].kind == NUMBER || is(u, i, ")") || is(u, i, "]") ||
         (u->t[i].kind == WORD && !one_of(u->t[i].s, "|return|case|"));
}

// C compares with .1 as a double, and no float is .1. So `x == .1` is never true there, and with
// x = .1f, which is a little more, `x > .1` is true. *up: is the next float above .1 the one that
// Metal has to compare with to say the same? 0 if it is compared with nothing.
static int compared(Walk *w, int *up) {
  const Unit *u = w->u;
  int before = w->i - 1, after = w->i + 1, minus = 0;
  for (;; before--) {
    if (is(u, before, "-") && !is_value(u, before - 1))
      minus ^= 1;
    else if (is(u, before, "(") && is(u, after, ")") && !is_value(u, before - 1))
      after++;
    else
      break;
  }
  const char *left = u->t[before].s, *right = u->t[after].s;
  int second = one_of(left, "|<|>|<=|>=|==|!=|") && !one_of(right, "|*|/|%|+|-|<<|>>|");
  int first = one_of(right, "|<|>|<=|>=|==|!=|") && !one_of(left, "|*|/|%|+|-|<<|>>|");
  if (!first && !second)
    return 0;
  const char *sign = second ? left : right;
  if (one_of(sign, "|==|!=|"))
    refuse(w, "compares with %s, which no float is: write %sf", here(w), here(w));
  *up = one_of(sign, second ? "|<|>=|" : "|>|<=|") ^ minus;
  return 1;
}

static const char *float_beside(double wanted, int up) {
  float f = wanted;
  uint32_t bits;
  memcpy(&bits, &f, sizeof f);
  bits += up && f < wanted ? 1 : !up && f > wanted ? -1 : 0;
  memcpy(&f, &bits, sizeof f);
  return text("%.8ef", f);
}

static void write_number(Walk *w) {
  const char *s = here(w);
  int n = strlen(s), up;
  if (is_whole(s)) { // Metal's long has 64 bits, but it has no 1ll
    int digits = strcspn(s, "uUlL"), is_long = strpbrk(s + digits, "lL") != 0;
    swap(w, is_long ? text("%.*s%sl", digits, s, strpbrk(s + digits, "uU") ? "u" : "") : s);
    return;
  }
  if (strchr("fF", s[n - 1])) {
    copy(w);
    return;
  }
  double value = strtod(s, 0);
  if ((float)value != value && compared(w, &up))
    swap(w, float_beside(value, up));
  else
    swap(w, text("%.*s", n - (strchr("lL", s[n - 1]) != 0), s));
}

// ---- divisors -------------------------------------------------------------------
int unary_end(const Walk *w, int i) {
  const Unit *u = w->u;
  while (one_of(u->t[i].s, "|-|+|!|~|*|&|++|--|sizeof|"))
    i++;
  if (is(u, i, "(") && is_type(w, i + 1) && !is(u, closing(u, i) + 1, "{"))
    return unary_end(w, closing(u, i) + 1);
  i = one_of(u->t[i].s, "|(|{|") ? closing(u, i) + 1 : i + 1;
  for (;;)
    if (one_of(u->t[i].s, "|(|[|{|"))
      i = closing(u, i) + 1;
    else if (one_of(u->t[i].s, "|.|->|"))
      i += 2;
    else if (one_of(u->t[i].s, "|++|--|"))
      i++;
    else
      return i;
}

static int is_fixed(Walk *w, int i, int end) { // made of constants only
  const Unit *u = w->u;
  for (; i < end; i++) {
    const char *s = u->t[i].s;
    if (same(s, "sizeof")) {
      i = unary_end(w, i) - 1;
      continue;
    }
    if (one_of(s, "|.|->|"))
      i++;
    if (is_change(&u->t[i]))
      return 0;
    if (u->t[i].kind != WORD || is_type(w, i) || one_of(s, "|.|->|"))
      continue;
    Local *own = local(w, s, 0);
    if (own && !own->fixed)
      return 0;
    if (own)
      continue;
    Named *n = find(w->u, s, 0);
    if (!n || !(n->decl->kind == TYPE ||
                (n->decl->kind == VALUE && is_const(n->decl) && first_star(n->decl) < 0 &&
                 !is_misread(n->decl))))
      return 0;
  }
  return 1;
}

// Where the right side of an assignment ends: also at the : of a `? :` around it.
static int right_end(const Unit *u, int i) {
  for (int open = 0;; i++) {
    i = find_sign(u, i, u->n, "|,|;|)|]|}|?|:|");
    open += is(u, i, "?");
    if (!is(u, i, "?") && (!is(u, i, ":") || open-- == 0))
      return i;
  }
}

static int has_bits(const Walk *w, const char *name) { // `x.name` before w->i: `int name : 3`
  const Unit *u = w->u;
  int known = is_bit_field(w, w->i);
  if (known >= 0)
    return known;
  for (int i = 1; i + 1 < u->n; i++) // does any field have that name?
    if (is(u, i + 1, ":") && same(u->t[i].s, name) && !is(u, i - 1, "case") &&
        (u->t[i - 1].kind == WORD || is(u, i - 1, ",")))
      return 1;
  return 0;
}

// `n ? i % n : i` gives 0 for n = 0 on the chip. Metal's back end takes the % out of the branch,
// for the chip does not mind dividing by 0. A later step then takes it for proof that n is not 0,
// drops the test and, where n was chosen between 0 and something, the 0 as well. So what divides
// goes through a function (write_divisor in bridge.c), about which nothing can be proved. What it
// gives back also hides from Metal what is divided (write_dividing there).
static void write_division(Walk *w) {
  const Unit *u = w->u;
  int assigns = u->t[w->i].s[1] != 0;
  const char *sign = here(w), *left = w->i > 1 ? u->t[w->i - 1].s : "";
  int into_bits = assigns && (is(u, w->i - 2, ".") || is(u, w->i - 2, "->")) && has_bits(w, left);
  copy(w);
  int i = w->i, end = assigns ? right_end(u, i) : unary_end(w, i);
  int is_float = is(u, i, "(") && is(u, i + 1, "float") && is(u, i + 2, ")") && !assigns;
  if (is_float || w->d->kind != FUNCTION || w->in_table || is_fixed(w, i, end))
    return;
  if (into_bits) // no reference to it is possible, and the operator needs one
    refuse(w, "uses %s on the field %s, which has only a few bits: write x.%s = x.%s %c n", sign,
           left, left, left, *sign);
  say(w, mine("this->@divisor"));
  put(w->out, "(");
  write_until(w, end);
  put(w->out, ")");
}

static int is_address(const Walk *w) { // a "text" or a NULL in a table, for a pointer
  for (int i = 0; i < w->n_addresses; i++)
    if (w->addresses[i] == w->i)
      return 1;
  return 0;
}

static void write_address(Walk *w) { // not 0 is all that may be known of a text
  int text = w->u->t[w->i].kind == QUOTED;
  say(w, text ? "1" : "0");
  w->i = (at(w, 0, "(") ? closing(w->u, w->i) : w->i) + 1;
  while (text && w->u->t[w->i].kind == QUOTED)
    w->i++;
}

static void write_until(Walk *w, int end) {
  while (w->i < end) {
    int kind = w->u->t[w->i].kind;
    if (kind == SIGN && !w->in_table && w->d->kind == FUNCTION && is_change(&w->u->t[w->i]) &&
        !one_of(here(w), "|++|--|"))
      check_change(w, right_end(w->u, w->i + 1));
    if (kind == SIGN) // also in a table, an enum, a size
      check_comparison(w);
    if (is_address(w))
      write_address(w);
    else if (kind == SIGN && one_of(here(w), "|/|%|/=|%=|"))
      write_division(w);
    else if (kind == WORD)
      write_word(w);
    else if (kind == NUMBER)
      write_number(w);
    else if (at(w, 0, "(") && at(w, 1, "{"))
      refuse(w, "has statements inside an expression, which Metal does not have");
    else if (!at(w, 0, "(") || !write_cast(w))
      copy(w);
  }
}

// ---- types ----------------------------------------------------------------------
enum { FIELD, LOCAL, NEW_TYPE }; // where a declaration stands
static void write_declaration(Walk *w, int end, int how);

static int is_plain(const Unit *u, int i, int end) { // 3 or 1 << 3: surely not below 0
  int shift = end == i + 3 && is(u, i, "1") && is(u, i + 1, "<<") && u->t[i + 2].kind == NUMBER;
  return (shift && strtoul(u->t[i + 2].s, 0, 0) < 31) ||
         (end == i + 1 && u->t[i].kind == NUMBER && strtoul(u->t[i].s, 0, 0) <= INT_MAX);
}

// As in C: without a sign if no value is below 0, and long if an int has no room. Where that is not
// plain to see, Metal finds out.
static const char *enum_type(Walk *w, Unit *u, int open, char **check) {
  const char *below = "", *first = "", *its_name = "";
  int plain = 1;
  for (int i = open + 1, close = closing(u, open), end; i < close; i = end + 1) {
    const char *name = u->t[i].s;
    Local *own = local(w, name, 0);
    Named *n = own ? 0 : find(u, name, 0);
    end = find_sign(u, i, close, "|,|");
    plain &= !is(u, i + 1, "=") || is_plain(u, i + 2, end);
    if (u->t[i].kind != WORD) // what follows the last comma
      continue;
    name = own ? own->out : n && n->out ? n->out : fixed(name);
    below = text("%s%slong(%s) < 0", below, *below ? " || " : "", name);
    its_name = *first ? its_name : u->t[i].s;
    first = *first ? first : name;
  }
  // Without a value below 0 C counts with such a long as unsigned, Metal does not.
  *check = plain ? "" : text("static_assert(sizeof(%s) == 4 || (%s), \"%s:%d: the enum with %s has "
                             "a number that no int can be: write it as a const long\");\n",
                             first, below, as_cc_writes(u->t[open].file), u->t[open].line,
                             its_name);
  return plain ? "uint" : text("metal::conditional_t<(sizeof(%s) > 4), "
                               "metal::conditional_t<(%s), long, ulong>, "
                               "metal::conditional_t<(%s), int, uint>>", first, below, below);
}

// In C an enum takes any whole number, in C++ only its own. So lists of names are written on their
// own (write_lists), and what has the type is a plain number.
static void write_enum(Walk *w) {
  Unit *u = w->u, *of = u;
  int tag = u->t[w->i + 1].kind == WORD, open = w->i + 1 + tag, list = open;
  if (is(u, open, ":"))
    refuse(w, "has an enum that names its type, which is not C11");
  const char *name = u->t[w->i + 1].s;
  Local *own = tag ? local(w, name, 1) : 0;
  if (own && !is(of, list, "{"))
    list = own->tag;
  for (int i = w->i; tag && w->d->kind != FUNCTION && i > w->d->from && !is(of, list, "{"); i--)
    if (is(u, i, "enum") && is(u, i + 1, name) && is(u, i + 2, "{"))
      list = i + 2;
  Named *n = is(of, list, "{") ? 0 : find(w->u, name, 1);
  if (n) {
    take(w, n->decl);
    of = n->decl->unit;
    for (list = n->decl->from; !is(of, list, "enum") || !is(of, list + 1, n->name);)
      list++;
    list += 2;
  }
  if (!is(of, list, "{"))
    refuse(w, "uses enum %s, whose names are not known: say them in `enum %s {...}`", name, name);
  char *check;
  say(w, enum_type(w, of, list, &check));
  w->i = is(u, open, "{") ? closing(u, open) + 1 : open;
}

static void write_lists(Walk *w, int from, int end) {
  const Unit *u = w->u;
  for (int i = from; i < end; i++) {
    int open = i + 1 + (u->t[i + 1].kind == WORD);
    if (!is(u, i, "enum") || !is(u, open, "{"))
      continue;
    int close = closing(u, open);
    if (w->d->kind == FUNCTION && open == i + 2)
      add_local(w, (Local){.name = u->t[i + 1].s, .out = u->t[i + 1].s, .tag = open});
    if (w->d->kind == FUNCTION)
      for (int k = open + 1; k < close; k = find_sign(u, k, close, "|,|") + 1)
        add_local(w, (Local){.name = u->t[k].s, .out = fixed(u->t[k].s), .fixed = 1});
    w->i = i;
    copy(w);
    w->i = open;
    write_until(w, close + 1);
    put(w->out, "; ");
    char *check;
    enum_type(w, w->u, open, &check);
    put(w->out, check);
  }
  w->i = from;
}

static void write_struct(Walk *w, int end) {
  const Unit *u = w->u;
  copy(w);
  if (w->d->kind == FUNCTION && u->t[w->i].kind == WORD && at(w, 1, "{")) { // hides an outer one
    const char *name = here(w), *out = free_name(name, 0);
    add_local(w, (Local){.name = name, .out = out, .tag = w->i + 1});
    swap(w, out);
  } else if (u->t[w->i].kind == WORD) {
    Named *n = find(w->u, here(w), 1);
    write_name(w);
    if (at(w, 0, "{") && n && n->decl != w->d) { // a table and its type declared in one go
      w->i = closing(u, w->i) + 1;
      return;
    }
  }
  if (w->i >= end || !at(w, 0, "{"))
    return;
  int close = closing(u, w->i);
  copy(w);
  while (w->i < close)
    write_declaration(w, find_sign(u, w->i, close, "|;|"), FIELD);
  copy(w);
}

static _Noreturn void refuse_double(Walk *w, int end) { // end: of the specifiers
  while (is(w->u, end, "*") || is(w->u, end, "const"))
    end++;
  if (w->d->kind == FUNCTION && w->i < w->d->at)
    refuse(w, "gives back a double; the graphics chip has only float");
  if (w->u->t[end].kind == WORD)
    refuse(w, "has a double, %s; the graphics chip has only float", w->u->t[end].s);
  refuse(w, "works with double; the graphics chip has only float");
}

// `static const struct Place`. table: it stands in the chip's constant memory, or is pointed at
// there; that says const as well.
static void write_specifiers(Walk *w, int end, int table) {
  if (table)
    say(w, "constant");
  while (w->i < end) {
    const char *s = here(w);
    if (one_of(s, "|static|extern|typedef|") || (table && same(s, "const")) ||
        (same(s, "long") && has(w->u, w->i + 1, end, "long")))
      w->i++;
    else if (same(s, "double"))
      refuse_double(w, end);
    else if (same(s, "__attribute__"))
      refuse(w, "has %s, which Metal does not know", w->u->t[w->i + 2].s);
    else if (same(s, "enum"))
      write_enum(w);
    else if (one_of(s, "|struct|union|"))
      write_struct(w, end);
    else if (one_of(s, "|_Bool|_Alignas|"))
      swap(w, same(s, "_Bool") ? "bool" : "alignas");
    else if (same(s, "long") || w->u->t[w->i].kind != WORD)
      copy(w);
    else
      write_word(w);
  }
}

// ---- declarators ----------------------------------------------------------------
typedef struct { // `*const name[3] = {...}`
  int from, name, end, stars, function; // function: it points to one
} Declarator;

static Declarator declarator(const Unit *u, int from, int end) {
  Declarator d = {.from = from, .end = find_sign(u, from, end, "|,|")};
  d.name = declared(u, from, d.end);
  for (int i = from; i < d.name; i++) {
    d.stars += is(u, i, "*");
    d.function |= is(u, i, "(");
  }
  return d;
}

static void write_name_and_size(Walk *w, Declarator d, const char *out) {
  w->i = d.name;
  swap(w, out);
  if (at(w, 0, "[") && at(w, 1, "]") && is_copied(w->d)) { // only cc has counted them
    put(w->out, mine("[@count_%d]", place_in_state(w->d)));
    w->i += 2;
  }
  while (w->i < d.end && at(w, 0, "["))
    write_until(w, closing(w->u, w->i) + 1);
}

// A table at the top level. from..spec: its specifiers.
static void write_table(Walk *w, int from, int spec, Declarator d, const char *out) {
  w->i = d.name;
  if (d.function)
    refuse(w, "is or holds a pointer to a function: the graphics chip has none");
  w->n_addresses = 0;
  check_first_value(w, from, spec, d.from, d.end);
  mark_far(w->u, from, spec);
  // Apple's compiler makes them 0 without a word
  if (d.stars || names_pointer(w->u, from, spec))
    refuse(w, "makes %s of pointers. On the graphics chip pointers in tables are lost", here(w));
  w->i = from;
  w->numbers = 1;
  write_specifiers(w, spec, 1);
  w->numbers = 0;
  write_name_and_size(w, d, out);
  if (w->i == d.end)
    put(w->out, " = {}"); // C fills it with 0; Metal wants that written
  w->in_table = 1;
  write_until(w, d.end);
  w->in_table = 0;
  put(w->out, ";\n");
}

// The same for one that the chip reads wrongly out of its own text (is_misread in whole.c). There
// it only says how large it is, and the values come with the film's variables.
static void write_size_of_table(Walk *w, Decl *d, Declarator at, const char *out) {
  write_specifiers(w, d->spec, 1);
  write_name_and_size(w, at, out);
  put(w->out, " = {};\n");
}

static void write_misread(Walk *w, int from, int spec, int end) {
  for (int i = from; i < spec; i++)
    if (one_of(w->u->t[i].s, "|struct|union|") && is(w->u, i + 2, "{"))
      refuse(w, "has a table and its type, %s, in one: move them out of the function",
             w->u->t[i + 1].s);
  for (int i = spec; i < end; i++) {
    Declarator d = declarator(w->u, i, end);
    const char *name = w->u->t[d.name].s;
    Decl *table = take_inside(w, from, spec, i, d.end);
    add_local(w, (Local){name, text("this->state.%s", table->out), 0, 0, from, spec, i, d.end});
    i = d.end;
  }
  w->i = end + 1;
}

// A static table in a function: at the top level the chip does not copy it for every stroke. It
// stays where it is if it is made from something that only the function knows.
static int lift_tables(Walk *w, int from, int spec, int end) {
  for (int i = from; i < end; i++)
    if (w->u->t[i].kind == WORD && !is(w->u, i - 1, ".") &&
        local(w, w->u->t[i].s, follows_tag(w->u, i)))
      return 0;
  Decl whole = {w->u, .kind = VALUE, .from = from, .spec = spec, .at = spec, .end = end};
  if (is_misread(&whole)) {
    write_misread(w, from, spec, end);
    return 1;
  }
  Text *body = w->out;
  w->out = w->tables;
  for (int i = spec; i < end; i++) {
    Declarator d = declarator(w->u, i, end);
    const char *name = w->u->t[d.name].s, *out = free_name(name, 0);
    write_table(w, from, spec, d, out);
    add_local(w, (Local){name, out, 1, 0, from, spec, i, d.end});
    i = d.end;
  }
  w->out = body;
  w->i = end + 1;
  return 1;
}

// `const unsigned *p = list;` with a list of int: C reads the bits as unsigned. In Metal `auto`
// would make a pointer to int of it. Metal alone knows both types, so it is told to compare them.
static void check_pointer(Walk *w, int from, int spec, const char *what, const char *type,
                          int place) { // place: the token to name in the message
  Text t = {.of = w->d};
  Walk of = *w;
  if (is(w->u, spec - 1, "}") || has(w->u, from, spec, "void"))
    return;
  of.out = &t;
  of.i = from;
  write_specifiers(&of, spec, 0);
  const Token *named = &w->u->t[place];
  put(&w->checks,
      mine("static_assert(::@points<%s, %.*s>(), \"%s:%d: in %s %s points at another type than "
           "it says or at the Mac's memory, and the graphics chip would not see the numbers as C "
           "does\");\n",
           type, t.n, t.s, as_cc_writes(named->file), named->line, name_of(w->d), what));
}
static void write_checks(Walk *w) {
  put(w->out, text("%.*s", w->checks.n, w->checks.n ? w->checks.s : ""));
  w->checks = (Text){0};
}

static void write_local_pointer(Walk *w, Declarator d, int from, int spec, int head) {
  const Unit *u = w->u;
  w->i = d.name;
  const char *name = here(w);
  if (d.function)
    refuse(w, "has a pointer to a function, %s: the graphics chip has none", name);
  if (is(u, d.name + 1, "["))
    refuse(w, "has a list of pointers, %s, which the graphics chip cannot make", name);
  if (!is(u, d.name + 1, "=") || is_nothing(u, d.name + 2, d.end))
    refuse(w, "has the pointer %s without a first value: say what it points at where it is "
              "declared", name);
  if (head)
    say(w, "auto");
  write_name_and_size(w, d, fixed(name));
  write_until(w, d.end);
  add_local(w, (Local){name, fixed(name), 0, 0, from, spec, d.from, d.end});
  check_pointer(w, from, spec, text("the pointer %s", name), text("decltype(%s)", fixed(name)),
                d.name);
}

static void write_plain(Walk *w, Declarator d, int from, int spec, int how) {
  const char *name = w->u->t[d.name].s, *out = fixed(name);
  Named *n = how == NEW_TYPE ? find(w->u, name, 0) : 0;
  write_name_and_size(w, d, n && n->out ? n->out : out);
  if (d.function)
    w->i = d.end;
  if (how == LOCAL) {
    check_first_value(w, from, spec, d.from, d.end);
    add_local(w, (Local){name, out, 0, 0, from, spec, d.from, d.end});
  }
  write_until(w, d.end);
}

static void check_static(Walk *w, int from, int spec, int end) {
  Declarator d = declarator(w->u, spec, end);
  w->i = d.name;
  if (d.stars ? !is(w->u, d.name - 1, "const") : !has(w->u, from, spec, "const"))
    refuse(w, "keeps the static variable %s from one call to the next: the graphics chip cannot",
           here(w));
  w->i = from;
}

// From the first word to the `;` at end. With pointers each name gets a declaration of its own.
static void write_declaration(Walk *w, int end, int how) {
  const Unit *u = w->u;
  int from = w->i, spec = after_specifiers(u, from), pointers = 0, others = 0;
  int loop = is(u, from - 1, "(") && is(u, from - 2, "for");

  for (int i = spec; i < end; i++) {
    Declarator d = declarator(u, i, end);
    pointers |= d.stars || d.function;
    others += !d.stars || d.function;
    i = d.end;
  }
  if (how == LOCAL) {
    if (has(u, from, spec, "extern") || has(u, from, spec, "typedef"))
      refuse(w, "has %s inside: put that at the top of the file", here(w));
    write_lists(w, from, spec);
    if (is(u, from, "enum") && spec == end) {
      w->i = end + 1;
      return;
    }
    if (has(u, from, spec, "static")) {
      check_static(w, from, spec, end);
      if (!pointers && lift_tables(w, from, spec, end))
        return;
    }
  }
  if (loop && pointers && others)
    refuse(w, "starts a loop with a pointer and something else: declare the pointer before it");
  if (pointers && is(u, spec - 1, "}") && (how != LOCAL || others > 1))
    refuse(w, "declares a type and a pointer to it in one go: make two declarations of it");
  if (!pointers) {
    say(w, how == NEW_TYPE ? "typedef" : "");
    write_specifiers(w, spec, 0);
  }
  for (int i = spec; i < end; i++) {
    Declarator d = declarator(u, i, end);
    if (i > spec)
      put(w->out, pointers && !loop ? "; " : ", ");
    if (how == LOCAL && (d.stars || d.function))
      write_local_pointer(w, d, from, spec, i == spec || !loop);
    else if (pointers) {
      const char *of;
      int far = d.function || w->numbers || (d.stars && (w->d->shared || w->d->far));
      if (d.stars && !d.function && how == FIELD && from_engine(w->d))
        far = engine_pointer(w->u, d.name, &of) == A_NUMBER;
      w->i = from;
      say(w, how == NEW_TYPE ? "typedef" : "");
      if (far)
        say(w, "ulong");
      else
        write_specifiers(w, spec, d.stars > 0);
      for (int k = 0; k < d.stars && !far; k++)
        put(w->out, k + 1 < d.stars ? " *constant" : " *");
      write_plain(w, d, from, spec, how);
    } else if (is(u, i, ":")) { // `int : 3;` only takes up room
      w->i = i;
      write_until(w, d.end);
    } else {
      write_plain(w, d, from, spec, how);
      if (how == LOCAL && has(u, from, spec, "const") && is(u, d.name + 1, "="))
        w->locals[w->n_locals - 1].fixed = is_fixed(w, d.name + 2, d.end);
    }
    i = d.end;
  }
  w->i = end;
  copy(w);
  if (!loop)
    write_checks(w);
}

// ---- statements -----------------------------------------------------------------
// Whatever read_c() in bridge.c lets pass, the bridge must not look for ever.
#define NO_END "has a statement without an end"
static int case_end(Walk *w, int i) { // its `:`, not one of a `? :`
  for (int open = 0; i < w->d->end; i++) {
    open += is(w->u, i, "?");
    if (is(w->u, i, ":") && open-- == 0)
      return i;
  }
  refuse(w, NO_END);
}
static int statement_end(Walk *w, int i) { // its `;`
  int end = find_sign(w->u, i, w->d->end, "|;|");
  if (end == w->d->end)
    refuse(w, NO_END);
  return end;
}

static void check_condition(Walk *w, int i, int end) {
  int here = w->i;
  w->i = i;
  check_truth(w, end);
  w->i = here;
}

static void write_statement(Walk *w);
static void write_block(Walk *w) {
  copy(w);
  write_checks(w);
  while (!at(w, 0, "}")) {
    if (w->i >= w->d->end)
      refuse(w, NO_END);
    write_statement(w);
  }
  copy(w);
}

static void write_return(Walk *w) {
  int from = w->d->from, spec = w->d->spec, end = find_sign(w->u, w->i, w->u->n, "|;|");
  if (!has(w->u, spec, w->d->at, "*")) {
    check_return(w, end);
    write_until(w, end + 1);
    return;
  }
  int at = w->i++;
  say(w, mine("{ auto @back ="));
  write_until(w, end + 1);
  check_pointer(w, from, spec, "what it gives back", mine("decltype(@back)"), at);
  write_checks(w);
  say(w, mine("return @back; }\n"));
}

static void write_statement(Walk *w) {
  stop_if_wanted();
  const Unit *u = w->u;
  const char *s = here(w);
  int before = w->n_locals, i = w->i;
  if (same(s, "{")) {
    write_block(w);
  } else if (same(s, "for")) {
    int close = closing(u, i + 1), first = find_sign(u, i + 2, close, "|;|") + 1;
    check_condition(w, first, find_sign(u, first, close, "|;|"));
    copy(w);
    copy(w);
    if (is_type(w, w->i))
      write_declaration(w, find_sign(u, w->i, close, "|;|"), LOCAL);
    write_until(w, close + 1);
    int checked = w->checks.n;
    if (checked)
      say(w, "{");
    write_checks(w);
    write_statement(w);
    if (checked)
      say(w, "}");
  } else if (same(s, "return")) {
    write_return(w);
  } else if (one_of(s, "|if|while|switch|")) {
    check_condition(w, i + 2, closing(u, i + 1));
    copy(w);
    write_until(w, closing(u, w->i) + 1);
    write_statement(w);
    if (same(s, "if") && at(w, 0, "else")) {
      copy(w);
      write_statement(w);
    }
  } else if (same(s, "do")) {
    copy(w);
    write_statement(w);
    put(w->out, " while");
    check_condition(w, w->i + 2, closing(u, w->i + 1));
    w->i++;
    write_until(w, statement_end(w, w->i) + 1);
  } else if (one_of(s, "|case|default|")) {
    write_until(w, case_end(w, i) + 1);
  } else if (u->t[i].kind == WORD && is(u, i + 1, ":")) {
    refuse(w, "has the label %s, which Metal does not have", s);
  } else if (is_type(w, i)) {
    write_declaration(w, statement_end(w, i), LOCAL);
    return; // its names stay known in the block
  } else
    write_until(w, statement_end(w, i) + 1);
  w->n_locals = before;
}

// ---- functions ------------------------------------------------------------------
static int is_pointer(const Unit *u, int from, int end) { // a parameter
  int name = declared(u, after_specifiers(u, from), end);
  return has(u, from, name, "*") || is(u, name + 1, "[");
}

static void write_parameter(Walk *w, int end, int number) {
  const Unit *u = w->u;
  int from = w->i, spec = after_specifiers(u, from), name = declared(u, spec, end);
  if (is(u, w->i, "...") || has(u, spec, end, "("))
    refuse(w, "takes a pointer to a function or a list without end, which Metal does not have");
  if (is_pointer(u, w->i, end)) {
    say(w, mine("@P%d", number));
    check_pointer(w, w->i, spec,
                  name < end ? text("the parameter %s", u->t[name].s) : "a parameter",
                  mine("@P%d", number), w->i);
  } else
    write_specifiers(w, spec, 0);
  w->i = name;
  if (name < end) {
    const char *s = here(w);
    add_local(w, (Local){s, fixed(s), 0, 0, from, spec, spec, end});
    say(w, fixed(s));
  }
  w->i = end;
}

// `int size_t = 3;` is C inside a function, but no name for a variable is worth so much care.
void check_names(Walk *w, int alone) { // alone: also `size_t = 3`, where no type stands before it
  const Unit *u = w->u;
  for (int i = w->d->from + 1; i < w->d->end; i++) {
    if (!is_type_word(u->t[i].s) || !strstr(u->t[i].s, "_t"))
      continue; // int, float and so on are no names in C either
    int before = is_type(w, i - 1) && !is_type_mark(u->t[i - 1].s);
    if (before || (alone && u->t[i + 1].kind == SIGN && !one_of(u->t[i + 1].s, "|*|)|[|"))) {
      w->i = i;
      refuse(w, CALLED_LIKE_A_TYPE, u->t[i].s);
    }
  }
}

static void write_function(Walk *w, const char *out) {
  const Unit *u = w->u;
  int from = w->d->from, name = w->d->at, open = name + 1, close = closing(u, open), n = 0;
  check_names(w, 1);
  if (is(u, open + 1, "void") && open + 2 == close)
    open++; // no parameters
  w->i = from;
  say(w, "");
  for (int i = open + 1, end; i < close; i = end + 1) {
    end = find_sign(u, i, close, "|,|");
    if (!is_pointer(u, i, end))
      continue;
    put(w->out, mine(n ? ", typename @P%d" : "template <typename @P%d", n));
    n++;
  }
  if (n)
    put(w->out, "> ");
  if (w->d->call)
    put(w->out, "__attribute__((noinline)) ");
  if (has(u, w->d->spec, name, "*"))
    say(w, "auto"); // known when it is used: it is written after what it calls
  else
    write_specifiers(w, w->d->spec, 0);
  w->i = name;
  say(w, out);
  put(w->out, "(");
  n = 0;
  for (int i = w->i = open + 1, end; i < close; i = w->i = end + 1) {
    end = find_sign(u, i, close, "|,|");
    if (i > open + 1)
      put(w->out, ", ");
    write_parameter(w, end, is_pointer(u, i, end) ? n++ : 0);
  }
  w->i = close;
  copy(w);
  write_block(w);
  put(w->out, "\n");
}

// ---- one declaration ------------------------------------------------------------
int first_star(const Decl *d) { // -1 if it is no pointer
  int name = declared(d->unit, d->at, d->end);
  for (int i = d->at; i < name; i++)
    if (is(d->unit, i, "*"))
      return i;
  return -1;
}
int is_const(const Decl *d) {
  int name = declared(d->unit, d->at, d->end);
  if (first_star(d) < 0)
    return has(d->unit, d->from, d->spec, "const");
  return is(d->unit, name - 1, "const");
}

void write_expression(Decl *d, int from, int end, Text *o) {
  Walk w = {.u = d->unit, .d = d, .i = from, .out = o, .tables = o};
  write_until(&w, end);
}

void write_decl(Decl *d, const char *out, Text *o, Text *tables) {
  Walk walk = {.u = d->unit, .d = d, .i = d->from, .out = o, .tables = tables}, *w = &walk;
  if (d->kind == FUNCTION) {
    write_function(w, out);
  } else if (d->kind == TYPE) {
    int word = d->from;
    write_lists(w, d->from, d->end);
    while (word < d->end && !one_of(w->u->t[word].s, "|struct|union|"))
      word++;
    if (is(w->u, d->from, "typedef"))
      write_declaration(w, d->end, NEW_TYPE);
    else if (!has(w->u, d->from, d->end, "enum") && !is(w->u, word + 1, "{")) {
      write_specifiers(w, d->end, 0);
      put(o, ";");
    }
    put(o, "\n");
  } else {
    Declarator at = declarator(w->u, d->at, d->end);
    if (is_misread(d))
      write_size_of_table(w, d, at, out);
    else if (is_const(d))
      write_table(w, d->from, d->spec, at, out);
    else
      write_field(d, out, o);
  }
}

void write_field(Decl *d, const char *out, Text *o) {
  Walk w = {.u = d->unit, .d = d, .i = d->from, .out = o, .tables = o};
  int part = filled(d) != 0;
  put(o, part ? mine("@Filled<") : "");
  write_specifiers(&w, d->spec, 0);
  if (part)
    put(o, text("> %s", out));
  else
    write_name_and_size(&w, declarator(w.u, d->at, d->end), out);
  put(o, ";\n");
}
#endif
