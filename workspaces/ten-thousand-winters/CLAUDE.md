# ten thousand winters

A film drawn completely by code, in C, with the Onda engine. This folder is its workspace.

One valley through one day of light, from the ice to the ice. One take of 132.5 s (3180 pictures, 24 a second),
a loop, silent. The story is 120 s long; near the end it all but stops while the names are read.
The story, bar by bar, is in `SHOTS.md`; keep it in step.

## Time

- `BEAT` .625 s, `BAR` 2.5 s, 53 bars of film (15 pictures to a beat). `at(bar, beat)` gives a second; bars and beats count from 1.
- `FILM_SECONDS` (120) is the length of the story, `SHOWN_SECONDS` (132.5) that of the film.
- `begin` sets `now` from the film's clock (`set_clock()` in `film.c`): `T`, `run`, where the ice ends, snow, wet, night, lamps, moss, wind.
- `rise(born, takes)` draws a thing in, a little too far on the way; `life()` also takes it away; `ease()` is soft (`valley.c`).
- What must change unseen changes at `DARKEST` (`valley.h`, T 103.3), when the land is black.

## Two clocks

`now.T` is the story's second. It is the film's clock up to `BRAKES` (116.1), brakes, creeps, gathers way, and from `GOES` (130) on is 12.5 s
behind (`story()` in `film.c`). `now.run` is the film's clock counted from the loop point: 0 to 66 after it, -66 to 0 before the end.

| film | 116.1 | 117.1 | 129 | 130 | 132.5 |
|---|---|---|---|---|---|
| `now.T` | 116.1 | 116.62 | 116.98 | 117.5 | 120 |

| clock | who asks | for what |
|---|---|---|
| `now.T` | nearly every file | all that belongs to an age: what is built and falls, the ice, the frost, the light |
| `now.run` | `heaven.c`, `sky.c` | the words of light, their light on the land, how the mist moves |
| `now.run` | `snow.c`, `weather.c`, `cloud.c` | flakes and the bank of snow, which go on moving while `T` lingers |
| `now.run` | `marks.c` | the glint on the plate |
| `now.run` | `ice.c` | the ice running out before the plate |
| `now.run` | `flight.c` | the camera's place in `keys.h`, and the sway |
| the film's clock | `film.c` | `story()`, `run`, `wind` |

`ice.c` asks both: at the end it has a clock of its own (`ice_time()`). From the brakes it runs out softly until 117.93 of the film, stands
until 129.3 and goes on with `T`. From `T` 116 the thin clouds hold their strokes where they are (`SKY_HOLDS`, `sky.h`), until 130.

`T` stands nearly still from 117 to 129 of the film, so nothing may begin, end or cross a threshold in `now.T` between 116.1 and 117.5: one
would see it crawl or flicker for twelve seconds. What shall go on living there uses `now.run` or the film's clock.

`now_crossed()` (`sky.h`) is for what goes round and round: it runs on by `T`, then by `run`, and meets the loop.

## Chapters

`film.c` cuts the take into 14 chapters only so that several processes can draw it, a stopped render can go on, and one can be rendered
alone. All have the same scene function and `.take = 1`, so the engine plans and builds them as one and no join shows.

| no. | chapter | bars | seconds | no. | chapter | bars | seconds |
|---|---|---|---|---|---|---|---|
| 1 | Ice | 1 to 5 | 0 to 12.5 | 8 | Steam | 28 to 30 | 67.5 to 75 |
| 2 | Wood | 6 to 9 | 12.5 to 22.5 | 9 | Train | 31 to 33 | 75 to 82.5 |
| 3 | Fire | 10 to 13 | 22.5 to 32.5 | 10 | Light | 34 to 37 | 82.5 to 92.5 |
| 4 | Fields | 14 to 18 | 32.5 to 45 | 11 | Canyon | 38 to 41 | 92.5 to 102.5 |
| 5 | Castle | 19 to 21 | 45 to 52.5 | 12 | Dark | 42 to 45 | 102.5 to 112.5 |
| 6 | Cathedral | 22 to 24 | 52.5 to 60 | 13 | Ice again | 46 to 48 | 112.5 to 120 |
| 7 | Sails | 25 to 27 | 60 to 67.5 | 14 | The names | 49 to 53 | 120 to 132.5 |

