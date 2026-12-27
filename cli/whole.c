// whole.c: knows what type an expression of the film has, and finds by it what the graphics chip
// would work out or read wrongly without a word:
// - a double that is cut to a whole number or compared. The chip has only float: `(int)(.29 * 100)`
//   is 28 in C and 29 there, as an index or a count another entry, not another shade. So where a
//   double becomes a whole number, by a cast, a first value, an assignment, a parameter or a
//   result, or is worked out for a comparison, the film is refused. In a float a double may stay.
// - tables of small structs, which have to reach the chip as variables of the film (is_misread).
// - pointers in the engine's and the film's structs that lead into the Mac's memory: they may be
//   compared with 0, not followed (check_field_pointer).
#include "cli.h"
#ifdef __APPLE__ // only a Mac has a chip to translate for
#include <stdlib.h>
#include <string.h>

// ---- what kind of thing is it? --------------------------------------------------
enum { UNKNOWN, CUT, KEPT, FIELDS }; // a whole number, a float, a struct or a union
typedef struct Thing {
  int kind;
  Unit *u;
  int at, end;  // its declarator: `*name[3]`
  Unit *body;   // FIELDS: where they are declared, and the place of the {
  int open;
  const struct Thing *as; // its type is a typedef of a pointer or a list: that one; else 0
} Thing;
static int is_far_away(Thing t);
static int is_list(Thing t);

static Thing thing_of(const Walk *w, Unit *u, int from, int spec, int at, int end) {
  Thing t = {.u = u, .at = at, .end = end};
  for (int i = from; i < spec; i++) {
    const char *s = u->t[i].s;
    if (one_of(s, "|const|volatile|static|extern|typedef|") || u->t[i].kind != WORD)
      continue;
    if (one_of(s, "|_Alignas|__attribute__|")) {
      i = closing(u, i + 1);
      continue;
    }
    if (one_of(s, "|struct|union|")) {
      const char *name = u->t[i + 1].s;
      int inside = u == w->u && w->d && i >= w->d->from && i < w->d->end;
      Local *own = inside ? local(w, name, 1) : 0;
      Named *n = own ? 0 : named_in(u, name, 1, 0);
      t.body = u;
      if (is(u, i + 1, "{") || is(u, i + 2, "{"))
        t.open = i + 1 + !is(u, i + 1, "{");
      else if (own)
        t.open = own->tag;
      else if (n && n->decl->kind == TYPE) {
        t.body = n->decl->unit;
        for (int k = n->decl->from; k < n->decl->end && !t.open; k++)
          if (one_of(t.body->t[k].s, "|struct|union|") && is(t.body, k + 1, name) &&
              is(t.body, k + 2, "{"))
            t.open = k + 2;
      }
      t.kind = t.open ? FIELDS : UNKNOWN;
    } else if (same(s, "enum") || is_type_word(s)) {
      t.kind = same(s, "void") ? UNKNOWN : one_of(s, "|float|double|") ? KEPT : CUT;
      if (same(s, "long") && has(u, i, spec, "double"))
        t.kind = KEPT;
    } else {
      Named *n = named_in(u, s, 0, 0);
      if (n && n->decl->kind == TYPE && is(u, n->decl->from, "typedef")) {
        const Decl *d = n->decl;
        int its = after_specifiers(u, d->from), stop = find_sign(u, its, d->end, "|,|;|");
        while (stop < d->end && !is(u, declared(u, its, stop), s)) // `Node, *Ref;`
          its = stop + 1, stop = find_sign(u, its, d->end, "|,|;|");
        Thing named = thing_of(w, u, d->from + 1, after_specifiers(u, d->from), its, stop);
        t.kind = named.kind, t.body = named.body, t.open = named.open;
        if (is_far_away(named) || is_list(named))
          t.as = memcpy(need(sizeof named), &named, sizeof named);
      }
    }
    break;
  }
  return t;
}

static Thing thing_of_decl(const Walk *w, const Decl *d) {
  return thing_of(w, d->unit, d->from, d->spec, d->at, d->end);
}

static int is_far_away(Thing t) { // a pointer
  for (int i = t.at; i < declared(t.u, t.at, t.end); i++)
    if (is(t.u, i, "*"))
      return 1;
  return t.as && is_far_away(*t.as);
}
int names_pointer(Unit *u, int from, int spec) { // `Ref`, with `typedef struct Node *Ref;`
  Walk w = {.u = u};
  return is_far_away(thing_of(&w, u, from, spec, spec, spec));
}

