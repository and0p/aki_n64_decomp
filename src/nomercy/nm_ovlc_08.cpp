// ovl_c 0x8010F0A8-0x801104FF (the menu overlay): menu event codes, which pad the menus read and which music they
// play, the winner's theme track, and the result steps of the tournament screens (the King of the Ring bracket, a
// ranking table, a two-team series and a league): the 256-step result animation, the bracket's line geometry,
// moving a winner into the next match, the next match's line-up and saving the tournament between matches.
// Static port from the asm, not yet run against a recording.
//
// Tournament data used here (main segment, kept with the save by ovl_a's save_tournament_store):
//   0x800A95A0  entrants, 12 bytes each: s16 +0 roster word, u8 +2 name bank, u8 +3 controller, +4 8 result bytes
//   0x800A84F8  matches, 8 bytes each: +0 / +1 from 0x800A84B4, u8 +2 result, u16 +4 time, s8 +6 / +7 the two
//               entrants (-1 = not decided yet); the record after the final keeps the champion (+6) and runner-up
//   0x800A958A  s16: entrants in the bracket (8 or 16: the final is match n - 2)
//   0x800A958E / 0x800A9590  s16: the pair of the match being played (side A, side B)
//   0x80158344  s32 (ovl_c): the result of the match just played: 1 side A won, 2 side B, 3 a draw, 4 none
#include "nm_funcs.h"
#include "nm_ovlc_08.h"
#include "nm_libultra.h"
#include "nm_main_gfx_audio.h"
#include "nm_main_music.h"
#include "nm_ovla_04.h"
#include "nm_ovla_09.h"
#include "nm_ovla_19.h"
#include "nm_strings.h"

