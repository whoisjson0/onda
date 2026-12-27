# night: moon, stars, lit windows, and a lamp that throws light on the ground

This takes the place of the `shot` in a new film.

```onda shot
look night {
  grass  .28 .42 .66 | .14 .25 .52 | .06 .11 .34  // lit is what the moon reaches: blue, never white or black
  heath  .34 .38 .68 | .18 .20 .52 | .08 .08 .34
  trail  .50 .54 .84 | .28 .30 .64 | .14 .14 .44
  leaf   .20 .36 .60 | .09 .19 .46 | .05 .08 .30
  stone  .42 .46 .78 | .24 .25 .60 | .12 .12 .40
  wall   .44 .34 .66 | .24 .16 .48 | .11 .08 .32
  smoke  .60 .66 .96 | .34 .38 .74 | .18 .20 .52
  sky    .30 .40 .76 | .23 .32 .70 | .17 .25 .62 | .12 .18 .54 | .09 .13 .46 | .06 .09 .38 | .04 .06 .30
  sun      1 .96 .84; haze .22 .30 .66; under .12 .34 .62
}
let lamp = (-6, height(-6, -9) + 4.2, -9)
dial burning: float = 0                           // 0 to 1; a shot may let it flicker
let warm = [rgb(1, .86, .46), rgb(.94, .62, .28), rgb(.56, .34, .34)]  // near the lamp, farther, at the edge
light(c) {                                        // every painted colour comes by here
  let way = lamp - spot.p; let far = len(way)
  let facing = .35 + .65 * max(dot(spot.n, way) / far, 0)              // what turns away gets less
  let lamplight = .5 + spot.luck > burning ? 0 : facing * smooth(17, 2, far)  // it goes out stroke by stroke
  let k = lamplight + .10 * spot.luck                                  // luck: a ragged edge
  if spot.mat == Window || spot.mat == Bulb || k < .12 { return c }
  return mix(c, k > .62 ? warm[0] : k > .32 ? warm[1] : warm[2], .75)
}
material Post 40 { ink = stone; traits = [.casts] }
material Bulb 41 { glow = burning > .3; paint = mix(stone.shade, rgb(1, .95, .72), burning) }
shot "Night" 6s {
  look = night
  sun = (.3, .2, .8); sun_size = .035            // the disc of the sun is the moon
  stars = 1; clouds = true; shadow_size = 60
  burning = smooth(1, 1.3, t) * (t > 1.5 && t < 1.6 ? .3 : 1)
  flare = Flare(p: lamp, core: rgb(1, .97, .82), warm: rgb(1, .72, .36), size: .22 * burning)
  camera = Camera(from: (-22 ~> -16, height(0, 0) + 5, -40), to: (-1, height(0, 0) + 4, 0))
  world {
    box(lamp - (0, 2.3, 0), (.14, 2, .14), Post(grain: .y, id: 1)); lump(lamp, .42, Bulb(id: 2))
  }
}
```

**Settings**
- One light of its own is `sun`; every other one is made in `light(c)`, as above. Several lamps: `lamplight` is the
  largest of a list, `max([lit_by(l) for l in lamps])`. A film has one `light` block.
- The windows are a material with `glow = true`: no haze, no shade. To light them one by one give the material a
  value: `material Pane 42 (on: float) { glow = t > on; paint = t > on ? rgb(1, .86, .42) : wall.shade }`.
- A lit window throws light, too, never lighter than itself: with `let pane = (1.6, height(0, 0) + 2.3, -3.2)` in `k`
  put `max(lamplight, smooth(12, 1, len(pane - spot.p)) * max(dot(spot.n, norm(pane - spot.p)), 0))` for `lamplight`.
- Lightning for .12 s behind a thing that falls shows the fall better than any light on it.
- `flare` is one star of light: .1 a lantern, .3 a lamp, 1 the sun in the lens.
- A beam through the air, lightning, rain: `onda add` lists what is ready. All three in one shot: `onda guide together`.

**What goes wrong**
- *All is one dark blue.* Put the moon to the side or ahead, so edges are lit, and keep `lit` well above `half`.
- *The lamp looks dull.* It must be the lightest thing in the picture: mix what it lights towards its colour, not add.
- *Its light turns brown as it goes out.* Take strokes away, as here, instead of making all of them weaker.
- *The lamp lights through walls.* `light` knows no shadow of its own. Leave out what lies behind: `spot.p.z > 3`.
- *The light ends in a clean circle.* Some `spot.luck` in the distance, two or three steps instead of one.
- *Far windows shine as if they were near.* What glows gets no haze. Mix it in: `mix(c, haze, spot.haze * .5)`.
