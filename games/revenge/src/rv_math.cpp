// rv_math.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_math.cpp; checked against the
// machine code only.
#include "rv_funcs.h"
#include "rv_libultra.h"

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

// Static helper: the inlined arctangent (no N64 address of its own; both copies are the same code).
static f32 atanf_n64(f32 t) {
    s32 flip;
    if (1.0f < t) {
        flip = 1;
        t = 1.0f / t;
    } else if (t < -1.0f) {
        flip = -1;
        t = 1.0f / t;
    } else {
        flip = 0;
    }
    f32 frac = 0.0f;
    s32 odd = 17;
    for (s32 n = 8; n > 0; n--) {
        f32 num = (f32)(n * n) * t;
        num = num * t;
        f32 den = (f32)odd + frac;
        odd -= 2;
        frac = num / den;
    }
    f32 result = t / (frac + 1.0f);
    if (flip > 0)
        return (f32)(1.5707963267948966 - (f64)result);   // 0x8003B0C0 / 0x8003B0D8
    if (flip < 0)
        return (f32)(-1.5707963267948966 - (f64)result);  // 0x8003B0C8 / 0x8003B0E0
    return result;
}

// N64 0x80003A3C: atan2f(x, z) as the game uses it: the angle of (x, z) measured from +z. The arctangent (a
// continued fraction of 8 terms) is inlined twice, once per sign of x.
// No Mercy: atan2f_n64 (0x800055D8), which calls atanf_n64 (0x800054E0). Same arithmetic: the |t| > 1 tests are
// f32 compares here (f64 in No Mercy), and each term's numerator is (f32)(n * n) * t * t with n an integer, the
// denominator (f32)(2n + 1) + frac; all exact, so no numeric difference found.
// - x == 0: 0 when z >= 0 (compared in double), else pi (0x40490FDB).
// - t = z / x; |t| > 1: t = 1 / t and flip = sign; a = t / (frac + 1), then pi/2 - a or -pi/2 - a in double
//   (rounded to f32) when flipped.
// - x >= 0: (f32)(pi/2 - a); x < 0: (f32)-(a + pi/2), both in double.
f32 atan2f_n64(f32 x, f32 z) {
    if ((f64)x == 0.0) {
        if (0.0 <= (f64)z)
            return 0.0f;
        return 3.14159274f;  // 0x40490FDB
    }
    f32 t = z / x;
    if (0.0 <= (f64)x)
        return (f32)(1.5707963267948966 - (f64)atanf_n64(t));  // 0x8003B0D0
    return (f32)-((f64)atanf_n64(t) + 1.5707963267948966);      // 0x8003B0E8
}

// N64 0x800D36B4: out = b - a, componentwise, written x, z, y.
// No Mercy: vec_sub (0x8012ECA0).
void vec_sub(const Vec3 *a, const Vec3 *b, Vec3 *out) {
    out->x = b->x - a->x;
    out->z = b->z - a->z;
    out->y = b->y - a->y;
}

// N64 0x800D3744: the length and angle (4096 a turn, truncated) of the x / z vector (x, z).
void vec_to_polar(f32 x, f32 z, f32 *length, s32 *angle) {
    *length = sqrtf_n64(x * x + z * z);
    *angle = (s32)((f64)atan2f_n64(x, z) * 651.8986469044033);  // 0x800E6B88: 4096 / 2pi
}

// N64 0x800D3838: out.x / out.z = (to - from) per frame: the x / z difference, divided by `frames` when it is
// not 0; out.y is not written.
void vec_xz_step(const Vec3 *from, const Vec3 *to, s16 frames, Vec3 *out) {
    out->x = to->x - from->x;
    out->z = to->z - from->z;
    if (frames != 0) {
        f32 n = (f32)(s32)frames;
        f32 x = out->x / n;
        f32 z = out->z / n;
        out->x = x;
        out->z = z;
    }
}

// N64 0x800D3890: the x / z distance from `from` to `to`, returned; when `out` is not null it gets the record
// {dx, distance, dz, angle (s32, 4096 a turn, truncated)}.
f32 vec_xz_dist_angle(Vec3 *from, Vec3 *to, void *out) {
    struct {
        f32 dx;
        f32 distance;
        f32 dz;
        s32 angle;
    } record;  // sp+16
    f32 dx = to->x - from->x;
    record.dx = dx;
    f32 dz = to->z - from->z;
    record.dz = dz;
    record.distance = sqrtf_n64(dx * dx + dz * dz);
    record.angle = (s32)((f64)atan2f_n64(dx, dz) * 651.8986469044033);  // 0x800E6B98: 4096 / 2pi
    if (out != nullptr)
        std::memcpy(out, &record, 16);
    return record.distance;
}

// N64 0x800D3940: the 12-bit x/z angle from `from` to `to`. The distance is computed too (sqrtf) but only
// kept in a stack record that is never read; the angle is what is left in v0.
// - dx = to.x - from.x, dz = to.z - from.z; distance = sqrt(dx*dx + dz*dz) (f32).
// - angle = atan2(dx, dz) in radians, times 4096 / (2*pi) in f64, truncated toward zero.
// No Mercy: angle_to (0x8012EA9C).
s32 angle_to(const Vec3 *from, const Vec3 *to) {
    f32 dx = to->x - from->x;
    f32 dz = to->z - from->z;
    f32 dx_squared = dx * dx;
    f32 distance = sqrtf_n64(dx_squared + dz * dz);
    (void)distance;  // stored at sp+20 with dx / dz / angle; the record is not used
    f32 radians = atan2f_n64(dx, dz);  // atan2 (No Mercy's atan2f_n64)
    return (s32)((f64)radians * 651.8986469044033);  // f64 at 0x800E6BA0
}

