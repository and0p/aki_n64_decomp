// ovl_c 0x80108C54-0x8010A070 (menus, match set-up): the menu overlay's per-frame update and its exit into the game
// thread's overlay flags, line-up / entrant resets, the wrestler-select roster-group carousel (screens 26 / 27), the
// scrolling of screen 10, and the last fall's result record. Static decomp from the asm (ovl_c IDA build), not yet run
// against a recording; nothing calls these yet.
#include "nm_ovlc_03.h"
#include "nm_libultra.h"
#include "nm_ovla_05.h"
#include "nm_ovla_07.h"
#include "nm_ovlc_02.h"

namespace nm {

namespace {

enum : u32 {
    // main segment
    A_EXIT = 0x800457A0,          // s32: the menu's exit code (non-zero makes the menu loop 0x80111158 return)
    A_SCREEN = 0x800457A4,        // s16: the current menu screen (index into SCREENS)
    A_LINEUP_COUNT = 0x800457AC,  // s32: line-up length; the match copies it to 0x80159210 (elimination entrants)
    A_GAME_FLAGS = 0x800A10B0,    // u32: game_thread's overlay flags (0x1 clear: ovl_b next; 0x8 clear: ovl_c;
                                  //      0x40: ovl_d; 0x2 clear: the match overlay)
    A_CAM_STAGE = 0x800A3E31,     // s8: camera fly-in stage: 0 none, 1 start, 2 running; negative = jump to
                                  //      CAM_JUMPS[~stage] at once
    A_FALL_RECS = 0x800A84B4,     // 12-byte fall records, indexed by the fall count (so the last fall's): s16 +0
                                  //      minutes, +2 seconds (0x800A84C0 is fall 0's in nm_frame.cpp)
    A_MATCHES = 0x800A84F8,       // 16 x 8 bytes: the tournament's matches (nm_ovla_09.cpp)
    A_STEP = 0x800A872C,          // s32: the menu transition step (0 = none)
    A_LINEUP_BANK = 0x800A9358,   // u8[101]: line-up attire / bank bytes (the match's run_in_e8)
    A_CAM_SCREEN = 0x800A9460,    // u8 / s8: screen the fly-in starts on (also picks CAM_FROM_SCREEN)
    A_CAM_PATH = 0x800A9461,      // s8: CAM_PATHS index (>= 0), else CAM_FROM_SCREEN by A_CAM_SCREEN
    A_GAME_MODE = 0x800A9578,     // s8: game mode (0 Exhibition, 2 Pay Per View, 8 Championship; match_rules.md)
    A_GROUP = 0x800A9586,         // s16: roster group shown on the wrestler-select pages (0-11)
    A_ROWS = 0x800A958A,          // s16: screen 10's row / entry count (saved with the tournament; nm_ovla_09)
    A_CUR_ROW = 0x800A958E,       // s16: screen 10's first cursor (a match's entrant +6 byte; nm_ovla_16 step 48)
    A_CUR_COL = 0x800A9590,       // s16: screen 10's second cursor (the match's +7 byte)
    A_SCROLL_X = 0x800A9592,      // s16: horizontal scroll / slide offset (pages 26 / 27, screen 10)
    A_SCROLL_Y = 0x800A9594,      // s16: screen 10's vertical scroll
    A_VEL_X = 0x800A9596,         // s16: A_SCROLL_X's velocity (0 = at rest)
    A_VEL_Y = 0x800A9598,         // s16: A_SCROLL_Y's velocity
    A_GROUP_PTR = 0x800A959C,     // u32: the shown roster group's record (ROSTER_GROUPS + 56 * group)
    A_ENTRANTS = 0x800A95A0,      // 12-byte entrants: u16 +0 roster word, u8 +2, then the 8-byte record at +4
    A_ROSTER_GROUPS = 0x800A9990, // 12 x 56 bytes: the roster groups (u16 +0x24 member count)
    A_BD948 = 0x800BD948,         // s32: cleared with the entrants (meaning not known)
    A_CAM_FRAMES = 0x800BD950,    // s32: frames since the camera fly-in started (cleared when it ends)
    A_LINEUP_NAME = 0x800BD4D0,   // s16[101]: line-up name ids (the match's ally_id)
    // ovl_a bss
    A_BACKDROP = 0x800F2970,      // s8: the menu backdrop objects are loaded (ovlc_80146574 frees them)
    A_FADE = 0x801056D0,          // s32: screen fade level (0 clear; +-255 full)
    // ovl_c data / bss
    T_CAM_PATHS = 0x80147EE0,     // {s16 from, s16 to} camera positions by A_CAM_PATH
    T_CAM_FROM_SCREEN = 0x80147EFC,  // {s16 from, s16 to} by A_CAM_SCREEN (overlaps T_CAM_JUMPS from entry 5)
    T_CAM_JUMPS = 0x80147F10,     // {s16 from, s16 to} by ~A_CAM_STAGE: (12, 1), (50, 52), (50, 53), (50, 54)
    A_PAGES_SLIDING = 0x80147F20, // s32: set to 1 by roster_pages_slide_to; roster_pages_matrices' argument
    A_CAM_PENDING = 0x80147F2C,   // s32: a fly-in is to start from screen 1 (0 in the image; set elsewhere)
    T_STRIP_PAGES = 0x80147F30,   // s16[7]: screen 10 strip offsets 360, 240, 120, 0, -120, -240, -360
    A_DL_BASE = 0x8015562C,       // u32: two display-list buffers of 36864 bytes
    A_DL = 0x80155630,            // u32: the display-list write pointer
    A_DL_INDEX = 0x80155634,      // s32: which buffer (0 / 1) is being built
    A_DL2_BASE = 0x80155638,      // u32: two 20480-byte buffers (a second list or vertex pool)
    A_CAM_SAVED_SCREEN = 0x80155620,  // s16: the screen to return to when the fly-in ends
    A_FOCUS_ITEM = 0x801581A8,    // u32: the current screen's focused item (items + 136 * cursor)
    A_PULSE = 0x801581C2,         // u8: highlight pulse 0-254 (triangle wave from A_PULSE_PHASE)
    A_PULSE_PHASE = 0x80158200,   // u8: pulse phase: -4 a frame, -16 while bit 0x80 is set
    A_DL2 = 0x80158328,           // u32: the current second buffer
    A_SCREENS = 0x80158360,       // 43 x 312-byte screen records (nm_ovlc_02.cpp)
    A_B9E4 = 0x8015B9E4,          // s32: cleared with the entrants (meaning not known)
    // Stand-in for the original's stack buffer (menu_frame sp+24; the callees take an N64 address).
    A_STACK_XFORM = 0x807FFC00,   // 28 bytes: an item's transform record
};

// A screen record (312 bytes; the fields this file uses).
enum : u32 {
    SCR_TEMPLATE = 0,             // u32: template; u8 +4 = item count
    SCR_CURSOR = 4,               // s16: focused item
    SCR_VISIBLE = 10,             // s16: set while the roster pages slide
    SCR_X = 12,                   // s16: horizontal offset
    SCR_14 = 14,                  // s16
    SCR_18 = 18,                  // s16
    SCR_ITEMS = 20,               // u32: the item records (136 bytes each)
    SCR_92 = 92,                  // u32: cleared when the screen is not shown
    SCR_MTX = 116,                // f32[16]: the screen's matrix (roster pages)
    SCR_SIZE = 312,
};

// An item record (136 bytes; the fields this file uses).
enum : u32 {
    IT_X = 64, IT_Y = 68,         // f32 position
    IT_96 = 96,                   // u16 (screen 10 item 19: row / 14 + 3072)
    IT_FLAGS = 98,                // u16: bit 0x8000 while scrolling; screen 10 rows: 1 = outside the window
    IT_TEMPLATE = 100,            // u32: the item's template (s16 +0 = its base x)
    IT_SIZE = 136,
};

constexpr u32 SCREEN_10 = A_SCREENS + 10 * SCR_SIZE;  // 0x80158F90
constexpr u32 SCREEN_26 = A_SCREENS + 26 * SCR_SIZE;  // 0x8015A310
constexpr u32 SCREEN_27 = A_SCREENS + 27 * SCR_SIZE;  // 0x8015A448

inline u32 screen_rec(s32 i) { return A_SCREENS + (u32)i * SCR_SIZE; }

// The other roster page: 27 when the current screen is 26, else 26 ((-(s == 26) & 27) | 26).
inline s32 other_page(s32 screen) { return (s32)((-(u32)(screen == 26) & 0x1Bu) | 0x1Au); }

// Host bridge: mtx_rotate_xyz (guPositionF-shaped) writes 16 floats at the original's N64 address.
void mtx_position_at(u32 dst, f32 r, f32 p, f32 h, f32 s, f32 x, f32 y, f32 z) {
    f32 m[16];
    mtx_rotate_xyz(m, r, p, h, s, x, y, z);
    for (u32 i = 0; i < 16; i++)
        mem_wf32(dst + 4 * i, m[i]);
}

// The snap used by screen10_grid_scroll: v - v % 14 (C remainder, toward zero), as a 16-bit store.
inline void snap14(u32 a) {
    const u16 raw = mem_u16(a);
    const s32 v = (s16)raw;
    mem_w16(a, (u16)(raw - (u16)(v % 14)));
}

}  // namespace

// N64 0x80108C54: one frame of the menu overlay. Returns 0, or -1 once the exit code is set (the overlay returns to
// game_thread with its flags set).
//  1. The highlight pulse: phase 0x80158200 -= 4 (16 while bit 0x80 is set); pulse 0x801581C2 = phase * 2, or
//     (255 - phase) * 2 while bit 0x80 is set: a fall over ~32 frames, then a quick rise.
//  2. Swaps the display-list buffers (index ^= 1): list = base + index * 36864, second buffer 0x80158328 = base2 +
//     index * 20480; the list starts with an end-list word pair (0xDF000000 0, G_ENDDL) and the pointer moves past it.
//  3. A pending fly-in (0x80147F2C): from screen 1, the screen becomes (s8)0x800A9460, ovlc_8012D2EC(it), stage 1,
//     path index 0x800A9461 = 0x800A9460 + 4, and the backdrop's nodes are shown (ovlc_80146610(1)) if loaded. On
//     screens >= 2 the request is dropped; on screen 0 (or below) it stays pending.
//  4. With a fly-in stage: frame counter 0x800BD950 + 1; a negative stage jumps the camera (cam_path_restart with
//     T_CAM_JUMPS[~stage]) and ends; stage 1 starts the path (T_CAM_PATHS[0x800A9461], or T_CAM_FROM_SCREEN by
//     0x800A9460 when that is negative), saves the screen and shows screen 41 meanwhile, stage 2; later stages run
//     cam_path_start(-1, -1) until it returns 0, then restore the saved screen. Each non-negative stage first runs
//     ovlc_801463F0. Without a stage: the menu loop ovlc_80111158 (input and transition steps).
//  5. 0x801581A8 = the current screen's focused item. Each of the 43 screens: shown flag 1 for the current screen,
//     | 0x10 for screens 38 / 39 (always drawn); menu_screen_update; a screen that is neither drawn nor flagged gets
//     +92 cleared; otherwise each item: flags = menu_item_flags, menu_item_animate into a transform record, then the
//     item's draw ovlc_80107498.
//  6. With no exit and no transition step, the fade 0x801056D0 moves toward 0 (-32 a frame from above, +16 from
//     below). Then ovlc_80117A84(&list, fade) and ovlc_8011A81C(&list, screen) draw into the list.
//  7. No exit: res_cache_age (the resource cache's per-frame ageing), return 0. An exit sets game_thread's flags
//     0x800A10B0 (jump table 0x80153F50, exit + 10): -10 -> 2, -9 -> 24, -8 / -4 -> 34, -7 -> 64, -6 -> 1 and
//     g_match_type |= 0x2000000 (ending on the clock by falls), -5 -> 1 and g_match_type |= 0x8000000, -3 -> 6,
//     -1 -> 3, anything else (-2, positive) -> 18. By game_thread's tests (nm_main_objects_draw.cpp) flag 0x2 clear
//     means the match overlay loads next (24, 64, 1), 0x40 loads ovl_d first (64), 0x1 clear runs ovl_b (the
//     story overlay) on the next pass and 0x8 clear runs these menus again; what 0x4 / 0x10 / 0x20 mean is not
//     known. Then the backdrop is freed (ovlc_80146574, ovlc_80146610(0), 0x800F2970 = 0) if loaded; return -1.
s32 menu_frame() {
    // 1. the pulse
    {
        const u8 ph = mem_u8(A_PULSE_PHASE);
        mem_w8(A_PULSE_PHASE, (u8)((ph & 0x80) ? ph - 16 : ph - 4));
        const u8 p = mem_u8(A_PULSE_PHASE);
        mem_w8(A_PULSE, (u8)((p & 0x80) ? (255 - p) << 1 : p << 1));
    }

    // 2. the display-list buffers
    const u32 pending = mem_u32(A_CAM_PENDING);
    {
        const u32 idx = mem_u32(A_DL_INDEX) ^ 1;
        const u32 dl = mem_u32(A_DL_BASE) + idx * 36864;
        mem_w32(A_DL_INDEX, idx);
        const u32 dl2 = mem_u32(A_DL2_BASE) + idx * 20480;
        mem_w32(A_DL, dl);
        mem_w32(dl + 4, 0);
        mem_w32(A_DL, dl + 8);
        mem_w32(A_DL2, dl2);
        mem_w32(dl + 0, 0xDF000000);  // G_ENDDL
    }

    // 3. a pending fly-in
    if (pending != 0) {
        const s32 scr = mem_s16(A_SCREEN);
        if (scr == 1) {
            const s32 start = (s8)mem_u8(A_CAM_SCREEN);
            mem_w16(A_SCREEN, (u16)start);
            ovlc_8012D2EC(start);
            const u8 cs = mem_u8(A_CAM_SCREEN);
            const s8 backdrop = mem_s8(A_BACKDROP);
            mem_w8(A_CAM_STAGE, 1);
            mem_w32(A_CAM_PENDING, 0);
            mem_w8(A_CAM_PATH, (u8)(cs + 4));
            if (backdrop != 0)
                ovlc_80146610(1);
        } else if (!(scr < 2)) {
            mem_w32(A_CAM_PENDING, 0);
        }
    }

    // 4. the camera fly-in, or the menu loop
    const s8 stage = mem_s8(A_CAM_STAGE);
    if (stage != 0) {
        mem_w32(A_CAM_FRAMES, mem_u32(A_CAM_FRAMES) + 1);
        if (stage < 0) {
            const u32 e = T_CAM_JUMPS + 4u * (u32)~(s32)stage;
            cam_path_restart(mem_s16(e), mem_s16(e + 2));
            mem_w8(A_CAM_STAGE, 0);
            mem_w32(A_CAM_FRAMES, 0);
        } else {
            ovlc_801463F0();
            if (mem_s8(A_CAM_STAGE) == 1) {
                const s8 path = mem_s8(A_CAM_PATH);
                u32 e;
                if (path >= 0)
                    e = T_CAM_PATHS + 4u * (u32)(s32)path;
                else
                    e = T_CAM_FROM_SCREEN + 4u * (u32)(s32)mem_s8(A_CAM_SCREEN);
                cam_path_restart(mem_s16(e), mem_s16(e + 2));
                const u16 saved = mem_u16(A_SCREEN);
                const u8 st = mem_u8(A_CAM_STAGE);
                mem_w16(A_SCREEN, 41);
                mem_w16(A_CAM_SAVED_SCREEN, saved);
                mem_w8(A_CAM_STAGE, (u8)(st + 1));
            } else if (cam_path_start(-1, -1) == 0) {
                const u16 saved = mem_u16(A_CAM_SAVED_SCREEN);
                mem_w8(A_CAM_STAGE, 0);
                mem_w32(A_CAM_FRAMES, 0);
                mem_w16(A_SCREEN, saved);
            }
        }
    } else {
        ovlc_80111158();
    }

    // 5. every screen's items
    {
        const u32 cur = screen_rec(mem_s16(A_SCREEN));
        mem_w32(A_FOCUS_ITEM, mem_u32(cur + SCR_ITEMS) + (u32)(s32)mem_s16(cur + SCR_CURSOR) * IT_SIZE);
    }
    for (s32 s = 0; s < 43; s++) {
        const u32 scr = screen_rec(s);
        u32 flags = (s == mem_s16(A_SCREEN)) ? 1u : 0u;
        if ((u32)(s - 38) < 2)
            flags |= 0x10;
        if (menu_screen_update(scr, flags, s) == 0 && flags == 0) {
            mem_w32(scr + SCR_92, 0);
            continue;
        }
        u32 item = mem_u32(scr + SCR_ITEMS);
        if (mem_u8(mem_u32(scr + SCR_TEMPLATE) + 4) == 0)
            continue;
        s32 i = 0;
        do {
            const u32 f = menu_item_flags(i, item, scr, flags);
            // The sixth argument (i + 2 * s, at sp+20) is not read by menu_item_animate.
            menu_item_animate(item, f, A_STACK_XFORM, 0.0f /* 0x80155640 */, scr, i + 2 * s);
            ovlc_80107498(item, A_STACK_XFORM, f, i, s);
            i++;
            item += IT_SIZE;
        } while (i < (s32)mem_u8(mem_u32(scr + SCR_TEMPLATE) + 4));
    }

    // 6. the fade, then the overlays drawn into the list
    if (mem_u32(A_EXIT) == 0 && mem_u32(A_STEP) == 0) {
        s32 f = mem_s32(A_FADE);
        if (f > 0) {
            f -= 32;
            mem_w32(A_FADE, (u32)f);
            if (f < 0)
                mem_w32(A_FADE, 0);
        } else {
            f += 16;
            mem_w32(A_FADE, (u32)f);
            if (f > 0)
                mem_w32(A_FADE, 0);
        }
    }
    ovlc_80117A84(A_DL, mem_s32(A_FADE));
    ovlc_8011A81C(A_DL, mem_s16(A_SCREEN));

    // 7. the exit
    const s32 exit = mem_s32(A_EXIT);
    if (exit == 0) {
        res_cache_age();
        return 0;
    }
    switch (exit) {
    case -10: mem_w32(A_GAME_FLAGS, 2); break;
    case -9: mem_w32(A_GAME_FLAGS, 24); break;
    case -8:
    case -4: mem_w32(A_GAME_FLAGS, 34); break;
    case -7: mem_w32(A_GAME_FLAGS, 64); break;
    case -6: {
        const u32 mt = g_match_type;
        mem_w32(A_GAME_FLAGS, 1);
        g_match_type = mt | match_type::Demo;
        break;
    }
    case -5: {
        const u32 mt = g_match_type;
        mem_w32(A_GAME_FLAGS, 1);
        g_match_type = mt | match_type::Headless;
        break;
    }
    case -3: mem_w32(A_GAME_FLAGS, 6); break;
    case -1: mem_w32(A_GAME_FLAGS, 3); break;
    default: mem_w32(A_GAME_FLAGS, 18); break;  // -2 (0x80109170) and anything outside -10..-1
    }
    if (mem_s8(A_BACKDROP) != 0) {
        ovlc_80146574();
        ovlc_80146610(0);
        mem_w8(A_BACKDROP, 0);
    }
    return -1;
}

// N64 0x801091F0: the game mode byte 0x800A9578 (s8; 0 Exhibition, 2 Pay Per View, 8 Championship, ...).
s32 game_mode_get() { return mem_s8(A_GAME_MODE); }

// N64 0x801091FC: empties the line-up: count 0x800457AC = 0 and all 101 entries' name id (s16 0x800BD4D0) and bank
// byte (0x800A9358) = 0. The match takes its elimination entrants from these (elimination_record).
void lineup_clear() {
    mem_w32(A_LINEUP_COUNT, 0);
    for (u32 i = 0; i < 101; i++) {
        mem_w16(A_LINEUP_NAME + 2 * i, 0);
        mem_w8(A_LINEUP_BANK + i, 0);
    }
}

// N64 0x80109238: an entrant's 8-byte record at its +4 to the defaults: +0 = 255, +1..+5 = 50, +6 / +7 = 0 (stored
// +0, +1, +4, +2, +3, +5, +6, +7). What the bytes are is not known (255 / 50 look like starting values; a guess).
void entrant_stats_default(u32 rec) {
    mem_w8(rec + 0, 255);
    mem_w8(rec + 1, 50);
    mem_w8(rec + 4, 50);
    mem_w8(rec + 2, 50);
    mem_w8(rec + 3, 50);
    mem_w8(rec + 5, 50);
    mem_w8(rec + 6, 0);
    mem_w8(rec + 7, 0);
}

// N64 0x80109264: empties entrants 0-49 (0x800A95A0, 12 bytes each): roster word -1 and byte +2 -1
// (ovlc_8010ABD8), the record at +4 to its defaults; then 0x800BD948 = 0 and 0x8015B9E4 = 0.
void entrants_reset_all() {
    u32 rec = A_ENTRANTS + 4;
    for (s32 i = 0; i < 50; i++) {
        ovlc_8010ABD8(i, -1, -1);
        entrant_stats_default(rec);
        rec += 12;
    }
    mem_w32(A_BD948, 0);
    mem_w32(A_B9E4, 0);
}

// N64 0x801092CC: the same for entrants 1-49 only (entrant 0 kept; the two words are left alone).
void entrants_reset_from_1() {
    u32 rec = A_ENTRANTS + 12 + 4;
    for (s32 i = 1; i < 50; i++) {
        ovlc_8010ABD8(i, -1, -1);
        entrant_stats_default(rec);
        rec += 12;
    }
}

// N64 0x80109324: the two wrestler-select roster pages' matrices (screens 26 and 27, +116): mtx_rotate_xyz
// (guPositionF-shaped: angles 0, 0, 180, scale 1.0, position x, 214, -900). With `sliding` (0x80147F20) x = the
// page's offset (+12) - the slide 0x800A9592 (as doubles, then single); without, x = 0.
void roster_pages_matrices(s32 sliding) {
    if (sliding != 0) {
        f32 x = (f32)((f64)mem_s16(SCREEN_26 + SCR_X) - (f64)mem_s16(A_SCROLL_X));
        mtx_position_at(SCREEN_26 + SCR_MTX, 0.0f, 0.0f, 180.0f, 1.0f, x, 214.0f, -900.0f);
        x = (f32)((f64)mem_s16(SCREEN_27 + SCR_X) - (f64)mem_s16(A_SCROLL_X));
        mtx_position_at(SCREEN_27 + SCR_MTX, 0.0f, 0.0f, 180.0f, 1.0f, x, 214.0f, -900.0f);
    } else {
        mtx_position_at(SCREEN_26 + SCR_MTX, 0.0f, 0.0f, 180.0f, 1.0f, 0.0f, 214.0f, -900.0f);
        mtx_position_at(SCREEN_27 + SCR_MTX, 0.0f, 0.0f, 180.0f, 1.0f, 0.0f, 214.0f, -900.0f);
    }
}

// N64 0x801094B8: one frame of the roster pages' slide: the offset 0x800A9592 accelerates toward 0 (its velocity
// 0x800A9596 changes by 6 a frame: +6 while the offset is negative, -6 while positive); once it reaches or crosses
// 0 both are cleared. Both pages' +10 = 1 while the velocity is non-zero, else 0. Then the matrices
// (roster_pages_matrices(0x80147F20)).
void roster_pages_slide_step() {
    const s16 off = mem_s16(A_SCROLL_X);
    if (off != 0) {
        bool stop;
        if (off < 0) {
            const u16 vel = (u16)(mem_u16(A_VEL_X) + 6);
            mem_w16(A_VEL_X, vel);
            const s16 nv = (s16)(off + vel);
            mem_w16(A_SCROLL_X, (u16)nv);
            stop = !(nv < 0);
        } else {
            const u16 vel = (u16)(mem_u16(A_VEL_X) - 6);
            mem_w16(A_VEL_X, vel);
            const s16 nv = (s16)(off + vel);
            mem_w16(A_SCROLL_X, (u16)nv);
            stop = !(nv > 0);
        }
        if (stop) {
            mem_w16(A_SCROLL_X, 0);
            mem_w16(A_VEL_X, 0);
        }
    }
    if (mem_s16(A_VEL_X) != 0) {
        mem_w16(SCREEN_26 + SCR_VISIBLE, 1);
        mem_w16(SCREEN_27 + SCR_VISIBLE, 1);
    } else {
        mem_w16(SCREEN_26 + SCR_VISIBLE, 0);
        mem_w16(SCREEN_27 + SCR_VISIBLE, 0);
    }
    roster_pages_matrices(mem_s32(A_PAGES_SLIDING));
}

// N64 0x8010958C: steps the shown roster group 0x800A9586 by `dir` (< 0 back, else forward), wrapping 0-11, until
// ovlc_801371EC says the group has a pickable member; 0x800A959C = its record (0x800A9990 + 56 * group). The
// velocity 0x800A9596 is cleared first. For dir 1 / -1 the pages slide: offset 0x800A9592 = 96 * dir, the other page
// (27 if the screen is 26, else 26) gets x 0 and the current page x = the offset, both pages' +14 / +18 cleared, and
// the matrices are set (roster_pages_matrices(0x80147F20)). Returns the other page then, else the current screen.
s32 roster_group_step(s32 dir) {
    s32 ret = mem_s16(A_SCREEN);
    mem_w16(A_VEL_X, 0);
    do {
        if (dir < 0) {
            const u16 g = (u16)(mem_u16(A_GROUP) - 1);
            mem_w16(A_GROUP, g);
            if ((s16)g < 0)
                mem_w16(A_GROUP, 11);
        } else {
            const u16 g = (u16)(mem_u16(A_GROUP) + 1);
            mem_w16(A_GROUP, g);
            if (!((s16)g < 12))
                mem_w16(A_GROUP, 0);
        }
    } while (ovlc_801371EC(mem_s16(A_GROUP)) == 0);
    mem_w32(A_GROUP_PTR, A_ROSTER_GROUPS + (u32)(s32)mem_s16(A_GROUP) * 56);
    if (dir == 1 || dir == -1) {
        const s32 sliding = mem_s32(A_PAGES_SLIDING);
        const s32 cur = mem_s16(A_SCREEN);
        mem_w16(A_SCROLL_X, (u16)(dir * 96));
        ret = other_page(cur);
        const u32 other = screen_rec(ret);
        const u32 curr = screen_rec(cur);
        mem_w16(other + SCR_X, 0);
        mem_w16(curr + SCR_X, mem_u16(A_SCROLL_X));
        mem_w16(curr + SCR_18, 0);
        mem_w16(curr + SCR_14, 0);
        mem_w16(other + SCR_18, 0);
        mem_w16(other + SCR_14, 0);
        roster_pages_matrices(sliding);
    }
    return ret;
}

// N64 0x8010972C: starts the roster pages sliding toward group `group`: 0x80147F20 = 1; the slide offset
// 0x800A9592 = -96 when group - shown group (0x800A9586) is in -6..5, else 96 (the shorter way round the 12, a
// guess); the other page's x = 0 and the current page's x = the offset. Does not change the shown group. Returns the
// other page (27 if the screen is 26, else 26).
s32 roster_pages_slide_to(s32 group) {
    const s32 scr = mem_s16(A_SCREEN);
    mem_w32(A_PAGES_SLIDING, 1);
    const s32 shown = mem_s16(A_GROUP);
    const s32 other = other_page(scr);
    const s32 d = group - shown;
    s32 off;
    if (d >= 0)
        off = (d < 6) ? -96 : 96;
    else
        off = (d < -6) ? 96 : -96;
    mem_w16(A_SCROLL_X, (u16)off);
    mem_w16(screen_rec(other) + SCR_X, 0);
    const s32 cur = mem_s16(A_SCREEN);
    mem_w16(screen_rec(cur) + SCR_X, mem_u16(A_SCROLL_X));
    return other;
}

// N64 0x801097E8: moves the s16 position *pos back into [lo, hi]: below lo the s16 velocity *vel grows by 8 a frame
// and is added; above hi it shrinks by 8 a frame. On reaching or passing the bound the position is set to it and
// the velocity cleared; inside the range the velocity is cleared.
void scroll_spring(s32 lo, s32 hi, u32 pos, u32 vel) {
    const s32 p = mem_s16(pos);
    if (p < lo) {
        const u16 v = (u16)(mem_u16(vel) + 8);
        mem_w16(vel, v);
        const u16 np = (u16)(mem_u16(pos) + v);
        mem_w16(pos, np);
        if ((s16)np < lo)
            return;
        mem_w16(pos, (u16)lo);
        mem_w16(vel, 0);
    } else if (hi < p) {
        const u16 v = (u16)(mem_u16(vel) - 8);
        mem_w16(vel, v);
        const u16 np = (u16)(mem_u16(pos) + v);
        mem_w16(pos, np);
        if (hi < (s16)np)
            return;
        mem_w16(pos, (u16)hi);
        mem_w16(vel, 0);
    } else {
        mem_w16(vel, 0);
    }
}

// N64 0x80109878: places screen 10's strip by the scroll 0x800A9592: item 0 at (scroll, 24.0); items 1-18 at x =
// scroll + their template's base x; with 9 rows (0x800A958A == 9) items 9-16 are moved 120 further left.
void screen10_strip_place() {
    const u32 items = mem_u32(SCREEN_10 + SCR_ITEMS);
    mem_wf32(items + IT_X, (f32)mem_s16(A_SCROLL_X));
    mem_wf32(items + IT_Y, 24.0f);
    u32 it = mem_u32(SCREEN_10 + SCR_ITEMS) + IT_SIZE;
    for (s32 i = 1; i < 19; i++, it += IT_SIZE) {
        f32 x = (f32)(mem_s16(A_SCROLL_X) + mem_s16(mem_u32(it + IT_TEMPLATE)));
        mem_wf32(it + IT_X, x);
        if (mem_s16(A_ROWS) == 9 && i >= 9 && i < 17) {
            x = x - 120.0f;
            mem_wf32(it + IT_X, x);
        }
    }
}

// N64 0x80109928: one frame of screen 10's strip scroll toward page `page` (offset T_STRIP_PAGES[page]: 360, 240,
// 120, 0, -120, -240, -360) with scroll_spring on 0x800A9592 / 0x800A9596; the strip is re-placed while it moved
// this frame or still moves. Returns -1 while moving, 0 at rest.
s32 screen10_strip_scroll(s32 page) {
    const s32 target = mem_s16(T_STRIP_PAGES + 2u * (u32)page);
    const s16 was = mem_s16(A_VEL_X);
    scroll_spring(target, target, A_SCROLL_X, A_VEL_X);
    if (was != 0 || mem_s16(A_VEL_X) != 0)
        screen10_strip_place();
    return -(s32)(mem_s16(A_VEL_X) != 0);
}

// N64 0x801099A4: one frame of screen 10's grid scroll (cells 14 units; only with 9 or more rows, 0x800A958A,
// else 0). The vertical scroll 0x800A9594 follows the first cursor 0x800A958E and the horizontal 0x800A9592 the
// second 0x800A9590 (each when >= 0): scroll_spring into [(c - 5) * 14, (c - 2) * 14], or [(c - 16) * 14,
// (c - 16) * 14] when both cursors are >= 16; at rest a scroll snaps to a multiple of 14 (toward zero). Both are
// clamped to 0..(rows - 8) * 14 (clamping stops the velocity). Then, with r = scroll y / 14 and c = scroll x / 14:
// item 19 +96 = r + 3072. If nothing moved (both velocities 0 before and after) returns 0. Else: item 0 at
// (26 - x % 14, 28 - y % 14) and its +98 = r << 4 | c; item 18 (column headers) x = -30 - x, +98 = c (| 0x8000
// while moving); item 17 (row headers) y = -28 - y, +98 = r (| 0x8000 while moving); rows 1..n: y = 14 * (i - 1)
// - 21 - y and +98 = 1 outside the window (rows r..r+7, r-1..r+8 while moving vertically), else 0. Returns -1
// with item 0's +98 | 0x8000 while either scroll moves, else 0.
// A round-robin results grid (rows and columns are entrants; the cursors are a match's two entrants) is a guess.
s32 screen10_grid_scroll() {
    const u32 items = mem_u32(SCREEN_10 + SCR_ITEMS);     // s3 (read on entry)
    if (mem_s16(A_ROWS) < 9)
        return 0;
    s32 lo_off = -5, hi_off = -2;                         // s1, s2
    if (!(mem_s16(A_CUR_ROW) < 16) && !(mem_s16(A_CUR_COL) < 16)) {
        hi_off = -16;
        lo_off = -16;
    }
    const s16 vel_x0 = mem_s16(A_VEL_X);                  // s4
    const s16 vel_y0 = mem_s16(A_VEL_Y);                  // s5
    {
        const s32 c = mem_s16(A_CUR_ROW);
        if (c >= 0) {
            scroll_spring((c + lo_off) * 14, (c + hi_off) * 14, A_SCROLL_Y, A_VEL_Y);
            if (mem_s16(A_VEL_Y) == 0)
                snap14(A_SCROLL_Y);
        }
    }
    {
        const s32 c = mem_s16(A_CUR_COL);
        if (c >= 0) {
            scroll_spring((c + lo_off) * 14, (c + hi_off) * 14, A_SCROLL_X, A_VEL_X);
            if (mem_s16(A_VEL_X) == 0)
                snap14(A_SCROLL_X);
        }
    }
    {
        const s16 y = mem_s16(A_SCROLL_Y);
        if (y < 0) {
            mem_w16(A_SCROLL_Y, 0);
            mem_w16(A_VEL_Y, 0);
        } else {
            const s32 max = (mem_s16(A_ROWS) - 8) * 14;
            if (max < y) {
                mem_w16(A_SCROLL_Y, (u16)max);
                mem_w16(A_VEL_Y, 0);
            }
        }
    }
    {
        const s16 x = mem_s16(A_SCROLL_X);
        if (x < 0) {
            mem_w16(A_SCROLL_X, 0);
            mem_w16(A_VEL_X, 0);
        } else {
            const s32 max = (mem_s16(A_ROWS) - 8) * 14;
            if (max < x) {
                mem_w16(A_SCROLL_X, (u16)max);
                mem_w16(A_VEL_X, 0);
            }
        }
    }
    const s32 row = (s16)(mem_s16(A_SCROLL_Y) / 14);      // a2
    const s32 col = (s16)(mem_s16(A_SCROLL_X) / 14);      // a3
    mem_w16(mem_u32(SCREEN_10 + SCR_ITEMS) + 19 * IT_SIZE + IT_96, (u16)(row + 3072));
    if (vel_x0 == 0 && mem_s16(A_VEL_X) == 0 && vel_y0 == 0 && mem_s16(A_VEL_Y) == 0)
        return 0;

    const u32 it17 = items + 17 * IT_SIZE, it18 = items + 18 * IT_SIZE;
    mem_wf32(items + IT_X, (f32)(26.0 - (f64)(s16)(mem_s16(A_SCROLL_X) % 14)));
    mem_wf32(items + IT_Y, (f32)(28.0 - (f64)(s16)(mem_s16(A_SCROLL_Y) % 14)));
    mem_wf32(it18 + IT_X, (f32)(-30.0 - (f64)mem_s16(A_SCROLL_X)));
    const s16 y = mem_s16(A_SCROLL_Y);
    mem_w16(it18 + IT_FLAGS, (u16)col);
    mem_w16(items + IT_FLAGS, (u16)((row << 4) | col));
    mem_wf32(it17 + IT_Y, (f32)(-28.0 - (f64)y));
    if (mem_s16(A_VEL_X) != 0)
        mem_w16(it18 + IT_FLAGS, (u16)(col | 0x8000));
    mem_w16(it17 + IT_FLAGS, (u16)row);
    if (mem_s16(A_VEL_Y) != 0)
        mem_w16(it17 + IT_FLAGS, (u16)(row | 0x8000));

    if (mem_s16(A_ROWS) > 0) {
        u32 it = items;                                   // a0: rows are items 1..n (+204 / +234 = next item's)
        s32 cy = 0;                                       // a1 = 14 * i
        s32 i = 0;                                        // v1
        do {
            mem_wf32(it + IT_SIZE + IT_Y, (f32)(((f64)cy + -21.0) - (f64)mem_s16(A_SCROLL_Y)));
            u16 hidden;
            if (mem_s16(A_VEL_Y) != 0)
                hidden = (i < row - 1 || row + 8 < i) ? 1 : 0;
            else
                hidden = (i < row || row + 7 < i) ? 1 : 0;
            mem_w16(it + IT_SIZE + IT_FLAGS, hidden);
            it += IT_SIZE;
            i++;
            cy += 14;
        } while (i < mem_s16(A_ROWS));
    }
    if (mem_s16(A_VEL_Y) != 0 || mem_s16(A_VEL_X) != 0) {
        mem_w16(items + IT_FLAGS, (u16)(mem_u16(items + IT_FLAGS) | 0x8000));
        return -1;
    }
    return 0;
}

// N64 0x80109EF8: the result code of a fall's cause word (0x800A10EC; match_rules.md's result codes), first match
// in this order: 0x1000000 -> 14, 0x2000000 (cage escape) -> 15, 0x40000 (ladder) -> 12, 0x800 (last one standing)
// -> 0, 0x2000 (submission) -> 2, 0x4000 (pinfall) -> 3, 0x10000 (TKO) -> 5, 0x20000 (DQ) -> 13, 0x80000 (over the
// top / count-out) -> 6, 0x8000 (time-limit draw) -> 4, 0x100000 -> 7, 0x200000 (decision) -> 8, 0x400000 -> 9;
// otherwise, with fixed partners (g_match_type 0x1000), 11 when any of bits 0xE0000000 is set, else 1. The
// guest referee's call 0x800000 is not tested (gives 1 / 11).
s32 fall_cause_code(u32 cause) {
    if (cause & result_cause::ByFalls) return 14;
    if (cause & result_cause::CageEscape) return 15;
    if (cause & result_cause::Ladder) return 12;
    if (cause & result_cause::LastStanding) return 0;
    if (cause & result_cause::Submission) return 2;
    if (cause & result_cause::Pinfall) return 3;
    if (cause & result_cause::Tko) return 5;
    if (cause & result_cause::Dq) return 13;
    if (cause & result_cause::CountOut) return 6;
    if (cause & result_cause::TimeUp) return 4;
    if (cause & result_cause::DoubleCountOut) return 7;
    if (cause & 0x200000) return 8;
    if (cause & 0x400000) return 9;
    if (!(g_match_type & match_type::Singles))
        return 1;
    return (s32)((-(u32)((cause & 0xE0000000) != 0) & 0xB) | 1);
}

// N64 0x80109FF4: fills a result record at rec: +2 = b2, +0 / +1 = the low bytes of the minutes / seconds of the
// fall record indexed by the fall count (0x800A84B4 + 12 * 0x800A8784: the last fall, if fall 0 is at 0x800A84C0
// as nm_frame.cpp has it), u16 +4 = 240 + fall_cause_code(0x800A10EC) (a text id, a guess).
void last_fall_result(u32 rec, s32 b2) {
    const u32 f = A_FALL_RECS + 12u * (u32)(s32)mem_s16(A_FALL_COUNT);
    mem_w8(rec + 2, (u8)b2);
    mem_w8(rec + 0, (u8)mem_u16(f + 0));
    mem_w8(rec + 1, (u8)mem_u16(f + 2));
    mem_w16(rec + 4, (u16)(fall_cause_code(mem_u32(A_RESULT_CAUSE)) + 240));
}

// N64 0x8010A05C: tournament match `match`'s byte +2 (0x800A84F8 + 8 * match + 2, s8; a 4-bit field in the save).
s32 tournament_match_byte2(s32 match) { return mem_s8(A_MATCHES + 2 + 8u * (u32)match); }

}  // namespace nm
