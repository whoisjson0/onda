# The front page

The pictures of the repository's `README.md`, drawn completely by code, in Onda. This folder is their workspace.

    ./pictures.sh              # draws all of them again, into docs/media/page
    ./pictures.sh river beam   # only these

One bay in the course of one day, and in every picture the same red balloon. Each shot but the first is one picture; only shot 8 moves.

| Shot | Picture | What |
| --- | --- | --- |
| 1 | none | sunrise inside the O; the letters are mirrored in the water. The page does not show it and `pictures.sh` does not draw it. It stays because the seconds in `pictures.sh` and the number of shot 8 count from it; see it with `onda still 1` |
| 2 to 5 | `pass-1.jpg` to `pass-4.jpg` | one place, each still drawn up to another pass (`--pass`) |
| 6 | `films.jpg` | noon, from the air |
| 7 | `start.jpg` | the hut that every new film begins with |
| 8 | `language.gif` | the painted number is the height of the balloon: both read `up` |
| 9 | `speed.jpg` | the piers are to scale: 3 m for each second that was measured (`quick`, `slow`) |
| 10 | `read-on.jpg` | the lantern lights words and grass in `light(c)` |

What `pictures.sh` draws from other films, each in a copy under `.onda/`:

| Picture | From |
| --- | --- |
| `river.jpg` | `../to-the-sea` at 1:07, with `river.patch`: the river writes "onda" in place of its title, larger, without the lanes that would cross it |
| `sea-*.jpg` | `../to-the-sea` as it is |
| `storm.jpg` | the hut of a new film, with the first code of `library/lightning/GUIDE.md` at its end. The page shows the same code |
| `lib-*.jpg` | the `example/` of each library |

`film-sierra.jpg`, `film-turning-sky.jpg` and `film-winters.jpg` are frames of those films, at 1:37, 1:00 and 0:57.

| File | What |
| --- | --- |
| `film.onda` | the shots, and what only one of them has |
| `land.onda` | looks, bay, water, trees, hut, skies |
| `balloon.onda` | the balloon |
| `still_paper.sh` | makes the GIF: only the number and the balloon go on, the trembling paper round them stands still |

- **The mirror of the title** is no trick of the water: the letters stand there a second time, turned over round the waterline,
  and the water has gaps (`fade`) where `mirror_at` lies behind it.
- **A new measurement of the speed** changes `quick` and `slow`, the two words above the piers, and the table in `README.md`.
- **Other words in a picture** also go into its `alt` text in `README.md`. A capital wants about 55 pixels of 1600: on a phone
  the page is 390 points wide.
- **`river.onda` of the river film changed:** if `river.patch` no longer fits, `patch` says so; the words are `words_strokes`.
- If the balloon or the number of shot 8 moves elsewhere, move the two boxes in `still_paper.sh`.

The commands, the rules and the pages of `onda guide`: `../../templates/onda/CLAUDE.md`. The manual of the language:
`../../docs/LANGUAGE.md`; all that the engine offers: `../../language/own/film.onda`.
