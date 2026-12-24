// wt_crowd.cpp: the arena crowd, which World Tour builds and animates from the match overlay (two display lists
// swapped for a two-frame animation). Revenge has the same in its main segment (rv_main_arena_fx.cpp).
// See README.md. Checked against the machine code only.
#include "wt_funcs.h"

namespace wt {

// N64 0x800916B4: one step of the crowd's two-frame animation (crowd_frame_swap). match_draw calls it every 8th
// running frame while crowd_reaction_tick returns non-zero.
// Revenge: crowd_animate (0x8000EDC4), called every 16th running frame.
void crowd_anim_step() {
    crowd_frame_swap();
}

// N64 0x800917B0: builds the crowd: two display lists of the same parts with two palette sets (the crowd's two
// animation frames) and a crowd root node (0x800E9410) with 4 child nodes drawing the first list, turned 90, 180,
// 270 and 360 degrees. With 0x800EB812 set (not 2 wrestlers) the lists are a 3-part set instead of the arena's own
// count (0x800E6370).
// Revenge: arena_crowd_build (0x8000EF90).
void arena_crowd_build() {
    if (mem_s16(A_ARENA_LOW_DETAIL) == 0) {
        // 0x800E6370 s8[4]: part count per arena; 0x800E6374 u32[4]: meshes; 0x800E6384 / 0x800E6394 u32[4]: palettes
        mem_w32(A_CROWD_LIST_A, scenery_object(A_CROWD_LIST_A_PARTS, mem_u32(0x800E6374 + 4 * (s32)mem_s16(A_ARENA)),
                                           mem_u32(0x800E6384 + 4 * (s32)mem_s16(A_ARENA)),
                                           mem_s8(A_CROWD_PART_COUNTS + (s32)mem_s16(A_ARENA))));
        mem_w32(A_CROWD_LIST_B, scenery_object(A_CROWD_LIST_B_PARTS, mem_u32(0x800E6374 + 4 * (s32)mem_s16(A_ARENA)),
                                           mem_u32(0x800E6394 + 4 * (s32)mem_s16(A_ARENA)),
                                           mem_s8(A_CROWD_PART_COUNTS + (s32)mem_s16(A_ARENA))));
    } else {
        // 0x800E63A4 u32[4]: meshes; 0x800E63B4 / 0x800E63C4 u32[4]: palettes (3 parts)
        mem_w32(A_CROWD_LIST_A, scenery_object(A_CROWD_LIST_A_PARTS, mem_u32(0x800E63A4 + 4 * (s32)mem_s16(A_ARENA)),
                                           mem_u32(0x800E63B4 + 4 * (s32)mem_s16(A_ARENA)), 3));
        mem_w32(A_CROWD_LIST_B, scenery_object(A_CROWD_LIST_B_PARTS, mem_u32(0x800E63A4 + 4 * (s32)mem_s16(A_ARENA)),
                                           mem_u32(0x800E63C4 + 4 * (s32)mem_s16(A_ARENA)), 3));
    }
    node_init(0x800E9410, 0, 0.0f, 0.0f, 0.0f);  // the crowd root
    mem_w32(0x800E9414, A_CROWD_NODES);  // root +4: the first crowd node
    u32 node = A_CROWD_NODES;  // 4 nodes of 220 bytes
    for (s32 i = 1; i != 5; i++) {
        node_init(node, 0, 0.0f, 0.0f, 0.0f);
        node_bind_model(node, A_CROWD_LIST_A_PARTS, mem_u32(A_CROWD_LIST_A), 0);
        draw_list_add_unique(node);
        mem_wf32(mem_u32(node + 20) + 36, 3000.0f);  // display record (+0x14) +36 (f32 at 0x800E6830)
        mem_w32(node + 0, 0x800E9410);  // +0: the parent
        mem_w32(node + 8, node + 220);  // +8: the next node
        // mtx_rotate_y takes a host matrix: the node's local matrix (+0x1C) is copied out and back.
        f32 mtx[16];
        for (u32 k = 0; k < 16; k++)
            mtx[k] = mem_f32(node + 28 + 4 * k);
        mtx_rotate_y(mtx, (f32)((f64)i * 90.0));  // f64 90.0 at 0x800E6838
        for (u32 k = 0; k < 16; k++)
            mem_wf32(node + 28 + 4 * k, mtx[k]);
        node += 220;
    }
    mem_w32(node - 220 + 8, 0);  // the last node has no next
    node_tree_update(0x800E9410);
}

// N64 0x80091A34: points the 4 crowd nodes (0x800E94EC) at the first crowd list when the toggle 0x800E63D4 is set,
// else at the second, then flips the toggle: the crowd's two-frame animation.
// Revenge: arena_crowd_swap (0x8000F314).
void crowd_frame_swap() {
    u32 list;
    if (mem_u32(0x800E63D4) != 0)  // u32 toggle
        list = mem_u32(A_CROWD_LIST_A);
    else
        list = mem_u32(A_CROWD_LIST_B);
    for (u32 node = A_CROWD_NODES; node != 0x800E985C; node += 220)
        node_set_model(node, list);
    mem_w32(0x800E63D4, mem_u32(0x800E63D4) ^ 1);
}

// N64 0x80091ABC: frees the two crowd lists and their parts (the arena's part count from 0x800E6370, or 3 when
// 0x800EB812 is set) and clears their pointers.
// Revenge: arena_crowd_free (0x8000F408).
void crowd_lists_free() {
    if (mem_s16(A_ARENA_LOW_DETAIL) == 0) {
        scenery_object_free(A_CROWD_LIST_A_PARTS, mem_u32(A_CROWD_LIST_A), mem_s8(A_CROWD_PART_COUNTS + (s32)mem_s16(A_ARENA)));
        scenery_object_free(A_CROWD_LIST_B_PARTS, mem_u32(A_CROWD_LIST_B), mem_s8(A_CROWD_PART_COUNTS + (s32)mem_s16(A_ARENA)));
    } else {
        scenery_object_free(A_CROWD_LIST_A_PARTS, mem_u32(A_CROWD_LIST_A), 3);
        scenery_object_free(A_CROWD_LIST_B_PARTS, mem_u32(A_CROWD_LIST_B), 3);
    }
    mem_w32(A_CROWD_LIST_A, 0);
    mem_w32(A_CROWD_LIST_B, 0);
}
}  // namespace wt
