# trees: oaks, birches, poplars and dead trees that live in the wind, alone, as a wood, or falling

```onda
use wind
use trees
shot "Trees" 8s {                                     // a gust goes through them at 3.5 s
  let hill = height(-12, 2); wind = (mix(3, 21, smooth(3.4, 3.9, t)), 0, 4); gusts = .5; wind_front = (-30, hill, 0)
  camera = Camera(from: (-8, hill + 4, -44), to: (-6, hill + 6, 0), angle: 48°); sun = (-.6, .45, -.5)
  world {
    oak((-17, height(-17, -4), -4), height: 13, seed: 3)
    birch((8, height(8, -5), -5), height: 11, seed: 5); poplar((14, height(14, 2), 2), height: 16, seed: 2)
  }
}
```

One knows the kind by its shape. The wind goes through the crown from one side to the other. In a gust a tree swings in its own
time, the taller the slower, and past the upright when it is over; from 12 m/s on leaves fly off. In still air it stands still. `oak`, `birch`, `poplar` and `dead_tree` have the same settings:

| Setting | Without it | What it does, useful values |
| --- | --- | --- |
| `foot` (first, no name) | must be given | where it stands: `(x, height(x, z), z)` |
| `height` | 12, 14, 20, 11 | metres |
| `seed` | 0 | another number, another tree. Give each its own |
| `wind` | the film's | `(0, 0, 0)` is still air |
| `leaf` | green | the colour of the leaves by day: `rgb(.95, .55, .16)` autumn. For all at once the shot sets `trees_green` |
| `leaves` | 1 | 0 bare, .5 thin |
| `turn`, `axis` | 0, z | tipped over its foot |
| `walls` | none | what its crown is pressed flat on when it falls |
| `shed` | true | false: no leaves fly off |

A wood, with a road through it. Far trees are a few lumps each; how fine one is drawn is settled for the whole shot:

```onda
fn off_road(p: vec3) -> bool = abs(p.x - 40) > 7
world { wood((0, 0, 200), wide: 300, deep: 200, gap: 10, free: off_road, sorts: [.birch, .birch, .oak]) }
```

One that falls on a house, with `bodies` and `walls`. It tips once it blows 14 m/s there, and the crown is pressed flat:

```onda
use walls
use bodies
let house = house_walls((0, 0, 0), wide: 7, deep: 5)
let trunk = bodies_run((-9, 4.4, 0), half: (.3, 4.4, .3), turn: -3°, pins: [(0, -4.4, -.2), (0, -4.4, .2)], nail: 14, walls: house)
world { let o = bodies_now(trunk); oak((-9, 0, 0), height: 10.5, turn: o.turn, axis: o.axis, walls: house) }
```

## What goes wrong

- **It floats or sinks.** Its foot is a place in the world: take `height(x, z)`.
- **It looks like a ball on a stick.** The camera comes nearer than the shot let it know, or `trees_fine` is below 1.
- **A wood stands in the road or in the picture's subject.** Say so in `free`.
- **A film with many near trees is slow.** `trees_fine = .5` draws all of them coarser, 2 finer.
- **It bends too much.** `wind` counts 10 m above the ground, at 20 m it blows more. 25 is a storm.

## What it costs
An oak near by has 6,700 triangles, a birch 6,100, a bare tree 600; at 100 m a tree has 800, at 400 m 300. In a wood they are
coarser: 300 trees at 140 m have 96,000 triangles, at 600 m 29,000. The example: 111,000 triangles.
