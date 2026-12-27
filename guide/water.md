# water: a sea with waves, foam at a rock, and a still lake that mirrors the land

This takes the place of all in a new film but its colours and materials.

```onda land
dial rough: float = 1                             // 1 a fresh breeze at sea, .3 a bay, 0 a still lake
fn wave(x, z, long, way: float) -> float =        // long: metres from crest to crest. Long ones run faster
  long / 45 * sin(360° * ((x * cos(way) + z * sin(way)) / long - t / (.8 * sqrt(long))))
fn water_height(x, z: float) -> float =           // four waves that never fall in step
  rough * (wave(x, z, 31, 250°) + wave(x, z, 19, 285°) + wave(x, z, 11, 230°) + wave(x, z, 6.3, 300°))
let mid = plan.mid - (0, 0, 40)                   // the net is fine near the camera and wide far off
fn water_at(row, column: int) -> vec3 {
  let far = 8 * pow(500, row / 130.0); let a = 70° * (column / 45.0 - 1)
  let x = mid.x + far * sin(a); let z = mid.z + far * cos(a)
  return (x, water_height(x, z) * smooth(900, 120, far), z)
}
fn mirrored(p, way: vec3) -> colour {             // a look that comes from p: does it meet land, or the sky?
  let to = boulder - p; let near = dot(to, way)   // the rock: how near does the look pass its middle?
  if near > 0 && len(to - way * near) < 7.5 { return stone.half }
  for k in 1..14 {
    let q = p + way * (4 * pow(1.7, k)); let land = height(q.x, q.z)
    if q.y < land { return mix(land > 120 ? stone.half : grass.shade, haze, .15 + .06 * k) }
  }
  return sky_at(way)
}
let boulder = (-14, 0, 34)
fn water_colour() -> colour {
  let p = spot.p; let look_ = norm(p - cam.o); let tilt = (.10 * rough + .012) * spot.luck
  let n = norm(spot.n + (tilt, 0, 3 * tilt)); let way = look_ - n * (2 * dot(look_, n))
  let deep = p.y - height(p.x, p.z); let off = hypot(p.x - boulder.x, p.z - boulder.z) - 8.6
  let edge = min(deep * 2.5, off) + 1.5 * noise(p.x / 3 + t * .6, p.z / 3, 5) - .8 * sin(360° * t / 4.5)
  if edge < .5 + rough + spot.luck { return smoke.lit }                // it washes to and fro
  let torn = noise(p.x / 6 - t * .4, p.z / 1.5, 6) + .5 * spot.luck
  if p.y > 1.0 && torn > .8 { return smoke.half }                     // on the highest crests
  let own = mix(sky[6], sky[4], smooth(-1, 1.6, p.y)) * rgb(.45, .72, .80)        // by the sky of the hour
  return mix(own, mirrored(p, norm((way.x, max(way.y, .02), way.z))), smooth(.45, .02, -look_.y))
}
material Water 40 { ink = grass; traits = [.local, .noedge, .nocrease]; gap = 0; nib = 11
  along = (1, 0, 0); across = (0, 0, 1); paint = water_colour() }
ground {
  fn height(x, z: float) -> float {
    let shore = x - 34 - .16 * z + 40 * (noise(z / 70, x / 90, 1) - .5)          // metres inland
    return -7 + 34 * smooth(-12, 90, shore) + 420 * smooth(500, 1700, z) * noise(x / 330, z / 330, 9)
  }
}
scenery {
  lump(boulder, 8, Rock(id: 1), squash: .9, rough: .6, seed: 3)
  for c in cells(12, reach: 500, seed: 2) {
    let y = height(c.x, c.z)
    if y > 5 && c.near > 25 && y < 60 { tree((c.x, y - .5, c.z), 6 + 7 * rnd(c.a, c.b, 1), Tree(id: c.a & 255)) }
  }
}
world { skin(130, 90, water_at, Water(id: 1), mark: water_mark) }
fn water_mark(row, column: int) -> vec3 { let p = water_at(row, column); return (p.x, 0, p.z) }
shot "The sea" 5s { camera = Camera(from: (-4 ~> 2, 5, -20), to: (4, 4, 40), angle: 46°)
  sun = (-.7, .5, -.3); clouds = true }
shot "The lake" 5s { camera = Camera(from: (-4 ~> 2, 5, -20), to: (4, 7, 40), angle: 46°)
  sun = (-.7, .4, -.3); clouds = true; rough = 0 }
```

**Settings.** `rough`: 1 the open sea, .3 a bay, 0 a lake. Long waves (`31`) make it large, short ones a puddle; divide
`long` by 30 for a storm. For a colour of its own add an ink `sea` and take `sea[...]` in place of `own`. The level is 0
here: for a tide add a dial to `water_height`. A brook or a fall that runs: manual, 2, "Water that runs".

**What goes wrong**
- *A blue floor.* It mirrors nothing: seen flat, water is nearly all sky and land, seen from above its own colour.
- *A straight line where it meets the rock.* No foam: `edge` needs the distance to whatever stands in the water.
- *The strokes swim.* `.local` and `mark:` hold them to their place in the world.
- *The mirror leaves something out.* `mirrored` knows only the land and the rock.
- **Cost:** 23,000 triangles, anew for each picture. A calm lake needs 20 rows.
