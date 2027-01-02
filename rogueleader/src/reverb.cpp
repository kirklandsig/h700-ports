// The sound driver's standard reverb (MusyX: sndAuxCallbackReverbSTD, 0x80026EA4), which the game puts on its
// first studio: 160 samples of three channels every 5 ms. Translated from PowerPC it took some 700 instructions
// a sample, a twelfth of the game's thread. This does the same arithmetic in the same order on the same memory
// (tools/tests/reverb_test.cpp compares them bit by bit), one filter after the other instead of one sample after the other.
// It runs beside the sound chip's list (musyx_dsp.cpp), which works on two other buffers of the three.
#include <arm_neon.h>

#include <algorithm>
#include <cstring>

#include "ctx.h"

namespace rt {
namespace {

constexpr int kSamples = 160;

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
void put(u32 a, float v) { put(a, __builtin_bit_cast(u32, v)); }
float32x4_t numbers(const u8* p) { return vreinterpretq_f32_u8(vrev32q_u8(vld1q_u8(p))); }
void put(u8* p, float32x4_t v) { vst1q_u8(p, vrev32q_u8(vreinterpretq_u8_f32(v))); }

// A delay line as the driver keeps it: where the next sample goes, where the next one comes from (both in bytes),
// its length, its samples and the one read last.
struct Line {
    u32 at, in, out, length, samples;
    float last;
    explicit Line(u32 a) : at(a), in(word(a)), out(word(a + 4)), length(word(a + 8)), samples(word(a + 12)), last(number(a + 16)) {}
    ~Line() { put(at, in), put(at + 4, out), put(at + 16, last); }
    // How many samples until one of the two wraps.
    int run(int left) const { return std::min<int>(left, int(std::min(length - in, length - out) / 4)); }
    void step(int n) {
        in += 4 * n, out += 4 * n;
        if (in == length) in = 0;
        if (out == length) out = 0;
    }
};

// A sample is written before the one of its step is read, four at a time the other way round: the lines are longer
// than eight samples and what is read lies ahead of what is written, so nothing is read that this step writes.
void comb(u32 at, const float* x, float* sum, float gain, bool first) {
    Line l(at);
    for (int i = 0; i < kSamples;) {
        const int n = l.run(kSamples - i);
        u8 *w = g_base + l.samples + l.in, *r = g_base + l.samples + l.out;
        int k = 0;
        float32x4_t last = vdupq_n_f32(l.last);
        for (; k + 4 <= n; k += 4, w += 16, r += 16) {
            __builtin_prefetch(r + 192), __builtin_prefetch(w + 192, 1);
            const float32x4_t v = numbers(r);
            put(w, vfmaq_n_f32(vld1q_f32(x + i + k), vextq_f32(last, v, 3), gain));
            vst1q_f32(sum + i + k, first ? v : vaddq_f32(vld1q_f32(sum + i + k), v));
            last = v;
        }
        l.last = vgetq_lane_f32(last, 3);
        for (; k < n; ++k, w += 4, r += 4) {
            const float t = __builtin_fmaf(gain, l.last, x[i + k]);
            u32 v = __builtin_bswap32(__builtin_bit_cast(u32, t));
            memcpy(w, &v, 4), memcpy(&v, r, 4);
            l.last = __builtin_bit_cast(float, __builtin_bswap32(v));
            sum[i + k] = first ? l.last : sum[i + k] + l.last;
        }
        l.step(n), i += n;
    }
}
void all_pass(u32 at, float* x, float gain) {
    Line l(at);
    for (int i = 0; i < kSamples;) {
        const int n = l.run(kSamples - i);
        u8 *w = g_base + l.samples + l.in, *r = g_base + l.samples + l.out;
        int k = 0;
        float32x4_t last = vdupq_n_f32(l.last);
        for (; k + 4 <= n; k += 4, w += 16, r += 16) {
            const float32x4_t v = numbers(r), before = vextq_f32(last, v, 3), t = vfmaq_n_f32(vld1q_f32(x + i + k), before, gain);
            put(w, t);
            vst1q_f32(x + i + k, vfmsq_n_f32(before, t, gain));
            last = v;
        }
        l.last = vgetq_lane_f32(last, 3);
        for (; k < n; ++k, w += 4, r += 4) {
            const float t = __builtin_fmaf(gain, l.last, x[i + k]);
            x[i + k] = __builtin_fmaf(-gain, t, l.last);
            u32 v = __builtin_bswap32(__builtin_bit_cast(u32, t));
            memcpy(w, &v, 4), memcpy(&v, r, 4);
            l.last = __builtin_bit_cast(float, __builtin_bswap32(v));
        }
        l.step(n), i += n;
    }
}

// The driver's lines are 20 bytes each, three of a kind for a channel; the numbers after them.
enum : u32 { kAllPass = 0, kCombs = 0xB4, kAllPassGain = 360, kCombGains = 364, kLowPass = 400, kLevel = 412, kDamping = 416, kPreDelay = 420, kCross = 424, kPreLines = 428, kPrePlaces = 440, kOff = 452 };
constexpr u32 kWhole = 0x8009BFD0, kTone = 0x8009BFD4;   // two constants of the program (0.6, 0.3)

void channel(u32 samples, u32 w, u32 k) {
    float x[kSamples], y[kSamples];
    u8* const p = g_base + samples;
    for (int i = 0; i < kSamples; i += 4) vst1q_f32(x + i, vcvtq_f32_s32(vreinterpretq_s32_u8(vrev32q_u8(vld1q_u8(p + 4 * i)))));
    const float* in = x;
    float early[kSamples];
    if (const u32 length = word(w + kPreDelay)) {
        // The driver means to delay by the line's length, but puts its new place into the line instead of the record
        // and so stays where it is: one sample.
        const u32 line = word(w + kPreLines + 4 * k), at = word(w + kPrePlaces + 4 * k), next = at + 4;
        early[0] = number(at);
        memcpy(early + 1, x, sizeof x - sizeof *x);
        put(at, x[kSamples - 1]);
        put(line + kPrePlaces, next == line + 4 * (length - 1) ? line : next);
        in = early;
    }
    for (u32 i = 0; i < 3; ++i) comb(w + kCombs + 60 * k + 20 * i, in, y, number(w + kCombGains + 4 * (3 * k + i)), i == 0);
    const float gain = number(w + kAllPassGain);
    all_pass(w + kAllPass + 60 * k, y, gain);
    all_pass(w + kAllPass + 60 * k + 20, y, gain);
    const float tone = number(kTone), damping = number(w + kDamping);
    float low = number(w + kLowPass + 4 * k);
    for (float& v : y) v = low = __builtin_fmaf(damping, low, v * tone);
    put(w + kLowPass + 4 * k, low);
    all_pass(w + kAllPass + 60 * k + 40, y, gain);
    const float wet = number(w + kLevel) * number(kWhole), dry = number(kWhole) - wet;
    for (int i = 0; i < kSamples; i += 4)
        vst1q_u8(p + 4 * i, vrev32q_u8(vreinterpretq_u8_s32(vcvtq_s32_f32(vfmaq_n_f32(vmulq_n_f32(vld1q_f32(x + i), dry), vld1q_f32(y + i), wet)))));
}
void cross(u32 left, u32 right, float a, float b) {
    const float whole = number(kWhole), c = a * whole, d = b * whole;
    u8 *p = g_base + left, *q = g_base + right;
    for (int i = 0; i < kSamples; i += 4, p += 16, q += 16) {
        const float32x4_t l = vcvtq_f32_s32(vreinterpretq_s32_u8(vrev32q_u8(vld1q_u8(p)))), r = vcvtq_f32_s32(vreinterpretq_s32_u8(vrev32q_u8(vld1q_u8(q))));
        vst1q_u8(p, vrev32q_u8(vreinterpretq_u8_s32(vcvtnq_s32_f32(vaddq_f32(vmulq_n_f32(l, b), vmulq_n_f32(r, a))))));
        vst1q_u8(q, vrev32q_u8(vreinterpretq_u8_s32(vcvtnq_s32_f32(vaddq_f32(vmulq_n_f32(l, c), vmulq_n_f32(r, d))))));
    }
}

}  // namespace

// left, right, surround: 160 big-endian 32-bit samples each, replaced by the effect's; work: the driver's record of it
void reverb(u32 left, u32 right, u32 surround, u32 work, float half, float whole) {
    if (const float amount = number(work + kCross); amount != 0) {
        const float a = half * amount;
        cross(left, right, a, whole - a);
    }
    channel(left, work, 0), channel(right, work, 1), channel(surround, work, 2);
}

namespace GSWE64 {
void f_80026EA4(Ctx& c) {
    if (c.r[3] & 0xFF) return;   // (news of a controller: this effect has no use for it)
    const u32 at = c.r[4], work = c.r[5];
    if (g_base[work + kOff]) return;
    reverb(word(at), word(at + 4), word(at + 8), work, number(c.r[2] - 10824), number(c.r[2] - 10876));   // (0.5, 1)
}
}  // namespace GSWE64
}  // namespace rt