namespace nm {

namespace {

enum : u32 {
    // Main segment.
    A_SCREEN = 0x800457A4,        // s16: the current menu screen (index into 0x80158360, 312-byte records)
    A_SLOT_SEL = 0x8008FA60,      // s32: a slot index (player_pad_port reads 0x800A6028 by it; cleared here)
    A_RESULTS_OUT = 0x80097FB8,   // u8[4][8]: per slot, the match's results (health, regions, bonus...)
    A_SLOT_LEVEL0 = 0x8009ED10,   // s16: slot 0's CPU level (0x8009ED10 + 2 * slot)
    A_ANIM_KIND = 0x800A10F8,     // bracket descriptor (ovlc_80147A20): s32 +0 kind (1 / 2 / other: what
                                  // tournament_screen_frame does with a champion),
    A_DESC_4 = 0x800A10FC,        //   s32 +4: an entrant count (bracket: entrants below it get text 0x1300 | e,
                                  //   the rest 0x1380 | e; series: side B's members, numbered from 5),
    A_DESC_8 = 0x800A1100,        //   s32 +8: series: side A's members (0 = not a two-team series)
    A_PHASE = 0x800A1108,         // s32: result step phase: 1 waiting for a result, 2 / 3 animating
    A_ANIM_T = 0x800A110C,        // s32: animation progress 0-255 (0 = not animating)
    A_ANIM_STEP = 0x800A1110,     // s32: added to A_ANIM_T each frame (grows by 2 a frame unless held)
    A_MATCH_IDX = 0x800A1114,     // s32: the current match (index into A_MATCHES)
    A_RESULTS_TAB = 0x800A3DD8,   // 28-byte per-slot records; +0 s32 used as a roster index (Royal Rumble)
    A_SLOT_WORD = 0x800A4038,     // s32[4]: each slot's roster word (string_get_b's name)
    A_SLOT_WORD_M1 = 0x800A4034,  // A_SLOT_WORD - 4 (indexed from 1)
    A_SLOT_CTRL = 0x800A6028,     // s32[4]: each slot's controller (0, or port + 1, as player_pad_port reads it)
    A_MATCHES = 0x800A84F8,       // 8-byte match records (see the file header)
    A_SCENE_STEP = 0x800A872C,    // s32: the menu step machine's step (0x800EA774)
    A_SLOT_BANK = 0x800A8958,     // s32[4]: each slot's name bank
    A_A894C = 0x800A894C,         // u32: tournament flags; 0x40 = a ranking table (ranking_result_step)
    A_PROMPT_CODE = 0x800A93C4,   // s32: prompt / message code (here: the champion entrant)
    A_SCENE_FLAGS = 0x800A9418,   // s32: given the champion with step 47
    A_PROMPT_PARAM = 0x800A10D4,  // s32: the step machine's parameter (here 11 with a title at stake, else 2)
    A_OPTIONS = 0x800A9468,       // u8[9]: option bytes
    A_CATEGORY = 0x800A957C,      // u32: the match category word (match_rules.md)
    A_ENTRANTS_N = 0x800A958A,    // s16: entrants in the bracket
    A_A958C = 0x800A958C,         // s16: entrants in the ring (Royal Rumble), entries of the ranking table
    A_SIDE_A = 0x800A958E,        // s16: side A's entrant of the match being played
    A_SIDE_B = 0x800A9590,        // s16: side B's entrant
    A_BRACKET_X = 0x800A9592,     // s16: x offset of the bracket on screen
    A_ENTRANTS = 0x800A95A4,      // entrant records + 4 (their 8 result bytes)
    A_RANK = 0x800A97F8,          // u8[]: ranking table positions (0-10, 14 = out of the table)
    A_TITLE_SEL = 0x800AA084,     // s32: the title at stake, -1 none
    A_BD948 = 0x800BD948,         // s32: an entrant index (whose controller drives the menus)
    A_ROSTER_NAMES = 0x800BD4D0,  // u16[]: roster name ids
    // ovl_a.
    A_PAD_SEL = 0x80104CFC,       // s32: the pad the menus read (0-3 a port, 5 all four; nm_ovla_01.cpp)
    A_MENU_PRESSED = 0x8010663E,  // u16: the menu pad's buttons pressed this frame
    // ovl_c data / bss.
    A_MUSIC_FRAMES = 0x80147F40,  // s32: frames spent in step 112 (gfx_sync_reset on the first)
    A_TRACK = 0x801581B0,         // s32: the last music track asked for
    A_SCREEN_OBJ = 0x801582A8,    // s32: checked against 20758 / 20759 on screen 30
    A_COUNTDOWN = 0x8015832C,     // s16: counted down by event kind 512
    A_RESULT = 0x80158344,        // s32: result of the match just played (see the file header)
    A_ITEMS = 0x80158FA4,         // u32: the bracket screen's items (136 bytes each)
    A_SCREEN_REC = 0x801590DC,    // u32: a screen record; u16 +1458 checked against 2048 on screen 11
    A_RANK_ITEMS = 0x801596F4,    // u32: the ranking table's items (136 bytes each)
    A_WINNER = 0x8015B810,        // s32: the winning side / slot + 1 (winner_theme_track)
    A_MENU_EVENT = 0x8015B9E0,    // s32: pending menu code (ovla_16 reads it as a menu sound, match_rules.md as a screen)
};

constexpr u32 ITEM_SIZE = 136;
// Menu item fields used here: +64 f32 x, +68 f32 y, +74 u16 flags (bit 0 hidden, low nibble cleared to show),
// +86 u8 alpha, +97 u8 the item's place index, +100 u32 address of the place's s16 x, y.

// A_RESULT with 4 ("no result") read as 0: x & -(x != 4).
inline s32 result_no4(s32 r) { return r == 4 ? 0 : r; }

}  // namespace

// N64 0x8010F0A8: resolves a menu event code. Codes below 43 pass through. Otherwise by code & 0x7F00:
//  0x000 -> -1; 0x100 (and other kinds below 512) -> 42; 512 -> counts A_COUNTDOWN 0x8015832C down while positive,
//  queues code 1027 in 0x8015B9E0 and returns 512 (-1 once it is 0); 1024 -> hands the code to ovlc_8010DAF8 (the
//  screen-entry handler) until what it returns has no 0x400 bit, and returns that; anything else -> 42.
s32 menu_event_resolve(s32 code, u32 item, s32 arg) {
    if (code < 43)
        return code;
    s32 kind = code & 0x7F00;
    if (kind == 512) {
        s32 n = mem_s16(A_COUNTDOWN);
        if (n <= 0)
            return -1;
        mem_w16(A_COUNTDOWN, (u16)(n - 1));
        mem_w32(A_MENU_EVENT, 1027);
        return 512;
    }
    if (kind < 513)
        return kind == 0 ? -1 : 42;
    if (kind != 1024)
        return 42;
    do
        code = ovlc_8010DAF8(item, code, arg);
    while (code & 0x400);
    return code;
}

// N64 0x8010F170: the pad port of slot 0x8008FA60: its controller word 0x800A6028[slot] less 1 (0 stays 0).
s32 player_pad_port() {
    u32 v = mem_u32(A_SLOT_CTRL + 4u * mem_u32(A_SLOT_SEL));
    return (s32)(v - (v != 0 ? 1u : 0u));
}

// N64 0x8010F194: picks the pad the menus read (A_PAD_SEL 0x80104CFC) for the current screen 0x800457A4
// (jump tables 0x80154590 by screen - 11, 0x80154610 by game mode):
//  screen 11: player_pad_port() when the screen record's u16 +1458 is 2048, else unchanged;
//  screens 26 / 27: by game mode: 0, 1, 4, 5, 6 -> the controller of entrant 0x800BD948 (in category 0x10000
//    with 5 or more in 0x800A958C, the entrant from ovlc_8010BDF0(that) >> 8 & 3), less 1 when not 0; modes 3
//    (King of the Ring) and 13 -> 5 (all pads); other modes -> 0;
//  screens 28 and 42: 5; screen 30: player_pad_port() when 0x801582A8 is 20758 or 20759, else unchanged;
//  every other screen: 0.
void menu_pad_select() {
    s32 idx = (s16)(mem_u16(A_SCREEN) - 11);
    switch ((u32)idx < 32 ? idx : -1) {
    case 15:   // screens 26, 27
    case 16: {
        s32 mode = ovlc_801091F0();
        switch ((u32)mode < 14 ? mode : -1) {
        case 0: case 1: case 4: case 5: case 6: {
            s32 e;
            if ((mem_u32(A_CATEGORY) & 0x10000) && mem_s16(A_A958C) >= 5)
                e = (s32)((ovlc_8010BDF0(mem_s32(A_BD948)) >> 8) & 3);
            else
                e = mem_s32(A_BD948);
            mem_w32(A_PAD_SEL, (u32)ovlc_8010AD10(e));
            s32 p = mem_s32(A_PAD_SEL);
            if (p != 0)
                mem_w32(A_PAD_SEL, (u32)(p - 1));
            return;
        }
        case 3: case 13:
            mem_w32(A_PAD_SEL, 5);
            return;
        default:
            mem_w32(A_PAD_SEL, 0);
            return;
        }
    }
    case 17:   // screen 28
    case 31:   // screen 42
        mem_w32(A_PAD_SEL, 5);
        return;
    case 19:   // screen 30
        if ((u32)(mem_s32(A_SCREEN_OBJ) - 20758) < 2)
            mem_w32(A_PAD_SEL, (u32)player_pad_port());
        return;
    case 0:    // screen 11
        if (mem_u16(mem_u32(A_SCREEN_REC) + 1458) == 2048)
            mem_w32(A_PAD_SEL, (u32)player_pad_port());
        return;
    default:
        mem_w32(A_PAD_SEL, 0);
        return;
    }
}

// N64 0x8010F2E4: the theme track of the match's winner (string_get_b(roster word, 0), negative read as 0; 0 when
// there is no winner). The winner is A_WINNER 0x8015B810 read per category: Royal Rumble (0x200): 1-4 picks the
// roster name 0x800BD4D0[0x800A3DD8[w - 1].+0]; triple threat (0x04): slot (w & 3) - 1; single (0x01): 1 slot 0,
// 2 slot 1; otherwise 1 slot 0, 2 slot 2 (the other team's first slot).
s32 winner_theme_track() {
    u32 cat = mem_u32(A_CATEGORY);
    s32 name = -1;
    if (cat & 0x200) {
        u32 r = (u32)(mem_s32(A_WINNER) - 1);
        if (r < 4)
            name = mem_u16(A_ROSTER_NAMES + 2u * mem_u32(A_RESULTS_TAB + 28u * r));
    } else if (cat & 0x4) {
        u32 w = mem_u32(A_WINNER) & 3;
        if (w != 0)
            name = mem_s32(A_SLOT_WORD_M1 + 4u * w);
    } else if (cat & 0x1) {
        s32 w = mem_s32(A_WINNER);
        if (w == 1)
            name = mem_s32(A_SLOT_WORD + 0);
        else if (w == 2)
            name = mem_s32(A_SLOT_WORD + 4);
    } else {
        s32 w = mem_s32(A_WINNER);
        if (w == 1)
            name = mem_s32(A_SLOT_WORD + 0);
        else if (w == 2)
            name = mem_s32(A_SLOT_WORD + 8);
    }
    s32 track = 0;
    if (name >= 0) {
        s32 r = string_get_b(name, 0);
        track = r & ((~r) >> 31);   // max(r, 0)
    }
    return track;
}

// N64 0x8010F3FC: the menus' music, once a frame. Step 0x800A872C 42 -> track 10; step 112 -> track 18 (and the
// frame count 0x80147F40 goes up; gfx_sync_reset on its first frame); otherwise the count is cleared and the track
// is by game mode (jump table 0x80154648): 0-5 -> 16, 7 / 8 -> 15, 10 -> 17, else 14; then by screen (0x80154678):
// screen 0 -> none (-1), 1-4 -> 14, 23 -> champ_help_id() (the Championship screen's own track word 0x80102B38),
// 24 -> 8. The track is kept in 0x801581B0 and handed to music_update with fade 4 (tracks 14 and 18) or 32 and
// level 80 (none for -1).
void menu_music_update() {
    s32 step = mem_s32(A_SCENE_STEP);
    s32 track = 14;   // s0
    if (step == 42) {
        track = 10;
    } else if (step == 112) {
        mem_w32(A_MUSIC_FRAMES, mem_u32(A_MUSIC_FRAMES) + 1);
        track = 18;
    } else {
        mem_w32(A_MUSIC_FRAMES, 0);
        s32 mode = ovlc_801091F0();
        switch ((u32)mode < 11 ? mode : -1) {
        case 0: case 1: case 2: case 3: case 4: case 5:
            track = 16;
            break;
        case 7: case 8:
            track = 15;
            break;
        case 10:
            track = 17;
            break;
        default:   // 6, 9 and 11 up
            break;
        }
        s32 screen = mem_s16(A_SCREEN);
        switch ((u32)screen < 25 ? screen : -1) {
        case 0:
            track = -1;
            break;
        case 1: case 2: case 3: case 4:
            track = 14;
            break;
        case 23:
            track = champ_help_id();
            break;
        case 24:
            track = 8;
            break;
        default:
            break;
        }
    }
    if (mem_s32(A_TRACK) != track)
        mem_w32(A_TRACK, (u32)track);
    s32 fade = 32;   // s1
    if (track == 14 || track == 18)
        fade = 4;
    if (mem_s32(A_MUSIC_FRAMES) == 1)
        gfx_sync_reset();
    if (track >= 0)
        music_update((s16)track, fade, 80);
}

// N64 0x8010F558: one frame of the result animation: progress 0x800A110C += step 0x800A1110, and the step grows by
// 2 unless `hold`. -1 (and progress back to 0) once progress reaches 256, else 0.
s32 result_anim_tick(s32 hold) {
    s32 step = mem_s32(A_ANIM_STEP);
    s32 t = mem_s32(A_ANIM_T) + step;
    mem_w32(A_ANIM_T, (u32)t);
    if (hold == 0)
        mem_w32(A_ANIM_STEP, (u32)(step + 2));
    if (t < 256)
        return 0;
    mem_w32(A_ANIM_T, 0);
    return -1;
}

// N64 0x8010F5A0: the league's result step for match record `rec` (no caller in the image: reached through a
// pointer). Phase 1 (not 2): the result 0x80158344 (4 read as 0) of rec's pair (s8 +6, +7) goes in through
// ovlc_8010A0B4; with a result the animation starts (progress 1, step 1, phase 2). Phase 2: once the animation
// ends, the match cursor 0x800A1114 = ovlc_8012FD8C() when not negative (it returns -1), phase 1, the standings
// (ovlc_80145620) are recounted, and when ovlc_80145E38's low 16 bits are not 0 this returns 1 for a cursor >= 0
// else 0. -1 otherwise.
s32 league_result_step(u32 rec) {
    s32 ret = -1;   // s3
    if (mem_s32(A_PHASE) == 2) {
        if (result_anim_tick(0) == 0)
            return -1;
        s32 next = ovlc_8012FD8C();   // s0
        if (next >= 0)
            mem_w32(A_MATCH_IDX, (u32)next);
        mem_w32(A_PHASE, 1);
        ovlc_80145620();
        if ((ovlc_80145E38() & 0xFFFF) != 0)
            ret = (s32)((u32)~next >> 31);
        return ret;
    }
    s32 r = result_no4(mem_s32(A_RESULT));
    ovlc_8010A0B4(mem_s8(rec + 6), mem_s8(rec + 7), r);
    if (r != 0) {
        mem_w32(A_ANIM_T, 1);
        mem_w32(A_ANIM_STEP, 1);
        mem_w32(A_PHASE, 2);
    }
    return ret;
}

// N64 0x8010F688: copies slot `slot`'s 8 result bytes (0x80097FB8 + 8 * slot) to entrant `entrant`'s +4
// (0x800A95A4 + 12 * entrant).
void entrant_results_copy(s32 entrant, s32 slot) {
    mem_copy(A_RESULTS_OUT + 8u * (u32)slot, A_ENTRANTS + 12u * (u32)entrant, 8);
}

// N64 0x8010F6CC: the two-team series' result step (no caller in the image: reached through a pointer). The
// match record `rec` has the two members now fighting at s8 +6 (side A, 0 up) and +7 (side B, from 5 up); the
// next record's +6 / +7 (rec + 14 / + 15) get the next pair: the loser's side sends its next member (result 1:
// B + 1, result 2 (or 0): A + 1, a draw (3): both).
//  Phase 1: with a result (0x80158344, 4 read as 0) it is stored in the record (ovlc_80109FF4), the animation
//    starts (progress 1, step 1, phase 2) and both slots' results are copied to the two entrants.
//  Phase 2: once the animation ends: the next pair as above; if side A has run out (rec + 14 >= 0x800A1100):
//    1, or 2 when side B has run out too (rec + 15 >= 0x800A10FC + 5); if only side B has: 0; else the cursor
//    0x800A1114 moves on, phase 3 and the animation restarts, -1.
//  Phase 3: phase 1 once the animation ends. -1.
s32 series_result_step(u32 rec) {
    s32 ret = -1;   // s3
    s32 phase = mem_s32(A_PHASE);
    if (phase == 3) {
        if (result_anim_tick(0) != 0)
            mem_w32(A_PHASE, 1);
        return ret;
    }
    if (phase == 2) {
        if (result_anim_tick(0) == 0)
            return ret;
        s32 r = result_no4(mem_s32(A_RESULT));
        if (r == 3) {
            mem_w8(rec + 14, (u8)(mem_u8(rec + 6) + 1));
            mem_w8(rec + 15, (u8)(mem_u8(rec + 7) + 1));
        } else if (r == 1) {
            u8 b = (u8)(mem_u8(rec + 7) + 1);
            mem_w8(rec + 14, mem_u8(rec + 6));
            mem_w8(rec + 15, b);
        } else {
            mem_w8(rec + 14, (u8)(mem_u8(rec + 6) + 1));
            mem_w8(rec + 15, mem_u8(rec + 7));
        }
        if (!(mem_s8(rec + 14) < mem_s32(A_DESC_8))) {
            if (mem_s8(rec + 15) < mem_s32(A_DESC_4) + 5)
                return 1;
            return 2;
        }
        if (!(mem_s8(rec + 15) < mem_s32(A_DESC_4) + 5))
            return 0;
        s32 k = mem_s32(A_MATCH_IDX);
        mem_w32(A_ANIM_T, 1);
        mem_w32(A_ANIM_STEP, 1);
        mem_w32(A_PHASE, 3);
        mem_w32(A_MATCH_IDX, (u32)(k + 1));
        return ret;
    }
    if (mem_s32(A_ANIM_T) != 0)
        return ret;
    s32 r = result_no4(mem_s32(A_RESULT));
    if (r == 0)
        return ret;
    ovlc_80109FF4(A_MATCHES + 8u * mem_u32(A_MATCH_IDX), r);
    mem_w32(A_ANIM_T, 1);
    mem_w32(A_ANIM_STEP, 1);
    mem_w32(A_PHASE, 2);
    entrant_results_copy(mem_s8(A_MATCHES + 8u * mem_u32(A_MATCH_IDX) + 6), 0);
    entrant_results_copy(mem_s8(A_MATCHES + 8u * mem_u32(A_MATCH_IDX) + 7), 1);
    return ret;
}

// N64 0x8010F900: the ranking table's result step (tournament flag 0x800A894C & 0x40). Phase 3: phase 1 once the
// animation ends. Otherwise, when not animating and the challenger beat a better-placed entrant (result 1: side A
// 0x800A958E beat side B 0x800A9590; 2 the reverse; the winner's place byte 0x800A97F8[] greater than the
// loser's): every other entrant placed from the loser's place to the winner's moves down one (place 14, out of
// the table, stays), the winner takes the loser's place and the loser moves down one (to 14 from 11 on). Then the
// table is laid out again (ovlc_8012F518(0)) and each item's x, y set to its new place's position (through a
// place -> entrant map on the stack, the original's 20 words at sp + 16) and its mode set (ovlc_8012D2A0 kind 5,
// set 80, clear 160); the animation restarts (progress 1, step 1, phase 3). Always 0. (`rec` is not used.)
s32 ranking_result_step(u32 rec) {
    (void)rec;
    u32 items = mem_u32(A_RANK_ITEMS);   // s3
    s32 win = -1;                        // s2
    s32 lose = 0;                        // s0
    if (mem_s32(A_PHASE) == 3 && result_anim_tick(0) != 0) {
        mem_w32(A_PHASE, 1);
        return 0;
    }
    if (mem_s32(A_ANIM_T) != 0)
        return 0;
    s32 r = result_no4(mem_s32(A_RESULT));
    s32 a, b;
    bool pair = true;
    if (r == 1) {
        a = mem_s16(A_SIDE_A);
        b = mem_s16(A_SIDE_B);
    } else if (r == 2) {
        a = mem_s16(A_SIDE_B);
        b = mem_s16(A_SIDE_A);
    } else {
        a = b = 0;
        pair = false;
    }
    if (pair && mem_u8(A_RANK + (u32)b) < mem_u8(A_RANK + (u32)a)) {
        win = a;
        lose = b;
    }
    if (win < 0)
        return 0;
    s32 place_of[256];   // the original: 20 words at sp + 16, indexed by the item's u8 +97
    for (s32 i = 0; i < mem_s16(A_A958C); i++) {
        u32 it = items + ITEM_SIZE * (u32)i;
        place_of[mem_u8(it + 97)] = i;
        if (i == win || i == lose)
            continue;
        u8 p = mem_u8(A_RANK + (u32)i);
        if (p < mem_u8(A_RANK + (u32)lose))
            continue;
        if (mem_u8(A_RANK + (u32)win) < p)
            continue;
        if (p != 14)
            mem_w8(A_RANK + (u32)i, (u8)(p + 1));
    }
    mem_w8(A_RANK + (u32)win, mem_u8(A_RANK + (u32)lose));
    u8 np = (u8)(mem_u8(A_RANK + (u32)lose) + 1);
    mem_w8(A_RANK + (u32)lose, np);
    if (np >= 11)
        mem_w8(A_RANK + (u32)lose, 14);
    ovlc_8012F518(0);
    for (s32 i = 0; i < mem_s16(A_A958C); i++) {
        u32 it = items + ITEM_SIZE * (u32)i;
        u32 pos = mem_u32(items + ITEM_SIZE * (u32)place_of[mem_u8(it + 97)] + 100);
        mem_wf32(it + 64, (f32)mem_s16(pos + 0));
        pos = mem_u32(items + ITEM_SIZE * (u32)place_of[mem_u8(it + 97)] + 100);
        mem_wf32(it + 68, (f32)mem_s16(pos + 2));
        ovlc_8012D2A0(it, 5, 80, 160);
    }
    mem_w32(A_ANIM_T, 1);
    mem_w32(A_ANIM_STEP, 1);
    mem_w32(A_PHASE, 3);
    return 0;
}

// N64 0x8010FBE4 (with its fragment 0x8010FD18): the line the winner's marker travels in the bracket, into
// out[4] = start x, y, end x, y; returns 1 when side A won (result 0x80158344 == 1), else 0. Geometry from
// ovlc_80147A20 (descriptor 0x800A10F8): s16[6] = side A's point, side B's point, the match's point.
//  The final of a 16-entrant bracket (match 0x800A958A - 2, 9 or more entrants): from the semi-final's match
//    point (bracket index n - 4 for side A, n - 3 for side B, n the low byte of 0x800A958A) to (0, 24).
//  Any other match (index: low byte of 0x800A1114): from the winner's point to the match's point; first the two
//    points' x are made equal (to A's when A's x is negative and below B's or positive and above it, else B's).
s32 bracket_line_get(s16* out) {
    s32 n = mem_s16(A_ENTRANTS_N);
    s16 pt[6];   // sp + 16
    if (mem_s32(A_MATCH_IDX) == n - 2 && !(n < 9)) {
        s32 res = mem_s32(A_RESULT);
        out[3] = 24;
        out[2] = 0;
        s32 ret;
        if (res == 1) {
            ovlc_80147A20(A_ANIM_KIND, (s8)(mem_u8(A_ENTRANTS_N + 1) - 4), pt);
            ret = 1;
        } else {
            ovlc_80147A20(A_ANIM_KIND, (s8)(mem_u8(A_ENTRANTS_N + 1) - 3), pt);
            ret = 0;
        }
        out[0] = pt[4];
        out[1] = pt[5];
        return ret;
    }
    ovlc_80147A20(A_ANIM_KIND, mem_s8(A_MATCH_IDX + 3), pt);
    out[2] = pt[4];
    out[3] = pt[5];
    s32 ax = pt[0];
    s32 bx = pt[2];
    if (ax != bx) {
        if (ax < 0 ? ax < bx : (ax > 0 && bx < ax))
            pt[0] = pt[2];
        else
            pt[2] = pt[0];
    }
    if (mem_s32(A_RESULT) == 1) {
        out[0] = pt[0];
        out[1] = pt[1];
        return 1;
    }
    out[0] = pt[2];
    out[1] = pt[3];
    return 0;
}

// N64 0x8010FD48: places the winner's marker (item 1 of 0x80158FA4's items) along `line` (start x, y, end x, y)
// at progress 0x800A110C / 256 of the path: the x leg first, then the y leg (lengths |dx|, |dy|). Its x is
// + 0x800A9592, its y + 24.0 (a double add).
void bracket_marker_move(const s16* line) {
    s32 x0 = line[0];
    s32 x1 = line[2];
    u32 item = mem_u32(A_ITEMS) + ITEM_SIZE;   // t2
    s32 dx = x0 - x1;
    if (dx < 0)
        dx = -dx;
    s32 y0 = line[1];
    s32 y1 = line[3];
    s32 dy = y0 - y1;
    if (dy < 0)
        dy = -dy;
    s32 p = (s32)((u32)(dx + dy) * mem_u32(A_ANIM_T));
    if (p < 0)
        p += 255;
    s32 d = p >> 8;
    s32 x, y;
    if (d < dx) {
        x = x0 - (x0 - x1) * d / dx;
        y = y0;
    } else {
        if (dy == 0) {
            NM_UNPORTED("div by a zero y leg (start == end; the original hits its break trap)");
            return;
        }
        x = x1;
        y = y0 - (y0 - y1) * (d - dx) / dy;
    }
    mem_wf32(item + 64, (f32)(mem_s16(A_BRACKET_X) + x));
    mem_wf32(item + 68, (f32)((f64)y + 24.0));   // 24.0 is the double at 0x801546E0
}

// N64 0x8010FE8C: the King of the Ring bracket's result step for match record `rec`. Clears the pair
// 0x800A958E / 0x800A9590 to -1 first. Returns the champion (the final's winner) on the frame the tournament
// ends, else -1.
//  Phase 1 (not 2): the result 0x80158344 (3 and 4 read as 0) is stored in the match record (ovlc_80109FF4);
//    with a result the animation starts (progress 1, step 8, phase 2) and item 0's word +232 gets the winner's
//    text id 0x1300 | winner (0x1380 | winner when winner >= 0x800A10FC).
//  Phase 2: once the animation ends the winner moves on: into side B (+7) or A (+6) of the match the bracket
//    names (ovlc_801300F8), then the cursor goes to the next undecided match (ovlc_80130E98(2)); after the final
//    the pair is set to (winner, loser), the cursor to 0x800A958A - 1 and that record gets them as +6 / +7. Phase 1.
//  While animating the marker (item 1) is shown (alpha 255, flags' low nibble cleared) and moved along the line
//  (bracket_marker_move); otherwise hidden (flag 0x1).
s32 bracket_result_step(u32 rec) {
    s16 line[4];   // sp + 16
    s32 champ = -1;   // fp
    s32 win, lose;    // s1, s3
    if (bracket_line_get(line) != 0) {
        win = mem_s8(rec + 6);
        lose = mem_s8(rec + 7);
    } else {
        win = mem_s8(rec + 7);
        lose = mem_s8(rec + 6);
    }
    mem_w16(A_SIDE_A, 0xFFFF);
    mem_w16(A_SIDE_B, 0xFFFF);
    u32 items = mem_u32(A_ITEMS);   // s5
    u32 marker = items + ITEM_SIZE; // s6
    if (mem_s32(A_PHASE) == 2) {
        if (result_anim_tick(0) != 0) {
            u32 to = ovlc_801300F8(mem_s32(A_MATCH_IDX));   // s0
            if (to != 0) {
                if (to & 0x80)
                    mem_w8(A_MATCHES + 8u * (to & 0xF) + 7, (u8)win);
                else
                    mem_w8(A_MATCHES + 8u * (to & 0xF) + 6, (u8)win);
                ovlc_80130E98(2);
            } else {
                mem_w16(A_SIDE_A, (u16)win);
                mem_w16(A_SIDE_B, (u16)lose);
                s32 k = mem_s16(A_ENTRANTS_N) - 1;
                mem_w32(A_MATCH_IDX, (u32)k);
                mem_w8(A_MATCHES + 8u * (u32)k + 6, (u8)win);
                mem_w8(A_MATCHES + 8u * mem_u32(A_MATCH_IDX) + 7, (u8)lose);
                champ = win;
            }
            mem_w32(A_PHASE, 1);
        }
    } else {
        s32 r = mem_s32(A_RESULT);
        s32 res = (u32)(r - 3) < 2 ? 0 : r;   // s0
        ovlc_80109FF4(A_MATCHES + 8u * mem_u32(A_MATCH_IDX), res);
        if (res != 0) {
            mem_w32(A_ANIM_T, 1);
            mem_w32(A_ANIM_STEP, 8);
            mem_w32(A_PHASE, 2);
            mem_w16(items + 232, (u16)(win | 0x1300));
            if (!(win < mem_s32(A_DESC_4)))
                mem_w16(items + 232, (u16)(win | 0x1380));
        }
    }
    if (mem_s32(A_ANIM_T) != 0) {
        u16 f = mem_u16(marker + 74);
        mem_w8(marker + 86, 255);
        mem_w16(marker + 74, (u16)(f & 0xFFF0));
        bracket_marker_move(line);
        return champ;
    }
    mem_w16(marker + 74, (u16)(mem_u16(marker + 74) | 0x1));
    return champ;
}

// N64 0x801100B4 (with its fragment 0x80110200): puts the next match's line-up in the slots' roster word
// 0x800A4038[], name bank 0x800A8958[] and controller 0x800A6028[] from the entrants (ovlc_8010ADC4 / ADF4 / AD10),
// then slot 0's CPU level 0x8009ED10 = option byte 0x800A9468.
//  Category 0x80000 with 2 entrants: `entrant` 0 leaves the slots; otherwise slot 1 (and in tag, slot 2 -> 0 and
//    3 -> 1 too) is moved to slot 0, with its controller.
//  Tag (category 0x02): entrant e's two members 2e and 2e + 1 go to slots 0 and 1, the controller is 2e's.
//  Otherwise entrant e to slot 0 and slot 1's roster word is cleared.
// Also called by the step machine 0x800EA774.
void tournament_lineup_set(s32 entrant) {
    u32 cat = mem_u32(A_CATEGORY);
    if ((cat & 0x80000) && mem_s16(A_ENTRANTS_N) == 2) {
        if (entrant != 0) {
            if (cat & 0x2) {
                u32 w2 = mem_u32(A_SLOT_WORD + 8), b2 = mem_u32(A_SLOT_BANK + 8);
                u32 w3 = mem_u32(A_SLOT_WORD + 12), b3 = mem_u32(A_SLOT_BANK + 12);
                u32 c2 = mem_u32(A_SLOT_CTRL + 8);
                mem_w32(A_SLOT_WORD + 0, w2);
                mem_w32(A_SLOT_BANK + 0, b2);
                mem_w32(A_SLOT_WORD + 4, w3);
                mem_w32(A_SLOT_BANK + 4, b3);
                mem_w32(A_SLOT_CTRL + 0, c2);
            } else {
                u32 w1 = mem_u32(A_SLOT_WORD + 4), b1 = mem_u32(A_SLOT_BANK + 4);
                u32 c1 = mem_u32(A_SLOT_CTRL + 4);
                mem_w32(A_SLOT_WORD + 0, w1);
                mem_w32(A_SLOT_BANK + 0, b1);
                mem_w32(A_SLOT_CTRL + 0, c1);
            }
        }
    } else if (mem_u32(A_CATEGORY) & 0x2) {
        s32 e = entrant * 2;   // s0
        mem_w32(A_SLOT_WORD + 0, (u32)ovlc_8010ADC4((u32)e));
        mem_w32(A_SLOT_BANK + 0, (u32)ovlc_8010ADF4((u32)e));
        s32 e1 = e + 1;        // s1
        mem_w32(A_SLOT_WORD + 4, (u32)ovlc_8010ADC4((u32)e1));
        mem_w32(A_SLOT_BANK + 4, (u32)ovlc_8010ADF4((u32)e1));
        mem_w32(A_SLOT_CTRL + 0, (u32)ovlc_8010AD10(e));
    } else {
        mem_w32(A_SLOT_WORD + 0, (u32)ovlc_8010ADC4((u32)entrant));
        mem_w32(A_SLOT_BANK + 0, (u32)ovlc_8010ADF4((u32)entrant));
        mem_w32(A_SLOT_CTRL + 0, (u32)ovlc_8010AD10(entrant));
        mem_w32(A_SLOT_WORD + 4, 0);
    }
    mem_w16(A_SLOT_LEVEL0, mem_u8(A_OPTIONS));
}

// N64 0x80110254 (with its fragment 0x80110340): the tournament screen's frame (from ovl_c's menu tick 0x80111158).
// Runs the result step of the current match record (0x800A84F8 + 8 * 0x800A1114) by game mode: 3 (King of the
// Ring) the bracket; 15 the ranking table (flag 0x800A894C & 0x40), the bracket, or with 2 entrants just the
// winner of the pair. When the animation is over, in mode 3:
//  - a champion: prompt code 0x800A93C4 = champion, and the step machine's parameter 11 with a title at stake
//    0x800AA084 >= 0 (also clearing 0x8008FA60), else 2; by the descriptor's kind 0x800A10F8: 1 -> step 47 with
//    0x800A9418 = champion and the parameter in 0x800A10D4; 2 -> screen = ovlc_8013B24C(3, 2, 2, champion,
//    screen); else the champion's line-up (tournament_lineup_set) and screen = ovlc_8013B24C(3, 0, param, 0,
//    screen).
//  - no champion yet: unless mode 13 outside category 0x80000, in mode 3 the tournament header is reloaded from
//    the save (category, round count, title) and the tournament saved (save_tournament_store, written to flash);
//    then the next match's pair goes to 0x800A958E / 0x800A9590 and its prompt is shown (ovlc_80130814).
// Then the result 0x80158344 is cleared (outside mode 3 too). Nothing more while the animation runs.
void tournament_screen_frame() {
    s32 res = -1;   // s0
    u32 rec = A_MATCHES + 8u * mem_u32(A_MATCH_IDX);   // s1
    s32 mode = ovlc_801091F0();
    if (mode == 3) {
        res = bracket_result_step(rec);
    } else if (mode == 15) {
        if (mem_u32(A_A894C) & 0x40) {
            res = ranking_result_step(rec);
        } else if (mem_s16(A_ENTRANTS_N) != 2) {
            res = bracket_result_step(rec);
        } else {
            s32 r = mem_s32(A_RESULT);
            mem_w32(A_ANIM_T, 0);
            res = r == 1 ? mem_s16(A_SIDE_A) : mem_s16(A_SIDE_B);
        }
    }
    if (mem_s32(A_ANIM_T) != 0)
        return;
    s32 m = ovlc_801091F0();   // s1
    if (m == 3) {
        if (res >= 0) {
            s32 title = mem_s32(A_TITLE_SEL);
            mem_w32(A_PROMPT_CODE, (u32)res);
            s32 param;
            if (title >= 0) {
                mem_w32(A_SLOT_SEL, 0);
                param = 11;
            } else {
                param = 2;
            }
            s32 kind = mem_s32(A_ANIM_KIND);
            if (kind == 1) {
                mem_w32(A_SCENE_STEP, 47);
                mem_w32(A_SCENE_FLAGS, (u32)res);
                mem_w32(A_PROMPT_PARAM, (u32)param);
            } else if (kind == 2) {
                s32 code = mem_s32(A_PROMPT_CODE);
                mem_w16(A_SCREEN, (u16)ovlc_8013B24C(3, 2, 2, code, mem_s16(A_SCREEN)));
            } else {
                tournament_lineup_set(res);
                mem_w16(A_SCREEN, (u16)ovlc_8013B24C(3, 0, param, 0, mem_s16(A_SCREEN)));
            }
        } else {
            if (ovlc_801091F0() != 13 || (mem_u32(A_CATEGORY) & 0x80000)) {
                if (ovlc_801091F0() == m) {
                    save_tournament_header_load();
                    save_tournament_store();
                }
            }
            u32 k = mem_u32(A_MATCH_IDX);
            mem_w16(A_SIDE_A, (u16)(s16)mem_s8(A_MATCHES + 8u * k + 6));
            mem_w16(A_SIDE_B, (u16)(s16)mem_s8(A_MATCHES + 8u * k + 7));
            ovlc_80130814();
        }
    }
    mem_w32(A_RESULT, 0);
}

// N64 0x801104A0 (with its fragment 0x801104E8, which the group split off): shows text `text` (when >= 0) at
// x 360 (`right` > 0) or 440, y 208, attr 48, flags 256 (text_item_add), and reads the menu pad's buttons pressed
// 0x8010663E: -1 for 0x2000 (Z in libultra's mask), else 1 for 0x0002 (C-left), else 0. The second argument is
// overwritten unread.
s32 prompt_text_buttons(s32 text, s32 unused, s32 right) {
    (void)unused;
    s32 x = right > 0 ? 360 : 440;
    if (text >= 0)
        text_item_add((u32)text, x, 208, 48, 256);
    u32 p = mem_u16(A_MENU_PRESSED);
    if (p & 0x2000)
        return -1;
    if (p & 0x2)
        return 1;
    return 0;
}

}  // namespace nm
