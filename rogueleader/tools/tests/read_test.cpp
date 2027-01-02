// The reader for small draws against append_stream_vertices, over random vertex layouts, arrays and primitives.
#include <cstdio>
#include <cstring>
#include <random>
#include <vector>
#include "starlet/gx/cook.hpp"
#include "starlet/gx/decoder.hpp"
using namespace starlet::gx;
std::mt19937 rnd(7);
struct Mem : MemoryReader {
    std::vector<std::uint8_t> bytes;
    Mem() : bytes(8u << 20) { for (std::size_t i = 0; i < bytes.size(); i += 4) { const std::uint32_t w = rnd(); std::memcpy(bytes.data() + i, &w, 4); } }
    bool copy(std::uint32_t a, std::uint8_t* to, std::size_t n) override { if (a > bytes.size() || n > bytes.size() - a) return false; std::memcpy(to, bytes.data() + a, n); return true; }
    MemoryArrayView array_view(std::uint32_t a) override { if (a >= bytes.size()) return {}; return {{bytes.data() + a, bytes.size() - a}, 0, false, 0}; }
};
struct Sink : CommandSink {
    unsigned draws = 0, taken = 0, wrong = 0, refused = 0, merged = 0;
    bool draw(const State& state, const Draw& d, MemoryReader& memory) override {
        ++draws; merged += d.merged();
        const auto f = stream_format(d.layout);
        std::vector<std::uint8_t> a; std::vector<std::uint32_t> ai;
        const auto r = append_stream_vertices(state, d, memory, f, a, ai, 0);
        CookArrays arrays;
        const auto& l = d.layout;
        for (unsigned i = 0; i < 12; ++i) {
            const auto& at = i == 0 ? l.position : i == 1 ? l.normal : i < 4 ? l.colors[i - 2] : l.texcoords[i - 4];
            if (at.mode == AttributeMode::index8 || at.mode == AttributeMode::index16) arrays.array[i] = memory.array_view(state.cp(std::uint8_t(0xa0 + i))).bytes;
        }
        const auto n = d.total_vertices();
        std::vector<std::uint8_t> b(std::size_t{n} * f.stride + 16), fifo; std::vector<std::uint16_t> bi(3 * n + 3);
        std::uint32_t count = 0;
        const auto read = [&] {
            CookReader reader;
            count = 0;
            if (!cook_open(state, l, arrays, reader)) return false;
            const PrimitiveRun single{d.primitive, d.vertex_count, 0};
            unsigned first = 0;
            fifo.clear();
            for (unsigned i = 0; i < (d.merged() ? d.run_count : 1u); ++i) {
                const auto& run = d.merged() ? d.runs[i] : single;
                const auto* from = d.vertices.data + run.offset;
                if (!cook_whole(reader, from, run.vertex_count)) return false;
                fifo.insert(fifo.end(), from, from + run.vertex_count * reader.stride);
                const auto indices = cook_triangles(run.primitive, run.vertex_count, first, bi.data() + count);
                if (indices == ~0u) return false;
                count += indices; first += run.vertex_count;
            }
            fifo.resize(fifo.size() + 16);
            return cook_read(reader, fifo.data(), n, f, b.data());
        };
        const bool ok = read();
        if (!r) { ++refused; if (ok) { ++wrong; printf("read what the other refuses: %s\n", r.message); } return true; }
        if (!ok) return true;
        ++taken;
        bool same = count == ai.size() && a.size() == std::size_t{n} * f.stride && !std::memcmp(a.data(), b.data(), a.size());
        for (std::size_t i = 0; same && i < ai.size(); ++i) same = ai[i] == bi[i];
        if (!same && wrong++ < 6) {
            printf("differs: position mode %d format %d x%d, normal %d f%d x%d i%d, colours %d f%d %d f%d, tex0 %d f%d x%d, stride %zu -> %u", int(l.position.mode), l.position.format, l.position.components,
                   int(l.normal.mode), l.normal.format, l.normal.components, l.normal.indices, int(l.colors[0].mode), l.colors[0].format, int(l.colors[1].mode), l.colors[1].format, int(l.texcoords[0].mode), l.texcoords[0].format,
                   l.texcoords[0].components, l.stride, f.stride);
            for (std::size_t i = 0; i < a.size(); ++i) if (a[i] != b[i]) { printf("; first at vertex %zu byte %zu", i / f.stride, i % f.stride); break; }
            puts("");
        }
        return true;
    }
    bool bp_write(const State&, std::uint8_t, std::uint32_t) override { return true; }
    bool invalidate_vertices() override { return true; }
};
int main() {
    Mem memory; Sink sink;
    Limits limits; limits.merge_primitives = true;
    Decoder decoder(memory, sink, limits);
    const auto pick = [](unsigned n) { return unsigned(rnd() % n); };
    for (int round = 0; round < 30000; ++round) {
        std::vector<std::uint8_t> s;
        const auto cp = [&](unsigned a, std::uint32_t v) { s.push_back(8); s.push_back(std::uint8_t(a)); for (int k = 24; k >= 0; k -= 8) s.push_back(std::uint8_t(v >> k)); };
        const auto mode = [&](bool none) { for (;;) { const unsigned m = pick(4); if (m || none) return m; } };
        const unsigned vat = pick(8);
        std::uint32_t lo = 0, hi = 0;
        const unsigned pos = mode(false), nrm = mode(true), c0 = mode(true), c1 = pick(3) ? 0 : mode(true);
        lo = pos << 9 | nrm << 11 | c0 << 13 | c1 << 15;
        for (unsigned t = 0; t < 8; ++t) hi |= (pick(3) ? 0 : mode(true)) << 2 * t;
        const auto color = [&] { const unsigned f = pick(6); return (f >= 3 ? 1u : 0u) | f << 1; };
        const unsigned nf[] = {1, 3, 4};
        std::uint32_t a = pick(2) | pick(5) << 1 | pick(32) << 4 | pick(2) << 9 | nf[pick(3)] << 10 | color() << 13 | color() << 17 | pick(2) << 21 | pick(5) << 22 | pick(32) << 25 | (pick(4) ? 1u : 0u) << 30 | pick(2) << 31;
        std::uint32_t b = pick(2) | pick(5) << 1 | pick(32) << 4 | pick(2) << 9 | pick(5) << 10 | pick(32) << 13 | pick(2) << 18 | pick(5) << 19 | pick(32) << 22 | pick(2) << 27 | pick(5) << 28 | 1u << 31;
        std::uint32_t c = pick(32) | pick(2) << 5 | pick(5) << 6 | pick(32) << 9 | pick(2) << 14 | pick(5) << 15 | pick(32) << 18 | pick(2) << 23 | pick(5) << 24 | pick(32) << 27;
        cp(0x50, lo); cp(0x60, hi); cp(0x70 + vat, a); cp(0x80 + vat, b); cp(0x90 + vat, c);
        for (unsigned i = 0; i < 12; ++i) { cp(0xa0 + i, pick(1u << 20)); cp(0xb0 + i, pick(65)); }
        if (!decoder.feed({s.data(), s.size()})) { printf("setup refused: %s\n", decoder.status().message.c_str()); decoder.recover(); continue; }
        VertexLayout layout; std::string why;
        if (!decoder.state().vertex_layout(std::uint8_t(vat), layout, why)) continue;
        s.clear();
        for (unsigned runs = 1 + (pick(3) ? 0 : pick(4)); runs--;) {
            static const unsigned prims[] = {0x80, 0x90, 0x98, 0xa0};
            const unsigned prim = prims[pick(4)];
            unsigned n = prim == 0x80 ? 4 * (1 + pick(6)) : prim == 0x90 ? 3 * (1 + pick(8)) : 3 + pick(20);
            s.push_back(std::uint8_t(prim | vat)); s.push_back(std::uint8_t(n >> 8)); s.push_back(std::uint8_t(n));
            for (std::size_t i = 0; i < n * layout.stride; ++i) { auto v = std::uint8_t(rnd()); if (v == 255 && pick(16)) v = 3; s.push_back(v); }
        }
        s.push_back(0); // ends the merged primitives
        if (!decoder.feed({s.data(), s.size()})) { printf("draw refused: %s\n", decoder.status().message.c_str()); decoder.recover(); }
    }
    decoder.finish();
    printf("%u draws (%u merged): %u read, %u refused by the other, %u wrong\n", sink.draws, sink.merged, sink.taken, sink.refused, sink.wrong);
    return sink.wrong != 0;
}
