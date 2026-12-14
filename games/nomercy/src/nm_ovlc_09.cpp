// ovl_c (the menus) 0x801104E8-0x80111158: the match set-up screens. The hint line under a set-up screen, a numeric
// spinner, the L / R page switch between set-up screens (Royal Rumble kind, title at stake, rules; it writes the game
// mode, the category word and the Pay Per View card's rules), the screen's input handler, placing the title holders
// in the selection slots, and entering a roster-select screen. Static decomp from the asm (ovl_c IDA build), not yet
// run against a recording.
#include "nm_ovlc_09.h"
#include "nm_libultra.h"        // mem_copy
#include "nm_main_attires.h"    // wrestler_roster_word

namespace nm {

namespace {

enum : u32 {
    // main segment
    A_SCREEN       = 0x800457A4,  // s16: the current menu screen (index of the 312-byte records at 0x80158360)
    A_TITLE_RECS   = 0x800A3EB0,  // 7 x 52 bytes: title records (u8 +2 / +3 holders' wrestler indices, +4 / +5 their
                                  //      attires; +3 / +5 the second holder of the tag title)
    A_PPV_INDEX    = 0x800A5710,  // s8: the Pay Per View card's current match (guess)
    A_OPTION_7     = 0x800A946F,  // u8: option byte 7 of 0x800A9468 (meaning not known)
    A_GAME_MODE    = 0x800A9578,  // s8: game mode (match_rules.md: 1 Royal Rumble, 2 Pay Per View, 3 King of the Ring,
                                  //      7 Survival, 8 Championship, ...)
    A_CATEGORY     = 0x800A957C,  // u32: match category word (match_rules.md; 0x2 tag, 0x200 Royal Rumble)
    A_WRESTLERS_9582    = 0x800A9582,  // s16: number of wrestlers
    A_GROUP        = 0x800A9586,  // s16: the roster group shown on the roster-select screen (0-11)
    A_GROUP_PTR    = 0x800A959C,  // u32: pointer to that group's 56-byte record (0x800A9990 + 56 group)
    A_ROSTER_GROUPS = 0x800A9990, // 12 roster groups x 56 bytes (9 x {u16 roster word, u16}, +36 u16 count)
    A_RULES        = 0x800AA044,  // 12 bytes: the current rule record (kind, then option bytes 0x800AA045-)
    A_TITLE        = 0x800AA084,  // s32: the title at stake (-1 none; 1 is the tag title, from 0x80110FD0)
    A_PPV_RULES    = 0x800BD5B7,  // the Pay Per View card (0x800BD5A8, 34-byte entries) + 15: each match's rule record
    A_SLOTS_SET    = 0x800BD948,  // s32: number of selection slots already filled (0x80109264 clears it)
    // ovl_c bss / data
    A_PAD_PRESSED  = 0x8010663E,  // u16: menu buttons pressed this frame (0x8000 A, 0x4000 B, 0x2000 Z, 0x1000 Start)
    A_PAD_REPEAT   = 0x80106640,  // u16: menu buttons with auto-repeat
    A_106644       = 0x80106644,  // u16: tested against 133-135 (screen 15) and 257-258 (screen 10); meaning not known
    A_147F20       = 0x80147F20,  // s32: passed to 0x80109324 by 0x80110FD0; cleared off screens 26 / 27
    A_SEL_KIND     = 0x80158154,  // s8: the cursor of screen 7 when it was last confirmed
    A_SEL_STYLE    = 0x80158155,  // u8: the cursor of screen 6 when it was last left
    A_SEL_OPTION   = 0x80158156,  // u8: the option chosen on screen 5 (item +97 & 0xF)
    A_RULES_DONE   = 0x80158157,  // u8: set to 1 when screen 21 (rules) is left
    A_158168       = 0x80158168,  // s8: non-zero lets screen 21's page switch build the rules in every mode
    A_HISTORY_N    = 0x8015832C,  // s16: depth of the 64-entry screen history (0x8010B5D4 pushes)
    A_1595B2       = 0x801595B2,  // u16: 1 or 2 tested by screens 15 / 21 (meaning not known)
    A_159F72       = 0x80159F72,  // u16: 1 shows hint 0xF0D1 on screen 23
    A_EXTRA_GROUPS = 0x8015B278,  // 56-byte roster group records for the extra groups (index 26 / 27 used)
    A_EXTRA_GROUP26 = 0x8015B828, // = A_EXTRA_GROUPS + 26 x 56
    A_15B7C8       = 0x8015B7C8,  // s16: set to 1 when the screen changes (a redraw flag, guess)
    A_SCREEN_KIND  = 0x8015B80C,  // s32: screen set-up kind (0x80137714 tests 1 and 128; 131 for the extra groups)
    A_MENU_SFX     = 0x8015B9E0,  // s32: the menu sound to play (-1 none): 1026, 1027, 1028 tick, 1031 page
};

// Shared tail of setup_page_switch (0x80110B48): ovlc_8013B5F8(21), then screen 12 (the title choice).
inline s32 to_title_screen() {
    ovlc_8013B5F8(21);
    return 12;
}

} // namespace

// N64 0x80110504: the hint line of a set-up screen, drawn each frame through ovlc_801104A0 (text at y 208, x 360
// when its x flag is > 0, else 440; it returns -1 on Z, 1 on C-left, else 0). `item` is the selected item record (u16 +90 its help text, u32
// +100 a link record whose s16 +18 is the item's target screen).
//  - help text +90 set: hint 0xF0CF; when Z is pressed with it, open the help page (ovlc_801450E4(item, +90, 0),
//    transition step 100) and return 0.
//  - a link target of 1055: hint 0xF0D0 (with x flag = the help text id) unless in game mode 12; return -1.
//  - otherwise by screen 0x800457A4 (jump table 0x801546E8, screens 5-23):
//      5, 9   0xF0D2 except in Pay Per View (mode 2)
//      6, 7, 12  0xF0D2
//      10     0xF0D1 (x flag -1) when 0x80106644 is 133-135
//      15     0xF0D1 when 0x801595B2 == 2 and 0x80106644 is not 257 / 258
//      18     0xF0D2 in game mode 10
//      21     0xF0D3 while 0x80158168 is 0; else 0xF0D2 outside Pay Per View, or in it when 0x801595B2 == 1
//      23     0xF0D1 when 0x80159F72 == 1
//    and returns -1. (What the hint texts say is in the text bank; not read here.)
s32 setup_hints_draw(u32 item) {
    if (mem_u16(item + 90) != 0) {
        if (ovlc_801104A0(0xF0CF, 0, 0) < 0) {
            ovlc_801450E4(item, mem_u16(item + 90), 0);
            return 0;
        }
    }
    if (mem_s16(mem_u32(item + 100) + 18) == 1055) {
        if (ovlc_801091F0() != 12)
            ovlc_801104A0(0xF0D0, 0, mem_u16(item + 90));
        return -1;
    }

    const s32 s1 = 0;  // the x flag of the hints below (s1, never set otherwise)
    const s32 idx = (s16)(mem_u16(A_SCREEN) - 5);
    if ((u32)idx >= 19)
        return -1;
    switch (idx + 5) {
    case 15:  // 0x801105B4
        if (mem_u16(A_1595B2) != 2)
            return -1;
        if ((u32)(mem_u16(A_106644) - 257) < 2)
            return -1;
        ovlc_801104A0(0xF0D1, 0, s1);
        return -1;
    case 10:  // 0x801105E8
        if ((u32)(mem_u16(A_106644) - 133) < 3)
            ovlc_801104A0(0xF0D1, 0, -1);
        return -1;
    case 18:  // 0x8011060C
        if (ovlc_801091F0() != 10)
            return -1;
        ovlc_801104A0(0xF0D2, 0, s1);
        return -1;
    case 21:  // 0x80110628
        if (mem_s8(A_158168) == 0) {
            ovlc_801104A0(0xF0D3, 0, s1);
        } else if (ovlc_801091F0() != 2) {
            ovlc_801104A0(0xF0D2, 0, s1);
        } else {
            if (mem_u16(A_1595B2) != 1)
                return -1;
            ovlc_801104A0(0xF0D2, 0, s1);
        }
        return -1;
    case 5:
    case 9:  // 0x80110668
        if (ovlc_801091F0() == 2)
            return -1;
        ovlc_801104A0(0xF0D2, 0, s1);
        return -1;
    case 6:
    case 7:
    case 12:  // 0x8011067C
        ovlc_801104A0(0xF0D2, 0, s1);
        return -1;
    case 23:  // 0x80110684
        if (mem_u16(A_159F72) != 1)
            return -1;
        ovlc_801104A0(0xF0D1, 0, s1);
        return -1;
    default:  // 8, 11, 13, 14, 16, 17, 19, 20, 22
        return -1;
    }
}

// N64 0x801106C4: one step of a numeric spinner for item `id` (jump table 0x80154738, ids 20740-20745): the range
// is 60-99 for 20740, 200-411 for 20741, 0-63 for 20742 / 20743, 0-57 for 20744, 0-0 for 20745 and anything else.
// Auto-repeat bits 0x28 (L / C-up in the N64 layout) take 1 off, else 0x14 (R / C-down) add 1. Past either end the
// value is clamped when `clamp` is non-zero, else it wraps to the other end. Sound 1028 when it changed.
// Returns the new value. (The ranges suggest height in inches and weight in pounds; a guess.)
s32 setup_value_spin(s32 value, s32 id, s32 clamp) {
    s32 max = 0;  // v1
    s32 min = 0;  // a3
    const u32 k = (u32)(id - 20740);
    if (k < 6) {
        switch (k) {
        case 0: min = 60; max = 99; break;
        case 1: min = 200; max = 411; break;
        case 2:
        case 3: max = 63; break;
        case 4: max = 57; break;
        default: break;  // 5: 0x80110718
        }
    }
    const s32 old = value;
    const u16 pad = mem_u16(A_PAD_REPEAT);
    if (pad & 0x28)
        value -= 1;
    else
        value += (pad & 0x14) != 0;
    if (max < value)
        value = clamp ? max : min;
    if (value < min)
        value = clamp ? min : max;
    if (old != value)
        mem_w32(A_MENU_SFX, 1028);
    return value;
}

// N64 0x80110788: the page switch of a set-up screen (called with dir 0 for button bit 0x20, 1 for 0x10, see
// setup_screen_input). `screen` is the screen record (s16 +4 cursor, u32 +20 its 136-byte items); the item under
// the cursor gives an id (u16 +96) and an option nibble (u8 +97 & 0xF). By the current screen 0x800457A4 (jump table
// 0x80154750, screens 5-21; others keep the screen):
//   7   ovlc_80109264 (clear the selection slots), ovlc_8012D918. Outside Pay Per View: ovlc_8010D874(2) when the
//       cursor differs from 0x80158154, and 0x80158154 = cursor. Then by game mode:
//         1 (Royal Rumble): category 0x800A957C = 0x20200 / 0x10200 / 0x40200 for items 34082 / 34084 / 34083 and
//           ovlc_8012E934(); then dir 1 -> screen 9, else the title check below.
//         2 (Pay Per View): ovlc_8010D874(4) when the cursor differs from 0x80158154, 0x80158154 = cursor; dir 1 ->
//           screen 21, else the title check.
//         other: dir 1 -> ovlc_8012E934() in mode 3, else ovlc_8012DF98(); dir 0 -> the title check.
//       Title check: ovlc_801370A4() non-zero -> ovlc_8013B5F8(21) and screen 12, else screen 21.
//   9   (not in Pay Per View) ovlc_8012E9F0(); mode 3: screen 5 (dir 1) / 7; else ovlc_8012DF98() (dir 1) / 7.
//   6   ovlc_8012E2D0(item id), 0x80158155 = cursor; dir 1 -> 5; else 7, or ovlc_8012E934() and 9 in Royal Rumble.
//   5   (not in Pay Per View) option byte 0x800A946F = item +97 & 0xF; in Survival (mode 7) screen 21; else dir 1 ->
//       21, dir 0 -> 9 after ovlc_8012E934() in mode 3, or ovlc_8012DF98(). 0x80158156 = the same nibble.
//   12  ovlc_8013B988(item id) (title at stake 0x800AA084); dir 1 -> 7, else 21.
//   21  (when 0x80158168 is non-zero, or in Survival) ovlc_80134140(0) and match_rules_build (0x80135EE8), then:
//       Pay Per View -> 0x80158157 = 1; only when 0x801595B2 == 1: the rule record 0x800AA044 is copied into the
//       card's entry (0x800BD5A8 + 34 x 0x800A5710 + 15, 12 bytes) and dir 1 -> the title check (7 when none), dir
//       0 -> 7. Survival -> 5. Other modes -> 0x80158157 = 1; dir 1 -> the title check (7 when none), dir 0 -> 5.
// When the result differs from the current screen: 0x8015B7C8 = 1 and sound 1031. Returns the screen to go to.
s32 setup_page_switch(u32 screen, s32 dir) {
    const s16 cur = mem_s16(A_SCREEN);
    const u32 item = mem_u32(screen + 20) + (u32)mem_s16(screen + 4) * 136;
    s32 r = cur;  // s0
    const s32 idx = (s16)(cur - 5);

    // 0x80110888: the title check shared by screen 7's paths.
    auto title_check = [&]() -> s32 {
        if (ovlc_801370A4() == 0)
            return 21;
        return to_title_screen();
    };

    if ((u32)idx < 17) {
        switch (idx + 5) {
        case 7: {  // 0x801107F4
            ovlc_80109264();
            ovlc_8012D918();
            if (ovlc_801091F0() != 2) {
                if (mem_s8(A_SEL_KIND) != mem_s16(screen + 4))
                    ovlc_8010D874(2);
                mem_w8(A_SEL_KIND, (u8)mem_u16(screen + 4));
            }
            const s32 mode = ovlc_801091F0();
            if (mode == 1) {  // 0x801108A0
                mem_w8(A_GAME_MODE, 1);
                const u16 id = mem_u16(item + 96);
                u32 cat = 0;
                bool set = true;
                if (id == 0x8522)
                    cat = 0x20200;
                else if (id == 0x8524)
                    cat = 0x10200;
                else if (id == 0x8523)
                    cat = 0x40200;
                else
                    set = false;
                if (set) {
                    mem_w32(A_CATEGORY, cat);
                    ovlc_8012E934();
                }
                if (dir != 1)
                    r = title_check();
                else
                    r = 9;
            } else if (mode == 2) {  // 0x8011085C
                if (mem_s8(A_SEL_KIND) != mem_s16(screen + 4))
                    ovlc_8010D874(4);
                mem_w8(A_SEL_KIND, (u8)mem_u16(screen + 4));
                if (dir == 1)
                    r = 21;
                else
                    r = title_check();
            } else {  // 0x80110904
                if (dir == 1) {
                    if (ovlc_801091F0() != 3)
                        r = ovlc_8012DF98();
                    else
                        r = ovlc_8012E934();
                } else {
                    r = title_check();
                }
            }
            break;
        }
        case 9:  // 0x80110948
            if (ovlc_801091F0() == 2)
                break;
            ovlc_8012E9F0();
            if (ovlc_801091F0() == 3) {
                r = (dir == 1) ? 5 : 7;  // ((dir != 1 ? -1 : 0) & 7) | 5
            } else if (dir != 1) {
                r = 7;
            } else {
                r = ovlc_8012DF98();
            }
            break;
        case 6:  // 0x801109A8
            ovlc_8012E2D0(mem_u16(item + 96));
            mem_w8(A_SEL_STYLE, (u8)mem_u16(screen + 4));
            if (dir == 1) {
                r = 5;
            } else {
                r = 7;
                if (ovlc_801091F0() == 1) {
                    ovlc_8012E934();
                    r = 9;
                }
            }
            break;
        case 5: {  // 0x801109EC
            const s32 mode = ovlc_801091F0();
            if (mode == 2)
                break;
            r = 21;
            if (mode == 7) {
                mem_w8(A_OPTION_7, mem_u8(item + 97) & 0xF);
            } else {
                mem_w8(A_OPTION_7, mem_u8(item + 97) & 0xF);
                if (dir != 1) {
                    if (ovlc_801091F0() == 3) {
                        r = 9;
                        ovlc_8012E934();  // result unused (s0 is set in the call's delay slot)
                    } else {
                        r = ovlc_8012DF98();
                    }
                }
            }
            mem_w8(A_SEL_OPTION, mem_u8(item + 97) & 0xF);
            break;
        }
        case 12:  // 0x80110BC4
            ovlc_8013B988(mem_u16(item + 96));
            r = (dir == 1) ? 7 : 21;
            break;
        case 21: {  // 0x80110A88
            if (mem_s8(A_158168) == 0) {
                if (ovlc_801091F0() != 7)
                    break;
            }
            ovlc_80134140(0);
            ovlc_80135EE8();
            const s32 mode = ovlc_801091F0();
            if (mode == 2) {  // 0x80110AE4
                const u16 v = mem_u16(A_1595B2);
                mem_w8(A_RULES_DONE, 1);
                if (v != 1)
                    break;
                const u32 dst = A_PPV_RULES + (u32)((s32)mem_s8(A_PPV_INDEX) * 34);
                if (dir != 1) {  // 0x80110B58
                    r = 7;
                    mem_copy(A_RULES, dst, 12);
                    break;
                }
                mem_copy(A_RULES, dst, 12);
                if (ovlc_801370A4() == 0)
                    r = 7;
                else
                    r = to_title_screen();
                break;
            }
            r = 5;
            if (mode == 7)
                break;
            if (dir == 1) {  // 0x80110B90
                if (ovlc_801370A4() == 0)
                    r = 7;
                else
                    r = to_title_screen();
            }
            mem_w8(A_RULES_DONE, 1);
            break;
        }
        default:  // 8, 10, 11, 13-20: 0x80110BDC
            break;
        }
    }

    if (r != mem_s16(A_SCREEN)) {
        mem_w16(A_15B7C8, 1);
        mem_w32(A_MENU_SFX, 1031);
    }
    return r;
}

// N64 0x80110C20: a set-up screen's buttons. `screen` is the screen record, `item` the selected item (u32 +100 its
// link record, s16 +18 the target screen; negative: no target). Returns the screen / target to go to, -1 for none.
//  - A or Start pressed (0x9000) on an item with a target: Start -> target = ovlc_8010CE74(screen); A -> push the
//    current screen and cursor on the history (ovlc_8010B5D4) and target = the item's. Go there (ovlc_8010F0A8),
//    0x8015B7C8 = 1; after A, when the history depth 0x8015832C is back where it was and no sound is queued, sound
//    1026.
//  - else B (0x4000, pressed or repeating): target = ovlc_8010D44C(screen, item); 512 (back) with history: sound 1027;
//    a target >= 0 other than 512 and not the current screen: go there (ovlc_8010F0A8), 0x8015B7C8 = 1. Returns the
//    target (or ovlc_8010F0A8's result).
//  - else, on an item with a target, bit 0x20 -> setup_page_switch(screen, 0), bit 0x10 -> setup_page_switch(screen,
//    1) (L / R in the N64 layout, pressed or repeating).
s32 setup_screen_input(u32 screen, u32 item) {
    const u16 pressed = mem_u16(A_PAD_PRESSED);
    s32 r = -1;  // a0
    if ((pressed & 0x9000) && mem_s16(mem_u32(item + 100) + 18) >= 0) {
        s32 depth = -1;  // s2
        s32 target;
        if (pressed & 0x1000) {
            target = ovlc_8010CE74(screen);
        } else {
            const s32 a0 = mem_s16(A_SCREEN);
            const s32 a1 = mem_s16(screen + 4);
            depth = mem_s16(A_HISTORY_N);
            ovlc_8010B5D4(a0, a1);
            target = mem_s16(mem_u32(item + 100) + 18);
        }
        const s32 v = ovlc_8010F0A8(target, screen, item);
        mem_w16(A_15B7C8, 1);
        if (mem_u16(A_PAD_PRESSED) & 0x1000)
            return v;
        if (mem_s16(A_HISTORY_N) == depth)
            return v;
        if (mem_s32(A_MENU_SFX) >= 0)
            return v;
        mem_w32(A_MENU_SFX, 1026);
        return v;
    }

    const u16 buttons = mem_u16(A_PAD_PRESSED) | mem_u16(A_PAD_REPEAT);
    if (buttons & 0x4000) {  // 0x80110D1C
        r = ovlc_8010D44C(screen, item);
        if (r == 512 && mem_s16(A_HISTORY_N) > 0)
            mem_w32(A_MENU_SFX, 1027);
        if (r >= 0 && r != 0x200) {
            if (r == mem_s16(A_SCREEN))
                return r;
            const s32 v = ovlc_8010F0A8(r, screen, item);
            mem_w16(A_15B7C8, 1);
            return v;
        }
        return r;
    }
    if (mem_s16(mem_u32(item + 100) + 18) < 0)  // 0x80110D9C
        return r;
    if (buttons & 0x20)
        return setup_page_switch(screen, 0);
    if (buttons & 0x10)
        return setup_page_switch(screen, 1);
    return r;
}

// N64 0x80110DF4: puts the holders of the title at stake (0x800AA084, record 0x800A3EB0 + 52 t: u8 +2 / +3 the
// holders' wrestler indices, +4 / +5 their attires) into the selection slots through ovlc_8010ABD8(slot,
// wrestler_roster_word(index), attire):
//  - King of the Ring (mode 3) with a tag category (0x800A957C & 0x2): both holders in slots 0 and 1, and with
//    `set_count` 0x800BD948 = 2.
//  - mode 3 otherwise, or a Royal Rumble category (0x200): the holder in slot 0, and with `set_count` 0x800BD948 = 1.
//  - other modes: a tag category puts the holders in slots 2 and 3 (the second team); else the holder goes in the
//    last slot (0x800A9582 wrestlers - 1).
void title_holders_to_slots(s32 set_count) {
    const s32 t = mem_s32(A_TITLE);
    const u32 rec = A_TITLE_RECS + (u32)(t * 52);
    bool slot0 = false;  // 0x80110EB0
    if (ovlc_801091F0() == 3) {
        if (mem_u32(A_CATEGORY) & 0x2) {
            ovlc_8010ABD8(0, wrestler_roster_word(mem_u8(rec + 2)), mem_u8(rec + 4));
            ovlc_8010ABD8(1, wrestler_roster_word(mem_u8(rec + 3)), mem_u8(rec + 5));
            if (set_count != 0)
                mem_w32(A_SLOTS_SET, 2);
            return;
        }
        slot0 = true;
    } else {
        const u32 cat = mem_u32(A_CATEGORY);
        if (cat & 0x200) {
            slot0 = true;
        } else if (cat & 0x2) {  // 0x80110EE8
            ovlc_8010ABD8(2, wrestler_roster_word(mem_u8(rec + 2)), mem_u8(rec + 4));
            ovlc_8010ABD8(3, wrestler_roster_word(mem_u8(rec + 3)), mem_u8(rec + 5));
            return;
        } else {  // 0x80110F1C
            const s32 roster = wrestler_roster_word(mem_u8(rec + 2));
            ovlc_8010ABD8(mem_s16(A_WRESTLERS_9582) - 1, roster, mem_u8(rec + 4));
            return;
        }
    }
    if (slot0) {
        ovlc_8010ABD8(0, wrestler_roster_word(mem_u8(rec + 2)), mem_u8(rec + 4));
        if (set_count != 0)
            mem_w32(A_SLOTS_SET, 1);
    }
}

// N64 0x80110F58: builds extra roster group 26 + n (0x8015B278 + 56 (26 + n) = 0x8015B828 + 56 n): nine entries of
// {u16 roster word, u16} = {0x0A01 + i, 65 + i} for n == 0, {0x0A0A + i, 74 + i} otherwise, and the count u16 +36 = 9.
// The second words are wrestler indices 65-82 (the list 0x800477E8 also holds 65-82; which wrestlers these are, and
// what the 0x0A roster words mean, is not settled).
void roster_group_extra_build(s32 n) {
    s32 word, idx;
    if (n == 0) {
        word = 2561;
        idx = 65;
    } else {
        word = 2570;
        idx = 74;
    }
    u32 off = (u32)(n * 56);
    for (s32 i = 0; i < 9; i++) {
        mem_w16(A_EXTRA_GROUP26 + off, (u16)word);
        word += 1;
        mem_w16(A_EXTRA_GROUP26 + off + 2, (u16)idx);
        idx += 1;
        off += 4;
    }
    mem_w16(A_EXTRA_GROUP26 + (u32)(n * 56) + 36, 9);
}

// N64 0x80110FD0: enters roster-select screen `screen` (26 / 27 by the callers seen). First steps the shown roster
// group 0x800A9586 forward (wrapping at 12) until ovlc_801371EC accepts it (loops forever if none does). In game mode
// 12 the group pointer 0x800A959C is extra group `screen` (0x8015B278 + 56 screen, built by roster_group_extra_build
// (screen - 26)) and 0x8015B80C = 131; otherwise it is roster group 0x800A9990 + 56 group. Then ovlc_80137714(screen);
// 0x80147F20 = 0 unless the current screen is 26 / 27. With `setup`: a title at stake 0x800AA084 that does not suit
// the category is dropped (title 1 only with a tag category, the others only without), then the selection slots are
// cleared (ovlc_80109264) when there is no title, else filled with its holders (title_holders_to_slots(1)). Last,
// ovlc_80109324(0x80147F20).
void roster_select_enter(s32 screen, s32 setup) {
    for (;;) {
        if (ovlc_801371EC(mem_s16(A_GROUP)) != 0)
            break;
        const u16 g = (u16)(mem_u16(A_GROUP) + 1);
        mem_w16(A_GROUP, g);
        if (!((s16)g < 12))
            mem_w16(A_GROUP, 0);
    }
    if (ovlc_801091F0() == 12) {
        roster_group_extra_build(screen - 26);
        mem_w32(A_GROUP_PTR, A_EXTRA_GROUPS + (u32)(screen * 56));
        mem_w32(A_SCREEN_KIND, 131);
    } else {
        mem_w32(A_GROUP_PTR, A_ROSTER_GROUPS + (u32)(mem_s16(A_GROUP) * 56));
    }
    ovlc_80137714(screen);
    if (!((u32)(mem_u16(A_SCREEN) - 26) < 2))
        mem_w32(A_147F20, 0);
    if (setup != 0) {
        s32 t = mem_s32(A_TITLE);
        const u32 tag = mem_u32(A_CATEGORY) & 0x2;
        if (t >= 0) {
            const bool drop = tag ? (t != 1) : (t == 1);
            if (drop)
                mem_w32(A_TITLE, (u32)-1);
            t = mem_s32(A_TITLE);
        }
        if (t == -1)
            ovlc_80109264();
        else
            title_holders_to_slots(1);
    }
    ovlc_80109324(mem_s32(A_147F20));
}

}  // namespace nm
