# To the sea

A film drawn completely by code, in Onda, the language made for it. This folder is its workspace.

One river, one day, one take: 5:06 (7,344 pictures, 24 a second), no cut, silent. Before sunrise a drop falls from a
red leaf into a spring; the leaf follows, down a brook, through a wood and over a fall, and in the valley below the
river itself has written the title. At a mill the wind lays the leaf on the still pond, a storm breaks the mill, and
the flood takes us through a gorge out into gold light, where the leaf goes by. Then a town in the evening, a delta
under the moon and a night sea. A wave carries a limb of driftwood into a cove and leaves the credits in the sand; the
leaf is caught in it, with a drop on its tip.

`STORY.md` is the story alone. `PLAN.md` says why it is so: the rules, the hours, the weather, what the storm breaks
and where one meets it again, title and credits, what was decided. The numbers themselves stand in the code.

## The files

| File | What |
| --- | --- |
| `film.onda` | twelve inks, ten looks from dawn to night, the light that every paint asks for, materials, the order of drawing, the one shot |
| `score.onda` | what happens when: the seconds of all events, camera, sun and moon, looks, weather, haze, lightning |
| `land.onda` | the height of all land, its colours, fields, shade of the wood |
| `river.onda` | all fresh water: the river's course as one table, brook, fall, pool, title, mirrors |
| `spring.onda`, `moss.onda` | the beetle's world at the start: its land and light; the leaf and the drop, also at the end; what grows and lives there |
| `wood.onda`, `growth.onda` | plants of real size: what they look like; where they stand |
| `eagle.onda`, `stag.onda` | the eagle, 0:31 to 0:45; the stag, 0:49 to 0:55 |
| `wings.onda` | birds and insects of the day |
| `sky.onda` | sky, ice clouds, fair clouds and their shade, mist, sunbeams, spray, rainbows, moon, stars |
| `storm.onda` | the storm from the tower to the wall behind the viaduct: shelf, lid, rags, rain, bolts |
| `mill.onda`, `pond.onda`, `garden.onda` | house, wheel, channel, jetty, washing, poplar; the land, pond and weir round them; garden, yard, south bank |
| `breaking.onda` | what the storm does there, 2:15 to 2:36, and the wind that does it |
| `drift.onda` | how fast the flood runs, the large pieces that it carries, the limb in the cove that holds the leaf at the end |
| `leaf-fall.onda`, `leaf-mill.onda` | how the leaf falls, at the spring and over the mill's pond: tables that `leaf-fall.py` works out by the laws of a falling plate |
| `flood.onda` | the brown water over the fields, 2:20 to 2:49, and what drifts in it |
| `gorge.onda` | its walls and wild water, 2:44 to 3:07 |
| `viaduct.onda`, `train.onda` | the railway bridge with its line; the evening train |
| `plain.onda`, `town.onda`, `folk.onda` | the wet plain; the town and its bridge; people, beasts and boats there |
| `works.onda` | village, farms, footbridge, the old towpath in the gorge; it also calls viaduct, train, plain, town and folk |
| `reeds.onda`, `starlings.onda` | the wide river after the town; the starlings |
| `delta.onda`, `coast.onda` | the arms of the river; its mouth and the open sea |
| `surf.onda`, `crag.onda`, `headland.onda`, `shore.onda` | stacks and the water thrown up at them; the cliffs; the land behind them; birds, wreck, stones |
| `tower.onda` | the lighthouse and its light |
| `cove.onda` | the waves on the sand, and the credits |

**`library/` holds copies that belong to this film.** `onda add` would put others in their place: do not run it here
for these two. They come without guide and example; those in `../../library/` say how to use them, but for this:

- `beam`: where the lamp shines into the lens there is a small hot core with a soft halo in five steps, no rays. The
  library draws rays there; the lighthouse looks at us every 5 s, and its light should stay a lamp.
- `cumulus`: the film says for each picture where a cloud is. So the copy knows no wind of its own, no rain and no
  whole skies (`cloud_field`), and needs no other library. `fine` says how fine a cloud is made, once and for good:
  the library asks the camera, and the way here is over 5 km long. A cloud is solid as long as nothing of it goes, for
  frayed edges cost up to 100 ms a picture in 4K. Fair clouds are lighter, and pouches hang under the anvil.

## Time and camera

There is one shot, so `t` is the second of the film everywhere. Metres: +z is downstream, which is west; +x is north,
on the right when one looks downstream; y is the height above the sea.

