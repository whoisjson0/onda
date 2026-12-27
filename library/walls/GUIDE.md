# walls: the house of a film said once, for all that falls on it, lies against it or stays dry in it

```onda
use walls
let hut_walls = house_walls((0, height(0, 0), 0), wide: 8, deep: 6, high: 4.6, roof: 2.4)
fn ball_way(x, from: float) -> [vec3] {               // drops on the roof, rolls down, falls off the eaves: 120 places a second
  var p = (x, hut_walls[0].centre.y + 9, -.9); var v = (0, 0, 0) * 1.0; var all = [p]
  for i in 0..960 {
    if i > from * 120 { v.y -= .082 }; let q = p + v / 120; var o = out_of_walls(q, hut_walls, .6); o.y = max(o.y, height(o.x, o.z) + .6)
    if len(o - q) > 1e-6 { let n = norm(o - q); v -= n * (1.4 * min(dot(v, n), 0)) }; p = o; all += [p]
  }
  return all
}
let balls = [ball_way(-3 + 1.2 * i, 2 + .3 * i) for i in 0..6]
shot "The roof" 8s {
  let hill = height(0, 0); camera = Camera(from: (-8, hill + 8, -13), to: (.4, hill + 4.2, -2), angle: 46°); sun = (-.6, .45, -.5)
  world { for way, i in balls { let p = way[int(t * 120)]; lump(p, .6, Ball(id: i)) } }
}
material Ball 61 { ink = leaf; traits = [.nearsize, .casts, .local, .soft] }
```

| | |
| --- | --- |
| `Wall(centre, half, turn, axis, gable: 0)` | a box that stands still: its middle, half its size, turned as `place` turns. `gable`: metres that a gable stands up on it, its ridge along x |
| `house_walls(foot, wide: 8, deep: 6, high: 3, roof: 2.4, turn: 0, over: .5)` | a house with a gable roof, three boxes: the house, the roof towards -z, the other side; the ridge along `wide`; `roof` metres from the walls up to the ridge, `over` the eaves. The attic belongs to the house, as its `gable`; draw that yourself if one looks at it from the side |
| `in_walls(p, walls, by: 0)` | is p in one of them, or less than `by` metres off? For `dry:` of `rain` |
| `out_of_walls(p, walls, by: .1)` | p, put out through the nearest face, `by` metres off all of them |

`bodies`, `cloth` and `trees` take the list as `walls:`. A crate that slides off the roof, and the house drawn from its walls:

```onda
use bodies
let house = house_walls((0, 0, 9), turn: 20°) + [Wall((6, .5, 9), (1, .5, 1))]            // and a step beside it
let crate = bodies_run((-1, 12, 8), walls: house, rub: .3)
world { for w in house { place (w.centre, turn: w.turn, axis: w.axis) { box((0, 0, 0), w.half, Wood()) } } }
```

- **The film has a material `Wall`.** Then `use walls(Wall: Block)`, and write `Block(...)` for these.
- **It goes through.** What moves more than half a wall's thickness in one step: thicker walls, or smaller steps.

No triangles of its own: numbers only. A place is tried against three walls in well under a microsecond.