// The field with that name, or with that number if there is no name. UNKNOWN and u 0: none such.
static Thing field(const Walk *w, Thing of, const char *name, int number) {
  Unit *u = of.body;
  for (int i = of.open + 1, close = closing(u, of.open), stop; i < close; i = stop + 1) {
    int spec = after_specifiers(u, i);
    stop = find_sign(u, i, close, "|;|");
    if (spec == stop) { // `union {...};` without a name lends its own fields
      Thing inner = thing_of(w, u, i, spec, spec, spec), t;
      if (inner.kind == FIELDS && !name && number-- == 0)
        return inner;
      if (inner.kind == FIELDS && name && (t = field(w, inner, name, 0)).u)
        return t;
      continue;
    }
    for (int k = spec, next; k < stop; k = next + 1) {
      next = find_sign(u, k, stop, "|,|");
      int at = declared(u, k, next);
      if (!is(u, k, ":") && (name ? is(u, at, name) : number-- == 0))
        return thing_of(w, u, i, spec, k, next);
    }
  }
  return (Thing){0};
}

// Apple's compiler lays out a table of small structs in the chip's own text with one distance and
// reads it with another: with 3 bytes in each, entry 1 is entry 0 and a piece. Out of a buffer it
// reads them right. Which sizes go wrong is not written anywhere, so every table counts that has a
// number smaller than an int in a struct.
static int is_small(Unit *u, int from, int spec) {
  for (int i = from; i < spec; i++) {
    Named *n = u->t[i].kind == WORD ? named_in(u, u->t[i].s, 0, 0) : 0;
    if (one_of(u->t[i].s, "|char|short|_Bool|int8_t|uint8_t|int16_t|uint16_t|"))
      return 1;
    if (same(u->t[i].s, "enum"))
      return 0;
    if (n && n->decl->kind == TYPE && is(u, n->decl->from, "typedef"))
      return is_small(u, n->decl->from + 1, after_specifiers(u, n->decl->from));
  }
  return 0;
}
static int has_small(const Walk *w, Thing of) {
  Unit *u = of.body;
  if (of.kind != FIELDS)
    return 0;
  for (int i = of.open + 1, close = closing(u, of.open); i < close;) {
    int spec = after_specifiers(u, i), stop = find_sign(u, i, close, "|;|"), values = spec == stop;
    Thing t = thing_of(w, u, i, spec, spec, spec);
    for (int k = spec; k < stop; k = find_sign(u, k, stop, "|,|") + 1)
      values |= !is(u, k, "*") && !is(u, k, "(") && !is_far_away(t); // it may point at its own kind
    if (values && (t.kind == FIELDS ? has_small(w, t) : is_small(u, i, spec)))
      return 1;
    i = stop + 1;
  }
  return 0;
}
int is_misread(const Decl *d) {
  Walk w = {.u = d->unit};
  return d->kind == VALUE && is_const(d) && !is_far_away(thing_of_decl(&w, d)) &&
         has_small(&w, thing_of_decl(&w, d));
}

static int last_comma(const Unit *u, int i, int end) { // the token behind it, or i
  for (int next; (next = find_sign(u, i, end, "|,|")) < end;)
    i = next + 1;
  return i;
}

static int is_binary(const Walk *w, int from, int i, const char *signs) {
  int before = i - 1;
  while (before > from && one_of(w->u->t[before].s, "|++|--|"))
    before--;
  return i > from && one_of(w->u->t[i].s, signs) && is_value(w->u, before);
}

static int find_binary(const Walk *w, int from, int end, const char *signs) { // end if none
  for (int i = from; i < end; i++) {
    if (w->u->t[i].kind != SIGN)
      continue;
    if (is_binary(w, from, i, signs))
      return i;
    int cast = is(w->u, i, "(") && is_type(w, i + 1);
    if (one_of(w->u->t[i].s, "|(|[|{|"))
      i = closing(w->u, i);
    if (cast && !is(w->u, i + 1, "{"))
      from = i + 1; // what follows is its own sign
  }
  return end;
}

