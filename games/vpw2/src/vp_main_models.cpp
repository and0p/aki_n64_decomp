// vp_main_models.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_main_models.cpp; checked against the
// machine code only.
#include "vp_funcs.h"
#include "vp_libultra.h"

namespace vpw2 {

// N64 0x80014730: sets up wrestler `slot`'s model for roster `name` / `bank` (the costume).
// No Mercy: wrestler_model_load (0x800140B4). Much shorter: 25 render nodes (No Mercy 28); pool sizes 800 / 1192
// (No Mercy 900 / 1300); no name-bank store, no context-2 appearance overrides, no area-reload copy, no face-buffer
// frees and no draw flag; the first-call reset clears two 25-entry per-slot arrays No Mercy does not have, and
// lacks No Mercy's slot-indexed face-buffer bug.
// - The first call (u16 0x8004088C non-zero, cleared here) resets every slot i 0-3: the two name halfwords -1, byte
//   0x8007F698[i] -1, 0x8009D5D5[i] 0, the spirit copy 0x800A3178[i] 50, 25 words at 0x8007F438 + 100 i and 25
//   halfwords at 0x8007F5C8 + 50 i cleared, the pool record's buffer words (+0, +8) 0, the costume 0.
// - Records the name twice; inits the slot's 25 render nodes (node_sprite_init kind 4 at the origin with part record
//   k, node_attach_display vertex count 0); allocates the pool (800, 1192); sets the costume.
// - The appearance on the stack: profile_appearance + appearance_unpack for a roster name > 0, else appearance_fixed
//   (zeroes it); byte 54 cleared either way.
// - wrestler_model_build builds the model with profile_byte1(name); model_record_nop and model_load_parts (0, then 1) on the slot's
//   624-byte record; limb_shadows_init on the slot's secondary nodes and parts.
void wrestler_model_load(s32 slot, s32 name, s32 bank) {
    u8 app[64];  // sp+24: the appearance (byte 54 at sp+78)
    if (mem_u16(0x8004088C) != 0) {  // u16: non-zero until the first wrestler_model_load (No Mercy A_MODELS_FIRST)
        mem_w16(0x8004088C, 0);
        for (u32 i = 0; i < 4; i++) {
            mem_w16(0x8007F430 + 2u * i, 0xFFFF);  // s16[4]: roster name id (No Mercy A_NAME_ID)
            mem_w16(0x8007F690 + 2u * i, 0xFFFF);  // s16[4]: the second name copy (No Mercy A_NAME_ID2)
            mem_w8(0x8007F698 + i, 0xFF);          // u8[4]: ? (No Mercy's reset sets A_NAME_BANK and A_MODEL_LOAD_STEP to 0xFF)
            mem_w8(0x8009D5D5 + i, 0);             // u8[4]: ? (No Mercy A_SLOT_10D9)
            mem_w8(0x800A3178 + i, 50);            // u8[4]: the spirit shown (No Mercy A_SPIRIT_COPY)
            for (u32 k = 0; k < 25; k++) {
                mem_w32(0x8007F438 + 100u * i + 4u * k, 0);  // u32[4][25]: ? one word per render node
                mem_w16(0x8007F5C8 + 50u * i + 2u * k, 0);   // u16[4][25]: ? one halfword per render node (wrestler_model_build reads it)
            }
            mem_w32(0x80079EC8 + 16u * i, 0);      // the slot's display-list pool: Vtx buffer (No Mercy A_PAIRS)
            mem_w32(0x80079ED0 + 16u * i, 0);      // ... Gfx buffer
            mem_w16(0x80079EBC + 2u * i, 0);       // s16[4]: the costume (No Mercy A_COSTUME)
        }
    }
    s32 s = (s16)slot;
    u32 part = 0x800A0740 + 1300u * (u32)s;   // the slot's 25 part records of 52 bytes (No Mercy A_PARTS)
    u32 node = A_MODEL_NODES + 5500u * (u32)s;
    mem_w16(0x8007F430 + 2u * (u32)s, (u16)name);
    mem_w16(0x8007F690 + 2u * (u32)s, (u16)name);
    for (u32 k = 0; k < 25; k++) {
        node_sprite_init(node, part, 4, 0.0f, 0.0f, 0.0f);
        node_attach_display(node, 0);
        part += 52;
        node += 220;
    }
    gfx_pool_alloc(0x80079EC8 + 16u * (u32)s, 800, 1192);
    mem_w16(0x80079EBC + 2u * (u32)s, (u16)bank);
    if ((s16)name > 0)
        appearance_unpack(profile_appearance((s16)name, (s16)bank), app);
    else
        appearance_fixed((s16)name, (s16)bank, app);
    app[54] = 0;
    s16 pb = profile_byte1((s16)name);
    wrestler_model_build((s16)s, app, pb);
    u32 rec = 0x800A35D0 + 624u * (u32)s;  // the slot's 624-byte model record (No Mercy A_RECORDS)
    model_record_nop(rec);
    model_load_parts(rec, (s16)s, 0);
    model_load_parts(rec, (s16)s, 1);
    limb_shadows_init(0x8007AF70 + 4400u * (u32)s, 0x80079F30 + 1040u * (u32)s);  // secondary nodes / parts
}

// N64 0x80014F24: sets the draw-mode byte (+24) of the slot's render nodes 1-24 to `mode` (bit 0x80 hides;
// wrestler_model_visible passes node 1's byte with that bit set or cleared); node 20 is forced to 0x80 when its word
// +0 is 0. Then the secondary nodes 1-19 (0x8007AF70 + 4400 x slot) copy their model
// node's byte where 0x8003FF24[k] is non-zero, else get 0x80.
// No Mercy: wrestler_nodes_mode_set (0x80014E44). 25 nodes a slot (No Mercy 28, nodes 1-27); node 4 is not forced
// to 0x80; node 20's test reads its word +0.
void wrestler_nodes_mode_set(s32 slot, u8 mode) {
    s32 s = (s16)slot;
    u32 nodes = A_MODEL_NODES + 5500u * (u32)s;
    for (u32 k = 1; k < 25; k++)
        mem_w8(nodes + 220u * k + 24, mode);
    if (mem_u32(nodes + 220u * 20) == 0)  // 0x80093A30: node 20's word +0 (No Mercy tests the parent)
        mem_w8(nodes + 220u * 20 + 24, 128);
    u32 second = 0x8007AF70 + 4400u * (u32)s;  // the slot's 20 secondary nodes (No Mercy A_SECOND_NODES)
    for (u32 k = 1; k < 20; k++) {
        if (mem_u8(0x8003FF24 + k) != 0)  // u8[20]: per limb, has a shadow (No Mercy A_SHADOW_COPY)
            mem_w8(second + 220u * k + 24, mem_u8(nodes + 220u * k + 24));
        else
            mem_w8(second + 220u * k + 24, 128);
    }
}

// N64 0x80014AAC: frees wrestler `slot`'s model.
// No Mercy: wrestler_model_free (0x80014678). The buffers freed and their layout differ:
// - The name ids 0x8007F430 / 0x8007F690 (+2 x slot) to -1; no bank byte is written.
// - The slot's 25 per-node buffer words (0x8007F438 + 100 x slot): each nonzero one heap_free'd and cleared, with its
//   halfword at 0x8007F5C8 + 50 x slot (No Mercy frees two A_FACE_BUFS words at the end instead).
// - 25 render nodes (220 bytes) with their part records (52 bytes, 0x800A0740 + 1300 x slot): node_buffers_free
//   (No Mercy 28).
// - When the slot byte 0x8009D5D5 is 1: ptr_pair_free(0x80079F08 + 8 x slot) (not in No Mercy).
// - limb_shadows_free of the secondary nodes / parts, then gfx_pool_free of the slot's pool.
void wrestler_model_free(s32 slot) {
    s32 s = (s16)slot;
    mem_w16(0x8007F430 + 2u * (u32)s, 0xFFFF);  // s16[4]: roster name id (No Mercy A_NAME_ID)
    mem_w16(0x8007F690 + 2u * (u32)s, 0xFFFF);  // s16[4]: the second name copy (No Mercy A_NAME_ID2)
    u32 buf = 0x8007F438 + 100u * (u32)s;   // u32[4][25]: ? one heap buffer per render node
    u32 half = 0x8007F5C8 + 50u * (u32)s;   // u16[4][25]: ? one halfword per render node
    for (u32 k = 0; k < 25; k++) {
        u32 p = mem_u32(buf);
        if (p != 0) {
            heap_free(p);
            mem_w32(buf, 0);
            mem_w16(half, 0);
        }
        half += 2;
        buf += 4;
    }
    u32 part = 0x800A0740 + 1300u * (u32)s;  // the slot's 25 part records of 52 bytes (No Mercy A_PARTS)
    u32 node = A_MODEL_NODES + 5500u * (u32)s;
    for (u32 k = 0; k < 25; k++) {
        node_buffers_free(node, part);
        part += 52;
        node += 220;
    }
    if (mem_s8(0x8009D5D5 + (u32)s) == 1)  // u8[4]: ? (No Mercy A_SLOT_10D9)
        ptr_pair_free(0x80079F08 + 8u * (u32)s);
    limb_shadows_free(0x8007AF70 + 4400u * (u32)s, 0x80079F30 + 1040u * (u32)s);  // secondary nodes / parts
    gfx_pool_free(0x80079EC8 + 16u * (u32)s);  // the slot's display-list pool (No Mercy A_PAIRS)
}

// N64 0x80014C70: 1 when the point (x, z) is within 280 of the centre on both axes (|x| < 280 and |z| < 280,
// double compares against 0x8004AB00), else 0.
// No Mercy: point_in_ring_area (0x800147DC). No arena test and no match-context split: one limit, 280, and the
// answer does not depend on the arena.
s32 point_in_ring_area(f32 x, f32 z) {
    if (!((f64)absf_b(x) < 280.0))
        return 0;
    if ((f64)absf_b(z) < 280.0)
        return 1;
    return 0;
}

// N64 0x80015168: picks a node's draw mode byte (+24) from its point (x, y, z): 4 inside the ring (|x|, |z| < 224,
// f32 compares), or at height >= 90 within 230 (f32 compares). Otherwise the quadrant
// q = (x + z < 0 ? 2 : 0) | (x - z < 0 ? 1 : 0) (double compares) is looked up with barrier_side_get; at height
// >= 90 with |x|, |z| < 280 (point_in_ring_area inlined, double compares) the byte is 2 for a nonzero entry, else
// 1; otherwise it is barrier_side_get's value.
// No Mercy: node_draw_mode_pick (0x800151A0). No arena test (No Mercy gives 4 outside a ring arena); the 224 / 230
// compares are single precision; the 280 test is inline and has no arena test either.
void node_draw_mode_pick(u32 node, f32 x, f32 y, f32 z) {
    u32 mode;
    bool inside = absf_b(x) < 224.0f && absf_b(z) < 224.0f;  // f32 compares
    if (!inside && 90.0 <= (f64)y)  // 0x8004AB08
        inside = absf_b(x) < 230.0f && absf_b(z) < 230.0f;  // f32 compares
    if (inside) {
        mode = 4;
    } else {
        s32 q = ((f64)(x + z) < 0.0) ? 2 : 0;
        s32 b = ((f64)(x - z) < 0.0) ? 1 : 0;
        q |= b;
        if (90.0 <= (f64)y) {  // 0x8004AB10
            s32 near_ring = 0;
            if ((f64)absf_b(x) < 280.0) {  // 0x8004AB18
                near_ring = (f64)absf_b(z) < 280.0 ? 1 : 0;
            }
            if (near_ring != 0)
                mode = (barrier_side_get(q) != 0) ? 2 : 1;
            else
                mode = barrier_side_get(q);
        } else {
            mode = barrier_side_get(q);
        }
    }
    mem_w8(node + 24, (u8)mode);
}

// N64 0x80014A40: places slot `slot`'s limb shadows (limb_shadows_place on its secondary nodes 0x8007AF70 + 4400 x
// slot with the two heights) and updates that node tree.
void wrestler_model_update(s32 slot, f32 a1, f32 a2) {
    s16 s = (s16)slot;
    u32 nodes = 0x8007AF70 + 4400 * s;  // the slot's secondary node tree
    limb_shadows_place(nodes, s, a1, a2);
    node_tree_update(nodes);
}

// N64 0x80014CE0: (re)builds slot `slot`'s model from the appearance `app`.
// - The 25 per-node palette copies (0x8007F438 / 0x8007F5C8) are freed and cleared.
// - The display-list pool (0x80079EC8 + 16 x slot) is reset; model_record_build fills the slot's 624-byte model record
//   (0x800A35D0) from the appearance; model_nodes_build, model_part_bounds.
// - The profile byte (128 when >= 256 unsigned) goes to 0x80079EAC[slot]; model_scale_apply; model_build_set with
//   the appearance's byte 0, which is also kept in 0x80079EB4[slot].
void wrestler_model_build(s16 slot, u8 *app, s16 profile_byte) {
    if (app == nullptr)  // the original tests the appearance address a1 against 0 (0x80014D08)
        return;
    for (u32 k = 0; k < 25; k++) {
        u32 word = 0x8007F438 + 100 * slot + 4 * k;
        if (mem_u32(word) != 0) {
            heap_free(mem_u32(word));
            mem_w32(word, 0);
            mem_w16(0x8007F5C8 + 50 * slot + 2 * k, 0);
        }
    }
    gfx_pool_reset(0x80079EC8 + 16 * slot);
    u32 rec = 0x800A35D0 + 624 * slot;  // the slot's 624-byte model record
    model_record_build(app, rec);
    model_nodes_build(rec, slot);
    model_part_bounds(slot);
    s16 profile = profile_byte;
    if ((u16)profile >= 256)
        profile = 128;
    mem_w16(0x80079EAC + 2 * slot, (u16)profile);  // s16[4]: ? the model profile byte
    model_scale_apply(slot);
    model_build_set(slot, (s8)app[0]);
    mem_w16(0x80079EB4 + 2 * slot, (u16)(s16)(s8)app[0]);  // s16[4]: the model build type
}

// N64 0x8001504C: unless the slot's render node 1 is hidden (draw byte +24 bit 0x80), places the slot's shadow
// nodes 1-19 under the model joints 1-19 (node_draw_mode_pick with the joint's world point, x negated) and copies
// draw bytes: node 5's to nodes 20 and 21, and nodes 22-24 take the draw byte of the node their word +0 points to.
void wrestler_node_modes_pick(s32 slot) {
    s16 s = (s16)slot;
    u32 nodes = A_MODEL_NODES + 5500 * s;
    if (mem_u8(nodes + 244) & 0x80)
        return;
    u32 node = nodes + 220;
    for (u32 j = 1; j < 20; j++) {
        u32 pt = A_MODEL_JOINT_PT_A_WORLD + 2480 * s + 124 * j;
        f32 x = mem_f32(pt + 0);
        node_draw_mode_pick(node, -x, mem_f32(pt + 4), mem_f32(pt + 8));
        node += 220;
    }
    u8 mode = mem_u8(nodes + 1124);  // node 5's draw byte
    mem_w8(nodes + 4424, mode);      // node 20
    mem_w8(nodes + 4644, mode);      // node 21
    u32 n = nodes;
    for (u32 k = 0; k < 3; k++) {
        u32 src = mem_u32(n + 4840);  // node 22 + k: its word +0, a node
        if (src != 0)
            mem_w8(n + 4864, mem_u8(src + 24));
        n += 220;
    }
}

// N64 0x8001A89C: does nothing (jr ra). wrestler_model_load calls it with the slot's 624-byte model record.
void model_record_nop(u32 rec) {
    (void)rec;
}

}  // namespace vpw2
