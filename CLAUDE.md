# Onda: notes for agents

Onda draws films completely by code: an engine, an `onda` command, and one workspace per film, in C or in
Onda, the language made for it, whose compiler is written in the language itself.
On a Mac the graphics chip (Metal) can draw in place of the C engine. "The C engine" is the name of the drawing
by the processor (`engine = c`): the engine is written in large part in Onda, the rest in C, and
the compiler makes C of the Onda files, hence the name.
What stays C in the engine stays so on purpose (ENGINE.md section 7). Of the command, too, a part is in Onda.

## Read first

- `docs/ENGINE.md`: how engine, film and command fit together. Section 5 ends with the traps.
  Section 9 is the graphics chip.
- `engine/onda.h`: everything a film may use.
- `docs/LANGUAGE.md`: the language Onda; `language/own/film.onda`: everything a film in Onda may use.
- `docs/COMPILER.md`: how the compiler of the language works, and what one breaks there without noticing.
- `docs/PLAN.md`: where Onda stands, what comes next, what is open.
- `CONTRIBUTING.md`: what is needed to build and test, and which tests for which change.

| Path | What |
| --- | --- |
| `install.sh` | gets what Onda needs, fetches or builds it, puts `onda` on the PATH: for cloud agents and by hand |
| `engine/` | the engine, holds `main()`; partly in Onda (`*.onda`; `outside.onda` and `glue.c` join them to the C); `chip.*` draw on the graphics chip, `gpu*` are Metal |
| `cli/`, `bin/onda` | the command; `make` builds it. `bridge.c`, `metal.c`, `ctext.c`, `whole.c`: C into Metal; `play.c`, `window.m`: `onda play`, and what `onda live` asks |
| `cli/*.onda`, `cli/glue.c` | workspace, render, stills, `--fit`, `gif`, `sheet`: the command's part in Onda, and its border to C (ENGINE.md section 7, "The command's files in Onda") |
| `cli/ask.c`, `cli/ask.onda` | `onda ask`: what a value of a film is at a moment (ENGINE.md section 7) |
| `cli/picture_in.onda`, `cli/outline.onda` | `onda add fox.png`: a picture becomes a library, after `templates/picture/` (ENGINE.md section 7, "Pictures") |
| `cli/share.onda`, `cli/sound.c` | `render --fit`, `gif`; the film's sound |
| `language/` | the language: `compiler/` (its compiler, in Onda), `own/` (what it knows of the engine), `seed/` (the compiler as C, made by itself) |
| `guide/` | one page for each question of whoever makes a film, working code first; `onda guide` prints them. `tests/language.sh manual` draws the code |
| `library/` | what `onda add NAME` copies into a film: things that others have drawn already |
| `templates/` | what `onda new workspace` copies: a one-shot film of a hut, `onda.conf`, notes; in Onda (as usual): `onda/` |
| `workspaces/sierra-night-train/` | the first film (25 shots, 1:59, silent) |
| `workspaces/sierra-night-train-onda/` | the same film in Onda; it draws the same bytes |
| `workspaces/one-tide/` | the first film made in Onda alone (one shot of 24 s that loops, silent) |
| `workspaces/the-turning-sky/` | a storm over a farm in Onda (one take of 1:58, silent): one wind, clouds, things that break |
| `workspaces/to-the-sea/` | a river from its spring to the sea in Onda (one take of 5:06, silent): a whole day of light, a storm that breaks things, all waters |
| `workspaces/the-hidden-valley/` | halls between waterfalls in Onda (one shot of 10 s, silent): the libraries `arboreal` and `markers`, a gust and its leaves |
| `workspaces/ten-thousand-winters/` | in C: a valley from ice to ice (one take of 2:12.5 that loops, silent) |
| `workspaces/the-long-way-out/` | in C: a space probe leaves the Earth (one take of 3:20, silent) |
| `workspaces/the-squirrel-and-his-wonderous-forest/` | in C: a story in 11 shots (1:18, silent) |
| `workspaces/front-page/` | the pictures of `README.md`; `./pictures.sh` there draws them again |
| `reference/sierra-night-train/` | the train film as one `film.c`; the oracle |
| `tests/` | `compare.sh` (frames), `engine.sh` (small films in `films/`), `bridge.sh`, `look.sh`, `cli.sh`, `build.sh` (what is built again), `video.sh`, `language.sh`, `picture.sh`, `what.sh`, `layers.sh`, `library.sh`, `play.sh`, `install.sh`; `speed.sh` measures two engines |

