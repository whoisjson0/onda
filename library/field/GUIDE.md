# field: wheat, barley, grass and poppies that stand on the land and move in the wind
```onda
use field
use wind
shot "The field" 8s {
  let y = height(0, -75)
  camera = Camera(from: (-34 ~> -20, y + 24, -165), to: (0, y, -75), angle: 48°)
  sun = (-.6, .45, -.5); clouds = true; wind = (mix(4, 17, smooth(2, 2.6, t)), 0, 3); wind_front = (0, y, -75)
  world { field((0, 0, -75), wide: 130, deep: 90) }
}
```
At 2 s the wind gets up: a bright line runs over the wheat, and behind it wave after wave. `field((0, 0, 40))` alone is
enough: it lies on the land and takes the wind of the film. Other fields:

```onda
let ring = (30.0, 0.0, 20.0)
fn outside(p: vec3) -> bool = hypot(p.x - ring.x, p.z - ring.z) > 12
world {
  field((-60, 0, 60), wide: 90, sort: .barley, ripe: .5, turn: 20°)      // half ripe, half green
  field((40, 0, 60), wide: 90, sort: .poppies, free: outside)     // a clearing: nothing grows where it is false
}
```

A lane that is left open, and somebody who walks through and leaves a track behind:

```onda
let steps = [(-20.0, 0.0, 110.0), (-6, 0, 80), (8, 0, 60), (12, 0, 30), (6, 0, 0)]
world {
  let k = keys(t, [(0, .4), (6, 3.9)]); let n = int(k)
  let trail = [p for p, i in steps if i <= n] + [mix(steps[n], steps[n + 1], k - n)]
  field((0, 0, 60), track: trail, lane: [(-90, 0, 22), (0, 0, 44), (90, 0, 100)])
}
```

| Setting | Without it | |
| --- | --- | --- |
| `place` (first, no name) | | its middle; y does not count |
| `wide`, `deep` | 120, 160 | metres along x and z; `turn: 20°` turns it from z to x |
| `sort` | `.wheat` | `.barley` (long beards), `.grass`, `.poppies` (red in green) |
| `size` | 1.05 .90 .65 .75 | how high it stands, in metres, for wheat, barley, grass, poppies |
| `ripe` | 1 .92 .12 .10 | 0 green, 1 gold; between them it ripens in patches |
| `lane` | none | places of a way 3 m wide that stays open |
| `track` | none | places where something went, 1 m wide. Let the list grow, and the track does |
| `free` | everywhere | a function of the place: false where nothing grows (house, pond, road) |

**Wind.** It is the film's (`use wind`, then `wind`, `gusts`, `wind_front`). (0, 0, 0): it stands still. 3: thin bright
lines. 8: waves. 18 and more: it lies down. A quick change of `wind` runs over it as a line. Low over the ground one
sees the stalks, from 20 m up the waves; best the wind blows across the picture.

**Colours** come from the look, at every hour. Your own: rows `field_ripe`, `field_green`, `field_poppy` in it.

## What goes wrong
- **Trees or a house stand in the field.** It knows nothing of your scenery: use `free`, or leave them out there.
- **Bare land shows through at a steep hill.** Smaller `wide` and `deep`; land under a field wants soft slopes.
- **The camera stands in the stalks.** 1.6 m above `height` one looks over them; lower, they pass before the lens.
- **It is a flat yellow plain.** No wind, or sun from behind you: let the wind blow, and the sun stand low at one side.
## What it costs
The example: 22,000 triangles
At most 40,000, mostly 10,000 to 25,000; stalks are lines, up to 60 m from the camera, and cost none. With the C engine
a picture half full of field takes two and a half times as long as one without: each stroke asks the wind.
