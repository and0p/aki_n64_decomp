// rv_math.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_math.cpp; checked against the
// machine code only.
#include "rv_funcs.h"

namespace revenge {

// N64 0x800D3550: absolute value of a signed int.
// No Mercy: abs_i (0x8012E0DC). No difference found.
// subu wraps, so INT_MIN stays INT_MIN; negate in u32 to keep that defined.
s32 abs_i(s32 value) { return value < 0 ? (s32)(0u - (u32)value) : value; }

// N64 0x800D3590: wraps a 12-bit angle (4096 = full turn) to -2048..2047 by sign-extending bit 11.
// No Mercy: angle_wrap (0x8012E11C). No difference found.
s32 angle_wrap(s32 angle) {
    angle &= 0xFFF;
    if (angle & 0x800)
        angle |= -4096;
    return angle;
}

// N64 0x800D35D4: converts a 12-bit angle to radians (2*pi / 4096), multiplied in f64, rounded to f32.
// No Mercy: angle_to_float (0x8012E158). No difference found.
f32 angle_to_float(s32 angle) { return (f32)((f64)angle * 0.0015339807878856412); }  // f64 at 0x800E6B70

// N64 0x800D35F4: converts radians to a 12-bit angle (4096 / (2*pi)), multiplied in f64, truncated toward zero.
// No Mercy: float_to_angle (0x8012E178). No difference found.
s32 float_to_angle(f32 radians) { return (s32)((f64)radians * 651.8986469044033); }  // f64 at 0x800E6B78

// N64 0x800D371C: length of the (x, z) vector, sqrtf(x*x + z*z) in f32.
// No Mercy: vec2_len (0x8012ED0C). No difference found.
f32 vec2_len(f32 x, f32 z) { return sqrtf_n64(x * x + z * z); }

// N64 0x800D3E40: out (x, z) = base + offset (x, z) turned by a 12-bit angle. out->y is left alone.
// No Mercy: point_at_offset (0x8012E374). Revenge has no null check on base (No Mercy treats null as the
// origin); the angle-to-radians conversion is inlined (its own f64 copy at 0x800E6BD0) and done once for
// both cosf and sinf.
void point_at_offset(const Vec3 *origin, const Vec3 *offset, s32 angle, Vec3 *out) {
    f32 radians = (f32)((f64)angle * 0.0015339807878856412);  // f64 at 0x800E6BD0
    f32 cosine = cosf_n64(radians);
    f32 sine = sinf_n64(radians);
    f32 offset_x = offset->x, offset_z = offset->z;
    out->x = origin->x + (offset_x * cosine + offset_z * sine);
    out->z = origin->z + (offset_z * cosine - offset_x * sine);
}

// N64 0x800A77F0: which quarter of the ring a point is in (0-3), from the angle of its x/z position round the
// centre: (angle + 4608) / 1024 (C division, rounding toward zero), low two bits.
// No Mercy: ring_zone_of (0x8012EC28). No difference found.
s32 ring_zone_of(Vec3 *pos) {
    s32 angle = vec_xz_angle(pos->x, pos->z) + 4608;
    if (angle < 0)
        angle += 1023;
    return angle >> 10 & 3;
}

// N64 0x800D3564: absolute value of a float; the sign test is done in f64 against 0.0.
// No Mercy: absf (0x8012E0F0). No difference found.
f32 absf(f32 value) { return 0.0 <= (f64)value ? value : -value; }

// N64 0x800D35B0: a + b as 12-bit angles, wrapped to -2048..2047 (low 12 bits, bit 11 sign-extended).
// No Mercy: angle_add (0x8012E13C). No difference found (the wrap is inlined here; same result as angle_wrap).
s32 angle_add(s32 a, s32 b) {
    s32 angle = (a + b) & 0xFFF;
    if (angle & 0x800)
        angle |= -4096;
    return angle;
}

// N64 0x800D3684: a - b, the short way round: if |a - b| > 2048, one full turn (4096) is taken off or added.
// No Mercy: angle_diff (0x8012E294). No difference found (the absolute value is inlined here).
s32 angle_diff(s32 a, s32 b) {
    s32 diff = a - b;
    s32 magnitude = diff < 0 ? (s32)(0u - (u32)diff) : diff;
    if (magnitude < 2049)
        return diff;
    return diff >= 0 ? diff - 4096 : diff + 4096;
}

// N64 0x800D36E8: 12-bit angle of the x/z vector: atan2 (0x80003A3C) in radians, times 4096 / (2*pi) in f64,
// truncated toward zero.
// No Mercy: vec_xz_angle (0x8012ED34). No difference found (the radians-to-angle conversion is inlined here,
// same constant as float_to_angle).
s32 vec_xz_angle(f32 x, f32 z) {
    f32 radians = atan2f_n64(x, z);  // atan2 (No Mercy's atan2f_n64)
    return (s32)((f64)radians * 651.8986469044033);  // f64 at 0x800E6B80
}

// N64 0x800D37C0: the x/z vector of the given length pointing along a 12-bit angle: out->x = length * sin,
// out->z = length * cos. out->y is left alone.
// No Mercy: vec_from_angle (0x8012EAC4). Revenge does not write out->y (No Mercy sets it to 0); the
// angle-to-radians conversion is inlined and done once for both calls.
void vec_from_angle(s32 angle, f32 length, Vec3 *out) {
    f32 radians = (f32)((f64)angle * 0.0015339807878856412);  // f64 at 0x800E6B90
    out->x = length * sinf_n64(radians);
    f32 cosine = cosf_n64(radians);
    out->z = length * cosine;
}

// N64 0x8001A830: libultra cosf: |x| reduced by pi (n = round(|x| / pi + 0.5), x - (n - 0.5) * pi in two parts),
// then the odd sine polynomial, negated for odd n; NaN for NaN and 0 for exponents of 310 and over.
// No Mercy: cosf (0x80034EF0). No difference found (constants at 0x8003B538..0x8003B580, NaN at A_LIBM_QNAN_F).
f32 cosf_n64(f32 x) {
    u32 bits;
    std::memcpy(&bits, &x, 4);
    s32 xpt = (s32)bits >> 22 & 0x1FF;
    if (xpt < 310) {
        f32 ax = 0.0f < x ? x : -x;
        f64 dx = ax;
        f64 xpi = dx * 0.3183098861837907 + 0.5;  // 1/pi at 0x8003B558, 0.5 at 0x8003B578
        s32 n = (s32)(0.0 <= xpi ? xpi + 0.5 : xpi - 0.5);
        f64 dn = (f64)n - 0.5;  // 0.5 at 0x8003B580
        dx = dx - dn * 3.1415926218032837;     // 0x8003B560
        dx = dx - dn * 3.178650954705639e-08;  // 0x8003B568
        f64 xsq = dx * dx;
        f64 poly = ((2.605780637968037e-06 * xsq + -0.0001980960290193795) * xsq + 0.008333066246082155) * xsq;
        f64 result = dx + dx * xsq * (poly + -0.16666659550427756);
        return (n & 1) ? -(f32)result : (f32)result;
    }
    if (x != x)
        return mem_f32(A_LIBM_QNAN_F);
    return 0.0f;  // f32 at 0x8003B570
}

// N64 0x8001BF50: libultra sinf: x itself for exponents below 230, the odd polynomial below 255, reduced by pi
// (n = round(x / pi)) below 310 and negated for odd n; NaN for NaN and 0 above.
// No Mercy: sinf (0x80036460). No difference found (constants at 0x8003B5F8..0x8003B640, NaN at A_LIBM_QNAN_F).
f32 sinf_n64(f32 x) {
    u32 bits;
    std::memcpy(&bits, &x, 4);
    s32 xpt = (s32)bits >> 22 & 0x1FF;
    if (xpt < 255) {
        if (xpt < 230)
            return x;
        f64 dx = x;
        f64 xsq = dx * dx;
        f64 poly = ((2.605780637968037e-06 * xsq + -0.0001980960290193795) * xsq + 0.008333066246082155) * xsq;
        return (f32)(dx + dx * xsq * (poly + -0.16666659550427756));
    }
    if (xpt < 310) {
        f64 dx = x;
        f64 xpi = dx * 0.3183098861837907;  // 0x8003B618
        s32 n = (s32)(0.0 <= xpi ? xpi + 0.5 : xpi - 0.5);
        f64 dn = n;
        dx = dx - dn * 3.1415926218032837;
        dx = dx - dn * 3.178650954705639e-08;
        f64 xsq = dx * dx;
        f64 poly = ((2.605780637968037e-06 * xsq + -0.0001980960290193795) * xsq + 0.008333066246082155) * xsq;
        f64 result = dx + dx * xsq * (poly + -0.16666659550427756);
        return (n & 1) ? -(f32)result : (f32)result;
    }
    if (x != x)
        return mem_f32(A_LIBM_QNAN_F);  // NaN
    return 0.0f;  // f32 at 0x8003B630
}

}  // namespace revenge
