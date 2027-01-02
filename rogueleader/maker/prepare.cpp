// prepare <disc image> <make> <made>: makes the game's own code for the port, on the handheld, from the player's disc.
//
// Nothing of the game comes with the port. Here red_two's recompiler turns the program on the disc into C++ (as red_two's own build does on
// a PC), a clang for this processor compiles that, and its linker makes one file of it, <made>/game, for the place that the port keeps free
// (src/game_code.cpp). It happens once and takes seven to eight minutes. What is finished stays, so the work can be interrupted.
//
//   <make>   what comes with the port (maker/kit.py): llvm (clang and lld), the settings for both, include/, config/, game.profdata,
//            port.o (the addresses of the port's functions), objects.txt (what each object should be), version (two words, one for
//            all that the objects depend on, one for the rest), and files.txt (what each of these files has to be)
//   <made>   source/NNN.z (the C++, packed), objects/NNN.o, game, version
//
// The power can go at any moment, and the card can be full or damaged. So nothing counts as right because it is there: the files of
// <make> and the objects are compared with their sums, the packed C++ and <made>/game have one of their own, and what does not fit is
// made again. <made>/version comes last of all.
//
// It says how far it is on its output, a line for each step: "prepare 17 of 112". It ends with 0 when <made>/game is ready. With the
// launcher's process as a fourth argument it ends when that one does.
// With PREPARE_SOURCE=<folder> it writes the C++ there and does nothing else (for tools/tests).
#include <dirent.h>
#include <fcntl.h>
#include <signal.h>
#include <sys/prctl.h>
#include <sys/resource.h>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <sys/wait.h>
#include <unistd.h>

#include <algorithm>
#include <cerrno>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <map>
#include <set>
#include <string>
#include <string_view>
#include <vector>

#include <zlib.h>

#include "../src/file_sum.h"
#include "common/disc_image.h"
#include "recompiler/analysis.h"
#include "recompiler/emit.h"

