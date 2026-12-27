# sea: open water with the waves of the wind, and a still lake that mirrors the land

```onda
use sea
use wind
shot "Sea" 8s {
  let high = height(0, 0) - 14                       // so high that the hill becomes an island
  sea_level = high
  wind = (6, 0, 3)
  camera = Camera(from: (-60 + t, high + 7, -120), to: (0, high + 3, 0), angle: 44°)
  sun = (-.6, .45, -.5)
  world { sea() }
}
```

**The land needs nothing:** where `height` lies below `sea_level` there is water, and it foams at the edge. A lake:

```onda
world { lake() }
```

What stands in the water is named in the shot; there it foams, and a lake mirrors its outline. It may move. A rock is
one to three `SeaRock(middle, size)`; piers, boats, houses are boxes of the library walls (`use walls`):
`sea_rocks = [SeaRock((-13, 0, 34), 8), SeaRock((9, 0, 20), 1)]`, `sea_walls = house_walls((2, .6, 30))`

`sea_level` is how high the water stands (0); `sea_level = (-1 ~> 1)` in a shot is a tide. The boxes are mirrored
as wood, the row `sea_mirrored`; `sea_inks = [wood, roof]` names their own inks in the same order, the last for the rest.

The wind is the dial `wind` of the library wind, metres a second: 2 ripples, 6 a breeze, 15 a storm with streaks of foam.
The waves are as long and as high as this wind makes them: at 6 m/s 18 m from crest to crest and at most 1.3 m high, at
15 m/s 112 m and 7.8 m. They are those of the strongest wind of the shot: if it freshens, they are there before it.

What floats rides on `sea_height(x, z)`, or `sea_height(x, z, 2.5)` for second 2.5 of the shot. The boat of the example:

```onda
world {
  sea()
  let y = sea_height(4, 8)
  box((4, y + .3, 8), (1.6, .6, 3), Wood(id: 1))
}
```

`sea_since(p)` is the seconds since the last large wave came to p, `sea_count(p)` its number. With the library spray:
`spray(p, size: 6, age: sea_since(p), seed: sea_count(p))`.

Colours: `sea_tones` (light through it, half, deep) and `sea_foam` come from the sky, the sun and `under` of the look;
a row `sea_tones` in a look sets them by hand.

## What goes wrong

- **"kind is asked of the ground":** the mirror takes the colours of the land from it. Write into `ground` the line
  `fn kind(p, n: vec3) -> Ink = grass`, with an ink of the film. `height` it needs, too.
- **No water to be seen:** the land lies above `sea_level`, or the camera stands below it.
- **A calm strip along the land:** waves flatten where it is shallow. Make the bottom fall off steeply.
- **A hard line at a pier, or the mirror leaves something out:** it knows only the land and what is in the two lists.
- Waves do not curl over and do not run up a beach; only their foam goes to and fro. No view from below.

## What it costs

The example: 28,600 triangles, new in every picture; a lake: 7,200. The graphics chip (M2 Pro) takes 12 ms at 1706x960.
