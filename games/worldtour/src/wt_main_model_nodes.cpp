// wt_main_model_nodes.cpp: see README.md. Decompiled by difference from games/revenge/src/rv_main_model_nodes.cpp; checked against the
// machine code only.
#include "wt_funcs.h"
#include "wt_libultra.h"

namespace wt {

// N64 0x8000D0B0: sets up a slot's 20 limb-shadow nodes (`nodes`, 220 bytes each) and their part records (`parts`,
// 40 bytes each).
// No Mercy: limb_shadows_init (0x80015388). Here: the root's child is always node 1 and each node's next sibling
// the following node (no 0x80048060 chain table); every node 1-19 gets its quad (mesh 1008, texture 1009 / palette
// 1010 through texture_load_bind, not the shared loader) and a kind-0 node (0x8002D43C) is hidden after being set
// up; material_dl_build_prim takes no alpha; the display record's +36 = 100.0, not 50.0.
// - node 0: the root (kind 4 at the origin), first child (+4) = node 1;
// - nodes 1-19: kind 4 at the origin, part from mesh 1008 with parent `nodes` and next sibling node i + 1,
//   texture 1009 / palette 1010, the primitive-colour material list, display record +36 = 100.0; hidden
//   (+24 = 0x80) when 0x8002D43C[i] is 0;
// - node 19's next sibling (+8, at +4188) cleared.
void limb_shadows_init(u32 nodes, u32 parts) {
    node_sprite_init(nodes, parts, 4, 0.0f, 0.0f, 0.0f);
    mem_w32(nodes + 4, nodes + 220);  // first child: node 1
    u32 node = nodes + 220;
    u32 part = parts + 40;
    for (u32 i = 1; i < 20; i++, node += 220, part += 40) {
        node_sprite_init(node, part, 4, 0.0f, 0.0f, 0.0f);
        node_setup_part(node, part, 1008, nodes, 0, node + 220);
        texture_load_bind(part, 1009, 1010);
        material_dl_build_prim(part);
        mem_wf32(mem_u32(node + 20) + 36, 100.0f);
        if (mem_u8(0x8002D43Cu + i) == 0)  // u8[20]: the limb's shadow kind (No Mercy's A_SHADOW_KIND)
            mem_w8(node + 24, 128);       // hidden
    }
    mem_w32(nodes + 4188, 0);  // node 19's next sibling (+8)
}

// N64 0x8000D1DC: frees the 20 limb-shadow nodes and their parts (node_buffers_free on each).
// No Mercy: limb_shadows_free (0x800154E0). Here: no texture_release_shared before each node.
void limb_shadows_free(u32 nodes, u32 parts) {
    for (u32 i = 0; i < 20; i++, nodes += 220, parts += 40)
        node_buffers_free(nodes, parts);
}

// N64 0x8000D23C: places a slot's limb shadows for this frame. For node i = 1-19 of `nodes` whose kind
// (0x8002D43C[i]) is non-zero, with joint record i of the slot (0x80047E20 + 2852 x slot + 124 x i) and model node i
// (0x8004B8C0 + 5060 x slot + 220 x i):
// - the limb's far end (x, z) by kind: 2 joint i's (+108, +116); 4 joint 3's (+108, +116); 1 the point (+48, +76,
//   +80) and 3 the point (+72, +76, +56) of joint i through model node i's world matrix (+92), x negated; any other
//   kind keeps the previous placed node's dx / dz;
// - from pt_a_world (+84, +92): the angle atan2f(dz, dx) in degrees (/ pi/180 in double) and the length
//   sqrt(dx^2 + dz^2) x 0x8002D464[i] truncated to a byte, at least the width 0x8002D450[i];
// - the height: height_a when point_in_ring_area(pt_a_world x, z) and pt_a_world.y (+88) >= height_a - 20, else
//   height_b;
// - the node copies model node i's +24 flags, and its matrix (+28) = scale (length / 64, 1, width / 64) x rotate-y
//   (angle), translated to (-pt_a_world.x, height, pt_a_world.z).
// No Mercy: limb_shadows_place (0x80015540). Here: a kind-0 node is skipped, not hidden, and there is no
// shadows-built check (0x80076260); the height is not chosen by a model context, point_in_ring_area or the arena
// floor but by point_in_ring_area (|x|, |z| < 280) and the y test; kind 1's point is (+48, +76, +80) and kind 3's
// (+72, +76, +56); degrees by dividing by pi/180.
void limb_shadows_place(u32 nodes, s16 slot, f32 height_a, f32 height_b) {
    // sp180 / sp176: the far end (x, z), overwritten with dx / dz each placed node. A kind outside 1-4 reuses those
    // leftovers (the last placed node's dx / dz; uninitialised stack on the first, modelled as 0).
    f32 px = 0.0f, pz = 0.0f;
    for (u32 i = 1; i < 20; i++) {
        u8 kind = mem_u8(0x8002D43Cu + i);  // u8[20]: the limb's shadow kind
        if (kind == 0)
            continue;
        u32 sh = nodes + 220u * i;                                   // s6: shadow node i
        u32 mn = A_MODEL_NODES + 5060u * (u32)(s32)slot + 220u * i;  // s3: model node i
        u32 j = A_MODEL_JOINTS + 2852u * (u32)(s32)slot + 124u * i;  // s0: joint record i
        u32 len_scale = 0x8002D464u + 4u * i;                        // f32[20]: length scale
        u32 width_at = 0x8002D450u + i;                              // u8[20]: shadow width
        f32 x, z;
        if (kind == 1) {
            mtx_mul_point_xz(mn + 92, mem_f32(j + 48), mem_f32(j + 76), mem_f32(j + 80), &px, &pz);
            x = -px;
            z = pz;
        } else if (kind == 2) {
            x = mem_f32(j + 108);
            z = mem_f32(j + 116);
        } else if (kind == 3) {
            mtx_mul_point_xz(mn + 92, mem_f32(j + 72), mem_f32(j + 76), mem_f32(j + 56), &px, &pz);
            x = -px;
            z = pz;
        } else if (kind == 4) {
            u32 j3 = A_MODEL_JOINTS + 2852u * (u32)(s32)slot + 3u * 124u;  // joint 3
            x = mem_f32(j3 + 108);
            z = mem_f32(j3 + 116);
        } else {
            x = px;
            z = pz;
        }
        f32 dx = x - mem_f32(j + 84);
        f32 dz = z - mem_f32(j + 92);
        px = dx;
        pz = dz;
        f32 ang = atan2f_n64(dz, dx);
        f32 deg = (f32)((f64)ang / 0.017453292519943295);  // f64 0x80033FD8
        f32 dist = sqrtf_n64(dx * dx + dz * dz);
        u8 len = (u8)hud_panel_f32_to_u32(mem_f32(len_scale) * dist);  // trunc.w.s with the 2^31 adjustment
        if (len < mem_u8(width_at))
            len = mem_u8(width_at);

        f32 y;
        if (point_in_ring_area(mem_f32(j + 84), mem_f32(j + 92)) != 0) {
            if (height_a - 20.0f <= mem_f32(j + 88))
                y = height_a;
            else
                y = height_b;
        } else {
            y = height_b;
        }

        mem_w8(sh + 24, mem_u8(mn + 24));  // the model node's flags
        f32 sx = (f32)((f64)(f32)(s32)len * 0.015625);
        f32 sz = (f32)((f64)(f32)(s32)mem_u8(width_at) * 0.015625);
        f32 sc[16], rot[16], m[16];
        mtx_scale(sc, sx, 1.0f, sz);  // guScaleF
        mtx_rotate_y(rot, deg);
        mtx_mul(sc, rot, m);  // the original's third argument is the node's +28 itself
        mtx_set_translation(m, -mem_f32(j + 84), y, mem_f32(j + 92));
        for (u32 k = 0; k < 16; k++)
            mem_wf32(sh + 28 + 4 * k, m[k]);
    }
}

}  // namespace wt
