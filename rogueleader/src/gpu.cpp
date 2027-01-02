// The GP thread: the game's command stream through Starlet (gp.h).
#include <malloc.h>
#include <pthread.h>
#include <sys/mman.h>
#include <sys/prctl.h>
#include <sys/resource.h>
#include <unistd.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <map>
#include <memory>
#include <string>
#include <thread>
#include <vector>

#include <starlet/gx/decoder.hpp>
#include <starlet/gx/sync_stats.hpp>
#include <starlet/gx/gles/renderer.hpp>

#include "../red_two/src/runtime/runtime.h"
#include "gp.h"
#include "gpu.h"
#include "os.h"
#include "pace.h"
#include "pages.h"
#include "screen.h"
#include "stream.h"
#include "trace.h"
#include "ui.h"

extern "C" int __llvm_profile_write_file() __attribute__((weak));

namespace rt::gpu {
namespace {

namespace sg = starlet::gx;

// GX addresses are physical, and the game's memory holds the bytes as the console did.
struct Memory final : sg::MemoryReader {
    bool copy(u32 address, u8* to, std::size_t size) override {
        const u8* from = physPtr(address, u32(size));
        if (!from) return false;
        memcpy(to, from, size);
        return true;
    }
    sg::ByteView view(u32 address, std::size_t size) override {
        const u8* at = physPtr(address, u32(size));
        return at ? sg::ByteView{at, size} : sg::ByteView{};
    }
    // Display lists are run where the game has them. What one comes to is remembered while its pages are not written.
    sg::ByteView begin_borrow(u32 address, std::size_t size) override { return view(address, size); }
    // Models of missions 1 and 7 name normals at 0F022100, where the console has no memory, and are not lit by them. It
    // draws them with whatever it reads there; here those are zeros.
    static constexpr std::size_t kNowhere = 65536 * 256;   // as far as an index reaches (no memory is taken for it)
    static const u8* nowhere() {
        static const void* const at = mmap(nullptr, kNowhere, PROT_READ, MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE, -1, 0);
        return at == MAP_FAILED ? nullptr : static_cast<const u8*>(at);
    }
    sg::MemoryArrayView array_view(u32 address) override {
        const u32 physical = address & 0x3FFFFFFF;
        const u8* at = physPtr(physical, 1);
        if (!at) return {{nowhere(), nowhere() ? kNowhere : 0}, 0, false, 0};
        return {{at, kMem1Mapped - physical}, 0, false, 0};
    }
    u64 range_generation(const sg::MemoryArrayView&, u32 address, std::size_t size) override {
        const u32 physical = address & 0x3FFFFFFF;
        return physPtr(physical, 1) ? pages::generation(physical, u32(size)) : 1;
    }
    std::size_t page_generations(u32 address, std::size_t size, std::vector<std::uint64_t>& out) override {
        return pages::generations(address & 0x3FFFFFFF, u32(size), out);
    }
    u64 write_epoch() override { return pages::epoch(); }
    SourceIdentity source_identity(const void* bytes, std::size_t size) override {
        const std::size_t at = std::size_t(static_cast<const u8*>(bytes) - physPtr(0, 1));
        if (at >= kMem1Mapped) return {bytes, 0};
        return {bytes, pages::generation(u32(at), u32(size))};
    }
};

std::unique_ptr<sg::GlesRenderer> renderer;
std::atomic<u64> pictures{0};
u32 frame_draws = 0;

std::unique_ptr<sg::Decoder> decoder;

struct Sink final : sg::CommandSink {
    // A picture is complete once a display copy reaches the last of the lines the video interface
    // scans out. In flight one copy makes a picture; the menus and some scenes render its two halves in
    // turn. Display copies elsewhere only clear bands of the frame buffer.
    std::vector<sg::GlesRenderer::PicturePart> halves;   // copied, waiting for the rest
    std::map<std::string, u64> refused;
    bool antialiased = false;          // the game's own mode, which this renderer does not have

