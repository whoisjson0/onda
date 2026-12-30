# The language Onda

Onda is a language for films that are drawn by code. This is its manual. `tests/language.sh` compiles every
example in it.

    onda new workspace -n "a hut"    # a folder with film.onda, onda.conf and notes
    onda check                       # what is wrong, and what to write instead
    onda explain NAME                # what a name leans on (section 5)
    onda explain lump                # how a thing of the engine is called; engine: all of them
    onda ask "cam.o, sin(t)" 0:12    # what any value is at that moment, without a picture

`onda guide` lists short pages for whoever makes a film (`guide/`): camera, light, night, things that fall, faults.

All else is as for a film in C: `onda shots`, `still`, `render`, `play` (ENGINE.md, section 6). Only with a
film in Onda does `onda play` show a changed number at once, before the film is built again (section 7, The
window). A film is written in one of the two languages, not in both. One in Onda is silent: only C has sound
(`Film.sound`).

**What the engine offers** stands in two files. The compiler reads them itself, so they are always right:
`language/own/film.onda` (camera, light, sky, shapes, ground, strokes, the finished picture) and
`language/own/shapes.onda` (written in Onda itself: shapes, `keys` for a value with several stops, more noise,
the colour of the sky, the way from the world to the picture and back). In them:

- a `dial` with a value is set by `film`, `mood` or `shot`. If nobody sets it, that value holds. One that is
  marked "given" is only read;
- `leans X` means: only where X is there (section 5);
- a `thing` draws. Parameters with `=` need not be given.

## 1. A whole film

```onda film
// A hut on a hill: one shot, eight seconds. Change anything, then look: onda still 0:03
film "A hut on a hill" { powder_ink = smoke; haze_range = Haze(near: 150, far: 1700, most: .8) }
ink grass, heath, trail, leaf, stone, wall, smoke
look day {
  grass  .68 .80 .32 | .30 .62 .38 | .12 .32 .50    // lit | half | shade
  heath  .98 .70 .34 | .70 .48 .46 | .28 .26 .56
  trail    1 .86 .62 | .84 .62 .60 | .44 .36 .66
  leaf   .36 .70 .28 | .08 .50 .42 | .08 .20 .46
  stone    1 .80 .62 | .72 .54 .68 | .38 .30 .62
  wall     1 .46 .28 | .82 .26 .34 | .42 .16 .50
  smoke    1   1 .95 | .86 .88   1 | .58 .62 .96
  sky      1 .90 .62 |   1 .82 .60 | .92 .86 .78 | .62 .84 .92 |    // horizon to zenith
         .34 .72 .94 | .18 .56 .92 | .10 .42 .86
  sun      1 .97 .80; haze .60 .74 .97; under 1 .46 .24
}

// ---- the land ----
fn trail_x(z: float) -> float = -1.2 + 7 * sin((z + 3) / 17)

ground {
  fn height(x, z: float) -> float {
    let out = hypot(x, z)
    let hill = 30 * smooth(150, 12, out)
    let far = smooth(350, 1500, out)                  // mountains all round
    let peaks = noise(x / 380, z / 380, 9) + .25 * noise(x / 130, z / 130, 10)
    return hill + 26 * noise(x / 190, z / 190, 1) + 3 * noise(x / 34, z / 34, 2)
      + far * (50 + 420 * peaks * peaks)
  }
  fn kind(p, n: vec3) -> Ink {                        // which ink the ground has here
    if p.z < -3 && p.z > -90 && abs(p.x - trail_x(p.z)) < 1.1 { return trail }
    if n.y < .80 && p.y > 120 { return stone }
    let patch = noise(p.x / 44, p.z / 60, 7) + .4 * noise(p.x / 9, p.z / 9, 8)
    return patch > .92 ? heath : grass
  }
  fn lie(here: Ink) -> Lie = here in [grass, heath] ? Lie(tuft: true, length: 1.7) : Lie()
}

// ---- things that never move ----
fn hides_hut(p: vec3, r: float) -> bool {   // does it ever stand between the camera and the hut?
  for c in plan.cams {
    let eye = (c.o.x, p.y, c.o.z); let way = (0, p.y, 0) - eye
    let k = clamp(dot(p - eye, way) / dot(way, way), 0, 1)
    if len(p - eye - way * k) < r { return true }
  }
  return false
}

scenery {
  for c in cells(13, reach: 900, seed: 10) {
    let p = (c.x, height(c.x, c.z), c.z)
    let tall = 6 + 7 * rnd(c.a, c.b, 4)
    if c.near < 26 || p.y > 120 || noise(c.x / 60, c.z / 60, 3) < .50 { continue }
    if hides_hut(p, 11) { continue }
    tree(p - (0, tall * .1, 0), tall, Tree(id: c.a * 13 + c.b & 1023), seed: c.a + c.b)
  }
  for c in cells(17, reach: 300, seed: 20) {
    let r = .5 + 1.4 * rnd(c.a, c.b, 5)
    let p = (c.x, height(c.x, c.z) + r * .25, c.z)
    if c.near < 8 || rnd(c.a, c.b, 6) < .72 || abs(c.x - trail_x(c.z)) < 4 { continue }
    if hides_hut(p, 5) { continue }
    lump(p, r, Rock(id: 2000 + (c.a * 7 + c.b & 1023)), squash: .8, rough: .45,
      seed: c.a * 31 + c.b)
  }
}

// ---- the hut, its smoke, the birds ----
thing bird(i: int) {
  let flap = .9 * sin(t * 7 + i)
  let p = (-34 + 5.5 * t + 5 * (i % 3), height(0, 0) + 19 + 3.2 * (i % 2) + sin(t), 26 + 6 * i)
  for side in [1.5, -1.5] {
    line(p, p + (-.5, flap, side), .22, rgb(.16, .14, .40), Pen(min: 2, taper: true))
  }
}

world {
  let o = (0, height(0, 0), 0)
  box(o + (0, 2, 0), (4, 2.6, 3), Hut(grain: .y, id: 1))
  for side in [-1, 1] {                               // two halves of the roof
    slab(o + (0, 5.6, side * 1.7), (4.6, 0, 0), norm((0, 1, side * .8)) * .15,
      norm((0, -.8, side)) * 2.3, Roof(grain: .x, id: 2))
  }
  box(o + (2.4, 7, 0), (.5, 1.4, .5), Hut(grain: .y, id: 3))
  box(o + (-1.2, 1.6, -3), (.7, 1.5, .08), Door(grain: .y, id: 4))
  box(o + (1.6, 2.3, -3), (.8, .7, .08), Window(grain: .x, id: 5))
  for i in 0..14 {                                    // each puff rises for 4 s, then starts again
    let k = (t / 4 + i / 14.0) % 1
    let p = o + (2.4 + 9 * k * k, 8.6 + 13 * k, .6 * wander(k * 3, i))
    powder(p, .5 + 2.2 * k, .9 * (1 - k), i, k)
  }
  for i in 0..5 { bird(i) at t + i * .7 }
}

material Ground 1 { ink = grass; traits = [.soft]; gap = 0 }
material Tree   2 { ink = leaf;  traits = [.soft] }
material Rock   3 { ink = stone; traits = [.soft, .local, .facets] }
material Hut    4 { ink = wall;  traits = [.casts] }
material Roof   5 { ink = stone; traits = [.casts] }
material Door   6 { paint = leaf.half * rgb(.9, .8, 1) }
material Window 7 { glow = true; paint = spot.luck > .1 ? rgb(1, .93, .55) : rgb(1, .84, .34) }

shot "The hut on the hill" 8s {
  let hill = height(0, 0)
  camera = Camera(from: (-46 ~> 16, hill + (9 ~> 5), -62 ~> -40), to: (0, hill + 5, 0),
    angle: 46° ~> 40°, shake: .2)
  sun = (-.6, .45, -.5)
  clouds = true; cloud_light = rgb(1, .99, .94); cloud_dark = rgb(.84, .92, 1)
  shadow_size = 90
}
```

