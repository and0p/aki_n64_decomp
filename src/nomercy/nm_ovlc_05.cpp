// ovl_c 0x8010B4A0-0x8010C8D4 (menus, match set-up): the entrant-table swap, the menu-screen history stack (push /
// peek / back, with each screen's leave and re-enter hooks), d-pad cursor movement (a screen's navigation table and
// the 3 x 3 wrestler-select grid with its page arrows), line-up lookups and the 7-slot cursor sparkle pool.
// Static port from the asm (ovl_c IDA build), not yet run against a recording.
#include "nm_ovlc_05.h"
#include "nm_libultra.h"
#include "nm_main_attires.h"
#include "nm_ovla_09.h"

namespace nm {

namespace {

enum : u32 {
    // main segment
    A_SCREEN = 0x800457A4,        // s16: the current menu screen (index into SCREENS)
    A_LINEUP = 0x8009ED24,        // u8[4]: members in each pad's line-up
    A_TITLES = 0x800A3EB0,        // 52-byte title records (indexed by A_TITLE_SEL)
    A_A894C = 0x800A894C,         // s32: a flag word tested by screen 16 (0 / 1) and target 16 (64)
    A_CATEGORY = 0x800A957C,      // u32: match category word (match_rules.md: 0x02 tag, 0x200 Royal Rumble)
    A_WRESTLER_COUNT = 0x800A9582,// s16: number of wrestlers in the match (match_rules.md)
    A_GRID_SEL = 0x800A9584,      // s16: position of the wrestler in its group (the select grid's first cell / page)
    A_GROUP = 0x800A9586,         // s16: the roster group (select page) shown
    A_GROUP_REC = 0x800A959C,     // u32: pointer to the group record 0x800A9990 + group * 56
    A_ENTRANTS = 0x800A95A0,      // 50 x 12-byte entrant records, s16 roster code at +0 (-1 = empty; negative =
                                  // not confirmed); in a tag category an entrant is 24 bytes (two members)
    A_GROUPS = 0x800A9990,        // 56-byte roster group records, u16 +0x24 = member count
    A_TITLE_SEL = 0x800AA084,     // s32: a title index (-1 = none)
    A_PICKING = 0x800BD948,       // s32: the entrant being picked on the wrestler-select screens
    // ovl_c data / bss
    A_TITLE_EDIT = 0x801062F0,    // 52 bytes: the title record being edited (copied back on leaving screen 11)
    A_SLOTS4 = 0x801064B0,        // s32[4]: 0x801064B0-BC, set to -1 on leaving screens 25-27 / 31-33
    A_147F20 = 0x80147F20,        // s32: flag passed to ovlc_80109324 (cleared when the picker changes side)
    A_SPARKLE_DL = 0x8014BAD4,    // ovl_c data: pointer stored at +104 of a sparkle's draw record
    A_15820C = 0x8015820C,        // s32: a counter decremented on leaving screen 16
    A_HISTORY = 0x80158218,       // u16[64]: screen history, (cursor << 8) | screen
    A_HISTORY_N = 0x8015832C,     // s16: entries in A_HISTORY
    A_DIR = 0x80158338,           // u16: d-pad direction of the last cursor move (0x800 / 0x400 / 0x200 / 0x100)
    A_SCREENS = 0x80158360,       // 0x138-byte screen records (see below)
    A_15A1E2 = 0x8015A1E2,        // s16: cleared on leaving screen 25 for another screen
    A_15A31C = 0x8015A31C,        // s16: cleared on re-entering a select screen from a non-select screen
    A_15AA64 = 0x8015AA64,        // s16: set to 8 by the screen 31 / 32 refusal path
    A_SPARKLE_RECS = 0x8015B2FC,  // u32: pointer to the sparkles' 136-byte draw records
    A_SPARKLES = 0x8015B7D0,      // 7 x 8 bytes: s8 +0 age (0 free), s8 +1 screen, s8 +2..+5 random 10..24, u16 +6 dir
    A_15B7C8 = 0x8015B7C8,        // s16: 1 when menu_history_back re-entered a select screen, else 0
    A_15B80C = 0x8015B80C,        // s32: a state word for screens 31-33 (2 / 4 kept, else set to 1)
    A_MENU_SFX = 0x8015B9E0,      // s32: sound the menu loop plays (1027 here)
    A_PICK_SIDE = 0x8015B9E4,     // s32: ovlc_8010B1C8 of the entrant being picked
};

// Screen record (0x138 bytes, A_SCREENS + screen * 0x138): u32 +0 -> u32 -> navigation table (22-byte entries per
// item: u8 +6 up, +7 down, +8 left, +9 right); s16 +4 cursor; u16 +10 (bits 0-2 tested by screen 13); u16 +14 / +18
// (set to 136 / 16 when a screen is re-entered); u32 +20 -> items.
// Item (0x88 bytes): f32 +64 / +68 position, u16 +72, u16 +74 (low 4 bits non-zero = not selectable), u16 +84,
// u16 +98 id (the roster code on the select grid), u32 +100 -> a record with an s16 text id at +18.
constexpr u32 SCREEN_SIZE = 0x138;
constexpr u32 ITEM_SIZE = 0x88;

inline void w32(u32 a, s32 v) { mem_w32(a, (u32)v); }
inline u32 screen_rec(s32 screen) { return A_SCREENS + (u32)screen * SCREEN_SIZE; }
inline u32 item_at(u32 rec, s32 i) { return mem_u32(rec + 20) + (u32)i * ITEM_SIZE; }

// The four words 0x801064BC..B0 (stored BC first) = -1.
inline void slots4_clear() {
    w32(A_SLOTS4 + 12, -1);
    w32(A_SLOTS4 + 8, -1);
    w32(A_SLOTS4 + 4, -1);
    w32(A_SLOTS4 + 0, -1);
}

// A select-grid cell is selectable when its flags (+74 & 0xF) are clear and its wrestler is not already 4 entrants.
// (The original tests the flags first and only then calls entrant_code_full, as here.)
inline bool cell_ok(u32 rec, s32 i) {
    const u32 it = item_at(rec, i);
    if (mem_u16(it + 74) & 0xF)
        return false;
    return entrant_code_full(mem_u16(it + 98)) == 0;
}

} // namespace

// N64 0x8010B4A0: swaps entrants a and b in the entrant table 0x800A95A0 through a 12-byte stack buffer (three
// mem_copy calls). In a tag category (0x800A957C bit 0x02) entrants are 24 bytes, so both 12-byte halves are swapped
// (+0 then +12); otherwise one 12-byte record.
// (The host keeps the stack buffer as a local array: the copies into and out of it are done byte-wise here, the
// middle copy b -> a is the mem_copy call.)
void entrants_swap(s32 a, s32 b) {
    u8 tmp[12];
    auto swap12 = [&tmp](u32 pa, u32 pb) {
        for (u32 i = 0; i < 12; i++) tmp[i] = mem_u8(pa + i);    // mem_copy(pa, sp+16, 12)
        mem_copy(pb, pa, 12);
        for (u32 i = 0; i < 12; i++) mem_w8(pb + i, tmp[i]);     // mem_copy(sp+16, pb, 12)
    };
    if (mem_u32(A_CATEGORY) & 0x2) {
        swap12(A_ENTRANTS + (u32)a * 24, A_ENTRANTS + (u32)b * 24);
        swap12(A_ENTRANTS + 12 + (u32)a * 24, A_ENTRANTS + 12 + (u32)b * 24);
    } else {
        swap12(A_ENTRANTS + (u32)a * 12, A_ENTRANTS + (u32)b * 12);
    }
}

// N64 0x8010B5A8: empties the screen history: count 0x8015832C = 0, the 64 entries 0x80158218-0x80158297 zeroed
// (from the last down).
void menu_history_clear() {
    mem_w16(A_HISTORY_N, 0);
    for (s32 i = 63; i >= 0; i--)
        mem_w16(A_HISTORY + (u32)i * 2, 0);
}

// N64 0x8010B5D4: pushes (cursor << 8) | screen on the screen history (a negative count is reset to 0 first). The
// count wraps to 0 when it reaches 64, so the 65th push overwrites entry 0.
void menu_history_push(s32 screen, s32 cursor) {
    if (mem_s16(A_HISTORY_N) < 0)
        mem_w16(A_HISTORY_N, 0);
    const u16 n = mem_u16(A_HISTORY_N);
    const u32 v = (u32)screen | ((u32)cursor << 8);
    mem_w16(A_HISTORY_N, (u16)(n + 1));
    mem_w16(A_HISTORY + (u32)((s32)(s16)n * 2), (u16)v);
    if (!((s16)(n + 1) < 64))
        mem_w16(A_HISTORY_N, 0);
}

// N64 0x8010B63C: the screen `back` entries below the top of the history (0 = the last pushed): the low byte of
// entry count - back - 1, or -1 when the history is not that deep.
s32 menu_history_peek(s32 back) {
    const s32 d = mem_s16(A_HISTORY_N) - back;
    if (d <= 0)
        return -1;
    return mem_u8(A_HISTORY - 1 + (u32)(d * 2));   // byte 0x80158217 + d*2 = low byte of entry d - 1
}

// N64 0x8010B66C: goes back one menu screen (B / back). `rec` is the current screen's record. Pops the history
// (count-- when positive, then entry[count]): `to` = its screen, whose cursor (+4) is restored from the entry's high
// byte. Then, by the screen being left (0x800457A4; jump table 0x80154008, screens 11-37):
//   11  if item 10's id is 2048, the edited title 0x801062F0 is copied back into title 0x800AA084 (52 bytes) and
//       `to` = ovlc_8014194C(20759); otherwise 0x800AA084 = -1.
//   13  save_wrestlers_load() when bits 0-2 of screen 13's u16 +10 are 1.
//   16  0x800A894C == 0: if the counter 0x8015820C is non-zero, it is decremented and `to` = ovlc_8014194C(20761);
//       == 1: it is cleared and `to` = ovlc_8014194C(20760).
//   17  ovlc_80132D88().
//   25  when going to another screen: 0x8015A1E2 = 0 and the words 0x801064B0-BC = -1.
//   26 / 27 (the wrestler-select screens) the words 0x801064B0-BC = -1.
//   31  ovlc_80140D08() unless 0x8015B80C == 2, then as 32.
//   32  when item 8's id is non-zero: 0x8015AA64 = 8, ovlc_80133478(32), menu sound 1027, and returns 32 at once
//       (stays); otherwise ovlc_801415C0() and as 33.
//   33  0x8015B80C = 1 unless it is 4 or 2; the words 0x801064B0-BC = -1.
// Then 0x8015B7C8 = 0 and, by the screen gone back to (`to`, jump table 0x80154078, screens 2-35), with `text` = the
// s16 at +18 of the record that the restored item's +100 points to:
//   2   ovlc_8012D2EC(2).        8   ovlc_8012E2F4(0) unless leaving screen 25.      9   0x800BD948 = 0.
//   11  when leaving 11 itself: `to` = ovlc_8013BABC(13); when leaving 13: 0x800AA084 = -1.
//   16  when text is 1116 and 0x800A894C is 64 and leaving 16 itself: ovlc_8012FABC(-1116).
//   25  leaving 25 itself: ovlc_80135534(1); else, when no entrant is being picked (0x800BD948 == 0),
//       ovlc_80135728(1).
//   26 / 27 back to the wrestler select: un-picks one entrant (see below).
//   29  the popped screen's u16 +10 = 0.
//   33  text 1079: ovlc_801430DC(0); text 1080: ovlc_80142780(-2).
//   34 / 35  ovlc_80143698(-text) / ovlc_801445CC(-text).
// Finally, when `to` is not the current screen, its u16 +14 / +18 = 136 / 16; returns `to`.
// Back to the wrestler select (26 / 27): the restored item's u16 +84 = 255 and +72 = 0. When a title is set
// (0x800AA084 >= 0) and the select is entered from elsewhere (not 26 / 27), not in game mode 3 (King of the Ring),
// not a Royal Rumble (category 0x200): the entrant after the last wrestler (0x800A9582) is emptied (-1) and the
// picker 0x800BD948 = 1 in a tag category, else wrestler count - 2. Otherwise the entrant being picked is emptied and
// the picker steps back one. Leaving screen 30: picker = 0 and done. Otherwise `to` = 26, and when leaving 26 / 27:
// if the picker changed side (ovlc_8010B1C8 differs) 0x80147F20 = 0 and `to` = the other select screen; else `to` =
// the current screen if the picked wrestler's group is the group shown (0x800A9586), or ovlc_8010972C(group).
// Leaving any other screen clears 0x8015A31C. Then: group 0x800A9586 = roster_group_of(picked code), grid position
// 0x800A9584 = ovlc_80137318(group, code), 0x800A959C = the group record; picker 0 -> ovlc_80109264() (reset all
// entrants) else ovlc_8010AC5C(picker) (un-confirm it); ovlc_80137714(to); ovlc_80110DF4(0) when a title is set;
// ovlc_80109324(0x80147F20); the new screen's cursor = 0x800A9584 and its item 9's id = the id of the item under it;
// 0x8015B9E4 = ovlc_8010B1C8(picker); 0x8015B7C8 = 1.
s32 menu_history_back(u32 rec) {
    if (mem_s16(A_HISTORY_N) > 0)
        mem_w16(A_HISTORY_N, (u16)(mem_s16(A_HISTORY_N) - 1));
    const u16 entry = mem_u16(A_HISTORY + (u32)(mem_s16(A_HISTORY_N) * 2));
    s32 to = entry & 0xFF;
    u32 to_rec = screen_rec(to);
    const u32 cursor = entry >> 8;
    mem_w16(to_rec + 4, (u16)cursor);
    const u32 item = mem_u32(to_rec + 20) + cursor * ITEM_SIZE;
    s32 old_picker = 0;  // s4

    // Leaving hooks (jump table 0x80154008, screen - 11 < 27).
    switch (mem_s16(A_SCREEN)) {
    case 11:  // 0x8010B7F0
        if (mem_u16(mem_u32(rec + 20) + 1458) == 2048) {   // item 10's id
            mem_copy(A_TITLE_EDIT, A_TITLES + (u32)mem_s32(A_TITLE_SEL) * 52, 52);
            to = ovlc_8014194C(20759);
        } else {
            w32(A_TITLE_SEL, -1);
        }
        break;
    case 13:  // 0x8010B8A4
        if ((mem_u16(screen_rec(mem_s16(A_SCREEN)) + 10) & 0x7) == 1)
            save_wrestlers_load();
        break;
    case 16: {  // 0x8010B850
        const s32 f = mem_s32(A_A894C);
        if (f == 0) {
            const s32 c = mem_s32(A_15820C);
            if (c != 0) {
                w32(A_15820C, c - 1);
                to = ovlc_8014194C(20761);
            }
        } else if (f == 1) {
            w32(A_A894C, 0);
            to = ovlc_8014194C(20760);
        }
        break;
    }
    case 17:  // 0x8010B738
        ovlc_80132D88();
        break;
    case 25:  // 0x8010B7D4
        if (to != mem_s16(A_SCREEN)) {
            mem_w16(A_15A1E2, 0);
            slots4_clear();
        }
        break;
    case 26:
    case 27:  // 0x8010B8EC
        slots4_clear();
        break;
    case 31:  // 0x8010B748
        if (mem_s32(A_15B80C) != 2)
            ovlc_80140D08();
        [[fallthrough]];
    case 32:  // 0x8010B764
        if (mem_u16(mem_u32(rec + 20) + 1186) != 0) {      // item 8's id
            mem_w16(A_15AA64, 8);
            ovlc_80133478(32);
            w32(A_MENU_SFX, 1027);
            return 32;
        }
        ovlc_801415C0();
        [[fallthrough]];
    case 33: {  // 0x8010B7A0
        const s32 st = mem_s32(A_15B80C);
        if (st != 4 && st != 2)
            w32(A_15B80C, 1);
        slots4_clear();
        break;
    }
    default:
        break;
    }

    // 0x8010B910: re-enter hooks (jump table 0x80154078, to - 2 < 34).
    const u32 text_rec = mem_u32(item + 100);
    mem_w16(A_15B7C8, 0);
    const s32 text = mem_s16(text_rec + 18);
    switch (to) {
    case 2:  // 0x8010B944
        ovlc_8012D2EC(2);
        break;
    case 8:  // 0x8010BD38
        if (mem_s16(A_SCREEN) != 25)
            ovlc_8012E2F4(0);
        break;
    case 9:  // 0x8010BA44
        w32(A_PICKING, 0);
        break;
    case 11: {  // 0x8010BD5C
        const s32 s = mem_s16(A_SCREEN);
        if (s == to)
            to = ovlc_8013BABC(13);
        else if (s == 13)
            w32(A_TITLE_SEL, -1);
        break;
    }
    case 16:  // 0x8010BC50
        if (text == 1116 && mem_s32(A_A894C) == 64 && mem_s16(A_SCREEN) == to)
            ovlc_8012FABC(-1116);
        break;
    case 25: {  // 0x8010BC8C
        const s32 s = mem_s16(A_SCREEN);
        if (to == s)
            ovlc_80135534(1);
        else if (s != 25 && mem_s32(A_PICKING) == 0)
            ovlc_80135728(1);
        break;
    }
    case 26:
    case 27: {  // 0x8010B954
        const s32 title = mem_s32(A_TITLE_SEL);
        mem_w16(item + 84, 255);
        mem_w16(item + 72, 0);
        s32 picker;
        if (title < 0 || (u32)(mem_u16(A_SCREEN) - 26) < 2 || ovlc_801091F0() == 3 ||
            (mem_u32(A_CATEGORY) & 0x200)) {
            old_picker = mem_s32(A_PICKING);                       // 0x8010B9FC
            mem_w16(A_ENTRANTS + (u32)(old_picker * 12), (u16)-1);
            picker = old_picker - 1;
        } else {
            mem_w16(A_ENTRANTS + (u32)(mem_s16(A_WRESTLER_COUNT) * 12), (u16)-1);
            if (mem_u32(A_CATEGORY) & 0x2)
                picker = 1;
            else
                picker = mem_s16(A_WRESTLER_COUNT) - 2;
        }
        w32(A_PICKING, picker);
        if (mem_s16(A_SCREEN) == 30) {
            w32(A_PICKING, 0);
            break;
        }
        to = 26;
        if ((u16)(mem_s16(A_SCREEN) - 26) < 2) {
            const s32 side_now = ovlc_8010B1C8(mem_s32(A_PICKING));
            const s32 side_old = ovlc_8010B1C8(old_picker);
            if (side_now != side_old) {
                const s32 s = mem_s16(A_SCREEN);
                w32(A_147F20, 0);
                to = (s == 26) ? 27 : 26;                          // (-(s == 26) & 0x1B) | 0x1A
            } else {
                const s32 g = roster_group_of(mem_s16(A_ENTRANTS + (u32)(mem_s32(A_PICKING) * 12)));
                if (g == mem_s16(A_GROUP))
                    to = mem_s16(A_SCREEN);
                else
                    to = ovlc_8010972C(g);
            }
        } else {
            mem_w16(A_15A31C, 0);
        }
        // 0x8010BB04
        const s32 code = mem_s16(A_ENTRANTS + (u32)(mem_s32(A_PICKING) * 12));
        to_rec = screen_rec(to);
        const s32 g = roster_group_of(code);
        mem_w16(A_GROUP, (u16)g);
        mem_w16(A_GRID_SEL, (u16)ovlc_80137318((s16)g, mem_s16(A_ENTRANTS + (u32)(mem_s32(A_PICKING) * 12))));
        w32(A_GROUP_REC, (s32)(A_GROUPS + (u32)(mem_s16(A_GROUP) * 56)));
        if (mem_s32(A_PICKING) == 0)
            ovlc_80109264();
        else
            ovlc_8010AC5C(mem_s32(A_PICKING));
        ovlc_80137714(to);
        if (mem_s32(A_TITLE_SEL) >= 0)
            ovlc_80110DF4(0);
        ovlc_80109324(mem_s32(A_147F20));
        const u16 sel = mem_u16(A_GRID_SEL);
        const u32 items = mem_u32(to_rec + 20);
        mem_w16(to_rec + 4, sel);
        mem_w16(items + 1322, mem_u16(items + (u32)((s32)(s16)sel * 136) + 98));   // item 9's id = selected id
        w32(A_PICK_SIDE, ovlc_8010B1C8(mem_s32(A_PICKING)));
        mem_w16(A_15B7C8, 1);
        break;
    }
    case 29:  // 0x8010BCD4: the popped screen's record (s2)
        mem_w16(to_rec + 10, 0);
        break;
    case 33:  // 0x8010BCDC
        if (text == 1079)
            ovlc_801430DC(0);
        else if (text == 1080)
            ovlc_80142780(-2);
        break;
    case 34:  // 0x8010BD18
        ovlc_80143698(-text);
        break;
    case 35:  // 0x8010BD28
        ovlc_801445CC(-text);
        break;
    default:
        break;
    }

    // 0x8010BD8C
    if (to != mem_s16(A_SCREEN)) {
        mem_w16(screen_rec(to) + 14, 136);
        mem_w16(screen_rec(to) + 18, 16);
    }
    return to;
}

// N64 0x8010BDF0: which pad's line-up holds entrant `index`, by the line-up sizes 0x8009ED24[0..3]: returns the
// first entrant index of that line-up | (pad << 8). Past the last line-up it returns the total (pad bits 4 & 3 = 0).
s32 lineup_slot_of(s32 index) {
    s32 first = 0;
    s32 pad = 0;
    for (; pad < 4; pad++) {
        const s32 end = first + mem_u8(A_LINEUP + (u32)pad);
        if (index < end)
            return first | ((pad & 3) << 8);
        first = end;
    }
    return first | ((pad & 3) << 8);
}

// N64 0x8010BE34: moves a screen's cursor with the d-pad `buttons` through its navigation table (*(*(rec + 0)) +
// cursor * 22: u8 +6 up, +7 down, +8 left, +9 right; up wins over down over left over right) and records the
// direction in 0x80158338. Items whose u16 +74 & 0xF is set are skipped (the move repeats from them in the same
// direction). Returns the new cursor (the old one when nothing is pressed or the move comes back to it); on a real
// move it also spawns a cursor sparkle (menu_sparkle_spawn).
s32 menu_cursor_move(u32 rec, u32 buttons) {
    s32 cur = mem_s16(rec + 4);
    for (;;) {
        const u32 e = mem_u32(mem_u32(rec + 0)) + (u32)cur * 22;
        if (buttons & 0x800) {
            cur = mem_u8(e + 6);
            mem_w16(A_DIR, 0x800);
        } else if (buttons & 0x400) {
            cur = mem_u8(e + 7);
            mem_w16(A_DIR, 0x400);
        } else if (buttons & 0x200) {
            cur = mem_u8(e + 8);
            mem_w16(A_DIR, 0x200);
        } else if (buttons & 0x100) {
            cur = mem_u8(e + 9);
            mem_w16(A_DIR, 0x100);
        } else {
            return cur;
        }
        if (mem_s16(rec + 4) == cur)
            return cur;
        if ((mem_u16(item_at(rec, cur) + 74) & 0xF) == 0)
            break;
    }
    menu_sparkle_spawn(rec, cur);
    return cur;
}

// N64 0x8010BF14: 1 when exactly 4 of the 50 entrant records (0x800A95A0, 12 bytes) hold roster code `code` (s16
// compared with `code` as a 32-bit value, so a zero-extended 0xFFFF never matches -1), else 0. The select grid
// treats such a wrestler as used up.
s32 entrant_code_full(s32 code) {
    s32 n = 0;
    for (s32 i = 0; i < 50; i++)
        n += (s32)mem_s16(A_ENTRANTS + (u32)i * 12) == code;
    return n == 4;
}

// N64 0x8010BF54: moves the cursor of the wrestler-select grid (cells 0-8, three rows of three; cell 10 = the left
// page arrow, 11 = the right one) with the d-pad `buttons`, skipping cells that are not selectable (flags +74 & 0xF,
// or the wrestler already 4 entrants: entrant_code_full). Returns the new cell.
//   Up    from the top row: wraps to cell + 6, then + 3, then the first selectable of 8 down to 3. From lower rows:
//         cell - 3, then - 6; if neither, the first selectable of row 1 then row 0 (from row 2), or row 0 then row 2
//         (from row 1).
//   Down  from the bottom row: wraps to the same column in row 0, else the first selectable of row 0 then row 1.
//         Otherwise the first selectable cell from cell + 3 down to cell that is in a lower row; failing that,
//         from row 1: cell - 3 then row 0; from row 0: cell + 6 then row 2.
//   Left  cell - 1 within the row; from column 0: the grid position 0x800A9584 = cell + 2 and cell = 10 (the page
//         arrow).
//   Right cell + 1 when any cell to the right in the row is selectable; else 0x800A9584 = the row's first cell and
//         cell = 11, and (unless game mode 12) the next group from 0x800A9586 + 1 (wrapping at 12) with a selectable
//         wrestler (ovlc_801371EC) is found and 0x800A9584 is clamped to the row holding its last selectable member
//         (roster_group_count_selectable).
// Some paths return their cell directly; the others (and the end of each) check the result: when it differs from
// the cursor (+4) and is not selectable, the same direction is tried again from there.
s32 wrestler_grid_cursor_move(u32 rec, u32 buttons) {
    s32 c = mem_s16(rec + 4);   // s4
    for (;;) {
        if (buttons & 0x800) {  // 0x8010BF98
            if (c < 3) {
                s32 n = 2, off = 6;
                do {
                    if (n != 0) {   // 0x8010C000
                        const s32 t = c + off;
                        n--;
                        if (cell_ok(rec, t)) {
                            c = t;
                            goto check;
                        }
                    } else {        // 0x8010BFB4
                        for (s32 t = 8; t >= 3; t--) {
                            if (cell_ok(rec, t)) {
                                c = t;
                                break;
                            }
                        }
                        n--;
                    }
                    off -= 3;
                } while (n >= 0);
                goto check;
            }
            // 0x8010C054
            for (s32 n = 1, off = 3;; off += 3) {
                const s32 t = c - off;
                n++;
                if (t >= 0 && cell_ok(rec, t)) {
                    c = t;
                    break;
                }
                if (!(n < 3))
                    break;
            }
            if (c != mem_s16(rec + 4))
                return c;
            if (!(c < 6)) {
                for (s32 t = 3; t < 6; t++) {
                    if (cell_ok(rec, t)) {
                        c = t;
                        break;
                    }
                }
                if (c != mem_s16(rec + 4))
                    return c;
                for (s32 t = 0; t < 3; t++) {
                    if (cell_ok(rec, t)) {
                        c = t;
                        break;
                    }
                }
                goto check;
            }
            if (c < 3)   // 0x8010C154 (cannot happen here)
                goto check;
            for (s32 t = 0; t < 3; t++) {
                if (cell_ok(rec, t)) {
                    c = t;
                    break;
                }
            }
            if (c != mem_s16(rec + 4))
                return c;
            for (s32 t = 6; t < 9; t++) {
                if (cell_ok(rec, t)) {
                    c = t;
                    goto check;
                }
            }
            goto check;
        } else if (buttons & 0x400) {  // 0x8010C1F0
            if (!(c < 6)) {
                const s32 t = c % 3;
                if (cell_ok(rec, t)) {
                    c = t;
                    goto check;
                }
                for (s32 n = 0, base = 0;; base += 3) {   // 0x8010C25C
                    for (s32 k = 0; k < 3; k++) {
                        if (cell_ok(rec, base + k)) {
                            c = base + k;
                            break;
                        }
                    }
                    if (c != mem_s16(rec + 4))
                        goto check;
                    n++;
                    if (!(n < 2))
                        break;
                }
                goto check;
            }
            // 0x8010C2D8
            s32 t = c + 3;
            if (!(t < c)) {
                const s32 row = c / 3;
                const s32 from = c;
                do {
                    if (row < t / 3 && cell_ok(rec, t)) {
                        c = t;
                        break;
                    }
                    t--;
                } while (!(t < from));
            }
            if (c != mem_s16(rec + 4))   // 0x8010C358
                return c;
            if (!(c < 6))
                goto check;
            if (!(c < 3)) {
                t = c - 3;               // 0x8010C3F8
                if (cell_ok(rec, t))
                    return t;
                for (s32 k = 0; k < 3; k++) {
                    if (cell_ok(rec, k)) {
                        c = k;
                        break;
                    }
                }
                goto check;
            }
            t = c + 6;
            if (cell_ok(rec, t))
                return t;
            for (s32 k = 6; k < 9; k++) {
                if (cell_ok(rec, k)) {
                    c = k;
                    break;
                }
            }
            goto check;
        } else if (buttons & 0x200) {  // 0x8010C484
            if (c != (c / 3) * 3) {
                c--;
            } else {
                mem_w16(A_GRID_SEL, (u16)(c + 2));
                c = 10;
            }
            goto check;
        } else if (buttons & 0x100) {  // 0x8010C4C0
            s32 found = 0;
            s32 col = c % 3;
            if (col < 2) {
                for (s32 k = 1;; k++) {
                    const s32 t = c + k;
                    col++;
                    if (cell_ok(rec, t)) {
                        found++;
                        break;
                    }
                    if (!(col < 2))
                        break;
                }
            }
            if (found) {
                c++;
                goto check;
            }
            mem_w16(A_GRID_SEL, (u16)((c / 3) * 3));   // 0x8010C548
            c = 11;
            if (ovlc_801091F0() != 12) {
                s32 g = mem_s16(A_GROUP) + 1;
                for (;;) {
                    g = (g < 12) ? g : 0;
                    if (ovlc_801371EC(g))
                        break;
                    g++;
                }
                const s32 n = roster_group_count_selectable(g);
                if (n < mem_s16(A_GRID_SEL))
                    mem_w16(A_GRID_SEL, (u16)((n / 3) * 3));
            }
            goto check;
        }
    check:  // 0x8010C5DC
        if (mem_s16(rec + 4) == c)
            return c;
        if (cell_ok(rec, c))
            return c;
    }
}

// N64 0x8010C650: counts the members of roster group `group` (roster_group_word(group, i) for i < u16 +0x24 of the
// group record 0x800A9990 + group * 56) for which ovlc_801373E4 and ovlc_801370FC are non-zero and ovlc_8010A908 is
// not negative: the group's selectable wrestlers (the same test as ovlc_801371EC, which only asks whether any is).
s32 roster_group_count_selectable(s32 group) {
    const u32 count_at = A_GROUPS + 0x24 + (u32)(group * 56);
    s32 n = 0;
    if (mem_u16(count_at) == 0)
        return 0;
    s32 i = 0;
    do {
        const s32 code = roster_group_word(group, i);
        if (ovlc_801373E4(code) != 0 && ovlc_801370FC(code) != 0)
            n += ovlc_8010A908(code) >= 0;
        i++;
    } while (i < (s32)mem_u16(count_at));
    return n;
}

// N64 0x8010C71C: on screens 2-4 only, after a cursor move (direction 0x80158338 non-zero), takes the first free
// slot of the 7 cursor sparkles (0x8015B7D0, 8 bytes each; free = byte +0 is 0) and its 136-byte draw record
// (*0x8015B2FC + slot * 136): +96 = 0x8700 + slot, +64 / +68 = item `item`'s position, +104 = 0x8014BAD4; the
// sparkle's +0 = 1, +1 = the screen, +6 = the direction, and bytes +2..+5 = rng_main() % 15 + 10 each (four draws).
// Nothing when all 7 are busy.
void menu_sparkle_spawn(u32 rec, s32 item) {
    const s32 screen = mem_s16(A_SCREEN);
    if (!(screen < 5) || screen < 2)
        return;
    const u32 draws = mem_u32(A_SPARKLE_RECS);
    const u32 it = mem_u32(rec + 20) + (u32)item * ITEM_SIZE;
    if (mem_u16(A_DIR) == 0)
        return;
    for (s32 i = 0; i < 7; i++) {
        const u32 sp = A_SPARKLES + (u32)i * 8;
        if (mem_s8(sp + 0) != 0)
            continue;
        const u32 d = draws + (u32)i * 136;
        mem_w16(d + 96, (u16)(i - 30976));   // 0x8700 + slot
        mem_wf32(d + 64, mem_f32(it + 64));
        mem_wf32(d + 68, mem_f32(it + 68));
        mem_w32(d + 104, A_SPARKLE_DL);
        mem_w8(sp + 0, 1);
        mem_w8(sp + 1, (u8)mem_u16(A_SCREEN));
        mem_w16(sp + 6, mem_u16(A_DIR));
        for (s32 k = 0; k < 4; k++) {
            const s32 r = (s32)rng_main();
            mem_w8(sp + 2 + (u32)k, (u8)(r % 15 + 10));
        }
        return;
    }
}

// N64 0x8010C85C: once a frame: clears the move direction 0x80158338, then runs ovlc_8010C8D4(sparkle, slot) on each
// of the 7 sparkles that belongs to another screen (s8 +1 != 0x800457A4) or whose age (s8 +0) is 11 or more (free
// slots of another screen included). What 0x8010C8D4 does (age / draw / free) is in the next group.
void menu_sparkles_update() {
    mem_w16(A_DIR, 0);
    for (s32 i = 0; i < 7; i++) {
        const u32 sp = A_SPARKLES + (u32)i * 8;
        if (mem_s8(sp + 1) == mem_s16(A_SCREEN) && mem_s8(sp + 0) < 11)
            continue;
        ovlc_8010C8D4(sp, i);
    }
}

} // namespace nm