| Time | Where | The camera |
| --- | --- | --- |
| 0:00 to 0:21 | the spring | as small as a beetle, nearly still: first the drop, then the mountain, then the water |
| 0:21 to 0:34 | the trickle | behind the leaf, down between banks of moss |
| 0:34 to 0:46 | the high meadow | rises to 17 m, looks up at the walls, then down the valley |
| 0:46 to 0:58 | the wood | 4 m over the brook, under a fallen trunk |
| 0:58 to 1:16 | the edge, the title, the fall | over the lip, still in the air from 1:04.5 to 1:09.5, then down with the water |
| 1:16 to 1:25 | the foot of the fall | backwards, turns right, looks up |
| 1:25 to 1:36 | the valley | a wide turn, low over what were letters |
| 1:36 to 1:46 | the mill | sinks to the pond and rests on the leaf |
| 1:46 to 1:56 | over the fields | backwards and up |
| 1:56 to 2:08 | the thunderhead | turns west, sinks |
| 2:08 to 2:33 | the storm at the mill | comes down to the pond, then hardly moves |
| 2:33 to 2:47 | the flood | west with the water, at about 40 m a second |
| 2:47 to 3:03 | the gorge | 4 to 7 m over the waves, at the end 1.5 m: the leaf goes by |
| 3:03 to 3:18 | out into the light | rises to over 100 m and looks back: rainbow, train |
| 3:18 to 3:27 | high over the plain | turns on, to the sea |
| 3:27 to 3:43 | the town | sinks over the roofs and under the bridge at 3:41.3 |
| 3:43 to 3:54 | reeds, starlings | low, then up |
| 3:54 to 4:08 | the delta | from 266 m, looks down |
| 4:08 to 4:18 | the mouth of the river | falls to the sea |
| 4:18 to 4:32 | swell and stacks | low over the waves, past needle and arch |
| 4:32 to 4:54.5 | the cove, the credits | at rest from 4:36.6 to 4:54.2 |
| 4:54.5 to 5:06 | the leaf and the drop | up to the leaf, then still |

**The camera is one table**, `way` in `score.onda`: second, place, yaw, pitch, lens. Yaw is 0 to the west, 90 to the
north, 180 to the east, and counts on over 360, for the great turns all go to the right. `eye_at(s)` and `view_at(s)`
give the mean of seven moments, .25 s apart: that takes the corner out of every stop, and each stop is felt .75 s
before and after it. From 4:54.5 on the camera turns from the table to the leaf itself (`leaf_end`). Everything asks
`eye`, `view` or `eye_at(s)`, never the table.

A stop that moves takes with it what is made for the view from there:

- **The title** is written in the picture of 1:07 (`title_eye = eye_of(67)`) and thrown onto the ground from there.
  Only from that place are these letters. The river before and after the words (`before_words`, `after_words`) stands
  still.
- **The credits** likewise, in the picture of 4:45 (`page_eye = eye_of(285)`, `cove.onda`).
- What is switched while its place is hidden (below).

## Before you change something

- **The seconds of events stand by name in `score.onda`** (`gust_at_mill`, `poplar_struck`, `limb_lies` ...), and each
  name is asked for where the thing is drawn. But a name does not carry all that happens round it: other stops in the
  tables of camera, light, limb and waves are bare numbers, and the finer order of the breaking mill stands in
  `breaking.onda`. After a change look for the old second in all files.
- **What needs a sum over time (falling, bending, rolling) is worked out beforehand in tables**, above all in
  `breaking.onda`: change what goes in, not what comes out.
- **As the camera comes nearer than 1.8 m, leaf, drop and limb are pushed away to 1.8 m and made as much larger**
  (`far_times` in `spring.onda`, 14 times at the end). The drop is 7 mm wide and 4,368 m from the middle of the world;
  there numbers go in steps of half a millimetre, and all edges were stairs. The picture is the same. For the same reason
  the camera's last stops (`end_stops`) and all of the limb are said in metres from the leaf's tip (`leaf_end`), and go
  through `end_place`. What is new there does so, too.
- **What has to do with light asks `hour` or `nightfall`** (`score.onda`), never `t`: the light stands for a minute at a
  time and jumps behind doors (PLAN.md, "The day").
- **At the spring small things are built up to 60 times too large** (`beetle(z)`: 60 at z 0, 1 from z 100 on),
  mountains and sky are not. So one flies from a beetle's world into the real one without a cut.
- **All goes in real time** (PLAN.md, "The clock"). A thing that moves gets a speed that one can compare with life; the
  water's stand in `drift.onda` (`bed_runs`, `field_runs`, `gorge_runs`), and what drifts asks `ride_of` for its way. The
  colours of the water run with the same numbers.
- **The leaf is drawn** until 1:04, from 1:34 to 1:52, from 2:58 to 3:08 and from 4:22 on. In the cove it hangs in the
  fork of the limb, which the wave carries (`limb_lying`, `cove_float`); far from the lens it is five times too large
  and goes down to 9 cm with the camera's distance (`leaf_size_cove`), always more slowly than we come: in the picture it
  only grows.
- **`land_course` and `heaven_flow` say `along` and `across`**, the two directions of a stroke, though the engine
  would find them. It finds them by asking the whole function several times more for each stroke. Saying them saved up
  to 18 ms a picture in 4K (3:20: 101 to 83); of 41 moments 0 to .4 % of the points changed. Whoever adds a case to
  `land_course` says them, too.