namespace {

using std::string;
using u8 = uint8_t;
using u64 = uint64_t;

[[noreturn]] void fail(const char* form, ...) __attribute__((format(printf, 1, 2)));
[[noreturn]] void fail(const char* form, ...) {
    va_list a;
    va_start(a, form);
    vprintf(form, a);
    va_end(a);
    printf("\n");
    fflush(stdout);
    exit(1);
}
string text(const char* form, ...) __attribute__((format(printf, 1, 2)));
string text(const char* form, ...) {
    char b[400];
    va_list a;
    va_start(a, form);
    vsnprintf(b, sizeof b, form, a);
    va_end(a);
    return b;
}
// A file's content; nothing if it is not there or cannot be read as a whole.
string read_file(const string& path) {
    string all;
    FILE* f = fopen(path.c_str(), "rb");
    if (!f) return all;
    char b[65536];
    for (size_t n; (n = fread(b, 1, sizeof b, f)) > 0;) all.append(b, n);
    if (ferror(f)) all.clear();
    fclose(f);
    return all;
}
string needed_file(const string& path) {
    const string all = read_file(path);
    if (all.empty()) fail("%s cannot be read.", path.c_str());
    return all;
}
std::vector<string> split(const string& all, const char* at_these) {
    std::vector<string> v;
    for (size_t at = 0; at < all.size();) {
        const size_t end = std::min(all.find_first_of(at_these, at), all.size());
        if (end > at) v.push_back(all.substr(at, end - at));
        at = end + 1;
    }
    return v;
}
// a sum of a file's content; 0 if it is not there, is empty or cannot be read
u64 hash_file(const string& path) {
    const int f = open(path.c_str(), O_RDONLY | O_CLOEXEC);
    struct stat s;
    u64 sum = 0;
    if (f < 0 || fstat(f, &s) || !s.st_size || !sum_of(f, s.st_size, sum)) sum = 0;
    if (f >= 0) close(f);
    return sum;
}
// The file is there as a whole or not at all, whatever happens meanwhile. (One that has a sum of its own need not be on the card at once.)
void write_file(const string& path, std::string_view what, bool at_once = true) {
    const string next = path + ".new";
    FILE* f = fopen(next.c_str(), "wb");
    const bool good = f && fwrite(what.data(), 1, what.size(), f) == what.size() && !fflush(f) && (!at_once || !fsync(fileno(f)));
    if (!f || fclose(f) || !good || rename(next.c_str(), path.c_str())) fail("%s cannot be written: %s", path.c_str(), strerror(errno));
}
void remove_file(const string& path) {
    if (unlink(path.c_str()) && errno != ENOENT) fail("%s cannot be removed: %s", path.c_str(), strerror(errno));
}
void folder(const string& path) {
    if (mkdir(path.c_str(), 0755) && errno != EEXIST) fail("%s cannot be made: %s", path.c_str(), strerror(errno));
}
// Takes the files out of a folder that KEEP does not want.
template <class Keep>
void sweep(const string& path, Keep keep) {
    DIR* d = opendir(path.c_str());
    if (!d) return;
    std::vector<string> names;
    while (const dirent* e = readdir(d)) names.push_back(e->d_name);
    closedir(d);
    for (const string& n : names)
        if (n[0] != '.' && !keep(n)) remove_file(path + "/" + n);
}
void remove_folder(const string& path) { sweep(path, [](const string&) { return false; }), rmdir(path.c_str()); }

// What files.txt has for these files of a folder: a line for each, with its sum.
string sums(const string& folder, const std::vector<string>& names) {
    string lines;
    for (const string& n : names) lines += text("%016llx %s\n", static_cast<unsigned long long>(hash_file(folder + "/" + n)), n.c_str());
    return lines;
}
string sum_line(const string& lines) { return text("%016llx files.txt\n", static_cast<unsigned long long>(XXH3_64bits(lines.data(), lines.size()))); }
// Somebody may have copied only a part of what came with the port. (The last line of its list has the sum of the others.)
void check_kit(const string& make) {
    const string list = read_file(make + "/files.txt"), lines = list.substr(0, list.rfind('\n', list.size() - 2) + 1);
    if (lines.empty() || list != lines + sum_line(lines)) fail("The folder \"make\" is not complete. Copy it from the download again.");
    for (const string& line : split(lines, "\n"))
        if (const string name = line.substr(17); sums(make, {name}) != line + "\n") fail("make/%s is missing or damaged. Copy the folder \"make\" from the download again.", name.c_str());
}

// A process of its own, which ends when this one does, however that ends. Returns 0 in it.
pid_t start_process() {
    fflush(stdout);
    const pid_t mine = getpid(), p = fork();
    if (p < 0) fail("A process cannot be started: %s", strerror(errno));
    if (!p) {
        if (prctl(PR_SET_PDEATHSIG, SIGKILL) || getppid() != mine) _exit(1);
        signal(SIGPIPE, SIG_DFL);
        // (should memory run out, the kernel is to end one of these: it is started again)
        if (const int f = open("/proc/self/oom_score_adj", O_WRONLY); f >= 0) (void)!write(f, "900", 3), close(f);
    }
    return p;
}
int wait_for(pid_t p) {
    int status = 0;
    while (waitpid(p, &status, 0) != p)
        if (errno != EINTR) fail("waitpid: %s", strerror(errno));
    return status;
}

// --- the disc's program as C++
constexpr u64 kProgram = 0xbe8a7c058bf5f67au;             // of main.dol: the American version
constexpr int kFiles = 96;                          // (the same functions in each as when the counts were recorded)
constexpr int kPieces = kFiles + 2, kFirst = 14;    // the work in steps: the C++ is the first ones, then there is one for each piece
constexpr size_t kLongest = 64 << 20;               // no piece of the C++ comes near it
const char* const kOnlySource = getenv("PREPARE_SOURCE");
void say(int step) {
    printf("prepare %d of %d\n", step, kFirst + kPieces);
    fflush(stdout);
}
const char* const kReplaced[] = {"7FC8F9F0", "7FC90610", "80026EA4", "7FCC33C4", "7FCC3494", "7FCC37DC", "7FCC8CA4"};   // src/ has its own of these

bool word_char(char c) { return isalnum(static_cast<unsigned char>(c)) || c == '_'; }

// ldC8( and the like, written as ld<TO>8(: TO says what is known about the address (gen.h)
void change_accesses(string& s, size_t from, size_t end, char to) {
    for (size_t at = from; at < end; ++at) {
        if (s[at] != 'C' || !isdigit(static_cast<unsigned char>(s[at + 1]))) continue;
        size_t digits = at + 1, name = at;
        while (isdigit(static_cast<unsigned char>(s[digits]))) ++digits;
        while (name > from && word_char(s[name - 1])) --name;
        const std::string_view what(s.data() + name, at - name);
        if (s[digits] != '(' || !(what == "ld" || what == "st" || what == "psqL" || what == "psqS" || what == "psqLq" || what == "psqSq")) continue;
        s[at] = to;
    }
}

struct Source {
    string made, config;
    std::set<string> careful;                       // functions of the library that reach hardware registers through pointers