## 2. The words of a film

All `.onda` files of a folder are one film and see each other without a word, and the order of the
declarations does not matter. `//` begins a comment. A statement ends with its line, with `;`, or before a
`}`. It goes on inside `( )` and `[ ]`, after an operator, and when the next line begins with one.

| | |
| --- | --- |
| `film "Title" { ... }` | for all shots: `tempo` (beats a minute) `rate` `powder_ink` `haze_range` `passes`, any dial, `use` |
| `ink grass, stone` | names for colours that change with the light, at most 32, none of them `sky` `sun` `haze` `under`. One that is made of others, `ink moss = grass.half \| grass.shade \| look.under`, needs no row in a look |
| `look day { ... }` | three colours for each ink: lit, half, shade, each 0 to 1 or `#C8A078`; and `sky` (7, from the horizon up) `sun` `haze` `under`; if wanted `lit`, three tints from 0 to 2 for colours that a paint mixes itself. `rest from night` takes what is missing here from another look |
| `material Rock 3 { ... }` | how a surface is drawn. The number, 1 to 254, is the seed of its strokes: never change it. 1 is the ground. Without a number its name is the seed: then never change that |
| `dial wind: float = 0` | something that shots set and everything may read |
| `ground { ... }` | the land: `fn height(x, z: float) -> float`, and if wanted `kind` `lie` `hole` and a path |
| `scenery { ... }` | what never moves; it is built once for each shot |
| `world { ... }` | what moves |
| `casters { ... }` | what throws its shadow over the land and is not seen itself |
| `thing hut(x: float) { ... }` | a function that draws, for `world`, `scenery` and other things |
| `place (p, turn: a) { ... }` | inside these: a thing that stands somewhere and turns as a whole (below) |
| `group (x, z) { ... }` | inside these: shapes that belong together at x, z. `hide_groups(gone)` in `world` leaves out, in this picture, those for which `gone(x, z)` is true; lines stay |
| `layer -1 { ... }` | inside these, and in `over`: what lies behind all the rest, or with 1 before it, whatever the distance (below) |
| `mood dusk(k: float) { ... }` | settings that several shots share: `use dusk(.5)` |
| `shot "Name" 8s { ... }` | one shot. They follow each other as they are written, all in one file. `hold = 2` draws every other frame and shows it twice, for quick moves |
| `light(c) { return c }` | may change every painted colour |
| `pass name[x, y]() -> colour` | the new colour of each finished pixel, from `colour_at` and `distance_at`. If there are several, `film { passes = [first, second] }` says their order |
| `over { ... }` | draws on the picture after that, with `draw_line` and the like |
| `use clouds` | lets the film see what is in `library/clouds/` (section 10) |

A film needs at least `film`, one `look` and one `shot`. `film` `ground` `scenery` `world` `casters` `light`
and `over` stand once in it. In `film`, `mood` and `shot` there are only `let`, `dial = value` and `use`. A
mood and a shot may also have a `world { }`, a `scenery { }` and a `casters { }` of their own, which are drawn
before the film's.

**Who sets a dial.** A line of its own beats every `use` beside it, wherever it stands. Of several `use` the
later one wins. The shot beats `film`, also through a mood. Every shot needs a `camera`, and a `look` if the
film has several.

**Frames a second** are `fps` in `onda.conf`. The film may repeat it as `rate`, but not contradict it. The
name of the video is `title` there; the one behind `film` is only for whoever reads the film.

**Names.** Structs, enums and materials begin with a capital letter, everything else with a small one. At the
top a name is used once; only a function may share its name with a value. Inside a function a name may hide
one from the top, but not one that is there already. You may use a name of the engine for something of your
own: then yours counts in the whole film, and `onda check` tells you. These cannot be taken: `t shot cam plan
spot picture Ink Look Material`. These words are no names: `let var fn thing if else for in while return break
continue at true false`.

```onda top
material Lantern 9 (warm: colour, size: float = 1) {         // values that each part brings along
  let shines = spot.luck > .2 * size              // asked once for each stroke, used twice
  ink = stone; traits = [.casts, .nearsize]; nib = 9; glow = shines
  paint = shines ? mix(warm, haze, spot.haze * .5) : stone[spot.tone]
}
mood dusk(k: float) { stars = k; sun = (.8, .1 -> .02, .4) }
shot "Dusk" 2bars {
  use dusk(0 ~> 1)
  camera = Camera(from: (0, 9, -30), to: (0, 4, 0), angle: (46° ~> 40° from 1s to 100%))
  world { box((0, 6, 0), (1, 1, 1), Lantern(rgb(1, .9, .5), id: 1)) }
}
```

**Materials and parts.** `Lantern(..., id: 1)` is a part: a piece of that material. It also takes `grain: .x`
`.y` or `.path`, and `traits`. The `id` chooses its strokes, so neighbours want different ids. The values of a
material belong to the part and travel with it. If two parts of one material are drawn in one picture with
the same id and different values, the film stops and says so; ids of such materials go from 0 to 65535.

`paint`, `glow`, `plain` and `fade` are worked out for each stroke. Only they, `light` and `flow` may read
`spot`: the place of the stroke, its tone, its luck. All of them may lean on time although the shape stands in
`scenery`: so windows go out, water runs, and nothing is built again. What several of them need stands before
them in a `let`; all other settings hold for the whole material. A shot's own `world { }` can read its `let`s.
What shines with `glow` gets no haze. `spot.haze` is the share that is left out there: the lantern above takes
half of it, so it fades into the distance and is still seen.

**A thing that stands somewhere and turns** is written once, around its own (0, 0, 0), and set into the world
with `place (p, turn: a, axis: d, size: k) { ... }`: what stands in there is made `size` times as large,
turned round `axis`, then put at `p`. All of these may be left out. Without `axis` it turns round (0, 1, 0),
from z to x: `turn: atan2(way.x, way.z)` lets its z look along `way`. Write the °, for `turn: 90` is 90
radians. A place may stand in a place, as here the sails in the mill:

```onda top
material Sail 8 { ink = snow; traits = [.casts] }
thing sails(id: int) {                            // four of them, round their own middle: (0, 0, 0)
  for k in 0..4 {
    place (turn: 90° * k, axis: (0, 0, 1)) { box((.5, 3, 0), (.6, 2.4, .05), Sail(grain: .y, id: id + k)) }
  }
}
thing mill(foot: vec3, way: float, id: int) {     // way: how far it is turned
  place (foot, turn: way) {
    revolve((0, 0, 0), [(2.2, -1), (1.5, 7), (0, 8.8)], Rock(id: id))
    place ((0, 6.4, -2.1), turn: 40° * t, axis: (0, 0, 1)) { sails(id + 1) }
  }
}
world {
  for k in 0..3 { let x = 13 * k - 13; mill((x, height(x, 0), 0), 30° * k - 20°, 10 * k) }
}
```

In there every place and every length is the thing's own, for `line`, `powder`, `seen`, `to_camera`,
`stroke_size` and `camera_near` too, also where a function of yours calls them. `cam`, `height` and `path_at`
speak of the world. `placed(p)` says where a point of the thing is in the world: there begins the smoke of a
chimney that turns with its house. The strokes lie on the thing and turn with it, without `.local`. In a
material `turned(way)` is a direction of the thing as it lies now, for a flow or a sheen; then two parts that
are turned differently need two ids.

