# spray: what a wave throws up at a rock, a falling thing in water, a bow on its way

```onda
use spray
shot "Splash" 8s {
  let pool = (0, height(0, -60) + 1.5, -60)
  let falls = max(t - 2.3, 0)                          // seconds; it falls from 9 m
  camera = Camera(from: pool + (-3, 4.5, -12), to: pool + (0, 1.2, 0), angle: 40°)
  sun = (-.6, .6, -.5)
  world {
    pond(pool, 15)
    splash(pool, size: 1.6, age: t - 3.6)
    if t < 3.7 { lump(pool + (0, 9 - 4.9 * falls * falls, 0), .8, Boulder(), rough: .5) }
  }
}
material Boulder { paint = mix(look.haze, #2A2C40, [.3, .6, .85][int(spot.tone)]) }
```

A boulder falls into a pool: a crown, then a thin jet in the middle, rings. A wave at a rock, every five seconds another:

```onda
world { spray((0, 0, 20.5), size: 9, age: t % 5 - .3, seed: int(t / 5)) }
```

**`age` is all that moves it:** seconds since the strike. Below 0 there is nothing, after its fall nothing again.

| Setting | Without it | What it does, useful values |
| --- | --- | --- |
| place (first, no name) | must be given | where it strikes, at the level of the water |
| `size` | 8 (splash 1.5) | `spray`: how high it goes, metres. `splash`: how wide the falling thing is |
| `age` | 1 | `t - 2`: it strikes at second 2 |
| `force` | .8 (splash .7) | a slap to a wall of water; from slipping in to a fall from high up |
| `way` | (0, 0, -1) | `spray`: away from the rock |
| `wind` | the film's | carries the mist. `use wind`, then `wind = (9, 0, 0)` in the shot |
| `flash`, `seed` | 0 | 0 to 1, light of a bolt; another number, another one |

A ship that goes, with foam falling behind it:

```onda
world { bow_wave((-6, 0, 6 * t - 4), way: (0, 0, 1), speed: 6, size: 1.2) }
```

Its place is the stem at the water, and `speed` has to be the speed at which that place moves.
`pond(place, size: 12)` is a round pool that mirrors the sky. What the library bodies lets fall (`water: sea_height`) strikes:
`let h = crate.hits[0]; splash(h.p, size: 1, age: t - h.time, force: clamp(h.speed / 9, 0, 1), seed: 1)`.

Colours: a row `spray_tones` in the look of the film (lit, half, shade); `spray_bolt`, a dial, is what a flash makes of it.

## What goes wrong

- **It stands before the rock like a wall:** the place lies too far out. Put it where rock and water meet, or a little inside.
- **It is behind the rock:** `way` points from the rock to the open water, usually towards the camera.
- **The film jumps to another splash:** `seed` changed while one was in the air. Change it with the number of the strike.
- **Near the lens** it becomes large strokes. Stay at least `size` away.
- Water does not run down the rock, and it wets nothing.

## What it costs

The example: 3,900 triangles, and up to a thousand drops as lines. The bow wave: about 2,900.
The graphics chip (M2 Pro) takes 5.5 ms for a picture of the example in 1706x960.
