// The vertices of the landscape's strips (the game's 0x7FCC33C4, 0x7FCC3494 and 0x7FCC37DC). The game wrote these loops in
// PowerPC assembly around the paired-single unit, which turns bytes into numbers and back at every step; translated, they took a
// tenth of the game's thread over Hoth. A grid point has four signed bytes (height, normal) in a record of seven, and a colour
// byte in an array of its own. Where a tile's detail changes, points glide from the coarse grid ("far") to the fine one ("near",
// or the middle of two of them). Everywhere else the numbers that go out are the bytes that came in.
//
// The formats the game sets for these loops are taken for granted; with any other the original runs, as with RL_LAND=0.
// tools/tests/land_test.cpp compares both on random landscapes.
#include <arm_neon.h>

#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "../red_two/src/runtime/ctx.h"
#include "../red_two/src/runtime/runtime.h"

namespace rt {
void pipeFull();
namespace {

constexpr s32 kNear = 0x08000000;   // the glide's end; 0 or less is its start
constexpr u32 kRecord = 7;

u32 word(u32 a) {
    u32 v;
    memcpy(&v, g_base + a, 4);
    return __builtin_bswap32(v);
}
void put(u32 a, u32 v) {
    v = __builtin_bswap32(v);
    memcpy(g_base + a, &v, 4);
}
float number(u32 a) { return __builtin_bit_cast(float, word(a)); }

bool formats(const Ctx& c) {
    return c.gqr[1] == 0x08070804 && c.gqr[2] == 0x07070807 && c.gqr[3] == 0x01040104 && c.gqr[4] == 0x01060106 && c.gqr[5] == 0x00040004 &&
           c.gqr[6] == 0x10050707 && c.gqr[7] == 0x00060006;
}

// A vertex on its way to the graphics chip: x, height, y (16 bits each), colour, alpha, normal. The pipe's place is looked up
// each time: reading the landscape can call the game's own memory pager, and that may send off what the pipe holds.
inline void vertex(u32 x, u32 y, s32 height, u32 colour, u32 alpha, u32 normal) {
    const u64 first = u64(__builtin_bswap16(u16(x))) | u64(__builtin_bswap16(u16(height))) << 16 | u64(__builtin_bswap16(u16(y))) << 32 |
                      u64(colour & 255) << 48 | u64(alpha & 255) << 56;
    u8* const p = g_pipe;
    memcpy(p, &first, 8);
    memcpy(p + 8, &normal, 4);      // (three bytes; the pipe has room behind its end)
    g_pipe = p + 11;
    if (p + 11 >= g_pipeEnd) [[unlikely]] pipeFull();
}

struct Source {
    u32 record, colour;
    const s8* bytes() const { return reinterpret_cast<const s8*>(g_base + record); }
    u32 shade() const { return g_base[colour]; }
    void step() { record += kRecord, colour += 1; }
};

struct Strip {
    u32 x, y, dx;
    s32 glide, change, bend;     // the glide, its change from point to point, and that one's
    float whole;                 // 1, from the game's constants
    u32 far_alpha;

