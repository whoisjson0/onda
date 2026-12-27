# mist: banks of it that lie in the hollows and over water, with trees, roofs and ridges standing out of them

```onda
use mist
shot "Morning" 8s {
  use misty(24, deep: 14)
  camera = Camera(from: (-26 ~> -18, height(-22, -58) + 26, -58), to: (6, 24, 60), angle: 50°)
  sun = (-.8, .5, -.4)
}
```

`misty(level)` is all of it: the mist up to that height, and the distance that pales, ridge behind ridge. `level` is a
height as `height` gives it. Take one between the bottom of the valley and the tops that are to stand out. What the shot
sets itself still wins. The mist alone, without the paler distance, is `mist(level)` in `world`:

```onda
world { mist(12, deep: 8, wind: (1.5, 0, 0)) }
```

| Setting | Without it | What it does, useful values |
| --- | --- | --- |
| `level` (first, no name) | must be given | metres: its upper edge |
| `deep` | 12 | metres from the thin edge down to where it is thick: 4 over a meadow, 16 in a valley |
| `thick` | .8 | .4 a breath, 1 one hardly sees the trees in it |
| `gone` | 0 | 0 to 1: the sun takes it away, it sinks and breaks into banks. `gone: t / 8` |
| `lamp` | none | a light in it: `(x, y, z, metres)`. The mist round it is warm that far |
| `wind` (only `mist`) | the film's | it goes with it, a little slower. 1 to 3 metres a second look best |
| `seed`, `pace` (only `mist`) | 0, 1 | another one; how quickly it goes |

Over an edge it falls and thins out. `from` and `to` are two places of the edge, `drop` how many metres it falls:

```onda
world { mist_fall((-60, 60, 90), (60, 60, 100), drop: 40, size: 6, out: (0, 0, -1)) }
```

It falls to the side where `height` is lower. A rock of the library `cliff` is not in `height`: say it with `out`.

Colours come from the sky, haze and sun of the shot: white by day, rose when the sun is low, blue at night.

## What goes wrong

- **Nothing to be seen:** `level` lies below the land. Ask the land: `misty(height(0, 40) + 8)`.
- **All is white:** the camera stands in it. Go higher than `level`, or take less `deep`.
- **It looks like snow:** one sees only its floor, from high up. Let trees, roofs or hills stand out of it.
- **Lamps do not shine in it:** `beam_light` and `by_fire` light its floor, not its veils. Use `lamp`.
- **It lies in a house:** it knows only `height`, no walls.

## What it costs

The example: 2,000 triangles, and some hundred pale lines.
With the C engine a view over a valley full of it takes 1.5 times as long as without. Who stands in it sees no floor,
but more lines. The graphics chip draws it, too.