    void put(const string& name, const string& cpp) const {
        if (kOnlySource) return write_file(string(kOnlySource) + "/" + name + ".cpp", cpp, false);
        uLongf size = compressBound(cpp.size());
        string packed(size + 4, 0);
        const uint32_t whole = uint32_t(cpp.size());
        memcpy(packed.data(), &whole, 4);
        if (compress2(reinterpret_cast<Bytef*>(packed.data()) + 4, &size, reinterpret_cast<const Bytef*>(cpp.data()), cpp.size(), 1) != Z_OK) fail("no memory to pack %s", name.c_str());
        write_file(made + "/source/" + name + ".z", {packed.data(), size + 4}, false);
    }
    // The library's functions ask at each access whether it means a hardware register. Only those of the list do.
    void without_asking(string& cpp) const {
        static const char head[] = "\nvoid f_8";
        for (size_t at = cpp.find(head); at != string::npos; at = cpp.find(head, at)) {
            const size_t end = std::min(cpp.find("\n}\n", at), cpp.size() - 2);
            if (!careful.count(cpp.substr(at + 8, 8)) && cpp.compare(end, 3, "\n}\n") == 0) change_accesses(cpp, at, end, 'N');
            at = end;
        }
    }
};

u64 hash_of(const uint32_t* w, size_t n) {          // of big-endian words, as src/loaded.h has it
    u64 h = 1469598103934665603u;
    for (size_t i = 0; i < n; ++i) h = (h ^ __builtin_bswap32(w[i])) * 1099511628211u;
    return h;
}
void put32(string& s, size_t at, uint32_t v) { v = __builtin_bswap32(v); memcpy(s.data() + at, &v, 4); }
uint32_t be32(const u8* p) { return uint32_t(p[0]) << 24 | p[1] << 16 | p[2] << 8 | p[3]; }

// the place and size of a file on the disc
bool find_file(disc::Image& disc, string path, u64& at, uint32_t& size) {
    u8 head[8];
    if (!disc.read(0x424, head, 8)) return false;
    if (be32(head + 4) < 12 || be32(head + 4) > 16 << 20) return false;
    std::vector<u8> list(be32(head + 4));
    if (!disc.read(be32(head), list.data(), uint32_t(list.size()))) return false;
    const uint32_t count = be32(list.data() + 8);
    for (uint32_t i = 1, end = count; i < end && 12 * size_t(i) + 12 <= list.size();) {
        const u8* e = list.data() + 12 * i;
        const size_t name = size_t(12) * count + (be32(e) & 0xFFFFFF);
        const bool is_folder = e[0];
        const uint32_t next = is_folder ? be32(e + 8) : i + 1;
        if (next <= i || next > end) return false;
        const string part = path.substr(0, path.find('/'));
        if (name < list.size() && !strncmp(reinterpret_cast<const char*>(list.data()) + name, part.c_str(), list.size() - name) && is_folder == (part.size() < path.size())) {
            if (!is_folder) return at = be32(e + 4), size = be32(e + 8), true;
            path.erase(0, part.size() + 1), end = next, ++i;
            continue;
        }
        i = next;
    }
    return false;
}

void analyse(const ::Image& image, const Config& settings, Analysis& analysis, bool tell) {
    analysis.run();
    for (int round = 0; round < 12; ++round) {      // (the registers show jump tables and false entries that the first look cannot)
        if (tell) say(1 + round);
        NodeText node;
        flow::Program p(image, analysis, settings, node);
        std::set<uint32_t> inside;
        std::map<uint32_t, uint32_t> bases;
        p.check(inside, bases);
        if (!analysis.refine(bases, inside)) break;
    }
}

// The pieces of code that the game loads while it runs, as C++. They lie packed in an archive and, once loaded, anywhere in memory, so each is
// known by a hash of its words. The recompiler takes whole programs: it gets one made of these pieces.
string loaded_pieces(disc::Image& disc, const string& config, const string& made) {
    constexpr uint32_t kBase = 0x91000000;          // where they lie in that program: no address of the game's
    struct Piece { string path, name; uint32_t part, place, count; string words; uint32_t at = 0; };
    std::vector<Piece> pieces;
    for (const string& line : split(needed_file(config + "/loaded.txt"), "\n")) {
        char path[200], name[40];
        Piece p;
        if (line[0] != '#' && sscanf(line.c_str(), "%199s %x %x %u %39s", path, &p.part, &p.place, &p.count, name) == 5) p.path = path, p.name = name, pieces.push_back(p);
    }
    string unpacked, from;
    for (Piece& p : pieces) {
        if (const string key = p.path + text(" %x", p.part); key != from) {     // (the list has what lies together in a row)
            u64 at;
            uint32_t size;
            if (!find_file(disc, p.path, at, size) || p.part >= size) fail("%s is not on this disc.", p.path.c_str());
            size_t need = 0;
            for (const Piece& q : pieces) if (q.path == p.path && q.part == p.part) need = std::max(need, q.place + 4 * size_t(q.count));
            z_stream z = {};
            inflateInit(&z);
            unpacked.clear();
            string in(65536, 0), out(262144, 0);
            for (uint32_t done = p.part; done < size && unpacked.size() < need;) {
                const uint32_t n = std::min<uint32_t>(uint32_t(in.size()), size - done);
                if (!disc.read(at + done, in.data(), n)) fail("The disc image cannot be read.");
                done += n;
                z.next_in = reinterpret_cast<Bytef*>(in.data()), z.avail_in = n;
                int r = Z_OK;
                do {
                    z.next_out = reinterpret_cast<Bytef*>(out.data()), z.avail_out = uInt(out.size());
                    r = inflate(&z, Z_NO_FLUSH);
                    unpacked.append(out.data(), out.size() - z.avail_out);
                } while (r == Z_OK && !z.avail_out);
                if (r != Z_OK && r != Z_BUF_ERROR) break;
            }
            inflateEnd(&z);
            from = key;
        }
        if (size_t(p.place) + 4 * size_t(p.count) <= unpacked.size()) p.words = unpacked.substr(p.place, 4 * size_t(p.count));
        if (hash_of(reinterpret_cast<const uint32_t*>(p.words.data()), p.words.size() / 4) != strtoull(p.name.c_str(), nullptr, 16)) fail("%s: the code %s is not where it should be. The disc image may be damaged.", p.path.c_str(), p.name.c_str());
    }
    // a program with one section, and every piece an entry
    std::sort(pieces.begin(), pieces.end(), [](const Piece& a, const Piece& b) { return a.name < b.name; });
    string code(0x100, 0), entries;
    for (Piece& p : pieces) {
        p.at = kBase + uint32_t(code.size() - 0x100);
        entries += text("entry %08X\n", p.at);
        code += p.words;
        code.resize((code.size() + 31) / 32 * 32);
    }
    put32(code, 0, 0x100), put32(code, 0x48, kBase), put32(code, 0x90, uint32_t(code.size() - 0x100)), put32(code, 0xE0, kBase);
    const string work = made + "/source/pieces";
    folder(work);
    write_file(work + "/pieces.dol", code), write_file(work + "/hooks.txt", entries), write_file(work + "/symbols.txt", "");
    ::Image image;
    Config settings;
    if (!image.load(work + "/pieces.dol") || !settings.load(work)) fail("The pieces of code cannot be read again.");
    Analysis analysis(image, settings);
    analyse(image, settings, analysis, false);
    remove_folder(work);
    string cpp;
    Emitter emitter(image, analysis, settings);
    emitter.sink = [&](const string& name, string code) {
        if (name == "code_000.cpp") cpp.swap(code);
        return true;
    };
    emitter.write("", 1);
    static const char start[] = "namespace rt::GSWE64 {";
    cpp.erase(0, cpp.find(start) + sizeof start - 1);
    cpp.resize(cpp.rfind('}'));
    for (size_t at = 0; (at = cpp.find("\nvoid f_91", at)) != string::npos; at += 12) cpp.insert(at + 1, "static ");
    change_accesses(cpp, 0, cpp.size() - 1, 'A');   // (they reach no hardware registers)
    std::sort(pieces.begin(), pieces.end(), [](const Piece& a, const Piece& b) { return a.words.size() != b.words.size() ? a.words.size() < b.words.size() : a.name < b.name; });
    if (kOnlySource) {
        string words;
        for (const Piece& p : pieces) words += p.words;
        write_file(string(kOnlySource) + "/loaded.bin", words);
    }
    string table;
    for (const Piece& p : pieces)
        table += text("    {0x%016llX, 0x%s, %u, f_%08X},\n", static_cast<unsigned long long>(hash_of(reinterpret_cast<const uint32_t*>(p.words.data()), 8)), p.name.c_str(), p.count, p.at);
    return string("#include \"funcs.h\"\n#include \"loaded.h\"\n\n") + start + cpp + "const LoadedCode kLoaded[] = {\n" + table + "};\n" + text("const u32 kLoadedCount = %zu;\n", pieces.size()) + "}  // namespace rt::GSWE64\n";
}

// All of the C++, in a process of its own: its memory is free again for the compiler.
void translate(const string& image_path, const string& make, const string& made) {
    string error, program;
    const auto disc = disc::open(image_path, error);
    if (!disc || !disc::readDol(*disc, program, error)) fail("The disc image cannot be read: %s", error.c_str());
    if (XXH3_64bits(program.data(), program.size()) != kProgram) fail("This is not the American version of the game (GSWE64), or the image is damaged.");
    Source s{made, make + "/config", {}};
    for (const string& line : split(needed_file(s.config + "/registers.txt"), "\n"))
        if (line[0] != '#') s.careful.insert(line.substr(0, 8));
    const string dir = made + "/source";
    write_file(dir + "/main.dol", program);
    if (kOnlySource) write_file(string(kOnlySource) + "/main.dol", program);
    ::Image image;
    Config settings;
    if (!image.load(dir + "/main.dol") || !settings.load(s.config)) fail("The settings of the recompiler are missing.");
    remove_file(dir + "/main.dol");
    for (uint32_t at : settings.embedded)
        if (!image.addEmbedded(at)) fail("The program has no second part at %08X.", at);
    Analysis analysis(image, settings);
    analyse(image, settings, analysis, true);
    say(kFirst - 1);
    Emitter emitter(image, analysis, settings);
    emitter.sink = [&](const string& name, string cpp) {
        if (name == "funcs.h") {
            string more;
            for (const char* f : kReplaced) more += text("void f_%s_orig(Ctx& c);\n", f);
            cpp.insert(cpp.find("namespace GSWE64 {\n") + 19, more);
            write_file((kOnlySource ? kOnlySource : dir) + "/funcs.h", cpp, false);
            return true;
        }
        if (name == "table.cpp") {                  // and what the file begins with
            static const char originals[] = "g_origTable[] = {\n";
            string more;
            for (const char* f : kReplaced) more += text("    {0x%su, f_%s_orig},\n", f, f);
            cpp.insert(cpp.find(originals) + sizeof originals - 1, more);
            cpp.insert(cpp.find("namespace rt {\n"), "#include \"game_code.h\"\n");
            cpp += "namespace rt {\nextern \"C\" const unsigned char r2_port_id[20];\nextern \"C\" const GameCode r2_game = {r2_port_id, &g_region_GSWE64, GSWE64::kLoaded, &GSWE64::kLoadedCount};\n}  // namespace rt\n";
        }
        for (const char* f : kReplaced)
            if (const size_t at = cpp.find(text("\nvoid f_%s(Ctx& __restrict c) {", f)); at != string::npos) cpp.insert(at + 16, "_orig");
        s.without_asking(cpp);
        s.put(name.substr(0, name.find('.')), cpp);
        return true;
    };
    emitter.write("", kFiles);
    s.put("loaded", loaded_pieces(*disc, s.config, made));
}

// --- the compiler

std::vector<string> piece_names() {
    std::vector<string> names;
    for (int i = 0; i < kFiles; ++i) names.push_back(text("code_%03d", i));
    names.push_back("loaded"), names.push_back("table");
    return names;
}
long megabytes(const string& file, const char* name) {      // one of the kernel's numbers; -1 if it is not there
    const string all = read_file(file);
    const size_t at = all.find(name);
    return at == string::npos ? -1 : atol(all.c_str() + at + strlen(name)) / 1024;
}

struct Maker {
    string make, made, compiler, linker, version;   // (on the handheld the compiler and the linker are one program)
    std::vector<string> names = piece_names();      // in the linker's order
    // The sum that each object should have, as it came with the port; and of those that came out otherwise here, or that nothing was known of.
    std::map<string, u64> known, here;

