// cli.h: what the files of the onda command share.
//
// The command does one thing and ends, so text it makes is never freed.
#pragma once
#define _GNU_SOURCE // Linux: renameat2, vasprintf
#include <stdint.h>
#include <stdio.h>
#include <sys/types.h>

#define ONDA_VERSION "0.1.0" // what onda --version says; when it changes: CONTRIBUTING.md, "Versions"

// exit statuses; a run stopped by a signal ends with 128 + its number, 130 for Ctrl-C
enum { DONE = 0, FAILED = 1, WRONG_USE = 2, NO_WINDOW = 3 };

// ---- util.c
typedef struct {
  char **v;
  int n;
} Names;

#define PRINTF(a, b) __attribute__((format(printf, a, b)))
void complain(const char *fmt, ...) PRINTF(1, 2); // "onda: ..." on standard error
_Noreturn void fail(int status, const char *fmt, ...) PRINTF(2, 3); // the same, then exit
void promise(const char *path); // what this command is to make: if it fails, one is told that an older one
                                // is there. 0: it is made
_Noreturn void end_failed(void); // for status FAILED there is no other way out. Why has been said
char *text(const char *fmt, ...) PRINTF(1, 2);
void *need(size_t n);
int whole_number(const char *s, int most); // -1 if s is not a number from 0 to most

char *read_file(const char *path, size_t *n); // 0 if it cannot; a 0 byte follows the text
int write_file(const char *path, const char *data, size_t n); // 0, or -1 and errno
void make_dir(const char *path);
int put_in_place(const char *part, const char *final); // flush, rename; 0, or -1 and errno
void remove_all(const char *path);                     // a file, or a folder with its contents
Names list_dir(const char *path, int (*wanted)(const char *name)); // sorted; empty if missing
int ends_with(const char *s, const char *end);

#define IS_ONDAS_FAULT \
  "This is a fault of Onda, not of the film. Please report it: CONTRIBUTING.md in Onda's folder says how"

#define HASH_START 0xcbf29ce484222325u
uint64_t hash_bytes(uint64_t h, const void *data, size_t n); // 64-bit FNV-1a
uint64_t hash_text(uint64_t h, const char *s);               // with its 0 byte
uint64_t hash_number(uint64_t h, long long v);

// ---- proc.c
void signals_init(void);
pid_t start(char *const argv[], int in, int out, int err); // -1: nothing in, out to stderr
pid_t wait_child(int *status); // the next one to end; a signal ends all of them and the command
pid_t wait_child_or_alarm(int *status); // the same, or 0 when the time set with alarm() is over
pid_t wait_child_a_second(int *status); // the same, or -1 when a second has gone by
void stop_if_wanted(void); // for work that takes long without waiting for a program
void stop_if_meant(int sig); // a program ended by it: if that is how one stops onda, it stops
void stop_children(void); // for a command that fails
void open_pipe(int fd[2]);
FILE *scratch_file(void); // has no name and is gone when closed
char *contents(FILE *f);  // all that is in it, as text; closes it
void nap(void); // a moment's wait that a signal can end like wait_child
int run(char *const argv[], int out, int err); // returns the wait status
char *output_of(char *const argv[], int *status);
char *how_it_ended(int status); // "ended with status 1"

// ---- system.c
char *own_path(void); // of the running command, links not followed
int take_lock(const char *path, int wait); // held until closed; -1 if taken and not waiting
int rename_new_path(const char *from, const char *to); // never replaces anything; 0, or -1 and errno
int open_to_others(const char *folder);                // 0, or -1 and errno
void begin_work(const char *doing); // from now on run_long() says now and then for how long
int run_long(char *const argv[]);   // like run(), and nothing goes elsewhere
void end_work(void);
long long memory_size(void);        // of this machine, in bytes
long long memory_of(pid_t pid);     // what a program has of it now, swapped out or not; 0: it has ended
long long seconds_now(void);        // only good for differences
int disk_is_full(void);
char *how_ffmpeg_ended(int status); // as how_it_ended(), or in words: "found the disk full"
char *log_end(const char *path, const char *all); // its last 10 lines, and how many stood before them;
                                                  // all: the file that will have the whole of it
