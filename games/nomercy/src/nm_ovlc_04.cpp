// ovl_c 0x8010A070-0x8010B49C (menus / match set-up): the menu overlay's entry (a fresh start, or the return from a
// match: result codes, title changes, the next screen by game mode), the 50-entry selection table 0x800A95A0, a random
// wrestler pick, the four slots' names / pads / match outcome, the title winner, and the preview-model loader.
// Static decomp from the asm (ovl_c IDA build), not yet run against a recording; nothing calls these yet.
#include "nm_ovlc_04.h"
#include "nm_main_attires.h"
#include "nm_main_objects_draw.h"
#include "nm_ovla_01.h"
#include "nm_ovla_04.h"
#include "nm_ovla_07.h"
#include "nm_ovla_08.h"
#include "nm_ovla_09.h"
#include "nm_ovla_11.h"

namespace nm {

namespace {

enum : u32 {
    // main segment
    A_SCREEN = 0x800457A4,         // s16: the current menu screen (index into C_SCREENS)
    A_SAVED_SCREEN = 0x800457A6,   // s16: the screen saved by menu_screen_save; read by menu_enter as its entry argument
                                   // (0 = first entry; 2-4 = enter that screen fresh; else back from a match)
    A_SAVED_CURSOR = 0x800457A8,   // u16: the saved screen's record +4
    A_WIN_SLOT = 0x8008FA60,       // s32: the first winning slot (title_winner_find; -1 none)
    A_SLOT_BYTES = 0x80091CB5,     // u8: set to 0xFF here (main segment; meaning unknown)
    A_SLOT_KIND = 0x8009ED1C,      // u32: which screen / overlay of the 0x80106760 slot runs (nm_ovla_12)
    A_SCENE_TIMER = 0x8009ED18,    // s32: frames in the menu step machine's current step
                                   // winning team in tag, 0x800-0x2000000 the result code (match_rules.md)
    A_PROMPT_PARAM = 0x800A10D4,   // s32: the prompt's parameter (nm_ovla_14)
    A_A3E31 = 0x800A3E31,          // s8: written with 0x800A9461 (= -0x800A9460)
    A_TITLES = 0x800A3EB0,         // 7 title records of 52 bytes: +2 / +3 holders' wrestler indexes, +4 / +5 attires
    A_MATCHES = 0x800A84F8,        // 8-byte match records (tournament / card); pair_result_set writes entry -1
    A_STEP = 0x800A872C,           // s32: the menu step machine's step (93 = the results' preview models)
    A_PAK_STATUS = 0x800A93C4,     // s32: the Controller Pak / prompt code word
    A_FLOW_FLAGS = 0x800A9418,     // s32: the step machine's flow flags (-2 = return from a prompt)
    A_A9460 = 0x800A9460,          // s8: the menu's start screen / entry argument
    A_A9461 = 0x800A9461,          // s8
    A_GAME_MODE = 0x800A9578,      // s8: the game mode (match_rules.md: 0 Exhibition, 1 Royal Rumble, 2 Pay Per View,
                                   // 3 King of the Ring, 4 Guest Referee, 7 Survival, 8 Championship, ...)
    A_CHAMP_TITLE = 0x800A9579,    // s8: the title (0-6) of Championship mode (guess: it picks the belt shown)
    A_CATEGORY = 0x800A957C,       // u32: the match category word (match_rules.md: 0x01 single, 0x02 tag, 0x04 triple,
                                   // 0x08 handicap, 0x10 cage, 0x20 survival, 0x80 guest referee, 0x200 rumble)
    A_WRESTLER_COUNT_9582 = 0x800A9582, // s16: number of wrestlers (match_rules.md)
    A_GROUP_CURSOR = 0x800A9584,   // s16: the cursor within the roster group
    A_GROUP = 0x800A9586,          // s16: the current roster group (0-11)
    A_A9588 = 0x800A9588,          // s16
    A_ENTRANT_COUNT_958A = 0x800A958A,  // s16: number of entrants (8 at a fresh start)
    A_IN_RING = 0x800A958C,        // s16: wrestlers in the ring (4 in a Royal Rumble)
    A_A958E = 0x800A958E,          // s16
    A_A9590 = 0x800A9590,          // s16
    A_GROUP_PTR = 0x800A959C,      // u32: the current roster group's record (0x800A9990 + 56 group)
    A_ENTRANTS = 0x800A95A0,       // 50 x 12 bytes: +0 s16 roster word (-1 empty, negated = disabled), +2 u8 attire,
                                   // +3 u8 (meaning not known); in tag an entrant (a side) is two entries, 24 bytes
    A_ROSTER_GROUPS = 0x800A9990,  // 12 roster groups x 56 bytes
    A_TITLE_SEL = 0x800AA084,      // s32: the title at stake (-1 none)
    A_PICKS = 0x800BD948,          // s32: cleared here (pick count, nm_ovla_19)
    // ovl_a (the first overlay slot, loaded with ovl_c)
    A_F295C = 0x800F295C,          // s32: counted down by the menu loop
    A_ONCE = 0x800F2970,           // u8: 0 until the first menu_enter has run 0x80146180 / 0x80146610
    A_PAD_SEL = 0x80104CFC,        // s32: the pad the menus read
    A_FADE = 0x801056D0,           // s32: screen fade level (0 clear, 255 full)
    A_MODEL_SCREEN = 0x801056E0,   // s32: the preview models' screen id (-1 none, -2 with a portrait, -7, -13 ...)
    A_A6138 = 0x80106138,          // s32: cleared here
    A_MODEL_ROSTER = 0x801064B0,   // s32[4]: per preview slot, the roster word shown (-1 none)
    A_A6518 = 0x80106518,          // s32: set to -1 here
    A_MODEL_FLAGS = 0x80106660,    // s32[4]: per preview slot, the attire / flags word
    // ovl_c bss
    C_BRACKET_EXIT = 0x80147F20,   // s32: cleared by roster_pick_random
    C_FIRST = 0x80147F2C,          // s32: set to 1 at a first entry
    C_158150 = 0x80158150,         // s32
    C_158164 = 0x80158164,         // s32: set to -1 on the return from a match
    C_1581B0 = 0x801581B0,         // s32: set to -1 here
    C_MENU_ID = 0x801581C0,        // s16: the menu id the step machine tests
    C_1581E8 = 0x801581E8,         // s8
    C_RESULT_TEXT = 0x801582C0,    // s32: the result text index (ovlc_80109EF8 of the cause word)
    C_COUNTDOWN = 0x8015832C,      // s16: a countdown the menu loop runs (cleared here)
    C_KOTR_RESULT = 0x80158344,    // s32: the result code kept for King of the Ring
    C_SCREENS = 0x80158360,        // menu screen records, 312 bytes each (+4 u16 cursor, +10 s16, +12 s16)
    C_BRACKET = 0x80158FA4,        // u32: the King of the Ring bracket object (+76 s8)
    C_RUMBLE_ROSTER = 0x8016B920,  // u16[]: Royal Rumble entrants' roster words (guess)
    C_RUMBLE_ATTIRE = 0x8015961D,  // s8, stride 2: Royal Rumble entrants' attires (guess)
    C_PORTRAIT = 0x8015833C,       // s32: set to 1 when preview_model_set adds a portrait
    C_15B7C8 = 0x8015B7C8,         // s16: set to 1 here
    C_ROSTER_MODE = 0x8015B80C,    // s32: bit 0x80 = a wrestler may be picked once only (any attire)
    C_RESULT_CODE = 0x8015B810,    // s32: the result code (ovlc_80138360) on the return from a match
    C_MENU_SFX = 0x8015B9E0,       // s32: -1 here (a menu sound per nm_ovla_16, the entered screen per match_rules.md)
};

enum : u32 { ENT_ROSTER = 0, ENT_ATTIRE = 2, ENT_B3 = 3, ENT_SIZE = 12, SCR_CURSOR = 4, SCR_W10 = 10, SCR_W12 = 12,
             SCR_SIZE = 312 };

inline u32 entrant(s32 i) { return A_ENTRANTS + ENT_SIZE * (u32)i; }
inline u32 screen_rec(s32 s) { return C_SCREENS + SCR_SIZE * (u32)s; }

}  // namespace

// N64 0x8010A070: a result between entrants a and b: 4 when a == b, -1 when both are in 0..count-1 (0x800A958A),
// else 0. (No table is read: the pair's stored result looks compiled out; -1 reads as "not played", a guess.)
s32 pair_result_get(s32 a, s32 b) {
    if (a == b)
        return 4;
    if (a < 0)
        return 0;
    const s32 n = mem_s16(A_ENTRANT_COUNT_958A);
    if ((a >= n) | (b < 0))
        return 0;
    if (b < n)
        return -1;
    return 0;
}

// N64 0x8010A0B4: records `result` between entrants a and b (1 / 2 = which won, guess): 4 when a == b, 0 when either
// is out of range. With b < a the result is mirrored (1 <-> 2). The record is filled by ovlc_80109FF4; its index is a
// constant -1 in the code, so it always writes 0x800A84F0 (entry -1 of the 8-byte table 0x800A84F8). Returns the
// (mirrored) result.
s32 pair_result_set(s32 a, s32 b, s32 result) {
    if (a == b)
        return 4;
    if (a < 0)
        return 0;
    const s32 n = mem_s16(A_ENTRANT_COUNT_958A);
    if ((a >= n) | (b < 0))
        return 0;
    if (!(b < n))
        return 0;
    if (b < a) {
        if (result == 1)
            result = 2;
        else if (result == 2)
            result = 1;
    }
    ovlc_80109FF4(A_MATCHES + 8u * (u32)-1, result);
    return result;
}

// N64 0x8010A158: saves the current screen (0x800457A4 -> 0x800457A6) and its record's cursor (+4 -> 0x800457A8),
// for menu_enter to come back to.
void menu_screen_save() {
    const u16 scr = mem_u16(A_SCREEN);
    const u16 cur = mem_u16(screen_rec((s16)scr) + SCR_CURSOR);
    mem_w16(A_SAVED_SCREEN, scr);
    mem_w16(A_SAVED_CURSOR, cur);
}

// N64 0x8010A19C: after a title match (saved screen 11): gives title 0x800AA084 to the winners, the first winning slot
// w = 0x8008FA60 (title_winner_find): in tag (category 0x02) slots w and w + 1's roster words / attires (0x800A4038,
// 0x800A8958); in a Royal Rumble (0x200) entrant w's from 0x8016B920 / 0x8015961D (second holder 0); else slot w's
// (second holder 0). Clears 0x800AA084 to -1. Then the next screen: Pay Per View (mode 2) ovlc_80139A44 with the
// result code (and 0x8015832C = 0); otherwise ovlc_8012D2EC(0x800A9460), 0x8015832C = 0, 0x800A3E31 = -0x800A9460,
// 0x800A9461 = 0x800A9460 - 2, and the screen is 0x800A9460.
s32 title_match_award() {
    const u32 cat = mem_u32(A_CATEGORY);
    const s32 w = mem_s32(A_WIN_SLOT);
    if (cat & 0x2) {
        const u32 o = 4u * (u32)w;
        title_holder_set(mem_s32(A_TITLE_SEL), mem_u16(A_SLOT_ROSTER_IN + o + 2), (u8)mem_s8(A_SLOT_BANK_IN + o + 3),
                         mem_u16(A_SLOT_ROSTER_IN + o + 6), (u8)mem_s8(A_SLOT_BANK_IN + o + 7));
    } else if (cat & 0x200) {
        const u32 o = 2u * (u32)w;
        title_holder_set(mem_s32(A_TITLE_SEL), mem_u16(C_RUMBLE_ROSTER + o), (u8)mem_s8(C_RUMBLE_ATTIRE + o), 0, 0);
    } else {
        const u32 o = 4u * (u32)w;
        title_holder_set(mem_s32(A_TITLE_SEL), mem_u16(A_SLOT_ROSTER_IN + o + 2), (u8)mem_s8(A_SLOT_BANK_IN + o + 3), 0, 0);
    }
    mem_w32(A_TITLE_SEL, (u32)-1);
    s32 r;
    if (ovlc_801091F0() == 2) {
        r = ovlc_80139A44(ovlc_80138360());
        mem_w16(C_COUNTDOWN, 0);
    } else {
        ovlc_8012D2EC(mem_s8(A_A9460));
        r = mem_s8(A_A9460);
        mem_w16(C_COUNTDOWN, 0);
        mem_w8(A_A3E31, (u8)-r);
        mem_w8(A_A9461, (u8)(r - 2));
    }
    return r;
}

// N64 0x8010A2E8: the screen to show after a match. Saved screen 11 (a title match): title_match_award. Otherwise by
// game mode (ovlc_801091F0): 3 King of the Ring: 0x80158344 = the result code (ovlc_80138360), the bracket screen
// (ovlc_80130D54), then ovlc_80109928(bracket +76) until it returns 0; 2 Pay Per View: ovlc_80139A44(result code);
// 8 Championship: ovla_800EEE28, and for screen 26 ovlc_80110FD0(26, 0); 7 Survival (unless the screen is 24):
// ovlc_8013977C(cause word != 0); others (and Survival on screen 24): ovlc_8012D2EC(0x800A9460) and screen 0x800A9460
// with 0x800A3E31 = -it, 0x800A9461 = it - 2. Always clears 0x8015832C.
s32 menu_after_match_screen() {
    s32 s;
    if (mem_s16(A_SAVED_SCREEN) == 11) {
        s = title_match_award();
    } else {
        const s32 mode = ovlc_801091F0();
        bool def = false;
        if (mode == 3) {
            mem_w32(C_KOTR_RESULT, (u32)ovlc_80138360());
            s = ovlc_80130D54();
            while (ovlc_80109928(mem_s8(mem_u32(C_BRACKET) + 76)) != 0) {
            }
        } else if (mode == 2) {
            s = ovlc_80139A44(ovlc_80138360());
        } else if (mode == 8) {
            s = ovla_800EEE28();
            if (s == 26)
                ovlc_80110FD0(26, 0);
        } else if (mode == 7) {
            if (mem_s16(A_SCREEN) == 24) {
                def = true;
            } else {
                s = ovlc_8013977C(mem_u32(A_RESULT_CAUSE) != 0 ? 1 : 0);
            }
        } else {
            def = true;
        }
        if (def) {
            ovlc_8012D2EC(mem_s8(A_A9460));
            s = mem_s8(A_A9460);
            mem_w8(A_A3E31, (u8)-s);
            mem_w8(A_A9461, (u8)(s - 2));
        }
    }
    mem_w16(C_COUNTDOWN, 0);
    return s;
}

// N64 0x8010A458: the menu overlay's entry. Resets the menu state (0x8009ED1C = 3, sound / ids to -1, counters 0),
// ovlc_8010D874(0); then by the entry argument 0x800457A6:
//  - 0 (first entry) or 2-4 (enter that screen fresh): screen = the argument (0: screen 0, 0x800A9460 = 2, roster
//    group 0, 0x80147F2C = 1); fade 255; clears the selection set-up (0x800A9584 / 88 / 8E / 90, game mode 0x800A9578,
//    category 0x800A957C), entrants 0x800A958A = 8, roster group record 0x800A959C, the 50 entrants' roster words to
//    -1; rule preset 75 (rules_preset_load), ovlc_80109264, ovlc_801091FC, ovlc_80135728(0); wrestlers 0x800A9582 = 8;
//    cause word 0x800A10EC = 0.
//  - otherwise (back from a match): clears the step machine (0x800A10D4, 0x800A9418, 0x800A93C4, 0x8009ED18,
//    0x800A872C), 0x80158164 = -1; fade 0 under g_match_type 0x08000000 else 255. With a result (cause word != 0):
//    0x8015B810 = the result code, 0x801582C0 = the result text. The next screen: menu_after_match_screen when there is
//    no result, under 0x08000000 unless (category 0x80000 with 2 entrants), in Survival (0x20), or a Royal Rumble in
//    Championship mode (8); a Royal Rumble otherwise: ovlc_80140104(title_winner_find()); every other category:
//    ovlc_8014000C(title_winner_find()), step 93 (the results' preview models), 0x800A9418 = -2, timer 0, and the
//    screen's record +10 = 1.
// Then the camera path by screen (cam_path_restart): screen 2 -> (50, 52) and 0x800A9461 = 0; 3, 23, 24 -> (50, 53)
// and 1; 4 -> (50, 54) and 2; others (12, 1) and -1 (jump table 0x80153FA8). 0x80106518 = -1, ovlc_80144FF0, and once
// per boot (0x800F2970) ovlc_80146180 and ovlc_80146610(0).
void menu_enter() {
    const s32 neg1 = -1;
    mem_w32(A_SLOT_KIND, 3);
    mem_w32(C_MENU_SFX, (u32)neg1);
    mem_w32(A_A6138, 0);
    mem_w32(A_PICKS, 0);
    mem_w16(C_COUNTDOWN, 0);
    mem_w16(C_15B7C8, 1);
    mem_w32(A_PAD_SEL, 0);
    mem_w32(C_158150, 0);
    mem_w32(A_F295C, 0);
    mem_w16(C_MENU_ID, 0);
    mem_w32(C_ROSTER_MODE, 0);
    mem_w32(C_1581B0, (u32)neg1);
    ovlc_8010D874(0);
    const s32 arg = mem_s16(A_SAVED_SCREEN);
    if (arg == 0 || arg == 2 || (u16)(arg - 3) < 2) {
        if (arg == 0) {
            mem_w8(A_A9460, 2);
            mem_w16(A_SCREEN, 0);
            mem_w16(A_GROUP, 0);
            mem_w32(C_FIRST, 1);
        } else {
            mem_w16(A_SCREEN, (u16)arg);
            mem_w8(A_A9460, (u8)arg);
        }
        const s32 group = mem_s16(A_GROUP);
        mem_w32(A_FADE, 255);
        mem_w8(C_1581E8, 0);
        mem_w16(A_GROUP_CURSOR, 0);
        mem_w16(A_A9588, 0);
        mem_w16(A_A9590, 0);
        mem_w16(A_A958E, 0);
        mem_w16(A_ENTRANT_COUNT_958A, 8);
        mem_w8(A_GAME_MODE, 0);
        mem_w32(A_CATEGORY, 0);
        mem_w32(A_GROUP_PTR, A_ROSTER_GROUPS + 56u * (u32)group);
        for (s32 off = 588; off >= 0; off -= 12)  // entrants 49..0
            mem_w16(A_ENTRANTS + (u32)off + ENT_ROSTER, (u16)neg1);
        rules_preset_load(75);
        ovlc_80109264();
        ovlc_801091FC();
        ovlc_80135728(0);
        mem_w16(A_WRESTLER_COUNT_9582, 8);
        mem_w32(A_RESULT_CAUSE, 0);
    } else {
        const u32 type = g_match_type;
        mem_w32(A_PROMPT_PARAM, 0);
        mem_w32(A_FLOW_FLAGS, 0);
        mem_w32(A_PAK_STATUS, 0);
        mem_w32(A_SCENE_TIMER, 0);
        mem_w32(A_STEP, 0);
        mem_w32(C_158164, (u32)neg1);
        if (type & match_type::Headless)
            mem_w32(A_FADE, 0);
        else
            mem_w32(A_FADE, 255);
        int path = 0;  // 0 = menu_after_match_screen, 1 = ovlc_80140104, 2 = ovlc_8014000C
        if (mem_u32(A_RESULT_CAUSE) != 0) {
            menu_return_nop();
            mem_w32(C_RESULT_CODE, (u32)ovlc_80138360());
            mem_w32(C_RESULT_TEXT, (u32)ovlc_80109EF8(mem_u32(A_RESULT_CAUSE)));
            bool cont = true;
            if (g_match_type & match_type::Headless) {
                if (!(mem_u32(A_CATEGORY) & 0x80000) || mem_s16(A_ENTRANT_COUNT_958A) != 2)
                    cont = false;
            }
            if (cont) {
                const u32 cat = mem_u32(A_CATEGORY);
                if (cat & 0x20)
                    path = 0;
                else if (!(cat & 0x200))
                    path = 2;
                else if (ovlc_801091F0() != 8)
                    path = 1;
                else
                    path = 0;
            }
        }
        if (path == 0) {
            mem_w16(A_SCREEN, (u16)menu_after_match_screen());
        } else if (path == 1) {
            mem_w16(A_SCREEN, (u16)ovlc_80140104(title_winner_find()));
        } else {
            const s32 scr = ovlc_8014000C(title_winner_find());
            mem_w32(A_STEP, 93);
            mem_w16(A_SCREEN, (u16)scr);
            mem_w32(A_FLOW_FLAGS, (u32)-2);
            mem_w32(A_SCENE_TIMER, 0);
            mem_w16(screen_rec((s16)scr) + SCR_W10, 1);
        }
    }
    // 0x8010A7B0: the camera path by screen (jump table 0x80153FA8, screens 2-24).
    const s32 k = (s16)(u16)(mem_u16(A_SCREEN) - 2);
    s32 b61;
    bool store61 = true;
    switch ((u32)k < 23 ? k + 2 : -1) {
    case 2:
        cam_path_restart(50, 52);
        mem_w8(A_A9461, 0);
        store61 = false;
        break;
    case 3:
    case 23:
    case 24:
        cam_path_restart(50, 53);
        b61 = 1;
        break;
    case 4:
        cam_path_restart(50, 54);
        b61 = 2;
        break;
    default:
        cam_path_restart(12, 1);
        b61 = -1;
        break;
    }
    if (store61)
        mem_w8(A_A9461, (u8)b61);
    mem_w32(A_A6518, (u32)neg1);
    ovlc_80144FF0();
    if (mem_s8(A_ONCE) == 0) {
        ovlc_80146180();
        ovlc_80146610(0);
        mem_w8(A_ONCE, (u8)(mem_u8(A_ONCE) + 1));
    }
}

// N64 0x8010A894 (nullsub_14): empty; menu_enter calls it on the return from a match with a result.
void menu_return_nop() {}

// N64 0x8010A89C: -1 when roster word `roster` is already among the 50 entrants (0x800A95A0) with attire `attire`, or
// with any attire under 0x8015B80C bit 0x80; 0 otherwise, and 0 for attire 4 and up.
s32 entrant_taken(s32 roster, u32 attire) {
    if (!(attire < 4))
        return 0;
    const u32 once = mem_u32(C_ROSTER_MODE) & 0x80;
    for (s32 i = 0; i < 50; i++) {
        if (mem_s16(entrant(i) + ENT_ROSTER) != roster)
            continue;
        if (mem_u8(entrant(i) + ENT_ATTIRE) == attire)
            return -1;
        if (once != 0)
            return -1;
    }
    return 0;
}

// N64 0x8010A908: the first attire (0-3) of `roster` not taken by an entrant; -1 when all four are.
s32 entrant_free_attire(s32 roster) {
    s32 k = 0;
    do {
        if (entrant_taken(roster, (u32)k) == 0)
            return k;
        k++;
    } while (k < 4);
    return -1;
}

// N64 0x8010A960: steps `roster`'s attire from `attire` by `step` (wrapping 0-3) to the next one not taken; `attire`
// unchanged when none is free or the walk comes back to it.
s32 entrant_attire_cycle(s32 roster, s32 attire, s32 step) {
    if (entrant_free_attire(roster) < 0)
        return attire;
    s32 k = attire + step;
    for (;;) {
        k &= -(s32)(k < 4);  // 4 and up wrap to 0
        if (k < 0)
            k = 3;
        if (k == attire)
            return attire;
        if (entrant_taken(roster, (u32)k) == 0)
            return k;
        k += step;
    }
}

// N64 0x8010A9E8: the random pick on the wrestler select. Draws rng_main() % 65 as a wrestler index until it has a
// roster word (> 0) in a roster group below 12 that has pickable wrestlers (ovlc_801371EC), passes the filters
// ovlc_801373E4 / ovlc_801370FC, has a free attire and passes ovlc_80137064. The cursor 0x800A9584 = its position in the
// group (ovlc_80137318). Same group as 0x800A9586: the current screen's record +4 = that position, and the result is
// the screen on entry; another group: the other of screens 26 / 27 is the result (both records +12 = 0, the current
// one's +4 = 10). Then 0x80147F20 = 0 and the group 0x800A9586 = the pick's.
s32 roster_pick_random() {
    const s32 scr0 = mem_s16(A_SCREEN);
    s32 roster, group;
    for (;;) {
        const s32 r = (s32)rng_main();
        roster = wrestler_roster_word(r % 65);
        if (roster <= 0)
            continue;
        group = roster_group_of(roster);
        if (!(group < 12))
            continue;
        if (ovlc_801371EC(group) == 0)
            continue;
        if (ovlc_801373E4(roster) == 0)
            continue;
        if (ovlc_801370FC(roster) == 0)
            continue;
        if (entrant_free_attire(roster) < 0)
            continue;
        if (ovlc_80137064(roster) == 0)
            continue;
        break;
    }
    const s32 pos = ovlc_80137318(group, roster);
    mem_w16(A_GROUP_CURSOR, (u16)pos);
    s32 ret;
    if (group == mem_s16(A_GROUP)) {
        mem_w16(screen_rec(mem_s16(A_SCREEN)) + SCR_CURSOR, (u16)pos);
        ret = scr0;
    } else {
        const s32 cur = mem_s16(A_SCREEN);
        const s32 other = (cur == 26) ? 27 : 26;
        mem_w16(screen_rec(cur) + SCR_W12, 0);
        mem_w16(screen_rec(other) + SCR_W12, 0);
        mem_w16(screen_rec(cur) + SCR_CURSOR, 10);
        ret = other;
    }
    mem_w32(C_BRACKET_EXIT, 0);
    mem_w16(A_GROUP, (u16)group);
    return ret;
}

// N64 0x8010ABA0: the number of the 50 entrants with a roster word above 0.
s32 entrants_count() {
    s32 n = 0;
    for (s32 i = 0; i < 50; i++)
        n += 0 < mem_s16(entrant(i) + ENT_ROSTER);
    return n;
}

// N64 0x8010ABD8: entrant i = roster word / attire.
void entrant_set(s32 i, s32 roster, s32 attire) {
    mem_w16(entrant(i) + ENT_ROSTER, (u16)roster);
    mem_w8(entrant(i) + ENT_ATTIRE, (u8)attire);
}

// N64 0x8010AC00: entrant i = roster word / attire / byte +3.
void entrant_set_full(s32 i, s32 roster, s32 attire, s32 b3) {
    mem_w16(entrant(i) + ENT_ROSTER, (u16)roster);
    mem_w8(entrant(i) + ENT_ATTIRE, (u8)attire);
    mem_w8(entrant(i) + ENT_B3, (u8)b3);
}

// N64 0x8010AC34: the same as entrant_set (a second copy in the overlay).
void entrant_set_b(s32 i, s32 roster, s32 attire) {
    mem_w16(entrant(i) + ENT_ROSTER, (u16)roster);
    mem_w8(entrant(i) + ENT_ATTIRE, (u8)attire);
}

// N64 0x8010AC5C: negates entrant i's roster word when it is above 0 (marks it out, keeping the word).
void entrant_disable(s32 i) {
    const s16 r = mem_s16(entrant(i) + ENT_ROSTER);
    if (r > 0)
        mem_w16(entrant(i) + ENT_ROSTER, (u16)-r);
}

// N64 0x8010AC98: entrant i's short text (string_get_a of its roster word and attire & 3).
u32 entrant_short_name(u32 i) {
    const s32 roster = entrant_roster(i);
    return string_get_a(roster, entrant_attire(i) & 3);
}

// N64 0x8010ACD4: entrant i's name (string_get of its roster word and attire & 3).
u32 entrant_name(u32 i) {
    const s32 roster = entrant_roster(i);
    return string_get(roster, entrant_attire(i) & 3);
}

// N64 0x8010AD10: entrant i's byte +3.
u8 entrant_byte3(s32 i) { return mem_u8(entrant(i) + ENT_B3); }

// N64 0x8010AD2C: side `side`'s byte +3: entry 2 side in tag (category 0x02, 24-byte sides), else entry `side`.
u8 side_byte3(s32 side) {
    const u32 off = (mem_u32(A_CATEGORY) & 0x2) ? 24u * (u32)side : 12u * (u32)side;
    return mem_u8(A_ENTRANTS + off + ENT_B3);
}

// N64 0x8010AD64: side `side`'s name text: in tag (category 0x02) the two entrants' names 2 side, 2 side + 1 joined
// (ovlc_8011298C); else entrant `side`'s short text.
u32 side_name(s32 side) {
    if (mem_u32(A_CATEGORY) & 0x2) {
        const s32 i = side << 1;
        const u32 a = entrant_name((u32)i);
        const u32 b = entrant_name((u32)(i | 1));
        return ovlc_8011298C(a, b);
    }
    return entrant_short_name((u32)side);
}

// N64 0x8010ADC4: entrant i's roster word (s16), 0 for i >= 50 (unsigned).
s32 entrant_roster(u32 i) { return i < 50 ? mem_s16(entrant((s32)i) + ENT_ROSTER) : 0; }

// N64 0x8010ADF4: entrant i's attire byte, 0 for i >= 50 (unsigned).
s32 entrant_attire(u32 i) { return i < 50 ? mem_u8(entrant((s32)i) + ENT_ATTIRE) : 0; }

// N64 0x8010AE24: slot `slot`'s roster word (0x800A4038).
s32 slot_name_id(s32 slot) { return mem_s32(A_SLOT_ROSTER_IN + 4u * (u32)slot); }

// N64 0x8010AE38: slot `slot`'s name bank / attire (0x800A8958).
s32 slot_bank(s32 slot) { return mem_s32(A_SLOT_BANK_IN + 4u * (u32)slot); }

// N64 0x8010AE4C: slot `slot`'s short text (string_get_a).
u32 slot_short_name(s32 slot) {
    const s32 name = slot_name_id(slot);
    return string_get_a(name, mem_s32(A_SLOT_BANK_IN + 4u * (u32)slot));
}

// N64 0x8010AE88: slot `slot`'s name (string_get).
u32 slot_name(s32 slot) {
    const s32 name = slot_name_id(slot);
    return string_get(name, mem_s32(A_SLOT_BANK_IN + 4u * (u32)slot));
}

// N64 0x8010AEC4: slot `slot`'s pad word (0x800A6028).
s32 slot_pad(s32 slot) { return mem_s32(A_SLOT_PAD_IN + 4u * (u32)slot); }

// N64 0x8010AED8: slot `slot`'s outcome in the last match from the cause word 0x800A10EC: 1 won, 2 lost, 3 no result.
// Tag (category 0x02): 0x200 -> slots 0-1 won, 0x100 -> slots 2-3 won, else 3. Otherwise: bit 0x1 -> slot 0 won;
// bit 0x2 -> slot 1 won; with category 0x204 (triple, rumble) bit 0x4 -> slot 2 won; in a rumble (0x200) bit 0x8 ->
// slot 3 won; else 3.
s32 slot_match_outcome(u32 slot) {
    const u32 cat = mem_u32(A_CATEGORY);
    const u32 c = mem_u32(A_RESULT_CAUSE);
    if (cat & 0x2) {
        if (c & result_cause::TeamBWon)
            return slot < 2 ? 1 : 2;
        if (c & result_cause::TeamAWon)
            return slot - 2 < 2 ? 1 : 2;
        return 3;
    }
    if (c & result_cause::Slot0Won)
        return slot != 0 ? 2 : 1;
    if (c & result_cause::Slot1Won)
        return slot == 1 ? 1 : 2;
    if ((cat & 0x204) && (c & result_cause::Slot2Won))
        return slot == 2 ? 1 : 2;
    if (!(mem_u32(A_CATEGORY) & 0x200))
        return 3;
    if (!(mem_u32(A_RESULT_CAUSE) & result_cause::Slot3Won))
        return 3;
    return slot == 3 ? 1 : 2;
}

// N64 0x8010AFD4: steps a slot index by `dir`: back (dir < 0): slot - 1, wrapping below 0 to the last of slots 3 / 2 / 1
// whose pad word (0x800A6028) is >= 0, else 0; forward: slot + 1 when slot < 3 and that slot's pad word is >= 0,
// else 0. (Going back does not check the pad word unless it wraps.)
s32 slot_step(s32 slot, s32 dir) {
    if (dir < 0) {
        slot -= 1;
        if (slot >= 0)
            return slot;
        if (slot_pad(3) >= 0)
            return 3;
        if (slot_pad(2) >= 0)
            return 2;
        return slot_pad(1) >= 0 ? 1 : 0;
    }
    if ((u32)slot < 3) {
        const s32 n = slot + 1;
        if (slot_pad(n) >= 0)
            return n;
    }
    return 0;
}

// N64 0x8010B05C: the first winning slot of a title match into 0x8008FA60 (-1 first). Nothing (returns 0) in King of
// the Ring (mode 3) or Championship (8), with no result, no title at stake (0x800AA084 < 0) or a result by count-out /
// DQ (cause 0x80000 / 0x20000). Guest referee (category 0x80): single style 0x1 -> 0, 0x2 -> 1; other styles 0x1 -> 0,
// 0x2 -> 1, 0x4 -> 2. Triple / handicap / rumble (0x20C): 0x1 -> 0, 0x2 -> 1, 0x4 -> 2, in a rumble 0x8 -> 3. Tag
// (0x02): team 0x200 -> 0, 0x100 -> 2. Others: 0x1 -> 0, 0x2 -> 1. Returns -1 when a winner was found, else 0.
s32 title_winner_find() {
    const u32 cat = mem_u32(A_CATEGORY);
    mem_w32(A_WIN_SLOT, (u32)-1);
    if (ovlc_801091F0() == 3)
        return 0;
    if (ovlc_801091F0() == 8)
        return 0;
    const u32 c = mem_u32(A_RESULT_CAUSE);
    if (c == 0)
        return 0;
    if (mem_s32(A_TITLE_SEL) < 0)
        return 0;
    if (c & (result_cause::Dq | result_cause::CountOut))
        return 0;
    s32 win = -1;  // -1: nothing stored
    if (cat & 0x80) {
        if (cat & 0x1) {
            if (c & result_cause::Slot0Won)
                win = 0;
            else if (c & result_cause::Slot1Won)
                win = 1;
        } else {
            if (c & result_cause::Slot0Won)
                win = 0;
            else if (c & result_cause::Slot1Won)
                win = 1;
            else if (c & result_cause::Slot2Won)
                win = 2;
        }
    } else if (cat & 0x20C) {
        if (c & result_cause::Slot0Won)
            win = 0;
        else if (c & result_cause::Slot1Won)
            win = 1;
        else if (c & result_cause::Slot2Won)
            win = 2;
        else if ((cat & 0x200) && (c & result_cause::Slot3Won))
            win = 3;
    } else if (cat & 0x2) {
        if (c & result_cause::TeamBWon)
            win = 0;
        else if (c & result_cause::TeamAWon)
            win = 2;
    } else {
        if (c & result_cause::Slot0Won)
            win = 0;
        else if (c & result_cause::Slot1Won)
            win = 1;
    }
    if (win >= 0)
        mem_w32(A_WIN_SLOT, (u32)win);
    return (s32)~mem_u32(A_WIN_SLOT) >> 31;
}

// N64 0x8010B1C8: the first entrant of entrant i's team: game mode 14: 5 for i >= 5, else 0; tag (category 0x02):
// i & ~1; with category 0x10000 and 5 or more in the ring (0x800A958C): the low byte of ovlc_8010BDF0(i) (the start of
// i's group by the counts 0x8009ED24); else i.
s32 entrant_team_first(s32 i) {
    if (ovlc_801091F0() == 14)
        return (i >= 5) ? 5 : 0;
    const u32 cat = mem_u32(A_CATEGORY);
    if (cat & 0x2)
        return i & -2;
    if (!(cat & 0x10000))
        return i;
    if (mem_s16(A_IN_RING) < 5)
        return i;
    return ovlc_8010BDF0(i) & 0xFF;
}

// N64 0x8010B254: sets preview model `slot` (0-3) to roster word `roster` with attire / flags word `flags` (bits 0-1
// the attire). Clears 0x801064B0[slot] to -1 first; with a3 < 6, or no model screen (0x801056E0 == -1), stops there
// and returns a3. Screen -2: 0x8015833C = 1 and a text item keyed 0x3100 | attire << 16 | wrestler index at (0, 0)
// (text_item_add_b, flags 4: the wrestler's portrait, guess). Flags 0x1F00 all set: they are cleared, the title belt
// prop is hidden (body_prop_set(0, 0, -1)), 0x80091CB5 = 0xFF, and in Championship mode (8) with title t = 0x800A9579
// (< 7) whose item flag (item_table_check(8, t, 0)) is set: the title records are reloaded (save_title_records_load)
// and, when (roster, attire) is title t's holder a or b, the belt t is hung on model 0 (body_prop_set(0, 0, t)).
// Then 0x801064B0[slot] = roster, 0x80106660[slot] = flags; returns 6.
s32 preview_model_set(s32 slot, s32 roster, s32 flags, s32 a3) {
    const u32 o = 4u * (u32)slot;
    mem_w32(A_MODEL_ROSTER + o, (u32)-1);
    if (a3 < 6)
        return a3;
    const s32 scr = mem_s32(A_MODEL_SCREEN);
    if (scr == -1)
        return a3;
    if (scr == -2) {
        mem_w32(C_PORTRAIT, 1);
        const s32 idx = roster_wrestler_index(roster);
        text_item_add_b((u32)idx | (((u32)flags & 3) << 16 | 0x3100), 0, 0, 0, 4);
    }
    if (((u32)flags & 0x1F00) == 0x1F00) {
        flags &= -7937;  // ~0x1F00
        body_prop_set(0, 0, (u16)-1);
        mem_w8(A_SLOT_BYTES, 0xFF);
        if (ovlc_801091F0() == 8) {
            const s32 t = mem_s8(A_CHAMP_TITLE);
            if (t < 7 && (item_table_check(8, t, 0) & 0xFF) != 0) {
                save_title_records_load();
                const u32 rec = A_TITLES + 52u * (u32)t;
                const u32 att = (u32)flags & 3;
                bool holder = false;
                if (wrestler_roster_word(mem_u8(rec + 2)) == roster && mem_u8(rec + 4) == att)
                    holder = true;
                else if (wrestler_roster_word(mem_u8(rec + 3)) == roster && mem_u8(rec + 5) == att)
                    holder = true;
                if (holder)
                    body_prop_set(0, 0, (u16)t);
            }
        }
    }
    mem_w32(A_MODEL_ROSTER + o, (u32)roster);
    mem_w32(A_MODEL_FLAGS + o, (u32)flags);
    return 6;
}

// N64 0x8010B428: preview_model_set with entrant i's roster word and attire | flags.
s32 preview_model_set_entrant(s32 slot, s32 i, s32 flags, s32 a3) {
    const u32 e = entrant(i);
    const u8 att = mem_u8(e + ENT_ATTIRE);
    return preview_model_set(slot, mem_s16(e + ENT_ROSTER), (s32)att | flags, a3);
}

// N64 0x8010B468: preview_model_set with menu slot `player`'s roster word (0x800A4038) and bank | flags (0x800A8958).
s32 preview_model_set_slot(s32 slot, s32 player, s32 flags, s32 a3) {
    const u32 o = 4u * (u32)player;
    const s32 bank = mem_s32(A_SLOT_BANK_IN + o);
    return preview_model_set(slot, mem_s32(A_SLOT_ROSTER_IN + o), bank | flags, a3);
}

}  // namespace nm
