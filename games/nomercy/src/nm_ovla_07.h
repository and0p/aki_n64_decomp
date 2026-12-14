// Declarations for nm_ovla_07.cpp: ovl_a (0x800E0C84-0x800E20C4) texture / text-bitmap load display-list builders
// for the menus, and the menu camera path player (six keyframed channels: eye xyz, target xyz).
// Static decomp, not yet run against a recording.
#pragma once
#include "nm_funcs.h"

namespace nm {

u32 dl_load_image_tlut(u32 *dl, s32 id);                                                   // 0x800E0C84
void dl_call_tlut16_800F5540(u32 *dl);                                                     // 0x800E0DAC
s32 ovla_stub_800E0DD4(u32 *dl);                                                           // 0x800E0DD4
s32 ovla_stub_800E0DEC(u32 *dl);                                                           // 0x800E0DEC
u32 dl_load_text_bitmap(u32 *dl, s32 id, s32 flags);                                       // 0x800E0E04
u32 dl_load_text_bitmap_key(u32 *dl, s32 key, s32 flags);                                  // 0x800E1024
u32 dl_text_tlut_only(u32 *dl, s32 id, s32 unused, s32 flags);                             // 0x800E1230
u32 dl_load_text_rows(u32 *dl, s32 id, s32 row, s32 rows);                                 // 0x800E129C
void dl_load_tile(u32 *dl, u32 img, s32 depth, s32 width, s32 unused, s32 uls, s32 ult, s32 lrs,
                  s32 lrt);                                                                // 0x800E1448
s32 res_cache_count(s32 unloaded);                                                         // 0x800E1768
s32 cam_keys_count(u32 keys);                                                              // 0x800E17C0
s32 cam_keys_eval(u32 keys, s32 count, s32 t, u32 out, s32 channel);                       // 0x800E17EC
void cam_path_init(u32 table);                                                             // 0x800E18E4
void cam_views_default(u32 cams);                                                          // 0x800E19BC
void cam_path_update(s32 no_apply);                                                        // 0x800E1A54
s32 cam_path_snap(s32 id);                                                                 // 0x800E1C2C
void cam_path_stop(void);                                                                  // 0x800E1D7C
s32 cam_path_start(s32 from, s32 to);                                                      // 0x800E1DA8
s32 cam_path_restart(s32 from, s32 to);                                                    // 0x800E1FE0
void cam_path_values(f32 *ex, f32 *ey, f32 *ez, f32 *tx, f32 *ty, f32 *tz);                // 0x800E201C
void cam_path_applied(f32 *ex, f32 *ey, f32 *ez, f32 *tx, f32 *ty, f32 *tz);               // 0x800E2070

// Not decompiled yet (main segment or another file):
u32 ovla_800E0680(s32 id, u32 *pixels, u32 *palette);   // 0x800E0680: resource image: *palette = rec + 16, *pixels after it
u32 ovla_800DF3BC(s32 id, s32 flags);                   // 0x800DF3BC: resource cache acquire (id >= 0 file, < 0 text), returns its data
u32 ovla_800DF4D0(s32 key, s32 flags);                  // 0x800DF4D0: ovla_800DF3BC(key | 0xC0000000, flags)
f32 ovla_800DEF28(s32 t, u32 keys, s32 count, u32 work); // 0x800DEF28: cubic Hermite key evaluation with tangents `work`
void ovla_800DECC0(u32 keys, s32 count, u32 work);      // 0x800DECC0: computes the 256-byte tangent table for keys
void ovla_800E2120(f32 ex, f32 ey, f32 ez, f32 tx, f32 ty, f32 tz);  // 0x800E2120: stores the camera eye / target at 0x80104478

}  // namespace nm
