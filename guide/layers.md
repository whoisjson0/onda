# layers: what lies in front of what, how to see it, and layer N { ... }

    onda layers 1:18.5                            # the picture taken apart: how far each thing is, what goes through what
    onda sheet 2                                  # says at its end which veils go through something or stand still
    onda what 1:18.5 640,360                      # what one sees at this place, how far away, and what is behind a veil

The distance decides what covers what. Where it says the wrong thing, a layer says the right one:

```onda hut
material Rain 60 { ink = smoke; traits = [.noedge, .nocrease]; nib = 3; length = 20
  flow = falls(); paint = smoke.shade; fade = .6 }
fn falls() -> Course = Course(s: spot.p.y + 45 * t, t: spot.p.x)                 // it falls 45 m a second
thing curtain(z: float) { quad((-90, -5, z), (90, -5, z), (90, 90, z), (-90, 90, z), (0, 0, -1), Rain()) }
thing cloud(p: vec3) { for k in 0..5 { lump(p + (9 * k, 3 * (k % 2), 0), 10, Puff(id: k)) } }
material Puff 61 { ink = smoke; traits = [.soft] }
shot "Rain" 4s {
  let y = height(0, 0)
  camera = Camera(from: (0, y + 6, -60), to: (0, y + 22, 40), angle: 50°)
  world {
    curtain(20)
    layer 1 { cloud((-20, y + 45, 60)) }          // farther than the rain, and yet before it
  }
}
```

- A number from -2, behind all, to 2, before all. What is in no layer is in 0, and so is the ground. The number may
  be worked out: `layer t < 3 ? -1 : 1 { ... }`. Of two inside each other the inner one counts.
- Layer -1 also goes behind the land, for that is in layer 0: where hills stand in the picture, lift the cloud instead.
- Inside one layer the distance decides. Shapes, veils, lines, `powder` and the `draw_` things of `over` take part.
- Only what covers what changes. Haze, sizes, focus and shadows go by the true place: so a thing 20 m away in layer -1
  still has the strokes and the colours of a near one. If that shows, move it instead.
- In a film in C: `f->layer = -1; curtain(f, 20); f->layer = 0;`

**The four usual faults**

| What one sees | Why | What helps |
| --- | --- | --- |
| rain in front of the cloud it falls from | its curtain hangs nearer than the cloud | hang it below or behind the cloud; or `layer 1 { ... }` round the cloud |
| a flat veil cuts a hill or a cloud in two, along a straight line | rain and mist are thin surfaces, the body is round and goes through | end its `fade` before the body begins, or give one of the two a layer; if it is meant, as mist among trees: `traits = [.through]` |
| the strokes of rain or mist stand still, some come and go | only `fade` moves, the strokes lie on a surface that does not | `flow` with the time in `s`, as in `falls()` above |
| a hill or a tree cuts into a title | the title stands in the landscape | `layer 2 { ... }` round the title; so nothing crosses it |

**How to choose**
1. Is it in the wrong place? Then move it: a layer is for what is right where it is and is still covered wrongly.
2. Give a layer to the one thing that is wrong, not to all things. Three layers are enough for nearly every picture.
3. A thing that comes from behind to the front changes its layer while nothing touches it, or one sees it leap.
4. What is in layer 1 covers every tree and post before it, too: lift what has only sky round it.
