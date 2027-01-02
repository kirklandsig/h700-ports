// The landscape's native loops (src/land.cpp) against the translated originals, on random grids and settings, byte by byte.
#include <random>

#include "guest.h"

BOTH(7FCC33C4) BOTH(7FCC3494) BOTH(7FCC37DC)

int main(int n, char** v) {
    open_memory();
    const long rounds = n > 1 ? atol(v[1]) : 200000;
    std::mt19937 r(n > 2 ? atoi(v[2]) : 1);
    const u32 grid = 0x80200000, shades = 0x80300000, stack = 0x80400000;
    for (u32 i = 0; i < 0x40000; ++i) g_base[grid + i] = u8(r()), g_base[shades + i] = u8(r());
    long vertices = 0, wrong = 0, glides = 0;
    static u8 bytes[2][65536];
    for (long k = 0; k < rounds; ++k) {
        const int which = r() % 3;
        real(0x80099230, float(int(r() % 300) - 150) * (r() % 2 ? 1.0f : 0.37f));
        real(0x80099234, r() % 4 ? 1.0f : float(r() % 1000) / 700);
        static Ctx c; memset(&c, 0, sizeof c);
        for (u32& x : c.r) x = r();
        c.gqr[1] = 0x08070804; c.gqr[2] = 0x07070807; c.gqr[3] = 0x01040104; c.gqr[4] = 0x01060106; c.gqr[5] = 0x00040004; c.gqr[6] = 0x10050707; c.gqr[7] = 0x00060006;
        c.r[1] = stack;
        c.r[3] = r() % 65536; c.r[4] = r() % 65536; c.r[5] = 2 + r() % 40; c.r[6] = u32(int(r() % 65) - 32); c.r[7] = r() % 3 ? u32(int(r() % 33) - 16) : 0;
        const int kind = r() % 6;   // far, near, and all sorts of ways between
        c.r[8] = kind == 0 ? u32(-int(r() % 0x08000000)) : kind == 1 ? 0x08000000u + r() % 0x04000000 : kind == 2 ? 0 : kind == 3 ? 0x08000000u : r() % 0x08000000;
        c.r[9] = kind < 4 && r() % 2 ? 0 : u32(int(r() % 0x01000000) - 0x00800000); c.r[10] = r() % 2 ? 0 : u32(int(r() % 0x00100000) - 0x00080000);
        const u32 at = stack + 0x100, width = stack + 0x140, left = stack + 0x180, shade = stack + 0x1C0;
        put(stack + 8, at); put(stack + 12, width); put(stack + 16, left); put(stack + 20, shade);
        for (int i = 0; i < 4; ++i) {
            put(at + 4 * i, grid + 0x10000 + r() % 0x8000); put(width + 4 * i, 1 + r() % 64); put(left + 4 * i, 1 + r() % 12); put(shade + 4 * i, shades + 0x10000 + r() % 0x8000);
        }
        u32 before[16], after[2][17], size[2];
        for (int i = 0; i < 16; ++i) before[i] = get(at + (i / 4) * 0x40 + i % 4 * 4);
        const Ctx saved = c;
        for (int run = 0; run < 2; ++run) {
            c = saved;
            for (int i = 0; i < 16; ++i) put(at + (i / 4) * 0x40 + i % 4 * 4, before[i]);
            g_pipe = bytes[run]; g_pipeEnd = bytes[run] + sizeof bytes[run] - 64;
            switch (which * 2 + run) {
            case 0: WAS(7FCC33C4)(c); break; case 1: NOW(7FCC33C4)(c); break;
            case 2: WAS(7FCC3494)(c); break; case 3: NOW(7FCC3494)(c); break;
            case 4: WAS(7FCC37DC)(c); break; case 5: NOW(7FCC37DC)(c); break;
            }
            size[run] = u32(g_pipe - bytes[run]);
            for (int i = 0; i < 16; ++i) after[run][i] = get(at + (i / 4) * 0x40 + i % 4 * 4);
            after[run][16] = c.r[3];
            if (c.r[1] != stack) printf("stack\n");
        }
        vertices += size[0] / 11; glides += kind >= 4;
        if (size[0] != size[1] || memcmp(bytes[0], bytes[1], size[0]) || memcmp(after[0], after[1], sizeof after[0])) {
            if (++wrong <= 12) {
                u32 i = 0; while (i < size[0] && i < size[1] && bytes[0][i] == bytes[1][i]) ++i;
                printf("loop %d kind %d glide %08X aside %d: %u and %u bytes, first difference at %u (vertex %u byte %u): %02X %02X; places %s\n", which, kind, saved.r[8], int(saved.r[7]), size[0], size[1], i, i / 11,
                       i % 11, bytes[0][i], bytes[1][i], memcmp(after[0], after[1], sizeof after[0]) ? "differ" : "same");
            }
        }
    }
    printf("%ld strips, %ld vertices, %ld strips on the glide; %ld wrong\n", rounds, vertices, glides, wrong);
    return wrong != 0;
}
