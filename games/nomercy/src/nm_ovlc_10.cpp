// ovl_c 0x80111158 (menus, match set-up, edit mode): the menu overlay's per-frame screen loop. It runs the transition
// step machine while one is active, else moves the current screen's item values with the pad, runs the screen's own
// handler, the confirm / cursor handling, enters a new screen (or the per-frame work of the current one) and plays
// the menu sound. Static decomp from the asm (ovl_c IDA build), not yet run against a recording.
#include "nm_ovlc_10.h"
#include "nm_ovla_04.h"         // text_item_add, text_item_add_b, ovla_return_zero
#include "nm_ovla_05.h"         // res_acquire
#include "nm_ovla_08.h"         // save_options_store
#include "nm_ovla_13.h"         // edit_move_name
#include "nm_ovla_16.h"         // menu_transition_step
#include "nm_main_boot.h"       // heap_free
#include "nm_main_gfx_audio.h"  // main_80003714
#include "nm_main_hands_sfx.h"  // sfx_play

namespace nm {

namespace {

enum : u32 {
    // main segment
    A_EXIT = 0x800457A0,          // s32: non-zero = leave the menus (exit code); the loop does nothing then
    A_SCREEN = 0x800457A4,        // s16: the current menu screen (0-42, index into SCREENS)
    A_EXIT_ARG = 0x800457A6,      // s16: argument passed with the exit
    A_457AA = 0x800457AA,         // u8: counter of title-screen timeouts (screen 0; bit 0 picks the exit code)
    A_STEP_TIMER = 0x8009ED18,    // s32: frames in the current transition step
    A_PROMPT_PARAM = 0x800A10D4,  // s32: the prompt parameter / list cursor (also an exit code for step 107)
    A_A10F8 = 0x800A10F8,         // s32: screen 10's mode (0 / 1)
    A_CARD_INDEX = 0x800A1114,    // s32: index of the match card (step 48); text 0x2200 | index on screen 10
    A_A3E31 = 0x800A3E31,         // s8: set to 1 when screens 2-4 are switched with L / R
    A_STEP = 0x800A872C,          // s32: the transition step (0x800EA774); 0 = none
    A_PROMPT_ANSWER = 0x800A9418, // s32: the prompt's answer / flow flags
    A_A9461 = 0x800A9461,         // s8: slide direction / origin byte (screens 2-4; steps 113 / 116)
    A_A946C = 0x800A946C,         // u8: copied to 0x80158340 on entering screen 17 (0: main_80003714(1))
    A_GAME_MODE = 0x800A9578,     // s8: game mode (8 = Championship)
    A_CATEGORY = 0x800A957C,      // u32: the match category word (match_rules.md; bit 0x02 tag)
    A_FRAME_COUNT = 0x800A9580,   // u16: the menu loop's frame counter
    A_A9584 = 0x800A9584,         // s16: last cursor (< 9) of screens 26 / 27
    A_A9586 = 0x800A9586,         // s16: index of a 56-byte record at 0x800A9990
    A_ATTIRE = 0x800A9588,        // s16: the attire chosen on screens 26 / 27 (0x8010A960 / 0x8010A908)
    A_ENTRANT_COUNT_958A = 0x800A958A, // s16: number of entrants
    A_A9592 = 0x800A9592,         // s16: a scroll offset moved toward 0 by 0x801094B8
    A_A9596 = 0x800A9596,         // s16: screen 10 is busy while non-zero
    A_A9598 = 0x800A9598,         // s16: screen 10 is busy while non-zero
    A_A959C = 0x800A959C,         // u32: pointer to the 56-byte record 0x800A9990 + 56 * (s16)0x800A9586
    A_A9990 = 0x800A9990,         // 56-byte records
    A_BD5AA = 0x800BD5AA,         // s16: picks bit 0 set / low nibble clear on screen 37's item 3 flags
    A_BD948 = 0x800BD948,         // s32: a count (slot / player count?) used on screens 26 / 27 / 31
    // ovl_a bss / data
    A_TITLE_FLAG = 0x800F2970,    // s8: the title / background overlay is up (0x80146610 / 0x801463F0 run)
    A_F295C = 0x800F295C,         // s32: counted down by 16 each frame (to 0)
    A_104CE8 = 0x80104CE8,        // s32: preview slot index on screens 26 / 27 (index into 0x801064B0)
    A_105A18 = 0x80105A18,        // u32: a heap block freed each frame on screen 17
    A_1056E0 = 0x801056E0,        // s32: set to -1 each frame, and with the four words 0x801064B0-BC
    A_106470 = 0x80106470,        // s32: cleared on entering screen 5
    A_1064B0 = 0x801064B0,        // s32[4]: per-slot preview words (-1, -2, -15, -20 - n, ...)
    A_106518 = 0x80106518,        // s32: set to -1 when the items take input
    A_PAD_PRESSED = 0x8010663E,   // u16: menu pad, newly pressed (N64 bits: 0x8 C-up, 0x2 C-left, 0x1 C-right)
    A_PAD_REPEAT = 0x80106640,    // u16: menu pad with auto-repeat (0x800 D-up, 0x400 D-down, 0x200 D-left,
                                  //      0x100 D-right, 0x20 L, 0x10 R, 0x8 C-up, 0x4 C-down, 0x2 C-left, 0x1 C-right)
    // ovl_c data / bss
    A_SCREEN_NEXT = 0x80147F44,   // s32[3]: screens 2 / 3 / 4 -> 3, 4, 2 (R / D-right)
    A_SCREEN_PREV = 0x80147F50,   // s32[3]: screens 2 / 3 / 4 -> 4, 2, 3 (L / D-left)
    A_147F20 = 0x80147F20,        // s32: set to 1 before 0x8010958C on screens 26 / 27
    A_TITLE_TIMER = 0x80158150,   // s32: frames on screen 0 (< 0: stopped)
    A_158168 = 0x80158168,        // s8: screen 21 plays the cursor sound only while non-zero
    A_1581AC = 0x801581AC,        // s32: preview model counter / argument (0x8010B254's 4th)
    A_MENU_ID = 0x801581C0,       // s16: the screen to enter after transition step 113
    A_1581E8 = 0x801581E8,        // s8
    A_15832C = 0x8015832C,        // s16: > 0 lets result 512 run 0x8010B66C
    A_15833C = 0x8015833C,        // s32: cleared each frame
    A_158340 = 0x80158340,        // s32: copy of 0x800A946C
    A_158344 = 0x80158344,        // s32: non-zero: 0x80110254 instead of the item input
    A_SCREENS = 0x80158360,       // 0x138-byte screen records (see below)
    A_15B1C4 = 0x8015B1C4,        // u32: pointer to a record; u16 +0x528 = 0x800BD948 | 0x8200 on screens 26 / 27
    A_15B694 = 0x8015B694,        // s16: cleared on entering screen 42
    A_ENTER_HOOKS = 0x8015B7C8,   // s16: non-zero = screen changes run their entry hooks / sounds
    A_15B80C = 0x8015B80C,        // s32: mode word of screens 26 / 27 (2: draw text 0xF35E; bit 0x80; 0x82)
    A_MENU_SFX = 0x8015B9E0,      // s32: the sound played at the end of the frame (-1 none)
    A_15B9E4 = 0x8015B9E4,        // s32
};

// Screen record (0x138 bytes at A_SCREENS + 312 * screen): s16 +4 cursor (item index), u16 +10 a per-screen flag /
// argument word, s16 +14 and +18 (non-zero: no input this frame), u32 +20 the item array.
// Item (0x88 bytes): u16 +74 flags (bit 0x1, 0x90 == 0x10 means "confirm on change", bits 8-11 the value's maximum,
// bits 12-15 its minimum, 0xF000 = no range), s8 +76 value, s8 +78 shown value (wrapped into the range), s16 +82
// (non-zero: no value input), u8 +86 (255: takes input regardless of flag 0x1), u16 +96 / +98 (on 26 / 27: attire bits
// 0-1 and the roster word), u32 +100 the item's template (u8 +15 & 0xF the input type, s16 +18 an id (1055 roster
// portrait, 1060), u16 +20 bits 0x700), s16 +116.
// Offsets above 0x88 into the item array are fields of later items: +210 = item 1 flags, +222 = item 1 +86, +482 =
// item 3 flags, +1050 = item 7 +98, +1184 / +1185 / +1186 = item 8 +96 / +97 / +98, +1204 / +1206 = item 8 +116 / +118.
enum : u32 {
    SCR_SIZE = 312,
    SCR_CURSOR = 4,
    SCR_ARG = 10,
    SCR_BUSY_A = 14,
    SCR_BUSY_B = 18,
    SCR_ITEMS = 20,
    ITEM_SIZE = 136,
    IT_FLAGS = 74,
    IT_VALUE = 76,
    IT_SHOWN = 78,
    IT_LOCK = 82,
    IT_FORCE = 86,
    IT_W96 = 96,
    IT_B97 = 97,
    IT_W98 = 98,
    IT_TEMPLATE = 100,
    IT_W116 = 116,
    TPL_TYPE = 15,
    TPL_ID = 18,
    TPL_FLAGS = 20,
};

inline void w32(u32 a, s32 v) { mem_w32(a, (u32)v); }
inline u32 screen_rec(s32 s) { return A_SCREENS + (u32)(s * (s32)SCR_SIZE); }
inline u32 screen_item(u32 scr) {  // the item under the cursor
    return mem_u32(scr + SCR_ITEMS) + (u32)((s32)mem_s16(scr + SCR_CURSOR) * (s32)ITEM_SIZE);
}
inline void set_1064b0(s32 v) {  // the four words 0x801064BC..B0, stored BC first
    w32(A_1064B0 + 12, v);
    w32(A_1064B0 + 8, v);
    w32(A_1064B0 + 4, v);
    w32(A_1064B0 + 0, v);
}

} // namespace

// N64 0x80111158: one frame of the ovl_c menus (the screen loop; IDA func_80111158).
// - Always: 0x8010C85C, 0x8015833C = 0; on screens > 0 with the title overlay up (0x800F2970) 0x80146610(flag) and
//   0x801463F0 (flag 0 on screen 10, in Pay Per View mode 2 with 0x801581E8 set, and on screens >= 25; else 1);
//   two calls of the empty 0x800DD668; 0x8010F194; 0x801056E0 = -1; the frame counter 0x800A9580 + 1; 0x8010F3FC;
//   0x800F295C counted down by 16.
// - A transition step 0x800A872C running: its timer + 1 and menu_transition_step(step); nothing else (no sound).
//   An exit 0x800457A0 set: nothing else.
// - Screen entry work (jump table 0x80154798): 0 item 1's +86 = 255; 25 / 29 transition step 94 once the screen's
//   +10 is set; 26 / 27 0x801094B8; 30 res_acquire(57).
// - Input only when the cursor item takes it (flag 0x1, or +86 == 255) and the screen's +14 / +18 are 0 (else return
//   without the sound). 0x80158344 set: 0x80110254 and the screen counts as handled; else 0x80110504(item) == 0
//   returns, and items with flags & 0x90 == 0x10 count as handled (re-enter the screen).
// - Value input (items with a range, +82 == 0; jump table 0x80154818 on the template's type - 2):
//   type 2 (+98 == 0) L|C-up -1, R|C-down +1; types 3 / 4 D-right +1, D-left -1; type 8 the same when 0x80140590()
//   >= 0; type 5 (+116 == 0) D-down -1, D-up +1; type 6 D-left -1 (below 0: wraps to the maximum), D-right +1 (above
//   the maximum: 0); type 23 (+116 = 0x801106C4(...)) cannot be reached (the type is 4 bits). A changed value sets
//   the shown value +78 (wrapped: above max -> min, below min -> max; range 0xF000: as is), sound 1028, and counts
//   as handled.
// - Screen handlers (jump table 0x80154870, 41 screens), each may give the next screen; see the cases.
// - Not handled: 0x80110C20(screen, item) is the confirm action. A new screen (other than this one) with the entry
//   hooks on: 8 / 23 / 25 (0x80135534(1)) / 26-27 (0x80110FD0(s, 1), unless already on 26 / 27) start transition
//   step 113 to it (menu id 0x801581C0 = s, sound 1026) and return. No action: the cursor moves (0x8010BE34, or
//   0x8010BF54 on 26 / 27) with sound 1025 (1030 on 26 / 27; screen 21 only when 0x80158168 is set), and the new item
//   gets 0x8012D2A0(item, 6, 144, 96) unless its template has bits 0x700 or is a 1060 item with +98 set.
// - Result 512 (from 0x8013CC1C on screen 13): with 0x8015832C > 0, 0x8010B66C(screen) gives the next screen;
//   leaving 25 (not to 25), 8 (with +10 set, not to 25), or 26 / 27 (not to 26 / 27) starts step 113 with sound 1027.
// - A new screen: its entry hook (jump table 0x80154918, screens 2-42, when 0x8015B7C8 is set), then 0x800457A4 = it.
//   The same screen: the per-frame work (jump table 0x801549C0, screens 10-42).
// - Last, the menu sound 0x8015B9E0 is played (sfx_play, s16) if >= 0 and reset to -1.
// Screen numbers' meanings are not settled (needs the menus running); comments below are mechanical.
void menu_screens_frame() {
    ovlc_8010C85C();
    w32(A_15833C, 0);
    if (mem_s16(A_SCREEN) > 0 && mem_s8(A_TITLE_FLAG) != 0) {
        s32 flag;
        if (ovlc_801091F0() == 2 && mem_s8(A_1581E8) != 0) {
            flag = 0;
        } else {
            const s16 scr = mem_s16(A_SCREEN);
            if (scr < 25)
                flag = (scr == 10) ? 0 : 1;
            else
                flag = (scr == 21) ? 1 : 0;  // 0x801111E4: always 0 (a screen >= 25 is never 21)
        }
        ovlc_80146610(flag);
        ovlc_801463F0();
    }

    u32 scr = screen_rec(mem_s16(A_SCREEN));  // s4
    u32 item = screen_item(scr);               // s2: the item under the cursor
    u32 item2 = 0;                             // s3
    s32 next;                                  // s1: the screen to go to (< 0: none yet)
    s32 sfx;                                   // a0 of the step-113 tail
    s32 v;

    // 0x800DD668 is an empty stub; the original passes ((s16)0x8015832C, 420, 40) and (0x800BD948, 432, 40).
    ovla_return_zero();
    ovla_return_zero();
    ovlc_8010F194();
    w32(A_1056E0, -1);
    mem_w16(A_FRAME_COUNT, (u16)(mem_u16(A_FRAME_COUNT) + 1));
    ovlc_8010F3FC();
    v = mem_s32(A_F295C);
    if (v != 0) {
        v -= 16;
        w32(A_F295C, v);
        if (v < 0)
            w32(A_F295C, 0);
    }

    {
        const s32 step = mem_s32(A_STEP);
        if (step != 0) {  // 0x801112D4
            w32(A_STEP_TIMER, mem_s32(A_STEP_TIMER) + 1);
            menu_transition_step(step);
            return;
        }
    }
    if (mem_s32(A_EXIT) != 0)
        return;

    switch ((u32)(s32)mem_s16(A_SCREEN)) {  // jump table 0x80154798 (31 entries)
    case 0:  // 0x8011132C: item 1 +86 = 255 (takes input)
        mem_w8(mem_u32(scr + SCR_ITEMS) + 222, 255);
        break;
    case 25:
    case 29:  // 0x80111360
        if (mem_u16(scr + SCR_ARG) != 0)
            menu_transition_step(94);
        break;
    case 26:
    case 27:  // 0x8011133C
        ovlc_801094B8();
        break;
    case 30:  // 0x8011134C
        res_acquire(57, 0);
        break;
    default:
        break;
    }

    // 0x80111374: does the cursor item take input this frame?
    if ((mem_u16(item + IT_FLAGS) & 0x1) == 0 && mem_u8(item + IT_FORCE) != 255)
        return;
    if (mem_s16(scr + SCR_BUSY_A) != 0)
        return;
    if (mem_s16(scr + SCR_BUSY_B) != 0)
        return;
    w32(A_106518, -1);
    next = -1;
    if (mem_s32(A_158344) != 0) {
        ovlc_80110254();
        next = mem_s16(A_SCREEN);  // 0x801113F0
    } else {
        if (ovlc_80110504(item) == 0)
            return;
        if ((mem_u16(item + IT_FLAGS) & 0x90) == 0x10)
            next = mem_s16(A_SCREEN);
    }
    if (next >= 0)
        goto L2044;

    // 0x80111400: value input on items with a range.
    if (mem_s16(item + IT_LOCK) == 0 && (mem_u16(item + IT_FLAGS) & 0xFF00) != 0) {
        const s8 old = mem_s8(item + IT_VALUE);
        const u32 type = mem_u8(mem_u32(item + IT_TEMPLATE) + TPL_TYPE) & 0xF;
        u32 pad;
        switch (type - 2) {  // jump table 0x80154818 (22 entries, type - 2)
        case 0:  // type 2, 0x80111488: L | C-up -1, R | C-down +1 (while +98 is 0)
            if (mem_u16(item + IT_W98) != 0)
                break;
            pad = mem_u16(A_PAD_REPEAT);
            if (pad & 0x28)
                mem_w8(item + IT_VALUE, (u8)(mem_u8(item + IT_VALUE) - 1));
            else if (pad & 0x14)
                mem_w8(item + IT_VALUE, (u8)(mem_u8(item + IT_VALUE) + 1));
            break;
        case 6:  // type 8, 0x80111450: as types 3 / 4 when 0x80140590() >= 0
            if (ovlc_80140590() < 0)
                break;
            // fall through
        case 1:
        case 2:  // types 3 / 4, 0x80111460: D-right +1, D-left -1
            pad = mem_u16(A_PAD_REPEAT);
            if (pad & 0x100)
                mem_w8(item + IT_VALUE, (u8)(mem_u8(item + IT_VALUE) + 1));
            else if (pad & 0x200)
                mem_w8(item + IT_VALUE, (u8)(mem_u8(item + IT_VALUE) - 1));
            break;
        case 3:  // type 5, 0x80111544: D-down -1, D-up +1 (while +116 is 0)
            if (mem_s16(item + IT_W116) != 0)
                break;
            pad = mem_u16(A_PAD_REPEAT);
            if (pad & 0x400)
                mem_w8(item + IT_VALUE, (u8)(mem_u8(item + IT_VALUE) - 1));
            else if (pad & 0x800)
                mem_w8(item + IT_VALUE, (u8)(mem_u8(item + IT_VALUE) + 1));
            break;
        case 4: {  // type 6, 0x801114B4: D-left -1 wrapping below 0 to the maximum, D-right +1 wrapping above it to 0
            pad = mem_u16(A_PAD_REPEAT);
            if (pad & 0x200) {
                const u8 nv = (u8)(mem_u8(item + IT_VALUE) - 1);
                mem_w8(item + IT_VALUE, nv);
                if ((s8)nv < 0)
                    mem_w8(item + IT_VALUE, (u8)((mem_u16(item + IT_FLAGS) >> 8) & 0xF));
            } else if (pad & 0x100) {
                const u8 nv = (u8)(mem_u8(item + IT_VALUE) + 1);
                const u32 max = (mem_u16(item + IT_FLAGS) >> 8) & 0xF;
                mem_w8(item + IT_VALUE, nv);
                if (max < (u32)(s32)(s8)nv)  // sltu on the sign-extended value
                    mem_w8(item + IT_VALUE, 0);
            }
            break;
        }
        case 21:  // type 23, 0x8011152C: unreachable (the type is masked to 4 bits)
            mem_w16(item + IT_W116, (u16)ovlc_801106C4(mem_s16(item + IT_W116), mem_u16(item + IT_W96),
                                                       mem_u16(item + IT_W98)));
            break;
        default:  // 0x80111584
            break;
        }
        // 0x80111584
        const s8 nv = mem_s8(item + IT_VALUE);
        if (old != nv) {
            const u32 f = mem_u16(item + IT_FLAGS);
            if ((f & 0xFF00) == 0xF000) {
                mem_w8(item + IT_SHOWN, (u8)nv);
            } else {
                const s32 max = (s32)((f >> 8) & 0xF);
                const s32 min = (s32)(f >> 12);
                if (max < nv)
                    mem_w8(item + IT_SHOWN, (u8)min);
                else if (nv < min)
                    mem_w8(item + IT_SHOWN, (u8)max);
                else
                    mem_w8(item + IT_SHOWN, (u8)nv);
            }
            next = mem_s16(A_SCREEN);  // 0x801115D8
            w32(A_MENU_SFX, 1028);
        }
    }
    if (next >= 0)  // 0x801115EC
        goto L2044;

    // 0x801115F4: the screen's handler (jump table 0x80154870, screens 0-40; unlisted screens have none).
    switch ((u32)(s32)mem_s16(A_SCREEN)) {
    case 0: {  // 0x80111740: title screen timeout: after 900 frames, step 107 with exit code -10 / -6 (guess: the demo)
        v = mem_s32(A_TITLE_TIMER);
        if (v < 0)
            break;
        w32(A_TITLE_TIMER, v + 1);
        text_item_add(15, 240, 200, 0, 3073);
        if (mem_s32(A_TITLE_TIMER) < 900)
            break;
        const u8 c = mem_u8(A_457AA);
        if (c & 1) {
            v = -10;
        } else {
            mem_w8(A_457AA, (u8)ovla_800EF478(c));
            v = -6;
        }
        w32(A_PROMPT_PARAM, v);
        const u8 c2 = mem_u8(A_457AA);
        w32(A_STEP, 107);
        mem_w16(A_EXIT_ARG, 0);
        w32(A_TITLE_TIMER, -1);
        mem_w8(A_457AA, (u8)(c2 + 1));
        return;
    }
    case 2:
    case 3:
    case 4: {  // 0x8011161C: L / D-left and R / D-right cycle screens 2-4 (slide byte 0x800A9461, sound 1034)
        const u32 pad = mem_u16(A_PAD_REPEAT);
        if (pad & 0x220) {
            const s32 cur = mem_s16(A_SCREEN);
            u32 t = A_SCREEN_PREV;
            for (s32 i = 2; i < 5; i++, t += 4) {
                if (i != cur)
                    continue;
                next = mem_s32(t);
                mem_w8(A_A3E31, 1);
                w32(A_MENU_SFX, 1034);
                mem_w16(screen_rec(next) + SCR_CURSOR, 0);
                mem_w8(A_A9461, (u8)(next + 1));
            }
        } else if (pad & 0x110) {
            const s32 cur = mem_s16(A_SCREEN);
            u32 t = A_SCREEN_NEXT;
            for (s32 i = 2; i < 5; i++, t += 4) {
                if (i != cur)
                    continue;
                next = mem_s32(t);
                mem_w8(A_A3E31, 1);
                w32(A_MENU_SFX, 1034);
                mem_w16(screen_rec(next) + SCR_CURSOR, 0);
                mem_w8(A_A9461, (u8)(next - 2));
            }
        }
        break;
    }
    case 6:  // 0x80111834
        ovlc_8012DD2C(6, 0);
        break;
    case 8:  // 0x80111848
        if (mem_s16(scr + SCR_CURSOR) < 4)
            next = ovlc_8012E4D0();
        break;
    case 10:  // 0x80111A94
        if (mem_s16(A_A9596) != 0 || mem_s16(A_A9598) != 0)
            goto L1B10;
        next = ovlc_801320B0(mem_u16(A_PAD_REPEAT));
        break;
    case 13: {  // 0x80111D10
        res_acquire(77, 0);
        res_acquire(76, 0);
        res_acquire(17811, 0);
        const u32 arg = mem_u16(scr + SCR_ARG);
        if (arg & 2) {
            // a grid cursor in item 8 +97 (u8), rows of 8 (4 with +10 bit 0x1), clamped to item 8 +116 .. +118
            s32 c = mem_u8(mem_u32(scr + SCR_ITEMS) + 1185);
            const s32 row = (arg & 1) ? 4 : 8;
            const u32 pad = mem_u16(A_PAD_REPEAT);
            if (pad & 0x800) {
                c -= 1;
                next = 13;
            } else if (pad & 0x400) {
                c += 1;
                next = 13;
            } else if (pad & 0x8) {
                c -= row;
                next = 13;
            } else if (pad & 0x4) {
                c += row;
                next = 13;
            }
            const u32 items = mem_u32(scr + SCR_ITEMS);  // 0x80111DA8
            const s32 lo = mem_s16(items + 1204);
            if (!(lo < c)) {
                c = lo;
            } else {
                const s32 hi = mem_s16(items + 1206);
                if (!(c < hi))
                    c = hi;
            }
            const u32 w = mem_u16(items + 1184);  // 0x80111DD0
            if ((s32)(w & 0xFF) == c)
                break;
            mem_w16(items + 1184, (u16)(w & 0xFF00));
            const u32 items2 = mem_u32(scr + SCR_ITEMS);
            const u32 w2 = mem_u16(items2 + 1184);
            w32(A_MENU_SFX, 1028);
            mem_w16(items2 + 1184, (u16)(w2 | (u32)c));
            break;
        }
        next = ovlc_8013CC1C();  // 0x80111E04: 512 or -1
        if ((u32)(mem_u16(scr + SCR_CURSOR) - 6) < 2) {
            if (next >= 0) {
                ovlc_8013CDC0(7);  // 0x80111E70
                next = 13;
            } else {
                next = ovlc_8013D5A0(mem_u16(A_PAD_REPEAT));
                const s32 s0 = mem_s16(mem_u32(scr + SCR_ITEMS) + 1204);
                if ((s0 & -2) != 0)
                    text_item_add_b((u32)(s0 | 0x7900), 0, 41, 0, 1);
            }
        }
        break;
    }
    case 14:  // 0x80111E80
        next = ovlc_8013DAB4();
        break;
    case 15:  // 0x80111AC8
        next = ovlc_8013A8B0();
        break;
    case 17:  // 0x80111BD4
        goto L1BD4;
    case 18:  // 0x80111720
        next = ovlc_8013F584();
        break;
    case 19:  // 0x80111BB8
        if (mem_u16(scr + SCR_ARG) != 0) {
            next = ovlc_80133170();
            break;
        }
    L1BD4:  // a 1060 item with +98 set: 0x80133668(item) != 0 stays on the screen
        if (mem_s16(mem_u32(item + IT_TEMPLATE) + TPL_ID) != 1060)
            break;
        if (mem_u16(item + IT_W98) == 0)
            break;
        if (ovlc_80133668(item) == 0)
            break;
        goto L1B10;
    case 20:  // 0x80111CF0
        next = ovlc_801343D4();
        break;
    case 21:  // 0x80111730
        next = ovlc_8013F450();
        break;
    case 24: {  // 0x801117F0: the cursor item's value counts down to 0 (sound 1055 while above 0)
        const u8 nv = (u8)(mem_u8(item + IT_VALUE) - 1);
        mem_w8(item + IT_VALUE, nv);
        if ((s8)nv <= 0)
            mem_w8(item + IT_VALUE, 0);
        else
            w32(A_MENU_SFX, 1055);
        break;
    }
    case 25:  // 0x80111C0C
        if (mem_u16(scr + SCR_ARG) == 0) {  // first frame: step 105 (match type bit 0x08000000) or 93
            w32(A_STEP, (g_match_type & match_type::Headless) ? 105 : 93);
            next = 25;
            w32(A_PROMPT_ANSWER, 0);
            mem_w16(scr + SCR_ARG, 1);
        } else {
            if (ovlc_80118064() != 0)
                next = 25;
            else if (mem_s16(scr + SCR_CURSOR) != 0)
                ovlc_8012DD2C(25, 0);
            if (mem_s8(A_GAME_MODE) == 8)  // Championship
                ovla_800EF258();
        }
        break;
    case 26:
    case 27:  // 0x80111868: the wrestler / attire picker with model previews (guess, from the callees)
        if (mem_s16(scr + SCR_CURSOR) == 9 && (mem_u16(item + IT_W96) & 0x80)) {
            next = ovlc_80137B34(mem_s16(A_SCREEN));
            break;
        }
        if (mem_s32(A_15B80C) == 2)  // 0x8011189C
            text_item_add(0xF35E, 338, 120, 48, 3072);
        {
            const u32 cur = mem_u16(scr + SCR_CURSOR);
            if ((u32)(cur - 10) < 2) {  // cursor 10 / 11: 0x8010958C(-1 / +1)
                const s32 dir = (((s16)cur == 10) ? -1 : 0) | 1;
                w32(A_147F20, 1);
                const s32 r = ovlc_8010958C(dir);
                w32(A_A959C, (s32)(A_A9990 + (u32)((s32)mem_s16(A_A9586) * 56)));
                const s32 c = mem_s16(scr + SCR_CURSOR);
                const u32 items = mem_u32(scr + SCR_ITEMS);
                next = r;
                mem_w16(A_ENTER_HOOKS, 1);
                w32(A_MENU_SFX, 1031);
                w32(A_1064B0 + 0, -1);
                w32(A_1064B0 + 4, -1);
                item = items + (u32)(c * (s32)ITEM_SIZE);
                break;
            }
        }
        // 0x80111974
        if ((mem_s32(A_15B80C) & 0x80) == 0 && (mem_u16(A_PAD_PRESSED) & 0x3) != 0) {
            // C-right / C-left: next / previous attire of the item's roster word
            const s16 before = mem_s16(A_ATTIRE);
            const s32 dir = (mem_u16(A_PAD_PRESSED) & 0x1) ? 1 : -1;
            mem_w16(A_ATTIRE, (u16)ovlc_8010A960(mem_u16(item + IT_W98), before, dir));
            if (before != mem_s16(A_ATTIRE)) {
                w32(A_1581AC, 0);
                w32(A_MENU_SFX, 1025);
            }
            goto L1B10;
        }
        if (mem_u16(A_PAD_PRESSED) & 0x8) {  // 0x801119F4: C-up (not in mode 12)
            if (ovlc_801091F0() == 12)
                break;
            next = ovlc_8010A9E8();
            w32(A_MENU_SFX, 1034);
            w32(A_1064B0 + (u32)(mem_s32(A_104CE8) << 2), -1);
        } else if (mem_u16(A_PAD_REPEAT) & 0x20) {  // L: cursor 10
            next = mem_s16(A_SCREEN);
            mem_w16(scr + SCR_CURSOR, 10);
        } else if (mem_u16(A_PAD_REPEAT) & 0x10) {  // R: cursor 11
            next = mem_s16(A_SCREEN);
            mem_w16(scr + SCR_CURSOR, 11);
        }
        break;
    case 28:  // 0x80111CD0
        if (mem_s16(scr + SCR_CURSOR) == 5)
            next = ovlc_801404D8();
        break;
    case 29:  // 0x80111CA0: first frame: step 93 with answer -2
        if (mem_u16(scr + SCR_ARG) != 0)
            break;
        next = 29;
        w32(A_STEP, 93);
        w32(A_PROMPT_ANSWER, -2);
        mem_w16(scr + SCR_ARG, 1);
        break;
    case 30:  // 0x80111D00
        next = ovlc_8013F8C4();
        break;
    case 31: {  // 0x80111AD8: L | C-left -1, R | C-right +1 through 0x80140950 (while item 7 +98 is 0)
        if (mem_u16(mem_u32(scr + SCR_ITEMS) + 1050) != 0)
            break;
        const u32 pad = mem_u16(A_PAD_REPEAT);
        s32 dir = -1;
        if ((pad & 0x22) == 0) {
            dir = 1;
            if ((pad & 0x11) == 0)
                break;
        }
        ovlc_80140950(dir);
        goto L1B10;
    }
    case 32:  // 0x80111B1C
        if ((mem_s16(mem_u32(item + IT_TEMPLATE) + TPL_ID) == 1060 && mem_u16(item + IT_W98) != 0) ||
            mem_u16(mem_u32(scr + SCR_ITEMS) + 1186) != 0)
            next = ovlc_8014175C();
        break;
    case 34:  // 0x80111B5C
        edit_move_name(-1, -1);
        next = ovlc_80143EA0();
        break;
    case 35:  // 0x80111B78: not on cursors 18-20
        if (!((u32)(mem_u16(scr + SCR_CURSOR) - 18) < 3))
            next = ovlc_8014434C();
        break;
    case 36:  // 0x80111B9C
        edit_move_name(-1, -1);
        next = ovlc_80144E74();
        break;
    case 40:  // 0x8011181C: start transition step = the screen's +10 word
        v = mem_u16(scr + SCR_ARG);
        w32(A_STEP_TIMER, 0);
        w32(A_STEP, v);
        return;
    default:  // 0x80111E8C
        break;
    }
    goto L1E8C;

L1B10:  // stay on (re-enter) the current screen
    next = mem_s16(A_SCREEN);

L1E8C:
    if (next >= 0)
        goto L2044;
    next = ovlc_80110C20(scr, item);  // the confirm action
    if (next >= 0) {
        const s32 cur = mem_s16(A_SCREEN);
        if (next != cur && mem_s16(A_ENTER_HOOKS) != 0) {
            if (next == 23) {
                sfx = 1026;
                goto L20D4;
            }
            if (next < 24) {
                if (next == 8) {
                    sfx = 1026;
                    goto L20D4;
                }
            } else if (next < 28 && !(next < 25)) {
                if (next == 25) {
                    ovlc_80135534(1);
                    sfx = 1026;
                    goto L20D4;
                }
                if (!((u32)(u16)(cur - 26) < 2)) {  // 26 / 27, unless already on 26 / 27
                    ovlc_80110FD0(next, 1);
                    sfx = 1026;
                    goto L20D4;
                }
            }
        }
        goto L2044;  // 0x80111F38 (next >= 0)
    }
    {  // 0x80111F40: no action: move the cursor
        const s16 cur = mem_s16(A_SCREEN);
        s32 c;
        if (cur < 28 && !(cur < 26))
            c = ovlc_8010BF54(scr, mem_u16(A_PAD_REPEAT));
        else
            c = ovlc_8010BE34(scr, mem_u16(A_PAD_REPEAT));
        if (mem_s16(scr + SCR_CURSOR) == c)
            goto L2044;
        const s16 s = mem_s16(A_SCREEN);
        bool play = true;
        s32 id = 1025;
        if (s == 21) {
            if (mem_s8(A_158168) == 0)
                play = false;
        } else if (s < 21) {
            id = 1025;
        } else if (s >= 28) {
            id = 1025;
        } else if (s < 26) {
            id = 1025;
        } else {
            id = 1030;  // 26 / 27
        }
        if (play)
            sfx_play(id);
        const u32 items = mem_u32(scr + SCR_ITEMS);  // 0x80111FE8
        mem_w16(scr + SCR_CURSOR, (u16)c);
        item2 = items + (u32)(c * (s32)ITEM_SIZE);
        const u32 tpl = mem_u32(item2 + IT_TEMPLATE);
        if ((mem_u16(tpl + TPL_FLAGS) & 0x700) != 0)
            goto L2044;
        if (mem_s16(tpl + TPL_ID) == 1060 && mem_u16(item2 + IT_W98) != 0)
            goto L2044;
        ovlc_8012D2A0(item2, 6, 144, 96);
    }

L2044:
    if (next == 512) {  // 0x8011204C
        next = -1;
        if (mem_s16(A_15832C) > 0) {
            next = ovlc_8010B66C(scr);
            const s16 cur = mem_s16(A_SCREEN);
            if (cur == 25) {
                if (next != 25) {
                    sfx = 1027;
                    goto L20D4;
                }
            } else if (cur < 26) {
                if (cur == 8 && mem_u16(scr + SCR_ARG) != 0 && next != 25) {
                    sfx = 1027;
                    goto L20D4;
                }
            } else if (cur < 28) {
                if (!((u32)(next - 26) < 2)) {
                    sfx = 1027;
                    goto L20D4;
                }
            }
            scr = screen_rec(mem_s16(A_SCREEN));  // 0x801120F4
            item = screen_item(scr);
        }
    }

    // 0x80112134
    if (next >= 0 && next != mem_s16(A_SCREEN)) {
        const u32 nscr = screen_rec(next);  // a1
        if (mem_s16(A_ENTER_HOOKS) != 0) {
            switch ((u32)(next - 2)) {  // jump table 0x80154918 (41 entries, screens 2-42)
            case 0:  // screen 2, 0x80112198
                ovlc_8012D2EC(2);
                mem_w16(A_15832C, 0);
                break;
            case 1:  // screen 3, 0x801121A0
                ovlc_8012D2EC(3);
                mem_w16(A_15832C, 0);
                break;
            case 2:  // screen 4, 0x801121A8
                ovlc_8012D2EC(4);
                mem_w16(A_15832C, 0);
                break;
            case 3:  // screen 5, 0x801121D0 (clears the current screen's +10)
                ovlc_8012D614();
                mem_w16(scr + SCR_ARG, 0);
                w32(A_106470, 0);
                break;
            case 5:  // screen 7, 0x801121C0
                ovlc_8012D720();
                break;
            case 12:  // screen 14, 0x801121E8
                ovlc_8013DA18();
                break;
            case 15: {  // screen 17, 0x8011220C
                ovlc_80132EB4();
                const u8 b = mem_u8(A_A946C);
                w32(A_158340, b);
                if (b == 0)
                    main_80003714(1);
                else
                    main_80003714(0);
                break;
            }
            case 18:  // screen 20, 0x80112290
                ovlc_8013437C();
                break;
            case 19:  // screen 21, 0x80112280
                ovlc_80133DF8();
                break;
            case 20:  // screen 22, 0x801122D4
                ovlc_80133CD8();
                break;
            case 23:  // screen 25, 0x801122C0
                ovlc_80135534(1);
                w32(A_PROMPT_PARAM, 0);
                break;
            case 24:
            case 25:  // screens 26 / 27, 0x801121F8
                ovlc_80110FD0(next, 0);
                break;
            case 31:  // screen 33, 0x801122A0
                ovlc_8014227C();
                break;
            case 32:  // screen 34, 0x801122B0
                ovlc_80143390();
                break;
            case 35: {  // screen 37, 0x80112248: its item 3 flags: | 1 when 0x800BD5AA is 0, else & 0xFFF0
                const u32 items = mem_u32(nscr + SCR_ITEMS);
                if (mem_s16(A_BD5AA) == 0)
                    mem_w16(items + 482, (u16)(mem_u16(items + 482) | 0x1));
                else
                    mem_w16(items + 482, (u16)(mem_u16(items + 482) & 0xFFF0));
                break;
            }
            case 40:  // screen 42, 0x801122E4
                mem_w16(A_15B694, 0);
                break;
            default:  // 0x801122EC
                break;
            }
        }
        mem_w16(A_SCREEN, (u16)next);  // 0x801122EC
        goto L28C4;
    }

    // 0x801122F8: the same screen: per-frame work (jump table 0x801549C0, screens 10-42)
    item2 = screen_item(scr);  // s3: re-read; differs from s2 after a cursor move or on screens 26 / 27
    switch ((u32)(s32)(s16)(mem_u16(A_SCREEN) - 10)) {
    case 0: {  // screen 10, 0x801126D0
        const s32 mode = mem_s32(A_A10F8);
        if (mode == 0) {
            const u32 c = mem_u16(scr + SCR_CURSOR);
            if ((u32)(c - 1) < 8) {  // cursors 1-8: item 0 value 0
                mem_w8(mem_u32(scr + SCR_ITEMS) + IT_VALUE, 0);
            } else if ((u32)(c - 9) < 8) {  // cursors 9-16: item 0 value 5 (9 entrants) or 6
                mem_w8(mem_u32(scr + SCR_ITEMS) + IT_VALUE, (mem_s16(A_ENTRANT_COUNT_958A) == 9) ? 5 : 6);
            }
            ovlc_80109928(mem_s8(mem_u32(scr + SCR_ITEMS) + IT_VALUE));
        } else if (mode == 1) {
            ovlc_801099A4();
        }
        // 0x80112754: item 1 flags low nibble set and a card index: text 0x2200 | index
        if ((mem_u16(mem_u32(scr + SCR_ITEMS) + 210) & 0xF) == 0)
            break;
        const s32 card = mem_s32(A_CARD_INDEX);
        if (card < 0)
            break;
        text_item_add_b((u32)(card | 0x2200), 0, 36, 0, 1);
        break;
    }
    case 6:  // screen 16, 0x8011278C
        res_acquire(81, 0);
        res_acquire(80, 0);
        res_acquire(82, 0);
        break;
    case 7: {  // screen 17, 0x801127B8
        const u32 p = mem_u32(A_105A18);
        if (p != 0) {
            heap_free(p);
            w32(A_105A18, 0);
        }
        break;
    }
    case 9:  // screen 19, 0x801127DC: main_80003714(item 0 +78 == 0)
        if (mem_s8(mem_u32(scr + SCR_ITEMS) + IT_SHOWN) == 0)
            main_80003714(1);
        else
            main_80003714(0);
        break;
    case 13:  // screen 23, 0x8011283C
        ovla_800EF258();
        break;
    case 16:
    case 17: {  // screens 26 / 27, 0x80112344: the preview models of the roster item(s)
        if (mem_s16(mem_u32(item + IT_TEMPLATE) + TPL_ID) != 1055) {
            v = -2;
            set_1064b0(v);  // 0x8011250C
            w32(A_1056E0, v);
        } else {
            s32 changed = 0;  // a0
            s32 slot;
            if (mem_u32(A_CATEGORY) & 0x2)  // tag
                slot = mem_s32(A_BD948) - mem_s32(A_15B9E4);
            else
                slot = (mem_s32(A_15B80C) == 0x82) ? 1 : 0;
            if (mem_s32(A_104CE8) != slot) {
                w32(A_104CE8, slot);
                changed = -1;
            }
            if (item != item2 && mem_s16(mem_u32(item2 + IT_TEMPLATE) + TPL_ID) == 1055) {  // 0x801123B8
                const s32 a = ovlc_8010A908(mem_u16(item + IT_W98));
                if (a >= 0)
                    mem_w16(item + IT_W96, (u16)((mem_u16(item + IT_W96) & 0xFFFC) | (u32)a));
                mem_w16(A_ATTIRE, (u16)ovlc_8010A908(mem_u16(item2 + IT_W98)));  // 0x801123F0
                const u32 w = mem_u16(item2 + IT_W96) & 0xFFFC;
                mem_w16(item2 + IT_W96, (u16)w);
                const u32 at = mem_u16(A_ATTIRE);
                changed = -1;
                w32(A_1581AC, 0);
                mem_w16(item2 + IT_W96, (u16)(w | at));
            } else {  // 0x8011242C
                if (mem_s16(A_ATTIRE) >= 0) {
                    const u32 w = mem_u16(item + IT_W96) & 0xFFFC;
                    mem_w16(item + IT_W96, (u16)w);
                    mem_w16(item + IT_W96, (u16)(w | (mem_u16(A_ATTIRE) & 0x3)));
                }
                w32(A_1581AC, mem_s32(A_1581AC) + 1);
                if (changed == 0)
                    changed = 1;
            }
            v = (changed > 0) ? -2 : -1;  // 0x80112478
            w32(A_1056E0, v);
            w32(A_1064B0 + (u32)(mem_s32(A_104CE8) << 2), v);
            {
                const s16 c = mem_s16(scr + SCR_CURSOR);
                if (c < 9)
                    mem_w16(A_A9584, (u16)c);
            }
            {
                const u32 roster = mem_u16(item + IT_W98);  // 0x801124CC
                if ((roster & 0xF000) == 0) {
                    const s32 fl = (s16)(mem_u16(A_ATTIRE) | 0x1F00);
                    w32(A_1581AC, ovlc_8010B254(0, (s32)roster, fl, mem_s32(A_1581AC)));
                }
            }
        }
        // 0x80112534
        mem_w16(mem_u32(A_15B1C4) + 0x528, (u16)(mem_s32(A_BD948) | 0x8200));
        break;
    }
    case 19:  // screen 29, 0x8011280C: text 0x2280 while no step runs
        if (mem_s32(A_STEP) != 0)
            break;
        text_item_add_b(8832, 0, 200, 0, 4);
        break;
    case 21:  // screen 31, 0x801125A4: preview slot 0 (+10's roster entry); slot 1 (entry 0x800BD948 - 1) if item 7 +98
        set_1064b0(-15);
        w32(A_1056E0, -15);
        w32(A_1581AC, 6);
        ovlc_8010B428(0, mem_u16(scr + SCR_ARG), 0, 6);
        if (mem_u16(mem_u32(scr + SCR_ITEMS) + 1050) != 0) {
            ovlc_8010B428(1, mem_s32(A_BD948) - 1, 0, 6);
            w32(A_104CE8, 2);
        } else {
            w32(A_104CE8, 0);
        }
        break;
    case 22:  // screen 32, 0x80112550: preview slot 0 (+10's roster entry)
        set_1064b0(-15);
        w32(A_1056E0, -15);
        w32(A_1581AC, 6);
        ovlc_8010B428(0, mem_u16(scr + SCR_ARG), 0, 6);
        break;
    case 23: {  // screen 33, 0x80112634: preview word -20 - (cursor item +97) for cursors < 11, else -15
        const s16 c = mem_s16(scr + SCR_CURSOR);
        w32(A_1581AC, 6);
        if (c < 11)
            v = -20 - (s32)mem_u8(mem_u32(scr + SCR_ITEMS) + (u32)(c * (s32)ITEM_SIZE) + IT_B97);
        else
            v = -15;
        w32(A_1056E0, v);
        const s32 p = mem_s32(A_1056E0);
        set_1064b0(p);
        ovlc_8010B428(0, mem_u16(scr + SCR_ARG), (p == -25) ? 0xF8 : 0, 6);
        break;
    }
    case 32:  // screen 42, 0x8011284C: leave the menus (step 1): save the options, then 0x80132628
        set_1064b0(-1);
        w32(A_STEP, 1);
        if (ovlc_801091F0() != 7)
            ovlc_80136CC8(0);
        save_options_store();
        if (ovlc_801091F0() != 3)
            ovlc_80132628();
        w32(A_STEP_TIMER, 0);
        ovlc_8011290C();
        break;
    default:  // 0x801128C4
        break;
    }

L28C4:
    v = mem_s32(A_MENU_SFX);
    if (v >= 0)
        sfx_play((s16)v);
    w32(A_MENU_SFX, -1);
    return;

L20D4:  // start transition step 113 into screen `next` with sound `sfx` (no end-of-frame sound)
    mem_w16(A_MENU_ID, (u16)next);
    w32(A_STEP, 113);
    sfx_play(sfx);
}

} // namespace nm