    static void describe(const sg::State& s, char (&text)[900], u32 command) {
        int n = snprintf(text, sizeof text, "gen %06X zmode %06X blend %06X/%06X pe %06X field %06X/%06X ztex %06X/%06X", s.bp(0x00), s.bp(0x40), s.bp(0x41),
                         s.bp(0x42), s.bp(0x43), s.bp(0x44), s.bp(0x68), s.bp(0xF4), s.bp(0xF5));
        if (command)
            snprintf(text + n, sizeof text - n, "; copy %06X from %06X size %06X to %06X stride %06X scale %06X filter %06X/%06X", command, s.bp(0x49), s.bp(0x4A),
                     s.bp(0x4B), s.bp(0x4D), s.bp(0x4E), s.bp(0x53), s.bp(0x54));
        else {
            n += snprintf(text + n, sizeof text - n, "; viewport");
            for (unsigned i = 0; i < 6; ++i) n += snprintf(text + n, sizeof text - n, " %g", bflt(s.xf(0x101A + i)));
            for (unsigned i = 0; i < 16; ++i)
                if (s.bp(u8(0x10 + i))) n += snprintf(text + n, sizeof text - n, "; indirect %u %06X", i, s.bp(u8(0x10 + i)));
            for (unsigned m = 0; m < 8; ++m) {
                const unsigned b = (m < 4 ? 0x80 : 0xA0) + m % 4;
                n += snprintf(text + n, sizeof text - n, "; map %u %06X %06X %06X %06X", m, s.bp(u8(b)), s.bp(u8(b + 4)), s.bp(u8(b + 8)), s.bp(u8(b + 20)));
                if (n > int(sizeof text) - 60) break;
            }
        }
    }
    void complain(const sg::State& s, const char* what, const char* why, u32 command = 0, const sg::Draw* d = nullptr) {
        // The state that decides: each different one is named once.
        char text[900];
        describe(s, text, command);
        if (d && strstr(why, "vertex")) {   // where its vertices come from
            int n = snprintf(text, sizeof text, "prim %02X vertices %u stride %zu, vcd %08X %08X vat %08X %08X %08X", d->primitive, d->total_vertices(), d->layout.stride, s.cp(0x50), s.cp(0x60),
                             s.cp(u8(0x70 + d->vat)), s.cp(u8(0x80 + d->vat)), s.cp(u8(0x90 + d->vat)));
            for (unsigned i = 0; i < 12; ++i) if (s.cp(u8(0xA0 + i))) n += snprintf(text + n, sizeof text - n, " a%u %08X/%u", i, s.cp(u8(0xA0 + i)), s.cp(u8(0xB0 + i)) & 255);
            n += snprintf(text + n, sizeof text - n, ":");
            for (std::size_t i = 0; i < d->vertices.size && i < 64; ++i) n += snprintf(text + n, sizeof text - n, i % d->layout.stride ? "%02X" : " %02X", d->vertices.data[i]);
        }
        const u64 times = refused[std::string(what) + ": " + why]++;
        static std::map<std::string, u64> states;
        if (!times || (times < 200000 && states.size() < 80 && !states[text]++)) logf("gx", "%s refused: %s; %s", what, why, text);
        if (renderer->failed()) fatal("the renderer failed: %s: %s", what, why);
    }

    // Z freeze: pixels go on taking their depth from the plane of the last triangle set up. The game sets
    // up an unseen triangle parallel to the screen just for that (the sky behind everything).
    u32 plane = 0;
    bool plane_known = false;
    void note_plane(const sg::State& s, const sg::Draw& d) {
        const auto& a = d.layout.position;
        plane_known = false;
        if (d.vertex_count != 3 || d.total_vertices() != 3 || a.mode != sg::AttributeMode::direct || a.format != 4 || a.components != 3) return;
        std::size_t at = 0;
        for (bool m : d.layout.matrix_indices) at += m;
        if (at) return;
        const auto word = [](const u8* p) { u32 w; memcpy(&w, p, 4); w = __builtin_bswap32(w); float f; memcpy(&f, &w, 4); return f; };
        const auto xf = [&](unsigned i) { const u32 w = s.xf(i); float f; memcpy(&f, &w, 4); return f; };
        const unsigned m = (s.cp(0x30) & 0x3F) * 4 + 8;
        float depth[3];
        for (int i = 0; i < 3; ++i) {
            const u8* v = d.vertices.data + i * d.layout.stride;
            const float z = xf(m) * word(v) + xf(m + 1) * word(v + 4) + xf(m + 2) * word(v + 8) + xf(m + 3);
            const float clip = xf(0x1024) * z + xf(0x1025);
            depth[i] = xf(0x101F) + xf(0x101C) * (s.xf(0x1026) ? clip : clip / -z);
        }
        if (!(std::fabs(depth[0] - depth[1]) < 2 && std::fabs(depth[0] - depth[2]) < 2)) return;
        plane = u32(std::clamp(depth[0], 0.0f, 16777215.0f));
        plane_known = true;
    }

