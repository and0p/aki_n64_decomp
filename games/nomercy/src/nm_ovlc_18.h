// Declarations for nm_ovlc_18.cpp (ovl_c 0x8011A81C-0x8011BD58): the menu screens' per-screen layer drawing and the
// preview models' placement and animation sequencing (move preview, match preview, stick-turned views).
#pragma once
#include "nm_funcs.h"

namespace nm {

void menu_screen_layers_draw(u32 dl_ptr, s32 screen);                   // 0x8011A81C
s32 angle_from_xy_or(s32 fallback, s32 x, s32 y);                       // 0x8011AB80
s32 angle_turn_toward(s32 cur, s32 target, s32 step);                   // 0x8011ABBC
void preview_ground_point_update(s32 slot, s32 mode);                   // 0x8011AC08
void point_step_toward(u32 pos, const f32 *target, s32 max_step);       // 0x8011AC58
void move_preview_place(s32 slot, u32 phase_word);                      // 0x8011AD70
void move_preview_facing_reset(s32 slot);                               // 0x8011AF08
void move_preview_pos_commit(s32 slot, s32 from_model);                 // 0x8011AF4C
void move_preview_sequence(s32 slot);                                   // 0x8011B190
void preview_model_place(s32 slot);                                     // 0x8011B47C
void preview_slot_update(s32 slot, s32 roster, s32 costume);            // 0x8011B9E8 (+ fragment 0x8011BC40)

// Not decompiled yet (main segment or another file):
s32 ovlc_801091F0();                                  // 0x801091F0: the game mode byte 0x800A9578 (s8)
s32 ovlc_8010B63C(s32 back);                          // 0x8010B63C: the screen `back` entries down the history, or -1
void ovlc_80114798(u32 *dl);                          // 0x80114798: draws into *dl (screens 26 / 27)
void ovlc_80117CCC(u32 *dl, s32 id, s32 a2, s32 a3);  // 0x80117CCC: draws item `id` into *dl (called with 1023, 0)
void ovlc_801196E8(u32 *dl);                          // 0x801196E8: draws into *dl (screen 15, 0x801595B2 != 0)
void ovlc_80119F1C(u32 *dl, s32 kind, s32 screen);    // 0x80119F1C: draws layer `kind` 0-5 into *dl
void ovlc_8011A250(u32 *dl);                          // 0x8011A250: draws into *dl (screen 24)

}  // namespace nm