    string objects(const string& n) const { return made + "/objects/" + n; }
    std::map<string, u64> read_sums(const string& path) const {     // (the first line says for which version they are)
        std::map<string, u64> sums;
        const std::vector<string> lines = split(read_file(path), "\n");
        for (size_t i = 1; i < lines.size() && lines[0] == version; ++i)
            if (lines[i].size() > 17) sums[lines[i].substr(17)] = strtoull(lines[i].c_str(), nullptr, 16);
        return sums;
    }
    static bool has(const std::map<string, u64>& sums, const string& n, u64 h) {
        const auto s = sums.find(n);
        return h && s != sums.end() && s->second == h;
    }
    bool there(const string& n) const {
        const u64 h = hash_file(objects(n + ".o"));
        return has(known, n, h) || has(here, n, h);
    }
    void keep(const string& n, u64 h) {             // the new object N.new, which has this sum
        if (!has(known, n, h) && !has(here, n, h)) {
            here[n] = h;
            string lines = version + "\n";
            for (const auto& [name, sum] : here) lines += text("%016llx %s\n", static_cast<unsigned long long>(sum), name.c_str());
            write_file(objects("list"), lines);
        }
        if (rename(objects(n + ".new").c_str(), objects(n + ".o").c_str())) fail("%s cannot be written: %s", objects(n + ".o").c_str(), strerror(errno));
    }

