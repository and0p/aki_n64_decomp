// ovl_a (the overlay shared by the menus and modes) 0x800E20C4-0x800E347C: the menu screens' 3D camera (a position
// and rotation, an optional look-at target it turns toward 3 degrees a call, the view build), and the save-buffer
// packers: match-rule presets, attires, game options, pad button configurations, the 12 roster groups and a created
// wrestler's attires / profile block. Static decomp, not yet run against a recording.
#include "nm_funcs.h"
#include "nm_ovla_08.h"
#include "nm_libultra.h"
#include "nm_math.h"
#include "nm_main_cam_material.h"
#include "nm_main_save.h"
#include "nm_main_text.h"
#include "nm_main_attires.h"

#include <cstring>

namespace nm {

namespace {

enum : u32 {
    // Menu camera block (ovl_a bss, 0x80104478-0x801044D8).
    A_MCAM_POS = 0x80104478,     // f32[3]: camera position x, y, z (menu_cam_set)
    A_MCAM_ROT = 0x80104484,     // f32[3]: rotation in degrees (guPositionF's r, p, h order); +8 is the roll
    A_MCAM_EYE = 0x80104490,     // f32[3]: the eye in world space (the position through the rotation matrix)
    A_MCAM_LOOK = 0x8010449C,    // f32[3]: the look-at point (500 units ahead of the eye)
    A_MCAM_TRACK = 0x801044A8,   // f32[3]: angles turned toward the target (menu_cam_track_angles); +8 always 0
    A_MCAM_TARGET = 0x801044B4,  // f32[3]: the point the camera turns toward (menu_cam_target_set)
    A_MCAM_SMOOTH = 0x801044C0,  // f32[3]: rotation blended toward the tracked angles by A_MCAM_BLEND / 256
    A_MCAM_D8 = 0x801044D8,      // word cleared by menu_cam_target_set with reset != 0 (read elsewhere)
    A_MCAM_BLEND = 0x80106138,   // s32: 0 = no target tracking; else the blend weight out of 256
    A_MCAM_FOV = 0x800F5590,     // s32: field of view in degrees; 33 (its initial value) = the default projection

    // Save buffer (ovl_a's pointer to the save data; offsets below are into it).
    A_SAVE_BUF = 0x800F6134,     // u32: N64 address of the save buffer
    A_SAVE_BUF_EXTRA = 0x80104BD0, // u32: buffer for wrestler indices 84 and up (created wrestlers not in the save)
    SAVE_ATTIRES = 0,            // 276 bytes per wrestler index 1-83 (4 x 68-byte packed attire, 4 spare)
    SAVE_BLOCKS = 8980,          // + 220 * index: 216-byte profile blocks of wrestler indices 65-83
    SAVE_OPTIONS = 27480,        // 3 bytes: the 9 game options packed (save_options_store)
    SAVE_BUTTONS = 27483,        // 4 x 3 bytes: each pad's button configuration, 3 bits per button
    SAVE_BD910 = 27495,          // 25 bytes copied to / from 0x800BD910
    SAVE_GROUPS = 27720,         // 12 x 23 bytes: the roster groups (14-byte packed name, 9 wrestler indices)
    SAVE_RULES = 28200,          // 4 bytes per custom rule preset (75 and up), bit-packed by type

    // Main-segment tables.
    A_PAD_BUTTONS = 0x800A8760,  // 4 x 9 bytes: each pad's button configuration (input_remap reads bytes 0-7)
    A_OPTIONS = 0x800A9468,      // 9 option bytes (0x800A946A stops instant replays: wrestler replay recorder)
    A_RULES = 0x800AA044,        // 12 bytes: the current rule record (+0: built-ins hold 0-14 in entries 0-14, then
                                 // 0/1/2/13 (a match kind?); custom presets leave the slot id - 75 there; +1-+11 the
                                 // option bytes 0x800AA045-)
    A_GROUPS = 0x800A9990,       // 12 roster groups x 56 bytes: 9 x (u16 roster word, u16 wrestler index), +36 u16
                                 // count, +38 16-char name
    A_BD910 = 0x800BD910,        // 25 bytes saved at SAVE_BD910 (not identified)

