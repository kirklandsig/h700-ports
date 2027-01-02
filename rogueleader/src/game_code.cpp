#include "game_code.h"

#include <elf.h>
#include <fcntl.h>
#include <link.h>
#include <sys/mman.h>
#include <unistd.h>

#include <cerrno>
#include <cstdio>
#include <cstring>

#include "file_sum.h"

namespace rt {

// The place: memory of this program that the system gives only when it is used. maker/kit.py hands its address to the linker that
// makes the file. Calls reach 128 MB far, so it has to be a part of the program and cannot be anywhere.
constexpr size_t kPlace = 24 << 20;
extern "C" {
alignas(65536) char r2_game_place[kPlace];
// For the game's code: the C library's functions have no fixed address.
void* r2_memset(void* to, int value, size_t size) { return memset(to, value, size); }
void* r2_memcpy(void* to, const void* from, size_t size) { return memcpy(to, from, size); }
}

RegionCode g_region_GSWE64;
namespace GSWE64 {
const LoadedCode* kLoaded;
u32 kLoadedCount;
}

namespace {

const GameCode* g_code;
CodePart g_part;

char g_folder[512];   // made/, beside this program

[[noreturn]] void give_up(const char* what) {
    fprintf(stderr, "The game's code (%sgame) %s%s%s. The next start makes it again.\n", g_folder, what, errno ? ": " : "", errno ? strerror(errno) : "");
    unlink(strcat(g_folder, "version"));   // (without it the launcher calls maker/prepare.cpp)
    _exit(1);
}

// this program's build ID
int find_id(dl_phdr_info* info, size_t, void* to) {
    for (int i = 0; i < info->dlpi_phnum; ++i) {
        const auto& p = info->dlpi_phdr[i];
        if (p.p_type != PT_NOTE) continue;
        const char* at = reinterpret_cast<const char*>(info->dlpi_addr + p.p_vaddr);
        for (const char* end = at + p.p_memsz; at + sizeof(ElfW(Nhdr)) < end;) {
            const auto* n = reinterpret_cast<const ElfW(Nhdr)*>(at);
            const char* name = at + sizeof *n;
            const char* data = name + ((n->n_namesz + 3) & ~3u);
            if (n->n_type == NT_GNU_BUILD_ID && n->n_namesz == 4 && !memcmp(name, "GNU", 4) && n->n_descsz == 20) memcpy(to, data, 20);
            at = data + ((n->n_descsz + 3) & ~3u);
        }
    }
    return 1;   // (the first is the program itself)
}

__attribute__((constructor(101))) void map_game_code() {
    char file[sizeof g_folder + 8];
    const ssize_t n = readlink("/proc/self/exe", g_folder, sizeof g_folder - 16);
    strcpy(n < 0 ? g_folder : strrchr(g_folder, '/') + 1, "made/");   // (the rest of it is zero)
    snprintf(file, sizeof file, "%sgame", g_folder);
    errno = 0;
    const int f = open(file, O_RDONLY | O_CLOEXEC);
    if (f < 0) give_up("cannot be opened");
    if (!is_whole(f)) give_up("is damaged");
    const auto place = reinterpret_cast<uintptr_t>(r2_game_place);
    ElfW(Ehdr) head;
    ElfW(Phdr) parts[16];
    if (pread(f, &head, sizeof head, 0) != ssize_t(sizeof head) || memcmp(head.e_ident, ELFMAG, SELFMAG) || head.e_machine != EM_AARCH64 || head.e_type != ET_EXEC ||
        head.e_phnum > 16 || pread(f, parts, head.e_phnum * sizeof *parts, off_t(head.e_phoff)) != ssize_t(head.e_phnum * sizeof *parts))
        give_up("is not a program");
    const uintptr_t page = uintptr_t(sysconf(_SC_PAGESIZE)) - 1;
    for (int i = 0; i < head.e_phnum; ++i) {
        const auto& p = parts[i];
        if (p.p_type != PT_LOAD || !p.p_memsz) continue;
        if (p.p_vaddr < place || p.p_vaddr + p.p_memsz > place + kPlace || (p.p_vaddr ^ p.p_offset) & page) give_up("is for another program");
        const uintptr_t from = p.p_vaddr & ~page;
        const int may = (p.p_flags & PF_R ? PROT_READ : 0) | (p.p_flags & PF_W ? PROT_WRITE : 0) | (p.p_flags & PF_X ? PROT_EXEC : 0);
        // (what it has beyond the file's end is zero: this memory was never used)
        if (p.p_filesz && mmap(reinterpret_cast<void*>(from), p.p_vaddr + p.p_filesz - from, may, MAP_PRIVATE | MAP_FIXED, f, off_t(p.p_offset & ~page)) == MAP_FAILED)
            give_up("cannot be mapped");
        if (p.p_memsz > p.p_filesz && p.p_filesz && p.p_flags & PF_W) memset(reinterpret_cast<void*>(p.p_vaddr + p.p_filesz), 0, size_t(-(p.p_vaddr + p.p_filesz) & page));
        if (!g_part.size) g_part.at = reinterpret_cast<const void*>(p.p_vaddr);     // (they come in the order of their addresses)
        g_part.size = p.p_vaddr + p.p_filesz - reinterpret_cast<uintptr_t>(g_part.at);
    }
    close(f);
    u8 mine[20] = {};
    dl_iterate_phdr(find_id, mine);
    g_code = reinterpret_cast<const GameCode*>(head.e_entry);
    if (head.e_entry < place || head.e_entry + sizeof *g_code > place + kPlace || !g_part.size || memcmp(g_code->port, mine, sizeof mine)) give_up("is for another version of this program");
    g_region_GSWE64 = *g_code->region;
    GSWE64::kLoaded = g_code->loaded;
    GSWE64::kLoadedCount = *g_code->loadedCount;
}

}  // namespace

CodePart game_code() { return g_part; }

}  // namespace rt