    Strip(const Ctx& c) : x(c.r[3]), y(c.r[4]), dx(c.r[6]), glide(s32(c.r[8])), change(s32(c.r[9])), bend(s32(c.r[10])), whole(number(0x80099234)) {
        far_alpha = alpha(whole);
    }
    static u32 alpha(float a) {
        a *= 256;
        return !(a >= 0) ? 0 : a > 255 ? 255 : u32(s32(a));
    }
    void step() {
        x += dx;
        glide = s32(u32(glide) + u32(change));
        change = s32(u32(change) + u32(bend));
    }
    void copy(u32 px, u32 py, const Source& s, u32 a) {
        u32 b;
        memcpy(&b, s.bytes(), 4);
        const u32 shade = s.shade();
        vertex(px, py, s32(s8(b)) * 128, shade, a, b >> 8);
    }
    void middle(const Source& s, const Source& t) {
        const s8 *p = s.bytes(), *q = t.bytes();
        // (halves go towards zero)
        const auto half = [](s32 a, s32 b) { return u32(u8((a + b) / 2)); };
        vertex(x, y, (p[0] + q[0]) * 64, (s.shade() + t.shade()) / 2, 0, half(p[1], q[1]) | half(p[2], q[2]) << 8 | half(p[3], q[3]) << 16);
    }
    static float32x4_t numbers(const Source& s) {
        u32 b;
        memcpy(&b, s.bytes(), 4);
        return vcvtq_f32_s32(vmovl_s16(vget_low_s16(vmovl_s8(vcreate_s8(b)))));
    }
    // From the far point on the way to a near one.
    void between(const Source& far, float32x4_t near, float near_shade) {
        static constexpr float kScale[4] = {128, 1, 1, 1};
        const float t = float(u32(glide) >> 11 & 0xFFFF) * (1.0f / 65536);
        const float32x4_t f = numbers(far);
        const int32x4_t v = vcvtq_s32_f32(vmulq_f32(vfmaq_n_f32(f, vsubq_f32(near, f), t), vld1q_f32(kScale)));
        const float shade = float(far.shade());
        const s32 c = s32(__builtin_fmaf(near_shade - shade, t, shade));
        const u32 normal = u32(vgetq_lane_s32(v, 1) & 255) | u32(vgetq_lane_s32(v, 2) & 255) << 8 | u32(vgetq_lane_s32(v, 3) & 255) << 16;
        vertex(x, y, vgetq_lane_s32(v, 0), u32(c), alpha(whole - t), normal);
    }
    void between(const Source& far, const Source& near) { between(far, numbers(near), float(near.shade())); }
    void between(const Source& far, const Source& s, const Source& t) {
        between(far, vmulq_n_f32(vaddq_f32(numbers(s), numbers(t)), 0.5f), float(s.shade() + t.shade()) * 0.5f);
    }
    // A point of the near grid, and one in the middle of two; a tile's last point may lie on its neighbour's grid.
    void on(const Source& far, const Source& near) {
        if (glide >= kNear) copy(x, y, near, 0);
        else if (glide <= 0) copy(x, y, far, far_alpha);
        else between(far, near);
    }
    void off(const Source& far, const Source& s, const Source& t) {
        if (glide >= kNear) middle(s, t);
        else if (glide <= 0) copy(x, y, far, far_alpha);
        else between(far, s, t);
    }
};

// 0x7FCC33C4: far points that sink to one height.
void sink(Ctx& c) {
    const u32 at = word(c.r[1] + 8), width = word(c.r[1] + 12), left = word(c.r[1] + 16), shades = word(c.r[1] + 20);
    Source s{word(at + 12), word(shades + 12)};
    u32 n = word(left + 12);
    const u32 row = word(width + 12) * kRecord;
    const float level = number(0x80099230);
    u32 x = c.r[3], count = c.r[5];
    s32 glide = s32(c.r[8]), change = s32(c.r[9]);
    do {
        u32 b;
        memcpy(&b, s.bytes(), 4);
        s32 height = s32(s8(b)) * 128;
        if (glide > 0) {
            float t = float(u32(glide) >> 11 & 0xFFFF) * (1.0f / 65536);
            t *= t;
            const float h = float(s8(b)), v = __builtin_fmaf(level - h, t, h) * 128;
            height = s32(!(v >= -32768) ? -32768 : v > 32767 ? 32767 : v);
        }
        const u32 shade = s.shade();
        vertex(x, c.r[4], height, shade, 255, b >> 8);
        x += c.r[6];
        glide = s32(u32(glide) + u32(change));
        change = s32(u32(change) + c.r[10]);
        s.step();
        if (!--n) s.record -= row;
    } while (--count);
    put(at + 12, s.record), put(shades + 12, s.colour), put(left + 12, n);
    c.r[3] = x;
}

// 0x7FCC3494: a strip along a line of the near grid: every other point is one of its own.
void along(Ctx& c) {
    const u32 at = word(c.r[1] + 8), width = word(c.r[1] + 12), left = word(c.r[1] + 16), shades = word(c.r[1] + 20);
    Source s{word(at), word(shades)}, t{word(at + 4), word(shades + 4)}, far{word(at + 12), word(shades + 12)};
    u32 near_left = word(left + 4), far_left = word(left + 12);
    const u32 near_row = word(width + 4) * kRecord, far_row = word(width + 12) * kRecord;
    const s32 aside = s32(c.r[7]);
    u32 count = u32(s32(c.r[5]) >> 1), x;
    {
        Strip v(c);
        do {
            v.on(far, s);
            v.step(), far.step(), --far_left;
            if (v.glide >= kNear && aside) v.copy(v.x + u32(aside), v.y, aside < 0 ? s : t, 0);
            else v.off(far, s, t);
            v.step(), far.step();
            s.record = t.record, s.colour += 1;
            t.step();
            if (!--near_left) t.record -= near_row;
            if (!--far_left) far.record -= far_row;
        } while (--count);
        v.on(far, s);
        far.step(), --far_left;
        x = v.x;
    }
    put(at, s.record), put(at + 4, t.record), put(at + 12, far.record);
    put(shades, s.colour), put(shades + 4, t.colour), put(shades + 12, far.colour);
    put(left + 4, near_left), put(left + 12, far_left);
    c.r[3] = x;
}

// 0x7FCC37DC: a strip between two lines of the near grid.
void across(Ctx& c) {
    const u32 at = word(c.r[1] + 8), width = word(c.r[1] + 12), left = word(c.r[1] + 16), shades = word(c.r[1] + 20);
    Source s{word(at), word(shades)}, t{word(at + 8), word(shades + 8)}, far{word(at + 12), word(shades + 12)};
    u32 s_left = word(left), t_left = word(left + 8), far_left = word(left + 12);
    const u32 near_row = word(width) * kRecord, far_row = word(width + 12) * kRecord, aside = c.r[7];
    u32 count = u32(s32(c.r[5]) >> 1), x;
    {
        Strip v(c);
        if (v.glide >= kNear) v.copy(v.x, v.y - aside, s, 0);
        else v.off(far, s, t);
        for (;;) {
            v.step(), s.step(), far.step(), --far_left;
            if (!--s_left) s.record -= near_row;
            v.off(far, s, t);
            v.step(), t.step(), far.step();
            if (!--t_left) t.record -= near_row;
            if (!--far_left) far.record -= far_row;
            if (!--count) break;
            v.off(far, s, t);
        }
        if (v.glide >= kNear) v.copy(v.x, v.y + aside, t, 0);
        else v.off(far, s, t);
        far.step(), --far_left;
        x = v.x;
    }
    put(at, s.record), put(at + 8, t.record), put(at + 12, far.record);
    put(shades, s.colour), put(shades + 8, t.colour), put(shades + 12, far.colour);
    put(left, s_left), put(left + 8, t_left), put(left + 12, far_left);
    c.r[3] = x;
}

using Loop = void (*)(Ctx&);
void run(Ctx& c, u32 address, Loop mine) {
    static const bool off = getenv("RL_LAND") && atoi(getenv("RL_LAND")) == 0;
    (off || !formats(c) ? lookupOrig(address) : mine)(c);
}

}  // namespace

// (the game's code calls these in the place of its own; the originals are in its file)
namespace GSWE64 {
void f_7FCC33C4(Ctx& c) { run(c, 0x7FCC33C4, sink); }
void f_7FCC3494(Ctx& c) { run(c, 0x7FCC3494, along); }
void f_7FCC37DC(Ctx& c) { run(c, 0x7FCC37DC, across); }
}  // namespace GSWE64
}  // namespace rt
