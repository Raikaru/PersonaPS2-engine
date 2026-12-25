# PersonaPS2-engine

The platform code shared by two native PlayStation 2 ports: [Orpheus](https://github.com/Raikaru/Orpheus) (Persona 3 FES) and
[Izanagi](https://github.com/Raikaru/Izanagi) (Persona 4). A fix here reaches both, instead of being ported by hand from one tree to the other.

It holds no game code and no game data, and does not build a program by itself: each port compiles these sources into its own executable.

## What is in it

| Directory | Contents |
|---|---|
| `src/platform` | EE libc, libm and soft-float, the PS2 kernel calls, files, sound, memory card imports, RenderWare natives |
| `src/render`, `src/movie`, `src/cri`, `src/viewer` | the renderer, movie and CRI sources that are the same in both games |
| `include/p4pc` | the headers both ports use (`guest.h`, `os.h` and others) |
| `games/<game>/ps2e/game_addrs.h` | the retail address of every function and variable the engine names |
| `tools/addrs.py` | checks and expands those headers |
| `tests` | tests that run once per game |

## Retail addresses

Many engine functions replace a retail function, so they must have the linker name the port gives that address. The engine writes a symbol:

```c
#include "ps2e/game_addrs.h"

uint64_t EN_dpadd(uint64_t a, uint64_t b)
```

and the game's header says what it is: `func_00531170` in Persona 3 FES, `func_0044e0a8` in Persona 4. Data is `EN_DATA_<name>`. A build puts exactly one
`games/<game>` directory on its include path. The names describe what the function does; where the decompilations have no confirmed name, they are ours.

**To add a symbol**, add a row to every game's header. `python3 tools/addrs.py check games/*/ps2e/game_addrs.h` fails when one is missing, unused or repeated.

## What a port provides

Some engine sources include headers that still differ between the games. The port puts them on the include path:

`p4pc/platform.h`, `p4pc/ps2_libc.h`, `p4pc/eefloat.h`, `p4pc/vu0.h`, `p4gl.h`, `p4gl_gl.h`, `p4gl_win.h`, `p4snd.h`

They are the next candidates to move. The port also provides the `third_party` directory (miniz), and compiles the same files through its EE float
launcher as before.

## Rules

- A file belongs here only when both games compile the same text. A difference in retail addresses is a symbol; a difference in behaviour stays in the ports.
- Do not add `#ifdef` branches on the game.
- Generators that read sources as text must go through `tools/addrs.py` (`read_source`), or they will not see the retail names.

## Tests

```sh
CC=clang sh tests/run.sh
```

## Licence

MIT, except the files reconstructed from the retail games, which carry no licence: see [NOTICE](NOTICE) and [REUSE.toml](REUSE.toml).
