# camera: moves that work, how to frame, and what stands in the way

```onda hut
mood bright() { sun = (-.6, .45, -.5); clouds = true; shadow_size = 90 }
let top = (0, height(0, 0), 0)                    // where the subject stands
fn on_trail(z: float) -> vec3 = (trail_x(z), height(trail_x(z), z), z)

shot "Pass" 4s {                                  // sideways past it, the aim stays
  use bright()
  camera = Camera(from: top + (-34 ~> 6, 7, -44), to: top + (0, 5, 0))
}
shot "Closer" 4s {                                // the angle narrows as well: it grows against the hills
  use bright()
  camera = Camera(from: top + (-14, 12 ~> 6, -70 ~> -34), to: top + (0, 5, 0), angle: 46° ~> 38°)
}
shot "Rise" 4s {                                  // from low in the grass up to a view of the land
  use bright()
  camera = Camera(from: top + (12, 2 ~> 40, -36 ~> -62), to: top + (0, 5 ~> 0, 0), angle: 44°)
}
shot "Round" 4s {                                 // part of a circle; -90° is in front, towards -z
  let a = -130° ~> -60°
  use bright()
  camera = Camera(from: top + (48 * cos(a), 14, 48 * sin(a)), to: top + (0, 5, 0))
}
shot "Alongside" 4s {                             // rides with what moves, and looks a little ahead of it
  let p = on_trail(-90 + 7 * t)
  use bright()
  camera = Camera(from: p + (-9, 4, -7), to: p + (0, 1.5, 4), angle: 48°, shake: .2)
  world { box(p + (0, 1.2, 0), (.9, .8, 1.5), Hut(id: 9, traits: [.nearsize])) }
}
shot "Several stops" 6s {                         // pairs (second, value); a value may be a place
  use bright()
  camera = Camera(from: top + keys(t, [(0, (-40, 20, -60)), (3, (-10, 5, -30)), (6, (18, 6, -34))]),
    to: top + keys(t, [(0, (0, 0, 0)), (3, (0, 4, 0)), (6, (2, 5, 0))]))
}
```

Append it to a new film, then `onda sheet 2-7`. Take the one shot you need, and one move for each shot.

**Settings**
- `a ~> b` goes over the whole shot with soft ends, `a -> b` evenly: for a ride and for a cut in full motion.
  `5 ~> 9 from 1s to 3s`, in brackets inside a call. `keys` rests at its ends; `ends: .running` does not.
- `angle`: from top to bottom, 40° if left out. 30° presses the depth together, 55° makes near things large.
- **How large is it?** At 40° the picture shows .73 of the distance from top to bottom, 1.3 of it from side to side.
  Something 9 m high fills a third of the height from 9 / (.73 / 3) = 37 m away.
- `shake`: .2 a hand, 1 an earthquake. `roll`: 3° to 8° in a curve.
- `hold = 2` in a shot draws 12 pictures a second: for quick action.
- Low (1 to 3 m over the ground) makes things tall; high shows the land. Aim below the subject's middle and it stands
  in the upper half, before the sky.

**What goes wrong**
- *Something stands in the way.* Scenery is strewn without asking the camera. In `for c in cells(...)` leave out what
  comes near its way, `if c.near < 25 { continue }`, and what stands between it and the subject: `hides_hut` in
  `film.onda` looks along `plan.cams` for that. It shows in the sheet.
- *The camera jumps up or trembles near the ground.* It is held .7 m above the land. Give its height as
  `height(x, z) + 3`; on rough ground take the height of a few fixed places instead, or it nods.
- *The angle is more than a full turn*: `46` was written for `46°`.
- *Far things look washed out, or strokes are giant*, after a way from very far to very near: `onda guide one-take`.
- *The move feels nervous.* The aim swings as well as the place. Hold one of them still.
