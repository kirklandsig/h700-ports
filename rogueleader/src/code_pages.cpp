// The code stays in memory.
//
// Programs and libraries lie on a card, and a page of them is read from there when it is used for the first time, or again
// after its memory was needed for something else. That takes 10 ms and more, in the middle of a picture. So once the graphics
// driver is loaded a thread of its own reads all code there is and keeps it (some 45 MB).
#include "code_pages.h"

#include "../red_two/src/runtime/runtime.h"
#include "game_code.h"
#include "os.h"

#include <link.h>
#include <pthread.h>
#include <sys/mman.h>
#include <sys/resource.h>

#include <vector>

namespace rt {
namespace {

struct Part { uintptr_t from, to; bool keep; };

int note(dl_phdr_info* library, size_t, void* user) {
    constexpr uintptr_t page = 4096;
    for (int i = 0; i < library->dlpi_phnum; ++i) {
        const auto& p = library->dlpi_phdr[i];
        if (p.p_type != PT_LOAD || !p.p_filesz) continue;
        const uintptr_t at = library->dlpi_addr + p.p_vaddr;
        // (what can be written is only read ahead: kept, each page of it would become a copy)
        static_cast<std::vector<Part>*>(user)->push_back({at & ~(page - 1), (at + p.p_filesz + page - 1) & ~(page - 1), !(p.p_flags & PF_W)});
    }
    return 0;
}

void* read_code(void*) {
    pthread_setname_np(pthread_self(), "code");
    setpriority(PRIO_PROCESS, id_t(syscall(SYS_gettid)), 10);
    const u64 start = now_ns();
    std::vector<Part> parts;
    dl_iterate_phdr(note, &parts);
    const auto game = reinterpret_cast<uintptr_t>(game_code().at);      // (the system's list does not have this one)
    parts.push_back({game & ~uintptr_t(4095), (game + game_code().size + 4095) & ~uintptr_t(4095), true});
    size_t kept = 0, refused = 0;
    for (const Part& p : parts) {
        const size_t size = p.to - p.from;
        if (p.keep && !mlock(reinterpret_cast<void*>(p.from), size)) {
            kept += size;
            continue;
        }
        if (p.keep) refused += size;
        madvise(reinterpret_cast<void*>(p.from), size, MADV_WILLNEED);
    }
    logf("code", "%zu KB in memory after %.2f s, %zu KB only read ahead", kept / 1024, double(now_ns() - start) / 1e9, refused / 1024);
    return nullptr;
}

}  // namespace

void keep_code_in_memory() {
    if (!env_int("R2_KEEP_CODE", 1)) return;
    pthread_attr_t how;
    pthread_attr_init(&how);
    pthread_attr_setdetachstate(&how, PTHREAD_CREATE_DETACHED);
    pthread_t thread;
    pthread_create(&thread, &how, read_code, nullptr);
    pthread_attr_destroy(&how);
}

}  // namespace rt
