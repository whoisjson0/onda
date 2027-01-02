# Contributing to Onda

## What you need

| | Mac | Linux |
| --- | --- | --- |
| to build and to draw | Apple's command line tools (`xcode-select --install`), ffmpeg | gcc or clang, make, ffmpeg with libx264 |
| to draw on the graphics chip | macOS 15 and an M1 or later | not possible |
| for `make test` | nothing more: `perl`, `shasum` and `expect` come with macOS | `perl`, and the compiler's sanitizers (`libasan`, `libubsan`; some systems have them as packages of their own); `expect` for one check of Ctrl-C, which is skipped without it |
| for `tests/random.sh` | `uv` | `uv` |

On Linux the tests of the graphics chip and most of those of the live window are skipped, and say so.

## Build

    ./install.sh       # gets what is missing, builds this checkout, puts its onda on the PATH
    make               # bin/onda, the compiler of the language, on a Mac the live window
    make test          # builds, then runs all tests: some minutes

`make test` prints one line for each part, and the last 40 lines of each part that failed. The whole output is
in `build/tests/NAME.log`. `tests/all.sh NAME...` runs single parts and builds nothing.

## Which tests for which change

`make test` before every pull request. While you work, these are quicker:

| You changed | Run |
| --- | --- |
| `engine/` | `make strict`, then `tests/all.sh compare engine` |
| what the graphics chip draws, on a Mac | the same, and `tests/all.sh engine-chip bridge look` |
| `cli/` | `make`, then `tests/all.sh cli build`; for `--fit`, `gif` and sound also `video`; for `onda play` also `play`; for `onda what` and `onda layers` also `what layers` |
| `cli/picture_in.onda`, `cli/outline.onda`, `templates/picture/` | `make`, then `tests/all.sh cli picture` |
| `cli/bridge.c`, `metal.c`, `ctext.c`, `whole.c`, on a Mac | also `tests/all.sh bridge look` |
| `templates/`, `engine/onda.h`, the engine's arguments | also `tests/cli.sh --real` and `tests/all.sh language` |
| `install.sh` | `tests/install.sh` |
| `language/` | `make language`: it runs `tests/language.sh` itself |
| who looks at a value and who gets a copy, in the compiler | also `tests/random.sh` |
| `library/NAME/` | `tests/library.sh NAME`, then `tests/library.sh together` |
| `docs/LANGUAGE.md`, `guide/`, `templates/onda/` | `tests/language.sh manual`: it draws the examples |

A fault that no test sees gets a check of its own, in the same change.

## What must stay as it is

- **Pictures stay the same bytes.** `tests/compare.sh` compares the train film with `reference/`. A change that
  shall alter pictures says so, and why.
- **Never edit `reference/`.** It is what the engine is measured against.
- **Never edit `language/seed/` by hand.** It is the compiler, translated by itself. `make language` writes it;
  commit it together with the sources.
- `engine/` holds nothing of a single film. It gets a new feature when a second film needs it.
- The engine builds and runs without Metal.
- No stubs, and no test that is made to pass.

`CLAUDE.md` has the rules in full; it is written for agents, and is as useful to people. `docs/ENGINE.md`
explains the engine and the command, `docs/COMPILER.md` the compiler, `docs/PLAN.md` what is open.

## Versions

`onda --version` says which Onda this is. The number stands in one place, `ONDA_VERSION` in `cli/cli.h`, and follows
[semantic versioning](https://semver.org): MAJOR.MINOR.PATCH.

- PATCH: faults are mended, and films need no change.
- MINOR: something new, such as a command, an option, a library or a word of the language.
- MAJOR: a film or a command line that worked has to be changed. Before 1.0.0 this raises MINOR instead.

A release is a commit on `main` that changes the number, with the tag `v` and the number, such as `v0.1.0`.
`install.sh --ref v0.1.0` then installs that one.

## Reporting a fault

Open an issue on the Issues page of the repository. It needs:

- the film, or the smallest part of it that still shows the fault, with its `onda.conf`;
- the command, all that it printed, and for a wrong picture the time in the film and the picture;
- the machine and its system, the compiler (`cc --version`), and whether `--engine c` shows the fault, too.

If `onda` says `This is a fault of Onda, not of the film`, it is always worth an issue.