    // The packed C++ is of one version as a whole, or is worth nothing.
    string source(const string& file) const { return made + "/source/" + file; }
    string source_mark() const { return version + text(" %016llx", static_cast<unsigned long long>(hash_file(source("funcs.h")))); }
    bool has_source() const { return read_file(source("version")) == source_mark(); }
    void forget_source() const { remove_file(source("version")); }
    string unpacked(const string& n) const {        // nothing if it is damaged
        const string packed = read_file(source(n + ".z"));
        uint32_t size = 0;
        if (packed.size() > 4) memcpy(&size, packed.data(), 4);
        if (!size || size > kLongest) return {};
        string cpp(size, 0);
        uLongf got = size;
        if (uncompress(reinterpret_cast<Bytef*>(cpp.data()), &got, reinterpret_cast<const Bytef*>(packed.data()) + 4, packed.size() - 4) != Z_OK || got != size) return {};
        return cpp;
    }

    // Runs the compiler or the linker. FED: whether it took all of its INPUT. What it says goes into the file LOG.
    static pid_t run(const string& input, const std::vector<string>& command, const string& log, bool& fed) {
        int in[2] = {-1, -1};
        if (!input.empty() && pipe2(in, O_CLOEXEC)) fail("A pipe cannot be made: %s", strerror(errno));
        const pid_t p = start_process();
        if (!p) {
            const int out = open(log.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0644);
            if (out >= 0) dup2(out, 1), dup2(out, 2);
            dup2(input.empty() ? open("/dev/null", O_RDONLY) : in[0], 0);
            std::vector<char*> v;
            for (size_t i = 1; i < command.size(); ++i) v.push_back(const_cast<char*>(command[i].c_str()));
            v.push_back(nullptr);
            setpriority(PRIO_PROCESS, 0, 5);
            execv(command[0].c_str(), v.data());
            fprintf(stderr, "%s: %s\n", command[0].c_str(), strerror(errno));
            _exit(127);
        }
        fed = true;
        if (input.empty()) return p;
        // (the compiler reads all of it at once, before it does anything else)
        close(in[0]);
        for (size_t done = 0; fed && done < input.size();) {
            const ssize_t n = write(in[1], input.data() + done, input.size() - done);
            if (n > 0) done += size_t(n);
            else fed = n < 0 && errno == EINTR;
        }
        close(in[1]);
        return p;
    }
    std::vector<string> command(const string& n) const {
        std::vector<string> v = {compiler, "clang++"};
        for (const string& w : split(needed_file(make + "/compile.txt"), " \n")) v.push_back(w);
        for (const string& w : {"-I" + made + "/source", "-I" + make + "/include", "-fprofile-use=" + make + "/game.profdata", string("-x"), string("c++"), string("-c"), string("-"), string("-o"), objects(n + ".new")}) v.push_back(w);
        return v;
    }