**What lies in front of what.** The distance decides. Where that is wrong, `layer n { ... }` puts what is made in
the `{ }` behind all that has a higher number and before all that has a lower one. `n` is a whole number from -2 to
2, which may be worked out; without the word a thing lies in 0, as the ground does. In one layer the distance
decides as always; of two layers inside each other the inner one counts:

```onda top
material Wet 12 { ink = snow; nib = 3; fade = .5 }
world {
  lump((0, 60, 90), 14, Rock(id: 70))
  layer -1 { quad((-60, 0, 30), (60, 0, 30), (60, 70, 30), (-60, 70, 30), (0, 0, -1), Wet()) }     // nearer, yet behind
}
over { layer 1 { draw_line((-20, 50, 95), (20, 50, 95), .5, snow.lit) } }                          // farther, yet before
```

Shapes, lines, `powder` and the `draw_` things take part. Shadows, haze, `focus` and the size of strokes go by the true
place, and so does `distance_at`. A `let` or a function of your own may be called `layer`: the word is one only where
a number and then, in the same line, a `{` follow. `onda guide layers` says which faults it helps against, and which not.

**Light and shadow.** `spot.light` says how squarely a stroke faces the sun, from -1 to 1. From .36 on it is
`.lit`, from .06 on `.half`, below that and in every shadow `.shade`; `lit_from` and `half_from` move these
limits. So a wood or a gorge is all shade: there let the paint make a light of its own, from `spot.n`. What
stands in `scenery` throws its shadow far over the land. In `world` only `.casts` does, and only up to
`shadow_size` metres from `shadow_at`: what lies beyond is lit as if nothing moved. So in a room let it reach
the farthest wall. Something long that `world` draws only around the camera, such as the bridges of a ride,
stands in `casters` as well; that is asked once a shot, for its middle, or for every picture if the sun moves.
How far one sees is `haze_range` for the film; `fog = Haze(...)` sets it for one shot.

**Shapes of your own.** `revolve` turns an outline round an axis, `skin` goes through a place for each row and
column, `ribbon` is a band along a way, `plate` is cut out along an outline and may have holes: each inside
the outline, touching neither that nor another one. With `.local` the strokes stick to them: `spot.local` is
the place on the thing, for a ribbon (metres across, metres along, 0). `revolve(..., unrolled: true)` lays the
strokes round the body, as a lathe leaves them, or with `grain: .y` from end to end; there
`spot.local.x / spot.local.z` is the angle, 0° at x and 90° at z, so it runs against the `turn` of a place. A
skin that moves needs a mark for that: `skin(..., mark: own)` puts three numbers of yours into `spot.local`,
such as the place where the cloth is when it hangs still. Without it the strokes stay in the world, and the
cloth slides through them. `tri`, a single triangle, takes such numbers, too. Triangles cost little: 200,000
more, made anew for each picture, take the C engine 6 % longer. What your own function does for each place can
cost more; `mesh` takes the places as a list, so that what many of them share is worked out once.

```onda top
material Cloth 10 { ink = snow; traits = [.local, .nocrease] }
material Wood 11 { ink = stone; traits = [.local] }
fn hanging(row, column: int) -> vec3 {            // a sail of 8 rows and 10 columns, without wind
  let y = row / 8.0; return (0, 6 + 9 * y, .7 * column * (1 - .9 * y) - 2)
}
fn blown(row, column: int) -> vec3 {              // the wind fills it, and it trembles
  let x = column / 10.0; let full = 2 * sin(180° * x) * sin(180° * row / 8)
  return hanging(row, column) + (full + .15 * sin(9 * x - 7 * t), 0, 0)
}
let half = [(0, 6), (1.3, 3), (1.7, -1), (1.3, -4)]          // of the deck, seen from above: (x, z)
world {
  skin(8, 10, blown, Cloth(id: 1), mark: hanging)
  plate((0, 4, 0), both_sides(half), 0, 1.5, Wood(grain: .y, id: 2), Wood(id: 3), bevel: .15)
  revolve((0, 5.5, -2.1), [(.18, 0), (.1, 10.5)], Wood(grain: .y, id: 5), unrolled: true)      // the mast
  let pennant = [(.3 * sin(i - 9 * t), 15.5, .4 * i - 2) for i in 0..9]
  ribbon(pennant, .7, Wood(id: 4), stands: true)             // its width goes up
}
```

**What moves on the ground.** `ground` is built once for each shot, and `kind` is asked only then. So water
that rises or snow that melts is a `paint` of the ground's material: that may lean on time, and it wins over
`kind`. Here the sea falls and rises and mirrors the sky:

```onda top
dial sea: float = 0                               // how high the water stands, in metres
let tide = [(0, 3), (6, 0), (8, 0), (14, 2.5)]    // (second, metres): it falls, rests from 6 to 8, rises
material Ground 1 { ink = grass; paint = shore() }
fn shore() -> colour {
  if spot.p.y > sea { return grass[spot.luck < 0 ? .half : spot.tone] }        // half of the strokes darker
  let way = spot.p - cam.o                        // from the eye to the water, and from there up to the sky
  return sky_at((way.x, -way.y, way.z))
}
shot "A day" 16s {
  sea = keys(t, tide, every: 16)                  // at 16 s it is again as at 0
  clouds = true; cloud_drift = 360° * t / shot.length       // once round the sky
  camera = Camera(from: (0, 9, -30), to: (0, 2, 0))
}
```

The sky stands still until a shot turns it: `cloud_drift` says how far the clouds have gone round by now,
`star_turn` how far the stars. A whole turn closes a loop. A short loop would hurry the clouds; there let them
swing: `cloud_drift = 12° * sin(360° * t / shot.length)`.

Any setting of a material that belongs to a stroke may be worked out in this way. The marks on the ground get
a few darker, lighter and gaudy ones; far away they are better without, and water too:
`plain = hypot(spot.p.x, spot.p.z) > 1500 || spot.p.y < sea`. In a wide view with fields `plain = true` is
best.

**Water that runs.** The strokes of a `.local` material go where the marks of the shape go. So a river is
`ribbon(bed, 8, River(grain: .y), run: 3 * t)`, 3 m a second. Where water changes its speed, let the marks
count time instead of metres. Then strokes set out slowly and grow into strands by themselves, and brook and
fall are one piece without a seam. A `noise` that goes by `spot.local` runs along with them.

```onda top
material Brook 12 { ink = stone; traits = [.local, .lifts, .noedge, .nocrease]; paint = foam() }
fn water_at(row, column: int) -> vec3 {           // a row for every .1 s of its way: 3 m/s, then it falls
  let s = row * .1; let fall = max(s - 4, 0)
  return (1.5 * column - 3, 9 - 4.9 * fall * fall, 12 - 3 * s)
}
fn water_mark(row, column: int) -> vec3 =         // across; and time, 1 s as long as 5 m
  (1.5 * column, 5 * (row * .1 - t), 0)
fn foam() -> colour {
  let white = noise(spot.local.x, spot.local.y / 6, 1) + .4 * spot.luck > .5
  return white ? snow.lit : stone[spot.tone]
}
world { skin(53, 4, water_at, Brook(grain: .y), mark: water_mark) }
```

**Traits.** `.through` is for a veil (`fade`) that is meant to pass through things, as mist among trees: `onda sheet`
is then silent about it. `.soft` is for round things, `.facets` gives a lump flat faces, `.casts` is for what moves and
throws a shadow, `.nearsize` for what moves, so that its strokes are sized by the distance now, `.local` for
strokes that turn with the thing. All of them stand in `film.onda`.

**A long take.** Strokes are sized once for a shot, by the closest that the camera comes. If it goes from very
far to very near, give every material `.lifts`, also the ground: then strokes keep their size in the picture
at every moment. Such a way may be cut into shots in a row with the same `take = 1`; they are built as one, so
no join shows. So their scenery, ground and `inside` must be the same, and what moves goes by
`shot.start + t`. With `.lifts` a colour that goes by `spot.dist` wanders over the land with the camera.

