// wm_math.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_math.cpp; checked against the
// machine code only.
#include "wm_funcs.h"

namespace wm2000 {

// N64 0x80139E50: integer absolute value.
// No Mercy: abs_i (0x8012E0DC). No difference found.
// subu wraps, so INT_MIN comes back as INT_MIN.
s32 abs_i(s32 value) { return value < 0 ? (s32)(0u - (u32)value) : value; }

// N64 0x80139E64: |x|, compared as a double against 0.0 (so -0.0 and NaN come back unchanged).
// No Mercy: absf (0x8012E0F0). No difference found.
f32 absf(f32 value) { return 0.0 <= (f64)value ? value : -value; }

// N64 0x80139E90: wraps an angle (4096 = a full turn) to -2048..2047.
// No Mercy: angle_wrap (0x8012E11C). No difference found.
s32 angle_wrap(s32 angle) {
    angle &= 0xFFF;
    if (angle & 0x800)
        angle |= -4096;
    return angle;
}

// N64 0x80139ED4: a 4096ths-of-a-turn angle in radians (times 2 pi / 4096, in double).
// No Mercy: angle_to_float (0x8012E158). No difference found.
f32 angle_to_float(s32 angle) { return (f32)((f64)angle * 0.0015339807878856412); }

// N64 0x80139EF4: radians to a 4096ths-of-a-turn angle (times 4096 / 2 pi in double, truncated).
// No Mercy: float_to_angle (0x8012E178). No difference found.
s32 float_to_angle(f32 radians) { return (s32)((f64)radians * 651.8986469044033); }

// N64 0x80139F68: the direction 0-7 (dir8) from a toward b: the angle vec_xz_offset works out (b - a in x / z),
// put in its octant the way angle_dir8 does ((angle + 4352) / 512, wrapped to 0-7).
// No Mercy: angle_to (0x8012EA9C). Paired wrongly: this is No Mercy's dir8_to (0x8012E1E4) with angle_to and
// angle_dir8 inlined. The angle comes from vec_xz_offset (x / z delta, distance and angle in one record)
// instead of vec_sub + vec_xz_angle.
s32 dir8_to(const Vec3 *a, const Vec3 *b) {
    f32 delta[4];  // dx, xz distance, dz, angle (an s32 stored in the fourth word)
    vec_xz_offset(a, b, delta);
    s32 angle;
    std::memcpy(&angle, &delta[3], 4);  // lw of the word vec_xz_offset stored the truncated angle in
    return ((angle + 4352) / 512) & 7;
}

// N64 0x8013A034: sqrt(x * x + z * z).
// No Mercy: vec2_len (0x8012ED0C). No difference found.
f32 vec2_len(f32 x, f32 z) { return sqrtf_n64(x * x + z * z); }

// N64 0x8013A0D8: out (x, z) = the xz vector of length len pointing along angle; out->y is left alone.
// No Mercy: vec_from_angle (0x8012EAC4). angle_to_float is inlined and worked out once for both sinf and
// cosf; out->y is not written (No Mercy clears it).
void vec_from_angle(s32 angle, f32 len, Vec3 *out) {
    f32 radians = angle_to_float(angle);  // inlined in the original
    out->x = len * sinf_n64(radians);
    out->z = len * cosf_n64(radians);
}

// N64 0x8013A758: out (x, z) = base + offset (x, z) turned by angle; base may be null (origin).
// out->y is left alone.
// No Mercy: point_at_offset (0x8012E374). angle_to_float is inlined and worked out once; otherwise no
// difference found.
void point_at_offset(const Vec3 *base, const Vec3 *offset, s32 angle, Vec3 *out) {
    f32 base_x, base_z;
    if (base == nullptr) {
        base_x = 0.0f;
        base_z = 0.0f;
    } else {
        base_x = base->x;
        base_z = base->z;
    }
    f32 radians = angle_to_float(angle);  // inlined in the original
    f32 cosine = cosf_n64(radians);
    f32 sine = sinf_n64(radians);
    f32 offset_x = offset->x, offset_z = offset->z;
    out->x = base_x + (offset_x * cosine + offset_z * sine);
    out->z = base_z + (offset_z * cosine - offset_x * sine);
}

// N64 0x800F60EC: which quarter of the ring a point is in (0-3, by its angle round the centre).
// No Mercy: ring_zone_of (0x8012EC28). No difference found.
s32 ring_zone_of(Vec3 *point) {
    s32 angle = vec_xz_angle(point->x, point->z) + 4608;
    if (angle < 0)
        angle += 1023;
    return angle >> 10 & 3;
}

// N64 0x8013A000: angle (4096 = a turn) of an x / z vector: atan2f_n64 (atan2f) then the radians scaled
// to angle units and truncated.
// No Mercy: vec_xz_angle (0x8012ED34). float_to_angle is inlined (same constant, f64 multiply, truncation).
s32 vec_xz_angle(f32 x, f32 z) {
    f32 radians = atan2f_n64(x, z);
    return (s32)((f64)radians * 651.8986469044033);
}

// N64 0x80030060: libultra cosf, kept as game code (the match logic's angles go through it).
// No Mercy: cosf (0x80034EF0). No difference found (constants at 0x8004B338-0x8004B380).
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
        return mem_f32(A_LIBM_QNAN_F);  // NaN
    return 0.0f;
}

// N64 0x800312B0: libultra sinf, kept as game code (the match logic's angles go through it).
// No Mercy: sinf (0x80036460). No difference found (constants at 0x8004B3F8-0x8004B440).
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
        return mem_f32(A_LIBM_QNAN_F);  // NaN
    return 0.0f;
}

}  // namespace wm2000
