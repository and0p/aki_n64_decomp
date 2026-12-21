// Main segment 0x8001ED20-0x8001FFA8: backstage arena scenery. The camera glare billboards (glare_update / glare_free),
// the effect-node resets of arenas 21 and 24 and the effect start (props_start), an effect group's show, and the build of
// a backstage arena's scenery nodes (backstage_build).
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
    // Glare billboards (built by 0x8001EB18).
    A_GLARE_NODES = 0x800771D0,    // 12 nodes
    A_GLARE_PARTS = 0x80077C20,    // 12 sprite records
    A_GLARE_Y = 0x80077E90,        // f32[12]: each billboard's height (filled by the build)
    A_GLARE_BUILT = 0x80077EC0,    // u32: 1 once 0x8001EB18 has built them
    A_GLARE_PRIM = 0x80050878,     // the glare display list's G_SETPRIMCOLOR (FA000000, then the colour word)
    // Backstage scenery.
    A_SCENE_NODE = 0x8007D7B0,     // the main scenery node (root)
    A_SCENE_DL = 0x8007D88C,       // u32: its display list (scenery_object)
    A_SCENE_PARTS = 0x8007D890,    // its part records
    A_OBJ2_NODE = 0x8007E868,      // a second scenery object, child of A_SCENE_NODE
    A_OBJ2_DL = 0x8007E944,
    A_OBJ2_PARTS = 0x8007E948,
    A_FX_NODES = 0x8007EC60,       // 61 effect nodes (groups of five: backstage_group_show / _show)
    A_FX_PARTS = 0x800820D0,       // their 61 part records
    A_LIGHT_NODES = 0x80082D40,    // 9 nodes: arena 21's lights / arena 24's six spinners
    A_LIGHT_PARTS = 0x80083500,    // their 9 part records
    A_OBJ3_NODE = 0x800836D8,      // third scenery object (variants)
    A_OBJ3_DLS = 0x800837B8,       // u32 per variant: display lists
    A_OBJ3_PARTS = 0x80083800,     // 52-byte part records, one per variant
    A_OBJ4_NODE = 0x80083B78,      // fourth scenery object (variants)
    A_OBJ4_DLS = 0x80083C58,
    A_OBJ4_PARTS = 0x80083C98,
    // Effect state (read elsewhere; names are guesses from props_start).
    A_FX_TIMER = 0x80083FD8,       // s32: cleared by the resets and props_start
    A_FX_ON = 0x80083FDC,          // s16: nonzero while the set-piece sequence runs (props_start), 0 after a reset
    A_BACKSTAGE = 0x80083FDE,      // s16: backstage index (arena - 10) for the tables below
    A_FX_ARG = 0x80083FE0,         // s16: props_start's argument
    A_FX_FE2 = 0x80083FE2,         // s16: 2 from props_start
    A_ORIGIN_X = 0x80083FE8,       // f32 x 3: the build's origin
    A_CONTEXT = 0x80097FD8,        // u8: the game's context (1 in a match, 3 in story / entrances)
    // Per-backstage tables (15 entries, index A_BACKSTAGE).
    T_LIGHT_POS = 0x80051C7C,      // f32 x 3 per light (9): arena 21's light offsets
    T_SCENE_FILES = 0x80052280,    // u32: s16 part-file list of the main scenery
    T_SCENE_FILES_ALT = 0x800522BC,  // u32: the same under g_match_rules 0x200000 (differs for indices 10-14)
    T_SCENE_PALS = 0x800522F8,     // u32: palette list
    T_SCENE_COUNT = 0x80052334,    // s16: part count
    T_OBJ2_FILES = 0x80052354,     // u32: 0 for none (set for indices 0, 1, 2, 6)
    T_OBJ2_PALS = 0x80052390,
    T_OBJ2_COUNT = 0x800523CC,     // s16
    T_OBJ2_POS = 0x800523EC,       // f32 x 3: its translation (relative to the parent)
    T_FX_FILES = 0x800524A0,       // u32: -> s16 part file per effect node
    T_FX_TEX = 0x800524DC,         // u32: -> u16 texture id per effect node (palette; texture id + 1)
    T_FX_COUNT = 0x80052518,       // u16: effect nodes used (1-61)
    T_LIGHT_FILES = 0x80052538,    // u32: -> s16 part file per light node
    T_LIGHT_TEX = 0x80052574,      // u32: -> u16 texture id per light node
    T_LIGHT_COUNT = 0x800525B0,    // u16: light nodes used (9 for index 11, 6 for 14, else 0)
    T_SPIN_POS = 0x800525D0,       // f32 x 3: arena 24's spinner position ((0, 78, 90) for index 14)
    T_SPIN_YAW = 0x80052684,       // s32: degrees (135 for index 14, else 0)
    T_OBJ3_FILES = 0x800526C0,     // u32: s16 part-file list shared by the variants
    T_OBJ3_PALS = 0x800526FC,      // u32: -> u32 palette list per variant
    T_OBJ3_COUNT = 0x80052738,     // u16: variants (0 for none)
    T_OBJ4_FILES = 0x80052758,
    T_OBJ4_PALS = 0x80052790,
    T_OBJ4_COUNT = 0x800527CC,
    T_OBJ_DIST = 0x800527EC,       // u32: objects 3 and 4's display-record +36 value (500 / 1000 / 1500 / 0)
    // Constants.
    K_GLARE_WIDTH = 0x80055D58,    // f64 0.2
    K_GLARE_SCALE = 0x80055D60,    // f64 5.0
    K_GLARE_ALPHA = 0x80055D68,    // f64 128.0
    K_TWO_31 = 0x80055D70,         // f64 2147483648.0
    K_TWO_32_A = 0x80055D80,       // f64 4294967296.0
    K_TWO_32_B = 0x80055D88,       // f64 4294967296.0
};

