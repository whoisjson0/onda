<p align="center"><img src="docs/media/page/river.jpg" width="100%" alt="onda. A river winds through the fields of a wide valley and writes the word onda across them."></p>

Onda makes animated films out of code. You describe a world, its light and a camera; Onda builds it in 3D and paints every picture of it with marker strokes, coloured shadows, haze and paper grain. A picture depends only on its moment in the film, so any one of them can be drawn alone. On a Mac with an Apple chip the graphics chip draws, elsewhere the processor.

<p align="center">
<a href="#to-the-sea">A film</a> · <a href="#start-with-a-hut">Start</a> · <a href="#a-picture-in-four-passes">Four passes</a> · <a href="#change-a-number">Language</a> · <a href="#add-a-storm">Libraries</a> · <a href="#the-films">More films</a> · <a href="#speed">Speed</a> · <a href="#read-on">Docs</a>
</p>

<a name="to-the-sea"></a>
<p align="center"><a href="workspaces/to-the-sea/"><img src="docs/media/page/sea-train.jpg" width="100%" alt="A red steam train crosses a high stone viaduct in low golden light; behind it storm clouds and a double rainbow"></a></p>

**[To the Sea](workspaces/to-the-sea/)**: one river, one day, one take. The camera goes with the water from the spring to the sea, and so does a red leaf: 5:06 without a cut, all in real time. Written in Onda.

<table>
  <tr>
    <td width="33%"><img src="docs/media/page/sea-leaf.jpg" width="100%" alt="Dawn: a drop hangs from the tip of a red leaf, with a mountain upside down in it"><br><sub>0:00 the drop on the leaf</sub></td>
    <td width="33%"><img src="docs/media/page/sea-title.jpg" width="100%" alt="Morning: the river writes the words to the sea across the fields"><br><sub>1:07 the river writes the title</sub></td>
    <td width="33%"><img src="docs/media/page/sea-mill.jpg" width="100%" alt="Noon: a red leaf has landed on a still mill pond, in the middle of its rings; a mill is mirrored in the water"><br><sub>1:45 the leaf on the mill pond</sub></td>
  </tr>
  <tr>
    <td width="33%"><img src="docs/media/page/sea-gorge.jpg" width="100%" alt="After the storm: a flood runs through a dark gorge; waterfalls and foam shine in the light from its end"><br><sub>2:57 the flood in the gorge</sub></td>
    <td width="33%"><img src="docs/media/page/sea-starlings.jpg" width="100%" alt="Evening: a flock of starlings turns before the low sun, over a wide golden river"><br><sub>3:47 starlings over the reeds</sub></td>
    <td width="33%"><img src="docs/media/page/sea-night.jpg" width="100%" alt="Night: a drop hangs from the tip of the red leaf, with a lighthouse upside down in it; behind it the lighthouse itself"><br><sub>5:03 the leaf by the lighthouse</sub></td>
  </tr>
</table>

<a name="start-with-a-hut"></a>
<p align="center"><img src="docs/media/page/start.jpg" width="100%" alt="START WITH A HUT. The words stand on a slope below a small red hut with a smoking chimney; behind it the bay and the balloon."></p>

**1. Get what it needs**

| System | Needs |
| :--- | :--- |
| Mac with an Apple chip | `xcode-select --install`, `brew install ffmpeg`. From macOS 15 on the graphics chip draws, before that the processor. Tried so far on an M2 Pro with macOS 27 |
| Linux | gcc or clang, make, and ffmpeg with libx264. The processor draws |
| Mac with an Intel chip | The same tools; the processor draws. Not tried yet |

**2. Get it, build it**, and put it on your PATH:

```sh
git clone https://github.com/whoisjson0/onda.git onda
cd onda
make
ln -s "$PWD/bin/onda" /opt/homebrew/bin/onda       # Mac with an Apple chip
sudo ln -s "$PWD/bin/onda" /usr/local/bin/onda     # Linux, Mac with an Intel chip
```

**3. Make a film**, wherever you want to keep it:

```sh
onda new workspace -n "the lighthouse"
cd the-lighthouse
onda still 3        # the first picture, in out/
onda play           # a live window that follows every save (Mac)
onda render         # the video, in out/
```

A new film already works: eight seconds of this hut, in about 100 lines of `film.onda`. Turn it into your own. `--language c` starts the same film in C.

<details>
<summary><strong>All commands</strong></summary>

