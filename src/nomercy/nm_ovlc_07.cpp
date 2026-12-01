// ovl_c 0x8010DAF8-0x8010F0A4 (the menus): the item-action dispatcher, what choosing a menu item does, by the item's
// action code 1024-1124 (entering the game modes and setting the game mode byte the match set-up reads, picking
// wrestlers, rules, the Pay Per View card, edit and option pages). Static port from the asm (ovl_c IDA build), not
// yet run against a recording.
#include "nm_ovlc_07.h"
#include "nm_libultra.h"        // mem_copy
#include "nm_main_hands_sfx.h"  // sfx_play
#include "nm_main_music.h"      // music_update
#include "nm_strings.h"         // string_get_a
#include "nm_ovla_08.h"         // save_options_load
#include "nm_ovla_09.h"         // save_tournament_header_load, save_tournament_load
#include "nm_ovla_10.h"         // cpak_probe
#include "nm_ovla_14.h"         // prompt_start
#include "nm_ovla_19.h"         // champ_screen_event

namespace nm {

namespace {

enum : u32 {
    // main segment
    A_SCREEN       = 0x800457A4,  // s16: the current menu screen (0-42; index into the 0x138-byte records 0x80158360)
    A_EXIT_ARG     = 0x800457A6,  // s16: argument passed with a menu exit (menu_transition_step)
    A_CUR_ARENA    = 0x800BD5A0,  // u8: the arena (nm_match.cpp copies it to 0x8016B340)
    A_PPV_CARD     = 0x800BD5A8,  // Pay Per View card, 34-byte entries (match_rules.md): +2 u16 first wrestler, +15 a
                                  //   12-byte rule record
    A_PICK_COUNT   = 0x800BD948,  // s32: wrestlers picked so far (the next entrant slot; 0x80109264 zeroes it)
    A_PROMPT_PARAM = 0x800A10D4,  // s32: the prompt's parameter (a roster word for prompt 1028)
    A_MATCH_ARENA  = 0x800A10F1,  // u8: the match's arena
    A_A3E31        = 0x800A3E31,  // s8
    A_PPV_MATCH    = 0x800A5710,  // s8: the card's current match index (guess, nm_ovla_15)
    A_TITLE_SEL    = 0x800AA084,  // s32: a title index (the title at stake? a guess, nm_ovla_11); -1 none
    A_RULES        = 0x800AA044,  // 12 bytes: the current rule record (+0 kind, then the option bytes)
    A_STEP         = 0x800A872C,  // s32: the menu transition step (menu_transition_step); 0 = none
    A_A9460        = 0x800A9460,  // u8 / s8: passed on with a menu exit (menu_transition_step 113 / 116)
    A_A9461        = 0x800A9461,  // s8
    A_A946F        = 0x800A946F,  // u8: an item's value & 0xF (1054)
    A_GAME_MODE    = 0x800A9578,  // s8: game mode (match_rules.md; 0 Exhibition, 1 Royal Rumble, 2 Pay Per View,
                                  //   3 King of the Ring, 4 Guest Referee, 5 / 6, 7 Survival, 8 Championship, 10, 15)
    A_A9579        = 0x800A9579,  // u8: set to 7 by 1064
    A_CATEGORY     = 0x800A957C,  // u32: the match category word (match_rules.md)
    A_WRESTLERS    = 0x800A9582,  // s16: number of wrestlers
    A_A9588        = 0x800A9588,  // s16: the picked wrestler's kind (ovlc_8010A908's result; its low 2 bits go to the
                                  //   item's +96)
    A_TOUR_ROUND   = 0x800A958A,  // u16: a tournament round / size word (16 for King of the Ring / mode 15)
    A_A958C        = 0x800A958C,  // u16
    A_A958E        = 0x800A958E,  // s16
    A_A9590        = 0x800A9590,  // s16
    A_A9596        = 0x800A9596,  // s16: 1098-1100 do nothing while this or 0x800A9598 is non-zero
    A_A9598        = 0x800A9598,  // s16
    A_ENTRANTS     = 0x800A95A0,  // 12-byte entrant slots: u16 roster word, u8 +2, u8 +3
    // ovl_a data / bss
    A_104D08       = 0x80104D08,  // 4 u16: two packed byte pairs copied to items[8] +120 / +122 (1074)
    A_1056E0       = 0x801056E0,  // s32: set with the four words 0x801064B0-BC
    A_1064B0       = 0x801064B0,  // s32[4]: preview model slots (-1 = reload; ovla_800E9CA0 / 800E9D48)
    // ovl_c bss
    A_147F20       = 0x80147F20,  // s32: set to 1 by 1055 (passed to ovlc_80109324)
    A_158150       = 0x80158150,  // s32: cleared by 1024 (the title / start)
    A_RUMBLE_CUR   = 0x80158154,  // s8: the last cursor seen on the Royal Rumble size page (1046)
    A_158155       = 0x80158155,  // u8: the cursor of 1047
    A_158156       = 0x80158156,  // u8: an item's value & 0xF (1054)
    A_158157       = 0x80158157,  // u8: set to 1 by 1061
    A_15819C       = 0x8015819C,  // u8: the cursor of 1054 in Pay Per View
    A_1581B4       = 0x801581B4,  // s16: copy of the history depth (1120)
    A_MENU_ID      = 0x801581C0,  // s16: menu id read by the transition steps (set to 15 by 1030)
    A_HIST         = 0x80158218,  // u16[64]: the screen history, (screen | cursor << 8) per entry (ovlc_8010B5D4)
    A_158298       = 0x80158298,  // s8: the match style index (ovlc_8010D874); -1 cleared by 1122
    A_HIST_DEPTH   = 0x8015832C,  // s16: entries in the screen history
    A_1595B2       = 0x801595B2,  // u16
    A_15A1DC       = 0x8015A1DC,  // s16
    A_15AA64       = 0x8015AA64,  // s16
    A_15ACDA       = 0x8015ACDA,  // s16
    A_15AE0C       = 0x8015AE0C,  // s16
    A_15B1C4       = 0x8015B1C4,  // u32: pointer to an item array (items[10] +96 / +97 read by 1071 / 1072)
    A_15B80C       = 0x8015B80C,  // s32: a page phase (2 set by 1071; 4 makes 1070 go back)
    A_MENU_SFX     = 0x8015B9E0,  // s32: sound the menu loop plays and resets to -1 (sfx ids 1025-1068)
};

// The menu record (`menu`): s16 +4 cursor, u16 +10 a second index (the entrant slot on the pick pages), u32 +20 the
// item array, 136-byte item records. An item: +74 u16 flags (bit 0x4 toggled / set here, low nibble = disabled?),
// +76 s8, +77 u8, +96 u16 value (its low byte is +97), +98 u16, +100 u32 descriptor (s16 +18 = the action code),
// +116 s16, +120 / +122 u16. Some actions address fixed items: +1050 = items[7] +98, +1164 / +1165 = items[8] +76 /
// +77, +1186 = items[8] +98, +1204 / +1208 / +1210 = items[8] +116 / +120 / +122, +1224 = items[9], +1459 =
// items[10] +99, +3204 / +3226 = items[23] +76 / +98.
constexpr u32 ITEM_SIZE = 136;

inline u32 menu_items(u32 menu) { return mem_u32(menu + 20); }
inline s16 menu_cursor(u32 menu) { return mem_s16(menu + 4); }

inline void set_sfx(s32 id) { mem_w32(A_MENU_SFX, (u32)id); }

// The repeated history pop: lh depth; if > 0, depth - 1.
inline void history_pop() {
    const s16 d = mem_s16(A_HIST_DEPTH);
    if (d > 0)
        mem_w16(A_HIST_DEPTH, (u16)(d - 1));
}

// The four preview-slot words 0x801064BC, B8, B4, B0 (stored in that order) = -1.
inline void preview_slots_reset() {
    mem_w32(A_1064B0 + 12, (u32)-1);
    mem_w32(A_1064B0 + 8, (u32)-1);
    mem_w32(A_1064B0 + 4, (u32)-1);
    mem_w32(A_1064B0 + 0, (u32)-1);
}

} // namespace

// N64 0x8010DAF8: does what choosing a menu item means. `action` is the item's action code (descriptor +18, 1024-1124),
// `menu` the menu record and `item` the chosen item record (the caller passes items + 136 * cursor). Returns what the
// menu does next: by default the current screen 0x800457A4 (stay), else another screen (5, 7, 21, 25, 26, 33-36, 42,
// or a callee's choice), 512 (0x200: back; ovlc_8010F0A8 then pops the history and plays sound 1027), or another
// action code with bit 0x400 set, which ovlc_8010F0A8 dispatches through here again at once.
// Jump table 0x801543A8 (101 entries, action - 1024); codes without an entry do nothing. Many actions also pop the
// screen history (depth 0x8015832C, 0x80158218) and set the menu sound 0x8015B9E0 (1025, 1026, 1027, 1028, 1043).
// The game modes (match_rules.md):
//  1026 Exhibition (game mode 0), 1028 Royal Rumble (1), 1032 King of the Ring (3), 1037 Guest Referee (4), 1038 (5),
//       1039 (6): exit byte 0x800A9460 = 2, the entrants cleared, ovlc_8010D874(0) rules, screen 7 (King of the Ring:
//       the saved tournament, if any, through ovlc_801326E0(-1562)).
//  1027 Survival (7): category 0x20, entrant 0 byte +3 = 1, entrants 1-3 byte +3 = 0; screen 5.
//  1031 (10): ovlc_8012EB48(0)'s screen.  1036 Championship (8): ovla_800ED0D8()'s screen, sound 1063 at once.
//  1043 (15): 16 entrants, title -1; screen 7.  1120 Pay Per View (2): screen 7, without a mode sound.
//  1029 / 1030 start transition steps 112 / 116 instead.
// Entering a mode through 1026-1039 then sets the menu sound by the mode's action (jump table 0x80154558, action -
// 1026): 1026 -> 1057, 1027 -> 1062, 1028 -> 1067, 1029 -> 1064, 1030 -> 1058, 1031 -> 1065, 1032 -> 1068, 1037 ->
// 1059, 1038 -> 1060, 1039 -> 1061 (the table also has 1035 -> 1066 and 1036 -> 1063, never reached from here;
// Championship plays 1063 itself). A sound per mode suggests the announcer naming it (a guess).
s32 menu_item_action(u32 menu, s32 action, u32 item) {
    s32 ret = mem_s16(A_SCREEN);  // s3
    const u32 items = menu_items(menu);  // s1
    s32 mode_action = -1;  // s5: the mode entered, for the sound table

    switch (action) {
    case 1024:  // 0x8010EF94: the start: music off, options from the save, history cleared, Controller Pak check
        music_update(0, 0, 80);
        mem_w32(A_158150, 0);
        save_options_load();
        mem_w16(A_HIST_DEPTH, 0);
        ovlc_80109264();
        ovlc_8012D2EC(2);
        mem_w16(A_HIST_DEPTH, 0);
        // A Controller Pak answer of 64 gives prompt 1025, anything else 1026 (prompt_answer_apply's codes).
        prompt_start(cpak_probe(0) == 64 ? 1025 : 1026, 1);
        set_sfx(1047);
        break;

    case 1025: {  // 0x8010DB58: returns (s8)0x800A9460 (read before the call)
        ret = mem_s8(A_A9460);
        ovlc_8012D2EC(ret);
        const u8 v = mem_u8(A_A9460);
        mem_w8(A_A3E31, 1);
        mem_w8(A_A9461, (u8)(v + 4));
        break;
    }

    case 1026:  // 0x8010DB90: Exhibition (game mode 0)
        mem_w8(A_A9460, 2);
        mem_w8(A_GAME_MODE, 0);
        ovlc_80109264();
        ret = 7;
        ovlc_8010D874(0);
        mode_action = 1026;
        break;

    case 1037:  // 0x8010DBBC: Guest Referee (game mode 4)
        mem_w8(A_A9460, 2);
        mem_w8(A_GAME_MODE, 4);
        ovlc_80109264();
        ret = 7;
        ovlc_8010D874(0);
        mode_action = 1037;
        break;

    case 1038:  // 0x8010DBEC: game mode 5
        mem_w8(A_A9460, 2);
        mem_w8(A_GAME_MODE, 5);
        ovlc_80109264();
        ret = 7;
        ovlc_8010D874(0);
        mode_action = 1038;
        break;

    case 1039:  // 0x8010DC1C: game mode 6
        mem_w8(A_A9460, 2);
        mem_w8(A_GAME_MODE, 6);
        ovlc_80109264();
        ret = 7;
        ovlc_8010D874(0);
        mode_action = 1039;
        break;

    case 1028:  // 0x8010DC4C: Royal Rumble (game mode 1)
        mem_w8(A_A9460, 2);
        mem_w8(A_GAME_MODE, 1);
        ovlc_80109264();
        ret = 7;
        ovlc_8010D874(0);
        mode_action = 1028;
        break;

    case 1029:  // 0x8010DC7C: transition step 112 with exit argument 4
        mem_w8(A_A9460, 4);
        mem_w32(A_STEP, 112);
        mem_w16(A_EXIT_ARG, 4);
        mode_action = 1029;
        break;

    case 1032: {  // 0x8010DCA8: King of the Ring (game mode 3)
        mem_w8(A_A9460, 2);
        ovlc_80109264();
        mem_w8(A_GAME_MODE, 3);
        const u8 saved = save_tournament_header_load();
        ovlc_8010D874(0);
        ret = 7;
        if (saved != 0) {  // a saved tournament: load it and let ovlc_801326E0 pick the screen
            mode_action = 1032;
            ovlc_80130718();
            save_tournament_load();
            ret = ovlc_801326E0(-1562);
        } else {           // a new one: 16 entrants
            mem_w16(A_TOUR_ROUND, 16);
            mem_w16(A_A958E, 0);
            mem_w16(A_A9590, 0);
            mode_action = 1032;
        }
        break;
    }

    case 1030:  // 0x8010DD24: transition step 116, menu id 15
        mem_w8(A_A9460, 2);
        ovlc_8010D874(3);
        mem_w32(A_STEP, 116);
        mode_action = 1030;
        ovlc_80109264();
        mem_w16(A_MENU_ID, 15);
        break;

    case 1027:  // 0x8010DD60: Survival (game mode 7, category 0x20)
        mem_w8(A_A9460, 3);
        ovlc_80109264();
        mem_w8(A_GAME_MODE, 7);
        mem_w32(A_CATEGORY, 32);
        for (s32 i = 0; i < 4; i++) {  // entrant byte +3: 1 for entrant 0, 0 for 1-3
            if (i == 0)
                mem_w8(A_ENTRANTS + 3, 1);
            else
                mem_w8(A_ENTRANTS + 3 + 12 * (u32)i, 0);
        }
        ret = 5;
        mode_action = 1027;
        break;

    case 1031:  // 0x8010DDCC: game mode 10
        mem_w8(A_A9460, 4);
        mode_action = 1031;
        ovlc_80109264();
        mem_w8(A_GAME_MODE, 10);
        ret = ovlc_8012EB48(0);
        break;

    case 1036:  // 0x8010DDFC: Championship (game mode 8): plays its mode sound 1063 itself
        mem_w8(A_A9460, 3);
        ovlc_80109264();
        mem_w8(A_GAME_MODE, 8);
        ret = ovla_800ED0D8();
        if (ret == 23)
            ovlc_8012EC60(259);
        sfx_play(1063);
        break;

    case 1065:  // 0x8010DE44: the Championship screen's own actions
        ret = champ_screen_event(item);
        break;

    case 1043:  // 0x8010DE54: game mode 15, 16 entrants, no title
        mem_w8(A_GAME_MODE, 15);
        mem_w16(A_A958C, 16);
        mem_w16(A_TOUR_ROUND, 16);
        mem_w32(A_TITLE_SEL, (u32)-1);
        ovlc_80109264();
        ret = 7;
        break;

    case 1046: {  // 0x8010DE90: the Royal Rumble size page (ovlc_8012D918 sets the category from the item)
        ovlc_80109264();
        ovlc_8012D918();
        if (mem_s8(A_RUMBLE_CUR) != menu_cursor(menu))  // a new choice: the rules again (4 in Pay Per View, else 2)
            ovlc_8010D874(ovlc_801091F0() == 2 ? 4 : 2);
        mem_w8(A_RUMBLE_CUR, (u8)mem_u16(menu + 4));
        const s32 m = ovlc_801091F0();
        if (m == 2)
            ret = 21;
        else if (m == 1 || m == 3)
            ret = ovlc_8012E934();
        else
            ret = ovlc_8012DF98();
        break;
    }

    case 1047:  // 0x8010DF38
        ovlc_8012E2D0(mem_u16(item + 96));
        ret = 5;
        mem_w8(A_158155, (u8)mem_u16(menu + 4));
        break;

    case 1054: {  // 0x8010DF58
        mem_w8(A_A946F, mem_u8(item + 97) & 0xF);
        if (ovlc_8010B63C(1) == 21) {  // came from screen 21: back
            history_pop();
            ret = 512;
            break;
        }
        const s32 m = ovlc_801091F0();
        if (m == 2) {  // Pay Per View
            mem_w8(A_15819C, (u8)mem_u16(menu + 4));
            history_pop();
            ret = ovlc_8013A0A4(-20750);
            set_sfx(1026);
        } else {
            ret = 21;
            if (m == 3)
                set_sfx(1026);
        }
        mem_w8(A_158156, mem_u8(item + 97) & 0xF);
        break;
    }

    case 1109:  // 0x8010E014
        ret = ovlc_8013BABC(mem_u16(item + 96) & 0x7F);
        break;

    case 1110:  // 0x8010E020
        set_sfx(1025);
        ret = ovlc_8013BABC(mem_u16(item + 96));
        if (ret == 1124)
            ret = ovlc_8010A2E8();
        break;

    case 1111:  // 0x8010E054
        ret = ovlc_8013BABC(14);
        break;

    case 1112:  // 0x8010E068
        ret = ovlc_8013CDC0(mem_u16(item + 96));
        set_sfx(1026);
        break;

    case 1113:  // 0x8010E080
        ret = ovlc_8013CDC0(5);
        break;

    case 1051:  // 0x8010E090: screen 25, or ovlc_8012E670(-1)'s choice when the menu's second index is 0
        ret = 25;
        if (mem_u16(menu + 10) == 0)
            ret = ovlc_8012E670(-1);
        break;

    case 1052: {  // 0x8010E0AC
        ovlc_8012E9F0();
        const s32 m = ovlc_801091F0();
        if (m == 2) {  // Pay Per View: back
            history_pop();
            ret = 512;
            ovlc_80139B48();
            set_sfx(1026);
        } else if (m == 1) {
            ret = ovlc_8012DF98();
        } else if (m == 3) {
            ret = 5;
        }
        break;
    }

    case 1063:  // 0x8010E134
        ret = ovlc_801394BC(menu_cursor(menu));
        break;

    case 1064:  // 0x8010E148: if roster word 3072 has a name: entrant 0 = 3072, byte 0x800A9579 = 7, ovla_800ED28C
        if (func_8003D7C0(string_get_a(3072, 0)) != 0) {
            mem_w8(A_A9579, 7);
            mem_w16(A_ENTRANTS, 3072);
            mem_w8(A_ENTRANTS + 2, 0);
            ret = ovla_800ED28C();
        }
        history_pop();
        break;

    case 1055: {  // 0x8010E194: pick the wrestler under the cursor (roster word = item +98) into the next entrant slot
        const u32 it = items + ITEM_SIZE * (u32)(s32)menu_cursor(menu);
        const u16 word = mem_u16(it + 98);  // s0
        if ((mem_u16(it + 74) & 0xF) != 0 || ovlc_8010A89C(word, mem_s16(A_A9588)) != 0) {
            history_pop();  // not pickable
            break;
        }
        if (ovlc_801091F0() != 12)
            ovlc_8010ABD8(mem_s32(A_PICK_COUNT), word, mem_s16(A_A9588));
        const u32 sel = items + ITEM_SIZE * (u32)(s32)menu_cursor(menu);  // s1
        ret = ovlc_8010C928();
        const s16 kind = (s16)ovlc_8010A908(word);
        mem_w16(A_A9588, (u16)kind);
        s32 next;  // s0
        if (kind < 0) {
            mem_w16(sel + 74, (u16)(mem_u16(sel + 74) | 4));
            next = ovlc_8013765C(menu_cursor(menu), menu);
            if (next >= 0) {  // move the cursor there
                mem_w16(menu + 4, (u16)next);
                next = -2;
            }
            const u32 now = menu_items(menu) + ITEM_SIZE * (u32)(s32)menu_cursor(menu);
            mem_w16(A_A9588, (u16)ovlc_8010A908(mem_u16(now + 98)));
        } else {
            const u16 v = (u16)(mem_u16(sel + 96) & 0xFFFC);
            mem_w16(sel + 96, v);
            mem_w16(sel + 96, (u16)(v | (mem_u16(A_A9588) & 3)));
            next = menu_cursor(menu);
        }
        if (next == -1 && (u32)(ret - 26) < 2) {  // screens 26 / 27
            if (ret == mem_s16(A_SCREEN)) {
                ret = ovlc_8010958C(1);
                mem_w32(A_147F20, 1);
            } else {
                ovlc_8010958C(2);
            }
        }
        ovlc_80109324(mem_s32(A_147F20));
        set_sfx(1026);
        break;
    }

    case 1056: {  // 0x8010E314
        const u16 v = mem_u16(item + 96);
        if ((v & 0xFF00) == 0x3200) {
            if ((v & 0x80) != 0) {
                ovlc_801378B8(mem_s16(A_SCREEN));
                history_pop();
                ret = mem_s16(A_SCREEN);  // read again after the call
            } else {
                preview_slots_reset();
                ret = ovlc_8014194C(20747);
            }
        } else if (mem_u16(item + 98) == 0x8000) {
            ret = ovlc_8010C928();
        } else {
            ovlc_80137C28(mem_s16(A_SCREEN));
            history_pop();
            set_sfx(1026);
        }
        break;
    }

    case 1061: {  // 0x8010E3E0: done with the rules (0x800AA044); start the match or ask
        set_sfx(1026);
        ovlc_80134140(0);
        bool tail_25 = false;  // 0x8010E51C: screen 25, ovlc_80135EE8
        bool tail_e52c = false;  // 0x8010E52C
        if ((mem_u32(A_CATEGORY) & 0x100000) != 0) {
            tail_25 = true;
        } else {
            const s32 m = ovlc_801091F0();
            if (m == 3) {  // King of the Ring: from screen 18, back
                if (ovlc_8010B63C(1) == 18) {
                    history_pop();
                    ret = 512;
                    break;
                }
            } else if (m == 8) {  // Championship: screen 25, history cleared
                ret = 25;
                ovlc_80135EE8();
                mem_w16(A_HIST_DEPTH, 0);
                break;
            } else if (m == 2) {  // Pay Per View: keep the rules in the card's entry
                if (mem_u16(A_1595B2) == 2) {
                    tail_25 = true;
                } else {
                    const s8 idx = mem_s8(A_PPV_MATCH);
                    mem_w8(A_158157, 1);
                    mem_copy(A_RULES, A_PPV_CARD + 15 + 34 * (u32)(s32)idx, 12);
                    if (ovlc_801370A4() != 0) {
                        ret = ovlc_8013B5F8(26);
                    } else if (ovlc_80133270(A_RULES) != 0) {
                        prompt_start(1027, 26);
                    } else {
                        ret = 26;
                    }
                    break;
                }
            }
            if (!tail_25) {  // 0x8010E4F4 (m 3 not from 18, or another mode)
                if (ovlc_801091F0() == 2 && mem_u16(A_1595B2) == 2)
                    tail_25 = true;
                else
                    tail_e52c = true;
            }
        }
        if (tail_25) {
            ret = 25;
            ovlc_80135EE8();
        } else if (tail_e52c) {
            mem_w8(A_158157, 1);
            ovlc_80135EE8();
            if (ovlc_801370A4() != 0) {
                ret = ovlc_8013B5F8(26);
            } else {
                ovlc_8010CC24();
                if (ovlc_80133270(A_RULES) != 0) {
                    prompt_start(1027, 26);
                } else {
                    ret = 26;
                    if ((mem_u32(A_CATEGORY) & 0x10000) != 0 && !(mem_s16(A_WRESTLERS) < 5))
                        ret = ovlc_8012E2F4(0);
                }
            }
        }
        break;
    }

    case 1114:  // 0x8010E5A8
        ovlc_8013B988(mem_u16(item + 96));
        if (ovlc_801091F0() != 2)
            ovlc_8010CC24();
        if (ovlc_80133270(A_RULES) != 0) {
            prompt_start(1027, 26);
        } else {
            ret = 26;
            if ((mem_u32(A_CATEGORY) & 0x10000) != 0 && !(mem_s16(A_WRESTLERS) < 5))
                ret = ovlc_8012E2F4(0);
        }
        break;

    case 1098:  // 0x8010E630
        if (mem_s16(A_A9596) != 0 || mem_s16(A_A9598) != 0) {
            history_pop();
        } else {
            ret = ovlc_801326E0(mem_u16(item + 96));
            if (mem_s32(A_MENU_SFX) < 0)
                set_sfx(1043);
        }
        break;

    case 1099:
    case 1100:  // 0x8010E67C
        if (mem_s16(A_A9596) != 0 || mem_s16(A_A9598) != 0)
            history_pop();
        else
            ret = ovlc_801326E0(action);
        break;

    case 1101:  // 0x8010E6B8
        ret = 42;
        ovlc_80135EE8();
        break;

    case 1103:  // 0x8010E6C8: item value 1844: transition step 105 and match type bit 0x8000000; else ovlc_801353F8
        if (mem_u16(item + 96) == 1844) {
            mem_w32(A_STEP, 105);
            g_match_type |= 0x8000000;
        } else {
            mem_w16(A_15A1DC, 0);
            ovlc_801353F8(mem_u16(item + 96));
            ovlc_80135534(0);
        }
        break;

    case 1118:
    case 1119:  // 0x8010E720
        if (ovlc_801091F0() == 2 && mem_u16(A_1595B2) == 0)
            ret = ovlc_80139E90(mem_u16(item + 96));
        else
            ret = ovlc_8013A0A4(mem_u16(item + 96) & 0xFF7F);
        break;

    case 1120: {  // 0x8010E768: Pay Per View (game mode 2); the item +116 = the card match if it has a wrestler
        const s8 idx = mem_s8(A_PPV_MATCH);
        mem_w8(A_GAME_MODE, 2);
        if (mem_s16(A_PPV_CARD + 2 + 34 * (u32)(s32)idx) != 0)
            mem_w16(item + 116, (u16)idx);
        else
            mem_w16(item + 116, (u16)-1);
        mem_w16(A_1581B4, mem_u16(A_HIST_DEPTH));
        ret = 7;
        ovlc_80109264();
        mem_w32(A_TITLE_SEL, (u32)-1);
        ovlc_8010D874(3);
        break;
    }

    case 1115:  // 0x8010E7DC
        ret = ovlc_8014194C(20760);
        break;

    case 1116:
    case 1117:  // 0x8010E7E4
        ret = ovlc_8012FABC(action);
        break;

    case 1121:  // 0x8010E7F4
        ret = ovlc_8013C91C(menu_cursor(menu));
        break;

    case 1124: {  // 0x8010E808
        const s16 screen = mem_s16(A_SCREEN);
        preview_slots_reset();
        if (screen == 24 && mem_s8(items + 76) > 0) {  // on screen 24 with items[0] +76 set: clear it, stay
            mem_w8(items + 76, 0);
            break;
        }
        if (ovlc_8010B05C() != 0)
            ret = ovlc_8010A19C();
        else
            ret = ovlc_8010A2E8();
        set_sfx(1027);
        break;
    }

    case 1122: {  // 0x8010E888: keeps the arena across ovlc_80135728 / 80136784 and copies it to the match's arena
        const u8 arena = mem_u8(A_CUR_ARENA);
        mem_w8(A_158298, (u8)-1);
        ovlc_80135728(0);
        ovlc_80136784(1);
        set_sfx(1026);
        mem_w8(A_CUR_ARENA, arena);
        mem_w8(A_MATCH_ARENA, arena);
        ret = 25;
        break;
    }

    case 1069: {  // 0x8010E8D0
        const u32 its = menu_items(menu);
        if (mem_u16(its + 1050) != 0) {  // items[7] +98 set: toggle bit 0x4 of items[cursor + 9] +74, back
            const u32 it = its + ITEM_SIZE * (u32)(s32)menu_cursor(menu) + 1224;
            const u16 f = mem_u16(it + 74);
            mem_w16(it + 74, (f & 4) != 0 ? (u16)(f & 0xFFFB) : (u16)(f | 4));
            history_pop();
            set_sfx(1028);
            break;
        }
        // jump table 0x80154540 by item value 1641-1645
        switch (mem_u16(item + 96)) {
        case 1641:  // 0x8010E95C
            preview_slots_reset();
            ret = ovlc_8014130C();
            break;
        case 1642:  // 0x8010E98C
            ret = 33;
            preview_slots_reset();
            break;
        case 1643:  // 0x8010E994
            ret = 34;
            mem_w16(A_15ACDA, 0);
            preview_slots_reset();
            break;
        case 1644:  // 0x8010E9A8
            ret = 35;
            preview_slots_reset();
            break;
        case 1645:  // 0x8010E9B0
            ret = 36;
            preview_slots_reset();
            break;
        default:
            break;
        }
        break;
    }

    case 1072: {  // 0x8010E9B8: entrant (menu +10)'s roster word into the next pick slot, kind = items[10] +96 & 3
        const u16 slot = mem_u16(menu + 10);
        const s32 pick = mem_s32(A_PICK_COUNT);
        const u32 other = mem_u32(A_15B1C4);
        const s32 kind = mem_u16(other + 1456) & 3;
        ovlc_8010ABD8(pick, mem_s16(A_ENTRANTS + 12 * (u32)slot), kind);
        mem_w32(A_PICK_COUNT, mem_u32(A_PICK_COUNT) + 1);
        ovlc_80140D98(2);
        break;
    }

    case 1071: {  // 0x8010EA14: entrant (menu +10)'s byte +2 = items[10] +97 & 3; phase 2; screen 26
        const u16 slot = mem_u16(menu + 10);
        const u32 other = mem_u32(A_15B1C4);
        ret = 26;
        mem_w8(A_ENTRANTS + 2 + 12 * (u32)slot, mem_u8(other + 1457) & 3);
        mem_w32(A_15B80C, 2);
        preview_slots_reset();
        break;
    }

    case 1070: {  // 0x8010EA7C
        if (mem_u16(item + 96) == 1603) {
            history_pop();
            ret = ovlc_8010D44C(menu, item);
            break;
        }
        if (mem_s32(A_15B80C) == 4) {  // back
            history_pop();
            ret = 512;
            set_sfx(1026);
            break;
        }
        const u16 v98 = mem_u16(item + 98);
        if (v98 != 0) {
            ovlc_80140D98(v98);
            break;
        }
        if (ovlc_8014110C() != 0) {  // prompt 1028 with the old parameter; the parameter becomes the entrant's word
            prompt_start(1028, mem_s32(A_PROMPT_PARAM));
            history_pop();
            const u16 slot = mem_u16(menu + 10);
            mem_w32(A_PROMPT_PARAM, (u32)(s32)mem_s16(A_ENTRANTS + 12 * (u32)slot));
            if (ovlc_8010B66C(menu) == 27)  // back on screen 27: flag 0x8000
                mem_w32(A_PROMPT_PARAM, mem_u32(A_PROMPT_PARAM) | 0x8000);
        } else {  // back
            history_pop();
            ret = 512;
            set_sfx(1026);
        }
        break;
    }

    case 1073:  // 0x8010EBC8: ovlc_8014194C(the cursor item's value)
        preview_slots_reset();
        ret = ovlc_8014194C(mem_u16(items + ITEM_SIZE * (u32)(s32)menu_cursor(menu) + 96));
        break;

    case 1074:  // 0x8010EC14: unless item value 1603; then back
        if (mem_u16(item + 96) != 1603) {
            if (mem_u16(menu_items(menu) + 1186) != 0) {  // items[8] +98
                mem_w16(A_15AA64, 8);
                const u16 b = mem_u16(A_104D08 + 2);
                const u16 a = mem_u16(A_104D08 + 0);
                mem_w16(menu_items(menu) + 1208, (u16)(a | (b << 8)));
                const u16 d = mem_u16(A_104D08 + 6);
                const u16 c = mem_u16(A_104D08 + 4);
                mem_w16(menu_items(menu) + 1210, (u16)(c | (d << 8)));
                ovlc_80133478(32);
            } else {
                ovlc_801416A0();
            }
            set_sfx(1043);
        }
        history_pop();
        ret = 512;
        break;

    case 1079:  // 0x8010ECAC
        ovlc_80142780(mem_u8(items + ITEM_SIZE * (u32)(s32)menu_cursor(menu) + 97));
        break;

    case 1080: {  // 0x8010ECD0
        const u8 v = mem_u8(menu_items(menu) + ITEM_SIZE * (u32)(s32)menu_cursor(menu) + 97);
        mem_w32(A_1056E0, (u32)(-20 - (s32)v));
        if (ovlc_80142B48() != 0) {
            history_pop();
            break;
        }
        if (mem_u8(menu_items(menu) + 1459) != 0) {  // items[10] +99
            ovlc_80142780(-1);
            set_sfx(1043);
        } else {
            ovlc_801430DC(2);
            history_pop();
            ret = 512;
            set_sfx(1043);
        }
        break;
    }

    case 1081: {  // 0x8010ED64: back two history entries (each only while the depth is positive)
        ovlc_801430DC(1);
        const s16 d = mem_s16(A_HIST_DEPTH);
        if (d > 0) {
            mem_w16(A_HIST_DEPTH, (u16)(d - 1));
            if ((s16)(d - 1) > 0)
                mem_w16(A_HIST_DEPTH, (u16)(d - 2));
        }
        ret = 512;
        set_sfx(1043);
        break;
    }

    case 1082:  // 0x8010EDA8: back; resets the preview slots unless the item has +98 or value 1603
        if (mem_u16(item + 98) == 0 && mem_u16(item + 96) != 1603) {
            preview_slots_reset();
            mem_w32(A_1056E0, (u32)-1);
        }
        history_pop();
        ret = 512;
        set_sfx(1043);
        break;

    case 1083:
    case 1084:
    case 1085:  // 0x8010EE10
        ret = ovlc_80143698(action);
        break;

    case 1086: {  // 0x8010EE20: items[8]: +77 = 1, +120 = +98, +122 = +116 + (s8)+76; back
        const u16 a = mem_u16(items + 1186);
        mem_w8(items + 1165, 1);
        const s8 b = (s8)mem_u8(items + 1164);
        const u16 c = mem_u16(items + 1204);
        const s16 d = mem_s16(A_HIST_DEPTH);
        mem_w16(items + 1208, a);
        mem_w16(items + 1210, (u16)(c + b));
        if (d > 0)
            mem_w16(A_HIST_DEPTH, (u16)(d - 1));
        ret = 512;
        set_sfx(1026);
        break;
    }

    case 1087:  // 0x8010EE70: unless item value 1603; then back
        if (mem_u16(item + 96) != 1603) {
            ovlc_8014365C();
            set_sfx(1043);
        }
        history_pop();
        ret = 512;
        break;

    case 1089:  // 0x8010EEB8
        ovlc_801445CC(1089);
        history_pop();
        break;

    case 1088: {  // 0x8010EECC: items[23]: +98 == 2 -> +98 += (s8)+76 and ovlc_80144A38((s8)+76); else +76 = -1, back
        const u16 v = mem_u16(items + 3226);
        if (v == 2) {
            const s8 k = mem_s8(items + 3204);
            mem_w16(items + 3226, (u16)(v + k));
            ret = ovlc_80144A38(k);
        } else {
            mem_w8(items + 3204, (u8)-1);
            const s16 d = mem_s16(A_HIST_DEPTH);
            mem_w16(A_15AE0C, 21);
            set_sfx(1025);
            if (d > 0)
                mem_w16(A_HIST_DEPTH, (u16)(d - 1));
        }
        break;
    }

    case 1090:
    case 1091:
    case 1092:  // 0x8010EF44 (its result is not used)
        ovlc_801445CC(action);
        break;

    case 1094:  // 0x8010EF54: ovlc_80144BB8()'s screen; pops the history when it is the current one
        ret = ovlc_80144BB8();
        if (ret == mem_s16(A_SCREEN))
            history_pop();
        break;

    default:  // 0x8010EFF8 (no entry, or outside 1024-1124)
        break;
    }

    // 0x8010EFF8: the mode's sound (jump table 0x80154558, mode_action - 1026, 14 entries).
    switch (mode_action) {
    case 1026: set_sfx(1057); break;
    case 1027: set_sfx(1062); break;
    case 1028: set_sfx(1067); break;
    case 1029: set_sfx(1064); break;
    case 1030: set_sfx(1058); break;
    case 1031: set_sfx(1065); break;
    case 1032: set_sfx(1068); break;
    case 1035: set_sfx(1066); break;  // not reached from this function
    case 1036: set_sfx(1063); break;  // not reached from this function
    case 1037: set_sfx(1059); break;
    case 1038: set_sfx(1060); break;
    case 1039: set_sfx(1061); break;
    default: break;  // -1, 1033, 1034
    }
    return ret;
}

}  // namespace nm
