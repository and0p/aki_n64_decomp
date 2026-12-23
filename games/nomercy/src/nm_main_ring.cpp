// Main segment 0x80020B58-0x80021F38: loading a backstage area's scenery (backstage_switch: the main object, an
// attached object, two prop sets and two groups of render nodes, all from per-area tables at 0x80052280-0x80052800),
// showing / hiding it, and the ropes: one side's vertices, their sag shape and the per-segment display list.
#include "nm_globals.h"
#include "nm_main_ring.h"
#include "nm_libultra.h"
#include "nm_main_gfx_audio.h"
#include "nm_main_mesh_tex.h"
#include "nm_main_texdl.h"
#include "nm_main_textures.h"

namespace nm {

namespace {

enum : u32 {
    // Ropes.
    T_ROPE_DY = 0x80052848,        // s8[4]: cross-section y offsets (2, -2, 0, 0)
    T_ROPE_DZ = 0x8005284C,        // s8[4]: cross-section z offsets (0, 0, 2, -2)
    T_ROPE_T = 0x80052850,         // u8[4]: t coordinate / 32 (16, 31, 16, 31)
    T_ROPE_STYLE = 0x80052854,     // u8 per `which`: the colour set (0-2)
    T_ROPE_R = 0x80052860,         // u8[4] per colour set: red of the 4 cross-section vertices
    T_ROPE_G = 0x8005286C,         // u8[4] per colour set: green
    T_ROPE_B = 0x80052878,         // u8[4] per colour set: blue
    A_ROPE_TOP_DZ = 0x80084388,    // = A_ROPE_SIDES + 24 (rope_shape: (s16) dz * ratio of rope 2 at station k)
    A_ROPE_SAG = 0x80084414,       // 120 bytes per side, 40 per rope: f32 +0 the push point x, +4 its y, +8 its z
};

// Render node offsets (220 bytes): +8 next sibling, +20 its display record, +24 u8 draw mode (bit 0x80 hidden),
// +28 its local matrix. A display record's +36 is the depth-sort bias (scene_depth_update: key = bias * 1024).
enum : u32 { NODE_SIZE = 220, NODE_NEXT = 8, NODE_REC = 20, NODE_MODE = 24, NODE_LOCAL = 28, REC_BIAS = 36 };
enum : u32 { PART_SIZE = 52 };

inline void mtx_load(u32 addr, f32 *m) {
    for (u32 i = 0; i < 16; i++)
        m[i] = mem_f32(addr + 4 * i);
}

inline void mtx_store(u32 addr, const f32 *m) {
    for (u32 i = 0; i < 16; i++)
        mem_wf32(addr + 4 * i, m[i]);
}

// mtx_mul_obj(a, m, m) on a matrix in N64 RAM (mtx_mul_obj goes through a temporary, so the in-place product is the
// original's).
inline void ram_mtx_premul(const f32 *a, u32 m) {
    f32 t[16];
    mtx_load(m, t);
    mtx_mul_obj(a, t, t);
    mtx_store(m, t);
}

inline s32 ring_cur() { return mem_s16(A_BACKSTAGE_AREA); }

}  // namespace

// N64 0x80020B58: builds backstage area `ring`'s scenery (index = arena - 10; arena_select calls it for arenas 10 and
// up, scale 1.0), unless that area is already built. "Ring" below means the area. `pos` (the caller's stack copy, a
// host array here) holds f32 x, y, z and the y turn in degrees.
//  - backstage_show(0) hides everything, gfx_sync_reset; rs = rotate_y(pos turn) x scale(scale) on the stack.
//  - Object A (the ring): frees the old ring's (scenery_object_free with its part count), builds the new one
//    (files 0x800522BC with match rule 0x200000, else 0x80052280), node local = rs x translate(pos),
//    bound with node_bind_model; next = 0, depth bias 1000.
//  - Object B (0x80052354 nonzero): freed / built likewise but placed at the table offset 0x800523EC alone (not
//    through rs), parented to the ring node; next = 0, bias 1000. None: its node hidden (mode | 0x80).
//  - Prop sets C and D (0x80052738 / 0x800527CC counts): the old props freed one by one (one part each, the display
//    list slots zeroed), the new ones built with the ring's one file list and per-prop palette lists, one node at
//    rs x translate(pos), bias (f32) 0x800527EC[ring]. None: hidden.
//  - Group E (0x80052518 count): the old nodes freed (node_buffers_free), each new node set up from its mesh file,
//    linked to the next as its sibling, local = rs x translate(pos), its texture loaded, mode = 4 in context 1
//    else 0; the last node's next cleared. With no nodes that store lands at 0x8007EB8C (before the group).
//  - Group F (0x800525B0 count; rings 11, 14): as E, with rs rebuilt from the table turn 0x80052684; ring 11 adds a
//    per-node offset (0x80051C7C, bias 75), ring 14 the ring's offset (0x800525D0, bias 60 for nodes 0 and 3,
//    80 the rest), others neither (bias untouched).
//  - node_tree_update for every built tree (E always); the ring is recorded in 0x80083FDE and 0x80083FD8 /
//    0x80083FDC / 0x80083FE0 / 0x80083FE2 cleared. The ring is left hidden (the caller shows it).
void backstage_switch(s16 ring, f32 scale, const f32 *pos) {
    if ((s32)ring == ring_cur())
        return;
    backstage_show(0);
    gfx_sync_reset();
    f32 rot[16], scl[16], rs[16];  // sp+32, sp+96, sp+160
    mtx_rotate_y(rot, pos[3]);
    mtx_scale(scl, scale, scale, scale);
    mtx_mul_obj(rot, scl, rs);

    const u32 r4 = 4 * (u32)(s32)ring;
    const u32 r2 = 2 * (u32)(s32)ring;

    // Object A: the ring.
    scenery_object_free(A_BACKSTAGE_PARTS, mem_u32(A_BACKSTAGE_DL), mem_s16(A_BACKSTAGE_PART_COUNTS + 2 * (u32)ring_cur()));
    u32 files = (g_match_rules & match_rules::NoAreaChange) ? mem_u32(A_BACKSTAGE_FILES_ALT + r4) : mem_u32(A_BACKSTAGE_FILES + r4);
    mem_w32(A_BACKSTAGE_DL, scenery_object(A_BACKSTAGE_PARTS, files, mem_u32(A_BACKSTAGE_PALS + r4), mem_s16(A_BACKSTAGE_PART_COUNTS + r2)));
    mtx_translate(A_BACKSTAGE_NODE + NODE_LOCAL, pos[0], pos[1], pos[2]);
    ram_mtx_premul(rs, A_BACKSTAGE_NODE + NODE_LOCAL);
    node_bind_model(A_BACKSTAGE_NODE, A_BACKSTAGE_PARTS, mem_u32(A_BACKSTAGE_DL), 0);
    {
        const u32 rec = mem_u32(A_BACKSTAGE_NODE + NODE_REC);
        mem_w32(A_BACKSTAGE_NODE + NODE_NEXT, 0);
        mem_wf32(rec + REC_BIAS, 1000.0f);
    }

    // Object B.
    if (mem_u32(A_BACKSTAGE2_FILES + 4 * (u32)ring_cur()) != 0)
        scenery_object_free(A_BACKSTAGE2_PARTS, mem_u32(A_BACKSTAGE2_DL), mem_s16(A_BACKSTAGE2_PART_COUNTS + 2 * (u32)ring_cur()));
    if (mem_u32(A_BACKSTAGE2_FILES + r4) != 0) {
        mem_w32(A_BACKSTAGE2_DL, scenery_object(A_BACKSTAGE2_PARTS, mem_u32(A_BACKSTAGE2_FILES + r4), mem_u32(A_BACKSTAGE2_PALS + r4),
                                          mem_s16(A_BACKSTAGE2_PART_COUNTS + r2)));
        const u32 p = A_BACKSTAGE2_POS + 12 * (u32)(s32)ring;
        mtx_translate(A_BACKSTAGE2_NODE + NODE_LOCAL, mem_f32(p), mem_f32(p + 4), mem_f32(p + 8));
        node_bind_model(A_BACKSTAGE2_NODE, A_BACKSTAGE2_PARTS, mem_u32(A_BACKSTAGE2_DL), 0);
        mem_w32(A_BACKSTAGE2_NODE, A_BACKSTAGE_NODE);  // parent: the ring
        const u32 rec = mem_u32(A_BACKSTAGE2_NODE + NODE_REC);
        mem_w32(A_BACKSTAGE2_NODE + NODE_NEXT, 0);
        mem_wf32(rec + REC_BIAS, 1000.0f);
    } else {
        mem_w8(A_BACKSTAGE2_NODE + NODE_MODE, (u8)(mem_u8(A_BACKSTAGE2_NODE + NODE_MODE) | 0x80));
    }

    // Prop sets C and D: the same code on two sets of tables (the double constants 0x80055DB0 / 0x80055DB8 are both
    // 2^32, the unsigned-to-float fix-up).
    struct PropSet {
        u32 node, dls, parts, files, pals, count;
    };
    const PropSet sets[2] = {
        {A_FLIPBOOK_A_NODE, A_FLIPBOOK_A_DLS, A_FLIPBOOK_A_PARTS, A_FLIPBOOK_A_FILES, A_FLIPBOOK_A_PALS, A_FLIPBOOK_A_COUNTS},
        {A_FLIPBOOK_B_NODE, A_FLIPBOOK_B_DLS, A_FLIPBOOK_B_PARTS, A_FLIPBOOK_B_FILES, A_FLIPBOOK_B_PALS, A_FLIPBOOK_B_COUNTS},
    };
    for (const PropSet &s : sets) {
        if (mem_u16(s.count + 2 * (u32)ring_cur()) != 0) {
            u32 i = 0;
            do {
                scenery_object_free(s.parts + PART_SIZE * i, mem_u32(s.dls + 4 * i), 1);
                mem_w32(s.dls + 4 * i, 0);
                i++;
            } while (i < mem_u16(s.count + 2 * (u32)ring_cur()));
        }
        if (mem_u16(s.count + r2) != 0) {
            u32 i = 0;
            do {
                const u32 pals = mem_u32(mem_u32(s.pals + r4) + 4 * i);
                mem_w32(s.dls + 4 * i, scenery_object(s.parts + PART_SIZE * i, mem_u32(s.files + r4), pals, 1));
                i++;
            } while (i < mem_u16(s.count + r2));
            mtx_translate(s.node + NODE_LOCAL, pos[0], pos[1], pos[2]);
            ram_mtx_premul(rs, s.node + NODE_LOCAL);
            node_bind_model(s.node, s.parts, mem_u32(s.dls), 0);
            // cvt.d.w, + 2^32 (f64 0x80055DB0 / 0x80055DB8) when negative, cvt.s.d: the u32 as a float.
            const u32 bias = mem_u32(A_FLIPBOOK_BIAS + r4);
            const u32 rec = mem_u32(s.node + NODE_REC);
            mem_wf32(rec + REC_BIAS, (f32)(f64)bias);
            mem_w32(s.node + NODE_NEXT, 0);
        } else {
            mem_w8(s.node + NODE_MODE, (u8)(mem_u8(s.node + NODE_MODE) | 0x80));
        }
    }

    // Group E.
    const u8 mode = (mem_u8(A_CONTEXT) == 1) ? 4 : 0;  // sp+239
    if (mem_u16(A_BACKSTAGE_FX_COUNTS + 2 * (u32)ring_cur()) != 0) {
        u32 i = 0;
        do {
            node_buffers_free(A_BACKSTAGE_FX_NODES + NODE_SIZE * i, A_BACKSTAGE_FX_PARTS + PART_SIZE * i);
            i++;
        } while (i < mem_u16(A_BACKSTAGE_FX_COUNTS + 2 * (u32)ring_cur()));
    }
    u32 node = A_BACKSTAGE_FX_NODES;
    if (mem_u16(A_BACKSTAGE_FX_COUNTS + r2) != 0) {
        u32 part = A_BACKSTAGE_FX_PARTS;
        u32 i = 0;
        do {
            const u32 next = node + NODE_SIZE;
            node_setup_part(node, part, 0, mem_s16(mem_u32(A_BACKSTAGE_FX_FILES + r4) + 2 * i), 0, 0, next);
            mtx_translate(node + NODE_LOCAL, pos[0], pos[1], pos[2]);
            ram_mtx_premul(rs, node + NODE_LOCAL);
            const u16 pal = mem_u16(mem_u32(A_BACKSTAGE_FX_PALS + r4) + 2 * i);
            texture_load_bind(part, (s16)(pal + 1), (s16)pal);
            i++;
            mem_w8(node + NODE_MODE, mode);
            part += PART_SIZE;
            node = next;
        } while (i < mem_u16(A_BACKSTAGE_FX_COUNTS + r2));
    }
    mem_w32(node - NODE_SIZE + NODE_NEXT, 0);  // sw zero, -212(s6): 0x8007EB8C when the group is empty

    // Group F.
    if (mem_u16(A_SET_PIECE_COUNTS + 2 * (u32)ring_cur()) != 0) {
        u32 i = 0;
        do {
            node_buffers_free(A_SET_PIECE_NODES + NODE_SIZE * i, A_SET_PIECE_PARTS + PART_SIZE * i);
            i++;
        } while (i < mem_u16(A_SET_PIECE_COUNTS + 2 * (u32)ring_cur()));
    }
    if (mem_u16(A_SET_PIECE_COUNTS + r2) != 0) {
        mtx_rotate_y(rot, (f32)mem_s32(A_SET_PIECE_YAW + r4));  // lwc1 + cvt.s.w: an integer turn
        mtx_mul_obj(rot, scl, rs);
        node = A_SET_PIECE_NODES;
        u32 part = A_SET_PIECE_PARTS;
        if (mem_u16(A_SET_PIECE_COUNTS + r2) != 0) {  // re-read; always taken here
            const s32 key = (s32)ring + 10;     // compared with 21 (ring 11) and 24 (ring 14)
            u32 i = 0;
            do {
                node_setup_part(node, part, 0, mem_s16(mem_u32(A_SET_PIECE_FILES + r4) + 2 * i), 0, 0, node + NODE_SIZE);
                if (key == 21) {
                    const u32 o = A_ARENA21_PIECE_POS + 12 * i;
                    f32 x = pos[0] + mem_f32(o);
                    f32 y = pos[1] + mem_f32(o + 4);
                    f32 z = pos[2] + mem_f32(o + 8);
                    mtx_translate(node + NODE_LOCAL, x, y, z);
                    mem_wf32(mem_u32(node + NODE_REC) + REC_BIAS, 75.0f);
                } else if (key == 24) {
                    const u32 o = A_SET_PIECE_POS + 12 * (u32)(s32)ring;  // the ring's entry, the same for every node
                    f32 x = pos[0] + mem_f32(o);
                    f32 y = pos[1] + mem_f32(o + 4);
                    f32 z = pos[2] + mem_f32(o + 8);
                    mtx_translate(node + NODE_LOCAL, x, y, z);
                    mem_wf32(mem_u32(node + NODE_REC) + REC_BIAS, (i == 0 || i == 3) ? 60.0f : 80.0f);
                } else {
                    mtx_translate(node + NODE_LOCAL, pos[0], pos[1], pos[2]);
                }
                ram_mtx_premul(rs, node + NODE_LOCAL);
                const u16 pal = mem_u16(mem_u32(A_SET_PIECE_PALS + r4) + 2 * i);
                texture_load_bind(part, (s16)(pal + 1), (s16)pal);
                i++;
                mem_w8(node + NODE_MODE, mode);
                node += NODE_SIZE;
                part += PART_SIZE;
            } while (i < mem_u16(A_SET_PIECE_COUNTS + r2));
        }
        mem_w32(node - NODE_SIZE + NODE_NEXT, 0);  // sw zero, -212(s6)
    }

    node_tree_update(A_BACKSTAGE_NODE);
    if (mem_u32(A_BACKSTAGE2_FILES + r4) != 0)
        node_tree_update(A_BACKSTAGE2_NODE);
    if (mem_u16(A_FLIPBOOK_A_COUNTS + r2) != 0)
        node_tree_update(A_FLIPBOOK_A_NODE);
    if (mem_u16(A_FLIPBOOK_B_COUNTS + r2) != 0)
        node_tree_update(A_FLIPBOOK_B_NODE);
    node_tree_update(A_BACKSTAGE_FX_NODES);
    if (mem_u16(A_SET_PIECE_COUNTS + r2) != 0)
        node_tree_update(A_SET_PIECE_NODES);
    mem_w32(A_SET_PIECE_TIMER, 0);
    mem_w16(A_SET_PIECE_PHASE, 0);
    mem_w16(A_SET_PIECE_SLOW, 0);
    mem_w16(A_SET_PIECE_WAIT, 0);
    mem_w16(A_BACKSTAGE_AREA, (u16)ring);
}

// N64 0x8002173C: shows (`show` nonzero) or hides the backstage area's scenery through the draw-mode bit 0x80 (node
// +24). Showing clears it on the main node and, for the area index (arena - 10) in 0x80083FDE, on object B, prop sets C
// / D when present and on group E / F's built nodes (their counts). Hiding sets it on the main, B, C and D nodes and on
// all 61 group E and 9 group F nodes regardless of what is built.
void backstage_show(s16 show) {
    if (show != 0) {
        mem_w8(A_BACKSTAGE_NODE + NODE_MODE, (u8)(mem_u8(A_BACKSTAGE_NODE + NODE_MODE) & 0x7F));
        if (mem_u32(A_BACKSTAGE2_FILES + 4 * (u32)ring_cur()) != 0)
            mem_w8(A_BACKSTAGE2_NODE + NODE_MODE, (u8)(mem_u8(A_BACKSTAGE2_NODE + NODE_MODE) & 0x7F));
        if (mem_u16(A_FLIPBOOK_A_COUNTS + 2 * (u32)ring_cur()) != 0)
            mem_w8(A_FLIPBOOK_A_NODE + NODE_MODE, (u8)(mem_u8(A_FLIPBOOK_A_NODE + NODE_MODE) & 0x7F));
        if (mem_u16(A_FLIPBOOK_B_COUNTS + 2 * (u32)ring_cur()) != 0)
            mem_w8(A_FLIPBOOK_B_NODE + NODE_MODE, (u8)(mem_u8(A_FLIPBOOK_B_NODE + NODE_MODE) & 0x7F));
        if (mem_u16(A_BACKSTAGE_FX_COUNTS + 2 * (u32)ring_cur()) != 0) {
            u32 i = 0;
            u32 m = A_BACKSTAGE_FX_NODES + NODE_MODE;
            do {
                mem_w8(m, (u8)(mem_u8(m) & 0x7F));
                i++;
                m += NODE_SIZE;
            } while (i < mem_u16(A_BACKSTAGE_FX_COUNTS + 2 * (u32)ring_cur()));
        }
        if (mem_u16(A_SET_PIECE_COUNTS + 2 * (u32)ring_cur()) != 0) {
            u32 i = 0;
            u32 m = A_SET_PIECE_NODES + NODE_MODE;
            do {
                mem_w8(m, (u8)(mem_u8(m) & 0x7F));
                i++;
                m += NODE_SIZE;
            } while (i < mem_u16(A_SET_PIECE_COUNTS + 2 * (u32)ring_cur()));
        }
        return;
    }
    mem_w8(A_BACKSTAGE_NODE + NODE_MODE, (u8)(mem_u8(A_BACKSTAGE_NODE + NODE_MODE) | 0x80));
    mem_w8(A_BACKSTAGE2_NODE + NODE_MODE, (u8)(mem_u8(A_BACKSTAGE2_NODE + NODE_MODE) | 0x80));
    mem_w8(A_FLIPBOOK_A_NODE + NODE_MODE, (u8)(mem_u8(A_FLIPBOOK_A_NODE + NODE_MODE) | 0x80));
    mem_w8(A_FLIPBOOK_B_NODE + NODE_MODE, (u8)(mem_u8(A_FLIPBOOK_B_NODE + NODE_MODE) | 0x80));
    for (u32 i = 0; i < 61; i++) {
        const u32 m = A_BACKSTAGE_FX_NODES + NODE_SIZE * i + NODE_MODE;
        mem_w8(m, (u8)(mem_u8(m) | 0x80));
    }
    for (u32 i = 0; i < 9; i++) {
        const u32 m = A_SET_PIECE_NODES + NODE_SIZE * i + NODE_MODE;
        mem_w8(m, (u8)(mem_u8(m) | 0x80));
    }
}

// N64 0x80021980: fills one rope side's 84 vertices (16-byte Vtx at side +12): 7 posts / stations k at
// x = 74k - 224, 3 ropes each, 4 cross-section vertices per rope. Per vertex: x, s = (x + 224 + rng_main() % 8) * 32
// (a 0-7 jitter, C remainder, so -7..7 for a negative draw), t = (s8)0x80052850[j] * 32 (16 / 31), colour from
// colour set 0x80052854[which] (r 0x80052860, g 0x8005286C, b 0x80052878, 4 bytes per set), alpha 255. y / z are
// left to rope_shape. 84 rng_main draws.
void rope_vertices_init(u32 side, s16 which) {
    u32 v = mem_u32(side + 12);
    const u32 set = 4 * (u32)mem_u8(T_ROPE_STYLE + (u32)(s32)which);
    for (s16 k = 0; k < 7; k++) {
        const s32 x = (s32)k * 74 - 224;
        for (s32 r = 0; r < 3; r++) {
            for (u32 j = 0; j < 4; j++) {
                mem_w16(v, (u16)x);
                const s32 rnd = (s32)rng_main();
                mem_w16(v + 8, (u16)((u32)(x + (rnd % 8 + 224)) << 5));
                mem_w16(v + 10, (u16)((u32)(s32)mem_s8(T_ROPE_T + j) << 5));
                mem_w8(v + 12, mem_u8(T_ROPE_R + set + j));
                mem_w8(v + 13, mem_u8(T_ROPE_G + set + j));
                mem_w8(v + 15, 255);
                mem_w8(v + 14, mem_u8(T_ROPE_B + set + j));
                v += 16;
            }
        }
    }
}

// N64 0x80021B10: shapes rope side `side`'s 84 vertices at `vtx` from its push records (0x80084414 + 120 side +
// 40 rope: f32 +0 push x, +4 dy, +8 dz). Per station k (x = 74k - 224) and rope r: the push falls off linearly
// toward the posts at -224 / 224, ratio = (x + 224) / (px + 224) on the near side (x < px) else (224 - x) /
// (224 - px); y = dy * ratio + rope height (140 / 175 / 210), z = dz * ratio; each cross-section vertex j gets
// y + (s8)0x80052848[j] and z + (s8)0x8005284C[j], truncated. The station's u16 at 0x80084388 + 40 side + 2k is the
// third rope's dz * ratio as an unsigned conversion. Then the side's six segment records (u32 at 0x80084370 + 40 side)
// get +20 = (f32) the larger of the two (s16) station values around them.
void rope_shape(u32 vtx, s32 side) {
    u32 v = vtx;
    const u32 sag = A_ROPE_SAG + (u32)side * 120;  // t3
    for (s16 k = 0; k < 7; k++) {
        const f32 x = (f32)((s32)k * 74 - 224);
        f32 z = 0.0f;  // f4 after the rope loop: the third rope's
        for (u32 r = 0; r < 3; r++) {
            const u32 p = sag + 40 * r;
            f32 px = mem_f32(p);
            f32 num, den;
            if (x < px) {
                num = x - (-224.0f);
                den = px - (-224.0f);
            } else {
                num = 224.0f - x;
                den = 224.0f - px;
            }
            f32 ratio = num / den;
            f32 y = mem_f32(p + 4) * ratio;
            z = mem_f32(p + 8) * ratio;
            y = y + (f32)(s32)mem_u8(A_ROPE_HEIGHTS + r);
            u32 a = v + 4;
            for (u32 j = 0; j < 4; j++) {
                mem_w16(a - 2, (u16)(s32)(y + (f32)(s32)mem_s8(T_ROPE_DY + j)));
                mem_w16(a, (u16)(s32)(z + (f32)(s32)mem_s8(T_ROPE_DZ + j)));
                v += 16;
                a += 16;
            }
        }
        // c.le.s 2^31 <= z: trunc(z - 2^31) | 0x80000000, else trunc(z); the halfword stored.
        u32 h;
        if (2147483648.0f <= z)
            h = (u32)(s32)(z - 2147483648.0f) | 0x80000000u;
        else
            h = (u32)(s32)z;
        mem_w16(A_ROPE_TOP_DZ + (u32)side * 40 + 2 * (u32)k, (u16)h);
    }
    const u32 base = (u32)side * 40;
    for (u32 i = 0; i < 6; i++) {
        s16 a = mem_s16(A_ROPE_TOP_DZ + base + 2 * i);
        const s16 b = mem_s16(A_ROPE_TOP_DZ + base + 2 * i + 2);
        if (a < b)
            a = b;
        mem_wf32(mem_u32(A_ROPE_SIDES + base + 4 * i) + 20, (f32)(s32)a);
    }
}

// N64 0x80021D64: one rope segment's display list at `dl` (13 commands): no culling, the render mode, a combiner
// and cycle type by the light tint 0x80047EB2 (one-cycle 0xFC45FE8B / 0xFFFFF9FC, or two-cycle 0xFC45FEA3 /
// 0xF00FF83F), then per rope r two G_TRI2: vertices (4r+2, 4r+3, 4r+14), (4r+3, 4r+14, 4r+15) and (4r, 4r+1, 4r+12),
// (4r+1, 4r+12, 4r+13) (the near station's 12 vertices then the far one's: two crossed ribbons), a pipe sync, back-
// face culling on, G_ENDDL. Returns the address of the G_ENDDL (left in v0; rope_build_side does not use it).
u32 rope_dl(u32 dl) {
    u32 p = dl;
    mem_w32(p, 0xD9FFF9FF);  // G_GEOMETRYMODE: clear G_CULL_FRONT | G_CULL_BACK
    mem_w32(p + 4, 0);
    mem_w32(p + 8, 0xE200001C);  // G_SETOTHERMODE_L: render mode
    mem_w32(p + 12, 0x0F0A4000);
    p += 16;
    if (mem_u16(A_LIGHT_TINTED) == 0) {
        mem_w32(p, 0xFC45FE8B);  // G_SETCOMBINE
        mem_w32(p + 4, 0xFFFFF9FC);
        mem_w32(p + 8, 0xE3000A01);  // G_SETOTHERMODE_H: G_CYC_1CYCLE
        mem_w32(p + 12, 0);
    } else {
        mem_w32(p, 0xFC45FEA3);  // G_SETCOMBINE
        mem_w32(p + 4, 0xF00FF83F);
        mem_w32(p + 8, 0xE3000A01);  // G_SETOTHERMODE_H: G_CYC_2CYCLE
        mem_w32(p + 12, 0x00100000);
    }
    p += 16;
    for (u32 r = 0; r < 3; r++) {
        const u32 b = 8 * r;  // vertex indices are doubled in G_TRI2
        const u32 i2 = (b + 4) & 0xFF, i3 = (b + 6) & 0xFF, i14 = (b + 28) & 0xFF, i15 = (b + 30) & 0xFF;
        mem_w32(p, 0x06000000 | (i2 << 16) | (i3 << 8) | i14);  // G_TRI2
        mem_w32(p + 4, (i3 << 16) | (i14 << 8) | i15);
        const u32 i0 = b & 0xFF, i1 = (b + 2) & 0xFF, i12 = (b + 24) & 0xFF, i13 = (b + 26) & 0xFF;
        mem_w32(p + 8, 0x06000000 | (i0 << 16) | (i1 << 8) | i12);  // G_TRI2
        mem_w32(p + 12, (i1 << 16) | (i12 << 8) | i13);
        p += 16;
    }
    mem_w32(p, 0xE7000000);  // G_RDPPIPESYNC
    mem_w32(p + 4, 0);
    mem_w32(p + 8, 0xD9FFFFFF);  // G_GEOMETRYMODE: set G_CULL_BACK
    mem_w32(p + 12, 0x00000400);
    mem_w32(p + 16, 0xDF000000);  // G_ENDDL
    mem_w32(p + 20, 0);
    return p + 16;
}

}  // namespace nm
