// The sound driver's own reverb and ours (src/reverb.cpp) on the same sound, bit by bit: reverb_test <main.dol> [frames]
#include <time.h>

#include <vector>

#include "guest.h"

BOTH(80026EA4)
namespace rt { void reverb(u32, u32, u32, u32, float, float);
namespace GSWE64 { void f_80026F40(Ctx&); }
}
static u32 heap = 0x80200000u;
namespace rt { namespace GSWE64 {
void f_80005298(Ctx& c) { memset(g_base + c.r[3], int(c.r[4]), c.r[5]); }
void f_80026E50_stub(Ctx& c) { u32 n = c.r[3]; c.r[3] = heap; heap += (n + 63) & ~31u; }
void f_80053BEC(Ctx& c) { c.f[1] = c.ps1[1] = pow(c.f[1], c.f[2]); }
} 
void dispatch(Ctx& c, u32) { GSWE64::f_80026E50_stub(c); }
}
static double now() { timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec * 1e3 + t.tv_nsec * 1e-6; }
int main(int argc, char** argv) {
    const int frames = argc > 2 ? atoi(argv[2]) : 2000;
    open_memory();
    static Ctx c;
    c.r[1] = 0x80300000u, c.r[2] = 0x8009ea20u, c.r[13] = 0x80097000u;
    // the program's constants: its sections' places in the file, in memory, and their sizes
    std::vector<u8> dol(4 << 20);
    FILE* f = argc > 1 ? fopen(argv[1], "rb") : nullptr;
    if (!f || fread(dol.data(), 1, dol.size(), f) < 0x100) { puts("no main.dol"); return 1; }
    fclose(f);
    const auto field = [&](int i, int k) { u32 x; memcpy(&x, dol.data() + 4 * (18 * k + i), 4); return __builtin_bswap32(x); };
    for (int i = 0; i < 18; ++i) if (const u32 from = field(i, 0), to = field(i, 1), size = field(i, 2); to >= 0x80000000u && to + size <= 0x80100000u) memcpy(g_base + to, dol.data() + from, size);
    int bad = 0;
    for (int kind = 0; kind < 6; ++kind) {
        const float cross = kind == 1 || kind == 4 ? 0.3f : 0.f, before = kind == 2 || kind == 4 ? 0.05f : 0.f;
        u32 work[2], buffer = 0x80100000u;
        for (int side = 0; side < 2; ++side) {
            work[side] = 0x80110000u + 0x1000 * side;
            heap = 0x80200000u + 0x80000 * side;
            memset(g_base + work[side], 0, 0x200);
            c.r[3] = work[side];
            c.f[1] = c.ps1[1] = 0.7f, c.f[2] = c.ps1[2] = 3.f - 0.4f * kind, c.f[3] = c.ps1[3] = 0.6f, c.f[4] = c.ps1[4] = 0.5f, c.f[5] = c.ps1[5] = before, c.f[6] = c.ps1[6] = cross;
            GSWE64::f_80026F40(c);
        }
        double t[2] = {};
        for (int n = 0; n < frames; ++n) {
            for (int side = 0; side < 2; ++side) {
                srand(unsigned(n) * 7u + unsigned(kind));
                const int loud = n % 400 < 150 ? 1 << (n % 23) : 0;
                for (int i = 0; i < 480; ++i) put(buffer + 0x2000 * side + 4 * i, loud ? u32(rand() % (2 * loud) - loud) : 0u);
                put(0x80101000u, buffer + 0x2000 * side), put(0x80101004u, buffer + 0x2000 * side + 640), put(0x80101008u, buffer + 0x2000 * side + 1280);
                c.r[3] = 0, c.r[4] = 0x80101000u, c.r[5] = work[side];
                const double a = now();
                if (side == 0) WAS(80026EA4)(c);
                else reverb(get(0x80101000u), get(0x80101004u), get(0x80101008u), work[1], real(c.r[2] - 10824), real(c.r[2] - 10876));
                t[side] += now() - a;
            }
            if (memcmp(g_base + buffer, g_base + buffer + 0x2000, 1920)) { if (!bad++) { int i = 0; while (get(buffer + 4 * i) == get(buffer + 0x2000 + 4 * i)) ++i; printf("kind %d frame %d sample %d: %d %d\n", kind, n, i, int(get(buffer + 4 * i)), int(get(buffer + 0x2000 + 4 * i))); } }
        }
        for (u32 i = 0; i < 0x60000; i += 4) if (const u32 a = get(0x80200000u + i), b = get(0x80280000u + i); a != b && b - a != 0x80000u) { ++bad, printf("kind %d: the lines differ at %x\n", kind, i); break; }
        for (int i = 0; i < 0x1C0; i += 4) {   // (their addresses do)
            const u32 a = get(work[0] + i), b = get(work[1] + i);
            if (a != b && b - a != 0x80000u) ++bad, printf("kind %d: word %d of the record: %08x %08x\n", kind, i, a, b);
        }
        printf("kind %d: %.1f us a call before, %.1f now; %d differ\n", kind, 1000 * t[0] / frames, 1000 * t[1] / frames, bad);
    }
    return bad != 0;
}