| Command | What it does |
| :--- | :--- |
| `onda new workspace -n NAME` | makes a folder for a new film, here |
| `onda check` | says what is wrong in the film and what to write instead |
| `onda still TIME` | one picture, and what it costs to draw; `--without NAME` leaves a thing out, `--only NAME` draws it alone |
| `onda sheet [PART]` | many moments in one picture, and where something jumps between them; `--every 3` takes every third picture |
| `onda compare [PART]` | the film before its last change beside the film now, and where they differ |
| `onda play [TIME]` | the film live in a window; it follows every save (Mac) |
| `onda live` | says what that window shows, or moves it to another moment: for an agent working beside a person (Mac) |
| `onda render [PART]` | the video; if it was interrupted, it continues where it stopped |
| `onda gif [PART]` | a looping GIF, and whether its seam shows |
| `onda add [NAME]` | lists the libraries, or puts one into the film |
| `onda new library -n NAME` | a starting point for your own library |
| `onda guide [PAGE]` | pages on how to make a film, working code first |
| `onda explain NAME` | what a name in the film depends on: the time, the camera, a dial |
| `onda ask VALUE TIME` | what a value of the film is at a moment, or a table of a stretch |
| `onda what TIME X,Y` | what the picture shows at that place: material, distance, light, whose shadow |
| `onda why NAME TIME` | whether a thing is in the picture; if you cannot see it, what hides it or where it is |
| `onda layers TIME` | the picture taken apart, from far to near |
| `onda shots` | all shots with number, start and length |
| `onda sound [PART]` | the sound of a film in C as a wav, if it has one |
| `onda help [COMMAND]` | every option |

TIME is `78.5` or `1:18.5`. PART is a shot (`3`), several (`5-9`) or a stretch of time (`1:21-1:31`).

`--size 4k`, `--quality high`, `--engine c` and `--encoder hevc` change a single run; `onda.conf` in the film's folder sets the defaults. Unless you choose an engine, a Mac with an Apple chip draws on its graphics chip, everything else on the processor. `onda render --fit 10MB` also makes a file of at most that size, for sending. Run everything except `new`, `guide` and `help` inside a film's folder.

</details>

<details>
<summary><strong>Keys in the live window</strong></summary>

| Key | |
| :--- | :--- |
| <kbd>Space</kbd> | play or stop |
| <kbd>←</kbd> <kbd>→</kbd> | one picture back or on; with <kbd>Shift</kbd> one second |
| <kbd>↑</kbd> <kbd>↓</kbd> | the shot before or after |
| <kbd>L</kbd> | repeat this shot |
| <kbd>1</kbd> to <kbd>4</kbd> | the pass |
| <kbd>C</kbd> | take control of the camera, or give it back; <kbd>K</kbd> copies its line of code |
| <kbd>N</kbd> | in a film written in Onda: pick up a number, or put it down; <kbd>↑</kbd> <kbd>↓</kbd> and the mouse wheel change it, <kbd>Tab</kbd> moves to the next |
| <kbd>Z</kbd> <kbd>U</kbd> | restore its old value; undo the last change of a number |
| <kbd>S</kbd> | save the picture to `out/` |
| <kbd>F</kbd> | full screen |
| <kbd>Q</kbd> | end |

</details>

<a name="a-picture-in-four-passes"></a>
<p align="center">
<img src="docs/media/page/pass-1.jpg" width="49%" alt="1 MODEL. The words stand in a meadow above the bay, drawn as the bare lines of the 3D model.">
<img src="docs/media/page/pass-2.jpg" width="49%" alt="2 COLOUR. The same place with its surfaces painted, in light and shadow.">
<img src="docs/media/page/pass-3.jpg" width="49%" alt="3 MARKS. Now with grass, a flock of birds and smoke.">
<img src="docs/media/page/pass-4.jpg" width="49%" alt="4 FINISHED. The same place finished, with speed lines.">
</p>

Every picture goes through these four passes: the 3D model; its surfaces, painted stroke by stroke in light and shadow; then grass, lines and smoke; finally, travel blur and speed lines. `onda still TIME --pass 1` stops after the first; in the live window the keys <kbd>1</kbd> to <kbd>4</kbd> switch between them.

<a name="change-a-number"></a>
<p align="center"><img src="docs/media/page/language.gif" width="100%" alt="Change a number. up = 4, up = 18: the painted number counts, and the red balloon rises and sinks with it over a golden meadow."></p>

