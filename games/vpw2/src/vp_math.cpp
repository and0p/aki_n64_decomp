// vp_math.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_math.cpp; checked against the
// machine code only.
#include "vp_funcs.h"

namespace vpw2 {

// N64 0x8013F4A0: |value| for an integer (wraps for INT_MIN, as the original's subu does).
// No Mercy: abs_i (0x8012E0DC). No difference found.
s32 abs_i(s32 value) { return value < 0 ? (s32)(0u - (u32)value) : value; }

// N64 0x8013F4B4: |value| for a float; the sign test is done in double (0.0 <= (f64)value).
// No Mercy: absf (0x8012E0F0). No difference found.
f32 absf(f32 value) { return 0.0 <= (f64)value ? value : -value; }

// N64 0x8013F4E0: wraps a 12-bit angle (4096 = full turn) to -2048..2047.
// No Mercy: angle_wrap (0x8012E11C). No difference found.
s32 angle_wrap(s32 angle) {
    angle &= 0xFFF;
    if (angle & 0x800)
        angle |= -4096;
    return angle;
}

// N64 0x8013F524: 12-bit angle to radians (2*pi/4096), multiplied in double.
// No Mercy: angle_to_float (0x8012E158). No difference found.
f32 angle_to_float(s32 angle) { return (f32)((f64)angle * 0.0015339807878856412); }

// N64 0x8013F544: radians to a 12-bit angle (4096/(2*pi)), truncated toward zero; not wrapped.
// No Mercy: float_to_angle (0x8012E178). No difference found.
s32 float_to_angle(f32 radians) { return (s32)((f64)radians * 651.8986469044033); }

// N64 0x8013F714: length of the ground-plane vector (x, z): sqrt(x*x + z*z) in f32.
// No Mercy: vec2_len (0x8012ED0C). No difference found.
f32 vec2_len(f32 x, f32 z) { return sqrtf_n64(x * x + z * z); }

// N64 0x8013FE30: out (x, z) = base (x, z) + offset (x, z) turned by angle; a null base is the
// origin. out->y is left alone. The angle conversion is angle_to_float, inlined.
// No Mercy: point_at_offset (0x8012E374). No difference found (the original computes the radian
// value once and passes it to cosf then sinf; same result as No Mercy's decomp).
void point_at_offset(const Vec3 *base, const Vec3 *offset, s32 angle, Vec3 *out) {
    f32 base_x, base_z;
    if (base == nullptr) {
        base_x = 0.0f;
        base_z = 0.0f;
    } else {
        base_x = base->x;
        base_z = base->z;
    }
    f32 radians = (f32)((f64)angle * 0.0015339807878856412);
    f32 cos_angle = cosf_n64(radians);
    f32 sin_angle = sinf_n64(radians);
    f32 offset_x = offset->x, offset_z = offset->z;
    out->x = base_x + (offset_x * cos_angle + offset_z * sin_angle);
    out->z = base_z + (offset_z * cos_angle - offset_x * sin_angle);
}

// N64 0x800F9D88: which quarter of the ring a point is in (0-3), from the angle of its x / z
// position round the ring centre, turned by 4608 (a turn and an eighth) so zone boundaries fall on
// the diagonals; the divide by 1024 rounds toward zero (the +1023 for a negative sum).
// No Mercy: ring_zone_of (0x8012EC28). No difference found (bgez / move instead of bltzl; same result).
s32 ring_zone_of(const Vec3 *point) {
    s32 angle = vec_xz_angle(point->x, point->z) + 4608;
    if (angle < 0)
        angle += 1023;
    return angle >> 10 & 3;
}

// N64 0x8013F500: a + b wrapped to -2048..2047 (4096 = a turn). The wrap is angle_wrap, inlined.
// No Mercy: angle_add (0x8012E13C). No difference found (No Mercy's decomp calls angle_wrap; same result).
s32 angle_add(s32 a, s32 b) {
    a += b;
    s32 wrapped = a & 0xFFF;
    if (a & 0x800)
        wrapped |= -4096;
    return wrapped;
}

// N64 0x8013F6AC: out = b - a, per component, in f32. Written in the asm's order (x, z, y), which
// only matters if out overlaps a or b part-way.
// No Mercy: vec_sub (0x8012ECA0). No difference found (No Mercy stores x, y, z; this game x, z, y).
void vec_sub(const Vec3 *a, const Vec3 *b, Vec3 *out) {
    out->x = b->x - a->x;
    out->z = b->z - a->z;
    out->y = b->y - a->y;
}

// N64 0x8013F6E0: angle (4096 = a turn) of an x / z vector, measured from +z: the arctangent
// (atan2f_n64, No Mercy's atan2f_n64), then radians to angle units in double, truncated toward
// zero (float_to_angle, inlined). Not wrapped.
// No Mercy: vec_xz_angle (0x8012ED34). No difference found (float_to_angle is inlined here).
s32 vec_xz_angle(f32 x, f32 z) {
    f32 radians = atan2f_n64(x, z);
    return (s32)((f64)radians * 651.8986469044033);
}

// N64 0x8013F7B8: the ground-plane vector of length len pointing along angle:
// out->x = len * sin(angle), out->z = len * cos(angle). out->y is left alone. The angle-to-radians
// conversion (angle_to_float) is inlined and done once for both calls.
// No Mercy: vec_from_angle (0x8012EAC4). No Mercy also sets out->y = 0; this game does not write
// out->y at all.
void vec_from_angle(s32 angle, f32 len, Vec3 *out) {
    f32 radians = (f32)((f64)angle * 0.0015339807878856412);
    out->x = len * sinf_n64(radians);
    out->z = len * cosf_n64(radians);
}

// N64 0x80030E30: libultra cosf: range-reduced by pi in double (n from x/pi + 0.5, rounded half away from zero),
// odd polynomial, negated for odd n. |x| exponent field 310 and up: 0.0, or the NaN constant for a NaN.
// No Mercy: cosf (0x80034EF0). No difference found.
f32 cosf_n64(f32 x) {
    u32 bits;
    std::memcpy(&bits, &x, 4);
    s32 xpt = (s32)bits >> 22 & 0x1FF;
    if (xpt < 310) {
        f32 ax = 0.0f < x ? x : -x;
        f64 dx = ax;
        f64 xpi = dx * 0.3183098861837907 + 0.5;
        s32 n = (s32)(0.0 <= xpi ? xpi + 0.5 : xpi - 0.5);
        f64 dn = (f64)n - 0.5;
        dx = dx - dn * 3.1415926218032837;
        dx = dx - dn * 3.178650954705639e-08;
        f64 xsq = dx * dx;
        f64 poly = ((2.605780637968037e-06 * xsq + -0.0001980960290193795) * xsq + 0.008333066246082155) * xsq;
        f64 result = dx + dx * xsq * (poly + -0.16666659550427756);
        return (n & 1) ? -(f32)result : (f32)result;
    }
    if (x != x)
        return mem_f32(0x8004B290);  // libultra's quiet-NaN constant (No Mercy's A_LIBM_QNAN_F)
    return 0.0f;
}

// N64 0x80032080: libultra sinf: x itself for tiny x (exponent field < 230), the polynomial for |x| < 1-ish (< 255),
// else range-reduced by pi in double (n rounded half away from zero), negated for odd n. Exponent field 310 and up:
// 0.0, or the NaN constant for a NaN.
// No Mercy: sinf (0x80036460). No difference found.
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
        f64 xpi = dx * 0.3183098861837907;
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
        return mem_f32(0x8004B290);  // libultra's quiet-NaN constant (No Mercy's A_LIBM_QNAN_F)
    return 0.0f;
}

