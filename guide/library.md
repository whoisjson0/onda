# library: how to make one of your own: a thing that every film can use with one line

What you want to have in a second film goes into the folder `library/NAME/` beside `film.onda`. Look at `onda add` first.
`onda new library -n balloon` makes the frame of one, with an example that draws. This is one filled in:

```onda library library/balloon/balloon.onda
export ink silk  = #FF5A48 * look.sky[0] | #C83C68 * look.sky[1] | #5A2480 * look.sky[2]      // lit | half | shade
export ink cloth = mix(look.sky[0], #FFFFFF, .3) | mix(look.sky[1], look.haze, .4) | #8C78C0 * look.sky[2]
let outline = [(.6, 0), (1.2, 1.2), (3.8, 5.5), (5.6, 8.6), (6.8, 11.6), (7.2, 14), (6.9, 16.4), (5.6, 18.8),
  (3.4, 20.4), (0, 21)]
fn drift(p, wind: vec3, seed: int) -> vec3 =      // it sinks and rises, and the wind carries it
  p + wind * t + (0, 2.5 * sin(40° * t + 70° * seed), 0)
// striped, 21 m tall; p is the mouth, the basket hangs 5 m below it
export thing balloon(p: vec3, size: float = 21, wind: vec3 = (0, 0, 0), seed: int = 0) {
  if !seen(drift(p, wind, seed), size) { return }
  place (drift(p, wind, seed), turn: 3° * sin(60° * t + seed), axis: (0, 0, 1), size: size / 21) {
    revolve((0, 0, 0), outline, Silk(id: seed), sides: 40)
    box((0, -4.2, 0), (.9, .8, .9), Basket(id: seed))
    for x in [-.7, .7] { for z in [-.7, .7] { line((x, -3.5, z), (x, 1.2, z), .09 * size / 21, silk.shade) } }
  }
}
material Silk 1 {
  let side = atan2(spot.local.z, spot.local.x) / 360° * 16
  ink = silk; traits = [.soft, .casts, .local]; paint = side % 2 < 1 ? silk[spot.tone] : cloth[spot.tone]
}
material Basket 2 { ink = silk; traits = [.casts] }
// light and balloons for a whole shot, with one line
export mood fair(many: int = 4) {
  sun = (-.8, .42, -.35); clouds = true; shadow_size = 120
  world { for i in 0..many { balloon((26 * i - 30, height(0, 0) + 20 + 6 * (i % 2), 30 + 60 * i), seed: i) } }
}
```

The film says `use balloon`. A shot takes the mood, or draws single ones: `world { balloon((0, 60, 0)) }`:

```onda more
use balloon
shot "Balloons" 6s {
  camera = Camera(from: (-30 ~> -20, height(0, 0) + 12, -60), to: (0, height(0, 0) + 22, 0), angle: 46°)
  use fair(5)
}
```

**The folder**
- `*.onda`: all its files see each other. It sees the engine, `height`, `t`, `look` and the dials; nothing else of the film.
- `library.conf`: `version = 1`, one more with each change, and `needs = wind rain` if it says `use` for others itself.
- `GUIDE.md`: first line `# NAME: one sentence`, then at once a code block: `use NAME` and one whole shot, for the end
  of film.onda (`onda add NAME` prints it), the settings with
  useful values, what goes wrong. At most 60 lines; `onda guide NAME` prints it.
- `example/film.onda`: a small film that uses it.
- `onda explain NAME` lists what it exports, with the comment line above each: write one.
- `onda add FOLDER/` copies it into another film, with those it needs.

**Rules**
- Only what says `export` is seen outside: `thing fn material ink dial mood let struct enum`. All other names are free.
- **A mood is the most you can give:** light, haze and things that belong together, as `fair` here.
- No `film look shot ground world scenery casters light over` in it. For light write `export fn NAME(c: colour) -> colour`;
  the film calls it in its own `light(c) { return NAME(c) }`.
- **One line must be enough:** the place first, a good value for all else. `size` metres, `seed` another one, `wind`
  metres a second, `force`, `grown`, `gone` from 0 to 1.
- Colours come from `look`: times `look.sky[0]` they are bright by day and blue at night. A fixed `rgb()` shines at night
  like a lamp, and so does `look.sun` alone: it is as light by night as by day. Draw it by day, at dusk and at night.
  What shall shine, say so in GUIDE.md: "shines by itself". A row of that name in the film's look wins.
- An `export ink` sees the look, not a `sky` that a shot sets itself. Where that counts, let the thing read `sky`.
- A formula of `t`, nothing kept. Nothing when `seen` says no, fewer corners far away (`onda guide speed`).
- Two libraries with one name: `use balloon(silk: balloon_silk)`.
