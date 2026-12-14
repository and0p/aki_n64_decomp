// Declarations for nm_main_model_tex.cpp (main segment 0x80019D88-0x8001B320): stamping a wrestler model's texture layers
// (model_build_textures, the blood / class marks), fixed and packed appearances, a few arena / crowd helpers (ring
// bounce, crowd nodes, arena_build). Static decomp, not yet run against a recording.
#pragma once
#include "nm_funcs.h"

namespace nm {

void model_build_textures(s16 slot, u32 rec);                          // 0x80019D88: rec = 0x800A8980 + 624 * slot
void appearance_fixed(s16 name, s16 bank, u8 *appearance, s32 a3);    // 0x8001A4A4: the caller's stack copy
void palette_keys_copy(s16 slot, u32 dst);                             // 0x8001A5C4
void texture_stamp_by_class(s16 slot, s16 obj);                        // 0x8001A7B0
s32 slot_is_female(s16 slot);                                          // 0x8001A948
s32 facial_hair_limit(s8 hair);                                        // 0x8001A97C
void appearance_pack(const u8 *appearance, u32 packed);                // 0x8001A9A0: 63 bytes (stack copy) -> 23
void appearance_unpack(u32 packed, u8 *appearance);                    // 0x8001AC44: 23 bytes -> 63 (stack copy)
void scenery_modes_dl(u32 dl);                                         // 0x8001AEE0
void mesh_vtx_tiers(u32 mesh, u8 alpha, s32 base);                     // 0x8001AF80
void ring_bounce_start(u16 id);                                        // 0x8001B018
void wobble_timer_set(s16 frames);                                     // 0x8001B080
void announce_table_break(u8 v);                                                // 0x8001B08C
void announce_table_reset();                                                   // 0x8001B0B8
void crowd_nodes_hide();                                               // 0x8001B158
void table_group_show(s32 group);                                      // 0x8001B190 (clears the hidden bit: shows; names swapped with 0x8001B1D8)
void arena_build(s32 arena);                                           // 0x8001B220

}  // namespace nm
