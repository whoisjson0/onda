# work: from an idea to a finished film: which command when, and what to look at

    onda check                              # after every change; at once, draws nothing
    onda still 3.5 --size 640x360           # one moment, in out/. Seconds of the FILM, not of the shot
    onda still 3.5 --size 640x360 --pass 2  # only colour, light and shadow: does the subject stand out?
    onda sheet 1                            # shot 1: 12 moments in one picture, and where something jumps
    onda sheet 2.5-4 --every 3              # every 3rd picture of that stretch: how it moves
    onda compare 3.5                        # before the last change | now | what differs. Without a time: the film
    onda render 2.5-4 --size 480p --quality draft         # the same as a video, for people
    onda render                             # the whole film, as onda.conf says

`onda shots` says at which second of the film each shot begins. `8-10` are shots, `0:08-0:10` and `8.5-10` seconds.

**In this order**
1. The list of shots, before any code: name, seconds, what happens, one camera move, the light. For each shot outdoors
   also: how much of the sky is covered?
2. Colours and land, with one shot. A still.
3. The subject, in pass 2: one shape, light on dark or warm on cool. Then the finished still.
4. What moves. Ask first what the eye shall see at that moment, and from how near; then calculate. The sheet, then
   `--every 3` for each quick place.
   Each event has a name and its second in one place, `let blow = 5.2`, and all ask `t - blow`: a second typed twice
   is forgotten when it changes. Several makers: a file each, one table of these seconds.
5. The next shot. At the end `onda sheet` for the whole film, then `onda render`.

**What to look at**
- Still: what is the darkest, what the lightest, where does one look first? It should be the subject, whole. Does the
  light come from one side, are the shades coloured? Is there something near, in the middle and far away?
- Sheet: does each picture differ from the last for a reason? Does something stand before the subject? What jumps
  is printed: `0:26.05 (shot 6), 65% across and 29% down: 101 of 255`. Draw a still of that moment and one of .05 s
  before. `nothing jumps` is not "all is well": a cloth that shrinks to a shred, a side that is missing, dark on dark
  it does not see. Look at the row yourself, and at one still in full size.
- `onda compare` after a change: is it better there, and is `everything else the same`? Before a longer change
  `onda compare --keep`: from then on it shows all that has changed since.
- A stretch with `--every`: does it start slowly, does it touch the ground, does anything appear out of nothing?
  (`onda guide motion`)

**Ask for numbers instead of pictures.** `onda ask` says what any value of the film is at a moment, in a
second and without a picture; the film stays as it is. Never build a `print` in for that.

    onda ask "hill, t, sun" 0:01-0:05 --every 12          # a table; hill is a let of that shot
    onda ask "in_picture((0, hill + 8, 0))" 1.5           # where the top of the hut stands, by a function
                                                          # that the film may keep:

```onda hut
fn in_picture(p: vec3) -> text {                  // .5 is the middle
  let q = to_picture(p)
  return "{q.x / (2 * cam.cx):.2} across, {q.y / (2 * cam.cy):.2} down, {q.z:.0} m away"
}
```

**What costs time**
- A change of code draws every shot anew: work with stills and single shots. A stopped render goes on.
- A long last render: from a copy of the folder, so that nobody changes a file meanwhile.
- On a Mac the graphics chip draws. `onda check` says if it cannot, and why. Then the C engine draws, many times
  slower: `onda guide speed`.
- `onda still` says how many triangles the picture has and how much memory it needs.
