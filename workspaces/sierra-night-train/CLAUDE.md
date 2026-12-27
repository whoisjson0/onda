# Sierra Night Train

A film drawn completely by code, in C, with the Onda engine. This folder is its workspace.

A night train crosses the range, an avalanche chases it, and it comes out into the morning: 25 shots, 1:59, silent.
The engine is tested with this film: `tests/compare.sh` holds its pictures against `../../reference/sierra-night-train/`,
the same film as one file without the engine. `../sierra-night-train-onda/` is the film once more, in the language Onda.

| File | What |
| --- | --- |
| `story.h` | what the files share: places along the line, numbers of materials and inks, `Story now` (this moment) |
| `film.c` | `const Film film`, and in which order all is drawn |
| `shots.c` | the 25 shots: camera, light, what happens only there |
| `looks.c` | the colours of night, sunrise and morning, the materials and their paint |
| `terrain.c` | the line, the mountains, the ground, bushes, trees, rocks |
| `train.c` | the train, its headlight, lamps and sparks |
| `structures.c` | rails, wires, the viaduct, the trestle, the snow gallery, the tunnel |
| `snow.c` | the avalanche, from the first trickle to the wave beside the train |

**The same bytes.** After any change here the frames must be those of the reference. From the root of Onda:

    make strict && tests/compare.sh    # 158 moments of all shots
    tests/compare.sh --full 14         # every frame of one shot, 1 to 25

**What looks odd, and why:**

- `.early = 1` in `film.c`: the engine draws by the rules of its first version (`../../docs/ENGINE.md`, "What `early`
  keeps"). Only this film sets it, here and in Onda. A new film never does.
- No material has the number 9. The numbers are seeds of the strokes, so none moved up.
- One bush in ten stays sharp when the camera rushes past, and throws a moving shadow (`put_bush()`): so it is in the
  reference.
- The order in `world`, `scenery` and `structures()` is part of the picture.
- `structures()` runs twice, in `world` as things and as `.casters` for their shadows on the land.

**How it is drawn.** `onda render` makes the whole film, in `out/`: 720p, 24 pictures a second; on a Mac the graphics
chip draws it, elsewhere the C engine. The two look the same but do not give the same bytes.

The commands, the rules and how a film in C is built up: `../../templates/CLAUDE.md`. All that it may use:
`../../engine/onda.h`, explained in `../../docs/ENGINE.md`.
