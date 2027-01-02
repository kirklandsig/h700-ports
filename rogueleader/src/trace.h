// A timeline of who works and who waits: RL_TRACE names a file, and each mark below goes there
// as 8 bytes (a shared mapping, so a crash keeps it). tools/timeline.py reads it. Without RL_TRACE
// a mark is one load and a branch.
#pragma once
#include <atomic>
#include <cstdint>

namespace rt {

enum MarkKind : uint16_t {
    // The same numbers as in our port of Halo 2 (1, 9 to 12, 23, 50 and 51 are taken there too).
    MARK_GAME_GO = 2,                                // the game begins a picture
    MARK_GL_SWAP = 16, MARK_GL_SWAPPED = 17,         // eglSwapBuffers and its return
    MARK_GL_FENCE = 18, MARK_GL_FENCED = 19,         // the GL thread waits for the GPU
    MARK_GPU_DONE = 22,                              // the GPU finished a picture
    MARK_FLIP_HELD = 24,                             // a finished picture waits for its time
    MARK_GAME_PACE = 25, MARK_GAME_PACED = 26,       // the game waits for the time to begin a picture
    MARK_FLIP = 27, MARK_FLIPPED = 28,               // the driver shows a finished picture (its pan call; value: the buffer's row)
    // This port's own.
    MARK_START = 39,
    MARK_GAME_RING = 40, MARK_GAME_RINGED = 41,      // the game waits for room in the command ring
    MARK_GP_SLEEP = 42, MARK_GP_WAKE = 43,           // the GP thread has no command
    MARK_GAME_DRAWN = 44,                            // the game is told that a frame is drawn
    MARK_GP_COPY = 45,                               // a copy out of the frame buffer (value: 1 display, 2 texture)
    MARK_GP_PRESENT = 46, MARK_GP_PRESENTED = 47,    // the GP thread hands a picture on
    MARK_GAME_IDLE = 48, MARK_GAME_BUSY = 49,        // the game waits for an interrupt
    MARK_GAME_RETRACE = 52,                          // an emulated retrace
    MARK_GAME_BREAK = 53,                            // the game moves the GP's breakpoint (1, 2: sets, clears it)
    MARK_GAME_HIT = 54,                              // and hears that the GP stands there (1: when it looked)
    MARK_GAME_SENT = 55,                             // commands for the GP (value: in 32 bytes)
    MARK_GP_POST = 56,                               // the GP tells the game: 1 draw done, 2 a token, 3 the breakpoint
    MARK_CPU = 64                                    // + thread: its processor time in 16 us units, at each MARK_GL_SWAPPED
};

struct Mark { uint32_t at; uint16_t kind, value; };  // at: 3 MHz
constexpr unsigned kMarks = 3u << 20;
extern Mark* g_marks;
extern std::atomic<unsigned> g_marked;

inline uint64_t cycles24() {
    uint64_t t;
    asm volatile("mrs %0, cntvct_el0" : "=r"(t));
    return t;
}
inline void mark(unsigned kind, unsigned value) {
    Mark* const marks = g_marks;
    if (__builtin_expect(marks != nullptr, 0)) {
        const unsigned n = g_marked.fetch_add(1, std::memory_order_relaxed);
        if (n < kMarks) marks[n] = {uint32_t(cycles24() >> 3), uint16_t(kind), uint16_t(value)};
    }
}

void trace_start();     // reads RL_TRACE
void mark_threads();    // at each picture's end, on the GL thread: every thread's processor time

}  // namespace rt