Onda is also a language, made for writing such films. Paste this at the end of a new `film.onda`, and a balloon hangs beside the hut:

```onda
let up = 18

material Silk 20 { ink = wall; traits = [.soft, .casts] }
thing balloon(p: vec3) {
  revolve(p, [(.6, 3), (5, 11), (4.4, 15), (0, 18)], Silk())
  box(p, (.8, .7, .8), Door())
  for x in [-.6, .6] { line(p + (x, 0, 0), p + (x, 4, 0), .1, wall.shade) }
}

shot "The balloon" 8s {
  let hill = height(0, 0)
  camera = Camera(from: (-46 ~> 16, hill + 9, -62), to: (4, hill + 14, 0), angle: 46°)
  sun = (-.6, .45, -.5); clouds = true
  world { balloon((17, hill + up, 4)) }
}
```

`up` is its height above the hill, and `-46 ~> 16` moves the camera from one side to the other during the shot. See it with `onda still 11`. In the live window a changed number shows at once. `onda check` answers a mistake with what to write instead. The manual is [`docs/LANGUAGE.md`](docs/LANGUAGE.md); the compiler is written in Onda itself.

<a name="add-a-storm"></a>
<p align="center"><img src="docs/media/page/storm.jpg" width="100%" alt="The red hut on its hill under a dark storm sky; rain hangs under the largest cloud, and lightning strikes behind the hills"></p>

`onda add` puts ready-made things into your film, in the film's own colours. This is the hut of a new film again, with one library added and five lines at the end of its `film.onda`:

```sh
onda add lightning       # with the clouds, rain and wind it needs
```

```onda
use lightning
shot "Storm" 8s {
  use thunderstorm((3000, 2700, 9500)); strikes = [2, 4]
  camera = Camera(from: (0, height(0, -60) + 14, -60), to: (700, 3400, 9000), angle: 54°)
}
```

There are 17 libraries. `onda add` lists them, `onda guide NAME` says how to use one. The pictures are drawn from their own examples:

<table>
  <tr>
    <td width="33%" valign="top"><img src="docs/media/page/lib-beam.jpg" width="100%" alt="A lighthouse sends its beam to both sides under the stars"><br><a href="library/beam/GUIDE.md"><code>beam</code></a><br><sub>light that one can see, from a lighthouse or a torch</sub></td>
    <td width="33%" valign="top"><img src="docs/media/page/lib-bodies.jpg" width="100%" alt="Red tiles slide off the roof of a white shed and lie scattered in the grass"><br><a href="library/bodies/GUIDE.md"><code>bodies</code></a><br><sub>things with weight that fall, roll and break</sub></td>
    <td width="33%" valign="top"><img src="docs/media/page/lib-cliff.jpg" width="100%" alt="A square-cut rock wall with a lighthouse stands in the sea"><br><a href="library/cliff/GUIDE.md"><code>cliff</code></a><br><sub>rock faces and gorge walls</sub></td>
  </tr>
  <tr>
    <td width="33%" valign="top"><img src="docs/media/page/lib-cloth.jpg" width="100%" alt="Washing on a line and a red flag blow in the wind"><br><a href="library/cloth/GUIDE.md"><code>cloth</code></a><br><sub>washing, flags and sails in the wind</sub></td>
    <td width="33%" valign="top"><img src="docs/media/page/lib-cumulus.jpg" width="100%" alt="Two thunderheads with flat tops in a blue sky"><br><a href="library/cumulus/GUIDE.md"><code>cumulus</code></a><br><sub>clouds, from fair weather to a thunderhead</sub></td>
    <td width="33%" valign="top"><img src="docs/media/page/lib-field.jpg" width="100%" alt="Wind runs in waves over a wheat field"><br><a href="library/field/GUIDE.md"><code>field</code></a><br><sub>wheat, grass and poppies</sub></td>
  </tr>
  <tr>
    <td width="33%" valign="top"><img src="docs/media/page/lib-letters.jpg" width="100%" alt="LONG MEADOW in large letters on a meadow"><br><a href="library/letters/GUIDE.md"><code>letters</code></a><br><sub>titles, painted like the landscape</sub></td>
    <td width="33%" valign="top"><img src="docs/media/page/lib-lightning.jpg" width="100%" alt="A bolt strikes out of a black cloud at night"><br><a href="library/lightning/GUIDE.md"><code>lightning</code></a><br><sub>bolts, and their light on the land</sub></td>
    <td width="33%" valign="top"><img src="docs/media/page/lib-mist.jpg" width="100%" alt="A bank of mist fills a valley; a spire looks out of it"><br><a href="library/mist/GUIDE.md"><code>mist</code></a><br><sub>banks of it in the hollows</sub></td>
  </tr>
  <tr>
    <td width="33%" valign="top"><img src="docs/media/page/lib-overcast.jpg" width="100%" alt="A closed ceiling of dark, folded cloud"><br><a href="library/overcast/GUIDE.md"><code>overcast</code></a><br><sub>a closed ceiling of cloud</sub></td>
    <td width="33%" valign="top"><img src="docs/media/page/lib-rain.jpg" width="100%" alt="Rain in a village street with lit windows"><br><a href="library/rain/GUIDE.md"><code>rain</code></a><br><sub>rain and snow</sub></td>
    <td width="33%" valign="top"><img src="docs/media/page/lib-sea.jpg" width="100%" alt="A rock and a raft in dark blue waves before mountains"><br><a href="library/sea/GUIDE.md"><code>sea</code></a><br><sub>open water, and a still lake</sub></td>
  </tr>
  <tr>
    <td width="33%" valign="top"><img src="docs/media/page/lib-smoke.jpg" width="100%" alt="A campfire with dark smoke by a hut at night"><br><a href="library/smoke/GUIDE.md"><code>smoke</code></a><br><sub>smoke, steam, dust and fire</sub></td>
    <td width="33%" valign="top"><img src="docs/media/page/lib-spray.jpg" width="100%" alt="Spray flies up at a rock"><br><a href="library/spray/GUIDE.md"><code>spray</code></a><br><sub>what a wave throws up at a rock</sub></td>
    <td width="33%" valign="top"><img src="docs/media/page/lib-trees.jpg" width="100%" alt="An oak, a birch and a poplar bend in the wind"><br><a href="library/trees/GUIDE.md"><code>trees</code></a><br><sub>oaks, birches and poplars in the wind</sub></td>
  </tr>
  <tr>
    <td width="33%" valign="top"><img src="docs/media/page/lib-walls.jpg" width="100%" alt="Yellow balls roll off the roof of a white shed"><br><a href="library/walls/GUIDE.md"><code>walls</code></a><br><sub>a house that things fall on and lie against</sub></td>
    <td width="33%" valign="top"><img src="docs/media/page/lib-wind.jpg" width="100%" alt="Rows of red pennants show how the wind runs over a meadow"><br><a href="library/wind/GUIDE.md"><code>wind</code></a><br><sub>one wind for the whole film</sub></td>
    <td width="33%" valign="middle">Yours can be the next: <code>onda new library</code> makes the frame, and <a href="guide/library.md">a page of the guide</a> says how to fill it.</td>
  </tr>
</table>

<a name="the-films"></a>
<p align="center"><img src="docs/media/page/films.jpg" width="100%" alt="THE FILMS. The words lie in a meadow above the sea, seen from the air at noon; the red balloon floats beside them."></p>

Each film is a folder in [`workspaces/`](workspaces/), written in C or in Onda, the language made for them.

