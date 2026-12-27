# Sierra Night Train: source

The code that draws the film. Every frame comes out of `film.c`. It uses no 3D program, no models and no
image files. The film is silent, so there is no spoken script; `SHOTS.txt` lists the 25 shots and their times.

| File | What it is |
| --- | --- |
| `film.c` | The whole film: mountains, track, bridges, train, avalanche, camera moves and marker look |
| `render.sh` | Renders the full film to an mp4 |
| `still.sh` | Saves one frame as a picture |
| `SHOTS.txt` | Shot list with times |

## Running it on a Mac

Needs Apple's command line tools (`xcode-select --install`) and ffmpeg (`brew install ffmpeg`).

    ./render.sh            # 720p, the posted version. Also takes 480 or 1080
    ./still.sh 1:18.5      # the finished frame at 1:18.5
    ./still.sh 1:18.5 1    # the same frame as the bare 3D model (2 = flat colour, 3 = strokes)

## Finding things in film.c

- `frame()`: one `case` per shot, with its camera, train speed and time of day. Start here to change a shot.
- `SH[]`: shot order and lengths. The numbers in it are shot ids, not positions.
- `structures()`: rails, poles, both bridges, snow shed and tunnel mouths
- `trainCol()`: everything painted on the train
- `PAL`: the marker colours for night, sunrise and morning
- `slab()`, `wave()`, `renderPowder()`: the avalanche

There is leftover falcon code in here too. He's just never called into a shot.
