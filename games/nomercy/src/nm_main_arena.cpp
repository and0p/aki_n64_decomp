// Main segment 0x8001B320-0x8001C62C: the arena dispatch (arena_tick / arena_free per frame and at teardown,
// arena_select between the ring set and the backstage areas) and the ring set itself: building its render nodes
// (ring_build), the per-frame ring bounce, part draw kinds and cage fade / shake (ring_tick), and freeing it
// (ring_free).
#include "nm_funcs.h"
#include "nm_main_arena.h"
#include "nm_libultra.h"
#include "nm_main_arena_fx.h"
#include "nm_main_backstage.h"
#include "nm_main_boot.h"
#include "nm_main_cam_material.h"
#include "nm_main_mesh_tex.h"
#include "nm_main_model_tex.h"
#include "nm_main_props.h"
#include "nm_main_ring.h"
#include "nm_main_ropes.h"
#include "nm_main_scenery.h"
#include "nm_main_texdl.h"
#include "nm_main_textures.h"

namespace nm {

namespace {

enum : u32 {
    // Ring set: 25 render nodes of 220 bytes (14 in arena 30) and their 52-byte part records.
    A_RING_NODES = 0x800785B0,     // node 0 the ring (bound to A_RING_OBJ), 1 (A_RING8_OBJ), 2 (A_RING2_OBJ), 3-12
                                   // the ten single parts, then 4 sides x 3 parts (14 nodes in arena 30: 0, 1, 12)
    A_RING_PARTS = 0x80079B30,     // the matching part records (stride 52)
    A_RING_DL = 0x8007A044,        // u32: scenery_object display list of A_RING_OBJ
    A_RING_OBJ = 0x8007A048,       // 1 part (file 0x56C in a cage match, else 0x55D; palette 0x805)
    A_RING8_DL = 0x8007A07C,       // u32: display list of A_RING8_OBJ
    A_RING8_OBJ = 0x8007A080,      // 8 parts (files 0x800507C4 cage / 0x800507B4 not), palettes 0x800507D4[arena]
    A_RING2_DL = 0x8007A220,       // u32: display list of A_RING2_OBJ
    A_RING2_OBJ = 0x8007A228,      // 2 parts (files 0x56A 0x56B in a cage match, else 0x55B 0x55C; palettes 0x801 0x803)
    A_PRIZE_NODE = 0x8007A290,     // the ladder match's prize node (g_match_type 0x100000)
    A_PRIZE_DL = 0x8007A36C,       // u32: its display list (0 when there is none)
    A_PRIZE_OBJ = 0x8007A370,      // 1 part: file 0x558, palette 0x7FF
    A_CAGE_NODES = 0x8007A3B0,     // 7 cage-wall nodes of 220
    A_CAGE_PARTS = 0x8007A9B8,     // their 7 part records
    A_CAGE_NODE = 0x8007AB28,      // the node bound to the cage object
    A_CAGE_DL = 0x8007AC04,        // u32: the cage object's display list; nonzero = a cage is built
    A_CAGE_OBJ = 0x8007AC08,       // 1 part: file 0x4EE, palette 0x7F5
    // Ring bounce: the ring node's y translation springs toward a target that flips and decays.
    A_BOUNCE_TARGET = 0x8007D780,  // f32
    A_BOUNCE_Y = 0x8007D784,       // f32: ring node 0's y translation
    A_BOUNCE_STEP = 0x8007D788,    // f32: added to A_BOUNCE_Y per frame
    A_RING_NODE_N = 0x8007D790,    // u32: ring nodes built (25, or 14 in arena 30); ring_free frees this many
    A_CAGE_SHAKE = 0x8007D794,     // s16: frames of cage shake left
    A_RING_BUILT = 0x8007D796,     // s8: the ring set is built
    A_AREA_BUILT = 0x8007D797,     // s8: a backstage area is built
    A_RING_ARENA = 0x8007D798,     // s16: the arena the ring set was built for (30: the reduced set)
    A_CAGE_LATCH = 0x8007D79C,     // u32: set in context 1 once cage_wall_climber_near returns 2 (cleared by ring_build)
    A_RING_FRAMES = 0x8007D7A0,    // u32: ring_tick calls since ring_build
    A_CAGE_ALPHA = 0x8005089C,     // u8: the cage alpha last given to mesh_vtx_tiers
    A_CAGE_SHAKE_Y = 0x8005089D,   // s8: the shake last given to mesh_vtx_tiers
    A_CONTEXT = 0x80097FD8,        // u8: the game's context; 1 in a match, 3 in ovl_b (story, entrances)
    A_CARRY_SLOT = 0x8009FDE0,     // u16: 1 + the slot drawn with the height offset A_CARRY_Y, 0 none
    A_CARRY_Y = 0x800A9352,        // s16: that slot's height offset (model_animate)
    A_AREA_VECS = 0x80050690,      // 16 bytes per backstage area (id - 10): four floats (x, y, z, w)
    // ring_build's tables (s16 file ids / u16 palette or texture ids), read from ROM data.
    T_RING_FILES_CAGE = 0x80050044,   // 0x56C
    T_RING_FILES = 0x80050040,        // 0x55D
    T_RING_PALS = 0x80050048,         // 0x805
    T_RING2_FILES_CAGE = 0x80050068,  // 0x56A 0x56B
    T_RING2_FILES = 0x80050064,       // 0x55B 0x55C
    T_RING2_PALS = 0x8005006C,        // 0x801 0x803
    T_PART_FILES = 0x80050070,        // 10 x s16: 0x54E-0x557
    T_PART_TEX = 0x80050084,          // 10 x u16: all 0x7FD
    T_PRIZE_FILES = 0x80050098,       // 0x558
    T_PRIZE_PALS = 0x8005009C,        // 0x7FF
    T_SIDE_FILES = 0x800500A0,        // 3 x s16: 0x54B 0x54C 0x54D
    T_SIDE_FILES_CAGE = 0x800500A8,   // 3 x s16: 0x569 0x54C 0x54D
    T_SIDE_TEX = 0x800500B0,          // 3 x u16: 0x7F7 0x7F9 0x7FB
    T_CAGE_FILES = 0x80050338,        // 7 x s16: 0x4EF-0x4F5
    T_CAGE_TEX = 0x8005034C,          // 7 x u16: all 0x7F5
    T_CAGE_OBJ_FILES = 0x80050348,    // 0x4EE
    T_CAGE_OBJ_PALS = 0x8005035C,     // 0x7F5
    T_RING8_FILES_CAGE = 0x800507C4,  // 8 x s16: 0x571-0x574, 0x56F 0x570, 0x56D 0x56E
    T_RING8_FILES = 0x800507B4,       // 8 x s16: 0x565-0x568, 0x563 0x564, 0x561 0x562
    T_RING8_PALS = 0x800507D4,        // u32 per arena (arena 30 reads entry 1): 0x80050360, 0x800503B4, ...
    A_U32_TO_F64 = 0x80055D20,        // f64 4294967296.0
    A_DEG90 = 0x80055D28,             // f64 90.0
    A_EPS = 0x80055D30,               // f64 0.1
    A_BOUNCE_DECAY = 0x80055D38,      // f64 0.3
    A_ARENA_SIXTH = 0x80055D40,             // f64 1/6
    A_NEAR = 0x80055D48,              // f64 400.0
    A_ONE = 0x80055D50,               // f64 1.0
};

constexpr u32 NODE_SIZE = 220;
constexpr u32 PART_SIZE = 52;
// Node offsets: +8 the next node in the chain (node_tree_update), +20 the display record (+0 a word, +32 / +36
// f32s: +36 is set per part here, a guess: a depth bias), +24 the kind byte (0x80 = hidden), +28 the local matrix.
enum : u32 { NODE_NEXT = 8, NODE_REC = 20, NODE_KIND = 24, NODE_MTX = 28 };

inline u32 ring_node(u32 i) { return A_RING_NODES + NODE_SIZE * i; }

inline void ram_mtx_load(u32 addr, f32 *m) {
    for (u32 i = 0; i < 16; i++)
        m[i] = mem_f32(addr + 4 * i);
}

inline void ram_mtx_store(u32 addr, const f32 *m) {
    for (u32 i = 0; i < 16; i++)
        mem_wf32(addr + 4 * i, m[i]);
}

// rec(node) +36 = v.
inline void node_rec_f36(u32 node, f32 v) { mem_wf32(mem_u32(node + NODE_REC) + 36, v); }

}  // namespace

// N64 0x8001B320: the arena's per-frame update (match_draw when not paused; ovl_a's ovla_frame_draw).
// In a ring (arena id under 10, or 30): ropes_tick then ring_tick.
// In a backstage area: arena_props_animate, except in context 3 (story, entrances) while ring node 0 is
// shown (arena_scenery_shown), when the ring path runs instead.
void arena_tick() {
    const s32 id = mem_s16(A_ARENA_ID);
    const bool backstage = id >= arena_id::FirstBackstage && id != arena_id::ReducedRing;
    if (backstage) {
        if (mem_u8(A_CONTEXT) != 3 || (u16)arena_scenery_shown() == 0) {
            arena_props_animate();
            return;
        }
    }
    ropes_tick();
    ring_tick();
}

// N64 0x8001B39C: frees the arena (from match_free, at the match's end or an area change, and ovl_a's
// ovla_scene_free): the ring set (ring_free) when built (0x8007D796), the backstage area (arena_scene_free) when built
// (0x8007D797), then ropes_free. The built flags are not cleared here.
void arena_free() {
    if (mem_s8(A_RING_BUILT) != 0)
        ring_free();
    if (mem_s8(A_AREA_BUILT) != 0)
        arena_scene_free();
    ropes_free();
}

// N64 0x8001B3E4: switches the arena to `id`.
// - id 10 and up (a backstage area; also 30): arena_scenery_show(0), a stack copy of the area's four floats
//   (0x80050690 + 16 x (id - 10)), the arena id = id; then arena_ring_load(id - 10, 1.0, copy), or, coming from a ring
//   with no area built yet, sets the area-built flag and builds it with backstage_build(id - 10, 1.0, copy).
// - id under 10 (a ring): ropes_set_visible(1); from a ring, ring_arena_switch(id). From a backstage area,
//   arena_ring_show(0), then ring_arena_switch(id) when the ring set is already built, else sets the flag and
//   ring_build(id).
void arena_select(s16 id) {
    if (id >= arena_id::FirstBackstage) {
        arena_scenery_show(0);
        const s16 area = (s16)(id - 10);
        const u32 src = A_AREA_VECS + ((u32)(s32)area << 4);
        f32 v[4];
        v[0] = mem_f32(src + 0);
        v[1] = mem_f32(src + 4);
        v[2] = mem_f32(src + 8);
        v[3] = mem_f32(src + 12);
        if (mem_s16(A_ARENA_ID) < arena_id::FirstBackstage) {
            const s8 built = mem_s8(A_AREA_BUILT);
            mem_w16(A_ARENA_ID, (u16)id);
            if (built != 0) {
                arena_ring_load(area, 1.0f, v);
            } else {
                mem_w8(A_AREA_BUILT, 1);
                backstage_build(area, 1.0f, v);
            }
        } else {
            mem_w16(A_ARENA_ID, (u16)id);
            arena_ring_load(area, 1.0f, v);
        }
        return;
    }
    ropes_set_visible(1);
    if (mem_s16(A_ARENA_ID) < arena_id::FirstBackstage) {
        ring_arena_switch(id);
        return;
    }
    arena_ring_show(0);
    if (mem_s8(A_RING_BUILT) != 0) {
        ring_arena_switch(id);
        return;
    }
    mem_w8(A_RING_BUILT, 1);
    ring_build(id);
}

// N64 0x8001B548: builds the ring set for `arena` (30: a reduced set; its palette entry is 1). Sets the arena id
// (0x800A8968) and 0x8007D798, clears the carry slot / height (0x8009FDE0 / 0x800A9352) and the cage shake.
// Scenery objects (scenery_object): the ring (1 part), an 8-part object with the arena's palettes
// (0x800507D4[arena]) and a 2-part object (not in arena 30 outside a cage), the cage files in a cage match
// (g_match_type 0x10000), which also loads the cage object (0x8007AC08, scenery_modes_dl, mesh_vtx_tiers alpha 255).
// Render nodes from 0x800785B0 chained through +8 (last +8 = 0), part records from 0x80079B30:
//   node 0 kind 6 the ring object (rec +36 = 0); node 1 kind 6 the 8-part object (+36 = 150);
//   not arena 30: node 2 kind 0 the 2-part object (+36 = 400), nodes 3-12 kind 0 single parts 0x54E-0x557
//   (texture 0x7FD, +36 = 0);
//   then 4 sides x 3 parts kind 3 (files 0x800500A0, or 0x800500A8 in a cage; textures 0x800500B0), each side's
//   matrix turned (90 x side) degrees about y; in a cage the side's third part is hidden (+24 |= 0x80).
// node_tree_update over the chain. Ladder match (0x100000): the prize object on node 0x8007A290 (+36 = 0, shown),
// else that node hidden. Not arena 30: the 7 cage-wall nodes (0x8007A3B0; kinds 5, 5, 5, 3, 3, 3, 3, files
// 0x4EF-0x4F5, +36 = 200) when the cage is loaded, else 7 empty hidden kind-4 nodes; the cage node 0x8007AB28 bound
// to the cage object (kind 4) or hidden; clears 0x8007D79C; backdrop_build, arena_prop_build, crowd_fx_build and,
// except in context 3 (story, entrances), flare_sprites_build. Finally zeroes the ring bounce, the node count
// 0x8007D790 = 25 (14 in arena 30) and the frame counter 0x8007D7A0.
void ring_build(s16 arena) {
    u32 node = A_RING_NODES;  // s1
    u32 part = A_RING_PARTS;  // s2
    s16 tab = arena;          // s0: the palette-table index
    mem_w16(A_ARENA_ID, (u16)arena);
    mem_w16(A_RING_ARENA, (u16)arena);
    mem_w16(A_CARRY_SLOT, 0);
    mem_w16(A_CARRY_Y, 0);
    mem_w16(A_CAGE_SHAKE, 0);
    if (arena == arena_id::ReducedRing)
        tab = 1;
    const u32 pal_slot = T_RING8_PALS + ((u32)(s32)tab << 2);

    if (g_match_type & match_type::Cage) {  // cage match
        mem_w32(A_RING_DL, scenery_object(A_RING_OBJ, T_RING_FILES_CAGE, T_RING_PALS, 1));
        mem_w32(A_RING8_DL, scenery_object(A_RING8_OBJ, T_RING8_FILES_CAGE, mem_u32(pal_slot), 8));
        mem_w32(A_RING2_DL, scenery_object(A_RING2_OBJ, T_RING2_FILES_CAGE, T_RING2_PALS, 2));
        const u32 cage = scenery_object(A_CAGE_OBJ, T_CAGE_OBJ_FILES, T_CAGE_OBJ_PALS, 1);
        mem_w32(A_CAGE_DL, cage);
        scenery_modes_dl(cage);
        mesh_vtx_tiers(A_CAGE_OBJ, 255, 0);
    } else {
        mem_w32(A_RING_DL, scenery_object(A_RING_OBJ, T_RING_FILES, T_RING_PALS, 1));
        mem_w32(A_RING8_DL, scenery_object(A_RING8_OBJ, T_RING8_FILES, mem_u32(pal_slot), 8));
        if (mem_s16(A_RING_ARENA) != arena_id::ReducedRing)
            mem_w32(A_RING2_DL, scenery_object(A_RING2_OBJ, T_RING2_FILES, T_RING2_PALS, 2));
        mem_w32(A_CAGE_DL, 0);
    }

    // Node 0: the ring object.
    node_sprite_init(node, part, 6, 0.0f, 0.0f, 0.0f);
    part += PART_SIZE;
    node_bind_model(node, A_RING_OBJ, mem_u32(A_RING_DL), 0);
    draw_list_add_unique(node);
    node_rec_f36(node, 0.0f);
    mem_w32(node + NODE_NEXT, node + NODE_SIZE);
    node += NODE_SIZE;

    // Node 1: the 8-part object.
    node_sprite_init(node, part, 6, 0.0f, 0.0f, 0.0f);
    node_bind_model(node, A_RING8_OBJ, mem_u32(A_RING8_DL), 0);
    draw_list_add_unique(node);
    node_rec_f36(node, 150.0f);
    mem_w32(node + NODE_NEXT, node + NODE_SIZE);
    node += NODE_SIZE;
    part += PART_SIZE;

    if (mem_s16(A_RING_ARENA) != arena_id::ReducedRing) {
        // Node 2: the 2-part object.
        node_sprite_init(node, part, 0, 0.0f, 0.0f, 0.0f);
        part += PART_SIZE;
        node_bind_model(node, A_RING2_OBJ, mem_u32(A_RING2_DL), 0);
        draw_list_add_unique(node);
        node_rec_f36(node, 400.0f);
        mem_w32(node + NODE_NEXT, node + NODE_SIZE);
        node += NODE_SIZE;
        // Nodes 3-12: single parts, each chained to the next by node_setup_part's w2.
        u32 files = T_PART_FILES;  // s4
        u32 tex = T_PART_TEX;      // s5
        for (u32 i = 0; i < 10; i++) {
            node_sprite_init(node, part, 0, 0.0f, 0.0f, 0.0f);
            const u32 next = node + NODE_SIZE;
            node_setup_part(node, part, 0, mem_s16(files), 0, 0, next);
            files += 2;
            const u16 t = mem_u16(tex);
            tex += 2;
            texture_load_bind(part, (s16)(t + 1), (s16)t);
            node_rec_f36(node, 0.0f);
            part += PART_SIZE;
            node = next;
        }
    }

    // 4 sides x 3 parts, each side turned 90 degrees about y from the last.
    for (u32 side = 0; side < 4; side++) {
        f32 rot[16];
        // cvt.d.w with the unsigned fix-up (0x80055D20), times 90.0 (double), to single.
        f64 d = (f64)(s32)side;
        if ((s32)side < 0)
            d = d + mem_f64(A_U32_TO_F64);
        mtx_rotate_y(rot, (f32)(d * mem_f64(A_DEG90)));
        u32 tex = T_SIDE_TEX;              // fp
        u32 files = T_SIDE_FILES;          // s7
        u32 files_cage = T_SIDE_FILES_CAGE;  // s6
        for (u32 k = 0; k < 3; k++) {
            const u32 next = node + NODE_SIZE;
            node_sprite_init(node, part, 3, 0.0f, 0.0f, 0.0f);
            const s16 file = (g_match_type & match_type::Cage) ? mem_s16(files_cage) : mem_s16(files);
            node_setup_part(node, part, 0, file, 0, 0, next);
            const u16 t = mem_u16(tex);
            texture_load_bind(part, (s16)(t + 1), (s16)t);
            f32 m[16];
            ram_mtx_load(node + NODE_MTX, m);
            mtx_mul_obj(rot, m, m);
            ram_mtx_store(node + NODE_MTX, m);
            tex += 2;
            // lhu of g_match_type's upper half, bit 0: the cage bit 0x10000.
            if ((g_match_type & match_type::Cage) && k == 2)
                mem_w8(node + NODE_KIND, mem_u8(node + NODE_KIND) | 0x80);
            files += 2;
            files_cage += 2;
            node += NODE_SIZE;
            part += PART_SIZE;
        }
    }
    // The last node ends the chain (stored before the call, in its delay slot).
    mem_w32(node - NODE_SIZE + NODE_NEXT, 0);
    node_tree_update(A_RING_NODES);

    // The ladder match's prize.
    node_init(A_PRIZE_NODE, 0, 0.0f, 0.0f, 0.0f);
    u8 prize_kind;
    if (g_match_type & match_type::Ladder) {
        const u32 dl = scenery_object(A_PRIZE_OBJ, T_PRIZE_FILES, T_PRIZE_PALS, 1);
        mem_w32(A_PRIZE_DL, dl);
        node_bind_model(A_PRIZE_NODE, A_PRIZE_OBJ, dl, 0);
        draw_list_add_unique(A_PRIZE_NODE);
        node_rec_f36(A_PRIZE_NODE, 0.0f);
        mem_w32(A_PRIZE_NODE + NODE_NEXT, 0);
        prize_kind = mem_u8(A_PRIZE_NODE + NODE_KIND) & 0x7F;
    } else {
        prize_kind = 128;
        mem_w32(A_PRIZE_DL, 0);
        mem_w32(A_PRIZE_NODE + NODE_NEXT, 0);
    }
    mem_w8(A_PRIZE_NODE + NODE_KIND, prize_kind);
    node_tree_update(A_PRIZE_NODE);

    if (mem_s16(A_RING_ARENA) != arena_id::ReducedRing) {
        // The 7 cage-wall nodes.
        node = A_CAGE_NODES;
        part = A_CAGE_PARTS;
        if (mem_u32(A_CAGE_DL) != 0) {
            u32 files = T_CAGE_FILES;  // s4
            u32 tex = T_CAGE_TEX;      // s5
            for (u32 i = 0; i < 7; i++) {
                const s8 kind = i < 3 ? 5 : 3;
                node_sprite_init(node, part, kind, 0.0f, 0.0f, 0.0f);
                const u32 next = node + NODE_SIZE;
                node_setup_part(node, part, 0, mem_s16(files), 0, 0, next);
                files += 2;
                const u16 t = mem_u16(tex);
                tex += 2;
                texture_load_bind(part, (s16)(t + 1), (s16)t);
                node_rec_f36(node, 200.0f);
                part += PART_SIZE;
                node = next;
            }
            mem_w32(node - NODE_SIZE + NODE_NEXT, 0);
        } else {
            // No cage: 7 empty hidden nodes, unchained.
            for (u32 i = 0; i < 7; i++) {
                node_sprite_init(node, part, 4, 0.0f, 0.0f, 0.0f);
                part += PART_SIZE;
                node_attach_display(node, 0);
                draw_list_add_unique(node);
                mem_w8(node + NODE_KIND, 128);
                mem_w32(node + NODE_NEXT, 0);
                node += NODE_SIZE;
            }
        }
        node_tree_update(A_CAGE_NODES);

        // The node carrying the cage object.
        node_init(A_CAGE_NODE, 0, 0.0f, 0.0f, 0.0f);
        const u32 cage = mem_u32(A_CAGE_DL);
        if (cage != 0) {
            node_bind_model(A_CAGE_NODE, A_CAGE_OBJ, cage, 0);
            const u32 rec = mem_u32(A_CAGE_NODE + NODE_REC);
            mem_w8(A_CAGE_NODE + NODE_KIND, 4);
            mem_wf32(rec + 36, 0.0f);
            draw_list_add_unique(A_CAGE_NODE);
        } else {
            mem_w32(A_CAGE_NODE + NODE_NEXT, 0);
            mem_w8(A_CAGE_NODE + NODE_KIND, mem_u8(A_CAGE_NODE + NODE_KIND) | 0x80);
        }
        node_tree_update(A_CAGE_NODE);
        mem_w32(A_CAGE_LATCH, 0);
    }

    mem_w32(A_BOUNCE_TARGET, 0);
    mem_w32(A_BOUNCE_Y, 0);
    mem_w32(A_BOUNCE_STEP, 0);
    u32 count = 14;
    if (mem_s16(A_RING_ARENA) != arena_id::ReducedRing) {
        backdrop_build();
        arena_prop_build();
        crowd_fx_build();
        if (mem_u8(A_CONTEXT) != 3)
            flare_sprites_build();
        count = 25;
    }
    mem_w32(A_RING_NODE_N, count);
    mem_w32(A_RING_FRAMES, 0);
}

// N64 0x8001BDDC: the ring set's per-frame update (arena_tick).
// 1. Ring bounce (0x8007D780 target, 0x8007D784 y, 0x8007D788 step): while |target - y| > 0.1, y += step; when it
//    arrives, target = -(target x 0.3); once |target| < 0.1 all three are zeroed, else step = (target - y) / 6.
//    Ring node 0's translation = (0, y, 0) and node_tree_update over the ring chain.
// 2. Not arena 30, and node 3 shown: each single-part node 3-12 whose display record +32 is more than 400 below
//    node 0's (a guess: nearer the camera) gets kind 5, record +36 = 500 and record +0 = 0; the others kind 0,
//    +36 = 25000 and +0 = 1. In a ladder match in context 3 (story, entrances) the prize node is hidden.
// 3. With a cage built (0x8007AC04): the cage's fade. Outside context 1 (outside a match), the cage is drawn
//    (alpha 255) unless the camera eye is within 600 (x / z) of the centre. In context 1 (a match): once
//    cage_wall_climber_near returns 2 the latch 0x8007D79C is set; with the latch or a wrestler on the wall, the fade =
//    (the highest joint-0 point y, at least 0, - 100) / 300 clamped to 0..1, alpha = fade x 255 (255 with the latch),
//    else hidden. Cage shake (0x8007D794 frames): the 7 wall nodes are moved to y = -2 / +2 alternating (bit 1 of the
//    counter), the counter drops, and the carry slot 0x8009FDE0 = the wrestlers on the wall (slots_on_cage_wall; 1 or 2
//    when slot 0 / 1 is among them) with the same height offset in 0x800A9352. A fade of 0 hides the cage node and
//    clears the last alpha; otherwise, when the alpha or shake changed, the node is shown and mesh_vtx_tiers(cage,
//    alpha, previous shake), the alpha rising at most 8 per frame outside context 3.
// 4. Not arena 30: node_tree_update over the cage walls and node (cage match) and the prize (ladder match); then
//    backdrop_animate, arena_prop_update, crowd_fx_tick, and outside context 3 glare_update. The frame counter
//    0x8007D7A0 counts up.
void ring_tick() {
    u32 alpha = 255;  // s4
    const f64 eps = mem_f64(A_EPS);
    {
        const f32 target = mem_f32(A_BOUNCE_TARGET);
        const f32 y = mem_f32(A_BOUNCE_Y);
        if (eps < (f64)absf_b(target - y)) {
            mem_wf32(A_BOUNCE_Y, mem_f32(A_BOUNCE_Y) + mem_f32(A_BOUNCE_STEP));
        } else {
            const f32 t = (f32)(-((f64)mem_f32(A_BOUNCE_TARGET) * mem_f64(A_BOUNCE_DECAY)));
            mem_wf32(A_BOUNCE_TARGET, t);
            if ((f64)absf_b(t) < eps) {
                mem_w32(A_BOUNCE_TARGET, 0);
                mem_w32(A_BOUNCE_Y, 0);
                mem_w32(A_BOUNCE_STEP, 0);
            } else {
                const f32 diff = mem_f32(A_BOUNCE_TARGET) - mem_f32(A_BOUNCE_Y);
                mem_wf32(A_BOUNCE_STEP, (f32)((f64)diff * mem_f64(A_ARENA_SIXTH)));
            }
        }
    }

    if (mem_s16(A_RING_ARENA) != arena_id::ReducedRing && (mem_u8(ring_node(3) + NODE_KIND) & 0x80) == 0) {
        const f64 near_d = mem_f64(A_NEAR);
        for (u32 i = 0; (i & 0xFFFF) < 10; i++) {
            const f32 ref = mem_f32(mem_u32(ring_node(0) + NODE_REC) + 32);
            const u32 n = ring_node((i & 0xFFFF) + 3);
            const u32 rec = mem_u32(n + NODE_REC);
            const f32 z = mem_f32(rec + 32);
            if ((f64)z < (f64)ref - near_d) {
                mem_w8(n + NODE_KIND, 5);
                mem_wf32(rec + 36, 500.0f);
                mem_w32(mem_u32(n + NODE_REC) + 0, 0);
            } else {
                mem_w8(n + NODE_KIND, 0);
                mem_wf32(rec + 36, 25000.0f);  // 0x46C35000
                mem_w32(mem_u32(n + NODE_REC) + 0, 1);
            }
        }
        if ((g_match_type & match_type::Ladder) && mem_u8(A_CONTEXT) == 3)
            mem_w8(A_PRIZE_NODE + NODE_KIND, mem_u8(A_PRIZE_NODE + NODE_KIND) | 0x80);
    }

    mtx_set_translation(ring_node(0) + NODE_MTX, 0.0f, mem_f32(A_BOUNCE_Y), 0.0f);
    node_tree_update(A_RING_NODES);

    if (mem_u32(A_CAGE_DL) != 0) {
        f32 sp16, sp20, sp24;  // the eye (x, y, z); sp20 then holds the distance, then the fade
        camera_eye_get(&sp16, &sp20, &sp24);
        const f32 dist = sqrtf_n64(sp16 * sp16 + sp24 * sp24);
        const u8 ctx = mem_u8(A_CONTEXT);
        sp20 = dist;
        if (ctx == 1) {
            const s32 pos = cage_wall_climber_near();
            if (pos == 2)
                mem_w32(A_CAGE_LATCH, ctx);  // 1
            if (mem_u32(A_CAGE_LATCH) != 0 || pos != 0) {
                sp16 = 0.0f;
                for (u32 i = 0; (i & 0xFFFF) < 4; i++) {
                    const f32 h = g_models[i & 0xFFFF].joint[0].pt_a_world.y;  // 0x800A1204 + 2852 x i
                    sp24 = h;
                    if (sp16 < h)
                        sp16 = h;
                }
                const f32 above = sp16 - 100.0f;
                const f32 fade = above * 0.0033333334f;  // 0x3B5A740E (1/300)
                sp16 = above;
                sp20 = fade;
                if ((f64)fade < 0.0)
                    sp20 = 0.0f;
                else if (mem_f64(A_ONE) < (f64)fade)
                    sp20 = 1.0f;
                if (mem_u32(A_CAGE_LATCH) == 0) {
                    // trunc.w.s with the unsigned fix-up at 2^31.
                    const f32 a = sp20 * 255.0f;
                    if (2147483648.0f <= a)
                        alpha = (u32)(s32)(a - 2147483648.0f) | 0x80000000u;
                    else
                        alpha = (u32)(s32)a;
                }
            } else {
                sp20 = 0.0f;
            }
        } else if (dist < 600.0f) {
            sp20 = 0.0f;  // the camera is inside the cage
        }

        // Cage shake: the wall nodes at y -2 / +2 by bit 1 of the remaining frames.
        s32 shake = 0;  // s3
        mem_w16(A_CARRY_Y, 0);
        const s16 frames = mem_s16(A_CAGE_SHAKE);
        if (frames != 0) {
            shake = ((frames & 2) << 1) - 2;
            const s8 sy = (s8)shake;
            u32 n = A_CAGE_NODES;
            for (u32 i = 0; (i & 0xFFFF) < 7; i++) {
                mtx_set_translation(n + NODE_MTX, 0.0f, (f32)sy, 0.0f);
                n += NODE_SIZE;
            }
            mem_w16(A_CAGE_SHAKE, (u16)(mem_u16(A_CAGE_SHAKE) - 1));
            const u16 on = slots_on_cage_wall();  // the slots on the cage wall
            mem_w16(A_CARRY_SLOT, on);
            if (on & 1)
                mem_w16(A_CARRY_SLOT, 1);
            else if (on & 2)
                mem_w16(A_CARRY_SLOT, 2);
            // Slots 2 / 3 alone leave the raw mask (4, 8, 12) in 0x8009FDE0.
            if (mem_u16(A_CARRY_SLOT) != 0)
                mem_w16(A_CARRY_Y, (u16)(s16)(s8)shake);
        }

        const u8 a8 = (u8)alpha;
        if (sp20 == 0.0f) {
            mem_w8(A_CAGE_ALPHA, 0);
            mem_w8(A_CAGE_NODE + NODE_KIND, mem_u8(A_CAGE_NODE + NODE_KIND) | 0x80);
        } else {
            const u8 last = mem_u8(A_CAGE_ALPHA);
            if (a8 != last || (s8)shake != mem_s8(A_CAGE_SHAKE_Y)) {
                mem_w8(A_CAGE_NODE + NODE_KIND, mem_u8(A_CAGE_NODE + NODE_KIND) & 0x7F);
                if (mem_u8(A_CONTEXT) != 3 && (s32)(last + 8) < (s32)a8)
                    alpha = (u32)last + 8;
                // The shake passed is the previous frame's (read before the store below).
                mesh_vtx_tiers(A_CAGE_OBJ, (u8)alpha, mem_s8(A_CAGE_SHAKE_Y));
                mem_w8(A_CAGE_ALPHA, (u8)alpha);
                mem_w8(A_CAGE_SHAKE_Y, (u8)shake);
            }
        }
    }

    if (mem_s16(A_RING_ARENA) != arena_id::ReducedRing) {
        if (g_match_type & match_type::Cage) {
            node_tree_update(A_CAGE_NODES);
            node_tree_update(A_CAGE_NODE);
        }
        if (g_match_type & match_type::Ladder)
            node_tree_update(A_PRIZE_NODE);
        backdrop_animate();
        arena_prop_update();
        crowd_fx_tick();
        if (mem_u8(A_CONTEXT) != 3)
            glare_update();
    }
    mem_w32(A_RING_FRAMES, mem_u32(A_RING_FRAMES) + 1);
}

// N64 0x8001C484: frees the ring set: node_buffers_free on the 0x8007D790 ring nodes and their part records (the
// count re-read each pass), the ring and 8-part objects (scenery_object_free, lists cleared), the prize object when
// loaded. Not arena 30: the 2-part object; with a cage, the 7 cage-wall nodes and the cage object; then
// backdrop_free, arena_prop_free, crowd_fx_free and, except in context 3 (story, entrances), glare_free. Does not clear
// the built flag 0x8007D796.
void ring_free() {
    u32 node = A_RING_NODES;
    u32 part = A_RING_PARTS;
    for (u32 i = 0; i < mem_u32(A_RING_NODE_N); i++) {
        node_buffers_free(node, part);
        part += PART_SIZE;
        node += NODE_SIZE;
    }
    scenery_object_free(A_RING_OBJ, mem_u32(A_RING_DL), 1);
    mem_w32(A_RING_DL, 0);
    scenery_object_free(A_RING8_OBJ, mem_u32(A_RING8_DL), 8);
    mem_w32(A_RING8_DL, 0);
    if (mem_u32(A_PRIZE_DL) != 0) {
        scenery_object_free(A_PRIZE_OBJ, mem_u32(A_PRIZE_DL), 1);
        mem_w32(A_PRIZE_DL, 0);
    }
    if (mem_s16(A_RING_ARENA) == arena_id::ReducedRing)
        return;
    scenery_object_free(A_RING2_OBJ, mem_u32(A_RING2_DL), 2);
    mem_w32(A_RING2_DL, 0);
    if (mem_u32(A_CAGE_DL) != 0) {
        node = A_CAGE_NODES;
        part = A_CAGE_PARTS;
        for (u32 i = 0; i < 7; i++) {
            node_buffers_free(node, part);
            part += PART_SIZE;
            node += NODE_SIZE;
        }
        scenery_object_free(A_CAGE_OBJ, mem_u32(A_CAGE_DL), 1);
        mem_w32(A_CAGE_DL, 0);
    }
    backdrop_free();
    arena_prop_free();
    crowd_fx_free();
    if (mem_u8(A_CONTEXT) != 3)
        glare_free();
}

}  // namespace nm
