// ovl_c (menus, match set-up, edit mode) 0x8011A81C-0x8011BD58: the per-screen layers the menu frame draws after the
// screens' items, and the preview models' placement and animation sequencing on the move preview (screen id -13),
// the match preview (-7) and the stick-turned views (-2, -15, -20 and below). Static decomp from the disassembly
// (ovl_tool.py --overlay c), not yet run against a recording; nothing calls it.
#include "nm_funcs.h"
#include "nm_ovlc_18.h"
#include "nm_libultra.h"
#include "nm_main_anim_setup.h"
#include "nm_main_model_tex.h"
#include "nm_math.h"
#include "nm_ovla_05.h"
#include "nm_ovla_08.h"
#include "nm_ovla_11.h"
#include "nm_ovla_12.h"

#include <cstring>

namespace nm {

namespace {

enum : u32 {
    // Main segment.
    A_MENU_SCREEN = 0x800457A4,   // s16: the current menu screen (index into 0x80158360)
    A_STAGE_SEL = 0x800A9461,     // u8: the stage / fly-in selection (-1 none; screen 41 draws layer 5 while < 6)
    A_ARENA_ID_D5A0 = 0x800BD5A0,      // u8: the arena to build; + 13 is the item ovlc_80117CCC draws on screens 25 / 29
    // ovl_a data / bss (the overlay shared by the menus).
    A_DL_SETUP = 0x000F36C8,      // physical address of ovl_a's display-list set-up list (G_DL target)
    A_DL_TAIL = 0x800F3840,       // ovl_a display list closing the layers (G_DL target)
    A_LOAD_NOW = 0x800F6350,      // u32: nonzero = run preview_slot_step until the model is built (this frame)
    A_LOAD_LOCK = 0x800F6364,     // u32: one preview loading step a frame (cleared to force another)
    A_PREV_SCREEN = 0x800F6368,   // s32: the preview screen id of the last preview_frame
    A_FACING_OFS = 0x80104CD0,    // s32: facing offset (4096ths) added to the move preview's facings; -512 (-45
                                  //      degrees) once move_preview_place has run, matching its 45-degree view
    A_SEL_SLOT = 0x80104CE8,      // s32: the preview slot that is focused (screens 26 / 27; screen -2's model)
    A_ZOOM = 0x80105814,          // s32: on the stick views a 0-128 pull-back driven by the stick's y; on the move
                                  //      preview the move record's word (PREVIEW_WORD; bit 0x01000000 = flags 0x1000)
    A_DL_MARK = 0x80105830,       // u32: the display-list position at the start of the layers
    A_CAM_MTX_A = 0x8010583C,     // f32[16]: the first layer group's look-at matrix
    A_DL_MARK2 = 0x80105A48,      // u32: the display-list position after the first layer group
    A_CAM_MTX_B = 0x80105A54,     // f32[16]: the second layer group's look-at matrix
    A_ANIM_A = 0x801056A8,        // s32: the previewed move's first animation code (slot i plays A + i)
    A_ANIM_B = 0x801056AC,        // s32: the move's follow-up animation code (0 none)
    A_SCREEN = 0x801056E0,        // s32: the preview models' screen id (-1 none, -2, -7 match preview, -13 move
                                  //      preview, -15, -20 and below; others no placement here)
    A_POS = 0x80105B18,           // 3 x 16-byte placement records: s16 +0..+6 current x, y, z, facing, +8..+14 set
    A_CAM_POS = 0x80105B48,       // s16 x 3: the 4th record: the move preview's camera point (x, y, z)
    A_PREVIEW_RECS = 0x80106128,  // u32: the four 792-byte preview model records (heap)
    A_PAL_KEYS = 0x80106380,      // 42 bytes a slot: palette_keys_copy's destination
    A_ARRANGE = 0x80106460,       // s32: the match preview's arrangement code (0, 2, 5, 8, 12, 15, 19)
    A_MODEL_STATE = 0x801064B0,   // s32[4]: per slot, the picked roster entry (< 0: no model, nothing placed)
    A_SEQ_STATE = 0x80106620,     // s32[3]: per slot the move preview's sequence state (-2 reset, -1 holding,
                                  //         0 play, n > 0 n frames until the next part); screen -2: idle counter
    A_STICK_X = 0x80106642,       // s8: the menu pad's stick x
    A_STICK_Y = 0x80106643,       // s8: the menu pad's stick y
    A_PREVIEW_FLAGS = 0x801066DC, // u32: the move's flags & 0xFF00 | the sequence phase in the low nibble
    // ovl_c data / bss.
    A_ITEM_581E8 = 0x801581E8,    // s8: Pay Per View: nonzero draws item 12 (the same flag nm_ovlc_01 reads)
    A_595B2 = 0x801595B2,         // u16: screen 15 picks layers 2 + 3 (0) or 4 + ovlc_801196E8 (nonzero)
    A_PHASE_SEEN = 0x80156950,    // s32: slot 0's phase as move_preview_sequence found it (read elsewhere)
    A_STICK_VIEWS = 0x8014A7C8,   // 8 bytes a screen -20, -21, ...: s16 x, y, z, then a forward offset; all
                                  //   (75, 97, -896, 0) except screen -23 (52, 65, -1019, 0)
    A_MATCH_SPOTS = 0x8014A6E0,   // 8 bytes an entry, index arrangement + slot: s16 x, y, z, facing
};

enum : u32 {
    REC_SIZE = 792,
    // preview record fields (see nm_ovla_11.cpp)
    E_594 = 594,         // u16: bit 0 makes the screen -2 idle switch from entry 226 to -8 (entry 226 + 1)
    E_POS = 596,         // f32[3]: x, y, z
    E_FACING = 608,      // s32: facing, 4096ths of a turn
    E_ROSTER_BUILT = 614,  // s16: the roster built (-1 none)
    E_ROSTER_PICK = 616, // s16: the roster picked
    E_COSTUME = 618,     // u16: the costume word shown (0x1F00 bits: screen -2 plays stance 5)
    E_COSTUME_PICK = 622,  // s16: the costume word picked
    E_ANIM_REQ = 754,    // s16: the animation code in effect (preview_anim_resolve's codes)
    E_ANIM = 756,        // s16: the animation playing
    E_FRAME = 758,       // s16: its frame
    E_FRAME_SHOWN = 760, // s16
    E_FRAMES = 762,      // s16: its frame count
    E_LOADING = 764,     // s16: the loading countdown (nonzero = still loading)
    E_ANIM_NEXT = 766,   // s16: the animation code wanted next (copied to E_ANIM_REQ on a change)
    E_768 = 768,         // s16: its low byte is model_animate's mode (0, 1, 2)
    E_POSE_ANIM = 770,   // s16: the animation before the change (request -9 idles in its pose class)
    E_DRAW = 776,        // s32: 128 = hidden, 4 = drawn with a floor shadow, 0 = drawn
    E_RELIGHT = 780,     // s16: 1 = relight this update
};

inline u32 prec(s32 slot) { return mem_u32(A_PREVIEW_RECS) + (u32)slot * REC_SIZE; }
inline u32 pos_rec(s32 slot) { return A_POS + (u32)slot * 16; }

inline f32 f32_bits(u32 v) { f32 f; std::memcpy(&f, &v, 4); return f; }

const f64 K_TURN_TO_DEG = 0.000244140625;  // 0x80154D40 / 0x80154DA0: 1 / 4096 (applied to turns * 360)
const f64 K_STICK_ZOOM = 0.2;              // 0x80154D98

// 0x800E20C4 writes its matrix at an N64 address; the decomp's menu_cam_look_matrix fills a host matrix, copied here.
void cam_look_matrix_at(u32 addr) {
    f32 m[16];
    menu_cam_look_matrix(m);
    for (u32 i = 0; i < 16; i++)
        mem_wf32(addr + i * 4, m[i]);
}

// The words that close each layer group: bilinear filtering, G_DL to ovl_a's tail list, G_ENDDL.
u32 dl_layers_close(u32 p) {
    mem_w32(p + 0, 0xE3001201);   // G_SETOTHERMODE_H TEXTFILT
    mem_w32(p + 4, 0x2000);       //   G_TF_BILERP
    mem_w32(p + 8, 0xDE000000);   // G_DL (push)
    mem_w32(p + 12, A_DL_TAIL);
    mem_w32(p + 16, 0xDF000000);  // G_ENDDL
    mem_w32(p + 20, 0);
    return p + 24;
}

}  // namespace

// N64 0x8011A81C: draws the current screen's extra layers into the list at *dl_ptr (menu_frame, after the items,
// with screen = the s16 menu screen 0x800457A4). Two groups, each starting with a look-at matrix (0x800E20C4) and
// G_DL to ovl_a's set-up list (physical 0x000F36C8), each ending with bilinear filtering, G_DL 0x800F3840 and
// G_ENDDL. 0x80105830 / 0x80105A48 keep where the groups start.
//  Group 1 (matrix 0x8010583C) by `screen` (jump table 0x80154C18, screens 2-41) with ovlc_80119F1C(layer, screen):
//   2-4: layers 0, 2, 5.   5-7, 9, 12, 18, 21-23, 30: layers 1, 2.   13: layer 2.
//   15: 0x801595B2 == 0: layers 2, 3; else layer 4 and ovlc_801196E8.   24: layers 2, 3 and ovlc_8011A250.
//   26 / 27 (the wrestler-select roster pages): ovlc_80114798.   41: layer 5 with screen -1 while 0x800A9461 < 6.
//   others: nothing.
//  Group 2 (matrix 0x80105A54; envcolor white, alpha 0) by the screen 0x800457A4 (jump table 0x80154CB8, 10-42),
//  ovlc_80117CCC(item, 1023, 0):
//   10: item 11.   25 / 29: item 13 + the arena 0x800BD5A0.   26 / 27: item 10.
//   42: by the screen one back in the history (ovlc_8010B63C(0)): 25 -> 13 + arena, 26 / 27 -> 10, else none.
//   others: item 12 in Pay Per View (game mode 2) with 0x801581E8 set.
void menu_screen_layers_draw(u32 dl_ptr, s32 screen) {
    u32 dl = mem_u32(dl_ptr);
    mem_w32(A_DL_MARK, dl);
    cam_look_matrix_at(A_CAM_MTX_A);
    mem_w32(dl + 0, 0xDE000000);  // G_DL (push)
    mem_w32(dl + 4, A_DL_SETUP);
    dl += 8;
    switch (screen) {  // jump table 0x80154C18
    case 2: case 3: case 4:
        ovlc_80119F1C(&dl, 0, screen);
        ovlc_80119F1C(&dl, 2, screen);
        ovlc_80119F1C(&dl, 5, screen);
        break;
    case 41:
        if (mem_u8(A_STAGE_SEL) < 6)
            ovlc_80119F1C(&dl, 5, -1);
        break;
    case 5: case 6: case 7: case 9: case 12: case 18: case 21: case 22: case 23: case 30:
        ovlc_80119F1C(&dl, 1, screen);
        ovlc_80119F1C(&dl, 2, screen);
        break;
    case 13:
        ovlc_80119F1C(&dl, 2, screen);
        break;
    case 26: case 27:
        ovlc_80114798(&dl);
        break;
    case 15:
        if (mem_u16(A_595B2) == 0) {
            ovlc_80119F1C(&dl, 2, screen);
            ovlc_80119F1C(&dl, 3, screen);
        } else {
            ovlc_80119F1C(&dl, 4, screen);
            ovlc_801196E8(&dl);
        }
        break;
    case 24:
        ovlc_80119F1C(&dl, 2, screen);
        ovlc_80119F1C(&dl, 3, screen);
        ovlc_8011A250(&dl);
        break;
    default:
        break;
    }
    dl = dl_layers_close(dl);
    mem_w32(A_DL_MARK2, dl);

    cam_look_matrix_at(A_CAM_MTX_B);
    const s16 scr = mem_s16(A_MENU_SCREEN);
    mem_w32(dl + 0, 0xDE000000);  // G_DL (push)
    mem_w32(dl + 4, A_DL_SETUP);
    mem_w32(dl + 8, 0xFB000000);  // G_SETENVCOLOR
    mem_w32(dl + 12, 0xFFFFFF00);  //   white, alpha 0
    dl += 16;
    switch (scr) {  // jump table 0x80154CB8 (scr - 10, s16, unsigned < 33)
    case 42: {
        s32 back = ovlc_8010B63C(0);
        if (back == 25)
            ovlc_80117CCC(&dl, mem_u8(A_ARENA_ID_D5A0) + 13, 1023, 0);
        else if (back >= 25 && back < 28)  // 26 / 27
            ovlc_80117CCC(&dl, 10, 1023, 0);
        break;
    }
    case 26: case 27:
        ovlc_80117CCC(&dl, 10, 1023, 0);
        break;
    case 25: case 29:
        ovlc_80117CCC(&dl, mem_u8(A_ARENA_ID_D5A0) + 13, 1023, 0);
        break;
    case 10:
        ovlc_80117CCC(&dl, 11, 1023, 0);
        break;
    default:  // 11-24, 28, 30-41 and outside 10-42
        if (ovlc_801091F0() == 2 && mem_s8(A_ITEM_581E8) != 0)
            ovlc_80117CCC(&dl, 12, 1023, 0);
        break;
    }
    dl = dl_layers_close(dl);
    mem_w32(dl_ptr, dl);
}

// N64 0x8011AB80: the direction of (x, y) in 4096ths of a turn (angle_from_xy), or `fallback` for (0, 0).
s32 angle_from_xy_or(s32 fallback, s32 x, s32 y) {
    s32 a = angle_from_xy(x, y);
    return a < 0 ? fallback : a;
}

// N64 0x8011ABBC: turns the angle `cur` toward `target` (4096ths of a turn) by `step` the short way round, stopping
// on the target when the step would pass it; returns the result & 0xFFF. (cur - target) & 0x800 = target is ahead.
s32 angle_turn_toward(s32 cur, s32 target, s32 step) {
    if (cur != target) {
        if ((cur - target) & 0x800) {
            cur += step;
            if (!((cur - target) & 0x800))
                cur = target;
        } else {
            cur -= step;
            if ((cur - target) & 0x800)
                cur = target;
        }
    }
    return cur & 0xFFF;
}

// N64 0x8011AC08: the preview record's position (+596) from model `slot`'s ground point
// (preview_model_ground_point); `mode` is passed only when the record draws a floor shadow (+776 == 4), else 0
// (x / z only).
void preview_ground_point_update(s32 slot, s32 mode) {
    u32 rec = prec(slot);
    s32 m = mode & -(s32)(mem_s32(rec + E_DRAW) == 4);
    preview_model_ground_point(slot, rec + E_POS, m);
}

// N64 0x8011AC58: moves the point at `pos` toward `target` by at most `max_step` units: d = |target - pos| (sqrtf of
// (dx dx + dy dy) + dz dz); d == 0 nothing; d < max_step lands on the target; else pos += delta * max_step / d.
void point_step_toward(u32 pos, const f32 *target, s32 max_step) {
    f32 dx = target[0] - mem_f32(pos);
    f32 dy = target[1] - mem_f32(pos + 4);
    f32 dz = target[2] - mem_f32(pos + 8);
    f32 d = sqrtf_n64(dx * dx + dy * dy + dz * dz);
    if (d == 0.0f)
        return;
    f32 m = (f32)max_step;
    if (d < m) {
        mem_wf32(pos, target[0]);
        mem_wf32(pos + 4, target[1]);
        mem_wf32(pos + 8, target[2]);
        return;
    }
    f32 sx = dx * m / d;
    f32 sy = dy * m / d;
    f32 sz = dz * m / d;
    mem_wf32(pos, mem_f32(pos) + sx);
    mem_wf32(pos + 4, mem_f32(pos + 4) + sy);
    mem_wf32(pos + 8, mem_f32(pos + 8) + sz);
}

// N64 0x8011AD70: places model `slot` on the move preview (screen -13) from its placement record, only at sequence
// phase 0 (phase_word & 0xF == 0; 0x801066DC is passed). The view is the placement turned 45 degrees about y around
// the camera point 0x80105B48 (mtx_rotate_xyz(0, 45, 0, scale 1, camera)) applied to the current x, y, z
// (0x80105B18 + 16 slot); facing = the record's facing + 0x80104CD0, which is set to -512 (-45 degrees) first.
void move_preview_place(s32 slot, u32 phase_word) {
    u32 rec = prec(slot);
    if ((phase_word & 0xF) != 0)
        return;
    f32 out[3];
    out[0] = (f32)mem_s16(A_CAM_POS);
    out[1] = (f32)mem_s16(A_CAM_POS + 2);
    out[2] = (f32)mem_s16(A_CAM_POS + 4);
    mem_w32(A_FACING_OFS, (u32)-512);
    f32 m[16];
    mtx_rotate_xyz(m, 0.0f, 45.0f, 0.0f, 1.0f, out[0], out[1], out[2]);
    u32 p = pos_rec(slot);
    mtx_mul_point(m, (f32)mem_s16(p), (f32)mem_s16(p + 2), (f32)mem_s16(p + 4), &out[0], &out[1], &out[2]);
    mem_wf32(rec + E_POS, out[0]);
    mem_wf32(rec + E_POS + 4, out[1]);
    mem_wf32(rec + E_POS + 8, out[2]);
    mem_w32(rec + E_FACING, (u32)(mem_s32(A_FACING_OFS) + mem_s16(p + 6)));
}

// N64 0x8011AF08: model `slot`'s facing back to its placement's: +608 = 0x80104CD0 + the current facing (s16 +6).
void move_preview_facing_reset(s32 slot) {
    u32 rec = prec(slot);
    mem_w32(rec + E_FACING, (u32)(mem_s32(A_FACING_OFS) + mem_s16(pos_rec(slot) + 6)));
}

// N64 0x8011AF4C: updates model `slot`'s current placement (0x80105B18 + 16 slot, +0..+6).
//  from_model == 0: back to the set placement (+8..+14 copied to +0..+6).
//  else: folds where the animation left the model into the placement: the model's root point (joint record 1's
//  world point, x and z) less the camera point (0x80105B48 x / z), turned back by -(0x80104CD0 + 1024) 4096ths
//  (* 360 * 1/4096 in double, to single, as degrees) -> current x / z (truncated); current facing = set facing +
//  anim_turn_deg(the animation playing) * 4096 / 360 (the single 0x41360B61), truncated.
void move_preview_pos_commit(s32 slot, s32 from_model) {
    const Vec3 &pt = g_models[slot].joint[0].pt_a_world;  // 0x800A11AC + 2852 slot, +84 / +92
    u32 rec = prec(slot);
    u32 p = pos_rec(slot);
    if (from_model == 0) {
        u16 x = mem_u16(p + 8), y = mem_u16(p + 10), z = mem_u16(p + 12), f = mem_u16(p + 14);
        mem_w16(p + 0, x);
        mem_w16(p + 2, y);
        mem_w16(p + 4, z);
        mem_w16(p + 6, f);
        return;
    }
    s32 turn = -(mem_s32(A_FACING_OFS) + 1024);
    s32 deg360 = (s32)((u32)turn * 360u);
    f32 deg = (f32)((f64)deg360 * K_TURN_TO_DEG);
    f32 m[16];
    mtx_rotate_xyz(m, 0.0f, deg, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f);
    f32 ox, oy, oz;
    f32 x = pt.x - (f32)mem_s16(A_CAM_POS);
    f32 z = pt.z - (f32)mem_s16(A_CAM_POS + 4);
    mtx_mul_point(m, x, 0.0f, z, &ox, &oy, &oz);
    mem_w16(p + 0, (u16)(s32)ox);
    mem_w16(p + 4, (u16)(s32)oz);
    f32 t = anim_turn_deg(mem_s16(rec + E_ANIM)) * f32_bits(0x41360B61);  // 11.377778: 4096 / 360
    mem_w16(p + 6, (u16)(s32)((f32)mem_s16(p + 14) + t));
}

// N64 0x8011B190: one frame of the move preview's animation sequence for model `slot` (0-2). The phase (0x801066DC
// & 0xF) picks the part: 0 = the move (slot i plays code 0x801056A8 + i: attacker, then the one taking it); 1 / 2 =
// the follow-up (0x801056AC + i + 2 (phase - 1)); with the move word's bit 0x01000000 (move flag 0x1000) phase 1
// plays 0x801056A8 + 1 on every slot. State 0x80106620[slot]:
//  - below -1 (reset): placement back to its set values, frame 0, state 0 (phase taken as 0 this frame).
//  - slot 0, animation finished (frame >= frame count; 0x80156950 = phase first): the next phase (toggle 0 / 1 with
//    0x01000000, else 0 -> 1 -> 2 -> 0 when there is a follow-up); on the last frame exactly: at phase 0 reset the
//    placement and re-place (move_preview_place), and all three states = 1; past it, the phase is written back.
//  - other slots: while playing, never ahead of slot 0's frame; once finished and slot 0 still has frames left
//    (state 0): exactly on its last frame, fold where it ended into its placement; past it, facing back to the
//    placement's, state -1 and request -9 (idle in its pose class).
// Then a positive state counts down (re-placing at phase 0, or phase 2 with a follow-up); state 0 picks the part's
// code. A new code goes to +766 (+768 = 1 unless phase 0); otherwise a changed frame reloads the animation there.
void move_preview_sequence(s32 slot) {
    u32 rec0 = mem_u32(A_PREVIEW_RECS);
    s32 phase = (s32)(mem_u32(A_PREVIEW_FLAGS) & 0xF);  // s1
    u32 rec = rec0 + (u32)slot * REC_SIZE;
    u32 st = A_SEQ_STATE + (u32)slot * 4;               // s3
    s32 state = mem_s32(st);                            // a2
    s32 next = mem_s16(rec + E_ANIM_NEXT);              // s4
    if (state < -1) {
        move_preview_pos_commit(slot, 0);
        phase = 0;
        mem_w16(rec + E_FRAME, 0);
        mem_w32(st, 0);
    } else if (slot == 0) {
        s16 frame = mem_s16(rec + E_FRAME);
        s16 frames = mem_s16(rec + E_FRAMES);
        mem_w32(A_PHASE_SEEN, (u32)phase);
        if (!(frame < frames)) {
            if (mem_u32(A_ZOOM) & 0x01000000) {
                phase ^= 1;
            } else if (mem_u32(A_ANIM_B) != 0) {
                phase += 1;
                phase &= -(s32)(phase < 3);
            }
            if (mem_s16(rec + E_FRAME) == mem_s16(rec + E_FRAMES)) {
                if (phase == 0) {
                    move_preview_pos_commit(slot, 0);
                    move_preview_place(slot, 0);
                }
                mem_w32(A_SEQ_STATE + 8, 1);
                mem_w32(A_SEQ_STATE + 4, 1);
                mem_w32(A_SEQ_STATE + 0, 1);
            } else {
                mem_w32(A_PREVIEW_FLAGS, (mem_u32(A_PREVIEW_FLAGS) & 0xFF0) + (u32)phase);
            }
        }
    } else {
        s16 frame = mem_s16(rec + E_FRAME);
        s16 frames = mem_s16(rec + E_FRAMES);
        if (frame < frames) {
            s16 lead = mem_s16(rec0 + E_FRAME);
            if (lead < frame)
                mem_w16(rec + E_FRAME, (u16)lead);
        } else if (state == 0 && frames < mem_s16(rec0 + E_FRAMES)) {
            if (frame == frames) {
                move_preview_pos_commit(slot, 1);
            } else {
                move_preview_facing_reset(slot);
                mem_w32(st, (u32)-1);
                next = -9;
            }
        }
    }

    s32 s = mem_s32(st);
    if (s > 0) {
        mem_w32(st, (u32)(s - 1));
        if ((mem_u32(A_ANIM_B) != 0 && phase == 2) || phase == 0)
            move_preview_pos_commit(slot, 0);
    } else if (s == 0) {
        if (phase == 0)
            next = mem_s32(A_ANIM_A) + slot;
        else if (mem_u32(A_ZOOM) & 0x01000000)
            next = mem_s32(A_ANIM_A) + 1;
        else
            next = mem_s32(A_ANIM_B) + slot + (phase - 1) * 2;
    }

    if ((s32)mem_s16(rec + E_ANIM_NEXT) != next) {
        mem_w16(rec + E_ANIM_NEXT, (u16)next);
        mem_w16(rec + E_768, phase != 0 ? 1 : 0);
    } else if (mem_s16(rec + E_FRAME) != mem_s16(rec + E_FRAME_SHOWN)) {
        s16 frame = mem_s16(rec + E_FRAME);
        s16 anim = mem_s16(rec + E_ANIM);
        mem_w16(rec + E_FRAME_SHOWN, (u16)frame);
        anim_load((s16)slot, anim, frame);
    }
}

// N64 0x8011B47C: places preview model `slot` for the screen id 0x801056E0.
// On entering a new screen (id != -1 and != 0x800F6368, the last one): -15 faces slot 0 to 2304 and the others to
// 1792; -20 and below face 2304 unless the last screen was also below -19; -2 faces the focused slot (0x80104CE8)
// 2304; each of these also zeroes the pull-back 0x80105814. Nothing more without a model (0x801064B0[slot] < 0).
// By screen (jump table 0x80154D48, -20 standing for all below -19):
//  - -20 and below, -15, -2 (stick views): stick x beyond +-4 turns the wanted facing (facing - x a frame); stick y
//    beyond +-4 changes the pull-back z by -y * 0.2 (double, truncated), held to 0-128. The point wanted:
//      -20 and below: the screen's spot (0x8014A7C8 - 8 (id + 20)) turned about y by the wanted facing;
//      -15: x = 57 - 22 z / 128 for slot 0 else 22 z / 128 - 57, y = 97 - 24 z / 128, z = -896 - 144 z / 128;
//      -2: x = 30 - 10 z / 128, y = 100 - 15 z / 128, z = -750 - 180 z / 128 (divisions truncate toward 0).
//    While loading (+764 != 0) the model jumps there; else it moves 30 units a frame toward it and turns by 128.
//  - -13 (move preview): move_preview_place(slot, 0x801066DC).
//  - -7 (match preview): x, y, z, facing from 0x8014A6E0[arrangement 0x80106460 + slot].
void preview_model_place(s32 slot) {
    s32 sx = 0, sy = 0;  // t1, t0
    s32 scr = mem_s32(A_SCREEN);  // a1
    u32 rec = prec(slot);
    if (scr != -1) {
        s32 prev = mem_s32(A_PREV_SCREEN);
        if (prev != scr) {
            bool zero = false;
            if (scr == -15) {
                mem_w32(rec + E_FACING, slot == 0 ? 2304 : 1792);
                zero = true;
            } else if (scr < -19) {
                if (!(prev < -19))
                    mem_w32(rec + E_FACING, 2304);
                zero = true;
            } else if (scr == -2 && slot == mem_s32(A_SEL_SLOT)) {
                mem_w32(rec + E_FACING, 2304);
                zero = true;
            }
            if (zero)
                mem_w32(A_ZOOM, 0);
        }
    }
    if (mem_s32(A_MODEL_STATE + (u32)slot * 4) < 0)
        return;
    if (mem_s32(A_SCREEN) < -19)
        scr = -20;
    switch (scr) {  // jump table 0x80154D48 (scr + 20, 19 entries)
    case -20: case -15: case -2: {
        u8 x = mem_u8(A_STICK_X);
        if ((u8)(x + 4) >= 9)
            sx = (s8)x;
        u8 y = mem_u8(A_STICK_Y);
        if ((u8)(y + 4) >= 9)
            sy = (s8)y;
        // 0x8011B5EC loads the word with lwc1 and converts it as an integer (cvt.d.w).
        s32 zoom = (s32)((f64)mem_s32(A_ZOOM) - (f64)sy * K_STICK_ZOOM);
        mem_w32(A_ZOOM, (u32)zoom);
        if (zoom < 0)
            mem_w32(A_ZOOM, 0);
        if (!(mem_s32(A_ZOOM) < 129))
            mem_w32(A_ZOOM, 128);
        s32 want = mem_s32(rec + E_FACING) + (0 - sx);  // sp+44
        f32 out[3];
        if (scr == -20) {
            u32 spot = A_STICK_VIEWS - (u32)((mem_s32(A_SCREEN) + 20) * 8);
            s32 deg360 = (s32)((u32)want * 360u);
            f32 deg = (f32)((f64)deg360 * K_TURN_TO_DEG);
            f32 m[16];
            mtx_rotate_xyz(m, 0.0f, deg, 0.0f, 1.0f, (f32)mem_s16(spot), (f32)mem_s16(spot + 2),
                           (f32)mem_s16(spot + 4));
            mtx_mul_point(m, (f32)mem_s16(spot + 6), 0.0f, 0.0f, &out[0], &out[1], &out[2]);
        } else {
            s32 z = mem_s32(A_ZOOM);
            if (mem_s32(A_SCREEN) == -15) {
                if (slot != 0)
                    out[0] = (f32)((z * 22) / 128 - 57);
                else
                    out[0] = (f32)((-(z * 22)) / 128 + 57);
                out[1] = (f32)((-(z * 24)) / 128 + 97);
                out[2] = (f32)((-(z * 144)) / 128 - 896);
            } else {
                out[0] = (f32)((-(z * 10)) / 128 + 30);
                out[1] = (f32)((z - z * 16) / 128 + 100);
                out[2] = (f32)((-(z * 180)) / 128 - 750);
            }
        }
        if (mem_s16(rec + E_LOADING) != 0) {
            mem_wf32(rec + E_POS, out[0]);
            mem_wf32(rec + E_POS + 4, out[1]);
            mem_wf32(rec + E_POS + 8, out[2]);
            mem_w32(rec + E_FACING, (u32)want);
        } else {
            point_step_toward(rec + E_POS, out, 30);
            mem_w32(rec + E_FACING, (u32)angle_turn_toward(mem_s32(rec + E_FACING), want, 128));
        }
        break;
    }
    case -7: {
        auto spot = [&]() { return A_MATCH_SPOTS + (u32)((mem_s32(A_ARRANGE) + slot) * 8); };
        mem_wf32(rec + E_POS, (f32)mem_s16(spot()));
        mem_wf32(rec + E_POS + 4, (f32)mem_s16(spot() + 2));
        mem_wf32(rec + E_POS + 8, (f32)mem_s16(spot() + 4));
        mem_w32(rec + E_FACING, (u32)(s32)mem_s16(spot() + 6));
        break;
    }
    case -13:
        move_preview_place(slot, mem_u32(A_PREVIEW_FLAGS));
        break;
    default:
        break;
    }
}

// N64 0x8011B9E8 (with its tail 0x8011BC40, cut off by IDA): ovl_c's per-slot preview update, called by
// preview_frame for slots 0-3 with the picked roster / costume. Places the model (preview_model_place), stores the
// picks (+616 / +622) and runs the loading step (preview_slot_step; with 0x800F6350 set, repeatedly until loaded).
// Then the animation code wanted (+766) by screen id:
//  - -7 (match preview): code 12425 (an animation id; untagged), mode 0, frame 0.
//  - -2: mode 2; costume bits 0x1F00 -> stance 5 (-5); not the focused slot (0x80104CE8) -> stance 1 (-1); loading
//    or hidden -> -1 and the idle counter 0x80106620[slot] = 0. Else each time the animation ends: on entry 226
//    with +594 bit 0 -> -8 (entry 226 + 1, mode 0); otherwise the counter counts 1-8 (wrapping 9 to 0): at 8 a
//    random one of entries 227-229 (rng_main % 3, signed: a negative draw keeps the code), else -1, reseating the
//    model on its ground point first if it was not -1.
//  - others: frame 0 (the code stays as move_preview_sequence and others set it).
// A changed code is taken (+754), frame 0, the old animation kept in +770. No roster picked or none built: hidden
// (+776 = 128). Loaded and hidden: palette keys copied (0x80106380 + 42 slot), the code resolved
// (preview_anim_resolve) into +756 with its frame count, frame = slot 0's on the move preview (-13) for slots 1-3
// else 0, anim_load there, relight. Shown: with a floor shadow (4) on screens -8 / -10, else 0.
void preview_slot_update(s32 slot, s32 roster, s32 costume) {
    u32 rec = prec(slot);
    preview_model_place(slot);
    mem_w16(rec + E_ROSTER_PICK, (u16)roster);
    mem_w16(rec + E_COSTUME_PICK, (u16)costume);
    if (mem_u32(A_LOAD_NOW) != 0) {
        do {
            mem_w32(A_LOAD_LOCK, 0);
            preview_slot_step(slot);
        } while (mem_s16(rec + E_LOADING) != 0);
    } else {
        preview_slot_step(slot);
    }

    s32 scr = mem_s32(A_SCREEN);
    if (scr == -7) {
        mem_w16(rec + E_ANIM_NEXT, 12425);
        mem_w16(rec + E_768, 0);
        mem_w16(rec + E_FRAME, 0);
    } else if (scr != -2) {
        mem_w16(rec + E_FRAME, 0);
    } else {
        mem_w16(rec + E_768, 2);
        if (mem_u16(rec + E_COSTUME) & 0x1F00) {
            mem_w16(rec + E_ANIM_NEXT, (u16)-5);
        } else if (slot != mem_s32(A_SEL_SLOT)) {
            mem_w16(rec + E_ANIM_NEXT, (u16)-1);
        } else if (mem_s16(rec + E_LOADING) != 0 || (mem_u32(rec + E_DRAW) & 0x80)) {
            mem_w32(A_SEQ_STATE + (u32)slot * 4, 0);
            mem_w16(rec + E_ANIM_NEXT, (u16)-1);
        } else if (mem_s16(rec + E_FRAME) < mem_s16(rec + E_FRAMES)) {
            // still playing
        } else if (mem_s16(rec + E_ANIM_NEXT) == 226 && (mem_u16(rec + E_594) & 1)) {
            mem_w16(rec + E_768, 0);
            mem_w16(rec + E_ANIM_NEXT, (u16)-8);
        } else {
            u32 c = A_SEQ_STATE + (u32)slot * 4;
            s32 n = mem_s32(c) + 1;
            mem_w32(c, (u32)n);
            if (!(n < 9))
                mem_w32(c, 0);
            if (mem_s32(c) == 8) {
                s32 r = (s32)rng_main() % 3;
                if (r == 1)
                    mem_w16(rec + E_ANIM_NEXT, 228);
                else if (r == 0)
                    mem_w16(rec + E_ANIM_NEXT, 227);
                else if (r == 2)
                    mem_w16(rec + E_ANIM_NEXT, 229);
            } else {
                if (mem_s16(rec + E_ANIM_NEXT) != -1)
                    preview_ground_point_update(slot, 0);
                mem_w16(rec + E_ANIM_NEXT, (u16)-1);
            }
        }
    }

    s16 want = mem_s16(rec + E_ANIM_NEXT);
    if (mem_s16(rec + E_ANIM_REQ) != want) {
        u16 playing = mem_u16(rec + E_ANIM);
        mem_w16(rec + E_ANIM_REQ, (u16)want);
        mem_w16(rec + E_FRAME, 0);
        mem_w16(rec + E_POSE_ANIM, playing);
    }

    // 0x8011BC40 onward.
    if (roster < 0 || mem_s16(rec + E_ROSTER_BUILT) < 0) {
        mem_w32(rec + E_DRAW, 128);
        return;
    }
    if (mem_s16(rec + E_LOADING) != 0)
        return;
    if (mem_s32(rec + E_DRAW) == 128) {
        palette_keys_copy((s16)slot, A_PAL_KEYS + (u32)slot * 42);
        s32 anim = preview_anim_resolve(rec, mem_s16(rec + E_ANIM_REQ));
        mem_w16(rec + E_ANIM, (u16)anim);
        mem_w16(rec + E_FRAMES, (u16)anim_frame_count((s16)anim));
        if (mem_s32(A_SCREEN) == -13 && slot != 0)
            mem_w16(rec + E_FRAME, mem_u16(mem_u32(A_PREVIEW_RECS) + E_FRAME));
        else
            mem_w16(rec + E_FRAME, 0);
        s16 a = mem_s16(rec + E_ANIM);
        mem_w16(rec + E_FRAME_SHOWN, mem_u16(rec + E_FRAME));
        anim_load((s16)slot, a, mem_s16(rec + E_FRAME));
        mem_w16(rec + E_RELIGHT, 1);
    }
    s32 s = mem_s32(A_SCREEN);
    mem_w32(rec + E_DRAW, (s == -8 || s == -10) ? 4 : 0);
}

}  // namespace nm
