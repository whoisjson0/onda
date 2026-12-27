# The turning sky

A film drawn completely by code, in Onda, the language made for it. This folder is its workspace.

One farm in the wheat, one storm, from noon to the stars. One take of 1:58 (2832 pictures, 24 a
second), no cut, no text, silent. The last picture is the view of 0:02 again: only what stands in it
has changed.

What it aims at: clouds that act like clouds, the wind of a hurricane, and nothing that appears out of nothing.

| Seconds | What happens |
| --- | --- |
| 0:00 | white noon; up out of the wheat; tree, house, wash, mill, small clouds on the horizon |
| 0:14 to 0:42 | a cloud becomes a tower; at 0:38 the breeze turns and blows towards the storm |
| 0:43.5 | the lamp is lit |
| 0:47 | first lightning; the ice spreads over us, its shade lies on the farm |
| 0:50 | the shelf begins to rise from the horizon |
| 0:57 to 1:05 | gold; the camera has begun to come down and nearer |
| 1:10 to 1:17 | black-green stillness, no wind at all; the wall of dust comes |
| 1:18.0 | the front reaches the house; for half a second nothing is to be seen but the lamp |
| 1:19 | the dust gives way to level rain; 1:20.3 the next gust |
| 1:22 to 1:25 | the mill: feet tear out, tips, strikes, flies off right; lightning at 1:23.4 |
| 1:24.9 | gust; the roots of the tree let go, it falls, slowly at first |
| 1:25.3 | a sheet tears free; at 1:25.5 a stump of the mill catches it, and it stays there |
| 1:28.0 | lightning behind tree and house |
| 1:28.3 | the tree hits the roof: chimney, a porch length; lamp out a third of a second |
| 1:28.8 to 1:31.8 | the camera goes to the window |
| 1:30.0 | a shutter goes; 1:32.8 and 1:34.3 the two other lengths of the porch roof |
| 1:38 to 1:44 | the wind lets go; the storm moves off, lit from inside |
| 1:41 to 1:50 | stars; the camera goes back to the view of 0:02 and stands there from 1:54 on |

| File | What |
| --- | --- |
| `film.onda` | inks, looks (one is the lightning, `thunder`), the shot, the order of drawing |
| `score.onda` | what happens when: light, colours of the clouds, storm, sun, lightning, camera |
| `wind.onda` | the one wind: gusts, force, and the spring that all that sways hangs on (`swung`) |
| `cloud.onda`, `cloud_cast.onda`, `cloud_ice.onda` | clouds: heads turning inside out; cast; ice |
| `shelf.onda` | the shelf before the storm and the ceiling behind it |
| `dust.onda` | the wall of dust, and the moment inside it |
| `rain.onda` | veils, drops, spray |
| `farm.onda` | the house, whole and broken, lamp, shutters, shingles, porch |
| `tree.onda` | the tree, its fall, its roots |
| `mill.onda` | the mill and its end |
| `wash.onda` | the wash, as cloth |
| `flying.onda` | all that flies |
| `wheat.onda` | ground, stalks, the light of the lamp on the ground |

## Before you change something

- **`t` and `wt`.** `t` is the second of the film, `wt = t - 75` that of the hurricane; the front is
  at the house at `wt` 3. `staged(x)` takes a time from 3, where the front arrives, 2.1 times as
  far.
- **`gusts` in `wind.onda` is the beat of the storm.** The sway of the tree, the wash, the end of
  the mill, the waves in the wheat and the rain follow from it by themselves. What is timed by hand
  does not: `loosened`, `struck` and `leaned` (tree), `vanes_go` (mill), `shutter_goes`,
  `porch_goes`, the pegs in `wash.onda`, `thinned` in `rain.onda`, the wall of dust (`front_now`,
  `choked`), the two flashes (`behind_them`), the camera. In each lull one great thing happens;
  never two at once.
- **Falls are worked out once, beforehand, and only read afterwards:** `tree_fall`, `end` (mill),
  the wash, all that `swung` gives. Change what goes in (weights, wind, how fast roots give), never
  single values that come out. Then look at the whole fall in rows. The tree strikes at `struck`
  because `free` in `tree_fall_made` was tuned for it: another foot, weight or start needs another
  number there. The sheet is caught or not by its own motion: after a change of wind or pegs see
  whether it still hangs on the stump.
- **`struck` changes the house in one picture**, from whole to broken; leaves, dust and splinters
  cover it.
- **A list that strokes read, long only as the film makes it, takes at most 4096 things** on the
  graphics chip.
- **The clouds are not drawn from 1:20 to 1:37**: dust and rain hide it. If you make those thinner,
  look there.
- **Tones run into each other over a narrow band of light** (`by_light`). With a hard limit a whole
  flat wall changes its colour in one picture.
- Material numbers 1 to 37 are taken. They, and every `id` and `seed`, are seeds of strokes: another
  number is another picture.

## How it is drawn

`onda render` makes the whole film, in `out/`: 720p, 24 pictures a second; on a Mac the graphics chip draws it,
elsewhere the C engine.

**One film program of this film has taken up to 2.6 GB** (with an earlier state of the clouds).
`onda` watches what the pieces take and draws fewer at a time when they pass half of the memory.
With `--jobs` it ends none: on a Mac with much other work give `--jobs 2` or less. Never two renders
at once. With `--jobs 2` the film in 1080p `high` took 8:19 on the M2 Pro. In 4K,
`onda render --size 4k --quality high --encoder hevc --jobs 2` took 9:52 and wrote 2.5 GB; one
program took up to 2.35 GB there.

After a change look at the few seconds around it in rows: `onda sheet 1:24-1:29 --every 3`. In a storm much of what it
names as a jump is meant, such as the flashes behind mill and tree: look at each place, picture by picture.

`at_home(s, y, c)` is a place in metres from the house, `s` with the wind, `c` across it. What needs a past is a table,
worked out once.

The commands, the rules and the pages of `onda guide`: `../../templates/onda/CLAUDE.md`. The manual of the language:
`../../docs/LANGUAGE.md`; all that the engine offers: `../../language/own/film.onda`.