// N64 0x800342E0: the 4x4 identity (guMtxIdentF), 16 word stores in index order.
// No Mercy: mtx_identity (0x80038820). No difference found.
void mtx_identity(f32 *m) {
    for (u32 i = 0; i < 16; i++)
        m[i] = (i % 5 == 0) ? 1.0f : 0.0f;
}

// N64 0x800344C0: a scale matrix (guScaleF): x, y, z (a1-a3) on the diagonal, 1 at [15], zero elsewhere; all 16
// words stored by the function itself. Also known as mtx_scale.
// No Mercy: mtx_scale (0x80038A00). No difference found.
void mtx_scale(f32 *m, f32 x, f32 y, f32 z) {
    for (u32 i = 0; i < 16; i++)
        m[i] = 0.0f;
    m[0] = x;
    m[5] = y;
    m[10] = z;
    m[15] = 1.0f;
}

// mtx_scale (0x800344C0) into a matrix in RDRAM (the animation streams' matrices): the same stores. Not a separate
// original function (no N64 tag).
void mtx_scale(u32 m, f32 x, f32 y, f32 z) {
    for (u32 i = 0; i < 16; i++)
        mem_wf32(m + 4 * i, 0.0f);
    mem_wf32(m + 0, x);
    mem_wf32(m + 20, y);
    mem_wf32(m + 40, z);
    mem_wf32(m + 60, 1.0f);
}