void show_log(const char *path, const char *all); // them, to standard error
void place(const char *part, const char *final);
int is_part(const char *name);      // of a file that is not done
int is_left(const char *name);      // a part file whose process is gone
const char *folder(void);           // the name of the workspace's folder

// ---- workspace.onda, by way of glue.c
enum { DRAFT, NORMAL, HIGH };
enum { ENGINE_C, ENGINE_METAL };
enum { X264, HEVC };
enum { IN_C, IN_ONDA };
typedef struct {
  char *title;
  int w, h, fps, quality, engine, encoder;
} Settings;

extern char *ROOT;      // holds engine/ and templates/
extern char *WORKSPACE; // full path; the command works inside it
extern int FILM_RATE;   // fps of onda.conf: with it a film in Onda counts its frames, also when it
                        // is drawn with another

void help(const char *command); // "": of all
void guide(const char *page);   // "": lists them
void new_library(const char *name);
void add(const char *libraries, int is_replaced, int is_cut, const char *name); // libraries, pictures: one a
                                                  // line; "": lists them. name: of a picture, or ""
void find_root(void);
void enter_workspace(Settings *s);
void new_workspace(const char *title, int language);
int parse_size(const char *s, int *w, int *h); // 1 if it is one
int parse_name(const char *const *names, const char *s); // its number in the list; -1: not in it
extern const char *const quality_name[], *const engine_name[], *const encoder_name[];
extern const char *const language_name[];
extern const char SIZE_HELP[], QUALITY_HELP[], ENGINE_HELP[], ENCODER_HELP[], LANGUAGE_HELP[];
char *shown(const char *path); // a path in the workspace as the user can use it

// ---- build.c
int is_c(const char *name); // of a file: a C file, and not a hidden one
// Path of the program. chip: built to draw with the graphics chip. no_chip: 0 if nothing will be
// drawn; else it gets why the chip cannot draw this film, or 0 if it can.
char *build_film(int chip, char **no_chip);
// For onda play and a film in Onda: the program that can be told other numbers (numbers.onda). Any
// film that differs only in them has the same one. program: 0, or one that was made before; then 0
// comes back if it cannot show the film as it is now. *list: numbers.txt of the film as it is now.
// *built_with: numbers.h of the program.
char *build_with_numbers(char *program, char **files, char **list, char **built_with);
// For onda compare: another state of the film, built for the same engine.
typedef struct {
  char *program;  // 0: there is none
  Names changed;  // the film's own files that are different in the one that is there now
  long long made; // when it was built
  int is_kept, is_same, is_onda_changed; // by --keep; made of the same code; the files of Onda are others
  int is_known;   // 0: its files changed while it was built, and nobody can say what they were
} Version;
Version version_before(const char *program); // program: what build_film() gave
Version version_of(const char *other, const char *program); // other: that of another folder
int keep_version(const char *program); // --keep; 0: it is not known what it was made of
char *tool_version(const char *tool, const char *flag);
char **cc_with(char *const more[]); // "cc", the flags of every build, and these
// Fails if cc, or a program that cc started, was killed: that says nothing about the film. If it
// crashed by itself, that does: "the compiler crashed (Abort trap: 6)". Else 0.
char *crashed(int status, const char *said);
int fast_cores(void);
extern char *const onda_casts[]; // more flags for the C that is made of Onda; ends with 0
extern char *const exact[]; // all flags for what a film works out only once (works_out_once); so, too
uint64_t setup_here(void);       // of cc, its flags and settings, processor, the engine's folder

// ---- language.c: films and files of the engine written in Onda
int is_onda(const char *name);     // of a file
int is_onda_own(const char *name); // of one in own_folder()
Names onda_files(void);            // of the film; none if it is in C. Fails if it is in both
char *own_folder(void);            // what the compiler reads besides the film
char *language_program(void);      // the compiler
// Into folder/film.c, with numbers.h and numbers.txt too; fails if the film is wrong.
void translate(Names files, const char *folder, int with_numbers);
// more: the folder for film.c and moments, the question, from and until in microseconds, every; 0
void translate_question(Names files, char *const *more);
void translate_system(Names files, const char *c); // the engine's, into the file c
char *chip_refusal(const char *film_c); // why the chip cannot draw this C from Onda, or 0
int works_out_once(const char *film_c);   // is there something that is done only once?

