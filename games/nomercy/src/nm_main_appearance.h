// Declarations for nm_main_appearance.cpp: the appearance -> model record builder (appearance_build) and the texture-layer
// stampers model_build_textures uses (band recolouring, layer palette key scan, the layer / hair / tattoo stampers)
// (0x80018A3C-0x80019D88). Static decomp, not yet run against a recording.
#pragma once
#include "nm_funcs.h"

namespace nm {

void appearance_build(const u8 *appearance, u32 rec);                          // 0x80018A3C
void band_recolour(s16 slot, u32 layer, s16 part, u8 band);                    // 0x80019550
void band_recolour(s16 slot, const u8 *cols, s16 part, s32 band);              // 0x80019550, host colour buffer
u8 layer_palette_scan(u32 pal, u32 band, u16 *colours, u16 *keys);             // 0x800196F0
u8 layer_palette_keys(s16 slot, u32 list, u32 parts, u32 out, u32 count);      // 0x80019890
void layers_stamp(s16 slot, u32 list, u32 parts, u8 band, s8 face_yoff);       // 0x800199CC
void hair_layers_stamp(s16 slot, u32 list, u32 parts, s32 colour);             // 0x80019B38
void tattoo_layers_stamp(s16 slot, u32 list, u32 parts, u8 tone);              // 0x80019C54

}  // namespace nm
