# the squirrel and his wonderous forest

A film drawn completely by code, in C, with the Onda engine. This folder is its workspace.

One squirrel hides acorns all day long and forgets them, and a forest grows: 11 shots, 1:18.25, silent.
The story, shot by shot, is in `SHOTS.md`; keep it in step with `shots.c`.

| file | holds |
|---|---|
| `story.h` | what the files share: materials, ink rows, `Story now` (the state of this moment), the places |
| `film.c` | `Film film`, and what is drawn when |
| `shots.c` | the eleven shots: camera, light, his acting, length and order |
| `looks.c` | the colours of each time of the story, and the paint of every material |
| `land.c` | the hill, the snow on it, grass, fallen leaves, stones, his tracks |
| `oak.c` | the old oak: trunk, roots, boughs, leaves, the hole, his branch |
| `forest.c` | `place()`, mounds, sprouts, saplings, the trees of any age |
| `air.c` | falling leaves, birds, mist, falling snow |
| `squirrel.*`, `limbs.*` | himself, and rounded shapes. `squirrel.h` says what he can do |

- **The world is ten times larger than life**: he sits 3 m high, an acorn is half a metre long, the oak
  150 m high. It stands at x 0, z 0.
- **One function says where everything stands.** `place(i)` gives acorn i its spot, when he hides it,
  when it comes up and what it becomes. The mounds of shot 5, the sprouts of 7 to 9 and the trees of
  10 and 11 all ask it. Moving a group in `forest.c` moves all of them; the three places the shots
  need (`FIELD_*`, `FIRST_*`, `SECOND_*` in `story.h`) are fixed.
- A shot says what the world is like by setting fields of `now` (snow, leaves, year, grass, ...). `begin`
  clears them, so nothing carries over from one shot to the next.
- He is the only hot orange in the film. Keep him in the light: the sun 100 to 140 degrees away from
  where the camera looks. Far away he has a light of his own (`now.his_light`).
- His materials are 40 to 49 and his ink rows 24 to 31; all else has 2 to 39 and 0 to 23.
- `onda render` makes the whole film, in `out/`: 720p, 24 pictures a second; on a Mac the graphics chip draws it,
  elsewhere the C engine.
- Changing a length moves all later shots; nothing else depends on it, because each shot counts its
  own seconds. New shots go into `shots[]`, and `N_SHOTS` in `story.h` with them.

The commands, the rules and how a film in C is built up: `../../templates/CLAUDE.md`. All that it may use:
`../../engine/onda.h`, explained in `../../docs/ENGINE.md`.
