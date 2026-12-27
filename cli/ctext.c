// ctext.c: reads C for the bridge: words and signs, and what a file declares at its top level.
#include "cli.h"
#ifdef __APPLE__ // only a Mac has a chip to translate for
#include <ctype.h>
#include <stdlib.h>
#include <string.h>

int same(const char *a, const char *b) { return *a == *b && !strcmp(a, b); } // quicker
int one_of(const char *word, const char *list) { // list: "|const|static|"
  size_t n = strlen(word);
  for (const char *p = list + 1; n && (p = strstr(p, word)); p++)
    if (p[-1] == '|' && p[n] == '|')
      return 1;
  return 0;
}

void *one_more(void *list, int n, size_t size) { // room for entry n of a list that doubles
  if (n & (n - 1))
    return list;
  list = realloc(list, size * (n ? n * 2 : 1));
  if (!list)
    fail(FAILED, "out of memory");
  return list;
}

// ---- words and signs ------------------------------------------------------------
static char *piece(const char *s, size_t n) {
  char *p = need(n + 1);
  memcpy(p, s, n);
  return p;
}

static const char *line_end(const char *p) { // of a directive, which may go on after a backslash
  while (*p && *p != '\n')
    p += *p == '\\' && p[1] ? 2 : 1;
  return p;
}

typedef struct {
  const char *p, *file;
  int line, system; // system: inside a header of the system, whose declarations are not taken
  int packed, before[32], n_before; // #pragma pack: now, and what each `push` keeps
} Reader;

static void read_pack(Reader *r, const char *words) { // `(push, 1)`, `(2)`, `(pop)`, `()`
  const char *number = words + strcspn(words, "0123456789");
  int push = strstr(words, "push") != 0;
  if (push && r->n_before < 32)
    r->before[r->n_before++] = r->packed;
  if (strstr(words, "pop"))
    r->packed = r->n_before ? r->before[--r->n_before] : 0;
  else if (*number || !push)
    r->packed = atoi(number);
}

// `# 12 "film.c" 1 3` says where the text comes from; 3 marks a header of the system.
static void directive(Reader *r, Unit *u) {
  const char *p = r->p + 1, *end = line_end(p);
  while (*p == ' ')
    p++;
  if (!strncmp(p, "line ", 5))
    p += 5;
  if (isdigit((unsigned char)*p)) {
    int line = strtol(p, (char **)&p, 10);
    const char *name = strchr(p, '"');
    if (name && name < end) {
      const char *close = end;
      while (*--close != '"')
        ;
      r->file = piece(name + 1, close - name - 1);
      r->system = memchr(close, '3', end - close) != 0;
    }
    r->line = line - 1; // the end of this line adds one
  } else if (!strncmp(p, "define ", 7)) {
    p += 7;
    u->macros.v = one_more(u->macros.v, u->macros.n, sizeof(char *));
    size_t n = 0;
    while (isalnum((unsigned char)p[n]) || p[n] == '_')
      n++;
    u->macros.v[u->macros.n++] = piece(p, n);
  } else if (!strncmp(p, "pragma pack", 11))
    read_pack(r, piece(p + 11, end - p - 11));
  for (; r->p < end; r->p++)
    r->line += *r->p == '\n';
}

static size_t length_of(const char *p, char *kind) {
  static const char *const signs[] = {"...", "<<=", ">>=", "->", "++", "--", "<<", ">>",
                                      "<=",  ">=",  "==",  "!=", "&&", "||", "+=", "-=",
                                      "*=",  "/=",  "%=",  "&=", "|=", "^=", "::"};
  size_t n = 1;
  if (isalpha((unsigned char)*p) || *p == '_') {
    *kind = WORD;
    while (isalnum((unsigned char)p[n]) || p[n] == '_')
      n++;
  } else if (isdigit((unsigned char)*p) || (*p == '.' && isdigit((unsigned char)p[1]))) {
    const char *exponent = p[1] == 'x' || p[1] == 'X' ? "pP" : "eE"; // 1e-3, 0x1p-3
    *kind = NUMBER;
    while (isalnum((unsigned char)p[n]) || p[n] == '.' || p[n] == '_' ||
           ((p[n] == '+' || p[n] == '-') && strchr(exponent, p[n - 1])))
      n++;
  } else if (*p == '"' || *p == '\'') {
    *kind = QUOTED;
    while (p[n] && p[n] != *p)
      n += p[n] == '\\' && p[n + 1] ? 2 : 1;
    n += p[n] != 0; // cc -E lets a text without an end pass
  } else {
    *kind = SIGN;
    for (size_t i = 0; i < sizeof signs / sizeof *signs; i++)
      if (!strncmp(p, signs[i], strlen(signs[i])))
        return strlen(signs[i]);
  }
  return n;
}

