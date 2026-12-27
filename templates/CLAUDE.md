# @TITLE@

A film drawn completely by code, in C, with the Onda engine. This folder is its workspace.

## Commands (anywhere inside this folder)

    onda shots                 # list the shots: number, start, length, name
    onda still 0:03.5          # one finished picture, in out/; --pass 1, 2 or 3. `onda layers 0:03.5` takes it apart
    onda sheet 1               # shot 1 in one picture, and what jumps; or 0:02-0:04, or without 1 the film
    onda compare 0:03.5        # after a change: before, now, difference; without a time: where the film differs
    onda play 0:03.5           # Mac: a live window that follows every saved change; C: the camera, K its line
    onda live                  # what that window shows now, and its camera; `onda help`: the rest
    onda render 1              # a video of shot 1; 2-5 for several; without a number the whole film, in out/
    onda render --quality draft --size 480p    # a quick look; `onda help` shows the rest
    onda render --fit 10MB     # if it is larger, also a file of at most 10 MB, to send
    onda gif 1 --fit 8MB       # shot 1 as a GIF that repeats; says if one sees the seam

They compile the film by themselves. Finished shots are kept, so a stopped render goes on where it
was. Any change to the code redoes every shot, so work with stills and single shots.
Stills and `onda shots` work while a render runs; a second render in this folder is refused.
Passes: 1 model; 2 colour, light and shadow; 3 marks on the ground, lines and powder, too; 4 finished.

A shot repeats without a seam (`onda gif` says so) if it looks at `t = f->seconds` as at `t = 0`: let
everything go round a whole number of times with `f->u`, and make its seconds a whole number of pictures;
never move a thing by `f->n`, for the check does not see that. Films stay silent; only if sound is
asked for: ENGINE.md section 2, "Sound".

## How the film is built up

- `onda.conf`: title, size, frames a second, quality, engine, encoder.
- `film.c`: the film. Split it when it grows: every `*.c` in this folder is compiled; headers may also
  lie in subfolders. A variable or function only one file needs is `static`.
- One `.c` file defines `const Film film`: the shots, the colours (`Look`), the materials, the ground's
  height, and the functions the engine calls.
- A shot's scene function sets the camera, the light and what moves only in that shot. `scenery` adds
  what never moves, once a shot. `world` adds what every frame needs.
- `out/` holds videos and stills. `.onda/` holds the build and finished shots; it is safe to delete.

Read before writing code:
- `onda.h`: everything a film may use.
- `ENGINE.md`: the engine's guide. Section 1 is what it offers, section 2 the film's side with a whole
  small film. The end of `onda guide` says where the two lie.

## The graphics chip
On a Mac this workspace starts with `engine = metal` in `onda.conf`: far faster, and it looks the same.
`engine = c` or `--engine c` switches to the C engine; without a line the chip draws, too. It runs
`paint`, `light`, `ground.kind`, `path.x`, `path.y` and all they call, so in those: no `double` (write
`.5f`, `sinf`), no `static` inside a function that changes, nothing changed in the film's variables, no
pointers in them or in tables, no function pointers, recursion, `goto` or `printf`. No double cut to a
whole number or compared: write `(int)(.29f * 100)`. Tell shots apart by `f->shot->id`, not by name. If
it cannot, `onda` says `the graphics chip cannot draw this film:` with the reason, and the C engine draws
it. Full list: ENGINE.md section 9.

## Rules
- **A frame depends only on its time.** Functions are called for times out of order and shots run in
  separate processes. Use `f->t` and `rnd(...)`; never `rand()`, the clock, a file, or something
  remembered from the frame before. What a film keeps in variables, `begin` resets for every frame.
- **Never renumber materials or part ids.** They are the seeds of the strokes: a new number redraws
  everything made of it. Give new materials new numbers at the end.
- **Units are metres and seconds**; colours are 0 to 1; y is up and, looking towards +z, +x is on the
  right. If the subject is tiny, scale its world up. Normals must have length 1: `norm()`.
- In the engine's structs 0 means "the default". `f->t` begins at 0 in every shot, `f->clock` runs
  through the whole film. Round bodies (`lathe`), values through keys (`TWEEN`), the place of a point in
  the picture, water, a long take from far to near (`LIFTS`, `.take`), strokes that bend (`flow`),
  surfaces that draw their own strokes: ENGINE.md section 2. What covers what: `f->layer`, `onda guide layers`.
- Do not change the engine for one film. If it lacks something, say so.
- **Look at pictures before you say it is done.** Open the sheet of each shot you changed and read what
  `onda sheet` says of jumps. Then stills: does pass 1 or 2 show the fault, too? Then render it and watch.