`flow = Course(...)` bends the strokes of a material: it says for each place how far along a row of strokes
and how far across it lies, in metres. It brings `.lifts` along, and may lean on time. The engine finds out by
itself which way the rows run, by asking the course again close beside each spot. If such strokes fill the
picture, this takes the C engine a quarter longer; `along` and `across`, the ways in the world to where s, or
t, is one more, spare it that. A paint of such a material may also read `spot.s` and `spot.t`, the middle of
the stroke on that course. Here a wheel turns, and its brushing turns with it:

```onda film
// A wheel in the dark. Without ground { } there is no land, and a sky of one colour is none.
film "A wheel" { haze_range = Haze(near: 20, far: 90, most: .9) }
ink brass, glint
look lamp {
  brass 1 .74 .34 | .74 .38 .20 | .23 .11 .30
  glint 1 .97 .84 | 1 .90 .66 | .46 .56 .90
  sky .05 .05 .15 | .05 .05 .15 | .05 .05 .15 | .05 .05 .15 | .05 .05 .15 | .05 .05 .15 | .05 .05 .15
  sun .05 .05 .15; haze .05 .05 .15; under .13 .07 .22
}
let hub = (0, 3, 0); let axle = norm((.2, .5, -1))
material Face 2 { ink = brass; gap = .1; flow = rings(); paint = brushed() }
material Edge 3 { ink = brass; traits = [.local, .lifts]; gap = 0
  paint = spot.light > .4 ? glint.lit : brass[spot.tone] }
fn rings() -> Course {                            // round the axle; s goes by the wheel at rest
  let l = spot.local; let r = max(hypot(l.x, l.z), .01)
  let row = max(mid_row(r, spot.width), .1)       // one radius for the whole row
  return Course(s: atan2(l.z, l.x) * row, t: r, around: 360° * row)
}
fn brushed() -> colour {                          // metal shines where lamp, eye and brushing agree
  let way = norm(cross(spot.p - hub, axle)); let between = norm(norm(sun) + norm(cam.o - spot.p))
  let k = dot(way, between) / .2; let gloss = exp(-k * k) + .3 * spot.luck
  return spot.shadow ? brass.shade : gloss > .7 ? glint.lit : gloss > .3 ? brass.lit : brass.half
}
fn rim(r: float, n: int, tooth: float = 0) -> [vec2] =
  [(cos(360° * i / n), sin(360° * i / n)) * (i % 4 < 2 ? r : r - tooth) for i in 0..n]
world {
  let holes = [[p + (cos(72° * k), sin(72° * k)) * 3.2 for p in rim(1.3, 24)] for k in 0..5]
  plate(hub, rim(6, 120, tooth: .5), -.4, .4, Face(), Edge(id: 1), bevel: .12, holes: holes,
    turn: 40° * (shot.start + t), axis: axle)
}
mood fly() {                                      // from 200 m down to 14 m, over both shots
  camera = Camera(from: (0, 3, -200 * pow(.07, (shot.start + t) / 5)), to: hub); sun = (-.6, .6, -.6)
}
shot "Down" 3s { use fly(); take = 1 }
shot "Close" 2s { use fly(); take = 1 }
```

**To see through it.** `fade` is the share of strokes that are missing, from 0 to 1, worked out for each of
them. There, and in the gaps between strokes, one sees what is behind: rain, mist, or this wheel, which runs
faster and faster until its spokes are only rings:

```onda top
material Spoke 8 { ink = stone; traits = [.casts, .local] }
material Rings 9 {                                // the spokes pass everywhere, thinner farther out
  ink = stone; nib = 8; length = 12; flow = round_the_hub()
  fade = 1 - quick * min(.9, .3 / len(spot.local))
}
fn round_the_hub() -> Course {
  let l = spot.local; let row = max(mid_row(len(l), spot.width), .01)
  return Course(s: atan2(l.z, l.x) * row, t: len(l), around: 360° * row)
}
let quick = smooth(1.2, 3, t)
thing wheel() {                                   // it lies round its own (0, 0, 0)
  revolve((0, 0, 0), [(2.3, -.1), (2.6, -.1), (2.6, .1), (2.3, .1), (2.3, -.1)], Spoke(), sides: 64)
  if quick < 1 { for k in 0..8 {                  // the spokes grow thin as the rings come
    place (turn: 45° * k) { box((1.2, 0, 0), (1.2, .06, .09 * (1 - quick)), Spoke(grain: .x, id: k)) }
  } }
  revolve((0, 0, 0), [(0, 0), (2.3, 0)], Rings(), sides: 48)           // flat: a disc
}
world { place ((0, 9, 0), turn: -90°, axis: (1, 0, 0)) { place (turn: 150° * t * t) { wheel() } } }
```

Always the same strokes go first: a `fade` that rises slowly takes them away one by one. Such a surface throws
no shadow, has no outline, and brings `.lifts` along; the ground cannot have it. For rain put a few of them
one behind the other, in any order, each across the whole picture and with `nib = 3` or more: thinner strokes
break up into dots. Each takes the C engine two thirds of the time that the rest of the picture does. Mist
looks like a wall until `fade` rises towards its edges. A high `fade` in a colour
that stands out leaves single dashes, no veil: let about half be missing and take a colour near to what lies behind.

## 3. Values

- `int` and `float`: `3`, `.5`, `2.0`, `1e-6`, each of 32 bits. An `int` becomes a `float` by itself, but an
  `[int]` is no `[float]`. `float(k)` says it where it must be said, as in `float(k) / many`. Back only with
  `floor`, `ceil`, `round` or `int`.
- `bool`: `true`, `false`.
- `text`: `"{n} of {all:03}"`, with values in `{ }`. `{x:.2}` has two digits after the point. `\{` is the sign
  itself. A choice inside stands in brackets: `"{(a ? b : c)}"`. `out += "..."` grows, `join(list, ", ")`
  joins. A text ends in its line, or goes on in the next if a `\` is the last sign of the line; the spaces
  there do not count. `count` and parts of a text go by bytes; a part that cuts a letter stops the film.
  Letter by letter goes `for c in s` (section 6).
- `vec2` `vec3` `vec4`: `(x, y, z)`, with `.x .y .z .w`. y is up. Lengths are metres.
- `colour`: `rgb(1, .8, .4)` or `#FFCC66`, with `.r .g .b`. It is no vector: a place cannot be a colour.
- `Ink` `Material` `Look`: their names. `grass.lit`, `grass[spot.tone]`, `day.haze`, `day.sky[0]`.
- `[T]` and `[T; 3]`: `[1, 2]`, a list, and one of fixed length, which is a number or a `let` made of numbers.
  `xs.count`; the last one is `xs[xs.count - 1]`. `[text: int]`: a table by name, or by `int`.

**Units.** `8s 50ms 4beats 2bars 50frames` are seconds; a bar has 4 beats. `46°` is an angle, in radians; a
full turn is `360°`. All other numbers are plain.

**Operators.** `+` and `-` join equal types. `*` and `/` take a vector or a colour and a number; `colour *
colour` goes part by part. `/` between two whole numbers is an error: write `i / 14.0` for a share, or
`div(i, 14)` for whole steps. `%` is for both kinds: `t % .4`. Then there are `== != < <= > >=`, `&& || !`,
`& | ^ << >>` for whole numbers, `c ? a : b`, `x in [a, b]` and `x in 0..9`. Comparisons do not chain. `<`
compares numbers; `==` also texts, vectors, colours, inks, materials and the names of an enum. It does not
take lists, tables, structs and looks: compare their parts yourself.

