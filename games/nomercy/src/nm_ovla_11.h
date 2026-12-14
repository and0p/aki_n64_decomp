// Declarations for nm_ovla_11.cpp (ovl_a 0x800E58E0-0x800E6AB8): the Controller Pak save of the created wrestlers,
// the Transfer Pak signature check, the menus' four preview models (animation, floor height, light, title belt) and
// the title holders table. Static decomp, not yet run against a recording.
#pragma once
#include "nm_funcs.h"

namespace nm {

s32 cpak_save_created(s32 channel);                                       // 0x800E58E0
void edit_slot83_move_to(s32 roster);                                     // 0x800E5A44
u32 gbpak_buffer_get();                                                   // 0x800E5AF8
s32 gbpak_save_check();                                                   // 0x800E5B04
s32 gbpak_save_write_back();                                              // 0x800E5BF4
void preview_models_init();                                               // 0x800E5C30
void preview_models_free();                                               // 0x800E5D50
void arena_floor_height(u32 pos, s32 flags);                              // 0x800E5D74
s16 preview_model_frame(s32 slot);                                        // 0x800E5F3C
void preview_point_get(s32 who, u32 out);                                 // 0x800E5F64
void preview_model_ground_point(s32 slot, u32 out, s32 mode);             // 0x800E6020
s32 preview_anim_resolve(u32 entry, s32 anim);                            // 0x800E609C
void preview_light_params_set(s32 slot, s32 x, s32 y, s32 z, s32 level_a, s32 level_b);  // 0x800E61FC
void preview_model_update(s32 slot, s32 angle);                           // 0x800E6274
s32 preview_appearance_changed(u32 entry, s32 with_byte9);                // 0x800E6540
void preview_appearance_revert(u32 entry, s32 with_byte9);                // 0x800E65E8
void title_holder_set(s32 title, u16 roster_a, u8 attire_a, u16 roster_b, u8 attire_b);  // 0x800E665C
void title_holders_check(s32 vacant_only);                                // 0x800E66E4
void preview_belt_update(s32 slot);                                       // 0x800E6824

// Not decompiled yet (main segment or another file):
void ovla_800E2784(u32 out, f32 x, f32 y, f32 z);                         // 0x800E2784: vec3_set(out, x, y, z) wrapper
void ovla_800E299C(u32 packed, u32 attire);                               // 0x800E299C: packs a 78-byte attire into 68 bytes
void ovla_800E2AC0(u32 dst, u32 src);                                     // 0x800E2AC0: copies a 216-byte wrestler block (184 + 32)
void ovla_800E31C4(s32 roster);                                           // 0x800E31C4: repacks one wrestler into the save buffers (flash_save_write for stock ones)
void ovla_800E347C();                                                     // 0x800E347C: unpacks the stock wrestlers 1-83 from 0x800F6134
void ovla_800E3664();                                                     // 0x800E3664: clears the title table 0x800A3EB0 and refills it from the save buffer
void ovla_800E37D4();                                                     // 0x800E37D4: packs the title table 0x800A3EB0 into the save buffer
void ovla_800E4B30(u32 dst, u32 src, s32 len);                            // 0x800E4B30: big-endian u32 checksum of src[0..len) at dst
void ovla_800E4BA4();                                                     // 0x800E4BA4: pads_lock, 0x800F6138 = its result
void ovla_800E4BC8();                                                     // 0x800E4BC8: pads_unlock, 0x800F6138 = 0
s32 ovla_800E4E6C(s32 channel);                                           // 0x800E4E6C: opens (or creates) the game's Controller Pak file
s32 ovla_800E547C();                                                      // 0x800E547C: writes the 8960-byte image 0x80104BD0 to the Controller Pak file
s32 func_8003D7C0(u32 str);                                               // 0x8003D7C0: strlen (C library; not in nm_libultra.h)

}  // namespace nm