    // ovl_a data.
    A_RULE_LAYOUTS = 0x800F5DEC, // u32[6]: per rule type, a list of (byte offset, bit width) pairs ending in width 0
    A_ATTIRE_BITS = 0x800F5E50,  // u8[4]: bit widths of attire +72 / +74 / +75 / +76 (9, 6, 6, 6)
    A_RULE_PRESETS = 0x800F5E78, // 12-byte built-in rule presets: only 57 (ids 0-56) fit before A_BUTTONS_DEFAULT,
                                 // though the code accepts ids up to 74 (57-74 would read 0x800F6124 onward)
    A_BUTTONS_DEFAULT = 0x800F6124, // u8[8]: the default button configuration (0, 1, 5, 3, 2, 4, 7, 6)
};

inline f32 f32_bits(u32 v) { f32 f; std::memcpy(&f, &v, 4); return f; }
inline f64 f64_bits(unsigned long long v) { f64 d; std::memcpy(&d, &v, 8); return d; }

const f64 K_ANGLE_NEG = -0.087890625;                 // 0x801032B0: -360 / 4096
const f64 K_ANGLE = 0.087890625;                      // 0x801032B8: 360 / 4096
inline f64 k_deg_to_rad() { return f64_bits(0x3F91DF45A50DE271ull); }  // 0x801032C0: 0.0174532777... (pi / 180,
                                                      // short in the 7th digit)

inline u32 save_buf() { return mem_u32(A_SAVE_BUF); }

}  // namespace

// ---- menu camera ----

// N64 0x800E20C4: m = a translation to the look-at point (guPositionF with no rotation, scale 1.0, at A_MCAM_LOOK).
void menu_cam_look_matrix(f32 *m) {
    mtx_rotate_xyz(m, 0.0f, 0.0f, 0.0f, 1.0f, mem_f32(A_MCAM_LOOK), mem_f32(A_MCAM_LOOK + 4), mem_f32(A_MCAM_LOOK + 8));
}

// N64 0x800E2120: sets the camera's position (x, y, z) and rotation (rx, ry, rz) in degrees. z and rx arrive as raw
// words in a2 / a3, ry / rz on the stack.
void menu_cam_set(f32 x, f32 y, f32 z, f32 rx, f32 ry, f32 rz) {
    mem_wf32(A_MCAM_POS, x);
    mem_wf32(A_MCAM_POS + 4, y);
    mem_wf32(A_MCAM_POS + 8, z);
    mem_wf32(A_MCAM_ROT, rx);
    mem_wf32(A_MCAM_ROT + 4, ry);
    mem_wf32(A_MCAM_ROT + 8, rz);
}

// N64 0x800E215C: sets the point the camera turns toward; reset != 0 also clears 0x801044D8.
void menu_cam_target_set(f32 x, f32 y, f32 z, s32 reset) {
    mem_wf32(A_MCAM_TARGET, x);
    mem_wf32(A_MCAM_TARGET + 4, y);
    mem_wf32(A_MCAM_TARGET + 8, z);
    if (reset != 0)
        mem_w32(A_MCAM_D8, 0);
}

// N64 0x800E2188: turns the angles at `out` toward `target` as seen from `from`, at most 3 degrees each: pitch =
// -atan2(dy, horizontal distance), yaw = atan2(dx, dz) (ovla_800DF040, 4096ths of a turn, to degrees in double).
// Each difference is wrapped once into -180..180 and, beyond 3, the angle becomes the wanted one -/+ 3 (so it never
// lags more than 3 degrees). out[2] (roll) = 0 (a word store). `unused` is a3 (the one caller passes 10).
void menu_cam_track_angles(u32 out, u32 target, u32 from, s32 unused) {
    (void)unused;
    f32 dx = mem_f32(target) - mem_f32(from);          // f24
    f32 dz = mem_f32(target + 8) - mem_f32(from + 8);  // f20
    f32 dist = sqrtf_n64(dx * dx + dz * dz);
    f32 dy = mem_f32(target + 4) - mem_f32(from + 4);  // f22
    f32 pitch = (f32)((f64)ovla_800DF040((s32)dy, (s32)dist) * K_ANGLE_NEG);  // f20
    f32 yaw = (f32)((f64)ovla_800DF040((s32)dx, (s32)dz) * K_ANGLE);          // f4
    f32 ep = mem_f32(out) - pitch;   // f24
    f32 ey = mem_f32(out + 4) - yaw; // f22
    if (ep < -180.0f)
        ep = ep + 360.0f;
    if (180.0f < ep)
        ep = ep - 360.0f;
    if (ey < -180.0f)
        ey = ey + 360.0f;
    if (180.0f < ey)
        ey = ey - 360.0f;
    if (ep < -3.0f)
        mem_wf32(out, pitch - 3.0f);
    if (3.0f < ep)
        mem_wf32(out, pitch + 3.0f);
    if (ey < -3.0f)
        mem_wf32(out + 4, yaw - 3.0f);
    if (3.0f < ey)
        mem_wf32(out + 4, yaw + 3.0f);
    mem_w32(out + 8, 0);
}

// N64 0x800E2388: builds camera `cam`'s view for a menu scene. m = guPositionF(rotation A_MCAM_ROT, scale 1, at
// A_MCAM_POS); the eye A_MCAM_EYE = m * origin.
// - Tracking on (A_MCAM_BLEND != 0, k = its value): a = m * (0, 0, 500); turns A_MCAM_TRACK toward A_MCAM_TARGET
//   from the position; m' = guPositionF(tracked angles, at the eye), b = m' * (0, 0, 500). Then
//   A_MCAM_SMOOTH = rot + (tracked - rot) * k / 256, the look point = a + (b - a) * k / 256, and the rotation
//   A_MCAM_ROT is replaced by the tracked angles (all single precision, in that order).
// - Off: A_MCAM_SMOOTH = A_MCAM_ROT, the look point = m * (0, 0, 500).
// Then the view: with the field of view A_MCAM_FOV at 33 (the default) camera_view_build_no_horizon with roll A_MCAM_ROT[2] in
// radians (the main segment's own projection); any other value camera_view_build_persp(fov, aspect 4:3, near 100,
// far 4000, scale 1), upright.
void menu_cam_update(u32 cam) {
    f32 m[16];  // sp+48
    mtx_rotate_xyz(m, mem_f32(A_MCAM_ROT), mem_f32(A_MCAM_ROT + 4), mem_f32(A_MCAM_ROT + 8), 1.0f,
                   mem_f32(A_MCAM_POS), mem_f32(A_MCAM_POS + 4), mem_f32(A_MCAM_POS + 8));
    {
        f32 ex, ey, ez;
        mtx_mul_point(m, 0.0f, 0.0f, 0.0f, &ex, &ey, &ez);
        mem_wf32(A_MCAM_EYE, ex);
        mem_wf32(A_MCAM_EYE + 4, ey);
        mem_wf32(A_MCAM_EYE + 8, ez);
    }
    if (mem_s32(A_MCAM_BLEND) != 0) {
        f32 ax, ay, az;  // sp+112..120: 500 ahead along the set rotation
        mtx_mul_point(m, 0.0f, 0.0f, 500.0f, &ax, &ay, &az);
        menu_cam_track_angles(A_MCAM_TRACK, A_MCAM_TARGET, A_MCAM_POS, 10);
        mtx_rotate_xyz(m, mem_f32(A_MCAM_TRACK), mem_f32(A_MCAM_TRACK + 4), mem_f32(A_MCAM_TRACK + 8), 1.0f,
                       mem_f32(A_MCAM_EYE), mem_f32(A_MCAM_EYE + 4), mem_f32(A_MCAM_EYE + 8));
        f32 bx, by, bz;  // sp+124..132: 500 ahead along the tracked angles
        mtx_mul_point(m, 0.0f, 0.0f, 500.0f, &bx, &by, &bz);
        f32 t0 = mem_f32(A_MCAM_TRACK);      // f30
        f32 t1 = mem_f32(A_MCAM_TRACK + 4);  // f28
        f32 t2 = mem_f32(A_MCAM_TRACK + 8);  // f26
        f32 r0 = mem_f32(A_MCAM_ROT);        // f24
        f32 r1 = mem_f32(A_MCAM_ROT + 4);    // f22
        f32 r2 = mem_f32(A_MCAM_ROT + 8);    // f20
        f32 k = (f32)mem_s32(A_MCAM_BLEND);  // f12
        const f32 inv256 = f32_bits(0x3B800000);  // 1 / 256
        f32 d0 = (t0 - r0) * k * inv256;
        f32 d1 = (t1 - r1) * k * inv256;
        f32 d2 = (t2 - r2) * k * inv256;
        f32 dlx = (bx - ax) * k * inv256;
        f32 dly = (by - ay) * k * inv256;
        f32 dlz = (bz - az) * k * inv256;
        mem_wf32(A_MCAM_ROT, t0);
        mem_wf32(A_MCAM_ROT + 4, t1);
        mem_wf32(A_MCAM_ROT + 8, t2);
        mem_wf32(A_MCAM_SMOOTH, r0 + d0);
        mem_wf32(A_MCAM_SMOOTH + 4, r1 + d1);
        mem_wf32(A_MCAM_SMOOTH + 8, r2 + d2);
        mem_wf32(A_MCAM_LOOK, ax + dlx);
        mem_wf32(A_MCAM_LOOK + 4, ay + dly);
        mem_wf32(A_MCAM_LOOK + 8, az + dlz);
    } else {
        mem_wf32(A_MCAM_SMOOTH, mem_f32(A_MCAM_ROT));
        mem_wf32(A_MCAM_SMOOTH + 4, mem_f32(A_MCAM_ROT + 4));
        mem_wf32(A_MCAM_SMOOTH + 8, mem_f32(A_MCAM_ROT + 8));
        f32 lx, ly, lz;
        mtx_mul_point(m, 0.0f, 0.0f, 500.0f, &lx, &ly, &lz);
        mem_wf32(A_MCAM_LOOK, lx);
        mem_wf32(A_MCAM_LOOK + 4, ly);
        mem_wf32(A_MCAM_LOOK + 8, lz);
    }
    s32 fov = mem_s32(A_MCAM_FOV);
    if (fov == 33) {
        f32 roll = (f32)((f64)mem_f32(A_MCAM_ROT + 8) * k_deg_to_rad());
        camera_view_build_no_horizon(cam, roll, mem_f32(A_MCAM_EYE), mem_f32(A_MCAM_EYE + 4), mem_f32(A_MCAM_EYE + 8),
                  mem_f32(A_MCAM_LOOK), mem_f32(A_MCAM_LOOK + 4), mem_f32(A_MCAM_LOOK + 8));
    } else {
        camera_view_build_persp(cam, (f32)fov, f32_bits(0x3FAAAAAB) /* 4 / 3 */, 100.0f, 4000.0f, 1.0f,
                                mem_f32(A_MCAM_EYE), mem_f32(A_MCAM_EYE + 4), mem_f32(A_MCAM_EYE + 8),
                                mem_f32(A_MCAM_LOOK), mem_f32(A_MCAM_LOOK + 4), mem_f32(A_MCAM_LOOK + 8));
    }
}

// N64 0x800E2784: vec3_set(out, x, y, z) passed straight through (the floats as raw words in a1-a3).
void menu_vec3_set(u32 out, f32 x, f32 y, f32 z) { vec3_set(out, x, y, z); }

// ---- rule presets ----

// N64 0x800E27A0: packs the 12-byte rule record `rules` into 4 bytes at `buf` (cleared first), LSB-first: `type`
// in 4 bits, then for each (offset, width) pair of layout A_RULE_LAYOUTS[type] until a width of 0, rules[offset] in
// width bits. Layout 0 (singles-like): +1 3 bits, +2 2, +3-+6 1 each, +7 2, +8 2, +9 1.
void rules_preset_pack(u32 buf, u32 rules, s32 type) {
    u32 e = mem_u32(A_RULE_LAYOUTS + (u32)(type << 2));  // s1
    s32 pos = 0;  // sp+16
    mem_zero(buf, 4);
    bits_write_lsb((u32)type, 4, buf, &pos);
    for (; mem_u8(e + 1) != 0; e += 2)
        bits_write_lsb(mem_u8(rules + mem_u8(e)), mem_u8(e + 1), buf, &pos);
}

// N64 0x800E2838: the reverse of rules_preset_pack: rules[0] = the 4-bit type, then the type's layout's fields.
void rules_preset_unpack(u32 buf, u32 rules) {
    s32 pos = 0;  // sp+16
    u32 type = bits_read_lsb(4, buf, &pos);
    mem_w8(rules, (u8)type);
    u32 e = mem_u32(A_RULE_LAYOUTS + ((type & 0xFF) << 2));  // s0
    for (; mem_u8(e + 1) != 0; e += 2) {
        u32 v = bits_read_lsb(mem_u8(e + 1), buf, &pos);
        mem_w8(rules + mem_u8(e), (u8)v);
    }
}

// ---- attires ----

// N64 0x800E28C8: unpacks a 68-byte saved attire into the 78-byte attire record: packed +45 (23 bytes, the packed
// appearance) to +49; the names from 7-bit text: 20 chars from +0 to +0, 10 from +18 to +21, 16 from +27 to +32;
// then from the 4 bytes at +41 (LSB first, widths A_ATTIRE_BITS = 9, 6, 6, 6): u16 +72 (the size value), +74,
// +75 (the theme entry) and +76.
void attire_unpack(u32 packed, u32 attire) {
    s32 pos = 0;  // sp+16
    mem_copy(packed + 45, attire + 49, 23);
    text_unpack7(attire, packed, 20);
    text_unpack7(attire + 21, packed + 18, 10);
    text_unpack7(attire + 32, packed + 27, 16);
    u32 bits = packed + 41;
    mem_w16(attire + 72, (u16)bits_read_lsb(mem_u8(A_ATTIRE_BITS), bits, &pos));
    mem_w8(attire + 74, (u8)bits_read_lsb(mem_u8(A_ATTIRE_BITS + 1), bits, &pos));
    mem_w8(attire + 75, (u8)bits_read_lsb(mem_u8(A_ATTIRE_BITS + 2), bits, &pos));
    mem_w8(attire + 76, (u8)bits_read_lsb(mem_u8(A_ATTIRE_BITS + 3), bits, &pos));
}

// N64 0x800E299C: packs the 78-byte attire record into the 68-byte saved form (attire_unpack's reverse); the 4
// bit-field bytes at +41 are cleared first.
void attire_pack(u32 packed, u32 attire) {
    s32 pos = 0;  // sp+16
    mem_copy(attire + 49, packed + 45, 23);
    text_pack7(packed, attire, 20);
    text_pack7(packed + 18, attire + 21, 10);
    text_pack7(packed + 27, attire + 32, 16);
    u32 bits = packed + 41;
    mem_zero(bits, 4);
    bits_write_lsb(mem_u16(attire + 72), mem_u8(A_ATTIRE_BITS), bits, &pos);
    bits_write_lsb(mem_u8(attire + 74), mem_u8(A_ATTIRE_BITS + 1), bits, &pos);
    bits_write_lsb(mem_u8(attire + 75), mem_u8(A_ATTIRE_BITS + 2), bits, &pos);
    bits_write_lsb(mem_u8(attire + 76), mem_u8(A_ATTIRE_BITS + 3), bits, &pos);
}

// N64 0x800E2A7C: copies a 216-byte profile block src -> dst (as two copies, 184 then 32 bytes).
void block216_copy(u32 src, u32 dst) {
    mem_copy(src, dst, 184);
    mem_copy(src + 184, dst + 184, 32);
}

// N64 0x800E2AC0: the same copy the other way: src -> dst with the destination first.
void block216_copy_from(u32 dst, u32 src) {
    mem_copy(src, dst, 184);
    mem_copy(src + 184, dst + 184, 32);
}

// ---- button configuration ----

// N64 0x800E2B0C: a pad's 9-byte button configuration = the default A_BUTTONS_DEFAULT (8 bytes) and byte 8 = 10.
void buttons_default_set(u32 cfg) {
    s32 i = 0;
    for (; i < 8; i++)
        mem_w8(cfg + (u32)i, mem_u8(A_BUTTONS_DEFAULT + (u32)i));
    mem_w8(cfg + (u32)i, 10);
}

// N64 0x800E2B44: the 12-byte rule record of preset `id` into dst: 0-74 the built-in presets (A_RULE_PRESETS +
// 12 * id; only 0-56 are real records, 57-74 would overlap 0x800F6124 / 0x800F6134, presumably never used); 75 and up the custom ones, unpacked from the save (SAVE_RULES + 4 * (id - 75)), after which dst[0] is
// overwritten with id - 75 (replacing the unpacked type, as the original does).
void rules_preset_get(s32 id, u32 dst) {
    if (!(id < 75)) {
        id -= 75;
        rules_preset_unpack(save_buf() + (u32)((id << 2) + SAVE_RULES), dst);
        mem_w8(dst, (u8)id);
    } else {
        mem_copy(A_RULE_PRESETS + (u32)(id * 12), dst, 12);
    }
}

// N64 0x800E2BC0: loads rule preset `id` as the current rules (0x800AA044, the record match_rules_build reads).
void rules_preset_load(s32 id) { rules_preset_get(id, A_RULES); }

// N64 0x800E2BE0: resets pad `pad`'s button configuration (0x800A8760 + 9 * pad) to the default.
void pad_buttons_default(s32 pad) { buttons_default_set(A_PAD_BUTTONS + (u32)(pad * 9)); }

// ---- save buffer: settings ----

// N64 0x800E2C0C: loads the settings from the save buffer: options and button configurations, the 25 bytes of
// 0x800BD910, ovla_800E451C's two values, and the roster groups. Returns 0.
s32 save_settings_load() {
    save_options_load();
    save_bd910_load();
    ovla_800E451C();
    save_groups_load();
    return 0;
}

// N64 0x800E2C44: stores 0x800BD910 (25 bytes) into the save and writes it (returns flash_save_write's result).
s32 save_bd910_store() {
    mem_copy(A_BD910, save_buf() + SAVE_BD910, 25);
    return flash_save_write();
}

// N64 0x800E2C7C: 0x800BD910 (25 bytes) from the save.
void save_bd910_load() { mem_copy(save_buf() + SAVE_BD910, A_BD910, 25); }

// N64 0x800E2CAC: packs the options and the four pads' button configurations into the save and writes it.
// Options (3 bytes at SAVE_OPTIONS, little-endian): 0x800A9468 bits 0-2, 9469 bit 3, 946A bit 4, 946B bit 5, 946C
// bit 6, 946D bits 7-9, 946E bits 10-11, 946F bits 12-15, 9470 bits 16-17. Each pad (3 bytes at SAVE_BUTTONS + 3p):
// its configuration bytes 0-7 in 3 bits each (byte 8 is not saved). Returns flash_save_write's result.
s32 save_options_store() {
    u32 save = save_buf();
    u32 v = (mem_u8(A_OPTIONS) & 7) | (mem_u8(A_OPTIONS + 1) & 1) << 3 | (mem_u8(A_OPTIONS + 2) & 1) << 4 |
            (mem_u8(A_OPTIONS + 3) & 1) << 5 | (mem_u8(A_OPTIONS + 4) & 1) << 6 | (mem_u8(A_OPTIONS + 5) & 7) << 7 |
            (mem_u8(A_OPTIONS + 6) & 3) << 10 | (mem_u8(A_OPTIONS + 7) & 0xF) << 12 |
            (mem_u8(A_OPTIONS + 8) & 3) << 16;
    mem_w8(save + SAVE_OPTIONS, (u8)v);
    mem_w8(save + SAVE_OPTIONS + 1, (u8)(v >> 8));
    mem_w8(save + SAVE_OPTIONS + 2, (u8)(v >> 16));
    for (s32 p = 0; p < 4; p++) {
        u32 cfg = A_PAD_BUTTONS + (u32)(p * 9);
        u32 dst = save_buf() + (u32)(SAVE_BUTTONS + 3 * p);
        u32 w = 0;
        for (s32 i = 0; i < 8; i++)
            w |= (u32)(mem_u8(cfg + (u32)i) & 7) << (3 * i);
        mem_w8(dst, (u8)w);
        mem_w8(dst + 1, (u8)(w >> 8));
        mem_w8(dst + 2, (u8)(w >> 16));
    }
    return flash_save_write();
}

// N64 0x800E2E88: save_options_store's reverse: the 9 option bytes and the four pads' button bytes 0-7 from the
// save (byte 8 of each configuration is left alone).
void save_options_load() {
    u32 save = save_buf();
    u32 v = mem_u8(save + SAVE_OPTIONS) | (u32)mem_u8(save + SAVE_OPTIONS + 1) << 8 |
            (u32)mem_u8(save + SAVE_OPTIONS + 2) << 16;
    mem_w8(A_OPTIONS, (u8)(v & 7));
    mem_w8(A_OPTIONS + 1, (u8)(v >> 3 & 1));
    mem_w8(A_OPTIONS + 2, (u8)(v >> 4 & 1));
    mem_w8(A_OPTIONS + 3, (u8)(v >> 5 & 1));
    mem_w8(A_OPTIONS + 4, (u8)(v >> 6 & 1));
    mem_w8(A_OPTIONS + 5, (u8)(v >> 7 & 7));
    mem_w8(A_OPTIONS + 6, (u8)(v >> 10 & 3));
    mem_w8(A_OPTIONS + 7, (u8)(v >> 12 & 0xF));
    mem_w8(A_OPTIONS + 8, (u8)(v >> 16 & 3));
    for (s32 p = 0; p < 4; p++) {
        u32 src = save_buf() + (u32)(SAVE_BUTTONS + 3 * p);
        u32 w = mem_u8(src) | (u32)mem_u8(src + 1) << 8 | (u32)mem_u8(src + 2) << 16;
        u32 cfg = A_PAD_BUTTONS + (u32)(p * 9);
        for (s32 i = 0; i < 7; i++)
            mem_w8(cfg + (u32)i, (u8)(w >> (3 * i) & 7));
        mem_w8(cfg + 7, (u8)(w >> 21));  // no mask: the word has 24 bits
    }
}

// ---- save buffer: roster groups ----

// N64 0x800E3020: packs the 12 roster groups (0x800A9990) into the save (SAVE_GROUPS, 276 bytes cleared first),
// 23 bytes each: the 16-char name as 7-bit text (14 bytes), then the low byte of each of the 9 entries' wrestler
// index (u16 +2).
void save_groups_pack() {
    u32 dst = save_buf() + SAVE_GROUPS;  // s0
    u32 grp = A_GROUPS;                  // s1
    mem_zero(dst, 276);
    for (s32 g = 0; g < 12; g++, dst += 23, grp += 56) {
        text_pack7(dst, grp + 38, 16);
        for (s32 i = 0; i < 9; i++)
            mem_w8(dst + 14 + (u32)i, (u8)mem_u16(grp + 2 + (u32)(i * 4)));
    }
}

// N64 0x800E30B8: save_groups_pack, then writes the save (returns flash_save_write's result).
s32 save_groups_store() {
    save_groups_pack();
    return flash_save_write();
}

// N64 0x800E30DC: the 12 roster groups from the save (save_groups_pack's reverse; 672 bytes cleared first): the
// name, and for each nonzero wrestler index its u16 +2 = the index, +0 = wrestler_roster_word(index), count (+36)
// + 1; a 0 clears both halves of the entry.
void save_groups_load() {
    u32 grp = A_GROUPS;                  // s4
    u32 src = save_buf() + SAVE_GROUPS;  // s3
    u32 count = A_GROUPS + 36;           // s2
    mem_zero(grp, 672);
    for (s32 g = 0; g < 12; g++, src += 23, count += 56, grp += 56) {
        text_unpack7(grp + 38, src, 16);
        mem_w16(count, 0);
        u32 e = grp;  // s0
        for (s32 i = 0; i < 9; i++, e += 4) {
            u8 id = mem_u8(src + 14 + (u32)i);
            if (id != 0) {
                mem_w16(e + 2, id);
                mem_w16(e, (u16)wrestler_roster_word(id));
                mem_w16(count, (u16)(mem_u16(count) + 1));
            } else {
                mem_w16(e + 2, 0);
                mem_w16(e, 0);
            }
        }
    }
}

// ---- save buffer: a wrestler's attires and profile block ----

// N64 0x800E31C4: stores the wrestler of roster word `roster`: its four attires packed (attire_pack, 68 bytes each)
// and, for wrestler indices 65 and up, its 216-byte profile block (roster_blocks_ptr). Indices below 84 go to the
// save buffer (attires at 276 * (index - 1), the block at 8980 + 220 * index) and the save is written
// (flash_save_write, also for indices below 65); 84 and up go to the buffer at 0x80104BD0 (attires at 276 *
// (index - 84), the block at 4968 + 220 * (index - 84), always) with no write. No meaningful return value (v0 is
// flash_save_write's result on the first path, left over from mem_copy on the second).
void save_wrestler_store(s32 roster) {
    s32 idx = roster_wrestler_index(roster);  // s1
    if (idx < 84) {
        u32 dst = save_buf() + (u32)(idx * 276 - 276);
        for (s32 k = 0; k < 4; k++, dst += 68)
            attire_pack(dst, attire_ptr(idx, k));
        if (!(idx < 65)) {
            u32 blk = save_buf() + (u32)(idx * 220 + SAVE_BLOCKS);
            block216_copy_from(blk, roster_blocks_ptr(roster));
        }
        flash_save_write();
    } else {
        u32 dst = mem_u32(A_SAVE_BUF_EXTRA) + (u32)(idx * 276 - 23184);
        for (s32 k = 0; k < 4; k++, dst += 68)
            attire_pack(dst, attire_ptr(idx, k));
        u32 blk = mem_u32(A_SAVE_BUF_EXTRA) + (u32)(idx * 220 - 13512);
        block216_copy_from(blk, roster_blocks_ptr(roster));
    }
}

// N64 0x800E3330: save_wrestler_store without the save write (only packs into the buffers).
void save_wrestler_pack(s32 roster) {
    s32 idx = roster_wrestler_index(roster);  // s1
    u32 blk;
    if (idx < 84) {
        u32 dst = save_buf() + (u32)(idx * 276 - 276);
        for (s32 k = 0; k < 4; k++, dst += 68)
            attire_pack(dst, attire_ptr(idx, k));
        if (idx < 65)
            return;
        blk = save_buf() + (u32)(idx * 220 + SAVE_BLOCKS);
    } else {
        u32 dst = mem_u32(A_SAVE_BUF_EXTRA) + (u32)(idx * 276 - 23184);
        for (s32 k = 0; k < 4; k++, dst += 68)
            attire_pack(dst, attire_ptr(idx, k));
        blk = mem_u32(A_SAVE_BUF_EXTRA) + (u32)(idx * 220 - 13512);
    }
    block216_copy_from(blk, roster_blocks_ptr(roster));
}

}  // namespace nm