static const char *after_comment(Reader *r) { // 0 if none begins here
  const char *p = r->p, *end;
  if (p[0] != '/' || (p[1] != '/' && p[1] != '*'))
    return 0;
  if (p[1] == '/')
    return p + strcspn(p, "\n");
  end = strstr(p + 2, "*/");
  end = end ? end + 2 : p + strlen(p);
  for (; p < end; p++)
    r->line += *p == '\n';
  return end;
}

static void add_token(Unit *u, Token t) {
  u->t = one_more(u->t, u->n, sizeof *u->t);
  u->t[u->n++] = t;
}

static int opens_type(const Unit *u, int open) { // the { at open: of a struct, a union, an enum
  int i = open - 1 - (open > 1 && u->t[open - 1].kind == WORD &&
                      !one_of(u->t[open - 1].s, "|struct|union|enum|"));
  return i >= 0 && one_of(u->t[i].s, "|struct|union|enum|");
}

static void read_tokens(Unit *u, const char *s) {
  Reader r = {.p = s, .file = u->file, .line = 1};
  int fresh = 1; // nothing on this line yet
  // The text may break off anywhere. Between a ; before it and one behind it, every search for the
  // end of something finds one. Two before it, for some look at the word before what they found.
  const Token border = {.s = ";", .file = r.file, .line = 1, .kind = SIGN};
  add_token(u, border);
  add_token(u, border);
  while (*r.p) {
    const char *after = after_comment(&r);
    if (after || isspace((unsigned char)*r.p)) {
      fresh |= !after && *r.p == '\n';
      r.line += !after && *r.p == '\n';
      r.p = after ? after : r.p + 1;
      continue;
    }
    if (*r.p == '#' && fresh) {
      directive(&r, u);
      continue;
    }
    fresh = 0;
    Token t = {.file = r.file, .line = r.line};
    size_t n = length_of(r.p, &t.kind);
    if (!r.system) {
      t.s = piece(r.p, n);
      add_token(u, t);
      if (r.packed && same(t.s, "{") && opens_type(u, u->n - 1)) { // as if it were an attribute
        static const char *const mark[] = {"__attribute__", "(", "#pragma pack", ")", "{"};
        u->n--;
        for (int i = 0; i < 5; i++)
          add_token(u, (Token){mark[i], t.file, t.line, i % 2 || i == 4 ? SIGN : WORD});
      }
    }
    r.p += n;
  }
  add_token(u, (Token){.s = ";", .file = r.file, .line = r.line, .kind = SIGN});
  add_token(u, (Token){.s = "", .file = r.file, .line = r.line, .kind = NOTHING});
  u->n--;
}

int is(const Unit *u, int i, const char *s) { return i >= 0 && i < u->n && same(u->t[i].s, s); }

int closing(const Unit *u, int i) { // the bracket that closes the one at i
  for (int depth = 0; i < u->n; i++) {
    if (u->t[i].kind == SIGN && strchr("([{", *u->t[i].s))
      depth++;
    if (u->t[i].kind == SIGN && strchr(")]}", *u->t[i].s) && --depth == 0)
      return i;
  }
  return u->n - 1;
}

int find_sign(const Unit *u, int i, int end, const char *list) { // outside brackets; end if none
  for (; i < end; i++) {
    if (u->t[i].kind != SIGN)
      continue;
    if (one_of(u->t[i].s, list))
      return i;
    if (strchr("([{", *u->t[i].s))
      i = closing(u, i);
  }
  return end;
}

int opening(const Unit *u, int i) {
  for (int depth = 0; i > 0; i--) {
    if (u->t[i].kind == SIGN && strchr(")]}", *u->t[i].s))
      depth++;
    if (u->t[i].kind == SIGN && strchr("([{", *u->t[i].s) && --depth == 0)
      return i;
  }
  return 0;
}

