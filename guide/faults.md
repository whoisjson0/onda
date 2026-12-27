# faults: it looks wrong, or it jumps: how to find out why

    onda still 3.5 --size 640x360 --pass 1        # the model: is it there, is it whole, where does it stand?
    onda still 3.5 --size 640x360 --pass 2        # colour, light and shadow: a fault here is in paint, look or sun
    onda still 3.5 --size 640x360 --pass 3        # marks on the ground, lines and powder, too
    onda sheet 1 --all                            # every jump, not only the 8 worst
    onda what 3.5 50%,40%                         # what is there: thing, line, light, whose shadow; or 640,360 in points
    onda why Door 3.5                             # one does not see it: is it there, what hides it, or where is it?
    onda still 3.5 --without Hut                  # what is behind it; --only Hut: that alone; also sheet, render
    onda explain NAME                             # what it leans on: does it move at all, and where is it set?

A fault that is there in pass 1 is in the shapes, one that first shows in pass 2 in the colours, in 3 in the marks.

**Where is it?** `onda ask "why_not((0, height(0, 0) + 4, 0), 4)" 9.5` says it, with this function in the
film. It goes through a thing's questions in their order:

```onda hut
fn why_not(p: vec3, r: float) -> text {
  let q = to_picture(p); let x = q.x / (2 * cam.cx); let y = q.y / (2 * cam.cy)
  if q.z < 0 { return "behind the camera" }
  if !seen(p, r) { return "outside the picture: {x:.2} across, {y:.2} down" }
  if p.y + r < height(p.x, p.z) { return "under the ground, by {height(p.x, p.z) - p.y:.1} m" }
  for k in 1..60 {                                // does the land stand before it?
    let s = mix(cam.o, p, k / 60.0); if height(s.x, s.z) > s.y { return "behind a hill, {len(s - cam.o):.0} m away" }
  }
  return "{x:.2} across, {y:.2} down, {r / q.z * cam.zoom / cam.cy * 100:.1} hundredths of the height large"
}
```

**One sees nothing of it**
| | |
| --- | --- |
| all right by `why_not`, not in pass 1 | something stands before it, or its `thing` is not called in `world` or `scenery` |
| a `line` or `powder` is missing in pass 1 or 2 | they are drawn from pass 3 on |
| `onda still` says "are no numbers" | `pow()`, `sqrt()` of less than 0, `acos()` beyond 1, or 0 / 0: `max(x, 0)` in it |
| very small | under .3 hundredths a shape is lost: a `line` with `Pen(min: 1.5)`, or make it larger |
| there, but nobody notices it | same tone as what is behind it: look at pass 2, change one of the two |

**It jumps** (`onda sheet` gives moment and place, also of lightning and blows that you want; draw a still of it and
one of .05 s before)
| What one sees | Why |
| --- | --- |
| a whole wall or roof changes its colour | its light passed a limit: `onda guide instead` |
| a thing is there at once | an `if t > 3`, `% 1` of a puff that is not yet pale, a `cells` or `seen` limit |
| the strokes of a thing are new | its `id`, number of sides or corners changed; or it moves and lacks `.local` |
| strokes grow or crawl | the camera goes from far to near: every material `.lifts`: `onda guide one-take` |
| a far ridge changes its colour | haze comes in seven steps: `haze = .999` and `.lifts` in its material |
| a thing leaps | two pieces of a movement do not meet: `onda ask` for it at the seam, or use one `keys` |
| a curtain or wipe runs crooked over the picture | it goes by the place in the world. `to_picture(spot.p).x / (2 * cam.cx)` is 0 at the left, 1 at the right |
| a surface flickers against another | both lie in the same place: move one some centimetres forward |

**It looks poor**
| | |
| --- | --- |
| flat | light from behind the camera, no haze, nothing near: `onda guide light`, `onda guide depth` |
| busy | too many small things: fewer, larger; `plain = true` on wide ground |
| a shadow that ends in a straight line on the land | the map of far shadows ends there: `onda guide one-take` |
| dirty dark patches | shade on shade: a second light in the paint, `.nocrease`, `.noedge` on soft things |
