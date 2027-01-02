// The matrix functions (src/pair.cpp) against the translated originals, on random numbers, odd ones among them, and on matrices
// that overlap: every register and the memory around, bit by bit.
#include <random>

#include "guest.h"

BOTH(7FC8F9F0) BOTH(7FC90610)

int main(int n, char** v) {
    open_memory();
    const long rounds = n > 1 ? atol(v[1]) : 200000;
    std::mt19937 r(n > 2 ? atoi(v[2]) : 1);
    const u32 base = 0x80098000, size = 512, last = 0x80098D10;
    const auto bits = [](float f) { return __builtin_bit_cast(u32, f); };
    long wrong = 0, large = 0;
    for (long k = 0; k < rounds; ++k) {
        const int which = r() % 2, kind = r() % 8;   // anything at all; tiny numbers; zeros; else ordinary ones
        static Ctx c[2];
        u8 before[size], after[2][size];
        for (u32 i = 0; i < size; i += 4) put(base + i, kind == 0 ? r() : kind == 1 ? r() & 0x807FFFFFu : kind == 2 ? r() & 0x80000000u : bits(float(s32(r())) / 1034247.5f));
        memcpy(before, g_base + base, size);
        large += kind == 0;
        for (int i = 0; i < 8; i += 4) real(last + i, k % 3 ? float(i / 4) : float(s32(r())) / 1e9f);
        memset(c, 0, sizeof c);
        c[0].r[4] = base + r() % 17, c[0].r[5] = base + 128 + r() % 7;
        const u32 to[] = {c[0].r[4], c[0].r[5], c[0].r[4] + 4, base + 256};
        c[0].r[3] = to[r() % 4], c[0].r[1] = base + (r() % 31 ? 480 : 84);   // (a stack across them, too)
        for (int i : {1, 14, 15, 31}) c[0].f[i] = double(s32(r())), c[0].ps1[i] = double(s32(r()));
        c[1] = c[0];
        for (int run = 0; run < 2; ++run) {
            memcpy(g_base + base, before, size);
            switch (which * 2 + run) {
            case 0: WAS(7FC8F9F0)(c[0]); break; case 1: NOW(7FC8F9F0)(c[1]); break;
            case 2: WAS(7FC90610)(c[0]); break; case 3: NOW(7FC90610)(c[1]); break;
            }
            memcpy(after[run], g_base + base, size);
        }
        if ((memcmp(&c[0], &c[1], sizeof(Ctx)) || memcmp(after[0], after[1], size)) && ++wrong <= 12) printf("round %ld: %s with numbers of kind %d differs\n", k, which ? "a product" : "a point", kind);
    }
    printf("%ld points and products, %ld of them with any bits at all; %ld wrong\n", rounds, large, wrong);
    return wrong != 0;
}
