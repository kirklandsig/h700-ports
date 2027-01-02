# Build Rogue Leader yourself

`build.sh` makes the port from published sources and our changes. You need no disc for it, and nothing of the game is in what it makes, neither code nor data. The game's own code is made on the handheld, from the player's disc image: see [below](#how-the-games-code-gets-there).

## What you need

- Ubuntu 24.04 or newer, also in WSL, and a folder without spaces in its path.
- 1 GB of disk space and 4 GB of free memory.

```sh
sudo apt install git curl patch xz-utils python3 cmake ninja-build clang lld llvm g++
```

## Build

```sh
git clone https://github.com/kirklandsig/h700-ports
cd h700-ports/rogueleader
bash build.sh
```

The first build takes two to three minutes on a recent PC. Later ones compile only what has changed. It downloads 60 MB; everything has a fixed version and is checked.

The result is in `build/out`:

| | |
| --- | --- |
| `red_two` | The program. |
| `make` | What the handheld makes the game's code with, except for the compiler. |
| `red_two.symbols` | The program with symbols, to find out where it crashed. |
| `licenses` | The licenses of everything in it. |

Put `red_two` and the files of `make` in the place of those on your card, and leave the compiler, `make/llvm`, as it is. They belong together: the game's code is linked for just this `red_two`.

It needs glibc 2.31 or newer, and the graphics driver as `libEGL.so.1` and `libGLESv2.so.2`.

**The releases are built with clang 22** from [apt.llvm.org](https://apt.llvm.org): `CLANG=-22 bash build.sh`. Clang 18, which Ubuntu 24.04 installs, works too, but cannot read our recorded counts, and its program is slower. `JOBS=4` in front of the command limits how many files are compiled at once.

## How the game's code gets there

A console program cannot run on another processor, so somebody has to translate it, and the result is still the game's. This port leaves that to the handheld. At the first start `make/prepare` reads the program from the player's disc image, turns it into C++ with Red Two's recompiler, compiles that in 98 pieces with a clang of its own, and links the file `made/game`. The port keeps a place free in its memory and maps that file there before anything else runs (`src/game_code.cpp`). On an RG CubeXX this takes seven to eight minutes, once. What is finished stays, so it can be interrupted. After an update only what has changed is made again, which for most is a matter of seconds.

Nothing counts as right because it is there: the power may go at any moment, and cards get damaged. `make/files.txt` has the sum of every file that the work needs, `maker/objects.txt` that of each of the 98 pieces, and `made/game` ends with its own. What does not fit is made again. The pieces are the same, bit for bit, as the ones from a PC with the same compiler.

With a disc image you can do that part on the PC and copy `build/out/made` into the game's folder on your card:

```sh
CLANG=-22 bash maker/on_pc.sh /path/to/disc.iso
```

It is the game's code, translated: keep it to yourself. Git ignores `build`.

`maker/compiler.sh` builds the compiler for the handheld, `make/llvm`: clang and lld 22.1.8 in one program of 88 MB. That takes 40 minutes with ten threads, and it changes only with its version, so you can take it from a release.

## Recorded counts

The compiler makes a faster program when it knows which parts run often. `pgo/game.profdata` tells it, from missions flown on an RG CubeXX, and `maker/game.profdata` does so for the game's own code. They hold names of functions and how often they ran. You can record your own for the port's functions:

1. `COUNT=1 bash build.sh` makes `build/out/red_two.count` and `build/out/make.count`. They go onto the card as `red_two` and `make`; the compiler in there stays.
2. Add `export RL_STATS=5 LLVM_PROFILE_FILE=/a/folder/on/the/card/%p.profraw` to the launcher.
3. Fly some missions. This program is slower, and writes its counts every five seconds.
4. Copy the `.profraw` files to the PC and build again with them (`llvm-profdata-22` for clang 22):

```sh
llvm-profdata merge -o my.profdata *.profraw
bash build.sh my.profdata
```

Counts belong to the sources and the clang version they were made with. A function that has changed since then is built without them.

## What is in this folder

| | |
| --- | --- |
| `build.sh`, `build.py` | Get the parts together; compile and link them |
| `patches` | Our changes to Red Two 1.5.5, to Starlet ([`engine/starlet`](../engine)) and to Aurora, which Red Two uses for the window and the pads |
| `src` | Our own part: the threads that draw, the screen, the pace of the pictures, the sound mixer, and functions of the game written by hand |
| `pgo` | The recorded counts |
| `maker` | The part that makes the game's code on the handheld: `prepare.cpp`, its lists, what the compiler is told, and how the compiler is built |
| `tools/sysroot.sh` | The system's headers and libraries, from Debian 11, and GCC's C++ library |
| `tools/tests` | `run.sh` compares what is written by hand with what it stands for, bit by bit. It also reads damaged command streams. It needs a finished build and `qemu-user-static`, and for the functions of the game `DISC=/path/to/disc.iso`. |
| `tools/timeline.py` | Shows what each thread did, from a file that `RL_TRACE` has written |

Switches for tests, as environment variables:

| | |
| --- | --- |
| `RL_STATS=5` | Every five seconds, what the renderer did |
| `RL_TRACE=<file>` | Records who works and who waits (24 MB) |
| `RL_FPS=30` or `60` | Always this many pictures a second |
| `RL_LAND=0` | The landscape by the translated code |
| `RL_GRID_CHECK=1` | The landscape's grids both ways, compared |
| `RL_SOUND_THREAD=0` | The sound mixer on the game's own thread |
| `RL_INTERPRET=1` | Code loaded from the disc is interpreted instead of run translated |
