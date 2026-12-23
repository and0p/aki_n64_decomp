// Main segment 0x8001FFA8-0x80020B58: a backstage area's per-frame scenery animation (arena_tick runs it when the
// arena id 0x800A8968 is 10 or more and not 30): flipbook display-list nodes, the two areas' animated set pieces
// (arena 21: nine pieces, arena 24: six), the area's node tree updates; and the backstage area teardown.
#include "nm_globals.h"
#include "nm_funcs.h"
#include "nm_main_props.h"
#include "nm_main_mesh_tex.h"
#include "nm_main_ring.h"
#include "nm_main_texdl.h"

namespace nm {

namespace {

enum : u32 {
    // Per-area tables indexed by the backstage index (ROM data).
    A_TBL_FLIP_PERIOD = 0x80052828, // u8[]: ticks per flipbook frame (both flipbooks)

    A_P11_TOP = 0x80051CAC,         // = A_ARENA21_PIECE_POS[4]: piece 4's table position (-95, 90, -85), which phase 2 keeps lowering
};

constexpr u32 NODE_SIZE = 220;
constexpr u32 MESH_REC_SIZE = 52;

// An unsigned 32-bit integer as the original converts it: cvt.d.w, + 2^32 when negative (the doubles at
// 0x80055D90..0x80055DA8), then cvt.s.d.
inline f32 u32_to_f32(u32 v) {
    f64 d = (f64)(s32)v;
    if ((s32)v < 0)
        d = d + 4294967296.0;
    return (f32)d;
}

inline s32 arena() { return (s32)mem_s16(A_BACKSTAGE_AREA); }

// One flipbook step: every `period` ticks (when timer % period == 0) node `node` is given frame
// (timer / period) % count from `dls`. Nothing when the area has no frames.
void flipbook_step(u32 count_tbl, u32 node, u32 dls) {
    const s32 idx = arena();
    const u32 count = mem_u16(count_tbl + 2 * (u32)idx);
    if (count == 0)
        return;
    const u32 period = mem_u8(A_TBL_FLIP_PERIOD + (u32)idx);
    if (period == 0) {
        NM_UNDECOMPILED("divu by a zero flipbook period (the original hits its break trap)");
        return;
    }
    const u32 t = mem_u32(A_SET_PIECE_TIMER);
    const u32 q = t / period;
    if (t % period != 0)
        return;
    node_buffer_set(node, mem_u32(dls + 4 * (q % count)));  // count != 0 here, so the second break never fires
}

// Sets (hidden) or toggles bit 7 of the kind byte (+24) of the first `n` set-piece nodes.
inline void props_hide(u32 n) {
    for (u32 i = 0; i < n; i++) {
        const u32 b = A_SET_PIECE_NODES + NODE_SIZE * i + 24;
        mem_w8(b, mem_u8(b) | 0x80);
    }
}
inline void props_blink(u32 n) {
    for (u32 i = 0; i < n; i++) {
        const u32 b = A_SET_PIECE_NODES + NODE_SIZE * i + 24;
        mem_w8(b, mem_u8(b) ^ 0x80);
    }
}

// The common end of both set pieces' last phase: from tick 31, every even tick flips the pieces' visibility; at
// tick 60 the phase goes back to 0 and all of them are hidden.
void props_blink_out(u32 n) {
    u32 t = mem_u32(A_SET_PIECE_TIMER);
    if (!(t < 31) && (t & 1) == 0) {
        props_blink(n);
        t = mem_u32(A_SET_PIECE_TIMER);
    }
    if (t == 60) {
        mem_w16(A_SET_PIECE_PHASE, 0);
        props_hide(n);
    }
}

// Arena 21's set piece (backstage index 11; nine pieces at 0x80051C7C; times are ticks of A_SET_PIECE_TIMER):
//  1: pieces 0-3 hidden; pieces 4-8 lowered from their table height by 15 a tick, clamped at 0. Tick 3 -> phase 2.
//  2: piece 4 alone keeps lowering from its table position (-95, 90, -85) by 15 a tick. Tick 6 -> phase 3, timer 0.
//  3: pieces 5-8 spin (5: z by 360 - 10t, 6: x by 360 - 10t, 7: z by 10t, 8: x by 10t degrees; the rotation
//     replaces the whole matrix); every piece is placed at its table (x, 0, z). Tick 8 -> phase 4, timer 0.
//  4: blink out (props_blink_out(9)).
void props_area21() {
    const u32 phase = mem_u16(A_SET_PIECE_PHASE);
    if (phase == 1) {
        for (u32 i = 0; i < 9; i++) {
            const u32 node = A_SET_PIECE_NODES + NODE_SIZE * i;
            const u32 rec = A_ARENA21_PIECE_POS + 12 * i;
            const u32 t = mem_u32(A_SET_PIECE_TIMER);
            f32 y = mem_f32(rec + 4) - u32_to_f32(t * 15);
            if ((f64)y < 0.0)
                y = 0.0f;
            if (i < 4)
                mem_w8(node + 24, mem_u8(node + 24) | 0x80);
            else
                mtx_set_translation(node + 28, mem_f32(rec), y, mem_f32(rec + 8));
        }
        if (mem_u32(A_SET_PIECE_TIMER) == 3)
            mem_w16(A_SET_PIECE_PHASE, 2);
    } else if (phase == 2) {
        const u32 t = mem_u32(A_SET_PIECE_TIMER);
        mtx_set_translation(A_SET_PIECE_NODES + NODE_SIZE * 4 + 28, mem_f32(A_P11_TOP),
                                mem_f32(A_P11_TOP + 4) - u32_to_f32(t * 15), mem_f32(A_P11_TOP + 8));
        if (mem_u32(A_SET_PIECE_TIMER) == 6) {
            mem_w16(A_SET_PIECE_PHASE, 3);
            mem_w32(A_SET_PIECE_TIMER, 0);
        }
    } else if (phase == 3) {
        for (u32 i = 0; i < 9; i++) {
            const u32 m = A_SET_PIECE_NODES + NODE_SIZE * i + 28;
            const u32 rec = A_ARENA21_PIECE_POS + 12 * i;
            if (i == 5) {
                const u32 t = mem_u32(A_SET_PIECE_TIMER);
                mtx_rotate_joint(m, 0.0f, 0.0f, u32_to_f32(360u - t * 10));
            } else if (i == 6) {
                const u32 t = mem_u32(A_SET_PIECE_TIMER);
                mtx_rotate_joint(m, u32_to_f32(360u - t * 10), 0.0f, 0.0f);
            } else if (i == 7) {
                const u32 t = mem_u32(A_SET_PIECE_TIMER);
                mtx_rotate_joint(m, 0.0f, 0.0f, u32_to_f32(t * 10));
            } else if (i == 8) {
                const u32 t = mem_u32(A_SET_PIECE_TIMER);
                mtx_rotate_joint(m, u32_to_f32(t * 10), 0.0f, 0.0f);
            }
            mtx_set_translation(m, mem_f32(rec), 0.0f, mem_f32(rec + 8));
        }
        if (mem_u32(A_SET_PIECE_TIMER) == 8) {
            mem_w16(A_SET_PIECE_PHASE, 4);
            mem_w32(A_SET_PIECE_TIMER, 0);
        }
    } else if (phase == 4) {
        props_blink_out(9);
    }
}

// Arena 24's set piece (backstage index 14; six pieces around A_BACKSTAGE_ORIGIN + the area's offset):
//  1: each piece turned to the area's yaw (135) and spun about z by 8 degrees a tick (pieces 0-2 negative,
//     3-5 positive), placed at base + offset, falling 15 a tick, drifting 4 a tick along +x/+z (pieces 0-2) or
//     -x/-z (pieces 3-5). Tick 6 -> timer 0, phase 2.
//  2: blink out (props_blink_out(6)).
void props_area24() {
    const u32 phase = mem_u16(A_SET_PIECE_PHASE);
    if (phase == 1) {
        for (u32 i = 0; i < 6; i++) {
            const u32 m = A_SET_PIECE_NODES + NODE_SIZE * i + 28;
            u32 t = mem_u32(A_SET_PIECE_TIMER);
            s32 idx = arena();
            f32 spin = u32_to_f32(t * 8);
            const f32 yaw = (f32)mem_s32(A_SET_PIECE_YAW + 4 * (u32)idx);
            if (i < 3)
                spin = -spin;
            mtx_rotate_joint(m, 0.0f, yaw, spin);

            idx = arena();
            t = mem_u32(A_SET_PIECE_TIMER);
            const u32 ofs = A_SET_PIECE_POS + 12 * (u32)idx;
            const f32 bx = mem_f32(A_BACKSTAGE_ORIGIN) + mem_f32(ofs);
            const f32 drift_x = u32_to_f32(t * 4);
            const f32 x = (i < 3) ? bx + drift_x : bx - drift_x;
            f32 y = mem_f32(A_BACKSTAGE_ORIGIN + 4) + mem_f32(ofs + 4);
            y = y - u32_to_f32(t * 15);
            const f32 bz = mem_f32(A_BACKSTAGE_ORIGIN + 8) + mem_f32(ofs + 8);
            const f32 drift_z = u32_to_f32(t * 4);
            const f32 z = (i < 3) ? bz + drift_z : bz - drift_z;
            mtx_set_translation(m, x, y, z);
        }
        if (mem_u32(A_SET_PIECE_TIMER) == 6) {
            mem_w32(A_SET_PIECE_TIMER, 0);
            mem_w16(A_SET_PIECE_PHASE, 2);
        }
    } else if (phase == 2) {
        props_blink_out(6);
    }
}

}  // namespace

// N64 0x8001FFA8: a backstage area's per-frame scenery animation (arena_tick calls it when the arena id 0x800A8968
// is 10 or more and not 30, except in context 3 (story, entrances) while arena_scenery_shown says the ring is shown).
// The name is historical: it runs for backstage areas, not the rings; [arena] below is the backstage index.
//  - Tick: when the wait counter 0x80083FE2 is nonzero it is decremented and the timer holds; otherwise the timer
//    0x80083FD8 advances, and with 0x80083FE0 set the wait is reloaded with 2 (one tick every third frame).
//  - Flipbooks: node 0x800836D8 (frame display lists at 0x800837B8, count 0x80052738[arena]) and node 0x80083B78
//    (0x80083C58, count 0x800527CC[arena]) step one frame every 0x80052828[arena] ticks.
//  - Set pieces: arenas 21 and 24 run their phase machines (props_area21 / props_area24 above).
//  - Node trees updated: the root 0x8007D7B0; 0x8007E868 when 0x80052354[arena] != 0; each flipbook node that
//    exists; the scene 0x8007EC60; the set-piece nodes 0x80082D40 when 0x800525B0[arena] != 0.
void arena_props_animate() {
    const s16 wait = mem_s16(A_SET_PIECE_WAIT);
    if (wait != 0) {
        mem_w16(A_SET_PIECE_WAIT, (u16)(wait - 1));
    } else {
        mem_w32(A_SET_PIECE_TIMER, mem_u32(A_SET_PIECE_TIMER) + 1);
        if (mem_u16(A_SET_PIECE_SLOW) != 0)
            mem_w16(A_SET_PIECE_WAIT, 2);
    }

    flipbook_step(A_FLIPBOOK_A_COUNTS, A_FLIPBOOK_A_NODE, A_FLIPBOOK_A_DLS);
    flipbook_step(A_FLIPBOOK_B_COUNTS, A_FLIPBOOK_B_NODE, A_FLIPBOOK_B_DLS);

    const s32 idx = arena();
    if (idx + 10 == arena_id::Area21)       // backstage index 11
        props_area21();
    else if (idx + 10 == arena_id::Area24)  // backstage index 14
        props_area24();

    node_tree_update(A_BACKSTAGE_NODE);
    if (mem_u32(A_BACKSTAGE2_FILES + 4 * (u32)arena()) != 0)
        node_tree_update(A_BACKSTAGE2_NODE);
    if (mem_u16(A_FLIPBOOK_A_COUNTS + 2 * (u32)arena()) != 0)
        node_tree_update(A_FLIPBOOK_A_NODE);
    if (mem_u16(A_FLIPBOOK_B_COUNTS + 2 * (u32)arena()) != 0)
        node_tree_update(A_FLIPBOOK_B_NODE);
    node_tree_update(A_BACKSTAGE_FX_NODES);
    if (mem_u16(A_SET_PIECE_COUNTS + 2 * (u32)arena()) != 0)
        node_tree_update(A_SET_PIECE_NODES);
}

// N64 0x80020940: frees the backstage area's scene (arena_free calls it when 0x8007D797, area built, is set): the scenery object at
// 0x8007D890 (display list 0x8007D88C, 0x80052334[arena] parts; the pointer is then cleared), the second object
// 0x8007E948 / 0x8007E944 when 0x80052354[arena] != 0; the buffers of the 61 scene nodes 0x8007EC60 (records
// 0x800820D0) and the 9 set-piece nodes 0x80082D40 (records 0x80083500); each flipbook's frame objects (one part
// each, display lists from 0x800837B8 / 0x80083C58, cleared); then backstage_show(0) (hide the arena nodes).
void arena_scene_free() {
    scenery_object_free(A_BACKSTAGE_PARTS, mem_u32(A_BACKSTAGE_DL), mem_s16(A_BACKSTAGE_PART_COUNTS + 2 * (u32)arena()));
    {
        const s32 idx = arena();
        const u32 has2 = mem_u32(A_BACKSTAGE2_FILES + 4 * (u32)idx);
        mem_w32(A_BACKSTAGE_DL, 0);
        if (has2 != 0) {
            scenery_object_free(A_BACKSTAGE2_PARTS, mem_u32(A_BACKSTAGE2_DL), mem_s16(A_BACKSTAGE2_PART_COUNTS + 2 * (u32)idx));
            mem_w32(A_BACKSTAGE2_DL, 0);
        }
    }

    for (u32 i = 0; i < 61; i++)
        node_buffers_free(A_BACKSTAGE_FX_NODES + NODE_SIZE * i, A_BACKSTAGE_FX_PARTS + MESH_REC_SIZE * i);
    for (u32 i = 0; i < 9; i++)
        node_buffers_free(A_SET_PIECE_NODES + NODE_SIZE * i, A_SET_PIECE_PARTS + MESH_REC_SIZE * i);

    // Each flipbook: the count is re-read from the table after every frame freed (do-while after the first check).
    if (mem_u16(A_FLIPBOOK_A_COUNTS + 2 * (u32)arena()) != 0) {
        u32 i = 0;
        do {
            const u32 dl = A_FLIPBOOK_A_DLS + 4 * i;
            scenery_object_free(A_FLIPBOOK_A_PARTS + MESH_REC_SIZE * i, mem_u32(dl), 1);
            mem_w32(dl, 0);
            i++;
        } while (i < mem_u16(A_FLIPBOOK_A_COUNTS + 2 * (u32)arena()));
    }
    if (mem_u16(A_FLIPBOOK_B_COUNTS + 2 * (u32)arena()) != 0) {
        u32 i = 0;
        do {
            const u32 dl = A_FLIPBOOK_B_DLS + 4 * i;
            scenery_object_free(A_FLIPBOOK_B_PARTS + MESH_REC_SIZE * i, mem_u32(dl), 1);
            mem_w32(dl, 0);
            i++;
        } while (i < mem_u16(A_FLIPBOOK_B_COUNTS + 2 * (u32)arena()));
    }

    backstage_show(0);
}

}  // namespace nm
