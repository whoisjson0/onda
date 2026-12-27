# How the compiler works

For whoever changes `language/compiler/`. What the language is stands in `docs/LANGUAGE.md`; section 11 there
is about system files, and the compiler is some of these. How to build, renew and test it: `CLAUDE.md`,
"Working on the language". How `onda` starts it: `docs/ENGINE.md`, section 7.

It is one program with two halves. The first reads the files and checks them, the second (`write_*.onda`)
writes C. Between them lie only the lists at the top of `tree.onda`, which says what each field means. A thing
is known by its place in its list, an `int`, and 0 is "none" in all of them.

## 1. The way of a small film

```
1  film "Posts" { }
2  ink grass
3  look day { grass .5 .7 .3 | .3 .5 .3 | .1 .2 .4; sun 1 1 .8; ... }
4  dial wind: float = 0
5  let far = 2 * t
6  let posts = [k * 4.0 for k in -5..=5]
7  fn up(x: float) -> float = x * wind
8  world { for x in posts { line((x + far, 0, 9), (x + far, up(x), 9), .1, grass.lit) } }
9  shot "One" 2s { camera = Camera(from: (0, 5, -9), to: (0, 0, 0)); wind = 0 -> 3 }
```

`main.onda` reads the files of Onda itself, `film.onda` and `shapes.onda` in `language/own/`, then those of
the film, then those of the libraries that it uses. A film that could not be read is not checked, and one that
is wrong is not written.

**Words.** `read_file` makes `tokens` of the text: of line 5 the names `let` and `far`, the sign `=`, the
number `2`, the sign `*`, the name `t` and a line end. Each has the number of its word in `words`. That list
begins with the table of `words.onda`, so `let` is always the number `int(Word.let_)`.

**Tree.** The tokens become `nodes`. A node has up to three parts, a, b and c, and any number of `kids`; in a
statement or declaration b is the value or the body. The nodes at the top of all files are in `tops`. Line 5:

```
.top_let  far
    b  .two  sign .times
           a  .number  2
           b  .name  t
```

**Meaning.** `check` fills the rest: `decls`, what the top of the files declares; `locals`, the names inside a
function, block or shot; `types`, where equal types have the same number. Each value gets two types: `type`,
what it is, and `wanted`, what its place asks for. They differ only where something has to be changed: the `2`
is an int and wanted as a float. A name gets `means` and `decl`: `t` is of the top, the dial t.

**Libraries.** Each file, and with it each declaration, has the number of its library, 0 for the film.
`names.onda` keeps for each of them what is seen from there: a name is looked for among those first, then
among Onda's own. `use reeds` puts what `reeds` exports into the list of the film. After all checks
`find_reached` goes from the film to what it needs of the libraries, and only that is worked out and written.
A library that lies there and that nobody uses is not read: its text is only looked through if a name is not
known, for the message (`exports` in `libraries.onda`).

**What leans on what.** A body or the value of a `let` is a *piece*, which lists the dials that it reads and
what it calls. From the pieces `lean.onda` finds what something needs through others: `far` leans on t, `up`
on wind, `world` on t, on the look, and through `up` on wind. So `posts` is worked out once and `far` for each
picture, as `onda explain far` says. For each shot `film.shots` gets what film, moods and shot have set, each
setting behind those that it needs.

**Values that are known.** `work_out_lets` works out what leans on nothing, with the digits that the film
would get. The eleven numbers of `posts` are now in `values`.

**C.** `write_film` writes a line of C for each statement, and `#line` before it, so that messages of the C
compiler name line 7 of `film.onda`:

```c
static const float posts_list_[] = {-20.f, -16.f, -12.f, -8.f, -4.f, 0.f, 4.f, 8.f, 12.f, 16.f, 20.f};
static float f_up(float x) {
  return x * film_.wind;
}
```

`film_` is this moment of the film: before each picture `scene_1_()` sets the wind of the first shot, and
`later_1_()` works out `far`. The C stands on `own/onda-run.h` (numbers, lists, texts, tables, passes) and
`own/onda-film.h` (what only films have). For system files `write_system` does the same, without shots.

## 2. The files

The head of each file says more.

| Reading | |
| --- | --- |
| `words.onda` | every word and sign of the language, in one table |
| `tree.onda` | the lists that all share |
| `tokens.onda` | text becomes tokens |
| `texts.onda` | what stands inside `"a {x:.2} b"` |
| `brackets.onda` | which bracket closes which, and what is meant where one is missing |
| `read.onda` | tokens become the tree: values, statements, types |
| `read_top.onda` | the same for what stands at the top of a file |
| `libraries.onda` | `use reeds`: its folder, what may stand in a library, what of it the film reaches |
| `meant.onda` | what somebody may have meant: names nearly the same, habits of other languages |
| `mistakes.onda` | what is wrong, and how it is shown |