- **The ground has no marks from z 1700 to 4080.** Marks are the small dabs that the engine strews over the ground. On
  the plain they broke the fields up, and the chip goes through all of them in every picture. `bed` and `path_x` in
  `land.onda` are "where no marks lie", so `bed = 100000` and `path_x` = 0 there switch them off; elsewhere the path
  is 1,000 km away.
- **`later = int(placed((0, 0, 0)).x)`** (`river.onda`) is 0, but only the engine can say so. The compiler works out
  every `let` that it can, with one budget for the whole film; heavy tables use it up, and then it says that
  `powder_ink` must be known beforehand. So heavy tables begin at `later`: `for k in later..4081`. A new large table
  does the same.
- **Things stand from when their place is hidden, not from when they are needed.** Delta, near sea, bank of seals, and
  shore come at 3:38.4 (`t > 218.4`), when the bridge stands before them; from then on the river's last strip ends at
  z 3396, and the delta's own water begins at z 3384. `River_before` leaves by strokes from 2:17.7 to 2:19.9 over the
  flood that already lies under it. The light goes from sun to moon at 3:58, inside the evening cloud (3:56.3 to 3:58.6 one sees nothing else). Move
  a switch only to where nobody sees it, and look at the pictures before and after it.
- **Shadows that are thrown count only near the camera** (`near_map` in `film.onda`). The engine's large shadow map
  lies round the middle of the way and ends in a straight line on the land. A paint asks `thrown(p)` or `tone_now()`,
  or `near_map(p)` beside `spot.shadow`: alone, that sees the large map, too. Before 1:02 no map is asked: spring and
  wood paint their own shade.
- **`haze = .999` in most materials, never 1**: with 1 the haze comes in seven steps, and in one long shot a whole
  ridge changes its colour from one picture to the next.
- **The order in `scenery` and `world` is part of the picture.**
- **Nothing begins or ends inside the picture**: no cloud, no bird, no lamp's glow. Fade, grow or hide it.

**Numbers that are seeds:** those of the materials, every `id` and `seed`, and the last number in `rnd`, `noise`,
`domes` and `wander`. Another number is another picture. Materials taken: 1 to 249 but for 3, 4, 6, 7, 11, 18, 21, 23
to 59, 83, 88 to 90, 94 to 96, 151 to 152, 154 to 155, 167, 177, 181 to 199 and 207. Seeds are used up to 1088: begin at 1089.

## What it may cost

Limits: **90 ms a picture in 4K, 5.2 million still triangles, 3 GB**. Measured on 2026-12-26 on an M2 Pro:

- 4K (drawn as 5120 x 2880), 24 moments from 1:07 to 5:04: 65 to 86 ms. Dearest: 2:52 (86), 1:54 (83), 1:14 (81), 3:17
  (81). About 8 ms of each are marks, and 7 to 11 shadows where there are any.
- Near or over the limit when they were last measured alone, and not measured again since: 1:20 (96), 2:54 (86 to 88).
- 5,111,155 still triangles, so there is little room: a new thing that stands for good needs another to go. What is seen
  for some seconds only belongs into `world`; of six moments looked at, the starlings at 3:45 took most (202,549).
- In 4K the program held 2.2 GB (24 moments) in memory; its peak footprint, as macOS counts it, was 3.3 GB.
- The whole film in 720p took about 7 minutes, measured once (2026-12-26, other work on the Mac not measured), and
  makes 560 MB. In 4K it has never been drawn whole.

After a change measure the moments that it touches, with nothing else at work on the chip. In this folder, after any
`onda still` (a moment is a share of the film: 193 s of 306 is .6307):

    .onda/build/metal-*/film -chip -times 5120 2880 4 -s 1:.6307 > /dev/null

## How it is drawn

`onda render` makes the whole film, in `out/`: 720p, 24 pictures a second. Give `--jobs 1` or 2: each program is
large.

- `onda check` after every change; `onda still 2:24 --size 640x360` for one picture; `onda play 2:16` for motion.
- `onda render 2:20-2:32` for a stretch. The film is drawn in pieces of 4 s; any change of code makes all of them new.
- **Never `onda sheet` for the whole film**: it looks for jumps in the whole shot, and that took 11 minutes. For a
  stretch of some seconds it is right.
- Many moments with one start (second times 24; raw pictures, three bytes a point, one after the other):

      .onda/build/metal-*/film -chip 640 360 4 -as 0 24 1:72 1:1620 1:3384 > /tmp/three.rgb

- `onda ask "eye.y - height(eye.x, eye.z)" 2:20-2:33 --every 12` gives numbers: how high the camera flies over the
  land. Two functions are there only for such questions: `leaf_gap(t)` (spring.onda), metres between the leaf and the
  next stone, stalk or land, and `sight_gap(p)` (coast.onda), metres that the sea stands over the line from the eye to
  `p`.

The commands, the rules and the pages of `onda guide`: `../../templates/onda/CLAUDE.md`. The manual of the language:
`../../docs/LANGUAGE.md`; all that the engine offers: `../../language/own/film.onda`.
