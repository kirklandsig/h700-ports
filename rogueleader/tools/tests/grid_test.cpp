// The landscape's grids (src/land_grid.cpp) against the translated original, on random maps and moves, byte by byte.
#include <chrono>
#include <random>
#include <vector>

#include "guest.h"

BOTH(7FCC8CA4)

int main(int n, char** v) {
    open_memory();
    const long rounds = n > 1 ? atol(v[1]) : 300;
    std::mt19937 r(n > 2 ? atoi(v[2]) : 1);
    const auto half = [](u32 a, u32 x) { g_base[a] = u8(x >> 8), g_base[a + 1] = u8(x); };
    const u32 map = 0x7F200000, lines = 0x7F300000, packed = 0x7F400000, small = 0x80100000, stack = 0x80400000, camera = 0x80500000, fine = 0x90000000, coarse = 0x92000000, records = 0x94000000;
    for (u32 i = 0; i < 0x7D0000; i += 4) { const u32 x = r(); memcpy(g_base + packed + i, &x, 4); }
    s32 h = 0;
    for (u32 i = 0; i < 0x4000000; ++i) { if (i % 64 == 0) h = s32(r() % 200) - 100; h += s32((i * 2654435761u) >> 30) - 1; g_base[fine + i] = u8(std::max(-128, std::min(127, h))); }
    for (s32 y = -128; y < 352; ++y) put(lines + u32(y) * 4, packed + 0x1000 + u32(y + 128) * 0x3800);
    put(0x7FDF5E60 + 4, map); put(0x7FDF5E60 + 128, lines);
    real(small - 23844, 0.00001f); real(small - 23888, 1); real(small - 22404, 127); real(small - 22408, 0.5f); put(small - 22400, 0x43300000); put(small - 22396, 0x80000000);
    real(0x8005CF28, 3); real(0x8005CF2C, 0.5f); real(0x8005CF30, 0);
    long points = 0, wrong = 0, normals = 0; double spent[2] = {};
    std::vector<u8> after[2], notes[2];
    for (long k = 0; k < rounds; ++k) {
        for (u32 i = 0; i < 0x480; ++i) g_base[map + i] = u8(r());
        const int plain = r() % 3;
        for (u32 i = 312; i < 1144; ++i) { const u32 x = r() % 10; g_base[map + i] = plain == 0 || x < 5 ? 0 : x < 9 ? u8(r() % (plain == 1 ? 32 : 128)) : 128; }
        real(map + 36, 0.01f + float(r() % 1000) / 100); real(map + 40, 0.01f + float(r() % 1000) / 100); real(map + 44, 0.01f + float(r() % 1000) / 1000);
        half(map + 48, 1 + r() % 600); half(map + 52, r() % 300); half(map + 54, r() % 300); half(map + 56, r() % 40); half(map + 58, r() % 40); put(map + 144, fine + 0x1000000);
        for (u32 l = 0; l < 4; ++l) for (u32 q = 0; q < 4; ++q) { half(map + 148 + l * 40 + 8 + q * 2, 1 + r() % 300); put(map + 148 + l * 40 + 24 + q * 4, coarse + 0x800000 + r() % 0x400000); }
        const u32 g = 0x7FDF6240, last = r() % 8;
        const float unit = float(1u << last), from[2] = {float(s32(r() % 3000) - 200) / 4, float(s32(r() % 3000) - 200) / 4};
        float to[2];
        const int far = r() % 4;
        for (int i = 0; i < 2; ++i) to[i] = far ? from[i] + float(s32(r() % 4001) - 2000) / (far == 1 ? 20 : 200) : float(s32(r() % 3000) - 200) / 4;
        real(g, from[0]); real(g + 8, from[1]); put(g + 12, last);
        real(camera, to[0]); real(camera + 4, 5); real(camera + 8, to[1]);
        for (u32 i = 0; i <= last; ++i) {
            const u32 at = g + 16 + i * 28, size = 6 + 4 * (r() % 15);
            put(at, i); put(at + 4, size); put(at + 8, u32((s32(std::floor(from[0] * unit)) >> i) & ~1)); put(at + 12, u32((s32(std::floor(from[1] * unit)) >> i) & ~1));
            put(at + 16, r() % size & ~1u); put(at + 20, r() % size & ~1u); put(at + 24, records + i * 0x10000);
            for (u32 b = 0; b < size * size * 7; ++b) g_base[records + i * 0x10000 + b] = u8(b * 37 + i);
        }
        static Ctx c; memset(&c, 0, sizeof c);
        for (u32& x : c.r) x = r();
        c.r[1] = stack; c.r[2] = small; c.r[3] = camera; c.r[4] = to[0] >= from[0]; c.r[5] = to[1] >= from[1];
        if (r() % 10 == 0) c.r[4] = r() % 2, c.r[5] = r() % 2;
        const std::vector<u8> before(g_base + records, g_base + records + (last + 1) * 0x10000), old(g_base + g, g_base + g + 16 + 8 * 28);
        const Ctx saved = c;
        for (int run = 0; run < 2; ++run) {
            c = saved; memcpy(g_base + records, before.data(), before.size()); memcpy(g_base + g, old.data(), old.size());
            const auto t = std::chrono::steady_clock::now();
            if (run) NOW(7FCC8CA4)(c); else WAS(7FCC8CA4)(c);
            spent[run] += std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t).count();
            after[run].assign(g_base + records, g_base + records + before.size()); notes[run].assign(g_base + g, g_base + g + old.size());
            if (c.r[1] != stack) puts("stack");
        }
        if (notes[0] != notes[1]) { ++wrong; puts("the notes differ"); }
        for (u32 i = 0; i <= last; ++i) {
            const u32 size = get(g + 16 + i * 28 + 4);
            for (u32 b = 0; b < size * size * 7; ++b) {
                const u32 at = i * 0x10000 + b;
                if (after[0][at] != before[at] && b % 7 == 4) ++points;
                if (after[0][at] == after[1][at]) continue;
                if (b % 7 >= 1 && b % 7 <= 3) ++normals;
                if (++wrong <= 12) printf("round %ld grid %u of %u, size %u, point %u (%u,%u) byte %u: %02X %02X, was %02X, flags %u %u\n", k, i, last, size, b / 7, b / 7 % size, b / 7 / size, b % 7, after[0][at], after[1][at], before[at], saved.r[4], saved.r[5]);
            }
        }
    }
    printf("%ld updates, about %ld points: %ld bytes differ (%ld of normals); original %.2f ms an update, ours %.2f\n", rounds, points, wrong, normals, spent[0] / rounds, spent[1] / rounds);
    return wrong != 0;
}
