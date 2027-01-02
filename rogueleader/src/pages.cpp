// Write tracking (pages.h). The scheme and its limits come from gekko-recomp's memory.cpp.
#include "pages.h"

#include "os.h"

#include <sys/mman.h>
#include <unistd.h>

#include <algorithm>
#include <atomic>
#include <cstdlib>

namespace rt::pages {
namespace {

// Clean: written or never asked about. Watched: protected. Written: since it was watched.
// Busy: found written kStreak times, each within kWindow questions of the last; left
// unprotected for kPause questions, since a fault costs far more than comparing the bytes.
enum : uint8_t { Clean, Watched, Written, Busy };
constexpr uint8_t kStreak = 3;
constexpr uint64_t kWindow = 2048, kPause = 65536;

uint8_t* views[2];
size_t bytes_ = 0, page = 4096, count = 0;
std::atomic<uint8_t>* state;
uint64_t* born;            // generation
uint8_t* streak;
uint64_t *seen, *until;    // questions
uint64_t questions = 0, next = 1;
std::atomic<uint64_t> faults_{0}, epoch_{1};
std::atomic_flag busy = ATOMIC_FLAG_INIT;
bool on = false;

// The region's pages: which frame each shows, and the frames' lists of them.
constexpr uint32_t kNone = ~0u;
struct Shown { uint32_t frame = kNone, next = kNone; bool writable = false; };
uint8_t* region_ = nullptr;
size_t region_pages = 0;
Shown* shown = nullptr;
uint32_t* first_shown = nullptr;   // by frame

void lock() {
    while (busy.test_and_set(std::memory_order_acquire)) asm volatile("yield");
}
void unlock() { busy.clear(std::memory_order_release); }

// False if the system refused one of the changes.
bool protect(size_t first, size_t pages, bool read_only) {
    bool ok = true;
    for (uint8_t* view : views) ok &= !mprotect(view + first * page, pages * page, read_only ? PROT_READ : PROT_READ | PROT_WRITE);
    if (!region_) return ok;
    for (size_t p = first; p < first + pages; ++p)
        for (uint32_t i = first_shown[p]; i != kNone; i = shown[i].next)
            if (shown[i].writable) ok &= !mprotect(region_ + i * page, page, read_only ? PROT_READ : PROT_READ | PROT_WRITE);
    return ok;
}

void forget(size_t i) {
    if (shown[i].frame == kNone) return;
    for (uint32_t* at = &first_shown[shown[i].frame]; *at != kNone; at = &shown[*at].next)
        if (*at == i) { *at = shown[i].next; break; }
    shown[i] = {};
}

bool range(uint32_t physical, uint32_t size, size_t& first, size_t& last) {
    if (!on || !size || physical >= bytes_ || size > bytes_ - physical) return false;
    first = physical / page;
    last = (size_t(physical) + size - 1) / page;
    return true;
}

// False if some page cannot be watched: what f was told does not hold then.
template <class F> bool ask(size_t first, size_t last, F f) {
    lock();
    ++questions;
    bool ok = true;
    size_t run = 0, pages = 0;   // contiguous pages to protect with one call
    const auto watch = [&] {
        if (protect(run, pages, true)) return;
        protect(run, pages, false);
        for (size_t p = run; p < run + pages; ++p) state[p].store(Busy, std::memory_order_relaxed), until[p] = questions + kPause;
        ok = false;
    };
    for (size_t p = first; p <= last; ++p) {
        uint8_t s = state[p].load(std::memory_order_relaxed);
        if (s == Busy && questions >= until[p]) {
            s = Clean;
            streak[p] = 0;
        }
        if (s == Written) {
            streak[p] = questions - seen[p] <= kWindow ? uint8_t(streak[p] + 1) : uint8_t(1);
            seen[p] = questions;
            if (streak[p] >= kStreak) {
                s = Busy;
                state[p].store(Busy, std::memory_order_relaxed);
                until[p] = questions + kPause;
            }
        }
        if (s == Clean || s == Written) {
            if (!pages) run = p;
            ++pages;
            state[p].store(Watched, std::memory_order_relaxed);
            born[p] = next++;
        } else if (pages) {
            watch();
            pages = 0;
        }
        f(s == Busy ? 0 : born[p]);
    }
    if (pages) watch();
    unlock();
    return ok;
}

// A watched page is about to be written: whoever asks sees that first, then the write may come. (with the lock)
bool open_up(size_t p) {
    state[p].store(Written, std::memory_order_relaxed);
    epoch_.fetch_add(1, std::memory_order_release);
    return protect(p, 1, false);
}

}  // namespace

void init(uint8_t* cached, uint8_t* uncached, size_t bytes) {
    if (!env_int("RL_PAGES", 1)) return;
    page = size_t(sysconf(_SC_PAGESIZE));
    views[0] = cached;
    views[1] = uncached;
    bytes_ = bytes;
    count = bytes / page;
    state = new std::atomic<uint8_t>[count]();
    born = new uint64_t[count]();
    streak = new uint8_t[count]();
    seen = new uint64_t[count]();
    until = new uint64_t[count]();
    on = true;
}

void region(uint8_t* at, size_t bytes) {
    page = size_t(sysconf(_SC_PAGESIZE));
    region_pages = bytes / page;
    region_ = at;
    if (!on) return;
    shown = new Shown[region_pages];
    first_shown = new uint32_t[count];
    std::fill(first_shown, first_shown + count, kNone);
}

bool show(size_t i, size_t frame, bool writable, int fd) {
    if (on) lock();
    const bool open = writable && !(on && state[frame].load(std::memory_order_relaxed) == Watched);
    const bool ok = mmap(region_ + i * page, page, PROT_READ | (open ? PROT_WRITE : 0), MAP_SHARED | MAP_FIXED, fd, off_t(frame * page)) != MAP_FAILED;
    if (on) {
        forget(i);
        if (ok) {
            shown[i] = {uint32_t(frame), first_shown[frame], writable};
            first_shown[frame] = uint32_t(i);
        }
        unlock();
    }
    return ok;
}

bool hide(size_t first, size_t pages) {
    if (on) {
        lock();
        for (size_t i = first; i < first + pages; ++i) forget(i);
    }
    const bool ok = mmap(region_ + first * page, pages * page, PROT_NONE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE | MAP_FIXED, -1, 0) != MAP_FAILED;
    if (on) unlock();
    return ok;
}

bool fault(const void* address) {
    if (!on) return false;
    if (const size_t at = size_t(static_cast<const uint8_t*>(address) - region_); region_ && at < region_pages * page) {
        const size_t i = at / page;
        lock();
        const auto& here = shown[i];
        const bool mine = here.frame != kNone && here.writable;   // else the game's own pager has to see to it
        if (mine) {
            if (state[here.frame].load(std::memory_order_relaxed) == Watched) {
                open_up(here.frame);
                faults_.fetch_add(1, std::memory_order_relaxed);
            } else mprotect(region_ + i * page, page, PROT_READ | PROT_WRITE);
        }
        unlock();
        return mine;
    }
    for (uint8_t* view : views) {
        const size_t at = size_t(static_cast<const uint8_t*>(address) - view);
        if (at >= bytes_) continue;
        const size_t p = at / page;
        lock();
        const uint8_t s = state[p].load(std::memory_order_relaxed);
        bool open = false;
        if (s == Watched) {
            open = open_up(p);
            faults_.fetch_add(1, std::memory_order_relaxed);
        } else if (s != Clean) open = !mprotect(view + p * page, page, PROT_READ | PROT_WRITE);   // (another thread opened it meanwhile, or tried to)
        unlock();
        return open;
    }
    return false;
}

uint64_t generation(uint32_t physical, uint32_t size) {
    size_t first, last;
    if (!range(physical, size, first, last)) return 0;
    uint64_t newest = 0;
    bool unknown = false;
    const bool ok = ask(first, last, [&](uint64_t g) {
        unknown |= !g;
        newest = std::max(newest, g);
    });
    return unknown || !ok ? 0 : newest;
}

size_t generations(uint32_t physical, uint32_t size, std::vector<uint64_t>& out) {
    out.clear();
    size_t first, last;
    if (!range(physical, size, first, last)) return 0;
    out.reserve(last - first + 1);   // (nothing may fail while the pages are locked)
    if (ask(first, last, [&](uint64_t g) { out.push_back(g); })) return page;
    out.clear();
    return 0;
}

void will_write(const void* address, size_t size) {
    if (!on || !size) return;
    for (uint8_t* view : views) {
        const size_t at = size_t(static_cast<const uint8_t*>(address) - view);
        if (at >= bytes_) continue;
        const size_t last = (std::min(at + size, bytes_) - 1) / page;
        lock();
        for (size_t p = at / page; p <= last; ++p)
            if (state[p].load(std::memory_order_relaxed) == Watched) open_up(p);
        unlock();
        return;
    }
}

uint64_t faults() { return faults_.load(std::memory_order_relaxed); }
uint64_t epoch() { return on ? epoch_.load(std::memory_order_acquire) : 0; }

}  // namespace rt::pages