// Where the type begins in the declaration that goes on at i.
static int front_of(const Unit *u, int i) {
  int now = i;
  while (i > 0 && !is(u, i - 1, ";") && !is(u, i - 1, "{") && !is(u, i - 2, "for")) {
    int open = one_of(u->t[i - 1].s, "|)|]|}|") ? opening(u, i - 1) : i - 1;
    int goes_on = i < now && one_of(u->t[i].s, "|,|)|]|[|.|"); // `(V){1, 2, 3},`
    if (is(u, i - 1, "}") && !opens_type(u, open) && !is(u, open - 1, "=") && !goes_on)
      break; // the end of a function
    i = open;
  }
  while (i < now && one_of(u->t[i].s, "|typedef|static|extern|const|volatile|"))
    i++;
  return i;
}

#define ASKS_TYPE "|typeof|__typeof__|__typeof|_Atomic|"

static int layout_word(const Unit *u, int i, int end) { // end if the attribute has none
  while (i < end && !one_of(u->t[i].s, "|packed|__packed__|aligned|__aligned__|vector_size|"
                                       "__vector_size__|ext_vector_type|__ext_vector_type__|mode|"
                                       "__mode__|ms_struct|__ms_struct__|#pragma pack|"))
    i++;
  return i;
}

// `typeof(unsigned int)` is `unsigned int`, and so is `_Atomic(unsigned int)` for one who only
// reads. Gives the place of the ); 0 if the type in the brackets is not plain to see.
static int plain_type(const Unit *u, int i) {
  int end = closing(u, i + 1);
  for (int k = i + 2; k < end; k++)
    if (!is_type_word(u->t[k].s) && !one_of(u->t[k].s, "|const|volatile|"))
      return 0;
  return end;
}

// Drops the words that say nothing to the chip and would only be in the way. An attribute that
// changes how things lie in memory stays as `__attribute__(packed)`, in the place of _Alignas:
// what has it is refused.
static void drop_noise(Unit *u) {
  int n = 0;
  for (int i = 0; i < u->n; i++) {
    const char *s = u->t[i].s;
    int old = one_of(s, "|__attribute__|__attribute|__asm__|__asm|asm|") && is(u, i + 1, "(");
    if (old || (same(s, "[") && is(u, i + 1, "["))) { // `[[gnu::packed]]`
      int end = closing(u, i + old), word = layout_word(u, i, end), front = front_of(u, n);
      if (word < end) {
        Token t = u->t[word], kept[] = {{"__attribute__", t.file, t.line, WORD},
                                        {"(", t.file, t.line, SIGN},
                                        t,
                                        {")", t.file, t.line, SIGN}};
        memmove(u->t + front + 4, u->t + front, (n - front) * sizeof *u->t);
        memcpy(u->t + front, kept, sizeof kept);
        n += 4;
      }
      i = end;
    } else if (one_of(s, ASKS_TYPE) && is(u, i + 1, "(") && plain_type(u, i)) {
      for (int end = plain_type(u, i++); ++i < end;)
        u->t[n++] = u->t[i];
    } else if (same(s, "_Atomic") && (is_type_word(u->t[i + 1].s) || is_type_word(u->t[i - 1].s))) {
      continue;
    } else if (!one_of(s, "|inline|__inline|__inline__|restrict|__restrict|__restrict__|register|"
                        "_Noreturn|__extension__|"))
      u->t[n++] = u->t[i];
  }
  u->t[n] = u->t[u->n];
  u->n = n;
}

// ---- declarations ---------------------------------------------------------------
int is_type_mark(const char *s) {
  return one_of(s, "|const|volatile|static|extern|typedef|struct|union|enum|_Alignas|"
                   "__attribute__|");
}
int is_type_word(const char *s) {
  return one_of(s, "|void|char|short|int|long|float|double|signed|unsigned|_Bool|size_t|"
                   "ptrdiff_t|int8_t|uint8_t|int16_t|uint16_t|int32_t|uint32_t|int64_t|uint64_t|");
}

int after_specifiers(const Unit *u, int i) { // `static const struct Place {...}` and the like
  for (int typed = 0;; i++) {
    const char *s = u->t[i].s;
    if (one_of(s, "|const|volatile|static|extern|typedef|"))
      continue;
    if (one_of(s, "|_Alignas|__attribute__|")) {
      i = closing(u, i + 1);
    } else if (one_of(s, ASKS_TYPE)) {
      typed |= is(u, i + 1, "(");
      i = is(u, i + 1, "(") ? closing(u, i + 1) : i;
    } else if (one_of(s, "|struct|union|enum|")) {
      if (u->t[i + 1].kind == WORD)
        i++;
      if (is(u, i + 1, "{"))
        i = closing(u, i + 1);
      typed = 1;
    } else if (is_type_word(s) && (!typed || !strstr(s, "_t"))) { // `int size_t` is a name
      typed = 1;
    } else if (!typed && u->t[i].kind == WORD) {
      typed = 1;
    } else
      return i;
  }
}