`a ~> b` goes from a to b over the shot with soft ends, `a -> b` evenly. Outside the shot they stay at their
ends. Over a part of it: `60 ~> 175 from 10% to 80%`, `0 -> .8 from 1s to 3s`; in a call that wants brackets.
Over the whole shot the soft ends are those of a cosine, over a part those of `smooth`:
`a ~> b from 0% to 100%` is up to a hundredth of the way off `a ~> b`. And `.35 * (1 ~> 0)` is not `.35 ~> 0`
to the last digit. Glides do not chain. Through several stops goes `keys(t, [(0, 2), (1.5, 3), (4, 0)])`:
pairs of a time and a value, which may also be a place or a colour. It goes softly, and with `every: 16` it
comes round again after 16 s, as the tide in section 2. At its first and its last stop it rests; with
`ends: .running` it comes in and goes on evenly.

From loosest to tightest: `at`, `? :`, `||`, `&&`, comparisons and `in`, `..`, `~> ->`, `|`, `^`, `&`,
`<< >>`, `+ -`, `* / %`, `- !`. Everything is worked out from left to right: in `xs[i] = f()` first `i`, then
`f()`; then the place is looked for and written. If two things go wrong in one statement, either may be the
one that is told.

**Functions that are always there:** `min max` (of two or more, or of a list) `sum(list) abs`
`clamp(x, low, high)` `mix(a, b, k)` (also vectors, colours and looks) `mix(list, x)` (2.5: halfway from
`list[2]` to `list[3]`; so `look = mix([dawn, day, dusk], t / 20)` is `day` after 20 seconds) `pick(share, list)`
(one of a list, by a share from 0 to 1; a share outside takes the first or the last, and is a mistake where it
is known beforehand, as in `pick(2, list)`) `smooth(from, to, x)` (0 to 1, eased; `from` may be the larger
one; a step if both are equal) `dot cross len norm sin cos tan asin acos atan`
`atan2(y, x) exp exp2 log log2 pow sqrt hypot is_number`. `print("...")` writes to the terminal each time its
line is worked out. `stop("...")` stops the film and says shot, time, file and line, as every mistake does
that shows only while the film is drawn. It stands on a line of its own, `if x < 0 { stop("...") }`, or is one
side of a choice: `x >= 0 ? sqrt(x) : stop("no root of {x}")`.

| Numbers | The same on processor and graphics chip, and in constants |
| --- | --- |
| whole numbers | wrap round. One that is written too large is refused. `0xffffffff` is -1 |
| `a << n` `a >> n` | n modulo 32, so 33 is 1. One written out must be 0 to 31 |
| `int(x)` | out of range: the nearest whole number. Not a number: 0 |
| `%` `div` | round down: `-1 % 12` is 11, `x % 1` is below 1. By a whole 0 they stop the film |
| `min(a, b)` `max(a, b)` | `b < a ? b : a`, `a < b ? b : a`. `clamp` is made of these |
| `"{x}"` | the shortest text that reads back as the same number: `1e+10` |
| `"{2.5:.0}"` `round(2.5)` | 2: a half goes to the even neighbour. 3: a half goes up |

What is not a number (`0 / 0.0`) may go either way in `min`, `max`, `clamp` and every comparison of a film,
because films are built for speed. Ask `is_number(x)` first: that is always right.

```onda top
enum Side { left, right }                         // a value is written .left
struct Bird { p: vec3; size, speed: float = 1; side: Side = .left }    // = value: need not be given
let flock = [Bird((i * 2, 9, 0), speed: 1 + rnd(i, 0, 1)) for i in 0..12]
```

## 4. Functions

```onda top
fn wave(x: float, high: float = 1) -> float = high * sin(x)
fn steps(n: int) -> float {
  var total = 0.0                                 // var changes, let keeps its value
  for i in 0..n {                                 // 0 to n - 1; 0..=n goes to n; 9..=0 by -1 counts down
    if i % 3 == 0 { continue } else if total > 9 { break }
    total += wave(i / 2.0, high: 2)
  }
  while total > 1 { total *= .5 }
  return total                                    // only return gives a value
}
let gate = { var p = (3, 0, 4); p.y = height(3, 4); return p }    // return gives the block's value
fn push(var p: vec3, by: float) { p.x += by }     // changes the caller's own: push(&p, 2)
```

`fn swap(var x, y: float)` has two of these: what stands before the names holds for all up to the type. A step
may have a fraction, `0..=1 by .25`; each value is worked out from the first one, so nothing adds up. A second
name counts the rounds, from 0: `for z, i in 0..200 by 40`.

Values without a name come first, then named ones in any order. A value after `=` in the head may not read
another parameter. Functions stand at the top of a file, not in each other. A plain `return` leaves a `thing`,
`world`, `scenery` or `over`. What a function gives must be used; `let _ = f()` throws it away.

A function may be handed to a parameter `f: fn(float, float) -> bool` by its name, a thing to `g: thing(int)`.
It can only be called there or handed on, not kept in a `let`, a list or a struct, and its own parameters have
no `var`.

What a call changes through `&` it may not get a second time: `f(&a, &a)` and `f(&list, list)` are refused,
for both would be one place. A number that is only read is copied, so `f(&x, x)` is fine.

## 5. Time, dials, and what leans on what

`t` (seconds into the shot), `shot`, `cam`, `plan`, `spot`, `picture`, the engine's dials and your own can be
read anywhere, also deep inside functions. The compiler finds out what everything **leans on**: all that it
reads, through functions, defaults, fields, moods and looks. `onda explain NAME` shows it.

- Time is `t`, `shot.u`, `shot.e`, `shot.frame`, `~>` and `->`. `shot.length`, `shot.number` and `shot.start`
  stand still. A dial moves in a shot if what this shot gives it leans on time.
- `scenery` and `ground` may lean on nothing that moves. This is looked at shot by shot.
- `spot` is there only in `paint` `glow` `plain` `fade` `flow` `light`, `picture` only in `over` and `pass`.
- A dial cannot lean on `plan`, nor on itself.

**A `let` at the top** is worked out once for the film if it leans on nothing, once a shot if it leans on what
stands still, and once a frame if it leans on what moves. That happens always, whether somebody reads it or
not. Heavy work belongs there, and checks: `let safe = { ... stop("...") ... }`. `onda check` works out those
that stand still for the whole film, shows what they print and says where one stops. It leaves to the film
what takes long, and what only the engine can answer: `onda explain NAME` says so.

What is worked out only once, for the film or for a shot, is worked out exactly: the same numbers give the
same digits, whatever else you change in the film and whichever engine draws it. So a fall of a thousand steps
stays the fall it was. Only what the engine knows of the camera, as `plan` and `cells(...)`, may have another
last digit after a change, like all that is worked out for each picture.

**Another moment.** `x at time` is x at another moment of the same shot, with all dials as they are then:
`bird(3) at t + .7s`, `(cam.o at 0s)`. A `let` in x is worked out again for that moment, too: after
`let g = t * 2`, `(g at t - 1)` is 2 less than g. What a function was given, the names of a loop and a `var`
have only the value that they have, so before `at` they may stand in a calculation, not alone. All this does
not work in what is worked out for each stroke.

**Nothing is kept from one frame to the next**: there is no `var` at the top. A frame may be drawn alone, or
in any order. Chance is `rnd(a, b, c)`, from 0 to just below 1, always the same for the same numbers:
`pick(rnd(a, b, 9), [grass, snow])` is a choice.

## 6. Lists and tables

