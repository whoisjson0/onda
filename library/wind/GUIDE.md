# wind: one wind for the whole film, with gusts and a front that runs over the land

```onda
use wind
shot "The front" 8s {                                 // at 4 s it is half way along a row of reeds
  let hill = height(-14, -16); wind = (mix(2, 24, smooth(3, 3.3, t)), 0, 3); gusts = .5; wind_front = (-32, hill, -16)
  camera = Camera(from: (-14, hill + 3, -38), to: (-14, hill + 2.5, -16), angle: 50°); sun = (-.6, .45, -.5)
  world { for i in 0..90 {
    let x = -30 + .36 * i; var p = (x, height(x, -16 + i % 3) - .1, -16 + i % 3); let v = wind_at(p + (0, 3, 0)) * .055
    for j in 1..5 { let q = p + norm(v * j * j * .25 + (0, 1, 0)) * .9; line(p, q, .13 - .025 * j, leaf.shade, Pen(min: 1.5)); p = q }
  } }
}
```

At 4 s a storm breaks loose. Without a word from the film a light breeze blows. Rain, clouds, cloth and all that flies read this wind by themselves. Your own things read it so:

```onda
world {
  let top = (0, 8, 0); let v = wind_at(top); line(top, top + v * .2, .15, rgb(1, .42, .26))        // a ribbon
  for i in 0..90 {                                                                              // leaves, let go at 1 s
    let p = (-40 + 50 * rnd(i, 1, 5), 5 * rnd(i, 2, 5) + 3, -30 + 50 * rnd(i, 3, 5)); let q = p + wind_blown(p, 1)
    if t > 1 { line(q, q + (.3, .1, .2), .15, rgb(.98, .80, .22)) }
  }
}
```

| Set by film, mood or shot | Without it | What it does, useful values |
| --- | --- | --- |
| `wind` | (3, 0, 1) | metres a second, 10 m above the ground. 3 a breeze, 8 fresh, 15 trees bend, 25 a storm, 40 a hurricane |
| `gusts` | .35 | 0 even, .35 lively, .7 a storm, 1 wild: it nearly stops, then half as much again |
| `wind_front` | (0, 0, 0) | the place where a change of `wind` comes at the moment you say. Take what the shot is about |
| `wind_take` | (0, 0) | for shots with the same `take = 1`: the seconds of the film at which the take begins and ends, `(12, 20)` |

| Read it with | |
| --- | --- |
| `wind_at(p)` | the wind there and now |
| `wind_blown(p, since)` | how far the air has gone since that second. What was let go at p is now at p + this |
| `wind_then(p, time)` | the wind at another second of the shot, for what you work out before the shot in a `let` at the top |
| `wind_run(p, since, until)` | how far the air goes between two seconds |
| `wind_most` | the strongest wind of the shot; gusts and fronts run its way |

A thing of yours that shall take a wind of its own passes it on: `thing kite(p: vec3, wind: vec3 = wind)`, inside `wind_at(p, wind)` and `wind_blown(p, since, wind)`. Left out it is the film's, `(0, 0, 0)` is still air.

**How it blows.** At 1 m .7 of `wind`, at 100 m 1.4 times, at 900 m 2.1 times. Gusts come with a hard edge and let go slowly; far up they even out. A change runs over the land at nine tenths of the shot's strongest wind, at least 8 m/s: at 24 m/s it needs 5 s for 100 m. A slow change (`8s` and more) is a swelling, a quick one (half a second) a front.

## What goes wrong
- **Nothing happens at the moment you said.** The place stands far from `wind_front`. Upwind it is earlier, downwind later.
- **What flies swims or jumps.** Give `wind_blown` the place where the thing began, always the same one, never where it is now,
  and a wind of its own that stays the same. Do not write `wind_at(p) * t`: that jumps with every gust.
- **It flies through the ground.** The wind knows no weight. Use `bodies` for what falls, or hold p.y above `height`.
- **It slows down the film.** `wind_then` in a `let` at the top, not `wind_at`: that is worked out in every picture.
- **A cut.** The gusts run on across it, `wind_blown` counts the seconds of its own shot. In a take that is cut (`take = 1`)
  set `wind_take` in all its shots, let `wind` go by `shot.start + t`, and count what flies from `second - shot.start`.
- **The wind turns right round in a shot.** The front keeps the direction of the strongest wind. Better two shots.

## What it costs
No triangles. A call takes about a microsecond on one core of an old processor (i7-4790). It may stand in a `paint` or a `flow`, on the
graphics chip, too: `paint = len(wind_at(spot.p)) > 9 ? grass.lit : grass.half` shows the gusts running over a meadow.
