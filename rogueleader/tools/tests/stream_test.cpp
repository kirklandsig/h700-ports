// stream_test.cpp: the command stream with commands that cannot be read, cut into batches at every place. Every "draw done" behind
// such a command has to arrive, once, and what follows it has to be read as if nothing had happened.
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <vector>

#include "../../src/stream.h"

namespace sg = starlet::gx;
namespace {
using Bytes = std::vector<std::uint8_t>;

struct Memory final : sg::MemoryReader {
    Bytes ram = Bytes(0x10000);
    bool copy(std::uint32_t address, std::uint8_t* to, std::size_t size) override {
        if (address + size > ram.size()) return false;
        std::copy_n(ram.data() + address, size, to);
        return true;
    }
    sg::ByteView view(std::uint32_t address, std::size_t size) override {
        return address + size > ram.size() ? sg::ByteView{} : sg::ByteView{ram.data() + address, size};
    }
};
struct Sink final : sg::CommandSink {
    int done = 0, tokens = 0;
    bool draw(const sg::State&, const sg::Draw&, sg::MemoryReader&) override { return true; }
    bool bp_write(const sg::State&, std::uint8_t address, std::uint32_t value) override {
        if (address == 0x45 && (value & 2)) ++done;
        if (address == 0x48) ++tokens;
        return true;
    }
    bool invalidate_vertices() override { return true; }
};

int wrong = 0, runs = 0;

// The stream `s`, cut at a and b. Expected: so many draw dones, tokens, and the value of register 0x59 at the end.
void run(const char* name, const Bytes& s, std::size_t a, std::size_t b, int done, int tokens, std::uint32_t last, int failures) {
    Memory memory;
    static const std::uint8_t bad_list[32] = {0xFF};
    std::copy_n(bad_list, 32, memory.ram.data() + 0x1000);
    Sink sink;
    sg::Decoder decoder(memory, sink);
    int lost = -1, failed = 0;
    const std::size_t cuts[] = {0, a, b, s.size()};
    for (int i = 0; i < 3; ++i) {
        const Bytes batch(s.begin() + cuts[i], s.begin() + cuts[i + 1]);   // (a copy of its own: what is read beyond it shows with a sanitizer)
        if (!batch.empty()) stream::read(decoder, {batch.data(), batch.size()}, lost, [&](const sg::Status&, std::size_t) { ++failed; }, [] {});
    }
    ++runs;
    const std::uint32_t end = decoder.state().bp(0x59);
    if (sink.done != done || sink.tokens != tokens || end != last || failed != failures || lost != -1)
        if (wrong++ < 20)
            printf("%s, cut at %zu and %zu: %d draw dones (not %d), %d tokens (not %d), %06X (not %06X), %d failures (not %d)%s\n", name, a, b, sink.done, done,
                   sink.tokens, tokens, unsigned(end), unsigned(last), failed, failures, lost >= 0 ? ", still lost" : "");
}
void all(const char* name, const Bytes& s, int done, int tokens, std::uint32_t last, int failures) {
    for (std::size_t a = 0; a <= s.size(); ++a)
        for (std::size_t b = a; b <= s.size(); ++b) run(name, s, a, b, done, tokens, last, failures);
}
Bytes join(std::initializer_list<Bytes> parts) {
    Bytes r;
    for (const Bytes& p : parts) r.insert(r.end(), p.begin(), p.end());
    return r;
}
}  // namespace

int main() {
    const Bytes done{0x61, 0x45, 0, 0, 2}, token{0x61, 0x48, 0, 0, 7}, reg{0x61, 0x59, 1, 2, 3}, reg2{0x61, 0x59, 4, 5, 6}, nops(7, 0), bad{0xFF};
    const Bytes mask{0x61, 0xFE, 0, 0, 1}, cp{0x08, 0x61}, xf{0x10, 0, 1, 0, 0, 1, 2, 3, 4, 5, 6, 7, 8}, list{0x40, 0, 0, 0x10, 0, 0, 0, 0, 0x20}, start{0x61}, start4{0x61, 0x45, 0, 0};
    all("nothing wrong", join({reg, nops, token, xf, done, reg2, done}), 2, 1, 0x040506, 0);
    all("an opcode", join({reg, bad, token, done, reg2, nops, token, done}), 2, 1, 0x040506, 1);
    all("the draw done right behind it", join({reg, bad, done, reg2, done}), 2, 0, 0x040506, 1);
    all("a register that is none", join({reg, cp, done, reg2, token, done}), 2, 1, 0x040506, 1);
    all("the start of a draw done before it", join({reg, bad, start, done, reg2, done}), 2, 0, 0x040506, 1);
    all("most of a draw done before it", join({reg, bad, start4, done, reg2, done}), 2, 0, 0x040506, 1);
    all("a mask left over", join({reg, mask, bad, done, reg2, done}), 2, 0, 0x040506, 1);
    all("two pictures with one each", join({bad, token, done, reg, bad, token, done, reg2, token, done}), 3, 1, 0x040506, 2);
    all("a list that cannot be read", join({reg, list, done, reg2, done}), 2, 0, 0x040506, 1);   // (cut in the call itself: on from the draw done)
    printf("stream: %d ways to cut, %d wrong\n", runs, wrong);
    return wrong != 0;
}