| Checking | |
| --- | --- |
| `check.onda` | the order in which everything is checked |
| `names.onda` | what is declared, and what a name means at its place |
| `types.onda` | types and their numbers, what fits where |
| `values.onda`, `operators.onda`, `calls.onda` | the type of a value; of `a + b`; of a call |
| `statements.onda` | `let`, `if`, `for`, `return` ... |
| `places.onda` | what changes while something else looks at it |
| `passes.onda` | the same at the top of system files, and among the points of a pass |
| `handed.onda` | functions that are handed over |
| `known.onda` | numbers that are known beforehand: a count, a place, seconds |
| `count.onda`, `run.onda`, `work.onda` | operators; statements; whole `let`s, worked out beforehand |
| `check_film.onda` | what only films have: inks, looks, materials, ground, world ... |
| `settings.onda` | the blocks of film, mood and shot, and what holds in each shot |
| `moments.onda` | `x at time` |
| `lean.onda`, `rules.onda` | what leans on what; what may lean on what |
| `takes.onda` | shots with the same `take` |
| `spots.onda`, `chip.onda` | what a stroke knows; what it may do |
| `notes.onda` | what is right, but looks as if something else were meant |
| `report.onda` | what `onda check` and `onda explain` say |
| `ask.onda` | the question of `onda ask`: in which shots it stands, what it may ask |
| `card.onda` | what `onda explain` says of a whole library and of the engine: every head, with its comments |
| `outside.onda`, `glue.c` | what the compiler asks the system for |

| Writing | |
| --- | --- |
| `write_lines.onda` | the lines of C |
| `write_names.onda` | what names are called in C |
| `write_types.onda` | types, and how their values are copied and given back |
| `write_values.onda`, `write_operators.onda`, `write_calls.onda` | values |
| `write_places.onda` | fields, places in lists, tables |
| `write_statements.onda`, `write_functions.onda` | statements; functions and passes |
| `write_effects.onda` | what something reads, changes, prints: does the order show? |
| `write_looks.onda` | who only looks at a list, so that it is not copied |
| `write_known.onda` | which places are surely there |
| `numbers.onda` | `film --numbers` for `onda play`: numbers and colours in a table that can change while the film runs |
| `write_views.onda` | lists that keep their length in a loop |
| `write_plain.onda` | loops of nothing but arithmetic: several rounds at once |
| `write_extern.onda`, `write_in_use.onda` | what C has; lists that are in use while C runs |
| `write_film.onda` | what only films have, in values: dials, inks, looks, parts, glides |
| `write_shots.onda` | what holds in each shot |
| `write_strokes.onda` | materials and paints, for the chip, too |
| `write_answer.onda` | the question of `onda ask`: how a value of any type is said |
| `write_report.onda` | which thing is at work, and at which line: for `onda what`, `why` and `--without` |
| `write_system.onda`, `write_engine.onda` | the whole text of system files; of a film |
| `main.onda` | the command |

## 3. What one breaks without noticing

**Who owns a list.** A text, a list, a table or a struct that holds one has one owner: a variable, a field or
a place in a list. In C such a variable is an `OWN_(L_int)`, which gives its memory back at the end of its
block, however that is left. Whoever writes a value says what it is for:

- `c_seen(n)`, to look at. Something new, like a list that a call gives, waits in a variable that owns it.
- `c_kept(n)`, for a new owner. Something new goes on as it is, the last look at a local hands its memory on
  (`moved_`), all else is copied (`copy_`).
- `c_place(n)`, to change it where it lies.

A function borrows what it is handed and gives back something new. Which look is the last says the first half,
`locals[l].last`: whoever adds a look behind it finds an empty list. Where what a value shows changes while it
is still looked at, its node has `copy`.

Who only looks gets no copy (`write_looks.onda`): an argument, what `==` compares, a hole in a text, and a
`let` for as long as nothing changes what it shows while somebody still needs it (`c_can_look`). One statement
may change the place although it needs the `let`: `rows[i] = merged(row)`, as the new value is ready before
the old one goes, unless an index on the left or the value itself changes the place on the way (`c_sets_new`).
Of a choice between something new and something that stays, the new side waits in a variable of its own,
`made_1_`, and the other one is only looked at. So `c_is_new` does not mean there that nobody else has it: a
loop that changes what it goes over asks `c_is_nobodys`. Whatever the language learns that keeps a value, as
`none(why)` does, has to be left out in `c_is_looked_at`, or two owners give the same memory back. Of the
tests `programs/looks.onda` holds what may look, and `programs/copied.onda` what has to be copied.

