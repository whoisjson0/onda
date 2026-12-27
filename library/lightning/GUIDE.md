# lightning: bolts to the ground, and their light on clouds, rain and land

```onda
use lightning
shot "Storm" 8s {
  use thunderstorm((3000, 2700, 9500)); strikes = [2, 4]
  camera = Camera(from: (0, height(0, -60) + 14, -60), to: (700, 3400, 9000), angle: 54°)
}
```

The whole sky is a storm: the largest cloud stands at the place, dark and low, rain and bolts under it, others shoulder to
shoulder round it, a ceiling above, light only in a strip at the horizon. Without `strikes` it strikes every six seconds
or so. All of it: `thunderstorm(place, size: 6000, seed: 0, gloom: .8, rain: .8, pace: 4)`; pace: how much faster than in
nature its clouds go, so that one feels the wind; it blows along the film's. Its sun is low, `sun = (.9, .3, -.35)`: leave
yours out. Its light on the land is one line more, at the top: `light(c) { return by_lightning(c, (3000, 2700, 9500)) }`.

A storm seen from outside, with its anvil, is a cloud; the parts, each alone:

```onda
use cumulus
use lightning
let storm = (0, 1800, 7000)
world { cumulus(storm, size: 6000, tall: 1.1, anvil: .8, flash: lightning_now()); lightning(storm) }
light(c) { return by_lightning(c, storm) }
```

A flash lasts half a second: for a still `strikes = [1]`, then look at 0:01. A bolt feels
its way down, strikes, and strikes once or twice more in the same channel; its branches glow in the first stroke only.

| `lightning(place, ...)` | Without it | What it does |
| --- | --- | --- |
| place (first, no name) | must be given | the middle of the cloud's base. The bolt ends on the film's ground |
| `spread` | 1200 | metres from there within which a bolt may begin; `0` for one tree to be hit |
| `seed` | 0 | another storm, 0 to 7: other ways down, other moments. `strikes` are those of 0, the others answer |
| `size` | 1 | how thick it is |

| Set by film or shot | Without it | |
| --- | --- | --- |
| `strikes = [1, 5.2]` | `[]` | the seconds of the shot at which it strikes. An empty list: by itself |
| `strike_every = 3` | 6 | by itself: every so many seconds, about. `0`: never |
| `strike_light` | a pale violet | colour of the bolt and of its light |

| Read it with | |
| --- | --- |
| `lightning_now(seed)` | how bright it is now, 0 to 1, `seed` 0 if left out: for `flash:`, windows, rain, your own paint |
| `by_lightning(c, place)` | the colour c in its light, in your `light(c)`. With `spread` or `seed` as in `lightning`, if you gave them |

## What goes wrong

- **One sees no bolt.** The base hangs too low or the storm stands too far away: between base and horizon must be room. A base
  at 1800 m, 7 km away, is good. By day a bolt is pale: put a dark cloud or dusk behind it.
- **In rain or mist a far bolt drowns.** Only the cloud flashes. Add a second bolt close by, with a small `spread`.
- **Two storms flash at once.** Give them different seeds, the same one to cloud, bolt and light: `thunderstorm(place, seed: 1)`.
- **It is a hard flicker**, at most three strokes in half a second. Do not strike every second.

## What it costs

The example: 119,000 triangles

They are those of its sky: ceiling, far clouds, rain. The bolt alone is up to 300 lines while it strikes, else nothing.
