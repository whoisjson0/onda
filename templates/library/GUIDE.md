# @NAME@: one sentence that says what it draws

```onda
use @NAME@
shot "@NAME@" 8s {
  camera = Camera(from: (52 + t, height(56, -62) + 5, -62), to: (60, height(60, -40) + 3, -40))
  world { @NAME@((60, height(60, -40), -40), size: 6) }
}
```

What stands there then, in one or two sentences. This first piece of code is what `onda add @NAME@` prints, and it
goes to the end of a film as it stands: so it has a shot of its own, and uses no name that a film may not have.

| Setting | Without it | What it does, useful values |
| --- | --- | --- |
| `foot` (first, no name needed) | must be given | where it stands |
| `size` | 2 | its height in metres |

Its colours are the ink `@NAME@_ink`, made of the film's look. A row of that name in the film's `look` overrules it.

## What goes wrong

- **It floats or sinks:** give the ground's height, `height(x, z)`, as above.

## What it costs

The example: 160 triangles
