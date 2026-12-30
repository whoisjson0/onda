# the hidden valley

A film drawn completely by code, in Onda, the language made for it. This folder is its workspace. It is one
shot of 10 s: a green valley with slender halls, five waterfalls and four travellers on a path. At 3 s a gust runs through.
The trees and the leaves are the library `arboreal`, every surface is coloured with those of `markers`.
No `pen_lines`: a line round every clump of leaves makes bubbles of them.

    onda check                      # after every change: what is wrong, where, and what to write instead
    onda still 3.5 --size 640x360   # one picture, in out/, 3.5 s into the film; --pass 2: colour without marks
    onda sheet 1                    # shot 1 in 12 pictures, and what jumps; without 1 the film
    onda sheet 2.5-4 --every 3      # every 3rd picture of a stretch: how it moves
    onda compare 3.5                # after a change: before, now, difference; without 3.5: where the film differs
    onda render 1                   # shot 1 as a video; without 1 the whole film. A stopped one goes on
    onda live                       # Mac: what the person's window (onda play) shows now, their camera
    onda explain NAME               # what a name leans on, and in which shots it moves
    onda ask "cam.o, t" 0:09.5      # what any value is then; never print it, never change the film for it
    onda guide                      # all pages; onda guide NAME prints one: working code first
    onda help                       # which command has which option

Before you build something of nature yourself, look whether `onda add` has it. That puts it into `library/NAME/`,
and the film says `use NAME` at the top.

| You want | Page |
| --- | --- |
| clouds, rain, a beam of light ... ready to use | `onda add` lists them; each brings a page. Several in one shot: `together`. A picture that you have (png, jpg, gif) stands in the film with `onda add fox.png` |
| to know which command when, what to look at | `work` |
| to look up a name or its arguments | `onda explain engine`: all calls, one after the other |
| what looks wrong though it is allowed | `instead`: read it before the first shot |
| the picture | `camera` `light` `night` `depth` `small-world` |
| land and sea | `ground` `water` |
| things, and how they move | `shapes` `weight` `motion` |
| a shot without a seam, a film without a cut | `loop` `one-take` |
| to know why something is missing, jumps, or takes long | `faults` `speed` |
| what lies in front of what: rain before its cloud, mist that cuts a hill | `layers` |
| to work on a film together with a person who has it open | `live` |
| to use a thing of yours in the next film, too | `library` |

Longer: the manual, `LANGUAGE.md`, and Onda's own `film.onda` with `shapes.onda` beside it (all that the engine
offers; `grep` them). The end of `onda guide` says where the manual and they lie.

## The language in one look

A second file beside `film.onda`, here `barn.onda`. All `*.onda` files of the folder are one film:

```onda hut barn.onda
material Barn 20 { ink = wall; traits = [.casts] }       // .casts: throws a shadow though it is in world
material Lamp 21 (warm: colour) {                        // a value that each part brings along
  glow = true; paint = warm * (.8 + .4 * spot.luck)      // worked out for each stroke
}
dial evening: float = 0                                  // shots set it, everything may read it
thing barn(id: int) {                                    // round its own (0, 0, 0)
  box((0, 2, 0), (3, 2, 2), Barn(id: id))                // centre, half its size, a part. y is up; metres
  if evening > .2 { box((0, 1.6, -2), (.6, .6, .1), Lamp(rgb(1, .8, .4), id: id)) }
}
fn round_it(i: int) -> vec3 = (18 + 6 * sin(t + i), height(18, 0) + 9 + i % 3, 4 * cos(t + i))      // t: seconds
thing swallow(i: int) {
  line(round_it(i) at t - .05s, round_it(i), .12, stone.shade, Pen(min: 1.5, taper: true))
}
```

and at the end of `film.onda`, where all shots stand:

```onda more
shot "The barns" 4s {
  camera = Camera(from: (-9 ~> 0, height(0, 0) + 12, -30), to: (22, height(22, 0) + 3, 0), angle: 44°)
  sun = (-.6, .4 -> .2, -.5)                             // a ~> b: over the shot, soft ends; ->: evenly
  evening = 1; shadow_size = 60
  world {                                                // only in this shot; the film's own comes on top
    for x, i in [16, 25, 34] { place ((x, height(x, 0), 0), turn: 15° * i) { barn(i + 1) } }
    for i in 0..5 { swallow(i) at t + i * .3s }          // the same at another moment
  }
}
```

## Rules

- **A picture depends only on its time.** Nothing is kept from one to the next: use `t`, and `rnd(a, b, c)` for chance.
- **What may lean on time:** everything in `world`, every setting of a shot (`sun`, `sky`, `look`, `cloud_light` ...)
  and what a material paints. Not `scenery` and `ground`: they are built once for each shot.
- `film`, `ground`, `scenery` and `world` stand once in the film: add to the one that is there, or give a shot its own.
- **Not free as names:** `at t shot cam plan spot picture let var fn thing if else for in while return break continue
  true false`; as an ink also not `sky sun haze under`. One `ink` needs its three colours in every `look`.
- `i / 14` of two whole numbers is an error: `i / 14.0`. `let` keeps its value, `var` changes. Only `return` gives a
  value. Angles are written `46°`.
- What stands on the land stands at `height(x, z)`, also its lamp, its smoke and the aim of the camera.
- Is something painted over what it should lie behind, as rain over its cloud? `layer 1 { cloud() }` lies before all the
  rest, however far away it is: `onda guide layers`.
- `flash` turns all into three colours for an instant. For lightning: a brighter `look` and `cloud_light` for .1 s.
- **Never change the number of a material or an `id` that is there**: they are the seeds of the strokes. Neighbours want
  different ones.
- Do not change the engine for one film; if it lacks something, say so. The film is silent.
- **Look at pictures before you say it is done:** the sheet of each shot that you changed, then a still of what matters.