int is_nothing(const Unit *u, int i, int end) {
  return i >= end || (i + 1 == end && is(u, i, "0")) ||
         (is(u, i, "(") && is(u, i + 1, "(") && is(u, i + 2, "void"));
}

int declared(const Unit *u, int i, int end) { // place of the name in `*const (*name)[3]`
  while (i < end && (u->t[i].kind != WORD || one_of(u->t[i].s, "|const|volatile|")))
    i++;
  return i;
}

int has(const Unit *u, int i, int end, const char *word) { // outside brackets
  for (; i < end; i++) {
    if (is(u, i, "{"))
      i = closing(u, i);
    else if (is(u, i, word))
      return 1;
  }
  return 0;
}

static Decl *new_decl(Unit *u, int kind, int from, int end) {
  Decl *d = need(sizeof *d);
  *d = (Decl){.unit = u, .kind = kind, .from = from, .end = end};
  u->decls = one_more(u->decls, u->n_decls, sizeof *u->decls);
  return u->decls[u->n_decls++] = d;
}

static void new_name(Decl *d, const char *name, int tag) {
  Unit *u = d->unit;
  if (!d->n_names++)
    d->name = u->n_names;
  u->names = one_more(u->names, u->n_names, sizeof *u->names);
  u->names[u->n_names++] = (Named){.name = name, .tag = tag, .decl = d};
}

static void names_in_enum(Decl *d, int open) {
  const Unit *u = d->unit;
  for (int i = open + 1, end = closing(u, open); i < end;
       i = find_sign(u, i, end, "|,|") + 1)
    new_name(d, u->t[i].s, 0);
}

static void names_in_type(Decl *d) { // tags and enumerators, also those of inner types
  const Unit *u = d->unit;
  for (int i = d->from; i < d->end; i++) {
    if (!one_of(u->t[i].s, "|struct|union|enum|"))
      continue;
    int open = i + 1 + (u->t[i + 1].kind == WORD);
    if (!is(u, open, "{"))
      continue;
    if (open == i + 2)
      new_name(d, u->t[i + 1].s, 1);
    if (is(u, i, "enum"))
      names_in_enum(d, open);
  }
}

static void add_declarators(Unit *u, int from, int spec, int end) {
  int type = is(u, from, "typedef"), fixed = has(u, from, spec, "static");
  Decl *whole = 0;
  if (type || is(u, spec - 1, "}")) {
    whole = new_decl(u, TYPE, from, type ? end : spec);
    names_in_type(whole);
  }
  for (int i = spec, next; i < end; i = next + 1) {
    next = find_sign(u, i, end, "|,|");
    int name = declared(u, i, next);
    if (type) {
      new_name(whole, u->t[name].s, 0);
      continue;
    }
    Decl *d = new_decl(u, VALUE, from, next);
    d->spec = spec;
    d->at = i;
    d->local = fixed;
    if (is(u, name + 1, "(") && !is(u, name - 1, "*"))
      d->kind = PROMISE;
    else if (has(u, from, spec, "extern") && find_sign(u, i, next, "|=|") == next)
      d->kind = PROMISE;
    new_name(d, u->t[name].s, 0);
  }
}

static int next_declaration(const Unit *u, int i, int *body) { // its end; *body: `{` or 0
  int init = 0;
  *body = 0;
  for (; i < u->n; i++) {
    init |= is(u, i, "=");
    if (is(u, i, ";"))
      return i + 1;
    int after_head = is(u, i - 1, ")") || is(u, i - 1, "]") || is(u, i - 1, "const");
    if (is(u, i, "{") && after_head && !init) {
      *body = i;
      return closing(u, i) + 1;
    }
    if (u->t[i].kind == SIGN && strchr("([{", *u->t[i].s))
      i = closing(u, i);
  }
  return i;
}

static const char *name_in(const Decl *d) { // of a value or a function
  return d->unit->t[declared(d->unit, d->at, d->end)].s;
}

