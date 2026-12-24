// vp_main_arena.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_main_arena.cpp; checked against the
// machine code only.
#include "vp_funcs.h"
#include "vp_libultra.h"

namespace vpw2 {

// A 4x4 f32 matrix the game keeps in RDRAM, copied to / from a host array (No Mercy's nm_main_arena.cpp has these
// as inline helpers with no N64 address). Used by ring_build (vp_main_arena.cpp) and glare_update
// (vp_main_backstage.cpp), so not static: this definition goes in vp_main_arena.cpp.
void ram_mtx_load(u32 addr, f32 *m) {
    for (u32 i = 0; i < 16; i++)
        m[i] = mem_f32(addr + 4 * i);
}

void ram_mtx_store(u32 addr, const f32 *m) {
    for (u32 i = 0; i < 16; i++)
        mem_wf32(addr + 4 * i, m[i]);
}

// N64 0x8001CAD0: builds the ring set. The ring variant comes from the arena: 0x80047B30[arena] % 7 (6 -> 0) into
// 0x800869D2; its scenery objects and the 23 chained render nodes from 0x80081AB0 (220 bytes each; part records
// from 0x80083030, 52 bytes each), then the crowd / backdrop objects (backdrop_build) and the glare billboards.
// No Mercy: ring_build (0x8001B548). Rewritten here, not by offsets: the first argument (the wrestler count;
// No Mercy takes only the arena) is not read; no arena-30 reduced set, no cage / ladder / prize / cage-wall nodes,
// no carry or cage-shake clears,
// and the variant tables pick every file / palette / count.
// - variant = (s16)0x80047B30[arena] % 7 (signed), stored at 0x800869D2, 0 when >= 6; 0x800869D4 = 0.
// - when 0x80047A10[variant] != 0: object 0x80083548 (files 0x800479BC[v], palettes 0x800479D4[v], count
//   0x800479EC[v]) -> 0x80083544, object 0x800835B8 (0x800479F8[v], 0x80047A10[v], count 0x80047A28[v]) -> 0x800835B0.
// - always: object 0x80083860 (0x80047A34[v], 0x80047A4C[v], count 0x80047A64[v]) -> 0x8008385C, and four 3-part
//   objects 0x80083C10 / 0x80083CB0 / 0x80083D50 / 0x80083DF0 (lists at 0x80083C08 / 0x80083CAC / 0x80083D4C /
//   0x80083DEC).
// - nodes 0 and 1 (kind 6): bound to the first two objects only when they were built (node 0 +8 -> node 1, node 0's
//   record +36 = -10.0); otherwise node 0 +8 -> node 2. Variant 4 turns node 0 by 180 degrees about y.
// - node 2 (kind 0): object 0x80083860, record +36 = 4000.0, +0 = +4 = 0, +8 -> node 3; variant 4 turns it 180.
// - 4 sides (turned 90 x side degrees about y, matrix at the stand-in for sp+32): 3 part nodes (kind 3, files
//   0x800478BC[k], textures 0x800478C4[k] with palettes from the s16 table 0x800478EC[side] -> [k], or
//   vtx_greyscale when the texture is 0), each multiplied by the turn; then two object nodes (kinds 0 and 5:
//   0x80083D50 / 0x80083DF0 on side 0, 0x80083C10 / 0x80083CB0 otherwise) taking the turn as their matrix.
// - 0x800869D0 = 23 (the node count, as s8), node_tree_update over the chain, the ring bounce zeroed
//   (0x800869D8 / DC / E0), backdrop_build, flare_sprites_build.
void ring_build(s32 count, s32 arena) {
    (void)count;  // a0 is not read
    const u32 nodes = 0x80081AB0;  // the ring's render nodes, 220 bytes each (No Mercy's 0x800785B0)
    const u32 parts = 0x80083030;  // their part records, 52 bytes each (No Mercy's 0x80079B30)
    const u32 rot = A_STACK + 32;  // ? the turn matrix lives at sp+32 in the original; A_STACK stands in for it

    // The ring variant for this arena.
    const s16 pick = (s16)mem_u16(0x80047B30 + 2 * (u32)(s32)(s16)arena);  // u16[] by arena, sign-extended
    const s16 rem = (s16)((s32)pick % 7);
    mem_w16(0x800869D2, (u16)rem);  // the ring variant
    if (rem >= 6)
        mem_w16(0x800869D2, 0);
    s32 v = mem_s16(0x800869D2);
    mem_w16(0x800869D4, 0);

    // Scenery objects.
    if (mem_u32(0x80047A10 + 4 * (u32)v) != 0) {
        const u32 dl0 = scenery_object(0x80083548, mem_u32(0x800479BC + 4 * (u32)v), mem_u32(0x800479D4 + 4 * (u32)v),
                                       mem_s16(0x800479EC + 2 * (u32)v));
        v = mem_s16(0x800869D2);
        const u32 files = mem_u32(0x800479F8 + 4 * (u32)v);
        const u32 pals = mem_u32(0x80047A10 + 4 * (u32)v);
        const s16 n = mem_s16(0x80047A28 + 2 * (u32)v);
        mem_w32(0x80083544, dl0);  // the first object's list (symbol "dl")
        mem_w32(0x800835B0, scenery_object(0x800835B8, files, pals, n));
    }
    v = mem_s16(0x800869D2);
    mem_w32(0x8008385C, scenery_object(0x80083860, mem_u32(0x80047A34 + 4 * (u32)v), mem_u32(0x80047A4C + 4 * (u32)v),
                                       mem_s16(0x80047A64 + 2 * (u32)v)));
    v = mem_s16(0x800869D2);
    mem_w32(0x80083C08, scenery_object(0x80083C10, mem_u32(0x80047944 + 4 * (u32)v), mem_u32(0x8004798C + 4 * (u32)v), 3));
    v = mem_s16(0x800869D2);
    mem_w32(0x80083CAC, scenery_object(0x80083CB0, mem_u32(0x8004795C + 4 * (u32)v), mem_u32(0x800479A4 + 4 * (u32)v), 3));
    v = mem_s16(0x800869D2);
    mem_w32(0x80083D4C, scenery_object(0x80083D50, mem_u32(0x80047944 + 4 * (u32)v), mem_u32(0x80047974 + 4 * (u32)v), 3));
    v = mem_s16(0x800869D2);
    mem_w32(0x80083DEC, scenery_object(0x80083DF0, mem_u32(0x8004795C + 4 * (u32)v), mem_u32(0x80047974 + 4 * (u32)v), 3));

    // Nodes 0 and 1.
    const f32 zero = 0.0f;
    node_sprite_init(nodes, parts, 6, zero, zero, zero);
    node_sprite_init(nodes + 220, parts + 52, 6, zero, zero, zero);
    if (mem_u32(0x80047A10 + 4 * (u32)(s32)mem_s16(0x800869D2)) != 0) {
        node_bind_model(nodes, 0x80083548, mem_u32(0x80083544), 0);
        draw_list_add_unique(nodes);
        const u32 dl1 = mem_u32(0x800835B0);
        const u32 rec0 = mem_u32(nodes + 20);  // node 0's record
        mem_w32(nodes + 8, nodes + 220);      // node 0 -> node 1
        mem_wf32(rec0 + 36, -10.0f);
        node_bind_model(nodes + 220, 0x800835B8, dl1, 0);
        draw_list_add_unique(nodes + 220);
        mem_w32(nodes + 220 + 8, nodes + 440);  // node 1 -> node 2
    } else {
        mem_w32(nodes + 8, nodes + 440);  // node 0 -> node 2
    }
    if (mem_s16(0x800869D2) == 4)
        mtx_rotate_y(nodes + 28, 180.0f);

    // Node 2.
    const u32 node2 = nodes + 440;
    node_sprite_init(node2, parts + 104, 0, zero, zero, zero);
    node_bind_model(node2, 0x80083860, mem_u32(0x8008385C), 0);
    draw_list_add_unique(node2);
    mem_wf32(mem_u32(node2 + 20) + 36, 4000.0f);
    v = mem_s16(0x800869D2);
    mem_w32(node2 + 0, 0);
    mem_w32(node2 + 8, nodes + 660);  // -> node 3
    mem_w32(node2 + 4, 0);
    if (v == 4)
        mtx_rotate_y(node2 + 28, 180.0f);

    // The four sides, nodes 3-22.
    u32 n = 3;  // s4: the next node's index
    for (u32 side = 0; side < 4; side++) {
        // cvt.d.w with the unsigned fix-up (+4294967296.0 when negative), times 90.0 (double), to single.
        f64 d = (f64)(s32)side;
        if ((s32)side < 0)
            d = d + 4294967296.0;
        mtx_rotate_y(rot, (f32)(d * 90.0));
        f32 turn[16];
        ram_mtx_load(rot, turn);
        for (u32 k = 0; k < 3; k++) {
            const u32 node = nodes + 220 * n;
            const u32 part = parts + 52 * n;
            node_sprite_init(node, part, 3, zero, zero, zero);
            node_setup_part(node, part, 0, mem_s16(0x800478BC + 2 * k), 0, 0, node + 220);
            const u16 tex = mem_u16(0x800478C4 + 2 * k);
            if (tex != 0)
                texture_load(part, (s16)tex, mem_s16(mem_u32(0x800478EC + 4 * side) + 2 * k));
            else
                vtx_greyscale(mem_u32(part + 20), mem_s8(part + 2));
            f32 m[16];
            ram_mtx_load(node + 28, m);
            mtx_mul_obj(turn, m, m);
            ram_mtx_store(node + 28, m);
            n++;
        }
        // The side's first object node.
        u32 node = nodes + 220 * n;
        node_sprite_init(node, parts + 52 * n, 0, zero, zero, zero);
        if (side == 0)
            node_bind_model(node, 0x80083D50, mem_u32(0x80083D4C), 0);
        else
            node_bind_model(node, 0x80083C10, mem_u32(0x80083C08), 0);
        draw_list_add_unique(node);
        mem_w32(node + 0, 0);
        mem_w32(node + 8, node + 220);
        mem_w32(node + 4, 0);
        mem_copy(rot, node + 28, 64);
        n++;
        // The second object node.
        node = nodes + 220 * n;
        node_sprite_init(node, parts + 52 * n, 5, zero, zero, zero);
        if (side == 0)
            node_bind_model(node, 0x80083DF0, mem_u32(0x80083DEC), 0);
        else
            node_bind_model(node, 0x80083CB0, mem_u32(0x80083CAC), 0);
        draw_list_add_unique(node);
        mem_w32(node + 0, 0);
        mem_w32(node + 8, node + 220);  // ? the last one (node 22) points at node 23, which is not built here
        mem_w32(node + 4, 0);
        mem_copy(rot, node + 28, 64);
        n++;
    }
    mem_w16(0x800869D0, (u16)(s16)(s8)n);  // the node count (23)
    node_tree_update(nodes);
    mem_w32(0x800869D8, 0);  // ring bounce target
    mem_w32(0x800869DC, 0);  // ring bounce current
    mem_w32(0x800869E0, 0);  // ring bounce step
    backdrop_build();
    flare_sprites_build();
}

// N64 0x8001D408: frees the ring set: node_buffers_free on the 25 ring node slots (0x80081AB0) with their part
// records (0x80083030), the scenery objects ring_build made (lists cleared), the crowd / backdrop objects
// (backdrop_free) and the glare billboards.
// No Mercy: ring_free (0x8001C484). Rewritten here: a fixed 25 nodes (not the count word), the first two objects only
// when the variant has them (0x80047A10[variant] != 0), counts from the variant tables, the four 3-part objects, no
// arena-30 / prize / cage paths, and glare_free unconditionally.
// - 25 x node_buffers_free.
// - variant with objects: 0x800835B8 (list 0x800835B0, count 0x80047A28[v]), then 0x80083548 (list 0x80083544,
//   count 0x800479EC[v]); each list cleared.
// - 0x80083860 (0x8008385C, count 0x80047A64[v]), then 0x80083C10 / 0x80083CB0 / 0x80083D50 / 0x80083DF0 (count 3).
// - backdrop_free, glare_free.
void ring_free() {
    u32 node = 0x80081AB0;
    u32 part = 0x80083030;
    for (u32 i = 0; i < 25; i++) {
        node_buffers_free(node, part);
        part += 52;
        node += 220;
    }
    s32 v = mem_s16(0x800869D2);  // the ring variant
    if (mem_u32(0x80047A10 + 4 * (u32)v) != 0) {
        scenery_object_free(0x800835B8, mem_u32(0x800835B0), mem_s16(0x80047A28 + 2 * (u32)v));
        v = mem_s16(0x800869D2);
        const u32 dl0 = mem_u32(0x80083544);
        const s16 n0 = mem_s16(0x800479EC + 2 * (u32)v);
        mem_w32(0x800835B0, 0);
        scenery_object_free(0x80083548, dl0, n0);
        mem_w32(0x80083544, 0);
    }
    v = mem_s16(0x800869D2);
    scenery_object_free(0x80083860, mem_u32(0x8008385C), mem_s16(0x80047A64 + 2 * (u32)v));
    u32 dl = mem_u32(0x80083C08);
    mem_w32(0x8008385C, 0);
    scenery_object_free(0x80083C10, dl, 3);
    dl = mem_u32(0x80083CAC);
    mem_w32(0x80083C08, 0);
    scenery_object_free(0x80083CB0, dl, 3);
    dl = mem_u32(0x80083D4C);
    mem_w32(0x80083CAC, 0);
    scenery_object_free(0x80083D50, dl, 3);
    dl = mem_u32(0x80083DEC);
    mem_w32(0x80083D4C, 0);
    scenery_object_free(0x80083DF0, dl, 3);
    mem_w32(0x80083DEC, 0);
    backdrop_free();
    glare_free();
}

// N64 0x8001D2F0: the ring's per-frame update: the ring bounce (0x800869D8 target, 0x800869DC y, 0x800869E0 step),
// ring node 0's translation, node_tree_update over the ring chain, then backdrop_animate.
// No Mercy: arena_tick (0x8001B320) -> ring_tick (0x8001BDDC), the ring bounce part only. No cage / ladder / prize /
// arena-30 node work here; the rest of the frame is backdrop_animate.
// - while |target - y| > 0.1 (f64), y += step.
// - else target = -(target x 0.3) (f64, stored f32); when |target| < 0.1 all three are zeroed, else
//   step = (target - y) x (1/6) (f64, stored f32).
// - node 0's matrix (0x80081ACC, node +28) translation = (0, y, 0); node_tree_update(0x80081AB0); backdrop_animate().
// `unused` is the declared argument (the overlay passes -1.0f): the asm never reads f12 before loading it.
void ring_tick(f32 unused) {
    (void)unused;
    const f64 eps = 0.1;  // 0x8004AB90
    const f32 target = mem_f32(0x800869D8);  // ring bounce target
    const f32 y = mem_f32(0x800869DC);       // ring bounce y
    if (eps < (f64)absf_b(target - y)) {
        mem_wf32(0x800869DC, mem_f32(0x800869DC) + mem_f32(0x800869E0));  // y += step
    } else {
        const f32 t = (f32)(-((f64)mem_f32(0x800869D8) * 0.3));  // 0x8004AB98
        mem_wf32(0x800869D8, t);
        if ((f64)absf_b(t) < eps) {
            mem_w32(0x800869D8, 0);
            mem_w32(0x800869DC, 0);
            mem_w32(0x800869E0, 0);
        } else {
            const f32 diff = mem_f32(0x800869D8) - mem_f32(0x800869DC);
            mem_wf32(0x800869E0, (f32)((f64)diff * 0.16666666666666666));  // 0x8004ABA0 = 1/6
        }
    }
    const u32 nodes = 0x80081AB0;  // the ring's render nodes, 220 bytes each
    mtx_set_translation(nodes + 28, 0.0f, mem_f32(0x800869DC), 0.0f);
    node_tree_update(nodes);
    backdrop_animate();
}

// N64 0x8001DBB0: builds the backdrop objects for the ring variant (s16 0x800869D2) and their nine render nodes
// (0x800812F0, 220 bytes each). Called at the end of ring_build.
// - four pairs of scenery objects: parts 0x80083EA0 + 1300 i (display list -> 0x80083E90[i]) and 0x80085300 +
//   1300 i (-> 0x800852F0[i]), both with files from the per-variant table 0x80047A88[v][i] and counts
//   (s8) 0x80047A70[v][i]; palettes 0x80047AA0[v][i] for the first set, 0x80047AB8[v][i] for the second;
// - two 5-part objects with files 0x80046BD0: parts 0x80086758 (palettes 0x80047AD0[v]) -> 0x80086750 and parts
//   0x80086898 (palettes 0x80047AE8[v]) -> 0x80086890;
// - node 0 (kind 0, origin) is the root, +4 -> node 1; variant 4 turns it 180 degrees about y;
// - nodes 1-4 (kind 0): bound to the first set's objects, on the draw list, record f32 +36 = 3000.0, parent node 0,
//   +8 -> the next node;
// - nodes 5-8 (kind 5): bound to object 0x80086758 / 0x80086750, on the draw list, parent node 0, +8 -> the next
//   node, each turned ((k & 3) x 90 + 180) degrees about y for k = 5..8 (270, 360, 450, 180);
// - node 8's +8 = 0 and node_tree_update(node 0).
void backdrop_build() {
    const u32 base = 0x800812F0;  // the backdrop's nine render nodes, 220 bytes each

    // The two sets of four backdrop objects.
    for (u32 i = 0; i < 4; i++) {
        s32 v = mem_s16(0x800869D2);  // the ring variant
        u32 files = mem_u32(mem_u32(0x80047A88 + 4 * (u32)v) + 4 * i);
        u32 pals = mem_u32(mem_u32(0x80047AA0 + 4 * (u32)v) + 4 * i);
        s16 count = mem_s8(mem_u32(0x80047A70 + 4 * (u32)v) + i);
        mem_w32(0x80083E90 + 4 * i, scenery_object(0x80083EA0 + 1300 * i, files, pals, count));

        v = mem_s16(0x800869D2);
        files = mem_u32(mem_u32(0x80047A88 + 4 * (u32)v) + 4 * i);
        pals = mem_u32(mem_u32(0x80047AB8 + 4 * (u32)v) + 4 * i);
        count = mem_s8(mem_u32(0x80047A70 + 4 * (u32)v) + i);
        mem_w32(0x800852F0 + 4 * i, scenery_object(0x80085300 + 1300 * i, files, pals, count));
    }

    // The two 5-part objects.
    s32 v = mem_s16(0x800869D2);
    mem_w32(0x80086750, scenery_object(0x80086758, 0x80046BD0, mem_u32(0x80047AD0 + 4 * (u32)v), 5));
    v = mem_s16(0x800869D2);
    mem_w32(0x80086890, scenery_object(0x80086898, 0x80046BD0, mem_u32(0x80047AE8 + 4 * (u32)v), 5));

    // Node 0: the root.
    node_init(base, 0, 0.0f, 0.0f, 0.0f);
    mem_w32(base + 4, base + 220);  // first child: node 1
    if (mem_s16(0x800869D2) == 4)
        mtx_rotate_y(base + 28, 180.0f);

    // Nodes 1-4: the first set's objects.
    u32 node = base + 220;
    for (u32 i = 0; i < 4; i++) {
        node_init(node, 0, 0.0f, 0.0f, 0.0f);
        node_bind_model(node, 0x80083EA0 + 1300 * i, mem_u32(0x80083E90 + 4 * i), 0);
        draw_list_add_unique(node);
        mem_wf32(mem_u32(node + 20) + 36, 3000.0f);  // display record f32 +36
        mem_w32(node + 0, base);         // parent
        mem_w32(node + 8, node + 220);   // next
        node += 220;
    }

    // Nodes 5-8: the 5-part object, each turned to face one way.
    for (u32 k = 5; k < 9; k++) {
        node = base + 220 * k;
        node_init(node, 5, 0.0f, 0.0f, 0.0f);
        node_bind_model(node, 0x80086758, mem_u32(0x80086750), 0);
        draw_list_add_unique(node);
        mem_w32(node + 0, base);
        mem_w32(node + 8, node + 220);
        // cvt.d.w of (k & 3) with the unsigned fix-up (+ 4294967296.0 when negative, which it never is here).
        f64 q = (f64)(s32)(k & 3);
        if ((s32)(k & 3) < 0)
            q = q + 4294967296.0;
        mtx_rotate_y(node + 28, (f32)(q * 90.0 + 180.0));
    }
    mem_w32(base + 220 * 8 + 8, 0);  // node 8 ends the chain
    node_tree_update(base);
}

// N64 0x8001DF48: one frame of the backdrop (nodes 0x800812F0). Every 8th frame (u16 counter 0x80047B4E & 7 == 0)
// it swaps the display lists of nodes 1-8 between the two object sets (u16 toggle 0x80047B50): nodes 1-4 take
// 0x80083E90[i] / 0x800852F0[i], nodes 5-8 take 0x80086750 / 0x80086890 (node_buffer_set sets node +16). Then,
// unless the root is hidden (+24 & 0x80) or the ring variant is 4, nodes 5-8 are hidden and the ones on the
// camera's side are shown again: with |eye x| >= 500 node 7 (eye x >= 0) or node 5 (else); with |eye z| >= 500
// node 6 (eye z >= 0) or node 8 (else). The counter is bumped and the node tree updated.
void backdrop_animate() {
    const u32 base = 0x800812F0;  // the backdrop's render nodes, 220 bytes each

    if ((mem_u16(0x80047B4E) & 7) == 0) {
        u32 dl;  // the display list nodes 5-8 take
        if (mem_u16(0x80047B50) == 0) {
            for (u32 i = 1; i < 5; i++)
                node_buffer_set(base + 220 * i, mem_u32(0x80083E90 + 4 * (i - 1)));
            dl = mem_u32(0x80086750);
        } else {
            for (u32 i = 1; i < 5; i++)
                node_buffer_set(base + 220 * i, mem_u32(0x800852F0 + 4 * (i - 1)));
            dl = mem_u32(0x80086890);
        }
        for (u32 i = 5; i < 9; i++)
            node_buffer_set(base + 220 * i, dl);
        mem_w16(0x80047B50, (u16)(mem_u16(0x80047B50) ^ 1));
    }

    if ((mem_u8(base + 24) & 0x80) == 0 && mem_s16(0x800869D2) != 4) {
        f32 ex, ey, ez;
        camera_eye_get(&ex, &ey, &ez);
        for (u32 i = 5; i < 9; i++)
            mem_w8(base + 220 * i + 24, (u8)(mem_u8(base + 220 * i + 24) | 0x80));  // hide
        if (500.0 <= (f64)absf_b(ex)) {  // 0x8004ABC0
            if (0.0f <= ex)
                mem_w8(base + 1564, (u8)(mem_u8(base + 1564) & 0x7F));  // show node 7
            else
                mem_w8(base + 1124, (u8)(mem_u8(base + 1124) & 0x7F));  // show node 5
        }
        if (500.0 <= (f64)absf_b(ez)) {  // 0x8004ABC8
            if (0.0f <= ez)
                mem_w8(base + 1344, (u8)(mem_u8(base + 1344) & 0x7F));  // show node 6
            else
                mem_w8(base + 1784, (u8)(mem_u8(base + 1784) & 0x7F));  // show node 8
        }
    }

    mem_w16(0x80047B4E, (u16)(mem_u16(0x80047B4E) + 1));
    node_tree_update(base);
}

// N64 0x8001E180: frees the backdrop objects backdrop_build built (called from the arena teardown): both sets of four
// (counts (s8) 0x80047A70[variant][i]) and the two 5-part objects, each display-list slot zeroed after its free.
// The render nodes are left alone.
void backdrop_free() {
    for (u32 i = 0; i < 4; i++) {
        s32 v = mem_s16(0x800869D2);  // the ring variant
        scenery_object_free(0x80083EA0 + 1300 * i, mem_u32(0x80083E90 + 4 * i),
                      mem_s8(mem_u32(0x80047A70 + 4 * (u32)v) + i));
        mem_w32(0x80083E90 + 4 * i, 0);
        v = mem_s16(0x800869D2);
        scenery_object_free(0x80085300 + 1300 * i, mem_u32(0x800852F0 + 4 * i),
                      mem_s8(mem_u32(0x80047A70 + 4 * (u32)v) + i));
        mem_w32(0x800852F0 + 4 * i, 0);
    }
    scenery_object_free(0x80086758, mem_u32(0x80086750), 5);
    mem_w32(0x80086750, 0);
    scenery_object_free(0x80086898, mem_u32(0x80086890), 5);
    mem_w32(0x80086890, 0);
}

// N64 0x8001E6FC: the per-ring-variant value s16 0x80047B54[variant] (variant s16 0x800869D2). The camera presets
// compare it with 4.
s16 arena_variant_kind() {
    return mem_s16(0x80047B54 + 2 * (u32)(s32)mem_s16(0x800869D2));
}
}  // namespace vpw2
