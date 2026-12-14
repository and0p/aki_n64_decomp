// Declarations for nm_main_objects_draw.cpp (main segment 0x8002585C-0x80026BD4): the ladder / ladder-match models (build and
// free), the weapon-off mask, the per-wrestler attached model and billboard quad, objects_draw (the objects' render
// nodes each draw), the little-endian bit stream, and the game thread (its overlay loop). Static decomp, not yet run
// against a recording.
#pragma once
#include "nm_funcs.h"
#include "nm_main_text.h"  // BitStream

namespace nm {

void weapon_models_build();                                            // 0x8002585C (stub name sub_8002585C)
void weapon_models_free();                                             // 0x80025B4C
void weapon_off_mask_build();                                          // 0x80025BA8
void body_prop_set(s16 q, s16 slot, u16 kind);                         // 0x80025C98
void anim_quad_show(s16 slot, s16 v);                                  // 0x80025EA4
void objects_draw();                                                   // 0x80025F40
void bitstream_init(BitStream *bs, u32 buf, u8 size);                  // 0x800266D0
s32 bitstream_write(BitStream *bs, u32 value, s32 n);                  // 0x800266E4
u32 bitstream_read(BitStream *bs, s32 n);                              // 0x80026798
void game_thread_start(u32 arg);                                       // 0x80026830
void game_thread(u32 arg);                                             // 0x80026888: never returns
void game_thread_epilogue();                                           // 0x80026BB4: unreachable tail of game_thread

}  // namespace nm
