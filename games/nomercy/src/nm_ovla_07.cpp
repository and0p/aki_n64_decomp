// ovl_a (0x800E0C84-0x800E20C4): display-list builders that load a resource-cache image's palette, a text
// bitmap (whole or a band of rows) or an arbitrary texture tile, a resource-cache counter, and the menu camera
// path player: six keyframed channels (eye x/y/z, target x/y/z) moved between named camera positions.
// Static decomp from the asm, not yet run against a recording; nothing calls these yet.
#include "nm_ovla_07.h"
#include "nm_main_mesh_tex.h"
#include "nm_main_text_objects.h"

namespace nm {

namespace {

enum : u32 {
    // ovl_a data / bss (these addresses mean something else while another overlay is in the first slot).
    A_DL_TLUT16 = 0x800F5540,     // static display list: pipesync, 16-colour palette load from 0x800F5520, TLUT
                                  // mode IA16 (E3001001 0000C000), end
    A_CAM_800F5590 = 0x800F5590,  // s32: set to 33 by cam_path_init (initial value 33; purpose not known)
    A_CAM_TARGET_ID = 0x800F5594, // s32: the position id cam_path_snap last jumped to (-1 none)
    A_CAM_TABLE = 0x80104470,     // u32: the path table: 8-byte entries {u32 tracks (6 key-list pointers), u16 +4
                                  // from id, u16 +6 to id}, ended by tracks == 0
    A_CAM_APPLIED = 0x80104478,   // f32[3] eye, then (+12) target: what ovla_800E2120 stored
    A_CAM_LATCH = 0x801044A8,     // f32[3]: eye channels copied on the first update of a path
    A_CAM_801044C0 = 0x801044C0,  // f32[3]: read by cam_path_applied (not written here)
    A_CAM_801044CC = 0x801044CC,  // s32: cleared on the first update of a path
    A_CAM_801044D0 = 0x801044D0,  // s32: cleared on the first update of a path
    A_CAM_ENTRY = 0x801044D4,     // s32: index of the table entry being played
    A_CAM_STARTED = 0x801044D8,   // s32: 0 at a path's start, -1 once cam_path_update has applied it
    A_CAM_TIME = 0x801044F8,      // s32[6]: each channel's time
    A_CAM_COUNT = 0x80104510,     // s32[6]: each channel's key count
    A_CAM_DIR = 0x80104528,       // s32[6]: each channel's direction (1 forward, -1 backward, 0 stopped)
    A_CAM_VALUE = 0x80104540,     // f32[6]: each channel's current value (eye x/y/z, target x/y/z)
    A_CAM_TANGENTS = 0x80104560,  // 6 x 256 bytes: each channel's spline tangents (32 doubles)
    A_CAM_STEP = 0x801064C0,      // s32: time step added per update (frame time; written elsewhere)
    A_RES_CACHE = 0x80104D30,     // the resource cache: 128 entries of 16 bytes {+0 key (-1 free), +4 data,
                                  // +8 reference count, +12 flags (1 file, 2 text)}
};

// A text slot (nm_main_text_objects.cpp): +4 the 4-bit bitmap, +12 s16 pitch (pixels), +14 s16 rows.
enum : u32 { T_BITMAP = 4, T_PITCH = 12, T_ROWS = 14 };

// A key: {s16 +0 value, s16 +2 time}; a list ends with time 32767.
enum : u32 { KEY_VALUE = 0, KEY_TIME = 2, KEY_SIZE = 4 };

// The load-block word count, as the original computes it twice (C division by 16 rounding toward zero).
inline s32 div16(s32 v) { return (v < 0 ? v + 15 : v) >> 4; }

// The common tail of dl_load_text_bitmap / dl_load_text_bitmap_key: loads the text slot's 4-bit bitmap as 16-bit
// words into TMEM by load block and sets tile 0 to CI4 over it. Returns the advanced list pointer.
void text_bitmap_load(u32 *dl, u32 rec) {
    u32 p = *dl;
    mem_w32(p + 0, 0xFD500000);                       // G_SETTIMG CI 16-bit
    mem_w32(p + 8, 0xF5500000);                       // G_SETTILE CI 16-bit, tile 7
    mem_w32(p + 12, 0x07000000);
    mem_w32(p + 16, 0xE6000000);                      // G_RDPLOADSYNC
    mem_w32(p + 20, 0);
    mem_w32(p + 24, 0xF3000000);                      // G_LOADBLOCK tile 7
    mem_w32(p + 4, mem_u32(rec + T_BITMAP) - 0x80000000);   // the bitmap (physical)
    s32 pitch = mem_s16(rec + T_PITCH);
    s32 words = div16(pitch);
    s32 num = 2048;
    if (words > 0)
        num = words + 2047;
    s32 lrs = ((mem_s16(rec + T_PITCH) * mem_s16(rec + T_ROWS) + 3) >> 2) - 1;
    if (lrs >= 2048)
        lrs = 2047;
    u32 hi = (((u32)lrs & 0xFFF) << 12) | 0x07000000;
    u32 dxt;
    if (div16(pitch) > 0)
        dxt = (u32)(num / div16(pitch)) & 0xFFF;
    else
        dxt = (u32)num & 0xFFF;
    mem_w32(p + 28, hi | dxt);                         //   texels - 1 (2047 cap), dxt
    u32 q = p + 32;
    mem_w32(q + 0, 0xE7000000);                        // G_RDPPIPESYNC
    mem_w32(q + 4, 0);
    mem_w32(q + 16, 0xF2000000);                       // G_SETTILESIZE tile 0
    mem_w32(q + 12, 0);
    s32 line = ((((s32)(s16)mem_u16(rec + T_PITCH)) >> 1) + 7) >> 3;
    mem_w32(q + 8, (((u32)line & 0x1FF) << 9) | 0xF5400000);   // G_SETTILE CI 4-bit, tile 0, line
    s32 w = mem_s16(rec + T_PITCH);
    s32 h = mem_s16(rec + T_ROWS);
    mem_w32(q + 20, ((((u32)(w - 1) << 2) & 0xFFF) << 12) | (((u32)(h - 1) << 2) & 0xFFF));  // (pitch-1, rows-1)
    *dl = q + 24;
}

}  // namespace

// N64 0x800E0C84: appends a palette load for resource-cache image `id` (ovla_800E0680: the record's palette at
// +16, the pixels after its +10 u16 colour count) to *dl: G_SETTIMG RGBA16 of the palette, tile sync, G_SETTILE
// tile 7 TMEM 0x100, load sync, G_LOADTLUT of 256 colours when the record's +8 u8 is 8 (CI8) else 16 (CI4), pipe
// sync (48 bytes). Returns the pixel address, or 0 (nothing written) when the resource is missing.
u32 dl_load_image_tlut(u32 *dl, s32 id) {
    u32 p = *dl;
    u32 pixels = 0, palette = 0;   // the original's sp+16 / sp+20
    u32 rec = ovla_800E0680(id, &pixels, &palette);
    if (rec == 0)
        return 0;
    u32 tlut = (mem_u8(rec + 8) == 8) ? 0x073FC000 : 0x0703C000;   // tile 7, 256 or 16 colours
    mem_w32(p + 0, 0xFD100000);               // G_SETTIMG RGBA 16-bit
    mem_w32(p + 4, palette - 0x80000000);     //   the palette (physical)
    mem_w32(p + 8, 0xE8000000);               // G_RDPTILESYNC
    mem_w32(p + 12, 0);
    mem_w32(p + 20, 0x07000000);              // G_SETTILE tile 7, TMEM 0x100
    mem_w32(p + 16, 0xF5000100);
    mem_w32(p + 24, 0xE6000000);              // G_RDPLOADSYNC
    mem_w32(p + 28, 0);
    mem_w32(p + 32, 0xF0000000);              // G_LOADTLUT
    mem_w32(p + 36, tlut);
    mem_w32(p + 40, 0xE7000000);              // G_RDPPIPESYNC
    mem_w32(p + 44, 0);
    *dl = p + 48;
    return pixels;
}

// N64 0x800E0DAC: appends G_DL 0x000F5540 (A_DL_TLUT16: loads the 16-colour palette at 0x800F5520 and sets TLUT
// mode IA16) to *dl.
void dl_call_tlut16_800F5540(u32 *dl) {
    u32 p = *dl;
    mem_w32(p + 0, 0xDE000000);               // G_DL
    mem_w32(p + 4, A_DL_TLUT16 - 0x80000000);
    *dl = p + 8;
}

// N64 0x800E0DD4: an empty display-list hook: reads *dl into a dead stack slot and returns 0.
s32 ovla_stub_800E0DD4(u32 *dl) {
    (void)dl;
    return 0;
}

// N64 0x800E0DEC: identical to ovla_stub_800E0DD4: returns 0.
s32 ovla_stub_800E0DEC(u32 *dl) {
    (void)dl;
    return 0;
}

// N64 0x800E0E04: draws-setup for a text bitmap. id >= 0 is a string / number key, made a text key with
// (id & 0x3FFFFF) | 0xC0000000; id < 0 is passed as is. Acquires it from the resource cache (ovla_800DF3BC, text
// flags `flags`); missing: returns 0. flags >= 0 first appends the text TLUT list (text_dl_tlut). Then loads the
// slot's 4-bit bitmap by load block (as CI 16-bit texels: pitch * rows / 4, cap 2048) and sets tile 0 to CI4,
// size (pitch, rows) (56 more bytes). Returns the text slot.
u32 dl_load_text_bitmap(u32 *dl, s32 id, s32 flags) {
    u32 local = *dl;   // the original's sp+16 copy of the list pointer
    s32 key = id;
    if (id >= 0)
        key = (s32)(((u32)id & 0x003FFFFF) | 0xC0000000);
    u32 rec = ovla_800DF3BC(key, flags);
    if (rec == 0)
        return 0;
    if (flags >= 0)
        text_dl_tlut(&local);
    text_bitmap_load(&local, rec);
    *dl = local;
    return rec;
}

// N64 0x800E1024: dl_load_text_bitmap for a key that is always masked: acquires (key & 0x3FFFFF) through
// ovla_800DF4D0 (which ORs in 0xC0000000), so a negative key is not passed through. Otherwise the same.
u32 dl_load_text_bitmap_key(u32 *dl, s32 key, s32 flags) {
    u32 local = *dl;
    u32 rec = ovla_800DF4D0((s32)((u32)key & 0x003FFFFF), flags);
    if (rec == 0)
        return 0;
    if (flags >= 0)
        text_dl_tlut(&local);
    text_bitmap_load(&local, rec);
    *dl = local;
    return rec;
}

// N64 0x800E1230: for a text key id (< 0 only; id >= 0 returns 0 without acquiring) acquires it with `flags`
// (the third argument is unused) and appends only the text TLUT list. Returns the text slot or 0.
u32 dl_text_tlut_only(u32 *dl, s32 id, s32 unused, s32 flags) {
    (void)unused;
    u32 local = *dl;
    if (id >= 0)
        return 0;
    u32 rec = ovla_800DF3BC(id, flags);
    if (rec == 0)
        return 0;
    text_dl_tlut(&local);
    *dl = local;
    return rec;
}

// N64 0x800E129C: loads rows [row, row + rows) of text `id`'s 4-bit bitmap (id < 0 only, acquired with flags 0;
// else returns 0) as 8-bit texels by load tile, then sets tile 0 to CI4 over them (56 bytes): G_SETTIMG CI 8-bit
// width pitch / 2 (the bitmap address as stored, not made physical), G_SETTILE CI 8-bit tile 7, load sync,
// G_LOADTILE tile 7 (0, row) - ((pitch - 1) / 2, row + rows - 1), pipe sync, G_SETTILE CI 4-bit tile 0,
// G_SETTILESIZE tile 0 (0, row) - (pitch - 1, row + rows - 1). Returns the text slot.
u32 dl_load_text_rows(u32 *dl, s32 id, s32 row, s32 rows) {
    u32 p = *dl;
    if (id >= 0)
        return 0;
    u32 rec = ovla_800DF3BC(id, 0);
    if (rec == 0)
        return 0;
    s32 half = ((s32)(s16)mem_u16(rec + T_PITCH)) >> 1;
    mem_w32(p + 0, (((u32)(half - 1)) & 0xFFF) | 0xFD480000);   // G_SETTIMG CI 8-bit, width pitch / 2
    mem_w32(p + 4, mem_u32(rec + T_BITMAP));
    u32 t_lo = ((u32)(row + rows - 1) << 2) & 0xFFF;            // lrt
    mem_w32(p + 12, 0x07000000);
    s32 line = ((((s32)(s16)mem_u16(rec + T_PITCH)) >> 1) + 7) >> 3;
    mem_w32(p + 8, (((u32)line & 0x1FF) << 9) | 0xF5480000);    // G_SETTILE CI 8-bit, tile 7, line
    mem_w32(p + 16, 0xE6000000);                                 // G_RDPLOADSYNC
    mem_w32(p + 20, 0);
    u32 ult = ((u32)row << 2) & 0xFFF;
    mem_w32(p + 24, ult | 0xF4000000);                           // G_LOADTILE (0, row)
    mem_w32(p + 28, ((((u32)(mem_s16(rec + T_PITCH) - 1) << 1) & 0xFFF) << 12) | (t_lo | 0x07000000));
    mem_w32(p + 32, 0xE7000000);                                 // G_RDPPIPESYNC
    mem_w32(p + 36, 0);
    mem_w32(p + 44, 0);
    line = ((((s32)(s16)mem_u16(rec + T_PITCH)) >> 1) + 7) >> 3;
    mem_w32(p + 40, (((u32)line & 0x1FF) << 9) | 0xF5400000);   // G_SETTILE CI 4-bit, tile 0
    mem_w32(p + 48, ult | 0xF2000000);                           // G_SETTILESIZE tile 0 (0, row)
    mem_w32(p + 52, ((((u32)(mem_s16(rec + T_PITCH) - 1) << 2) & 0xFFF) << 12) | t_lo);
    *dl = p + 56;
    return rec;
}

// N64 0x800E1448: appends a tile load of image `img` (width `width` texels) covering texels (uls, ult) -
// (lrs, lrt) to *dl and sets tile 0 over it, clamped in s and t (56 bytes). depth 1: IA 8-bit; 2: RGBA 16-bit;
// anything else: 4-bit, loaded as IA 8-bit at half width (s coordinates halved) and set as IA 4-bit. The fifth
// argument is never read. Words: G_SETTIMG, G_SETTILE tile 7 (07080200: clamp s / t), load sync, G_LOADTILE tile 7,
// pipe sync, G_SETTILE tile 0 (00080200), G_SETTILESIZE tile 0.
void dl_load_tile(u32 *dl, u32 img, s32 depth, s32 width, s32 unused, s32 uls, s32 ult, s32 lrs, s32 lrt) {
    (void)unused;
    u32 p = *dl;
    u32 c_timg = p, c_tile7 = p + 8, c_lsync = p + 16, c_load = p + 24, c_psync = p + 32, c_tile0 = p + 40,
        c_size = p + 48;
    *dl = p + 56;   // (stored last in the original; nothing reads it in between)
    if (depth == 1 || depth == 2) {
        u32 tile;
        if (depth == 1) {
            mem_w32(c_timg, (((u32)(width - 1)) & 0xFFF) | 0xFD680000);   // G_SETTIMG IA 8-bit
            mem_w32(c_timg + 4, img - 0x80000000);
            tile = (((u32)((lrs - uls + 8) >> 3) & 0x1FF) << 9) | 0xF5680000;   // IA 8-bit, line
        } else {
            mem_w32(c_timg, (((u32)(width - 1)) & 0xFFF) | 0xFD100000);   // G_SETTIMG RGBA 16-bit
            mem_w32(c_timg + 4, img - 0x80000000);
            tile = (((u32)((((lrs - uls) << 1) + 9) >> 3) & 0x1FF) << 9) | 0xF5100000;   // RGBA 16-bit, line
        }
        mem_w32(c_tile7, tile);
        mem_w32(c_tile7 + 4, 0x07080200);     // tile 7, clamp t / s
        mem_w32(c_lsync, 0xE6000000);         // G_RDPLOADSYNC
        mem_w32(c_lsync + 4, 0);
        u32 s0 = (((u32)uls << 2) & 0xFFF) << 12;
        u32 t0 = ((u32)ult << 2) & 0xFFF;
        mem_w32(c_load, t0 | 0xF4000000 | s0);        // G_LOADTILE (uls, ult)
        u32 s1 = (((u32)lrs << 2) & 0xFFF) << 12;
        u32 t1 = ((u32)lrt << 2) & 0xFFF;
        mem_w32(c_load + 4, s1 | (t1 | 0x07000000));  //   tile 7 (lrs, lrt)
        mem_w32(c_psync, 0xE7000000);         // G_RDPPIPESYNC
        mem_w32(c_psync + 4, 0);
        mem_w32(c_tile0, tile);               // the same G_SETTILE word, tile 0
        mem_w32(c_tile0 + 4, 0x00080200);
        mem_w32(c_size, s0 | (t0 | 0xF2000000));      // G_SETTILESIZE tile 0 (uls, ult) - (lrs, lrt)
        mem_w32(c_size + 4, s1 | t1);
        return;
    }
    // 4-bit: loaded as 8-bit texels at half the width.
    mem_w32(c_timg, (((u32)((width >> 1) - 1)) & 0xFFF) | 0xFD680000);   // G_SETTIMG IA 8-bit, width / 2
    mem_w32(c_timg + 4, img - 0x80000000);
    u32 line = (((u32)((((lrs - uls + 1) >> 1) + 7) >> 3)) & 0x1FF) << 9;
    mem_w32(c_tile7, line | 0xF5680000);      // G_SETTILE IA 8-bit, tile 7
    u32 hs0 = (((u32)uls << 1) & 0xFFF) << 12;
    mem_w32(c_tile7 + 4, 0x07080200);
    mem_w32(c_lsync, 0xE6000000);             // G_RDPLOADSYNC
    mem_w32(c_lsync + 4, 0);
    u32 t0 = ((u32)ult << 2) & 0xFFF;
    mem_w32(c_load, hs0 | (t0 | 0xF4000000)); // G_LOADTILE (uls / 2, ult)
    u32 hs1 = (((u32)lrs << 1) & 0xFFF) << 12;
    u32 t1 = ((u32)lrt << 2) & 0xFFF;
    mem_w32(c_load + 4, hs1 | (t1 | 0x07000000));   //   tile 7 (lrs / 2, lrt)
    mem_w32(c_psync, 0xE7000000);             // G_RDPPIPESYNC
    u32 s0 = (((u32)uls << 2) & 0xFFF) << 12;
    mem_w32(c_psync + 4, 0);
    mem_w32(c_tile0, line | 0xF5600000);      // G_SETTILE IA 4-bit, tile 0
    mem_w32(c_tile0 + 4, 0x00080200);
    mem_w32(c_size, s0 | (t0 | 0xF2000000));  // G_SETTILESIZE tile 0 (uls, ult) - (lrs, lrt)
    mem_w32(c_size + 4, ((((u32)lrs << 2) & 0xFFF) << 12) | t1);
}

// N64 0x800E1768: counts the resource cache's 128 entries (A_RES_CACHE): unloaded != 0 counts those whose data
// (+4) is 0, else those that are free (+0 == -1).
s32 res_cache_count(s32 unloaded) {
    s32 free_n = 0, nodata = 0;
    u32 e = A_RES_CACHE;
    for (s32 i = 0; i < 128; i++, e += 16) {
        free_n += (mem_u32(e + 0) == 0xFFFFFFFF) ? 1 : 0;
        nodata += (mem_u32(e + 4) == 0) ? 1 : 0;
    }
    return unloaded != 0 ? nodata : free_n;
}

// N64 0x800E17C0: the number of keys in a key list (4-byte keys {s16 value, s16 time}) before the one whose time
// is 32767.
s32 cam_keys_count(u32 keys) {
    s32 n = 0;
    while (mem_s16(keys + KEY_TIME) != 32767) {
        keys += KEY_SIZE;
        n++;
    }
    return n;
}

// N64 0x800E17EC: evaluates key list `keys` (count keys) at time t into the f32 at `out`. Past the last key's
// time (no key with time >= t): the last key's value, returns 0 (finished). Two keys: linear,
// k0 + (k1 - k0) * t / k1.time in doubles (it divides by the second key's time, not the span). More: the cubic
// spline ovla_800DEF28 with channel `channel`'s tangent table (A_CAM_TANGENTS + channel * 256). Returns -1 while
// running.
s32 cam_keys_eval(u32 keys, s32 count, s32 t, u32 out, s32 channel) {
    s32 i = 0;
    if (count > 0) {
        u32 k = keys;
        while (mem_s16(k + KEY_TIME) < t) {
            i++;
            if (i >= count)
                break;
            k += KEY_SIZE;
        }
    }
    if (i == count) {
        mem_wf32(out, (f32)mem_s16(keys + (u32)count * 4 - 4 + KEY_VALUE));
        return 0;
    }
    f32 v;
    if (count == 2) {
        s32 v0 = mem_s16(keys + 0);
        s32 d = (s32)((u32)(mem_s16(keys + 4) - v0) * (u32)t);   // mult, low word
        f64 q = (f64)d / (f64)mem_s16(keys + 6);
        v = (f32)((f64)v0 + q);
    } else {
        v = ovla_800DEF28(t, keys, count, A_CAM_TANGENTS + ((u32)channel << 8));
    }
    mem_wf32(out, v);
    return -1;
}

// N64 0x800E18E4: installs camera path table `table` (A_CAM_TABLE) and puts the camera at the end of its entry 0:
// for each of the six channels, its key count, its value = its last key's value, stopped. Then 0x800F5590 = 33,
// not started, no target id.
void cam_path_init(u32 table) {
    u32 tracks = mem_u32(table);
    mem_w32(A_CAM_TABLE, table);
    mem_w32(A_CAM_ENTRY, 0);
    for (s32 i = 0; i < 6; i++) {
        s32 n = cam_keys_count(mem_u32(tracks + (u32)i * 4));
        mem_w32(A_CAM_COUNT + (u32)i * 4, (u32)n);
        s32 last = mem_s16(mem_u32(tracks + (u32)i * 4) + (u32)n * 4 - 4);
        mem_wf32(A_CAM_VALUE + (u32)i * 4, (f32)last);
        mem_w32(A_CAM_DIR + (u32)i * 4, 0);
    }
    mem_w32(A_CAM_800F5590, 33);
    mem_w32(A_CAM_STARTED, 0);
    mem_w32(A_CAM_TARGET_ID, 0xFFFFFFFF);
}

// N64 0x800E19BC: sets cameras `cams` and `cams` + 8 to the default menu view: eye (0, 400, 500), target
// (0, 150, 0).
void cam_views_default(u32 cams) {
    camera_set_view(cams, 0.0f, 400.0f, 500.0f, 0.0f, 150.0f, 0.0f);
    camera_set_view(cams + 8, 0.0f, 400.0f, 500.0f, 0.0f, 150.0f, 0.0f);
}

// N64 0x800E1A54: advances the playing path one update. Each channel: forward: time += A_CAM_STEP, evaluate;
// finished: time 0 and stopped. Backward: time -= step, below 0 clamps to 0 and stops; evaluated either way.
// Stopped channels are skipped. Unless no_apply, hands the six values to ovla_800E2120 (the camera eye / target)
// and, on the first update of a path, clears 0x801044CC / 0x801044D0, marks it started and latches the eye
// channels at 0x801044A8.
void cam_path_update(s32 no_apply) {
    u32 tracks = mem_u32(mem_u32(A_CAM_TABLE) + ((u32)mem_s32(A_CAM_ENTRY) << 3));
    for (s32 i = 0; i < 6; i++) {
        u32 o = (u32)i * 4;
        s32 dir = mem_s32(A_CAM_DIR + o);
        if (dir == 0)
            continue;
        if (dir > 0) {
            mem_w32(A_CAM_TIME + o, (u32)(mem_s32(A_CAM_TIME + o) + mem_s32(A_CAM_STEP)));
            if (cam_keys_eval(mem_u32(tracks + o), mem_s32(A_CAM_COUNT + o), mem_s32(A_CAM_TIME + o),
                              A_CAM_VALUE + o, i) == 0) {
                mem_w32(A_CAM_TIME + o, 0);
                mem_w32(A_CAM_DIR + o, 0);
            }
        } else {
            s32 t = mem_s32(A_CAM_TIME + o) - mem_s32(A_CAM_STEP);
            mem_w32(A_CAM_TIME + o, (u32)t);
            if (t < 0) {
                mem_w32(A_CAM_TIME + o, 0);
                mem_w32(A_CAM_DIR + o, 0);
            }
            cam_keys_eval(mem_u32(tracks + o), mem_s32(A_CAM_COUNT + o), mem_s32(A_CAM_TIME + o),
                          A_CAM_VALUE + o, i);
        }
    }
    if (no_apply != 0)
        return;
    ovla_800E2120(mem_f32(A_CAM_VALUE + 0), mem_f32(A_CAM_VALUE + 4), mem_f32(A_CAM_VALUE + 8),
                  mem_f32(A_CAM_VALUE + 12), mem_f32(A_CAM_VALUE + 16), mem_f32(A_CAM_VALUE + 20));
    if (mem_s32(A_CAM_STARTED) != 0)
        return;
    f32 x = mem_f32(A_CAM_VALUE + 0), y = mem_f32(A_CAM_VALUE + 4), z = mem_f32(A_CAM_VALUE + 8);
    mem_w32(A_CAM_801044D0, 0);
    mem_w32(A_CAM_801044CC, 0);
    mem_w32(A_CAM_STARTED, 0xFFFFFFFF);
    mem_wf32(A_CAM_LATCH + 0, x);
    mem_wf32(A_CAM_LATCH + 4, y);
    mem_wf32(A_CAM_LATCH + 8, z);
}

// N64 0x800E1C2C: jumps the camera to position `id`: finds the last table entry whose to-id (+6) is id (none:
// returns 0). Unless id is already the target (A_CAM_TARGET_ID), makes it the target and the current entry, sets
// each channel to its last key's value (stopped) and applies the six values (ovla_800E2120). Returns -1.
s32 cam_path_snap(s32 id) {
    u32 e = mem_u32(A_CAM_TABLE);
    s32 found = -1;
    for (s32 i = 0; mem_u32(e) != 0; i++, e += 8) {
        if ((s32)mem_u16(e + 6) == id)
            found = i;
    }
    if (found < 0)
        return 0;
    if (mem_s32(A_CAM_TARGET_ID) == id)
        return -1;
    mem_w32(A_CAM_TARGET_ID, (u32)id);
    mem_w32(A_CAM_ENTRY, (u32)found);
    u32 tracks = mem_u32(mem_u32(A_CAM_TABLE) + ((u32)found << 3));
    for (s32 i = 0; i < 6; i++) {
        u32 o = (u32)i * 4;
        s32 n = cam_keys_count(mem_u32(tracks + o));
        mem_w32(A_CAM_COUNT + o, (u32)n);
        s32 last = mem_s16(mem_u32(tracks + o) + (u32)n * 4 - 4);
        mem_wf32(A_CAM_VALUE + o, (f32)last);
        mem_w32(A_CAM_DIR + o, 0);
    }
    ovla_800E2120(mem_f32(A_CAM_VALUE + 0), mem_f32(A_CAM_VALUE + 4), mem_f32(A_CAM_VALUE + 8),
                  mem_f32(A_CAM_VALUE + 12), mem_f32(A_CAM_VALUE + 16), mem_f32(A_CAM_VALUE + 20));
    return -1;
}

// N64 0x800E1D7C: stops all six channels (index 5 down to 0) and forgets the target id.
void cam_path_stop(void) {
    for (s32 i = 5; i >= 0; i--)
        mem_w32(A_CAM_DIR + (u32)i * 4, 0);
    mem_w32(A_CAM_TARGET_ID, 0xFFFFFFFF);
}

// N64 0x800E1DA8: starts the camera moving from position `from` to `to`. from >= 0 and from == to: cam_path_snap(to)
// and its result. Any channel still moving: returns -1 (busy). from < 0: returns 0. Finds the last entry
// (from -> to) to play forward, else the last (to -> from) to play backward; neither: -1. Counts each channel's
// keys; when channel 0 has 0, 1 or 3 keys it snaps instead (cam_path_snap(to)). Otherwise, for each channel with
// other than 2 keys builds its spline tangents (ovla_800DECC0), sets its time to 0 (forward) or its last key's
// time (backward) and its direction; clears the started flag and returns 0. The target id is not updated.
s32 cam_path_start(s32 from, s32 to) {
    if (from >= 0 && from == to)
        return cam_path_snap(to);
    for (s32 i = 0; i < 6; i++) {
        if (mem_s32(A_CAM_DIR + (u32)i * 4) != 0)
            return -1;
    }
    if (from < 0)
        return 0;
    u32 e = mem_u32(A_CAM_TABLE);
    s32 fwd = -1, rev = -1;
    for (s32 i = 0; mem_u32(e) != 0; i++, e += 8) {
        s32 a = mem_u16(e + 4);
        if (a == from && (s32)mem_u16(e + 6) == to)
            fwd = i;
        if (a == to && (s32)mem_u16(e + 6) == from)
            rev = i;
    }
    s32 dir = 1;
    if (fwd >= 0) {
        mem_w32(A_CAM_ENTRY, (u32)fwd);
    } else {
        if (rev < 0)
            return -1;
        mem_w32(A_CAM_ENTRY, (u32)rev);
        dir = -1;
    }
    u32 tracks = mem_u32(mem_u32(A_CAM_TABLE) + ((u32)mem_s32(A_CAM_ENTRY) << 3));
    for (s32 i = 0; i < 6; i++)
        mem_w32(A_CAM_COUNT + (u32)i * 4, (u32)cam_keys_count(mem_u32(tracks + (u32)i * 4)));
    s32 n0 = mem_s32(A_CAM_COUNT);
    if (n0 < 4 && n0 != 2)
        return cam_path_snap(to);
    for (s32 i = 0; i < 6; i++) {
        u32 o = (u32)i * 4;
        s32 n = mem_s32(A_CAM_COUNT + o);
        if (n != 2)
            ovla_800DECC0(mem_u32(tracks + o), n, A_CAM_TANGENTS + (u32)i * 256);
        if (dir > 0)
            mem_w32(A_CAM_TIME + o, 0);
        else
            mem_w32(A_CAM_TIME + o, (u32)(s32)mem_s16(mem_u32(tracks + o) + (u32)mem_s32(A_CAM_COUNT + o) * 4 - 2));
        mem_w32(A_CAM_DIR + o, (u32)dir);
    }
    mem_w32(A_CAM_STARTED, 0);
    return 0;
}

// N64 0x800E1FE0: cam_path_stop, then cam_path_start(from, to) and its result.
s32 cam_path_restart(s32 from, s32 to) {
    cam_path_stop();
    return cam_path_start(from, to);
}

// N64 0x800E201C: reads the six channel values (A_CAM_VALUE: eye x/y/z, target x/y/z) into the six outputs.
void cam_path_values(f32 *ex, f32 *ey, f32 *ez, f32 *tx, f32 *ty, f32 *tz) {
    *ex = mem_f32(A_CAM_VALUE + 0);
    *ey = mem_f32(A_CAM_VALUE + 4);
    *ez = mem_f32(A_CAM_VALUE + 8);
    *tx = mem_f32(A_CAM_VALUE + 12);
    *ty = mem_f32(A_CAM_VALUE + 16);
    *tz = mem_f32(A_CAM_VALUE + 20);
}

// N64 0x800E2070: reads the applied eye (0x80104478..80, stored by ovla_800E2120) and the three floats at
// 0x801044C0..C8 into the six outputs. These are not the applied target (ovla_800E2120 stores that at
// 0x80104484..8C); 0x801044C0..C8 is written by the view builder ovla_800E2388, on one path as a copy of
// 0x80104484..8C and on the other as a point stepped by (delta * 0x80106138 / 256) from the stored values
// (a smoothed look-at point; meaning still a guess).
void cam_path_applied(f32 *ex, f32 *ey, f32 *ez, f32 *tx, f32 *ty, f32 *tz) {
    *ex = mem_f32(A_CAM_APPLIED + 0);
    *ey = mem_f32(A_CAM_APPLIED + 4);
    *ez = mem_f32(A_CAM_APPLIED + 8);
    *tx = mem_f32(A_CAM_801044C0 + 0);
    *ty = mem_f32(A_CAM_801044C0 + 4);
    *tz = mem_f32(A_CAM_801044C0 + 8);
}

}  // namespace nm
