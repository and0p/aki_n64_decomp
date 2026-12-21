// vp_math.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_math.cpp; checked against the
// machine code only.
#include "vp_funcs.h"
#include "vp_libultra.h"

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

// N64 0x8013F5E4: turns *angle toward target by at most step (12-bit angles, 4096 = a turn).
// - If the short-way difference (angle_diff(target, *angle)) is smaller than step in size, *angle
//   becomes target and the result is 1.
// - Otherwise *angle moves by +-step (the sign of the difference), wrapped to -2048..2047
//   (angle_add, inlined), and the result is 0.
// Same as No Mercy's angle_approach (0x8012E208), which is not paired with it.
s32 angle_approach(s32 *angle, s32 target, s32 step) {
    s32 diff = angle_diff(target, *angle);
    s32 magnitude = diff < 0 ? (s32)(0u - (u32)diff) : diff;  // abs, as the subu does
    if (magnitude < step) {
        *angle = target;
        return 1;
    }
    s32 delta = diff >= 0 ? step : (s32)(0u - (u32)step);
    s32 moved = (s32)((u32)*angle + (u32)delta);
    s32 wrapped = moved & 0xFFF;
    if (moved & 0x800)
        wrapped |= -4096;
    *angle = wrapped;
    return 0;
}

// N64 0x8013F67C: a - b the short way round for 12-bit angles: if |a - b| is more than 2048, 4096 is
// taken off (a positive difference) or added (a negative one). The result is not wrapped beyond
// that one correction. Same as No Mercy's angle_diff (0x8012E294), which is not paired with it.
s32 angle_diff(s32 a, s32 b) {
    s32 diff = (s32)((u32)a - (u32)b);
    s32 magnitude = diff >= 0 ? diff : (s32)(0u - (u32)diff);  // abs, as the subu does
    if (magnitude < 2049)
        return diff;
    if (diff >= 0)
        return (s32)((u32)diff - 4096u);
    return (s32)((u32)diff + 4096u);
}

// N64 0x8013F73C: length and angle of the ground-plane vector (x, z): *len = sqrt(x*x + z*z) in f32
// (stored before the arctangent is taken), *angle = atan2f_n64(x, z) (No Mercy's atan2f_n64)
// converted to angle units in double and truncated toward zero (float_to_angle, inlined). Not
// wrapped.
void vec_xz_len_angle(f32 x, f32 z, f32 *len, s32 *angle) {
    *len = sqrtf_n64(x * x + z * z);
    f32 radians = atan2f_n64(x, z);
    *angle = (s32)((f64)radians * 651.8986469044033);
}

// N64 0x8013F830: the per-frame ground-plane step from `from` to `to`: out->x = to->x - from->x,
// out->z = to->z - from->z, then, if frames is not 0, both are divided by (f32)frames. out->y is not
// written. The x difference is stored before to->z / from->z are read (matters only if out overlaps).
void step_xz_over_frames(const Vec3 *from, const Vec3 *to, s32 frames, Vec3 *out) {
    out->x = to->x - from->x;
    out->z = to->z - from->z;
    if (frames != 0) {
        f32 n = (f32)frames;
        f32 x = out->x / n;
        f32 z = out->z / n;
        out->x = x;
        out->z = z;
    }
}

// N64 0x8013F880: the ground-plane line from `from` to `to`. Builds the 16-byte record
// {dx (f32), dist (f32), dz (f32), angle (s32)} with dx = to->x - from->x, dz = to->z - from->z,
// dist = sqrt(dx*dx + dz*dz) and angle = atan2f_n64(dx, dz) in angle units (truncated, not
// wrapped); copies it to out when out is not null, and returns dist. Every input is read before
// out is written.
f32 line_xz(const Vec3 *from, const Vec3 *to, void *out) {
    struct { f32 dx, dist, dz; s32 angle; } rec;
    f32 dx = to->x - from->x;
    rec.dx = dx;
    f32 dz = to->z - from->z;
    rec.dz = dz;
    rec.dist = sqrtf_n64(dx * dx + dz * dz);
    f32 radians = atan2f_n64(dx, dz);
    rec.angle = (s32)((f64)radians * 651.8986469044033);
    if (out != nullptr)
        memcpy(out, &rec, 16);
    return rec.dist;
}

