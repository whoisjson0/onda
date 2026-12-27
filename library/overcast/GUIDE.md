# overcast: a closed ceiling of cloud from overhead to the horizon, with folds and bellies that travel and turn over

```onda
use overcast
use wind
shot "Closed" 8s {
  camera = Camera(from: (0, height(0, -60) + 9, -60), to: (1200, 2600, 9000), angle: 50°); sun = (.8, .5, -.4)
  shadows = false; lit_from = 1.1; wind = (10, 0, 3)
  world { overcast(gloom: .7) }
}
```

It is the cloud alone. The light under it is yours, as above: no shadows, no lit side. Moods that bring ceiling and light
together: `rainy` and `snowy` (library rain), `cloudy` (library cumulus), `thunderstorm` (library lightning).

| Setting | Without it | What it does, useful values |
| --- | --- | --- |
| `cover` | 1 | how much of the sky it closes. 1: no gap at all; .5: ragged gaps along the wind; .2: some shreds |
| `base` | 1200 | how high it hangs, metres above 0. 300 to 600 presses, 2000 is a high, wide sky |
| `gloom` | .5 | 0 a pale ceiling, for snow; .5 a dull day; 1 a storm |
| `grown`, `gone` | 1, 0 | 0 to 1: it draws together; it tears open and goes: `smooth(20, 40, t)` |
| `flash` | 0 | 0 to 1: light behind it. `lightning_now()` of the library lightning |
| `wind` | the film's | metres a second: it goes along. Without wind it only turns over |
| `pace` | 2 | how quickly it goes along and turns over: 1 as in nature, 2 as one expects it in a film, 4 a storm |
| `seed` | 0 | another ceiling |

**Colours** come from the look: its sky, turned to grey. To set them, a row in the look:
`overcast_tones .8 .8 .9 | .5 .5 .65 | .35 .35 .5` (where it is thin, a flank, the bellies). `overcast_flash` is the colour of
the flash.

## What goes wrong

- **The land is bright and the sky is black.** Take the shadows off and `lit_from = 1.1`, as above.
- **It stands still.** There is no wind: `use wind`, and `wind = (10, 0, 3)` in the shot.
- **Mountains go through it.** `base` counts from 0, not from the ground: put it above the highest land that one sees.
- **From above there is nothing.** It is made to be seen from below.

## What it costs

The example: 12,000 triangles

In a large picture they are no more. On the graphics chip its paint takes longer than they do.
