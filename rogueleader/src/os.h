// The system's clocks and futexes, and numbers from the environment.
#pragma once
#include <linux/futex.h>
#include <sys/syscall.h>
#include <time.h>
#include <unistd.h>

#include <atomic>
#include <climits>
#include <cstdlib>

#include "../red_two/src/runtime/ctx.h"

namespace rt {

inline u64 clock_ns(clockid_t which) {
    timespec t;
    clock_gettime(which, &t);
    return u64(t.tv_sec) * 1000000000u + u64(t.tv_nsec);
}
inline u64 now_ns() { return clock_ns(CLOCK_MONOTONIC); }
inline u64 thread_ns() { return clock_ns(CLOCK_THREAD_CPUTIME_ID); }   // processor time of this thread

// Sleeps while WORD is SEEN, for MOST at the longest; wakes all who do.
inline void futex_wait(std::atomic<u32>& word, u32 seen, const timespec* most = nullptr) {
    syscall(SYS_futex, reinterpret_cast<u32*>(&word), FUTEX_WAIT_PRIVATE, seen, most, nullptr, 0);
}
inline void futex_wake(std::atomic<u32>& word) {
    syscall(SYS_futex, reinterpret_cast<u32*>(&word), FUTEX_WAKE_PRIVATE, INT_MAX, nullptr, nullptr, 0);
}

// What is not set, or empty, is OTHERWISE.
inline int env_int(const char* name, int otherwise) {
    const char* v = getenv(name);
    return v && *v ? atoi(v) : otherwise;
}

}  // namespace rt