```onda body
var way: [vec3] = []                              // an empty list needs its type
for i in 0..9 { way += [(i, 0, 0)] }              // grows; + joins two lists
let high = [p.y + 1 for p in way]                 // a new list from an old one; also: for p, i in way
let low = [p for p in way if p.x < 5]             // only some of them
let back = reversed(way)                          // from the last to the first
let zeros: [float; 40] = [0; 40]                  // forty times the same
let middle = way[3..6]                            // a part: places 3, 4 and 5
way[0].y = 5
for p, i in way { line(p, middle[i % middle.count], .1, stone.lit) }     // the thing and its place
for c, i in "né" { print("{i}{c}") }              // the letters of a text, each a text of its own: 0n 1é
var depth: [text: float] = [:]                    // a table
depth["lake"] = 3.5
let lake = depth["lake"] else { return }          // it may not be there
for d, name in depth { print("{name}: {d} {lake}") }                     // in the order they came
```

Lists, tables, structs and vectors are values: `let b = a` is a copy, and changing `a` later does not change
`b`. A loop goes over the list as it was at the start. A list that is written out takes the type that is
wanted, else it is a `[T]`; it grows if it is a `var`. A place that is not there stops the film; `onda check`
says so before, where it can know it. A part, `xs[3..6]`, cannot be replaced as a whole. What stands in a
table can only be replaced as a whole: take it out, change that, and put it back with `m["a"] = ...`. Nobody
has to free anything.

## 7. What can fail

```onda top
fn root(x: float) -> float? {                     // a float, or the reason why there is none
  if x < 0 { return none("{x} has no root") }
  return sqrt(x)
}
fn half_root(x: float) -> float { let r = root(x) else why { print(why); return 0 } return r / 2 }
```

The caller says what happens then, and leaves: with `return`, `break`, `continue` or `stop`. `nothing?` is for
functions without a value; after `check(x) else why { ... }` it may go on. `number("2.5")` gives a `float?`
and `whole("12")` an `int?`: they take what a number looks like in Onda, without spaces or a unit.

**A function that never comes back** says so:
`fn no_way(x: float) -> never { stop("there is no way to {x}") }`. On every way it ends with `stop`, or with a
call of another such function. It may be called wherever `stop` may stand, and behind it nothing has to be
returned.

## 8. A film with a small simulation

Stones that push each other, and heat that makes the distance tremble. The whole fall is worked out before
the shot begins, so any frame can still be drawn alone. This goes to the end of the film in section 1, or
into a second file beside it:

```onda hut
struct Stone { p, way: vec3; r: float }           // where, how fast, how large
let step = 1 / 48.0                               // seconds
fn fall(before: [Stone]) -> [Stone] {             // what one step makes of all of them
  var now = before
  for s, i in before {
    var way = s.way + (0, -9.81, 0) * step
    for other, j in before {
      let gap = s.p - other.p; let pressed = s.r + other.r - len(gap)
      if i != j && pressed > 0 { way += norm(gap) * (pressed * 5) }
    }
    var p = s.p + way * step
    let low = height(p.x, p.z) + s.r * .8; let n = ground_normal(p.x, p.z, 1)
    if p.y < low {                                // it hits the ground: bounces a little, slides on
      p.y = low
      if dot(way, n) < 0 { way = (way - n * (1.35 * dot(way, n))) * .985 }
    }
    now[i] = Stone(p, way, s.r)
  }
  return now
}
let slide = {                                     // the whole of it, once, before the shot begins
  var all = [[Stone((24 + 3 * (i % 8), height(24, 8) + 9 + i * .7, 2 + 3 * (i % 5)), (4, 0, -3),
    .7 + .9 * rnd(i, 0, 1)) for i in 0..60]]
  for k in 0..=int(shot.length / step) { all += [fall(all[k])] }
  return all
}
thing stones() {
  for s, i in slide[int(t / step)] { lump(s.p, s.r, Boulder(id: i), seed: i, rough: .4) }
}
material Boulder 8 { ink = stone; traits = [.soft, .local, .facets, .nearsize, .casts] }
dial heat: float = 0                              // how far the air bends the light
pass shimmer[x, y]() -> colour {                  // once for each pixel, after the strokes
  let far = smooth(40, 300, distance_at(x, y))
  let aside = heat * picture.unit * far * wander(y / (9 * picture.unit) + t * 5, 5)
  return colour_at(x + round(aside), y)
}
shot "The stones" 4s {
  camera = Camera(from: (75 ~> 68, height(30, 0) + 13, -45),
    to: (38 ~> 48, height(40, 0) + (6 ~> 1), 2))
  sun = (-.6, .45, -.5); shadow_at = (45, height(45, 0), 0); shadow_size = 120; heat = 5
  world { stones() }
}
```

## 9. What may run on the graphics chip

`paint` `glow` `plain` `fade` `flow` `light` `kind` `path_x` `path_y`, `pass` and all that they call may use:

- numbers, vectors, colours, structs of these, and fixed lists of at most 64;
- reading lists of the top that hold only such things;
- functions that are known by name; `for`; `while`, each loop for at most 10,000 rounds;
- of the engine `rnd hash noise wander darker to_camera seen seen_ever stroke_size camera_near`, and the
  ground; in a `pass` also `colour_at` and `distance_at`.

Nothing else: no text, no growing list, no `at`, nothing that calls itself. `onda check` says where that is
not so, also if the film is drawn by the C engine. A place that is not there, a round too many, a step of 0 or
a division by a whole 0 stops the film when the C engine draws; the chip goes on with the nearest place,
without the loop, or with 0.

If the chip cannot draw a film, `onda` says why, and the C engine draws it. `onda check` says it, too, if
`engine = metal` stands in `onda.conf`. The chip does not have these yet:

- a `pass` of the film's own;
- `over` that reads the picture with `colour_at` or `distance_at`; one that only draws is no hindrance;
- a stroke that asks `seen_ever`, `stroke_size` or `camera_near`;
- a stroke that calls a function to which a list or another function is handed, such as `keys`. Work such a
  value out before, with a `let` at the top or a dial.

## 10. Libraries

Clouds, reeds, a crowd: things that others have drawn already. A library is a folder, `library/NAME/` beside
the film. `onda add reeds` puts it there, `use reeds` lets the film see it, and `onda explain reeds` lists
all it has. This is a whole one:

```onda library library/reeds/reeds.onda
// Reeds at the edge of a pond: each stands on the land and gives way to the wind.

// The wind, metres a second. A shot sets it: wind = (1, 0, 0) ~> (6, 0, 0)
export dial wind: vec3 = (2, 0, 0)
// Colours made of those of the light. If a look of the film has a row reed, that counts instead.
export ink reed = mix(look.sky[0], look.under, .4) | mix(look.haze, look.under, .6) |
  mix(look.haze, #101820, .7)
// A patch of reeds, r metres round this place. id: another number for each patch, else they are all alike.
export thing reeds(middle: vec3, r: float = 2, tall: float = 1.8, count: int = 90, id: int = 0) {
  for i in 0..count {
    let side = 360° * rnd(i, id, 1); let out = r * sqrt(rnd(i, id, 2))
    let x = middle.x + out * cos(side); let z = middle.z + out * sin(side)
    let foot = (x, height(x, z), z); let top = foot + (0, tall * (.6 + .8 * rnd(i, id, 3)), 0)
    let bent = top + given_way(i); let knee = mix(foot, bent, .5) + (top - bent) * .2
    line(foot, knee, .03, reed.shade); line(knee, bent, .02, reed.half)
    lump(bent, .05, Head(id: 256 * id + i), squash: 3.5)
  }
}
material Head { ink = reed; traits = [.soft, .casts, .nearsize]; nib = 3 }
fn given_way(i: int) -> vec3 = wind * (.07 + .02 * sin(3 * t + 40° * i)) - (0, .01 * len(wind), 0)
```

The hut of section 1 with reeds beside it:

