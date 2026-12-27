# live: a person and an agent at one film

The person has the film before them in the window of `onda play` (Mac). The agent works beside it, in the
same folder, and asks the window with `onda live`. Nothing it asks takes the focus or moves the window.

    onda live                  # a sentence, then the facts: moment, camera, number in the hand, mistake
    onda live 0:42             # show them this moment; it stands still if it stood still
    onda live stop             # and: onda live go
    onda live picture          # what they see now, in out/, also a view turned by hand; or picture NAME
    onda live changes          # what was turned or saved since the window was opened

**Begin with a look.** "This here is too dark" means what the window shows. Ask `onda live` for shot and
moment, `onda live picture` for the picture, and open it. `click` is the place they last clicked, in points
of a still from the upper left corner, and `seen` what lies there: material, thing, line in the film. It is
known if the film stood still; else ask `onda what TIME X,Y`.

**After a change**
1. Save the file. The window follows by itself: numbers at once, other code when it is built.
2. Ask until `save` says `shown`. `not shown` means a mistake: it stands under `error`, and in `onda check`.
3. `onda live 0:42`, if what changed is to be seen at another moment. Then say in a sentence what to look at.

**A view they have found.** With C they take the camera and turn it. Then `view` says `turned by hand`, and
`camera` is the line for the film: copy it into the shot as `camera = Camera(...)` (in C as it stands
there).

**A number they have turned** is in the file as soon as it has stood still for a moment. So read the file
again before you write it, and leave their numbers as they are: `onda live changes` says which ones they
were (`by hand`). U in the window takes back the last change of a number, also one of yours.

**Their hand goes first.** While a number or the camera is in their hand, and for two seconds after a key or
the mouse, the moment is not changed: `onda live` says so and ends with status 1. Do not try again and
again. Tell them the moment, and let them go there.

**In a script**: status 0 done, 1 not done (the reason is on standard error), 2 wrong use, 3 no window shows
this film. Without a window use `onda still 0:42` and `onda sheet`.
