// The game's own code. It is not in this program: the handheld makes it from the player's disc (maker/prepare.cpp) and links it for
// the one place in this program's memory that is kept free for it. Before anything else runs, the file with it is mapped there.
#pragma once
#include <cstddef>

#include "../red_two/src/runtime/table.h"
#include "loaded.h"

namespace rt {

// What the file begins with (maker/prepare.cpp writes it as C++).
struct GameCode {
    const u8* port;             // the build ID of the program that it was linked for (20 bytes)
    const RegionCode* region;   // its functions
    const LoadedCode* loaded;   // and the pieces of code that it loads while it runs, translated ahead
    const u32* loadedCount;
};

struct CodePart { const void* at; size_t size; };
CodePart game_code();            // where the file is in memory: its constants and instructions

}  // namespace rt
