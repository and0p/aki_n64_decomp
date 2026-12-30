// Main segment 0x8000A4DC-0x8000BC08: the text table and its glyph files, the 12 roster groups (0x800A9990), and the
// boot-time build of the attire tables from archive files 1 (packed attire records) and 2 (names): 78-byte attires,
// 216-byte profile blocks, and the 276-byte profiles filled from them.
#include "nm_globals.h"
#include "nm_main_attires.h"
#include "nm_libultra.h"
#include "nm_main_boot.h"
#include "nm_main_gfx_audio.h"
#include "nm_main_model_tex.h"
#include "nm_main_pads.h"
#include "nm_main_text_objects.h"
#include "nm_main_undecompiled.h"

namespace nm {

namespace {

enum : u32 {
    kTexts        = 0x80091C84,  // heap pointer: 128 text records x 28 bytes (+0, +4 words)
    kSlots88Count = 0x8009EDD0,  // word cleared with A_TEXT_POOL; IDA's "pads+0xB0"
    kGroups       = 0x800A9990,  // 12 roster groups x 56 bytes: 9 x (u16 roster word, u16 +2), +36 u16 count, +38 name
    kGroupDefault = 0x800459A0,  // the entry returned for an out-of-range group / slot (ROM: zero words)
    kGroupDefs    = 0x80047784,  // 12 x {u32 list of wrestler indices (0-terminated), u32 name string index}
    kWrestlerDesc = 0x80047124,  // 102 wrestlers x 4 attire descriptor pointers (16 bytes per wrestler)
    kPairList     = 0x800477E4,  // (wrestler index, value) byte pairs, 0-terminated (ROM: empty)
    kIndexList    = 0x800477E8,  // wrestler indices, 0-terminated (ROM: 65-82)
    kExtraNameIds = 0x8004709C,  // 10 u16 name string indices
    kExtraNames   = 0x80069798,  // 10 x 17-byte names copied from file 2
    kAttires      = 0x80047E90,  // heap pointer: 84 wrestlers x 4 attires x 78 bytes
    kBlocks       = 0x80047E94,  // heap pointer: 84 x 216-byte profile blocks (184 + 32)
    kCreatedAtt   = 0x80047E98,  // heap pointer: 18 created wrestlers x 4 attires x 78 bytes
    kCreatedBlk   = 0x80047E9C,  // heap pointer: 18 x 216-byte blocks
    kFile1        = 0x80047EA0,  // heap pointer: archive file 1 (38-byte packed attire records)
    kFile2        = 0x80047EA4,  // heap pointer: archive file 2 (u16 offsets, then strings)
    kAttireDefault = 0x80069670, // the default 78-byte attire
    kBlockDefault = 0x800696C0,  // the default 216-byte block
    kProfiles     = 0x80097FE0,  // 101 x 276-byte profiles
    kThemeTable   = 0x800F50D0,  // 12-byte theme entries (s16 +0 track, read by roster_theme_track; word +4)
    kDecodeOut    = 0x80104D28,  // pointer: 1752-byte unpacked moveset (6-byte entries)
    kDecodeOutB   = 0x80106520,  // pointer: 55-byte unpacked attribute record (s16 entries)
    kDecodeFlags  = 0x8010665C,  // pointer: 352-byte u16 table indexed by id
    kDecodeBuf    = 0x80105818,  // pointer: 584-byte buffer
    kDecodeIds    = 0x8004795C,  // id bytes, 0-terminated
    kDecodeIndex  = 0x800477FC,  // u16 per id: entry index into kDecodeOut
};

}  // namespace

// N64 0x8000A4DC: loads the glyph sets and sets up the text tables (see nm_main_text's
// A_BIG_DIGITS / A_GLYPHS_*). which != 0: archive files 18835 (big digits, 0x80063560), 17528 (small glyphs,
// 0x80064260), 17529 (second small set, 0x80065060) and 17527 (big glyphs, 0x80065E60), each through its own 16-byte
// stack record; 3584 bytes for the 128 x 28-byte text records (0x80091C84, string +0 and bitmap +4 cleared); 3520
// bytes for the 40 x 88-byte string buffer pool (0x8009EDD8, keys +80 and +84 cleared); the word 0x8009EDD0 cleared.
// which == 0: only the big glyphs (17527) again.
void texts_init(s32 which) {
    u32 info[4][4];
    if (which == 0) {
        file_read(info[0], 17527, A_FONT_GLYPHS);
        return;
    }
    file_read(info[0], 18835, 0x80063560);
    file_read(info[1], 17528, 0x80064260);
    file_read(info[2], 17529, 0x80065060);
    file_read(info[3], 17527, A_FONT_GLYPHS);
    u32 texts = heap_alloc(3584);
    mem_w32(kTexts, texts);
    for (s32 i = 0; i < 128; i++) {
        mem_w32(texts + 28u * (u32)i + 0, 0);
        mem_w32(texts + 28u * (u32)i + 4, 0);
    }
    u32 slots = heap_alloc(3520);
    mem_w32(A_TEXT_POOL, slots);
    for (s32 i = 0; i < 40; i++) {
        mem_w32(slots + 88u * (u32)i + 80, 0);
        mem_w32(slots + 88u * (u32)i + 84, 0);
    }
    mem_w32(kSlots88Count, 0);
}

// N64 0x8000A5C4: frees all text records: texts_free_stale (frees the ones marked -1), then text_release on each of the
// 128 records whose word +0 is set (the record's address is passed), then the two tables texts_init allocated
// (0x8009EDD8 first). The table pointers are not cleared.
void texts_free() {
    texts_free_stale();  // 0x8000A280 (nm_main_text_objects)
    for (s32 i = 0; i < 128; i++) {
        u32 text = mem_u32(kTexts) + 28u * (u32)i;
        if (mem_u32(text + 0) != 0)
            text_release(text);  // 0x8000A1BC (nm_main_text_objects); clears +0 / +4, reloaded *0x80091C84 each pass
    }
    heap_free(mem_u32(A_TEXT_POOL));
    heap_free(mem_u32(kTexts));
}

// N64 0x8000A638: counts the free text records (of 128): which != 0 those with word +4 zero, else word +0 zero.
// Both counts are taken in one pass.
s32 texts_count_free(s32 which) {
    s32 free0 = 0, free4 = 0;
    u32 p = mem_u32(kTexts);
    for (s32 i = 0; i < 128; i++) {
        u32 w4 = mem_u32(p + 4);
        u32 w0 = mem_u32(p + 0);
        p += 28;
        free4 += (w4 == 0);
        free0 += (w0 == 0);
    }
    return which != 0 ? free4 : free0;
}

// N64 0x8000A6DC: finds a roster word in the 12 roster groups (0x800A9990, first group first): (group << 8) | slot,
// or -1. Each group lists its count (u16 +36) of u16 words at +0 step 4.
s32 roster_group_find(s32 roster) {
    for (s32 g = 0; g < 12; g++) {
        u32 row = kGroups + 56u * (u32)g;
        for (s32 i = 0; i < (s32)mem_u16(row + 36); i++) {
            if ((s32)mem_u16(row + 4u * (u32)i) == roster)
                return (g << 8) + i;
        }
    }
    return -1;
}

// N64 0x8000A758: roster_group_find from the last group (11) down; slots still in order.
s32 roster_group_find_last(s32 roster) {
    for (s32 g = 11; g >= 0; g--) {
        u32 row = kGroups + 56u * (u32)g;
        for (s32 i = 0; i < (s32)mem_u16(row + 36); i++) {
            if ((s32)mem_u16(row + 4u * (u32)i) == roster)
                return (g << 8) + i;
        }
    }
    return -1;
}

// N64 0x8000A7D0: returns 0 (an empty function; nothing in this group calls it).
s32 main_8000A7D0() { return 0; }

// N64 0x8000A7D8: address of a roster group's 4-byte entry (0x800A9990 + 56 * group + 4 * slot); 0x800459A0 when the
// group is not 0-11 or the slot is negative or not below the group's count.
u32 roster_group_entry(s32 group, s32 slot) {
    if ((u32)group < 12 && slot >= 0 && slot < (s32)mem_u16(kGroups + 56u * (u32)group + 36))
        return 56u * (u32)group + (4u * (u32)slot + kGroups);
    return kGroupDefault;
}

// N64 0x8000A8E0: the attire's third name (+32, 17 bytes: the alias from file 2's third string).
u32 attire_alias(s32 roster, s32 attire) { return attire_get(roster, attire) + 32; }

// N64 0x8000A900: the packed appearance (23 bytes) of a name / bank: +49 of its attire when the attires are loaded
// (0x80047E90), else +252 of its 276-byte profile (0x800980DC = 0x80097FE0 + 252).
u32 profile_appearance(s32 name, s32 bank) {
    if (mem_u32(kAttires) != 0)
        return attire_get(name, bank) + 49;
    return 0x800980DC + 276u * (u32)roster_entry_index(name, bank);
}

// N64 0x8000A958: the attire's height code, byte +74 (the descriptor's byte +6, attire_load), 40 and over read as 35:
// 0-35 are 60-95 inches (profile_stats_draw shows v + 60; The Rock 17, Undertaker 22, Andre the Giant 35), 36-38 the
// heights shown as " ??" / "???" / "!!!", 39 shown as 78. In the first attires 36 is the women, Earl Hebner and Jim
// Ross, 37 Chyna, Tori, Vince and Shane McMahon, 39 Crash, and none has 38 (read from the ROM 2026-12-29). The
// original also tests the byte for < 0 (then 0), which an unsigned byte never is.
s32 attire_height(s32 roster, s32 attire) {
    s32 v = mem_u8(attire_ptr(roster_wrestler_index(roster), attire) + 74);
    if (v < 0)  // unreachable (lbu)
        return 0;
    if (v >= 40)
        return 35;
    return v;
}

// N64 0x8000A9A8: the model's body size 0-255 for attire_height's height code 0-39: 0-35 to 255 * v / 36 (0-247),
// 36 to 0, 37 to 106, 38 to 247, 39 to 56, anything else 0. It becomes profile +1, which wrestler_model_build passes
// to model_size_set (the model's scale 0.97 + size * 0.12 / 255, model_size_scale).
s32 height_body_size(s32 v) {
    if ((u32)v < 36)
        return (v * 255) / 36;  // mult by 0x38E38E39, hi >> 3, minus the sign: signed division
    if (v == 36)
        return 0;
    if (v == 37)
        return 106;
    if (v == 38)
        return 247;
    return v == 39 ? 0x38 : 0;
}

// N64 0x8000AA24: a name / bank's body size 0-255 (profile byte +1, what wrestler_model_build gives model_size_set):
// from its 276-byte profile (0x80097FE1) when the attires are not loaded, else height_body_size(attire_height).
s32 profile_body_size(s32 name, s32 bank) {
    if (mem_u32(kAttires) == 0)
        return mem_u8(0x80097FE1 + 276u * (u32)roster_entry_index(name, bank));
    return height_body_size(attire_height(name, bank));
}

// N64 0x8000AB64: word +4 of the attire's theme entry (12 bytes from 0x800F50D0, indexed by attire byte +75; the
// entry's s16 +0 is the theme track roster_theme_track returns).
u32 attire_theme_word(s32 roster, s32 attire) {
    u32 a = attire_get(roster, attire);
    return mem_u32(kThemeTable + 4 + 12u * (u32)mem_u8(a + 75));
}

// N64 0x8000AB9C: unpacks the attire's packed appearance (+49) into a 63-byte stack copy and returns its byte 60,
// the portrait number the callers add to texture 17843 (signed; attire_record_unpack fills it from the file 1
// record's byte 37).
s32 attire_portrait_index(s32 roster, s32 attire) {
    u8 appearance[64];
    u32 a = attire_get(roster, attire);
    appearance_unpack(a + 49, appearance);
    return (s8)appearance[60];
}

// N64 0x8000ABC8: decodes a wrestler's 216-byte block (packed moveset 184 + packed attributes 32; see
// wrestler_blocks_load). Clears the 1752-byte moveset at *0x80104D28 and the 55-byte attribute record at *0x80106520
// and has wrestler_unpack fill them from the block's two parts. lookup != 0: returns attribute s16 `index`. Else, through functions of whatever overlay is loaded
// (0x800E7xxx): func_800E76D0(0, 0); clears the 352-byte u16 table at *0x8010665C; for each id byte of the list
// 0x8004795C (to its 0) takes the 6-byte entry u16 0x800477FC[id] of the 1752-byte buffer and stores
// func_800E74B8(id, entry s16 +0) as table[id], or-ing in 0x2000 / 0x4000 / 0x8000 for the entry's bytes +2 / +3 / +4
// set; then clears the 584-byte buffer at *0x80105818, func_800E7B54(0x8004795C, it) and returns
// func_800E7BF8(index, it).
s32 profile_block_decode(u32 block, s32 lookup, s32 index) {
    mem_zero(mem_u32(kDecodeOut), 1752);
    mem_zero(mem_u32(kDecodeOutB), 55);
    wrestler_unpack(block, mem_u32(kDecodeOut), block + 184, mem_u32(kDecodeOutB));  // 0x80005EFC (nm_main_pads)
    if (lookup != 0)
        return mem_s16(mem_u32(kDecodeOutB) + 2u * (u32)index);
    func_800E76D0(0, 0);
    mem_zero(mem_u32(kDecodeFlags), 352);
    u32 ids = kDecodeIds;
    do {
        u32 id = mem_u8(ids);
        u32 entry = mem_u32(kDecodeOut) + 6u * (u32)mem_u16(kDecodeIndex + 2u * id);
        s32 v = func_800E74B8((s32)id, mem_s16(entry + 0));
        u32 table = mem_u32(kDecodeFlags);
        mem_w16(table + 2u * (u32)mem_u8(ids), (u16)v);
        if (mem_s8(entry + 2) != 0) {
            u32 p = table + 2u * (u32)mem_u8(ids);
            mem_w16(p, (u16)(mem_u16(p) | 0x2000));
        }
        if (mem_s8(entry + 3) != 0) {
            u32 p = mem_u32(kDecodeFlags) + 2u * (u32)mem_u8(ids);
            mem_w16(p, (u16)(mem_u16(p) | 0x4000));
        }
        if (mem_s8(entry + 4) != 0) {
            u32 p = mem_u32(kDecodeFlags) + 2u * (u32)mem_u8(ids);
            mem_w16(p, (u16)(mem_u16(p) | 0x8000));
        }
        ids++;
    } while (mem_u8(ids) != 0);
    mem_zero(mem_u32(kDecodeBuf), 584);
    func_800E7B54(kDecodeIds, mem_u32(kDecodeBuf));
    return func_800E7BF8(index, mem_u32(kDecodeBuf));
}

// N64 0x8000AD94: profile_block_decode of a roster word's block, lookup form: the s16 `index` of the 55-byte buffer.
s32 roster_block_lookup(s32 roster, s32 index) { return profile_block_decode(roster_blocks_ptr(roster), 1, index); }

// N64 0x8000ADC8: profile_block_decode of a roster word's block, full form.
s32 roster_block_decode(s32 roster, s32 index) { return profile_block_decode(roster_blocks_ptr(roster), 0, index); }

// N64 0x8000ADFC: the roster group (0-11) of a code: with bit 0x1000 the low 12 bits are searched from the last
// group (roster_group_find_last), else the whole code from the first. Not found (-1) gives 0xFF.
s32 roster_group_of(s32 code) {
    s32 r;
    if (code & 0x1000)
        r = roster_group_find_last(code & 0xFFF);
    else
        r = roster_group_find(code);
    return (s32)(((u32)r >> 8) & 0xFF);
}

// N64 0x8000AE38: a wrestler index's roster word (the inverse of roster_wrestler_index): 84-101 (created wrestlers)
// give index + 2733 (0x0B01-0x0B12); 1-83 the u16 +0 of the wrestler's first attire descriptor (0x80047124); else 0.
s32 wrestler_roster_word(s32 wrestler) {
    if ((u32)(wrestler - 84) < 18)
        return wrestler + 2733;
    if ((u32)(wrestler - 1) < 83)
        return mem_u16(mem_u32(kWrestlerDesc + 16u * (u32)wrestler));
    return 0;
}

// N64 0x8000AEC8: the roster word (u16 +0) of a roster group entry.
s32 roster_group_word(s32 group, s32 slot) { return mem_u16(roster_group_entry(group, slot) + 0); }

// N64 0x8000AEE8: the u16 +2 of a roster group entry (the descriptor's u16 +2, roster_groups_build).
s32 roster_group_word_b(s32 group, s32 slot) { return mem_u16(roster_group_entry(group, slot) + 2); }

// N64 0x8000AF08: looks a roster word's wrestler index up in the byte pairs at 0x800477E4 (index, value; ends at a 0
// index): value + 1, or 0. The ROM's list is empty (its first byte is 0), so this returns 0 unless it is written.
s32 roster_pair_lookup(s32 roster) {
    s32 idx = roster_wrestler_index(roster);
    for (u32 p = kPairList; mem_u8(p) != 0; p += 2) {
        if (idx == (s32)mem_u8(p))
            return mem_u8(p + 1) + 1;
    }
    return 0;
}

// N64 0x8000AF68: position + 1 of a roster word's wrestler index in the 0-terminated byte list 0x800477E8 (ROM:
// indices 65-82, so 1-18), or 0.
s32 roster_list_position(s32 roster) {
    s32 idx = roster_wrestler_index(roster);
    s32 n = 0;
    for (u32 p = kIndexList; mem_u8(p) != 0; p++, n++) {
        if (idx == (s32)mem_u8(p))
            return n + 1;
    }
    return 0;
}

// N64 0x8000AFC4: 1 unless the roster word is 0x0Axx.
s32 roster_word_not_0a00(s32 roster) { return ((roster & 0xF00) ^ 0xA00) != 0; }

// N64 0x8000AFD4: copies string `index` of archive file 2 (*0x80047EA4: u16 offsets from the file start, then the
// strings) to dst; returns str_copy's result.
u32 names_string_copy(u32 dst, s32 index) {
    u32 base = mem_u32(kFile2);
    return str_copy(dst, base + mem_u16(base + 2u * (u32)index));
}

// N64 0x8000B004: builds the 12 roster groups at 0x800A9990 (cleared first, 672 bytes) from 0x80047784: per group its
// name (file 2 string, at +38) and up to 9 entries from its wrestler-index list (to a 0): u16 +2 and u16 +0 (the
// roster word) of the wrestler's first attire descriptor; the count at +36; unused entries cleared. Then copies the
// 10 strings listed at 0x8004709C into 0x80069798 (17 bytes each). Needs file 2 loaded.
void roster_groups_build() {
    u32 def = kGroupDefs;
    u32 row = kGroups;
    mem_zero(row, 672);
    for (s32 g = 0; g < 12; g++) {
        names_string_copy(row + 38, (s32)mem_u32(def + 4));
        s32 n = 0;
        u32 e = row;
        do {
            u32 idx = mem_u8(mem_u32(def) + (u32)n);
            if (idx == 0)
                break;
            mem_w16(e + 2, mem_u16(mem_u32(kWrestlerDesc + 16u * idx) + 2));
            idx = mem_u8(mem_u32(def) + (u32)n);
            mem_w16(e + 0, mem_u16(mem_u32(kWrestlerDesc + 16u * idx) + 0));
            n++;
            e += 4;
        } while (n < 9);
        mem_w16(row + 36, (u16)n);
        for (; n < 9; n++) {
            mem_w16(row + 4u * (u32)n + 2, 0);
            mem_w16(row + 4u * (u32)n + 0, 0);
        }
        def += 8;
        row += 56;
    }
    u32 base = mem_u32(kFile2);  // loaded once for the offsets; the string base is re-read per call
    u32 ids = kExtraNameIds;
    u32 dst = kExtraNames;
    for (s32 i = 0; i < 10; i++) {
        u32 id = mem_u16(ids);
        ids += 2;
        u32 from = mem_u32(kFile2) + mem_u16(base + 2u * id);
        str_copy(dst, from);
        dst += 17;
    }
}

// N64 0x8000B168: loads archive file 1 (the 38-byte packed attire records) into a heap buffer (*0x80047EA0) unless
// already loaded (file_lookup for its unpacked size, heap_alloc, file_read; skipped when the allocation fails), then
// names_file_load.
void attire_files_load() {
    if (mem_u32(kFile1) == 0) {
        u32 info[4], info2[4];
        file_lookup(info, 1);
        u32 p = heap_alloc(info[2]);
        mem_w32(kFile1, p);
        if (p != 0)
            file_read(info2, 1, p);
    }
    names_file_load();
}

// N64 0x8000B1C4: frees file 1's buffer (clearing 0x80047EA0) if loaded, then names_file_free.
void attire_files_free() {
    u32 p = mem_u32(kFile1);
    if (p != 0) {
        heap_free(p);
        mem_w32(kFile1, 0);
    }
    names_file_free();
}

// N64 0x8000B1FC: loads archive file 2 (the names: u16 offsets, then strings) into a heap buffer (*0x80047EA4) unless
// already loaded; nothing when the allocation fails.
void names_file_load() {
    if (mem_u32(kFile2) != 0)
        return;
    u32 info[4], info2[4];
    file_lookup(info, 2);
    u32 p = heap_alloc(info[2]);
    mem_w32(kFile2, p);
    if (p != 0)
        file_read(info2, 2, p);
}

// N64 0x8000B250: frees file 2's buffer (clearing 0x80047EA4) if loaded.
void names_file_free() {
    u32 p = mem_u32(kFile2);
    if (p != 0) {
        heap_free(p);
        mem_w32(kFile2, 0);
    }
}

// N64 0x8000B280: clears the default attire (0x80069670, 78 bytes) and default block (0x800696C0, 216); when the attire
// table is not allocated, allocates the 84 blocks (18144 bytes, 0x80047E94) and the 84 x 4 attires (26208 bytes,
// 0x80047E90), clearing only the first record of each; then loads file 2, builds the roster groups and frees file 2.
void attires_alloc() {
    mem_zero(kAttireDefault, 78);
    mem_zero(kBlockDefault, 216);
    if (mem_u32(kAttires) == 0) {
        u32 blocks = heap_alloc(18144);
        mem_w32(kBlocks, blocks);
        mem_zero(blocks, 216);
        u32 attires = heap_alloc(26208);
        mem_w32(kAttires, attires);
        mem_zero(attires, 78);
    }
    names_file_load();
    roster_groups_build();
    names_file_free();
}

// N64 0x8000B314: frees the blocks (0x80047E94) and attires (0x80047E90) and clears both pointers. No null checks.
void attires_free() {
    heap_free(mem_u32(kBlocks));
    u32 attires = mem_u32(kAttires);
    mem_w32(kBlocks, 0);
    heap_free(attires);
    mem_w32(kAttires, 0);
}

// N64 0x8000B354: builds the 18 created wrestlers' attires and blocks (despite the name: not a text load). Allocates
// and clears 5616 bytes (18 x 4 x 78, 0x80047E98) and 3888 (18 x 216, 0x80047E9C); loads files 1 and 2; for each i
// 0-17 the roster word 2817 + i % 18 (0x0B01-0x0B12): attire_load of its 4 attires and wrestler_blocks_load; frees
// the files.
void text_load() {
    u32 att = heap_alloc(5616);
    mem_w32(kCreatedAtt, att);
    u32 blk = heap_alloc(3888);
    mem_w32(kCreatedBlk, blk);
    mem_zero(mem_u32(kCreatedAtt), 5616);
    mem_zero(mem_u32(kCreatedBlk), 3888);
    attire_files_load();
    for (s32 i = 0; i < 18; i++) {
        s32 roster = i % 18 + 2817;  // mult by 0x38E38E39, hi >> 2: i / 18
        for (s32 j = 0; j < 4; j++) {
            attire_load(roster, j, att);
            att += 78;
        }
        wrestler_blocks_load(roster, blk);
        blk += 216;
    }
    attire_files_free();
}

// N64 0x8000B468: frees the created wrestlers' attires (0x80047E98) and blocks (0x80047E9C), each if allocated,
// clearing the pointers.
void created_attires_free() {
    u32 p = mem_u32(kCreatedAtt);
    if (p != 0) {
        heap_free(p);
        mem_w32(kCreatedAtt, 0);
    }
    p = mem_u32(kCreatedBlk);
    if (p != 0) {
        heap_free(p);
        mem_w32(kCreatedBlk, 0);
    }
}

// N64 0x8000B560: the 216-byte block of a wrestler index (as attire_ptr for attires): 84-101 from the created blocks
// (0x80047E9C) when allocated; else 1-84 from 0x80047E94; else the default block 0x800696C0. As in attire_ptr, 84
// with no created blocks gives 0x80047E94's record 84, one past the 84 it holds.
u32 wrestler_blocks_ptr(s32 wrestler) {
    if ((u32)(wrestler - 84) < 18) {
        u32 created = mem_u32(kCreatedBlk);
        if (created != 0)
            return created + (216u * (u32)wrestler - 18144);
    }
    u32 blocks = mem_u32(kBlocks);
    if (blocks == 0 || wrestler < 1 || !(wrestler < 85))
        return kBlockDefault;
    return blocks + 216u * (u32)wrestler;
}

// N64 0x8000B5E8: the 216-byte block of a roster word.
u32 roster_blocks_ptr(s32 roster) { return wrestler_blocks_ptr(roster_wrestler_index(roster)); }

// N64 0x8000B60C: scatters a 38-byte packed attire record (archive file 1) into a cleared 63-byte appearance on the
// stack (21 triplets of item, colour 1, colour 2; unlisted bytes stay 0) and packs it to +49 of the 78-byte attire
// (appearance_pack). The pairs below are (record byte, appearance byte) in the original's order.
void attire_record_unpack(u32 attire, u32 record) {
    static const u8 kMap[38][2] = {
        {0, 0},   {1, 1},   {2, 3},   {3, 4},   {4, 5},   {5, 6},   {6, 7},   {7, 8},   {8, 9},   {9, 10},
        {10, 11}, {28, 12}, {29, 15}, {30, 18}, {31, 19}, {32, 21}, {33, 24}, {34, 27}, {12, 30}, {13, 31},
        {17, 33}, {18, 34}, {19, 36}, {20, 37}, {15, 39}, {16, 40}, {21, 42}, {22, 43}, {23, 45}, {24, 46},
        {25, 48}, {26, 49}, {27, 50}, {14, 51}, {35, 54}, {36, 55}, {11, 57}, {37, 60},
    };
    u8 appearance[64];
    for (s32 i = 0; i < 63; i++)
        appearance[i] = 0;  // mem_zero (0x80036A30) on the 63-byte stack copy
    appearance[63] = 0;     // (host padding; the original's buffer is 63 bytes)
    for (s32 i = 0; i < 38; i++)
        appearance[kMap[i][1]] = mem_u8(record + kMap[i][0]);
    appearance_pack(appearance, attire + 49);
}

// N64 0x8000B780: an attire's three names from file 2 (strings name_index, + 1, + 2 of its offset table): cleared and
// copied to +0 (21 bytes, full name), +21 (11, short name) and +32 (17, alias).
void attire_names_load(u32 attire, s32 name_index) {
    u32 base = mem_u32(kFile2);  // loaded once for the offsets; the string base is re-read per copy
    mem_zero(attire, 21);
    u32 offs = 2u * (u32)name_index + base;
    str_copy(attire, mem_u32(kFile2) + mem_u16(offs + 0));
    mem_zero(attire + 21, 11);
    str_copy(attire + 21, mem_u32(kFile2) + mem_u16(offs + 2));
    mem_zero(attire + 32, 17);
    str_copy(attire + 32, mem_u32(kFile2) + mem_u16(offs + 4));
}

// N64 0x8000B834: builds one 78-byte attire at dst from attire descriptor `attire` (0-3) of a roster word (wrestler
// index 0 for word 0): the appearance from file 1's record (descriptor u16 +14, 38 bytes each) packed to +49, the
// names (descriptor u16 +16) at +0 / +21 / +32, and +74 = byte +6, +72 = u16 +8 (the size value), +75 = byte +4 (the
// theme entry), +76 = byte +5. Roster word 3072 (0x0C00) only clears the first 21 bytes (the index is still looked up).
void attire_load(s32 roster, s32 attire, u32 dst) {
    s32 idx = roster != 0 ? roster_wrestler_index(roster) : 0;
    if (roster == 3072) {
        mem_zero(dst, 21);
        return;
    }
    u32 desc = mem_u32(kWrestlerDesc + 16u * (u32)idx + 4u * (u32)attire);
    u32 rec = mem_u16(desc + 14);
    attire_record_unpack(dst, mem_u32(kFile1) + 38u * rec);
    attire_names_load(dst, mem_u16(desc + 16));
    mem_w8(dst + 74, mem_u8(desc + 6));
    mem_w16(dst + 72, mem_u16(desc + 8));
    mem_w8(dst + 75, mem_u8(desc + 4));
    mem_w8(dst + 76, mem_u8(desc + 5));
}

// N64 0x8000B914: a wrestler's 216-byte block: cleared (all 216, then the 184 and the 32 again); for a nonzero roster
// word the archive files named by its first attire descriptor's u16 +10 (into +0) and u16 +12 (into +184).
void wrestler_blocks_load(s32 roster, u32 block) {
    mem_zero(block, 216);
    mem_zero(block, 184);
    mem_zero(block + 184, 32);
    if (roster == 0)
        return;
    u32 desc = mem_u32(kWrestlerDesc + 16u * (u32)roster_wrestler_index(roster));
    u32 info[4], info2[4];
    file_read(info, mem_u16(desc + 10), block);
    file_read(info2, mem_u16(desc + 12), block + 184);
}

// N64 0x8000B9B0: loads files 1 and 2 and builds the 84 x 4 attires (0x80047E90) and 84 blocks (0x80047E94) for the
// wrestler indices 0-83 (wrestler_roster_word: index 0 is word 0), then frees the files.
void attires_load_all() {
    attire_files_load();
    u32 att = mem_u32(kAttires);
    u32 blk = mem_u32(kBlocks);
    for (s32 i = 0; i < 84; i++) {
        s32 roster = wrestler_roster_word(i);
        for (s32 j = 0; j < 4; j++) {
            attire_load(roster, j, att);
            att += 78;
        }
        wrestler_blocks_load(roster, blk);
        blk += 216;
    }
    attire_files_free();
}

// N64 0x8000BA58: copies attire 0's three names (+0 21 bytes, +21 11, +32 17) over attires 1-3 of the roster word.
void attire_names_share(s32 roster) {
    u32 a0 = attire_get(roster, 0);
    u32 dst = a0 + 78;
    for (s32 n = 1; n < 4; n++) {
        mem_copy(a0, dst, 21);
        mem_copy(a0 + 21, dst + 21, 11);
        mem_copy(a0 + 32, dst + 32, 17);
        dst += 78;
    }
}

// N64 0x8000BAD8: fills a 276-byte profile at dst from a name and attire (nothing when the name has wrestler index 0):
// +1 height_body_size(attire_height) (the body size), +2 u16 string_get_value (size), +0 roster_theme_track (theme
// track, a byte), +4 the block's 184 bytes, +188 its 32, +220 the full name (21), +241 the short name (11), +252 the
// packed appearance (23).
void profile_fill(s32 name, s32 attire, u32 dst) {
    if (roster_wrestler_index(name) == 0)
        return;
    u32 blocks = roster_blocks_ptr(name);
    u32 att = attire_get(name, attire);
    s32 v = height_body_size(attire_height(name, attire));
    mem_w8(dst + 1, (u8)v);
    s32 size = string_get_value(name, attire);
    mem_w16(dst + 2, (u16)size);
    s32 theme = roster_theme_track(name, attire);
    mem_w8(dst + 0, (u8)theme);
    mem_copy(blocks, dst + 4, 184);
    mem_copy(blocks + 184, dst + 188, 32);
    mem_copy(att, dst + 220, 21);
    mem_copy(att + 21, dst + 241, 11);
    mem_copy(att + 49, dst + 252, 23);
}

// N64 0x8000BBD0: the attire's byte +76 (the descriptor's byte +5, attire_load).
s32 attire_byte76(s32 roster, s32 attire) { return mem_u8(attire_get(roster, attire) + 76); }

// N64 0x8000BBF0: the address of the extra name `index` (17 bytes each from 0x80069798, roster_groups_build).
u32 extra_name_ptr(s32 index) { return kExtraNames + 17u * (u32)index; }

}  // namespace nm
