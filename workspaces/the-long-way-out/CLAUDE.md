# the long way out

A film drawn completely by code, in C, with the Onda engine. This folder is its workspace.

One space probe, from its launch at sunrise to the dark between the stars: one take of 200 s, silent.
What is real in it: the probe is drawn after Voyager, the rocket after a Titan IIIE with a Centaur, the clouds near
the end after the Pillars of Creation. All of it is drawn by hand in code; there is no photo, model or picture file.

The story and the beat grid are in `SHOTS.md`; keep it in step with `flight.h`, `keys.h`, `shots.c`
and the parts.

`shots.c` cuts the take into 22 chapters, only for the way the engine stores a film. They join without
a trace, and every chapter has the same scene function, `the_flight()`.

## The files

| file | holds |
|---|---|
| `story.h` | shared: beat and bar, stroke and ball types, `Now now`, the parts of the flight |
| `film.c` | `Film film`, `begin`, `the_flight()`: the order of the parts in `world` and `over` |
| `shots.c` | the 22 chapters: length in bars, name |
| `looks.c` | the one `Look` and the table of materials |
| `flight.h`, `flight.c` | the times of the story; where everything is at each moment; camera, unrest |
| `keys.h` | the camera's two ways and the unrest of the craft, to be edited by hand |
| `space.c` | our own strokes, the dark, the river of stars, what rushes past, stars, dust, `ball()` |
| `probe.h`, `probe.c` | the probe in true metres: shapes, thin members, paint, the name on the record |
| `craft.h`, `craft.c` | the probe up to T 62.5, with the Centaur and the motor that carry it |
| `machine.c` | the probe from T 62.5: its light, the record's flashes, thrusters |
| `rocket.h`, `stages.h`, `rocket.c` | the rocket and everything that lets go of it |
| `fire.h`, `fire.c` | flames, sparks, small bits |
| `gas.h`, `gas.c` | the smoke as a fluid, and the stock of puffs |
| `smoke.h`, `smoke.c` | how smoke is painted; the two sheets of the launch |
| `trail.c` | smoke left in the air, the clouds on the way, torn streaks along the flames |
| `morning.h`, `morning.c` | sunrise: sky, water and land round the pad, painted by ray |
| `map.h`, `map.c` | the land round the pad |
| `marsh.h`, `marsh.c` | reeds, bushes, palms, the pad and its tower, birds |
| `home.h`, `home.c` | the Earth from above, up to the last crescent |
| `earth_map.h`, `earth_map.c` | coasts, lakes and banks of the Earth, as tables of distances |
| `jupiter.h`, `jupiter.c` | Jupiter, the Red Spot, three small moons |
| `io.c` | Io and its volcano |
| `saturn.h`, `saturn.c` | Saturn's globe and the shadow of the rings on it |
| `rings.c` | the rings, seen from both faces |
| `moons.c` | Saturn's moons and the blocks of ice in its plane |
| `globe.h` | a world painted along the ray, for the next three |
| `blue.h`, `uranus.c` | Uranus and its rings |
| `triton.c` | the ice and the geysers |
| `neptune.c` | Neptune by day and by night, the ring of light |
| `dark.c` | the sun behind Neptune, the rays, the worlds and home seen from there |
| `pillars.h`, `pillars.c` | the Pillars of Creation, the stars in them, the last star and its wave |
| `word.h`, `word.c` | "powered by onda", written by that wave |
| `onda.conf` | title, size, frames a second, quality, `engine = metal` |

`onda render` makes the whole film, in `out/`: 720p, 24 pictures a second; on a Mac the graphics chip draws it, elsewhere
the C engine. The pictures of the two are not the same to the byte.

## How the pictures are made

- The engine sizes its strokes once for a chapter and turns them with their thing. That does not do
  here. So space, worlds, rings, smoke, rocket and ground draw their own strokes in their paint. Such
  materials carry `OWN_STROKES` (or a like set of flags) and every `local` corner is (0,0,0); the
  engine's stroke then shrinks to one even factor, and `even()` takes it out again. `stroke_of()`
  gives the stroke at a place: where it takes its colour, its brightness, its number.
- The sheet of the sky is one rectangle far behind everything (`backdrop()`, material `SPACE`). Its
  paint looks along the ray. Before `EARTH_GONE` (T 64) it asks `outside()` in `home.c`: the morning,
  the Earth from above, or the dark. After that it is `space_colour()`: the painted dark and river of
  stars, the strokes that rush past, after `T_LEAVING` the nebula, and the rays of the sun.
- Jupiter and Io are meshes made by `ball()`. A `Flow` says how strokes run at a place; finer strokes
  come one by one as we come closer (`is_drawn()`).
- Uranus, Triton and Neptune are `Globe`s: a smooth ball painted along the ray, in sets of strokes
  whose widths double from set to set. Ground that would slide too fast through the picture is drawn
  out into long strokes along the way of flight (`globe_rush()`).
- The rings have their own widths and lengths (`size_at()`, `step_at()` in `rings.c`), so that they
  follow the flat view.
