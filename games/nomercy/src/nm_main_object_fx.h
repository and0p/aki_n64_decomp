// Declarations for nm_main_object_fx.cpp (main segment 0x80023250-0x80023E9C): F3DEX2 display lists for a CI4 texture with a
// 16-colour palette drawn on a 4-vertex quad, and the loose objects' animated effect sprite (objects of type 31 / 32:
// a 12-frame or 14-frame flipbook, triple-buffered display lists). Static decomp, not yet run against a recording.
#pragma once
#include "nm_funcs.h"

namespace nm {

u32 dl_load_ci4_texture(u32 tex, u32 dl, u16 kind);                     // 0x80023250: returns the G_ENDDL slot
void node_set_vtx_dl(u32 node, u32 vtx, u32 dl, s16 count);             // 0x80023598
void object_fx_start(s16 obj, u8 kind);                                // 0x8002360C
void object_fx_draw(s16 obj);                                          // 0x8002365C
u16 object_fx_colour5551(s16 obj);                                     // 0x80023A20
u32 dl_textured_quad(u32 tex, u32 dl, u32 vtx);                        // 0x80023AC4: returns the G_ENDDL slot

}  // namespace nm