static int find_change(const Unit *u, int i, int end) { // = += and so on; not ++
  return find_sign(u, i, end, "|=|+=|-=|*=|/=|%=|&=||=|^=|<<=|>>=|");
}

static int other_half(const Unit *u, int i, int end) { // the : of the ? at i
  for (int open = 0; i < end; i++) {
    i = find_sign(u, i, end, "|?|:|");
    open += is(u, i, "?");
    if (is(u, i, ":") && --open == 0)
      return i;
  }
  return end;
}

static Thing thing_at(const Walk *w, int i, int end) { // what `*(x).y[3]` is
  Unit *u = w->u;
  Thing t = {0};
  int first = last_comma(u, i, end), change = find_change(u, first, end),
      choice = find_sign(u, first, change, "|?|");
  if (choice < change)
    return thing_at(w, choice + 1, other_half(u, choice, change));
  for (i = first; one_of(u->t[i].s, "|*|&|+|-|!|~|++|--|");)
    i++;
  if (is(u, i, "(")) {
    int close = closing(u, i), spec;
    if (is_type(w, i + 1)) {
      spec = after_specifiers(u, i + 1);
      t = thing_of(w, u, i + 1, spec, spec, close);
      if (!is(u, close + 1, "{"))
        return t;
      close = closing(u, close + 1);
    } else
      t = thing_at(w, i + 1, close);
    i = close + 1;
  } else if (u->t[i].kind == NUMBER) {
    t.kind = is_whole(u->t[i].s) ? CUT : KEPT;
    i++;
  } else if (u->t[i].kind == WORD) {
    const char *s = u->t[i++].s;
    Local *own = local(w, s, 0);
    Named *n = own ? 0 : named_in(u, s, 0, 0);
    if (own && own->end)
      t = thing_of(w, u, own->from, own->spec, own->at, own->end);
    else if (own || (n && n->decl->kind == TYPE))
      t.kind = CUT; // a name of an enum
    else if (n)
      t = thing_of_decl(w, n->decl);
  }
  for (; i < change; i++) {
    if (one_of(u->t[i].s, "|(|[|"))
      i = closing(u, i);
    else if (one_of(u->t[i].s, "|.|->|"))
      t = t.kind == FIELDS ? field(w, t, u->t[++i].s, 0) : (Thing){0};
    else if (!one_of(u->t[i].s, "|++|--|"))
      break;
  }
  return t;
}

// ---- is it worked out in double? ------------------------------------------------
enum { NO, SAME_VALUE, OTHER_VALUE }; // SAME_VALUE: a double, but one that a float can be as well

static int number_in_double(const char *s) {
  if (is_whole(s) || strchr("fF", s[strlen(s) - 1]))
    return NO;
  double value = strtod(s, 0);
  return (float)value == value ? SAME_VALUE : OTHER_VALUE;
}

static int is_double_function(const Walk *w, const char *s) { // sin, not sinf
  return !local(w, s, 0) && !named_in(w->u, s, 0, 0) && chip_has(text("%sf", s)) &&
         !one_of(s, "|abs|lround|llround|lrint|llrint|ilogb|");
}

// Is it more than a number, with its sign and brackets? That one becomes the same float everywhere.
static int in_double(const Walk *w, int i, int end, int *who);
static int is_worked(const Walk *w, int i, int end, int *who) {
  *who = i;
  if (in_double(w, i, end, who) != OTHER_VALUE)
    return 0;
  while (one_of(w->u->t[i].s, "|+|-|(|"))
    end -= is(w->u, i++, "(");
  return *who != i || i != end - 1;
}

// These give a float, but for something that C may work out in double before.
static int is_float_function(const Walk *w, const char *s) {
  return !local(w, s, 0) && !named_in(w->u, s, 0, 0) &&
         one_of(s, "|floorf|ceilf|roundf|truncf|rintf|nearbyintf|fabsf|fminf|fmaxf|copysignf|");
}

