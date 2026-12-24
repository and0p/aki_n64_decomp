// rv_main_mesh_tex.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_main_mesh_tex.cpp; checked
// against the machine code only.
#include "rv_funcs.h"
#include "rv_libultra.h"

namespace revenge {

// N64 0x80004FC0: mirrors the sprite's texture (+24) left to right (tex_mirror_x).
// No Mercy: sprite_flip_x (0x8000D230). The texture pointer is at +24 (No Mercy +32).
void sprite_flip_x(u32 sprite) {
    tex_mirror_x(mem_u32(sprite + 24));
}

// N64 0x8000520C: frees a node's buffers when `rec` is loaded (byte +0, cleared here): node +16 (heap_free, then 0),
// node_attach_display(node, 0); then each of rec +12 / +16 / +20 freed unless rec +40 (their pool) is set, and
// zeroed either way; then +24 and +28 freed when set and zeroed.
// No Mercy: node_buffers_free (0x8000D3F8). No single-block case (No Mercy frees rec +16 as one block holding
// +20..+28 when it is set): here the three buffers that can come from a pool are +12 / +16 / +20, the pool +40, and
// the always-owned ones are +24 / +28 (No Mercy +20..+28 with the pool at +48, and +32 / +36).
void node_buffers_free(u32 node, u32 rec) {
    if (mem_u8(rec) == 0)
        return;
    mem_w8(rec, 0);
    if (mem_u32(node + 16) != 0) {
        heap_free(mem_u32(node + 16));
        mem_w32(node + 16, 0);
    }
    node_attach_display(node, 0);
    if (mem_u32(rec + 12) != 0) {
        if (mem_u32(rec + 40) == 0)
            heap_free(mem_u32(rec + 12));
        mem_w32(rec + 12, 0);
    }
    if (mem_u32(rec + 16) != 0) {
        if (mem_u32(rec + 40) == 0)
            heap_free(mem_u32(rec + 16));
        mem_w32(rec + 16, 0);
    }
    if (mem_u32(rec + 20) != 0) {
        if (mem_u32(rec + 40) == 0)
            heap_free(mem_u32(rec + 20));
        mem_w32(rec + 20, 0);
    }
    if (mem_u32(rec + 24) != 0) {
        heap_free(mem_u32(rec + 24));
        mem_w32(rec + 24, 0);
    }
    if (mem_u32(rec + 28) != 0) {
        heap_free(mem_u32(rec + 28));
        mem_w32(rec + 28, 0);
    }
}

// N64 0x80005304: sets camera `cam`'s view with no roll: remembers the eye at 0x80048580, builds the projection
// guPerspectiveF(33 degrees, 4:3 (0x3FAAAAAB), near 100, far 4000, scale 1) into 0x80048500 and the view
// guLookAtF(eye, target, up (0, 1, 0)) into 0x80048540; camera_viewproj_set forms the view-projection product,
// camera_persp_norm_set stores perspNorm in the camera record.
// No Mercy: camera_set_view (0x8000E098). Near / far are 100 / 4000 (No Mercy 16 / 8192), and the target is not
// stored (No Mercy keeps it at A_VIEW_TARGET).
// - The two gu builders write host matrices (their stubs' decl); the decomp copies each into the RDRAM image at the
//   address the asm passes, right after the call.
void camera_set_view(u32 cam, f32 eye_x, f32 eye_y, f32 eye_z, f32 target_x, f32 target_y, f32 target_z) {
    mem_wf32(0x80048580, eye_x);  // camera eye (No Mercy A_CAM_EYE)
    mem_wf32(0x80048584, eye_y);
    mem_wf32(0x80048588, eye_z);
    f32 proj[16];
    u16 persp_norm = 0;
    mtx_perspective(proj, &persp_norm, 33.0f, 1.33333337f, 100.0f, 4000.0f, 1.0f);
    for (u32 k = 0; k < 16; k++)
        mem_wf32(0x80048500 + 4 * k, proj[k]);  // projection matrix (No Mercy A_CAM_PROJ)
    f32 view[16];
    mtx_look_at(view, eye_x, eye_y, eye_z, target_x, target_y, target_z, 0.0f, 1.0f, 0.0f);
    for (u32 k = 0; k < 16; k++)
        mem_wf32(0x80048540 + 4 * k, view[k]);  // view matrix (No Mercy A_CAM_VIEW)
    camera_viewproj_set(cam, 0x80048500, 0x80048540);
    camera_persp_norm_set(cam, persp_norm);
}

// N64 0x80005014: seam skinning of a model part (`part`: +2 s8 vertex count, +4 s8 count A, +5 s8 count B, +12 its
// vertex buffer, +32 / +36 two extra display records, allocated here on first use with node_display_append(node)).
// The part's vertices are drawn in up to three loads chained through +8 of the node's display record (node +20):
// - the node's own record: vertices from A + B on, count - (A + B), with the node's own matrix;
// - record +36 (when B > 0): B vertices from index A, with node_b's matrix (record +4 = node_b);
// - record +32 (when A > 0): A vertices from index 0, with node_a's matrix (record +4 = node_a).
// A record that is not used gets a zero-vertex load. The chain ends (+8 = 0) after the last one used.
// Each load is a display record's +0 = 1, +44 = count (u16), +46 = first index (u16), +48 = buffer + first * 16
// (0 when the stored count is 0).
// No Mercy: mesh_split_seam (0x8000D284). The vertex buffer is at part +12 (No Mercy +20) and the records at +36 /
// +32 (No Mercy +44 / +40); No Mercy's disp_rec_set_verts helper is written inline here (same stores).
void mesh_split_seam(u32 node, u32 part, u32 node_b, u32 node_a) {
    u32 own = mem_u32(node + 20);  // s2: the node's display record
    if (mem_u32(part + 36) == 0)
        mem_w32(part + 36, node_display_append(node));
    if (mem_u32(part + 32) == 0)
        mem_w32(part + 32, node_display_append(node));
    u32 last = own;  // a3
    mem_w32(last + 8, 0);
    {
        s32 total = mem_s8(part + 2);
        s32 b = mem_s8(part + 5);
        s32 a = mem_s8(part + 4);
        u32 verts = mem_u32(part + 12);
        s32 count = total - (b + a);
        s32 first = b + a;
        mem_w32(last + 0, 1);
        mem_w16(last + 44, (u16)count);
        mem_w16(last + 46, (u16)first);
        if ((s16)count != 0)
            mem_w32(last + 48, verts + (u32)((s32)(s16)first << 4));
        else
            mem_w32(last + 48, 0);
    }
    if (mem_s8(part + 5) > 0) {
        u32 r = mem_u32(part + 36);
        mem_w32(last + 8, r);
        mem_w32(mem_u32(part + 36) + 4, node_b);
        last = r;
        s32 b = mem_s8(part + 5);
        s32 a = mem_s8(part + 4);
        u32 rec = mem_u32(part + 36);
        u32 verts = mem_u32(part + 12);
        mem_w16(rec + 44, (u16)b);
        mem_w32(rec + 0, 1);
        mem_w16(rec + 46, (u16)a);
        if ((s16)b != 0)
            mem_w32(rec + 48, verts + (u32)((s32)(s16)a << 4));
        else
            mem_w32(rec + 48, 0);
    } else {
        u32 rec = mem_u32(part + 36);
        mem_w32(rec + 0, 1);
        mem_w16(rec + 44, 0);
        mem_w16(rec + 46, 0);
        mem_w32(rec + 48, 0);
    }
    mem_w32(last + 8, 0);
    if (mem_s8(part + 4) > 0) {
        u32 r = mem_u32(part + 32);
        mem_w32(last + 8, r);
        mem_w32(mem_u32(part + 32) + 4, node_a);
        last = r;
        s32 a = mem_s8(part + 4);
        u32 rec = mem_u32(part + 32);
        u32 verts = mem_u32(part + 12);
        mem_w16(rec + 44, (u16)a);
        mem_w32(rec + 0, 1);
        mem_w16(rec + 46, 0);
        if ((s16)a != 0)
            mem_w32(rec + 48, verts);  // first index 0
        else
            mem_w32(rec + 48, 0);
    } else {
        u32 rec = mem_u32(part + 32);
        mem_w32(rec + 0, 1);
        mem_w16(rec + 44, 0);
        mem_w16(rec + 46, 0);
        mem_w32(rec + 48, 0);
    }
    mem_w32(last + 8, 0);
}

// N64 0x80005204: node +16 = buf.
// No Mercy: node_buffer_set (0x8000D3F0). No difference found.
void node_buffer_set(u32 node, u32 buf) {
    mem_w32(node + 16, buf);
}

}  // namespace revenge
