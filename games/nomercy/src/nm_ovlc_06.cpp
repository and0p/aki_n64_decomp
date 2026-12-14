// ovl_c (the menus) 0x8010C8D4-0x8010DAF8: the button handlers of the mode set-up menu screens (Start on a screen:
// menu_on_start, B: menu_on_back), the "all entrants picked" check, applying the remembered set-up bytes 0x80158154-9
// (style / title / entrant count) to the match globals before match_rules_build, the per-mode set-up presets
// (0x801582C8) and a style text id. Static decomp from the asm, not yet run against a recording.
#include "nm_ovlc_06.h"
#include "nm_main_music.h"   // music_update
#include "nm_ovla_09.h"      // save_title_records_load, save_word_table_load
#include "nm_ovla_11.h"      // edit_slot83_move_to
#include "nm_ovla_14.h"      // prompt_start

namespace nm {

namespace {

enum : u32 {
    // main segment
    SCREEN         = 0x800457A4,  // s16: the current menu screen (0-42; index into SCREENS)
    W_800457AC     = 0x800457AC,  // s32: gets the Royal Rumble count 0x800A958C when its entrants are confirmed
    TITLE_RECORDS  = 0x800A3EB0,  // 7 x 52-byte title records (save_title_records_load); s16 +50 tested
    SCENE_STEP     = 0x800A872C,  // s32: the menu step machine's step (0x800EA774)
    SCENE_TIMER    = 0x8009ED18,  // s32: frames in the current step
    PROMPT_ANSWER  = 0x800A9418,  // s32: the prompt's answer / flow flags
    W_800A10F8     = 0x800A10F8,  // s32: 2 tested (meaning not known)
    A_A9460        = 0x800A9460,  // s8: passed to 0x8012D2EC by the B handler's default "back" path
    OPTION_7       = 0x800A946F,  // u8: option byte 7 of 0x800A9468 (set from an item's +97 low nibble)
    GAME_MODE_SUB  = 0x800A9579,  // s8: the byte after the game mode (1 tested in mode 8, Championship)
    CATEGORY       = 0x800A957C,  // u32: match category word (match_rules.md)
    WRESTLER_COUNT = 0x800A9582,  // s16: number of wrestlers (match_rules.md)
    ENTRANT_COUNT  = 0x800A958A,  // s16: King of the Ring entrants (3-16 here)
    RUMBLE_COUNT   = 0x800A958C,  // s16: Royal Rumble count (4-40 here; 4 tested; a guess: the entrants)
    A_A958E        = 0x800A958E,  // s16
    A_A9590        = 0x800A9590,  // s16
    A_A9596        = 0x800A9596,  // s16
    A_A9598        = 0x800A9598,  // s16
    TITLE_SEL      = 0x800AA084,  // s32: the title at stake (-1 none; 0-6 a title record)
    RULES          = 0x800AA044,  // 12 bytes: the current rule record (match_rules.md)
    PAD_HELD       = 0x8010663C,  // u16: menu pad word (0x2000 Z)
    PAD_WORD_6644  = 0x80106644,  // u16: a menu pad word (0x100 / 0x200 / 0x400 tested; N64 D-right / D-left /
                                  //      D-down if it is a button word; meaning not settled)
    MODEL_STATE    = 0x801064B0,  // s32[4]: preview model slots (-1 = reload)
    COUNTER_BD948  = 0x800BD948,  // s32: counted up by each entrants_confirm, passed to 0x8010B1C8
    // ovl_c bss
    W_80147F20     = 0x80147F20,  // s32: cleared when the preview choice changes
    W_80158150     = 0x80158150,  // s32: cleared by Start on screen 0
    SETUP          = 0x80158154,  // s8[6]: remembered set-up: [0] style cursor (screen 7), [1] cursor of screen 6,
                                  //      [3] set 1 on screen 21, [4] title (-2 = take the preset's), [5] entrant
                                  //      count (<= 0 = take the preset's); -1 = not set
    W_801581C0     = 0x801581C0,  // s16: menu id read by the step machine (steps 79, 113-116)
    W_801581F0     = 0x801581F0,  // s32
    PPV_CARD       = 0x80158218,  // 2-byte entries; byte +1 == 7 tested (Pay Per View card, a guess)
    PRESET_INDEX   = 0x80158298,  // u8: the set-up preset chosen by setup_bytes_reset
    PRESETS        = 0x801582C8,  // 24 x 4-byte set-up presets (loaded from save + 27600): [0] style, [1] title,
                                  //      [2] entrant count
    COUNTDOWN      = 0x8015832C,  // s16: counted down when positive (a list index on the PPV card screens)
    SCREENS        = 0x80158360,  // 43 x 312-byte screen records: s16 +4 cursor, u32 +20 item array (136 each)
    W_801595B2     = 0x801595B2,  // u16: 2 tested
    W_80159F72     = 0x80159F72,  // u16: 1 / 2 tested
    W_8015A1DC     = 0x8015A1DC,  // s16
    W_8015B1C4     = 0x8015B1C4,  // u32: pointer; its +1224 record's u16 +74 gets bit 0x2
    MARKER_ITEMS   = 0x8015B2FC,  // u32: pointer to 136-byte items, one per marker record
    PRESET_PTR     = 0x8015B928,  // u32: &PRESETS[PRESET_INDEX]
    MENU_SFX       = 0x8015B9E0,  // s32: the menu sound to play this frame (-1 none; 1025 cursor, 1027 screen
                                  //      change, 1043 after a done action)
    PREVIEW_CHOICE = 0x8015B9E4,  // s32: 0x8010B1C8's last result
};

constexpr u32 SCREEN_SIZE = 312;
constexpr u32 ITEM_SIZE = 136;  // item: +64 / +68 words, s16 +72, s8 +76, s16 +84 (255 set), u16 +96 value (low byte
                                // +97), u16 +98, u32 +100 template (s16 +18 = the item's action id)

inline s32 cur_screen() { return mem_s16(SCREEN); }
inline s32 cursor_of(u32 screen) { return mem_s16(screen + 4); }
inline s32 item_action(u32 item) { return mem_s16(mem_u32(item + 100) + 18); }

void model_slots_reset() {
    mem_w32(MODEL_STATE + 12, (u32)-1);  // 0x801064BC
    mem_w32(MODEL_STATE + 8, (u32)-1);
    mem_w32(MODEL_STATE + 4, (u32)-1);
    mem_w32(MODEL_STATE + 0, (u32)-1);
}

} // namespace

// N64 0x8010C8D4: clears marker record `rec` (one of the seven 8-byte records at 0x8015B7D0, whose byte +1 names its
// screen; caller 0x8010C85C) and the matching 136-byte item `index` of MARKER_ITEMS: item u16 +96 = 0xFFFF, words
// +64 / +68 = 0; record bytes +0, +1, s16 +6 and bytes +5, +4, +3, +2 (in that order) = 0.
void marker_slot_clear(u32 rec, s32 index) {
    u32 item = mem_u32(MARKER_ITEMS) + (u32)index * ITEM_SIZE;
    mem_w16(item + 96, 0xFFFF);
    mem_w32(item + 64, 0);
    mem_w32(item + 68, 0);
    mem_w8(rec + 0, 0);
    mem_w8(rec + 1, 0);
    mem_w16(rec + 6, 0);
    for (s32 i = 3; i >= 0; i--) mem_w8(rec + 2 + (u32)i, 0);
}

// N64 0x8010C928: called when the entrant picks change (callers in 0x8010DAF8's range, 0x8010E210 / 0x8010E3A0).
// Counts the filled entrant records (0x8010ABA0, 0x800A95A0), resets the current screen's cursor item (s16 +84 = 255,
// +72 = 0), counts COUNTER_BD948 up and decides by game mode (jump table 0x80154100, mode - 1) whether to go on:
//   1 (Royal Rumble): enough picked (>= WRESTLER_COUNT) -> 0x80135728(1), 0x80136784(0), W_800457AC = RUMBLE_COUNT,
//     screen 25; unless category 0x60000 or RUMBLE_COUNT == 4, the screen is 0x8012E2F4(1) instead.
//   2 (Pay Per View): enough -> 0x801337A8(0), 0x80135728(1), 0x80136784(0), step machine step 116 and
//     0x801581C0 = 0x8013ABD0() (no screen code: stays -1).
//   3 (King of the Ring): enough -> bit 0x2 into u16 +74 of *0x8015B1C4 + 1224; screen = 0x80130718().
//   7 (Survival): one picked -> 0x80135728(1), 0x80136784(0), screen 42.
//   8 (Championship): 2 picked if 0x800A9579 == 1, else 1 picked -> screen = 0x800ED28C().
//   12: edit_slot83_move_to(cursor item's u16 +98), then screen = 0x800ED28C().
//   others (0, 4-6, 9-11, 13+): enough -> 0x80135728(1), 0x80136784(0), screen 25.
// With a screen code the four preview model slots are reset and it is returned. Without one the preview choice is
// recomputed (0x8010B1C8(COUNTER_BD948)); unchanged -> returns the current screen; changed -> 0x80147F20 = 0, the
// model slots reset and returns 27 when on screen 26, else 26.
s32 entrants_confirm() {
    s32 picked = ovlc_8010ABA0();  // s0
    s32 counter = mem_s32(COUNTER_BD948);
    s32 next = -1;  // s2
    s32 cur = cur_screen();
    s32 old_choice = mem_s32(PREVIEW_CHOICE);  // s4
    u32 screen = SCREENS + (u32)cur * SCREEN_SIZE;
    u32 item = mem_u32(screen + 20) + (u32)mem_s16(screen + 4) * ITEM_SIZE;  // s1
    mem_w16(item + 84, 255);
    mem_w16(item + 72, 0);
    u32 rec = mem_u32(W_8015B1C4) + 1224;  // s3
    mem_w32(COUNTER_BD948, (u32)(counter + 1));
    switch (ovlc_801091F0()) {
    case 12:  // 0x8010C9F0
        edit_slot83_move_to(mem_u16(item + 98));
        next = ovla_800ED28C();
        break;
    case 1:  // 0x8010CA00
        if (picked >= mem_s16(WRESTLER_COUNT)) {
            ovlc_80135728(1);
            ovlc_80136784(0);
            s32 count = mem_s16(RUMBLE_COUNT);
            mem_w32(W_800457AC, (u32)count);
            next = 25;
            if ((mem_u32(CATEGORY) & 0x60000) == 0 && count != 4) next = ovlc_8012E2F4(1);
        }
        break;
    case 7:  // 0x8010CA68
        if (picked != 0) {
            ovlc_80135728(1);
            ovlc_80136784(0);
            next = 42;
        }
        break;
    case 3:  // 0x8010CA88
        if (picked >= mem_s16(WRESTLER_COUNT)) {
            mem_w16(rec + 74, (u16)(mem_u16(rec + 74) | 0x2));
            next = ovlc_80130718();
        }
        break;
    case 2:  // 0x8010CAB4
        if (picked >= mem_s16(WRESTLER_COUNT)) {
            ovlc_801337A8(0);
            ovlc_80135728(1);
            ovlc_80136784(0);
            mem_w32(SCENE_STEP, 116);
            mem_w16(W_801581C0, (u16)ovlc_8013ABD0());
        }
        break;
    case 8: {  // 0x8010CAFC
        bool go = (mem_s8(GAME_MODE_SUB) == 1) ? picked == 2 : picked == 1;
        if (go) next = ovla_800ED28C();
        break;
    }
    default:  // 0x8010CB3C
        if (picked >= mem_s16(WRESTLER_COUNT)) {
            ovlc_80135728(1);
            ovlc_80136784(0);
            next = 25;
        }
        break;
    }
    if (next >= 0) {
        model_slots_reset();
        return next;
    }
    s32 choice = ovlc_8010B1C8(mem_s32(COUNTER_BD948));
    mem_w32(PREVIEW_CHOICE, (u32)choice);
    if (old_choice == choice) return cur_screen();
    s32 now = cur_screen();
    mem_w32(W_80147F20, 0);
    model_slots_reset();
    return now == 26 ? 27 : 26;
}

// N64 0x8010CC24 (with its fragment 0x8010CC38, which IDA split off after the first call): applies the remembered
// set-up bytes SETUP to the match globals, then match_rules_build (0x80135EE8, always). Only in game modes 0, 1 and
// 3-6 (not 2 Pay Per View, not 7+):
//   - outside King of the Ring: 0x8012E0A8(SETUP[1], or the preset's byte 0 when negative);
//   - SETUP[3] negative -> 0x80133DF8();
//   - the title at stake TITLE_SEL = SETUP[4] (below -1: the preset's byte 1); 7+ -> -1; a title whose record
//     (0x800A3EB0 + 52 t, freshly loaded by save_title_records_load) has s16 +50 != 0 -> -1; written back to SETUP[4];
//   - modes 1 / 3: the entrant count = SETUP[5], else the preset's byte 2 (kept in SETUP[5] when positive), else 4
//     (16 in King of the Ring). Royal Rumble (1): clamped 4-40 into RUMBLE_COUNT, then 0x8012E670(1). King of the
//     Ring (3): clamped 3-16 into ENTRANT_COUNT, 0x800A958E = 0x800A9590 = 0, WRESTLER_COUNT = count (twice that in
//     a tag category, bit 0x2).
// Sets TITLE_SEL 0x800AA084, RUMBLE_COUNT 0x800A958C, ENTRANT_COUNT 0x800A958A, WRESTLER_COUNT 0x800A9582.
void match_setup_apply() {
    s32 m = ovlc_801091F0();
    // 0x8010CC38: bltz / slti chain: 0, 1, 3, 4, 5, 6 go on.
    if (m >= 0 && (m < 2 || (m < 7 && m >= 3))) {
        if (ovlc_801091F0() != 3) {
            s32 a = mem_s8(SETUP + 1);
            if (a < 0) a = mem_s8(mem_u32(PRESET_PTR) + 0);
            ovlc_8012E0A8(a);
        }
        if (mem_s8(SETUP + 3) < 0) ovlc_80133DF8();
        s32 t = mem_s8(SETUP + 4);
        if (t < -1) mem_w32(TITLE_SEL, (u32)(s32)mem_s8(mem_u32(PRESET_PTR) + 1));
        else mem_w32(TITLE_SEL, (u32)t);
        if (mem_s32(TITLE_SEL) >= 7) mem_w32(TITLE_SEL, (u32)-1);
        if (mem_s32(TITLE_SEL) >= 0) {
            save_title_records_load();
            if (mem_s16(TITLE_RECORDS + (u32)mem_s32(TITLE_SEL) * 52 + 50) != 0) mem_w32(TITLE_SEL, (u32)-1);
        }
        mem_w8(SETUP + 4, (u8)mem_s32(TITLE_SEL));

        // s0: only set and read on the mode 1 / 3 paths (the mode byte does not change between the calls).
        s32 count = 0;
        m = ovlc_801091F0();
        if (m == 1 || m == 3) {
            count = mem_s8(SETUP + 5);
            if (count <= 0) {
                count = mem_s8(mem_u32(PRESET_PTR) + 2);
                if (count > 0) {
                    mem_w8(SETUP + 5, (u8)count);
                } else {
                    count = 4;
                    if (ovlc_801091F0() == 3) count = 16;
                }
            }
        }
        m = ovlc_801091F0();
        if (m == 1) {  // 0x8010CE34: Royal Rumble
            if (count >= 41) count = 40;
            if (count < 4) count = 4;
            mem_w16(RUMBLE_COUNT, (u16)count);
            ovlc_8012E670(1);
        } else if (m == 3) {  // 0x8010CDD8: King of the Ring
            if (count >= 17) count = 16;
            if (count < 3) count = 3;
            u32 cat = mem_u32(CATEGORY);
            mem_w16(ENTRANT_COUNT, (u16)count);
            mem_w16(A_A958E, 0);
            mem_w16(A_A9590, 0);
            if (cat & 0x2) mem_w16(WRESTLER_COUNT, (u16)((s32)(s16)count * 2));  // sll 16 / sra 15
            else mem_w16(WRESTLER_COUNT, (u16)count);
        }
    }
    ovlc_80135EE8();  // match_rules_build
}

// N64 0x8010CE74: Start pressed on a menu screen (caller 0x80110C20; `action` is the cursor item's template s16 +18,
// >= 0). Returns the code handed on to the A-press dispatcher 0x8010F0A8: the current screen by default (no change),
// else a screen number (25, 26, 42, ...), 512 or a callee's result. By screen (jump table 0x80154130, 0-29):
//   0: music off (music_update(0, 0, 80)), 0x80158150 = 0; Z held -> step machine step 80 (timer 0, answer 1);
//      else as 1.
//   1: the item's A action (0x8010DAF8).                 2-4, 28, 29: the same, then 0x8010B5D4(screen, cursor).
//   10: only for action 1098: while 0x800A9596 / 0x800A9598 is set, count COUNTDOWN down; else 0x801326E0(item
//      value), 0x8010B5D4 for values 1571-1572, sound 1043 when none is queued.
//   15: cursor 6 -> 0x8010B5D4(screen, 6) and the A action; 9-11 -> 0x8013A0A4(value & 0xFF7F); else cursor = 9.
//   25: action 1103 -> 0x8015A1DC = 0, 0x801353F8(value), 0x80135534(0); else 0x8010B5D4, match_rules_build, 42.
//   5, 6, 7, 9, 12, 21: the set-up screens; by game mode (jump table 0x801541A8):
//     0, 1, 3-6: per screen (jump table 0x801541C8, screen - 5): 5 option byte 7 = value & 0xF; 6 0x8012E2D0(value),
//        SETUP[1] = cursor; 7 (style) 0x80109264, 0x8012D918 (category word), a new style resets the set-up bytes
//        (setup_bytes_reset(2)), SETUP[0] = cursor; 9 0x8012E9F0; 12 0x8013B988(value); 21 (King of the Ring:
//        0x8010B63C(0) == 18 -> 512) 0x80134140(0), SETUP[3] = 1. Then match_setup_apply; when 0x80133270(rules)
//        is non-zero the prompt 1027 (param 26) and the current screen, else 26, or 0x8012E2F4(0) for category
//        0x10000 with 5+ wrestlers; 0x8010B5D4.
//     7 (Survival): on screen 5 option byte 7 = value & 0xF; 0x80133DF8, match_rules_build, 0x8010B5D4 -> 26.
//     2 (Pay Per View): 0x801595B2 == 2 -> match_rules_build, 0x8010B5D4, 25. Screens 5 / 9 -> nothing. Screen 7 as
//        above with setup_bytes_reset(3), 12 0x8013B988(value); then 0x80134140(1) and the rules check (prompt 1027
//        or match_rules_build and 26), 0x8010B5D4.
//     8+: nothing.
s32 menu_on_start(u32 screen, s32 action) {
    s32 ret = cur_screen();  // s2
    u32 item = mem_u32(screen + 20) + (u32)cursor_of(screen) * ITEM_SIZE;  // s0
    auto refresh = [&]() { ovlc_8010B5D4(cur_screen(), cursor_of(screen)); };  // 0x8010D380 / 0x8010D38C
    switch (ret) {
    case 0:  // 0x8010D004
        music_update(0, 0, 80);
        mem_w32(W_80158150, 0);
        if (mem_u16(PAD_HELD) & 0x2000) {
            mem_w32(SCENE_STEP, 80);
            mem_w32(SCENE_TIMER, 0);
            mem_w32(PROMPT_ANSWER, 1);
            return ret;
        }
        return ovlc_8010DAF8(screen, item_action(item), item);  // 0x8010D054
    case 1:  // 0x8010D054
        return ovlc_8010DAF8(screen, item_action(item), item);
    case 2: case 3: case 4: case 28: case 29:  // 0x8010CECC / 0x8010D0C8
        ret = ovlc_8010DAF8(screen, item_action(item), item);
        refresh();
        return ret;
    case 10: {  // 0x8010CEF4
        if (action != 1098) return ret;
        if (mem_s16(A_A9596) != 0 || mem_s16(A_A9598) != 0) {
            s32 v = mem_s16(COUNTDOWN);
            if (v > 0) mem_w16(COUNTDOWN, (u16)(v - 1));
            return ret;
        }
        ret = ovlc_801326E0(mem_u16(item + 96));
        s32 value = mem_u16(item + 96);
        if (value < 1573 && value >= 1571) refresh();
        if (mem_s32(MENU_SFX) < 0) mem_w32(MENU_SFX, 1043);
        return ret;
    }
    case 15: {  // 0x8010CFA0
        s32 c = cursor_of(screen);
        if (c == 6) {
            ovlc_8010B5D4(cur_screen(), 6);
            return ovlc_8010DAF8(screen, item_action(item), item);  // 0x8010D054
        }
        if (c < 6 || c >= 12 || c < 9) {  // 0x8010CFFC
            mem_w16(screen + 4, 9);
            return ret;
        }
        return ovlc_8013A0A4(mem_u16(item + 96) & 0xFF7F);
    }
    case 25:  // 0x8010D070
        if (item_action(item) == 1103) {
            mem_w16(W_8015A1DC, 0);
            ovlc_801353F8(mem_u16(item + 96));
            ovlc_80135534(0);
            return ret;
        }
        refresh();
        ret = 42;
        ovlc_80135EE8();
        return ret;
    case 5: case 6: case 7: case 9: case 12: case 21:  // 0x8010D0F0
        break;
    default:
        return ret;
    }

    u32 m = (u32)ovlc_801091F0();
    if (m >= 8) return ret;
    if (m == 7) {  // 0x8010D268: Survival
        if (cur_screen() == 5) mem_w8(OPTION_7, mem_u8(item + 97) & 0xF);
        ovlc_80133DF8();
        ret = 26;
        ovlc_80135EE8();
        refresh();
        return ret;
    }
    if (m == 2) {  // 0x8010D2AC: Pay Per View
        if (mem_u16(W_801595B2) == 2) {
            ovlc_80135EE8();
            ret = 25;
            refresh();
            return ret;
        }
        s32 cur = cur_screen();
        if (!(cur != 5 && cur != 9)) return ret;
        if (cur == 7) {  // 0x8010D31C
            ovlc_8012D918();
            if (mem_s8(SETUP + 0) != cursor_of(screen)) setup_bytes_reset(3);
            mem_w8(SETUP + 0, (u8)mem_u16(screen + 4));
        } else if (cur == 12) {
            ovlc_8013B988(mem_u16(item + 96));
        }
        ovlc_80134140(1);  // 0x8010D34C
        if (ovlc_80133270(RULES) != 0) {
            prompt_start(1027, 26);  // 0x8010D378
        } else {
            ovlc_80135EE8();
            ret = 26;
        }
        refresh();
        return ret;
    }

    // 0x8010D11C: modes 0, 1, 3-6, by screen (lhu - 5, sign-extended; the table covers screens 5-21).
    switch ((s16)(mem_u16(SCREEN) - 5)) {
    case 0:  // screen 5 (0x8010D18C)
        mem_w8(OPTION_7, mem_u8(item + 97) & 0xF);
        break;
    case 1:  // screen 6 (0x8010D1A0)
        ovlc_8012E2D0(mem_u16(item + 96));
        mem_w8(SETUP + 1, (u8)mem_u16(screen + 4));
        break;
    case 2:  // screen 7 (0x8010D150): the style
        ovlc_80109264();
        ovlc_8012D918();
        if (mem_s8(SETUP + 0) != cursor_of(screen)) setup_bytes_reset(2);
        mem_w8(SETUP + 0, (u8)mem_u16(screen + 4));
        break;
    case 4:  // screen 9 (0x8010D1B8)
        ovlc_8012E9F0();
        break;
    case 7:  // screen 12 (0x8010D208)
        ovlc_8013B988(mem_u16(item + 96));
        break;
    case 16:  // screen 21 (0x8010D1C8)
        if (ovlc_801091F0() == 3) {
            if (ovlc_8010B63C(0) == 18) return 512;
        }
        ovlc_80134140(0);
        mem_w8(SETUP + 3, 1);
        break;
    default:
        break;
    }
    match_setup_apply();  // 0x8010D210
    if (ovlc_80133270(RULES) != 0) {
        prompt_start(1027, 26);  // 0x8010D378
    } else {
        ret = 26;
        if ((mem_u32(CATEGORY) & 0x10000) != 0 && mem_s16(WRESTLER_COUNT) >= 5) ret = ovlc_8012E2F4(0);
    }
    refresh();
    return ret;
}

// N64 0x8010D3B0: a text id for the chosen mode and style (category word): mode 1 (Royal Rumble) 1817; mode 4
// (Guest Referee) single 1825, triple threat 1829, else 1836; other modes tag 1809, triple threat 1796, handicap
// 1803, else (single) 1792. (Called by nothing in ovl_c by direct jal; maybe through a table.)
s32 mode_style_text_id() {
    u32 cat = mem_u32(CATEGORY);
    s32 m = ovlc_801091F0();
    if (m == 1) return 1817;
    if (m == 4) {
        if (cat & 0x1) return 1825;
        if (cat & 0x4) return 1829;
        return 1836;
    }
    if (cat & 0x2) return 1809;
    if (cat & 0x4) return 1796;
    return (cat & 0x8) ? 1803 : 1792;
}

// N64 0x8010D44C: B pressed on a menu screen (caller 0x80110C20, with the cursor item). Returns the screen code to go
// to (the current screen = stay; 512 for screens with no B action). By screen (jump table 0x80154210, 0-42):
//   0, 2-4, 42: stay.
//   29: the preview model slots reset; (screen 24 with item s8 +76 > 0: clear it, stay - dead here, the screen is 29);
//       0x8010B05C() ? 0x8010A19C() : 0x8010A2E8().
//   7: Pay Per View -> count COUNTDOWN down, 15; else as 5.      5, 9: Pay Per View -> 512; else "back".
//   6, 13, 22: "back": 0x8012D2EC((s8)0x800A9460) and its screen (s8)0x800A9460.
//   23: 0x80159F72 == 1 -> 0x8010B5D4, 0x8012EB48(2); == 2 -> back; else stay.
//   10: action 1099 -> 0x801326E0(-1099) when 0x801581F0 >= 0, else the cursor to item 20 (22 when 0x800A10F8 == 2
//       and item 0's u16 +98 is set) and 0x800A958E = -1. Other items by value (jump table 0x801542C0): 1561-1562
//       back, 1602 / 1608 / 1609 0x801326E0(-1098), the rest 0x8010B5D4, 0x8012EB48(3).
//   21: King of the Ring: 0x8010B63C(0) == 18 -> 512, else back. Pay Per View: count COUNTDOWN down, once more when
//       the card entry it lands on has byte +1 == 7 (and it is > 0), 15. Championship: stay. Else back.
//   12: Pay Per View -> count COUNTDOWN down, 15; else back.
//   15: pad word 0x80106644: any bit with cursor < 9 -> cursor 9; 0x200 with cursor 10 -> 9; 0x400 with cursor 9 ->
//       10; 0x100 -> 0x8010B5D4, 0x8013A0A4(1603); else COUNTDOWN == 0 -> 0x8010B5D4, 0x8012EB48(1), otherwise 512.
//   others: 512.
// A cursor move sets the current screen's cursor with sound 1025; a result other than the current screen queues
// sound 1027.
s32 menu_on_back(u32 screen, u32 item) {
    s32 next = cur_screen();  // s0
    s32 cursor = -1;          // s1
    auto refresh = [&]() { ovlc_8010B5D4(cur_screen(), cursor_of(screen)); };
    auto back = [&]() {  // 0x8010D71C
        ovlc_8012D2EC(mem_s8(A_A9460));
        next = mem_s8(A_A9460);
    };
    auto countdown = [&]() {  // 0x8010D704 / 0x8010D678
        s32 v = mem_s16(COUNTDOWN);
        if (v > 0) mem_w16(COUNTDOWN, (u16)(v - 1));
    };
    switch (next) {
    case 0: case 2: case 3: case 4: case 42:
        break;
    case 29:  // 0x8010D48C
        model_slots_reset();
        if (cur_screen() == 24 && mem_s8(item + 76) > 0) {
            mem_w8(item + 76, 0);
            break;
        }
        if (ovlc_8010B05C() != 0) next = ovlc_8010A19C();
        else next = ovlc_8010A2E8();
        break;
    case 7:  // 0x8010D508
        if (ovlc_801091F0() == 2) {
            next = 15;
            countdown();
            break;
        }
        [[fallthrough]];
    case 5: case 9:  // 0x8010D528
        if (ovlc_801091F0() == 2) {
            next = 512;
            break;
        }
        back();
        break;
    case 6: case 13: case 22:
        back();
        break;
    case 23: {  // 0x8010D544
        u32 v = mem_u16(W_80159F72);
        if (v == 1) {
            refresh();
            next = ovlc_8012EB48(2);
        } else if (v == 2) {
            back();
        }
        break;
    }
    case 10:  // 0x8010D580
        if (item_action(item) == 1099) {
            if (mem_s32(W_801581F0) >= 0) {
                next = ovlc_801326E0(-1099);
                break;
            }
            cursor = 20;
            if (mem_s32(W_800A10F8) == 2) cursor = mem_u16(mem_u32(screen + 20) + 98) != 0 ? 22 : 20;
            mem_w16(A_A958E, 0xFFFF);
            break;
        } else {
            u32 v = (u32)mem_u16(item + 96) - 1561;
            if (v < 49 && (v == 0 || v == 1)) {
                back();
            } else if (v < 49 && (v == 41 || v == 47 || v == 48)) {  // values 1602, 1608, 1609 (0x8010D608)
                next = ovlc_801326E0(-1098);
            } else {  // 0x8010D61C
                refresh();
                next = ovlc_8012EB48(3);
            }
        }
        break;
    case 21: {  // 0x8010D634
        s32 m = ovlc_801091F0();
        if (m == 3) {  // 0x8010D6CC
            if (ovlc_8010B63C(0) == 18) {
                next = 512;
                break;
            }
            back();
        } else if (m == 2) {  // 0x8010D678
            next = 15;
            countdown();
            s32 i = mem_s16(COUNTDOWN);
            if (mem_u8(PPV_CARD + 1 + (u32)(i * 2)) == 7 && i > 0) mem_w16(COUNTDOWN, (u16)(i - 1));
        } else if (m == 8) {
            // stay
        } else {
            back();
        }
        break;
    }
    case 12:  // 0x8010D6E8
        if (ovlc_801091F0() != 2) {
            back();
            break;
        }
        next = 15;
        countdown();
        break;
    case 15: {  // 0x8010D734
        s32 c = cursor_of(screen);
        if (c < 9 && mem_u16(PAD_WORD_6644) != 0) {
            cursor = 9;
            break;
        }
        if ((mem_u16(PAD_WORD_6644) & 0x200) && c == 10) {
            cursor = 9;
            break;
        }
        if ((mem_u16(PAD_WORD_6644) & 0x400) && cursor_of(screen) == 9) {
            cursor = 10;
            break;
        }
        if (mem_u16(PAD_WORD_6644) & 0x100) {
            refresh();
            next = ovlc_8013A0A4(1603);
            break;
        }
        next = 512;
        if (mem_s16(COUNTDOWN) == 0) {
            refresh();
            next = ovlc_8012EB48(1);  // 0x8010D7F8
        }
        break;
    }
    default:  // 0x8010D808 (also screens outside 0-42)
        next = 512;
        break;
    }
    if (cursor >= 0) {  // 0x8010D80C
        mem_w32(MENU_SFX, 1025);
        mem_w16(SCREENS + (u32)cur_screen() * SCREEN_SIZE + 4, (u16)cursor);
    }
    if (next != cur_screen()) mem_w32(MENU_SFX, 1027);
    return next;
}

// N64 0x8010D874: resets the remembered set-up bytes SETUP[0-5] (callers: entering the set-up screens, 0x8010DAF8's
// range, and a new style on screen 7: kind 2, or 3 in Pay Per View).
//   kind >= 3: TITLE_SEL = -1; SETUP[0-5] = -1 (SETUP[3] = 0 for kind 4), then SETUP[4] = -2.
//   kind 0: reload the 24 presets (save_word_table_load), keep the preset choice.
//   else (1, 2, negative): pick the preset for the game mode and style (category word):
//     mode 0 (Exhibition): cage 0x10 -> 4, single -> 0, tag -> 1, triple threat -> 2, else (handicap) 3;
//     1 (Royal Rumble): category 0x20000 -> 5, 0x10000 -> 7, else 6;      2 (Pay Per View): none;
//     3 (King of the Ring): cage -> 10, single -> 8 (11 with 0x40), else 9 (12 with 0x40);
//     4 (Guest Referee): single 13, triple threat 14, else 15;  5 (Ladder): single 16, tag 17, triple 18, else 19;
//     6 (Ironman): single 20, tag 21, triple 22, else 23;      7+: none.
//     A preset chosen sets PRESET_INDEX and PRESET_PTR = 0x801582C8 + 4 * index.
//   kinds 0-2 (and negative) then set SETUP[0-5] = -1 with SETUP[4] = -2, keeping SETUP[2] for kind 2.
void setup_bytes_reset(s32 kind) {
    if (kind >= 3) {
        mem_w32(TITLE_SEL, (u32)-1);
        bool k4 = kind == 4;
        for (s32 i = 0; i < 6; i++) mem_w8(SETUP + (u32)i, (i == 3 && k4) ? 0 : (u8)-1);
        mem_w8(SETUP + 4, (u8)-2);
        return;
    }
    if (kind == 0) {
        save_word_table_load();
    } else {
        u32 cat = mem_u32(CATEGORY);  // s1
        s32 p = -1;                   // s0
        switch ((u32)ovlc_801091F0()) {  // jump table 0x80154388
        case 0:  // 0x8010D93C
            if (cat & 0x10) p = 4;
            else if (cat & 0x1) p = 0;
            else if (cat & 0x2) p = 1;
            else p = (cat & 0x4) ? 2 : 3;
            break;
        case 1:  // 0x8010D978
            if (cat & 0x20000) p = 5;
            else p = ((cat >> 16) & 1) ? 7 : 6;
            break;
        case 2:
            break;
        case 3:  // 0x8010D9A0
            if (cat & 0x10) p = 10;
            else if (cat & 0x1) p = (cat & 0x40) ? 11 : 8;
            else p = (cat & 0x40) ? 12 : 9;
            break;
        case 4:  // 0x8010DA0C
            if (cat & 0x1) p = 13;
            else p = (cat & 0x4) ? 14 : 15;
            break;
        case 5:  // 0x8010D9DC
            if (cat & 0x1) p = 16;
            else if (cat & 0x2) p = 17;
            else p = (cat & 0x4) ? 18 : 19;
            break;
        case 6:  // 0x8010DA30
            if (cat & 0x1) p = 20;
            else if (cat & 0x2) p = 21;
            else p = (cat & 0x4) ? 22 : 23;
            break;
        default:
            break;
        }
        if (p >= 0) {
            mem_w8(PRESET_INDEX, (u8)p);
            mem_w32(PRESET_PTR, PRESETS + (u32)p * 4);
        }
    }
    bool keep2 = kind == 2;  // 0x8010DA80
    for (s32 i = 0; i < 6; i++) {
        if (i == 2 && keep2) continue;
        if (i == 4) mem_w8(SETUP + 4, (u8)-2);
        else mem_w8(SETUP + (u32)i, (u8)-1);
    }
}

}  // namespace nm