// *who: the token that makes it a double.
static int in_double(const Walk *w, int i, int end, int *who) {
  const Unit *u = w->u;
  i = last_comma(u, i, end);
  if (i >= end || find_change(u, i, end) < end)
    return NO;
  int choice = find_sign(u, i, end, "|?|");
  if (choice < end) {
    int half = other_half(u, choice, end), one = in_double(w, choice + 1, half, who),
        two = one == OTHER_VALUE ? one : in_double(w, half + 1, end, who);
    return one > two ? one : two;
  }
  if (find_binary(w, i, end, "|&&||||&|^|<|>|<=|>=|==|!=|<<|>>|") < end)
    return NO;
  int sign = find_binary(w, i, end, "|+|-|*|/|%|"), most = NO;
  if (sign < end) {
    for (int from = i; from < end; from = sign + 1) {
      sign = find_binary(w, from, end, "|+|-|*|/|%|");
      int now = in_double(w, from, sign, who);
      most = now > most ? now : most;
    }
    return most ? OTHER_VALUE : NO;
  }
  while (one_of(u->t[i].s, "|+|-|"))
    i++;
  if (is(u, i, "(") && !is_type(w, i + 1) && closing(u, i) == end - 1)
    return in_double(w, i + 1, end - 1, who);
  if (is(u, i, "(") && is(u, i + 1, "float") && is(u, i + 2, ")"))
    return is_worked(w, i + 3, end, who) ? OTHER_VALUE : NO;
  if (u->t[i].kind == NUMBER) {
    int now = number_in_double(u->t[i].s);
    *who = now ? i : *who;
    return now;
  }
  if (u->t[i].kind != WORD || !is(u, i + 1, "(") || closing(u, i + 1) != end - 1)
    return NO;
  if (is_float_function(w, u->t[i].s)) {
    for (int k = i + 2, next; k < end - 1 && most == NO; k = next + 1) {
      next = find_sign(u, k, end - 1, "|,|");
      most = is_worked(w, k, next, who) ? OTHER_VALUE : NO;
    }
    return most;
  }
  if (!is_double_function(w, u->t[i].s))
    return NO;
  *who = i;
  if (!one_of(u->t[i].s, "|floor|ceil|round|trunc|rint|nearbyint|fabs|fmin|fmax|copysign|"))
    return OTHER_VALUE;
  most = SAME_VALUE; // these give a float for a float
  for (int k = i + 2, next; k < end - 1; k = next + 1) {
    next = find_sign(u, k, end - 1, "|,|");
    if (in_double(w, k, next, who) == OTHER_VALUE)
      most = OTHER_VALUE;
  }
  return most;
}

// what: "cuts to a whole number", then: what may come of it. who: the token to write with an f.
static _Noreturn void refuse_double(Walk *w, int who, const char *what, const char *then) {
  const char *s = w->u->t[who].s;
  w->i = who;
  refuse(w, "%s what C works out in double. The graphics chip has only float, and there it can %s: "
            "write %.*sf", what, then,
         w->u->t[who].kind == NUMBER ? (int)strcspn(s, "lL") : (int)strlen(s), s);
}

static void check_cut(Walk *w, int i, int end, int worked) { // worked: as in +=
  const Unit *u = w->u;
  int who = i, now = in_double(w, i, end, &who);
  if (now < (worked ? SAME_VALUE : OTHER_VALUE))
    return;
  while (is(u, i, "(") && closing(u, i) == end - 1)
    i++, end--;
  i += one_of(u->t[i].s, "|+|-|");
  const char *s = u->t[who].s;
  if (!worked && i == who && i == end - 1) { // only a number
    double value = strtod(s, 0);
    if (value > -9e18 && value < 9e18 && (long long)value == (long long)(float)value)
      return;
  }
  refuse_double(w, who, "cuts to a whole number", "be the next whole number");
}

// ---- first values ---------------------------------------------------------------
static int next_size(const Unit *u, int i, int end) { // the next [ of `[3][4]`; end if none
  while (i < end && !is(u, i, "[") && !is(u, i, "=") && !is(u, i, ":"))
    i++;
  return i < end && is(u, i, "[") ? i : end;
}

static Thing entry_of(Thing t) { // of a list
  if (next_size(t.u, t.at, t.end) == t.end)
    return entry_of(*t.as);
  t.at = closing(t.u, next_size(t.u, t.at, t.end)) + 1;
  return t;
}
static int is_list(Thing t) {
  return t.u && (next_size(t.u, t.at, t.end) < t.end || (t.as && is_list(*t.as)));
}

static int after_value(const Unit *u, int i, int end) {
  i = find_sign(u, i, end, "|,|");
  return i < end ? i + 1 : end;
}