static int hash(const Unit *u, const char *s) {
  unsigned h = 0;
  while (*s)
    h = h * 31 + (unsigned char)*s++;
  return h % u->n_hashed;
}
static void index_names(Unit *u) {
  u->n_hashed = 2 * u->n_names + 1;
  u->hashed = need(sizeof *u->hashed * u->n_hashed);
  for (int i = 0; i < u->n_hashed; i++)
    u->hashed[i] = -1;
  for (int i = u->n_names; i--;) { // from the end, so that the first comes first
    int *first = &u->hashed[hash(u, u->names[i].name)];
    u->names[i].next = *first;
    *first = i;
  }
}
Named *next_named(const Unit *u, const char *name, const Named *before) {
  int i = before ? before->next : u->hashed[hash(u, name)];
  while (i >= 0 && !same(u->names[i].name, name))
    i = u->names[i].next;
  return i < 0 ? 0 : &u->names[i];
}

// One name may be declared several times. `static` said once holds for all. Of `const int list[3];`
// and `const int list[3] = {...};` the one with the values counts, else the one with a size.
static void settle(Unit *u) {
  for (int i = 0; i < u->n_decls; i++) {
    Decl *d = u->decls[i];
    if (d->kind == TYPE)
      continue;
    int has_value = find_sign(u, d->at, d->end, "|=|") < d->end, name = declared(u, d->at, d->end);
    int open = d->kind == VALUE && is(u, name + 1, "[") && is(u, name + 2, "]");
    for (Named *n = 0; (n = next_named(u, name_in(d), n));) {
      Decl *e = n->decl;
      if (e == d || e->kind == TYPE)
        continue;
      int later = e->name > d->name;
      d->local |= e->local;
      if (d->kind == VALUE && e->kind == VALUE && !has_value &&
          (later || find_sign(u, e->at, e->end, "|=|") < e->end) &&
          !(later && !open && is(u, declared(u, e->at, e->end) + 2, "]") &&
            find_sign(u, e->at, e->end, "|=|") == e->end))
        d->kind = PROMISE;
    }
  }
}

// All that looks for the other bracket relies on there being one.
static int is_balanced(const Unit *u) {
  char *open = 0; // the brackets that are still to come
  int n = 0;
  for (int i = 0; i < u->n; i++) {
    const char *at = u->t[i].kind == SIGN ? strchr("([{", *u->t[i].s) : 0;
    if (at) {
      open = one_more(open, n, 1);
      open[n++] = *at == '(' ? ')' : *at == '[' ? ']' : '}';
    } else if (u->t[i].kind == SIGN && strchr(")]}", *u->t[i].s) &&
             (!n || open[--n] != *u->t[i].s))
      return 0;
  }
  return !n;
}

Unit *read_unit(const char *file, const char *s, int film) {
  Unit *u = need(sizeof *u);
  *u = (Unit){.file = file, .film = film};
  read_tokens(u, s);
  if (!is_balanced(u)) // first: drop_noise() looks for brackets as well
    return 0;
  drop_noise(u);
  for (int i = 0, body, end; i < u->n; i = end) {
    stop_if_wanted(); // a film may have very many
    end = next_declaration(u, i, &body);
    int spec = after_specifiers(u, i);
    if (body) {
      Decl *d = new_decl(u, FUNCTION, i, end);
      d->spec = spec;
      d->at = declared(u, spec, end);
      d->local = has(u, i, spec, "static");
      new_name(d, u->t[d->at].s, 0);
    } else if (!is(u, i, ";") && !is(u, i, "_Static_assert"))
      add_declarators(u, i, spec, end - 1);
  }
  index_names(u);
  settle(u);
  return u;
}

// ---- the hand-written Metal text ------------------------------------------------
// Only two things are asked of it: which names it declares, and which others it uses. So it is
// read loosely, without knowing Metal's types.
void add_word(Names *l, const char *s) {
  l->v = one_more(l->v, l->n, sizeof *l->v);
  l->v[l->n++] = (char *)s;
}
int in_list(const Names *l, const char *s) {
  for (int i = 0; i < l->n; i++)
    if (same(l->v[i], s))
      return 1;
  return 0;
}

static int skip_attribute(const Unit *u, int i) { // `[[buffer(0)]]`
  while (is(u, i, "[") && is(u, i + 1, "["))
    i = closing(u, i) + 1;
  return i;
}

