# rain: rain and snow that come in sheets and take away the distance

```onda
use rain
shot "Rain" 8s {
  use rainy(.8)
  camera = Camera(from: (13, height(13, -30) + 5, -30), to: (0, height(0, 0) + 5, 0), angle: 46°)
  sun = (-.6, .5, -.5)
}
```

It rains from a closed sky, darker with more `force`; the distance is pale. For snow: `use snowy(.6)`. All of it:
`rainy(force, grown, gone, flash)`, `snowy(force, grown, gone)`. What the shot sets itself still wins.
Rain falls from a closed sky, so take the mood first. `rain()` or `snow()` in `world` is the rain alone: clouds (such as
`overcast()`), light and distance are yours. By day: `shadows = false; lit_from = 1.1; half_from = .1; fog = rain_fog(.8)`.

| Setting | Without it | What it does, useful values |
| --- | --- | --- |
| `force` | .6 (snow .5) | .2 drizzle, one sees the hills; .6 rain; 1 downpour, the third house is a guess |
| `grown` | 1 | 0 to 1: to .25 single drops, then it comes out of the distance; there at .85. `t / 8` |
| `gone` | 0 | 0 to 1, it ends the same way backwards. `smooth(20, 28, t)` |
| `flash` | 0 | 0 to 1: a bolt lights it. With the library lightning: `lightning_now()` |
| `wind` | the film's | leans it and carries the sheets. Better: `use wind`, and `wind = (7, 0, -3)` in the shot |
| `dry` | nowhere | a function of the film, true where a roof keeps it off |
| `base`, `seed`, `pace` | 500 (snow 400), 0, 1 | how high the clouds hang, metres; other drops; how quickly it all goes |

The last four only in `rain()` and `snow()`. A roof is a function of the film: `rain(force: 1, dry: roofed)` with
`fn roofed(p: vec3) -> bool = abs(p.x) < 3 && abs(p.z) < 4 && p.y < 3`, or `in_walls(p, hut)` of the library walls.

A shower that hangs from a cloud, seen from outside: say the place, size and wind of its `cumulus` again. Never one cloud
in a blue sky: at least half the sky around it is cloudy, `cloudy(.6)` of the library cumulus.

```onda
world { shower((-300, 640, 4200), wide: 2600, force: .8) }
```

It goes with that cloud; who stands under it gets wet. `grown`: it comes down from the base; `gone`: it ends from above;
`dry_up: .4`: it ends above the ground; `low`: the level of water below. `rain_shaft`: one sheet, for a cloud's own rain.

Wet ground, the sky in its puddles: in its material `paint = rain_ground(grass[spot.tone], .8)` with an ink `grass`, or
`rain_ground(kind(spot.p, spot.n)[spot.tone], .8)`. `rain_wet(p, wet)` says 0 dry, .5 wet, 1 standing water.
Snow on the land: `.3` is patches, `.9` all but steep faces, `t / 20` grows. Name the materials it falls on:

```onda
light(c) { return spot.mat == Ground || spot.mat == Roof ? snow_on(c, .7) : c }
```

A blizzard: `use snowy(1)`, `wind = (13, 0, -3)`. Dials: `rain_lit`, `rain_dark` (the sky behind), `rain_veil`, `rain_bolt`.

## What goes wrong

- **The land lies in full sun:** the shot sets `lit_from`; do not. **The shower has a dark edge:** a `light` for clouds
  catches it: `if spot.mat == ShowerRain { return c }`.
- **All drops jump:** `force` or `pace` changes in the shot. Use `grown` and `gone`; let the wind change as the dial.
- **It rains in the house:** say `dry`; the far veils do not know it. Roofs do not splash.

## What it costs

The example: 20,400 triangles, half of them the closed sky; a shower: 3,800. The graphics chip (M2 Pro) takes about 80 ms
at 1706x960, nearly all of it for the closed sky and the curtains, which lie over each other.
