// wm_main_attires.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_main_attires.cpp; checked against the
// machine code only.
#include "wm_funcs.h"
#include "wm_libultra.h"

namespace wm2000 {

// N64 0x800096D0: sets up text drawing: loads three glyph files (archive files 8, 2 and 1 to 0x80057420, 0x80058020
// and 0x80058D20, each through its own 16-byte stack record), allocates the 128 x 24-byte text records (pointer at
// 0x80088458, word +0 of each cleared, last record first) and the 40 x 72-byte string pool (pointer at
// 0x800951B8, words +64 / +68 cleared), and clears the word 0x800951B0.
// No Mercy: texts_init (0x8000A4DC). The argument is not read (No Mercy reloads only the big glyphs for which ==
// 0); three files (No Mercy four); 24-byte text records with only +0 cleared (No Mercy 28, +0 and +4); 72-byte pool
// records keyed at +64 / +68 (No Mercy 88, +80 / +84).
void texts_init(s32 which) {
    (void)which;  // the original overwrites a0 before reading it
    u32 info[3][4];  // sp+32, sp+48, sp+64
    file_read(info[0], 8, 0x80057420);
    file_read(info[1], 2, 0x80058020);
    file_read(info[2], 1, 0x80058D20);
    u32 texts = heap_alloc(3072);
    mem_w32(0x80088458, texts);  // heap pointer: 128 text records x 24 bytes (No Mercy's kTexts)
    for (s32 i = 127; i >= 0; i--)
        mem_w32(texts + 24u * (u32)i, 0);
    u32 pool = heap_alloc(2880);
    mem_w32(0x800951B8, pool);  // heap pointer: the string pool, 40 x 72 bytes (No Mercy's A_TEXT_POOL)
    for (s32 i = 0; i < 40; i++) {
        mem_w32(pool + 72u * (u32)i + 64, 0);
        mem_w32(pool + 72u * (u32)i + 68, 0);
    }
    mem_w32(0x800951B0, 0);  // cleared with the pool (No Mercy's kSlots88Count)
}

// N64 0x8000A63C: the 66-byte name record of a name id and bank (bank & 3; 4 records an id). The index: id & 0xF00 ==
// 0xD00 gives id - 3253 (0xD00 + n: index 75 + n); otherwise the position (0-75) of id among the u16 +4 of the 76
// records the pointers at 0x800411B0 point to, 0 when absent. Indices 76-91: the table *0x80041390 (index - 76) when
// it is loaded; indices 1-75: the table at 0x80090320; anything else (or 76-91 with no table) 0x8005A930.
// No Mercy: attire_get (0x8000B530).
u32 attire_get(s32 id, s32 bank) {
    s32 idx;
    if ((id & 0xF00) == 3328) {
        idx = id - 3253;
    } else {
        idx = 0;
        u32 p = 0x800411B0;  // 76 pointers to records whose u16 +4 is an id
        s32 i = 0;
        for (;;) {
            if ((s32)mem_u16(mem_u32(p) + 4) == id) {
                idx = i;
                break;
            }
            i++;
            p += 4;
            if (!(i < 76))
                break;
        }
    }
    u32 k = (u32)(idx - 76);
    if (k < 16) {
        u32 extra = mem_u32(0x80041390);  // heap pointer: 16 x 4 extra name records (0 when not loaded)
        if (extra != 0)
            return extra + (k * 4 + ((u32)bank & 3)) * 66;
    }
    u32 table = 0x80090320;  // the 4 x 66-byte name records of indices 1-75 (the original tests this address against 0)
    if (table == 0 || !((u32)(idx - 1) < 75))
        return 0x8005A930;  // the fallback name record
    return ((u32)idx * 4 + ((u32)bank & 3)) * 66 + table;
}

// N64 0x8000A784: the 188-byte record of a name id, with the index as attire_get finds it. Indices 76-91: the
// table *0x80041394 (index - 76) when it is loaded; indices 1-75: entry index of the table *0x8004138C when that is
// loaded; anything else 0x8005A978.
// No Mercy: roster_blocks_ptr (0x8000B5E8).
u32 roster_blocks_ptr(s32 id) {
    s32 idx;
    if ((id & 0xF00) == 3328) {
        idx = id - 3253;
    } else {
        idx = 0;
        u32 p = 0x800411B0;  // 76 pointers to records whose u16 +4 is an id
        s32 i = 0;
        for (;;) {
            if ((s32)mem_u16(mem_u32(p) + 4) == id) {
                idx = i;
                break;
            }
            i++;
            p += 4;
            if (!(i < 76))
                break;
        }
    }
    if ((u32)(idx - 76) < 16) {
        u32 extra = mem_u32(0x80041394);  // heap pointer: 16 extra 188-byte records (0 when not loaded)
        if (extra != 0)
            return extra + (u32)(idx * 188 - 14288);  // (index - 76) x 188
    }
    u32 table = mem_u32(0x8004138C);  // heap pointer: the 188-byte records of indices 1-75 (0 when not loaded)
    if (table == 0 || !((u32)(idx - 1) < 75))
        return 0x8005A978;  // the fallback record
    return table + (u32)idx * 188;
}

// N64 0x80009964: the 66-byte name record of (character, b) (attire_get), its first string (+0).
// No Mercy: string_get_a (0x8000A830).
u32 string_get_a(s32 character, s32 b) {  // both passed on in full (a0 / a1 untouched)
    return attire_get(character, b);
}

// N64 0x80009980: the name record of (character, bank) (attire_get) + 29: its second string.
// No Mercy: string_get (0x8000A888).
u32 string_get(s32 character, u32 bank) {
    return attire_get(character, (s32)bank) + 29;
}

// N64 0x800099A0: the name record of (name, bank) (attire_get) + 45: its third field (the packed appearance the
// models code unpacks).
// No Mercy: profile_appearance (0x8000A900).
u32 profile_appearance(s32 name, s32 bank) {
    return attire_get(name, bank) + 45;
}

// N64 0x80009A34: a byte 0-255 for a name id (the models code passes it on with the appearance). With the word
// 0x8004138C clear: the position i of id among the 40 u16 ids at A_ENTRANT_ALLY_IDS picks byte +3 of the i-th
// 244-byte record at 0x8008DC30; 128 when absent. Otherwise the u16 +0 of the 188-byte record roster_blocks_ptr gives:
// v below 36 as is, else (v - 36) x 12; returned as that x 255 / 35.
// No Mercy: profile_body_size (0x8000AA24).
s32 profile_byte1(s32 name) {
    if (mem_u32(0x8004138C) == 0) {  // heap pointer: the 188-byte records (0 when not loaded)
        u32 p = A_ENTRANT_ALLY_IDS;
        for (s32 i = 0; i < 40; i++, p += 2) {
            if ((s32)mem_u16(p) == name)
                return mem_u8(0x8008DC33 + 244u * (u32)i);  // byte +3 of a 244-byte record at 0x8008DC30
        }
        return 128;
    }
    u32 rec = roster_blocks_ptr(name);
    s32 v = mem_u16(rec + 0);
    s32 x = v + 60;
    if (!(x < 96))
        x = (v - 36) * 12 + 60;  // ? 36 and over: (v - 36) x 12, as the asm computes it
    x -= 60;
    return (x * 255) / 35;
}

// N64 0x80013C8C: slot's roster name id (s16[4] at 0x80073800, No Mercy's A_ROSTER_NAME_ID).
// No Mercy: roster_name_id (0x80013F8C).
s16 roster_name_id(s16 slot) {
    return mem_s16(0x80073800 + 2u * (u32)(s32)slot);
}
}  // namespace wm2000
