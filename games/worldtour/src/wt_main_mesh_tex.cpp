// wt_main_mesh_tex.cpp: see README.md. Decompiled by difference from games/revenge/src/rv_main_mesh_tex.cpp; checked
// against the
// machine code only.
#include "wt_funcs.h"
#include "wt_libultra.h"

namespace wt {

// N64 0x800065C8: mirrors the sprite's texture (word +24) left to right (tex_mirror_x).
// No Mercy: sprite_flip_x (0x8000D230). The texture word is at +24 (No Mercy +32); the mirror is tex_mirror_x
// (No Mercy's tex_mirror_x, func_80010170).
void sprite_flip_x(u32 sprite) { tex_mirror_x(mem_u32(sprite + 24)); }

// N64 0x800065E8: sets a display record's vertex load: +0 = 1, +44 = count, +46 = first index, +48 = verts +
// first * 16 (the first vertex), or 0 when count is 0.
// No Mercy: disp_rec_set_verts (0x8000D24C). No difference found.
void disp_rec_set_verts(u32 rec, u32 verts, s16 count, s16 first) {
    mem_w32(rec + 0, 1);
    mem_w16(rec + 44, (u16)count);
    mem_w16(rec + 46, (u16)first);
    if (count != 0)
        mem_w32(rec + 48, verts + (u32)((s32)first << 4));
    else
        mem_w32(rec + 48, 0);
}

// N64 0x80006788: frees a node's buffers when `part` is loaded (byte +0, cleared here): node +16 (heap_free, then
// 0), node_attach_display(node, 0); then each of part +12 / +16 / +20 / +24 / +28, freed and zeroed when set.
// No Mercy: node_buffers_free (0x8000D3F8). The part's buffers are the five words +12..+28, each freed on its own;
// No Mercy frees +16 (one block holding +20..+28) or +20 / +24 / +28 unless +48 marks them shared, then +32 / +36.
void node_buffers_free(u32 node, u32 part) {
    if (mem_u8(part) == 0)
        return;
    mem_w8(part, 0);
    if (mem_u32(node + 16) != 0) {
        heap_free(mem_u32(node + 16));
        mem_w32(node + 16, 0);
    }
    node_attach_display(node, 0);
    for (u32 off = 12; off <= 28; off += 4) {
        if (mem_u32(part + off) != 0) {
            heap_free(mem_u32(part + off));
            mem_w32(part + off, 0);
        }
    }
}

// N64 0x80006860: sets camera `cam`'s view with no roll: the projection guPerspectiveF(33 degrees, 4:3
// (0x3FAAAAAB), near 100, far 4000, scale 1) into 0x80047B50, the view guLookAtF(eye, target, up (0, 1, 0)) into
// 0x80047B90; camera_viewproj_set forms the view-projection product, camera_persp_norm_set stores perspNorm in the
// camera record.
// No Mercy: camera_set_view (0x8000E098). Does not remember eye / target in globals; near / far are 100 / 4000
// (No Mercy 16 / 8192). The library builds the matrices in host temporaries, copied to RDRAM here (the original
// passes the RDRAM matrices to the library directly).
void camera_set_view(u32 cam, f32 eye_x, f32 eye_y, f32 eye_z, f32 target_x, f32 target_y, f32 target_z) {
    f32 proj[16];
    u16 persp_norm = 0;  // sp+54; written by the library
    mtx_perspective(proj, &persp_norm, 33.0f, 1.33333337f, 100.0f, 4000.0f, 1.0f);  // aspect f32 0x3FAAAAAB
    for (u32 i = 0; i < 16; i++)
        mem_wf32(0x80047B50 + 4 * i, proj[i]);  // the match projection matrix
    f32 view[16];
    mtx_lookat(view, eye_x, eye_y, eye_z, target_x, target_y, target_z, 0.0f, 1.0f, 0.0f);
    for (u32 i = 0; i < 16; i++)
        mem_wf32(0x80047B90 + 4 * i, view[i]);  // the match view matrix
    camera_viewproj_set(cam, 0x80047B50, 0x80047B90);
    camera_persp_norm_set(cam, persp_norm);
}

// N64 0x80006630: seam skinning of a model part (`part`: +2 s8 vertex count, +4 s8 count A, +5 s8 count B, +12 its
// vertex buffer, +32 / +36 two extra display records). Only when both A and B are positive:
// - the node's own display record (node +20) loads count - (A + B) vertices from index A + B (own matrix);
// - record +36 (allocated with node_display_append(node), which appends it to the node's chain, when zero; when it
//   already
//   exists it is linked after the node's own record) loads B vertices from index A, with node_b's matrix (+4);
// - record +32 (likewise, linked after record +36) loads A vertices from index 0, with node_a's matrix (+4).
// Otherwise the existing extra records get a zero-vertex load and the node's own record is left alone.
// No Mercy: mesh_split_seam (0x8000D284). Offsets differ (vertices +12, records +32 / +36). Nothing is done unless
// both counts are positive (No Mercy handles each count on its own and always reloads the node's record); a
// record allocated here is not linked by this function (node_display_append appends it), and no +8 chain ends are
// written.
// Revenge: mesh_split_seam (0x80005014).
void mesh_split_seam(u32 node, u32 part, u32 node_b, u32 node_a) {
    if (mem_s8(part + 5) > 0 && mem_s8(part + 4) > 0) {
        u32 own = mem_u32(node + 20);  // sp+36
        u32 rec_b = mem_u32(part + 36);
        if (rec_b != 0)
            mem_w32(own + 8, rec_b);
        else
            mem_w32(part + 36, node_display_append(node));
        u32 rec_a = mem_u32(part + 32);
        if (rec_a != 0)
            mem_w32(mem_u32(part + 36) + 8, rec_a);
        else
            mem_w32(part + 32, node_display_append(node));
        s32 seam = mem_s8(part + 5) + mem_s8(part + 4);
        disp_rec_set_verts(own, mem_u32(part + 12), (s16)(mem_s8(part + 2) - seam), (s16)seam);
        mem_w32(mem_u32(part + 36) + 4, node_b);
        disp_rec_set_verts(mem_u32(part + 36), mem_u32(part + 12), mem_s8(part + 5), mem_s8(part + 4));
        mem_w32(mem_u32(part + 32) + 4, node_a);
        disp_rec_set_verts(mem_u32(part + 32), mem_u32(part + 12), mem_s8(part + 4), 0);
        return;
    }
    if (mem_u32(part + 36) != 0)
        disp_rec_set_verts(mem_u32(part + 36), mem_u32(part + 12), 0, 0);
    if (mem_u32(part + 32) != 0)
        disp_rec_set_verts(mem_u32(part + 32), mem_u32(part + 12), 0, 0);
}

// N64 0x80006780: sets a render node's display list pointer (node +16).
// Revenge: node_buffer_set (0x80005204).
void node_set_model(u32 node, u32 model) {
    mem_w32(node + 16, model);
}

}  // namespace wt