- The land of Triton is not a mesh of heights: its colours, hollows and dust are worked out at each
  place of the ball by `paint_land()`.
- The smoke of the launch is a fluid in two upright sheets, one before the rocket and one behind,
  which turn with the camera. They are stepped from `T_FIRE` in pictures of 1/24 s, always from the
  same beginning, until `T_GAS_ENDS` (15.7). From then on the smoke is made of puffs that were swollen
  once and then stand still (`gas_stock()`); `trail.c` places them.
- The nebula has a place in three dimensions. Gas is heaped up once from puffs, its light is worked
  out beforehand, and for each pixel the ray is followed into it (`pillars_colour()`).
- The last star's wave writes the word in a plane that stands at the star and faces the lens
  (`in_word()` in `pillars.c`; `word_colour()` in `word.c`).
- Worked out once in each process and only read after that: the tables of the flight and the camera
  (steps of 1/96 s, `flight.c`), the Earth's coasts (`draw_map()`), the gas of the pillars, the stock
  of puffs, a table of chance in `gas.c`. All of them come from constants alone, and the fluid is
  stepped the same way whichever picture is asked for. So a picture still depends only on its time;
  the first one asked for takes the longest.
- `film_time()` in `flight.c` takes the time from the number of the picture, so that it is the same to
  the last bit however the film is cut into chapters.

## Numbers that are seeds

Material numbers, `Part.id`, the seeds given to `stroke_of()`, `rnd()` and `noise()`, and the order in
which things are added. A new number is a new picture.

| materials | for |
|---|---|
| 2, 4 | the sheet of the sky, the rings |
| 10 to 18 | the probe |
| 30, 31 | the rocket, its flames |
| 34 to 37, 43 | marsh, reeds, birds, pad, palms |
| 38, 39, 42 | smoke, torn smoke, strokes of smoke |
| 50 to 52 | gases and small moons, Jupiter, Io |
| 56 to 58 | small moons of Saturn, its globe, ice blocks |
| 60 to 63 | plumes, Triton's ice, Uranus, Neptune |

`N_MATERIALS` is 64. Free: 3, 5 to 9, 19 to 29, 32, 33, 40, 41, 44 to 49, 53 to 55, 59.

| ink rows | for |
|---|---|
| 0 | smoke |
| 4 | the ice blocks |
| 10 to 16 | the probe |
| 21, 23 | the rocket's pale and flame |
| 24 to 30 | marsh, reeds, birds, tower, water |

| part ids | how they are read |
|---|---|
| probe | written out in `probe.c`; 64 to 95 are the dish, 99 its edge, 62 and 63 the record |
| rocket | body << 12, piece << 4; flames: kind << 13 and the flame's own number |
| Jupiter, Io | ball number * 16; `FLAT` parts: colour << 4 |
| marsh, Saturn | the tone or the moon * 16; an ice block its own number |
| plumes | 1024 + 16 * geyser; their stroke seeds are 670 + 11 * geyser |

## Traps

1. Use `fly.T`, never `f->t`, `f->u`, `f->e`, `f->seconds`, `f->shot` or `f->plan`: they belong to a
   chapter, and the chapters would show. Only `film.c` and `flight.c` read them. The general rules say `f->t`;
   here that would start anew in every chapter, so `fly.T` takes its place.
2. `fly.X`, `Y`, `Z`, `up`, `south` and `back` sway and rattle with the craft. Nothing far away may
   hang on them; use `steady_up`, `steady_south`, `steady_back`, as `home.c` does.
3. The craft is always at the origin. The world moves past it, and every distance round it is in true
   metres; far worlds are shrunk towards the camera (`world_place()`, `before_sky()`).
4. Strokes come in widths of 1.41 times the powers of two (`widths_for()`); near a step two sizes are
   mixed. A seed of `stroke_of()` must not depend on which of the two it is.
5. A flow that moves whole rows finds its row with `row_middle()`, not `floori(t / width)`: rounding
   at the edge of a row gives single wrong pixels.
6. A paint on a surface with every `local` at 0 ends with `even()`. It copies the engine's stroke
   formula and the default nib of 15: a change there, in the engine or a material, breaks it.
7. A line shows through a face that is nearer by no more than three of its widths. `hidden()` in
   `probe.c` ends the probe's thin lines where dish, ring or body hides them, however close behind.
8. A solid thick line gets a shaded side; a `Pen.fade` of about .02 turns that off.
9. Triangles that share an edge (the same two corners) leave no crack. `ball()`, `globe_mesh()` and the
   record in `probe.c` still have a second surface just behind; look at pictures before taking one out.
10. `begin` switches shadows off. Only the probe switches them on, with a small shadow map round itself
    (`take_shadows()`). The shadows of the record and the louvre boxes on its blankets are worked out
    in `in_their_shadow()`.
11. Keep what one file uses `static`, and give the rest names of the film. onda links with
    `-fno-common`, so a public name that the engine has too (`canvas` is one) stops the build.
12. `paint` functions and all they call also run on the graphics chip: `float` only, no `static` that is
    written, no change of the film's variables, no recursion, no function pointers. What changes with
    the moment is worked out in the scene function. `film -chip -check` says what the chip cannot draw.
