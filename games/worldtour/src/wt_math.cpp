// wt_math.cpp: see README.md. Decompiled by difference from games/revenge/src/rv_math.cpp; checked against the
// machine code only.
#include "wt_funcs.h"

namespace wt {

// N64 0x800A000C: out (x, z) = origin + offset (x, z) turned by a 12-bit angle. out->y is left alone.
// Revenge: point_at_offset (0x800D3E40). The angle goes through angle_to_float twice (once for cosf, once for
// sinf), not an inlined conversion.
void point_at_offset(const Vec3 *origin, const Vec3 *offset, s32 angle, Vec3 *out) {
    f32 cosine = cosf_n64(angle_to_float(angle));
    f32 sine = sinf_n64(angle_to_float(angle));
    f32 turned_x = offset->x * cosine + offset->z * sine;
    f32 turned_z = offset->z * cosine - offset->x * sine;
    out->x = origin->x + turned_x;
    out->z = origin->z + turned_z;
}

// N64 0x8009F650: absolute value of a signed int.
// Revenge: abs_i (0x800D3550). No difference found.
// subu wraps, so INT_MIN stays INT_MIN; negate in u32 to keep that defined.
s32 abs_i(s32 value) { return value < 0 ? (s32)(0u - (u32)value) : value; }

// N64 0x8009F680: absolute value of a float; the sign test is done in f64 against 0.0.
// Revenge: absf (0x800D3564). No difference found.
f32 absf(f32 value) { return 0.0 <= (f64)value ? value : -value; }

// N64 0x8009F6C4: wraps a 12-bit angle (4096 = full turn) to -2048..2047 by sign-extending bit 11.
// Revenge: angle_wrap (0x800D3590). No difference found.
s32 angle_wrap(s32 angle) {
    angle &= 0xFFF;
    if (angle & 0x800)
        angle |= -4096;
    return angle;
}

// N64 0x8009F6FC: a + b as 12-bit angles, wrapped to -2048..2047.
// Revenge: angle_add (0x800D35B0). Calls angle_wrap instead of inlining the wrap; same result.
s32 angle_add(s32 a, s32 b) { return angle_wrap(a + b); }

// N64 0x8009F73C: converts a 12-bit angle to radians: angle / 2048.0 * pi in f64, rounded to f32.
// Revenge: angle_to_float (0x800D35D4). Divides by 2048.0 then multiplies by pi (f64 0x400921FB54442D18 at
// 0x800E7E50), where Revenge multiplies once by 2*pi / 4096: the f64 product can differ in its last bit.
f32 angle_to_float(s32 angle) {
    return (f32)((f64)angle / 2048.0 * 3.141592653589793);  // f64 pi at 0x800E7E50
}

// N64 0x8009F8A8: a - b, the short way round: if |a - b| > 2048, one full turn (4096) is added or taken off.
// Revenge: angle_diff (0x800D3684). Calls abs_i instead of inlining it; same result.
s32 angle_diff(s32 a, s32 b) {
    s32 diff = a - b;
    if (abs_i(diff) >= 2049) {
        if (diff < 0)
            diff += 4096;
        else
            diff -= 4096;
    }
    return diff;
}

// N64 0x8009F988: 12-bit angle of the x/z vector: atan2f (0x80005208) in radians, then float_to_angle.
// Revenge: vec_xz_angle (0x800D36E8). Calls float_to_angle (0x8009F780) instead of inlining the conversion.
s32 vec_xz_angle(f32 x, f32 z) {
    f32 radians = atan2f_n64(x, z);
    return float_to_angle(radians);
}

// N64 0x8009F9E0: length of the (x, z) vector, sqrtf(x*x + z*z) in f32.
// Revenge: vec2_len (0x800D371C). No difference found.
f32 vec2_len(f32 x, f32 z) { return sqrtf_n64(x * x + z * z); }

// N64 0x8009FA94: the x/z vector of the given length pointing along a 12-bit angle: out->x = sin * length,
// out->z = cos * length. out->y is left alone.
// Revenge: vec_from_angle (0x800D37C0). Converts the angle with angle_to_float twice (once per call) instead
// of an inlined conversion done once; same values.
void vec_from_angle(s32 angle, f32 length, Vec3 *out) {
    out->x = sinf_n64(angle_to_float(angle)) * length;
    out->z = cosf_n64(angle_to_float(angle)) * length;
}

// N64 0x800A5D70: which quarter of the ring a point is in (0-3), from the angle of its x/z position round the
// centre: (angle + 4608) / 1024 (C division, rounding toward zero), low two bits, returned as s16.
// Revenge: ring_zone_of (0x800A77F0). Returns the low half of the s32 result (lh), so s16; value unchanged.
s16 ring_zone_of(Vec3 *pos) {
    s32 zone = vec_xz_angle(pos->x, pos->z);
    zone += 4608;
    zone = (zone / 1024) & 3;
    return (s16)zone;
}

// N64 0x8001C970: libultra sinf: sin(x) by range reduction to [-pi/2, pi/2] (n = round(x / pi), two-part pi) and an
// odd polynomial in f64; tiny arguments come back unchanged, huge ones as 0 and NaN as NaN (both read from rodata).
// No Mercy: sinf (0x80036460). No difference found in the arithmetic. The out-of-range result is loaded from
// 0x800343F0 (No Mercy returns 0.0f) and the NaN result from 0x800347D0; both are read from the image here.
f32 sinf_n64(f32 x) {
    u32 bits;
    std::memcpy(&bits, &x, 4);
    s32 xpt = (s32)bits >> 22 & 0x1FF;  // exponent and the top mantissa bit
    if (xpt < 255) {
        if (xpt < 230)
            return x;  // |x| below about 2^-12: sin(x) == x
        f64 dx = x;
        f64 xsq = dx * dx;
        f64 poly = -0.16666659550427756 +
                   ((2.605780637968037e-06 * xsq + -0.0001980960290193795) * xsq + 0.008333066246082155) * xsq;
        return (f32)(dx * xsq * poly + dx);
    }
    if (xpt < 310) {
        f64 dx = x;
        f64 xpi = dx * 0.3183098861837907;  // x / pi
        s32 n = (s32)(0.0 <= xpi ? xpi + 0.5 : xpi - 0.5);  // trunc.w.d: round half away from zero
        f64 dn = n;
        dx = dx - dn * 3.1415926218032837;
        dx = dx - dn * 3.178650954705639e-08;
        f64 xsq = dx * dx;
        f64 poly = -0.16666659550427756 +
                   ((2.605780637968037e-06 * xsq + -0.0001980960290193795) * xsq + 0.008333066246082155) * xsq;
        f32 result = (f32)(dx * xsq * poly + dx);
        if (n & 1)
            return -result;  // neg.s after the f64 -> f32 conversion
        return result;
    }
    if (x == x)
        return mem_f32(0x800343F0);  // rodata f32 after the sinf constants: 0.0f in the World Tour ROM, as No Mercy
    return mem_f32(0x800347D0);  // libultra's quiet-NaN constant (0x7F810000 in the ROM)
}

// N64 0x80005080: arctangent by a continued fraction of 8 terms: frac_k = k^2 x^2 / ((2k + 1) + frac_(k+1)) for k = 8
// down to 1, result x / (1 + frac_1); |x| > 1 is folded through 1 / x and pi / 2 - (in f64).
// No Mercy: atanf (0x800054E0). The comparisons against +-1 are f32 (c.lt.s) and the second is only tried when the
// first fails; each term's k^2 and 2k + 1 are integers converted to f32 (No Mercy steps an f32 n by 1.0 in f64 and
// builds n + n + 1.0f); same values for every k here. Named atanf_n64 (as No Mercy's) to stay clear of <cmath>'s atanf.
// Revenge: func_80003920 (0x80003920).
f32 atanf_n64(f32 x) {
    s32 fold = 0;
    if (1.0f < x) {
        fold = 1;
        x = 1.0f / x;
    } else if (x < -1.0f) {
        fold = -1;
        x = 1.0f / x;
    }
    f32 frac = 0.0f;
    for (s32 k = 8; k != 0; k--) {
        f32 k_sq = (f32)(s32)((u32)k * (u32)k);  // multu, mflo, cvt.s.w
        f32 num = k_sq * x * x;
        f32 den = (f32)(2 * k + 1) + frac;
        frac = num / den;
    }
    if (fold > 0)
        return (f32)(1.5707963267948966 - (f64)(x / (1.0f + frac)));  // f64 at 0x80033F20
    if (fold < 0)
        return (f32)(-1.5707963267948966 - (f64)(x / (1.0f + frac)));  // f64 at 0x80033F28
    return x / (1.0f + frac);
}

// N64 0x80005208: atan2f(x, z) as the game uses it: the angle of (x, z) measured from +z. x == 0: 0 for z >= 0, else
// pi (f32 0x40490FDB at 0x80033F30); x >= 0: pi / 2 - atanf(z / x); x < 0: -(atanf(z / x) + pi / 2), in f64.
// No Mercy: atan2f (0x800055D8). The tests are f32 compares (No Mercy's are f64); same results.
// Revenge: atan2f_n64 (0x80003A3C).
f32 atan2f_n64(f32 x, f32 z) {
    if (x == 0.0f)
        return 0.0f <= z ? 0.0f : 3.14159274f;  // 0x40490FDB at 0x80033F30
    if (0.0f <= x)
        return (f32)(1.5707963267948966 - (f64)atanf_n64(z / x));  // f64 at 0x80033F38
    return (f32)-((f64)atanf_n64(z / x) + 1.5707963267948966);      // f64 at 0x80033F40
}

// N64 0x8001CB30: libultra cosf: |x| is range-reduced around odd multiples of pi/2 in f64 (n = nearest integer to
// |x| / pi + 0.5, dx = |x| - (n - 0.5) * pi in two parts) and a sine polynomial in dx; negated for odd n. Large
// exponents return the f32 at 0x80034440, NaN the f32 NaN at 0x800347D0.
// No Mercy: cosf (0x80034EF0). The out-of-range result is read from 0x80034440 where No Mercy's decomp writes 0.0f.
f32 cosf_n64(f32 x) {
    u32 bits;
    std::memcpy(&bits, &x, 4);
    s32 xpt = (s32)bits >> 22 & 0x1FF;
    if (xpt < 310) {
        f32 ax = 0.0f < x ? x : -x;
        f64 dx = ax;
        f64 xpi = dx * mem_f64(0x80034428) + 0.5;  // f64 at 0x80034428: 1/pi, 0.3183098861837907 in the image
        s32 n = (s32)(0.0 <= xpi ? xpi + 0.5 : xpi - 0.5);
        f64 dn = (f64)n - 0.5;
        dx = dx - dn * 3.1415926218032837;     // 0x80034430
        dx = dx - dn * 3.178650954705639e-08;  // 0x80034438
        f64 xsq = dx * dx;
        f64 poly = ((2.605780637968037e-06 * xsq + -0.0001980960290193795) * xsq + 0.008333066246082155) * xsq;
        f64 c1 = -0.16666659550427756 + poly;  // 0x80034408
        f64 result = dx * xsq * c1 + dx;
        if (n & 1)
            return -(f32)result;
        return (f32)result;
    }
    if (x == x)
        return mem_f32(0x80034440);  // f32 at 0x80034440, 0.0f in the image (as libultra)
    return mem_f32(0x800347D0);      // f32 NaN
}

// N64 0x8009F6EC: empty function (jr ra). No callers found by the index.
void nullsub_12() {
}

// N64 0x8009F770: empty function (jr ra). No callers found by the index.
void nullsub_13() {
}

// N64 0x8009F780: radians to a 12-bit angle (4096 a turn): radians / pi x 2048 in f64, truncated toward zero
// (the asm sets the FPU to round-to-zero for the cvt.w.d). pi is the f64 at 0x800E7E58; 2048.0 is built inline.
// (Revenge's float_to_angle (0x800D35F4) is the same conversion with one multiply by 4096 / 2pi: a missed pairing,
// but the rounding differs.)
// Revenge: float_to_angle (0x800D35F4).
s32 float_to_angle(f32 radians) {
    return (s32)((f64)radians / 3.141592653589793 * 2048.0);
}

// N64 0x8009F93C: out = b - a, componentwise, written x, z, y.
// Revenge: vec_sub (0x800D36B4). No difference found.
void vec_sub(const Vec3 *a, const Vec3 *b, Vec3 *out) {
    out->x = b->x - a->x;
    out->z = b->z - a->z;
    out->y = b->y - a->y;
}

// N64 0x8009FA2C: the length (vec2_len) and 12-bit angle (vec_xz_angle) of the vector (x, z), into *distance and
// *angle.
// (Revenge's vec_to_polar (0x800D3744), which inlines both: a missed pairing.)
// Revenge: vec_to_polar (0x800D3744).
void vec_to_polar(f32 x, f32 z, f32 *distance, s32 *angle) {
    *distance = vec2_len(x, z);
    *angle = vec_xz_angle(x, z);
}

// N64 0x8009FB1C: out.x / out.z = (to - from) per frame: the x / z difference, divided by `frames` when it is
// not 0; out.y is not written.
// Revenge: vec_xz_step (0x800D3838). No difference found.
void vec_xz_step(const Vec3 *from, const Vec3 *to, s16 frames, Vec3 *out) {
    out->x = to->x - from->x;
    out->z = to->z - from->z;
    if (frames != 0) {
        out->x = out->x / (f32)(s32)frames;
        out->z = out->z / (f32)(s32)frames;
    }
}

// N64 0x8009FB94: the x / z distance from `from` to `to`, returned; when `out` is not null it gets the record
// {dx, distance, dz, angle (s32, 4096 a turn)}.
// Revenge: vec_xz_dist_angle (0x800D3890). The distance and angle come from vec_to_polar(dx, dz, &distance,
// &angle) (vec2_len and vec_xz_angle) instead of an inline sqrt and atan2 x 4096 / 2pi.
f32 vec_xz_dist_angle(Vec3 *from, Vec3 *to, void *out) {
    struct {
        f32 dx;
        f32 distance;
        f32 dz;
        s32 angle;
    } record;  // sp+24
    record.dx = to->x - from->x;
    record.dz = to->z - from->z;
    vec_to_polar(record.dx, record.dz, &record.distance, &record.angle);
    if (out != nullptr)
        std::memcpy(out, &record, 16);  // copied word by word
    return record.distance;
}

// N64 0x8009FC64: the distance in the x / y plane from `from` to `to`, returned;
// when `out` is not null it gets the record {dx, dy, distance, angle (s32, 4096 a turn)}. All of from / to is
// read before `out` is written.
// (Revenge's vec_xy_dist_angle (0x800D39C4), which inlines sqrt and atan2: a missed pairing.)
// Revenge: vec_xy_dist_angle (0x800D39C4).
f32 vec_xy_dist_angle(Vec3 *from, Vec3 *to, void *out) {
    struct {
        f32 dx;
        f32 dy;
        f32 distance;
        s32 angle;
    } record;  // sp+24
    record.dx = to->x - from->x;
    record.dy = to->y - from->y;
    vec_to_polar(record.dx, record.dy, &record.distance, &record.angle);
    if (out != nullptr)
        std::memcpy(out, &record, 16);  // copied word by word
    return record.distance;
}

// N64 0x8009FD34: the distance in the y / z plane from `from` to `to`, returned; when `out` is not null it gets the
// record {distance, dy, dz, angle (of (dy, dz), 4096 a turn)}. All of from / to is read before `out` is written,
// so `out` may be `to`.
// (Revenge's vec_yz_dist_angle (0x800D3A74): a missed pairing.)
// Revenge: vec_yz_dist_angle (0x800D3A74).
f32 vec_yz_dist_angle(Vec3 *from, Vec3 *to, void *out) {
    struct {
        f32 distance;
        f32 dy;
        f32 dz;
        s32 angle;
    } record;  // sp+24
    record.dz = to->z - from->z;
    record.dy = to->y - from->y;
    vec_to_polar(record.dy, record.dz, &record.distance, &record.angle);
    if (out != nullptr)
        std::memcpy(out, &record, 16);  // copied word by word
    return record.distance;
}

// N64 0x8009FE04: whether `to` is within `radius` of `from` in x / z (distance <= radius); `out` gets
// vec_xz_dist_angle's record when not null.
// Revenge: point_in_reach (0x800D3B24), which inlines the distance and angle; same test and record.
s32 xz_within(Vec3 *from, Vec3 *to, f32 radius, void *out) {
    if (vec_xz_dist_angle(from, to, out) <= radius)
        return 1;
    return 0;
}

// N64 0x8009FE78: whether `to` is within `radius` of `from` in the x / y plane (vec_xy_dist_angle <= radius);
// `out` gets vec_xy_dist_angle's record when not null. The x / y twin of xz_within (0x8009FE04).
// Revenge: point_in_reach_xy (0x800D3BF8).
s32 point_in_reach_xy(Vec3 *from, Vec3 *to, f32 radius, void *out) {
    if (vec_xy_dist_angle(from, to, out) <= radius)
        return 1;
    return 0;
}
}  // namespace wt