    bool draw(const sg::State& state, const sg::Draw& d, sg::MemoryReader& memory) override {
        ++frame_draws;
        if (!(state.bp(0) & (1u << 19))) note_plane(state, d);
        if (cinematicSkip()) return true;   // (the game runs flat out and nothing is drawn)
        const bool listed = listing;
        const u64 missed = listed ? renderer->stats().direct.geometry_misses : 0;
        try {
            renderer->draw_direct(state, d, memory, sg::TextureCmprModel::gx_candidate_v1);
        } catch (const std::exception& e) {
            complain(state, "draw", e.what(), 0, &d);
        }
        if (listed) {
            const bool own = d.vertices.data >= g_base && d.vertices.data < g_base + 0x100000000ull;
            char modes[20] = "";
            const auto letter = [](const sg::Attribute& a) { return "-dbs"[int(a.mode)]; };
            int n = 0, m = 0;
            for (bool b : d.layout.matrix_indices) m += b;
            modes[n++] = letter(d.layout.position), modes[n++] = letter(d.layout.normal);
            for (const auto& a : d.layout.colors) modes[n++] = letter(a);
            for (const auto& a : d.layout.texcoords) modes[n++] = letter(a);
            logf("list", "%u: prim %02X runs %u vertices %u stride %zu %s matrices %d %s at %08X, arrays %08X %08X %08X %08X, matrix %u, stages %u gens %u, tex %06X/%06X tev %06X %06X, z %02X blend %06X pe %02X fog %06X%s", frame_draws,
                 d.primitive, d.run_count, d.total_vertices(), d.layout.stride, modes, m, own ? "list" : "fifo", own ? u32(d.vertices.data - g_base) : 0, state.cp(0xA0), state.cp(0xA1), state.cp(0xA2), state.cp(0xA4),
                 state.cp(0x30) & 63, ((state.bp(0) >> 10) & 15) + 1, state.xf(0x103F), state.bp(0x94), state.bp(0x95), state.bp(0xC0), state.bp(0xC2), state.bp(0x40), state.bp(0x41), state.bp(0x43), state.bp(0xF1),
                 renderer->stats().direct.geometry_misses != missed ? " NEW" : "");
            log_changes(state);
        }
        return true;
    }
    bool invalidate_vertices() override { return true; }
    bool observes_bp(u8 reg) const override { return reg == 0x45 || reg == 0x47 || reg == 0x48 || reg == 0x52; }
    // What changed since the draw before.
    void log_changes(const sg::State& s) {
        static u32 bp[256], cp[256], xf[0x1058];
        char text[1500];
        int n = 0;
        const auto room = [&] { return n < int(sizeof text) - 60; };
        for (unsigned i = 0; i < 256; ++i)
            if (i != 0xFE && s.bp(u8(i)) != bp[i]) { if (room()) n += snprintf(text + n, sizeof text - n, " b%02X=%06X", i, s.bp(u8(i))); bp[i] = s.bp(u8(i)); }
        for (unsigned i = 0; i < 256; ++i)
            if (s.cp(u8(i)) != cp[i]) { if (room()) n += snprintf(text + n, sizeof text - n, " c%02X=%08X", i, s.cp(u8(i))); cp[i] = s.cp(u8(i)); }
        for (unsigned i = 0; i < 0x1058; ++i) {
            if (i == 0x680) i = 0x1000;
            const u32 w = s.xf(i);
            if (w == xf[i]) continue;
            xf[i] = w;
            if (room()) n += i < 0x700 ? snprintf(text + n, sizeof text - n, " x%03X=%.4g", i, bflt(w)) : snprintf(text + n, sizeof text - n, " x%04X=%08X", i, w);
        }
        text[n] = 0;
        logf("diff", "%s", text);
    }
    // RL_LIST=<second>: every draw of two pictures from then on.
    u64 list_time = getenv("RL_LIST") ? now_ns() + u64(atof(getenv("RL_LIST")) * 1e9) : 0;
    int lists = 0;
    bool listing = false;
    // Registers as this renderer takes them.
    static constexpr u8 filtered[] = {0x00, 0x43, 0x80, 0x81, 0x82, 0x83, 0xA0, 0xA1, 0xA2, 0xA3, 0x8C, 0x8D, 0x8E, 0x8F, 0xAC, 0xAD, 0xAE, 0xAF};
    bool filter_bp(const sg::State& state, u8 reg, u32& value) override {
        if (reg == 0x00) {
            // The menus, the briefings and some scenes use the console's antialiasing: three samples a
            // pixel, 16-bit colour and depth, the picture in two halves. One 32-bit sample here.
            antialiased = value & (1u << 9);
            value &= ~(1u << 9);
            if ((value & (1u << 19)) && !(state.bp(0) & (1u << 19))) {
                if (plane_known) decoder->set_frozen_depth(plane);
                else {
                    value &= ~(1u << 19);
                    static int times = 0;
                    if (times++ < 5) logf("gx", "Z freeze after something other than a triangle parallel to the screen");
                }
            }
        } else if (reg == 0x43) {
            if ((value & 7) == 2) value &= ~0x3Fu;
        } else if ((reg & 0x1C) == 0x0C) {
            // TX_SETIMAGE1: a texture the game loaded into texture memory itself. Its address in main
            // memory is set as well, and its bytes stay there.
            value &= ~(1u << 21);
        } else {
            // TX_SETMODE0: unused bits; no anisotropy.
            value &= ~0x00DE0000u;
        }
        return true;
    }
    bool bp_write(const sg::State& state, u8 reg, u32 value) override {
        switch (reg) {
        case 0x45:
            if (value & 2) gp::finish();
            break;
        case 0x47: gp::token(u16(value), false); break;
        case 0x48: gp::token(u16(value), true); break;
        case 0x52:
            try {
                copy(state, value);
            } catch (const std::exception& e) {
                complain(state, value & 0x4000 ? "display copy" : "texture copy", e.what(), value);
            }
            break;
        }
        return true;
    }