<table>
  <tr>
    <td width="50%" valign="top"><img src="docs/media/page/film-sierra.jpg" width="100%" alt="A white and blue train races along under a yellow morning sun"><br>
      <strong><a href="workspaces/sierra-night-train/">Sierra Night Train</a></strong> · 1:59<br>A night train, an avalanche, and out into the sunrise. The first film, in C, and <a href="workspaces/sierra-night-train-onda/">the same film in Onda</a>.</td>
    <td width="50%" valign="top"><img src="docs/media/still-tide-night.jpg" width="100%" alt="An island town at night with lit windows, a full moon and the beam of a lighthouse"><br>
      <strong><a href="workspaces/one-tide/">One Tide</a></strong> · 0:24, a loop<br>A day and a tide round an island town. The first film written in Onda alone.</td>
  </tr>
  <tr>
    <td width="50%" valign="top"><img src="docs/media/still-voyager-pillars.jpg" width="100%" alt="A space probe between dark red pillars of cloud, before a green light"><br>
      <strong><a href="workspaces/the-long-way-out/">The Long Way Out</a></strong> · 3:20<br>A probe, drawn after Voyager, from its launch at sunrise past the planets into the dark. In C.</td>
    <td width="50%" valign="top"><img src="docs/media/still-squirrel-forest.jpg" width="100%" alt="A red squirrel sits on a branch above a forest in many colours"><br>
      <strong><a href="workspaces/the-squirrel-and-his-wonderous-forest/">The Squirrel and His Wonderous Forest</a></strong> · 1:18<br>One oak, one forgetful squirrel, and the forest that grows from it. In C.</td>
  </tr>
  <tr>
    <td width="50%" valign="top"><img src="docs/media/page/film-turning-sky.jpg" width="100%" alt="A thunderhead, lit gold and violet, towers over a white farmhouse in the wheat"><br>
      <strong><a href="workspaces/the-turning-sky/">The Turning Sky</a></strong> · 1:58, one take<br>One farm in the wheat, one storm, from noon to the stars. In Onda.</td>
    <td width="50%" valign="top"><img src="docs/media/page/film-winters.jpg" width="100%" alt="A cathedral in scaffolding and a castle on a rock, before a golden sky"><br>
      <strong><a href="workspaces/ten-thousand-winters/">Ten Thousand Winters</a></strong> · 2:12, one take, a loop<br>One valley from the ice to a city of light, and back to the ice. In C.</td>
  </tr>
</table>

<a name="speed"></a>
<p align="center"><img src="docs/media/page/speed.jpg" width="100%" alt="Two minutes of film. Two piers lead into the sea at sunset, as long as the film took to draw: a short one, 12 s on the graphics chip, and one fifteen times as long, 180 s on the processor."></p>

The piers are drawn to scale. They show *Sierra Night Train*, 1:59 long, 2,864 pictures, at 720p. Measured on an M2 Pro with little else running, in minutes and seconds, video included; the graphics chip on 25 December 2026:

| | Graphics chip | Processor |
| :--- | :---: | :---: |
| 720p | **0:12** | 3:00 |
| 1080p | **0:26** | not measured |
| 4K | **1:38** to 1:40 | 34:46, with other work running |
| 4K, `--encoder hevc` | **1:05** | not measured |

A film with more in it takes longer: *To the Sea*, 5:06 long, took about 7 minutes at 720p: 7,344 pictures, video included, measured once on the same Mac; what else ran there was not measured.

The chip's pictures look the same as the processor's, but not to the last byte. The processor's are the reference: in the strict build it draws the first film byte for byte like the [single C file](reference/sierra-night-train/) that Onda grew out of.

<a name="read-on"></a>
<p align="center"><img src="docs/media/page/read-on.jpg" width="100%" alt="READ ON. The words stand by the hut at night, lit by a lantern; the window is bright, the balloon glows, and the sky is full of stars."></p>

| Where | What |
| :--- | :--- |
| [`docs/LANGUAGE.md`](docs/LANGUAGE.md) | the manual of the language |
| [`guide/`](guide/) | short pages on camera, light, water, night, loops, layers and more; `onda guide` prints them |
| [`docs/ENGINE.md`](docs/ENGINE.md) | how it all works, and what was measured |
| [`docs/PLAN.md`](docs/PLAN.md) | where it is going |
| [`CLAUDE.md`](CLAUDE.md) | for agents that work on Onda |

<details>
<summary><strong>The folders</strong></summary>

| Folder | What |
| :--- | :--- |
| [`engine/`](engine/) | builds and draws the pictures; written in large part in Onda, the rest in C and Metal |
| [`cli/`](cli/) | the `onda` command, the live window, and the bridge from C to Metal |
| [`language/`](language/) | the compiler, in Onda, and the C it is first built from |
| [`library/`](library/) | what `onda add` copies into a film |
| [`templates/`](templates/) | what a new film starts from |
| [`workspaces/`](workspaces/) | the films |
| [`reference/`](reference/) | the first film as the single C file it was; never edited |
| [`tests/`](tests/) | `make test` runs them all in a few minutes; one of them compares the first film with that reference byte for byte |

</details>

**Something is wrong?** See [`CONTRIBUTING.md`](CONTRIBUTING.md).

Onda drew the scenes on this page, too. They come from the films in [`workspaces/`](workspaces/) and the examples in [`library/`](library/); `./pictures.sh` in [`workspaces/front-page/`](workspaces/front-page/) draws them again, except the six stills under *The Films*.

MIT licence, see [`LICENSE`](LICENSE).