// The values for t begin at i. Returns where the next begin.
static int check_values(Walk *w, Thing t, int i, int end) {
  const Unit *u = w->u;
  int next = after_value(u, i, end), stop = next - is(u, next - 1, ","), braces = is(u, i, "{");
  int text = u->t[i].kind == QUOTED;
  if (t.u && is_far_away(t) && (text || is_nothing(u, i, stop))) {
    if (text && is_engines(t.u, t.at))
      refuse(w, "holds a name in a struct of the engine's. On the graphics chip pointers in tables "
                "are lost: make a struct of your own without it");
    if (!is_engines(t.u, t.at)) {
      w->addresses = one_more(w->addresses, w->n_addresses, sizeof *w->addresses);
      w->addresses[w->n_addresses++] = i;
    }
  }
  if (t.kind == UNKNOWN || (t.u && is_far_away(t)))
    return next;
  if (t.kind != FIELDS && !is_list(t)) { // one number
    if (!braces && t.kind == CUT)
      check_cut(w, i, stop, 0);
    for (int k = i + 1; braces && k < stop - 1;)
      k = check_values(w, t, k, stop - 1);
    return next;
  }
  if (!braces && (u->t[i].kind == QUOTED || (!is_list(t) && thing_at(w, i, stop).kind == FIELDS)))
    return next; // "abc", or a struct as a whole
  int k = braces ? i + 1 : i, last = braces ? stop - 1 : end, number = 0;
  if (is_list(t)) {
    while (next_size(t.u, t.at, t.end) == t.end)
      t = *t.as;
    int size = next_size(t.u, t.at, t.end) + 1, count = 1 << 30;
    if (!braces) { // the braces are left out: its size says how many are its own
      if (t.u->t[size].kind != NUMBER || !is(t.u, size + 1, "]"))
        return end;
      count = atoi(t.u->t[size].s);
    }
    for (Thing one = entry_of(t); k < last && number < count; number++) {
      Thing now = one;
      while (braces && (is(u, k, "[") || is(u, k, ".") || is(u, k, "="))) { // [2].x =
        if (is(u, k, "[") && k > i + 1 && is(u, k - 1, "]"))
          now = is_list(now) ? entry_of(now) : now;
        else if (is(u, k, "."))
          now = now.kind == FIELDS ? field(w, now, u->t[k + 1].s, 0) : (Thing){0};
        k = is(u, k, "[") ? closing(u, k) + 1 : k + 1 + is(u, k, ".");
      }
      int after = check_values(w, now, k, last);
      if (after <= k) { // else this would never end
        w->i = k;
        refuse(w, "gives a value to something that has no room for one");
      }
      k = after;
    }
    return braces ? next : k;
  }
  while (k < last) {
    Thing now;
    if (braces && is(u, k, ".")) {
      const char *name = u->t[k + 1].s;
      for (number = 0; (now = field(w, t, 0, number)).u; number++)
        if (is(now.u, declared(now.u, now.at, now.end), name))
          break;
      now = field(w, t, name, 0); // it may be one of a union without a name
      for (k += 2; is(u, k, "[") || is(u, k, ".") || is(u, k, "=");)
        if (is(u, k, "[")) {
          now = is_list(now) ? entry_of(now) : now;
          k = closing(u, k) + 1;
        } else if (is(u, k, ".")) {
          now = now.kind == FIELDS ? field(w, now, u->t[k + 1].s, 0) : (Thing){0};
          k += 2;
        } else
          k++;
    } else {
      now = field(w, t, 0, number);
      if (!now.u)
        return braces ? next : k;
    }
    number++;
    k = check_values(w, now, k, last);
    if (is(t.body, t.open - 1, "union") || is(t.body, t.open - 2, "union"))
      break;
  }
  return braces ? next : k;
}

void check_first_value(Walk *w, int from, int spec, int at, int end) {
  int is_at = find_sign(w->u, at, end, "|=|"), here = w->i;
  if (is_at < end)
    check_values(w, thing_of(w, w->u, from, spec, at, is_at), is_at + 1, end);
  w->i = here;
}

// ---- in expressions -------------------------------------------------------------
void check_cast(Walk *w) {
  Unit *u = w->u;
  int close = closing(u, w->i), from = w->i + 1, spec = after_specifiers(u, from), here = w->i;
  Thing t = thing_of(w, u, from, spec, spec, close);
  if (is(u, close + 1, "{"))
    check_values(w, t, close + 1, closing(u, close + 1) + 1);
  else if (t.kind == CUT)
    check_cut(w, close + 1, unary_end(w, close + 1), 0);
  w->i = here;
}

