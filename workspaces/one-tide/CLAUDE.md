# one tide

A film drawn completely by code, in Onda, the language made for it. This folder is its workspace.

A day and a tide round a small island, in one shot of 24 s that ends where it began, so it can run for ever.
It is silent. In the morning the sea runs off over the sand, the boats lean over and carts go to the island;
in the evening the water comes back, the windows go on one after the other, and two beams turn over the bay.

| File | What |
| --- | --- |
| `film.onda` | the colours, the clock, the light of the hour, the sky, the camera, the shot |
| `land.onda` | the bay: sand, the creek, the far coast; shadows of clouds and the beam on them |
| `water.onda` | the sea, and what it and the wet sand mirror |
| `island.onda` | the rock, its houses and windows, the town wall, the church, the tower |
| `ways.onda` | the old jetty, the causeway with its lanterns, the carts |
| `boats.onda` | six boats that float, lie down on the sand and rise again |
| `air.onda` | birds, smoke, the two beams of the tower |

**The day.** In the code the time is `now`, the hour. A day has 16 hours of 1.5 s: 0 is midnight and high
water, 8 noon and low water. All hours in the code are these; in this table they are seconds.

| Seconds | Water | Light | Lamps, boats, camera |
| --- | --- | --- | --- |
| 0 to 3 | high, 5.5 m; it begins to fall | night: moon, stars, two beams | all is lit, all boats float |
| 3 to 6 | the causeway comes out, at the gate first | the moon sets 3.6, first light 4.5, the sun rises 5.6, dawn 6 | tower off 5.0, windows by 5.1, lamps one by one 4.5 to 5.6; the boats touch 3.2 to 5.7 and lean over |
| 6 to 10 | the edge runs off over the flats, 0 m at 7.6; the wet sand mirrors | morning 7.7, noon from 9.9 | the camera is lowest (6.5 m) and slowest at 6.9; carts from 6.8 on, gulls 8.4 to 18.3 |
| 10 to 14 | lowest, -2.3 m, from 10.8 to 13.4 | noon; shadows of clouds 7.8 to 16.2 | a pool before the camera; all boats lie |
| 14 to 18 | it comes back, 0 m at 17.0 | afternoon 15.8, gold 17.4 | the camera rises; geese 14.7 to 21.6, as in the morning 3.9 to 9.6 |
| 18 to 22 | it covers the causeway, the gate last, 21.4 | the sun sets 19.2, dusk 19.5, last light 20.7, the moon rises 21.3 | the camera is highest (36.5 m) at 18.9; windows 18.2 to 22.3, lamps 18.8 to 20.1, tower 19.1; the boats float 18.7 to 21.0; the last cart comes to the gate through shallow water, 21.7 |
| 22 to 24 | high again | night from 21.9 | |

**How the loop closes.** Everything goes by `now`, and `now` comes round. What moves is a `turn(from, times)`
with whole `times`, or a `keys(now, [...], every: day_hours)`, whose last stop leads into its first. So the
frame after the last one is the first one, byte for byte. What opens the seam, if somebody changes it:

- `times` in `turn()` that are not whole, or something new that moves by `t` and is seen at midnight. Wings,
  geese and the legs of the horses do go by `t`: that does no harm, for all of them are gone by then.
- The smoke in `air.onda`: a puff takes 3.2 hours, five times a day. Another number must go into 16, too.
- `from`, the way of sun and moon in the shot. It has no `every`, for a day later it is 360 more. Instead its
  first stop is one of the day before, and its last two are of the next day: (-1.2, 4) goes with (14.8, 364),
  (16, 348) with (0, -12), (17.2, 339) with (1.2, -21). Change both of a pair.
- Any other `keys` without its `every: day_hours`: it stays at its last stop, and jumps at midnight.
- `swing` in `boats.onda`: at midnight ebb and flood must give the same, 60°.
- `hours` with `looks`, and `airs`: hour 0 and hour 16 are the same night.

`day` itself may change: with 20 s it is a quicker day, and closes as well.

**Test the seam** after any change: in a copy with two days in a row, frame 576 must be frame 0. From this
folder:

    d=$(mktemp -d) && cp *.onda onda.conf "$d"
    sed 's/^shot "One tide" day/shot "One tide" 2 * day/' film.onda > "$d/film.onda" && cd "$d"
    onda shots                                # must say 48.00 seconds; it also builds the film
    for n in 0 576; do .onda/build/*/film 960 540 4 $n $((n + 1)) 24 | cksum; done

Both sums must be the same. (Frame 0 of the film itself has another sum: strokes are sized once for a whole
shot, and that one is shorter.)

**On purpose:**

- The clouds swing to and fro, by 12° and at most 3° a second. A whole turn closes the loop, too, but then a
  cloud crosses the picture in 4 to 5 s, and the sky at sunset was empty.
- Sky and haze have three stops more than the looks (`airs`): blue mixed with orange gives grey, so they go
  through violet and rose.
- Far away, beyond 1500 m, the ground is `plain` and has one calm tone a stroke: marks glitter there.
- By day a boat is mirrored in the wet sand only within 8 m. Farther off the mirror looks like a shadow, and
  the boat as if it hovered.
- The foam is torn. In one piece it was a rope.
- The beams light the bay only beyond 200 m from the middle of the island, else its rocks turn pale.
- In the evening the camera steps back by 38 m, so that the red boat stays whole in the picture.

**Numbers that are seeds:** those of the materials (1 to 14 and 20 to 32 are taken), every `id` and `seed`,
and the last number in `rnd` and `noise`. Another number is another picture. Here an `id` also chooses the
colour of a wall, a roof or a window, and when a lamp goes on (`lamp_on`).

**How it is drawn.** `onda render` makes the whole film, in `out/`: 720p, 24 pictures a second; on a Mac the graphics
chip draws it, elsewhere the C engine. The two look the same but do not give the same bytes, so compare only pictures
of one engine with each other. Stills that show the day: 0.5, 5, 7.2, 12, 16, 18.7 and 20.8, that is night, first light,
the running edge, low water, afternoon, evening, lamps.

`scenery` is built once, so what changes there with the hour is a `paint`: windows, wet sand. +x is on the right,
+z away from the camera.

The commands, the rules and the pages of `onda guide`: `../../templates/onda/CLAUDE.md`. The manual of the language:
`../../docs/LANGUAGE.md`; all that the engine offers: `../../language/own/film.onda`.
