// ovl_a 0x800E8F74-0x800EA368 (shared menu / mode code in the first overlay slot, here as loaded beside ovl_c, the
// menus): steps of the menu transition-step machine 0x800EA774 (step word 0x800A872C, step timer 0x8009ED18): acting
// on a yes / no prompt's answer (steps 70-79), the Controller Pak note list / delete / save-reset screens (steps
// 82-85), the move-preview scene (steps 90-92), the match-preview model loads (93-96) and the results ranking list
// (steps 47-49). Static decomp from the asm, not yet run against a recording.
#include "nm_ovla_14.h"
#include "nm_main_attires.h"   // attire_names_share

namespace nm {

namespace {

enum : u32 {
    // main segment
    SCENE_STEP     = 0x800A872C,  // s32: the step machine's current step (0x800EA774's switch, 1-117)
    SCENE_TIMER    = 0x8009ED18,  // s32: frames in the current step (steps reset it)
    PROMPT_CODE    = 0x800A93C4,  // s32: the prompt / message code (1025-1034 here; status | 0x100 for pak errors);
                                  //      reused as the note cursor on the pak screen and the results tie result
    PROMPT_ANSWER  = 0x800A9418,  // s32: the prompt's answer (0x800E8BBC stores the yes / no result: 1 yes, -1 no;
                                  //      -2 set for a pak error); flag bits 1, 2, 4 on the results screens
    PROMPT_PARAM   = 0x800A10D4,  // s32: the prompt's parameter (a roster word for 1028; the list index in 90-92)
    W_800457A4     = 0x800457A4,  // s16: written by 1025 / 1026 / 1028 and step 48 (meaning not settled)
    MATCH_CATEGORY = 0x800A957C,  // u32: match category word (match_rules.md)
    WRESTLER_COUNT = 0x800A9582,  // s16: number of wrestlers (match_rules.md)
    ENTRANT_COUNT  = 0x800A958A,  // s16: number of result entries
    // ovl_a data / bss
    MENU_SFX       = 0x80104C00,  // s32: this frame's menu sound (0x800EA774 sets -1 each frame; 1025 cursor move,
                                  //      1027 / 1029 / 1030 from the yes / no prompt; 1043 after a done action)
    PROMPT_SHOWN   = 0x80104C04,  // s32: set to 1 by prompts / screens (0x800EA774 clears it each frame)
    YESNO_CURSOR   = 0x80104BF0,  // s32: the yes / no prompt's cursor (0 yes, 1 no)
    PAK_STATUS     = 0x80104BF4,  // s32: the last Controller Pak status seen
    PAK_CHANNEL    = 0x80104BF8,  // s32: the controller whose pak is shown (always 0 here)
    PAD_HELD       = 0x8010663C,  // u16: menu pad word (buttons held, guess)
    PAD_PRESSED    = 0x8010663E,  // u16: menu pad word, buttons newly pressed (0x8000 A, 0x4000 B, 0x1000 Start)
    PAD_REPEAT     = 0x80106640,  // u16: menu pad word with auto-repeat (0x800 up, 0x400 down; guess)
    RESULT_RANKS   = 0x80104C08,  // 2-byte result entries {u8 rank (1-based), u8 slot}, ENTRANT_COUNT of them
    SUBTITLES      = 0x800F8B90,  // 4 u16 text ids by PROMPT_ANSWER & 6: 0xF662, 0xF663, 0xF660, 0xF661
    RESULTS_SHOWN  = 0x80106610,  // s32: the results prompt was answered (0 = still asking)
    PREVIEW_FLAGS  = 0x801066DC,  // u32: the previewed move's flags & 0xFF00
    PREVIEW_WORD   = 0x80105814,  // u32: the previewed move record's word +4 (bit 0x01000000 added for flag 0x1000)
    PREVIEW_ANIM_A = 0x801056A8,  // u32: value looked up for the move (0x800E845C; maybe an animation id, guess)
    PREVIEW_ANIM_B = 0x801056AC,  // u32: the same for the next id
    PREVIEW_POS    = 0x80105B18,  // 3 x 16-byte placement records: s16 +0..+6 current, +8..+14 set (x, y, z,
                                  //      facing; facing in 4096ths of a turn, guess), then a 4th record +0x30..
    PREVIEW_STATE  = 0x80106620,  // 3 s32, set to -2 when the placements are reset
    PREVIEW_GAP    = 0x80106450,  // s32: the move's spacing (flags & 0xFF): each wrestler stands this far out
    W_80106690     = 0x80106690,  // s32: set to 1024 by the preview set-up
    MOVE_LIST      = 0x80106678,  // u32: pointer to the u16 move ids of the preview list
    MODEL_STATE    = 0x801064B0,  // 4 s32 per preview model slot (0x8010B254 sets -1 when it loads one)
    W_801056E0     = 0x801056E0,  // s32: set with MODEL_STATE (0x8010B254 reads it)
    PREVIEW_CAMERA = 0x80106460,  // s32: match-preview arrangement code (0, 2, 5, 8, 12, 15, 19)
    // ovl_c bss (the menus)
    C_COUNTDOWN    = 0x8015832C,  // s16: counted down here when positive (0x8013BA38 also counts it)
    C_801581C0     = 0x801581C0,  // s16: cleared by 1027 then set (0x800EA774 step 79 tests it)
    C_LIST_PTR     = 0x8015ACE4,  // u32: pointer; its +1088 is the move list's scroll record
    C_ROSTER_SEL   = 0x8015A932,  // u16: index passed to 0x8010B428 for the attacker model
};

} // namespace

// N64 0x800E8F74: acts on the answer of the prompt just shown (step 79, 16 frames after 0x800E8BBC's yes / no stored
// PROMPT_ANSWER), by PROMPT_CODE (jump table 0x80103348, codes 1025-1034):
//   1025 / 1026: W_800457A4 = PROMPT_PARAM's low half (whatever the answer).
//   1027: no -> count down. Else C_801581C0 = 0, then in game mode 1 (Royal Rumble) with category bit 0x10000 and
//         5 or more wrestlers C_801581C0 = 0x8012E2F4(0), otherwise 0x80110FD0(26, 1) and C_801581C0 = 26; step 113,
//         PROMPT_PARAM = 0.
//   1028: yes -> attire_names_share and 0x800E31C4 on PROMPT_PARAM & 0xFFF (a roster word); then W_800457A4 = 27 if
//         PROMPT_PARAM & 0x8000 else 26 and 0x80137714(W_800457A4).
//   1031: yes -> 0x80139DCC(), sound 1043, 0x801392F0(); no -> count down.
//   1032: yes -> sound 1043; no -> count down.
//   1033: yes -> 0x8013BA38(), sound 1043; then count down either way.
//   1034: yes -> 0x8013CD50(PROMPT_PARAM), sound 1043.
//   1029, 1030 and any other code: count down.
// "Count down": C_COUNTDOWN -= 1 when positive. (What each code asks is the text pages 19-25 that 0x800E8BBC shows.)
void prompt_answer_apply() {
    s32 cd;
    switch (mem_s32(PROMPT_CODE)) {
    case 1025:
    case 1026:
        mem_w16(W_800457A4, (u16)mem_u32(PROMPT_PARAM));
        return;
    case 1027:
        if (mem_s32(PROMPT_ANSWER) < 0) {
            cd = mem_s16(C_COUNTDOWN);
            mem_w16(C_801581C0, 0);
            break;
        }
        mem_w16(C_801581C0, 0);
        {
            s32 v;
            if (ovlc_801091F0() == 1 && (mem_u32(MATCH_CATEGORY) & 0x10000) && !(mem_s16(WRESTLER_COUNT) < 5)) {
                v = ovlc_8012E2F4(0);
            } else {
                ovlc_80110FD0(26, 1);
                v = 26;
            }
            mem_w16(C_801581C0, (u16)v);
        }
        mem_w32(SCENE_STEP, 113);
        mem_w32(PROMPT_PARAM, 0);
        return;
    case 1028:
        if (mem_s32(PROMPT_ANSWER) > 0) {
            attire_names_share(mem_s32(PROMPT_PARAM) & 0xFFF);
            ovla_800E31C4(mem_s32(PROMPT_PARAM) & 0xFFF);
        }
        mem_w16(W_800457A4, (mem_u32(PROMPT_PARAM) & 0x8000) ? 27 : 26);
        ovlc_80137714(mem_s16(W_800457A4));
        return;
    case 1031:
        if (mem_s32(PROMPT_ANSWER) > 0) {
            ovlc_80139DCC();
            mem_w32(MENU_SFX, 1043);
            ovlc_801392F0();
            return;
        }
        cd = mem_s16(C_COUNTDOWN);
        break;
    case 1032:
        if (mem_s32(PROMPT_ANSWER) > 0) {
            mem_w32(MENU_SFX, 1043);
            return;
        }
        cd = mem_s16(C_COUNTDOWN);
        break;
    case 1033:
        if (mem_s32(PROMPT_ANSWER) > 0) {
            ovlc_8013BA38();
            mem_w32(MENU_SFX, 1043);
        }
        cd = mem_s16(C_COUNTDOWN);   // read after 0x8013BA38, which may have counted it already
        break;
    case 1034:
        if (mem_s32(PROMPT_ANSWER) > 0) {
            ovlc_8013CD50(mem_s32(PROMPT_PARAM));
            mem_w32(MENU_SFX, 1043);
        }
        return;
    default:   // 1029, 1030 and codes outside 1025-1034
        cd = mem_s16(C_COUNTDOWN);
        break;
    }
    if (cd > 0)
        mem_w16(C_COUNTDOWN, (u16)(cd - 1));
}

// N64 0x800E91A0: starts a prompt: step 70, timer 0, PROMPT_ANSWER 0, PROMPT_PARAM = param, PROMPT_CODE = code.
void prompt_start(s32 code, s32 param) {
    mem_w32(SCENE_STEP, 70);
    mem_w32(SCENE_TIMER, 0);
    mem_w32(PROMPT_ANSWER, 0);
    mem_w32(PROMPT_PARAM, (u32)param);
    mem_w32(PROMPT_CODE, (u32)code);
}

// N64 0x800E91D0: draws the Controller Pak note list. PROMPT_CODE is the cursor: a note index, or -1 / -2 for the
// two rows under the list (y 184 and 200; -1 exits, -2 resets the game save). The cursor arrow (text 0xF15B) is
// drawn only when blink != 0 (the caller passes timer & 6), at x 120 - blink (row -1), 120 - (timer & 7) (row -2) or
// 64 - blink beside note rows (y 56 + 16 * row). The list shows 8 notes from `top` (the last 8 when the cursor is
// on -1 / -2). Title text 0xF5CA + channel at (240, 24). No notes: text 0xF5C4 (status 0 or 5), 0xF5CF (status
// 0x40) or 0xF5CE (other) at (96, 40). Else text page 13, then per row: the number (row << 26) + 1 + note at
// x 88, the note's name at x 96, its size in 256-byte pages + (row << 22) at x 380; the free pages at (340, 184);
// and when notes remain free, page 14 and that count at (260, 184). Page 15 last. (0x800DD634 keeps the low 28
// bits of its value, so rows 4-8 lose their row << 26 bits; what those high bits select is not settled.)
void pak_notes_draw(s32 blink) {
    s32 count = ovla_800E51C8();
    s32 cursor = mem_s32(PROMPT_CODE);
    s32 top;
    if (cursor < 0) {
        top = count < 8 ? 0 : count - 8;
        if (blink != 0) {
            if (cursor == -1)
                ovla_800DD5A4(0xF15B, 120 - blink, 184, 48, 257);
            else
                ovla_800DD5A4(0xF15B, 120 - (mem_s32(SCENE_TIMER) & 7), 200, 48, 257);
        }
    } else {
        top = cursor < 8 ? 0 : cursor - 7;
        if (blink != 0)
            ovla_800DD5A4(0xF15B, 64 - blink, ((cursor - top) << 4) + 56, 48, 257);
    }
    ovla_800DD5A4(mem_u32(PAK_CHANNEL) + 0xF5CA, 240, 24, 48, 3073);
    if (count == 0) {
        u32 st = mem_u32(PAK_STATUS);
        u32 text;
        if (st == 0 || st == 5)
            text = 0xF5C4;
        else
            text = (st == 0x40) ? 0xF5CF : 0xF5CE;
        ovla_800DD5A4(text, 96, 40, 48, 1);
    } else {
        ovla_800E883C(13);
        s32 rows = count;
        if (!(rows < 8))
            rows = 8;
        s32 note = top;
        for (s32 i = 0; i < rows; note++) {
            s32 row = i + 1;
            s32 y = (row << 4) + 40;
            ovla_800DD634((u32)note + ((u32)row << 26) + 1, 88, y, 48, 257);
            ovla_800DD5A4(ovla_800E514C(note), 96, y, 48, 1);
            s32 size = ovla_800E518C(note);
            ovla_800DD634((u32)(size / 256) + ((u32)row << 22), 380, y, 48, 257);
            i = row;
        }
        s32 free_bytes = ovla_800E51E0();
        ovla_800DD634((u32)(free_bytes / 256), 340, 184, 48, 257);
        s32 left = ovla_800E51D4();
        left -= ovla_800E51C8();
        if (left != 0) {
            ovla_800E883C(14);
            ovla_800DD634((u32)left, 260, 184, 48, 257);
        }
    }
    ovla_800E883C(15);
}

// N64 0x800E947C: step 82, the Controller Pak screen (controller 0's pak). Probes the pak; when the status changed:
// 0x800E4BEC (empty), keep it, and for status 10, 3, 4 or 11 (libultra's ID_FATAL, INCONSISTENT, CONTRFAIL,
// DEVICE) go to step 71 with PROMPT_ANSWER -2, timer 0 and PROMPT_CODE = status | 0x100 (an error prompt; returns
// without drawing); otherwise re-read the note list and put the cursor on note 0 (or -1 when empty). Then:
//   A: sound 1029; cursor -1 -> step 85 (exit), timer 0; -2 -> step 84 (save reset prompt), a note -> step 83 (delete
//      prompt), both with the yes / no cursor on "no".
//   B or Start: sound 1030 unless already on -1; cursor -1. While holding Z (PAD_HELD 0x2000), 0x800E4C60 (empty)
//      with the R bit, then re-read the list; else while holding L (0x20) 0x800E4DD8 (pak maintenance). (Looks
//      like a leftover debug path.)
//   Up / down (PAD_REPEAT 0x800 / 0x400): moves through notes 0..n-1, -1, -2, wrapping (up from 0 goes to -2, down
//      from -2 to note 0, or to -1 with no notes); sound 1025 when the cursor changed.
// Then draws the list (pak_notes_draw, blink timer & 6).
void pak_notes_screen() {
    mem_w32(PAK_CHANNEL, 0);
    s32 st = ovla_800E543C(0);
    if (st != mem_s32(PAK_STATUS)) {
        ovla_800E4BEC();
        mem_w32(PAK_STATUS, (u32)st);
        if (st == 10 || st == 3 || st == 4 || st == 11) {
            mem_w32(SCENE_STEP, 71);
            mem_w32(PROMPT_ANSWER, (u32)-2);
            mem_w32(SCENE_TIMER, 0);
            mem_w32(PROMPT_CODE, (u32)(st | 0x100));
            return;
        }
        ovla_800E511C();
        ovla_800E4F80(mem_s32(PAK_CHANNEL));
        if (ovla_800E51C8() != 0)
            mem_w32(PROMPT_CODE, 0);
        else
            mem_w32(PROMPT_CODE, (u32)-1);
    }
    u16 pressed = mem_u16(PAD_PRESSED);
    mem_w32(PROMPT_SHOWN, 1);
    if (pressed & 0x8000) {
        s32 cursor = mem_s32(PROMPT_CODE);
        mem_w32(MENU_SFX, 1029);
        if (cursor == -1) {
            mem_w32(SCENE_STEP, 85);
            mem_w32(SCENE_TIMER, 0);
        } else {
            mem_w32(SCENE_STEP, cursor == -2 ? 84 : 83);
            mem_w32(YESNO_CURSOR, 1);
        }
    } else if (pressed & 0x5000) {
        if (mem_s32(PROMPT_CODE) != -1)
            mem_w32(MENU_SFX, 1030);
        u16 held = mem_u16(PAD_HELD);
        mem_w32(PROMPT_CODE, (u32)-1);
        if (held & 0x2000) {
            ovla_800E4C60((held >> 4) & 1);
            ovla_800E511C();
            ovla_800E4F80(mem_s32(PAK_CHANNEL));
        } else if (held & 0x20) {
            ovla_800E4DD8();
        }
    } else {
        u16 rep = mem_u16(PAD_REPEAT);
        s32 old;
        if (rep & 0x800) {
            old = mem_s32(PROMPT_CODE);
            if (old < 0) {
                mem_w32(PROMPT_CODE, (u32)(old + 1));
                if (old + 1 == 0) {               // from -1: to the last note, or -2 with none
                    if (ovla_800E51C8() != 0)
                        mem_w32(PROMPT_CODE, (u32)(ovla_800E51C8() - 1));
                    else
                        mem_w32(PROMPT_CODE, (u32)-2);
                }
            } else {
                mem_w32(PROMPT_CODE, (u32)(old - 1));
                if (old - 1 < 0)                  // up from note 0 wraps to -2
                    mem_w32(PROMPT_CODE, (u32)-2);
                s32 n = ovla_800E51C8();
                if (!(mem_s32(PROMPT_CODE) < n))
                    mem_w32(PROMPT_CODE, (u32)(ovla_800E51C8() - 1));
            }
        } else if (rep & 0x400) {
            old = mem_s32(PROMPT_CODE);
            if (old < 0) {
                mem_w32(PROMPT_CODE, (u32)(old - 1));
                if (old - 1 == -3) {              // down from -2 wraps to note 0 (-1 with none)
                    if (ovla_800E51C8() == 0)
                        mem_w32(PROMPT_CODE, (u32)-1);
                    else
                        mem_w32(PROMPT_CODE, 0);
                }
            } else {
                mem_w32(PROMPT_CODE, (u32)(old + 1));
                s32 n = ovla_800E51C8();
                if (!(mem_s32(PROMPT_CODE) < n))  // past the last note: -1
                    mem_w32(PROMPT_CODE, (u32)-1);
            }
        } else {
            pak_notes_draw(mem_s32(SCENE_TIMER) & 6);
            return;
        }
        if (old != mem_s32(PROMPT_CODE))
            mem_w32(MENU_SFX, 1025);
    }
    pak_notes_draw(mem_s32(SCENE_TIMER) & 6);
}

// N64 0x800E9788: step 83, the delete-note prompt: the cursor's note name at (96, 56), its size in pages + (note << 24)
// at (380, 56), text 0xF5C5 at (240, 100), then the yes / no prompt 0xF5C2 at row 6. No -> step 82 (back to the list).
// Yes -> deletes the note, re-reads the list, cursor on note 0 (-1 when empty), step 82. Undecided: nothing.
void pak_note_delete_screen() {
    ovla_800DD5A4(ovla_800E514C(mem_s32(PROMPT_CODE)), 96, 56, 48, 1);
    s32 size = ovla_800E518C(mem_s32(PROMPT_CODE));
    ovla_800DD634((u32)(size / 256) + ((u32)mem_s32(PROMPT_CODE) << 24), 380, 56, 48, 257);
    ovla_800DD5A4(0xF5C5, 240, 100, 48, 3072);
    s32 r = ovla_800E88AC(0xF5C2, 6);
    if (r == -1) {
        mem_w32(SCENE_STEP, 82);
        return;
    }
    if (r != 1)
        return;
    ovla_800E522C(mem_s32(PROMPT_CODE));
    ovla_800E511C();
    ovla_800E4F80(mem_s32(PAK_CHANNEL));
    if (ovla_800E51C8() != 0)
        mem_w32(PROMPT_CODE, 0);
    else
        mem_w32(PROMPT_CODE, (u32)-1);
    mem_w32(SCENE_STEP, 82);
}

// N64 0x800E98A0: step 84, the reset-the-game-save prompt (the pak screen's row -2): text page 16, PROMPT_SHOWN = 1,
// yes / no 0xF5C2 at row 7. No -> step 82. Yes -> 0x800E49B0 (formats the cartridge's flash and writes a fresh save),
// step 82. Undecided: nothing.
void save_reset_screen() {
    ovla_800E883C(16);
    mem_w32(PROMPT_SHOWN, 1);
    s32 r = ovla_800E88AC(0xF5C2, 7);
    if (r == -1) {
        mem_w32(SCENE_STEP, 82);
        return;
    }
    if (r != 1)
        return;
    ovla_800E49B0();
    mem_w32(SCENE_STEP, 82);
}

// N64 0x800E9908: looks up a move for the preview: its flags (0x800E84CC; PREVIEW_FLAGS keeps & 0xFF00), its record
// word (PREVIEW_WORD) and the two values PREVIEW_ANIM_A / _B (0x800E845C of move and move + 1; of move + 2 and
// move + 3 when flag 0x400 is set and the id is a multiple of 10). Returns the flags.
u32 move_preview_lookup(s32 move) {
    u32 flags = ovla_800E84CC(move);
    mem_w32(PREVIEW_FLAGS, flags & 0xFF00);
    mem_w32(PREVIEW_WORD, ovla_800E8608(-1, move));
    s32 next;
    if ((flags & 0x400) && move % 10 == 0) {
        mem_w32(PREVIEW_ANIM_A, ovla_800E845C(-1, move + 2));
        next = move + 3;
    } else {
        mem_w32(PREVIEW_ANIM_A, ovla_800E845C(-1, move));
        next = move + 1;
    }
    mem_w32(PREVIEW_ANIM_B, ovla_800E845C(-1, next));
    return flags;
}

// N64 0x800E99D0: step 90, sets up the move preview for a move id: looks it up, then places the wrestlers. flags
// 0x1000 adds 0x01000000 to PREVIEW_WORD. The 4th placement record: +0 = 200 / +4 = -512 with flags 0x4000, else
// 40 / -640; +2 = 0 with 0x2000, else 64 (a camera, guess). gap = flags & 0xFF (PREVIEW_GAP): wrestler 0 at z +gap
// facing -1024, wrestler 1 at z -gap facing 1024 (facing each other), wrestler 2 at z -gap; W_80106690 = 1024.
// With flags 0x800 (a third wrestler): wrestler 2 faces -1024 (PREVIEW_FLAGS 0x100) or 1024; PREVIEW_FLAGS 0x200
// puts wrestler 2 in the middle (z 0); otherwise a triangle: wrestler 0 at x 50 facing -683, wrestler 1 at x -50,
// z +gap facing -1365, wrestler 2 at z -gap. Without 0x800: PREVIEW_FLAGS 0x200 turns wrestler 0 to 1024, 0x100
// wrestler 1 to -1024. Then each of the 3 records copies its set fields (+8..+14) to its current ones (+0..+6) and
// PREVIEW_STATE[i] = -2.
void move_preview_setup(s32 move) {
    u32 flags = move_preview_lookup(move);
    if (flags & 0x1000)
        mem_w32(PREVIEW_WORD, mem_u32(PREVIEW_WORD) | 0x01000000);
    if (flags & 0x4000) {
        mem_w16(PREVIEW_POS + 0x30, 200);
        mem_w16(PREVIEW_POS + 0x34, (u16)-512);
    } else {
        mem_w16(PREVIEW_POS + 0x30, 40);
        mem_w16(PREVIEW_POS + 0x34, (u16)-640);
    }
    if (flags & 0x2000)
        mem_w16(PREVIEW_POS + 0x32, 0);
    else
        mem_w16(PREVIEW_POS + 0x32, 64);
    u32 gap = flags & 0xFF;
    mem_w16(PREVIEW_POS + 0x2C, (u16)(0 - gap));     // wrestler 2 z
    mem_w16(PREVIEW_POS + 0x1C, (u16)(0 - gap));     // wrestler 1 z
    mem_w32(W_80106690, 1024);
    mem_w32(PREVIEW_GAP, gap);
    mem_w16(PREVIEW_POS + 0x28, 0);                  // wrestler 2 x
    mem_w16(PREVIEW_POS + 0x18, 0);                  // wrestler 1 x
    mem_w16(PREVIEW_POS + 0x08, 0);                  // wrestler 0 x
    mem_w16(PREVIEW_POS + 0x2A, 0);                  // wrestler 2 y
    mem_w16(PREVIEW_POS + 0x1A, 0);                  // wrestler 1 y
    mem_w16(PREVIEW_POS + 0x0A, 0);                  // wrestler 0 y
    mem_w16(PREVIEW_POS + 0x0C, (u16)gap);           // wrestler 0 z
    mem_w16(PREVIEW_POS + 0x0E, (u16)-1024);         // wrestler 0 facing
    mem_w16(PREVIEW_POS + 0x1E, 1024);               // wrestler 1 facing
    if (flags & 0x800) {
        if (mem_u32(PREVIEW_FLAGS) & 0x100)
            mem_w16(PREVIEW_POS + 0x2E, (u16)-1024); // wrestler 2 facing
        else
            mem_w16(PREVIEW_POS + 0x2E, 1024);
        if (mem_u32(PREVIEW_FLAGS) & 0x200) {
            mem_w16(PREVIEW_POS + 0x0C, (u16)gap);
            mem_w16(PREVIEW_POS + 0x1C, (u16)(0 - gap));
            mem_w16(PREVIEW_POS + 0x2C, 0);
        } else {
            u32 g = mem_u32(PREVIEW_GAP);
            mem_w16(PREVIEW_POS + 0x0E, (u16)-683);
            mem_w16(PREVIEW_POS + 0x1E, (u16)-1365);
            mem_w16(PREVIEW_POS + 0x08, 50);
            mem_w16(PREVIEW_POS + 0x18, (u16)-50);
            mem_w16(PREVIEW_POS + 0x1C, (u16)g);
            mem_w16(PREVIEW_POS + 0x2C, (u16)(0 - g));
        }
    } else {
        u32 pf = mem_u32(PREVIEW_FLAGS);
        if (pf & 0x200)
            mem_w16(PREVIEW_POS + 0x0E, 1024);
        if (pf & 0x100)
            mem_w16(PREVIEW_POS + 0x1E, (u16)-1024);
    }
    for (s32 i = 0; i < 3; i++) {
        u32 rec = PREVIEW_POS + (u32)i * 16;
        u16 facing = mem_u16(rec + 14);
        u16 x = mem_u16(rec + 8);
        u16 y = mem_u16(rec + 10);
        u16 z = mem_u16(rec + 12);
        mem_w16(rec + 6, facing);
        mem_w16(rec + 0, x);
        mem_w16(rec + 2, y);
        mem_w16(rec + 4, z);
        mem_w32(PREVIEW_STATE + (u32)i * 4, (u32)-2);
    }
}

// N64 0x800E9C50: step 91's list move: scrolls the move list (record C_LIST_PTR + 1088, 9 rows) to `index` and sets
// the preview up for that list entry's move id (MOVE_LIST[index]).
void move_preview_select(s32 index) {
    ovlc_80141284(mem_u32(C_LIST_PTR) + 1088, 9, index);
    move_preview_setup(mem_u16(mem_u32(MOVE_LIST) + (u32)index * 2));
}

// N64 0x800E9CA0: steps 90-92, loads the move preview's models: MODEL_STATE[3..0] and W_801056E0 = -13; when the move
// has a PREVIEW_ANIM_A value: slot 0 the attacker (0x8010B428 with C_ROSTER_SEL), then with a gap slot 1 the stock
// opponent (roster word 0x0A01, flags 3), and with PREVIEW_FLAGS 0x800 slot 2 (0x0A01, flags 2).
void move_preview_load_models() {
    u32 anim = mem_u32(PREVIEW_ANIM_A);
    mem_w32(MODEL_STATE + 12, (u32)-13);
    mem_w32(MODEL_STATE + 8, (u32)-13);
    mem_w32(MODEL_STATE + 4, (u32)-13);
    mem_w32(MODEL_STATE + 0, (u32)-13);
    mem_w32(W_801056E0, (u32)-13);
    if (anim == 0)
        return;
    ovlc_8010B428(0, mem_u16(C_ROSTER_SEL), 0, 6);
    if (mem_u32(PREVIEW_GAP) == 0)
        return;
    ovlc_8010B254(1, 2561, 3, 6);
    if (mem_u32(PREVIEW_FLAGS) & 0x800)
        ovlc_8010B254(2, 2561, 2, 6);
}

// N64 0x800E9D48: steps 93-96, loads the match preview's models by the match category: MODEL_STATE and W_801056E0 =
// -7, 0x800E61FC(all slots, 0, 1000, 1000, 255, 32), menu slots 0 and 1 into model slots 0 and 1, then
// PREVIEW_CAMERA:
//   guest referee (0x80): with single (0x01) slot 2 too -> 12; else slots 2 and 3 -> 15 with triple threat (0x04),
//                         else 19.
//   single / cage (0x11): 0 (two wrestlers).
//   triple threat / handicap (0x0C): slot 2 -> 2 (triple threat) or 5 (handicap).
//   otherwise (tag, ...): slots 2 and 3 -> 8.
void match_preview_load_models() {
    mem_w32(MODEL_STATE + 12, (u32)-7);
    mem_w32(MODEL_STATE + 8, (u32)-7);
    mem_w32(MODEL_STATE + 4, (u32)-7);
    mem_w32(MODEL_STATE + 0, (u32)-7);
    mem_w32(W_801056E0, (u32)-7);
    ovla_800E61FC(-1, 0, 1000, 1000, 255, 32);
    ovlc_8010B468(0, 0, 0, 6);
    ovlc_8010B468(1, 1, 0, 6);
    u32 cat = mem_u32(MATCH_CATEGORY);
    s32 cam;
    if (cat & 0x80) {
        if (cat & 0x1) {
            ovlc_8010B468(2, 2, 0, 6);
            cam = 12;
        } else {
            ovlc_8010B468(2, 2, 0, 6);
            ovlc_8010B468(3, 3, 0, 6);
            cam = (cat & 0x4) ? 15 : 19;
        }
    } else if (cat & 0x11) {
        mem_w32(PREVIEW_CAMERA, 0);
        return;
    } else if (cat & 0xC) {
        ovlc_8010B468(2, 2, 0, 6);
        cam = (cat & 0x4) ? 2 : 5;
    } else {
        ovlc_8010B468(2, 2, 0, 6);
        ovlc_8010B468(3, 3, 0, 6);
        cam = 8;
    }
    mem_w32(PREVIEW_CAMERA, (u32)cam);
}

// N64 0x800E9EBC: draws the results ranking (entries RESULT_RANKS, ENTRANT_COUNT of them, ranked by 0x80145FC4) at
// time t. The highlighted entries: PROMPT_CODE (the tie check 0x800EA368) -1 -> those ranked 1st, -2 -> those ranked
// 2nd, else (a clear result) the first entry, or the first two with PROMPT_ANSWER bit 0x2. The title / subtitle:
// at (240, 25) / (240, 39), attr 48, when t >= 128, 10 or more highlighted and both given; otherwise each one given at
// (240, 32) / (240, 56), attr 0x8030. Rows: 14 apart, centred for 12 (y 48 + 7 * (12 - n)); row i appears once
// t >= 8 * i; text 0x1500 | slot and text 0x1300 + (slot << 4 | rank) at x 150 (flags 34, attr (i << 16) | 0x30).
// From t 128 the highlighted rows slide over 32 frames to their own block centred the same way (y 48 + 7 * (12 -
// highlighted)), attr (i << 17) | 0x430.
void results_list_draw(s32 t, u32 title, u32 subtitle) {
    s32 n = mem_s16(ENTRANT_COUNT);
    s32 picked = 0;
    if (n > 0) {
        s32 tie = mem_s32(PROMPT_CODE);
        u32 f = mem_u32(PROMPT_ANSWER) >> 1;
        u32 two = f & 1;
        u32 one = (f ^ 1) & 1;
        for (s32 i = 0; i < n; i++) {
            u8 rank = mem_u8(RESULT_RANKS + (u32)i * 2);
            if (tie == -1 && rank == 1) {
                picked++;
                continue;
            }
            if (tie == -2 && rank == 2) {
                picked++;
                continue;
            }
            if (tie < 0)
                continue;
            if (two && i < 2) {
                picked++;
                continue;
            }
            if (one && i == 0)
                picked++;
        }
    }
    if (t >= 128 && picked >= 10 && title != 0 && subtitle != 0) {
        ovla_800DD5A4(title, 240, 25, 48, 3106);
        ovla_800DD5A4(subtitle, 240, 39, 48, 3106);
    } else {
        if (title != 0)
            ovla_800DD5A4(title, 240, 32, 0x8030, 3106);
        if (subtitle != 0)
            ovla_800DD5A4(subtitle, 240, 56, 0x8030, 3106);
    }
    s32 hl_y = (12 - picked) * 7 + 48;
    s32 count = mem_s16(ENTRANT_COUNT);
    s32 y = (12 - count) * 7 + 48;
    if (count <= 0)
        return;
    for (s32 i = 0; i < mem_s16(ENTRANT_COUNT); i++, y += 14) {
        u32 e = RESULT_RANKS + (u32)i * 2;
        u32 attr = (u32)i << 16;
        if (t < i * 8)
            continue;
        s32 ey = y;
        if (!(t < 128)) {
            s32 tie = mem_s32(PROMPT_CODE);
            bool hl = false;
            if (tie == -1 && mem_u8(e) == 1) {
                hl = true;
            } else if (tie == -2 && mem_u8(e) == 2) {
                hl = true;
            } else if (tie >= 0) {
                u32 f = mem_u32(PROMPT_ANSWER) >> 1;
                if ((f & 1) && i < 2)
                    hl = true;
                else if (((f ^ 1) & 1) && i == 0)
                    hl = true;
            }
            if (!hl)
                continue;
            attr = (attr + ((u32)i << 16)) | 0x400;
            if (t < 160) {
                s32 v = (hl_y - y) * (t - 128);
                ey = y + v / 32;
            } else {
                ey = hl_y;
            }
            hl_y += 14;
        }
        ovla_800DD5A4((u32)mem_u8(e + 1) | 0x1500, 150, ey, 48, 34);
        ovla_800DD5A4(((u32)mem_u8(e) | ((u32)mem_u8(e + 1) << 4)) + 4864, 150, ey, attr | 0x30, 34);
    }
}

// N64 0x800EA1F4: step 49, the results list at its final layout (t = timer + 128): title 0xF65E for a tie for first
// (PROMPT_CODE -1), else 0xF65F; subtitle SUBTITLES[(PROMPT_ANSWER & 6) / 2].
void results_screen_draw() {
    s32 tie = mem_s32(PROMPT_CODE);
    u32 ans = mem_u32(PROMPT_ANSWER);
    u32 title = (tie != -1) ? 0xF65F : 0xF65E;
    u32 subtitle = mem_u16(SUBTITLES + (ans & 6));
    results_list_draw(mem_s32(SCENE_TIMER) + 128, title, subtitle);
}

// N64 0x800EA24C: step 48. Until answered (RESULTS_SHOWN 0): texts 0xF65B (240, 72) and 0xF65C (240, 96) and the
// yes / no prompt 0xF5C2 at row 7; undecided -> 0, no -> -1 (returned), yes -> timer 0, RESULTS_SHOWN 1, 0. Then the
// reveal: once all rows are in (timer >= 8 * n + 16) it jumps to 128; with a tie (PROMPT_CODE < 0) it holds at 127
// (no highlight). Title 0xF65D without PROMPT_ANSWER bit 0x1, else none. Returns 0x800E8A14(0): 1 on A / B, -1 on
// Start, 0.
s32 results_reveal_step() {
    if (mem_s32(RESULTS_SHOWN) == 0) {
        ovla_800DD5A4(0xF65B, 240, 72, 0x8030, 3106);
        ovla_800DD5A4(0xF65C, 240, 96, 0x8030, 3106);
        s32 r = ovla_800E88AC(0xF5C2, 7);
        if (r == 0)
            return 0;
        if (r < 0)
            return r;
        mem_w32(SCENE_TIMER, 0);
        mem_w32(RESULTS_SHOWN, 1);
        return 0;
    }
    u32 title = (mem_u32(PROMPT_ANSWER) & 1) == 0 ? 0xF65D : 0;
    s32 timer = mem_s32(SCENE_TIMER);
    if (!(timer < mem_s16(ENTRANT_COUNT) * 8 + 16) && timer < 128)
        mem_w32(SCENE_TIMER, 128);
    s32 t;
    if (mem_s32(PROMPT_CODE) < 0 && !(mem_s32(SCENE_TIMER) < 128))
        t = 127;
    else
        t = mem_s32(SCENE_TIMER);
    results_list_draw(t, title, 0);
    return ovla_800E8A14(0);
}

} // namespace nm
