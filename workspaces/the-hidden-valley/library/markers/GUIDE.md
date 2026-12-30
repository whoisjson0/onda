# markers: colour things with a marker: which one, with what tip, how hard it is pressed, how much it bleeds

```onda
use markers
let felts: [Marker] = [marker(.alcohol), marker(.watercolour, press: .8), marker(.fineliner), marker(.acrylic)]
let felt_walls: [Ink] = [felt_yellow, felt_blue, felt_violet, felt_orange]
shot "Four markers" 8s {
  let y = height(60, -40) - .6
  camera = Camera(from: (50 ~> 56, y + 9, -66), to: (60, y + 3, -40), angle: 34°); sun = (-.6, .6, -.5); shadow_size = 30
  world { for m, i in felts {
    let x = 51 + 6 * i
    revolve((x, y, -40), [(2.1, -2), (2.1, 5)], Marked(felt_walls[i], m, id: 2 * i))
    revolve((x, y + 5, -40), [(2.7, 0), (0, 3.6)], Marked(felt_red, m, id: 2 * i + 1))
  } }
}
```

`marker(...)` is the pen in your hand, `Marked(ink, pen)` a part for every shape. It takes any ink of the film. A thing gets
one coat in the light, a second across it where it is half lit, a third in the shade.

| Setting of `marker` | Without it | What it does, useful values |
| --- | --- | --- |
| `kind` (first, no name) | `.alcohol` | `.permanent` solid, a little blotchy; `.alcohol` clear, dark where strokes overlap; `.watercolour` pale pools with rims; `.acrylic` thick, hides all; `.fineliner` lines only; `.brushpen` streaks; `.highlighter` broad, pale; `.chalk` leaves out rough paper |
| `tip` | `.usual`: its own | `.chisel` broad one way, thin across; `.bullet` round, even; `.brush` swells and ends in a point; `.fine` single lines, closer in the shade |
| `press` | as that marker is | 0 barely touching, paper shows; .5 a light hand; 1 pressed hard, solid |
| `bleed` | as that marker is | 0 a clean edge; .4 soft; 1 strokes run together, with a blot where the pen rests |
| `wide` | as its tip is | of a stroke, in 1/1080 of the picture's height: 2 to 4 fine, 15 bullet, 30 chisel. Small things want half as much |
| `way` | 0 | how far strokes are turned from level: `90°` upright |

**Lines round everything**, drawn with a pen of their own, are the film's `pass`. Parts are then `Filled`, which has no edge:

```onda
let line_pen = marker(.brushpen, tip: .brush, press: .7, wide: 9)
pass lines[x, y]() -> colour { return pen_lines(x, y, line_pen, paper: true) }
```

A `.brush` is heavy on the side away from the sun, a `.chisel` goes by direction, `.fine` and `.bullet` stay even. Small things
get thin lines. `bleed` feathers the line and lets the colour run past it. `paper: true` turns the sky into a bare sheet, `c`
is the line's colour, `folds: 0` leaves out edges inside a thing.

**What moves** says where its own zero is, or it slides through its strokes. **The ground** takes `marked`, the same as a colour:

```onda
world { place ((0, 14, -6), turn: 40° * t) { box((0, 0, 0), (1, 1, 1), Marked(felt_red, marker(.chalk), zero: placed((0, 0, 0)), id: 990)) } }
material Ground 1 { ink = felt_green; traits = [.even, .steady]; gap = 0; plain = true; paint = marked(felt_green, marker(.alcohol, press: .5)) }
```

Colours that are ready: `felt_red` `felt_orange` `felt_yellow` `felt_green` `felt_blue` `felt_violet` `felt_brown` `felt_grey`. The
paper is `sheet`, its shade the black of the lines. All follow the look into the night; a row of that name in the look wins.
`Kind`, `Tip` and `Marker` are types: `let pens: [Marker] = [marker(.chalk), marker(.acrylic)]`. To say yourself how strokes run, up a trunk,
down a waterfall: `paint = marked_along(ink, pen, spot.local.y, spot.local.x)`, metres along them and across; `cross: 0` all one way, 1 crossing.

## What goes wrong
- **The film stops, two parts with one id:** another ink or marker wants another `id`.
- **It looks flat:** the sun is behind the camera; let it come from the side. **All is pale:** `.watercolour` and `.highlighter` let the paper through. `press: .9`, or a darker ink.
- **Small things turn to mush:** give them the same marker with `wide` halved, and `press: .9`.
- **The chip does not draw it:** a film with a `pass` is drawn by the C engine. `Marked` without a pass runs on both.
## What it costs
No triangles: it only colours what the film draws. With the C engine a picture full of it took two thirds longer than the
engine's own strokes, and with `pen_lines` over all of it three times as long. Leave the lines out while you try things.
