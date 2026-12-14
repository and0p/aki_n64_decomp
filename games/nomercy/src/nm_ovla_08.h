// Declarations for nm_ovla_08.cpp: ovl_a (the menus' shared overlay) 0x800E20C4-0x800E347C: the menu 3D camera
// (position / rotation, look-at tracking, view build) and the save-buffer packers for rule presets, attires, options,
// button configurations and the roster groups. Static decomp, not yet run against a recording.
#pragma once
#include "nm_funcs.h"

namespace nm {

void menu_cam_look_matrix(f32 *m);                                          // 0x800E20C4
void menu_cam_set(f32 x, f32 y, f32 z, f32 rx, f32 ry, f32 rz);             // 0x800E2120
void menu_cam_target_set(f32 x, f32 y, f32 z, s32 reset);                   // 0x800E215C
void menu_cam_track_angles(u32 out, u32 target, u32 from, s32 unused);      // 0x800E2188
void menu_cam_update(u32 cam);                                              // 0x800E2388
void menu_vec3_set(u32 out, f32 x, f32 y, f32 z);                           // 0x800E2784
void rules_preset_pack(u32 buf, u32 rules, s32 type);                       // 0x800E27A0
void rules_preset_unpack(u32 buf, u32 rules);                               // 0x800E2838
void attire_unpack(u32 packed, u32 attire);                                 // 0x800E28C8
void attire_pack(u32 packed, u32 attire);                                   // 0x800E299C
void block216_copy(u32 src, u32 dst);                                       // 0x800E2A7C
void block216_copy_from(u32 dst, u32 src);                                  // 0x800E2AC0
void buttons_default_set(u32 cfg);                                          // 0x800E2B0C
void rules_preset_get(s32 id, u32 dst);                                     // 0x800E2B44
void rules_preset_load(s32 id);                                             // 0x800E2BC0
void pad_buttons_default(s32 pad);                                          // 0x800E2BE0
s32 save_settings_load();                                                   // 0x800E2C0C
s32 save_bd910_store();                                                     // 0x800E2C44
void save_bd910_load();                                                     // 0x800E2C7C
s32 save_options_store();                                                   // 0x800E2CAC
void save_options_load();                                                   // 0x800E2E88
void save_groups_pack();                                                    // 0x800E3020
s32 save_groups_store();                                                    // 0x800E30B8
void save_groups_load();                                                    // 0x800E30DC
void save_wrestler_store(s32 roster);                                       // 0x800E31C4
void save_wrestler_pack(s32 roster);                                        // 0x800E3330

// Not decompiled yet (main segment or another file):
s32 ovla_800DF040(s32 y, s32 x);  // 0x800DF040: integer atan2 in 4096ths of a turn (-1 for (0, 0); 0x800 / 0x400 / 0xC00 on the axes)
void ovla_800E451C();             // 0x800E451C: 0x800A9350 = save byte +27523, 0x80090B94 = save word +27524 (from its pseudocode)

}  // namespace nm
