// The mixer before (red_two's) and now (src/musyx_dsp.cpp) on the same memory, the same list again and again: its voices play on.
// dsp_test <dsp.bin> [lists]. The file is the game's memory at one of the sound driver's lists: a program whose musyx_dsp.cpp is
// compiled with -DRL_DSP_DUMP writes it at the list that the variable RL_DSP_DUMP names.
#include <time.h>
#include <unistd.h>

#include <string>

#include "guest.h"
#include "runtime.h"

namespace rt {
static u8* arams[2]; static int side;
bool musyxDspMail(u32, u32&); bool oldDspMail(u32, u32&);
u8* aramBase() { return arams[side]; }
u8* physPtr(u32 a, u32 n) { a &= 0x3FFFFFFF; return a >= 0x1800000 || n > 0x1800000 - a ? nullptr : g_base + a; }
void watchHost(u32, u32, const char*) {}
void aiTraceEvent(char, u32) {}
void schedule(int, u64) {}
namespace audio { int outputChannels() { return 2; } }
}
static double now() { timespec t; clock_gettime(CLOCK_THREAD_CPUTIME_ID, &t); return t.tv_sec * 1e6 + t.tv_nsec * 1e-3; }
int main(int argc, char** argv) {
    setenv("RL_SOUND_THREAD", "0", 1);
    FILE* f = fopen(argv[1], "rb"); u32 list; const int n = argc > 2 ? atoi(argv[2]) : 400;
    const size_t M = 0x1800000, R = 0x1000000;
    u8* mem[2]; for (int i = 0; i < 2; ++i) mem[i] = (u8*)malloc(M), arams[i] = (u8*)malloc(R);
    if (!f || fread(&list, 4, 1, f) != 1 || fread(mem[0], 1, M, f) != M || fread(arams[0], 1, R, f) != R) return puts("no dump"), 1;
    memcpy(mem[1], mem[0], M), memcpy(arams[1], arams[0], R);
    double t[2] = {}; int bad = 0;
    for (int k = 0; k < n; ++k) {
        for (side = 0; side < 2; ++side) {
            g_base = mem[side]; u32 reply; const double a = now();
            (side ? musyxDspMail : oldDspMail)(0xBABE0100, reply), (side ? musyxDspMail : oldDspMail)(list, reply);
            t[side] += now() - a;
        }
        if (memcmp(mem[0], mem[1], M)) {
            size_t i = 0, c = 0, first = 0; for (; i < M; ++i) if (mem[0][i] != mem[1][i]) { if (!c++) first = i; }
            if (!bad++) printf("list %d: %zu bytes differ, first at %zx\n", k, c, first);
            memcpy(mem[1], mem[0], M);
        }
    }
    printf("%d lists, %d differ; %.1f us each before (without its helper's part), %.1f now\n", n, bad, t[0] / n, t[1] / n);
    fflush(stdout);
    _exit(bad != 0);
}
