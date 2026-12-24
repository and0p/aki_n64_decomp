// wm_main_arena.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_main_arena.cpp; checked against the
// machine code only.
#include "wm_funcs.h"
#include "wm_libultra.h"

namespace wm2000 {

// N64 0x800E3F04: at match end: drops the text layer's current list (0x801540D0 = 0), releases the banner's text
// (0x801551AC) and the second record's text (0x801551BC) when there are any, then all texts (0x80009780).
// No Mercy: arena_free (0x8001B39C). Not the same function: this is No Mercy's match_texts_free (0x800DBD10), with
// banner_text_free and text_layer_b_free written inline (as VPW2's match_texts_free). Nothing here frees the arena.
void match_texts_free() {
    u32 text = mem_u32(A_BANNER_REC + 8);  // banner record +8: its text (No Mercy's A_BANNER_TEXT)
    mem_w32(A_TEXT_LAYER_NODE_DL, 0);  // the text layer node's list word (No Mercy's A_TEXT_LAYER_NODE_DL)
    if (text)
        text_release(text);  // text_release in No Mercy's terms (0x8000A1BC there)
    text = mem_u32(A_TEXT_B_TEXT);  // second record +8: its text (No Mercy's A_TEXT_B_TEXT)
    if (text)
        text_release(text);
    texts_free();  // texts_free in No Mercy's terms
}

// N64 0x8001C078: frees the ring set.
// No Mercy: ring_free (0x8001C484). Differs in more than addresses: different lists and steps, no arena-30 return
// and no match-context test (glare_free is always called), no ring-node count word.
// - arena kind (s16 0x8007CE82) 4: frees the 2 x 4 buffers at 0x8007CE60 (heap_free), then the six 936-byte
//   objects at 0x8007B870 with their lists 0x8007B850[i] (scenery_object_free, 4 parts each).
// - node_buffers_free on the 25 ring nodes 0x80075C90 (220 bytes) with their part records 0x80077210 (52 bytes).
// - when 0x80047A5C[arena kind] is nonzero: frees the objects 0x80077798 (list 0x80077790, parts
//   0x80047A7C[s16 0x8007CE84]) and 0x80077728 (list 0x80077724, parts 0x80047A48[s16 0x8007CE84]), clearing both lists.
// - the object 0x80077EF8 (list 0x80077EF0, 5 parts) when loaded.
// - the objects 0x80077B48 (list 0x80077B40, parts 0x80047AC4[arena kind]) and 0x80078000 / 0x800780A0 / 0x80078140 /
//   0x800781E0 (lists at -4 of each, 3 parts), each list cleared.
// - backdrop_free, then glare_free.
void ring_free() {
    if (mem_s16(0x8007CE82) == 4) {  // arena kind
        u32 list = 0x8007CE60;
        for (u32 j = 0; j < 2; j++) {
            u32 p = list;
            for (u32 i = 0; i < 4; i++) {
                heap_free(mem_u32(p));  // free
                p += 4;
            }
            list += 16;
        }
        u32 obj = 0x8007B870;
        u32 dl = 0x8007B850;
        for (u32 i = 0; i < 6; i++) {
            scenery_object_free(obj, mem_u32(dl), 4);
            dl += 4;
            obj += 936;
        }
    }
    {
        u32 node = 0x80075C90;  // ring nodes, 220 bytes
        u32 part = 0x80077210;  // their part records, 52 bytes
        for (u32 i = 0; i < 25; i++) {
            node_buffers_free(node, part);
            part += 52;
            node += 220;
        }
    }
    if (mem_u32(0x80047A5C + 4 * (u32)(s32)mem_s16(0x8007CE82)) != 0) {
        scenery_object_free(0x80077798, mem_u32(0x80077790), mem_s16(0x80047A7C + 2 * (u32)(s32)mem_s16(0x8007CE84)));
        const u32 dl2 = mem_u32(0x80077724);
        const s16 n2 = mem_s16(0x80047A48 + 2 * (u32)(s32)mem_s16(0x8007CE84));
        mem_w32(0x80077790, 0);
        scenery_object_free(0x80077728, dl2, n2);
        mem_w32(0x80077724, 0);
    }
    if (mem_u32(0x80077EF0) != 0) {
        scenery_object_free(0x80077EF8, mem_u32(0x80077EF0), 5);
        mem_w32(0x80077EF0, 0);
    }
    scenery_object_free(0x80077B48, mem_u32(0x80077B40), mem_s16(0x80047AC4 + 2 * (u32)(s32)mem_s16(0x8007CE82)));
    u32 dl = mem_u32(0x80077FFC);
    mem_w32(0x80077B40, 0);
    scenery_object_free(0x80078000, dl, 3);
    dl = mem_u32(0x8007809C);
    mem_w32(0x80077FFC, 0);
    scenery_object_free(0x800780A0, dl, 3);
    dl = mem_u32(0x8007813C);
    mem_w32(0x8007809C, 0);
    scenery_object_free(0x80078140, dl, 3);
    dl = mem_u32(0x800781DC);
    mem_w32(0x8007813C, 0);
    scenery_object_free(0x800781E0, dl, 3);
    mem_w32(0x800781DC, 0);
    backdrop_free();
    glare_free();
}

// N64 0x8001B06C: builds the ring set for ring index a1 % 8 (stored at 0x8007CE82; a0 is not read). In a cage match
// (g_match_type 0x20000) 0x8007CE84 = 1 and 0x8007CE86 = 0, else 0x8007CE84 = 0.
// - When the word 0x80047A5C[ring] is nonzero: scenery object 0x80077728 (files 0x80047A1C[cage], palettes
//   0x80047A28[ring], count 0x80047A48[cage]; dl 0x80077724) and 0x80077798 (files 0x80047A50[cage], palettes that
//   word, count 0x80047A7C[cage]; dl 0x80077790). In a cage also the 5-part cage object 0x80077EF8 (dl 0x80077EF0):
//   its display list starts with SETOTHERMODE_L render mode 0x00504240 and a SETCOMBINE (two combiners, by the
//   halfword 0x800413A2) and SETOTHERMODE_H 1-cycle; then in each of its 5 parts every vertex's y becomes 540 when
//   >= 91, else 0 when x or z is 0, and its alpha 192.
// - Always: 0x80077B48 (by ring, tables 0x80047A84 / 0x80047AA4 / 0x80047AC4; dl 0x80077B40) and four 3-part
//   objects 0x80078000 / 0x800780A0 / 0x80078140 / 0x800781E0 (dl 0x80077FFC / 0x8007809C / 0x8007813C /
//   0x800781DC).
// - Render nodes from 0x80075C90 (220 bytes), part records from 0x80077210 (52): nodes 0 / 1 kind 6, bound to the
//   two first objects (node 0's record +36 = -10.0) when that word is nonzero, else
//   node 0 chains straight to node 2. Node 2 kind 0 with object 0x80077B48 (+36 = 3000.0), matrix turned 180.
// - 4 sides: a y rotation of 90 x side; 3 kind-3 parts (files / textures / palettes 0x8004790C / 0x80047914 /
//   0x8004791C, or 0x80047924 / 0x8004792C / 0x80047934 in a cage), each matrix multiplied by the rotation; a
//   kind-0 node (0x80078140 on side 0, else 0x80078000) and a kind-5 node (0x800781E0 on side 0, else 0x800780A0)
//   with the rotation copied in.
// - A last kind-4 node for the cage object (shown when 0x80077EF0 is nonzero, else hidden and cut from the chain);
//   0x8007CE80 = the node count; node_tree_update; clears 0x8007CE88 / 0x8007CE8C / 0x8007CE90; backdrop_build,
//   flare_sprites_build, and ring4_props_build for ring index 4.
// No Mercy: ring_build (0x8001B548). Largely different: the argument is a ring index (mod 8), not an arena id; the
// object tables, the cage object's display-list patch and vertex reshaping, the 3+20+1 node layout (no single
// parts, ladder prize or cage-wall nodes), and the closing calls all differ.
void ring_build(s32 a0, s16 a1) {
    (void)a0;  // overwritten before use
    s16 idx = (s16)(a1 % 8);  // bgez / addiu 7 / sra 3: the remainder truncates toward 0
    mem_w16(0x8007CE82, (u16)idx);  // s16: the ring index
    if (mem_s16(0x8007CE82) >= 8)
        mem_w16(0x8007CE82, 0);
    s16 cage = 0;
    if (g_match_type & match_type::Cage) {
        cage = 1;
        mem_w16(0x8007CE86, 0);  // s16: the cage wobble countdown (ring_tick, wobble_timer_set)
    }
    mem_w16(0x8007CE84, (u16)cage);  // s16: 1 in a cage match

    if (mem_u32(0x80047A5C + 4u * (u32)(s32)mem_s16(0x8007CE82)) != 0) {
        {
            const s32 c = cage;
            const s32 r = mem_s16(0x8007CE82);
            mem_w32(0x80077724, scenery_object(0x80077728, mem_u32(0x80047A1C + 4u * (u32)c),
                                               mem_u32(0x80047A28 + 4u * (u32)r), mem_s16(0x80047A48 + 2u * (u32)c)));
        }
        {
            const s32 c = mem_s16(0x8007CE84);
            const s32 r = mem_s16(0x8007CE82);
            mem_w32(0x80077790, scenery_object(0x80077798, mem_u32(0x80047A50 + 4u * (u32)c),
                                               mem_u32(0x80047A5C + 4u * (u32)r), mem_s16(0x80047A7C + 2u * (u32)c)));
        }
        if (mem_s16(0x8007CE84) == 1) {
            const u32 dl = scenery_object(0x80077EF8, 0x8004721C, 0x80047228, 5);
            mem_w32(0x80077EF0, dl);
            mem_w32(dl + 0, 0xE200001C);  // G_SETOTHERMODE_L: render mode
            mem_w32(dl + 4, 0x00504240);
            if (mem_u16(0x800413A2) == 0) {  // u16: ? (the halfword after A_TLUT_GREYSCALE)
                mem_w32(dl + 8, 0xFCFFC3FF);   // G_SETCOMBINE
                mem_w32(dl + 12, 0xFF84FE7F);
                mem_w32(dl + 16, 0xE3000A01);  // G_SETOTHERMODE_H: cycle type
                mem_w32(dl + 20, 0);
            } else {
                mem_w32(dl + 16, 0xE3000A01);
                mem_w32(dl + 8, 0xFCFFC2A3);   // G_SETCOMBINE
                mem_w32(dl + 12, 0xF00CFE3F);
                mem_w32(dl + 20, 0x00100000);
            }
            // The cage object's 5 part records (0x80077EF8, 52 bytes): +2 s8 vertex count, +20 the vertices.
            u32 rec = 0x80077EF8;
            for (u32 p = 0; p < 5; p++) {
                if (mem_s8(rec + 2) != 0) {
                    u32 v = mem_u32(rec + 20);
                    for (u32 n = 0; n < (u32)(s32)mem_s8(rec + 2); n++) {
                        if (!(mem_s16(v + 2) < 91))
                            mem_w16(v + 2, 540);
                        else if (mem_s16(v + 0) == 0)
                            mem_w16(v + 2, 0);
                        else if (mem_s16(v + 4) == 0)
                            mem_w16(v + 2, 0);
                        mem_w8(v + 15, 192);  // alpha
                        v += 16;
                    }
                }
                rec += 52;
            }
        }
    }

    {
        const s32 r = mem_s16(0x8007CE82);
        mem_w32(0x80077B40, scenery_object(0x80077B48, mem_u32(0x80047A84 + 4u * (u32)r),
                                           mem_u32(0x80047AA4 + 4u * (u32)r), mem_s16(0x80047AC4 + 2u * (u32)r)));
    }
    {
        const s32 r = mem_s16(0x8007CE82);
        mem_w32(0x80077FFC, scenery_object(0x80078000, mem_u32(0x8004797C + 4u * (u32)r),
                                           mem_u32(0x800479DC + 4u * (u32)r), 3));
    }
    {
        const s32 r = mem_s16(0x8007CE82);
        mem_w32(0x8007809C, scenery_object(0x800780A0, mem_u32(0x8004799C + 4u * (u32)r),
                                           mem_u32(0x800479FC + 4u * (u32)r), 3));
    }
    {
        const s32 r = mem_s16(0x8007CE82);
        mem_w32(0x8007813C, scenery_object(0x80078140, mem_u32(0x8004797C + 4u * (u32)r),
                                           mem_u32(0x800479BC + 4u * (u32)r), 3));
    }
    {
        const s32 r = mem_s16(0x8007CE82);
        mem_w32(0x800781DC, scenery_object(0x800781E0, mem_u32(0x8004799C + 4u * (u32)r),
                                           mem_u32(0x800479BC + 4u * (u32)r), 3));
    }

    const u32 nodes = 0x80075C90;  // the ring's render nodes, 220 bytes
    const u32 parts = 0x80077210;  // their part records, 52 bytes
    node_sprite_init(nodes, parts, 6, 0.0f, 0.0f, 0.0f);
    node_sprite_init(nodes + 220, parts + 52, 6, 0.0f, 0.0f, 0.0f);
    if (mem_u32(0x80047A5C + 4u * (u32)(s32)mem_s16(0x8007CE82)) != 0) {
        node_bind_model(nodes, 0x80077728, mem_u32(0x80077724), 0);
        draw_list_add_unique(nodes);
        const u32 dl1 = mem_u32(0x80077790);
        const u32 rec0 = mem_u32(nodes + 20);  // node 0's display record
        mem_w32(nodes + 8, nodes + 220);       // node 0 -> node 1
        mem_wf32(rec0 + 36, -10.0f);           // ? node 0's record, set before node 1 is bound
        node_bind_model(nodes + 220, 0x80077798, dl1, 0);
        draw_list_add_unique(nodes + 220);
        mem_w32(nodes + 220 + 8, nodes + 440);  // node 1 -> node 2
    } else {
        mem_w32(nodes + 8, nodes + 440);  // node 0 -> node 2
    }

    // Node 2.
    const u32 node2 = nodes + 440;
    node_sprite_init(node2, parts + 104, 0, 0.0f, 0.0f, 0.0f);
    s32 n = 3;               // s4: the next node / part index
    u32 next_off = 880;      // sp+148: 220 x (n + 1)
    u32 node = nodes + 660;  // s3: node n
    u32 part = parts + 156;  // fp: part n
    node_bind_model(node2, 0x80077B48, mem_u32(0x80077B40), 0);
    draw_list_add_unique(node2);
    mem_wf32(mem_u32(node2 + 20) + 36, 3000.0f);  // 0x453B8000
    mem_w32(node2 + 0, 0);
    mem_w32(node2 + 8, node);
    mem_w32(node2 + 4, 0);
    {
        // The original builds the rotation straight into node 2's matrix (+28); here through a host temporary.
        f32 m[16];
        mtx_rotate_y(m, 180.0f);
        for (u32 k = 0; k < 16; k++)
            mem_wf32(node2 + 28 + 4 * k, m[k]);
    }

    for (u32 side = 0; side < 4; side++) {  // sp+100
        f32 rot[16];  // sp+32
        f64 d = (f64)(s32)side;  // cvt.d.w with the unsigned fix-up
        if ((s32)side < 0)
            d = d + 4294967296.0;  // 0x8004AD70
        mtx_rotate_y(rot, (f32)(d * 90.0));  // 0x8004AD78

        u32 files, texs, pals;
        if (mem_s16(0x8007CE84) != 1) {
            files = 0x8004790C;  // s16[3]: file ids
            texs = 0x80047914;   // u16[3]: texture files
            pals = 0x8004791C;   // s16[3]: palette files
        } else {
            files = 0x80047924;
            texs = 0x8004792C;
            pals = 0x80047934;
        }
        u32 nd = nodes + 220u * (u32)n;  // s1
        u32 pt = parts + 52u * (u32)n;   // s2
        u32 nx = 220u * (u32)n + 220;    // s6
        for (u32 k = 0; k < 3; k++) {
            node_sprite_init(nd, pt, 3, 0.0f, 0.0f, 0.0f);
            node_setup_part(nd, pt, 0, mem_s16(files), 0, 0, nodes + nx);
            const u16 t = mem_u16(texs + 2u * k);
            if (t != 0)
                texture_load_bind(pt, (s16)t, mem_s16(pals + 2u * k));
            {
                // mtx_mul_obj(rot, node +28, node +28): the node's matrix lives in RDRAM; through a host copy.
                f32 m[16];
                for (u32 e = 0; e < 16; e++)
                    m[e] = mem_f32(nd + 28 + 4 * e);
                mtx_mul_obj(rot, m, m);
                for (u32 e = 0; e < 16; e++)
                    mem_wf32(nd + 28 + 4 * e, m[e]);
            }
            nx += 220;
            pt += 52;
            nd += 220;
            node += 220;
            part += 52;
            n++;
            files += 2;
            next_off += 220;
        }

        node_sprite_init(node, part, 0, 0.0f, 0.0f, 0.0f);
        if (side == 0)
            node_bind_model(node, 0x80078140, mem_u32(0x8007813C), 0);
        else
            node_bind_model(node, 0x80078000, mem_u32(0x80077FFC), 0);
        draw_list_add_unique(node);
        mem_w32(node + 0, 0);
        mem_w32(node + 4, 0);
        mem_w32(node + 8, nodes + next_off);
        // mem_copy(sp+32, node + 28, 64): the source is the stack rotation (a host array here), so the 64 bytes are
        // written to the node's matrix directly.
        for (u32 e = 0; e < 16; e++)
            mem_wf32(node + 28 + 4 * e, rot[e]);
        next_off += 220;
        node += 220;
        part += 52;
        n++;

        node_sprite_init(node, part, 5, 0.0f, 0.0f, 0.0f);
        if (side == 0)
            node_bind_model(node, 0x800781E0, mem_u32(0x800781DC), 0);
        else
            node_bind_model(node, 0x800780A0, mem_u32(0x8007809C), 0);
        draw_list_add_unique(node);
        mem_w32(node + 0, 0);
        mem_w32(node + 4, 0);
        mem_w32(node + 8, nodes + next_off);
        for (u32 e = 0; e < 16; e++)  // mem_copy(sp+32, node + 28, 64), as above
            mem_wf32(node + 28 + 4 * e, rot[e]);
        next_off += 220;
        node += 220;
        part += 52;
        n++;
    }

    // The cage object's node.
    const u32 last = nodes + 220u * (u32)n;
    node_sprite_init(last, parts + 52u * (u32)n, 4, 0.0f, 0.0f, 0.0f);
    if (mem_u32(0x80077EF0) != 0) {
        node_bind_model(last, 0x80077EF8, mem_u32(0x80077EF0), 0);
        draw_list_add_unique(last);
        n++;
    } else {
        mem_w32(last - 212, 0);  // the previous node's +8: ends the chain
        mem_w8(last + 24, mem_u8(last + 24) | 0x80);  // hidden
    }
    mem_w16(0x8007CE80, (u16)(s16)(s8)n);  // s16: the node count (sll 24 / sra 24)
    node_tree_update(nodes);
    mem_w32(0x8007CE88, 0);  // ring bounce words (No Mercy's A_BOUNCE_TARGET / _Y / _STEP by position)
    mem_w32(0x8007CE8C, 0);
    mem_w32(0x8007CE90, 0);
    backdrop_build();
    flare_sprites_build();
    if (mem_s16(0x8007CE82) == 4)
        ring4_props_build();
}

// N64 0x8001CB30: builds the arena's scenery models and their render nodes (0x800755B0, 220 bytes each, 8 nodes).
// - For i 0-3, with r = the arena (s16 0x8007CE82): i == 2 takes files 0x80047B5C[r], palettes 0x80047B7C[r] /
//   0x80047B9C[r] and count s8 0x80047B54[r]; the others files ((u32 *)0x80047AF4[r])[i], palettes
//   ((u32 *)0x80047B14[r])[i] / ((u32 *)0x80047B34[r])[i], count ((s8 *)0x80047AD4[r])[i]. scenery_object builds
//   set A (parts 0x80078290 + 1664 i, result 0x80078280[i]) and set B (parts 0x80079CA0 + 1664 i, result
//   0x80079C90[i]).
// - Two more models (parts 0x8007B6A8 -> 0x8007B6A0, 0x8007B780 -> 0x8007B778): arena 7 files 0x80047178,
//   palettes 0x8004717C / 0x80047180, count 1; others files 0x80047160, palettes 0x80047168 / 0x80047170, count 3.
// - Node 0: node_init(kind 0 at the origin), first child node 1, matrix a turn of 180 degrees about y.
// - Nodes 1-4: node_init(kind 0), bound to set A's model i-1, added to the draw list, record +36 = 4000.0, parent
//   node 0, next sibling node i+1.
// - Nodes 5-7: node_init(kind 5), bound to the 0x8007B6A8 model, added to the draw list, parent node 0, next node
//   i+1 (node 7's cleared after), matrix a turn of 90 x (i & 3) + 180 degrees about y.
// - node_tree_update(node 0).
// No Mercy: backdrop_build (0x8001CD34). Medium confidence.
void backdrop_build() {
    const u32 nodes = 0x800755B0;  // s6: the scenery render nodes, 220 bytes
    u32 parts_a = 0x80078290;      // s1: set A part records, 1664 bytes per model
    u32 model_a = 0x80078280;      // s3: set A model words
    u32 parts_b = 0x80079CA0;      // s4: set B part records
    u32 model_b = 0x80079C90;      // s5: set B model words
    for (u32 i = 0; i < 4; i++) {
        if (i == 2) {
            s32 r = mem_s16(0x8007CE82);  // the arena
            mem_w32(0x80078288, scenery_object(0x80078F90, mem_u32(0x80047B5C + 4u * (u32)r),
                                               mem_u32(0x80047B7C + 4u * (u32)r), mem_s8(0x80047B54 + (u32)r)));
            r = mem_s16(0x8007CE82);
            mem_w32(0x80079C98, scenery_object(0x8007A9A0, mem_u32(0x80047B5C + 4u * (u32)r),
                                               mem_u32(0x80047B9C + 4u * (u32)r), mem_s8(0x80047B54 + (u32)r)));
        } else {
            s32 r = mem_s16(0x8007CE82);
            u32 files = mem_u32(mem_u32(0x80047AF4 + 4u * (u32)r) + 4u * i);  // per-arena file-id tables
            u32 pals = mem_u32(mem_u32(0x80047B14 + 4u * (u32)r) + 4u * i);   // per-arena palette tables (set A)
            s8 count = mem_s8(mem_u32(0x80047AD4 + 4u * (u32)r) + i);         // per-arena count tables
            mem_w32(model_a, scenery_object(parts_a, files, pals, count));
            r = mem_s16(0x8007CE82);
            files = mem_u32(mem_u32(0x80047AF4 + 4u * (u32)r) + 4u * i);
            pals = mem_u32(mem_u32(0x80047B34 + 4u * (u32)r) + 4u * i);  // set B palettes
            count = mem_s8(mem_u32(0x80047AD4 + 4u * (u32)r) + i);
            mem_w32(model_b, scenery_object(parts_b, files, pals, count));
        }
        model_b += 4;
        parts_b += 1664;
        model_a += 4;
        parts_a += 1664;
    }

    u32 m0;
    if (mem_s16(0x8007CE82) != 7) {
        m0 = scenery_object(0x8007B6A8, 0x80047160, 0x80047168, 3);
        mem_w32(0x8007B6A0, m0);
        mem_w32(0x8007B778, scenery_object(0x8007B780, 0x80047160, 0x80047170, 3));
    } else {
        m0 = scenery_object(0x8007B6A8, 0x80047178, 0x8004717C, 1);
        mem_w32(0x8007B6A0, m0);
        mem_w32(0x8007B778, scenery_object(0x8007B780, 0x80047178, 0x80047180, 1));
    }

    // Node 0.
    node_init(nodes, 0, 0.0f, 0.0f, 0.0f);
    u32 node = nodes + 220;  // s0
    mem_w32(nodes + 4, node);  // first child: node 1
    {
        // mtx_rotate_y(node 0 +28, 180): writes all 16 elements; built in a host temporary and copied in.
        f32 m[16];
        mtx_rotate_y(m, 180.0f);
        for (u32 k = 0; k < 16; k++)
            mem_wf32(nodes + 28 + 4 * k, m[k]);
    }

    // Nodes 1-4: set A's models.
    s32 n = 1;               // s1
    u32 next_off = 440;      // s3
    u32 model = 0x80078280;  // s5
    u32 parts = 0x80078290;  // s4
    for (u32 k = 1; k < 5; k++) {
        node_init(node, 0, 0.0f, 0.0f, 0.0f);
        n++;
        node_bind_model(node, parts, mem_u32(model), 0);
        model += 4;
        parts += 1664;
        draw_list_add_unique(node);
        const u32 rec = mem_u32(node + 20);  // the node's display record
        const u32 next = nodes + next_off;
        next_off += 220;
        mem_wf32(rec + 36, 4000.0f);
        mem_w32(node + 0, nodes);  // parent: node 0
        mem_w32(node + 8, next);   // next sibling
        node += 220;
    }

    // Nodes 5-7: the 0x8007B6A8 model, turned 90 x (n & 3) + 180 degrees.
    next_off = 220u * (u32)n + 220;
    node = nodes + 220u * (u32)n;
    for (u32 k = 5; k < 8; k++) {
        node_init(node, 5, 0.0f, 0.0f, 0.0f);
        node_bind_model(node, 0x8007B6A8, mem_u32(0x8007B6A0), 0);
        draw_list_add_unique(node);
        const s32 quarter = n & 3;
        f64 d = (f64)quarter;  // cvt.d.w with the unsigned fix-up
        mem_w32(node + 0, nodes);
        if (quarter < 0)
            d = d + 4294967296.0;  // 0x8004ADD0
        mem_w32(node + 8, nodes + next_off);
        const u32 mtx = node + 28;
        next_off += 220;
        node += 220;
        n++;
        // mtx_rotate_y(node +28, ...): writes all 16 elements; built in a host temporary and copied in.
        f32 m[16];
        mtx_rotate_y(m, (f32)(d * 90.0 + 180.0));  // 0x8004ADD8, 0x8004ADE0
        for (u32 e = 0; e < 16; e++)
            mem_wf32(mtx + 4 * e, m[e]);
    }
    mem_w32(nodes + 220u * (u32)n - 212, 0);  // node 7's next sibling (+8) cleared
    node_tree_update(0x800755B0);
}

// N64 0x8001CFA8: one frame of the arena scenery's display lists. In arena 4 (s16 0x8007CE82) four part records
// (52 bytes, from 0x8007AB40 when 0x80047C14 is set, else 0x80079130) get 8 words copied into their buffer (+36)
// from the pointers at 0x8007CE60 + 16 x (counter 0x80047C12 & 1), and node 0x80075E48 (the ring's node 2) gets the
// display list 0x8007B850[0x80047BF8[counter % 9]] (node_buffer_set). Then scenery nodes 1-4 (0x800755B0 + 220 i) get
// set A's or, when 0x80047C14 is set, set B's models (0x80078280 / 0x80079C90), and nodes 5-7 the model at
// 0x8007B6A0 / 0x8007B778. Every 8th frame (counter & 7 == 0) 0x80047C14 flips; the counter counts up.
// No Mercy: backdrop_animate (0x8001D21C). Medium confidence.
void backdrop_animate() {
    const u32 nodes = 0x800755B0;  // s3: the scenery render nodes
    if (mem_s16(0x8007CE82) == 4) {  // the arena
        u32 rec = 0x8007AB40;               // v1
        const u16 counter = mem_u16(0x80047C12);  // t1
        if (mem_u16(0x80047C14) == 0)
            rec = 0x80079130;
        u32 src_ptr = 0x8007CE60u + ((u32)(counter & 1) << 4);  // a2: 4 source pointers per phase
        for (u32 i = 0; i < 4; i++) {
            u32 src = mem_u32(src_ptr);
            u32 dst = mem_u32(rec + 36);
            for (u32 w = 0; w < 8; w++) {
                mem_w32(dst, mem_u32(src));
                src += 4;
                dst += 4;
            }
            rec += 52;
            src_ptr += 4;
        }
        const u32 idx = (u32)(counter % 9) & 0xFFFF;  // multu by 0x38E38E39
        const u32 pick = mem_u8(0x80047BF8 + idx);     // u8[9]: the frame's display-list index
        node_buffer_set(0x80075E48, mem_u32(0x8007B850 + 4u * pick));
    }

    u32 last;
    u32 node = nodes + 220;  // s1
    if (mem_u16(0x80047C14) == 0) {
        u32 model = 0x80078280;  // set A
        for (u32 i = 1; i < 5; i++) {
            node_buffer_set(node, mem_u32(model));
            model += 4;
            node += 220;
        }
        last = mem_u32(0x8007B6A0);
    } else {
        u32 model = 0x80079C90;  // set B
        for (u32 i = 1; i < 5; i++) {
            node_buffer_set(node, mem_u32(model));
            model += 4;
            node += 220;
        }
        last = mem_u32(0x8007B778);
    }
    node = nodes + 1100;  // node 5
    for (u32 i = 5; i < 8; i++) {
        node_buffer_set(node, last);
        node += 220;
    }

    const u16 counter = mem_u16(0x80047C12);
    if ((counter & 7) == 0)
        mem_w16(0x80047C14, (u16)(mem_u16(0x80047C14) ^ 1));
    mem_w16(0x80047C12, (u16)(counter + 1));
}

// N64 0x8001D1A0: frees the arena scenery models backdrop_build built, clearing each model word after it.
// - For i 0-3 (r = the arena, s16 0x8007CE82): i == 2 frees 0x80078F90 with model 0x80078288 and 0x8007A9A0 with
//   0x80079C98, count s8 0x80047B54[r]; the others set A (parts 0x80078290 + 1664 i, model 0x80078280[i]) and set B
//   (0x80079CA0 + 1664 i, 0x80079C90[i]) with count ((s8 *)0x80047AD4[r])[i].
// - Then 0x8007B6A8 / 0x8007B6A0 and 0x8007B780 / 0x8007B778, count 3 (whatever the arena).
// No Mercy: backdrop_free (0x8001D354). Medium confidence.
void backdrop_free() {
    u32 parts_a = 0x80078290;  // s3
    u32 model_a = 0x80078280;  // s1
    u32 parts_b = 0x80079CA0;  // s4
    u32 model_b = 0x80079C90;  // s2
    for (u32 i = 0; i < 4; i++) {
        if (i == 2) {
            s32 r = mem_s16(0x8007CE82);
            scenery_object_free(0x80078F90, mem_u32(0x80078288), mem_s8(0x80047B54 + (u32)r));
            const u32 dl_b = mem_u32(0x80079C98);
            r = mem_s16(0x8007CE82);
            mem_w32(0x80078288, 0);
            scenery_object_free(0x8007A9A0, dl_b, mem_s8(0x80047B54 + (u32)r));
            mem_w32(0x80079C98, 0);
        } else {
            s32 r = mem_s16(0x8007CE82);
            scenery_object_free(parts_a, mem_u32(model_a), mem_s8(mem_u32(0x80047AD4 + 4u * (u32)r) + i));
            r = mem_s16(0x8007CE82);
            mem_w32(model_a, 0);
            scenery_object_free(parts_b, mem_u32(model_b), mem_s8(mem_u32(0x80047AD4 + 4u * (u32)r) + i));
            mem_w32(model_b, 0);
        }
        model_b += 4;
        parts_b += 1664;
        model_a += 4;
        parts_a += 1664;
    }
    scenery_object_free(0x8007B6A8, mem_u32(0x8007B6A0), 3);
    const u32 dl = mem_u32(0x8007B778);
    mem_w32(0x8007B6A0, 0);
    scenery_object_free(0x8007B780, dl, 3);
    mem_w32(0x8007B778, 0);
}

// Not in the original as a function (the asm inlines these stores for every record; shared with wm_main_ropes.cpp):
// sets one rope bounce record
// (0x8007D2B0 + 120 x group + 40 x rope): +4 along, +8 up, +12 out, +20 / +24 the up / out targets, +32 / +36 the
// steps (target - current) x k in f32, +0 kind, +2 frames. The asm reloads each value right after storing it, so the
// steps are the same f32 operations on the same values.
void func_8001E7F0_rec_set(u32 rec, s16 kind, s16 frames, f32 along, f32 up, f32 out, f32 to_up,
                                  f32 to_out, f32 k) {
    mem_wf32(rec + 8, up);
    mem_wf32(rec + 12, out);
    mem_wf32(rec + 20, to_up);
    mem_wf32(rec + 24, to_out);
    mem_wf32(rec + 32, (mem_f32(rec + 20) - mem_f32(rec + 8)) * k);
    mem_wf32(rec + 36, (mem_f32(rec + 24) - mem_f32(rec + 12)) * k);
    mem_wf32(rec + 4, along);
    mem_w16(rec + 0, (u16)kind);
    mem_w16(rec + 2, (u16)frames);
}

// N64 0x8001BB84: one frame of the ring's bounce and the arena's scenery. The ring bounce (target 0x8007CE88,
// height 0x8007CE8C, step 0x8007CE90) moves the height by the step until it is within 0.1 of the target; then the
// target flips to -0.3 x itself and the step becomes (target - height) / 6, or, once |target| < 0.1, all three are
// cleared. The ring node (0x80075C90) is raised to the height and its tree updated. In a cage match (0x8007CE84 = 1)
// a fade level 0-192 (`a`, or from the camera's ground distance when `a` < 0) and a wobble (+-2 while the countdown
// 0x8007CE86 runs) are written into two sets of scenery vertices when either changed. Then backdrop_animate.
// - |target - height| > 0.1: height += step. Else target = -(target x 0.3) in double; |target| < 0.1 clears target,
//   height and step, else step = (target - height) x (1/6) in double.
// - mtx_set_translation(node +28, 0, height, 0); node_tree_update(node).
// - Cage: t = `a`, or (sqrt(x^2 + z^2) of the camera eye - 280) x 0.0019230769 (1/520) when `a` < 0; clamped to
//   0..1; level = (u32)(t x 192). The countdown, when nonzero, gives wobble = ((countdown & 2) << 1) - 2 and counts
//   down. If the level's low byte differs from 0x80047C10 or the wobble from 0x80047C11 (s8): the parts at 0x80077EF8
//   get func_8001BB84_vtx_pass(prev wobble, jitter, level), where jitter = 3 x (rng_main() % 3 - 1) when the previous
//   wobble is nonzero, else 0; if the wobble changed, the parts at 0x8007789C get the same pass (a new jitter) with
//   alpha 255. Then the level and the wobble are stored.
// No Mercy: ring_tick (0x8001BDDC).
void ring_tick(f32 a) {
    const u32 target = 0x8007CE88;  // f32: ring bounce target
    const u32 height = 0x8007CE8C;  // f32: ring bounce height
    const u32 step = 0x8007CE90;    // f32: ring bounce step per frame
    if (0.1 < (f64)absf_b(mem_f32(target) - mem_f32(height))) {  // 0x8004AD90
        mem_wf32(height, mem_f32(height) + mem_f32(step));
    } else {
        const f32 to = (f32)(-((f64)mem_f32(target) * 0.3));  // 0x8004AD98
        mem_wf32(target, to);
        if ((f64)absf_b(to) < 0.1) {
            mem_w32(target, 0);
            mem_w32(height, 0);
            mem_w32(step, 0);
        } else {
            mem_wf32(step, (f32)((f64)(mem_f32(target) - mem_f32(height)) * 0.16666666666666666));  // 0x8004ADA0
        }
    }
    {
        // mtx_set_translation(0x80075CAC = ring node 0x80075C90 +28, 0, height, 0): the matrix lives in RDRAM, so
        // it is copied through a host temporary (only elements 12-14 change). a2 is the raw word at the height.
        const u32 m = 0x80075CAC;
        f32 hm[16];
        for (u32 k = 0; k < 16; k++)
            hm[k] = mem_f32(m + 4 * k);
        mtx_set_translation(hm, 0.0f, mem_f32(height), 0.0f);
        for (u32 k = 0; k < 16; k++)
            mem_wf32(m + 4 * k, hm[k]);
    }
    node_tree_update(0x80075C90);  // the ring's render nodes

    if (mem_s16(0x8007CE84) == 1) {  // a cage match
        f32 eye_x, t, eye_z;          // sp+16, sp+20, sp+24 (sp+20 receives the eye's y, then t)
        if ((f64)a < 0.0) {
            camera_eye_get(&eye_x, &t, &eye_z);
            const f32 dist = sqrtf_n64(eye_x * eye_x + eye_z * eye_z);
            const f32 off = (f32)((f64)dist - 280.0);                // 0x8004ADA8
            t = (f32)((f64)off * 0.0019230769230769232);              // 0x8004ADB0
        } else {
            t = a;
        }
        if ((f64)t < 0.0)
            t = 0.0f;  // sw zero
        else if (1.0 < (f64)t)  // 0x8004ADB8
            t = 1.0f;
        // (u32)(t x 192.0) through the compiler's double -> unsigned sequence.
        const f64 scaled = (f64)t * 192.0;  // 0x8004ADC0
        u32 level;
        if (2147483648.0 <= scaled)  // 0x8004ADC8
            level = (u32)(s32)(scaled - 2147483648.0) | 0x80000000u;
        else
            level = (u32)(s32)scaled;

        s32 wobble = 0;  // s3
        const s16 countdown = mem_s16(0x8007CE86);
        if (countdown != 0) {
            wobble = (((s32)countdown & 2) << 1) - 2;
            mem_w16(0x8007CE86, (u16)((s32)countdown - 1));
        }

        if ((level & 0xFF) != mem_u8(0x80047C10) || (s32)(s8)wobble != (s32)mem_s8(0x80047C11)) {
            // First set: alpha = the level.
            s32 prev = (s8)mem_u8(0x80047C11);  // s0: the previous wobble
            s32 jitter = 0;                     // t1
            if (prev != 0)
                jitter = ((s32)rng_main() % 3 - 1) * 3;
            func_8001BB84_vtx_pass(0x80077EF8, prev, jitter, (u8)level);

            // Second set, only when the wobble changed: alpha 255.
            prev = mem_s8(0x80047C11);
            if ((s32)(s8)wobble != prev) {
                jitter = 0;
                if (prev != 0)
                    jitter = ((s32)rng_main() % 3 - 1) * 3;
                func_8001BB84_vtx_pass(0x8007789C, prev, jitter, 255);
            }
            mem_w8(0x80047C10, (u8)level);
            mem_w8(0x80047C11, (u8)wobble);
        }
    }
    backdrop_animate();
}
}  // namespace wm2000
