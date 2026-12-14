// Main segment 0x80010800-0x80013FD4: a palette-to-IA16 converter, the display-list pools, the special body's vertex
// morph, small matrix helpers, model bounds, the animation tables (file 703 and the per-animation index), the
// animation streams' set-up / tear-down / open, and the per-slot model size. Static decomp, not yet run against a recording.
#pragma once
#include "nm_funcs.h"

namespace nm {

void tlut_channel_to_ia16(u32 tlut, u8 channel);                              // 0x80010800
void gfx_pool_alloc(u32 pool, u16 n_vtx, u16 n_cmd);                   // 0x8001089C
void gfx_pool_reset(u32 pool);                                         // 0x8001092C
void gfx_pool_free(u32 pool);                                          // 0x80010938
u32 gfx_pool_take_vtx(u32 pool, u16 n);                                // 0x80010980
u32 gfx_pool_take_cmds(u32 pool, u16 n);                               // 0x800109E8
void mesh_morph_load(s16 slot, u32 mesh, u16 file_a, u16 file_b);      // 0x80010A50
void morph_buffers_free();                                               // 0x80010BD8
void mesh_morph_lerp(s16 slot, u32 mesh, f32 t);                       // 0x80010C84
void gu_link_dummy();                                                  // 0x80010D58
void mtx_perspective_inv(f32 *m, f32 fovy, f32 aspect, f32 near_z, f32 far_z);  // 0x8001106C
void mtx_mul_point_col(const f32 *m, f32 x, f32 y, f32 z, f32 *ox, f32 *oy, f32 *oz);  // 0x80011148
void mtx_mul_point_xz(const f32 *m, f32 x, f32 y, f32 z, f32 *ox, f32 *oz);  // 0x800111F4
void model_build_set(s16 slot, s8 type);                               // 0x80011528
void vtx_bounds(const ModelNode *node, Vec3 *center, Vec3 *max, Vec3 *min);  // 0x80011554
s16 anim_slot_anim(s16 slot);                                          // 0x8001195C
s16 anim_slot_frame(s16 slot);                                         // 0x80011980
void anim_index_build();                                               // 0x800119A4
f32 anim_turn_deg(s16 anim);                                           // 0x80011A78
u32 anim_slot_event(s16 slot);                                         // 0x80011AE8
void anim_records_load();                                              // 0x80011B68
void anim_records_free();                                              // 0x80011BAC
u32 anim_events_ptr(s16 anim);                                         // 0x80011D30 (symbol anim_record)
void anim_system_init();                                               // 0x80011D64
void anim_system_free();                                                   // 0x80011EE0
void model_part_bounds(s16 slot);                                      // 0x80011FB8
void model_scale_apply(s16 slot);                                      // 0x800120DC
void anim_load(s16 slot, s16 anim, s16 frame);                         // 0x80012994
f32 model_size_scale(s16 slot);                                        // 0x80013F00
void model_size_set(s16 slot, u16 size);                               // 0x80013F48
s16 model_body_class(s16 slot);                                        // 0x80013FBC

}  // namespace nm
