# beam: light that one can see, from a lighthouse, headlights, a torch, or the sun through a window

```onda
use beam
shot "The light" 8s {
  let foot = (-15, height(-15, 8), 8); let lamp = foot + (0, 20, 0); let turn = 45° * t + 10°
  world {
    line(foot, lamp, .5, rgb(.10, .10, .20)); glow(lamp)
    beam(lamp, lamp + norm((cos(turn), -.12, sin(turn))) * 160)
    beam(lamp, lamp + norm((-cos(turn), -.12, -sin(turn))) * 160, seed: 1)
  }
  camera = Camera(from: foot + (-20, 6, -64), to: foot + (6, 13, 0), angle: 50°)
  sun = (.3, -.5, .8); stars = 1; clouds = false      // the sun has set: all land lies in the shade
  sky = [#5A5478, #474A74, #363F6A, #28335E, #1C2850, #141E42, #0E1634]; haze = #3C4068; sun_colour = #FFD9A0
}
```

A light turns over the land; it blazes when it meets the lens. In a film of your own `beam` is the light in the air, and
`beam_light`, with the same values, what it falls on:

```onda
let lamp = (0, 46, 0); let turn = 60° * t
let way = norm((cos(turn), -.12, sin(turn))); let back = norm((-cos(turn), -.12, -sin(turn)))
light(c) { return beam_light(beam_light(c, lamp, lamp + way * 420), lamp, lamp + back * 420) }
world { beam(lamp, lamp + way * 420); beam(lamp, lamp + back * 420, seed: 1); glow(lamp, 1.6) }
```

| Setting of `beam` | Without it | What it does, useful values |
| --- | --- | --- |
| `from`, `to` (first, no names) | must be given | the lamp, and where the light ends or hits something |
| `wide` | .16 of its length | metres across at `to`. For an angle: `2 * long * tan(angle / 2)` |
| `start` | 0 | metres across at `from`. 0: a lamp. Sun through a window: `wide: 2.6, start: 2.2, dark: 1, dust: 1` |
| `strength` | 1 | .5 clear air, 1 haze, 1.5 thick. 0 is off: `strength: smooth(2, 3, t)` switches it on |
| `dust` | .3 | motes in it: 0 none, .3 night air, 1 a dusty room |
| `tint` | sun and lamp yellow | its colour |
| `dark` | from the look's sky | 0 day, 1 night. Give 1 in a room, a barn, a tunnel, thick fog |
| `block` | nothing | a ball (x, y, z, radius) that stands in the light: behind it the beam is dark |
| `wind` | none | metres a second: the motes go with it. (0, -.05, 0) lets them sink; with `use wind`: `wind * .02` |
| `seed` | 0 | other strokes. Give each beam its own |

`beam_light(c, from, to)` takes `wide`, `start`, `strength`, `tint`, `dark` and `block` too: give both the same.
In the `place` of a car `beam` and `glow` take places of the car; `beam_light` wants those of the world.
`glow(place, size)` is the lamp itself, `size` metres in radius; it takes `strength`, `tint` and `dark`.

## What goes wrong

- **Only the air shines, not the wall:** `beam_light` is missing in `light(c)`, or its values are not those of `beam`.
- **A lamp gets too bright:** leave it out: `light(c) { return spot.mat == Pane ? c : beam_light(...) }`.
- **It goes on behind a rock:** give the rock as `block`, one ball for each beam, or let `to` end there.
- **The shaft hangs in the air or shines under the table:** set `to` on the surface that it hits.
- **The driver sees no beam:** who looks along it sees only what it falls on, as in a real car.
- **It fills the picture and is no beam any more:** it needs dark on both sides. Keep it under a third of the picture.
- **Sky, smoke and lines** get no light from `beam_light`. The beam shines by itself and is seen before them.

## What it costs

No triangles, only lines that are mixed with what is behind them: a lamp's beam 330, a shaft 255, a glow 60. Two beams
across a picture of 1706x960 took the C engine 14% more processor time. The graphics chip draws it, too.
