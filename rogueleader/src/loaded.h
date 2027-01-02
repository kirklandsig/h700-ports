// Code that the game loads from the disc while it runs, translated ahead (maker/prepare.cpp, loaded_pieces).
#pragma once
#include "../red_two/src/runtime/ctx.h"

namespace rt {
struct LoadedCode {
    u64 start, hash;   // of its first eight words and of all, as it may lie anywhere (interp.cpp, translated)
    u32 count;         // of words; the shortest piece comes first
    GuestFn run;
};
namespace GSWE64 {
#ifdef R2_MAKER                        // in the game's own code they are what they are, and here where that has them (game_code.cpp)
extern const LoadedCode kLoaded[];
extern const u32 kLoadedCount;
#else
extern const LoadedCode* kLoaded;
extern u32 kLoadedCount;
#endif
}
}  // namespace rt
