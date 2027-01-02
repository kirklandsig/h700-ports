// MusyX DSP emulated at the command-list level (HLE), for the H700.
//
// Rogue Leader's DSP ucode is byte-identical to the one MusyX uses for versions up to 2.0.0 (checked against the
// MusyX decomp's dsp_import.c). It is an AX derivative: every 5 ms the CPU builds a command list
// (salBuildCommandList) and mails 0xBABE0000|firstSize, then its address; the DSP runs the list and answers
// 0xDCD10001 (the task manager's "resume", MusyX's dspResumeCallback). The list mixes 160 samples (32 kHz) per
// studio through nine buses (main/aux A/aux B x L/R/S) from voice parameter blocks (_PB) in main memory, hands aux
// buffers to the CPU's effects, and writes the final stereo frame into the AI DMA buffer.
//
// Command and structure layouts follow the MusyX decomp (MIT: hw_dspctrl.c, voice.h); the DSP-side behaviour is
// reimplemented from the AX model: ARAM sample fetch (ADPCM/PCM8/PCM16 with loops), 4-tap polyphase resampling, a
// per-sample volume envelope and mix ramps, per-subframe parameter updates and depop values.
//
// This version is gminustwo's (red_two/src/runtime/hw/musyx_dsp.cpp) made for four small cores. The lists run beside
// the game, on a thread of their own, as they did on the console: the driver takes the answer as an interrupt and
// never looks at what a running list works on. A voice is decoded and mixed for all five subframes at once unless the
// driver changes it between them. The parts for 5.1 and 7.1 output are left out: the device has two speakers.
#include "hw/musyx_dsp.h"

#include <arm_neon.h>
#include <pthread.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <thread>

#include "runtime.h"