// N64 0x8013F930: the angle (12-bit units, truncated, not wrapped) of the ground-plane line from
// `from` to `to`: atan2f_n64(to->x - from->x, to->z - from->z). The original also takes the
// length (sqrtf) and throws it away; the call is kept.
s32 angle_to(const Vec3 *from, const Vec3 *to) {
    f32 dx = to->x - from->x;
    f32 dz = to->z - from->z;
    (void)sqrtf_n64(dx * dx + dz * dz);  // stored to the stack only; unused
    f32 radians = atan2f_n64(dx, dz);
    return (s32)((f64)radians * 651.8986469044033);
}

// N64 0x8013F9B4: as line_xz but in the x-y (vertical) plane. Builds
// {dx (f32), dy (f32), dist (f32), angle (s32)} with dx = to->x - from->x, dy = to->y - from->y,
// dist = sqrt(dx*dx + dy*dy), angle = atan2f_n64(dx, dy) in angle units; copies it to out when
// out is not null, and returns dist. Note the record order differs from line_xz's (dist is
// the third word here).
f32 line_xy(const Vec3 *from, const Vec3 *to, void *out) {
    struct { f32 dx, dy, dist; s32 angle; } rec;
    f32 dx = to->x - from->x;
    rec.dx = dx;
    f32 dy = to->y - from->y;
    rec.dy = dy;
    rec.dist = sqrtf_n64(dx * dx + dy * dy);
    f32 radians = atan2f_n64(dx, dy);
    rec.angle = (s32)((f64)radians * 651.8986469044033);
    if (out != nullptr)
        memcpy(out, &rec, 16);
    return rec.dist;
}

// N64 0x8013FA64: as line_xz but in the y-z (vertical) plane. Builds
// {dist (f32), dy (f32), dz (f32), angle (s32)} with dz = to->z - from->z, dy = to->y - from->y,
// dist = sqrt(dy*dy + dz*dz), angle = atan2f_n64(dy, dz) in angle units; copies it to out when
// out is not null, and returns dist. Every input is read before out is written, so out may be
// from or to.
f32 line_yz(const Vec3 *from, const Vec3 *to, void *out) {
    struct { f32 dist, dy, dz; s32 angle; } rec;
    f32 dz = to->z - from->z;
    rec.dz = dz;
    f32 dy = to->y - from->y;
    rec.dy = dy;
    rec.dist = sqrtf_n64(dy * dy + dz * dz);  // the asm adds dy*dy + dz*dz in that order
    f32 radians = atan2f_n64(dy, dz);
    rec.angle = (s32)((f64)radians * 651.8986469044033);
    if (out != nullptr)
        memcpy(out, &rec, 16);
    return rec.dist;
}

// N64 0x8013FB14: whether b is within radius of a on the ground plane. Builds the same record as
// line_xz ({dx, dist, dz, angle (s32)}, from a to b), copies it to out when out is not null,
// and returns 1 if dist <= radius, else 0 (0 for a NaN). radius arrives in a2 (an integer register,
// as o32 passes a float after two pointers).
s32 vec_xz_within(const Vec3 *a, const Vec3 *b, f32 radius, Vec4 *out) {
    struct { f32 dx, dist, dz; s32 angle; } rec;
    f32 dx = b->x - a->x;
    rec.dx = dx;
    f32 dz = b->z - a->z;
    rec.dz = dz;
    rec.dist = sqrtf_n64(dx * dx + dz * dz);
    f32 radians = atan2f_n64(dx, dz);
    rec.angle = (s32)((f64)radians * 651.8986469044033);
    if (out != nullptr)
        memcpy(out, &rec, 16);  // out->w receives the angle's integer bits
    return rec.dist <= radius ? 1 : 0;
}

// N64 0x8013FBE8: as vec_xz_within but in the x-y (vertical) plane: builds line_xy's record
// ({dx, dy, dist, angle (s32)}, from a to b), copies it to out when out is not null, and returns 1
// if dist <= radius, else 0 (0 for a NaN).
s32 vec_xy_within(const Vec3 *a, const Vec3 *b, f32 radius, Vec4 *out) {
    struct { f32 dx, dy, dist; s32 angle; } rec;
    f32 dx = b->x - a->x;
    rec.dx = dx;
    f32 dy = b->y - a->y;
    rec.dy = dy;
    rec.dist = sqrtf_n64(dx * dx + dy * dy);
    f32 radians = atan2f_n64(dx, dy);
    rec.angle = (s32)((f64)radians * 651.8986469044033);
    if (out != nullptr)
        memcpy(out, &rec, 16);  // out->w receives the angle's integer bits
    return rec.dist <= radius ? 1 : 0;
}

