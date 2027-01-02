// The rate the game runs at (pace.h).
//
// The panel shows a new picture every 16.67 ms or every 33.35 ms, nothing in between. Where a scene
// can be drawn 60 times a second, each picture is shown as soon as it is ready. Where it cannot,
// pictures would come after one refresh or after two in no order, and the movement stutters although
// there are enough of them. There every picture stays for exactly two refreshes: the driver's call is
// held until its time (screen.cpp), and the game begins a frame when an earlier picture appears, so
// that it always works a fixed number of pictures ahead. A long frame is made up for by the time in
// hand and is not seen.
//
// How many pictures ahead decides how long a button takes to be seen, so there are three. Where three
// are not enough for the whole way of a picture (the game's frame, the recording, the driver, the GPU),
// pictures come late although every thread has time left. There the game works four ahead. It goes back to
// three when for some seconds every picture was ready two refreshes before its time, and waits longer
// for the next try each time that does not last.
//
// The game's own clock follows: a picture shown for two refreshes moves everything by two.
#include "pace.h"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdlib>

#include "../red_two/src/runtime/pacing.h"
#include "../red_two/src/runtime/runtime.h"
#include "../red_two/src/runtime/savestate.h"
#include "../red_two/src/runtime/settings.h"
#include "gpu.h"
#include "os.h"
#include "screen.h"
#include "trace.h"

namespace rt::pace {
namespace {

// Going from one rate to the other. 60 is left when too many of the last pictures came late, and
// tried again once the threads could have kept it for a while. A try that fails doubles the time
// until the next one.
constexpr unsigned kWindow = 48, kTooLate = 7;   // of the last 48 pictures, 7 longer than one refresh
constexpr u32 kFast = 13600;                     // us of processor time a picture: what 60 needs, with a margin
constexpr unsigned kCalm = 90;                   // pictures in a row below that
constexpr u64 kSecond = 1000000000;

bool thirty = false, turned = false;   // turned: 30 has just begun
u64 changed = 0;                 // when the rate changed last, ns
u32 began = 0;                   // the last picture before 60 began
u64 patience = 4 * kSecond;      // before 60 is tried again
unsigned calm = 0;
std::atomic<u32> used[2];        // GP, GL: us for the last picture

double owed = 0;                 // seconds of real time the game has not been given yet, at 30

int ahead() {
    static const int least = std::clamp(env_int("RL_AHEAD", 3), 2, 5);
    static const int most = std::clamp(env_int("RL_AHEAD_MOST", 4), least, 6);
    constexpr u32 kCheck = 90, kLongest = 1440;                         // pictures
    static int now = least;
    static u32 late = 0, since = 0, lowered = 0, patience_ = kCheck;
    const u32 seen = screen::pictures_seen(), missed = screen::pictures_late();
    if (turned) {   // (what came late at 60 says nothing here)
        turned = false;
        late = missed, since = seen, lowered = 0, patience_ = kCheck, now = least;
        screen::spare_ns();
    }
    if (missed != late) {
        late = missed, since = seen;
        screen::spare_ns();
        if (now < most) {
            patience_ = lowered && seen - lowered < 4 * patience_ ? std::min(2 * patience_, kLongest) : kCheck;
            logf("pace", "%d pictures ahead", ++now);
        }
    } else if (now > least && seen - since >= patience_) {
        since = seen;
        // (with one less they are begun, and ready, two refreshes later)
        const s64 spare = screen::spare_ns();
        if (spare != INT64_MAX && spare > 2 * screen::refresh_ns() + 1500000) lowered = seen, logf("pace", "%d pictures ahead", --now);
    }
    return now;
}
// 0: 60 where it holds, else 30; or one of the two always.
int wanted() {
    static const int forced = env_int("RL_FPS", 0);
    return forced ? forced : settings::get().fps == 30 ? 30 : 0;
}

void turn(bool to_thirty, const char* why) {
    if (thirty == to_thirty) return;
    const u64 now = now_ns();
    if (to_thirty) {
        // A try that did not last: wait longer before the next.
        patience = now - changed < 10 * kSecond ? std::min(patience * 2, 32 * kSecond) : 4 * kSecond;
    }
    thirty = turned = to_thirty;
    owed = 0;
    changed = now;
    began = screen::pictures_seen();
    calm = 0;
    screen::set_steps(thirty ? 2 : 1);
    logf("pace", "%d pictures a second: %s", thirty ? 30 : 60, why);
}

void decide(u32 game_us) {
    const int want = wanted();
    if (want == 30) return turn(true, "set");
    if (want == 60) return turn(false, "set");
    if (!thirty) {
        // (pictures from before 60 began do not count)
        if (screen::late_of_last(std::min(screen::pictures_seen() - began, kWindow)) >= kTooLate && now_ns() - changed > kSecond / 2)
            turn(true, "60 does not hold here");
        return;
    }
    const u32 most = std::max({game_us, used[GP].load(std::memory_order_relaxed), used[GL].load(std::memory_order_relaxed)});
    calm = most < kFast && !screen::late_of_last(kWindow) ? calm + 1 : 0;
    if (calm >= kCalm && now_ns() - changed > patience) turn(false, "there is time for 60");
}

}  // namespace

void worked(Worker w) {
    static thread_local u64 before = 0;
    const u64 now = thread_ns();
    used[w].store(u32((now - before) / 1000), std::memory_order_relaxed);
    before = now;
}

void begin_frame(Ctx& c) {
    static u64 before = 0;
    const u64 cpu = thread_ns();
    decide(u32((cpu - before) / 1000));
    if (thirty) {
        mark(MARK_GAME_PACE, 0);
        // The frame before this one is not handed on yet (the game does that after this frame's update).
        // (the sound's interrupts and the like go on meanwhile; a save state waits for a place in the game's own code)
        static u32 lost = 0;     // pictures made that will never appear
        const u32 made = u32(gpu::pictures_made());
        if (s32(made - lost - screen::pictures_seen()) < 0) lost = made - screen::pictures_seen();
        const bool on_time = screen::wait_seen(made - lost, u32(ahead() - 1), 120, [](void* p) {
            if (g_irqPending && !state::g_pending) safepoint(*static_cast<Ctx*>(p), 0x7FD46244);
        }, &c);
        // Something is wrong with the pictures on their way. Should they come after all, they are counted again.
        if (!on_time) lost = made - screen::pictures_seen();
        mark(MARK_GAME_PACED, 0);
    }
    before = thread_ns();
}

double step(double real) {
    const double refresh = double(screen::refresh_ns()) / 1e9;
    if (!thirty) return std::clamp(pacing::frameStep(real, 1.0 / refresh), 0.00025, 2 * refresh);
    // Whole refreshes. What a frame took longer than two is not made up for: the game slows down for
    // it, as it did on the console.
    owed = std::clamp(owed + real, 0.0, 3 * refresh);
    const double n = std::clamp(std::round(owed / refresh), 1.0, 2.0);
    owed = std::clamp(owed - n * refresh, -refresh / 2, refresh / 2);
    return n * refresh;
}

}  // namespace rt::pace