// ---- ctext.c: C text as words and signs, and what it declares at its top level
enum { NOTHING, WORD, NUMBER, QUOTED, SIGN };
typedef struct {
  const char *s, *file;
  int line;
  char kind;
} Token;
typedef struct Unit Unit;
typedef struct Decl Decl;
enum { TYPE, VALUE, FUNCTION, PROMISE }; // PROMISE: declared here, defined elsewhere
struct Decl {
  Unit *unit;
  int kind;
  int from, end; // its tokens; VALUE: up to the end of its own declarator
  int spec, at;  // VALUE, FUNCTION: end of the specifiers; its declarator, or its name
  int name, n_names; // its names, in the unit's list
  int local;     // static: other files do not see it
  // the bridge notes here:
  Decl *first;        // the same text, when a header was read through several files
  int state;          // 0, being taken, taken
  int variable;       // a part of the film's state
  int shared;         // TYPE: a part of the film's state is made of it
  int far;            // TYPE: a table is made of it; its pointers are numbers on the chip
  int early;          // VALUE: a type needs it, for the size of a list
  int only_glue;      // the glue needs it, Metal does not or not yet
  int counted;        // VALUE: the glue has a copy, for a size or for the film's state
  int words, own;     // FUNCTION: its words with those of all it calls; without those of real calls
  int call;           // FUNCTION: a real call for the chip (choose_calls)
  const Decl *inside; // VALUE: the function that this static table stands in...
  const char *out;    // ...and what it is called in the Metal text
  Decl *by;           // the first that uses it...
  const Token *by_at; // ...and where
};
typedef struct {
  const char *name, *out; // out: what it is called in the Metal text
  int tag;                // it stands after struct, union or enum
  Decl *decl;
  int next; // the next in the list with the same hash; -1: none
} Named;
struct Unit { // one .c file with all it includes, but nothing from the system
  const char *file;
  int film; // 0: the engine's
  Token *t; // one more than n, a NOTHING
  Decl **decls;
  Named *names;
  Names macros;
  int n, n_decls, n_names;
  int *hashed, n_hashed; // the first name with each hash
};
Unit *read_unit(const char *file, const char *s, int film); // 0: a bracket is missing
// hand: the names that this Metal text declares, macros first. used: the others in it
int read_metal(const char *s, Names *hand, Names *used); // returns the number of macros
int same(const char *a, const char *b);
int one_of(const char *word, const char *list); // list: "|const|static|"
int in_list(const Names *l, const char *s);
void add_word(Names *l, const char *s);
void *one_more(void *list, int n, size_t size); // the list, with room for entry n
int is(const Unit *u, int i, const char *s);    // is that the token at i?
Named *next_named(const Unit *u, const char *name, const Named *before); // before 0: the first
int has(const Unit *u, int i, int end, const char *word);       // between, but not in { }
int closing(const Unit *u, int i);                              // the bracket that closes this one
int opening(const Unit *u, int i);                              // the one that this one closes
int find_sign(const Unit *u, int i, int end, const char *list); // not in brackets; end if none
int is_type_word(const char *s);              // int, float ...
int is_type_mark(const char *s);              // const, struct ...
int is_nothing(const Unit *u, int i, int end); // 0 or NULL
int after_specifiers(const Unit *u, int i);    // `static const struct Place`
int declared(const Unit *u, int i, int end);   // place of the name in `*const name[3]`

