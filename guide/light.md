# light: the sun, the shades, and times of day that run into each other

This takes the place of the `shot` in a new film: noon, evening and night in 12 s.

```onda shot
look dusk {
  grass    1 .70 .30 | .56 .42 .44 | .20 .20 .48  // lit | half | shade: shades go to blue, never to grey
  heath    1 .62 .30 | .70 .36 .42 | .28 .18 .48
  trail    1 .80 .54 | .82 .52 .54 | .42 .28 .58
  leaf   .84 .54 .26 | .28 .32 .44 | .13 .14 .42
  stone    1 .68 .44 | .70 .38 .50 | .30 .20 .50
  wall     1 .46 .22 | .68 .22 .32 | .30 .12 .42
  smoke    1 .88 .72 | .98 .62 .60 | .54 .40 .72
  sky      1 .84 .44 | 1 .70 .40 | .98 .54 .44 | .84 .44 .56 | .58 .40 .70 | .36 .34 .70 | .22 .26 .62
  sun      1 .93 .62; haze .96 .58 .50; under .94 .28 .30
}
look night {
  grass  .28 .42 .66 | .14 .25 .52 | .06 .11 .34
  heath  .34 .38 .68 | .18 .20 .52 | .08 .08 .34
  trail  .50 .54 .84 | .28 .30 .64 | .14 .14 .44
  leaf   .20 .36 .60 | .09 .19 .46 | .05 .08 .30
  stone  .42 .46 .78 | .24 .25 .60 | .12 .12 .40
  wall   .44 .34 .66 | .24 .16 .48 | .11 .08 .32
  smoke  .60 .66 .96 | .34 .38 .74 | .18 .20 .52
  sky    .30 .40 .76 | .23 .32 .70 | .17 .25 .62 | .12 .18 .54 | .09 .13 .46 | .06 .09 .38 | .04 .06 .30
  sun      1 .96 .84; haze .22 .30 .66; under .12 .34 .62
}
let looks = [day, day, dusk, night, night]        // at the hours 0 1 2 3 4
shot "From noon to night" 12s {
  let hour = t / 3; let i = min(int(hour), 3)
  look = mix(looks[i], looks[i + 1], smooth(0, 1, hour - i))
  // the way to the light. Between 2 and 3 it is under the horizon: there the sun becomes the moon
  sun = keys(hour, [(0, (-.6, .7, -.5)), (1, (-.8, .4, -.2)), (2, (-.9, .12, .5)), (2.4, (-.8, -.1, .6)),
    (2.45, (.5, -.1, .8)), (3, (.5, .18, .8)), (4, (.4, .3, .8))])
  sun_size = hour < 2.4 ? .05 : .035
  stars = smooth(2.2, 3, hour); clouds = true; shadow_size = 90
  camera = Camera(from: (-26 ~> -16, height(0, 0) + 9, -48), to: (0, height(0, 0) + 6, 0))
}
```

**Settings**
- `sun` points **to** the light: `(-.6, .45, -.5)` is from the left, half high, behind a camera that looks towards +z.
  With +z the light comes from ahead: silhouettes, and the disc is in the picture. Straight from behind all is flat.
- Height decides the mood: `y` .7 noon, .3 afternoon, .1 long shadows. Flat ground is lit only as far as the sun is
  high: under a low one set `lit_from = .1; half_from = .02`, or the land is all shade.
- The sky is half of the light: `use cloudy(.5)` (`onda add cumulus`) for a fair day, all covered for rain and storm.
- One film with several looks: each shot says `look = day`. `rest from day` takes over the rows that you do not give.
- `sky`, `haze`, `sun_colour`, `cloud_light`, `cloud_dark` can be set by a shot, over the look, and may lean on time.
- `sky` has seven colours from the horizon to overhead: light and warm below, deep above. `haze` is near to the lowest.

**What goes wrong**
- *Evening turns grey.* Blue mixed with orange is grey. Put a look in violet or rose between the two.
- *A wall changes its colour in one picture.* The sun passes the limit of a tone. `blended`: `onda guide instead`.
- *The shadows jump.* The sun goes from one side to the other while it is up. Change sides below the horizon.
- *No shadow under what moves.* It needs `.casts`, and to stand within `shadow_size` metres of `shadow_at`.
- *A wood or a gorge is one dark patch.* Shade is a single tone: let the paint make light from `spot.n.y`.
