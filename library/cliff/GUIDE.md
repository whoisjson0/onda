# cliff: rock faces, sea stacks and gorge walls, with ledges and cracks, from far and from near

```onda
use cliff
shot "The wall" 8s {
  let y = height(0, 0) - 4                            // its foot goes down to the land where that lies lower
  scenery { cliff((-58, y, 44), (52, y, 60), high: 48, seed: 4); stack((-76, y - 10, 26), 9, high: 42, seed: 2) }
  camera = Camera(from: (-40 ~> -24, y + 18, -58), to: (-4, y + 21, 40), angle: 58°); sun = (-.8, .55, -.45)
}
```

It stands still, so it goes into `scenery`. Who stands before it has `from` on the left and `to` on the right: there is
its face, for every camera. At the sea, with a lighthouse: `cliff_top` says how high the rock is there. Give it the
same places, `high`, `deep`, `steep` and `seed`:

```onda
scenery {
  cliff((-20, -1, 90), (260, -1, 170), high: 48, deep: 90, wet: 5)
  stack((-62, -1, 70), 11, high: 40, wet: 5, seed: 2)       // a pillar in the sea: its foot, half its width
  let top = cliff_top(70, 150, (-20, -1, 90), (260, -1, 170), 48, deep: 90)
  revolve((70, top, 150), [(4, 0), (3, 20), (3.6, 23), (.2, 26)], White())
}
```

A gorge is two or three cliffs on each side, end to end, with the camera between them.

| Setting | Without it | What it does, useful values |
| --- | --- | --- |
| `from`, `to`; `foot`, `size` (first, no names) | must be given; `size` 10 | the foot, a little below water or ground |
| `high` | 40; stack 30 | metres. A wall about as long as it is high, or longer, looks best |
| `seed` | 0 | another rock. Give each its own, else they look alike |
| `steep` | .8; stack .85 | 1 upright, .5 a slope of steps |
| `slant` | .12 | how its layers lie: 0 level, .3 tilted land |
| `green` | .5; stack .3 | grass on top, over the edge and on ledges; 0 bare |
| `wet` | 0 | metres above the foot that are dark and wet: 2 at a river, 5 at the sea |
| `deep` (cliff only) | .8 of `high` | how far its top reaches back |

Its colours come from the look's sky, sun and `under`. To set them, give the look a row `cliff  lit | half | shade`, and
`cliff_green` for what grows on it.

## What goes wrong

- **It is one flat colour.** The sun shines straight on it, or from behind. Let it come from the side.
- **It drowns in a hill:** its foot goes down to the land where that lies lower, but it may also cover it. Take
  the highest `height` between `from` and `to`.
- **The wrong side is the beautiful one:** change `from` and `to`. If the camera ever comes behind it, it gets a back of
  rock, a plainer one. A `stack` is the same from all sides.
- **What stands on it is gone, or far below:** `cliff_top` gives -1000 before the edge and on it. Go farther back.
- **The camera flies through it:** it is hollow inside.
- **Nothing walks up it:** `height` knows nothing of it. Things stand on its top by `cliff_top` only, not on its ledges.

## What it costs

The example: 4,600 triangles.

Triangles, by its distance: a stack far off 600, a coast across half the picture 5,000, a wall that fills it 17,000 to
27,000, and more if it needs a back. They are made once a shot. No `fade`. With the C engine a far coast took 27% more
processor time than its empty sea, a wall that fills the picture twice as much. The graphics chip draws it, too.