State: the engine draws the train film byte for byte like the reference (strict build).
The graphics chip draws all of it, looking the same, far quicker (`engine = metal`). On a
Mac it is what draws, also without a line in `onda.conf`; elsewhere it is `c`.
It builds and passes on Linux too, with gcc and clang; there is no chip there.
Never tried: a whole film at 1080p with the C engine, the chip on another Mac than the M2 Pro.

## Invariants

- `reference/` is never edited. `compare.sh` checks the checksum of its `film.c` and stops if it differs.
- The oracle is the raw frames of the strict build, never a posted or encoded video.
- The strict build uses exactly `tests/strict.flags`, without `-flto`: no `-ffast-math` and no fused
  multiply-add (`-ffp-contract=off`), so that moving code does not change rounding; `-fwrapv` because
  seeds overflow; `-fno-builtin-*` because from `-O2` clang merges `sinf(x)` and `cosf(x)` into
  `__sincosf_stret`, which rounds differently for some values, so moving a sine or cosine into
  another function would change pixels.
- The train film stays byte-identical, in C and in Onda, unless a change of its look is what is wanted.
- `Film.early = 1` keeps the first engine's rules and belongs to the train film (Sierra) only
  (ENGINE.md, "What `early` keeps"). A new film never sets it.
- `engine/` holds nothing of one film: no name, number, colour or place. Add a feature or a setting
  when a second film needs it, not before.
- A frame depends only on its shot and time, never on an earlier frame.
- Order is part of the picture: of two triangles at equal depth the first added wins; lines and
  powder are drawn in the order added. Material numbers and part ids are stroke seeds.
- The look is written once, part in Onda (`engine/both/`), part in C; the bridge carries both to the chip.
  `chip.metal` holds by hand only what touches memory another way, and a few twins; a twin there changes with its
  original (ENGINE.md section 9 lists them).
- `engine/gpu.h` is the only door to Metal: nothing else in `engine/` names it but `chip.metal` and
  `gpu_metal.m`. The engine must still build and run without Metal.
- The C engine is the reference. The chip's pictures need to look the same, not match to the byte.
- No stubs, TODOs or fake data. Never fake a passing or failing result.

## Working on the engine

    make                          # bin/onda
    make strict                   # build/strict/film, the train film with the strict flags
    make strict-onda              # build/strict/film-onda, the same from the film in Onda
    make test                     # make and make strict, then tests/all.sh: all of tests/ below, side by side
    tests/all.sh NAME...          # only these: compare engine engine-chip bridge look cli build video
                                  #   language library picture what layers install play
    tests/all.sh --real           # all of them and tests/cli.sh --real
    tests/compare.sh              # C against the reference: 158 frames of all shots and passes
    tests/compare.sh build/strict/film-onda    # the train film in Onda against the reference
    tests/compare.sh --full 14    # every frame of one shot, 1 to 25
    tests/engine.sh               # C: 420 checks on small films, and one for each film: does it link?
    tests/engine.sh --chip        # the same films drawn by the chip
    tests/wild.sh BASE [COUNT]    # films made up of numbers, against the engine of another Onda; not in make test
    tests/bridge.sh               # C and the chip asked the same: is the bridge right?
    tests/look.sh                 # the chip's pictures against C's: 420 pictures
    tests/look.sh --full 14       # every frame of one shot
    tests/look.sh --film DIR SHOT:SHARE...    # any film: numbers, and the worst places
                                  #   SHOT: its id in C, in a film in Onda the number of onda shots
    tests/cli.sh                  # the command, with a stand-in engine
    tests/build.sh                # what is built again after which change
    tests/video.sh                # --fit, gif, sound: measures the finished files
    tests/video.sh --base DIR     # also: silent films give the same bytes as the Onda in DIR
    tests/what.sh                 # onda what, from end to end: a film with a library, whose places are known
    tests/layers.sh               # onda layers, and what onda sheet says of veils: a film with two faults
    tests/play.sh                 # onda play, without a window
    tests/play.sh clock           # only this group of checks; without a name all of them
    tests/cli.sh --real           # the command with engine/ and templates/
    tests/language.sh             # the language: compiler, manual, films from end to end
    tests/language.sh --full      # the hut in Onda against the hut in C, all frames
    tests/random.sh [SEED [COUNT]]    # functions and loops made up by chance; not in make test
    tests/library.sh [NAME...]    # the libraries, or these: page, example, price, by night, on the chip
    tests/library.sh together     # all of them in one film
    tests/library.sh --in DIR     # those in another folder
    tests/picture.sh              # onda add PICTURE: from the file to the points of a still, C and chip
    tests/install.sh              # install.sh, with stand-ins for apt-get and the network
    make language                 # after a change in language/: a new seed, if it passes the tests

