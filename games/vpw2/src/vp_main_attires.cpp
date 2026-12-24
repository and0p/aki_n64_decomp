// vp_main_attires.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_main_attires.cpp; checked against the
// machine code only.
#include "vp_funcs.h"
#include "vp_libultra.h"

namespace vpw2 {

// N64 0x800096E0: loads the text data and sets up the text tables. Clears and loads archive file 3 into
// 0x8006E300 (6656 bytes: the char table glyph_get searches), file 15 into 0x80057200 and file 2 into 0x80057E00.
// which != 0: no big font (0x8003EFB8 = 0); which == 0: file 1 into a heap buffer of its size, kept in 0x8003EFB8.
// Then 3584 bytes for the 128 x 28-byte text records (0x800928F8, word +0 cleared), 3520 bytes for the 40 x 88-byte
// string buffer pool (0x8009B188, +80 / +84 cleared) and the word 0x8009B180 cleared.
// No Mercy: texts_init (0x8000A4DC). Different file set and order: No Mercy reads four glyph files (all of them only
// for which != 0, the big glyphs alone for which == 0, then returns); here three files are always read, the big font
// is the which == 0 case, read into a heap buffer, and the text tables are always set up. Only word +0 of each text
// record is cleared (No Mercy +0 and +4), from the last record down.
void texts_init(s32 which) {
    u32 info[5][4];  // sp+16, +32, +48, +64, +80: file_lookup / file_read records
    mem_zero(0x8006E300, 6656);
    file_read(info[1], 3, 0x8006E300);   // the char table
    file_read(info[2], 15, 0x80057200);
    file_read(info[3], 2, 0x80057E00);
    if (which != 0) {
        mem_w32(0x8003EFB8, 0);  // u32: the big-font buffer, 0 none
    } else {
        file_lookup(info[0], 1);
        u32 font = heap_alloc(info[0][2]);  // the file's unpacked size
        mem_w32(0x8003EFB8, font);
        file_read(info[4], 1, font);
    }
    u32 texts = heap_alloc(3584);
    mem_w32(0x800928F8, texts);  // u32: the 128 text records of 28 bytes (No Mercy kTexts)
    for (s32 i = 127; i >= 0; i--)
        mem_w32(texts + 28u * (u32)i, 0);
    u32 slots = heap_alloc(3520);
    mem_w32(0x8009B188, slots);  // u32: the 40 string buffers of 88 bytes (No Mercy kSlots88)
    for (s32 i = 0; i < 40; i++) {
        mem_w32(slots + 88u * (u32)i + 80, 0);
        mem_w32(slots + 88u * (u32)i + 84, 0);
    }
    mem_w32(0x8009B180, 0);  // u32: (No Mercy kSlots88Count)
}

// N64 0x800097F4: frees all the text records and the text tables.
// No Mercy: texts_free (0x8000A5C4), by function (the group file pairs none). Different: the discarded-record pass
// (No Mercy texts_free_stale) and the per-record release (No Mercy text_release) are inline; neither clears word +4;
// the big-font buffer (0x8003EFB8) is freed and cleared too.
// - Records whose string is -1 (discarded): bitmap freed, string cleared.
// - Records with a string: a pool string buffer freed inline (as text_release), bitmap freed, string cleared (the
//   table pointer is reloaded for each record).
// - The big-font buffer when loaded (cleared), then the string pool 0x8009B188 and the record table 0x800928F8; those
//   two pointers are not cleared.
void texts_free() {
    u32 t = mem_u32(0x800928F8);  // u32: the 128 text records of 28 bytes (No Mercy A_TEXTS)
    for (s32 i = 0; i < 128; i++, t += 28) {
        if (mem_u32(t + 0) == 0xFFFFFFFFu) {
            heap_free(mem_u32(t + 4));
            mem_w32(t + 0, 0);
        }
    }
    u32 off = 0;
    for (s32 i = 0; i < 128; i++, off += 28) {
        u32 rec = off + mem_u32(0x800928F8);
        u32 s = mem_u32(rec + 0);
        if (s == 0)
            continue;
        u32 pool = mem_u32(0x8009B188);
        if (!(s < pool) && s < pool + 3520) {
            mem_w32(s + 80, 0);
            mem_w32(s + 84, 0);
            mem_w8(s + 0, 255);
        }
        heap_free(mem_u32(rec + 4));
        mem_w32(rec + 0, 0);
    }
    if (mem_u32(0x8003EFB8) != 0) {  // u32: the big-font buffer (texts_init)
        heap_free(mem_u32(0x8003EFB8));
        mem_w32(0x8003EFB8, 0);
    }
    heap_free(mem_u32(0x8009B188));
    heap_free(mem_u32(0x800928F8));
}

// N64 0x80009A7C: the full name of a roster name id: with *0x8003FD8C clear, the line-up index of `ch` in the 40
// ally ids A_ENTRANT_ALLY_IDS (searched twice, index 0 when missing) gives the 305-byte record at
// A_ROSTER_RECORD_DATA + 0x28; otherwise attire_get(ch, id)'s record itself.
// No Mercy: none paired (the group file pairs none); the attire-record path is like No Mercy's attire_get callers.
u32 string_get_a(s16 ch, s16 id) {
    if (mem_u32(0x8003FD8C) != 0)  // u32: ? non-zero when the attire records are loaded (IDA "to")
        return attire_get(ch, id);
    s32 idx = 0;
    for (s32 pass = 0; pass < 2; pass++) {  // the original runs the same 40-entry search twice
        for (s32 i = 0; i < 40; i++) {
            if ((s32)mem_u16(A_ENTRANT_ALLY_IDS + 2u * (u32)i) == (s32)ch) {
                idx = i;
                goto found;
            }
        }
    }
    idx = 0;
found:
    return (u32)(idx * 305) + (A_ROSTER_RECORD_DATA + 0x28);
}

// N64 0x80009B10: the short name of a roster name id (the one name tokens draw): with *0x8003FD8C clear, the
// record found as in string_get_a at A_ROSTER_RECORD_DATA + 0x41; otherwise attire_get(id, bank) + 25.
u32 string_get(s32 id, s32 bank) {
    if (mem_u32(0x8003FD8C) != 0)  // u32: ? non-zero when the attire records are loaded
        return attire_get(id, bank) + 25;
    s32 idx = 0;
    for (s32 pass = 0; pass < 2; pass++) {  // the same 40-entry search twice
        for (s32 i = 0; i < 40; i++) {
            if ((s32)mem_u16(A_ENTRANT_ALLY_IDS + 2u * (u32)i) == id) {
                idx = i;
                goto found;
            }
        }
    }
    idx = 0;
found:
    return (u32)(idx * 305) + (A_ROSTER_RECORD_DATA + 0x41);
}

// N64 0x80009BA8: the packed appearance of a roster name / bank: with *0x8003FD8C clear, the line-up index of `name`
// in A_ENTRANT_ALLY_IDS whose costume byte (0x800A3FA0 + index) equals `bank` (any match on the second pass, or the
// first match when bank < 0; index 0 when none) gives A_ROSTER_RECORD_DATA + 0x50 of its record; otherwise
// attire_get(name, bank) + 41.
// No Mercy: profile_appearance (0x8000A900) is the like function (+49 of the attire there); not paired by the group.
u32 profile_appearance(s16 name, s16 bank) {
    if (mem_u32(0x8003FD8C) != 0)  // u32: ? non-zero when the attire records are loaded
        return attire_get(name, bank) + 41;
    s32 idx = 0;
    for (s32 pass = 0; pass < 2; pass++) {
        for (s32 i = 0; i < 40; i++) {
            if ((s32)mem_u16(A_ENTRANT_ALLY_IDS + 2u * (u32)i) != (s32)name)
                continue;
            if (bank < 0 || (s32)mem_u8(0x800A3FA0 + (u32)i) == (s32)bank || pass != 0) {  // u8[40]: costume per line-up index
                idx = i;
                goto found;
            }
        }
    }
    idx = 0;
found:
    return (u32)(idx * 305) + (A_ROSTER_RECORD_DATA + 0x50);
}

// N64 0x80009D50: a value (normally 0-255) of a roster name id: with *0x8003FD90 clear, the byte at 0x800980D3 of its 305-byte
// record (found as in string_get_a); otherwise from the u16 at +0 of profile_record_get(name)'s record: v = u16 + 150;
// v >= 251 maps to 40 * (u16 - 101) / 3 + 170, else clamped to 170..210; returns (v - 170) * 255 / 40.
// The u16 is the height in cm less 150 (func_80009C74 adds the 150).
// The asm returns the full 32-bit quotient, which exceeds 255 for u16 > 104 (raw 108 gives 592); s16 is kept since
// both callers (0x80014980, 0x80015C60) use only the low 16 bits (sll 16 / sra 16).
s16 profile_byte1(s16 name) {
    if (mem_u32(0x8003FD90) == 0) {  // u32: ? a second "records loaded" flag
        s32 idx = 0;
        for (s32 pass = 0; pass < 2; pass++) {
            for (s32 i = 0; i < 40; i++) {
                if ((s32)mem_u16(A_ENTRANT_ALLY_IDS + 2u * (u32)i) == (s32)name) {
                    idx = i;
                    goto found;
                }
            }
        }
        idx = 0;
    found:
        return (s16)mem_u8(0x800980D3 + (u32)(idx * 305));  // A_ROSTER_RECORDS - 1: the record's byte +3 (model size)
    }
    u32 rec = profile_record_get(name);
    s32 raw = mem_u16(rec + 0);
    s32 v = raw + 150;
    if (v >= 251) {
        v = (40 * (raw - 101)) / 3 + 170;  // mult 0x55555556, hi minus the sign: signed division
    } else if (v >= 211) {
        v = 210;
    } else if (v < 170) {
        v = 170;
    }
    return (s16)(((v - 170) * 255) / 40);  // mult 0x66666667, hi >> 4 minus the sign: signed division
}

// N64 0x80009E90: a 16-bit value of a roster name id, read as two bytes (low first): with *0x8003FD90 clear, bytes
// 0x800980D1 / 0x800980D2 of its 305-byte record (found as in string_get_a); otherwise bytes +4 / +5 of
// profile_record_get(name)'s record.
s32 profile_voice_ids(s16 name) {
    if (mem_u32(0x8003FD90) == 0) {
        s32 idx = 0;
        for (s32 pass = 0; pass < 2; pass++) {
            for (s32 i = 0; i < 40; i++) {
                if ((s32)mem_u16(A_ENTRANT_ALLY_IDS + 2u * (u32)i) == (s32)name) {
                    idx = i;
                    goto found;
                }
            }
        }
        idx = 0;
    found:
        u32 o = (u32)(idx * 305);
        return (s32)mem_u8(0x800980D1 + o) + ((s32)mem_u8(0x800980D2 + o) << 8);  // A_ROSTER_RECORDS - 3 / - 2
    }
    u32 rec = profile_record_get(name);
    return (s32)mem_u8(rec + 4) + ((s32)mem_u8(rec + 5) << 8);
}

// N64 0x80009F44: the theme track of a roster name id (music_select adds 19): with *0x8003FD90 clear, the signed byte
// at 0x800980D0 of its 305-byte record (found as in string_get_a); otherwise the s16 at 0x80105F78 + 6 * byte +10 of
// profile_record_get(ch)'s record.
s32 roster_theme_track(s16 ch) {
    if (mem_u32(0x8003FD90) == 0) {
        s32 idx = 0;
        for (s32 pass = 0; pass < 2; pass++) {
            for (s32 i = 0; i < 40; i++) {
                if ((s32)mem_u16(A_ENTRANT_ALLY_IDS + 2u * (u32)i) == (s32)ch) {
                    idx = i;
                    goto found;
                }
            }
        }
        idx = 0;
    found:
        return mem_s8(0x800980D0 + (u32)(idx * 305));  // A_ROSTER_RECORDS - 4
    }
    u32 rec = profile_record_get(ch);
    return mem_s16(0x80105F78 + 6u * (u32)mem_u8(rec + 10));  // s16 per 6-byte entry: ? the theme table
}

// N64 0x8000ACB4: a 62-byte record for id `id`, variant `variant & 3` (4 records per index): the index is
// id - 3214 for ids 0xD00-0xDFF, else the position (0-114) of id in a table of 115 pointers at 0x8003FAB0 whose
// targets start with that id as a u16 (0 when not found). Indices 115-130 come from the extra block pointed to by
// 0x8003FD94 (index - 115) when it is loaded; indices 1-114 from the block pointed to by 0x8003FD8C; anything else
// (or a block not loaded) gets the default record at 0x8006FD10.
u32 attire_get(s32 id, s32 variant) {
    s32 index;
    if ((id & 0xF00) == 0xD00) {
        index = id - 3214;
    } else {
        index = 0;
        for (s32 i = 0; i < 115; i++) {
            // u32[115] at 0x8003FAB0: pointers to records led by their id (u16)
            if ((u32)mem_u16(mem_u32(0x8003FAB0 + 4u * (u32)i)) == (u32)id) {
                index = i;
                break;
            }
        }
    }
    if ((u32)(index - 115) < 16) {
        u32 extra = mem_u32(0x8003FD94);  // block for indices 115-130 (pointer, 0 = not loaded)
        if (extra != 0)
            return extra + (u32)(((index - 115) * 4 + (variant & 3)) * 62);
    }
    u32 table = mem_u32(0x8003FD8C);  // block for indices 1-114 (pointer, 0 = not loaded)
    if (table == 0 || !((u32)(index - 1) < 114))
        return 0x8006FD10;  // default 62-byte record
    return table + (u32)((index * 4 + (variant & 3)) * 62);
}

// N64 0x8000ADEC: the 192-byte record for id `id`, indexed as attire_get does (id - 3214 for ids 0xD00-0xDFF,
// else the position in the 115 pointers at 0x8003FAB0, 0 when not found): indices 115-130 from the block pointed to
// by 0x8003FD98 when it is loaded, indices 1-114 from the block pointed to by 0x8003FD90, else the default record at
// 0x8006FD50.
u32 profile_record_get(s32 id) {
    s32 index;
    if ((id & 0xF00) == 0xD00) {
        index = id - 3214;
    } else {
        index = 0;
        for (s32 i = 0; i < 115; i++) {
            if ((u32)mem_u16(mem_u32(0x8003FAB0 + 4u * (u32)i)) == (u32)id) {
                index = i;
                break;
            }
        }
    }
    if ((u32)(index - 115) < 16) {
        u32 extra = mem_u32(0x8003FD98);  // block for indices 115-130 (pointer, 0 = not loaded)
        if (extra != 0)
            return extra + (u32)(index * 192 - 22080);  // (index - 115) x 192
    }
    u32 table = mem_u32(0x8003FD90);  // block for indices 1-114 (pointer, 0 = not loaded)
    if (table == 0 || !((u32)(index - 1) < 114))
        return 0x8006FD50;  // default 192-byte record
    return table + (u32)(index * 192);
}
}  // namespace vpw2