```onda more
use reeds

shot "The wind comes" 4s {
  let y = height(30, 0)
  world { reeds((30, 0, 2)); reeds((34, 0, 6), r: 3, id: 1) }
  camera = Camera(from: (31, y + 2, -5), to: (31, y + 1.4, 4)); sun = (-.5, .25, .6); shadow_size = 14
  wind = (.5, 0, 0) ~> (7, 0, 1)
}
```

What stands behind `export` is there as if the film had it: things, functions, dials, inks, materials, moods,
types and `let`s. The rest is the library's own. If the film has the same name itself, that one counts. Where
two libraries have one, or you want both, give it another: `use reeds(wind: reeds_wind)`.

**A picture that you have** becomes such a library, too. `onda add ../fox.png` cuts it out along what is opaque in it,
writes its outline and its colours into `library/fox/` and prints how to use it:
`world { fox((0, height(0, 0), 0), size: 3) }`. It stands there as a board in its own shape, with holes and all,
painted in strokes, lit, with a shadow. A GIF moves. `--cut` cuts a drawing out of its white paper, `--name` calls it
something else. The film needs neither the file nor ffmpeg for it afterwards. A language that reads pictures there is
not: what the film draws is all in its code.

A library that is there changes no stroke of the film. Only what the film reaches is in it, and only that
counts for the 64 inks and 254 materials of a film.

**To write one**, put a folder with `.onda` files into `library/`. They see each other and the engine, and
nothing of the film but its light, as `look`, and its land: `height(x, z)`, 0 if there is none, and
`kind(p, n)`, the ink of material 1 if the film does not say it. All else comes in as an argument, also a
function: `where: fn(int) -> vec3`.

- It draws nothing by itself: what it can, it offers as `export thing`, and the film calls that in its
  `world` or `scenery`. It has no `film` `look` `shot` `ground` `world` `scenery` `casters` `light` `over` or
  `pass`.
- The most for one line is a mood that brings a world along: `export mood windy(force: float = .5) { wind =
  (9 * force, 0, 0); world { reeds((0, 0, 3)) } }`. A shot with `use windy(.8)` has all of it, and what it
  sets itself still counts.
- Its inks are made of the colours of `look`, or they suit only one light. They may read each other and
  `look`, and nothing that moves.
- Its materials have no numbers. Their seeds are made of the names of library and material: change neither.
- `library.conf` lies beside its files, with `version = 1`. If it uses other libraries itself, it names them
  there, too: `needs = wind sea`.
- A film that shows it lies in `library/reeds/example/`, and there `use reeds` works as everywhere. What one
  has to know to use it stands in `library/reeds/GUIDE.md`, whose first line says what it is.

## 11. System files

The compiler is written in Onda itself (`language/compiler/`). Such a file begins with `use system`. A film
needs nothing of this section.

A system file has no words of a film, and no time: no `at`, `~>` or `->`. What it has besides: `var` at the
top, which lives as long as the program; `byte` (0 to 255; so is `text[i]`), `short` (0 to 65535) and `long`
(64 bits); `bits(x)` and `from_bits(n)`; `extern` for what C has, `export fn` and `export struct` for what C
may use (below); and passes that run on all cores:

```onda system
var near: [float] = []
var seen_at: [int] = [0 for i in 0..10]
let rows = 16
pass count[x, y]() on cores { sum(&seen_at[int(near[y * 64 + x] * 9)], 1) }
pass clear[band](var part: near by 64 * rows) on cores {
  for i in 0..part.count { part[i] = 0 }
}
export fn frame() -> int { clear[4](); count[64, 36](); return seen_at[0] }
```

In the square brackets of a pass stand the counts: in the call how many, in the head which one. The values in
the round brackets are the same for all points, and each is what it was before the pass, also if it is a list
that the points change. The points are worked out at the same time. So what they share may only change by
`largest(&place, v)`, `smallest` or `sum` (whole numbers), which give the same in any order; one list takes
one of the three in a pass, and nothing in the pass may read it but its `count`. Or each point owns a part:
`var part: near by n` gives point k the places k * n to k * n + n - 1 and nothing else, the last part may be
shorter, and nobody else touches `near` meanwhile.

**What a place costs.** Before `xs[i]` is used, the program looks whether there is such a place. It does not
where the place is surely there: in `for i in 0..xs.count`, also with `xs.count - 1`, with
`min(xs.count, ys.count)` or a `let n = xs.count` before the loop; there also `xs[i + 1]` or `xs[i - 1]` if
the ends leave room for it, `xs[xs.count - 1 - i]` and `rows[y][x]`; and always `xs[k % xs.count]`. Nothing in
the loop may make the list longer or shorter. A function in C could do that to a list of the top, by calling
an `export fn`. So a loop that calls C takes the list as a value: `fn sum_of(xs: [float])`. A value is lent,
not copied. So while it is in use, and while `for x in xs` goes through a list of the top, C may call no
`export fn` that changes that list. If it does, the program stops there and says what to copy before.

**What a list costs.** A text, a list, a table or a struct that has one of them belongs to one owner: a `var`,
a field, a thing of a list. A second owner gets a copy, by `=`, `+=` or `[a, b]`, but what nobody needs any
more is handed on as it is. Who only looks at it gets no copy: a parameter, `==` and `in`, the list of a
`for`, a text it is put into, and a `let` as long as nothing changes what it shows. So `let row = rows[k]`
looks at the one in `rows`. Only if something changes `rows` while `row` is still needed, `row` is a copy. It
is the same with a choice: `let from = turned ? after : before`. A call of C counts as a change of all that an
`export fn` changes.

**Signs.** A text is a row of bytes, `line.count` of them, and `line[i]` is a number from 0 to 255. Beside a
byte, and where a byte is wanted, a text of one byte is its number: nobody has to know that ";" is 59.

```onda system
let ends: [byte] = [";", "\n"]
fn is_name(c: byte) -> bool = c in "a"..="z" || c in "A"..="Z" || c == "_"
export fn number_before(sign: int) -> int {        // 42 for the number of ";"
  let line = "size 42; 43"; var n = 0
  for i in 0..line.count {
    let c = line[i]
    if c == sign || c in ends { return n }
    if c in "0"..="9" { n = 10 * n + c - "0" }
  }
  return is_name(line[0]) ? -1 : byte("#")
}
```

Beside an `int` it is `byte("#")`. A letter like é has two bytes or more and is compared as a part of the
text: `line[i..i + 2] == "é"`. Such a part begins and ends between two letters, or the program stops. Letter
by letter goes `for c in line`; an accent that is a sign of its own belongs to the letter before it. A file
name or what somebody typed may hold bytes that are no letters at all: look at it byte by byte.

**With C.** `extern fn` is a function of C, `extern var` a variable, `extern let` a constant, or a variable
that nobody changes while Onda is at work, `extern struct` a struct, all by their names in C. One that ends
the program never comes back: `extern fn exit(code: int) -> never`. The C that is made of the file goes behind
the header that declares them. That should declare what Onda exports, too: then cc holds the two against each
other.

```c
typedef struct { V p[3], n[3]; uint8_t mat, bits; } Tri;
typedef struct { Tri *tris; int n_tris, max_tris; } Scene;
typedef struct { float t; Scene *scene; V ink[32][3]; } Frame;
typedef struct { V along; float s, t; } Run;
enum { LOCAL = 64 };
V path_dir(float z);
Run run_of(const Frame *f, int number, V p);
```