inline s32 bs_idx() { return mem_s16(A_BACKSTAGE); }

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
// record's +36 from T_OBJ_DIST (as an unsigned word, through f64).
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
    const u32 raw = mem_u32(T_OBJ_DIST + 4u * (u32)bs_idx());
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
        mem_w32(A_GLARE_PRIM, 0xFA000000);    // G_SETPRIMCOLOR
        mem_w32(A_GLARE_PRIM + 4, alpha & 0xFF);  // r = g = b = 0, a = alpha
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
    u32 node = A_LIGHT_NODES;
    for (u32 i = 0; i < 9; i++) {
        node_mtx_rotate_joint(node + 28, zero, zero, zero);
        node_mtx_set_translation(node + 28, mem_f32(T_LIGHT_POS + 12 * i), mem_f32(T_LIGHT_POS + 12 * i + 4),
                                 mem_f32(T_LIGHT_POS + 12 * i + 8));
        mem_w8(node + 24, (u8)(mem_u8(node + 24) & 0x7F));
        node += NODE;
    }
    mem_w16(A_FX_ON, 0);
    mem_w32(A_FX_TIMER, 0);
}

// N64 0x8001F088: the same for arena 24's 6 spinner nodes (0x80082D40): each matrix set to the backstage's yaw
// (s32 degrees at 0x80052684, 135 for arena 24) and translated to the backstage's one position (0x800525D0, the
// same for all six; no build origin or scale), shown (mode &= 0x7F), display-record +36 = 60 for nodes 0 and 3, 80
// for the others; then the effect is ended (0x80083FDC = 0, 0x80083FD8 = 0).
void props_area24_reset() {
    u32 node = A_LIGHT_NODES;
    for (u32 i = 0; i < 6; i++) {
        node_mtx_rotate_y(node + 28, (f32)mem_s32(T_SPIN_YAW + 4u * (u32)bs_idx()));
        const u32 p = T_SPIN_POS + 12u * (u32)bs_idx();
        node_mtx_set_translation(node + 28, mem_f32(p), mem_f32(p + 4), mem_f32(p + 8));
        mem_w8(node + 24, (u8)(mem_u8(node + 24) & 0x7F));
        if (i == 0 || i == 3)
            mem_wf32(mem_u32(node + 20) + 36, 60.0f);
        else
            mem_wf32(mem_u32(node + 20) + 36, 80.0f);
        node += NODE;
    }
    mem_w16(A_FX_ON, 0);
    mem_w32(A_FX_TIMER, 0);
}

// N64 0x8001F1C4: starts the backstage effect: 0x80083FDC = 1 (running), 0x80083FD8 = 0, 0x80083FE0 = arg (the
// match passes 1 when g_match_flags[1] 0x40, else 0), 0x80083FE2 = 2. What runs it is elsewhere.
void props_start(s32 arg) {
    mem_w16(A_FX_ON, 1);
    mem_w32(A_FX_TIMER, 0);
    mem_w16(A_FX_ARG, (u16)arg);
    mem_w16(A_FX_FE2, 2);
}