namespace rt {
namespace {

constexpr double kPi = 3.14159265358979323846;
constexpr int kN = 160;   // samples per frame (5 ms at 32 kHz)
constexpr int kSub = 32;  // samples per subframe (5 subframes)

// PB word indices (voice.h, MusyX <= 2.0.0: 0xBC bytes)
enum : int {
    PB_NEXT_HI = 0, PB_NEXT_LO = 1, PB_SRC_SELECT = 4, PB_COEF_SELECT = 5, PB_MIXER_CTRL = 6, PB_STATE = 7,
    PB_LOOP_TYPE = 8,
    PB_VL = 9, PB_DL = 10, PB_VR = 11, PB_DR = 12, PB_VAL = 13, PB_DAL = 14, PB_VAR = 15, PB_DAR = 16,
    PB_VBL = 17, PB_DBL = 18, PB_VBR = 19, PB_DBR = 20, PB_VBS = 21, PB_DBS = 22, PB_VS = 23, PB_DS = 24,
    PB_VAS = 25, PB_DAS = 26,
    PB_UPD_NUM = 34, PB_UPD_HI = 39, PB_UPD_LO = 40,
    PB_DPOP_L = 41, PB_DPOP_AL = 42, PB_DPOP_BL = 43, PB_DPOP_R = 44, PB_DPOP_AR = 45, PB_DPOP_BR = 46,
    PB_DPOP_S = 47, PB_DPOP_AS = 48, PB_DPOP_BS = 49,
    PB_VE_VOL = 50, PB_VE_DELTA = 51,
    PB_LOOP_FLAG = 55, PB_FORMAT = 56, PB_LOOP_HI = 57, PB_LOOP_LO = 58, PB_END_HI = 59, PB_END_LO = 60,
    PB_CUR_HI = 61, PB_CUR_LO = 62,
    PB_COEFS = 63, PB_GAIN = 79, PB_PS = 80, PB_YN1 = 81, PB_YN2 = 82,
    PB_RATIO_HI = 83, PB_RATIO_LO = 84, PB_FRAC = 85, PB_LAST = 86,
    PB_LOOP_PS = 90, PB_LOOP_YN1 = 91, PB_LOOP_YN2 = 92, PB_STREAM_LOOPS = 93,
    PB_WORDS = 94,
};

// buses: main L/R/S, aux A L/R/S, aux B L/R/S
enum { L = 0, R = 1, S = 2 };
alignas(64) s32 s_main[3][kN], s_auxA[3][kN], s_auxB[3][kN];
alignas(64) s32 s_out[3][kN];  // final mix of the master studios
alignas(16) s16 s_poly[128][4];
u64 s_lists = 0, s_voices = 0;

constexpr u32 kAramMask = 0x00FFFFFF;

u8* mem(u32 a, u32 len) { return physPtr(a & 0x01FFFFFF, len); }
u16 be16(const u8* p) { return u16(p[0] << 8 | p[1]); }
u32 be32(const u8* p) { return u32(be16(p)) << 16 | be16(p + 2); }
s16 clamp16(s64 v) { return s16(v < -32768 ? -32768 : v > 32767 ? 32767 : v); }

void initPolyphase() {
    // 4 taps around the interpolation point (between taps 1 and 2), 128 phases: a windowed
    // sinc normalised to unity gain. The DSP's own tables live in its coefficient ROM.
    // (Their magnitudes add up to less than 1.4, so four products fit 32 bits.)
    for (int p = 0; p < 128; p++) {
        const double f = p / 128.0;
        double w[4], sum = 0;
        for (int k = 0; k < 4; k++) {
            const double x = (k - 1) - f;
            const double sinc = std::fabs(x) < 1e-9 ? 1.0 : std::sin(kPi * x) / (kPi * x);
            const double win = std::fabs(x) < 2 ? std::cos(kPi * x / 4.0) : 0.0;
            w[k] = sinc * win;
            sum += w[k];
        }
        int acc = 0;
        for (int k = 0; k < 3; k++) {
            s_poly[p][k] = s16(std::lround(w[k] / sum * 32767.0));
            acc += s_poly[p][k];
        }
        s_poly[p][3] = s16(32767 - acc);
    }
}

// --- voices ---------------------------------------------------------------------------
struct Voice {
    u16 w[PB_WORDS];
    // (the last eight words overlap the vector before them)
    void load(const u8* p) {
        for (int i = 0; i < PB_WORDS - 8; i += 8) vst1q_u16(w + i, vreinterpretq_u16_u8(vrev16q_u8(vld1q_u8(p + 2 * i))));
        vst1q_u16(w + PB_WORDS - 8, vreinterpretq_u16_u8(vrev16q_u8(vld1q_u8(p + 2 * (PB_WORDS - 8)))));
    }
    void save(u8* p) const {
        for (int i = 0; i < PB_WORDS - 8; i += 8) vst1q_u8(p + 2 * i, vrev16q_u8(vreinterpretq_u8_u16(vld1q_u16(w + i))));
        vst1q_u8(p + 2 * (PB_WORDS - 8), vrev16q_u8(vreinterpretq_u8_u16(vld1q_u16(w + PB_WORDS - 8))));
    }
    u32 cur() const { return u32(w[PB_CUR_HI]) << 16 | w[PB_CUR_LO]; }
    void setCur(u32 a) { w[PB_CUR_HI] = u16(a >> 16); w[PB_CUR_LO] = u16(a); }
    u32 end() const { return u32(w[PB_END_HI]) << 16 | w[PB_END_LO]; }
    u32 loop() const { return u32(w[PB_LOOP_HI]) << 16 | w[PB_LOOP_LO]; }
    u32 rate() const { return w[PB_SRC_SELECT] == 2 ? 0x10000u : u32(w[PB_RATIO_HI]) << 16 | w[PB_RATIO_LO]; }
};

// One sample from ARAM through the accelerator, advancing (and looping) the address.
s16 fetch(Voice& v) {
    const u8* ar = aramBase();
    u32 a = v.cur();
    s32 val = 0;
    switch (v.w[PB_FORMAT]) {
    case 0x00: {  // ADPCM: nibble addresses, 8-byte frames (header byte + 14 nibbles)
        if ((a & 15) == 0) {
            v.w[PB_PS] = ar[(a >> 1) & kAramMask];
            a += 2;
        }
        const u8 byte = ar[(a >> 1) & kAramMask];
        int nib = (a & 1) ? (byte & 15) : (byte >> 4);
        if (nib >= 8) nib -= 16;
        const u16 ps = v.w[PB_PS];
        const int scale = 1 << (ps & 15), ci = (ps >> 4) & 7;
        const s32 c1 = s16(v.w[PB_COEFS + ci * 2]), c2 = s16(v.w[PB_COEFS + ci * 2 + 1]);
        const s32 yn1 = s16(v.w[PB_YN1]), yn2 = s16(v.w[PB_YN2]);
        s64 x = (s64(nib * scale) << 11) + s64(c1) * yn1 + s64(c2) * yn2;
        val = clamp16((x + 1024) >> 11);
        v.w[PB_YN2] = v.w[PB_YN1];
        v.w[PB_YN1] = u16(val);
        break;
    }
    case 0x0A:  // PCM16: sample addresses
        val = clamp16((s64(s16(be16(ar + ((a * 2) & kAramMask)))) * v.w[PB_GAIN]) >> 11);
        break;
    case 0x19:  // PCM8: byte addresses
        val = clamp16(s64(s8(ar[a & kAramMask])) * v.w[PB_GAIN]);
        break;
    default:
        break;
    }
    if (a == v.end()) {
        a = v.loop();
        if (v.w[PB_FORMAT] == 0) {
            if (v.w[PB_LOOP_FLAG]) {
                v.w[PB_PS] = v.w[PB_LOOP_PS];
                if (v.w[PB_LOOP_TYPE] == 0) {  // a sample loop restarts its decoder history
                    v.w[PB_YN1] = v.w[PB_LOOP_YN1];
                    v.w[PB_YN2] = v.w[PB_LOOP_YN2];
                }
            } else {  // one-shot: on into ARAM's zero buffer
                v.w[PB_PS] = 0;
                v.w[PB_YN1] = v.w[PB_YN2] = 0;
            }
        }
        if (v.w[PB_LOOP_FLAG]) v.w[PB_STREAM_LOOPS]++;
    } else {
        a++;
    }
    v.setCur(a);
    return s16(val);
}

constexpr u32 kMostSteps = 4;   // source samples per output sample that decode() has room for

// `count` samples of ADPCM, the usual case: what fetch() would give one by one.
void decode(Voice& v, s16* out, unsigned count) {
    const u8* const ar = aramBase();
    u32 a = v.cur();
    const u32 end = v.end();
    u16 code = v.w[PB_PS];
    s32 yn1 = s16(v.w[PB_YN1]), yn2 = s16(v.w[PB_YN2]), scale, c1, c2;
    const auto change = [&] {
        scale = 2048 << (code & 15);
        const unsigned i = PB_COEFS + ((code >> 3) & 14);
        c1 = s16(v.w[i]), c2 = s16(v.w[i + 1]);
    };
    const auto sample = [&](s32 nibble) {
        const s64 sum = s64(nibble) * scale + s64(c1) * yn1 + s64(c2) * yn2;
        yn2 = yn1;
        yn1 = clamp16((sum + 1024) >> 11);
        return s16(yn1);
    };
    change();
    for (unsigned j = 0; j < count;) {
        if (!(a & 15)) {
            code = ar[(a >> 1) & kAramMask];
            a += 2;
            change();
        }
        // A frame's seven bytes follow each other, in the last frame of ARAM too. Near the end, one by one.
        if ((a & 15) == 2 && count - j >= 14 && u32(end - a) >= 14) {
            const u8* p = ar + ((a >> 1) & kAramMask);
#pragma clang loop unroll(full)
            for (unsigned k = 0; k < 7; ++k) {
                const s32 pair = s8(p[k]);
                out[j + 2 * k] = sample(pair >> 4);
                out[j + 2 * k + 1] = sample(s32(u32(pair) << 28) >> 28);
            }
            a += 14, j += 14;
            continue;
        }
        const s32 pair = s8(ar[(a >> 1) & kAramMask]);
        out[j++] = sample(a & 1 ? s32(u32(pair) << 28) >> 28 : pair >> 4);
        if (a != end) {
            ++a;
            continue;
        }
        a = v.loop();
        if (v.w[PB_LOOP_FLAG]) {
            code = v.w[PB_LOOP_PS];
            if (!v.w[PB_LOOP_TYPE]) yn1 = s16(v.w[PB_LOOP_YN1]), yn2 = s16(v.w[PB_LOOP_YN2]);
            ++v.w[PB_STREAM_LOOPS];
        } else {
            code = 0, yn1 = yn2 = 0;
        }
        change();
    }
    v.setCur(a);
    v.w[PB_PS] = code, v.w[PB_YN1] = u16(yn1), v.w[PB_YN2] = u16(yn2);
}

// n resampled samples (a multiple of four)
void resample(Voice& v, s32* out, int n) {
    const u16 sel = v.w[PB_SRC_SELECT];
    const u32 rate = v.rate();
    u32 frac = v.w[PB_FRAC];
    if (rate > kMostSteps << 16) {
        s16 h[4];
        for (int k = 0; k < 4; k++) h[k] = s16(v.w[PB_LAST + k]);
        for (int i = 0; i < n; i++) {
            for (frac += rate; frac >= 0x10000; frac -= 0x10000) {
                h[0] = h[1], h[1] = h[2], h[2] = h[3];
                h[3] = fetch(v);
            }
            if (sel == 0) {
                const s16* c = s_poly[(frac & 0xFFFF) >> 9];
                out[i] = clamp16((s64(h[0]) * c[0] + s64(h[1]) * c[1] + s64(h[2]) * c[2] + s64(h[3]) * c[3]) >> 15);
            } else if (sel == 1) {
                out[i] = h[1] + s32((s64(h[2] - h[1]) * s64(frac & 0xFFFF)) >> 16);
            } else {
                out[i] = h[3];
            }
        }
        v.w[PB_FRAC] = u16(frac);
        for (int k = 0; k < 4; k++) v.w[PB_LAST + k] = u16(h[k]);
        return;
    }
    // the last four samples and the new ones in a row: every output sample is made of four neighbours
    alignas(16) s16 row[4 + kN * kMostSteps + 8];
    const unsigned count = (frac + rate * u32(n)) >> 16;
    memcpy(row, v.w + PB_LAST, 8);
    if (v.w[PB_FORMAT] == 0) decode(v, row + 4, count);
    else
        for (unsigned j = 0; j < count; ++j) row[4 + j] = fetch(v);
    if (sel == 0 && rate == 0x10000) {
        const int16x4_t c = vld1_s16(s_poly[frac >> 9]);
        for (int j = 0; j < n; j += 4) {
            const s16* h = row + j + 1;
            int32x4_t z = vmull_lane_s16(vld1_s16(h), c, 0);
            z = vmlal_lane_s16(z, vld1_s16(h + 1), c, 1);
            z = vmlal_lane_s16(z, vld1_s16(h + 2), c, 2);
            z = vmlal_lane_s16(z, vld1_s16(h + 3), c, 3);
            vst1q_s32(out + j, vmovl_s16(vqshrn_n_s32(z, 15)));
        }
    } else if (sel == 0) {
        const auto one = [&] {
            frac += rate;
            return vmull_s16(vld1_s16(row + (frac >> 16)), vld1_s16(s_poly[(frac >> 9) & 127]));
        };
        for (int j = 0; j < n; j += 4) {
            const int32x4_t a = one(), b = one(), c = one(), d = one();
            vst1q_s32(out + j, vmovl_s16(vqshrn_n_s32(vpaddq_s32(vpaddq_s32(a, b), vpaddq_s32(c, d)), 15)));
        }
    } else {
        for (int j = 0; j < n; ++j) {
            frac += rate;
            const s16* h = row + (frac >> 16);
            out[j] = sel == 1 ? h[1] + s32((s64(h[2] - h[1]) * s64(frac & 0xFFFF)) >> 16) : h[3];
        }
    }
    memcpy(v.w + PB_LAST, row + count, 8);
    v.w[PB_FRAC] = u16(frac);
}

// The envelope: 16-bit samples times a volume of up to 2 (0x8000 is 1), which a ramp changes with every sample.
// Returns the volume after `n` samples (whole subframes: the volume is kept in range at the end of each).
s32 envelope(s32* smp, int n, s32 vol, s32 delta) {
    if (!delta) {
        for (int j = 0; j < n; j += 4) vst1q_s32(smp + j, vshrq_n_s32(vmulq_n_s32(vld1q_s32(smp + j), vol), 15));
        return vol;
    }
    const int32x4_t most = vdupq_n_s32(65535), none = vdupq_n_s32(0), step = vdupq_n_s32(4 * delta);
    for (int f = 0; f < n; f += kSub) {
        int32x4_t at = vmlaq_n_s32(vdupq_n_s32(vol), int32x4_t{0, 1, 2, 3}, delta);
        for (int j = f; j < f + kSub; j += 4) {
            vst1q_s32(smp + j, vshrq_n_s32(vmulq_s32(vld1q_s32(smp + j), vmaxq_s32(none, vminq_s32(at, most))), 15));
            at = vaddq_s32(at, step);
        }
        vol = std::clamp(vol + delta * kSub, 0, 65535);
    }
    return vol;
}

// Samples times a volume onto a bus. (They have 17 bits now: the volume's whole part is added apart.)
s32 mix(const s32* smp, s32* bus, int n, s32 vol, s32 delta) {
    if (!delta) {
        const s32 part = vol & 32767;
        if (vol > 32767)
            for (int j = 0; j < n; j += 4) {
                const int32x4_t x = vld1q_s32(smp + j);
                vst1q_s32(bus + j, vaddq_s32(vsraq_n_s32(vld1q_s32(bus + j), vmulq_n_s32(x, part), 15), x));
            }
        else
            for (int j = 0; j < n; j += 4) vst1q_s32(bus + j, vsraq_n_s32(vld1q_s32(bus + j), vmulq_n_s32(vld1q_s32(smp + j), part), 15));
        return vol;
    }
    const int32x4_t most = vdupq_n_s32(65535), none = vdupq_n_s32(0), step = vdupq_n_s32(4 * delta), portion = vdupq_n_s32(32767);
    for (int f = 0; f < n; f += kSub) {
        int32x4_t at = vmlaq_n_s32(vdupq_n_s32(vol), int32x4_t{0, 1, 2, 3}, delta);
        for (int j = f; j < f + kSub; j += 4) {
            const int32x4_t x = vld1q_s32(smp + j), v = vmaxq_s32(none, vminq_s32(at, most));
            const int32x4_t whole = vandq_s32(x, vreinterpretq_s32_u32(vcgtq_s32(v, portion)));
            vst1q_s32(bus + j, vaddq_s32(vsraq_n_s32(vld1q_s32(bus + j), vmulq_s32(x, vandq_s32(v, portion)), 15), whole));
            at = vaddq_s32(at, step);
        }
        vol = std::clamp(vol + delta * kSub, 0, 65535);
    }
    return vol;
}

void processVoice(u32 pbAddr) {
    u8* p = mem(pbAddr, PB_WORDS * 2);
    if (!p) return;
    Voice v;
    v.load(p);
    s_voices++;

    // which buses this voice feeds (mixerCtrl, MusyX <= 2.0.0; see HandleDepopVoice)
    const u16 mc = v.w[PB_MIXER_CTRL];
    const bool useS = mc & 4, useA = mc & 1, useB = mc & 0x12;
    static constexpr struct { u8 vol, delta, dpop; } bus[9] = {
        {PB_VL, PB_DL, PB_DPOP_L},    {PB_VR, PB_DR, PB_DPOP_R},    {PB_VS, PB_DS, PB_DPOP_S},
        {PB_VAL, PB_DAL, PB_DPOP_AL}, {PB_VAR, PB_DAR, PB_DPOP_AR}, {PB_VAS, PB_DAS, PB_DPOP_AS},
        {PB_VBL, PB_DBL, PB_DPOP_BL}, {PB_VBR, PB_DBR, PB_DPOP_BR}, {PB_VBS, PB_DBS, PB_DPOP_BS},
    };
    s32* const dst[9] = {s_main[L], s_main[R], s_main[S], s_auxA[L], s_auxA[R], s_auxA[S], s_auxB[L], s_auxB[R], s_auxB[S]};
    const bool enabled[9] = {true, true, useS, useA, useA, useA && (mc & 0x14), useB, useB, useB && useS};

    u32 upd = u32(v.w[PB_UPD_HI]) << 16 | v.w[PB_UPD_LO];
    s32 last = 0;
    alignas(16) s32 smp[kN];
    for (int sf = 0; sf < 5;) {
        // parameter updates take effect at the start of their subframe
        for (u16 n = v.w[PB_UPD_NUM + sf]; n; n--) {
            const u8* e = mem(upd, 4);
            upd += 4;
            if (!e) break;
            const u16 off = be16(e), val = be16(e + 2);
            if (off < PB_WORDS) v.w[off] = val;
        }
        // as many subframes as nothing changes in
        int to = sf + 1;
        while (to < 5 && !v.w[PB_UPD_NUM + to]) ++to;
        if (v.w[PB_STATE] == 1) {
            const int at = sf * kSub, n = (to - sf) * kSub;
            resample(v, smp, n);
            v.w[PB_VE_VOL] = u16(envelope(smp, n, v.w[PB_VE_VOL], s16(v.w[PB_VE_DELTA])));
            last = smp[n - 1];
            for (int b = 0; b < 9; b++) {
                const s32 vol = v.w[bus[b].vol], delta = s16(v.w[bus[b].delta]);
                if (enabled[b] && (vol || delta)) v.w[bus[b].vol] = u16(mix(smp, dst[b] + at, n, vol, delta));
            }
        }
        sf = to;
    }
    // depop: what each bus last received from this voice (faded out by the CPU on stop)
    for (int b = 0; b < 9; b++) v.w[bus[b].dpop] = u16(enabled[b] ? clamp16((s64(last) * v.w[bus[b].vol]) >> 15) : 0);
    v.save(p);
    watchHost(pbAddr, PB_WORDS * 2, "DSP PB write-back");
}

// --- buffers in main memory: L[160], R[160], S[160] of big-endian s32 -------------------
int32x4_t wide(const u8* p) { return vreinterpretq_s32_u8(vrev32q_u8(vld1q_u8(p))); }
void wide(u8* p, int32x4_t v) { vst1q_u8(p, vrev32q_u8(vreinterpretq_u8_s32(v))); }

void addFrom(u32 addr, s32* dst, int n) {
    if (const u8* p = mem(addr, u32(n) * 4))
        for (int i = 0; i < n; i += 4) vst1q_s32(dst + i, vaddq_s32(vld1q_s32(dst + i), wide(p + 4 * i)));
}
void copyTo(u32 addr, const s32* src, int n) {
    if (u8* p = mem(addr, u32(n) * 4)) {
        for (int i = 0; i < n; i += 4) wide(p + 4 * i, vld1q_s32(src + i));
        watchHost(addr, u32(n) * 4, "DSP buffer upload");
    }
}
void addScaled(const u8* p, s32* dst, int n, s32 vol) {
    if (vol)
        for (int i = 0; i < n; i += 4) {
            const int32x4_t x = wide(p + 4 * i);
            const int32x2_t lo = vshrn_n_s64(vmull_n_s32(vget_low_s32(x), vol), 15), hi = vshrn_n_s64(vmull_n_s32(vget_high_s32(x), vol), 15);
            vst1q_s32(dst + i, vaddq_s32(vld1q_s32(dst + i), vcombine_s32(lo, hi)));
        }
}

void runList(u32 addr) {
    s_lists++;
    for (int guard = 0; guard < 100000; guard++) {
        const u8* p = mem(addr, 16);
        if (!p) return;
        const u16 cmd = be16(p);
        const auto arg = [&](int i) { return be16(p + 2 + 2 * i); };
        const auto arg32 = [&](int i) { return be32(p + 2 + 2 * i); };
        switch (cmd) {
        case 0: {  // SETUP: the studio's buses start from its depop ramps
            const u8* spb = mem(arg32(0), 0x36);
            s32* dst[9] = {s_main[L], s_main[R], s_main[S], s_auxA[L], s_auxA[R], s_auxA[S], s_auxB[L], s_auxB[R], s_auxB[S]};
            for (int b = 0; b < 9; b++) {
                const s32 start = spb ? s32(be32(spb + b * 6)) : 0, delta = spb ? s16(be16(spb + b * 6 + 4)) : 0;
                int32x4_t at = vmlaq_n_s32(vdupq_n_s32(start), int32x4_t{0, 1, 2, 3}, delta);
                for (int i = 0; i < kN; i += 4, at = vaddq_s32(at, vdupq_n_s32(4 * delta))) vst1q_s32(dst[b] + i, at);
            }
            addr += 2 * 3;
            break;
        }
        case 1:  // DL_AND_VOL_MIX: another studio's output into main / aux A / aux B
            if (const u8* src = mem(arg32(0), 3 * kN * 4)) {
                addScaled(src, s_main[0], 3 * kN, arg(2));
                addScaled(src, s_auxA[0], 3 * kN, arg(3));
                addScaled(src, s_auxB[0], 3 * kN, arg(4));
            }
            addr += 2 * 6;
            break;
        case 2: {  // PB_ADDR + PROCESS: the voice list
            u32 pb = arg32(0);
            addr += 2 * 3;
            const u8* q = mem(addr, 2);
            if (q && be16(q) == 3) addr += 2;
            for (int n = 0; pb && n < 256; n++) {
                const u8* h = mem(pb, 4);
                if (!h) break;
                const u32 next = be32(h);
                if (const u8* soon = next ? mem(next, PB_WORDS * 2) : nullptr)
                    for (int i = 0; i < PB_WORDS * 2; i += 64) __builtin_prefetch(soon + i, 1);
                processVoice(pb);
                pb = next;
            }
            break;
        }
        case 3:  // PROCESS without PB_ADDR: nothing to do
            addr += 2;
            break;
        case 4:  // MIX_AUXA: aux A out to the CPU's effect, its processed return into main
        case 5:  // MIX_AUXB
            copyTo(arg32(0), (cmd == 4 ? s_auxA : s_auxB)[0], 3 * kN);
            addFrom(arg32(2), s_main[0], 3 * kN);
            addr += 2 * 5;
            break;
        case 16:  // MIX_AUXB_LR (DPL2 studios): the rear on aux B L/R, encoded into main L/R
            // Up: aux B L/R (two channels). Down: what went up the frame before (the game leaves
            // it alone), rear left into L, rear right inverted into R (as Dolphin's AX HLE, which
            // matches the ucode; this was added like an effect return before: in phase, so a
            // Pro Logic decoder put the rear in the front - issue #15).
            copyTo(arg32(0), s_auxB[0], 2 * kN);
            if (const u8* q = mem(arg32(2), 2 * kN * 4))
                for (int i = 0; i < kN; i += 4) {
                    vst1q_s32(s_main[L] + i, vaddq_s32(vld1q_s32(s_main[L] + i), wide(q + 4 * i)));
                    vst1q_s32(s_main[R] + i, vsubq_s32(vld1q_s32(s_main[R] + i), wide(q + 4 * (kN + i))));
                }
            addr += 2 * 5;
            break;
        case 6:  // UPLOAD_LRS: the studio's main buses to main memory
            copyTo(arg32(0), s_main[0], 3 * kN);
            addr += 2 * 3;
            break;
        case 17: {  // SET_OPPOSITE_LR: the final mix starts with last frame's surround folded in
            // (OUTPUT uploads S there): -S into L, +S into R (Dolphin's AX HLE)
            const u8* q = mem(arg32(0), kN * 4);
            for (int i = 0; i < kN; i += 4) {
                const int32x4_t x = q ? wide(q + 4 * i) : vdupq_n_s32(0);
                vst1q_s32(s_out[L] + i, vnegq_s32(x));
                vst1q_s32(s_out[R] + i, x);
            }
            memset(s_out[S], 0, sizeof s_out[S]);
            addr += 2 * 3;
            break;
        }
        case 9:  // MIX_AUXB_NOWRITE: a master studio's uploaded output into the final mix
            addFrom(arg32(0), s_out[0], 3 * kN);
            addr += 2 * 3;
            break;
        case 14: {  // OUTPUT: S up for the next frame's fold, 16-bit stereo to the AI buffer
            copyTo(arg32(0), s_out[S], kN);
            const u32 lr = arg32(2);
            if (u8* d = mem(lr, kN * 4))
                for (int i = 0; i < kN; i += 4) {
                    const int16x4x2_t pairs = vzip_s16(vqmovn_s32(vld1q_s32(s_out[L] + i)), vqmovn_s32(vld1q_s32(s_out[R] + i)));
                    vst1q_u8(d + 4 * i, vrev16q_u8(vreinterpretq_u8_s16(vcombine_s16(pairs.val[0], pairs.val[1]))));
                }
            watchHost(lr, kN * 4, "DSP output");
            aiTraceEvent('M', lr);
            addr += 2 * 5;
            break;
        }
        case 15:  // END
            return;
        case 13:  // MORE: the list continues at another address
            addr = arg32(0);
            break;
        case 18:  // compressor (MusyX >= 2.0.1)
            addr += 2 * 5;
            break;
        default: {
            static int warned = 0;
            if (warned++ < 8) logf("dsp", "MusyX: unknown command %u at %08X", cmd, addr);
            return;
        }
        }
    }
}

// --- the thread -------------------------------------------------------------------------
// (The driver sends a list when the one before it has been answered, so there is one at a time.)
std::atomic<u32> s_list{0};   // the one to run, or 0
std::atomic<bool> s_answer{false};
bool s_beside = false;

void soundThread() {
    pthread_setname_np(pthread_self(), "sound");
    for (;;) {
        s_list.wait(0, std::memory_order_acquire);
        runList(s_list.load(std::memory_order_acquire));
        s_answer.store(true, std::memory_order_release);
        schedule(EV_DSP, 1);   // (before the list counts as done: who waits for it may take or drop the answer)
        s_list.store(0, std::memory_order_release);
        s_list.notify_all();
    }
}

u32 s_pendingFirstSize = 0;
bool s_expectList = false;

}  // namespace

void musyxSettle() {
    for (u32 list; (list = s_list.load(std::memory_order_acquire));) s_list.wait(list, std::memory_order_acquire);
}

void musyxForget() {   // the chip was reset
    musyxSettle();
    s_answer.store(false, std::memory_order_relaxed);
}

bool musyxDspMail(u32 mail, u32& reply) {
    static const bool init = [] {
        initPolyphase();
        const char* v = getenv("RL_SOUND_THREAD");   // 0: the lists run where the game sends them
        s_beside = !v || atoi(v);
        if (s_beside) std::thread(soundThread).detach();
        return true;
    }();
    (void)init;
    if (s_expectList) {
        s_expectList = false;
#ifdef RL_DSP_DUMP   // (for tools/tests/dsp_test.cpp: the memory a list starts from)
        static unsigned lists = 0;
        static const unsigned wanted = getenv("RL_DSP_DUMP") ? unsigned(atoi(getenv("RL_DSP_DUMP"))) : 0;
        if (++lists == wanted) {
            musyxSettle();
            if (FILE* f = fopen("dsp.bin", "wb")) fwrite(&mail, 4, 1, f), fwrite(physPtr(0, 0x1800000), 1, 0x1800000, f), fwrite(aramBase(), 1, 0x1000000, f), fclose(f);
        }
#endif
        if (s_beside) {
            musyxSettle();
            s_list.store(mail, std::memory_order_release);
            s_list.notify_one();
            return false;   // (musyxAnswer)
        }
        runList(mail);
        s_answer = true;
        return musyxAnswer(reply);
    }
    if ((mail >> 16) == 0xBABE) {
        s_pendingFirstSize = mail & 0xFFFF;
        s_expectList = true;
    }
    return false;
}

bool musyxAnswer(u32& reply) {
    reply = 0xDCD10001;  // done with this frame: the task manager calls MusyX's resume callback
    return s_answer.exchange(false, std::memory_order_acquire);
}

const s16* musyxDiscreteBlock(const u8*, u32) { return nullptr; }

std::string musyxDspStats() {
    char b[96];
    snprintf(b, sizeof b, "%llu lists, %llu voice frames", (unsigned long long)s_lists, (unsigned long long)s_voices);
    s_lists = s_voices = 0;
    return b;
}

}  // namespace rt

// --- save states ----------------------------------------------------------------------------
#include "savestate.h"
namespace rt {
void musyxSaveState(state::Writer& w) {
    musyxSettle();
    w.section("MUSY");
    w.pod(s_pendingFirstSize);
    w.pod(s_expectList);
    w.pod(s_answer.load(std::memory_order_acquire));
}
void musyxLoadState(state::Reader& r) {
    musyxSettle();
    r.section("MUSY");
    r.pod(s_pendingFirstSize);
    r.pod(s_expectList);
    s_answer.store(r.get<bool>(), std::memory_order_release);
    if (s_answer) schedule(EV_DSP, 1);
}
}  // namespace rt
