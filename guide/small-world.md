# small-world: a beetle's view of moss and mushrooms, built ten times and more too large

This takes the place of all in a new film but its colours and materials. Here 1 cm of the real thing is 1 m.

```onda land
ground { fn height(x, z: float) -> float = 7 * noise(x / 60, z / 60, 2) + 2.5 * noise(x / 17, z / 17, 3) }
let cap = [(0, -.2), (2.4, .2), (3.6, .1), (4, .7), (3.5, 2.1), (2, 3.2), (0, 3.6)]
thing mushroom(p: vec3, size: float, lean: float, id: int) {
  place (p, turn: lean, axis: (0, 0, 1), size: size) {
    revolve((0, 0, 0), [(1.3, -1), (.8, 1.5), (.7, 4), (.95, 6.3)], Stalk(id: id))
    revolve((0, 6, 0), cap, Cap(id: id), sides: 32)
  }
}
thing blade(foot: vec3, tall, lean: float, id: int) {                  // of grass: a band that narrows and bends
  let sway = .05 * tall * sin(1.3 * t + foot.x / 9 + id)               // all in one wind, one after the other
  let bend = (lean * tall + sway, 0, .2 * lean * tall)
  let way = [foot + bend * (k * k / 36.0) + (0, tall * (k / 6.0) * (1 - .3 * abs(lean) * k / 6.0), 0) for k in 0..=6]
  for k in 0..6 {
    let a = .55 * (1 - k / 6.2); let b = .55 * (1 - (k + 1) / 6.2); let n = norm((-.3, .4, -1))
    quad(way[k] - (a, 0, 0), way[k] + (a, 0, 0), way[k + 1] + (b, 0, 0), way[k + 1] - (b, 0, 0), n, Blade(id: id))
  }
}
material Cap 40 { ink = wall; traits = [.soft, .casts, .local]         // white spots: the paint asks for the place
  paint = domes(spot.local.x / 1.3, spot.local.z / 1.3, 4) > .88 && spot.local.y > .6 ? smoke[spot.tone] : wall[spot.tone] }
material Moss 44 { ink = grass; traits = [.soft] }
material Stalk 41 { ink = smoke; traits = [.soft, .casts] }
material Blade 42 { ink = leaf; traits = [.casts, .local] }
scenery {                                         // cushions of moss: bumps that the ground cannot have
  for i in 0..90 {
    let x = 44 * rnd(i, 1, 5) - 22; let z = 34 * rnd(i, 2, 5) - 20; let r = 1 + 2.4 * rnd(i, 3, 5)
    if hypot(x + 8, z + 28) > 10 { lump((x, height(x, z), z), r, Moss(id: i), squash: .55, rough: .35, seed: i) }
  }
}
world {
  for m, i in [(0, 0), (6.5, 5), (-7, 7)] {
    mushroom((m.x, height(m.x, m.y), m.y), pick(i / 3.0, [1.2, .8, .6]), 5° * (i - 1), i + 1)
  }
  for i in 0..260 {
    let x = 90 * rnd(i, 1, 1) - 45; let z = 75 * rnd(i, 2, 1) - 12
    if abs(x) < 9 && z < 14 { continue }          // free sight of the mushrooms
    blade((x, height(x, z) - .5, z), 10 + 14 * rnd(i, 3, 1), .8 * rnd(i, 4, 1) - .3, i)
  }
}
shot "The small world" 6s {
  camera = Camera(from: (-10 ~> -6, height(-8, -30) + 4, -30), to: (0, 9, 0), angle: 44°)
  sun = (-.6, .55, -.35); shadow_size = 45; shadow_at = (0, 4, 4)
  fog = Haze(near: 24, far: 90, most: .85); haze = rgb(.66, .84, .62)
  sky = [mix(rgb(.86, .94, .66), rgb(.34, .66, .48), i / 6.0) for i in 0..7]              // green light, no horizon
}
```

**How large to build it.** So that the subject is 3 to 15 m tall: the camera stays .7 m above the land, the ground
has squares of 3 m, and shadows show things down to 1/400 of `shadow_size`.

| Real | Build 1 cm as | The camera stands |
| --- | --- | --- |
| a moss, an ant | 5 m | 1 to 4 m high |
| a mushroom, a snail, an acorn | 1 m | 2 to 6 m high |
| a table, a toy town | .1 m | 3 to 10 m high |

**What makes it look small**
- Haze near and in the colour of the leaves, not blue: `fog = Haze(near: 24, far: 90)`. No clouds, no mountains.
- What is larger than the picture: blades and stalks cut off above. Low camera, looking a little up.
- Quick and light looks small. At 1 m for 1 cm a drop falls a hundred times as fast: `9.81 * 100`.

**What goes wrong**
- *Things sink in or float.* Bumps under 6 m are lost in the ground: build them as `lump`, stand things on `height(x, z)`.
- *No shadow under it.* `shadow_size` is left at 230: take the size of the scene.
- *It looks like a wood of giant mushrooms.* The horizon is in the picture: more haze, a green `sky`.