void check_call(Walk *w) { // `name(` at w->i
  Unit *u = w->u;
  const char *s = u->t[w->i].s;
  int end = closing(u, w->i + 1), here = w->i, number = 0;
  Named *n = named_in(u, s, 0, 0);
  if (n && n->decl->kind != FUNCTION && n->decl->kind != PROMISE)
    return;
  for (int i = w->i + 2, next; i < end; i = next + 1, number++) {
    next = find_sign(u, i, end, "|,|");
    int whole = one_of(s, "|abs|labs|llabs|lround|llround|lrint|llrint|ilogb|") ||
                one_of(s, "|lroundf|llroundf|lrintf|llrintf|ilogbf|") ||
                (number == 1 && one_of(s, "|ldexp|scalbn|scalbln|ldexpf|scalbnf|scalblnf|"));
    if (n) {
      Unit *of = n->decl->unit;
      int open = declared(of, n->decl->spec, n->decl->end) + 1, close = closing(of, open), k = 0;
      for (int from = open + 1, stop; from < close; from = stop + 1, k++) {
        stop = find_sign(of, from, close, "|,|");
        int spec = after_specifiers(of, from);
        Thing t = thing_of(w, of, from, spec, spec, stop);
        if (k == number)
          whole = t.kind == CUT && !is_far_away(t) && !is_list(t);
      }
    }
    if (whole)
      check_cut(w, i, next, 0);
  }
  w->i = here;
}

static int left_side(const Unit *u, int i) { // where the `a.b[i]` begins that ends before i
  while (one_of(u->t[i - 1].s, "|++|--|"))
    i--;
  for (;;) {
    i--;
    if (is(u, i, "]") || is(u, i, ")")) {
      int called = is(u, i, ")");
      i = opening(u, i);
      if (called && (u->t[i - 1].kind != WORD ||
                     one_of(u->t[i - 1].s, "|if|while|for|switch|return|else|do|")))
        return i;
    } else if (!is(u, i - 1, ".") && !is(u, i - 1, "->"))
      return i;
    else
      i--;
  }
}

int counts_with_pointer(const Walk *w) {
  const Unit *u = w->u;
  int from = left_side(u, w->i + 1);
  const char *signs = "|+|-|++|--|+=|-=|";
  Thing t = thing_at(w, from, w->i + 1);
  return t.u && is_far_away(t) &&
         (one_of(u->t[from - 1].s, signs) || one_of(u->t[w->i + 1].s, signs));
}

static int is_other(const Unit *u, int i) { // than 0, beside a == or !=
  if (is(u, i, "==") || is(u, i, "!="))
    return !is_nothing(u, i + 1, is(u, i + 1, "(") ? closing(u, i + 1) + 1 : i + 2);
  return one_of(u->t[i].s, "|+|-|<|>|<=|>=|++|--|");
}

int leads_away(const Walk *w, int end) { // is `rows[1].next` a pointer? -1: not known
  Thing t = thing_at(w, w->i, end);
  return t.u && t.end ? is_far_away(t) : -1;
}

int is_bit_field(const Walk *w, int end) {
  Thing t = thing_at(w, left_side(w->u, end), end);
  return t.u && t.end ? is(t.u, declared(t.u, t.at, t.end) + 1, ":") : -1;
}

