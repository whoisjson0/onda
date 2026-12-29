# instead: what one tries first and is not told is wrong, and what to write instead

What `onda check` refuses it explains. Here is what passes and then looks wrong.

```onda hut
fn blended(i: Ink) -> colour {                    // instead of i[spot.tone] on large flat walls
  let l = spot.shadow ? -1 : spot.light + .1 * spot.luck
  return l > .3 ? mix(i.half, i.lit, smooth(.3, .5, l)) : mix(i.shade, i.half, smooth(-.05, .15, l))
}
thing splash(p: vec3, age: float, seed: int) {    // instead of powder: drops that fly. From about 15 m away
  if age < 0 || age > 1.6 { return }
  for i in 0..260 {
    let a = 360° * rnd(seed, i, 1); let out = 2.4 * rnd(seed, i, 2); let up = 3 + 9 * rnd(seed, i, 3)
    let way = (cos(a) * out, up - 9.81 * age, sin(a) * out)
    let q = p + (cos(a) * out * age, up * age - 4.9 * age * age, sin(a) * out * age)
    if q.y > p.y { line(q - way * .05, q, .13, smoke.lit, Pen(min: 1.2, most: 8, taper: true)) }
  }
}
material Barn 40 { ink = wall; traits = [.casts]; paint = blended(wall) }
shot "Instead" 4s {
  let hill = height(0, 0)
  camera = Camera(from: (12, hill + 6, -46), to: (10, hill + 5, 0))
  sun = (-.8 ~> .4, .5, -.3); clouds = true; shadow_size = 60; shadow_at = (10, hill, 0)
  world { box((17, hill + 3, 0), (5, 5, 4), Barn(id: 1)); splash((6, hill, -14), t % 2 - .2, 1) }
}
```

| You want | One tries | Better |
| --- | --- | --- |
| clouds, rain, smoke, fire, spray, the sea, trees, cloth, cliffs | to build it | `onda add` lists what is ready; look there first |
| a drawing or a photo that is there already | to build its shapes by hand | `onda add fox.png`: it stands in the world as a board in its shape. `--cut` takes away white paper |
| a wood, a meadow, waves, birds, clouds | one of a kind | many, of several sizes, near and far. One alone only if the story is about that one |
| weather | one cloud | the whole sky: `use cloudy(.5)` of `onda add cumulus`; a storm leaves less than a tenth of it bare |
| lightning | `flash`: the whole picture in three colours | `look = mix(night, bright, k)` and `cloud_light` for .1 s, a bolt of `line`s |
| a flat wall, a metal plate in turning light | `ink = wall`: all of it changes at once | `ragged = .15` in its material: stroke by stroke; or `blended`, above; also instead of `min()` or a limit in a paint |
| stripes, sharp edges | `revolve` with each pair once: it is smooth | the pair twice, or a paint by `spot.local.y` |
| strokes round a turned body | `unrolled: true`, and `spot.local` as before | it is now (metres round, metres along, radius): angle `x / z` |
| spray, splashes | `powder` (a lump), `lump` (stones) | `splash`, above; near the lens a torn `skin` with `fade` |
| smoke, steam | many `powder` in one place: one flat disc | `onda add smoke`; or few, small, far apart, rising at different speeds; `turn` grows |
| rain, mist | thousands of `line`s; a flat sheet | sheets with `fade` one behind the other (manual, 2), or `onda add` |
| a thin veil | `fade = .85` in a dark colour: single dashes | about half missing, a colour near to what lies behind, `nib = 3` |
| a cliff | a steep `height`: squares of 3 m, smooth | a `skin` before it: `onda guide ground` |
| a room, a clockwork, space | a dark `ground` | no `ground { }`; `sky`, `haze`, `sun` of the look in one dark colour |
| a second light | another `sun` | `light(c)`: `onda guide night` |
| shine on metal, wet stone | `spot.light` is dull light | the wheel in the manual, 2: `brushed()`, from `sun` and `cam.o` |
| water | a blue `quad` | a paint that asks `sky_at` for the mirrored way : `onda guide water` |
| blue evening from orange | `mix(blue, orange, k)`: grey | a violet or rose look between them |
| a camera that goes on at the end | `keys`, which rests there | `keys(..., ends: .running)`, or stops outside the shot |
| the same thing many times | the same `id` | `id: i`; and for chance `rnd(i, 0, 1)`, whole numbers only |
| a picture that remembers | a `var` at the top | a list worked out once, read by time: `onda guide weight` |

**What costs a try each, though `onda check` says it clearly:** `? :` takes no `{ }` block (use `if`, or a `fn`); texts
join inside a text, `"{a}{b}"`; a function is made at the top, not in a call, so what `skin` needs beyond row and column
goes through `mesh` and a list; there is no `sq(x)`, `x++`, `xs.length`, `range(n)`: `x * x`, `x += 1`, `xs.count`, `0..n`.