// No address of its own (inlined): from (bx, bz) to (ax, az): dx = ax - bx, dz = az - bz, the length
// by sqrtf, the angle by atan2f_n64 (atan2-like, radians) times 4096 / 2pi, truncated.
void xz_seg(f32 ax, f32 az, f32 bx, f32 bz, XzSeg *out) {
    f32 dx = ax - bx;
    f32 dz = az - bz;
    out->dx = dx;
    out->dz = dz;
    out->dist = sqrtf_n64(dx * dx + dz * dz);
    out->angle = (s32)((f64)atan2f_n64(dx, dz) * 651.8986469044033);
}

// No address of its own (inlined angle difference): a difference of two angles brought into
// -2048..2048 (more than 2048 either way: 4096 off).
s32 xz_angle_wrap(s32 d) {
    s32 magnitude = d < 0 ? -d : d;
    if (!(magnitude < 2049))
        d = d >= 0 ? d - 4096 : d + 4096;
    return d;
}

// No address of its own (inlined): an angle cut to 12 bits and sign-extended (bit 0x800).
s32 xz_angle_sext12(s32 v) {
    s32 wrapped = v & 0xFFF;
    if (v & 0x800)
        wrapped |= -4096;
    return wrapped;
}

// N64 0x80004228: atan2-style angle of (x, z) in radians: 0 / pi on the z axis (x == 0), else atan(z / x) from an
// 8-term continued fraction (with the reciprocal for |z / x| > 1), turned into pi/2 - a for x >= 0 and
// -(a + pi/2) for x < 0 (or NaN).
// - x == 0 (as a double): 0 when z >= 0, else pi (also for NaN z)
// - t = z / x; |t| > 1: t = 1 / t, sign +1 / -1
// - frac = 0; for k = 8 .. 1: frac = (k * k * t * t) / (2k + 1 + frac) (f32, k stepped down through a double)
// - r = t / (frac + 1) is atan(t) (or atan(1 / t))
f32 atan2f_n64(f32 x, f32 z) {
    if ((f64)x == 0.0) {
        if (0.0 <= (f64)z)
            return 0.0f;
        return 3.14159274f;  // 0x40490FDB
    }
    bool x_nonneg = 0.0 <= (f64)x;  // false for NaN: the x < 0 path
    f32 t = z / x;                  // div.s in the branch delay slot: both paths
    s32 sign = 0;
    if (1.0 < (f64)t) {             // 0x8004A670 / 0x8004A698 (double 1.0)
        sign = 1;
        t = 1.0f / t;
    }
    if ((f64)t < -1.0) {            // 0x8004A678 / 0x8004A6A0 (double -1.0)
        sign = -1;
        t = 1.0f / t;
    }
    f32 k = 8.0f;
    f32 frac = 0.0f;
    for (s32 n = 8; n > 0; n--) {
        f32 num = k * k;
        f32 den = k + k;
        num = num * t;
        f64 kd = (f64)k - 1.0;
        den = den + 1.0f;
        num = num * t;
        den = den + frac;
        k = (f32)kd;
        frac = num / den;
    }
    f32 r = t / (frac + 1.0f);
    if (x_nonneg) {
        f32 a;
        if (sign > 0)
            a = (f32)(1.5707963267948966 - (f64)r);   // 0x8004A680
        else if (sign == 0)
            a = r;
        else
            a = (f32)(-1.5707963267948966 - (f64)r);  // 0x8004A688
        return (f32)(1.5707963267948966 - (f64)a);    // 0x8004A690
    }
    f32 a;
    if (sign > 0)
        a = (f32)(1.5707963267948966 - (f64)r);       // 0x8004A6A8
    else if (sign == 0)
        a = r;
    else
        a = (f32)(-1.5707963267948966 - (f64)r);      // 0x8004A6B0
    return (f32)(-((f64)a + 1.5707963267948966));     // 0x8004A6B8
}
}  // namespace vpw2
