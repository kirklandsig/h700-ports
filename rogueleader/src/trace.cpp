// The timeline's file and the threads' processor times (trace.h).
#include "trace.h"

#include "../red_two/src/runtime/runtime.h"

#include <dirent.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <time.h>
#include <unistd.h>

#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace rt {

Mark* g_marks = nullptr;
std::atomic<unsigned> g_marked{0};

void trace_start() {
    const char* path = getenv("RL_TRACE");
    if (!path || !*path) return;
    const int fd = open(path, O_RDWR | O_CREAT | O_TRUNC | O_CLOEXEC, 0644);
    if (fd < 0 || ftruncate(fd, sizeof(Mark) * kMarks)) return;
    void* at = mmap(nullptr, sizeof(Mark) * kMarks, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    close(fd);
    if (at == MAP_FAILED) return;
    g_marks = static_cast<Mark*>(at);
    mark(MARK_START, 0);
    logf("trace", "starts here");   // (this line's time is the first mark's)
}

void mark_threads() {
    static struct { int id; clockid_t clock; } threads[48];
    static unsigned count, frame;
    if (!g_marks) return;
    if (!(frame++ & 255)) {
        // (new threads get the next numbers; the numbers of old ones stay)
        DIR* d = opendir("/proc/self/task");
        while (dirent* e = d ? readdir(d) : nullptr) {
            const int id = atoi(e->d_name);
            unsigned i = 0;
            while (i < count && threads[i].id != id) i++;
            if (id <= 0 || i < count || count == 48) continue;
            char path[64], name[32] = "";
            snprintf(path, sizeof path, "/proc/self/task/%d/comm", id);
            if (FILE* f = fopen(path, "r")) {
                if (!fgets(name, sizeof name, f)) name[0] = 0;
                fclose(f);
            }
            name[strcspn(name, "\n")] = 0;
            threads[count] = {id, clockid_t((unsigned(~id) << 3) | 6)};   // that thread's own processor clock
            fprintf(stderr, "H2TRACE thread %u id %d name %s\n", count, id, name);
            count++;
        }
        if (d) closedir(d);
    }
    for (unsigned i = 0; i < count; i++) {
        timespec t;
        if (!clock_gettime(threads[i].clock, &t)) mark(MARK_CPU + i, unsigned((uint64_t(t.tv_sec) * 1000000000u + uint64_t(t.tv_nsec)) / 16384));
    }
}

}  // namespace rt
