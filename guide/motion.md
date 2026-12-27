# motion: how to see from pictures and numbers whether a movement is good

    onda sheet 1                                  # the whole shot: what happens, and what jumps
    onda sheet 2.5-4 --every 3                    # every 3rd picture of a stretch, side by side: how it moves
    onda sheet 2.5-4 --every 2 --crop 400,200,480,320     # only a part: x, y, width, height, as in a still
    onda render 2.5-4 --size 480p --quality draft         # the same as a video, for people

One picture says nothing about movement, and 12 of a whole shot say little. Every 3rd picture is .125 s apart.
`8-10` would be shots; seconds need a point or a colon: `0:08-0:10`.

**A movement as numbers.** `onda ask` prints the whole way of a thing as a table. Here bird 2 of the new film:
where it is in the picture every half second, and how far it came in that time, in hundredths of the width:

```onda hut
fn bird_place(i: int) -> vec3 =                   // keep the place of a thing in a function of its own
  (-34 + 5.5 * t + 5 * (i % 3), height(0, 0) + 19 + 3.2 * (i % 2) + sin(t), 26 + 6 * i)
fn seen_as(p: vec3) -> vec2 { let q = to_picture(p); return (q.x, q.y) * (50 / cam.cx) }
fn bird_seen() -> vec2 = seen_as(bird_place(2))
```

    onda ask "bird_seen(), len(bird_seen() - (bird_seen() at t - .5s))" 0:01-0:07 --every 12

**What to look for, in this order**
1. **Weight.** What falls is slow at first and fastest when it strikes. What is heavy begins late and stops late. Equal
   distances from picture to picture are right for a ride, wrong for anything that begins, falls or lands.
2. **Contact.** Feet, wheels and keels touch the ground in every picture. A wheel turns by metres / radius.
3. **Where from, where to.** Nothing appears, nothing vanishes: it comes in at the edge, out of the haze, from behind
   something, or grows from thinner than a stroke, at first in the colour of the sky behind it. A fade alone looks like
   a fault. Sun and moon never grow: they rise, or come out from behind a cloud.
4. **One wind.** Smoke, grass, flags and rain lean the same way and swell together. Write one `fn wind(s: float)` and let
   all of them ask it; far things ask it later: `wind(t - p.x / 40)`.
5. **One clock.** Sun, clouds, storm, water, animals and things all run in real time, or all in the same time lapse.
   Mixed, nobody can tell which it is. Before you draw, work each speed out in metres per second and compare it with a
   real one.
6. **Fluids turn over.** Smoke and cloud do not swell like a balloon: what rises in the middle goes down at the sides
   and is swallowed below, and small heads ride on that. Steam comes in puffs, one for each beat: each shoots up, swells
   quickly at first (`.6 + 3.5 * pow(age, .55)` metres), stays behind in the air and gets holes. A band without puffs is
   a rope. A cloud that grows has to rise in the picture, too: a camera that comes nearer or tilts up lets it sink. Ask
   `to_picture` of its top.
7. **One great thing at a time.** Two at once and one sees neither. Leave a second in which one sees what it did, and let
   nothing pass the lens then. Wind that only bends the grass is no storm: a storm is seen by what breaks.
8. **Falling.** Along with a thing that falls one sees no fall: something that stands must pass, a wall, a lamp.
9. **Speed.** What crosses the picture in under half a second is a flicker. `hold = 2` suits quick action.

**What goes wrong**
- *It moves like a machine.* Several things in step: give each its own time, `bird(i) at t + i * .7`, or `rnd(i, 0, 1)`.
- *It stops in the middle.* `keys` rests where two values are equal and at both ends: `ends: .running`, or stops before 0
  and after the end.
- *It is right, but hidden.* The dust of the blow covers the fall. Let it thin out before the great moment. What
  hides everything may do so for less than a second.