About, on a Mac with other work: `compare.sh` half a minute, `engine.sh` 31 s, `engine.sh --chip` 37 s,
`bridge.sh` about 160 s, `look.sh` 96 s, `cli.sh` about a minute, `build.sh` about a minute and a half,
`video.sh` about two minutes, `library.sh` about three for 13 libraries, `language.sh` a little less than two,
`play.sh` about a minute (65 s with a load of
6 to 10). `tests/all.sh` runs them side by side: all of `make test` in a few minutes (on the Linux machine 7
and a half minutes, the chip's parts skipped). `look.sh` also plants 6 faults in the chip's code and must see
each. On Linux `engine.sh --chip`, `bridge.sh`, `look.sh`, the chip tests of `cli.sh` and `language.sh` and
most of `play.sh` say that they skip.

`tests/all.sh` runs three at a time (`cli.sh`, `video.sh`, `language.sh` and `library.sh` count for two;
`build.sh` and `play.sh` run alone, at the end, as some of their checks allow only seconds). It prints one
line as each ends
and, for each that failed, its last 40 lines; all output is in `build/tests/NAME.log`. A failed suite does not
stop the rest. `ONDA_TEST_JOBS=1` runs one after another. Ctrl-C ends all that it started. It builds
nothing itself.

- Run `make test` before every commit. After a risky step (drawing order, state between pixels or
  frames, shared buffers) also run `--full` on the shots it touches. Run `--real` after changing
  `onda.h`, the engine's arguments or `templates/`.
- Run `tests/engine.sh` after any change in `engine/`. When a fault is found that `compare.sh` cannot
  see (a case the train film does not have), add a check there.
- `compare.sh` compares pass 1 at 1920x1080: below that the reference draws no lines there.
- A frame differs: compare pass 2 first; passes 3 and 4 can paint over a wrong pixel.
- `engine/` must stay free of the film. Only general comments may match:
  `grep -rniE 'train|track|snow|avalanche|slab|tunnel|gorge|viaduct|trestle|sierra' engine`
- After any change to `chip.metal`, `chip.c`, a twin's original, or a function that paints, run
  `tests/look.sh`; after a change in `cli/bridge.c`, `metal.c`, `ctext.c` or `whole.c`,
  `tests/bridge.sh` too. `look.sh` leaves `build/look/worst.png`: open it.
- `onda.h` changed: update `docs/ENGINE.md` (its copy of the header and the tables),
  `templates/film.c` and its copy in ENGINE.md section 2, `templates/CLAUDE.md`, the train film and
  `tests/films/`. For the chip: a new pointer in one of the engine's structs needs an entry in
  `engine_pointer()` (`cli/bridge.c`; else the bridge stops with `does not know whether the chip can
  follow the engine's X.y`) and, if the chip follows it, its address in `put_block` (`chip.c`), a
  new field of `film` that a painting function reads goes into `FilmFacts` (`chip.metal`), a new
  function that runs for every pixel needs the bridge (`write_film`); then `tests/bridge.sh` and
  `tests/engine.sh --chip`.
- `onda.h` changed: also `language/own/film.onda` (names, types, defaults) and what stands behind it in
  `language/own/*.h` and `language/compiler/write_*.onda`; then `tests/language.sh`. What is called otherwise
  there, or left out, stands with the reason in `tests/language/offered.txt`; without that the test fails.
- The engine's arguments or `engine/live.c` changed: update the stand-in in `tests/cli_engine/` too.

## Working on the engine's files in Onda

`engine/*.onda` are one program of system files (LANGUAGE.md section 11; ENGINE.md section 7, "The engine's
files in Onda"). `make strict` and `onda` translate them; a mistake is shown with file and line.

- What such a file needs of C: a line in `outside.onda`, the answer in `glue.c`. Hand values over. Never write
  a struct of `onda.h` or `internal.h` a second time as `struct`: `extern struct` names the fields that are used.
- What both engines use lies in `engine/both/`, with `both.c` in the place of `glue.c`: the bridge reads it, too. Such
  a file keeps nothing and makes no lists. What C calls of it stands in `internal.h`, with `OWN(name)`.
- What C calls of `engine/*.onda` stands in `glue.c`, by a name of `internal.h` or `onda.h`: an `export fn` there is
  not seen outside it.
- What the chip takes (`cli/bridge.c`) is C or lies in `engine/both/`, never in `engine/*.onda`. ENGINE.md section 7
  lists what is still C, and why.
- A file moves from C to Onda with the same bytes, or not at all: `tests/compare.sh` with `--full` for all shots,
  `tests/engine.sh`, on a Mac also `bridge.sh`, `look.sh` and `engine.sh --chip`; and at most 3% more cycles.
- Cycles see the processor only: the chip can take 20 to 36% longer for Onda that draws the same bytes in as
  many cycles. So the 3% holds for the chip's time too (`-times`, as below), also after a change in
  `language/own/onda-run.h`, `cli/bridge.c` or `cli/metal.c`.
- A C compiler that builds the engine by hand needs `-DONDA_ENGINE`, the folder of `engine-onda.c` and
  `language/own`: `engine_from_onda` in `tests/onda.sh` gives them.

## Working on the language

The compiler (`bin/onda-language`) turns the `.onda` files of a film into one `film.c`; `cli/build.c` starts
it (ENGINE.md section 7, "A film in Onda"). It is written in Onda itself, so `make` builds it from the C that
it made of itself: `language/seed/`.

1. Change `language/compiler/*.onda` (or `glue.c`, `language/own/`). A word of the language that the compiler
   itself shall use: teach it first, `make language`, then use it.
2. `make language`: the sources go through the compiler that is there, then through the result, until two in
   a row write the same bytes. If that compiler passes `tests/language.sh`, it becomes the seed.
3. Add a case: a film with a mistake to `tests/language/mistakes.txt`, a few lines and what is said of them to
   `tests/language/said/`, a program that runs to `tests/language/programs/`. An example in `docs/LANGUAGE.md`
   is one by itself.
4. A message with other words on purpose: `make language` stops at the tests and leaves the new compiler in
   `build/language/1`. `ONDA_COMPILER=build/language/1 tests/language.sh --words` writes the new words into
   `said/`; read the difference, change `mistakes.txt` by hand, then `make language` again.

- After a change to who only looks at a value and who gets a copy (`write_looks.onda`, `c_is_new` and its
  kin in `write_values.onda`, what a call changes in `write_effects.onda`) run `tests/random.sh`, too: a
  mistake there shows only in what nobody has written yet. A new word that keeps, changes or hands on a value
  belongs into the functions that it makes up (`tests/random_looks.py`). The same after a change to loops that
  C does several rounds of at once (`write_plain.onda`): `tests/random_loops.py` makes up loops.
- **Never edit `language/seed/` by hand.** `tests/language.sh seed` fails if it is not what the sources give.
  Commit it together with them. If two changes meet there, take either seed and run `make language`.
- The hut in Onda (`templates/onda/film.onda`) and in C (`templates/film.c`) are one film: change both. It
  stands in `docs/LANGUAGE.md`, too.
- Every message says what to write instead, in plain words. Compiler faults must not look like the film's.

## Working on the libraries

`library/NAME/` is what `onda add NAME` copies into a film. How one is written: LANGUAGE.md section 10 and
`guide/library.md`; `onda new library -n NAME` makes the frame. After every change `tests/library.sh NAME` and
`tests/library.sh together`. They ask:

- **The first piece of code in GUIDE.md is what `onda add` prints**, and an agent puts it at the end of
  `film.onda` as it stands. So it has to be right there: one `use` a line, the `let`s that it needs, then one
  shot of its own with its `camera` and `world`. The library is seen in the middle of that shot. Look at it:
  the test knows only that something is there, and that the camera is not inside a wall.
- Every other piece of Onda there is tried in the library's `example/`: what the piece declares takes the
  place of what has that name in the example. What it names without declaring it, the example has to have.
- All that is exported is named in GUIDE.md, with the values that it really has, and has a comment line
  above it in the library: that is what `onda explain NAME` shows.
- By night things get darker. Colours come from `look.sky` or `look.haze`; `look.sun` alone, or a fixed
  `rgb()`, is as light then as by day. What gives light says in GUIDE.md that it "shines by itself".
- Under "## What it costs" stands "The example: 31,000 triangles": what the library adds to the picture at
  second 1 of its example, give or take 10 %. The test says the number. Or a line begins "No triangles".

## Speed and memory errors

After changing an inner loop of the engine, measure cycles, not seconds, before and after:

    mkdir -p /tmp/onda-old && git archive HEAD engine | tar -x -C /tmp/onda-old
    tests/speed.sh /tmp/onda-old/engine engine               # old, new: the train film's four ranges
    tests/speed.sh -n 5 -f workspaces/ten-thousand-winters /tmp/onda-old/engine engine 480:484

It builds both engines as `onda` does and draws the same frames with them in turn, with the C engine. `-n` is the
number of runs, `-f` another film in C; the ranges are first and end frame. More than 3% extra cycles is not
acceptable; less is within the noise. It takes no film in Onda. For one, build with `engine = c` in
`onda.conf` and `onda shots`, then, in the film's folder (width, height, pass, first frame, end frame):

    /usr/bin/time -l .onda/build/c-*/film 1706 960 4 480 484 > /dev/null  # Mac: read "cycles elapsed"

With the chip (`metal-*`) the program is linked with `-flto=thin`, and its C drawing is slower.

Speed of the chip: `/usr/bin/time` counts the processor only. The program built for the chip times its
own passes (least of 7 runs, milliseconds, to standard error); have nothing else at work on the chip.
In the film's folder, build with `onda still 0 --engine metal`, then, with shot ids:

    .onda/build/metal-*/film -chip -times 5120 2880 4 -s 9:.5 19:.5 > /dev/null

After a change of a function that runs for every pixel, compare these times before and after in two films, one
of them a film that does not use what is new: code that never runs has cost the train film 28% of its surfaces'
time once.

For processor time and memory of a run: `/usr/bin/time -l .onda/build/metal-*/film -chip 1706 960 4 480 484`.

Memory errors and undefined behaviour (no script exists; build outside the repo):

    make strict                                        # makes the C of the engine's Onda files in build/strict/
    cc $(cat tests/strict.flags) -g -fsanitize=address,undefined,float-cast-overflow -I engine \
      -DONDA_ENGINE -isystem build/strict -isystem language/own \
      workspaces/sierra-night-train/*.c engine/*.c -o /tmp/onda-san -lm
    /tmp/onda-san 160 90 4 0 2864 > /dev/null          # all frames; a short range is quicker

## Starting a new film

1. `./install.sh` in the folder of Onda does all of this step. By hand: `make` there. Needs ffmpeg and a C compiler
   (Mac: Apple's command line tools; Linux: gcc or clang).
   To have `onda` on the PATH, link it from there into a folder that is on it, such as
   `ln -s "$PWD/bin/onda" /opt/homebrew/bin/onda`; else call `bin/onda` by its full path.
2. Go where the film shall be, then `onda new workspace -n "the squirrel and his wonderous forest"`, and `cd` into
   the folder that it names. It holds a small film in Onda; read its `CLAUDE.md` and `film.onda`, then `onda guide work`.
3. Write the shot list from the story before any code: for each shot a name, seconds, what
   happens, one camera move, the light, how much of the sky is covered. If the story
   leaves choices open, ask whoever the film is for.
4. `onda add` lists what is ready: clouds, rain and other things of nature. Look there before you build something.
5. Build it as `onda guide work` says, one shot at a time: colours and land first, then the subject, then what moves.
   `onda guide` lists the pages. Each begins with code that works:

   | For | Page |
   | --- | --- |
   | the world | `light` `night` `ground` `water` `depth` `small-world` |
   | the camera | `camera`, `one-take`, `loop` |
   | things and how they move | `shapes` `weight` `motion` |
   | what goes wrong or takes long | `instead` (before the first shot), `faults`, `layers`, `speed` |
   | what a second film needs, too | `library` |
   | several libraries in one shot | `together` |

6. Whoever the film is for can watch: `onda play 0:03` is a live window that goes on at every save (Mac).
7. The whole film: `onda render` (720p, `normal`), at the end `onda render --size 1080p --quality high`. Films stay
   silent unless whoever the film is for asks for sound, and only a film in C can have it.

A film in C: `onda new workspace --language c -n NAME`, then `templates/CLAUDE.md` and ENGINE.md sections 2 and 9.

What makes the pictures good, as the train film and the hut do it: one subject that reads as one shape (`onda guide
work`), haze for depth (`depth`), one camera idea per shot (`camera`), strokes of the right size on a long way
(`one-take`). And what no page says:

- **Three tones, coloured shadows.** Lit tones warm, shade towards blue or violet, never grey or
  black. `under`, the colour between strokes, is a strong contrasting one.
- Keep `shake`, `punch`, `flash`, `focus`, `velocity` (travel blur) for moments that need them; `hold = 2` draws
  an action shot 12 times a second.

Do not change the engine for one film. If it lacks something, say so.
