# Licenses

The program as a whole is under the [GPL-3.0](../LICENSE), because Starlet is. Every release has the full texts in its folder `licenses`; `build.sh` writes them too.

| Part | From | License |
| --- | --- | --- |
| Red Two 1.5.5, **modified by us in December 2026** | [gminustwo/red_two](https://github.com/gminustwo/red_two), which has parts of [ZeDctr/red_two_plus](https://github.com/ZeDctr/red_two_plus) | MIT |
| Starlet, **modified by us in December 2026** | [Producdevity/starlet](https://github.com/Producdevity/starlet) | GPL-3.0 |
| The way to see which memory the game wrote (`src/pages.cpp`) | [Producdevity/gekko-recomp](https://github.com/Producdevity/gekko-recomp) | GPL-3.0 |
| Our own files: `src`, `maker`, `tools`, `patches` | this folder | GPL-3.0 |
| Aurora, **modified by Red Two and by us in December 2026** | [encounter/aurora](https://github.com/encounter/aurora) | MIT |
| magic_enum 0.9.8, part of Aurora | [Neargye/magic_enum](https://github.com/Neargye/magic_enum) | MIT |
| rcheevos 12.5.0 | [RetroAchievements/rcheevos](https://github.com/RetroAchievements/rcheevos) | MIT |
| QR Code generator | [nayuki/QR-Code-generator](https://github.com/nayuki/QR-Code-generator) | MIT |
| SDL 3.4.4 | [libsdl-org/SDL](https://github.com/libsdl-org/SDL) | zlib |
| Dear ImGui 1.91.9b | [ocornut/imgui](https://github.com/ocornut/imgui) | MIT |
| FreeType 2.14.3 | [freetype.org](https://freetype.org) | FreeType License |
| libpng 1.6.58 | [pnggroup/libpng](https://github.com/pnggroup/libpng) | libpng |
| zlib 1.3.2 | [madler/zlib](https://github.com/madler/zlib) | zlib |
| Zstandard 1.5.7 | [facebook/zstd](https://github.com/facebook/zstd) | BSD-3-Clause |
| xxHash 0.8.4 | [Cyan4973/xxHash](https://github.com/Cyan4973/xxHash) | BSD-2-Clause |
| {fmt} 11.1.4 | [fmtlib/fmt](https://github.com/fmtlib/fmt) | MIT |
| Abseil 20240722.0 | [abseil/abseil-cpp](https://github.com/abseil/abseil-cpp) | Apache-2.0 |
| JSON for Modern C++ 3.12.0 | [nlohmann/json](https://github.com/nlohmann/json) | MIT |
| DejaVu Sans Condensed 2.37, the letters of the settings menu (`package/rogueleader/font.ttf`) | [DejaVu fonts](https://github.com/dejavu-fonts/dejavu-fonts) | Bitstream Vera and Arev licenses (`package/DejaVu-2.37.txt`) |
| GCC 13.1 runtime (libstdc++, libgcc) | [Ubuntu Toolchain PPA](https://launchpad.net/~ubuntu-toolchain-r/+archive/ubuntu/test) | GPL-3.0 with the GCC Runtime Library Exception |
| The few lines of glibc 2.31 that start a program | [Debian 11](https://packages.debian.org/bullseye/libc6-dev) | LGPL-2.1 with an exception for them |

The graphics driver, glibc, and the system's sound, pad and download libraries are your firmware's and not part of the program.

The downloads have a second program beside the port, `make/llvm`: the compiler and linker of [LLVM 22.1.8](https://llvm.org), unchanged, under the Apache License 2.0 with LLVM exceptions (`maker/LLVM-LICENSE.txt`).

Nothing of the game is in the repository or in the downloads, neither its code nor its data. The handheld makes the game's code from the player's own disc image. What it makes belongs to the game's owners like the disc itself: do not pass it on.

Parts of the program are copyright © 2026 The FreeType Project (https://freetype.org). All rights reserved.

Star Wars and Rogue Leader are trademarks of Lucasfilm Ltd. This project has no connection to Lucasfilm or Nintendo.
