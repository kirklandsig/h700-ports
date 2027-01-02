// The command stream from the game thread to the GP thread, and what comes back (gp.h).
#include "gp.h"

#include <unistd.h>

#include <atomic>
#include <cstdlib>
#include <cstring>

#include "../red_two/src/runtime/hw/gx_fifo.h"   // peToken, peFinish
#include "../red_two/src/runtime/runtime.h"
#include "os.h"
#include "trace.h"

namespace rt {
bool peBusy();                      // hw.cpp: a draw done or token interrupt the game has not acknowledged yet
void gxReached();                   // gx_fifo.cpp: the GP has run everything up to the breakpoint
}

namespace rt::gp {
namespace {

constexpr u32 kRing = 4u << 20;       // a power of two
constexpr u32 kEnough = 24u << 10;    // bytes for which the GP thread wakes by itself
constexpr long kSoon = 1000000;       // ns after which it looks for less than that
u8* ring;

alignas(64) std::atomic<u64> sent{0};      // bytes, game thread
alignas(64) std::atomic<u64> done{0};      // bytes, GP thread: run, and no longer needed in the ring
alignas(64) std::atomic<u64> clear{0};     // bytes: and whatever they named has been read, as far as anybody asked
alignas(64) std::atomic<u32> work{0};      // futex: the GP thread sleeps here
std::atomic<bool> sleeping{false};
std::atomic<bool> hurry{false};            // kick
alignas(64) std::atomic<u32> room{0};      // futex: the game thread sleeps here
std::atomic<bool> blocked{false};

Counts total{};

void wait(std::atomic<u32>& word, u32 seen, long ns) {
    const timespec t{0, ns};
    futex_wait(word, seen, &t);
}
void wake(std::atomic<u32>& word) {
    word.fetch_add(1, std::memory_order_release);
    futex_wake(word);
}
void wake_gp() {
    if (sleeping.exchange(false, std::memory_order_acq_rel)) {
        total.wakes++;
        wake(work);
    }
}

std::atomic<u64> fence{0};             // reached: tell the game once everything before this is run
std::atomic<bool> rescued{false};      // rescue (the GP thread looks every millisecond)

// Interrupts on their way back. One producer (what when_read calls), one consumer (game thread).
constexpr u32 kFence = 1u << 29;
constexpr u32 kEvents = 8192;
u32 events[kEvents];                   // bit 31: draw done; bit 30: token with an interrupt; bit 29: the fence; else token
std::atomic<u32> event_in{0}, event_out{0};

void push(u32 value) {
    const u32 n = event_in.load(std::memory_order_relaxed);
    while (n - event_out.load(std::memory_order_acquire) >= kEvents) usleep(200);   // (the game is not looking: never in practice)
    events[n % kEvents] = value;
    event_in.store(n + 1, std::memory_order_release);
}
void post(u32 value) {
    mark(MARK_GP_POST, value >> 31 ? 1 : value == kFence ? 3 : 2);
    push(value);
    schedule(EV_GP, 1);
}

}  // namespace

void start() {
    if (!ring) ring = static_cast<u8*>(aligned_alloc(64, kRing));
}

void send(const u8* bytes, u32 size) {
    if (!ring || !size) return;
    total.bytes += size;
    total.sends++;
    while (size) {
        const u64 at = sent.load(std::memory_order_relaxed);
        u64 used = at - done.load(std::memory_order_acquire);
        if (used >= kRing) {
            const u64 t = now_ns();
            mark(MARK_GAME_RING, 0);
            hurry.store(true, std::memory_order_relaxed);
            wake_gp();
            while ((used = at - done.load(std::memory_order_acquire)) > kRing - kRing / 8) {
                const u32 seen = room.load(std::memory_order_acquire);
                blocked.store(true, std::memory_order_seq_cst);
                if (at - done.load(std::memory_order_seq_cst) <= kRing - kRing / 8) break;
                wait(room, seen, 2000000);
            }
            blocked.store(false, std::memory_order_relaxed);
            mark(MARK_GAME_RINGED, 0);
            total.full_waits++;
            total.full_ns += now_ns() - t;
            used = at - done.load(std::memory_order_acquire);
        }
        const u32 offset = u32(at) & (kRing - 1);
        u32 n = size;
        if (n > kRing - used) n = u32(kRing - used);
        if (n > kRing - offset) n = kRing - offset;
        memcpy(ring + offset, bytes, n);
        sent.store(at + n, std::memory_order_seq_cst);
        bytes += n;
        size -= n;
        if (used + n >= kEnough && sleeping.load(std::memory_order_seq_cst)) wake_gp();
    }
}

void kick() {
    if (done.load(std::memory_order_acquire) == sent.load(std::memory_order_relaxed)) return;
    hurry.store(true, std::memory_order_seq_cst);
    if (sleeping.load(std::memory_order_seq_cst)) {
        total.kicks++;
        wake_gp();
    }
}

bool reached() {
    const u64 to = sent.load(std::memory_order_relaxed);
    if (clear.load(std::memory_order_acquire) == to) return true;
    fence.store(to, std::memory_order_seq_cst);
    if (clear.load(std::memory_order_seq_cst) == to) {
        u64 mine = to;
        if (fence.compare_exchange_strong(mine, 0)) return true;   // (else its event is on the way)
    }
    kick();
    return false;
}

bool idle() { return clear.load(std::memory_order_acquire) == sent.load(std::memory_order_relaxed); }

bool told() { return idle() && event_out.load(std::memory_order_acquire) == event_in.load(std::memory_order_acquire); }
void rescue() { rescued.store(true, std::memory_order_relaxed); }

void drain() {
    while (!idle()) {
        kick();
        usleep(100);
    }
}

Bytes next() {
    for (;;) {
        const u64 from = done.load(std::memory_order_relaxed), to = sent.load(std::memory_order_acquire);
        const u32 have = u32(to - from);
        const bool now_ = have && (have >= kEnough || hurry.exchange(false, std::memory_order_acq_rel));
        const bool rescue_ = rescued.load(std::memory_order_relaxed);
        if (rescue_) rescued.store(false, std::memory_order_relaxed);   // (with new commands the game goes on by itself)
        if (now_) {
            const u32 offset = u32(from) & (kRing - 1);
            u32 n = have < kRing - offset ? have : kRing - offset;
            if (n > 64u << 10) n = 64u << 10;   // (so the game sees room and the status moves)
            if (n < have) hurry.store(true, std::memory_order_relaxed);
            return {ring + offset, n};
        }
        if (rescue_ && !have) return {nullptr, 0};
        const u32 seen = work.load(std::memory_order_acquire);
        sleeping.store(true, std::memory_order_seq_cst);
        const u32 since = u32(sent.load(std::memory_order_seq_cst) - from);
        if (since >= kEnough || (since && hurry.load(std::memory_order_seq_cst))) {
            sleeping.store(false, std::memory_order_relaxed);
            continue;
        }
        mark(MARK_GP_SLEEP, 0);
        wait(work, seen, kSoon);
        mark(MARK_GP_WAKE, 0);
        // Asleep for that long with something waiting: run it, however little it is.
        if (sleeping.exchange(false, std::memory_order_acq_rel) && sent.load(std::memory_order_acquire) != from)
            hurry.store(true, std::memory_order_relaxed);
    }
}

void ran(u32 size) {
    const u64 at = done.load(std::memory_order_relaxed) + size;
    done.store(at, std::memory_order_seq_cst);
    // Where the game can tell that everything was run, or waits to hear it, the memory it named must have been read.
    if (const u64 f = fence.load(std::memory_order_seq_cst); sent.load(std::memory_order_seq_cst) == at || (f && at >= f))
        when_read([](u64 to) {
            clear.store(to, std::memory_order_seq_cst);
            if (u64 f = fence.load(std::memory_order_seq_cst); f && to >= f && fence.compare_exchange_strong(f, 0)) post(kFence);
        }, at);
    if (blocked.load(std::memory_order_seq_cst) && sent.load(std::memory_order_relaxed) - at <= kRing - kRing / 8) {
        blocked.store(false, std::memory_order_relaxed);
        wake(room);
    }
}

// (posted by one thread at a time: whoever reads last)
void finish() { when_read([](u64 value) { post(u32(value)); }, 1u << 31); }
void token(u16 value, bool interrupt) { when_read([](u64 value) { post(u32(value)); }, (interrupt ? 1u << 30 : 0u) | value); }

void deliver() {
    for (;;) {
        const u32 n = event_out.load(std::memory_order_relaxed);
        if (n == event_in.load(std::memory_order_acquire)) return;
        const u32 value = events[n % kEvents];
        // Two draw dones before the game has taken the first would count as one.
        if ((value >> 30) && peBusy()) return;
        event_out.store(n + 1, std::memory_order_release);
        if (value == kFence) {
            gxReached();
        } else if (value >> 31) {
            mark(MARK_GAME_DRAWN, 0);
            peFinish();
        } else {
            peToken(u16(value), value >> 30);
        }
    }
}

// (after drain: nothing is added meanwhile)
void save(state::Writer& w) {
    std::vector<u32> waiting;
    for (u32 n = event_out.load(std::memory_order_relaxed); n != event_in.load(std::memory_order_acquire); ++n) waiting.push_back(events[n % kEvents]);
    w.vec(waiting);
}
void load(state::Reader& r) {
    std::vector<u32> waiting;
    r.vec(waiting);
    event_out.store(event_in.load(std::memory_order_acquire), std::memory_order_release);   // (those are of the time left behind)
    for (const u32 value : waiting) push(value);
    if (!waiting.empty()) schedule(EV_GP, 1);
}

Counts counts() {
    const Counts c = total;
    total = {};
    return c;
}

}  // namespace rt::gp