```onda system
extern struct Tri { p: [vec3; 3]; mat: byte }
extern struct Scene { tris: [Tri; n_tris]; n_tris: int }
extern struct Frame { scene: &Scene; ink: [[vec3; 3]; 32] }
extern struct Run { along: vec3; s, t: float }
extern let LOCAL: int
extern fn path_dir(z: float) -> vec3
export fn run_of(f: Frame, number: int, p: vec3) -> Run {
  let t = f.scene.tris[number]                    // looks at it and copies nothing
  let along = t.mat == LOCAL ? f.ink[0][1] : path_dir(p.z)
  return Run(along, dot(p, along), t.p[0].y)
}
```

Such a struct stays that of C. Here stand only the fields that are used, in any order, and cc holds them
against the header: `in C, Tri.mat is no uint8_t`. A `byte` is a `uint8_t`, a `short` a `uint16_t`, a `long`
an `int64_t`, and an `int` may be `unsigned` there. `&Scene` is a pointer to one, `[Tri; n_tris]` a pointer to
as many as the field `n_tris` says, or to none if that is below 0. A parameter is a `const Run *`, with `var`
a `Run *`; what is given back is a copy.

- What a pointer leads to is only read. C lends it until the exported function has returned: so nothing with a
  pointer is kept at the top or given back, and only C makes a struct that has one.
- C answers for what nobody here sees: that a pointer leads somewhere, that a count is right, and that both
  stay so until then.
- An `extern var` may be another one after every call of C. So a name for a part of it is a copy if C is
  called while it is used, and to hand it to a function that calls C is a mistake. An `extern let` has none of
  that.
- `Run(...)` needs every byte by its name: all fields, and no gap between two of them. Else the C does not
  compile: give the gap a name there. A struct that has no name in C needs one, too.

Numbers, `bool`, vectors, colours, enums, structs of these and lists of fixed length go both ways. An
`extern fn` also takes functions, and takes and gives texts, other lists and tables. In C a `[float]` is an
`L_float`: its things are at `.p`, their count is `.n`. C may lend one that it keeps, as
`(L_float){p, n, PART_}`: it is looked at where it is, and copied where it is kept or changed. C that needs
these types includes the written text itself. There `BORDER_` stands before each `extern fn` and `export fn`:
after `#define BORDER_ static` they are seen only in that file.

A `let` at the top is worked out at the start and may not read a `var`. Where a `long` is wanted, a number
that is written out is one: `let b: long = 1 << 40`. But `n * n` of two `int` is worked out in 32 bits, and to
use it as a `long` is an error: write `long(n) * n`.

## 12. Grammar

`{ x }`: any number of times, `[ x ]`: or not, quotes: signs. `NL` is a line's end or `;`, and may be missing
before and after `}`; one before `else` does not count. In a body the `NAME` of a `let` and of a `for` may be
`_`: a value that nobody needs. A `\` at the end of a line inside a TEXT, the line's end and the spaces that
follow count as nothing.

```
file   = { ( "use" "system" | library | film | ink | look | material | dial | let | block | function
           | struct | enum | mood | shot | border ) NL }
library = "use" NAME ["(" NAME ":" NAME { "," NAME ":" NAME } ")"]      # the library's name first, then yours
film   = "film" TEXT "{" settings "}"
ink    = "ink" NAME [formula] { "," NAME [formula] }           formula = "=" expr "|" expr "|" expr
look   = "look" NAME "{" { (NAME colour { "|" colour } | "rest" "from" NAME { "," NAME }) NL } "}"
colour = NUMBER NUMBER NUMBER | HEX              dial = "dial" NAME ":" type "=" value
let    = ("let" | "var") NAME [":" type] "=" value
material = "material" NAME [NUMBER] ["(" params ")"] "{" settings "}"
block  = ("scenery" | "world" | "casters" | "over") body | "light" "(" NAME ")" body
         | "ground" "{" { (function | setting) NL } "}"
function = (("fn" | "thing") NAME | "pass" NAME "[" NAME { "," NAME } "]") "(" params ")"
           ["->" type] ["on" ("chip" | "cores")] ("=" expr | body)
border = "extern" ("var" | "let") NAME ":" type | "extern" head | "given" head ["=" expr | body]
         | "extern" "struct" NAME "{" { NAME { "," NAME } ":" (type | "&" NAME) ["=" expr] NL } "}"
         | "export" (function | struct | enum | ink | material | dial | let | mood)
head   = "fn" NAME "(" params ")" ["->" type]
param  = ["var"] NAME { "," NAME } ":" type ["=" expr] | "var" NAME ":" NAME "by" expr
struct = "struct" NAME "{" { fields NL } "}"     params = [ param { "," param } ]
enum   = "enum" NAME "{" NAME { ("," | NL) NAME } NL "}"
fields = param { "," param }                    mood = "mood" NAME ["(" params ")"] "{" settings "}"
shot   = "shot" TEXT expr "{" settings "}"       settings = { setting NL }
setting = NAME "=" value | let | "use" NAME ["(" args ")"] | ("world" | "scenery" | "casters") body
type   = (NAME | "[" type [";" expr | ":" type] "]"
         | ("fn" | "thing") "(" [type { "," type }] ")" ["->" type]) ["?"]
value  = expr | body                             body = "{" { statement NL } "}"
statement = let ["else" [NAME] body] | call ["at" expr] ["else" [NAME] body] | "break"
          | "return" [expr] | expr ("=" | "+=" | "-=" | "*=" | "/=" | "%=") value | "continue"
          | "while" expr body | "if" expr body { "else" "if" expr body } ["else" body]
          | "for" NAME ["," NAME] "in" expr ["by" expr] body
          | ("group" expr | "place" "(" args ")" | "layer" expr) body
expr   = expr ("at" | OPERATOR) expr | expr "?" expr ":" expr | ("-" | "!" | "&") expr | call
         | expr "." NAME | expr "[" expr { "," expr } "]" | "(" expr { "," expr } ")" | TEXT
         | NUMBER [UNIT] | "[" [expr { "," expr } [","]] "]" | HEX | ["."] NAME | "[" ":" "]"
         | "[" expr "for" NAME ["," NAME] "in" expr ["by" expr] ["if" expr] "]" | "[" expr ";" expr "]"
         | expr ("~>" | "->") expr ["from" part "to" part]          part = NUMBER "%" | expr
call   = expr "(" args ")"                       args = [ [NAME ":"] expr { "," [NAME ":"] expr } ]
```

## 13. Common mistakes

| Written | What the compiler says |
| --- | --- |
| `i / 14` | both sides are whole numbers. For a share write / 14.0, for whole steps div(a, b) |
| `y += 1` | y keeps its value. To change it, declare it with var |
| `lump(p, 1, Rock)` | part of lump wants a part made of this material: write Rock() or Rock(id: 1) |
| `scenery { ... (t, 0, 0) ... }` | scenery stands still for the whole shot, and this leans on t |
| `spot.luck` in a `world` | spot is not there yet. A stroke is painted in paint, glow, plain, fade and light |
| `fn f(x: float) -> float { x * 2 }` | this value is made and not used. Is there a return missing? |
| `paint = (1, 1, 0)` | a colour is written rgb(1, 1, 0) |
| `paint = stone` | an ink has three: name.lit, name.half or name.shade |
| `angle: 46` for a camera | the angle of the camera is more than a full turn. Do you mean 46°? |

**Where is it in the picture, and when?** A `let` can say so. `to_picture` counts in pixels of the picture
that is drawn, which is larger than the video; as shares they hold for every `--size`. It prints whenever a
frame is drawn: `onda still 0` is enough.

```onda top
let probe = {                                     // the top of a mast, 1.5 s into the shot
  let q = to_picture((0, 12, 4)) at 1.5s
  let across = q.x / (2 * cam.cx); let down = q.y / (2 * cam.cy)          // inside the picture: 0 to 1
  print(q.z > 0 ? "{across:.2} across, {down:.2} down" : "behind the camera")
  return 0
}
```
