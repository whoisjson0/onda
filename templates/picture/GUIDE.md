# @NAME@: the picture @FILE@, cut out and standing in the world, painted like all the rest

```onda
use @NAME@
shot "@NAME@" 8s {
  let foot = (0, height(0, -30), -30)
  camera = Camera(from: foot + (-3.5 + t / 2, 2, -6.4), to: foot + (0, @MIDDLE@, 0)); sun = (-.5, .5, -.6)
  shadow_at = foot; shadow_size = 20
  world { @NAME@(foot, size: @SIZE@) }
}
```

It is a board in the shape of the picture: the sun lights it, it throws a shadow, haze takes it, and it is dark by night.
@MOVES@It moves by itself and begins again after @LONG@ s.

| Setting | Without it | What it does, useful values |
| --- | --- | --- |
| `foot` (first, no name needed) | must be given | the middle of its lower edge. On the land: `(x, height(x, z), z)` |
| `size` | 2 | its height in metres. It is @WIDER@ times as wide |
| `face` | `(0, 0, -1)` | where its front looks. `cam.o - foot`: always to the camera; `(0, 1, 0)`: it lies on its back |
@MOVES@| `time` | `t` | seconds since its first picture. `2 * t`: twice as fast; `t + .5`: another one is ahead; `0`: it stands still |

It goes where a thing goes. This one walks, and it is a part of something larger:

```onda
world {
  let x = -4 -> 4
  @NAME@((x, height(x, 0) + .1 * abs(sin(400° * t)), 0), size: 1.5)
  place ((0, height(0, 3), 3), turn: 30°) { @NAME@((0, 0, 0)) }
}
```

## What goes wrong
- **It is all in the shade:** its front looks away from the sun. `sun = (-.5, .5, -.6)` lights what looks to -z, or turn `face`.
- **Letters are the wrong way round:** one sees it from behind. There it is as if printed through.
- **No shadow:** `shadow_at = foot; shadow_size = 20`, or what is far from the middle of the picture throws none.
- **It is a line:** it is flat, and the camera stands beside it. Let the camera go round less, or give it `face: cam.o - foot`.
- **A white sheet stands round it:** the picture has no transparent parts. `onda add` it again with `--cut`: that takes away
  paper of one colour as far as it hangs together with the edge. What the drawing encloses stays.
- **Small things are gone:** it is painted from @ACROSS@x@DOWN@ colours. Go nearer, or make a picture of the part alone.

To change it, change the file and `onda add` it again. Who changes the code here gives that up: `onda add` leaves it alone then.

## What it costs
The example: @TRIANGLES@ triangles