What a value shows also has to be there as long as somebody looks at it. A part of something new, `f(x).name`,
is gone at the end of the block of C in which `f(x)` was asked for. And a fixed list, `[int; 3]`, is copied
like a number, but where a list is wanted C gets a view of it, so it has to lie in a variable. `c_shows_new`
knows both: ask it before a value leaves a block. A mistake in all this shows only as memory that is read when
it is gone, given back twice, or never. `tests/language.sh programs` looks for all three, for the last only on
Linux, and `tests/random.sh` in what nobody has written yet (section 5).

**The order.** Onda works everything out from left to right, C as it likes, and gcc often from the end. So
values that stand in one line of C are asked for together, with `c_row` or `c_seen_row`. Where a later one
changes what an earlier one reads, or one prints and the other prints or may stop, the earlier one is saved in
a variable first. `write_effects.onda` says what each node changes, and whether it may stop. **What may stop
has to be known in `c_may_stop`, and what changes something wherever `.set` and `.lend` are asked for.** If it
is not, the order is wrong or a check that was needed is left out, and nobody says so.

A value may need lines of its own before the line in which it stands. So first ask for the value, then write
the line. What is worked out only on a condition has to put such lines under it, as `c_choice` does. A side of
a choice that never comes back, `ok ? x : fail("no")`, has the type `never_type` and no value: `c_ending`
writes its call.

**Checks that are left out.** `xs[i]` looks whether there is such a place. It does not where `c_is_place_in`
is sure of it, from the limits of whole numbers (`c_bounds`) and from how far one stays below the count of a
list (`c_under`). That holds only as long as nothing may change the count (`c_may_resize`). With `--sure` the
C holds each of these claims against what is, and `tests/language.sh programs` runs everything that way, too.

**Loops of nothing but arithmetic** (`write_plain.onda`) are written otherwise than they stand there, and
nothing that shows comes from it. C does several rounds of a loop at once if all go the same way and none can
stop. So `if c { x = max(x, e) }` becomes `x = max(x, c ? e : what x was before the loop)`. Whether all places
are there is asked once, before the loop, also for those behind a condition; if one is not, the loop runs as
it stands there, with a check at each place. And of `c ? h[i] : h[i + 1]` both are read, for C does not know
that both are there. It looks like something to simplify, but a flood written the way one writes it at first
takes four times as long without it, with rows in a list (`h[y][x]`) six times, and the clouds of one film
took a third longer. A sum may differ in its last digit from that of the loop with checks, for C adds in
another order; in the strict build it does not. Which loop runs hangs only on the bounds and the lists, so a
program draws the same picture in every piece of a render. Two things are easily missed here: `v += w` also
changes `v.x`, and a function that is called may change what everybody sees. `tests/random.sh` finds both.

**Two libraries have the same name in them**, and the film a third. So in C a thing of a library is called
after both, `reeds_given_way`: `c_top(d)` says how, and `words[decls[d].word]` is only for messages. Whoever
goes over all `decls`, or over `film.materials` before `find_reached`, also meets what nobody uses:
`is_in_film` says which count. An ink that is a formula has its colours worked out for each look by
`work_out_inks`; only with `--numbers`, where they may lean on a number that is turned, C does it, in
`make_inks_()`. A `let` that leans on `look` is another one in each: `let_value` keeps what it is only for the
look in work, never as the value of the `let`, and `make_inks_()` sets its variable for each look and then
gives it back what the shot has there. And the seed of a material without a number is made of its name and that of its library
(`seed_of`): another formula there, and every film that has such a material gets other strokes.

**Twice the same answer.** What leans on nothing the compiler works out (`count.onda`, `run.onda`), all else
the C (`onda-run.h`). Both have to give the same bits, or a film changes when somebody adds a dial. So each
operator and function stands in both, and a change belongs into both.

**Two that share only the lets.** If a `let` at the top has to be worked out by the film, for itself or for a
shot, `film.c` is compiled twice (`onda-film.h`, "worked out only once"): fast for the pictures, and exactly for
these lets. Each of the two has all functions and everything `static` for itself: the moment, the dials, `film_`.
Only what is written with `ONCE_` is there once, and only the exact one gives it a value. (`make_inks_()`, in
both, sets one that leans on `look` for each look and then gives back what it had.) So whatever a `let` needs
has to be set in both, as `take_colours_()` does with the colours, and a word that asks the engine gets fast
arithmetic back, unless `onda-run.h` or `onda-film.h` have a twin for the exact one. Forget it, and a fall of a
thousand steps is another one after every change of the film. `tests/language.sh once` has a chain for each such
word: a new one belongs there.

**Known late.** A `let` at the top that the compiler cannot work out, as with `placed(...)` in it, gets its
value from `prepare_()`, a function of C that runs before `main`: first these lets, each behind those that it
reads, then the settings of materials that lean on them. What stands in a table of C, as `haze_range`, cannot
wait for it and has to be known beforehand: `settle_for_film` (`work.onda`) says so. A new setting has to go
one of the two ways, or it is 0 in the film and nobody says why.

