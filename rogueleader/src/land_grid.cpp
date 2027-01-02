// The landscape around the camera (the game's 0x7FCC8CA4 with all it calls): square grids of points, each half as fine as the one
// inside it, kept in memory as records of seven bytes: height, normal, and what lies there. As the camera moves, the lines that
// come into view are worked out; where it jumps, as at a cut, that is every point of every grid, and the translated code took
// 65 ms for them: seven heights for each point, a normal, and the map's packed squares unpacked again and again.
// Here a height serves all the points around it, and squares stay unpacked for as long as an update lasts.
//
// RL_GRID_CHECK=1 runs both and compares every byte; RL_LAND=0 takes the original. tools/tests/grid_test.cpp does so with random maps.
#include <arm_neon.h>

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "../red_two/src/runtime/ctx.h"
#include "../red_two/src/runtime/runtime.h"

namespace rt {
namespace {

constexpr u32 kMap = 0x7FDF5E60;    // the landscape: its description's address at 4, the table of its lines of squares at 128
constexpr u32 kGrids = 0x7FDF6240;  // where the camera was, the number of the last grid, and from 16 on the grids
constexpr u32 kGrid = 28, kRecord = 7;

template<class T> T load(u32 a) {
    T v;
    memcpy(&v, g_base + a, sizeof v);
    return v;
}
u32 word(u32 a) { return __builtin_bswap32(load<u32>(a)); }
u32 half(u32 a) { return __builtin_bswap16(load<u16>(a)); }
float number(u32 a) { return __builtin_bit_cast(float, word(a)); }
void put(u32 a, u32 v) {
    v = __builtin_bswap32(v);
    memcpy(g_base + a, &v, 4);
}

// The map is made of squares of eight by eight units. A byte for each column of them and one for each row say how coarse the
// heights are there (the larger counts): 0, up to 127, or 128: off the map.
class Map {
public:
    explicit Map(u32 at) : columns_(g_base + at + 440 - 128), rows_(g_base + at + 792 - 128) {}
    u32 column(s32 x) const { return look(columns_, x); }
    u32 row(s32 y) const { return look(rows_, y); }
private:
    static u32 look(const u8* a, s32 v) {
        const u32 i = u32((v >> 3) + 128);
        return i < 480 ? a[i] : 128;
    }
    const u8 *columns_, *rows_;
};

// Heights: bytes for every point near the middle, and from there on for every 2nd, 4th, 8th or 16th, with straight lines between
// them.
class Heights {
public:
    Heights(u32 at, const Map& map)
        : map_(map), wide_(s32(half(at + 52))), high_(s32(half(at + 54))), left_(s32(half(at + 56) * 8)), top_(s32(half(at + 58) * 8)),
          across_(half(at + 48)), fine_(word(at + 144)) {
        for (u32 i = 0; i < 16; ++i) {
            const u32 b = at + 148 + i / 4 * 40, k = i % 4;
            coarse_[i] = {g_base[b + k] * 8, g_base[b + k + 4] * 8, half(b + k * 2 + 8), word(b + k * 4 + 24)};
        }
    }
    // n points beside each other. columns: Map::column of each.
    void line(s32 y, const s32* x, const u8* columns, s32 n, s8* to) const {
        const u32 row = map_.row(y);
        const s8* const fine = bytes(fine_ + u32(y - top_) * across_ - u32(left_));
        u32 now = ~0u, shift = 0, across = 0;
        s32 left = 0, last = 0, fy = 0;
        const s8* line = nullptr;
        for (s32 i = 0; i < n; ++i) {
            const u32 k = std::max<u32>(columns[i], row);
            if (!k) { to[i] = fine[x[i]]; continue; }
            if (k >= 128) [[unlikely]] { to[i] = s8(beyond(x[i], y)); continue; }
            if (k >> 3 != now) {
                now = k >> 3;
                const Coarse& c = coarse_[now];
                shift = (k >> 5) + 1, across = c.across, left = c.left, last = (1 << shift) - 1;
                fy = (((y - c.top) & last) << (8 - shift)) - 256;
                line = bytes(c.at + across * u32((y - c.top) >> shift));
            }
            const s32 at = x[i] - left, fx = at & last;
            const s8* const p = line + (at >> shift);
            to[i] = (fx | (fy + 256)) ? s8(between(p, across, fx << (8 - shift), fy)) : p[0];
        }
    }
private:
    struct Coarse { s32 left, top; u32 across, at; };
    static const s8* bytes(u32 a) { return reinterpret_cast<const s8*>(g_base) + s32(a - 0x80000000u) + 0x80000000ll; }
    static s32 between(const s8* p, u32 across, s32 fx, s32 fy) {
        const s32 v = p[across];
        return fx + fy > 0 ? v - (((v - p[across + 1]) * fx + (p[1] - p[across + 1]) * fy) >> 8) : v - (((p[0] - p[1]) * fx + (p[0] - v) * fy) >> 8);
    }
    // The map's edge goes on for ever.
    s32 beyond(s32 x, s32 y) const {
        const s32 column = std::min(std::max(x >> 3, 0), wide_ - 1), row = std::min(std::max(y >> 3, 0), high_ - 1);
        const u32 k = std::max(map_.column(column * 8), map_.row(row * 8));
        if (k >= 128) return -128;
        x = std::min(std::max(x, 0), wide_ * 8);
        y = std::min(std::max(y, 0), high_ * 8);
        if (!k) return *bytes(fine_ + u32(y - top_) * across_ + u32(x - left_));
        const Coarse& c = coarse_[k >> 3];
        const u32 shift = (k >> 5) + 1;
        const s32 last = (1 << shift) - 1;
        x -= c.left, y -= c.top;
        return between(bytes(c.at + c.across * u32(y >> shift) + u32(x >> shift)), c.across, (x & last) << (8 - shift), ((y & last) << (8 - shift)) - 256);
    }
    const Map& map_;
    s32 wide_, high_, left_, top_;
    u32 across_, fine_;
    Coarse coarse_[16];
};

// What lies on the squares: each has eight by eight fields, and a field a number of things in the square's list, and a mark.
class Squares {
public:
    explicit Squares(const Map& map) : map_(map), lines_(word(kMap + 128)) { for (auto& s : squares_) s.x = s.y = 1 << 30; }
    struct Fields { u8 *marks, *things, *first; };
    // n fields beside each other. Those off the map have a mark, but no first; are there any?
    enum Off : u8 { none, some, all };
    Off line(s32 y, const s32* x, const u8* columns, s32 n, const Fields& to) {
        const u32 row = map_.row(y);
        const s32 square_y = y >> 3;
        const u32 table = row < 128 ? word(lines_ + u32(square_y) * 4) : 0;
        Off off = none;
        const Square* packed = nullptr;
        s32 square_x = 1 << 30;
        u32 rows = 0;
        for (s32 i = 0; i < n; ++i) {
            const u32 k = std::max<u32>(columns[i], row);
            if (k >= 128) [[unlikely]] { to.marks[i] = 255, to.things[i] = to.first[i] = 0, off = row < 128 ? some : all; continue; }
            if (x[i] >> 3 != square_x) {
                square_x = x[i] >> 3;
                const u32 at = table + half(table + u32(square_x) * 2);
                rows = u32(g_base[at]) << 24 | u32(g_base[at + 1]) << 16;
                packed = rows & 0xAAAA0000u ? &square(square_x, square_y, at, rows) : nullptr;
            }
            const u32 shift = k ? (k >> 5) + 1 : 0, field_x = u32(x[i] >> shift) & 7, field_y = u32(y >> shift) & 7;
            if (!packed) {
                to.marks[i] = u8(-(rows >> (30 - field_y * 2) & 1)), to.things[i] = 0, to.first[i] = 2;
                continue;
            }
            const u8* const first = packed->first + field_y * 8 + field_x;
            to.marks[i] = u8(-(packed->marks[field_y] >> (7 - field_x) & 1)), to.things[i] = u8(first[1] - first[0]), to.first[i] = u8(first[0] + 2);
        }
        return off;
    }
private:
    struct Square { s32 x, y; u8 marks[8], first[72]; };
    const Square& square(s32 x, s32 y, u32 at, u32 rows) {
        Square& s = squares_[(u32(x) + (u32(y) * 0x9E3779B1u >> 26)) % kKept];
        if (s.x != x || s.y != y) unpack(s, x, y, at, rows);
        return s;
    }
    // Two bits for each row: nothing new in it, and all its marks; or that its fields are packed, from the place of these bits on
    // backwards: 1: no things, 01: one, 00 and four bits: two and more. The marks of those rows follow.
    __attribute__((noinline)) static void unpack(Square& s, s32 x, s32 y, u32 at, u32 rows) {
        const u8* next = g_base + at - 1;
        u32 packed = 0, bits = 0, have = 0, first = 0;
        u8* to = s.first;
        for (u32 row = 0; row < 8; ++row, rows <<= 2) {
            if (!(rows >> 31)) {
                s.marks[row] = rows >> 30 & 1 ? 255 : 0;
                const u32 two = first | first << 8, four = __builtin_bswap32(two | two << 16);
                memcpy(to, &four, 4), memcpy(to + 4, &four, 4);
                to += 8;
                continue;
            }
            packed |= 1u << row;
            for (u32 i = 0; i < 8; ++i) {
                *to++ = u8(first);
                while (have < 8) bits |= u32(*next--) << (24 - have), have += 8;
                const u32 n = bits >> 31 ? 1 : bits >> 30 ? 2 : 6;
                first += n == 6 ? (bits >> 26) + 2 : n - 1;
                bits <<= n, have -= n;
            }
        }
        *to = u8(first);
        next += have / 8;   // (bytes taken too early)
        for (; packed; packed &= packed - 1) s.marks[__builtin_ctz(packed)] = *next--;
        s.x = x, s.y = y;
    }
    static constexpr u32 kKept = 64;
    const Map& map_;
    const u32 lines_;
    Square squares_[kKept];
};

class Update {
public:
    static constexpr s32 kMost = 256;   // points along a grid
    explicit Update(const Ctx& c)
        : map_(word(kMap + 4)), heights_(word(kMap + 4), map_), squares_(map_), least_(number(c.r[2] - 23844)), one_(number(c.r[2] - 23888)),
          large_(number(c.r[2] - 22404)), round_(number(c.r[2] - 22408)) {
        const u32 at = word(kMap + 4);
        const float a = number(at + 36), b = number(at + 40), d = number(at + 44);
        slope_x_ = b * d, up_ = a * d, slope_y_ = a * b;
    }
    // Moves a grid's corner to x, y. right, down: which way the camera goes.
    void grid(u32 at, bool right, bool down, s32 x, s32 y) {
        shift_ = word(at), size_ = s32(word(at + 4)), left_ = s32(word(at + 8)), top_ = s32(word(at + 12));
        first_column_ = s32(word(at + 16)), first_row_ = s32(word(at + 20)), records_ = word(at + 24);
        rise_ = up_ * float(s32(6u << shift_));
        const s32 dx = std::abs(x - left_), dy = std::abs(y - top_), mid = size_ / 2 - 1;
        const s32 columns = std::min(dx, size_), rows = std::min(dy, size_), far_x = dx + mid, far_y = dy + mid;
        // The columns that came into view, from top to bottom, and of the rows what those left.
        fill(right ? far_x + 2 - columns : -far_x, down ? far_y + 2 - size_ : -far_y, columns, size_);
        fill(right ? far_x + 2 - size_ : columns - far_x, down ? far_y + 2 - rows : -far_y, size_ - columns, rows);
    }
private:
    static constexpr s32 kWide = kMost + 16;
    s32 place(s32 corner, s32 steps) const { return s32(u32(corner + steps) << shift_); }
    void fill(s32 column, s32 row, s32 wide, s32 high) {
        if (wide <= 0 || high <= 0) return;
        s32 x[kWide];
        u8 columns[kWide];
        for (s32 i = 0; i < wide + 2; ++i) x[i] = place(left_, column - 1 + i), columns[i] = u8(map_.column(x[i]));
        // Of heights three rows, of fields too, each from the row itself on: the one before it, or the two after it.
        s8 heights[3][kWide];
        u8 marks[3][kWide], things[3][kWide], first[3][kWide];
        Squares::Off off[3];
        const auto fields = [&](s32 i) { off[i % 3] = squares_.line(place(top_, row + i), x + 1, columns + 1, wide, {marks[i % 3], things[i % 3], first[i % 3]}); };
        for (s32 i = 0; i < 2; ++i) heights_.line(place(top_, row - 1 + i), x, columns, wide + 2, heights[i]), fields(i);
        for (s32 i = 0; i < high; ++i) {
            heights_.line(place(top_, row + 1 + i), x, columns, wide + 2, heights[(i + 2) % 3]);
            fields(i + 2);
            const s32 a = i % 3, b = (i + 1) % 3, d = (i + 2) % 3;
            u32 near[kWide], what[kWide];
            normals(heights[a] + 1, heights[b] + 1, heights[d] + 1, wide, near);
            for (s32 k = 0; k < wide; k += 8) {
                // What lies there, or if nothing does, on the point below it or the next.
                const uint8x8_t m = vld1_u8(marks[a] + k), t = vld1_u8(things[a] + k);
                const uint8x8_t nothing = vceqz_u8(vorr_u8(t, vorr_u8(vld1_u8(things[b] + k), vld1_u8(things[d] + k))));
                const uint16x8_t sum = vnegq_u16_(vaddq_u16(vaddl_u8(m, vld1_u8(marks[d] + k)), vshll_n_u8(vld1_u8(marks[b] + k), 1)));
                const uint8x8x2_t mt = vzip_u8(m, vbsl_u8(nothing, vshrn_n_u16(sum, 8), t));
                const uint8x8x2_t fz = vzip_u8(vbsl_u8(nothing, vmovn_u16(sum), vld1_u8(first[a] + k)), nothing);
                const uint16x4x2_t low = vzip_u16(vreinterpret_u16_u8(mt.val[0]), vreinterpret_u16_u8(fz.val[0])), high_ = vzip_u16(vreinterpret_u16_u8(mt.val[1]), vreinterpret_u16_u8(fz.val[1]));
                vst1_u16(reinterpret_cast<u16*>(what + k), low.val[0]), vst1_u16(reinterpret_cast<u16*>(what + k + 2), low.val[1]);
                vst1_u16(reinterpret_cast<u16*>(what + k + 4), high_.val[0]), vst1_u16(reinterpret_cast<u16*>(what + k + 6), high_.val[1]);
            }
            // Into the records: the grid wraps around.
            const u32 line = records_ + u32((first_row_ + (size_ << 16) + row + i) % size_) * u32(size_) * kRecord;
            u32 to = u32((first_column_ + (size_ << 16) + column) % size_);
            for (s32 k = 0; k < wide; ++k, to = to + 1 == u32(size_) ? 0 : to + 1) {
                u8* const p = g_base + line + to * kRecord;
                u32 w = what[k];
                if (off[a] && !(w >> 24) && (off[a] == Squares::all || columns[k + 1] >= 128)) w = (w & 0xFFFF) | u32(p[6]) << 16;
                memcpy(p, &near[k], 4);
                const u16 middle = u16(w);
                memcpy(p + 4, &middle, 2);
                p[6] = u8(w >> 16);
            }
        }
    }
    static uint16x8_t vnegq_u16_(uint16x8_t v) { return vreinterpretq_u16_s16(vnegq_s16(vreinterpretq_s16_u16(v))); }
    // Height and normal of n points, from the rows before, at and after them (each has one more at both ends).
    void normals(const s8* before, const s8* at, const s8* after, s32 n, u32* to) const {
        const float32x4_t rise = vdupq_n_f32(rise_), large = vdupq_n_f32(large_), round = vdupq_n_f32(round_), rise2 = vdupq_n_f32(rise_ * rise_);
        const float32x4_t low = vdupq_n_f32(0.0005f), high = vdupq_n_f32(0.9995f);
        for (s32 i = 0; i < n; i += 8) {
            const int8x8_t north = vld1_s8(before + i), north_east = vld1_s8(before + i + 1), west = vld1_s8(at + i - 1), east = vld1_s8(at + i + 1);
            const int8x8_t south_west = vld1_s8(after + i - 1), south = vld1_s8(after + i);
            const int16x8_t fall_x = vaddq_s16(vaddq_s16(vsubl_s8(south_west, south), vsubl_s8(north, north_east)), vshlq_n_s16(vsubl_s8(west, east), 1));
            const int16x8_t fall_y = vaddq_s16(vaddq_s16(vsubl_s8(north_east, east), vsubl_s8(west, south_west)), vshlq_n_s16(vsubl_s8(north, south), 1));
            int16x4_t nx[2], ny[2], nz[2];
            uint32x4_t doubt[2];
            for (int k = 0; k < 2; ++k) {
                const float32x4_t x = vmulq_n_f32(vcvtq_f32_s32(k ? vmovl_high_s16(fall_x) : vmovl_s16(vget_low_s16(fall_x))), slope_x_);
                const float32x4_t z = vmulq_n_f32(vcvtq_f32_s32(k ? vmovl_high_s16(fall_y) : vmovl_s16(vget_low_s16(fall_y))), slope_y_);
                const float32x4_t square = vfmaq_f32(vfmaq_f32(rise2, x, x), z, z);
                float32x4_t e = vrsqrteq_f32(square);
                e = vmulq_f32(e, vrsqrtsq_f32(vmulq_f32(square, e), e));
                e = vmulq_f32(e, vrsqrtsq_f32(vmulq_f32(square, e), e));
                uint32x4_t near = vcltq_f32(square, vdupq_n_f32(1e-8f));
                const auto whole = [&](float32x4_t v) {
                    v = vaddq_f32(vmulq_f32(vmulq_f32(v, e), large), round);
                    const float32x4_t rest = vsubq_f32(v, vrndmq_f32(v));
                    near = vorrq_u32(near, vorrq_u32(vcltq_f32(rest, low), vcgtq_f32(rest, high)));
                    return vmovn_s32(vcvtmq_s32_f32(v));
                };
                nx[k] = whole(x), ny[k] = whole(rise), nz[k] = whole(z);
                doubt[k] = near;
            }
            const int8x8x4_t out = {{vld1_s8(at + i), vmovn_s16(vcombine_s16(nx[0], nx[1])), vmovn_s16(vcombine_s16(ny[0], ny[1])), vmovn_s16(vcombine_s16(nz[0], nz[1]))}};
            vst4_s8(reinterpret_cast<s8*>(to + i), out);
            // (too close to a step to tell this way)
            u64 which = vget_lane_u64(vreinterpret_u64_u8(vmovn_u16(vcombine_u16(vmovn_u32(doubt[0]), vmovn_u32(doubt[1])))), 0) & 0x0101010101010101ull;
            if (i + 8 > n) which &= (1ull << (n - i) * 8) - 1;
            for (; which; which &= which - 1) {
                const s32 k = __builtin_ctzll(which) / 8;
                to[i + k] = exactly(at[i + k], fall_x[k], fall_y[k]);
            }
        }
    }
    __attribute__((noinline)) u32 exactly(s32 height, s32 fall_x, s32 fall_y) const {
        const float v[4] = {float(fall_x) * slope_x_, rise_, float(fall_y) * slope_y_, 0};
        double length = double(v[0]) * v[0];
        length = __builtin_fma(double(v[1]), double(v[1]), length);
        length = __builtin_fma(double(v[2]), double(v[2]), length);
        length = __builtin_sqrt(length);
        float32x4_t normal = vld1q_f32(v);
        if (length > double(least_)) normal = vmulq_n_f32(normal, float(double(one_) / length));
        const int32x4_t whole = vcvtmq_s32_f32(vaddq_f32(vdupq_n_f32(round_), vmulq_n_f32(normal, large_)));
        return u32(height & 255) | u32(vgetq_lane_s32(whole, 0) & 255) << 8 | u32(vgetq_lane_s32(whole, 1) & 255) << 16 | u32(vgetq_lane_s32(whole, 2) & 255) << 24;
    }
    const Map map_;
    const Heights heights_;
    Squares squares_;
    float least_, one_, large_, round_, slope_x_, up_, slope_y_, rise_ = 0;
    u32 shift_ = 0, records_ = 0;
    s32 size_ = 0, left_ = 0, top_ = 0, first_column_ = 0, first_row_ = 0;
};

// Whether everything is of a size that the numbers here hold: a camera on or near the map, grids that are not far from it.
bool usual(const Ctx& c) {
    const u32 camera = c.r[3];
    const s32 last = s32(word(kGrids + 12));
    if (last < 0 || last > 15) return false;
    const float unit = float(s32(1u << last)), x = number(camera) * unit, y = number(camera + 8) * unit;
    constexpr float far = 1 << 20;
    if (!(std::fabs(x) < far && std::fabs(y) < far)) return false;
    for (s32 i = last; i >= 0; --i) {
        const u32 grid = kGrids + 16 + u32(i) * kGrid;
        const s32 size = s32(word(grid + 4)), left = s32(word(grid + 8)), top = s32(word(grid + 12));
        if (size < 2 || size > Update::kMost || left < -s32(far) || left > s32(far) || top < -s32(far) || top > s32(far)) return false;
    }
    return true;
}

void update(Ctx& c) {
    const u32 camera = c.r[3];
    const bool right = u8(c.r[4]), down = u8(c.r[5]);
    const s32 last = s32(word(kGrids + 12));
    const float unit = float(s32(1u << last));
    const s32 x = vcvtms_s32_f32(number(camera) * unit), y = vcvtms_s32_f32(number(camera + 8) * unit);
    Update u(c);
    for (s32 i = last; i >= 0; --i) {
        const u32 grid = kGrids + 16 + u32(i) * kGrid;
        const s32 to_x = (x >> i) & ~1, to_y = (y >> i) & ~1;
        u.grid(grid, right, down, to_x, to_y);
        if (g_irqPending) [[unlikely]] safepoint(c, 0x7FCC8DDC);
        const s32 n = s32(word(grid + 4));
        put(grid + 16, u32((s32(word(grid + 16)) + (n << 16) + (to_x - s32(word(grid + 8)))) % n));
        put(grid + 20, u32((s32(word(grid + 20)) + (n << 16) + (to_y - s32(word(grid + 12)))) % n));
        put(grid + 8, u32(to_x)), put(grid + 12, u32(to_y));
    }
    for (u32 i = 0; i < 12; i += 4) put(kGrids + i, word(camera + i));
}

// Both on the same input: every grid's records, and what is noted about the grids.
void compare(Ctx& c) {
    static u64 calls = 0, points = 0, wrong = 0;
    const s32 grids = s32(word(kGrids + 12)) + 1;
    const u32 notes = 16 + u32(grids) * kGrid;
    std::vector<u8> before[2], after[2];
    const auto keep = [&](std::vector<u8> (&to)[2]) {
        to[0].assign(g_base + kGrids, g_base + kGrids + notes), to[1].clear();
        for (s32 i = 0; i < grids; ++i) {
            const u32 grid = kGrids + 16 + u32(i) * kGrid, n = word(grid + 4), at = word(grid + 24);
            to[1].insert(to[1].end(), g_base + at, g_base + at + n * n * kRecord);
        }
    };
    keep(before);
    const Ctx saved = c;
    lookupOrig(0x7FCC8CA4)(c);
    keep(after);
    memcpy(g_base + kGrids, before[0].data(), notes);
    for (size_t i = 0, at = 0; i < size_t(grids); ++i) {
        const u32 grid = kGrids + 16 + u32(i) * kGrid, n = word(grid + 4);
        memcpy(g_base + word(grid + 24), before[1].data() + at, n * n * kRecord), at += n * n * kRecord;
    }
    c = saved;
    update(c);
    std::vector<u8> mine[2];
    keep(mine);
    ++calls, points += mine[1].size() / kRecord;
    if (mine[0] != after[0]) logf("land", "the grids' notes differ");
    u32 differ = 0, first = 0;
    for (size_t i = 0; i < mine[1].size(); ++i) if (mine[1][i] != after[1][i] && !differ++) first = u32(i);
    if (differ) {
        ++wrong;
        if (wrong <= 20) logf("land", "grids: %u bytes differ, first %u (point %u byte %u): %02X and %02X", differ, first, first / kRecord, first % kRecord, after[1][first], mine[1][first]);
    }
    if (calls % 500 == 0) logf("land", "%llu updates of grids with %llu points each, %llu differ", (unsigned long long)calls, (unsigned long long)(points / calls), (unsigned long long)wrong);
}

}  // namespace

namespace GSWE64 {
void f_7FCC8CA4(Ctx& c) {
    static const bool check = envFlag("RL_GRID_CHECK"), off = getenv("RL_LAND") && atoi(getenv("RL_LAND")) == 0;
    if (off || !usual(c)) [[unlikely]] return lookupOrig(0x7FCC8CA4)(c);
    if (check) [[unlikely]] return compare(c);
    update(c);
}
}  // namespace GSWE64
}  // namespace rt
