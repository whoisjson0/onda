# arboreal: trees, shrubs and falling leaves drawn stroke by stroke with a marker, alive in the wind of the film

```onda
use wind
use markers
use arboreal
let wash = marker(.watercolour, press: .7)
shot "Arboreal" 8s {                                  // a gust goes through them at 3.5 s
  let hill = height(-14, -14); wind = (mix(3, 21, smooth(3.4, 3.9, t)), 0, 4); gusts = .5; wind_front = (-30, hill, -14)
  camera = Camera(from: (-14, hill + 5, -54), to: (-14, hill + 7, -14), angle: 44°); sun = (-.6, .5, -.5)
  world {
    arbor((-26, height(-26, -14), -14), .oak, height: 13, seed: 3, pen: wash)
    arbor((-12, height(-12, -16), -16), .fir, height: 16, seed: 5, pen: wash)
    arbor((0, height(0, -12), -12), .redwood, height: 22, seed: 2, pen: wash)
    for i in 0..5 { let x = -24 + 5 * i; shrub((x, height(x, -24), -24), [.fern, .bush][i % 2], seed: i, pen: wash) }
  }
}
```

Trees: `.fir .pine .redwood .cedar .cypress .oak .beech .birch .maple .willow`. Shrubs: `.bush .blossom .juniper .fern .tussock`.

| Setting of `arbor` | Without it | What it does, useful values |
| --- | --- | --- |
| `foot`, `kind` (first, no names) | `foot` must be given, `.oak` | where it stands: `(x, height(x, z), z)` |
| `height`, `seed` | as that kind is, 0 | metres: a redwood 70, a birch 15. Another number, another tree |
| `pen` | `marker(.alcohol)` | the marker for wood and for the wash below the leaves: any of `onda guide markers` |
| `nib` | `marker(.fineliner)` | the pen that sets each leaf. The finer, the more leaves: `marker(.brushpen)` few and bold |
| `leaf`, `bark` | its own | inks, mixed from clump to clump: `leaf: [arbor_gold, arbor_rust]` is autumn |
| `leaves`, `fall` | 1, 0 | 0 bare; how many come down in still air, .5 in autumn |
| `wind`, `near` | the film's, 1 | a wind of its own; 2 finer than it would be, .5 coarser |

`shrub` has them too, with `size` (metres across) for `height`, and `flower`, an ink, for `.blossom`. Inks: `arbor_green`
`arbor_deep` (needles) `arbor_fresh` `arbor_gold` `arbor_rust` `arbor_bark` `arbor_pale` `arbor_red` (bark of redwoods).

**A forest** with undergrowth, and a way through it. `height` is a share of each kind's own here, `under` the shrubs for a tree:

```onda
fn off_road(p: vec3) -> bool = abs(p.x - 8) > 5
world { forest((0, 0, 150), wide: 260, deep: 120, gap: 10, kinds: [.fir, .fir, .birch], under: .8, free: off_road) }
```

**Leaves.** Every clump and every leaf asks for the wind where it is. At 3 m/s they tremble; from 8 they lie down in it and show
their pale sides; from 10 they tear off, fly and land; from 15 a crown thins and stays thin. On the ground they lie until it
blows, then they roll on. Needles stay. A place where leaves lie and fly, without a tree:

```onda
world { leaf_fall((-14, height(-14, -20), -20), r: 14, tall: 8, many: 240, leaf: [arbor_gold, arbor_rust]) }
```

## What goes wrong
- **It looks like balls on sticks.** The camera comes nearer than the shot let it know, or `near` is below 1.
- **`two parts of Leaves have the id ... and carry different values`.** Two markers got one number by chance: change a `press` by .01.
- **A line round every clump.** That is `pen_lines` of `markers`. Leaves want none: leave the pass out.
- **Nothing moves.** The film's `wind` is (3, 0, 1) if it says nothing. 8 is fresh, 15 trees bend, 25 a storm.

## What it costs
A broad tree has 3,000 triangles and up to 25,000 strokes close by, at 200 m 600 and 400. The example: 155,000 triangles.