// ---- metal.c: writes one declaration of a C file as Metal
typedef struct {
  char *s;
  int n;
  const Decl *of; // the declaration that its end was made from
} Text;
typedef struct {
  const char *name, *out;
  int fixed;    // a constant
  int tag;      // of a struct or an enum: the place of its {
  int from, spec, at, end; // else how it is declared, as in Decl; end 0: a name of an enum
} Local;
typedef struct { // a declaration being written
  Unit *u;
  Decl *d;
  int i; // the token it is at
  Text *out, *tables;
  Local *locals; // names inside the function, the innermost last
  int n_locals, in_table; // in_table: in the values of one
  int *addresses, n_addresses; // tokens of a table: a "text" or a NULL for a pointer in it
  int numbers;            // the pointers of the struct being written are numbers
  Text checks;            // of the pointers just declared, for where a statement can stand
} Walk;
void put(Text *o, const char *s);
void write_decl(Decl *d, const char *out, Text *o, Text *tables); // tables: static ones, lifted
void write_expression(Decl *d, int from, int end, Text *o);       // tokens from..end-1 of d
void write_field(Decl *d, const char *out, Text *o);              // of the film's state
int first_star(const Decl *d);                                    // -1 if it is no pointer
int is_const(const Decl *d);
Local *local(const Walk *w, const char *name, int tag); // the innermost; 0: not of this function
int is_type(const Walk *w, int i);                      // does a type begin at token i?
int follows_tag(const Unit *u, int i);                  // struct, union or enum before it
int is_change(const Token *t);                          // = += ++ and so on
int is_whole(const char *number);                       // written without a point or an exponent
int is_value(const Unit *u, int i); // does a value end here? else a - behind it is a sign
int unary_end(const Walk *w, int i);                    // of `-x.y[i]`, `(int)f(x)`

// ---- whole.c: refuses what the chip would work out or read wrongly
void check_first_value(Walk *w, int from, int spec, int at, int end); // also of a table
void check_cast(Walk *w);   // these: of what begins at w->i
void check_call(Walk *w);
void check_change(Walk *w, int end); // end: of the right side
void check_comparison(Walk *w);      // if there is one at w->i; also of && || ! ?
void check_truth(Walk *w, int end);  // of what stands in if (...)
void check_return(Walk *w, int end);
int is_misread(const Decl *d);          // a table that the chip has to get as a variable
int names_pointer(Unit *u, int from, int spec); // is the type between them a typedef of a pointer?
int counts_with_pointer(const Walk *w); // `x.p + 1` with the field p at w->i
int leads_away(const Walk *w, int end);
int is_bit_field(const Walk *w, int end); // the `a.b` that ends there; -1: not known
void check_field_pointer(Walk *w);      // the field at w->i, if it leads into the Mac's memory

// ---- bridge.c: takes functions out of film and engine and makes one Metal text of them
typedef struct {
  char *metal;  // the whole text for the graphics chip
  char *glue;   // a C file: that text, and what fills the state
  char **film;  // for each .c file of the film the text to compile in its place, or 0: only a file
                // itself can hand out its static variables. Needs -iquote with the film's folder
  char *reason; // why the chip cannot draw this film; then the others are 0
} Bridge;
// The film's .c files, and whether they are made from Onda; the folder of the engine; that of Onda's
// headers; that of the C made of the engine's both/*.onda, or 0 if it has none.
Bridge bridge(Names film, int is_onda, const char *engine, const char *own, const char *made);
extern int bridge_calls; // for tests: every function of the film above so many words is a real call
// for metal.c
Named *find(Unit *u, const char *name, int tag); // what a name in this file means; 0: not in C
Named *named_in(Unit *u, const char *name, int tag, int shared);
void take(Walk *w, Decl *d); // with all it needs
void take_variable(Walk *w, Decl *d);
Decl *take_inside(Walk *w, int from, int spec, int at, int end); // a table in a function
int is_copied(const Decl *d); // a table that is a variable for the chip
int place_in_state(const Decl *d); // the number of a variable
const char *filled(const Decl *d); // the variable that says how many entries of this table count; or 0
int from_engine(const Decl *d);
int is_engines(const Unit *u, int i); // is that token in a file of the engine?
Decl *around(const Unit *u, int i);   // the declaration that token stands in
void mark_far(Unit *u, int i, int end); // the types there are what a table is made of
enum { FOLLOWED, A_NUMBER };
int engine_pointer(Unit *u, int i, const char **of); // the field of the engine's struct *of there
int chip_has(const char *name);  // chip.metal declares it
int is_far(const char *field);   // a pointer in the film's state
const char *name_of(const Decl *d);
char *as_cc_writes(const char *path); // in quotes
const char *fixed(const char *name); // of a field, a parameter or a local
const char *free_name(const char *name, int engines); // one that nothing else has
#define CALLED_LIKE_A_TYPE "calls something %s, which is a type as well: call it something else"
void check_names(Walk *w, int alone);
char *mine(const char *fmt, ...) PRINTF(1, 2); // each @ in fmt: how the bridge's own names begin
_Noreturn void refuse(Walk *w, const char *fmt, ...) PRINTF(2, 3); // bridge() gives the reason

