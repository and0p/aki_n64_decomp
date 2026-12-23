// Main segment 0x8001ED20-0x8001FFA8: backstage arena scenery. The camera glare billboards (glare_update / glare_free),
// the effect-node resets of arenas 21 and 24 and the effect start (props_start), an effect group's show, and the build of
// a backstage arena's scenery nodes (backstage_build).
#include "nm_globals.h"
#include "nm_funcs.h"
#include "nm_main_undecompiled.h"
#include "nm_main_textures.h"
#include "nm_main_mesh_tex.h"
#include "nm_main_cam_material.h"
#include "nm_main_texdl.h"
#include "nm_main_anim_setup.h"
#include "nm_main_backstage.h"
#include "nm_libultra.h"
#include "nm_main_boot.h"

namespace nm {

namespace {

// Render nodes are 220 bytes in N64 RAM: +0 parent, +8 next sibling, +20 display record (its f32 +36 is set per
// object below, meaning unknown: 1000 / 500 / 20 / 60 / 75 / 80 here, -3000 for the glare), +24 mode byte (0x80
// hidden), +28 local matrix. Part / sprite records are 52 bytes.
enum : u32 {
    NODE = 220, PART = 52,
    // Constants.
    K_GLARE_WIDTH = 0x80055D58,    // f64 0.2
    K_GLARE_SCALE = 0x80055D60,    // f64 5.0
    K_GLARE_ALPHA = 0x80055D68,    // f64 128.0
    K_TWO_31 = 0x80055D70,         // f64 2147483648.0
    K_TWO_32_A = 0x80055D80,       // f64 4294967296.0
    K_TWO_32_B = 0x80055D88,       // f64 4294967296.0
};

inline s32 bs_idx() { return mem_s16(A_BACKSTAGE_AREA); }

// A matrix in N64 RAM through the host matrix routines.
void ram_mtx_load(u32 a, f32 *m) {
    for (u32 i = 0; i < 16; i++)
        m[i] = mem_f32(a + 4 * i);
}
void ram_mtx_store(u32 a, const f32 *m) {
    for (u32 i = 0; i < 16; i++)
        mem_wf32(a + 4 * i, m[i]);
}
// mtx_mul_obj(a, node matrix, node matrix): the callee multiplies into a stack buffer and copies it out, so the
// alias is harmless.
void node_mtx_premul(const f32 *a, u32 mtx) {
    f32 m[16];
    ram_mtx_load(mtx, m);
    mtx_mul_obj(a, m, m);
    ram_mtx_store(mtx, m);
}
void node_mtx_translate(u32 mtx, f32 x, f32 y, f32 z) {
    f32 m[16];
    ram_mtx_load(mtx, m);
    mtx_translate(m, x, y, z);
    ram_mtx_store(mtx, m);
}
void node_mtx_set_translation(u32 mtx, f32 x, f32 y, f32 z) {
    f32 m[16];
    ram_mtx_load(mtx, m);
    mtx_set_translation(m, x, y, z);
    ram_mtx_store(mtx, m);
}
void node_mtx_rotate_y(u32 mtx, f32 deg) {
    f32 m[16];
    ram_mtx_load(mtx, m);
    mtx_rotate_y(m, deg);
    ram_mtx_store(mtx, m);
}
void node_mtx_rotate_joint(u32 mtx, f32 ax, f32 ay, f32 az) {
    f32 m[16];
    ram_mtx_load(mtx, m);
    mtx_rotate_joint(m, ax, ay, az);
    ram_mtx_store(mtx, m);
}
void node_mtx_align(u32 mtx, f32 angle, f32 x, f32 y, f32 z) {
    f32 m[16];
    ram_mtx_load(mtx, m);
    func_80034B50(m, angle, x, y, z);
    ram_mtx_store(mtx, m);
}

// The compiler's f64 -> u32 conversion: trunc.w.d below 2^31, else trunc.w.d(d - 2^31) | 0x80000000.
u32 f64_to_u32(f64 d) {
    const f64 lim = mem_f64(K_TWO_31);
    if (lim <= d)
        return (u32)(s32)(d - lim) | 0x80000000u;
    return (u32)(s32)d;
}

// The variant objects 3 and 4 of backstage_build (the same code twice): node_init at the origin; with no variants
// the node is hidden (detached, mode 0x80); else each variant v loads one part (scenery_object(parts + 52 v, the
// shared file list, the variant's palette list, 1)), its display list kept in dls[v], and the node gets the origin
// translation times the build matrix and variant 0's display list. Then the draw list, next = 0, and the display
// record's +36 from A_FLIPBOOK_BIAS (as an unsigned word, through f64).
void backstage_variant_object(const f32 *mtx, const f32 *xform, u32 node, u32 t_count, u32 t_files, u32 t_pals,
                              u32 parts, u32 dls, u32 k_two32) {
    node_init(node, 0, 0.0f, 0.0f, 0.0f);
    if (mem_u16(t_count + 2 * (u32)bs_idx()) == 0) {
        node_attach_display(node, 0);
        mem_w8(node + 24, 128);
    } else {
        // The count, index and table words are re-read each pass (u16 counter).
        for (u16 v = 0; v < mem_u16(t_count + 2 * (u32)bs_idx()); v++) {
            const u32 off = 4u * (u32)bs_idx();
            const u32 files = mem_u32(t_files + off);
            const u32 pal = mem_u32(mem_u32(t_pals + off) + 4u * v);
            const u32 dl = scenery_object(parts + PART * v, files, pal, 1);
            mem_w32(dls + 4u * v, dl);
        }
        node_mtx_translate(node + 28, xform[0], xform[1], xform[2]);
        node_mtx_premul(mtx, node + 28);
        node_bind_model(node, parts, mem_u32(dls), 0);
    }
    draw_list_add_unique(node);
    mem_w32(node + 8, 0);
    // (f32)(f64)(u32): cvt.d.w, + 2^32 when negative, cvt.s.d.
    const u32 raw = mem_u32(A_FLIPBOOK_BIAS + 4u * (u32)bs_idx());
    f64 d = (f64)(s32)raw;
    if ((s32)raw < 0)
        d = d + mem_f64(k_two32);
    mem_wf32(mem_u32(node + 20) + 36, (f32)d);
}

}  // namespace

// N64 0x8001ED20: the glare billboards (12 nodes at 0x800771D0, sprites built by 0x8001EB18), run except in
// context 3 (story, entrances), so in a match too (called from 0x8001BDDC). Only while the camera looks up (eye y <
// target y): the difference between the view's heading (atan2 of eye - target in x / z) and the heading of the eye from
// the origin (atan2 of the eye), d = |a - b|; with 0.2 - d >= 0 the alpha is ((0.2 - d) * 5)^2 * 128 (f64 / f32 steps
// as the original), 0-128. Visible (alpha > 0): the glare display list's G_SETPRIMCOLOR (0x80050878) gets black with
// that alpha, and each billboard is shown (mode 5), aligned (func_80034B50, guAlignF-shaped, angle 0) along (-eye x,
// its height - eye y,
// -eye z), placed at (0, height, 0) and its tree updated. Otherwise all 12 are hidden (mode 0x80).
void glare_update() {
    f32 ex, ey, ez, tx, ty, tz;
    camera_eye_get(&ex, &ey, &ez);
    camera_target_get(&tx, &ty, &tz);
    u32 node = A_GLARE_NODES;
    u32 alpha = 0;
    f32 f4 = 0.0f;
    if (ey < ty) {
        const f32 a = atan2f_n64(ex - tx, ez - tz);
        const f32 b = atan2f_n64(ex, ez);
        const f32 d = absf_b(a - b);
        f4 = (f32)(mem_f64(K_GLARE_WIDTH) - (f64)d);
        if (f4 < 0.0f) {
            f4 = 0.0f;  // 0x8001EE40 (alpha still 0)
        } else {
            f4 = (f32)((f64)f4 * mem_f64(K_GLARE_SCALE));
            f4 = f4 * f4;
            alpha = f64_to_u32((f64)f4 * mem_f64(K_GLARE_ALPHA));
        }
    }
    if (0.0f < f4) {
        const f32 zero = 0.0f;
        u32 hy = A_GLARE_Y;
        mem_w32(A_GLARE_DL, 0xFA000000);    // G_SETPRIMCOLOR
        mem_w32(A_GLARE_DL + 4, alpha & 0xFF);  // r = g = b = 0, a = alpha
        for (u32 i = 0; i < 12; i++) {
            mem_w8(node + 24, 5);
            node_mtx_align(node + 28, zero, -ex, mem_f32(hy) - ey, -ez);
            node_mtx_set_translation(node + 28, zero, mem_f32(hy), zero);
            hy += 4;
            node_tree_update(node);
            node += NODE;
        }
    } else {
        for (u32 i = 0; i < 12; i++) {
            mem_w8(node + 24, 128);
            node += NODE;
        }
    }
}

// N64 0x8001EF40: frees the glare billboards' buffers (node_buffers_free on each of the 12 nodes with its sprite
// record) when they were built (0x80077EC0 nonzero; not cleared here). Called from 0x8001C484 except in context 3.
void glare_free() {
    if (mem_u32(A_GLARE_BUILT) != 0) {
        for (u32 i = 0; i < 12; i++)
            node_buffers_free(A_GLARE_NODES + NODE * i, A_GLARE_PARTS + PART * i);
    }
}

// N64 0x8001EFB0: resets the 9 light nodes (0x80082D40, arena 21's lights) to no rotation (mtx_rotate_joint 0, 0, 0)
// at their positions from 0x80051C7C (absolute: no build origin or matrix), shows them (mode &= 0x7F), and ends a
// running effect (0x80083FDC = 0, 0x80083FD8 = 0). The match calls it every frame while the animation frame's
// flag 0x2000 is set in backstage arenas other than 24.
void props_area21_reset() {
    const f32 zero = 0.0f;
    u32 node = A_SET_PIECE_NODES;
    for (u32 i = 0; i < 9; i++) {
        node_mtx_rotate_joint(node + 28, zero, zero, zero);
        node_mtx_set_translation(node + 28, mem_f32(A_ARENA21_PIECE_POS + 12 * i), mem_f32(A_ARENA21_PIECE_POS + 12 * i + 4),
                                 mem_f32(A_ARENA21_PIECE_POS + 12 * i + 8));
        mem_w8(node + 24, (u8)(mem_u8(node + 24) & 0x7F));
        node += NODE;
    }
    mem_w16(A_SET_PIECE_PHASE, 0);
    mem_w32(A_SET_PIECE_TIMER, 0);
}

// N64 0x8001F088: the same for arena 24's 6 spinner nodes (0x80082D40): each matrix set to the backstage's yaw
// (s32 degrees at 0x80052684, 135 for arena 24) and translated to the backstage's one position (0x800525D0, the
// same for all six; no build origin or scale), shown (mode &= 0x7F), display-record +36 = 60 for nodes 0 and 3, 80
// for the others; then the effect is ended (0x80083FDC = 0, 0x80083FD8 = 0).
void props_area24_reset() {
    u32 node = A_SET_PIECE_NODES;
    for (u32 i = 0; i < 6; i++) {
        node_mtx_rotate_y(node + 28, (f32)mem_s32(A_SET_PIECE_YAW + 4u * (u32)bs_idx()));
        const u32 p = A_SET_PIECE_POS + 12u * (u32)bs_idx();
        node_mtx_set_translation(node + 28, mem_f32(p), mem_f32(p + 4), mem_f32(p + 8));
        mem_w8(node + 24, (u8)(mem_u8(node + 24) & 0x7F));
        if (i == 0 || i == 3)
            mem_wf32(mem_u32(node + 20) + 36, 60.0f);
        else
            mem_wf32(mem_u32(node + 20) + 36, 80.0f);
        node += NODE;
    }
    mem_w16(A_SET_PIECE_PHASE, 0);
    mem_w32(A_SET_PIECE_TIMER, 0);
}

// N64 0x8001F1C4: starts the backstage effect: 0x80083FDC = 1 (running), 0x80083FD8 = 0, 0x80083FE0 = arg (the
// match passes 1 when g_match_flags[1] 0x40, else 0), 0x80083FE2 = 2. What runs it is elsewhere.
void props_start(s32 arg) {
    mem_w16(A_SET_PIECE_PHASE, 1);
    mem_w32(A_SET_PIECE_TIMER, 0);
    mem_w16(A_SET_PIECE_SLOW, (u16)arg);
    mem_w16(A_SET_PIECE_WAIT, 2);
}

// N64 0x8001F1F0: clears the hidden bit (mode &= 0x7F) of the five effect nodes of `group` (0x8007EC60 + 1100 x
// group, nodes 5 group .. 5 group + 4): it SHOWS them, and effect_group_show (0x8001F264) sets the bit; the names
// are swapped.
void backstage_group_show(s32 group) {
    u32 p = A_BACKSTAGE_FX_NODES + (u32)(group * 1100) + 24;
    const s32 end = (group + 1) * 5;
    for (s32 k = group * 5; k < end; k++) {
        mem_w8(p, (u8)(mem_u8(p) & 0x7F));
        p += NODE;
    }
}

// N64 0x8001F2D8: builds a backstage arena's scenery. arena_build calls it for arenas 10-29 (not 30) with idx =
// arena - 10, scale 1.0 and xform = 0x80050690 + 16 idx (x, y, z, yaw); 0x8001B3E4 calls it too. Stores the origin
// (0x80083FE8) and idx (0x80083FDE), clears the effect state, and forms the build matrix M = rotate_y(yaw) x
// scale(scale). Then, all nodes chained by +8 and ending with next = 0:
//  - the main scenery (0x8007D7B0): parts from A_BACKSTAGE_FILES (A_BACKSTAGE_FILES_ALT under g_match_rules 0x200000),
//    placed at the origin times M, display-record +36 = 1000;
//  - a second object (0x8007E868, parent the main node) when A_BACKSTAGE2_FILES is set, translated by A_BACKSTAGE2_POS (not
//    times M: it inherits through the parent), else hidden; +36 = 500;
//  - objects 3 (0x800836D8) and 4 (0x80083B78), one part per variant (backstage_variant_object);
//  - 61 effect sprite nodes (0x8007EC60), kind 4 in context 1 else 0, at the origin; the first A_BACKSTAGE_FX_COUNTS get a part
//    and texture and M, the rest are hidden; +36 = 20; the last used one ends the chain;
//  - 9 light nodes (0x80082D40) with M' = rotate_y(A_SET_PIECE_YAW) x scale: for arena 21 at origin + A_ARENA21_PIECE_POS[i]
//    (+36 = 75), for arena 24 at origin + A_SET_PIECE_POS (+36 = 60 for nodes 0 and 3, else 80), for others at the
//    origin (+36 untouched); unused ones are hidden with kind 0 at (0, 0, 0).
// Last, node_tree_update on each built tree.
void backstage_build(s16 idx, f32 scale, const f32 *xform) {
    f32 rot[16], scl[16], mtx[16];  // sp32, sp96, sp160
    mem_wf32(A_BACKSTAGE_ORIGIN, xform[0]);
    mem_wf32(A_BACKSTAGE_ORIGIN + 4, xform[1]);
    mem_wf32(A_BACKSTAGE_ORIGIN + 8, xform[2]);
    mem_w16(A_BACKSTAGE_AREA, (u16)idx);
    mem_w32(A_SET_PIECE_TIMER, 0);
    mem_w16(A_SET_PIECE_PHASE, 0);
    mem_w16(A_SET_PIECE_SLOW, 0);
    mem_w16(A_SET_PIECE_WAIT, 0);
    mtx_rotate_y(rot, xform[3]);
    mtx_scale(scl, scale, scale, scale);
    mtx_mul_obj(rot, scl, mtx);

    // The main scenery node.
    {
        const u32 node = A_BACKSTAGE_NODE;
        const u32 off = 4u * (u32)bs_idx();
        const u32 files = (g_match_rules & match_rules::NoAreaChange) ? mem_u32(A_BACKSTAGE_FILES_ALT + off) : mem_u32(A_BACKSTAGE_FILES + off);
        const u32 dl = scenery_object(A_BACKSTAGE_PARTS, files, mem_u32(A_BACKSTAGE_PALS + off),
                                      mem_s16(A_BACKSTAGE_PART_COUNTS + 2u * (u32)bs_idx()));
        mem_w32(A_BACKSTAGE_DL, dl);
        node_init(node, 0, xform[0], xform[1], xform[2]);
        node_mtx_premul(mtx, node + 28);
        node_bind_model(node, A_BACKSTAGE_PARTS, mem_u32(A_BACKSTAGE_DL), 0);
        draw_list_add_unique(node);
        const u32 rec = mem_u32(node + 20);
        mem_w32(node + 8, 0);
        mem_wf32(rec + 36, 1000.0f);
    }

    // The second object, a child of the main node.
    {
        const u32 node = A_BACKSTAGE2_NODE;
        node_init(node, 0, 0.0f, 0.0f, 0.0f);
        const u32 files = mem_u32(A_BACKSTAGE2_FILES + 4u * (u32)bs_idx());
        if (files != 0) {
            const u32 dl = scenery_object(A_BACKSTAGE2_PARTS, files, mem_u32(A_BACKSTAGE2_PALS + 4u * (u32)bs_idx()),
                                          mem_s16(A_BACKSTAGE2_PART_COUNTS + 2u * (u32)bs_idx()));
            const u32 p = A_BACKSTAGE2_POS + 12u * (u32)bs_idx();
            const f32 x = mem_f32(p), y = mem_f32(p + 4), z = mem_f32(p + 8);
            mem_w32(A_BACKSTAGE2_DL, dl);
            node_mtx_translate(node + 28, x, y, z);
            node_bind_model(node, A_BACKSTAGE2_PARTS, mem_u32(A_BACKSTAGE2_DL), 0);
        } else {
            node_attach_display(node, 0);
            mem_w8(node + 24, 128);
        }
        draw_list_add_unique(node);
        mem_w32(node + 0, A_BACKSTAGE_NODE);
        const u32 rec = mem_u32(node + 20);
        mem_w32(node + 8, 0);
        mem_wf32(rec + 36, 500.0f);
    }

    // Objects 3 and 4.
    backstage_variant_object(mtx, xform, A_FLIPBOOK_A_NODE, A_FLIPBOOK_A_COUNTS, A_FLIPBOOK_A_FILES, A_FLIPBOOK_A_PALS, A_FLIPBOOK_A_PARTS,
                             A_FLIPBOOK_A_DLS, K_TWO_32_A);
    backstage_variant_object(mtx, xform, A_FLIPBOOK_B_NODE, A_FLIPBOOK_B_COUNTS, A_FLIPBOOK_B_FILES, A_FLIPBOOK_B_PALS, A_FLIPBOOK_B_PARTS,
                             A_FLIPBOOK_B_DLS, K_TWO_32_B);

    // The 61 effect sprite nodes.
    const s32 kind = (mem_u8(A_CONTEXT) == 1) ? 4 : 0;  // s5
    {
        u32 node = A_BACKSTAGE_FX_NODES, part = A_BACKSTAGE_FX_PARTS;
        for (u16 i = 0; i < 61; i++) {
            node_sprite_init(node, part, (s8)kind, xform[0], xform[1], xform[2]);
            if (i < mem_u16(A_BACKSTAGE_FX_COUNTS + 2u * (u32)bs_idx())) {
                const u32 files = mem_u32(A_BACKSTAGE_FX_FILES + 4u * (u32)bs_idx());
                node_setup_part(node, part, 0, mem_s16(files + 2u * i), 0, 0, node + NODE);
                node_mtx_premul(mtx, node + 28);
                const u16 tex = mem_u16(mem_u32(A_BACKSTAGE_FX_PALS + 4u * (u32)bs_idx()) + 2u * i);
                texture_load_bind(part, (s16)(tex + 1), (s16)tex);
            } else {
                node_attach_display(node, 0);
                draw_list_add_unique(node);
                mem_w8(node + 24, 128);
            }
            mem_wf32(mem_u32(node + 20) + 36, 20.0f);
            if ((s32)i == (s32)mem_u16(A_BACKSTAGE_FX_COUNTS + 2u * (u32)bs_idx()) - 1)
                mem_w32(node + 8, 0);
            node += NODE;
            part += PART;
        }
    }

    // The 9 light / spinner nodes, with M' = rotate_y(A_SET_PIECE_YAW) x scale.
    {
        mtx_rotate_y(rot, (f32)mem_s32(A_SET_PIECE_YAW + 4u * (u32)bs_idx()));
        mtx_mul_obj(rot, scl, mtx);
        const f32 zero = 0.0f;  // f20
        u32 node = A_SET_PIECE_NODES, part = A_SET_PIECE_PARTS;
        for (u16 i = 0; i < 9; i++) {
            const s32 b = bs_idx();
            if (i < mem_u16(A_SET_PIECE_COUNTS + 2u * (u32)b)) {
                const s32 arena = b + 10;
                f32 x = xform[0], y = xform[1], z = xform[2];
                if (arena == arena_id::Area21) {
                    y = xform[1] + mem_f32(A_ARENA21_PIECE_POS + 12u * i + 4);
                    x = xform[0] + mem_f32(A_ARENA21_PIECE_POS + 12u * i);
                    z = xform[2] + mem_f32(A_ARENA21_PIECE_POS + 12u * i + 8);
                } else if (arena == arena_id::Area24) {
                    const u32 p = A_SET_PIECE_POS + 12u * (u32)b;
                    y = xform[1] + mem_f32(p + 4);
                    x = xform[0] + mem_f32(p);
                    z = xform[2] + mem_f32(p + 8);
                }
                node_sprite_init(node, part, (s8)kind, x, y, z);
                const u32 files = mem_u32(A_SET_PIECE_FILES + 4u * (u32)bs_idx());
                node_setup_part(node, part, 0, mem_s16(files + 2u * i), 0, 0, node + NODE);
                node_mtx_premul(mtx, node + 28);
                const u16 tex = mem_u16(mem_u32(A_SET_PIECE_PALS + 4u * (u32)bs_idx()) + 2u * i);
                texture_load_bind(part, (s16)(tex + 1), (s16)tex);
                if (arena == arena_id::Area21)
                    mem_wf32(mem_u32(node + 20) + 36, 75.0f);
                else if (arena == arena_id::Area24)
                    mem_wf32(mem_u32(node + 20) + 36, (i == 0 || i == 3) ? 60.0f : 80.0f);
            } else {
                node_sprite_init(node, part, 0, zero, zero, zero);
                node_attach_display(node, 0);
                draw_list_add_unique(node);
                mem_w8(node + 24, 128);
            }
            if ((s32)i == (s32)mem_u16(A_SET_PIECE_COUNTS + 2u * (u32)bs_idx()) - 1)
                mem_w32(node + 8, 0);
            node += NODE;
            part += PART;
        }
    }

    node_tree_update(A_BACKSTAGE_NODE);
    if (mem_u32(A_BACKSTAGE2_FILES + 4u * (u32)bs_idx()) != 0)
        node_tree_update(A_BACKSTAGE2_NODE);
    if (mem_u16(A_FLIPBOOK_A_COUNTS + 2u * (u32)bs_idx()) != 0)
        node_tree_update(A_FLIPBOOK_A_NODE);
    if (mem_u16(A_FLIPBOOK_B_COUNTS + 2u * (u32)bs_idx()) != 0)
        node_tree_update(A_FLIPBOOK_B_NODE);
    node_tree_update(A_BACKSTAGE_FX_NODES);
    if (mem_u16(A_SET_PIECE_COUNTS + 2u * (u32)bs_idx()) != 0)
        node_tree_update(A_SET_PIECE_NODES);
}

}  // namespace nm
