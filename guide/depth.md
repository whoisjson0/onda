# depth: near, middle, far: haze, layers, and something close to the lens

This takes the place of the `shot` in a new film.

```onda shot
shot "Depth" 6s {
  let hill = height(0, 0)
  camera = Camera(from: (-30 ~> -20, hill + 9, -58), to: (12, hill + 3, 30), angle: 44°)
  fog = Haze(near: 60, far: 1100, most: .92)      // begins 60 m away, is full at 1100 m, takes 92 of 100 there
  haze = rgb(.80, .80, .94)
  sun = (-.8, .35, .35); clouds = true; shadow_size = 90               // from the side and a little from ahead
  scenery { tree((-33, height(-33, -38) - 1, -38), 22, Tree(id: 900), seed: 5) }       // near, dark, cut off by the edge
}
```


**The three layers.** Near: dark, large, cut off by the edge, never before the subject. Middle: the subject, with the
strongest contrast of the picture. Far: two or three ridges, each paler and nearer to the sky's colour.

**Settings**
- `film { haze_range = Haze(near:, far:, most:) }` for all shots, `fog = Haze(...)` for one. `near` just behind the subject,
  `far` where the last ridge stands. `most` .6 a clear day, .9 mist, 1 it vanishes.

| The subject is | near | far |
| --- | --- | --- |
| a room, a table | 8 | 60 |
| a hut, a boat | 40 to 150 | 900 to 1700 |
| a valley, a coast | 300 | 5000 |

- `haze` in the look is close to the lowest colour of the sky, a little darker. It decides how large the world seems.
- A camera that goes sideways shows depth better than one that goes forward: near things pass quickly.
- Mist in a valley: few `powder`, 10 to 20 m wide, far apart, `density` .2 to .4, low over `height(x, z)`.

**What goes wrong**
- *Everything looks equally near.* `near` of the haze lies behind all there is: the numbers above are metres.
- *The subject is pale, too.* `near` is too small: at least the distance of the camera.
- *Grass before the lens becomes white or huge leaves.* `Pen(most: 12)` holds the width; stay 3 m away.
- *Lamps and windows far off are too bright.* `glow` gets no haze: `mix(c, haze, spot.haze * .5)`.
- *Ridges run into each other.* Less height between them, more haze, or light from the side.
