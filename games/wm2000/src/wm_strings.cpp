// wm_strings.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_strings.cpp; checked against the
// machine code only.
#include "wm_funcs.h"

namespace wm2000 {

// N64 0x800EB20C: picks the theme track for a name id.
// No Mercy: music_select (0x800E22D8).
// - One argument (string_get_b takes only the id here).
// - The id is also kept at 0x801588D2.
// - string_get_b's value is first stored as it is, and the track is value + 22 under 69 (No Mercy: the value
//   itself under 80).
// Steps:
// - string_get_b(id) gives a value; under 69 (as u16) the track is that + 22, else -1 (also for a negative id).
// - Returns 1 when the track is above 0.
s32 music_select(s32 id) {
    mem_w16(0x801588D2, (u16)id);  // the name id asked for (No Mercy 0x80159072)
    s16 track;
    id = (s16)id;
    if (id >= 0) {
        s32 value = string_get_b(id);
        mem_w16(A_MUSIC_SELECTED, (u16)value);
        if ((u16)value < 69)
            track = (s16)(value + 22);
        else
            track = -1;
    } else {
        track = -1;
    }
    mem_w16(A_MUSIC_SELECTED, (u16)track);
    return 0 < mem_s16(A_MUSIC_SELECTED);
}

// N64 0x80006CB8: strcpy; returns the address of the terminator written.
// No Mercy: str_copy (0x80007F94). No difference found.
u32 str_copy(u32 to, u32 from) {
    for (;;) {
        mem_w8(to, mem_u8(from));
        if (mem_u8(from) == 0)  // the original reads the source byte again
            return to;
        from++;
        to++;
    }
}

// N64 0x80009B7C: a byte for name id `id`. With the word 0x8004138C clear: the position of id among the 40 u16 ids
// at 0x800B0FC0 (A_ENTRANT_ALLY_IDS) picks byte +0 of a 244-byte record at 0x8008DC30, -1 when absent. Otherwise
// the record roster_blocks_ptr gives for id, and the code at 0x8003B4D0 (a jump out of the function and back to its
// epilogue, not a call): with the s32 0x8011B77C above 0, byte 0x80102436 + 12 x (that - 1); else the record's +6.
// No Mercy: string_get_b (0x8000AAF4). What differs: nearly everything. No Mercy takes (name, bank) and returns the
// theme track through the attire (0x800F50D0) or the roster (0x80097FE0); this one takes one id and reads other
// tables (above). The pairing is by call graph only.
s32 string_get_b(s32 id) {
    if (mem_u32(0x8004138C) == 0) {  // ? a mode word (No Mercy's string_get_b tests 0x80047E90 at the same place)
        u32 p = A_ENTRANT_ALLY_IDS;
        for (s32 i = 0; i < 40; i++, p += 2) {
            if ((s32)mem_u16(p) == id)
                return mem_u8(0x8008DC30 + 244u * (u32)i);  // ? a 244-byte record table, byte +0
        }
        return -1;
    }
    u32 rec = roster_blocks_ptr(id);
    // ? 0x8003B4D0 (named roster_entry_index from No Mercy's symbols) lies past the library start and is reached by a
    // plain j with ra still saved; it ends with j 0x80009BEC (this function's epilogue). It reads overlay addresses
    // (0x8011B77C, 0x80102436), so it is translated here in place.
    s32 n = mem_s32(0x8011B77C);
    if (n > 0)
        return mem_u8(0x80102436 + 12u * (u32)(n - 1));
    return mem_u8(rec + 6);
}

}  // namespace wm2000
