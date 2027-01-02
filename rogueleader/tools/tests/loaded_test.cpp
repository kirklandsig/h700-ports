// Code that the game loads while it runs, and how the program knows it again (interp.cpp, translated): every piece has to be found
// wherever it lies, also at the end of the memory, and nothing else, without a look at pages that are not there.
// loaded_test <loaded.bin: the pieces' words, in the order of kLoaded>
#include <sys/mman.h>

#include <cstdio>
#include <cstdlib>

#define R2_MAKER 1      // (kLoaded is in this program)
#include "interp.cpp"

namespace rt {
u8* g_base;
u8* g_vmRead[kVmLen >> 12];
static int misses;
u8* vmMiss(u32, bool) { ++misses; return nullptr; }
bool envFlag(const char*) { return false; }
}  // namespace rt
using namespace rt;

int main(int argc, char** argv) {
    g_base = static_cast<u8*>(mmap(nullptr, 1ull << 32, PROT_NONE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE, -1, 0));
    const u32 memory = 0x80000000u, end = memory + kMem1Mapped, paged = kVmStart + 0x10000;
    mprotect(g_base + memory, kMem1Mapped, PROT_READ | PROT_WRITE);
    for (u32 a = memory; a < end; a += 4) *reinterpret_cast<u32*>(g_base + a) = u32(rand()) * 2654435761u;
    // four pages of the game's paged memory are there, those after them are not
    mprotect(g_base + paged, 0x4000, PROT_READ | PROT_WRITE);
    for (u32 i = 0; i < 4; ++i) g_vmRead[(paged - kVmStart) / 4096 + i] = g_base + paged + 4096 * i;

    FILE* f = argc > 1 ? fopen(argv[1], "rb") : nullptr;
    if (!f) { puts("no loaded.bin"); return 1; }
    int looked = 0, wrong = 0;
    const auto expect = [&](u32 pc, GuestFn what) { ++looked; if (translated(pc) != what) ++wrong; };
    static u8 piece[65536];
    for (u32 i = 0; i < GSWE64::kLoadedCount; ++i) {
        const u32 n = GSWE64::kLoaded[i].count * 4;
        const GuestFn run = GSWE64::kLoaded[i].run;
        if (fread(piece, 1, n, f) != n) { puts("loaded.bin is too short"); return 1; }
        for (int round = 0; round < 60; ++round) {
            const u32 pc = round == 0 ? end - n : round == 1 ? paged + 0x4000 - n : memory + u32(rand()) % ((kMem1Mapped - 65536) / 4) * 4;
            memcpy(g_base + pc, piece, n);
            expect(pc, run), expect(pc, run);   // (the second time it is remembered)
            u8& other = g_base[pc + u32(rand()) % n];
            const u8 was = other;
            other ^= 1u << rand() % 8;
            expect(pc, nullptr);
            other = was;
            expect(pc, run);
            g_base[pc + 1] ^= 64;
        }
        memcpy(g_base + paged + 0x4000 - n + 4, piece, n - 4);   // its last word would be on a page that is not there
        expect(paged + 0x4000 - n + 4, nullptr);
    }
    printf("%u pieces, looked %d times; %d wrong, %d pages asked for\n", GSWE64::kLoadedCount, looked, wrong, misses);
    return wrong || misses ? 1 : 0;
}