static int after_template(const Unit *u, int i) { // `<float, access::read>`; i if there is none
  if (!is(u, i, "<"))
    return i;
  int at = i, depth = 0;
  for (; at < u->n && !one_of(u->t[at].s, "|;|{|}|&&|(|"); at++) {
    depth += is(u, at, "<") - is(u, at, ">") - 2 * is(u, at, ">>");
    if (depth <= 0)
      return at + 1;
  }
  return i;
}

static int is_plain_word(const Token *t) {
  return t->kind == WORD &&
         !one_of(t->s, "|return|else|case|goto|struct|enum|union|class|using|namespace|typename|"
                       "new|sizeof|do|const|constexpr|static|constant|device|thread|threadgroup|"
                       "template|");
}

static void hidden_names(const Unit *u, int from, int end, Names *hidden) {
  for (int i = from; i < end; i++) {
    if (!is_plain_word(&u->t[i]))
      continue;
    int at = after_template(u, i + 1), marks = at;
    while (is(u, at, "*") || is(u, at, "&") || is(u, at, "const"))
      at++;
    // `a * b` is only taken for a declaration where one can stand
    if (at > marks && i > from && u->t[i - 1].kind != WORD && !one_of(u->t[i - 1].s, "|;|{|}|"))
      continue;
    if (at >= end || u->t[at].kind != WORD || !one_of(u->t[at + 1].s, "|=|;|,|)|(|[|:|{|"))
      continue;
    add_word(hidden, u->t[at].s);
    int stop = find_sign(u, at, end, "|;|)|"); // float a = 1, b;
    for (int k = at; is(u, stop, ";") && (k = find_sign(u, k, stop, "|,|")) < stop; k++)
      add_word(hidden, u->t[declared(u, k, stop)].s);
  }
}

static void hand_names(const Unit *u, int from, int end, int body, Names *hand) {
  int call = from;
  while (call < end && !is(u, call, "(")) // skips brackets, but not to the end of a body
    call = is(u, call, "[") || is(u, call, "{") ? closing(u, call) + 1 : call + 1;
  int init = find_sign(u, from, end, "|=|");
  if (body || (call < end && call < init)) {
    if (call > from && u->t[call - 1].kind == WORD)
      add_word(hand, u->t[call - 1].s);
    return;
  }
  for (int i = from; i < end; i++) {
    if (u->t[i].kind == WORD && one_of(u->t[i + 1].s, "|=|;|,|[|{|:|"))
      add_word(hand, u->t[i].s);
    if (is(u, i, "{") && has(u, from, i, "enum"))
      for (int k = i + 1, stop = closing(u, i); k < stop; k = find_sign(u, k, stop, "|,|") + 1)
        add_word(hand, u->t[k].s);
    if (u->t[i].kind == SIGN && strchr("([{", *u->t[i].s))
      i = closing(u, i);
  }
}

static void used_names(const Unit *u, int from, int end, Names *used) {
  Names hidden = {0, 0};
  hidden_names(u, from, end, &hidden);
  for (int i = from; i < end; i++) {
    i = skip_attribute(u, i);
    if (i >= end || u->t[i].kind != WORD || is(u, i + 1, "::") || is(u, i - 1, "::"))
      continue;
    int field = is(u, i - 1, ".") || is(u, i - 1, "->"), of_code = is(u, i - 2, "code");
    if (field ? of_code && is(u, i + 1, "(") : !in_list(&hidden, u->t[i].s))
      if (!in_list(used, u->t[i].s))
        add_word(used, u->t[i].s);
  }
}

static void read_part(const Unit *u, int i, int stop, Names *hand, Names *used) {
  for (int body, end; i < stop; i = end) {
    end = next_declaration(u, i, &body);
    if (end > stop)
      end = stop;
    if (is(u, i, "struct") && is(u, i + 1, "Code") && is(u, i + 2, "{")) {
      add_word(hand, "Code");
      read_part(u, i + 3, closing(u, i + 2), hand, used);
      continue;
    }
    hand_names(u, i, end, body, hand);
    used_names(u, i, end, used);
  }
}

int read_metal(const char *s, Names *hand, Names *used) {
  Unit *u = need(sizeof *u);
  *u = (Unit){.file = "chip.metal"};
  read_tokens(u, s);
  *hand = u->macros;
  *used = (Names){0, 0};
  read_part(u, 0, u->n, hand, used);
  return u->macros.n;
}
#endif