    struct Job {
        string name;
        off_t size;
        int tries = 0;
        u64 odd = 0;                                // its sum the last time, if that was not the expected one
        bool fed = false;
    };
    // Whether there is memory for one more: those at work may still grow to what the largest piece takes.
    static bool room(const std::map<pid_t, Job>& at_work) {
        constexpr long kOne = 150, kRest = 60;      // MB
        long have = megabytes("/proc/meminfo", "MemAvailable:");
        for (const auto& [p, job] : at_work) have -= std::max(0L, kOne - std::max(0L, megabytes(text("/proc/%d/status", int(p)), "RssAnon:")));
        return at_work.empty() || have > kOne + kRest;
    }
    void compile(const std::vector<string>& missing) {
        std::vector<Job> todo;
        std::map<pid_t, Job> at_work;
        for (const string& n : missing) {
            struct stat s;
            todo.push_back({n, stat(source(n + ".z").c_str(), &s) ? 0 : s.st_size});
        }
        // the longest pieces first (they are taken from the end), so that none of them is left over at last
        std::stable_sort(todo.begin(), todo.end(), [](const Job& a, const Job& b) { return a.size < b.size; });
        size_t done = names.size() - todo.size();
        say(kFirst + int(done));
        long cores = std::max(1L, sysconf(_SC_NPROCESSORS_ONLN));
        while (!todo.empty() || !at_work.empty()) {
            while (!todo.empty() && long(at_work.size()) < cores && room(at_work)) {
                Job j = todo.back();
                todo.pop_back();
                const string cpp = unpacked(j.name);
                if (cpp.empty()) give_up("The prepared code is damaged.");
                const pid_t p = run(cpp, command(j.name), objects(j.name + ".txt"), j.fed);
                at_work[p] = j;
            }
            int status = 0;
            const pid_t p = wait(&status);
            if (p < 0 && errno == EINTR) continue;
            if (p < 0) fail("wait: %s", strerror(errno));
            const auto w = at_work.find(p);
            if (w == at_work.end()) continue;
            Job j = w->second;
            at_work.erase(w);
            const u64 h = j.fed && WIFEXITED(status) && !WEXITSTATUS(status) ? hash_file(objects(j.name + ".new")) : 0;
            // (made, but not as expected: once more, and if it comes out the same again it is taken)
            if (h && (known.empty() || has(known, j.name, h) || h == j.odd)) {
                keep(j.name, h);
                remove_file(objects(j.name + ".txt"));
                say(kFirst + int(++done));
                continue;
            }
            if (h) {
                printf("%s: another result than expected, %016llx\n", j.name.c_str(), static_cast<unsigned long long>(h));
            } else {
                printf("%s: attempt %d failed (%s %d) %s\n", j.name.c_str(), j.tries + 1, WIFSIGNALED(status) ? "signal" : "status", WIFSIGNALED(status) ? WTERMSIG(status) : WEXITSTATUS(status),
                       read_file(objects(j.name + ".txt")).substr(0, 600).c_str());
                cores = std::max(1L, cores - 1);    // (the memory may have run out)
            }
            j.odd = h;
            remove_file(objects(j.name + ".new"));
            if (++j.tries == 4) give_up("The game's code could not be compiled. The SD card may be full.");
            todo.push_back(j);
        }
    }
    // (the next start translates it again)
    [[noreturn]] void give_up(const char* why) const {
        forget_source();
        fail("%s Start the game once more.", why);
    }

