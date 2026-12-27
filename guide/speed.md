# speed: what a picture costs, and what the graphics chip wants

    onda still 3.5                                # its last line: how many triangles, how much memory
    onda check                                    # on a Mac: can the chip draw this film, and if not, why

```onda shot
thing bush(p: vec3, r: float, id: int) {          // as fine as it is large in the picture
  if !seen(p, r) { return }                       // outside the picture: nothing
  let size = r / max(to_camera(p).z, 1) * cam.zoom                     // its radius in pixels
  let fine = size > 40 ? 12 : size > 10 ? 8 : 5
  lump(p, r, Bush(id: id & 255), squash: .8, rough: .3, seed: id, around: fine, down: fine - 2)
}
let bushes = [(500 * rnd(i, 1, 1) - 250, 700 * rnd(i, 2, 1) - 30, 1.2 + 1.5 * rnd(i, 3, 1)) for i in 0..1500]
let hedge = [(b.x, height(b.x, b.y) + .5, b.y, b.z) for b in bushes if hypot(b.x, b.y) > 14]    // once, not in each picture
material Bush 40 { ink = leaf; traits = [.soft] }
shot "Many" 4s {
  camera = Camera(from: (-30 ~> -20, height(-25, -50) + 9, -50), to: (0, height(0, 0) + 3, 10))
  sun = (-.6, .45, -.5); clouds = true; shadow_size = 90
  world { for b, i in hedge { bush((b.x, b.y, b.z), b.w, i) } }
}
```

What never moves belongs in `scenery`: it is built once for each shot. In a long shot, what is seen for some seconds only
belongs in `world`, or it lies in memory all the time. The bushes stand in `world` only to show how fineness follows the
distance; that pays for clouds, waves and crowds, which are made anew for each picture.

**What costs**
- Triangles: 200,000 more a picture are hardly felt. A film with 5 million still ones took 60 to 90 ms a picture in 4K on
  an M2 Pro, and up to 2.7 GB. `sides`, `around`, rows and columns multiply: 40 x 40 is 3,200. In the distance 8 x 5
  is enough.
- What your own functions do for each corner costs more than the corner. Work shared values out once in a `let` at the
  top; if it does not lean on time it is worked out once for the film.
- `at` in a loop works everything out again for each moment: hand the time over as an argument instead.
- Each surface with `fade` across the whole picture costs the C engine two thirds of the picture again: 3 to 6 are plenty.
- Work at `--size 640x360`, and on one shot. The last render is the first large one.

**What costs on the graphics chip.** Measure after each larger change, after an `onda still`, with nothing else at work on
the chip. Here for the middle of shot 1 in 4K, in milliseconds. A smaller film can be slower: large ones are built
another way.

    .onda/build/metal-*/film -chip -times 5120 2880 4 -s 1:.5 > /dev/null

A ground without marks where they are not needed, and strokes that cost little, in place of `ground` and its material:

```onda top
ground {
  bed = 100000                                    // no marks where the path is: here on all land beyond z 300
  fn path_x(z: float) -> float = z > 300 ? 0 : 1000000
  fn height(x, z: float) -> float = 40 * noise(x / 200, z / 200, 1)
}
material Ground 1 { ink = grass; traits = [.soft, .lifts]; gap = 0; flow = combed() }
fn combed() -> Course {                           // along, across: one metre further on s and on t, on the slope
  let n = spot.n
  return Course(s: spot.p.z, t: spot.p.x, along: (0, -n.z / n.y, 1), across: (1, -n.x / n.y, 0))
}
```

- `flow` with only `s` and `t` is asked up to five times for each stroke. With `along` and `across` a film's picture took
  83 ms instead of 101. Both must be right: s one more, t the same, and the other way round.
- A `flow` is dear, a `paint` of the same size is not: two `noise` and eight `rnd` in that of the ground cost 20 to 30 ms.
- Marks on the ground cost the same whatever `nib` says. Without a `flow` of its own the ground gets strokes along the
  path where they are switched off.
- Many `fade` surfaces behind each other: 64 lumps full of holes cost 37 ms. The same paint in two materials, one without
  `fade` for what is still whole.

**What the chip cannot draw** (then the C engine draws the film, far slower; `onda check` says where)
| In `paint`, `glow`, `plain`, `fade`, `flow`, `light`, `kind` | Instead |
| --- | --- |
| `keys(...)`, any function that takes a list or a function | the value before, in a dial or a `let` at the top |
| `seen_ever`, `stroke_size`, `camera_near` | ask in the thing, hand the answer to the part: `Bush(near: ...)` |
| text, lists that grow, `at`, a function that calls itself | a fixed list at the top, a loop |
| a list of the top with more than 4,096 entries | a shorter one, read with `mix(list, x)` between two entries |
| a loop of more than 10,000 rounds | `break` early |
| a `pass` of your own; `over` that reads `colour_at` | `light(c)`; or accept the C engine for that film |
