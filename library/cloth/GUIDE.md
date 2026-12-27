# cloth: washing, flags, sails and curtains that hang, swell and flap in the wind, and tear off

A sheet that is held along one edge. Say it in a `let` at the top, draw it in `world`. Needs `wind`, `walls`.

```onda
use wind
use cloth
let line_at = (-13, height(-13, -14), -14)
let sheet = cloth_run(line_at + (-2.7, 2.9, 0), line_at + (-.2, 2.9, 0), long: 2, seed: 1)
let towel = cloth_run(line_at + (.4, 2.9, 0), line_at + (2.2, 2.9, 0), long: 1.5, seed: 2)
shot "Washing" 8s {                                   // the gust comes at 3 s
  wind = (mix(1, 4, smooth(3, 3.4, t)), 0, mix(1, 7, smooth(3, 3.4, t))); gusts = .5; wind_front = line_at
  camera = Camera(from: line_at + (3, 2.2, -9), to: line_at + (0, 2, 0), angle: 44°); sun = (-.6, .45, -.5)
  world {
    line(line_at + (-3.2, 2.9, 0), line_at + (2.8, 2.9, 0), .04, stone.shade, Pen(min: 1.5))
    for x in [-3.2, 2.8] { line(line_at + (x, -.2, 0), line_at + (x, 3.1, 0), .14, trail.shade, Pen(min: 2)) }
    cloth(sheet, id: 1); cloth(towel, lit: rgb(1, .42, .26), shade: rgb(.46, .12, .36), id: 2)
  }
}
```

| Setting | Without it | What it does, useful values |
| --- | --- | --- |
| `from`, `to` (first, no names needed) | must be given | the two ends of the edge that is held. Up to 14 squares each way, so about 1 to 6 m |
| `long` | 2 | how far it reaches from that edge, metres |
| `falls` | (0, -1, 0) | which way it lies at the start. A flag: the edge from the top of the pole down, `falls` downwind |
| `heavy` | 1 | .5 silk, 1 a bed sheet, 3 canvas |
| `pegs` | three that hold | evenly along the edge; each gives when it blows this hard there: `[12, 15, 17]`; at 2 m it is .75 of `wind`; 1e9 never |
| `lets_go` | never | the second when all pegs give |
| `sag`, `seed` | 0, 0 | metres that the line hangs through; another number, another flapping: give each its own |
| `airy` | 1 | the share of the wind it feels: .1 for a curtain at an open window |
| `walls` | none | what it lies against: `[Wall((1, 1.4, 9), (4, 1.4, 2), turn: 30°)]`, `house_walls(foot)`, see `walls` |
| `ties`, `slack` | none, .2 | two places for the lower corners, first the one below `from`, and metres of rope: a sail, an awning. For a belly `long` is a sixth more than the way to them |
| `ties_go` | never | the second when both ropes give: then it flaps |
| `where` | (0, 0, 0) | for a boat: see below |

```onda
let flag = cloth_run((8, 7, 2), (8, 5.2, 2), long: 2.9, falls: (1, 0, 0), seed: 5)
let torn = cloth_run((3, 3, 9), (5, 3, 9), pegs: [12, 15, 17], seed: 2)                   // the wind takes it, peg by peg
world { cloth(flag, lit: rgb(1, .42, .26), shade: rgb(.46, .12, .36), id: 1); cloth(torn, id: 2) }
```

On a thing that moves, work it out in the space of that thing and draw it in its `place`; `where` is about where that is:

```onda
let sail = cloth_run((-1.2, 5, 0), (1.2, 5, 0), long: 4, ties: [(-1.5, 1.6, 0), (1.5, 1.6, 0)], where: (0, 2, 6))
world { place ((t, 2, 6), turn: 5° * sin(t), axis: (1, 0, 0)) { cloth(sail) } }
```

`lit` and `shade` are the colours by day; without them it is white washing. For a drawing of your own `cloth_now(sheet)` gives
`sheet.tall` rows of `sheet.wide` points: the edge that is held first, each row from `from` to `to`. Points, not squares:
`mesh(sheet.wide - 1, cloth_now(sheet), ...)`. `sheet.freed`: the second when the last peg gave (1e9: never).

## What goes wrong
- **It goes through a post or through another cloth.** It lies against the ground and `walls` only, and not against itself.
- **All is slow.** `cloth_run` only in a `let` at the top, never in `world`. Each shot begins anew.

## What it costs
About 400 triangles for a cloth. The example: 1,800 triangles. Once a shot, on an i7-4790: four pieces of washing and a flag through
8 s, 1.5 s with the start of the program.