    string game() const { return made + "/game"; }
    bool has_game() const {
        const int f = open(game().c_str(), O_RDONLY | O_CLOEXEC);
        const bool good = f >= 0 && is_whole(f);
        if (f >= 0) close(f);
        return good;
    }
    void link() const {
        const string fresh = game() + ".new", log = made + "/link.txt";
        std::vector<string> v = {linker, "ld.lld"};
        for (const string& w : split(needed_file(make + "/link.txt"), " \n")) v.push_back(w);
        v.push_back(make + "/port.o");
        for (const string& n : names) v.push_back(objects(n + ".o"));
        v.push_back("-o"), v.push_back(fresh);
        bool fed;
        const int status = wait_for(run("", v, log, fed));
        if (!WIFEXITED(status) || WEXITSTATUS(status)) {
            const string said = read_file(log).substr(0, 600);
            fail("The game's code could not be linked: %s", said.empty() ? "the SD card may be full." : said.c_str());
        }
        remove_file(log);
        const u64 sum = hash_file(fresh);
        const int f = open(fresh.c_str(), O_WRONLY | O_APPEND);
        const bool good = f >= 0 && sum && write(f, &sum, sizeof sum) == ssize_t(sizeof sum) && !fsync(f);
        if (f < 0 || close(f) || !good || rename(fresh.c_str(), game().c_str())) fail("%s cannot be written: %s", game().c_str(), strerror(errno));
    }
};

}  // namespace