13. The word and the last star are sized for where they are seen: the star's place and size
    (`young[LAST]`, `DISC`, `WORD`, `STAR_R`) and the end of the camera's way (`keys.h`, from T 193 on)
    belong together. `p.star` in `machine.c` points to the same star.
14. `T_MOONS_GONE` in `jupiter.c`: Jupiter's small moons are drawn until then, while Saturn and its
    rings hide them. After a change of flight or rings, look at T 90 to 95.
15. Jumps are looked for in a calm film: `UNREST` 0 in `keys.h`. With the unrest on, the sway hides
    them.

## Changing the timing

`BEAT` (.625 s), `BAR` (2.5 s) and `FPS` are in `story.h`; keep `FPS` equal to `fps` in `onda.conf`.
The chapters in `shots.c` must add up to `T_END`. A change of one chapter's length moves nothing in the
picture: all times are seconds of the film.

The times hang together like this:

| where | what |
|---|---|
| `flight.h` | the named moments, `T_...`; most parts count from these |
| `flight.c` | the knots of climb, lean and sun; `space_speed`; `flying_to()`; the planet and moon tables; the nebula's way; the stretches of `world_place()` |
| `keys.h` | camera rows of both ways, their join (55.5 to 57.5), `unrest`, `push`, `blow` |
| parts with seconds of their own | `gas.c`, `gas.h`, `trail.c`, `home.c`, `morning.c`, `stages.h`, `space.c`, `jupiter.c`, `machine.c`, `pillars.c` |

When you move an event, search for its `T_` name and for its second written as a number. The camera
rows do not follow `flight.h`: move them by hand.

The end of the film:

| where | hangs on |
|---|---|
| the light round the record, `machine.c` | `T_NAME` to `T_NAME_LIT`; the name stays until a little before `T_BACK` + 2.8 s |
| the name's place on the rim, `probe.c` | `NAME_AT` is chosen for the camera's pass at T 187.5 |
| camera, `keys.h` | at the record 186 to 189.3, round to the star from 189.9, nearly still from 195 |
| the wave and the word, `pillars.c`, `word.c` | `T_BLAST`; the heads start .6 s after it (`T_WAVE`) |
| the wave through the letters, `word.c` | `T_SWELL` |
| coming to rest, `word.c`, `pillars.c` | `T_END` - 1.7 s (`T_REST`), `T_SWELL_OVER` |

## After a change

From this folder. Programs go outside the repository.

- Warnings; it prints nothing:

      cc -std=gnu11 -O2 -Wall -Wextra -Wno-missing-field-initializers -fsyntax-only -I ../../engine *.c

- Memory, undefined behaviour and names used twice:

      make -C ../.. strict        # makes the C of the engine's files in Onda, in build/strict/
      E=(-I ../../engine -DONDA_ENGINE -isystem ../../build/strict -isystem ../../language/own)
      cc $(cat ../../tests/strict.flags) -fno-common -g -fsanitize=address,undefined,float-cast-overflow \
        "${E[@]}" *.c ../../engine/*.c -o /tmp/long-way-san -lm
      for p in $(seq 0 200 4600) 4799; do /tmp/long-way-san 320 180 4 $p $((p+1)) > /dev/null; done

  Add pictures of the stretch you changed (the picture is the second times 24).

- One picture alone equals the run. After `onda shots`, with the newest build:

      B=$(ls -dt .onda/build/*/film | head -1)
      $B 640 360 4 1296 1304 > /tmp/run.raw
      $B 640 360 4 1301 1302 > /tmp/one.raw
      tail -c +3456001 /tmp/run.raw | head -c 691200 | cmp - /tmp/one.raw

  No output means equal (691200 bytes a picture; 1301 is the sixth of the run). Choose pictures in the
  stretch you changed. On a Mac, with `-chip` before the width, both times, it checks the chip the same way.

- The chapters equal one take. Build a copy with one chapter and compare pictures at joins (`E` is the list above):

      d=$(mktemp -d); cp *.c *.h $d/
      sed -e '/^const Shot shots/,/^};/c\
      const Shot shots[N_SHOTS] = {{.seconds = 80 * BAR, .scene = the_flight, .name = "One"}};' shots.c > $d/shots.c
      sed 's/enum { N_SHOTS = 22 };/enum { N_SHOTS = 1 };/' story.h > $d/story.h
      cc $(cat ../../tests/strict.flags) "${E[@]}" $d/*.c ../../engine/*.c -o $d/one -lm
      cc $(cat ../../tests/strict.flags) "${E[@]}" *.c ../../engine/*.c -o $d/many -lm
      for p in 119 120 1199 1200 3599 3600 4319 4320; do
        cmp <($d/one 640 360 4 $p $((p+1))) <($d/many 640 360 4 $p $((p+1))) && echo "$p equal"
      done

The commands, the rules and how a film in C is built up: `../../templates/CLAUDE.md`. All that it may use:
`../../engine/onda.h`, explained in `../../docs/ENGINE.md`.
