# smoke: from a chimney, a campfire, an engine; steam, dust from a blow, and the fire itself

```onda
use smoke
shot "The fire" 8s {
  let p = (-9, height(-9, -14), -14)
  world { fire(p, 2.4); smoke(p + (0, 2.6, 0), size: 3, dark: 0, force: .3) }
  camera = Camera(from: p + (-7 ~> -4, 4, -20), to: p + (3, 5, 0), angle: 48°)
  sun = (.3, -.5, .8); stars = 1; clouds = false      // the sun has set: all land lies in the shade
  sky = [#5A5478, #474A74, #363F6A, #28335E, #1C2850, #141E42, #0E1634]; haze = #3C4068; sun_colour = #C8D0F0
}
```

The smoke turns over, is bent by the wind, tears and thins out. From a chimney it is one line, with its mouth:

```onda
world { smoke((2.4, 8.4, 0)) }
```

The fire shines by itself, at night too; its smoke goes as dark as the sky. What the fire falls on, the smoke above it
too, is lit by one line more. It flickers:

```onda
light(c) { return by_fire(c, (0, 0, 0), 1.5) }
world { fire((0, 0, 0), 1.5); smoke((0, 1.6, 0), size: 2, dark: .3) }
```

| Setting of `smoke` | Without it | What it does, useful values |
| --- | --- | --- |
| `from` (first, no name) | must be given | the mouth it comes out of |
| `size` | 3 | metres across when grown. A chimney 2 to 4, a steam engine 6, a burning house 15 |
| `force` | .5 | 0 to 1: a thread, or thick and quick |
| `dark` | .15 | 0 white, .4 a campfire, 1 soot |
| `since`, `until` | always | seconds of the shot: it is let go only between them, and what is in the air lives on |
| `wind` | the film's | `use wind`, then in the shot `wind = (8, 0, 0)` bends it, `(22, 0, 3)` tears it off |
| `moves` | stands still | metres a second of a mouth that travels: `moves: (12, 0, 0)`. It leaves a trail |
| `pace` | 1 | how quickly it rises |
| `seed` | 0 | another one. Give each its own |

`steam(from, size: 1.5)` is white, quick and soon gone; it takes the same, but not `dark`.
`dust(place, since: 2, size: 8)` is a blow on dry ground at second 2: it rolls outwards, low, and settles in about three
seconds. It lies on the film's `height`. For each hit one line.
`fire(place, size: 1.5)` has flames about as high as `size`, `grown` 0 to 1 lets it catch, `sparks` .5. A large
one wants `pace: .5`.
Colours come from the look. To set them, give it a row: `smoke_white`, `smoke_soot`, `smoke_dust`, `flame`.

## What goes wrong

- **Small and pale before a pale sky:** `dark: .4`, or put wood or a hill behind it.
- **It goes through a roof or a tree:** it knows nothing of them, nor of `walls`. Turn the wind, or move the mouth.
- **It casts no shadow** on the land.
- **The camera flies into it:** then one looks through its skin. Fly past.
- **A fire by day** hardly shines: leave `by_fire` out there.

## What it costs

The example: 29,000 triangles, for two smokes and a fire that are close.
Far off a smoke leaves out its small billows and draws the large ones with fewer points, so it costs far less there.
No `fade` that lets strokes through: its holes have edges.
