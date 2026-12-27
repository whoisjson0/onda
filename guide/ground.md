# ground: hills, a shore, a road, the edge of a cliff, a strewn wood

This takes the place of all in a new film but its colours and materials.

```onda land
fn road_x(z: float) -> float = 14 * sin(z / 38) - 6                    // where the road runs, towards +z
fn cliff_x(z: float) -> float =                   // where the edge runs; behind z 200 the coast falls back
  -34 + 24 * (noise(z / 45, 1, 4) - .5) + 8 * (noise(z / 13, 1, 5) - .5) - 900 * smooth(200, 700, z)
fn meadow(x, z: float) -> float =                 // large, middle and small hills; far away mountains
  26 + 16 * (noise(x / 170, z / 170, 1) - .5) + 3 * (noise(x / 40, z / 40, 2) - .5)
    + 380 * smooth(400, 1500, z) * noise(x / 330, z / 330, 3)
ground {
  bed = 2.2                                       // half the road: there the strokes run along it
  fn path_x(z: float) -> float = road_x(z)
  fn path_y(z: float) -> float = meadow(road_x(z), z)
  fn height(x, z: float) -> float {
    let off = abs(x - road_x(z))                  // the road is level across, and the land comes to it softly
    let land = mix(meadow(road_x(z), z), meadow(x, z), smooth(3, 14, off))
    return mix(-6, land, smooth(0, 6, x - cliff_x(z)))               // behind the face: down to the shore
  }
  fn kind(p, n: vec3) -> Ink {                    // asked once for each shot: may not lean on time
    if abs(p.x - road_x(p.z)) < 2.2 + .5 * noise(p.z / 3, p.x, 6) { return trail }
    if p.y < 2 { return trail }                   // sand
    if n.y < .8 { return stone }                  // too steep for grass
    return noise(p.x / 40, p.z / 55, 7) > .62 ? heath : grass
  }
  fn lie(here: Ink) -> Lie = here in [grass, heath] ? Lie(tuft: true, length: 1.7) : Lie()
}
fn face(row, column: int) -> vec3 {               // the cliff itself: a skin before the slope of the land
  let z = -90 + 2.0 * column; let k = min(row / 18.0, 1); let x = cliff_x(z) + (row > 18 ? 7 : 0)
  let y = height(cliff_x(z) + 7, z) + .2
  let rib = 13 * abs(noise(z / 9, k * 1.5, 8) - .5) + 3 * floor(5 * noise(z / 6, k * 6, 9)) / 5.0     // metres out
  return (x - 7 * (1 - k) - rib * smooth(1, .85, k), row > 18 ? y : mix(-6, y, k), z)
}
fn layers() -> colour {                           // grass on its rim, dark bands across the rock
  if spot.n.y > .8 { return grass[spot.tone] }
  let band = noise(spot.p.y / 2.5 + spot.p.z / 40, spot.p.z / 25, 10) > .58
  return stone[band ? darker(spot.tone) : spot.tone]
}
scenery {
  skin(19, 160, face, Cliff(id: 1))
  for c in cells(11, reach: 900, seed: 3) {       // one place in each square of 11 m along the camera's way
    let wood = noise(c.x / 80, c.z / 80, 8) > .5; let off = abs(c.x - road_x(c.z))
    if !wood || off < 8 || c.near < 14 || c.x < cliff_x(c.z) + 6 { continue }
    let y = height(c.x, c.z); if ground_normal(c.x, c.z, 3).y < .85 { continue }
    tree((c.x, y - .5, c.z), 6 + 7 * rnd(c.a, c.b, 1), Tree(id: c.a * 7 + c.b & 255), seed: c.a + c.b)
  }
}
material Cliff 40 { ink = stone; traits = [.facets, .nocrease]; along = (0, 1, 0); across = (0, 0, 1); paint = layers() }
shot "Along the edge" 6s {
  camera = Camera(from: (-96 ~> -74, 11 ~> 34, -62 ~> -52), to: (-24, 14 ~> 20, 24), angle: 48°)
  sun = (-.05, .5, -.8); clouds = true
}
```

**What squares of 3 m can and cannot do.** Hills, banks, dunes, a bed for a river: yes. What is narrower than 6 m is lost
or trembles: furrows, steps, kerbs, moss are `lump`, `ribbon`, `skin`, or a colour in `kind`. A steep slope is smooth and
its foot ragged: put a `skin` before it (or `onda add`). Far away the squares grow.

**Settings**
- `noise(x / 170, z / 170, 1)`: one bump in 170 m, from 0 to 1, around .5. Three sizes, each a fifth as high as the last.
- Hills of 16 m keep the wide view free, mountains from 400 m on. Flat round the subject: `smooth(10, 60, hypot(x, z))`.
- `bed` and the path give strokes along a road or river; it runs towards +z only. Any other way is a `ribbon`.
- In the bed lie no marks, the small dabs all over the land. So it also switches them off for a stretch where they break
  up fields or cost time: `onda guide speed` has the code.
- `cells(size, reach:, seed:)`: one place in each square. Leave out by `noise` (groups), by `near` (the lens), by slope.

**What goes wrong**
- *Things hover or sink.* `y = height(x, z)`, and their foot .5 m below it.
- *Marks stand out of a steep slope like spikes.* Short ones there: `Lie(length: .2, plain: true)` in `lie`.
- *Light shines through beside a `hole`.* Squares of two sizes meet there. Leave a square out only where what covers it
  reaches one square further on all sides.
- *A bank has teeth where water or a mesh cuts the land at a flat angle.* Let it go under and paint its edge, by the
  distance to the shore, not by where the two meet.
- *Snow should melt, a tide rise.* `kind` is asked once a shot: `paint` in the material `Ground` may lean on time.
- *The far land flickers.* `plain = hypot(spot.p.x, spot.p.z) > 1500` in the material `Ground`.