    void copy(const sg::State& state, u32 command) {
        const bool clear = command & 0x800, display = command & 0x4000;
        const u32 source = 0x49u << 24 | state.bp(0x49), size = 0x4Au << 24 | state.bp(0x4A);
        const u32 stride = 0x4Du << 24 | (state.bp(0x4D) & 0x3FF), address = (state.bp(0x4B) & 0xFFFFFF) << 5;
        static const int log = env_int("R2_COPY_LOG", 0);   // 1: every different copy once; 2: all of one picture in 150
        mark(MARK_GP_COPY, display ? 1 : 2);
        if (!display) {
            const bool depth = (state.bp(0x43) & 7) == 3;   // (the SDK selects the Z24 format just for depth copies)
            const auto plan = sg::plan_texture_copy(state, {source, size, stride, 0x52u << 24 | command, depth}, clear);
            u8* to = physPtr(address, 32);
            if (log) {
                static std::map<std::string, u64> seen;
                char text[200];
                snprintf(text, sizeof text, "texture copy %06X src %06X size %06X stride %06X -> %08X", command, source & 0xFFFFFF, size & 0xFFFFFF, stride & 0xFFFFFF, address);
                if (log == 2) {
                    if (pictures.load(std::memory_order_relaxed) % 150 == 0) logf("gfx", "%s after %u draws", text, frame_draws);
                } else if (seen.size() < 2000 && !seen[text]++) logf("gfx", "%s", text);
            }
            if (!to) return;
            renderer->copy_texture_resident(plan, to, kMem1Mapped - (address & 0x3FFFFFFF), address);
            // The picture that stays while a mission loads: the game takes the screen in two halves, moves
            // them elsewhere itself and shows them as a texture. Its processor needs them in memory.
            // (only the menus do that, which draw antialiased; in flight such copies stay with the GPU)
            if (antialiased && !plan.clear && !plan.half_scale && plan.width >= 640 && plan.height >= 200) {
                renderer->before_dma_read(to, sg::texture_copy_bytes(plan));
                logf("gfx", "a copy of %dx%d to %08X for the processor", plan.width, plan.height, address);
            }
            return;
        }
        auto plan = sg::plan_display_copy(state, {source, size, stride, command & 3}, clear);
        u32 line = 0, lines = 0;
        const bool shown = viLocateCopy(address, u32(plan.stride), line, lines);
        if (log)
            logf("gfx", "display copy src %d,%d %dx%d stride %zu%s -> %08X: %s line %u of %u (%u draws in the frame)", plan.x, plan.y,
                 plan.width, plan.height, plan.stride, clear ? " clear" : "", address, shown ? "XFB" : "not in XFB", line, lines, frame_draws);
        if (!shown) {
            if (plan.clear) renderer->clear_efb(*plan.clear);
            return;
        }
        const bool top = line == 0;
        // Reaching the last line completes the picture. So does a second copy to the top: what came
        // before was a whole picture after all (the first ones after a change of the video mode).
        const bool complete = int(line) + plan.height >= int(lines) || (top && !halves.empty());
        if (top) halves.clear();
        if (complete && halves.empty()) {
            const sg::GlesRenderer::PicturePart part{nullptr, plan.x, plan.y, plan.width, plan.height, 0};
            // Nothing of what lies around the picture is ever used, so all of the EFB is cleared with it: to keep the
            // rest the GPU would have to load the old picture before it draws the next.
            auto& c = plan.clear;
            const bool last = c && c->color_write && c->depth_write && (c->alpha_write || !c->rgba6);
            if (last) c->rectangle = {0, 0, c->efb.width, c->efb.height};
            present(&part, 1, plan.height, last);
            if (c) renderer->clear_efb(*c);
            return;
        }
        u8* to = physPtr(address, 32);
        if (!to) return;
        renderer->copy_display(plan, to, kMem1Mapped - (address & 0x3FFFFFFF));
        halves.push_back({to, 0, 0, plan.width, plan.height, int(line)});
        if (!complete) return;
        present(halves.data(), halves.size(), int(lines));
        halves.clear();
    }

