# letters: titles, signs and credits, painted by the same hand as the landscape
```onda
use letters
shot "A title" 8s {
  let y = height(0, 0)
  camera = Camera(from: (-34 ~> 6, y + 7, -58), to: (0, y + 11, 0), angle: 44°)
  sun = (-.6, .45, -.5); clouds = true
  world { words("THE TURNING SKY", (0, y + 18, 0), weight: 1.4, shown: 0 -> 1 from .3s to 3.5s, gone: 0 -> 1 from 5.5s to 8s) }
}
```

A brush writes it into the air, stroke by stroke; at the end the wind takes it. `words("THE HUT", (0, 70, 0))` alone is
enough: it looks at the camera and is half as wide as the picture. The three ways:
```onda
world {
  words("The Old Ferry Inn", (0, 4.3, -4), size: 1.1, face: (0, 0, -1))   // painted on a wall that looks to -z
  words_cut("LONG MEADOW", (0, 0, 0), size: 7, foot: height)              // cut from boards, on the land
  words_laid("Drawn by code\nWritten in Onda", (0, 0, -9), size: 5)       // cut into the turf, seen from above
}
```

| Setting | Without it | What it does, useful values |
| --- | --- | --- |
| text, place (first, no names) | must be given | place: the middle of the foot of the last line. `\n` begins a new line |
| `size` | half the picture's width | height of a capital in metres. Give it if the same words stand in two shots |
| `shown` | 1 | 0 to 1, how much is written, in the order of the hand. About .25 s a letter |
| `gone` (`words` only) | 0 | 0 to 1, the wind of the film (`use wind`, `wind = (6, 0, 1)`) takes the strokes. 2 to 3 s |
| `weight` | 1; `words_cut` 1.3 | 1 slim, 1.5 a title, 1.8 the most before small letters close |
| `side` | `.middle` | `.left`: the line begins at the place; `.right`: it ends there |
| `face` | to the camera | the direction in which it looks; for `words_laid` where the tops of the letters point |
| `tint` | from the look | the colour of the paint; the second tone at the edge follows from it |
| `seed` | 0 | another hand, other small chances |
| `thick` (`words_cut`) | as a stroke is wide | metres from front to back |
| `foot` (`words_cut`) | none: a level line | `foot: height` lets each letter stand on the land, on a sleeper that keeps its feet out of the grass |

`words_width(text, size, weight)` says how wide it will be, in metres, for a board behind it. Names one after another:
```onda
world { for name, i in ["Mara Lind", "Jon Ferry", "Thanks to the wind"] {
  let s = t - 4 * i                               // seconds since its turn began
  words(name, (0, 70, 0), size: 3.4, weight: 1.4, shown: s / 1.3, gone: (s - 2.3) / 1.7, seed: i)
} }
```
Colours for all words, as rows in a look: `words_pale`, before land and evening skies, and `words_dark`, before a bright sky.
Which of them `words` takes is decided once a shot, by the sky behind; the others are always pale. At night pale paint shines by itself.

## What goes wrong
- **One sees nothing:** the place is behind the camera or outside the picture. `why_not(place, 5)` of `onda guide faults` tells.
- **Cut off at the sides:** `size` is too large. Leave it out, or hold `words_width(text, size)` against
  `2 * cam.cx / cam.zoom * to_camera(place).z`, the metres that the picture shows there.
- **Too small to read:** at 640x360 a capital wants 14 pixels. Fewer words, two lines, `weight: 1.5`. `words_laid` wants even land and a high camera.
- **It hides in the wall:** place lies on the outside of the wall, and `face` is the way the wall looks.
- **It turns away in the next shot:** without `face` and `size` it follows the camera of each shot.
- **Boards look like toys:** `size: 6` to 10, a low sun from the side or behind, `shadow_size = 70`, `shadow_at` at the words
  (else no shadow), a camera that passes close by. On a roof ridge leave out `foot`.
- **The film stops, two parts with one id:** two equal texts in two colours: give one `seed: 1`.
- **"there is no sign":** it has A to Z, a to z, digits, the accents of Western Europe, ß æ œ ø and . , : ; ! ?
  ' " ’ “ ” „ « » ( ) [ ] / & + = * # % @ - – — _ … ° · • ¿ ¡ $ £ €
## What it costs
The example: 3,900 triangles. "THE TURNING SKY" takes `words` 9,600, `words_cut` 3,900; `words_laid` as `words`. No `fade`.
Outside the picture nothing. Words that do not change may stand in `scenery`; there painted ones throw a shadow, too.
