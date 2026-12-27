# weight: things that tip, fall, bounce and roll: worked out once, then read by time

```onda hut
let steps = 48                                    // a second
fn tipping(tall, until: float) -> [float] {       // the angle of something that tips over its lower edge
  var all = [1.5°]; var speed = 0.0               // it leans a little at the start
  for i in 0..10 * steps {
    speed += 1.5 * 9.81 / tall * sin(all[i]) / steps
    if all[i] >= until && speed > 0 { speed *= -.2 }                   // it strikes, and springs back a little
    all += [min(all[i] + speed / steps, until)]
  }
  return all
}
struct Body { p, way: vec3; turned: float = 0 }   // where, metres a second, how far it has rolled
fn flying(from: Body, r: float) -> [Body] {       // the path of something round
  var all = [from]
  for i in 0..10 * steps {
    var b = all[i]; b.way.y -= 9.81 / steps; b.p += b.way / steps
    if b.p.y < height(b.p.x, b.p.z) + r {         // it hits the ground
      let n = ground_normal(b.p.x, b.p.z, 1); b.p.y = height(b.p.x, b.p.z) + r
      b.way = (b.way - n * (1.35 * min(dot(b.way, n), 0))) * .99       // springs back; rubs along the ground
    }
    b.turned += hypot(b.way.x, b.way.z) / r / steps; all += [b]
  }
  return all
}
let edge = (18, height(18, -8) - .2, -8)          // it tips over this edge, towards +x
let slope = atan2(height(18, -8) - height(26, -8), 8)
let leans = tipping(9, 90° + slope)
let ball = flying(Body((6, height(0, 0) + 9, -12), (3, 2, -2)), .9)
material Slab 40 { ink = stone; traits = [.casts, .local] }
material Ball 41 { ink = wall; traits = [.soft, .casts, .local, .nearsize] }
shot "Weight" 6s {
  camera = Camera(from: (17, height(17, -40) + 9, -44), to: edge + (0, 3, 0))
  sun = (-.6, .45, -.5); clouds = true; shadow_at = edge; shadow_size = 50
  world {
    place (edge, turn: -mix(leans, t * steps), axis: (0, 0, 1)) {      // minus: from y towards +x
      box((-.8, 4.5, 0), (.8, 4.5, 1.6), Slab(grain: .y, id: 1))
    }
    let b = ball[min(int(t * steps), ball.count - 1)]
    place (b.p, turn: b.turned, axis: cross((0, 1, 0), b.way)) { lump((0, 0, 0), .9, Ball(id: 2), rough: .2) }
  }
}
```

**Settings.** From 1.5° to the ground: 2 m tall 1.8 s, 5 m 2.8 s, 9 m 3.8 s, 20 m 5.6 s, 40 m 8 s; from 5° a quarter
less. To begin 2 s later read `t * steps - 96`. Springing back: stone `-.1` and `1.15`, a ball `1.7`. `.99` is for
each step on the ground: `.9` stops it soon. Wind: `b.way += (8, 0, 0) / steps`; what is light also loses speed in the
air: `b.way *= .97`. Many: `[flying(Body(...), .5) for i in 0..100]`, each with its own start from `rnd(i, 0, 1)`; that
costs next to nothing. Bodies that push each other: `onda add bodies`.

**What goes wrong**
- *It looks light.* `~>` and `keys` end softly, but a fall is fastest when it strikes. And give the blow an
  answer: dust (`powder`), `shake` for a fifth of a second.
- *Is the fall right?* 9 m tall: 1.4° in the first second, 104° a second when it strikes; 20 m: .6° and 70°.
- *It only leans on the house.* It strikes too soon, while it is slow. Put it farther off: for a tree 3 m were enough.
- *A tree folds like rubber.* Wood bends only until it breaks. From then on all above the break is one stiff body: one
  `place (break, turn: ...)` with one angle of `tipping`, slow at first.
- *It hovers or sinks in.* It must turn round the edge that stays on the ground: (0, 0, 0) in its `place`.
- *It strikes at the wrong moment.* Change what goes in (height, lean, wind), never values of the list.
- *The sheet does not show it.* `onda sheet 10-12 --every 2`: only that stretch.
