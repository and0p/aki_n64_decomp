// Main segment 0x8001DA6C-0x8001ED20: the ring arenas' scenery model (swap, show / hide), the announce table's four
// pieces (0x8007AC40, broken apart by announce_table_break), the two ring steps (three nodes each at 0x8007B080) and
// the twelve flare sprites at 0x800771D0.
#include "nm_funcs.h"
#include "nm_main_textures.h"
#include "nm_main_mesh_tex.h"
#include "nm_main_texdl.h"
#include "nm_main_arena_fx.h"
#include "nm_main_boot.h"
#include "nm_main_model_tex.h"
#include "nm_main_ropes.h"

namespace nm {

namespace {

enum : u32 {
    A_FILE_TABLES = 0x800507FC,  // u32[10] per ring arena (0-9): its scenery's s16 mesh file list
    A_PAL_TABLES = 0x80050824,   // u32[10] per ring arena: its u16 palette list (texture = palette + 1)
    A_PART_COUNTS = 0x8005084C,  // s16[10] per ring arena: the scenery's part count (13, 12, 13, 15, 15, 11, 12, 9, 14, 14)
    A_PANEL_POS = 0x800500B8,    // f32[4][3]: the panels' places (-120,0,-605) (0,0,-545) (120,0,-605) (0,0,-605)
    A_PANEL_MESH = 0x800500E8,   // s16[4]: the panels' mesh files (1270-1273)
    A_PANEL_TEX = 0x800500F0,    // u16[4]: the panels' palettes (1971, 1971, 1971, 1973; texture = palette + 1)
    A_GROUP_MESH = 0x8005004C,   // s16[2][3]: the groups' mesh files (1274-1279)
    A_GROUP_TEX = 0x80050058,    // u16[2][3]: the groups' palettes (2057, 2055, 2055, 2057, 2055, 2055)
    A_FLARE_TEX = 0x80050860,    // u16[12]: the flare sprites' palettes (2687-2701)
    A_FLARE_DL = 0x80050878,     // static display list the flare sprites call (G_DL push) (SETPRIMCOLOR alpha 0x80, SETCOMBINE, ENDDL)
    A_FLARE_SPRITES = 0x800771D0,  // 12 render nodes of 220 (flare sprites)
    A_FLARE_PARTS = 0x80077C20,  // their 12 part records of 52
    A_FLARE_Y = 0x80077E90,      // f32[12]: each flare mesh's first vertex y (before flattening)
    A_FLARE_BUILT = 0x80077EC0,  // s32: 1 once flare_sprites_build has run (sub_8001EF40 frees them when set)
    A_SCENERY_NODES = 0x800785B0,  // 25 render nodes of 220: the ring arena's scenery set (node 0's +24 at 0x800785C8)
    A_SCENERY_REC0 = 0x800785C4,   // u32: node 0's display record (+40 the depth the panels compare with)
    A_EXTRA_NODES = 0x80077ED0,  // 8 render nodes of 220 (+24 at 0x80077EE8; unknown; the show path shows the last 7)
    A_CAGE_NODES = 0x8007A3B0,   // 7 render nodes of 220 (+24 at 0x8007A3C8), shown in a cage match (g_match_type 0x10000)
    A_CAGE_NODE8 = 0x8007AB28,   // one more node (+24 at 0x8007AB40), shown and hidden with them
    A_OPT_NODE = 0x8007A290,     // a node (+24 at 0x8007A2A8) toggled while the word 0x8007A36C is set
    A_OPT_NODE_ON = 0x8007A36C,  // s32 (unknown)
    A_SIDE_HIDE = 0x8007AC04,    // s32: when set, arena_scenery_show keeps scenery nodes 15, 18, 21, 24 hidden
    A_PANELS = 0x8007AC40,       // the four panel nodes of 220 (+20 records, +24 mode bytes at 0x8007AC58)
    A_PANEL_PARTS = 0x8007AFB0,  // their four part records of 52
    A_CROWD_GROUPS = 0x8007B080,       // two groups of three nodes of 220 (660 per group)
    A_GROUP_PARTS = 0x8007B5A8,  // their part records: 156 per group, 52 per node
    A_SCENERY_PARENT = 0x8007B6E0,  // render node: the arena scenery model's parent
    A_SCENERY_MODEL = 0x8007B7BC,   // render node holding the arena scenery model (+0 parent, +8 next, +20 record)
    A_SCENERY_DL = 0x8007B898,   // u32: the scenery display list (scenery_object)
    A_SCENERY_PARTS = 0x8007B8A0,  // the scenery's part records (52 each)
    A_PANEL_STATE = 0x8007D78C,  // u8: 0 idle, 1 opening (announce_table_break), 2 blinking out, 3 hidden
    A_CROWD_PANEL_FRAME = 0x8007D78D,  // u8: the panel animation's frame counter
    A_PANEL_SLOW = 0x8007D78E,   // u8: announce_table_break's argument; nonzero advances the counter every third frame
    A_PANEL_WAIT = 0x8007D78F,   // u8: frames to wait before the next counter step
    A_SCENERY_COUNT = 0x8007D790,  // s32: how many of the 25 scenery nodes are in use
    A_ARENA_IDX = 0x8007D798,    // s16: the ring arena whose scenery is loaded (set by the arena builders)
    A_FX_BUILT = 0x8007D79A,     // u16: 1 while the panel and group nodes are built
    A_CAGE_BUILT = 0x8007D79C,   // s32: nonzero keeps the cage nodes shown when the scenery is hidden
};
enum : u32 {
    NODE_SIZE = 220, PART_SIZE = 52, GROUP_NODES = 660, GROUP_PARTS = 156,
    NODE_PARENT = 0, NODE_NEXT = 8, NODE_REC = 20, NODE_MODE = 24, NODE_MTX = 28,
    PART_VERTS = 20, PART_COUNT = 2, PART_DL = 24,
    REC_BIAS = 36,   // f32 written by the builders (8000, 70 / 60, -10 / 20, -3000): a draw-order bias (guess)
    REC_DEPTH = 40,  // f32 compared between records: the node's view depth (guess)
};
constexpr u32 TYPE_CAGE = match_type::Cage;     // g_match_type (0x80097EC0): cage

inline u32 panel(u32 i) { return A_PANELS + NODE_SIZE * i; }
inline u32 group_node(u32 g, u32 k) { return A_CROWD_GROUPS + GROUP_NODES * g + NODE_SIZE * k; }
inline u32 group_part(u32 g, u32 k) { return A_GROUP_PARTS + GROUP_PARTS * g + PART_SIZE * k; }
inline void mode_or(u32 node_mode, u8 v) { mem_w8(node_mode, (u8)(mem_u8(node_mode) | v)); }
inline void mode_and(u32 node_mode, u8 v) { mem_w8(node_mode, (u8)(mem_u8(node_mode) & v)); }

}  // namespace

// N64 0x8001DA6C: swaps the ring arena's scenery model for arena `arena` (0-9). Frees the loaded one
// (scenery_object_free with the part count of the arena in 0x8007D798 and the list at 0x8007B898), builds the new
// one from the arena's file and palette lists (0x800507FC / 0x80050824 / counts 0x8005084C) into the part records at
// 0x8007B8A0, keeps its display list at 0x8007B898 and binds it to node 0x8007B7BC (part 0): record +36 = 8000.0,
// node +8 = 0, node +0 = its parent 0x8007B6E0, then node_tree_update on the parent. It does not update 0x8007D798.
void arena_scenery_load(s16 arena) {
    const s16 old = mem_s16(A_ARENA_IDX);
    scenery_object_free(A_SCENERY_PARTS, mem_u32(A_SCENERY_DL), mem_s16(A_PART_COUNTS + 2 * (u32)(s32)old));
    const u32 i = (u32)(s32)arena;
    const u32 dl = scenery_object(A_SCENERY_PARTS, mem_u32(A_FILE_TABLES + 4 * i), mem_u32(A_PAL_TABLES + 4 * i),
                                  mem_s16(A_PART_COUNTS + 2 * i));
    mem_w32(A_SCENERY_DL, dl);
    node_bind_model(A_SCENERY_MODEL, A_SCENERY_PARTS, dl, 0);
    mem_wf32(mem_u32(A_SCENERY_MODEL + NODE_REC) + REC_BIAS, 8000.0f);
    mem_w32(A_SCENERY_MODEL + NODE_NEXT, 0);
    mem_w32(A_SCENERY_MODEL + NODE_PARENT, A_SCENERY_PARENT);
    node_tree_update(A_SCENERY_PARENT);
}

// N64 0x8001DB4C: builds the announce table (the four panels) and the two ring steps (the groups); from ring_build.
// Under rule match_rules::Survival (0x100000; ladder is g_match_type 0x100000, not this) or in a cage match (g_match_type 0x10000) they are only initialised, empty
// and hidden: the four panels (node_sprite_init kind 5 at the origin, node_attach_display(node, 0),
// draw_list_add_unique, +24 = 0x80, +8 = 0), panel state 3; the six group nodes the same with kind 0; 0x8007D79A = 0.
// Otherwise: each panel i gets node_sprite_init kind 5 at its place (0x800500B8), mesh 1270 + i (0x800500E8) chained
// to the next node, texture palette 0x800500F0[i] + 1 / palette, record +36 = 70.0 (60.0 for panel 3); the last
// panel's +8 = 0, state 0, node_tree_update(panels). Each group g: three nodes (kind 0 at the origin) with meshes
// 0x8005004C[3g + k] and palettes 0x80050058[3g + k], record +36 = -10.0, chained, node_tree_update(group); then
// 0x8007D79A = 1.
void crowd_fx_build() {
    if ((g_match_rules & match_rules::Survival) != 0 || (g_match_type & TYPE_CAGE) != 0) {
        for (u32 i = 0; i < 4; i++) {
            const u32 node = panel(i);
            node_sprite_init(node, A_PANEL_PARTS + PART_SIZE * i, 5, 0.0f, 0.0f, 0.0f);
            node_attach_display(node, 0);
            draw_list_add_unique(node);
            mem_w8(node + NODE_MODE, 128);
            mem_w32(node + NODE_NEXT, 0);
        }
        mem_w8(A_PANEL_STATE, 3);
        for (u32 g = 0; g < 2; g++) {
            for (u32 k = 0; k < 3; k++) {
                const u32 node = group_node(g, k);
                node_sprite_init(node, group_part(g, k), 0, 0.0f, 0.0f, 0.0f);
                node_attach_display(node, 0);
                draw_list_add_unique(node);
                mem_w8(node + NODE_MODE, 128);
                mem_w32(node + NODE_NEXT, 0);
            }
        }
        mem_w16(A_FX_BUILT, 0);
        return;
    }
    for (u32 i = 0; i < 4; i++) {
        const u32 node = panel(i);
        const u32 part = A_PANEL_PARTS + PART_SIZE * i;
        const u32 pos = A_PANEL_POS + 12 * i;
        node_sprite_init(node, part, 5, mem_f32(pos), mem_f32(pos + 4), mem_f32(pos + 8));
        node_setup_part(node, part, 0, mem_s16(A_PANEL_MESH + 2 * i), 0, 0, node + NODE_SIZE);
        const u16 pal = mem_u16(A_PANEL_TEX + 2 * i);
        texture_load_bind(part, (s16)(pal + 1), (s16)pal);
        if (i == 3)
            mem_wf32(mem_u32(node + NODE_REC) + REC_BIAS, 60.0f);
        else
            mem_wf32(mem_u32(node + NODE_REC) + REC_BIAS, 70.0f);
    }
    mem_w32(panel(3) + NODE_NEXT, 0);
    mem_w8(A_PANEL_STATE, 0);
    node_tree_update(A_PANELS);
    for (u32 g = 0; g < 2; g++) {
        for (u32 k = 0; k < 3; k++) {
            const u32 node = group_node(g, k);
            const u32 part = group_part(g, k);
            node_sprite_init(node, part, 0, 0.0f, 0.0f, 0.0f);
            node_setup_part(node, part, 0, mem_s16(A_GROUP_MESH + 6 * g + 2 * k), 0, 0, node + NODE_SIZE);
            const u16 pal = mem_u16(A_GROUP_TEX + 6 * g + 2 * k);
            texture_load_bind(part, (s16)(pal + 1), (s16)pal);
            mem_wf32(mem_u32(node + NODE_REC) + REC_BIAS, -10.0f);
        }
        mem_w32(group_node(g, 2) + NODE_NEXT, 0);
        node_tree_update(group_node(g, 0));
    }
    mem_w16(A_FX_BUILT, 1);
}

// N64 0x8001DF38: per-frame update of the announce table's four pieces (the panels) and the two ring steps (the
// groups), from ring_tick (0x8001BDDC). Nothing under the Survival rule or in a cage match. The panel state 0x8007D78C:
// - 1 (announce_table_break): the counter 0x8007D78D steps when the wait 0x8007D78F is 0 (the wait reloads to 2 if
//   0x8007D78E is set, so every third frame; else every frame), else the wait counts down. From counter 4 the panels
//   fold: panel 0 turns (0, 0, (n-3)*10) at its place, panel 1 ((n-3)*10, 0, 0), panel 2 (0, 0, (3-n)*10), each at its
//   own place; panel 3 (unrotated) sinks 15 per step below its place while n < 7. At 12: state 2, counter 0. Then as 0.
// - 0: the panels' mode = 5 if panel 0's record depth (+40) is less than the scenery node 0's, else 0.
// - 2: mode 5 for counter < 31, then blinking (odd counts hidden, 0x80); at 60 hidden and state 3; counter + 1.
// - 3: hidden (0x80). Any other value: mode 5.
// The four panels' mode bytes get the value, node_tree_update(panels). Each group: hidden if its first node is hidden,
// else mode 4 if that node's record depth is less than the scenery node 0's, else 0; all three nodes get it, then
// node_tree_update(group).
void crowd_fx_tick() {
    if ((g_match_rules & match_rules::Survival) != 0)
        return;
    if ((g_match_type & TYPE_CAGE) != 0)
        return;
    u8 mode = 5;
    const u8 st = mem_u8(A_PANEL_STATE);
    bool depth_pick = false;
    if (st == 1) {
        const u8 wait = mem_u8(A_PANEL_WAIT);
        if (wait != 0) {
            mem_w8(A_PANEL_WAIT, (u8)(wait - 1));
        } else {
            mem_w8(A_CROWD_PANEL_FRAME, (u8)(mem_u8(A_CROWD_PANEL_FRAME) + 1));
            if (mem_u8(A_PANEL_SLOW) != 0)
                mem_w8(A_PANEL_WAIT, 2);
        }
        for (u32 i = 0; i < 4; i++) {
            const u32 m = panel(i) + NODE_MTX;
            switch (i) {
            case 0: {
                const u32 n = mem_u8(A_CROWD_PANEL_FRAME);
                if (n < 4)
                    break;
                const f32 a = (f32)(s32)((n - 3) * 10);
                mtx_rotate_joint(m, 0.0f, 0.0f, a);
                mtx_set_translation(m, mem_f32(A_PANEL_POS + 0), mem_f32(A_PANEL_POS + 4), mem_f32(A_PANEL_POS + 8));
                break;
            }
            case 1: {
                const u32 n = mem_u8(A_CROWD_PANEL_FRAME);
                if (n < 4)
                    break;
                const f32 a = (f32)(s32)((n - 3) * 10);
                mtx_rotate_joint(m, a, 0.0f, 0.0f);
                mtx_set_translation(m, mem_f32(A_PANEL_POS + 12), mem_f32(A_PANEL_POS + 16), mem_f32(A_PANEL_POS + 20));
                break;
            }
            case 2: {
                const u32 n = mem_u8(A_CROWD_PANEL_FRAME);
                if (n < 4)
                    break;
                const f32 a = (f32)(s32)((3 - n) * 10);
                mtx_rotate_joint(m, 0.0f, 0.0f, a);
                mtx_set_translation(m, mem_f32(A_PANEL_POS + 24), mem_f32(A_PANEL_POS + 28), mem_f32(A_PANEL_POS + 32));
                break;
            }
            default: {  // 3
                const u32 n = mem_u8(A_CROWD_PANEL_FRAME);
                if (n >= 7)
                    break;
                const f32 y = mem_f32(A_PANEL_POS + 40) - (f32)(s32)(n * 15);  // sub.s in the jal's delay slot
                mtx_rotate_joint(m, 0.0f, 0.0f, 0.0f);
                mtx_set_translation(m, mem_f32(A_PANEL_POS + 36), y, mem_f32(A_PANEL_POS + 44));
                break;
            }
            }
        }
        if (mem_u8(A_CROWD_PANEL_FRAME) == 12) {
            mem_w8(A_PANEL_STATE, 2);
            mem_w8(A_CROWD_PANEL_FRAME, 0);
        }
        depth_pick = true;
    } else if (st == 0) {
        depth_pick = true;
    } else if (st == 2) {
        const u8 n = mem_u8(A_CROWD_PANEL_FRAME);
        if (n == 60) {
            mem_w8(A_PANEL_STATE, 3);
            mode = 128;
        } else if (n >= 31) {
            mode = (n & 1) ? 128 : 5;
        }
        mem_w8(A_CROWD_PANEL_FRAME, (u8)(mem_u8(A_CROWD_PANEL_FRAME) + 1));
    } else if (st == 3) {
        mode = 128;
    }
    if (depth_pick) {
        const f32 scenery = mem_f32(mem_u32(A_SCENERY_REC0) + REC_DEPTH);
        const f32 mine = mem_f32(mem_u32(panel(0) + NODE_REC) + REC_DEPTH);
        mode = (mine < scenery) ? 5 : 0;
    }
    for (u32 i = 0; i < 4; i++)
        mem_w8(panel(i) + NODE_MODE, mode);
    node_tree_update(A_PANELS);
    for (u32 g = 0; g < 2; g++) {
        u8 gm;
        if (mem_u8(group_node(g, 0) + NODE_MODE) & 0x80) {
            gm = 128;
        } else {
            const f32 scenery = mem_f32(mem_u32(A_SCENERY_REC0) + REC_DEPTH);
            const f32 mine = mem_f32(mem_u32(group_node(g, 0) + NODE_REC) + REC_DEPTH);
            gm = (mine < scenery) ? 4 : 0;
        }
        for (u32 k = 0; k < 3; k++)
            mem_w8(group_node(g, k) + NODE_MODE, gm);
        node_tree_update(group_node(g, 0));
    }
}

// N64 0x8001E3A8: frees the crowd-effect nodes when built (0x8007D79A): node_buffers_free on the four panels and their
// parts, then on the six group nodes and theirs; 0x8007D79A = 0.
void crowd_fx_free() {
    if (mem_u16(A_FX_BUILT) == 0)
        return;
    for (u32 i = 0; i < 4; i++)
        node_buffers_free(panel(i), A_PANEL_PARTS + PART_SIZE * i);
    for (u32 g = 0; g < 2; g++)
        for (u32 k = 0; k < 3; k++)
            node_buffers_free(group_node(g, k), group_part(g, k));
    mem_w16(A_FX_BUILT, 0);
}

// N64 0x8001E488: resets the crowd-effect nodes for a new scene (sub_8001C62C, before arena_scenery_load).
// Built (0x8007D79A): under the Survival rule or in a cage match hides the panels (+24 |= 0x80, node_tree_update) and
// each group (crowd_group_show, which sets the hide bit, then node_tree_update(group)); otherwise announce_table_reset
// (panels at their places and shown, state 0) and table_group_show on both groups (which clears the hide bit).
// Not built: loads the meshes and textures into the already-initialised nodes as crowd_fx_build does, without
// node_sprite_init: panels with record +36 = 70.0 (60.0 for panel 3), state 0, node_tree_update(panels); the groups
// with record +36 = 20.0 (crowd_fx_build writes -10.0); then 0x8007D79A = 1. It does not check the match rules here.
void crowd_fx_reset() {
    if (mem_u16(A_FX_BUILT) != 0) {
        if ((g_match_rules & match_rules::Survival) != 0 || (g_match_type & TYPE_CAGE) != 0) {
            for (u32 i = 0; i < 4; i++)
                mode_or(panel(i) + NODE_MODE, 0x80);
            node_tree_update(A_PANELS);
            for (u32 g = 0; g < 2; g++) {
                crowd_group_show((s32)g);
                node_tree_update(group_node(g, 0));
            }
        } else {
            announce_table_reset();
            for (u32 g = 0; g < 2; g++)
                table_group_show((s32)g);
        }
        return;
    }
    for (u32 i = 0; i < 4; i++) {
        const u32 node = panel(i);
        const u32 part = A_PANEL_PARTS + PART_SIZE * i;
        node_setup_part(node, part, 0, mem_s16(A_PANEL_MESH + 2 * i), 0, 0, node + NODE_SIZE);
        const u16 pal = mem_u16(A_PANEL_TEX + 2 * i);
        texture_load_bind(part, (s16)(pal + 1), (s16)pal);
        if (i == 3)
            mem_wf32(mem_u32(node + NODE_REC) + REC_BIAS, 60.0f);
        else
            mem_wf32(mem_u32(node + NODE_REC) + REC_BIAS, 70.0f);
    }
    mem_w32(panel(3) + NODE_NEXT, 0);
    mem_w8(A_PANEL_STATE, 0);
    node_tree_update(A_PANELS);
    for (u32 g = 0; g < 2; g++) {
        for (u32 k = 0; k < 3; k++) {
            const u32 node = group_node(g, k);
            const u32 part = group_part(g, k);
            node_setup_part(node, part, 0, mem_s16(A_GROUP_MESH + 6 * g + 2 * k), 0, 0, node + NODE_SIZE);
            const u16 pal = mem_u16(A_GROUP_TEX + 6 * g + 2 * k);
            texture_load_bind(part, (s16)(pal + 1), (s16)pal);
            mem_wf32(mem_u32(node + NODE_REC) + REC_BIAS, 20.0f);
        }
        mem_w32(group_node(g, 2) + NODE_NEXT, 0);
        node_tree_update(group_node(g, 0));
    }
    mem_w16(A_FX_BUILT, 1);
}

// N64 0x8001E7A4: shows (show != 0) or hides the ring-arena scenery by its nodes' hide bits (+24 bit 0x80).
// arena_build calls it with 0 for the non-ring arenas (>= 10, not 30); sub_8001B3E4 also calls it. Nothing calls
// node_tree_update here. Show: the first 0x8007D790 scenery nodes (0x800785B0) shown, then nodes 15 / 18 / 21 / 24
// hidden again while 0x8007AC04 is set; node 0x8007A290 shown while 0x8007A36C is set; in a cage match the seven
// nodes at 0x8007A3B0 and the node at 0x8007AB28 shown; nodes 1-7 of the eight at 0x80077ED0 (mode bytes from
// 0x80077FC4) and the scenery model node 0x8007B7BC shown; except under the Survival rule or in a cage match the four
// panels and six group nodes shown and the panel state 0. Hide: all 25 scenery nodes; 0x8007A290 while 0x8007A36C is
// set; the cage nodes unless 0x8007D79C is set; all eight 0x80077ED0 nodes; 0x8007B6E0 and 0x8007B7BC; the panels
// (state 3) and groups. Both end with ropes_set_visible(show).
void arena_scenery_show(s16 show) {
    if (show != 0) {
        for (s32 i = 0; i < mem_s32(A_SCENERY_COUNT); i++)
            mode_and(A_SCENERY_NODES + NODE_SIZE * (u32)i + NODE_MODE, 0x7F);
        if (mem_s32(A_SIDE_HIDE) != 0) {
            for (s32 i = 15; i < 25; i += 3)
                mode_or(A_SCENERY_NODES + NODE_SIZE * (u32)i + NODE_MODE, 0x80);
        }
        if (mem_s32(A_OPT_NODE_ON) != 0)
            mode_and(A_OPT_NODE + NODE_MODE, 0x7F);
        if ((g_match_type & TYPE_CAGE) != 0) {
            for (s32 i = 0; i < 7; i++)
                mode_and(A_CAGE_NODES + NODE_SIZE * (u32)i + NODE_MODE, 0x7F);
            mode_and(A_CAGE_NODE8 + NODE_MODE, 0x7F);
        }
        for (s32 i = 1; i < 8; i++)
            mode_and(A_EXTRA_NODES + NODE_SIZE * (u32)i + NODE_MODE, 0x7F);
        mode_and(A_SCENERY_MODEL + NODE_MODE, 0x7F);
        if ((g_match_rules & match_rules::Survival) == 0 && (g_match_type & TYPE_CAGE) == 0) {
            for (s32 i = 0; i < 4; i++)
                mode_and(panel((u32)i) + NODE_MODE, 0x7F);
            mem_w8(A_PANEL_STATE, 0);
            for (s32 g = 0; g < 2; g++)
                for (s32 k = 0; k < 3; k++)
                    mode_and(group_node((u32)g, (u32)k) + NODE_MODE, 0x7F);
        }
    } else {
        for (s32 i = 0; i < 25; i++)
            mode_or(A_SCENERY_NODES + NODE_SIZE * (u32)i + NODE_MODE, 0x80);
        if (mem_s32(A_OPT_NODE_ON) != 0)
            mode_or(A_OPT_NODE + NODE_MODE, 0x80);
        if (mem_s32(A_CAGE_BUILT) == 0) {
            for (s32 i = 0; i < 7; i++)
                mode_or(A_CAGE_NODES + NODE_SIZE * (u32)i + NODE_MODE, 0x80);
            mode_or(A_CAGE_NODE8 + NODE_MODE, 0x80);
        }
        for (s32 i = 0; i < 8; i++)
            mode_or(A_EXTRA_NODES + NODE_SIZE * (u32)i + NODE_MODE, 0x80);
        for (s32 i = 0; i < 2; i++)  // 0x8007B6E0 and 0x8007B7BC
            mode_or(A_SCENERY_PARENT + NODE_SIZE * (u32)i + NODE_MODE, 0x80);
        for (s32 i = 0; i < 4; i++)
            mode_or(panel((u32)i) + NODE_MODE, 0x80);
        mem_w8(A_PANEL_STATE, 3);
        for (s32 g = 0; g < 2; g++)
            for (s32 k = 0; k < 3; k++)
                mode_or(group_node((u32)g, (u32)k) + NODE_MODE, 0x80);
    }
    ropes_set_visible(show);
}

// N64 0x8001EB04: 1 while the ring-arena scenery is shown (scenery node 0's hide bit, 0x800785C8, clear), else 0.
// arena_tick, point_in_ring_area and objects_draw test its low 16 bits.
s32 arena_scenery_shown() {
    return (s32)((mem_u8(A_SCENERY_NODES + NODE_MODE) >> 7) ^ 1);
}

// N64 0x8001EB18: builds the twelve flare sprites (from sub_8001B548; sub_8001ED20 places them, sub_8001EF40 frees
// them; "flare" is a guess from sub_8001ED20's camera-angle fade). 0x80077EC0 = 1; for each sprite i: node_sprite_init
// kind 5 at the origin, mesh file 1959 + i (no chain), texture palette 0x80050860[i] + 1 / palette; the part's +24
// display list overwritten with SETOTHERMODE_L render mode 0x00504240, SETOTHERMODE_H cycle type 1-cycle, and a
// G_DL call to 0x80050878 (push; that list ends with ENDDL); the record's +0 = 0 and +36 = -3000.0; 0x80077E90[i] = the first vertex's y; every
// vertex's y set to its z and its z to 0 (the mesh flattened into the x-y plane); hidden (+24 = 0x80). Then each
// record's +12 / +16 / +20 = 0 and node_tree_update(0x800771D0).
void flare_sprites_build() {
    mem_w32(A_FLARE_BUILT, 1);
    for (u32 i = 0; i < 12; i++) {
        const u32 node = A_FLARE_SPRITES + NODE_SIZE * i;
        const u32 part = A_FLARE_PARTS + PART_SIZE * i;
        node_sprite_init(node, part, 5, 0.0f, 0.0f, 0.0f);
        node_setup_part(node, part, 0, (s16)(0x7A7 + i), 0, 0, 0);
        const u16 pal = mem_u16(A_FLARE_TEX + 2 * i);
        texture_load_bind(part, (s16)(pal + 1), (s16)pal);
        const u32 dl = mem_u32(part + PART_DL);
        mem_w32(dl + 0, 0xE200001C);   // G_SETOTHERMODE_L: render mode (shift 3, 29 bits)
        mem_w32(dl + 4, 0x00504240);
        mem_w32(dl + 8, 0xE3000A01);   // G_SETOTHERMODE_H: cycle type (shift 20, 2 bits) = 1-cycle
        mem_w32(dl + 12, 0);
        mem_w32(dl + 16, 0xDE000000);  // G_DL (push: call 0x80050878, which ends with ENDDL)
        mem_w32(dl + 20, A_FLARE_DL - 0x80000000u);  // G_DL operand: physical address of 0x80050878
        mem_w32(mem_u32(node + NODE_REC) + 0, 0);
        mem_wf32(mem_u32(node + NODE_REC) + REC_BIAS, -3000.0f);  // lui 0xC53B / ori 0x8000
        u32 v = mem_u32(part + PART_VERTS);
        mem_wf32(A_FLARE_Y + 4 * i, (f32)(s32)mem_s16(v + 2));
        if (mem_s8(part + PART_COUNT) != 0) {
            for (u32 j = 0; j < (u32)(s32)mem_s8(part + PART_COUNT); j++) {
                const u16 z = mem_u16(v + 4);
                mem_w16(v + 4, 0);
                mem_w16(v + 2, z);
                v += 16;
            }
        }
        mem_w8(node + NODE_MODE, 128);
    }
    for (u32 i = 0; i < 12; i++) {
        const u32 rec = mem_u32(A_FLARE_SPRITES + NODE_SIZE * i + NODE_REC);
        mem_w32(rec + 12, 0);
        mem_w32(rec + 16, 0);
        mem_w32(rec + 20, 0);
    }
    node_tree_update(A_FLARE_SPRITES);
}

}  // namespace nm
