// What the tests need of the runtime: the console's memory, and little or nothing for what the functions should not reach.
#pragma once
#include <sys/mman.h>

#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "gen.h"

namespace rt {
u8 *g_base, *g_vmRead[kVmLen >> 12], *g_vmWrite[kVmLen >> 12], *g_pipe, *g_pipeEnd;
volatile u32 g_irqPending;
GuestFn* g_callTab;
u32 g_callBase, g_callBytes;
const QuantScales g_quant;
QuantScales::QuantScales() { for (int i = 0; i < 64; ++i) { const int e = i < 32 ? i : i - 64; load[i] = __builtin_ldexpf(1, -e); store[i] = __builtin_ldexpf(1, e); } }
u64 ldSlow(u32, int) { puts("a slow load"); exit(1); }
void stSlow(u32, u64, int) { puts("a slow store"); exit(1); }
void pipeFull() {}
void safepoint(Ctx&, u32) {}
bool envFlag(const char*) { return false; }
void logf(const char*, const char* f, ...) { va_list a; va_start(a, f); vprintf(f, a); va_end(a); puts(""); }
u32 fctiw(Ctx& c, double v, bool truncate) {
    if (v != v) return 0x80000000u;
    const u32 mode = truncate ? 1 : c.fpscr & 3;
    const double r = mode == 1 ? std::trunc(v) : mode == 2 ? std::ceil(v) : mode == 3 ? std::floor(v) : std::nearbyint(v);
    return r >= 2147483648.0 ? 0x7FFFFFFFu : r < -2147483648.0 ? 0x80000000u : u32(s32(r));
}
}  // namespace rt
using namespace rt;

inline void open_memory() {
    g_base = static_cast<u8*>(mmap(nullptr, 1ull << 32, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE, -1, 0));
    if (g_base == MAP_FAILED) { puts("no memory"); exit(1); }
}
// A word of it, in the console's order of bytes
inline void put(u32 a, u32 x) { x = __builtin_bswap32(x); memcpy(g_base + a, &x, 4); }
inline u32 get(u32 a) { u32 x; memcpy(&x, g_base + a, 4); return __builtin_bswap32(x); }
inline void real(u32 a, float f) { put(a, __builtin_bit_cast(u32, f)); }
inline float real(u32 a) { return __builtin_bit_cast(float, get(a)); }

// A function of the game as translated, and ours, which the game's code calls in its place. Ours asks for the other by its address.
#define WAS(a) GSWE64::f_##a##_orig
#define NOW(a) GSWE64::f_##a
#define BOTH(a) namespace rt::GSWE64 { void f_##a##_orig(Ctx&), f_##a(Ctx&); } static const bool known_##a = known(0x##a, WAS(a));
inline struct { u32 address; GuestFn run; } originals[8];
inline bool known(u32 address, GuestFn run) {
    for (auto& o : originals) if (!o.run) return o = {address, run}, true;
    return false;
}
namespace rt {
GuestFn lookupOrig(u32 address) {
    for (const auto& o : originals) if (o.address == address) return o.run;
    puts("an unknown function"); exit(1);
}
}  // namespace rt