// N64 0x800D39C4: distance and 12-bit angle in the x/y plane from `from` to `to`. Returns the distance;
// when `out` is not null, writes the 16-byte record {dx, dy, distance, angle} there.
// - dx = to.x - from.x, dy = to.y - from.y; distance = sqrt(dx*dx + dy*dy) (f32).
// - angle = atan2(dx, dy) times 4096 / (2*pi) in f64, truncated.
f32 vec_xy_dist_angle(Vec3 *from, Vec3 *to, void *out) {
    struct {
        f32 dx;
        f32 dy;
        f32 distance;
        s32 angle;
    } rec;  // sp+16
    f32 dx = to->x - from->x;
    rec.dx = dx;
    f32 dy = to->y - from->y;
    f32 dx_squared = dx * dx;
    rec.dy = dy;
    rec.distance = sqrtf_n64(dx_squared + dy * dy);
    f32 radians = atan2f_n64(dx, dy);  // atan2 (No Mercy's atan2f_n64)
    rec.angle = (s32)((f64)radians * 651.8986469044033);  // f64 at 0x800E6BA8
    if (out)
        std::memcpy(out, &rec, 16);  // four word copies
    return rec.distance;
}

// N64 0x800D3A74: distance and 12-bit angle in the y/z plane from `from` to `to`. Returns the distance;
// when `out` is not null, writes the 16-byte record {distance, dy, dz, angle} there (all of `from` / `to`
// is read before `out` is written, so `out` may be `to`).
// - dz = to.z - from.z, dy = to.y - from.y; distance = sqrt(dy*dy + dz*dz) (f32).
// - angle = atan2(dy, dz) times 4096 / (2*pi) in f64, truncated.
f32 vec_yz_dist_angle(Vec3 *from, Vec3 *to, void *out) {
    struct {
        f32 distance;
        f32 dy;
        f32 dz;
        s32 angle;
    } rec;  // sp+16
    f32 dz = to->z - from->z;
    rec.dz = dz;
    f32 dy = to->y - from->y;
    f32 dz_squared = dz * dz;
    rec.dy = dy;
    f32 dy_squared = dy * dy;
    rec.distance = sqrtf_n64(dy_squared + dz_squared);
    f32 radians = atan2f_n64(dy, dz);  // atan2 (No Mercy's atan2f_n64)
    rec.angle = (s32)((f64)radians * 651.8986469044033);  // f64 at 0x800E6BB0
    if (out)
        std::memcpy(out, &rec, 16);  // four word copies
    return rec.distance;
}

// N64 0x800D3B24: whether `to` is within `reach` of `from` in the x/z plane (distance <= reach; 0 for a
// NaN distance). When `out` is not null, writes the 16-byte record {dx, distance, dz, angle} there (the
// same record as vec_xz_dist_angle's).
// - dx = to.x - from.x, dz = to.z - from.z; distance = sqrt(dx*dx + dz*dz) (f32).
// - angle = atan2(dx, dz) times 4096 / (2*pi) in f64, truncated.
u8 point_in_reach(const Vec3 *from, const Vec3 *to, f32 reach, void *out) {
    struct {
        f32 dx;
        f32 distance;
        f32 dz;
        s32 angle;
    } rec;  // sp+16
    f32 dx = to->x - from->x;
    rec.dx = dx;
    f32 dz = to->z - from->z;
    f32 dx_squared = dx * dx;
    rec.dz = dz;
    rec.distance = sqrtf_n64(dx_squared + dz * dz);
    f32 radians = atan2f_n64(dx, dz);  // atan2 (No Mercy's atan2f_n64)
    rec.angle = (s32)((f64)radians * 651.8986469044033);  // f64 at 0x800E6BB8
    if (out)
        std::memcpy(out, &rec, 16);  // four word copies
    return rec.distance <= reach ? 1 : 0;  // c.le.s
}

// N64 0x800D3BF8: whether `to` is within `reach` of `from` in the x/y plane (distance <= reach; 0 for a
// NaN distance). When `out` is not null, writes the 16-byte record {dx, dy, distance, angle} there (the
// same record as vec_xy_dist_angle's).
// - dx = to.x - from.x, dy = to.y - from.y; distance = sqrt(dx*dx + dy*dy) (f32).
// - angle = atan2(dx, dy) times 4096 / (2*pi) in f64, truncated.
u8 point_in_reach_xy(const Vec3 *from, const Vec3 *to, f32 reach, void *out) {
    struct {
        f32 dx;
        f32 dy;
        f32 distance;
        s32 angle;
    } rec;  // sp+16
    f32 dx = to->x - from->x;
    rec.dx = dx;
    f32 dy = to->y - from->y;
    f32 dx_squared = dx * dx;
    rec.dy = dy;
    rec.distance = sqrtf_n64(dx_squared + dy * dy);
    f32 radians = atan2f_n64(dx, dy);  // atan2 (No Mercy's atan2f_n64)
    rec.angle = (s32)((f64)radians * 651.8986469044033);  // f64 at 0x800E6BC0
    if (out)
        std::memcpy(out, &rec, 16);  // four word copies
    return rec.distance <= reach ? 1 : 0;  // c.le.s
}
}  // namespace revenge
