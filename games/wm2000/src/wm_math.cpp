// wm_math.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_math.cpp; checked against the
// machine code only.
#include "wm_funcs.h"
#include "wm_libultra.h"

namespace wm2000 {

// N64 0x80139E50: integer absolute value.
// No Mercy: abs_i (0x8012E0DC). No difference found.
// subu wraps, so INT_MIN comes back as INT_MIN.
s32 abs_i(s32 value) { return value < 0 ? (s32)(0u - (u32)value) : value; }

// N64 0x80139E64: |x|, compared as a double against 0.0 (so -0.0 comes back unchanged and a NaN takes the negate path).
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
// No Mercy: angle_to (0x8012EA9C). Not the same function: this is No Mercy's dir8_to (0x8012E1E4) with angle_to and
// angle_dir8 inlined. The angle comes from vec_xz_offset (x / z delta, distance and angle in one record) instead of
// vec_sub + vec_xz_angle.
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

// N64 0x80139EB0: angle add: (a + b) wrapped to a signed 12-bit angle (-2048 .. 2047).
// No Mercy: angle_add (0x8012E13C).
s32 angle_add(s32 a, s32 b) {
    s32 sum = a + b;
    s32 angle = sum & 0xFFF;
    if (sum & 0x800)
        angle |= -4096;
    return angle;
}

// N64 0x80139F9C: angle difference: a - b, brought back by 4096 toward zero when its size is over 2048.
// No Mercy: angle_diff (0x8012E294).
s32 angle_diff(s32 a, s32 b) {
    s32 diff = a - b;
    s32 size = diff >= 0 ? diff : -diff;
    if (!(size < 2049)) {
        if (diff >= 0)
            diff -= 4096;
        else
            diff += 4096;
    }
    return diff;
}

// N64 0x80139FCC: out = b - a, written x, z, then y.
// No Mercy: vec_sub (0x8012ECA0).
void vec_sub(const Vec3 *a, const Vec3 *b, Vec3 *out) {
    out->x = b->x - a->x;
    out->z = b->z - a->z;
    out->y = b->y - a->y;
}

// N64 0x8013A05C: the length (sqrt(dx^2 + dz^2)) and the 12-bit angle (atan2f_n64(dx, dz) x 4096 / 2pi,
// truncated) of an (x, z) offset.
void vec_xz_len_angle(f32 dx, f32 dz, f32 *dist, s32 *angle) {
    *dist = sqrtf_n64(dx * dx + dz * dz);
    f32 radians = atan2f_n64(dx, dz);
    *angle = (s32)((f64)radians * 651.8986469044033);  // 0x80153348
}

// N64 0x8013A150: the (x, z) step from one point to another over a number of frames: out.x / out.z = (to - from)
// divided by frames (not divided when frames is 0). out.y is not written.
void vec_xz_step(const Vec3 *from, const Vec3 *to, s32 frames, Vec3 *out) {
    out->x = to->x - from->x;
    out->z = to->z - from->z;
    if ((s16)frames != 0) {
        f32 count = (f32)(s32)(s16)frames;
        f32 x = out->x / count;
        f32 z = out->z / count;
        out->x = x;
        out->z = z;
    }
}

// N64 0x8013A1A8: the horizontal offset from one point to another: fills a 4-word record { dx, the xz distance,
// dz, the 12-bit angle as an s32 } and copies it to out when out is not null; returns the distance.
f32 vec_xz_offset(const Vec3 *from, const Vec3 *to, f32 *out) {
    f32 dx = to->x - from->x;
    f32 dz = to->z - from->z;
    f32 dist = sqrtf_n64(dx * dx + dz * dz);
    s32 angle = (s32)((f64)atan2f_n64(dx, dz) * 651.8986469044033);  // 0x80153358
    if (out != nullptr) {
        out[0] = dx;
        out[1] = dist;
        out[2] = dz;
        std::memcpy(&out[3], &angle, 4);  // the angle word, stored as an integer
    }
    return dist;
}

// N64 0x8013A258: the 12-bit angle from one point to another in the xz plane (vec_xz_offset's angle without
// the record; the distance is still worked out and dropped).
// No Mercy: angle_to (0x8012EA9C).
s32 angle_to(const Vec3 *from, const Vec3 *to) {
    f32 dx = to->x - from->x;
    f32 dz = to->z - from->z;
    f32 dist = sqrtf_n64(dx * dx + dz * dz);  // stored to the stack record and not used
    (void)dist;
    return (s32)((f64)atan2f_n64(dx, dz) * 651.8986469044033);  // 0x80153360
}

// N64 0x8013A2DC: the x-y twin of vec_xz_offset: from `from` to `to` in the x-y plane, the record
// {dx, dy, distance, angle} (the angle an s32 in 4096ths of a turn: atan2(dx, dy) x 2048 / pi, truncated),
// copied to `out` when it is not null; returns the distance.
f32 vec_xy_offset(const Vec3 *from, const Vec3 *to, f32 *out) {
    f32 rec[4];
    f32 dx = to->x - from->x;
    rec[0] = dx;
    f32 dy = to->y - from->y;
    rec[1] = dy;
    rec[2] = sqrtf_n64(dx * dx + dy * dy);
    s32 angle = (s32)((f64)atan2f_n64(dx, dy) * 651.8986469044033);
    std::memcpy(&rec[3], &angle, 4);  // swc1 of the truncated word
    if (out != nullptr)
        std::memcpy(out, rec, 16);  // four word copies
    return rec[2];
}

// N64 0x8013A38C: the y-z twin of vec_xz_offset: from `from` to `to` in the y-z plane, the record
// {distance, dy, dz, angle} (atan2(dy, dz) x 2048 / pi, truncated), copied to `out` when it is not null;
// returns the distance. `out` may be `to` itself (wm_anim.cpp): `to` is read before `out` is written.
f32 vec_yz_offset(const Vec3 *from, const Vec3 *to, f32 *out) {
    f32 rec[4];
    f32 dz = to->z - from->z;
    rec[2] = dz;
    f32 dy = to->y - from->y;
    rec[1] = dy;
    rec[0] = sqrtf_n64(dy * dy + dz * dz);
    s32 angle = (s32)((f64)atan2f_n64(dy, dz) * 651.8986469044033);
    std::memcpy(&rec[3], &angle, 4);
    if (out != nullptr)
        std::memcpy(out, rec, 16);
    return rec[0];
}

// N64 0x8013A43C: vec_xz_offset's x-z record {dx, distance, dz, angle} from `from` to `to` (copied to `out`
// when it is not null), then 1 when the distance is at most `reach`, else 0.
s32 vec_xz_within(const Vec3 *from, const Vec3 *to, f32 reach, f32 *out) {
    f32 rec[4];
    f32 dx = to->x - from->x;
    rec[0] = dx;
    f32 dz = to->z - from->z;
    rec[2] = dz;
    rec[1] = sqrtf_n64(dx * dx + dz * dz);
    s32 angle = (s32)((f64)atan2f_n64(dx, dz) * 651.8986469044033);
    std::memcpy(&rec[3], &angle, 4);
    if (out != nullptr)
        std::memcpy(out, rec, 16);
    return rec[1] <= reach ? 1 : 0;
}

// N64 0x8013A510: vec_xy_offset's x-y record {dx, dy, distance, angle} from `from` to `to` (copied to `out`
// when it is not null), then 1 when the distance is at most `reach`, else 0.
s32 vec_xy_within(const Vec3 *from, const Vec3 *to, f32 reach, f32 *out) {
    f32 rec[4];
    f32 dx = to->x - from->x;
    rec[0] = dx;
    f32 dy = to->y - from->y;
    rec[1] = dy;
    rec[2] = sqrtf_n64(dx * dx + dy * dy);
    s32 angle = (s32)((f64)atan2f_n64(dx, dy) * 651.8986469044033);
    std::memcpy(&rec[3], &angle, 4);
    if (out != nullptr)
        std::memcpy(out, rec, 16);
    return rec[2] <= reach ? 1 : 0;
}

// N64 0x80004228: the game's atan2: the angle of (y, x) measured so that y == 0 gives 0 for x >= 0 and pi for
// x < 0. Otherwise t = x / y, folded into [-1, 1] by t = 1 / t (remembering which side), atan(t) by an 8-term
// continued fraction t / (1 + K) with K from k = 8 down to 1: K = k*k*t*t / (2k + 1 + K) (k stepped in f64),
// unfolded by +-pi/2 - a; then pi/2 - a for y > 0 and -(a + pi/2) for y < 0.
// - y == 0: 0 or pi by the sign of x
// - t = x / y and the fold (the asm repeats this block for each sign of y, with its own copies of the constants)
// - the continued fraction, the unfold, the quadrant
// No Mercy: atan2f (0x800055D8).
f32 atan2f_n64(f32 y, f32 x) {
    if ((f64)y == 0.0) {
        if (0.0 <= (f64)x)
            return 0.0f;
        return 3.14159274f;  // 0x40490FDB
    }
    bool y_pos = 0.0 <= (f64)y;
    f32 t = x / y;
    s32 fold = 0;
    if (1.0 < (f64)t) {  // 0x8004A830 / 0x8004A858 (f64 1.0)
        t = 1.0f / t;
        fold = 1;
    }
    if ((f64)t < -1.0) {  // 0x8004A838 / 0x8004A860 (f64 -1.0)
        t = 1.0f / t;
        fold = -1;
    }
    f32 k = 8.0f;
    f32 frac = 0.0f;
    for (s32 n = 8; n > 0; n--) {
        f32 num = k * k;
        f32 den = k + k;
        num = num * t;
        f64 k_next = (f64)k - 1.0;
        den = den + 1.0f;
        num = num * t;
        den = den + frac;
        k = (f32)k_next;
        frac = num / den;
    }
    f32 a = t / (frac + 1.0f);
    f32 r;
    if (fold > 0)
        r = (f32)(1.5707963267948966 - (f64)a);  // 0x8004A840 / 0x8004A868
    else if (fold == 0)
        r = a;
    else
        r = (f32)(-1.5707963267948966 - (f64)a);  // 0x8004A848 / 0x8004A870
    if (y_pos)
        return (f32)(1.5707963267948966 - (f64)r);  // 0x8004A850
    return (f32)(-((f64)r + 1.5707963267948966));  // 0x8004A878
}
}  // namespace wm2000
