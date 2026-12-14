// Shared menu overlay ovl_a, 0x800E6AB8-0x800E7C18: the wrestler-select preview models (one 792-byte preview record
// per slot at *0x80106128, reloaded over a few frames when the selection changes), the move-list tables (files 104,
// 105 and 495, the 176 move-set slots and their category lists) and the bit packers of the move set (176 slots,
// 168 bytes) and of a 54-field profile record (20 bytes). Static decomp, not yet run against a recording.
#include "nm_funcs.h"
#include "nm_ovla_12.h"
#include "nm_libultra.h"
#include "nm_main_attires.h"
#include "nm_main_boot.h"
#include "nm_main_cam_material.h"
#include "nm_main_gfx_audio.h"
#include "nm_main_hands_sfx.h"
#include "nm_main_model_tex.h"
#include "nm_main_models.h"
#include "nm_main_text.h"
#include "nm_strings.h"

namespace nm {

namespace {

enum : u32 {
    // Main segment.
    A_CONTEXT = 0x80097FD8,        // u8: the game's context (3 in a match; 2 here gives shorter reloads)
    A_KEEP_FLAG20 = 0x800A8970,    // u8: zeroed before wrestler_model_build (nm_main_appearance: keeps flag 0x20)
    A_SLOT2_KIND = 0x8009ED1C,     // u32 0-5: which screen / overlay of the 0x80106760 slot runs (see preview_frame)
    // ovl_a data / bss.
    A_PREVIEW_RECS = 0x80106128,   // u32: base of the four 792-byte preview records (one per slot)
    A_LOAD_LOCK = 0x800F6364,      // u32: 1 once a preview did a loading step this frame (one step a frame)
    A_LOAD_NOW = 0x800F6350,       // u32: set per screen kind; nonzero makes ovl_c's 0x8011B9E8 update at once
    A_PREV_SCREEN = 0x800F6368,    // u32: the screen id 0x801056E0 of the last preview_frame
    A_CUR_SLOT = 0x800F2950,       // u32: low two bits pick the preview record whose +780 is set each frame
    A_SCREEN = 0x801056E0,         // s32: the current menu screen id (negative values; meanings not known)
    A_SCREEN_ARG = 0x801056DC,     // u32: low two bits nonzero = keep appearance byte 9, the head wear (preview_slot_step)
    A_LIGHT_R = 0x801056D4,        // s16 x3: light 0's colour (r, g, b) for the previews
    A_JT_SLOT2_KIND = 0x80103310,  // u32[6]: preview_frame's jump table
    A_SEL_ROSTER = 0x801064B0,     // s32[4]: per slot, the roster entry picked (-1 none for slot 1)
    A_SEL_COSTUME = 0x80106660,    // s32[4]: per slot, the costume word picked
    A_FILES_106 = 0x800F87EC,      // u32[6]: files 106-111 (move_files_open)
    A_FILE_104 = 0x800F8808,       // u32: file 104, the move category lists
    A_FILE_105 = 0x800F8804,       // u32: file 105, u16 per list entry: the move index 0-2135
    A_MOVE_RECS = 0x800F880C,      // u32: 2136 8-byte records cut from file 495
    A_SLOT_SPEC = 0x801064A8,      // u32: 352 bytes
    A_SLOT_CATS = 0x8010644C,      // u32: 704 bytes = 176 slots x 4 category bytes (move_slot_lists_build)
    A_BUF_5B64 = 0x80105B64,       // u32: 256 bytes
    A_BUF_642C = 0x8010642C,       // u32: 17088 bytes (2136 x 8)
    A_BUF_6678 = 0x80106678,       // u32: 17088 bytes (2136 x 8)
    A_MOVESET = 0x80104D28,        // u32: 1752 bytes: 292 6-byte move entries (profile_block_decode)
    A_ATTRS_6520 = 0x80106520,          // u32: 110 bytes: 55 s16 attributes (profile_block_decode)
    A_SLOT_CODES = 0x8010665C,     // u32: 352 bytes: u16 per slot, list position | flags 0x2000/0x4000/0x8000
    A_CODE_BUF = 0x80105818,       // u32: 584 bytes: 292 u16 (moveset_codes_build)
    A_BUF_6494 = 0x80106494,       // u32: 704 bytes
    // ovl_a rodata.
    A_SLOT_TABLE = 0x800F6B68,     // 176 5-byte records per move-set slot: 4 category bytes, then its bit width
    A_SLOT_WIDTHS = 0x800F6B6C,    // A_SLOT_TABLE + 4: the widths (sum 810; + 3 flag bits a slot = 1338 bits)
    A_SLOT_WIDTHS_END = 0x800F6EDC,
    A_SLOT_LISTS = 0x800F6ED8,     // u32[3]: per set type 0-2, a 0-terminated u8 list of the slots it has
    A_FIELD_WIDTHS = 0x800F6390,   // u8[54]: bit widths of the profile fields (sum 159)
    A_FIELD_WIDTHS_END = 0x800F63C6,
    A_SLOT_OUT = 0x800F6850,       // u16[176]: per slot, its u16 index in the 584-byte code buffer
    A_MOVE_CODE = 0x800F6EE4,      // u16[2136]: per move index, the u16 code stored (0, 13225, 13231, ...)
    A_MOVE_KIND = 0x800F7F94,      // u8[2136]: per move index, a value 0-4 (meaning not known)
};
enum : u32 { REC_SIZE = 792 };

u32 prec(s32 slot) { return mem_u32(A_PREVIEW_RECS) + (u32)slot * REC_SIZE; }

}  // namespace

// N64 0x800E6AB8: one frame of slot `slot`'s preview model on the wrestler-select screens. Only one slot may do
// a step a frame (A_LOAD_LOCK, cleared by preview_frame). Record fields: +612 s16 roster shown (-1 none), +614 the
// roster last built (-1 forces a rebuild), +616 the roster picked, +618 / +622 the costume word shown / picked
// (low 2 bits the costume, 0x4000 a flag), +620 the costume built, +624 the 63-byte appearance built, +687 the one
// unpacked, +750 / +752 the profile byte used / read, +764 the loading countdown, +772 flags (1 reload, 2 keep
// the appearance), +776 the node draw mode.
//  - Countdown running (+764 != 0): take the lock, count down; at 2 load the move set (ovla_800E7C18), at 1
//    model_load_parts_slot(slot, 0), at 0 model_load_parts_slot(slot, 1); at 0 the roster counts as built.
//  - Else (not on screen -19): take the picked roster / costume. On screens below -12 slot 0 (or any slot in
//    context 2) keeps byte 9 (head wear) per 0x801056DC and counts appearance differences; screens -8, -7, -2, -1
//    drop it. On a change (roster, costume, differences, or flag 1): unpack the new appearance
//    (through the 0x80106760 overlay's helper when 0x4000 is set, or on screens -12 / -6), copy it, set the
//    draw mode 128, rebuild the model and set the name id; the countdown restarts at 3 (2 in context 2).
void preview_slot_step(s32 slot) {
    u32 rec = prec(slot);
    s32 changed = 0;    // a1: appearance differences
    s32 keep_byte9 = 1;  // s1
    if (mem_u32(A_LOAD_LOCK) != 0)
        return;
    if (mem_s16(rec + 764) != 0) {
        mem_w32(A_LOAD_LOCK, 1);
        s16 n = (s16)(mem_u16(rec + 764) - 1);
        mem_w16(rec + 764, (u16)n);
        if (n == 1) {
            model_load_parts_slot((s16)slot, 0);
        } else if (n < 2) {
            if (n == 0)
                model_load_parts_slot((s16)slot, 1);
        } else if (n == 2) {
            ovla_800E7C18(rec);
        }
        if (mem_s16(rec + 764) == 0)
            mem_w16(rec + 614, mem_u16(rec + 612));
        return;
    }
    s32 scr = mem_s32(A_SCREEN);
    if (scr == -19)
        return;
    mem_w16(rec + 612, mem_u16(rec + 616));
    mem_w16(rec + 618, mem_u16(rec + 622));
    if (scr < -12) {
        if (slot == 0 || mem_u8(A_CONTEXT) == 2) {
            keep_byte9 = (mem_u32(A_SCREEN_ARG) & 3) != 0;
            changed = ovla_800E6540(rec, keep_byte9);
        }
    } else if ((u32)(scr + 2) < 2 || (u32)(scr + 8) < 2) {  // screens -2, -1, -8, -7
        keep_byte9 = 0;
    }
    if (mem_s16(rec + 614) == mem_s16(rec + 612) &&
        ((mem_s16(rec + 620) ^ (s32)(mem_u16(rec + 618) & 3)) == 0) && changed == 0 &&
        !(mem_u16(rec + 772) & 1))
        return;
    mem_w16(rec + 614, (u16)-1);
    mem_w16(rec + 620, (u16)(mem_u16(rec + 618) & 3));
    if (mem_s16(rec + 612) >= 0) {
        // a1 still holds `changed` at the three overlay calls; ovl_b's helpers do not read it.
        if (mem_u16(rec + 618) & 0x4000) {
            ovlb_8011E558(rec);
        } else {
            s32 s = mem_s32(A_SCREEN);
            if (s == -12) {
                ovlb_8011E5A4(rec);
            } else if (s == -6) {
                ovlb_80110340(rec);
            } else if (s >= -12 || (mem_u16(rec + 772) & 1)) {
                u16 f = mem_u16(rec + 772);
                if (!(f & 2)) {
                    s16 roster = mem_s16(rec + 612);
                    s16 costume = mem_s16(rec + 620);
                    mem_w16(rec + 772, (u16)(f & 0xFFFE));
                    u32 a = attire_get(roster, costume);
                    appearance_unpack(a + 49, g_ram + ram_off(rec + 687));
                    mem_w16(rec + 752, (u16)profile_byte1(mem_s16(rec + 612), mem_s16(rec + 620)));
                }
            }
        }
        ovla_800E65E8(rec, keep_byte9);
        mem_w16(rec + 750, mem_u16(rec + 752));
    }
    s32 s16slot = (s16)slot;
    mem_w32(rec + 776, 128);
    wrestler_nodes_mode_set(s16slot, 128);
    ovla_800E6824(slot);
    if (mem_s16(rec + 612) >= 0) {
        object_model_update(s16slot, s16slot, -1, nullptr);
        s32 pb = mem_s16(rec + 750);
        mem_w8(A_KEEP_FLAG20, 0);
        wrestler_model_build(s16slot, g_ram + ram_off(rec + 624), pb);
        roster_name_id_set(s16slot, mem_s16(rec + 612));
        mem_w16(rec + 764, mem_u8(A_CONTEXT) == 2 ? 2 : 3);
    }
}

// N64 0x800E6DDC: the N64 address of slot `slot`'s unpacked appearance (preview record +687).
u32 preview_appearance(s32 slot) { return prec(slot) + 687; }

// N64 0x800E6E04: sets slot `slot`'s profile byte (preview record +752, a halfword).
void preview_profile_set(s32 slot, s32 v) { mem_w16(prec(slot) + 752, (u16)v); }

// N64 0x800E6E2C: bit 0x80 of slot `slot`'s draw-mode word (+776; preview_slot_step sets 128 on a rebuild).
u32 preview_built_flag(s32 slot) { return mem_u32(prec(slot) + 776) & 0x80; }

// N64 0x800E6E58: -1 while slot `slot`'s shown appearance differs from the unpacked one (ovla_800E6540, keeping
// appearance byte 9 on screens -25 / -24), else preview_built_flag(slot).
s32 preview_model_ready(s32 slot) {
    s32 scr = mem_s32(A_SCREEN);
    if (ovla_800E6540(prec(slot), (u32)(scr + 25) < 2) != 0)
        return -1;
    return (s32)preview_built_flag(slot);
}

// N64 0x800E6EBC: once a frame on the preview screens. Clears the load lock, sets light 0 to the colour at
// 0x801056D4 (alpha 255), then by A_SLOT2_KIND (jump table 0x80103310) hands the picked rosters / costumes to the
// loaded overlay's per-slot setters:
//  0: ovlb_801104E8();
//  1: load-now on; ovlb_8010FD18 for slot 0, then slot 1 if its roster is >= 0; ovlb_80110200(slot count);
//  2: load-now unless screen -9 / -14; ovlb_8010FD18 for slots 0-3;
//  3: load-now only on screens -13 / -7; ovlc_8011B9E8 for slots 0-3;
//  4: load-now only on screens -13 / -16; ovld_8010684C for slots 0-3;
//  5: ovlb_8011E988 for slots 0-3; other values nothing.
// Then flags the record A_CUR_SLOT & 3 (+780 = 1) and remembers the screen id.
void preview_frame(void) {
    s16 r = mem_s16(A_LIGHT_R), g = mem_s16(A_LIGHT_R + 2), b = mem_s16(A_LIGHT_R + 4);
    mem_w32(A_LOAD_LOCK, 0);
    light0_color_set((u8)r, (u8)g, (u8)b, 255);
    u32 kind = mem_u32(A_SLOT2_KIND);
    switch (kind) {  // jump table 0x80103310 (6 entries, all distinct)
    case 0:
        ovlb_801104E8();
        break;
    case 1: {
        s32 roster0 = mem_s32(A_SEL_ROSTER), costume0 = mem_s32(A_SEL_COSTUME);
        mem_w32(A_LOAD_NOW, 1);
        ovlb_8010FD18(0, roster0, costume0);
        s32 roster1 = mem_s32(A_SEL_ROSTER + 4);
        if (roster1 >= 0) {
            ovlb_8010FD18(1, roster1, mem_s32(A_SEL_COSTUME + 4));
            ovlb_80110200(2);
        } else {
            ovlb_80110200(1);
        }
        break;
    }
    case 2: {
        s32 scr = mem_s32(A_SCREEN);
        mem_w32(A_LOAD_NOW, (scr == -9 || scr == -14) ? 0 : 1);
        for (s32 i = 0; i < 4; i++)
            ovlb_8010FD18(i, mem_s32(A_SEL_ROSTER + 4u * (u32)i), mem_s32(A_SEL_COSTUME + 4u * (u32)i));
        break;
    }
    case 3: {
        s32 scr = mem_s32(A_SCREEN);
        mem_w32(A_LOAD_NOW, (scr == -13 || scr == -7) ? 1 : 0);
        for (s32 i = 0; i < 4; i++)
            ovlc_8011B9E8(i, mem_s32(A_SEL_ROSTER + 4u * (u32)i), mem_s32(A_SEL_COSTUME + 4u * (u32)i));
        break;
    }
    case 4: {
        s32 scr = mem_s32(A_SCREEN);
        mem_w32(A_LOAD_NOW, (scr == -13 || scr == -16) ? 1 : 0);
        for (s32 i = 0; i < 4; i++)
            ovld_8010684C(i);
        break;
    }
    case 5:
        for (s32 i = 0; i < 4; i++)
            ovlb_8011E988(i);
        break;
    default:
        break;
    }
    u32 cur = mem_u32(A_CUR_SLOT) & 3;
    u32 base = mem_u32(A_PREVIEW_RECS);
    s32 scr = mem_s32(A_SCREEN);
    mem_w16(base + cur * REC_SIZE + 780, 1);
    mem_w32(A_PREV_SCREEN, (u32)scr);
}

// N64 0x800E7180: returns 0 (an empty callback).
s32 ovla_800E7180(void) { return 0; }

// N64 0x800E7188: opens files 106-111 through the file cache (ovla_800DF3BC(id, 0)) into A_FILES_106[0..5],
// stopping at the first that fails: 0 then, -1 when all six opened.
s32 move_files_open(void) {
    for (u32 i = 0; i < 5; i++) {
        u32 p = ovla_800DF3BC(106 + (s32)i, 0);
        mem_w32(A_FILES_106 + 4u * i, p);
        if (p == 0)
            return 0;
    }
    u32 p = ovla_800DF3BC(111, 0);
    mem_w32(A_FILES_106 + 20, p);
    return -(s32)(p != 0);
}

// N64 0x800E7238: allocates and loads the move-list tables: file 104 (category lists) to A_FILE_104, file 105
// (list entry -> move index) to A_FILE_105, the work buffers (sizes in the address enum), and reads file 495
// (2136 36-byte move records) to a temporary block, keeping of each record bytes 6, 9, 10 and word +32 as an
// 8-byte record (bytes 0-2, word +4) at A_MOVE_RECS; then frees the block and allocates the move-set buffers.
void move_tables_alloc(void) {
    u32 look[4], info_a[4], info_b[4], info_c[4];
    file_lookup(look, 104);
    u32 p = heap_alloc(look[2]);
    mem_w32(A_FILE_104, p);
    file_read(info_a, 104, p);
    file_lookup(look, 105);
    p = heap_alloc(look[2]);
    mem_w32(A_FILE_105, p);
    file_read(info_b, 105, p);
    mem_w32(A_MOVE_RECS, heap_alloc(17088));
    mem_w32(A_SLOT_SPEC, heap_alloc(352));
    mem_w32(A_SLOT_CATS, heap_alloc(704));
    mem_w32(A_BUF_5B64, heap_alloc(256));
    mem_w32(A_BUF_642C, heap_alloc(17088));
    mem_w32(A_BUF_6678, heap_alloc(17088));
    file_lookup(look, 495);
    u32 tmp = heap_alloc(look[2]);
    file_read(info_c, 495, tmp);
    u32 src = tmp;
    for (s32 i = 0; i < 2136; i++) {
        u32 off = (u32)i * 8;
        mem_w8(mem_u32(A_MOVE_RECS) + off + 0, mem_u8(src + 6));
        mem_w8(mem_u32(A_MOVE_RECS) + off + 1, mem_u8(src + 9));
        mem_w8(mem_u32(A_MOVE_RECS) + off + 2, mem_u8(src + 10));
        u32 w = mem_u32(src + 32);
        src += 36;
        mem_w32(off + mem_u32(A_MOVE_RECS) + 4, w);
    }
    heap_free(tmp);
    mem_w32(A_MOVESET, heap_alloc(1752));
    mem_w32(A_ATTRS_6520, heap_alloc(110));
    mem_w32(A_SLOT_CODES, heap_alloc(352));
    mem_w32(A_CODE_BUF, heap_alloc(584));
    mem_w32(A_BUF_6494, heap_alloc(704));
}

// N64 0x800E7404: frees what move_tables_alloc allocated, in its order.
void move_tables_free(void) {
    heap_free(mem_u32(A_FILE_104));
    heap_free(mem_u32(A_FILE_105));
    heap_free(mem_u32(A_MOVE_RECS));
    heap_free(mem_u32(A_SLOT_SPEC));
    heap_free(mem_u32(A_SLOT_CATS));
    heap_free(mem_u32(A_BUF_5B64));
    heap_free(mem_u32(A_BUF_642C));
    heap_free(mem_u32(A_BUF_6678));
    heap_free(mem_u32(A_MOVESET));
    heap_free(mem_u32(A_ATTRS_6520));
    heap_free(mem_u32(A_SLOT_CODES));
    heap_free(mem_u32(A_CODE_BUF));
    heap_free(mem_u32(A_BUF_6494));
}

// File 104 (A_FILE_104): u16 N; N 4-byte category headers at +2 + 4 c (u16 first entry, u16 count); then the u16
// entries from byte 2 (2 N + 1). Each move-set slot has up to four categories (A_SLOT_CATS, 4 bytes a slot).

// N64 0x800E74B8: the position of entry `code` in slot `slot`'s lists (its categories in order, entries counted
// across them); 0 when not found (the same as found first). The entries are compared as u16 with the full s32.
s32 move_list_position(s32 slot, s32 code) {
    u32 f = mem_u32(A_FILE_104);
    s32 pos = 0;
    u32 n2 = (u32)mem_u16(f) * 2;
    u32 cats = mem_u32(A_SLOT_CATS);
    for (s32 c = 0; c < 4; c++) {
        u32 hdr = (u32)mem_u8(cats + (u32)slot * 4 + (u32)c) * 4 + f;
        u32 p = f + (n2 + (u32)mem_u16(hdr + 2) + 1) * 2;
        s32 count = mem_u16(hdr + 4);
        for (s32 j = 0; j < count; j++) {
            if ((s32)mem_u16(p) == code)
                return pos;
            pos++;
            p += 2;
        }
    }
    return 0;
}

// N64 0x800E7558: entry `idx` of slot `slot`'s lists (counted across its four categories); 0 past the end.
s32 move_list_entry(s32 slot, s32 idx) {
    u32 cats = mem_u32(A_SLOT_CATS);
    u32 f = mem_u32(A_FILE_104);
    s32 c = 0;
    u32 hdr;
    for (;;) {
        hdr = (u32)mem_u8(cats + (u32)slot * 4 + (u32)c) * 4 + f;
        s32 count = mem_u16(hdr + 4);
        if (idx < count)
            break;
        c++;
        idx -= count;
        if (c >= 4)
            return 0;
    }
    u32 list = f + ((u32)mem_u16(f) * 2 + ((u32)mem_u16(hdr + 2) + 1)) * 2;
    return mem_u16((u32)idx * 2 + list);
}

// N64 0x800E75E0: the move index (file 105) of entry `idx` of slot `slot`'s lists.
s32 move_list_move(s32 slot, s32 idx) {
    s32 e = move_list_entry(slot, idx);
    return mem_u16((u32)e * 2 + mem_u32(A_FILE_105));
}

// N64 0x800E7610: A_MOVE_KIND of list entry `entry`'s move (file 105); 0 for a negative entry.
s32 move_kind_of(s32 entry) {
    if (entry < 0)
        return 0;
    u32 m = mem_u16((u32)entry * 2 + mem_u32(A_FILE_105));
    return mem_u8(A_MOVE_KIND + m);
}

// N64 0x800E7644: for i 0-4, the N64 address of part i of file 112 (opened through the file cache; u16 offsets at
// its start); 0 for other i or when the file is not there.
u32 file112_entry(s32 i) {
    if ((u32)i >= 5)
        return 0;
    u32 p = ovla_800DF3BC(112, 0);
    if (p == 0)
        return 0;
    return p + mem_u16((u32)i * 2 + p);
}

// N64 0x800E7698: whether move-set slot `slot` exists for set type `type`: -1 (yes) for all slots except
// 147-150, which exist only for type 2 or when a2 is 1 (0 otherwise).
s32 move_slot_allowed(s32 slot, s32 type, s32 a2) {
    if (slot >= 151)
        return -1;
    if (slot < 147)
        return -1;
    return -(s32)!((type != 2) && (a2 != 1));
}

// N64 0x800E76D0: builds A_SLOT_CATS for set type `type` (0-3; other values 0): clears it, then for each slot of
// the type's list (A_SLOT_LISTS[type], 0-terminated; type 3 all slots 1-175) that move_slot_allowed(slot, type,
// a1) copies the slot's four category bytes from A_SLOT_TABLE. Slots not visited keep category 0.
void move_slot_lists_build(s32 type, s32 a1) {
    if ((u32)type >= 4)
        type = 0;
    mem_zero(mem_u32(A_SLOT_CATS), 704);
    u32 list = 0;
    s32 s;
    if (type < 3) {
        list = mem_u32(A_SLOT_LISTS + 4u * (u32)type);
        s = mem_u8(list);
    } else {
        s = 1;
    }
    do {
        if (move_slot_allowed(s, type, a1) != 0) {
            for (s32 k = 0; k < 4; k++) {
                u8 v = mem_u8((u32)s * 5 + (u32)k + A_SLOT_TABLE);
                mem_w8(mem_u32(A_SLOT_CATS) + (u32)s * 4 + (u32)k, v);
            }
        }
        if (type < 3) {
            list++;
            s = mem_u8(list);
        } else {
            s++;
        }
    } while (s != 0 && s < 176);
}

// N64 0x800E77D8: packs (write != 0) or unpacks the 176 u16 slots of the move set at `set` to / from the bit
// stream `buf` (bits_write_lsb / bits_read_lsb from bit 0): per slot its low A_SLOT_WIDTHS bits, then 3 bits for
// its flags (bits 13-15). Unpacking stores the value bits first, then ORs in the flags.
void moveset_slots_bits(u32 set, u32 buf, s32 write) {
    s32 pos = 0;
    u32 w = A_SLOT_WIDTHS;
    u32 end = set + 352;
    u32 p = set;
    do {
        if (write != 0) {
            bits_write_lsb(mem_u16(p), mem_u8(w), buf, &pos);
        } else {
            mem_w16(p, (u16)bits_read_lsb(mem_u8(w), buf, &pos));
        }
        if (write != 0) {
            bits_write_lsb((u32)(mem_u16(p) >> 13), 3, buf, &pos);
        } else {
            u32 v = bits_read_lsb(3, buf, &pos);
            mem_w16(p, (u16)(mem_u16(p) | ((v & 7) << 13)));
        }
        p += 2;
        w += 5;
    } while ((s32)p < (s32)end);
}

// N64 0x800E78BC: packs the move set `set` into the 168-byte `buf` (cleared first).
void moveset_slots_pack(u32 set, u32 buf) {
    mem_zero(buf, 168);
    moveset_slots_bits(set, buf, 1);
}

// N64 0x800E7904: unpacks the 168-byte `buf` into the move set `set` (its 352 bytes cleared first).
void moveset_slots_unpack(u32 set, u32 buf) {
    mem_zero(set, 352);
    moveset_slots_bits(set, buf, 0);
}

// N64 0x800E7948: slot `slot`'s value bits read straight from the packed move set `buf` (the flags not included);
// 0 for a slot past 175.
u32 moveset_slots_packed_get(u32 buf, s32 slot) {
    s32 pos = 0;
    u32 target = (u32)slot * 5 + A_SLOT_WIDTHS;
    for (u32 w = A_SLOT_WIDTHS; (s32)w < (s32)A_SLOT_WIDTHS_END; w += 5) {
        if (w == target)
            return bits_read_lsb(mem_u8(w), buf, &pos);
        pos = pos + mem_u8(w) + 3;
    }
    return 0;
}

// N64 0x800E79C0: packs (write != 0) or unpacks the 54 u16 fields of the record `rec` to / from the bit stream
// `buf`, field i taking A_FIELD_WIDTHS[i] bits (159 in all, 20 bytes).
void profile_fields_bits(u32 rec, u32 buf, s32 write) {
    s32 pos = 0;
    u32 w = A_FIELD_WIDTHS;
    u32 p = rec;
    do {
        if (write != 0)
            bits_write_lsb(mem_u16(p), mem_u8(w), buf, &pos);
        else
            mem_w16(p, (u16)bits_read_lsb(mem_u8(w), buf, &pos));
        w++;
        p += 2;
    } while ((s32)w < (s32)A_FIELD_WIDTHS_END);
}

// N64 0x800E7A5C: packs the 54-field record `rec` into the 20-byte `buf` (cleared first).
void profile_fields_pack(u32 rec, u32 buf) {
    mem_zero(buf, 20);
    profile_fields_bits(rec, buf, 1);
}

// N64 0x800E7AA4: unpacks the 20-byte `buf` into the record `rec`; only its first 54 bytes (27 of the 54 fields)
// are cleared first, all 54 are then written.
void profile_fields_unpack(u32 rec, u32 buf) {
    mem_zero(rec, 54);
    profile_fields_bits(rec, buf, 0);
}

// N64 0x800E7AE8: field `field` read straight from the packed record `buf`; 0 past field 53.
u32 profile_field_packed_get(u32 buf, s32 field) {
    s32 pos = 0;
    u32 target = (u32)field + A_FIELD_WIDTHS;
    for (u32 w = A_FIELD_WIDTHS; (s32)w < (s32)A_FIELD_WIDTHS_END; w++) {
        if (w == target)
            return bits_read_lsb(mem_u8(w), buf, &pos);
        pos = pos + mem_u8(w);
    }
    return 0;
}

// N64 0x800E7B54: for each slot id byte of `id_list` (a do-while: the first byte is used even if 0; stops at the
// next 0), takes the list position in A_SLOT_CODES[id] (low 12 bits), looks the move up (move_list_move) and
// stores its A_MOVE_CODE as u16 out[A_SLOT_OUT[id]] (profile_block_decode's 584-byte buffer).
void moveset_codes_build(u32 id_list, u32 out) {
    u32 p = id_list;
    do {
        s32 id = mem_u8(p);
        s32 idx = mem_u16((u32)id * 2 + mem_u32(A_SLOT_CODES)) & 0xFFF;
        s32 m = move_list_move(id, idx);
        u32 id2 = mem_u8(p);
        p++;
        u16 at = mem_u16(id2 * 2 + A_SLOT_OUT);
        u16 code = mem_u16((u32)m * 2 + A_MOVE_CODE);
        mem_w16((u32)at * 2 + out, code);
    } while (mem_u8(p) != 0);
}

// N64 0x800E7BF8: u16 buf[A_SLOT_OUT[slot]]: slot `slot`'s code in a buffer moveset_codes_build filled.
s32 moveset_code_get(s32 slot, u32 buf) {
    u16 at = mem_u16((u32)slot * 2 + A_SLOT_OUT);
    return mem_u16((u32)at * 2 + buf);
}

}  // namespace nm