## The camera

The table `KEYS` in `keys.h`. A row is T, x, y, z, heading, pitch, angle of view from top to bottom; metres and degrees.
x is east, y up, z north; heading 0 is north, 90 east. Change the table by hand.

- A row's first number is the second of the film, not of the story. Rows go by rising time, from 0 to 132.5. The last row is the first one a whole turn on (heading 360, the rest the same).
  The heading runs on: 364 and 373 are right, a jump back to 4 would spin the camera.
- Near the ground y counts from the foot of the stone: `eye_at()` adds 3 m below y 6, less above, nothing from y 34.
- `flight.c` runs a smooth curve through the rows, then takes the mean of seven moments within .54 s of each side, so no row is felt as a
  corner and a value in a row is not met exactly. It adds a slight sway, the tremble of blows (`tremble()`), a bank into turns (up to 6 degrees),
  and keeps the eye 1 m over the ground.

Things that hang on the camera; look at them after a change:

| second | what |
|---|---|
| 0 to 2.5 | the stone hides the herd; only a breath and a tusk show beside it (`herd.c`) |
| 22.3 to 32 | the cranes' way is measured from the camera (`weather.c`) |
| 56.6 | the water meadow comes while nobody looks there (`MERE_COMES`) |
| 57.5 | the spire meets the sun: the rows near 57.5 and `AZIMUTH`, `HEIGHT` in `sky.c` |
| 76.25 | the engine is placed before the sun from where the eye is at 31.3 (`before_the_sun()`, `train.c`); no chimney stands there |
| 81.25 | we pass through the arch at x = 0 |
| 95 to 97 | the stone in the avenue, the sign |
| 117.1 to 120.7 | at rest before the plate |
| 121 to 130 | up to the words and back: they stand where the camera looks (`WORD_AT`, `heaven.c`) |

`nearest()` tells each part how near the camera ever comes to a place, and detail is chosen by it: a new way changes how far things are built.

## The files

Times are about when the file's things are seen, in seconds of the story (`T`).

