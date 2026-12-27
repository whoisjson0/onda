# one-take: a long way without a cut, from far to very near

```onda film
film "One take" { powder_ink = snow; haze_range = Haze(near: 200, far: 2600, most: .85) }
ink grass, leaf, stone, wall, snow
look day {
  grass .74 .82 .34 | .34 .62 .40 | .12 .32 .52
  leaf  .42 .70 .30 | .12 .48 .42 | .08 .20 .46
  stone   1 .84 .64 | .72 .54 .66 | .38 .30 .62
  wall    1 .50 .28 | .82 .28 .34 | .42 .16 .50
  snow    1   1 .95 | .86 .88   1 | .58 .62 .96
  sky     1 .92 .70 | .92 .90 .82 | .66 .85 .92 | .46 .76 .95 | .30 .64 .93 | .18 .53 .90 | .10 .42 .85
  sun     1 .97 .80; haze .66 .80 .96; under 1 .60 .34
}
ground {
  fn height(x, z: float) -> float =
    60 * noise(x / 260, z / 260, 1) * smooth(20, 200, hypot(x, z)) + 420 * smooth(600, 2200, z) * noise(x / 500, z / 500, 2)
}
scenery {
  for c in cells(14, reach: 1400, seed: 1) {
    if noise(c.x / 110, c.z / 110, 3) < .5 || c.near < 12 || hypot(c.x, c.z) < 30 { continue }
    tree((c.x, height(c.x, c.z) - .5, c.z), 7 + 6 * rnd(c.a, c.b, 1), Tree(id: c.a * 7 + c.b & 255), seed: c.a)
  }
  let foot = (0, height(0, 0) - 1, 0)
  revolve(foot, [(4, 0), (3.2, 15), (3.2, 15), (4, 15.6), (4, 15.6), (4, 17.5), (4, 17.5), (0, 24)], Tower(id: 1))
  box(foot + (0, 9, -3.4), (.8, 1.2, .3), Window(id: 2))
}
material Ground 1 { haze = .999; ink = grass; traits = [.soft, .lifts]; gap = .2 }  // .lifts and .999: on every material
material Tree   2 { haze = .999; ink = leaf; traits = [.soft, .lifts] }
material Tower  3 { haze = .999; ink = stone; traits = [.soft, .lifts, .local] }
material Window 4 { haze = .999; traits = [.lifts]; glow = true; paint = rgb(1, .86, .46) }
// the whole way in one table; stops (second, (x, y, z)). Two tables: where the camera is, where it looks
let way = [(0, (-420, 260, -900)), (4, (-120, 95, -260)), (7, (14, 15, -46)), (9, (1.5, 10, -13)), (10, (1.5, 10, -12))]
let aim = [(0, (0, 40, 0)), (4, (0, 20, 0)), (7, (0, 10, 0)), (10, (0, 8, 0))]
shot "One take" 10s {
  camera = Camera(from: keys(t, way), to: keys(t, aim), angle: 42°)
  sun = (-.6, .45, -.5); clouds = true; shadow_size = 60; shadow_at = (0, 10, 0)
}
```

**Longer than a kilometre or a minute.** What is not needed on the whole way is switched, and nobody may see it: a thing
stands from the moment when its place is hidden or out of the picture, not from when it is needed.

```onda more
let early = 0.0                                                    // .2 only for the check, below
fn from_on(second: float) -> bool = t + early >= second            // every switch of the film asks this
fn sunlit(i: Ink) -> colour {                     // shadows count only near shadow_at, here to 60 m; the edge is ragged
  let near = hypot(spot.p.x, spot.p.z) < 60 * (.86 + .1 * spot.luck)
  let l = spot.shadow && near ? -1 : spot.light + .1 * spot.luck; return l > .36 ? i.lit : l > .06 ? i.half : i.shade
}
let far = from_on(9) ? 8.0 : 1.0                                   // so many times as far away, and as large
fn from_eye(p: vec3) -> vec3 = cam.o + far * (p - cam.o)
material Barn 5 { haze = .999; ink = wall; traits = [.lifts]; paint = sunlit(wall) }
material Drop 6 { haze = .999; ink = snow; traits = [.lifts, .soft, .local] }
world {
  if from_on(8.9) { box((0, height(0, 60) + 4, 60), (6, 4, 5), Barn(id: 1)) }      // the tower hides its place since 8.65
  lump(from_eye((2.2, 10.1, -10.8)), far * .02, Drop())                            // 2 cm, two metres before the lens
}
```

The check: `onda compare --keep`, then `early = .2`, then `onda compare 0:06-0:10`. Where it finds a difference, a switch
shows. With 8.6 for the barn it said `different: 0:08.42-0:08.62`. The river film had 361 such places; about twenty showed.

**Settings**
- Without `.lifts` strokes are sized once, for the closest moment: far off they are dust, and near by giant if the
  camera went on. With it they keep their size in the picture; they grow finer in steps on the way.
- The camera in one table for the whole take: at each stop one moment that would be a good picture by itself. Look at the
  sheet, then at `--every 6` of the quick parts. In a shot of five minutes the sheet takes ten: ask for stretches.
- Speed: near the ground everything seems quicker. A third of the distance left for each 2 s feels even.
- It may be cut into `shot`s in a row with the same `take = 1`: scenery, ground and `inside` are the same in all, and
  everything goes by `shot.start + t` instead of `t`. Then `onda render 3` draws only one part.
- What happens on the way (day to night, a door that opens) goes by the same seconds: one more table.

**What goes wrong**
- *One material shimmers or looks like brush hair.* It is the one without `.lifts`.
- *Colours wander over the land.* A paint goes by `spot.dist`; with `.lifts` that is the distance now. Use the place.
- *The camera stops at each table entry.* Two equal values rest there; else it glides through. At the end it rests:
  `ends: .running`.
- *It flies through a hill or a tree.* `c.near` in `cells`, and for the land:
  `onda ask "cam.o.y - height(cam.o.x, cam.o.z)" 0:00-0:30`.
- *Things far off appear late or leap.* What is in sight is there from the start, small and pale; the rest by `from_on`.
- *A whole ridge changes its colour at once.* Haze comes in seven steps; with `haze = .999` and `.lifts` it has none.
- *A shadow ends in a straight line on the land.* Far shadows reach 900 m from the middle of the way: `sunlit`.
- *Small things tremble or have stairs far from the middle of the world.* 4 km out, places go in steps of half a
  millimetre: `from_eye`. The picture is the same but for a few strokes. Nothing may stand between: it would hide it now.