// ---- pairs.c: a film program and the ffmpeg that it writes to
enum { SILENCE = 30 }; // seconds without a line before one says that work goes on
int start_two(char *const film[], char *const ffmpeg[], const char *log); // its number, from 0
int next_two(void);        // waits: the number of a pair that has ended; -1: the alarm, which is set again;
                           // -2: a second has gone by
long long memory_of_two(int i);
void end_two(int i);       // next_two() still tells of it
enum { PASSING = 75 };     // a film program's exit status: macOS stopped a drawing on the graphics chip
                           // for a reason outside the film (engine/internal.h)
int is_passing(int status); // a wait status
int two_may_again(int i);
char *how_two_ended(int i); // what went wrong, or 0

// ---- render.onda, by way of glue.c
typedef struct {
  Settings set;
  int pass, jobs; // jobs 0: work it out
  int from, to;   // shots, from 1; 0: all
  char *program;  // draw with this one; 0: build the film
  long long fit;  // the most bytes that a second file may have; 0: no second file...
  char *fit_name; // ...and how that stands in its name, "10MB"
  long long since, until; // a stretch by time, in microseconds; until 0: none
  int all_jumps;          // for sheet: not only the worst
  int every;              // for sheet and ask: every such picture; 0: some moments
  int crop[4];            // for sheet: x, y, width, height in the picture; width 0: all of it
} Request;
typedef struct { // the shots asked for
  int first, end; // film frames
  char *range;    // for a file's name: "-shot05", or "" for all
} Span;
int drawn(int n, int quality); // width or height in which a video of width or height n is drawn
void render(Request r);
void still(Request r, long long microseconds);
void why(Request r, const char *name, long long microseconds);
void what(Request r, long long microseconds, char *const *places, int n);
void layers(Request r, long long microseconds); // layers.onda
void show_shots(Request r);
Span open_span(Request *r);    // builds the film, sets r->program
void sheet(Request r, int sized, int count); // sized: --size was given; count: --count, or 0
void gif(Request r, int sized, int rated);   // whether --size and --fps were given
// with: another film's folder, or 0; is_moment: at that time, not a stretch; sized: as for sheet
void compare(Request r, const char *with, long long microseconds, int is_moment, int sized);
void mark_version(Request r); // this version is the one before from now on
long long parse_limit(const char *s, char **name); // bytes, or 0; name: as it stands in a file's
extern const char LIMIT_HELP[];

// ---- sound.c
char *film_sound(const char *program, const Settings *s); // the wav of the whole film; 0: silent
char *sound_cut(const Span *s, int fps); // the filter that cuts these shots out of it
void sound(Request r);

// ---- language.c
void check_film(Request r);
void explain(Names names); // a film in Onda: what does each of them lean on?
void tell_prints(void);    // check.onda: where the film prints

// ---- ask.c
// a film in Onda: what are these values at r.since, or from there until r.until?
void ask(Request r, const char *question);
void show_answers(Request r, const char *moments, const char *answers); // ask.onda, by glue.c

// ---- play.c
void play(Request r, long long microseconds);
void play_helper(const char *command, int n, char **v); // what the window asks this command for

// ---- live.onda
// word: "" (what is shown?), stop, "go on", picture, changes, or go: to that time
void live(const char *word, const char *name, long long microseconds);