| file | holds | from to |
|---|---|---|
| `film.c` | `Film film`, the two clocks, the order of the parts, the chapters | all |
| `valley.h`, `valley.c` | the clock, places and sizes, ground, river, where wood stands, material blocks, the parts' functions | all |
| `keys.h`, `flight.c` | the camera | all |
| `build.h` | walls, roofs, round towers, beams | |
| `mason.h`, `lodge.h` | solids for minster and castle; things cut off where not yet built | |
| `looks.c` | 14 looks: the script of colours | all |
| `sky.h`, `sky.c` | the light of the day, `coat()`, the tables of sun and sky by T | all |
| `heaven.c` | how the sky is painted: dome, sun, clouds, stars, aurora, the words of light | all |
| `weather.c` | birds, cranes, gulls, bats, the shooting star, falling snow | 20 to 85, 105, 112 to 120 |
| `land.h`, `land.c` | the ground's mesh and colours, the river, the stair up the rock (37.5), the thaw, thrown earth (`earth_comes()`), freezing (`freezing()`, 113.8 to 115.6); the floors | all |
| `stone.h`, `stone.c` | the stone, its snow, the standing stones | all |
| `marks.c` | what is on the stone's face, the plate and its glint, the pink wave | 27.5 to 118.5 |
| `sprayer.c` | the hooded figure who sprays the wave | 91 to 98 |
| `herd.h`, `herd.c` | the mammoths | 0 to 10 |
| `ice.h`, `ice.c` | the glacier, its slabs, the firs | 0 to 13, 112 to 120 |
| `cloud.c` | the low bank of snow before the returning ice (`ice_bank()`) | 116 to 118.5 |
| `snow.c` | the snow field round the stone, drift | 0 to 15, 112 to 120 |
| `wood.h`, `wood.c` | where every tree stands, when it comes and goes; under the snow by 116.05, leaning firs by 116.58 | 12.5 to 116.6 |
| `wood_tree.h`, `wood_tree.c` | how one tree is built | |
| `wood_low.h`, `wood_low.c` | ferns, grass, flowers, reeds, hedges, ivy | |
| `folk.h`, `folk.c` | camp, fires, the wooden bridge (trestles, plank ramps), palisade, mill (undershot wheel) | 23 to 116 |
| `village.c` | straw roofs, church, boats, beasts, corn; the castle's road on its wall (49.5) | 34 to 117 |
| `people.c` | small figures, beasts, birds | |
| `fields.h`, `fields.c` | the plan of the parcels, felling, the colours of the year | 32.5 to 67 |
| `castle.h`, `castle.c` | castle, its drawbridge and pier, town wall, stone bridge, the last fire | 44 to 117 |
| `minster.h`, `minster.c` | the cathedral and its scaffolds | 45 to 117 |
| `town.h`, `town.c` | the old town | 47 to 117 |
| `town_river.c` | ships, water meadow, reeds | 56 to 71 |
| `town_mills.c` | windmills | 60 to 90 |
| `steam.h`, `steam.c` | chimneys, halls, brick rows, gas lamps | 67 to 89 |
| `works.c` | the ironworks on the river | 67 to 89 |
| `viaduct.c` | the viaduct | 70 to 113 |
| `train.c` | the train | 73 to 90 |
| `evening.h`, `evening.c` | shops (dark, then lit 80.6 to 82.4), people and cabs in the gas-lit street | 72 to 88 |
| `fluid.h`, `fluid.c` | smoke that flows, on upright sheets | |
| `smoke.c` | how smoke and steam are painted (`near_smoke()`: near chimneys, and slot 10 before the train, to about 78); `fluid_burst()`, `fluid_thread()`, `fluid_column()`, veil | 7.7 to 114 |
| `city.h`, `city.c` | the city's plan, the order of its parts, its ground | 82 to 118 |
| `towers.c` | towers, cranes (one tears off at 111), ruins, the great sign's tower, the tower that falls | 87 to 117 |
| `street.h`, `street.c` | the avenue: mirror, signs on their arms, the two bridges on ropes, cars, trams, rain, the neon; `street_sign_between()` for the walls | 85 to 117 |
| `glow.c` | the carpet of light, the fireworks | 82.5 to 102.5 |
| `onda.conf` | title, 720p, 24 pictures a second, `engine = metal` | |

A part may give the film `PART_scenery` (once), `PART_world` (every picture), `PART_over` (on the finished picture), `PART_floor` (its colours on
the ground) and its `PART_MATERIALS`. `herd` has only a world function. The order of the calls is in `film.c`, of the floors in `land.c`.

## Rules that must not be broken

1. **The end is the beginning.** Picture 3180 is picture 0: the stills at 0:00 and at the very end must be the same picture. Whatever moves at
   both is in the same place at both: sways make a whole number of turns (`whole_turns()`, `now_crossed()`), `now.wind` turns back to close.
2. **A picture depends only on its time.** Chapters are drawn in any order, in several processes. Use `now.T`; never `f->t`, `f->u`, `f->e`,
   `f->seconds` or `f->shot`, which belong to a chapter. `begin` alone reads `f->clock`. Nothing is carried from one picture to the next.
   The general rules say `f->t`; here that would start anew in every chapter, so `now.T` takes its place.
3. **Numbers and order are seeds of the strokes.** Material numbers, part ids, seeds of `rnd()` and `noise()` come from the place or number of
   a thing, never from a count that changes with time. Of two triangles at equal depth the first added wins; lines are drawn in the order added.
4. **The stone never moves** (`STONE_AT`, 0, 3, -420). The camera, the mammoths, the camp, the avenue and the loop are set round it.
5. **Material numbers** stay in their part's block (`valley.h`, `herd.h`): land 2, ice 10, stone 20, wood 30, folk 42, castle 58 (with the
   evening street), minster 72, town 90, steam 112, city 136, sky 170, herd 180.
6. **One light for all.** A part mixes a colour as it looks in white light and passes it through `coat()`. What shines sets `s->glow = 1`
   and takes no `coat()`.

