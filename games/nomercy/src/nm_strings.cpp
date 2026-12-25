// Wrestler names, sizes and theme tracks, from the main segment. The tables themselves are game data read from memory at
// runtime, not kept in the source. Two sources: the loaded attires (0x80047E90, 78 bytes each) when present, otherwise the
// roster records (276 bytes each from 0x80097FE0), found by name id and bank. Unvalidated.
#include "nm_globals.h"
#include "nm_strings.h"

namespace nm {

// N64 0x8000AE78: a roster word's wrestler index (0-83) from the attire pointer table 0x80047124; 0x0Bxx words are the
// created wrestlers, from 83. 0 when absent.
s32 roster_wrestler_index(s32 roster) {
    if ((roster & 0xF00) == 0xB00)
        return roster - 2733;
    for (s32 i = 0; i < 84; i++)
        if (mem_u16(mem_u32(0x80047124 + 16u * (u32)i)) == roster)
            return i;
    return 0;
}

// N64 0x8000B4B8: attire (0-3) of a wrestler index; created wrestlers (84-101) from 0x80047E98 when loaded; the default
// record 0x80069670 when out of range.
u32 attire_ptr(s32 wrestler, s32 attire) {
    u32 created = mem_u32(0x80047E98);
    if ((u32)(wrestler - 84) < 18 && created)
        return created + 78u * (4u * (u32)(wrestler - 84) + (u32)(attire & 3));
    u32 base = mem_u32(0x80047E90);
    if (base && wrestler >= 1 && wrestler < 85)
        return base + 78u * (4u * (u32)wrestler + (u32)(attire & 3));
    return 0x80069670;
}

// N64 0x8000B530: the attire of a roster word.
u32 attire_get(s32 roster, s32 attire) { return attire_ptr(roster_wrestler_index(roster), attire); }

// N64 0x8000A690: the roster record with this name id (0x800BD4D0) and bank (0x800A9358), of 101; 0 when absent.
s32 roster_entry_index(s32 name, s32 bank) {
    for (s32 i = 0; i < 101; i++) {
        if ((s32)mem_u16(0x800BD4D0 + 2u * (u32)i) == name && (s32)mem_u8(0x800A9358 + (u32)i) == bank)
            return i;
    }
    return 0;
}

// N64 0x8000A888: a wrestler's short name ("ROCK"), at +21 of the name block.
u32 string_get(s32 name, s32 bank) {
    if (mem_u32(0x80047E90))
        return attire_get(name, bank) + 21;
    return 0x800980D1 + 276u * (u32)roster_entry_index(name, bank);
}

// N64 0x8000A830: a wrestler's full name, the start of the same name block.
u32 string_get_a(s32 name, s32 bank) {
    if (mem_u32(0x80047E90))
        return attire_get(name, bank);
    return 0x800980BC + 276u * (u32)roster_entry_index(name, bank);
}

// N64 0x8000AA80: the wrestler's weight, pounds less 100 (500-503 are the menu's weight classes),
// held to 0-499 or those from an attire.
s32 string_get_value(s32 name, s32 bank) {
    if (mem_u32(0x80047E90)) {
        s32 v = mem_u16(attire_get(name, bank) + 72);
        return v < 504 ? v : 499;
    }
    return mem_u16(0x80097FE2 + 276u * (u32)roster_entry_index(name, bank));
}

// N64 0x8000AAF4: the wrestler's theme track, by way of the attire's table entry 0x800F50D0.
s32 roster_theme_track(s32 name, s32 bank) {
    if (mem_u32(0x80047E90))
        return mem_s16(0x800F50D0 + 12u * (u32)mem_u8(attire_get(name, bank) + 75));
    return mem_s8(0x80097FE0 + 276u * (u32)roster_entry_index(name, bank));
}

// N64 0x80013F8C: the string id of a slot's name.
s32 roster_name_id(s32 slot) { return mem_s16(A_ROSTER_NAME_ID + 2u * (u32)slot); }

// N64 0x80013FA4: the string bank of a slot's name.
s32 roster_name_bank(s32 slot) { return mem_u8(A_ROSTER_NAME_BANK + (u32)slot); }

// N64 0x80007F94: strcpy; the address of the terminator written.
u32 str_copy(u32 to, u32 from) {
    for (;;) {
        u8 c = mem_u8(from++);
        mem_w8(to, c);
        if (!c)
            return to;
        to++;
    }
}

// N64 0x800E22D8: picks the theme track for a name: under 80, else -1 (also for a negative id). 1 when there is a track.
s32 music_select(s32 name, s32 bank) {
    mem_w16(0x80159072, (u16)name);
    s16 track = -1;
    name = (s16)name;
    if (name >= 0) {
        s32 t = roster_theme_track(name, (s32)(u16)bank);
        if ((u16)t < 80)
            track = (s16)t;
    }
    mem_w16(A_MUSIC_SELECTED, (u16)track);
    return track > 0;
}

}  // namespace nm
