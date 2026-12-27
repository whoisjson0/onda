# Sierra Night Train, in Onda

A film drawn completely by code, in Onda, the language made for it. This folder is its workspace.

A night train crosses the range, an avalanche chases it, and it comes out into the morning: 25 shots, 1:59,
silent. It is the film of `../sierra-night-train/`, which is written in C, and draws the same bytes. The C film
stays the one that the engine is tested with; this one shows the same film in the language.

| File | What |
| --- | --- |
| `film.onda` | the story at each moment (what the shots can set), and in which order all is drawn |
| `shots.onda` | the 25 shots: where the camera is, the light, what happens only there |
| `looks.onda` | the colours of night, sunrise and morning, the hour, the materials |
| `land.onda` | the line, the mountains it runs through, what covers the ground |
| `woods.onda` | bushes, trees and rocks |
| `train.onda` | the train and its paint |
| `lamps.onda` | the headlight, the glow of the windows, the sparks |
| `structures.onda` | rails, wires, the viaduct, the trestle, the snow gallery |
| `tunnel.onda` | its mouths, and the tunnel from inside |
| `break.onda` | the slope wakes: loose snow, the crack, the slab |
| `avalanche.onda` | the snow that runs, down the first slope and beside the train |

Begin with `shots.onda`. A shot sets the dials of `film.onda` and says where the camera is; all else reads them.

**The same bytes.** After any change here, except one that is meant to be seen, the frames must still be
those of the C film. From the root of Onda:

    make strict-onda
    tests/compare.sh build/strict/film-onda              # 158 moments of all shots
    tests/compare.sh --full 14 build/strict/film-onda    # every frame of one shot, 1 to 25

**What looks odd, and why:**

- `early = true` in `film.onda`: the engine draws by the rules of its first version (ENGINE.md, "What `early`
  keeps"). Only this film sets it. A new film never does.
- The order in `scenery` and `world`, and in the shots with a `world` of their own, is part of the picture.
- `structures()` stands twice, in `world` as things and in `casters` for their shadows on the land.
- `in_picture()` in `avalanche.onda`: where a shot springs in (`punch`), the clouds are left out that the
  picture without the punch would not show.
- `above()` in `land.onda` works with a guess and a correction. It gives the C film's height at every frame of
  this film; with another camera the last digit may differ, and a camera shows it.
- `(6362 ~> 6440 from 0% to 100%)` is not `6362 ~> 6440`: over a part of a shot the soft ends have a slightly
  different curve. `.35 * (1 ~> 0 ...)` is not `.35 ~> 0` in the last digit.
- Shots place their camera with `path_at()` where the track heaves, and with `track()` else.

**Numbers that are seeds:** those of the materials, every `id` and `seed`, and the last number in `rnd` and
`noise`. Another number is another picture.

**How it is drawn.** `onda render` makes the whole film, in `out/`: 720p, 24 pictures a second; on a Mac the graphics
chip draws it, elsewhere the C engine. The two look the same but do not give the same bytes. The line runs
towards +z, with +x on the right.

The commands, the rules and the pages of `onda guide`: `../../templates/onda/CLAUDE.md`. The manual of the language:
`../../docs/LANGUAGE.md`; all that the engine offers: `../../language/own/film.onda`.
