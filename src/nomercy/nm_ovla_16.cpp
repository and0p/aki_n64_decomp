// ovl_a 0x800EA774-0x800EBB68 (shared menu / mode code, first overlay slot): the menu transition-step machine (fades,
// prompts and exits between menu screens, run by the ovl_c menu loop 0x80111158 while step 0x800A872C is non-zero) and
// two in-place array shuffles. Static port from the asm (ovl_c IDA build), not yet run against a recording.
#include "nm_ovla_16.h"
#include "nm_main_attires.h"
#include "nm_main_hands_sfx.h"
#include "nm_main_text_objects.h"

namespace nm {

namespace {

enum : u32 {
    // main segment
    A_EXIT = 0x800457A0,          // s32: non-zero makes the menu loop 0x80111158 return (an exit code; -1 .. -9 here)
    A_SCREEN = 0x800457A4,        // s16: the current menu screen (index into 0x80158360, 0x138-byte records)
    A_EXIT_ARG = 0x800457A6,      // s16: argument passed with the exit (42, 23, 15, 0, ...)
    A_GAME_PAD = 0x80097F14,      // u32: pointer; u16 +16 bit 0x8 tested in step 1 (meaning not known)
    A_STEP_TIMER = 0x8009ED18,    // s32: frames in the current step (the menu loop adds 1 before each call)
    A_CURSOR = 0x800A10D4,        // s32: list cursor used by steps 89-107 (also returned as an exit code by step 107)
    A_RESULT_CAUSE = 0x800A10EC,  // u32: the match's last-fall cause word (cleared by step 35)
    A_CARD_INDEX = 0x800A1114,    // s32: index into the 8-byte table 0x800A84F8 (step 48)
    A_A3E31 = 0x800A3E31,         // s8: written by steps 113 / 116 (with 0x800A9461)
    A_CARD_TABLE = 0x800A84F8,    // 8-byte records; bytes +6 / +7 copied to 0x800A958E / 0x800A9590 (step 48)
    A_STEP = 0x800A872C,          // s32: the transition step (this function's argument); 0 = none
    A_MATCH_CODE = 0x800A8730,    // s16: match-kind code from ovla_800EA5F0 (step 1)
    A_MENU_RESULT = 0x800A93C4,   // s32: per-step result / phase word (menu choice, list length, ...)
    A_FLOW_FLAGS = 0x800A9418,    // s32: flow flags (-2 = return from the prompt, bit 0x1 / 0x2 / 0x8 in steps 47-52)
    A_A9460 = 0x800A9460,         // u8 / s8: passed on with the exit of the reset path, steps 113 / 116
    A_A9461 = 0x800A9461,         // s8
    A_GAME_MODE = 0x800A9578,     // s8: game mode (match_rules.md: 2 Pay Per View, 8 Championship, ...)
    A_A958E = 0x800A958E,         // s16
    A_A9590 = 0x800A9590,         // s16
    A_FONT_ID = 0x800BD5A0,       // u8: font_load's argument in step 114
    // ovl_a bss / data
    A_F295C = 0x800F295C,         // s32: set to 160 while Z (0x2000) is held in step 91; the menu loop counts it down by 16
    A_104BF0 = 0x80104BF0,        // s32: set to 1 when step 70 ends
    A_104BF4 = 0x80104BF4,        // s32: step 80's ovla_800E543C(0) result (3 / 4 / 10 / 11 take the prompt path)
    A_104BF8 = 0x80104BF8,        // s32
    A_SFX = 0x80104C00,           // s32: sound to play when the step returns (-1 = none); cleared every call
    A_PROMPT = 0x80104C04,        // s32: 1 while a prompt (ovla_800E8A14) is shown; cleared every call
    A_104C08 = 0x80104C08,        // a record passed to ovlc_80145FC4 / ovlc_80130B38 (steps 47 / 50)
    A_104CD0 = 0x80104CD0,        // s32
    A_FADE = 0x801056D0,          // s32: screen fade level (0 clear; +-255 full; ovla_800E87E0 moves it)
    A_1056E0 = 0x801056E0,        // s32: set with the four words 0x801064B0-BC
    A_105814 = 0x80105814,        // s32
    A_106260 = 0x80106260,        // s32
    A_106438 = 0x80106438,        // s32[4]: 0x80106438-44, set to -1 by steps 97 / 98
    A_106450 = 0x80106450,        // s32[4]: 0x80106450-5C, cleared by steps 93 / 96
    A_1064B0 = 0x801064B0,        // s32[4]: 0x801064B0-BC (ovla_800E9CA0 / 800E9D48 set them too, to -13 / -7)
    A_106610 = 0x80106610,        // s32: 0 when flow flag 0x1 is set, else 1 (step 47)
    A_PAD_HELD = 0x8010663C,      // u16: menu pad buttons held (0x2000 Z)
    A_PAD_PRESSED = 0x8010663E,   // u16: pressed this frame (0xD002 = A | B | Start | C-left; 0xF000 = A | B | Z | Start)
    A_PAD_REPEAT = 0x80106640,    // u16: auto-repeat (0x800 up, 0x400 down)
    A_LIST_IDS = 0x80106678,      // u32: pointer to a u16 list indexed by the cursor (step 89, ovla_800E9C50)
    // ovl_c bss
    A_MENU_ID = 0x801581C0,       // s16: menu id read by steps 79 / 113-116 (23, 25-27, 29, 15 tested)
    A_1581E8 = 0x801581E8,        // s8
    A_15832C = 0x8015832C,        // s16: counted down (to 0) by step 92
    A_1595B2 = 0x801595B2,        // u16
    A_MENU_SFX = 0x8015B9E0,      // s32: sound the menu loop plays and resets to -1; step 114 cancels it
};

inline void w32(u32 a, s32 v) { mem_w32(a, (u32)v); }

// The function's shared tails.
inline void set_step(s32 next) { // 0x800EB458: STEP = next; TIMER = 0
    w32(A_STEP, next);
    w32(A_STEP_TIMER, 0);
}
inline void end_steps() { // 0x800EB590: STEP = 0; TIMER = 0
    w32(A_STEP, 0);
    w32(A_STEP_TIMER, 0);
}
inline void next_step() { // 0x800EB938: TIMER = 0; STEP += 1
    const s32 s = mem_s32(A_STEP);
    w32(A_STEP_TIMER, 0);
    w32(A_STEP, s + 1);
}
inline void set_1064b0(s32 v) { // the four words 0x801064BC..B0 (stored BC first) and 0x801056E0
    w32(A_1064B0 + 12, v);
    w32(A_1064B0 + 8, v);
    w32(A_1064B0 + 4, v);
    w32(A_1064B0 + 0, v);
    w32(A_1056E0, v);
}
inline void clear_106450() {
    w32(A_106450 + 0, 0);
    w32(A_106450 + 4, 0);
    w32(A_106450 + 8, 0);
    w32(A_106450 + 12, 0);
}

} // namespace

// N64 0x800EA774: one frame of the menu transition step `step` (= 0x800A872C; the ovl_c menu loop 0x80111158 adds 1
// to the step timer 0x8009ED18 and calls this while the step is non-zero; it also calls it with 94 directly). Each
// step fades (0x801056D0 through ovla_800E87E0), waits on a timer or a prompt, then moves on: to a named step, to
// step + 1, or to 0 (back to the menu). Some set the exit word 0x800457A0, which makes the menu loop return.
// The timer is clamped to 32767 first; the end-of-step sound 0x80104C00 and the prompt flag 0x80104C04 are cleared,
// and the sound, if a step set one, is played on the way out (sfx_play, s16 id).
// Jump table 0x80103488 (117 entries, step - 1). Steps 2-34, 36-40, 43, 45, 46, 53, 55-61, 64-68, 99, 103, 106, 108,
// 110 and anything outside 1-117 call ovla_800E2CAC and then reset (0x800EB960): exit -1, step 0, fade 255, exit
// argument = (s8)0x800A9460.
//  1     fade to -255 (16/frame); then match code 0x800A8730 = ovla_800EA5F0(), exit -2 (-9 in Championship, game mode
//        8, when bit 0x8 of u16 (*0x80097F14)+16 is clear), exit argument 42. The step is left as it is.
//  35    fade to -255; then exit -4, argument 15, the cause word 0x800A10EC cleared.
//  41/44 ovla_800EF258 each frame; fade to 255; then exit -8, argument 23, result 0.
//  42    phases in 0x800A93C4: 0 fade to -255 then 1; 1 page ovla_800F2860(10) until a prompt answer, then 2;
//        2 ovla_800F2860(10) and fade to -511, then the reset (without ovla_800E2CAC).
//  47-52 a sequence through ovl_c's 0x80145FC4 / 0x8013B24C / 0x80130B38 / 0x80144FE0 (see each case).
//  54/88 fade to 0, then step 0.
//  62/63 63 draws ovla_800DD5A4(2560, 240, 120, 0, 4), sound 1024 on frame 5, waits for a prompt answer, then step 69
//        (and screen 21 at once).
//  69    step 0, screen 21.
//  70-85 steps around ovla_800E543C's choice (80-82) and a prompt (71-79).
//  86/87 fade to -128, then wait for A / B / Start / C-left; 88 fades back.
//  89-92 a list (cursor 0x800A10D4, length 0x800A93C4) moved with up / down, confirmed with A / B / Start / C-left.
//  93-96 ovla_800E9D48 screens; 96 leaves on ovlc_80118064() == 0 with 0x800A93C4 as the next screen (-2: step 35).
//  97/98 sound 1036, fade -256, then page 17 (cursor 0) or 18.
//  100-104 a yes / no style page (ovla_800EA5D0) left with A / B / Z / Start, sound 1044.
//  105/107/109 fade out and exit -5 (argument 42) / the cursor (argument 0) / -3 (argument 0).
//  111/117 fade back toward 0 / out to +-255; 112-116 fades around menu id 0x801581C0 with the bytes 0x800A9460 /
//        0x800A9461 / 0x800A3E31 and the screen 0x800457A4.
// What each numbered step shows on screen is not settled (needs the menus running); the names above are mechanical.
void menu_transition_step(s32 step) {
    if (!(mem_s32(A_STEP_TIMER) < 32767))
        w32(A_STEP_TIMER, 32767);
    ovla_800DD668(mem_s32(A_STEP_TIMER), 400, 40);  // empty stub (returns 0, unused)
    w32(A_SFX, -1);
    w32(A_PROMPT, 0);

    bool reset = false;          // 0x800EB960
    bool reset_default = false;  // 0x800EB958: ovla_800E2CAC, then the reset

    switch (step) {
    case 97:  // 0x800EA7EC
        w32(A_106438 + 0, -1);
        w32(A_106438 + 4, -1);
        w32(A_106438 + 8, -1);
        w32(A_106438 + 12, -1);
        w32(A_FADE, -256);
        w32(A_SFX, 1036);
        set_step(98);
        break;
    case 98: {  // 0x800EA830: text page 18, or 17 with the cursor at 0
        const s32 cur = mem_s32(A_CURSOR);
        w32(A_106438 + 0, -1);
        w32(A_106438 + 4, -1);
        w32(A_106438 + 8, -1);
        w32(A_106438 + 12, -1);
        if (cur != 0)
            ovla_800E883C(18);
        else
            ovla_800E883C(17);
        break;
    }
    case 70: {  // 0x800EA880: fade in from 0 over 16 frames (fade = -8 x timer), sound 1036 on frame 1
        const s32 t = mem_s32(A_STEP_TIMER);
        if (t == 1)
            w32(A_SFX, 1036);
        if (t >= 16) {
            const s32 s = mem_s32(A_STEP);
            w32(A_STEP_TIMER, 0);
            w32(A_104BF0, 1);
            w32(A_STEP, s + 1);
        } else {
            w32(A_FADE, (s32)((u32)(0 - t) << 3));
        }
        break;
    }
    case 71: case 72: case 73: case 74: case 75: case 76: case 77: case 78:  // 0x800EA8DC
        if (ovla_800E8BBC() != 0)
            set_step(79);
        break;
    case 79: {  // 0x800EA8F4
        if (mem_s32(A_FLOW_FLAGS) == -2) {
            w32(A_STEP, 80);
            w32(A_STEP_TIMER, 0);
            w32(A_FLOW_FLAGS, 0);
            break;
        }
        const s32 t = mem_s32(A_STEP_TIMER);
        if (t >= 16) {
            ovla_800E8F74();
            const s16 id = mem_s16(A_MENU_ID);
            w32(A_FADE, 0);
            if (id == 0)
                w32(A_STEP, 0);
            w32(A_STEP_TIMER, 0);
        } else {
            if (t == 1)
                w32(A_SFX, 1044);
            w32(A_FADE, (s32)((u32)t << 3) - 128);  // fade -128 -> 0 over 16 frames
        }
        break;
    }
    case 80: {  // 0x800EA988
        const s32 r = ovla_800E543C(0);
        const s32 flags = mem_s32(A_FLOW_FLAGS);
        w32(A_104BF4, r);
        w32(A_104BF8, 0);
        if (flags != 0)
            ovla_800E511C();
        w32(A_FADE, -128);
        ovla_800E4F80(mem_s32(A_104BF8));
        if (ovla_800E51C8() != 0)
            w32(A_MENU_RESULT, 0);
        else
            w32(A_MENU_RESULT, -1);
        next_step();
        break;
    }
    case 81: {  // 0x800EA9F8
        const s32 r = mem_s32(A_104BF4);
        if (r != 10 && r != 3 && r != 4 && r != 11)
            ovla_800E91D0(0);
        next_step();
        break;
    }
    case 82: {  // 0x800EAA44: choices 3 / 4 / 10 / 11 go to the prompt at 71 with result = choice | 0x100
        const s32 r = mem_s32(A_104BF4);
        if (r == 10 || r == 3 || r == 4 || r == 11) {
            w32(A_STEP, 71);
            w32(A_FLOW_FLAGS, -2);
            w32(A_STEP_TIMER, 0);
            w32(A_CURSOR, 0);
            w32(A_MENU_RESULT, r | 0x100);
        } else {
            ovla_800E947C();
        }
        break;
    }
    case 83:  // 0x800EAAC8
        ovla_800E9788();
        break;
    case 84:  // 0x800EAAD8
        ovla_800E98A0();
        break;
    case 85: {  // 0x800EAAE8: fade -192 -> 0 over 24 frames, then step 0
        const s32 t = mem_s32(A_STEP_TIMER);
        if (t >= 24) {
            w32(A_FADE, 0);
            end_steps();
        } else {
            w32(A_FADE, (s32)((u32)t << 3) - 192);
        }
        break;
    }
    case 1: {  // 0x800EAB18
        if (ovla_800E87E0(-255, 16) != 0)
            break;
        const s16 code = ovla_800EA5F0();
        const s8 mode = mem_s8(A_GAME_MODE);
        mem_w16(A_MATCH_CODE, (u16)code);
        s32 ex = -2;
        if (mode == 8 && (mem_u16(mem_u32(A_GAME_PAD) + 16) & 0x8) == 0)
            ex = -9;
        w32(A_EXIT, ex);
        mem_w16(A_EXIT_ARG, 42);  // 0x800EB990; the step is not cleared
        break;
    }
    case 105:  // 0x800EAB7C
        w32(A_106260, -1);
        if (ovla_800E87E0(-255, 32) == 0) {
            w32(A_EXIT, -5);
            mem_w16(A_EXIT_ARG, 42);
            w32(A_STEP, 0);
        }
        break;
    case 107:  // 0x800EABBC: fade to 255, then exit with the cursor as the code
        if (ovla_800E87E0(255, 32) == 0) {
            const s32 cur = mem_s32(A_CURSOR);
            w32(A_CURSOR, 0);
            mem_w16(A_EXIT_ARG, 0);
            w32(A_STEP, 0);
            w32(A_EXIT, cur);
        }
        break;
    case 35:  // 0x800EABFC
        if (ovla_800E87E0(-255, 16) == 0) {
            w32(A_EXIT, -4);
            mem_w16(A_EXIT_ARG, 15);
            w32(A_RESULT_CAUSE, 0);
        }
        break;
    case 62:  // 0x800EAC30
        set_step(63);
        break;
    case 63:  // 0x800EAC38
        ovla_800DD5A4(2560, 240, 120, 0, 4);
        if (mem_s32(A_STEP_TIMER) == 5)
            sfx_play(1024);
        if (ovla_800E8A14(0) != 0) {
            w32(A_STEP, 69);
            w32(A_STEP_TIMER, 0);  // 0x800EAC9C
            mem_w16(A_SCREEN, 21);
        }
        break;
    case 69:  // 0x800EAC90
        w32(A_STEP, 0);
        w32(A_STEP_TIMER, 0);
        mem_w16(A_SCREEN, 21);
        break;
    case 93:  // 0x800EACB0
        if (mem_s32(A_FLOW_FLAGS) != 0)
            clear_106450();
        ovla_800E9D48(0);
        if (!(mem_s32(A_STEP_TIMER) < 8))
            end_steps();
        break;
    case 94:  // 0x800EAD04
        ovla_800E9D48(0);
        break;
    case 95:  // 0x800EAD14
        ovla_800E9D48(0);
        set_step(96);
        break;
    case 96: {  // 0x800EAD24
        ovla_800E9D48(0);
        if (ovlc_80118064() != 0)
            break;
        const s32 r = mem_s32(A_MENU_RESULT);
        if (r == -2) {
            clear_106450();
            w32(A_STEP, 35);
        } else {
            set_1064b0(-1);
            if (r >= 0)
                mem_w16(A_SCREEN, (u16)r);
            w32(A_STEP, 0);
        }
        w32(A_STEP_TIMER, 0);  // 0x800EADB8
        w32(A_MENU_RESULT, 0);
        break;
    }
    case 89: {  // 0x800EADCC: opens the list
        const s32 r = mem_s32(A_MENU_RESULT);
        set_1064b0(-13);
        w32(A_104CD0, 0);
        w32(A_105814, 0);
        w32(A_STEP, 90);
        w32(A_STEP_TIMER, 0);
        s32 id;
        if (r < 0)
            id = mem_s32(A_CURSOR);
        else
            id = mem_u16(mem_u32(A_LIST_IDS) + (u32)(mem_s32(A_CURSOR) << 1));
        ovla_800E99D0(id);
        ovlc_801409E0(1, 2561, 7);
        ovlc_801409E0(2, 2561, 6);
        w32(A_SFX, 1025);
        break;
    }
    case 90:  // 0x800EAE88
        if (!(mem_s32(A_STEP_TIMER) < 8)) {
            ovla_800E9CA0();
            set_step(91);
        }
        break;
    case 91: {  // 0x800EAEAC: the list; up / down (auto-repeat) move the cursor within [0, length - 1]
        ovla_800E9CA0();
        const s32 len = mem_s32(A_MENU_RESULT);
        const s32 old = mem_s32(A_CURSOR);
        if (len > 0) {
            if ((mem_u16(A_PAD_REPEAT) & 0x800) != 0 && old != 0) {
                w32(A_CURSOR, old - 1);
            } else if ((mem_u16(A_PAD_REPEAT) & 0x400) != 0) {
                // up held at the top falls through to this down test (0x800EAEDC)
                const s32 cur = mem_s32(A_CURSOR);
                if (cur < mem_s32(A_MENU_RESULT) - 1)
                    w32(A_CURSOR, cur + 1);
            }
            const s32 cur = mem_s32(A_CURSOR);
            if (old != cur) {
                ovla_800E9C50(cur);
                w32(A_SFX, 1028);
            }
        }
        if (ovlc_80118064() != 0)
            break;
        if (mem_s32(A_CURSOR) != old)
            break;
        if ((mem_u16(A_PAD_PRESSED) & 0xD002) != 0) {
            w32(A_STEP, 92);
            w32(A_STEP_TIMER, 0);
            w32(A_SFX, 1027);
        } else if ((mem_u16(A_PAD_HELD) & 0x2000) != 0) {
            w32(A_F295C, 160);
        } else {
            w32(A_F295C, 0);
        }
        break;
    }
    case 92: {  // 0x800EAFC4: list chosen
        ovla_800E9CA0();
        const s32 t = mem_s32(A_STEP_TIMER);
        w32(A_F295C, 0);
        if (t < 8)
            break;
        const s32 flags = mem_s32(A_FLOW_FLAGS);
        const s16 n = mem_s16(A_15832C);
        w32(A_STEP, 0);
        w32(A_STEP_TIMER, 0);
        mem_w16(A_SCREEN, (u16)flags);  // the screen is taken from 0x800A9418
        if (n > 0)
            mem_w16(A_15832C, (u16)(n - 1));
        const s32 r = mem_s32(A_MENU_RESULT);
        set_1064b0(-1);
        if (r < 0)
            ovlc_8014419C(3);
        else
            ovlc_8014419C(1);
        break;
    }
    case 86:  // 0x800EB07C
        if (ovla_800E87E0(-128, 16) == 0)
            next_step();
        break;
    case 87:  // 0x800EB098
        if ((mem_u16(A_PAD_PRESSED) & 0xD002) != 0)
            next_step();
        break;
    case 88:  // 0x800EB0B4
        if (ovla_800E87E0(0, 16) == 0)
            end_steps();
        break;
    case 100:  // 0x800EB0D0 (the timer is not cleared)
        w32(A_SFX, 1036);
        w32(A_STEP, 101);
        w32(A_MENU_RESULT, 1);
        break;
    case 101:  // 0x800EB0F8: result stays 1 while Z is held from step 100 on
        if ((mem_u16(A_PAD_HELD) & 0x2000) == 0)
            w32(A_MENU_RESULT, 0);
        ovla_800EA5D0(mem_s32(A_CURSOR));
        if (!(mem_s32(A_STEP_TIMER) < 8))
            w32(A_STEP, 102);
        break;
    case 102: {  // 0x800EB140: left by releasing Z (result 1) or pressing A / B / Z / Start (result 0)
        ovla_800EA5D0(mem_s32(A_CURSOR));
        s32 go = 0;
        if (mem_s32(A_MENU_RESULT) != 0)
            go = (mem_u16(A_PAD_HELD) & 0x2000) == 0;
        else if ((mem_u16(A_PAD_PRESSED) & 0xF000) != 0)
            go = 1;
        if (go != 0) {
            w32(A_STEP, 104);
            ovlc_801453D4();
            w32(A_SFX, 1044);
        }
        break;
    }
    case 104:  // 0x800EB1AC
        if (!(mem_s32(A_STEP_TIMER) < 4)) {
            w32(A_FADE, 0);
            end_steps();
        }
        break;
    case 47: {  // 0x800EB1CC
        if (ovla_800E87E0(-192, 16) != 0)
            break;
        const s32 flags = mem_s32(A_FLOW_FLAGS);
        w32(A_STEP, 48);
        w32(A_STEP_TIMER, 0);
        if ((flags & 1) != 0)
            w32(A_106610, 0);
        else
            w32(A_106610, 1);
        ovlc_80145FC4(A_104C08);
        w32(A_MENU_RESULT, ovla_800EA368());
        break;
    }
    case 48: {  // 0x800EB238
        const s32 r = ovla_800EA24C();
        if (r == 0)
            break;
        if (r < 0) {
            ovlc_801091F0();  // result unused
            const u32 off = (u32)mem_s32(A_CARD_INDEX) << 3;
            mem_w16(A_A958E, (u16)(s16)(s8)mem_u8(A_CARD_TABLE + 6 + off));
            const s8 b = (s8)mem_u8(A_CARD_TABLE + 7 + off);
            w32(A_STEP, 54);
            mem_w16(A_A9590, (u16)(s16)b);
            w32(A_STEP_TIMER, 0);
            break;
        }
        const s32 res = mem_s32(A_MENU_RESULT);
        if (res < 0) {
            mem_w16(A_SCREEN, (u16)ovlc_80144FE0(49));
            set_step(49);
        } else if ((mem_s32(A_FLOW_FLAGS) & 0x2) != 0) {
            ovla_800EA46C();
            set_step(51);
        } else {
            ovlc_801100B4();
            const s16 scr = ovlc_8013B24C(3, 0, mem_s32(A_CURSOR), 0, mem_s16(A_SCREEN));
            mem_w16(A_SCREEN, (u16)scr);
            w32(A_STEP, 0);
            w32(A_STEP_TIMER, 0);
        }
        break;
    }
    case 49:  // 0x800EB33C
        ovla_800EA1F4();
        if (ovla_800E87E0(-255, 16) != 0)
            break;
        if (ovla_800E8A14(0) == 0)
            break;
        if ((mem_s32(A_FLOW_FLAGS) & 0x2) != 0)
            ovla_800EA46C();
        set_step(50);
        break;
    case 50:  // 0x800EB38C
        if (mem_s32(A_STEP_TIMER) < 32)
            break;
        if ((mem_s32(A_FLOW_FLAGS) & 0x8) != 0) {
            if (mem_s16(A_SCREEN) < 0)
                mem_w16(A_SCREEN, 15);
        } else {
            mem_w16(A_SCREEN, (u16)ovlc_80130B38(mem_s32(A_MENU_RESULT), A_104C08));
        }
        if (mem_s32(A_STEP) != 50)  // 0x800EB3E8
            w32(A_STEP_TIMER, 0);
        else
            set_step(54);
        break;
    case 51:  // 0x800EB404
        if (ovla_800E87E0(-255, 16) == 0) {
            const s32 flags = mem_s32(A_FLOW_FLAGS);
            w32(A_STEP, 52);
            w32(A_STEP_TIMER, 0);
            w32(A_FLOW_FLAGS, flags | 0x8);
        }
        break;
    case 52:  // 0x800EB440
        ovla_800EA474();
        if (ovla_800E8A14(0) != 0)
            set_step(50);
        break;
    case 54:  // 0x800EB46C
        if (ovla_800E87E0(0, 16) == 0)
            end_steps();
        break;
    case 41: case 44:  // 0x800EB488
        ovla_800EF258();
        if (ovla_800E87E0(255, 16) == 0) {
            w32(A_EXIT, -8);
            mem_w16(A_EXIT_ARG, 23);
            w32(A_MENU_RESULT, 0);
        }
        break;
    case 42: {  // 0x800EB4C4
        const s32 ph = mem_s32(A_MENU_RESULT);
        if (ph == 1) {  // 0x800EB51C
            ovla_800F2860(10);
            if (ovla_800E8A14(0) != 0)
                w32(A_MENU_RESULT, 2);
        } else if (ph < 2) {
            if (ph == 0 && ovla_800E87E0(-255, 16) == 0)  // 0x800EB500
                w32(A_MENU_RESULT, 1);
        } else if (ph == 2) {  // 0x800EB540
            ovla_800F2860(10);
            if (ovla_800E87E0(-511, 16) == 0)
                reset = true;
        }
        break;
    }
    case 109:  // 0x800EB564
        ovla_800F2860(11);
        if (ovla_800E87E0(255, 8) == 0) {
            mem_w16(A_EXIT_ARG, 0);
            w32(A_EXIT, -3);
            end_steps();
        }
        break;
    case 111: {  // 0x800EB59C: fade up by 8 to 0, then step 0 (the timer is not cleared)
        const s32 f = mem_s32(A_FADE) + 8;
        w32(A_FADE, f);
        if (f >= 0) {
            w32(A_FADE, 0);
            w32(A_STEP, 0);
        }
        break;
    }
    case 112: {  // 0x800EB5C8: from frame 6 fade down by 16; past -255 end; exit -7 while the timer is 0
        if (!(mem_s32(A_STEP_TIMER) < 6)) {
            const s32 f = mem_s32(A_FADE);
            if (f < -255) {
                w32(A_STEP_TIMER, 0);
                w32(A_STEP, 0);
            }
            w32(A_FADE, f - 16);
        }
        if (mem_s32(A_STEP_TIMER) == 0)
            w32(A_EXIT, -7);
        break;
    }
    case 113: {  // 0x800EB624: fade down by 64; below -254 set the bytes for menu id 0x801581C0, screen 41, step + 1
        const s32 f = mem_s32(A_FADE) - 64;
        w32(A_FADE, f);
        if (!(f < -254))
            break;
        const s16 id = mem_s16(A_MENU_ID);
        s8 b61, b31;
        if ((id >= 25 && id < 28) || id == 29) {  // 0x800EB67C
            b61 = -1;
            b31 = -1;
        } else if (id == 23) {  // 0x800EB68C
            b61 = -1;
            b31 = -3;
        } else if (ovlc_801091F0() == 2 && mem_s8(A_1581E8) != 0) {  // 0x800EB69C: Pay Per View
            b61 = -1;
            b31 = -1;
        } else {  // 0x800EB6CC
            const u8 v = mem_u8(A_A9460);
            b61 = (s8)(u8)(v - 2);
            b31 = (s8)(u8)(0 - (s32)(s8)v);
        }
        mem_w8(A_A9461, (u8)b61);
        mem_w8(A_A3E31, (u8)b31);  // 0x800EB6EC
        const s32 s = mem_s32(A_STEP);
        w32(A_STEP_TIMER, 0);
        mem_w16(A_SCREEN, 41);
        w32(A_STEP, s + 1);
        break;
    }
    case 114: {  // 0x800EB720: frame 1 loads (font or the text tables), frame 2 sets the screen, then fade up by 64
        const s32 t = mem_s32(A_STEP_TIMER);
        if (t == 1) {
            const s16 id = mem_s16(A_MENU_ID);
            w32(A_MENU_SFX, -1);
            w32(A_1064B0 + 12, -1);
            w32(A_1064B0 + 8, -1);
            w32(A_1064B0 + 4, -1);
            w32(A_1064B0 + 0, -1);
            if (id == 23)
                break;
            if (id == 25)
                font_load(mem_u8(A_FONT_ID));
            else
                tex_pal_load(0);
            break;
        }
        if (t == 2) {
            mem_w16(A_SCREEN, mem_u16(A_MENU_ID));
            break;
        }
        if (mem_s32(A_STEP_TIMER) < 6)  // 0x800EB7C4
            break;
        const s32 f = mem_s32(A_FADE) + 64;
        w32(A_FADE, f);
        if (f <= 0)
            break;
        w32(A_FADE, 0);
        w32(A_STEP_TIMER, 0);
        w32(A_STEP, 0);
        break;
    }
    case 116: {  // 0x800EB80C: fade down by 64; below -254 set up menu id 0x801581C0, then step 115
        const s32 f = mem_s32(A_FADE) - 64;
        w32(A_FADE, f);
        if (!(f < -254))
            break;
        s8 b31;
        if (mem_s16(A_MENU_ID) == 15) {
            if (mem_u16(A_1595B2) != 1) {
                mem_w8(A_GAME_MODE, 2);  // stored in the call's delay slot, before it
                ovlc_801392F0();
            }
            mem_w8(A_A9461, (u8)-1);  // 0x800EB858
            b31 = -1;
        } else {
            ovlc_8012D2EC(mem_s8(A_A9460));
            b31 = -2;
            mem_w8(A_A9461, 0);
        }
        mem_w8(A_A3E31, (u8)b31);  // 0x800EB880
        const u16 id = mem_u16(A_MENU_ID);
        w32(A_STEP, 115);
        mem_w16(A_SCREEN, id);
        break;
    }
    case 115: {  // 0x800EB8A8: fade up by 64; past 0 end and take menu id 0x801581C0 as the screen (id cleared)
        const s32 f = mem_s32(A_FADE) + 64;
        w32(A_FADE, f);
        if (f <= 0)
            break;
        const u16 id = mem_u16(A_MENU_ID);
        w32(A_FADE, 0);
        w32(A_STEP_TIMER, 0);
        w32(A_STEP, 0);
        mem_w16(A_MENU_ID, 0);
        mem_w16(A_SCREEN, id);
        break;
    }
    case 117: {  // 0x800EB8F4: fade away from 0 by 8 (up if >= 0, else down); at +255 / below -254, step + 1
        s32 f = mem_s32(A_FADE);
        if (f >= 0) {
            f += 8;
            w32(A_FADE, f);
            if (!(f < 255))
                next_step();
        } else {
            f -= 8;
            w32(A_FADE, f);
            if (f < -254)
                next_step();
        }
        break;
    }
    default:  // 0x800EB958 (the table's other entries, and steps outside 1-117)
        reset_default = true;
        break;
    }

    if (reset_default) {
        ovla_800E2CAC();
        reset = true;
    }
    if (reset) {  // 0x800EB960
        const u8 v = mem_u8(A_A9460);
        w32(A_EXIT, -1);
        w32(A_STEP, 0);
        w32(A_FADE, 255);
        mem_w16(A_EXIT_ARG, (u16)(s16)(s8)v);
    }

    const s32 sfx = mem_s32(A_SFX);  // 0x800EB998
    if (sfx >= 0)
        sfx_play((s16)sfx);
}

// N64 0x800EB9C0: shuffles n words at arr in place: n times, swaps arr[rng_main() % n] with arr[rng_main() % n] (signed
// remainders; both draws before the swap). Called from 0x800EF528. Nothing happens for n <= 0.
void shuffle_words(u32 arr, s32 n) {
    if (n <= 0)
        return;
    s32 i = 0;
    do {
        i++;
        const u32 a = arr + (u32)(((s32)rng_main() % n) << 2);
        const u32 b = arr + (u32)(((s32)rng_main() % n) << 2);
        const u32 va = mem_u32(a);
        mem_w32(a, mem_u32(b));
        mem_w32(b, va);
    } while (i < n);
}

// N64 0x800EBA98: the same shuffle for n bytes at arr. Called from 0x800EC2CC.
void shuffle_bytes(u32 arr, s32 n) {
    if (n <= 0)
        return;
    s32 i = 0;
    do {
        i++;
        const u32 a = arr + (u32)((s32)rng_main() % n);
        const u32 b = arr + (u32)((s32)rng_main() % n);
        const u8 va = mem_u8(a);
        mem_w8(a, mem_u8(b));
        mem_w8(b, va);
    } while (i < n);
}

} // namespace nm
