# together: several libraries in one shot: rain, lightning and a lighthouse

    onda add rain lightning beam

This takes the place of the `shot` in a new film, and needs the `look night` of `onda guide night` above it.

```onda libraries rain lightning beam
use rain; use lightning; use beam
let near = (45, height(45, 150) + 260, 150)       // a second bolt, 200 m away: through rain one does not see the far one
let lamp = (-17, height(-17, 6) + 17, 6); let to = lamp + norm((cos(50° * t + 150°), -.13, sin(50° * t + 150°))) * 200
light(c) { return by_lightning(beam_light(c, lamp, to), near, spread: 40) }
shot "The storm" 6s {
  look = night; use rainy(.7, flash: lightning_now()); use thunderstorm((1500, 1900, 7000)); strikes = [2, 4]
  camera = Camera(from: (-8 ~> -2, height(0, -46) + 7, -46), to: (0, height(0, 0) + 13, 0), angle: 56°)
  world {
    lightning(near, spread: 40, size: .4); beam(lamp, to); glow(lamp); line(lamp - (0, 17, 0), lamp, .5, rgb(.1, .1, .2))
  }
}
```

**It begins with the full sky.** A storm leaves less than a tenth of the sky bare. Here the two moods close it; the bolt,
the lamp and the hut come after. One cloud on a clear night is no storm. Look at a still: how much bare sky is there?

**The four words that make it**
- `use NAME` at the top: the film sees what the library exports. `onda explain NAME` lists it.
- `use MOOD(...)` in the shot: sky, distance, light and the thing itself with one line.
- `light(c)`: what lights the land. A film has one; put one library's light into the next: `a(b(c))`.
- `world`: single things, placed by you. Give `light(c)` the same place and the same values, here `near`, `lamp`, `to`.

**What goes wrong**
- *Two moods set the same,* here `sky`: the later one wins. What the shot sets itself wins over both: a `lit_from` in the
  shot brings full sun into the rain.
- *One sees no bolt, and the land stays dark.* Rain hides what is farther than some 300 m: a near bolt, as here.
- *A still shows no flash.* It lasts half a second: `onda still 2.05`, just after a time in `strikes`.
- *Rain and flash do not belong together.* Hand it over: `flash: lightning_now()`.
