// rv_main_models.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_main_models.cpp; checked
// against the machine code only.
#include "rv_funcs.h"
#include "rv_libultra.h"

namespace revenge {

// N64 0x8000C91C: sets up wrestler `slot`'s model for roster word `name` (bank in bits 8-12, index in bits 0-4).
// No Mercy: wrestler_model_load (0x800140B4). Largely different: no appearance build (profile_appearance /
// appearance_fixed / wrestler_model_build), no face buffers, no context-2 overrides, no draw flag; 23 render nodes
// (node_sprite_init) instead of 28; pool sizes 700 / 1200 (No Mercy 900 / 1300); two clamped selectors (b37 against
// a per-kind limit, b36 against the costume list's length) and two s8 values (b39, b40) are recorded; the parts
// are built by model_nodes_build / model_load_parts x2 / model_part_bounds / model_scale_apply.
// - The first call (u16 0x80036746 nonzero, cleared here) resets every slot i 0-3: the name words 0x8006A2A4,
//   0x8007DFBC, 0x8007DFB0 and 0x800566E0 to -1, byte 0x800706A4 to 0, byte 0x80075468 to 50, byte 0x800566E8 to
//   0xFF, the 23 part buffer words (0x8007C438) and u16s (0x8007C318), the three u16s at 0x80075440 and the pool's
//   two buffer words (0x8007C3D0).
// - Looks up the roster entry: kind = u16 0x80031998[bank][index - 1] & 0x7F, costume list =
//   0x80032B44[bank][index - 1] (a zero-terminated word list). b37 is kept when below the s16 limit
//   0x8003673C[kind], else 0; b36 when below the list's length, else 0.
// - Records name, b37, b36 and the name copy, then the costume record's +22 u16, b39 and b40 at 0x80075440 + 6 x slot.
// - Inits the 23 render nodes with their part records (kind 4 at the origin), allocates the pool (700, 1200),
//   builds and loads the model, and inits the secondary nodes (limb_shadows_init).
void wrestler_model_load(s32 slot, s32 name, u8 b37, u8 b36, s8 b38, s8 b39, s8 b40) {
    (void)b38;  // the fifth argument (sp+16) is not read
    if (mem_u16(0x80036746u) != 0) {  // first call ever
        mem_w16(0x80036746u, 0);
        for (u32 i = 0; i < 4; i++) {
            mem_w16(0x8006A2A4u + 2 * i, 0xFFFF);  // the roster name word (No Mercy's A_NAME_ID)
            mem_w16(0x8007DFBCu + 2 * i, 0xFFFF);  // the clamped b37
            mem_w16(0x8007DFB0u + 2 * i, 0xFFFF);  // the clamped b36 (costume)
            mem_w8(0x800706A4u + i, 0);            // the slot's torn-mask byte
            mem_w8(0x80075468u + i, 50);           // No Mercy's A_SPIRIT_COPY
            mem_w16(0x800566E0u + 2 * i, 0xFFFF);  // the name copy (No Mercy's A_NAME_ID2)
            mem_w8(0x800566E8u + i, 0xFF);
            for (u32 j = 0; j < 23; j++) {
                mem_w32(0x8007C438u + 92 * i + 4 * j, 0);  // the parts' buffer words
                mem_w16(0x8007C318u + 46 * i + 2 * j, 0);  // the parts' u16s
            }
            for (u32 j = 0; j < 3; j++)
                mem_w16(0x80075440u + 6 * i + 2 * j, 0);
            mem_w32(0x8007C3D0u + 16 * i, 0);      // the pool's Vtx buffer
            mem_w32(0x8007C3D0u + 8 + 16 * i, 0);  // the pool's Gfx buffer
        }
    }
    u32 bank4 = ((u32)name >> 6) & 0x7C;  // 4 x bits 8-12
    u32 kinds = mem_u32(0x80031998u + bank4);
    u32 index = (u32)(name & 0x1F) - 1;
    u32 lists = mem_u32(0x80032B44u + bank4);
    u32 kind = mem_u16(kinds + 2 * index) & 0x7F;
    u32 list = mem_u32(lists + 4 * index);
    s32 limit = mem_s16(0x8003673Cu + 2 * kind);
    u32 sel37 = (s32)(s16)b37 < limit ? (u32)b37 : 0;
    s32 count = 0;
    if (mem_u32(list) != 0) {
        u32 p = list;
        do {
            p += 4;
            count++;
        } while (mem_u32(p) != 0);
    }
    u32 sel36 = (s32)(s16)b36 < (s32)(s16)count ? (u32)b36 : 0;
    s32 s = (s16)slot;
    mem_w16(0x8006A2A4u + 2 * (u32)s, (u16)name);
    mem_w16(0x8007DFBCu + 2 * (u32)s, (u16)sel37);
    mem_w16(0x8007DFB0u + 2 * (u32)s, (u16)sel36);
    mem_w16(0x800566E0u + 2 * (u32)s, mem_u16(0x8006A2A4u + 2 * (u32)s));
    // the costume record: the list (looked up again from the stored name) at the stored selector
    u32 nm = mem_u16(0x8006A2A4u + 2 * (u32)s);
    s32 costume = mem_s16(0x8007DFB0u + 2 * (u32)s);
    u32 clist = mem_u32(mem_u32(0x80032B44u + ((nm >> 6) & 0x7C)) + 4 * ((nm & 0x1F) - 1));
    u32 part = 0x80073EB0u + 1012 * (u32)s;  // the slot's 23 part records (44 bytes)
    u32 node = A_MODEL_NODES + 5060 * (u32)s;
    u32 rec = mem_u32(clist + 4 * (u32)costume);
    u16 v22 = mem_u16(rec + 22);
    mem_w16(0x80075442u + 6 * (u32)s, (u16)(s16)b39);
    mem_w16(0x80075444u + 6 * (u32)s, (u16)(s16)b40);
    mem_w16(0x80075440u + 6 * (u32)s, v22);
    for (u32 k = 0; k < 23; k++) {
        node_sprite_init(node, part, 4, 0.0f, 0.0f, 0.0f);
        part += 44;
        node += 220;
    }
    s16 ss = (s16)slot;
    gfx_pool_alloc(0x8007C3D0u + 16 * (u32)(s32)ss, 700, 1200);
    model_nodes_build(ss);
    model_load_parts(ss, 0);
    model_load_parts(ss, 1);
    model_part_bounds(ss);
    model_scale_apply(ss);
    limb_shadows_init(0x800517D0u + 5060 * (u32)(s32)ss, 0x80050800u + 1012 * (u32)(s32)ss);
}

// N64 0x8000CD84: frees wrestler `slot`'s model: the name words to -1, the 23 part buffers (and their u16s), each
// of the 23 render nodes with its part record (node_buffers_free), the torn-mask face pair when the slot's byte
// is 1, the secondary nodes (limb_shadows_free) and the pool (gfx_pool_free).
// No Mercy: wrestler_model_free (0x80014678). Four name words reset (0x8006A2A4, 0x8007DFBC, 0x8007DFB0,
// 0x800566E0) and no bank byte; frees the 23 part buffers at 0x8007C438 (zeroing their u16 at 0x8007C318);
// 23 nodes, not 28; frees the 0x80070458 pair (ptr_pair_free) when 0x800706A4[slot] == 1; no face buffers;
// the pool is freed last.
void wrestler_model_free(s16 slot) {
    s32 s = slot;
    u32 half = 0x8007C318u + 46 * (u32)s;  // the parts' u16s
    u32 buf = 0x8007C438u + 92 * (u32)s;   // the parts' buffer words
    mem_w16(0x8006A2A4u + 2 * (u32)s, 0xFFFF);
    mem_w16(0x8007DFBCu + 2 * (u32)s, 0xFFFF);
    mem_w16(0x8007DFB0u + 2 * (u32)s, 0xFFFF);
    mem_w16(0x800566E0u + 2 * (u32)s, 0xFFFF);
    for (u32 k = 0; k < 23; k++) {
        if (mem_u32(buf) != 0) {
            heap_free(mem_u32(buf));
            mem_w32(buf, 0);
            mem_w16(half, 0);
        }
        half += 2;
        buf += 4;
    }
    u32 part = 0x80073EB0u + 1012 * (u32)s;
    u32 node = A_MODEL_NODES + 5060 * (u32)s;
    for (u32 k = 0; k < 23; k++) {
        node_buffers_free(node, part);
        part += 44;
        node += 220;
    }
    if (mem_s8(0x800706A4u + (u32)s) == 1)  // the slot's torn-mask byte
        ptr_pair_free(0x80070458u + 8 * (u32)s);
    limb_shadows_free(0x800517D0u + 5060 * (u32)s, 0x80050800u + 1012 * (u32)s);
    gfx_pool_free(0x8007C3D0u + 16 * (u32)s);
}

// N64 0x8000D238: sets the draw mode byte (+24) of the slot's render nodes 1-22 to `mode`; node 20 is forced to
// 0x80 (hidden) when it has no parent (+0 zero). Then the secondary nodes 1-19 (0x800517D0 + 5060 x slot) copy their
// model node's byte where the byte table 0x80030894[k] is nonzero, else get 0x80.
// No Mercy: wrestler_nodes_mode_set (0x80014E44). Nodes 1-22 (23 per slot) instead of 1-27; node 4 is not forced
// to 0x80.
void wrestler_nodes_mode_set(s32 slot, u8 mode) {
    s32 s = (s16)slot;
    u32 base = 5060 * (u32)s;
    for (u32 k = 1; k < 23; k++)
        mem_w8(A_MODEL_NODES + base + 220 * k + 24, mode);
    if (mem_u32(A_MODEL_NODES + base + 220 * 20) == 0)  // node 20's +0 word
        mem_w8(A_MODEL_NODES + base + 220 * 20 + 24, 128);
    for (u32 k = 1; k < 20; k++) {
        u32 second = 0x800517D0u + base + 220 * k + 24;  // secondary node k's mode byte
        if (mem_u8(0x80030894u + k) != 0)
            mem_w8(second, mem_u8(A_MODEL_NODES + base + 220 * k + 24));
        else
            mem_w8(second, 128);
    }
}

// N64 0x8000CF64: 1 when the point (x, z) is within 280 of the centre on both axes (|x|, |z| < 280.0, double
// compares), else 0.
// No Mercy: point_in_ring_area (0x800147DC). No arena test at all (No Mercy also needs a ring arena: id under 10,
// or arena_scenery_shown in context 3 (story and entrances), or arena 30 in any other, a match too)
// and one limit (280.0 at 0x8003B1C0) for every context.
s32 point_in_ring_area(f32 x, f32 z) {
    const f64 lim = 280.0;  // 0x8003B1C0
    if (!((f64)absf_b(x) < lim))
        return 0;
    if ((f64)absf_b(z) < lim)
        return 1;
    return 0;
}

// N64 0x8000D424: picks a node's draw mode byte (+24) from the point (x, y, z): 4 inside the ring (|x|, |z| < 224)
// or, at height y >= 90, within 230. Otherwise the quadrant q = (x + z < 0 ? 2 : 0) | (x - z < 0 ? 1 : 0)
// (double compares) is looked up with barrier_side_get; at height >= 90 within 280 on both axes the byte is 5 for a
// nonzero entry, else 1; elsewhere it is the entry itself.
// No Mercy: node_draw_mode_pick (0x800151A0). No arena test (No Mercy gives 4 outside a ring arena), the 280 test is
// written inline (No Mercy calls point_in_ring_area) and the high value is 5 where No Mercy's is 2. Same order of
// tests and float precision otherwise.
void node_draw_mode_pick(u32 node, f32 x, f32 y, f32 z) {
    u8 mode;
    f32 lim = 224.0f;
    if (absf_b(x) < lim && absf_b(z) < lim) {
        mode = 4;
        goto store;
    }
    if (90.0 <= (f64)y) {  // 0x8003B1C8
        lim = 230.0f;
        if (absf_b(x) < lim && absf_b(z) < lim) {
            mode = 4;
            goto store;
        }
    }
    {
        s32 q = ((f64)(x + z) < 0.0) ? 2 : 0;
        s32 b = ((f64)(x - z) < 0.0) ? 1 : 0;
        q |= b;
        if (90.0 <= (f64)y) {  // 0x8003B1D0
            const f64 ring = 280.0;  // 0x8003B1D8
            s32 inside = 0;
            if ((f64)absf_b(x) < ring && (f64)absf_b(z) < ring)
                inside = 1;
            if (inside != 0) {
                mode = (barrier_side_get(q) != 0) ? 5 : 1;
                goto store;
            }
        }
        mode = (u8)barrier_side_get(q);
    }
store:
    mem_w8(node + 24, mode);
}

// N64 0x8000CD18: places wrestler `slot`'s secondary (shadow) nodes (0x800517D0 + 5060 x slot) with
// limb_shadows_place(nodes, slot, y_a, y_b) and updates their render tree (node_tree_update). y_a and y_b are the
// ring's and the outside floor's heights (match_setup and match_draw pass 90 and 0).
// No Mercy: wrestler_model_update (0x80014494).
void wrestler_model_update(s32 slot, f32 y_a, f32 y_b) {
    const u32 nodes = 0x800517D0 + 5060 * (u32)(s32)(s16)slot;
    limb_shadows_place(nodes, (s16)slot, y_a, y_b);
    node_tree_update(nodes);
}

// N64 0x8000D324: unless wrestler `slot`'s node 1 is hidden (mode byte bit 0x80), places its nodes 1-19 from
// the model block's joint records 1-19 (node_draw_mode_pick(node, -world x, world y, world z) of point a, +0x54)
// and copies the mode byte of node 5 to node 20, node 8 to 21 and node 15 to 22.
// No Mercy: wrestler_node_modes_pick (0x80014F5C).
void wrestler_node_modes_pick(s32 slot) {
    const s32 s = (s16)slot;
    const u32 nodes = A_MODEL_NODES + 5060 * (u32)s;
    if (mem_u8(nodes + 244) & 0x80)  // node 1's mode byte
        return;
    u32 joint = A_MODELS + 2852 * (u32)s + 124;  // joint record 1
    u32 node = nodes + 220;
    for (u32 k = 1; k < 20; k++) {
        const f32 x = mem_f32(joint + 0x54);
        const f32 y = mem_f32(joint + 0x58);
        const f32 z = mem_f32(joint + 0x5C);
        node_draw_mode_pick(node, -x, y, z);
        joint += 124;
        node += 220;
    }
    const u8 m5 = mem_u8(nodes + 1124);
    const u8 m8 = mem_u8(nodes + 1784);
    const u8 m15 = mem_u8(nodes + 3324);
    mem_w8(nodes + 4424, m5);
    mem_w8(nodes + 4644, m8);
    mem_w8(nodes + 4864, m15);
}

// N64 0x8000CFD4: reloads wrestler `slot`'s model for roster word `name` (bank in bits 8-12, index in bits 0-4)
// in place: wrestler_model_load's lookups and records without its first-call reset, node inits or pool
// allocation.
// - b37 is kept when below the s16 limit 0x8003673C[kind] (kind = u16 0x80031998[bank][index - 1] & 0x7F),
//   else 0; b36 when below the costume list's length (0x80032B44[bank][index - 1], zero-terminated), else 0.
// - Records name (0x8006A2A4), b37 (0x8007DFBC), b36 (0x8007DFB0), the name copy (0x800566E0), then the costume
//   record's +22 u16, b39 and b40 at 0x80075440 + 6 x slot.
// - Frees the 23 part buffers (word 0x8007C438[slot][k], u16 0x8007C318[slot][k] cleared), empties the pool
//   (gfx_pool_reset(0x8007C3D0 + 16 x slot)) and rebuilds: model_nodes_build, model_part_bounds, model_scale_apply.
void wrestler_model_reload(s32 slot, s32 name, u8 b37, u8 b36, s8 b38, s8 b39, s8 b40) {
    (void)b38;  // the fifth argument (sp+16) is not read
    const u32 bank4 = ((u32)name >> 6) & 0x7C;  // 4 x bits 8-12
    const u32 index = (u32)(name & 0x1F) - 1;
    const u32 kind = mem_u16(mem_u32(0x80031998u + bank4) + 2u * index) & 0x7F;
    const s32 limit = mem_s16(0x8003673Cu + 2u * kind);
    const u32 sel37 = (s32)(s16)b37 < limit ? (u32)b37 : 0;
    u32 list = mem_u32(mem_u32(0x80032B44u + bank4) + 4u * index);
    s32 count = 0;
    if (mem_u32(list) != 0) {
        do {
            list += 4;
            count++;
        } while (mem_u32(list) != 0);
    }
    const u32 sel36 = (s32)(s16)b36 < (s32)(s16)count ? (u32)b36 : 0;
    const s32 s = (s16)slot;
    mem_w16(0x8006A2A4u + 2u * (u32)s, (u16)name);   // the roster word
    mem_w16(0x8007DFBCu + 2u * (u32)s, (u16)sel37);  // the clamped b37
    mem_w16(0x8007DFB0u + 2u * (u32)s, (u16)sel36);  // the clamped b36 (costume)
    mem_w16(0x800566E0u + 2u * (u32)s, mem_u16(0x8006A2A4u + 2u * (u32)s));  // the name copy
    const u32 nm = mem_u16(0x8006A2A4u + 2u * (u32)s);
    const u32 clist = mem_u32(mem_u32(0x80032B44u + ((nm >> 6) & 0x7C)) + 4u * ((nm & 0x1F) - 1));
    const u32 costume = mem_u32(clist + (u32)((s32)mem_s16(0x8007DFB0u + 2u * (u32)s) * 4));
    u32 lens = 0x8007C318u + 46u * (u32)s;   // A_GENERIC_MOVES+0x5A0: the parts' u16s
    u32 bufs = 0x8007C438u + 92u * (u32)s;   // A_GENERIC_MOVES+0x6C0: the parts' buffer words
    const u16 v22 = mem_u16(costume + 22);
    mem_w16(0x80075442u + 6u * (u32)s, (u16)(s16)b39);
    mem_w16(0x80075444u + 6u * (u32)s, (u16)(s16)b40);
    mem_w16(0x80075440u + 6u * (u32)s, v22);
    for (u32 k = 0; k < 23; k++) {
        u32 buf = mem_u32(bufs);
        if (buf != 0) {
            heap_free(buf);
            mem_w32(bufs, 0);
            mem_w16(lens, 0);
        }
        lens += 2;
        bufs += 4;
    }
    const s16 ss = (s16)slot;
    gfx_pool_reset(0x8007C3D0u + 16u * (u32)(s32)ss);  // A_GENERIC_MOVES+0x658: the slot's display-list pool
    model_nodes_build(ss);
    model_part_bounds(ss);
    model_scale_apply(ss);
}

// N64 0x80008810: match set-up of the animation system (from match_setup). On the first call ever (u32 0x80030830
// nonzero, cleared here) reads the first four bytes of each of the 4017 animation files 3641-7657 into the u16
// pair table 0x8006A2B0 + 4 x (file - 3641) (frame count at +2). Then loads the animation record file 527
// (A_ANIM_RECORDS), sets up the four slots' 252-byte animation stream records (0x800706A8) with a 25088-byte stream
// buffer each, their three message queues and their rope bytes, builds 19 translation matrices from the byte pairs at
// 0x800307C2, opens the cartridge's PI handle and turns animation sounds on.
// - First call: a 4-byte buffer; for files 3641-7657: file_lookup, rom_dma 4 bytes from the file's ROM address,
//   its two u16s to 0x8006A2B0 + 4 x i / +2, anim_frame_count(file) (result unused); the buffer is freed.
// - File 527: heap_alloc(size) to A_ANIM_RECORDS, file_read into it.
// - Slots 0-3: stream buffer heap_alloc(25088) to 0x800485A0 + 4 x slot; the stream record's +0 = 1, +2 = 0,
//   +4 = -1, +0x18 = -1, +0x1A = -1; queues +0x5C (message +0x8C), +0x90 (message +0xF0), +0xA8 (message +0xF4),
//   one message each; +0xF8 = +0xFA = 0; A_LIMB_ROPE[slot][1..7] = -1 and A_LIMB_ROPE_SIDE[slot][1..7] = 0.
// - Matrices 0x80074EC0 + 64 x m (m 0-18): mtx_translate(-(f32)s8 [0x800307C2 + 2 m],
//   -(f32)s8 [0x800307C3 + 2 m], 0) (the s8 pairs at 0x800307C0, pair 0 unused).
// - osCartRomInit's handle to 0x8004859C; s16 0x8006E440 (No Mercy A_ANIM_SOUND_ON) = 1.
// No Mercy: anim_system_init (0x80011D64).
void anim_system_init() {
    if (mem_u32(0x80030830) != 0) {  // u32: the animation frame-count table still to be read
        const u32 buf = heap_alloc(4);
        for (u32 i = 0; i < 4017; i++) {
            u32 info[4];  // sp+16: file_lookup's record (info[0] the ROM address)
            file_lookup(info, (u16)(3641 + i));
            rom_dma(info[0], buf, 4);
            // per animation file from 3641, two u16 from its header (+2 the frame count)
            mem_w16(0x8006A2B0 + 4 * i, mem_u16(buf + 0));
            mem_w16(0x8006A2B2 + 4 * i, mem_u16(buf + 2));
            anim_frame_count((s16)(3641 + i));  // reads the entry back; result unused
        }
        heap_free(buf);
        mem_w32(0x80030830, 0);
    }
    u32 info[4];       // sp+32
    u32 read_info[4];  // sp+48
    file_lookup(info, 527);
    const u32 records = heap_alloc(info[2]);
    mem_w32(A_ANIM_RECORDS, records);
    file_read(read_info, 527, records);
    for (u32 slot = 0; slot < 4; slot++) {
        const u32 stream = 0x800706A8 + 252 * slot;  // the slot's animation stream record
        mem_w32(0x800485A0 + 4 * slot, heap_alloc(25088));  // the slot's stream data buffer
        mem_w16(stream + 0x00, 1);
        mem_w16(stream + 0x02, 0);
        mem_w16(stream + 0x04, 0xFFFF);
        mem_w16(stream + 0x18, 0xFFFF);
        mem_w16(stream + 0x1A, 0xFFFF);
        osCreateMesgQueue(stream + 0x5C, stream + 0x8C, 1);  // 0x80070704 / 0x80070734
        osCreateMesgQueue(stream + 0x90, stream + 0xF0, 1);  // 0x80070738 / 0x80070798
        osCreateMesgQueue(stream + 0xA8, stream + 0xF4, 1);  // 0x80070750 / 0x8007079C
        mem_w16(stream + 0xF8, 0);  // 0x800707A0
        mem_w16(stream + 0xFA, 0);  // 0x800707A2
        for (u32 j = 1; j < 8; j++) {
            mem_w8(A_LIMB_ROPE + 8 * slot + j, 0xFF);
            mem_w8(A_LIMB_ROPE_SIDE + 8 * slot + j, 0);
        }
    }
    for (u32 k = 1; k < 20; k++) {
        // 0x800307C0: s8 (x, y) pairs, pair k used for matrix k - 1; 0x80074EC0: 64-byte matrices
        const s32 px = mem_s8(0x800307C0 + 2 * k);
        const s32 py = mem_s8(0x800307C0 + 2 * k + 1);
        mtx_translate(0x80074EC0 + 64 * (k - 1), (f32)(-px), (f32)(-py), 0.0f);
    }
    mem_w32(0x8004859C, osCartRomInit());  // the cartridge's PI handle
    mem_w16(0x8006E440, 1);                // animation sounds on (No Mercy A_ANIM_SOUND_ON)
}

// N64 0x8000DC50: asks for the slot's model to be changed to `roster`. When the slot's model is loaded (step byte
// 0x800566E8[slot] < 0) and its model name id (0x800566E0[slot]) differs, stores the new id, restarts the load
// (step 0) and hides the slot's nodes (mode byte of node 1 | 0x80). Returns 1 while the slot is still loading
// (step >= 0), else 0.
// No Mercy: wrestler_model_set_costume (0x80015AAC).
u32 wrestler_model_set_name(s16 slot, s16 roster) {
    s32 s = slot;
    u32 step = 0x800566E8u + (u32)s;  // s8[4]: each slot's model-load step, -1 when loaded
    if (mem_s8(step) < 0) {
        u32 name = 0x800566E0u + 2u * (u32)s;  // s16[4]: each slot's model name id
        if ((s32)roster != (s32)mem_s16(name)) {
            mem_w16(name, (u16)roster);
            mem_w8(step, 0);
            // node 1's draw mode byte (+24) of the slot's render nodes, with the hidden bit set
            wrestler_nodes_mode_set(s, (u8)(mem_u8(A_MODEL_NODES + 5060u * (u32)s + 220u + 24u) | 0x80));
        }
    }
    return (u32)(~(s32)mem_s8(0x800566E8u + (u32)s)) >> 31;
}
}  // namespace revenge