int main(int argc, char** argv) {
    signal(SIGPIPE, SIG_IGN);                       // (a compiler that ends early: run)
    if (argc > 3 && !strcmp(argv[1], "sums")) {     // sums <folder> <file ...>: writes files.txt (kit.py)
        const string lines = sums(argv[2], {argv + 3, argv + argc});
        printf("%s%s", lines.c_str(), sum_line(lines).c_str());
        return 0;
    }
    if (argc != 4 && argc != 5) fail("usage: prepare <disc image> <make> <made> [<the launcher's process>]");
    if (argc == 5 && (prctl(PR_SET_PDEATHSIG, SIGKILL) || getppid() != atoi(argv[4]))) return 1;
    Maker m;
    m.make = argv[2], m.made = argv[3];
    m.compiler = getenv("PREPARE_COMPILER") ? getenv("PREPARE_COMPILER") : m.make + "/llvm";
    m.linker = getenv("PREPARE_LINKER") ? getenv("PREPARE_LINKER") : m.compiler;
    check_kit(m.make);
    if (kOnlySource) {
        folder(m.made), folder(m.source(""));
        translate(argv[1], m.make, m.made);
        return 0;
    }
    const string both = needed_file(m.make + "/version");
    m.version = both.substr(0, both.find(' '));
    if (read_file(m.made + "/version") == both && m.has_game()) return printf("prepare done\n"), 0;

    folder(m.made), folder(m.source("")), folder(m.objects(""));
    remove_file(m.made + "/version");
    // (what an earlier run left when it was stopped in the middle of writing)
    sweep(m.made, [](const string& n) { return n.compare(0, 8, "game.new"); });
    sweep(m.objects(""), [](const string& n) { return n == "list" || (n.size() > 2 && !n.compare(n.size() - 2, 2, ".o")); });
    m.known = m.read_sums(m.make + "/objects.txt"), m.here = m.read_sums(m.objects("list"));
    std::vector<string> missing;
    for (const string& n : m.names)
        if (!m.there(n)) missing.push_back(n);
    // (the C++ takes 20 MB on a card, the objects as much, the game's file twice 8 MB for a moment)
    struct statvfs card;
    if (!statvfs(m.made.c_str(), &card) && u64(card.f_bavail) * card.f_frsize < (missing.empty() ? 20u : 60u) << 20) fail("There is too little free space on the SD card.");
    const time_t began = time(nullptr);
    if (!missing.empty() && !m.has_source()) {
        say(0);
        m.forget_source();
        const pid_t p = start_process();
        if (!p) {
            translate(argv[1], m.make, m.made);
            fflush(stdout);
            _exit(0);
        }
        const int status = wait_for(p);
        if (!WIFEXITED(status)) fail("The game's program could not be translated. There may not be enough memory.");
        if (WEXITSTATUS(status)) return 1;          // (it has said why)
        write_file(m.source("version"), m.source_mark());
        printf("The C++ took %ld seconds.\n", long(time(nullptr) - began));
    }
    m.compile(missing);
    m.link();
    write_file(m.made + "/version", both);
    printf("%zu of %zu pieces made in %ld seconds.\n", missing.size(), m.names.size(), long(time(nullptr) - began));
    m.forget_source();
    remove_folder(m.made + "/source");
    printf("prepare done\n");
    return 0;
}
