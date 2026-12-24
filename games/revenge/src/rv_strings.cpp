// rv_strings.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_strings.cpp; checked against the
// machine code only.
#include "rv_funcs.h"

namespace revenge {

// N64 0x80028B5C: strcpy; returns the address of the terminator written.
// No Mercy: str_copy (0x80007F94). No difference found (the byte is read again from `from` for the end test).
u32 str_copy(u32 to, u32 from) {
    for (;;) {
        mem_w8(to, mem_u8(from));
        if (mem_u8(from) == 0)
            return to;
        from++;
        to++;
    }
}

// N64 0x8002AD04: the 42-byte attire record (its name at +0) of a roster word:
// attire_ptr(roster_wrestler_index(roster), attire).
// No Mercy: attire_get (0x8000B530). The same two steps: roster_wrestler_index (0x8002B5AC) maps the roster
// word to a wrestler index and attire_ptr (0x8002B790) returns the attire record.
u32 attire_get(s32 roster, s32 attire) {
    return attire_ptr((s32)roster_wrestler_index(roster), attire);
}

// N64 0x8002AD34: the address of byte +25 of the attire record of a roster word (a second string: the callers
// make a text of it).
// No Mercy: no counterpart found. attire_field74 (0x8000A958) makes the same two calls but reads and clamps a byte that
// is no name; the short name is at +21 of No Mercy's record.
// The roster word is passed whole (a0 goes to roster_wrestler_index untouched), so it is s32 here.
u32 attire_short_name(s32 roster, u32 attire) {
    return attire_ptr((s32)roster_wrestler_index(roster), (s32)attire) + 25;
}

// N64 0x8002B5AC: the wrestler index (byte +2) of a roster word, from the 11 roster groups at 0x8003A4F8 (8 bytes
// each: +0 the address of a table of entry pointers, +4 u16 the count); entries start with the u16 roster word.
// The default entry 0x8003A59C's byte when absent.
// No Mercy: roster_wrestler_index (0x8000AE78), not attire_ptr: the group's pairing is by name; this is the roster
// lookup. Different: grouped tables of entry pointers, the index is the entry's byte +2, no 0x0Bxx created range.
u32 roster_wrestler_index(s32 roster) {
    s32 found = -1;  // group << 8 | index
    for (s32 group = 0; group < 11; group++) {
        u32 grp = 0x8003A4F8 + 8u * (u32)group;  // the roster group records
        if (mem_u16(grp + 4) > 0) {
            s32 i = 0;
            do {
                if ((s32)mem_u16(mem_u32(mem_u32(grp) + 4u * (u32)i)) == roster) {
                    found = (group << 8) + i;
                    break;
                }
                i++;
            } while (i < (s32)mem_u16(grp + 4));
            if (found >= 0)
                break;
        }
    }
    u32 entry;
    if (found >= 0)
        entry = mem_u32(mem_u32(0x8003A4F8 + 8u * (u32)(found >> 8)) + 4u * (u32)(found & 0xFF));
    else
        entry = 0x8003A59C;  // the default entry
    return mem_u8(entry + 2);
}

// N64 0x8002B790: the 42-byte attire record `attire` (0-3) of wrestler index `wrestler` (1-79), from the table
// at *0x8003A594; the table's first record when either is out of range.
// No Mercy: attire_ptr (0x8000B4B8), not roster_wrestler_index: the group's pairing is by name; this is the
// attire record lookup. Different: 42-byte records (No Mercy 78), wrestlers 1-79, attire 0-3 checked (not masked),
// no created-wrestler table; out of range gives the table base, not a default record.
u32 attire_ptr(s32 wrestler, s32 attire) {
    if ((u32)(wrestler - 1) < 79 && (u32)attire < 4)
        return mem_u32(0x8003A594) + 42u * (u32)(wrestler * 4 + attire);  // the attire records
    return mem_u32(0x8003A594);
}

}  // namespace revenge
