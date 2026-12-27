# shapes: things of your own that stand, turn and carry each other

```onda hut
fn ring(r: float, n: int) -> [vec2] = [(cos(360° * i / n), sin(360° * i / n)) * r for i in 0..n]
let spokes = [[p * .27 + (cos(60° * k), sin(60° * k)) * .62 for p in ring(1, 10)] for k in 0..6]
thing wheel(id: int) {                            // round its own (0, 0, 0): radius 1.1, axle along z
  plate((0, 0, 0), ring(1.1, 40), -.1, .1, Wheel(id: id), Wheel(id: id + 1), bevel: .03, holes: spokes,
    axis: (0, 0, 1))
}
thing cart(gone: float, id: int) {                // (0, 0, 0) is on the ground under its middle; it goes to +x
  box((0, 1.7, 0), (2.4, .5, 1.1), Cart(grain: .x, id: id))
  for x in [-1.5, 1.5] { for z in [-1.4, 1.4] {
    place ((x, 1.1, z), turn: -gone / 1.1, axis: (0, 0, 1)) { wheel(id + 2) }        // metres / radius: it rolls
  } }
  for i in 0..5 { lump((-1.6 + .8 * i, 2.5, .3 * (i % 2)), .55, Load(id: id + 4 + i), rough: .3, seed: i) }
}
thing tower(id: int) {                            // pairs (radius, height); a pair written twice makes an edge
  revolve((0, 0, 0), [(3, -2), (2.4, 9), (2.4, 9), (3, 9.6), (3, 9.6), (3, 11), (3, 11), (0, 11)], Tower(id: id))
  revolve((0, 11, 0), [(3.3, 0), (0, 4.5)], Cap(id: id))
}
material Wheel 40 { ink = trail; traits = [.casts, .local, .nearsize] }
material Cart  41 { ink = wall;  traits = [.casts, .nearsize] }
material Load  42 { ink = heath; traits = [.casts, .soft, .local, .nearsize] }
material Cap   44 { ink = wall }
material Tower 43 {                               // stripes: the paint asks for the place on the thing
  ink = stone; paint = spot.local.y > 9 || spot.local.y % 4 < 2 ? smoke[spot.tone] : wall[spot.tone]
}
shot "Bodies" 5s {
  let x = -14 -> 6
  camera = Camera(from: (4, height(4, -44) + 6, -46), to: (3, height(0, -16) + 4, -14))
  sun = (-.6, .5, -.5); clouds = true; shadow_size = 50
  scenery { place ((14, height(14, -14), -14)) { tower(1) } }
  world {
    let slope = atan2(height(x + 1.5, -17) - height(x - 1.5, -17), 3)
    place ((x, height(x, -17), -17), turn: slope, axis: (0, 0, 1)) { cart(x, 10) }
  }
}
```

**Which shape for what** (sizes in metres; `box` and `slab` take half sizes)
- `box` upright, `slab` turned, `lump` ball or stone, `tree` fir, `line` rope, pole, blade of grass.
- `revolve`: an outline round an axis: tower, bottle, bell, balloon. `plate`: cut out of a board: wheel, sign, lever, leaf.
- `skin(rows, columns, point, part)`: any surface, a place for each row and column: sail, hull, cliff, wave.
  `ribbon(way, wide, part)`: road, river, flag. `quad`, `tri`: single faces.
- One body, not many balls: what lives or flows is one `skin` or `revolve`. Parts that touch must reach into each other.

**Placing**
- `place (p, turn: a, axis: d, size: k) { ... }`: first size, then turn, then p. A place may stand in a place.
- Without `axis` it turns round the upright, from z to x: `turn: atan2(way.x, way.z)` lets its z look along `way`.
  Round (0, 0, 1) from x to y, round (1, 0, 0) from y to z.
- `placed(p)` in a place says where p is in the world: there begins the smoke, there hangs the lamp.

**What goes wrong**
- *The strokes swim over a thing that moves.* Give its material `.local`; a `skin` needs `mark:` as well.
- *Neighbours look stamped.* Same `id`: give each its own, and leave room for the parts, `cart(x, 10)`, `cart(y, 30)`.
- *No shadow.* In `world` only materials with `.casts` throw one; in `scenery` all do.
- *Hard bands have run into each other.* `revolve` smooths between pairs: write the pair at the edge twice.
- *It hovers.* Stand it at `height(x, z)`, let its foot reach some metres into the ground.