    void present(const sg::GlesRenderer::PicturePart* parts, std::size_t count, int lines, bool last = false) {
        mark(MARK_GP_PRESENT, frame_draws);
        screen::made(u32(pictures.load(std::memory_order_relaxed)) + 1);
        renderer->present_picture(parts, count, lines, screen::width(), screen::height(), last);
        mark(MARK_GP_PRESENTED, 0);
        sg::sync_stats::tick("pictures");   // (STARLET_GX_SYNC_STATS=1: every ten seconds what the threads waited for)
        pictures.fetch_add(1, std::memory_order_release);
        slow_picture(frame_draws);
        pace::worked(pace::GP);
        frame_draws = 0;
        listing = list_time && lists < 2 && now_ns() > list_time;
        if (listing) logf("list", "picture %d", ++lists);
        report();
    }

    // A picture that took this thread long: what was new in it.
    void slow_picture(unsigned draws) {
        static const double limit = getenv("RL_SLOW") ? atof(getenv("RL_SLOW")) : 0;
        if (limit <= 0) return;
        static sg::GlesStats before;
        static u64 cpu_before = 0;
        static rusage use_before;
        const u64 cpu = thread_ns();
        rusage use;
        getrusage(RUSAGE_THREAD, &use);
        const auto s = renderer->stats();
        const auto &a = s.direct, &b = before.direct;
        if (double(cpu - cpu_before) / 1e6 > limit) {
            u64 bytes = 0;
            for (std::size_t i = 0; i < a.texture_upload_bytes.size(); ++i) bytes += a.texture_upload_bytes[i] - b.texture_upload_bytes[i];
            const auto d = [](u64 x, u64 y) { return (unsigned long long)(x - y); };
            logf("slow", "%.1f ms: %u draws, %llu programs new, %llu unready; geometry %llu new, %llu KB checked, %llu KB stream; textures %llu uploads %llu KB, "
                 "%llu validated, %llu KB hashed; states %llu new; faults %ld minor %ld major, switched away %ld forced %ld", double(cpu - cpu_before) / 1e6, draws,
                 d(a.program_misses, b.program_misses), d(a.unready_draws, b.unready_draws), d(a.geometry_misses, b.geometry_misses),
                 d(a.geometry_validated_bytes, b.geometry_validated_bytes) >> 10, d(a.static_stream_bytes, b.static_stream_bytes) >> 10,
                 d(a.texture_uploads, b.texture_uploads), (unsigned long long)(bytes >> 10), d(a.texture_validations, b.texture_validations),
                 d(a.texture_hash_bytes, b.texture_hash_bytes) >> 10, d(a.state_misses, b.state_misses), use.ru_minflt - use_before.ru_minflt,
                 use.ru_majflt - use_before.ru_majflt, use.ru_nvcsw - use_before.ru_nvcsw, use.ru_nivcsw - use_before.ru_nivcsw);
        }
        before = s;
        cpu_before = cpu;
        use_before = use;
    }

