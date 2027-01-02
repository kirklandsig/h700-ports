// Two functions that the game calls all the time: a point through a matrix (0x7FC8F9F0) and the product of two matrices
// (0x7FC90610). The console's instructions take two numbers at a time and their translation one; here it is four. The same
// products are added in the same order, so every bit comes out alike, in the registers and on the stack too
// (tools/tests/pair_test.cpp compares them). What lies outside the main memory, and numbers so large that a sum could overflow,
// go to the original.
#include <arm_neon.h>

#include <cstring>

#include "../red_two/src/runtime/ctx.h"
#include "../red_two/src/runtime/runtime.h"

namespace rt {
namespace {

constexpr u32 kLast = 0x80098D10;   // 0 and 1, the end of the fourth row, which these matrices leave out

float32x4_t four(u32 a) { return vreinterpretq_f32_u8(vrev32q_u8(vld1q_u8(g_base + a))); }
float number(u32 a) {
    u32 v;
    memcpy(&v, g_base + a, 4);
    return __builtin_bit_cast(float, __builtin_bswap32(v));
}
float32x2_t two(u32 a) { return vreinterpret_f32_u8(vrev32_u8(vld1_u8(g_base + a))); }
void put(u32 a, float32x4_t v) { vst1q_u8(g_base + a, vrev32q_u8(vreinterpretq_u8_f32(v))); }
void put(u32 a, float32x2_t v) { vst1_u8(g_base + a, vrev32_u8(vreinterpret_u8_f32(v))); }
void put(u32 a, u32 v) {
    v = __builtin_bswap32(v);
    memcpy(g_base + a, &v, 4);
}
void put(u32 a, double v) {
    const u64 bits = __builtin_bswap64(__builtin_bit_cast(u64, v));
    memcpy(g_base + a, &bits, 8);
}

bool main_memory(u32 a, u32 size) { return a - 0x80000000u <= 0x02000000u - size; }
bool apart(u32 a, u32 size, u32 b, u32 other) { return a + size <= b || b + other <= a; }

// The magnitudes, as bits: those of larger numbers are larger, those of infinities and NaNs the largest.
uint32x4_t magnitude(float32x4_t v) { return vreinterpretq_u32_f32(vabsq_f32(v)); }
uint32x4_t most(float32x4_t a, float32x4_t b, float32x4_t c) { return vmaxq_u32(magnitude(a), vmaxq_u32(magnitude(b), magnitude(c))); }
bool moderate(uint32x4_t magnitudes) { return vmaxvq_u32(magnitudes) < 0x57000000u; }   // 2^47

// One row of the product: x, y and z are the other matrix's rows.
float32x4_t row(float32x4_t left, float32x4_t x, float32x4_t y, float32x4_t z, float32x2_t last) {
    float32x4_t v = vmulq_laneq_f32(x, left, 0);
    v = vfmaq_laneq_f32(v, y, left, 1);
    v = vfmaq_laneq_f32(v, z, left, 2);
    return vcombine_f32(vget_low_f32(v), vfma_laneq_f32(vget_high_f32(v), last, left, 3));
}

}  // namespace

namespace GSWE64 {
void f_7FC8F9F0(Ctx& c) {
    const u32 to = c.r[3], matrix = c.r[4], point = c.r[5];
    if (!main_memory(to, 12) || !main_memory(matrix, 48) || !main_memory(point, 12)) return lookupOrig(0x7FC8F9F0)(c);
    const float32x4_t a = four(matrix), b = four(matrix + 16), d = four(matrix + 32);
    const float32x2_t xy = two(point), z1 = {number(point + 8), 1};
    if (!moderate(vmaxq_u32(most(a, b, d), magnitude(vcombine_f32(xy, z1))))) return lookupOrig(0x7FC8F9F0)(c);
    const float32x4_t ab = vfmaq_f32(vmulq_f32(vcombine_f32(xy, xy), vcombine_f32(vget_low_f32(a), vget_low_f32(b))), vcombine_f32(z1, z1),
                                     vcombine_f32(vget_high_f32(a), vget_high_f32(b)));
    const float32x2_t last = vfma_f32(vmul_f32(xy, vget_low_f32(d)), z1, vget_high_f32(d));
    put(to, vpadd_f32(vget_low_f32(ab), vget_high_f32(ab)));
    put(to + 8, __builtin_bit_cast(u32, vpadds_f32(last)));
    c.f[1] = a[2], c.ps1[3] = b[3];
}

void f_7FC90610(Ctx& c) {
    const u32 to = c.r[3], left = c.r[4], right = c.r[5], stack = c.r[1] - 64;
    if (!main_memory(to, 48) || !main_memory(left, 48) || !main_memory(right, 48) || !main_memory(stack, 64) || !apart(stack, 64, to, 48) ||
        !apart(stack, 64, left, 48) || !apart(stack, 64, right, 48) || !apart(stack, 64, kLast, 8))
        return lookupOrig(0x7FC90610)(c);
    const float32x4_t a = four(left), b = four(left + 16), d = four(left + 32), x = four(right), y = four(right + 16), z = four(right + 32);
    const float32x2_t last = two(kLast);
    if (!moderate(vmaxq_u32(vmaxq_u32(most(a, b, d), most(x, y, z)), magnitude(vcombine_f32(last, last))))) return lookupOrig(0x7FC90610)(c);
    const float32x4_t u = row(a, x, y, z, last), v = row(b, x, y, z, last), w = row(d, x, y, z, last);
    put(stack, c.r[1]), put(stack + 8, c.f[14]), put(stack + 16, c.f[15]), put(stack + 40, c.f[31]);
    put(to, u), put(to + 16, v), put(to + 32, w);
    c.f[1] = a[2], c.ps1[14] = v[1], c.ps1[15] = v[3], c.ps1[31] = last[1];
}
}  // namespace GSWE64
}  // namespace rt
