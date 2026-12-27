# bodies: things with weight that fall, tip, roll, hang, tear off, fly in the wind, strike and break

For stiff things only: cloth is `cloth`. Say the thing in a `let` at the top; hang your own drawing on its pose. `BodiesWood()` is
wood for it (ink `bodies_wood`). Needs `wind`, `walls`.

```onda
use bodies
let crate_at = (-13, height(-13, -14), -14)
let thrown = bodies_run(crate_at + (-5.2, 5, 0), half: (.8, .8, .8), turn: 25°, way: (4.6, 0, 0), spin: (0, 0, -2), from: 2.9)
let tall = bodies_run(crate_at + (0, 1.7, 0), half: (.6, 1.7, .6), heavy: 200, from: 3.5, others: [thrown])
shot "It tips" 8s {                                   // it comes flying and strikes the tall one before 4 s
  camera = Camera(from: crate_at + (1, 3, -13), to: crate_at + (0, 1.8, 0), angle: 46°); sun = (-.6, .45, -.5)
  world {
    let a = bodies_now(thrown); place (a.p, turn: a.turn, axis: a.axis) { box((0, 0, 0), (.8, .8, .8), BodiesWood(id: 1)) }
    let b = bodies_now(tall); place (b.p, turn: b.turn, axis: b.axis) { box((0, 0, 0), (.6, 1.7, .6), BodiesWood(id: 2)) }
  }
}
```

| Setting | Without it | What it does, useful values |
| --- | --- | --- |
| `centre` (first, no name needed) | must be given | the middle of the body at the start. Your drawing lies round (0, 0, 0) |
| `half`, `shape` | (.5, .5, .5), `.box` | half its width, height, depth. `.barrel`, along its y: radius, half its length, radius; `.ball`: radius |
| `heavy` | 600 | kilograms a cubic metre: straw 60, wood 600, tiles 900, stone 2500. Something hollow: its weight by its size |
| `turn`, `axis` | 0, z | how it stands at the start. A slab .6 thick and 4 high tips by itself beyond 8.5° |
| `way`, `spin` | 0 | metres and radians a second at the start |
| `from` | 0 | until this second it stands still |
| `nail` | 0 | it stands still until the wind at its place blows this hard, metres a second. At 2 m it blows .75 of what `wind` says |
| `pins` | none | places on the body, from its centre, that hang on the world. One: a lamp; two: a sign, a door |
| `lets_go`, `strong` | never | the pins give at this second, or when they hold so many times its weight: 4 weak, 10 strong |
| `bounce`, `rub`, `airy` | .25, .6, 1 | a ball .7, stone .05; ice .1; the share of the wind it feels, 0 in a room |
| `walls` | none | what it strikes: `[Wall((1, 1.4, 9), (4, 1.4, 2), turn: 30°)]`, `house_walls(foot)`, see `walls` |
| `others` | none | bodies worked out before this one: it strikes them, they do not feel it. So the heavy one comes first |
| `water` | none | how high it stands: `sea_height` of `sea`, or `fn pond(x, z, time: float) -> float = 2`. Under 1000 kg it floats |

Tiles that a front takes off a roof; a door on its hinges. An oak that falls on a house: page of `trees`.

```onda
let tiles = [bodies_run(tile_at(i), half: (.29, .015, .29), heavy: 900, turn: house[1].turn, axis: house[1].axis,
  nail: 13 + 8 * rnd(i, 1, 3), walls: house) for i in 0..48]
let door = bodies_run((1.5, 1.1, -2.5), half: (.5, 1, .04), pins: [(-.5, -.9, 0), (-.5, .9, 0)], airy: 1.5)
```
What is drawing only, a sail, a flag, strikes nothing: `out_of_walls(p, house, .3)` puts a place out of the walls, .3 m off.
A blow, and breaking: `crate.hits` holds time, place and speed of every blow over .8 m/s; `bodies_blow(crate, 4)` is the
first of at least 4 m/s (its time is 1e9 if there is none). Use it for dust and `shake`, and for `splash` where it fell into the water.
`crate.from`, `sign.freed`: when it started, when its pins gave. `bodies_then(b, time)`: another moment.
```onda
let crate = bodies_run((-3, 9, -6), half: (1, .6, .4), turn: 30°); let blow = bodies_blow(crate, 4)
let bits = bodies_broken(crate, blow.time, nx: 5, ny: 3, nz: 1, apart: 2.5)               // each is a box of half / (5, 3, 1)
world { for b, i in (t < blow.time ? [crate] : bits) {
  let o = bodies_now(b); place (o.p, turn: o.turn, axis: o.axis) { box((0, 0, 0), b.half, BodiesWood(id: i)) } } }
```

## What goes wrong
- **It does not lift in the wind.** It is too heavy: 26 m/s lifts what lies flat up to about 35 kg a square metre. Make it thinner.
- **It goes through another.** Name that in `others`; two cannot push each other both ways. Walls: at least .3 thick.
- **All is slow.** Only in a `let` at the top, never in `world`; hand it nothing that leans on `t`. Each shot begins anew.

## What it costs
No triangles of its own. The whole way is worked out once a shot: 75 bodies through 8 s, .8 s on an i7-4790. Your drawing costs what it costs.