// What the chip has of the engine's structs are copies in its own memory. So their pointers are
// others there, and can only be followed (engine_pointer in bridge.c) or compared with 0.
void check_field_pointer(Walk *w) {
  Unit *u = w->u;
  const char *s = u->t[w->i].s, *of, *whose = "engine's";
  int from = left_side(u, w->i + 1), next = w->i + 1;
  Thing t = thing_at(w, from, next);
  if (from_engine(w->d) || !t.u || !t.end || !is_far_away(t))
    return;
  int place = declared(t.u, t.at, t.end), number;
  if (has(t.u, t.at, place, "("))
    return; // to a function: write_word() refuses a call, and Metal gets a number
  if (is_engines(t.u, t.at))
    number = engine_pointer(t.u, place, &of) == A_NUMBER;
  else {
    const Decl *d = around(t.u, t.at);
    int nameless = d->kind == TYPE && same(name_of(d), "a type"); // only a table is made of it
    if (d->kind == FUNCTION || (d->kind == TYPE && !d->far && !d->shared && !nameless))
      return; // a struct of the painting itself, whose pointers are the chip's own
    of = nameless ? "struct" : name_of(d), whose = "film's", number = 1;
  }
  const char *instead =
      same(of, "Shot") || same(s, "shot") ? ". Tell shots apart by f->shot->id" : "";
  if (is_other(u, next) || one_of(u->t[from - 1].s, "|+|-|<|>|<=|>=|++|--|") ||
      (one_of(u->t[from - 1].s, "|==|!=|") && !is(u, from - 2, "0") && !is(u, from - 2, ")")))
    if (!one_of(u->t[next].s, "|->|[|.|"))
      refuse(w, "compares or counts with the pointer %s of the %s %s, which is another on the "
                "graphics chip%s", s, whose, of, instead);
  if (!number)
    return;
  int after = next, before = from - 1;
  while (is(u, after, ")") && is(u, before, "("))
    after++, before--;
  int asked = one_of(u->t[after].s, "|?|&&|==|!=|") || is(u, after, "||") || is(u, before, "||") ||
              one_of(u->t[before].s, "|!|if|while|&&|==|!=|");
  if (!asked || one_of(u->t[next].s, "|[|->|") || is(u, from - 1, "*"))
    refuse(w, "uses the pointer %s of the %s %s. It leads into the Mac's memory, where the "
              "graphics chip cannot read%s", s, whose, of, instead);
}

// Does what a comparison takes, or with truth what && || ! ? take, end at token i?
static int is_border(const Unit *u, int i, int truth) {
  const char *s = u->t[i].s;
  return one_of(s, "|(|)|[|]|{|}|;|,|?|:|&&|return|case|else|do|") || same(s, "||") ||
         (is_change(&u->t[i]) && !one_of(s, "|++|--|")) ||
         (!truth && (one_of(s, "|<|>|<=|>=|==|!=|&|^|") || same(s, "|")));
}
static int side_begins(const Unit *u, int i, int truth) { // the side that ends before i
  for (;;) {
    int before = i - 1;
    if (one_of(u->t[before].s, "|)|]|}|"))
      before = opening(u, before);
    else if (is_border(u, before, truth))
      return i;
    if (one_of(u->t[before - 1].s, "|if|while|for|switch|"))
      return i;
    i = before;
  }
}
static int side_ends(const Unit *u, int i, int truth) {
  for (;; i++)
    if (one_of(u->t[i].s, "|(|[|{|"))
      i = closing(u, i);
    else if (is_border(u, i, truth))
      return i;
}

static void check_side(Walk *w, int i, int end) {
  int who;
  if (i < end && is_worked(w, i, end, &who))
    refuse_double(w, who, "compares", "be a little more or less");
}

void check_truth(Walk *w, int end) {
  check_side(w, w->i, end);
}

// A comparison that C makes in double falls the other way for some values: a loop goes round once
// more, `i * .01 * 100 == i` is another answer for every fourth i.
void check_comparison(Walk *w) {
  const Unit *u = w->u;
  int i = w->i, truth = one_of(u->t[i].s, "|&&|?|!|") || same(u->t[i].s, "||");
  if (!truth && !one_of(u->t[i].s, "|<|>|<=|>=|==|!=|"))
    return;
  if (!is(u, i, "!"))
    check_side(w, side_begins(u, i, truth), i);
  if (!is(u, i, "?"))
    check_side(w, i + 1, is(u, i, "!") ? unary_end(w, i + 1) : side_ends(u, i + 1, truth));
}

void check_change(Walk *w, int end) { // w->i: at the = or +=
  Unit *u = w->u;
  int here = w->i;
  if (thing_at(w, left_side(u, here), here).kind == CUT)
    check_cut(w, here + 1, end, !is(u, here, "="));
  w->i = here;
}

void check_return(Walk *w, int end) {
  const Decl *d = w->d;
  int here = w->i;
  if (thing_of(w, d->unit, d->from, d->spec, d->spec, d->at).kind == CUT &&
      !has(d->unit, d->spec, d->at, "*"))
    check_cut(w, here + 1, end, 0);
  w->i = here;
}
#endif
