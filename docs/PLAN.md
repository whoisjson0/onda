# Onda: where it stands, and what comes next

How what exists works is in `ENGINE.md`, `LANGUAGE.md` and `COMPILER.md`.

## Where it stands

- **The engine** draws films by code, on the processor (the C engine) or on a Mac's graphics chip. The C engine
  is the reference: its strict build draws "Sierra Night Train" byte for byte like the film's first version in one
  file. The chip's pictures look the same and take a fraction of the time.
- **The language Onda** has a compiler written in itself, a manual, and `onda check`, which says what is wrong and
  what to write instead. New films are in Onda, or in C with `--language c`. The train film stands in both and gives
  the same bytes.
- **Libraries**: 19 of them, from clouds to letters, markers and trees. `onda add` copies one into a film.
- **Questions to a film**: `onda ask`, `what`, `why`, `layers` and `sheet` tell in words and numbers what a picture
  shows, what hides a thing and where something jumps. An agent that makes a film needs that most.
- **The engine is in Onda** where that is possible. What stays C stays so on purpose: `ENGINE.md` section 7,
  "The engine's files in Onda", gives the reason for each file.
- **The command** plans, draws, joins and shares in Onda. Building, the live window, sound and the bridge that
  makes Metal of C are in C and Objective-C.
- **Linux**: all but the graphics chip and the live window works, with gcc and with clang.

## What comes next

- **More of the command in Onda**, where it reads better than C. What only talks to the system may stay C.
- **More libraries and more pages in `guide/`**, as films show what is missing.
- **What a large film asked for.** `workspaces/to-the-sea/`, one take of 5:06 over 5.5 km, was made without a change of
  the engine. It goes round these:

  | Where | Wish |
  | --- | --- |
  | the command | many stills with one start; a quick `onda sheet`: of a film with one long shot it looks for jumps in all of it, which took 11 minutes |
  | | `onda ask` with more than six digits, and with whole lists |
  | | `onda still --without Ground` should not count the ground's triangles |
  | light | the large shadow map ends in a straight line on the land; shadows should thin out there, and with their length |
  | | haze comes in seven steps for a material without a `haze` of its own |
  | the ground | its marks by place (`marks(x, z)`) and by kind; now they can only be switched off along the path. `nib` by place, as `paint` is |
  | the chip | which functions become real calls goes by the size of the whole film (`ENGINE.md` section 9), so a smaller film can be slower |
  | the compiler | all `let`s that are worked out beforehand share one budget. When heavy tables use it up, the message names a small thing, not the tables |

## What is open, and why

- **Sound in Onda.** Only a film in C can have sound. How sound is said in the language is not decided.
- **The chip's own program** (`engine/chip.metal`) in Onda. Three of its stages were tried with the Metal that the
  compiler would write, made by hand: the same bytes in the same time. So it brings one language for everything,
  but no speed and no better picture.
- **A graphics chip outside the Mac.** `engine/gpu.h` is the only door to Metal, so another one can stand behind it.
  Nobody has tried.
- **Other Macs.** The chip was only used on an M2 Pro with macOS 27.2. It asks for macOS 15 and an M1 or later.
- **A whole film at 1080p with the C engine** was never drawn.
- **The usual encoder** is x264: smaller files for the same look. H.265 by the Mac (`--encoder hevc`) is quicker at 4K
  for films that the chip draws quickly.
- **A change of code redoes every shot.** To guess which shots a change touches would risk a film with old shots in it.
- **One ground, one path.** The ground is one height for each place, so caves are built from shapes. A `path` runs
  towards +z only. Both wait until a film needs more.
- **Sizes tuned for one film**, such as the 900 m of the big shadow map, become settings when a second film needs it.
