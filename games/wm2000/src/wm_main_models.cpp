// wm_main_models.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_main_models.cpp; checked against the
// machine code only.
#include "wm_funcs.h"
#include "wm_libultra.h"

namespace wm2000 {

// N64 0x800144C0: sets up wrestler slot's model for roster name / bank (the costume).
// No Mercy: wrestler_model_load (0x800140B4). Much simpler: 25 render nodes (No Mercy 28) and no
// node_attach_display; pair buffers (800, 1192); the appearance always comes from profile_appearance + appearance_unpack
// (no appearance_fixed path, no context-2 overrides, no blood flag); byte 51 of the appearance is cleared; the
// profile byte comes from profile_byte1(name) alone; no face buffers freed, no draw flag set; the first-call reset
// clears different tables (below) and indexes them all by i.
// - The first call (u16 0x80041ECC nonzero, cleared here) resets each slot i 0-3: name ids 0x80073800 / 0x80073A60
//   -1, byte 0x80073A68 -1, byte 0x80097496 0, the spirit copy 0x8009D9C8 50, 25 words at 0x80073808 + 100 i and
//   25 halfwords at 0x80073998 + 50 i, the pair record words +8 / +0 (0x8006E290 + 16 i), the bank 0x8006E288,
//   the halfword 0x800743C0 and the word 0x800743B0.
// - Records the name twice; inits the slot's 25 render nodes (node_sprite_init kind 4 at the origin with part
//   record k); allocates the pair buffers; records the bank.
// - Builds the 63-byte appearance on the stack, clears its byte 51 and builds the model (wrestler_model_build).
// - model_record_nullsub on the slot's 600-byte model record, loads the parts (model_load_parts 0 and 1) and inits the 20
//   secondary nodes (limb_shadows_init).
void wrestler_model_load(s32 slot, s32 name, s32 bank) {
    u8 app[64];  // sp+24: the 63-byte appearance (sp+24..sp+86)
    if (mem_u16(0x80041ECC) != 0) {  // u16: nonzero until the first call (No Mercy's A_MODELS_FIRST)
        mem_w16(0x80041ECC, 0);
        for (u32 i = 0; i < 4; i++) {
            mem_w16(0x80073800 + 2u * i, 0xFFFF);  // s16[4]: roster name id (No Mercy's A_ROSTER_NAME_ID)
            mem_w16(0x80073A60 + 2u * i, 0xFFFF);  // s16[4]: the name compared by the costume set (A_NAME_ID2)
            mem_w8(0x80073A68 + i, 0xFF);          // s8[4]: model load step, -1 = loaded (A_MODEL_LOAD_STEP)
            mem_w8(0x80097496 + i, 0);             // s8[4]: the slot has a second face pair
            mem_w8(0x8009D9C8 + i, 50);            // u8[4]: the spirit shown (No Mercy's A_SPIRIT_COPY)
            for (u32 j = 0; j < 25; j++) {
                mem_w32(0x80073808 + 100u * i + 4u * j, 0);  // u32[4][25]: heap copy of the part's palette file
                mem_w16(0x80073998 + 50u * i + 2u * j, 0);   // s16[4][25]: that copy's size / 2
            }
            mem_w32(0x8006E298 + 16u * i, 0);  // pair record +8 (No Mercy's A_PAIRS + 8)
            mem_w16(0x8006E288 + 2u * i, 0);   // s16[4]: the bank (No Mercy's A_COSTUME)
            mem_w16(0x800743C0 + 2u * i, 0);   // u16[4]: passed to mesh_morph_lerp, which does not read it
            mem_w32(0x8006E290 + 16u * i, 0);  // pair record +0 (No Mercy's A_PAIRS)
            mem_w32(0x800743B0 + 4u * i, 0);   // f32[4]: face morph position
        }
    }
    s32 s = (s16)slot;
    u32 part = 0x8009B0D0 + 1300u * (u32)s;   // 25 part records of 52 per slot (No Mercy's A_PARTS)
    u32 node = A_MODEL_NODES + 5500u * (u32)s;
    mem_w16(0x80073800 + 2u * (u32)s, (u16)name);
    mem_w16(0x80073A60 + 2u * (u32)s, (u16)name);
    for (u32 k = 0; k < 25; k++) {
        node_sprite_init(node, part, 4, 0.0f, 0.0f, 0.0f);
        part += 52;
        node += 220;
    }
    gfx_pool_alloc(0x8006E290 + 16u * (u32)s, 800, 1192);
    mem_w16(0x8006E288 + 2u * (u32)s, (u16)bank);
    appearance_unpack(profile_appearance((s16)name, (s16)bank), app);
    app[51] = 0;
    s32 pb = profile_byte1((s16)name);
    wrestler_model_build(s, app, (s16)pb);
    u32 rec = 0x8009DF90 + 600u * (u32)s;  // the slot's 600-byte model record (No Mercy's A_RECORDS, 624)
    model_record_nullsub(rec);
    model_load_parts(rec, s, 0);
    model_load_parts(rec, s, 1);
    // 20 secondary nodes of 220 / part records of 52 (No Mercy's A_SECOND_NODES / A_SECOND_PARTS)
    limb_shadows_init(0x8006F340 + 4400u * (u32)s, 0x8006E300 + 1040u * (u32)s);
}

// N64 0x80014E38: sets the draw-mode byte (+24) of the slot's render nodes 1-24 (A_MODEL_NODES + 5500 x slot,
// 220 bytes a node) to `mode` (0x80 hides); node 20 (the face) is forced to 0x80 when it has no parent (+0). Then
// the slot's limb-shadow nodes 1-19 (0x8006F340 + 4400 x slot) copy their model node's byte where the shadow kind
// 0x80041524[k] is non-zero, else get 0x80.
// No Mercy: wrestler_nodes_mode_set (0x80014E44). Nodes 1-24 here (No Mercy 1-27: 25 nodes a slot, not 28), and
// node 4 is not forced to 0x80.
void wrestler_nodes_mode_set(s32 slot, u8 mode) {
    s32 s = (s16)slot;
    u32 nodes = A_MODEL_NODES + 5500u * (u32)s;
    for (u32 k = 1; k < 25; k++)
        mem_w8(nodes + 220u * k + 24, mode);
    if (mem_u32(nodes + 220u * 20) == 0)  // node 20's parent (0x80089590)
        mem_w8(nodes + 220u * 20 + 24, 128);
    u32 shadows = 0x8006F340 + 4400u * (u32)s;  // the slot's limb-shadow nodes (limb_shadows_init)
    for (u32 k = 1; k < 20; k++) {
        if (mem_u8(0x80041524 + k) != 0)  // shadow kind per limb (No Mercy A_SHADOW_KIND)
            mem_w8(shadows + 220u * k + 24, mem_u8(nodes + 220u * k + 24));
        else
            mem_w8(shadows + 220u * k + 24, 128);
    }
}

// N64 0x800148A0: frees wrestler `slot`'s model: the name ids 0x80073800 / 0x80073A60 -1, the slot's 25 per-node
// buffers (0x80073808, heap free, cleared with their halfword at 0x80073998), the 25 render nodes with their part
// records (node_buffers_free), the pointer pair 0x8006E2D0 when the byte 0x80097496 is 1, the 20 secondary nodes
// (limb_shadows_free) and the pair buffers (gfx_pool_free).
// No Mercy: wrestler_model_free (0x80014678). 25 render nodes (No Mercy 28); no name bank write; frees the per-node
// buffer table 0x80073808 first (No Mercy has none); a ptr_pair_free gated by 0x80097496 == 1 in place of No
// Mercy's two A_FACE_BUFS frees; limb_shadows_free comes after that.
void wrestler_model_free(s32 slot) {
    s32 s = (s16)slot;
    mem_w16(0x80073800 + 2u * (u32)s, 0xFFFF);  // s16[4]: roster name id (No Mercy's A_ROSTER_NAME_ID)
    mem_w16(0x80073A60 + 2u * (u32)s, 0xFFFF);  // s16[4]: the name compared by the costume set (A_NAME_ID2)
    u32 buf = 0x80073808 + 100u * (u32)s;   // u32[4][25]: a heap buffer per render node
    u32 half = 0x80073998 + 50u * (u32)s;   // s16[4][25]: a halfword per render node
    for (u32 k = 0; k < 25; k++) {
        if (mem_u32(buf) != 0) {
            heap_free(mem_u32(buf));  // heap free
            mem_w32(buf, 0);
            mem_w16(half, 0);
        }
        half += 2;
        buf += 4;
    }
    u32 part = 0x8009B0D0 + 1300u * (u32)s;  // 25 part records of 52 per slot (No Mercy's A_PARTS)
    u32 node = A_MODEL_NODES + 5500u * (u32)s;
    for (u32 k = 0; k < 25; k++) {
        node_buffers_free(node, part);
        part += 52;
        node += 220;
    }
    if (mem_s8(0x80097496 + (u32)s) == 1)       // s8[4]: the slot has a second face pair (model_load_parts)
        ptr_pair_free(0x8006E2D0 + 8u * (u32)s);  // 8-byte pointer pair per slot
    // 20 secondary nodes of 220 / part records of 52 (No Mercy's A_SECOND_NODES / A_SECOND_PARTS)
    limb_shadows_free(0x8006F340 + 4400u * (u32)s, 0x8006E300 + 1040u * (u32)s);
    gfx_pool_free(0x8006E290 + 16u * (u32)s);  // the slot's pair buffers (No Mercy's A_PAIRS)
}

// N64 0x80014A64: 1 when the point (x, z) is within 280 of the centre on both axes (|x| < 280 and |z| < 280,
// double compares against the f64 at 0x8004AD30), else 0.
// No Mercy: point_in_ring_area (0x800147DC). No arena or context test at all: one limit (280.0), no ring-arena
// check (No Mercy also requires a ring arena and picks the limit by context).
s32 point_in_ring_area(f32 x, f32 z) {
    const f64 lim = 280.0;  // 0x8004AD30
    if (!((f64)absf_b(x) < lim))
        return 0;
    if ((f64)absf_b(z) < lim)
        return 1;
    return 0;
}

// N64 0x8001507C: picks a node's draw mode byte (+24) from its point (x, y, z): 4 inside the ring (|x|, |z| < 224)
// or at height >= 90 within 230. Otherwise the quadrant q = (x + z < 0 ? 2 : 0) | (x - z < 0 ? 1 : 0) (double
// compares) is looked up in the run-time table (barrier_side_get); at height >= 90 within 280 on both axes (the
// point_in_ring_area test, inlined) the byte is 2 for a nonzero entry, else 1.
// No Mercy: node_draw_mode_pick (0x800151A0). No arena test (No Mercy gives 4 outside a ring arena); the
// within-280 test is inlined instead of calling point_in_ring_area.
void node_draw_mode_pick(u32 node, f32 x, f32 y, f32 z) {
    u32 mode;
    f32 lim = 224.0f;
    if (absf_b(x) < lim && absf_b(z) < lim) {
        mode = 4;
        goto store;
    }
    if (90.0 <= (f64)y) {  // 0x8004AD38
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
        if (90.0 <= (f64)y) {  // 0x8004AD40
            const f64 ring = 280.0;  // 0x8004AD48
            s32 inside = 0;
            if ((f64)absf_b(x) < ring) {
                if ((f64)absf_b(z) < ring)
                    inside = 1;
            }
            if (inside != 0)
                mode = (barrier_side_get(q) != 0) ? 2 : 1;
            else
                mode = barrier_side_get(q);
        } else {
            mode = barrier_side_get(q);
        }
    }
store:
    mem_w8(node + 24, (u8)mode);
}

// N64 0x800147C4: places the slot's limb-shadow nodes (0x8006F340 + 4400 x slot) at heights a1 / a2
// (limb_shadows_place) and updates their tree; when the slot's model record flags (0x8009DF90 + 600 x slot, +580)
// have 0x02, also blends the face mesh (part 20, 0x8009B4E0 + 1300 x slot) by the f32 at 0x800743B0 + 4 x slot.
// No Mercy: wrestler_model_update (0x80014494).
void wrestler_model_update(s32 slot, f32 a1, f32 a2) {
    const s32 s = (s16)slot;
    const u32 nodes = 0x8006F340 + 4400u * (u32)s;  // the slot's limb-shadow nodes
    limb_shadows_place(nodes, (s16)s, a1, a2);
    node_tree_update(nodes);
    if (mem_u32(0x8009E1D4 + 600u * (u32)s) & 0x2) {  // model record +580: morphing face
        // ? the asm also loads the u16 at 0x800743C0 + 2 x slot into a3 as a fourth argument; mesh_morph_lerp
        // never reads a3, so it is dropped here.
        mesh_morph_lerp((s16)s, 0x8009B4E0 + 1300u * (u32)s, mem_f32(0x800743B0 + 4u * (u32)s));
    }
}

// N64 0x80014AD4: builds the slot's model from the 63-byte appearance `app` (nothing when app is null): frees
// the slot's 25 clean palette copies (words 0x80073808, halfwords 0x80073998), clears the slot's pair record halves
// (gfx_pool_reset on 0x8006E290 + 16 x slot), fills the 600-byte model record (appearance_record_fill), builds the nodes
// and the part bounds, records the size (profile_byte, 128 when 256 or more) at 0x8006E278 and applies the
// scale, builds the model set (app[0]), clears the byte 0x800743C8 + slot and records app[0] as the body type
// (0x8006E280). With model record flag 0x02 the face morph targets are loaded (files 4732 / 4733 with flag 0x20,
// setting 0x800743C8 to 1, else 4729 / 4730 / 4731) and the face node's matrix (A_MODEL_NODES + 5500 x slot +
// 0x114C) is a 0.00625 scale; otherwise it is the identity scale 1.
// - `app` is the caller's stack buffer in the original; here it is a host pointer (as the declaration has it).
// No Mercy: wrestler_model_build (0x800148F0).
void wrestler_model_build(s32 slot, u8 *app, s32 profile_byte) {
    if (app == nullptr)
        return;
    const s32 s = (s16)slot;
    u32 half = 0x80073998 + 50u * (u32)s;  // s1: s16[4][25]
    u32 buf = 0x80073808 + 100u * (u32)s;  // s0: u32[4][25]
    for (u32 i = 0; i < 25; i++) {
        if (mem_u32(buf) != 0) {
            heap_free(mem_u32(buf));  // heap free
            mem_w32(buf, 0);
            mem_w16(half, 0);
        }
        half += 2;
        buf += 4;
    }
    gfx_pool_reset(0x8006E290 + 16u * (u32)s);  // clears the halves +6 and +14 of the slot's pair record
    const u32 rec = 0x8009DF90 + 600u * (u32)s;  // the slot's 600-byte model record
    appearance_record_fill(app, rec);
    model_nodes_build(rec, (s16)s);
    model_part_bounds((s16)s);
    s32 size = profile_byte;
    if (!((u16)size < 256))
        size = 128;
    mem_w16(0x8006E278 + 2u * (u32)s, (u16)size);  // s16[4]: the model size (model_size_scale)
    model_scale_apply((s16)s);
    model_build_set((s16)s, (s8)app[0]);
    mem_w8(0x800743C8 + (u32)s, 0);                       // u8[4]: ? set to 1 with the 0x20 face morph
    mem_w16(0x8006E280 + 2u * (u32)s, (u16)(s16)(s8)app[0]);  // s16[4]: body type word
    const u32 flags = mem_u32(0x8009E1D4 + 600u * (u32)s);   // model record +580
    f32 sc;
    if (flags & 0x2) {
        if (flags & 0x20) {
            mesh_morph_load((s16)s, 0x8009B4E0 + 1300u * (u32)s, 4732, 4733, 0);
            mem_w8(0x800743C8 + (u32)s, 1);
        } else {
            mesh_morph_load((s16)s, 0x8009B4E0 + 1300u * (u32)s, 4729, 4730, 4731);
        }
        sc = 0.00625f;  // 0x3BCCCCCD
    } else {
        sc = 1.0f;
    }
    // mtx_scale (0x800336E0) runs on a host copy of the RDRAM matrix that is written back.
    const u32 m_addr = 0x800895AC + 5500u * (u32)s;  // A_MODEL_NODES + 5500 x slot + 0x114C: node 20's matrix (+28)
    f32 m[16];
    for (u32 j = 0; j < 16; j++)
        m[j] = mem_f32(m_addr + 4 * j);
    mtx_scale(m, sc, sc, sc);
    for (u32 j = 0; j < 16; j++)
        mem_wf32(m_addr + 4 * j, m[j]);
}

// N64 0x80014F60: picks the draw mode of the slot's render nodes 1-19 from their joints' points (node_draw_mode_pick
// with x negated, joint j of the slot's model block), unless node 1 is hidden (+24 bit 0x80). Then nodes 20 and 21
// copy node 5's mode, and nodes 22-24 copy their parent's (+0) mode when they have one.
// No Mercy: wrestler_node_modes_pick (0x80014F5C).
void wrestler_node_modes_pick(s32 slot) {
    const s32 s = (s16)slot;
    const u32 nodes = A_MODEL_NODES + 5500u * (u32)s;  // s3
    if (mem_u8(nodes + 244) & 0x80)  // node 1's mode byte: hidden
        return;
    u32 joint = 2480u * (u32)s + 124;  // s0: joint 1 of the slot's model block
    u32 node = nodes + 220;            // s1: node 1
    for (u32 k = 1; k < 20; k++) {
        const f32 x = mem_f32(A_MODEL_JOINTS_1BASED + joint);
        const f32 y = mem_f32(A_MODEL_JOINTS_1BASED + joint + 4);
        const f32 z = mem_f32(A_MODEL_JOINTS_1BASED + joint + 8);
        joint += 124;
        node_draw_mode_pick(node, -x, y, z);
        node += 220;
    }
    const u8 m20 = mem_u8(nodes + 1124);  // node 5's mode
    const u8 m21 = mem_u8(nodes + 1124);
    mem_w8(nodes + 4424, m20);  // node 20
    mem_w8(nodes + 4644, m21);  // node 21
    u32 n = nodes;
    for (u32 k = 0; k < 3; k++) {
        const u32 parent = mem_u32(n + 4840);  // node 22 + k: +0
        if (parent != 0)
            mem_w8(n + 4864, mem_u8(parent + 24));
        n += 220;
    }
}

}  // namespace wm2000
