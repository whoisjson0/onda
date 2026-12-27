# loop: a shot that ends where it began, without a seam

This takes the place of all in a new film but its colours and materials.

```onda land
let now = t % shot.length                         // at the end it is exactly 0 again
let round = 360° * now / shot.length              // once round in the shot
ground {
  fn height(x, z: float) -> float =
    40 * noise(x / 190, z / 190, 5) + 260 * smooth(400, 1700, z) * noise(x / 400, z / 400, 8)
}
let outline = [(.6, 0), (1.2, 1.2), (3.8, 5.5), (5.6, 8.6), (6.8, 11.6), (7.2, 14), (6.9, 16.4), (5.6, 18.8),
  (3.4, 20.4), (0, 21)]
thing balloon(p: vec3, warm: Ink, id: int) {      // rises and sinks once, leans twice as often
  place (p + (0, 2.5 * sin(round + 70° * id), 0), turn: 3° * sin(2 * round + 50° * id), axis: (0, 0, 1)) {
    revolve((0, 0, 0), outline, Silk(warm, id: id), sides: 40)
    box((0, -4.2, 0), (.9, .8, .9), Hut(grain: .y, id: id))
    for x in [-.7, .7] { for z in [-.7, .7] { line((x, -3.5, z), (x, 1.2, z), .09, wall.shade) } }
  }
}
material Silk 40 (warm: Ink) {
  let side = atan2(spot.local.z, spot.local.x) / 360° * 16
  ink = wall; traits = [.soft, .casts, .local]; paint = side % 2 < 1 ? warm[spot.tone] : smoke[spot.tone]
}
scenery {
  for c in cells(12, reach: 900, seed: 3) {
    if noise(c.x / 90, c.z / 90, 4) < .58 || c.near < 30 { continue }
    tree((c.x, height(c.x, c.z) - .5, c.z), 6 + 6 * rnd(c.a, c.b, 1), Tree(id: c.a * 7 + c.b & 255), seed: c.a)
  }
}
world {
  balloon((0, 50, 0), wall, 1); balloon((70, 64, 150), leaf, 2); balloon((-120, 82, 300), wall, 3)
  for i in 0..24 {                                // puffs: each lives 5 s, a whole part of the 10 s
    let k = (now / 5 + i / 24.0) % 1; let z = 60.0 + 9 * i
    powder((20 * k - 60, height(-60, z) + 4 + 5 * k, z), 2 + 5 * k, .5 * smooth(0, .3, k) * (1 - k), i, k)
  }
}
shot "Up early" 10s {
  camera = Camera(from: (22 * sin(round), 54, -56), to: (9, 56, 0), angle: 44°)
  sun = (-.8, .42, -.35); shadow_size = 120
  clouds = true; cloud_drift = 5° * sin(round)    // to and fro; a whole turn, 360° * shot.u, only over 30 s and more
}
```

Then `onda gif 1` makes the GIF and says whether one sees its seam, and `onda sheet 1` shows the way there.

**Settings**
- Everything goes by `round` a whole number of times: `sin(round)`, `cos(3 * round + i)`. A wheel with 6 equal spokes may
  also end a sixth of a turn further.
- What rises, falls or passes by: `k = (now / life + i / many) % 1`, `shot.length` a whole multiple of `life`, invisible at
  `k` 0 and 1.
- Stops: `keys(now, [(0, 2), (4, 5)], every: 10)`: from the last back to the first.
- Chance that comes round again: `wander(2 * cos(round) + 9 * i, 1)` instead of `wander(t, 1)`.
- The length is a whole number of pictures: 10 s at 24 a second is 240.

**What goes wrong**
- *It stands still for a moment at the seam.* The last picture is the first: `t / (10 - 1 / 24.0)`. Divide by the length.
- *A leap at the seam.* Something goes by `t` alone. `onda explain NAME` says what leans on `t`; look at `sin(t * 7)`,
  `~>`, `wander(t, ...)`. `%` of a wrong length does the same.
- *Nearly the same, not quite.* `sin(360°)` is not exactly 0: let all go by `now`, not by `t`.
- *One sees that it repeats.* All swing in the same step: give each its own start, and some 2 or 3 times round.