// N64 0x8001F1F0: clears the hidden bit (mode &= 0x7F) of the five effect nodes of `group` (0x8007EC60 + 1100 x
// group, nodes 5 group .. 5 group + 4): it SHOWS them, and effect_group_show (0x8001F264) sets the bit; the names
// are swapped.
void backstage_group_show(s32 group) {
    u32 p = A_FX_NODES + (u32)(group * 1100) + 24;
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
//  - the main scenery (0x8007D7B0): parts from T_SCENE_FILES (T_SCENE_FILES_ALT under g_match_rules 0x200000),
//    placed at the origin times M, display-record +36 = 1000;
//  - a second object (0x8007E868, parent the main node) when T_OBJ2_FILES is set, translated by T_OBJ2_POS (not
//    times M: it inherits through the parent), else hidden; +36 = 500;
//  - objects 3 (0x800836D8) and 4 (0x80083B78), one part per variant (backstage_variant_object);
//  - 61 effect sprite nodes (0x8007EC60), kind 4 in context 1 else 0, at the origin; the first T_FX_COUNT get a part
//    and texture and M, the rest are hidden; +36 = 20; the last used one ends the chain;
//  - 9 light nodes (0x80082D40) with M' = rotate_y(T_SPIN_YAW) x scale: for arena 21 at origin + T_LIGHT_POS[i]
//    (+36 = 75), for arena 24 at origin + T_SPIN_POS (+36 = 60 for nodes 0 and 3, else 80), for others at the
//    origin (+36 untouched); unused ones are hidden with kind 0 at (0, 0, 0).
// Last, node_tree_update on each built tree.
void backstage_build(s16 idx, f32 scale, const f32 *xform) {
    f32 rot[16], scl[16], mtx[16];  // sp32, sp96, sp160
    mem_wf32(A_ORIGIN_X, xform[0]);
    mem_wf32(A_ORIGIN_X + 4, xform[1]);
    mem_wf32(A_ORIGIN_X + 8, xform[2]);
    mem_w16(A_BACKSTAGE, (u16)idx);
    mem_w32(A_FX_TIMER, 0);
    mem_w16(A_FX_ON, 0);
    mem_w16(A_FX_ARG, 0);
    mem_w16(A_FX_FE2, 0);
    mtx_rotate_y(rot, xform[3]);
    mtx_scale(scl, scale, scale, scale);
    mtx_mul_obj(rot, scl, mtx);

    // The main scenery node.
    {
        const u32 node = A_SCENE_NODE;
        const u32 off = 4u * (u32)bs_idx();
        const u32 files = (g_match_rules & match_rules::Backstage) ? mem_u32(T_SCENE_FILES_ALT + off) : mem_u32(T_SCENE_FILES + off);
        const u32 dl = scenery_object(A_SCENE_PARTS, files, mem_u32(T_SCENE_PALS + off),
                                      mem_s16(T_SCENE_COUNT + 2u * (u32)bs_idx()));
        mem_w32(A_SCENE_DL, dl);
        node_init(node, 0, xform[0], xform[1], xform[2]);
        node_mtx_premul(mtx, node + 28);
        node_bind_model(node, A_SCENE_PARTS, mem_u32(A_SCENE_DL), 0);
        draw_list_add_unique(node);
        const u32 rec = mem_u32(node + 20);
        mem_w32(node + 8, 0);
        mem_wf32(rec + 36, 1000.0f);
    }

    // The second object, a child of the main node.
    {
        const u32 node = A_OBJ2_NODE;
        node_init(node, 0, 0.0f, 0.0f, 0.0f);
        const u32 files = mem_u32(T_OBJ2_FILES + 4u * (u32)bs_idx());
        if (files != 0) {
            const u32 dl = scenery_object(A_OBJ2_PARTS, files, mem_u32(T_OBJ2_PALS + 4u * (u32)bs_idx()),
                                          mem_s16(T_OBJ2_COUNT + 2u * (u32)bs_idx()));
            const u32 p = T_OBJ2_POS + 12u * (u32)bs_idx();
            const f32 x = mem_f32(p), y = mem_f32(p + 4), z = mem_f32(p + 8);
            mem_w32(A_OBJ2_DL, dl);
            node_mtx_translate(node + 28, x, y, z);
            node_bind_model(node, A_OBJ2_PARTS, mem_u32(A_OBJ2_DL), 0);
        } else {
            node_attach_display(node, 0);
            mem_w8(node + 24, 128);
        }
        draw_list_add_unique(node);
        mem_w32(node + 0, A_SCENE_NODE);
        const u32 rec = mem_u32(node + 20);
        mem_w32(node + 8, 0);
        mem_wf32(rec + 36, 500.0f);
    }

    // Objects 3 and 4.
    backstage_variant_object(mtx, xform, A_OBJ3_NODE, T_OBJ3_COUNT, T_OBJ3_FILES, T_OBJ3_PALS, A_OBJ3_PARTS,
                             A_OBJ3_DLS, K_TWO_32_A);
    backstage_variant_object(mtx, xform, A_OBJ4_NODE, T_OBJ4_COUNT, T_OBJ4_FILES, T_OBJ4_PALS, A_OBJ4_PARTS,
                             A_OBJ4_DLS, K_TWO_32_B);

    // The 61 effect sprite nodes.
    const s32 kind = (mem_u8(A_CONTEXT) == 1) ? 4 : 0;  // s5
    {
        u32 node = A_FX_NODES, part = A_FX_PARTS;
        for (u16 i = 0; i < 61; i++) {
            node_sprite_init(node, part, (s8)kind, xform[0], xform[1], xform[2]);
            if (i < mem_u16(T_FX_COUNT + 2u * (u32)bs_idx())) {
                const u32 files = mem_u32(T_FX_FILES + 4u * (u32)bs_idx());
                node_setup_part(node, part, 0, mem_s16(files + 2u * i), 0, 0, node + NODE);
                node_mtx_premul(mtx, node + 28);
                const u16 tex = mem_u16(mem_u32(T_FX_TEX + 4u * (u32)bs_idx()) + 2u * i);
                texture_load_bind(part, (s16)(tex + 1), (s16)tex);
            } else {
                node_attach_display(node, 0);
                draw_list_add_unique(node);
                mem_w8(node + 24, 128);
            }
            mem_wf32(mem_u32(node + 20) + 36, 20.0f);
            if ((s32)i == (s32)mem_u16(T_FX_COUNT + 2u * (u32)bs_idx()) - 1)
                mem_w32(node + 8, 0);
            node += NODE;
            part += PART;
        }
    }

    // The 9 light / spinner nodes, with M' = rotate_y(T_SPIN_YAW) x scale.
    {
        mtx_rotate_y(rot, (f32)mem_s32(T_SPIN_YAW + 4u * (u32)bs_idx()));
        mtx_mul_obj(rot, scl, mtx);
        const f32 zero = 0.0f;  // f20
        u32 node = A_LIGHT_NODES, part = A_LIGHT_PARTS;
        for (u16 i = 0; i < 9; i++) {
            const s32 b = bs_idx();
            if (i < mem_u16(T_LIGHT_COUNT + 2u * (u32)b)) {
                const s32 arena = b + 10;
                f32 x = xform[0], y = xform[1], z = xform[2];
                if (arena == arena_id::Area21) {
                    y = xform[1] + mem_f32(T_LIGHT_POS + 12u * i + 4);
                    x = xform[0] + mem_f32(T_LIGHT_POS + 12u * i);
                    z = xform[2] + mem_f32(T_LIGHT_POS + 12u * i + 8);
                } else if (arena == arena_id::Area24) {
                    const u32 p = T_SPIN_POS + 12u * (u32)b;
                    y = xform[1] + mem_f32(p + 4);
                    x = xform[0] + mem_f32(p);
                    z = xform[2] + mem_f32(p + 8);
                }
                node_sprite_init(node, part, (s8)kind, x, y, z);
                const u32 files = mem_u32(T_LIGHT_FILES + 4u * (u32)bs_idx());
                node_setup_part(node, part, 0, mem_s16(files + 2u * i), 0, 0, node + NODE);
                node_mtx_premul(mtx, node + 28);
                const u16 tex = mem_u16(mem_u32(T_LIGHT_TEX + 4u * (u32)bs_idx()) + 2u * i);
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
            if ((s32)i == (s32)mem_u16(T_LIGHT_COUNT + 2u * (u32)bs_idx()) - 1)
                mem_w32(node + 8, 0);
            node += NODE;
            part += PART;
        }
    }

    node_tree_update(A_SCENE_NODE);
    if (mem_u32(T_OBJ2_FILES + 4u * (u32)bs_idx()) != 0)
        node_tree_update(A_OBJ2_NODE);
    if (mem_u16(T_OBJ3_COUNT + 2u * (u32)bs_idx()) != 0)
        node_tree_update(A_OBJ3_NODE);
    if (mem_u16(T_OBJ4_COUNT + 2u * (u32)bs_idx()) != 0)
        node_tree_update(A_OBJ4_NODE);
    node_tree_update(A_FX_NODES);
    if (mem_u16(T_LIGHT_COUNT + 2u * (u32)bs_idx()) != 0)
        node_tree_update(A_LIGHT_NODES);
}

}  // namespace nm