## Nothing floats

Nothing hangs in the air and nothing grows out of nothing: buildings are connected, and they move as heavy things do. A part appears only on
what carries it: posts before beams, brackets before signs and bridges, struts before the boards of a stair or a gallery. A thing hung is
seen hanging, on arms, ropes or chains. A fall starts slowly and speeds up, and takes with it what stood on it. What is gone leaves
unseen: behind a drift, in smoke, in the dark, or past the picture's edge. Hold a new part to this, and watch it at the moments it comes and goes.

## Worked out once and kept

All of it comes from constants and the camera's table, so every process gets the same. `fluid.c` is a flow: it is stepped from its start up to
the picture asked for, 24 steps a second, and every step is kept; its working fields take a few MB more. Small fires need no flow.

| what | kept | memory | first use |
|---|---|---|---|
| `fluid.c`, coal smoke | 480 pictures of 512 x 128 (smoke, dye, specks) | about 65 MB | the chimneys, from 68 s |
| `fluid.c`, the train's steam | 172 pictures | about 23 MB | from 73 s |
| `fluid.c`, the heavy cloud | 78 pictures | about 10 MB | 7.7 s |

The first picture that needs a long run of smoke takes some seconds longer; later ones go on from there. Also kept, small: the camera's places
for `nearest()`, the snow field's ground, the stakes of the palisade, the place of the engine before the sun, where the signs hang, how the
falling tower leans, and what the parts build in their scenery (trees, houses, towers).

## Traps

1. `paint` and `light` functions and all they call run on the graphics chip too: `float` only, no `static` that is written, no change of
   film variables, no recursion, no function pointers, no `printf`; tables `const` (`../../docs/ENGINE.md`, "What a film must avoid").
2. A paint cannot call what keeps its own state: `town_ship()` is asked in `land_world` and the answer is kept for the paint.
3. The chip takes at most 10 MB of the film's variables. That is why the smoke sheets of the moment are bytes (`smoke.c`).
4. Keep what one file uses `static`; public names start with the part's name. Apple's `cc` can make one variable of two public ones with the
   same name, in the engine too.
5. `lodge.h` has `static` variables in the header: `minster.c` and `castle.c` each have their own.
6. The ice does not slide. Every slab stands in one place; it breaks down when the front passes and shoots up when it returns. So 120 is 0.
7. Smoke is a flat sheet: its wind must never lie along the line of sight (`smoke.c`).
8. `wind` in `Now` turns back at T 60, and twice while `T` lingers, where no sway shows it. Do not use it for what may only go one way.
9. The film needs an engine that has `take` and `LIFTS`.
10. The times in `keys.h` are seconds of the film. A change of `SHOWN_SECONDS` moves everything that counts by `run`: the words, the glint,
    the rest before the plate. The 12.5 s by which the story falls behind must stay under `GOES` - `BRAKES` - 1, or `T` runs backwards.
11. The stills at 0:00 and at the very end must stay the same picture.

## Looking at a moment

From this folder:

    onda shots                  # chapters and where they start
    onda still 57.5             # one picture; --pass 1 shapes, 2 flat colour, 3 strokes
    onda render 5               # one chapter, here "Castle"
    onda play 57                # a live window that goes on at every save (Mac)
    onda render                 # the whole film, in out/: 720p, 24 pictures a second

A still shows no popping, jumping strokes or things that cross the lens; watch the chapter for those. Look at pictures on both sides of a
chapter's start and at 0 and 132.46 after a change of anything that moves through them.

## Costs

- On the graphics chip (M2 Pro) one picture at 1920x1080 took about 20 to 60 ms, one picture from each chapter. The program's own part on the
  processor was mostly under 40 ms, and seconds for a picture that first needs the smoke. Measured while other work ran.
- The first build for the graphics chip took 14 seconds on a busy Mac; after a change of plain C a build takes a few seconds.
- A change of code redoes every chapter of a render.

The commands, the rules and how a film in C is built up: `../../templates/CLAUDE.md`. All that it may use:
`../../engine/onda.h`, explained in `../../docs/ENGINE.md`.
