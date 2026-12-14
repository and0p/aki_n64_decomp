// Declarations for nm_ovla_06.cpp: ovl_a (shared menu / mode code) colour-indexed texture display-list loaders
// (0x800DF938-0x800E0C80): TLUT + CI texture block loads, tile set-ups without a texel load, the texture header
// split and the texture-slot table. Static decomp, not yet run against a recording.
#pragma once
#include "nm_funcs.h"

namespace nm {

u32 packed_table_entry(u32 base, s32 index);
void dl_load_ci_block(u32 *dl, s32 is_ci8, s32 width, s32 height, u32 img, u32 tlut);
void dl_load_ci_block_wrap(u32 *dl, s32 is_ci8, s32 width, s32 height, u32 img, u32 tlut, s32 cms, s32 cmt,
                           s32 masks, s32 maskt);
void dl_ci_tlut_tiles(u32 *dl, s32 is_ci8, s32 width, u32 img, u32 tlut);
void dl_ci_tlut_tiles_w(u32 *dl, s32 is_ci8, s32 img_width, s32 tile_width, u32 img, u32 tlut);
u32 tex_header_split(u32 tex, u32 *out_img, u32 *out_tlut);
u32 tex_fetch_split(s32 id, u32 *out_img, u32 *out_tlut);
u32 dl_load_tex_id(u32 *dl, s32 id);
u32 tex_slot_get(s32 id, s32 slot);
u32 dl_load_tex_slot(u32 *dl, s32 id, s32 slot);
u32 dl_load_tex_id_wrap(u32 *dl, s32 id, s32 cms, s32 cmt, s32 masks, s32 maskt);
u32 dl_tiles_tex_id(u32 *dl, s32 id);
u32 dl_tiles_tex_hdr(u32 *dl, u32 tex);
u32 dl_tiles_tex_id_w(u32 *dl, s32 tile_width, s32 id, s32 byte_offset);
u32 dl_load_tex_id_rows(u32 *dl, s32 row, s32 rows, s32 id);
u32 dl_tiles_tex_id_rows(u32 *dl, s32 row, s32 id);

// Not decompiled yet (main segment or another file):
u32 ovla_800DF3BC(s32 id, u16 sub);  // 0x800DF3BC: resource cache lookup; returns the entry's data (+4) or 0

}  // namespace nm