    // Every so many seconds (RL_STATS): what the renderer did, a picture.
    void report() {
        static const double every = getenv("RL_STATS") ? atof(getenv("RL_STATS")) : 0;
        if (every <= 0) return;
        static u64 since = now_ns(), first = 0;
        static sg::GlesStats before;
        const u64 now = now_ns();
        if (now - since < u64(every * 1e9)) return;
        const auto s = renderer->stats();
        const double n = double(std::max<u64>(1, pictures.load() - first));
        const auto& d = s.direct;
        const auto& o = before.direct;
        const auto per = [n](u64 a, u64 b) { return double(a - b) / n; };
        logf("pace", "%llu pictures made, %u seen, %u late", (unsigned long long)pictures.load(), screen::pictures_seen(), screen::pictures_late());
        logf("gpu", "%.1f pictures/s; a picture: %.0f draws, %.0f batched, %.0f culled, %.1f segments, %.0f KB vertices, %.0f KB uniforms; "
             "geometry %.0f hits %.1f misses %.0f KB checked, %zu kept in %zu KB; textures %.1f uploads %.0f validations %.0f KB hashed, %zu in %zu KB; "
             "copies %.1f resident; page faults %.0f",
             n * 1e9 / double(now - since), per(d.draws, o.draws), per(d.batched_draws, o.batched_draws), per(d.culled_draws, o.culled_draws),
             per(d.segments, o.segments), per(d.vertex_bytes, o.vertex_bytes) / 1024, per(d.uniform_bytes, o.uniform_bytes) / 1024,
             per(d.geometry_hits, o.geometry_hits), per(d.geometry_misses, o.geometry_misses),
             per(d.geometry_validated_bytes, o.geometry_validated_bytes) / 1024, d.geometries, d.geometry_bytes / 1024,
             per(d.texture_uploads, o.texture_uploads), per(d.texture_validations, o.texture_validations),
             per(d.texture_hash_bytes, o.texture_hash_bytes) / 1024, d.textures, d.texture_bytes / 1024,
             per(d.resident_copies, o.resident_copies), double(pages::faults() - faults_before) / n);
        logf("gpu", "a picture: %.0f static stream KB, stream %.0f reuses %.0f updates %.0f verified, state %.0f hits %.0f misses %.0f reuses, instanced %.0f; "
             "programs %zu, %.0f unready draws, %llu rejected, %llu fallback links; display %llu, taken %llu",
             per(d.static_stream_bytes, o.static_stream_bytes) / 1024, per(d.stream_reuses, o.stream_reuses), per(d.stream_updates, o.stream_updates),
             per(d.stream_verified, o.stream_verified), per(d.state_hits, o.state_hits), per(d.state_misses, o.state_misses),
             per(d.state_reuses, o.state_reuses), per(d.instanced_draws, o.instanced_draws), d.programs, per(d.unready_draws, o.unready_draws),
             (unsigned long long)d.rejected_programs, (unsigned long long)d.fallback_links, (unsigned long long)(s.display_copies - before.display_copies),
             (unsigned long long)(s.taken_frames - before.taken_frames));
        const auto m = mallinfo();   // (mallinfo2 needs a newer C library)
        logf("gpu", "heap: %d MB in use, %d MB free, %d MB mapped apart", m.uordblks >> 20, m.fordblks >> 20, m.hblkhd >> 20);
        logf("gpu", "a picture: %.0f driver calls; %.0f small draws (%.0f of known state) with %.0f vertices in %.0f groups; left to the GPU: large %.0f (%.0f), matrices %.0f (%.0f), "
             "program %.0f (%.0f); %.0f show one of %llu layers; %.0f outside, %.1f failed; %.1f MB of memory, %.1f naps for want of it", per(d.submissions, o.submissions), per(d.cooked_draws, o.cooked_draws), per(d.cook_known, o.cook_known), per(d.cooked_vertices, o.cooked_vertices),
             per(d.cooked_groups, o.cooked_groups), per(d.raw_draws[0], o.raw_draws[0]), per(d.raw_vertices[0], o.raw_vertices[0]),
             per(d.raw_draws[1], o.raw_draws[1]), per(d.raw_vertices[1], o.raw_vertices[1]), per(d.raw_draws[2], o.raw_draws[2]),
             per(d.raw_vertices[2], o.raw_vertices[2]), per(d.layered_draws, o.layered_draws), (unsigned long long)d.texture_layers,
             per(d.cook_culled, o.cook_culled), per(d.cook_failed, o.cook_failed), per(d.cook_given, o.cook_given) / (1 << 20), per(d.cook_naps, o.cook_naps));
        static sg::Decoder::Counts then;
        const auto& c = decoder->counts();
        logf("gpu", "a picture: %.0f display lists with %.0f KB; %.0f only set state and were known, %.0f that draw were known, %.0f new", per(c.lists, then.lists), per(c.list_bytes, then.list_bytes) / 1024,
             per(c.known_state_lists, then.known_state_lists), per(c.known_draw_lists, then.known_draw_lists), per(c.new_lists, then.new_lists));
        then = c;
        if (&__llvm_profile_write_file) __llvm_profile_write_file();   // (build.py, COUNT=1)
        before = s;
        faults_before = pages::faults();
        since = now;
        first = pictures.load();
    }
    u64 faults_before = 0;
};

Memory memory;
Sink sink;

// Of a save state: what the stream has set so far. It goes back the way it came, as commands, on the GP thread.
struct Registers {
    u32 bp[256], cp[256], xf[sg::State::xf_words], tev[2][8];
    std::vector<u8> begun;                              // a command whose end the game has yet to write
    std::vector<u32> palettes;                          // place / 512 | number of 32-byte lines << 10, one after the other
    std::vector<u8> colours;                            // and their bytes
};
std::atomic<Registers*> returning{nullptr};

void put_back(const Registers& r) {
    static constexpr u8 actions[] = {0x45, 0x47, 0x48, 0x52, 0x64, 0x65, 0x66, 0x67, 0x7E, 0xFE};   // (and TEV's two banks, below)
    decoder->recover();
    const sg::State& s = decoder->state();
    std::vector<u8> c;
    const auto word = [&](u32 v) { for (int i = 24; i >= 0; i -= 8) c.push_back(u8(v >> i)); };
    const auto xf = [&](u32 a, u32 n) {
        c.push_back(0x10);
        word((n - 1) << 16 | a);
        for (u32 i = 0; i < n; ++i) word(r.xf[a + i]);
    };
    for (u32 i = 0; i < 256; ++i)
        if (s.cp(u8(i)) != r.cp[i] || i == 0x30 || i == 0x40) c.push_back(0x08), c.push_back(u8(i)), word(r.cp[i]);
    for (u32 a = 0; a < 0x1000;) {
        u32 n = 0;
        while (n < 16 && a + n < 0x1000 && s.xf_data()[a + n] != r.xf[a + n]) ++n;
        if (n) xf(a, n);
        a += n ? n : 1;
    }
    for (u32 a = 0x1000; a < sg::State::xf_words; ++a)
        if (s.xf_data()[a] != r.xf[a] || a == 0x1018 || a == 0x1019) xf(a, 1);
    const auto bp = [&](u32 v) { c.push_back(0x61), word(v); };
    for (u32 i = 0; i < 256; ++i)
        if (s.bp(u8(i)) != r.bp[i] && (i & 0xF8) != 0xE0 && std::find(std::begin(actions), std::end(actions), u8(i)) == std::end(actions)) bp(i << 24 | (r.bp[i] & 0xFFFFFF));
    for (u32 i = 0; i < 8; ++i) {
        const u32 last = r.bp[0xE0 + i] >> 23 & 1;      // the bank written last is written last
        for (const u32 bank : {last ^ 1, last}) bp((0xE0 + i) << 24 | bank << 23 | (r.tev[bank][i] & 0x7FFFFF));
    }
    bp(0x66001000), bp(0x66001100);                     // (the texture caches, as the SDK clears them)
    auto status = decoder->inject({c.data(), c.size()});
    std::size_t at = 0;
    for (const u32 p : r.palettes) {
        const std::size_t bytes = (p >> 10) * 32;
        if (status) status = decoder->load_tlut(p, {r.colours.data() + at, bytes});
        at += bytes;
    }
    if (status && !r.begun.empty()) status = decoder->feed({r.begun.data(), r.begun.size()});
    if (!status) logf("gx", "a save state's registers: %s", status.message.c_str());
    sink.halves.clear();
    sink.plane_known = false;
}

void run() {
    pthread_setname_np(pthread_self(), "GP");
    renderer->adopt_thread();
    renderer->start_submission([] {}, [] {
        pthread_setname_np(pthread_self(), "GL");
        screen::bind();
        ui::gl_init();
    }, [] { screen::release(); });
    sg::Limits limits;
    limits.merge_primitives = true;
    for (const u8 a : Sink::filtered) limits.filtered_bp.set(a);
    limits.dropped_bp.set(0x7E);   // the port's own marks in the stream (hle_game.cpp)
    sg::EfbLayout layout;
    layout.height = sg::EfbLayout::rows;
    decoder = std::make_unique<sg::Decoder>(memory, sink, limits, layout);
    int lost = -1;                 // or the bytes of the draw done met since the stream could not be read
    for (;;) {
        const gp::Bytes b = gp::next();
        if (!b.size) {             // (gp::rescue)
            decoder->recover();
            sink.halves.clear();
            lost = -1;
            gp::finish();
            continue;
        }
        if (const std::unique_ptr<Registers> r{returning.exchange(nullptr, std::memory_order_acquire)}) {
            put_back(*r);
            lost = -1;
            gp::ran(b.size);   // (load's own byte)
            continue;
        }
        stream::read(*decoder, {b.data, b.size}, lost, [&](const sg::Status& status, std::size_t at) {
            static u32 failures = 0;
            if (failures++ < 20) logf("gx", "the command stream: %s (at %zu of %u)", status.message.c_str(), at + status.at, b.size);
            if (envFlag("RL_STRICT")) fatal("the command stream: %s", status.message.c_str());
        }, [] { sink.halves.clear(); });
        gp::ran(b.size);
    }
}

}  // namespace

bool open(const char* cache) {
    if (!screen::open()) return false;
    sg::GlesLimits limits;
    limits.efb.height = sg::EfbLayout::rows;
    if (envFlag("RL_HALF")) limits.render_divisor = 2;
    limits.direct.shading = sg::DirectShading::fast;
    limits.direct.exact_generations = true;       // (pages.h: a write to a page asked about always faults)
    limits.direct.stamp_resident_copies = true;   // the game writes its memory without telling the renderer
    limits.direct.publish_copies = false;
    limits.direct.snapshot_scale = 1;
    limits.direct.guard_band = sg::GuardBand::clip_to_viewport;
    limits.direct.fractional_viewport = sg::FractionalViewport::round;
    limits.direct.program_cache = cache;
    limits.direct.programs = 1024;
    limits.direct.cook_vertices = unsigned(env_int("RL_COOK", 300));   // draws this small are merged on the CPU
    limits.direct.layered_textures = env_int("RL_LAYERS", 1);
    // (Bespin copies the screen 15 times a picture, each a task of its own; how far ahead the threads work is for pace.cpp to say)
    limits.queued_tasks = 256;
    // (a big fight takes 4 to 5 MB a picture, and up to five pictures are on their way)
    limits.direct.cook_bytes = std::size_t(env_int("RL_COOK_MB", 32)) << 20;
    limits.direct.cook_thread = env_int("RL_COOK_THREAD", 1);
    limits.direct.geometry_bytes = std::size_t(env_int("RL_GEOMETRY_MB", 64)) << 20;
    limits.direct.texture_bytes = std::size_t(env_int("RL_TEXTURE_MB", 64)) << 20;
    limits.direct.program_lists = {std::string(cache) + "/programs.list"};
    if (envFlag("RL_WAIT_PROGRAMS")) limits.direct.background_programs = false;
    renderer = std::make_unique<sg::GlesRenderer>(limits);
    renderer->set_frames_in_flight(2);
    renderer->set_before_window(screen::window_free);
    renderer->set_swap([] {
        ui::gl_draw();
        screen::swap();
        pace::worked(pace::GL);
    });
    // The programs known from earlier runs, before the game starts: beside the running game a link
    // stalls the GL thread, and draws of programs not built yet are left out.
    auto s = renderer->program_builder();
    while (s.running && !s.planned) {
        usleep(10000);
        s = renderer->program_builder();
    }
    if (s.running && s.to_build) {
        const u64 start = now_ns();
        logf("gpu", "preparing %zu shaders", s.to_build);
        for (; s.running && !s.lists_done; s = renderer->program_builder()) usleep(30000);
        logf("gpu", "prepared %zu shaders in %.1f s (%zu failed)", s.built + s.internal_built, double(now_ns() - start) / 1e9, s.failed);
    }
    renderer->build_programs_in_background();
    screen::release();
    return true;
}

// After a mission has loaded, the C library keeps up to 100 MB of freed memory to use again. When the system is short of
// memory it gets that back: the kernel would end the game for want of it.
static void tidy() {
    prctl(PR_SET_NAME, "tidy");
    const auto number = [](const char* file, const char* format) {
        long n = 0;
        if (FILE* f = fopen(file, "r")) {
            char line[128];
            while (fgets(line, sizeof line, f) && sscanf(line, format, &n) != 1) {}
            fclose(f);
        }
        return n;
    };
    const auto resident = [&] { return number("/proc/self/statm", "%*d %ld") >> 8; };   // (pages to MB)
    for (unsigned rest = 2;; sleep(rest)) {
        rest = 2;
        const long available = number("/proc/meminfo", "MemAvailable: %ld") >> 10;
        if (available > 160 || mallinfo().fordblks < (24 << 20)) continue;
        const u64 start = now_ns();
        const long before = resident();
        malloc_trim(0);
        const long back = before - resident();
        logf("gpu", "%ld MB available: gave %ld MB of unused heap back in %.0f ms", available, back, double(now_ns() - start) / 1e6);
        rest = back > 8 ? 10 : 60;
    }
}

void start() {
    gp::start();
    std::thread(run).detach();
    std::thread(tidy).detach();
}

u64 pictures_made() { return pictures.load(std::memory_order_acquire); }

void save(state::Writer& w) {
    Registers r{};
    if (decoder) {
        const sg::State& s = decoder->state();
        for (u32 i = 0; i < 256; ++i) r.bp[i] = s.bp(u8(i)), r.cp[i] = s.cp(u8(i));
        memcpy(r.xf, s.xf_data(), sizeof r.xf);
        for (u32 i = 0; i < 16; ++i) r.tev[i >> 3][i & 7] = s.tev_register(i >> 3, u8(i & 7));
        const auto begun = decoder->unfinished();
        r.begun.assign(begun.data, begun.data + begun.size);
        u8 lines[512];
        for (u32 place = 0; place < sg::State::palette_bytes / 512; ++place) {
            u32 n = 16;
            while (n && !s.read_palette(place * 512, lines, n * 32)) --n;
            if (!n) continue;
            r.palettes.push_back(place | n << 10);
            r.colours.insert(r.colours.end(), lines, lines + n * 32);
        }
    }
    w.pod(r.bp), w.pod(r.cp), w.pod(r.xf), w.pod(r.tev);
    w.vec(r.begun), w.vec(r.palettes), w.vec(r.colours);
}
void load(state::Reader& in) {
    auto r = std::make_unique<Registers>();
    in.pod(r->bp), in.pod(r->cp), in.pod(r->xf), in.pod(r->tev);
    in.vec(r->begun), in.vec(r->palettes), in.vec(r->colours);
    if (!in.ok) return;
    returning.store(r.release(), std::memory_order_release);
    const u8 nothing = 0;
    gp::send(&nothing, 1);     // (wakes the GP)
    gp::drain();
}

}  // namespace rt::gpu

void rt::gp::when_read(void (*tell)(std::uint64_t), std::uint64_t what) {
    if (rt::gpu::renderer) rt::gpu::renderer->when_read(tell, what);
    else tell(what);
}