**Values that parts bring along** lie in a table for each material, in pages of 64 ids (`BY_ID_TABLE_` in
`own/onda-film.h`). A page is given out when a part first needs it. One that only `world` needed is given back
with the next picture, one of the scenery's when another scenery is built.

**Strokes run on the chip, too.** What they call is written while `c_on_chip` is set, in C that the bridge
can read (`docs/ENGINE.md`, section 9): no `double`, no `goto`, no pointer to a function, no memory of its
own. Nothing can stop there: the nearest place is taken, and where C draws it is told after the picture.

**A mistake is told once.** `wrong_type`, which is 0, means "told already" and fits everywhere. A new check
asks for it first and then says nothing. While reading, `lost` does the same until the statement is over.

**The same files give the same bytes**, on every machine. `make language` relies on it.

## 4. A new word, from the first file to the last test

As `pick(share, list)`, a function that is always there:

1. `words.onda`: its name in `enum Word`, among those of its kind, and its line in the table at the same
   place, or the compiler does not start. With the sort `.word` a film may still use the name for its own,
   with `.reserved` not.
2. Reading. A call is read already. New syntax gets a `Kind` in `tree.onda`, which says what its a, b and c
   are, and is read in `read.onda` or `read_top.onda`. Then take the kind that is most like it and look for it
   in all files, for example `grep -n '\.each' language/compiler/*.onda`: nearly everywhere the new one
   belongs beside it.
3. Checking: its type in `always_call` (`calls.onda`); of a new `Kind` in `value_type` (`values.onda`) or in
   `statements.onda`. Say there for each wrong use what to write instead, and `no_chip` if a stroke cannot.
4. Worked out beforehand: `value_of_always` (`count.onda`).
5. Writing: `c_always` (`write_calls.onda`), and a function in `onda-run.h`. If 4 or 5 is missing, the
   compiler stops and says so. Nobody says that it may stop at an empty list: that belongs into `c_may_stop`.
6. `docs/LANGUAGE.md`: what it does, an example, the grammar if that is new. If films use it, a line in
   `templates/onda/CLAUDE.md`.
7. `tests/language/`: what it gives and where it stops in `programs/`; a call in each of its places in
   `programs/once.txt`; what is said in `said/`, the likely mistakes in `mistakes.txt`; a use in
   `films/words.onda`.
8. `make language`. From then on the compiler may use it itself.

What the engine has needs no new word: names, types and defaults go into `own/film.onda`, what stands behind
them into `own/onda-film.h`. Two kinds do need one. A function that asks the ground of the film, as `path_at`,
has to stand in `c_ask_ground` (`write_effects.onda`), or a `let` of the top that asks it gets its value too
early. And what a material works out for each stroke, as `fade`, is a word:
`grep -n '\.fade' language/compiler/*.onda` finds its places.

## 5. Looking for a fault

- **Read the C.** That of a film lies beside its program, `.onda/build/c-*/film.c` or `metal-*/film.c`. Or
  `bin/onda-language film --rate 24 language/own FOLDER film.onda` writes it, for system files
  `bin/onda-language system language/own OUT.c x.onda`.
- **Cut the film down.** Most faults are still there in ten lines, and these become the test.
- **`--sure`** after `film` or `system`: where the compiler took something for granted that is not so, the
  program stops with "a fault of the compiler" and the line.
- **The checkers**: `-fsanitize=address,undefined`, with clang and with gcc. If something comes out right with
  only one of the two, it is usually the order.
- **`tests/random.sh`** makes up functions in which somebody looks at a thing, somebody changes it and the
  look is still needed, and asks several compilers: this one with clang and with gcc, one of the same sources
  that copies wherever a look would do, and that of the branch `main`, or of `ONDA_OLD=FOLDER`. It is for
  after a change to who looks at what while it changes, and not part of `make test`. Its 24 seeds, about 2,300
  functions, take six minutes of processor time on an i7-4790, so a minute and a half with four cores. After a
  larger change let it run over some hundred: `tests/random.sh 1000 300`. What fails is cut down to the few
  statements that the fault needs. They become a case in `programs/copied.onda`.
  Then it makes up loops of nothing but arithmetic, each as a `for` and once more as a `while`, which is
  never written otherwise in C. Both have to print the same and stop at the same place, with `--sure` and
  with `-O3`.
  Its 24 seeds, about 280 loops, take as long again. What fails there becomes a case in
  `programs/plain.onda`.
- **Before and after.** `make language` leaves the new compilers in `build/language/`. Let both write the same
  film and compare the two `film.c`: most changes should change nothing there.
- **The compiler itself stops** with a place like `values.onda:512`: that is a line of its own. It is an Onda
  program like any other, so all of this works on it, too.
- **Only the chip draws it wrong**: `tests/bridge.sh` asks C and the chip the same questions.
