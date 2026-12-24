// wt_main_cam_material.cpp: see README.md. Decompiled by difference from games/revenge/src/rv_main_cam_material.cpp;
// checked against the
// machine code only.
#include "wt_funcs.h"
#include "wt_libultra.h"

namespace wt {

// N64 0x80003388: clears the frame word the graphics thread reads (0x80040FFC, as gfx_sync_reset does) and sets
// halfword +10 of the two camera records `rec_a` and `rec_b` to 1.
// No Mercy: gfx_frame_clear (0x80003044). It clears only the frame word and does not touch the two records.
void gfx_frame_clear(u32 rec_a, u32 rec_b) {
    mem_w32(0x80040FFC, 0);  // the frame handed to the gfx thread (No Mercy's A_GFX_FRAME)
    mem_w16(rec_a + 10, 1);
    mem_w16(rec_b + 10, 1);
}

// N64 0x80006F6C: a material's display list at its cursor (+16) for a CI 4-bit texture: the G_CULLDL when the
// material has one (+12 set, s8 +2 < 9), the render mode 0x00504240, G_SETPRIMCOLOR (0, 0, 0, 208), the combiner
// FCFFB3FF : FF64FE7F, the palette load (TLUT from +28), the 4-bit texture as a 16-bit block load from the header
// at +24 (data at header + 8), the render tile and its size, then a branch to +20 or G_ENDDL. Sets +8 / +10 to the
// texture's width / height (1 << the header's mask bytes). Returns nothing. Fast3D (F3D) opcodes.
// No Mercy: material_dl_build_prim (0x8000EE30). Takes no alpha (the prim colour is the constant 208); the cursor
// is +16 (No Mercy +24), the header +24 (+32), the branch +20 (+28); the combiner's second word is FF64FE7F (No
// Mercy FF65FEFF); no cycle-type / TLUT othermode words (F3D: G_SETOTHERMODE_L is 0xB9); the palette and texture
// loads and the tile size are written out here, with the addresses + 0x80000000; the branch is 0x06010000 / end
// 0xB8000000.
void material_dl_build_prim(u32 mat) {
    u32 hdr = mem_u32(mat + 24);  // texture header: +4 cms, +5 cmt, +6 masks, +7 maskt, data at +8
    u32 t = mem_u32(mat + 16);    // display-list cursor
    u32 cms = mem_u8(hdr + 4);
    u32 cmt = mem_u8(hdr + 5);
    u32 masks = mem_u8(hdr + 6);
    u32 maskt = mem_u8(hdr + 7);
    mem_w16(mat + 8, (u16)(1u << (masks & 31)));   // width
    mem_w16(mat + 10, (u16)(1u << (maskt & 31)));  // height
    if (mem_u32(mat + 12) != 0 && mem_s8(mat + 2) < 9) {
        // G_CULLDL over vertices s8 +3 .. +3 + +2
        mem_w32(t, 0xBE000000u | ((u32)((s32)mem_s8(mat + 3) << 1) & 0xFFFF));
        mem_w32(t + 4, (u32)(((s32)mem_s8(mat + 3) + (s32)mem_s8(mat + 2)) << 1) & 0xFFFF);
        t += 8;
    }
    mem_w32(t, 0xB900031D);  // G_SETOTHERMODE_L: render mode
    mem_w32(t + 4, 0x00504240);
    t += 8;
    mem_w32(t, 0xFA000000);  // G_SETPRIMCOLOR
    mem_w32(t + 4, 208);
    t += 8;
    mem_w32(t + 4, 0xFF64FE7F);  // G_SETCOMBINE
    mem_w32(t, 0xFCFFB3FF);
    t += 8;
    mem_w32(t, 0xFD100000);  // G_SETTIMG: the palette (RGBA 16-bit)
    mem_w32(t + 4, mem_u32(mat + 28) + 0x80000000u);
    t += 8;
    mem_w32(t, 0xE8000000);  // G_RDPTILESYNC
    mem_w32(t + 4, 0);
    t += 8;
    mem_w32(t + 4, 0x07000000);  // G_SETTILE: load tile 7 at TMEM 0x100
    mem_w32(t, 0xF5000100);
    t += 8;
    mem_w32(t, 0xE6000000);  // G_RDPLOADSYNC
    mem_w32(t + 4, 0);
    t += 8;
    mem_w32(t, 0xF0000000);  // G_LOADTLUT: 16 colours
    mem_w32(t + 4, 0x0703C000);
    t += 8;
    mem_w32(t, 0xE7000000);  // G_RDPPIPESYNC
    mem_w32(t + 4, 0);
    t += 8;
    mem_w32(t, 0xFD500000);  // G_SETTIMG: the texture (CI 16-bit)
    mem_w32(t + 4, mem_u32(mat + 24) + 0x80000008u);
    t += 8;
    u32 wrap_t = (cmt & 3) << 18;
    u32 mask_t = (maskt & 0xF) << 14;
    u32 wrap_s = (cms & 3) << 8;
    u32 mask_s = (masks & 0xF) << 4;
    mem_w32(t, 0xF5500000);  // G_SETTILE: load tile 7
    mem_w32(t + 4, wrap_t | 0x07000000 | mask_t | wrap_s | mask_s);
    t += 8;
    mem_w32(t, 0xE6000000);  // G_RDPLOADSYNC
    mem_w32(t + 4, 0);
    t += 8;
    u32 load = t;
    t += 8;
    mem_w32(load, 0xF3000000);  // G_LOADBLOCK
    s32 w = mem_s16(mat + 8);
    s32 h = mem_s16(mat + 10);
    s32 lrs = (s32)((u32)w * (u32)h + 3) >> 2;  // texels in 16-bit words, less one
    lrs = lrs - 1;
    s32 lrs_c = 2047;
    if (lrs < 2047)
        lrs_c = lrs;
    s32 words = w / 16;  // a line's 64-bit words (rounded toward zero)
    s32 num = words > 0 ? words : 1;
    s32 den = words > 0 ? words : 1;
    s32 dxt = WT_DIV(num + 2047, den);
    mem_w32(load + 4, ((u32)dxt & 0xFFF) | 0x07000000 | (((u32)lrs_c & 0xFFF) << 12));
    mem_w32(t, 0xE7000000);  // G_RDPPIPESYNC
    mem_w32(t + 4, 0);
    t += 8;
    // G_SETTILE: render tile 0, CI 4-bit, line ((w >> 1) + 7) >> 3
    mem_w32(t, ((u32)((((s32)mem_s16(mat + 8) >> 1) + 7) >> 3 & 0x1FF) << 9) | 0xF5400000u);
    mem_w32(t + 4, wrap_t | mask_t | wrap_s | mask_s);
    t += 8;
    mem_w32(t, 0xF2000000);  // G_SETTILESIZE
    mem_w32(t + 4, (((u32)(((s32)mem_s16(mat + 8) - 1) << 2) & 0xFFF) << 12) |
                       ((u32)(((s32)mem_s16(mat + 10) - 1) << 2) & 0xFFF));
    t += 8;
    if (mem_u32(mat + 20) != 0) {
        mem_w32(t, 0x06010000);  // G_DL, no push: branch to the next list
        mem_w32(t + 4, mem_u32(mat + 20) + 0x80000000u);
    } else {
        mem_w32(t, 0xB8000000);  // G_ENDDL
        mem_w32(t + 4, 0);
    }
}

// N64 0x80007304: an untextured material's display list at its cursor (+16): the G_CULLDL when the material has
// one (+12 set, s8 +2 < 9), the render mode 0x0F0A4000, the combiner FC45FE8B : FFFFF9FC, then a branch to +20 or
// G_ENDDL. Returns nothing. Fast3D (F3D) opcodes.
// No Mercy: material_dl_build_untextured (0x8000F278). No tinted two-cycle variant and no cycle-type word: always
// the one combiner; the cursor is +16 (No Mercy +24), the branch +20 (+28) with + 0x80000000 (No Mercy
// - 0x80000000); F3D opcodes (0xB9 render mode, 0x06 branch, 0xB8 end).
void material_dl_build_untextured(u32 mat) {
    u32 t = mem_u32(mat + 16);  // display-list cursor
    if (mem_u32(mat + 12) != 0 && mem_s8(mat + 2) < 9) {
        // G_CULLDL over vertices s8 +3 .. +3 + +2
        mem_w32(t, 0xBE000000u | ((u32)((s32)mem_s8(mat + 3) << 1) & 0xFFFF));
        mem_w32(t + 4, (u32)(((s32)mem_s8(mat + 3) + (s32)mem_s8(mat + 2)) << 1) & 0xFFFF);
        t += 8;
    }
    mem_w32(t, 0xB900031D);  // G_SETOTHERMODE_L: render mode
    mem_w32(t + 4, 0x0F0A4000);
    t += 8;
    mem_w32(t + 4, 0xFFFFF9FC);  // G_SETCOMBINE
    mem_w32(t, 0xFC45FE8B);
    t += 8;
    if (mem_u32(mat + 20) != 0) {
        mem_w32(t, 0x06010000);  // G_DL, no push: branch to the next list
        mem_w32(t + 4, mem_u32(mat + 20) + 0x80000000u);
    } else {
        mem_w32(t, 0xB8000000);  // G_ENDDL
        mem_w32(t + 4, 0);
    }
}

// N64 0x80006954: writes a textured material's display list at its cursor (mat +16) and returns the address of the
// last command written (the G_DL or G_ENDDL). The texture header (mat +24) gives cms / cmt / log2 width / log2
// height in bytes 4-7 and its format in byte 2 (1 = CI 8-bit, else CI 4-bit); width / height (1 << log2) are stored
// at +8 / +10. Fast3D / F3DEX 1 opcodes.
// - state_from_caller 0: render mode 0x0F0A7008 (G_SETOTHERMODE_L 0xB9) and combiner FC15FE2B : FFFFF3F9.
// - otherwise, when +12 (vertices) is set and the s8 at +2 is < 9: G_CULLDL (0xBE) over vertices +3 .. +3 + +2.
// - palette load (G_SETTIMG of +28, tile 7, G_LOADTLUT of 16 or 256 colours), texture block load (G_SETTIMG of
//   the header + 8 as 16-bit, G_SETTILE tile 7, G_LOADBLOCK), the render tile (CI 4b or 8b) and the tile size.
// - G_DL branch (0x06, no push) to +20, or G_ENDDL (0xB8) when +20 is zero.
// No Mercy: material_dl_build (0x8000E784). Other offsets (cursor +16, header +24, palette +28, vertices +12, branch
// target +20) and the older microcode's opcodes; no G_TEXTURE, no G_SETTLUT, no cycle-type command and no tinted
// (two-cycle) combiner: one combiner whatever mat +6 says. The final G_DL is a branch (0x06010000).
u32 material_dl_build(u32 mat, s16 state_from_caller) {
    u32 hdr = mem_u32(mat + 24);
    u32 cur = mem_u32(mat + 16);
    u32 cms = mem_u8(hdr + 4);    // sp+168
    u32 cmt = mem_u8(hdr + 5);    // sp+164
    u32 masks = mem_u8(hdr + 6);  // t1
    u32 maskt = mem_u8(hdr + 7);  // t2
    mem_w16(mat + 8, (u16)(1u << (masks & 31)));  // sllv: low 5 bits of the shift
    mem_w16(mat + 10, (u16)(1u << (maskt & 31)));
    if (state_from_caller == 0) {
        mem_w32(cur, 0xB900031D);      // G_SETOTHERMODE_L: render mode
        mem_w32(cur + 4, 0x0F0A7008);
        mem_w32(cur + 8, 0xFC15FE2B);  // G_SETCOMBINE
        mem_w32(cur + 12, 0xFFFFF3F9);
        cur += 16;
    } else if (mem_u32(mat + 12) != 0 && mem_s8(mat + 2) < 9) {
        // G_CULLDL: first vertex +3, last +3 + +2, each times 2.
        mem_w32(cur, 0xBE000000u | ((u32)(mem_s8(mat + 3) << 1) & 0xFFFF));
        mem_w32(cur + 4, (u32)((mem_s8(mat + 3) + mem_s8(mat + 2)) << 1) & 0xFFFF);
        cur += 8;
    }
    // G_SETTILE word 1 bits shared by the load and render tiles: cmt, maskt, cms, masks.
    u32 cmt_bits = (cmt & 3) << 18;      // t3
    u32 maskt_bits = (maskt & 0xF) << 14;  // t4
    u32 cms_bits = (cms & 3) << 8;       // t5
    u32 masks_bits = (masks & 0xF) << 4;   // sp+4
    u32 wrap = cmt_bits | maskt_bits | cms_bits | masks_bits;
    if (mem_u8(mem_u32(mat + 24) + 2) != 1) {
        // CI 4-bit.
        mem_w32(cur, 0xFD100000);  // G_SETTIMG RGBA 16b: the palette
        mem_w32(cur + 4, mem_u32(mat + 28) + 0x80000000u);
        mem_w32(cur + 8, 0xE8000000);  // G_RDPTILESYNC
        mem_w32(cur + 12, 0);
        mem_w32(cur + 16, 0xF5000100);  // G_SETTILE tile 7, tmem 0x100
        mem_w32(cur + 20, 0x07000000);
        mem_w32(cur + 24, 0xE6000000);  // G_RDPLOADSYNC
        mem_w32(cur + 28, 0);
        mem_w32(cur + 32, 0xF0000000);  // G_LOADTLUT tile 7, 16 colours
        mem_w32(cur + 36, 0x0703C000);
        mem_w32(cur + 40, 0xE7000000);  // G_RDPPIPESYNC
        mem_w32(cur + 44, 0);
        mem_w32(cur + 48, 0xFD500000);  // G_SETTIMG CI 16b: texels after the 8-byte header
        mem_w32(cur + 52, mem_u32(mat + 24) + 0x80000008u);
        mem_w32(cur + 56, 0xF5500000);  // G_SETTILE CI 16b tile 7
        mem_w32(cur + 60, cmt_bits | 0x07000000u | maskt_bits | cms_bits | masks_bits);
        mem_w32(cur + 64, 0xE6000000);  // G_RDPLOADSYNC
        mem_w32(cur + 68, 0);
        // G_LOADBLOCK tile 7: lrs = min((w * h + 3) / 4 - 1, 2047), dxt = (2047 + w/16) / (w/16), w/16 at least 1.
        mem_w32(cur + 72, 0xF3000000);
        s32 w = mem_s16(mat + 8);
        s32 h = mem_s16(mat + 10);
        s32 lrs = (((s32)((u32)w * (u32)h) + 3) >> 2) - 1;  // multu, low word
        s32 lrs_clamped = lrs < 2047 ? lrs : 2047;
        s32 words = w / 16;
        s32 dxt_num = (words > 0 ? words : 1) + 2047;
        s32 dxt = WT_DIV(dxt_num, words > 0 ? words : 1);
        mem_w32(cur + 76, ((u32)dxt & 0xFFF) | 0x07000000u | (((u32)lrs_clamped & 0xFFF) << 12));
        mem_w32(cur + 80, 0xE7000000);  // G_RDPPIPESYNC
        mem_w32(cur + 84, 0);
        // G_SETTILE CI 4b tile 0: line = ((w >> 1) + 7) >> 3.
        mem_w32(cur + 88, ((u32)((((mem_s16(mat + 8) >> 1) + 7) >> 3) & 0x1FF) << 9) | 0xF5400000u);
        mem_w32(cur + 92, wrap);
        mem_w32(cur + 96, 0xF2000000);  // G_SETTILESIZE tile 0
        mem_w32(cur + 100, ((((u32)(mem_s16(mat + 8) - 1) << 2) & 0xFFF) << 12) |
                               (((u32)(mem_s16(mat + 10) - 1) << 2) & 0xFFF));
        cur += 104;
    } else {
        // CI 8-bit.
        mem_w32(cur, 0xFD100000);  // G_SETTIMG RGBA 16b: the palette
        mem_w32(cur + 4, mem_u32(mat + 28) + 0x80000000u);
        mem_w32(cur + 8, 0xE8000000);  // G_RDPTILESYNC
        mem_w32(cur + 12, 0);
        mem_w32(cur + 16, 0xF5000100);  // G_SETTILE tile 7, tmem 0x100
        mem_w32(cur + 20, 0x07000000);
        mem_w32(cur + 24, 0xE6000000);  // G_RDPLOADSYNC
        mem_w32(cur + 28, 0);
        mem_w32(cur + 32, 0xF0000000);  // G_LOADTLUT tile 7, 256 colours
        mem_w32(cur + 36, 0x073FC000);
        mem_w32(cur + 40, 0xE7000000);  // G_RDPPIPESYNC
        mem_w32(cur + 44, 0);
        mem_w32(cur + 48, 0xFD500000);  // G_SETTIMG CI 16b: texels after the 8-byte header
        mem_w32(cur + 52, mem_u32(mat + 24) + 0x80000008u);
        mem_w32(cur + 56, 0xF5500000);  // G_SETTILE CI 16b tile 7
        mem_w32(cur + 60, cmt_bits | 0x07000000u | maskt_bits | cms_bits | masks_bits);
        mem_w32(cur + 64, 0xE6000000);  // G_RDPLOADSYNC
        mem_w32(cur + 68, 0);
        // G_LOADBLOCK tile 7: lrs = min((w * h + 1) / 2 - 1, 2047), dxt = (2047 + w/8) / (w/8), w/8 at least 1.
        mem_w32(cur + 72, 0xF3000000);
        s32 w = mem_s16(mat + 8);
        s32 h = mem_s16(mat + 10);
        s32 lrs = (((s32)((u32)w * (u32)h) + 1) >> 1) - 1;  // multu, low word
        s32 lrs_clamped = lrs < 2047 ? lrs : 2047;
        s32 words = w / 8;
        s32 dxt_num = (words > 0 ? words : 1) + 2047;
        s32 dxt = WT_DIV(dxt_num, words > 0 ? words : 1);
        mem_w32(cur + 76, ((u32)dxt & 0xFFF) | 0x07000000u | (((u32)lrs_clamped & 0xFFF) << 12));
        mem_w32(cur + 80, 0xE7000000);  // G_RDPPIPESYNC
        mem_w32(cur + 84, 0);
        // G_SETTILE CI 8b tile 0: line = (w + 7) >> 3.
        mem_w32(cur + 88, ((u32)(((mem_s16(mat + 8) + 7) >> 3) & 0x1FF) << 9) | 0xF5480000u);
        mem_w32(cur + 92, wrap);
        mem_w32(cur + 96, 0xF2000000);  // G_SETTILESIZE tile 0
        mem_w32(cur + 100, ((((u32)(mem_s16(mat + 8) - 1) << 2) & 0xFFF) << 12) |
                               (((u32)(mem_s16(mat + 10) - 1) << 2) & 0xFFF));
        cur += 104;
    }
    if (mem_u32(mat + 20) != 0) {
        mem_w32(cur, 0x06010000);  // G_DL, branch (no push)
        mem_w32(cur + 4, mem_u32(mat + 20) + 0x80000000u);
    } else {
        mem_w32(cur, 0xB8000000);  // G_ENDDL
        mem_w32(cur + 4, 0);
    }
    return cur;
}

// N64 0x80006934: stores the three floats x, y, z at `out` (+0, +4, +8): a vec3 set.
// Revenge: vec3_set (0x800056F4).
void vec3_set(u32 out, f32 x, f32 y, f32 z) {
    mem_wf32(out + 0, x);
    mem_wf32(out + 4, y);
    mem_wf32(out + 8, z);
}
}  // namespace wt
