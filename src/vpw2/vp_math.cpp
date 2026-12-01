// vp_math.cpp: see README.md. Ported by difference from src/nomercy/nm_math.cpp; checked against the
// machine code only.
#include "vp_funcs.h"

namespace vpw2 {

// N64 0x8013F4A0: |v| for an integer (wraps for INT_MIN, as the original's subu does).
// No Mercy: abs_i (0x8012E0DC). No difference found.
s32 abs_i(s32 v) { return v < 0 ? (s32)(0u - (u32)v) : v; }

// N64 0x8013F4B4: |v| for a float; the sign test is done in double (0.0 <= (f64)v).
// No Mercy: absf (0x8012E0F0). No difference found.
f32 absf(f32 v) { return 0.0 <= (f64)v ? v : -v; }

// N64 0x8013F4E0: wraps a 12-bit angle (4096 = full turn) to -2048..2047.
// No Mercy: angle_wrap (0x8012E11C). No difference found.
s32 angle_wrap(s32 a) {
    a &= 0xFFF;
    if (a & 0x800)
        a |= -4096;
    return a;
}

// N64 0x8013F524: 12-bit angle to radians (2*pi/4096), multiplied in double.
// No Mercy: angle_to_float (0x8012E158). No difference found.
f32 angle_to_float(s32 a) { return (f32)((f64)a * 0.0015339807878856412); }

// N64 0x8013F544: radians to a 12-bit angle (4096/(2*pi)), truncated toward zero; not wrapped.
// No Mercy: float_to_angle (0x8012E178). No difference found.
s32 float_to_angle(f32 r) { return (s32)((f64)r * 651.8986469044033); }

// N64 0x8013F714: length of the ground-plane vector (x, z): sqrt(x*x + z*z) in f32.
// No Mercy: vec2_len (0x8012ED0C). No difference found.
f32 vec2_len(f32 x, f32 z) { return sqrtf_n64(x * x + z * z); }

// N64 0x8013FE30: out (x, z) = base (x, z) + offset (x, z) turned by angle; a null base is the
// origin. out->y is left alone. The angle conversion is angle_to_float, inlined.
// No Mercy: point_at_offset (0x8012E374). No difference found (the original computes the radian
// value once and passes it to cosf then sinf; same result as No Mercy's port).
void point_at_offset(const Vec3 *base, const Vec3 *offset, s32 angle, Vec3 *out) {
    f32 bx, bz;
    if (base == nullptr) {
        bx = 0.0f;
        bz = 0.0f;
    } else {
        bx = base->x;
        bz = base->z;
    }
    f32 r = (f32)((f64)angle * 0.0015339807878856412);
    f32 c = cosf_n64(r);
    f32 s = sinf_n64(r);
    f32 ox = offset->x, oz = offset->z;
    out->x = bx + (ox * c + oz * s);
    out->z = bz + (oz * c - ox * s);
}

// N64 0x800F9D88: which quarter of the ring a point is in (0-3), from the angle of its x / z
// position round the ring centre, turned by 4608 (a turn and an eighth) so zone boundaries fall on
// the diagonals; the divide by 1024 rounds toward zero (the +1023 for a negative sum).
// No Mercy: ring_zone_of (0x8012EC28). No difference found (bgez / move instead of bltzl; same result).
s32 ring_zone_of(const Vec3 *p) {
    s32 a = vec_xz_angle(p->x, p->z) + 4608;
    if (a < 0)
        a += 1023;
    return a >> 10 & 3;
}

// N64 0x8013F500: a + b wrapped to -2048..2047 (4096 = a turn). The wrap is angle_wrap, inlined.
// No Mercy: angle_add (0x8012E13C). No difference found (No Mercy's port calls angle_wrap; same result).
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
// (func_80004228, No Mercy's atan2f_n64), then radians to angle units in double, truncated toward
// zero (float_to_angle, inlined). Not wrapped.
// No Mercy: vec_xz_angle (0x8012ED34). No difference found (float_to_angle is inlined here).
s32 vec_xz_angle(f32 x, f32 z) {
    f32 r = func_80004228(x, z);
    return (s32)((f64)r * 651.8986469044033);
}

// N64 0x8013F7B8: the ground-plane vector of length len pointing along angle:
// out->x = len * sin(angle), out->z = len * cos(angle). out->y is left alone. The angle-to-radians
// conversion (angle_to_float) is inlined and done once for both calls.
// No Mercy: vec_from_angle (0x8012EAC4). No Mercy also sets out->y = 0; this game does not write
// out->y at all.
void vec_from_angle(s32 angle, f32 len, Vec3 *out) {
    f32 r = (f32)((f64)angle * 0.0015339807878856412);
    out->x = len * sinf_n64(r);
    out->z = len * cosf_n64(r);
}

}  // namespace vpw2
