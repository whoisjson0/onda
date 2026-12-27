# cumulus: clouds that boil: a whole sky in one line, or one cloud, from fair weather to a thunderhead

```onda
use cumulus
shot "Clouds" 8s {
  use cloudy(.5)
  camera = Camera(from: (0, height(0, -60) + 9, -60), to: (1200, 2600, 9000), angle: 50°); sun = (.8, .5, -.4)
}
```

`cloudy(amount)` is all of the sky, wherever the camera looks, and the light under it. Fair .2, changeable .5, showers .8,
storm 1. From .7 on, no sun and no shadows; at 1 a closed ceiling. For lightning take `thunderstorm` of the library lightning.
All of it: `cloudy(amount, base: 1300, rain: 0, seed: 0, pace: 2)`; the clouds alone, without the light: `cloud_field(.5)`.
One cloud, the one your story is about, stands among them:

```onda
world {
  cloud_field(.3, free: (0, 900, 9000), free_r: 1500)                          // others, but none before this one:
  cumulus((0, 900, 9000), size: 1800)
  cumulus((9000, 1200, 17000), size: 6500, tall: 1.2, grown: t / 20, anvil: smooth(14, 20, t))     // a thunderhead
}
```

| Setting | Without it | What it does, useful values |
| --- | --- | --- |
| place (first, no name) | must be given | middle of the flat base, 600 to 1800 m up |
| `size` | 1200 | width when grown, metres. Fair weather 800 to 2500, a thunderhead 4000 to 8000 |
| `grown` | 1 | 0 is nothing, 1 is full; more counts as 1. It comes pale and small, nothing pops |
| `tall` | .55 | height in widths, one number for the whole shot. .3 flat, .55 fair weather, .8 a heap. **Above 1 it is a crowd of towers**: 1.1 to 1.3 |
| `seed` | 0 | another number, another cloud. Give each cloud its own |
| `wind` | the film's | metres a second at the ground: it travels and leans. `(0, 0, 0)` is still air. To set the film's in a shot, `use wind` |
| `gone` | 0 | 0 to 1: it pales and thins out in tatters, `smooth(20, 40, t)` |
| `anvil` | 0 | 0 to 1: the top runs out into a sheet of ice, longest downwind. Only with `tall` above 1 |
| `flash` | 0 | 0 to 1: light inside, brightest in one place. `lightning_now()` of the library `lightning` |
| `gloom` | 0 | 0 to 1: a dark storm cloud among white ones; its edge towards the sun stays bright |
| `rain`, `dim` | 0 | 0 to 1: rain falls from its base; no sun reaches it. .8 with `gloom: .8` is a shower |
| `pace` | 1 | how quickly it boils. 1 is a real cloud: a head lives for some 20 s. 3 to 5 is time lapse |

**Colours** come from the look: sky, sun, under. By day, at dusk and at night nothing has to be said. To set them,
a row in the look: `cumulus_tones 1 .9 .7 | .95 .6 .5 | .5 .3 .5` (sun, half, shade). `cumulus_flash` is the colour of the flash.

## What goes wrong

- **One cloud alone in an empty sky looks like a toy and no weather.** `cloudy`, and yours in it.
- **Do not move the place with `t`.** The fineness is chosen from it for the whole shot, and it would jump. `wind` carries it.
- **A thunderhead fills the picture.** Stand 2.5 times its size away; for all of the ice 4.5 times, with `angle: 32°`.
- **A mountain hides it.** 9 km away a base at 2500 m stands 15° high. Lower the land, or raise the cloud and look up.
- **It looks flat.** The sun stands behind you or behind the cloud. Beside it is best: `sun = (.8, .4, -.45)` for a view to +z.
- **A cut.** `cloudy` goes on by itself. In one cloud `grown` and `gone` count the seconds of the shot: `shot.start + t`.

## What it costs
The example: 92,000 triangles

| What | of the picture's width | Triangles, all in all |
| --- | --- | --- |
| `cloudy` .2 / .5 / .8 / 1 | the whole sky | 8,000 / 60,000 / 64,000 / 84,000 |
| one, fair weather | 28 % / 10 % / 5 % | 27,000 / 7,000 / 1,000 |
| one thunderhead with its ice | 28 % / 22 % / 12 % / 5 % | 66,000 / 53,000 / 30,000 / 8,000 |

The nearest that the camera comes in the shot decides. Outside the picture it costs nothing.