// N64 0x80034580: a translation matrix (guTranslateF): the identity with (x, y, z) in row 3 (+48 / +52 / +56).
// No Mercy: mtx_translate (0x80038AC0). No difference found.
void mtx_translate(f32 *m, f32 x, f32 y, f32 z) {
    for (u32 i = 0; i < 12; i++)
        m[i] = (i % 5 == 0) ? 1.0f : 0.0f;
    m[12] = x;
    m[13] = y;
    m[14] = z;
    m[15] = 1.0f;
}

// N64 0x800345E0: (x, y, z, 1) x m for a row-major matrix with the translation in row 3 (guMtxXFMF):
// ox = ((m0 x + m4 y) + m8 z) + m12, and likewise oy from column 1 and oz from column 2, all f32, each output
// stored before the next column is read.
// No Mercy: mtx_mul_point (0x80038B20). No difference found.
void mtx_mul_point(const f32 *m, f32 x, f32 y, f32 z, f32 *ox, f32 *oy, f32 *oz) {
    f32 sum = m[0] * x;
    f32 term_y = m[4] * y;
    f32 term_z = m[8] * z;
    sum = sum + term_y;
    sum = sum + term_z;
    *ox = sum + m[12];
    sum = m[1] * x;
    term_y = m[5] * y;
    term_z = m[9] * z;
    sum = sum + term_y;
    sum = sum + term_z;
    *oy = sum + m[13];
    sum = m[2] * x;
    term_y = m[6] * y;
    term_z = m[10] * z;
    sum = sum + term_y;
    sum = sum + term_z;
    *oz = sum + m[14];
}

// mtx_mul_point (0x800345E0) on a matrix in RDRAM: the same operations, reading the matrix words in the asm's
// order. Not a separate original function (no N64 tag). The outputs are host pointers.
void mtx_mul_point(u32 m, f32 x, f32 y, f32 z, f32 *ox, f32 *oy, f32 *oz) {
    f32 sum = mem_f32(m + 0) * x;
    f32 term_y = mem_f32(m + 16) * y;
    f32 term_z = mem_f32(m + 32) * z;
    sum = sum + term_y;
    sum = sum + term_z;
    *ox = sum + mem_f32(m + 48);
    sum = mem_f32(m + 4) * x;
    term_y = mem_f32(m + 20) * y;
    term_z = mem_f32(m + 36) * z;
    sum = sum + term_y;
    sum = sum + term_z;
    *oy = sum + mem_f32(m + 52);
    sum = mem_f32(m + 8) * x;
    term_y = mem_f32(m + 24) * y;
    term_z = mem_f32(m + 40) * z;
    sum = sum + term_y;
    sum = sum + term_z;
    *oz = sum + mem_f32(m + 56);
}

}  // namespace vpw2
