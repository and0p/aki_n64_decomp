// vp_main_objects_draw.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_main_objects_draw.cpp; checked against the
// machine code only.
#include "vp_funcs.h"

namespace vpw2 {

// A 4x4 f32 matrix between RDRAM and a host array (static helpers of No Mercy's nm_main_objects_draw.cpp; no N64
// address of their own).
static void mtx_load(u32 addr, f32 *m) {
    for (u32 k = 0; k < 16; k++)
        m[k] = mem_f32(addr + 4 * k);
}

static void mtx_store(u32 addr, const f32 *m) {
    for (u32 k = 0; k < 16; k++)
        mem_wf32(addr + 4 * k, m[k]);
}

// N64 0x800E8CAC: at match end: drops the text layer's current list (0x80158900 = 0), releases the banner's text
// (0x801599DC) and the second record's text (0x801599EC) when there are any, then all texts (0x800097F4).
// No Mercy: ladder_models_free (0x80025B4C). Not the same function: this is No Mercy's match_texts_free (0x800DBD10),
// with its banner_text_free and text_layer_b_free calls written inline. Nothing here frees a weapon model.
void match_texts_free() {
    mem_w32(A_TEXT_LAYER_NODE_DL, 0);  // the list built last frame (No Mercy's 0x801520C0)
    u32 text = mem_u32(A_BANNER_TEXT);  // banner record +8: its text (No Mercy's 0x8015319C)
    if (text)
        text_release(text);  // text_release in No Mercy's terms (0x8000A1BC there)
    text = mem_u32(A_TEXT_B_TEXT);  // second record +8: its text (No Mercy's 0x801531AC)
    if (text)
        text_release(text);
    texts_free();  // texts_free in No Mercy's terms
}

// N64 0x80022754: the objects' part of each draw. The camera eye is fetched first into the stack words that the
// loop later also uses for an unheld object's point (its origin, or its last probe point when probes were written),
// so after such an object the "eye" is that point for the rest of the first loop.
// No Mercy: objects_draw (0x80025F40). Differs beyond addresses: 4 objects (92-byte records at 0x800A4910, nodes
// 0x80087020), the sprite branch from type 7 (not 31), no ladder hinge or node 7 / 8 copy, the origin is taken
// before the probe points, the probe offsets are indexed by count + p (x 0x80047BFC, z 0x80047C04, y always 0),
// the loose draw byte has no arena test (|x|, |z| < 224 at any height, or < 230 when high), the billboard
// show / hide (anim 13050) and node_set_vtx_dl are written inline, and there is no ladder-match prop.
// - objects 0-3 with a type (+3 != -1), node 0x80087020 + 220 i: type < 7: node matrix (+28) = rotate_joint(+0x10,
//   +0x14, +0x18 in 4096ths x 0.087890625 in double) x rotate_y(+0x1C); else object_fx_draw(i) and the matrix
//   lined up with eye -> place (func_80030A90, angle 0); translation = place (+4 / +8 / +0xC); node_tree_update;
//   origin = node world (+92) x (0,0,0) into +0x20; if still posed and +1 probes, probe p into +0x2C + 12 p;
//   draw byte (+24): held: the holder's model node 17 byte; loose (tested at the origin, or the last probe point if
//   probes were written): 4 near the centre, else by quadrant and barrier.
// - the four q nodes (0x80088FE0) with a slot: draw byte = that slot's model node byte, node_tree_update.
// - eye fetched again; the four billboard nodes (0x800894B0): shown while anim_slot_anim(i) is 13050; shown ones
//   take the slot's model node 1 byte, the quad's vertices / list, the matrix lined up with eye -> the slot's
//   joint point (x un-mirrored) and placed there; node_tree_update; frame count + 1.
void objects_draw() {
    f32 ex, ey, ez;  // sp 160 / 164 / 168
    camera_eye_get(&ex, &ey, &ez);
    const f64 k = 0.087890625;  // 0x8004AC78: 360 / 4096

    for (u32 i = 0; i < 4; i++) {
        const u32 r = A_OBJ_MODELS + 92 * i;  // the object's 92-byte model record
        const s32 type = mem_s8(r + 3);
        if (type == -1)
            continue;
        const u32 node = 0x80087020 + 220 * i;  // the object's render node (No Mercy's 0x80084630 table)
        f32 m[16];
        if (type < 7) {
            f32 rot[16], yaw[16];  // sp 96 / sp 32
            mtx_rotate_joint(rot, (f32)((f64)mem_s32(r + 0x10) * k), (f32)((f64)mem_s32(r + 0x14) * k),
                             (f32)((f64)mem_s32(r + 0x18) * k));
            mtx_rotate_y(yaw, (f32)((f64)mem_s32(r + 0x1C) * k));
            mtx_mul(rot, yaw, m);  // the original writes the product straight into node + 28
        } else {
            object_fx_draw((s16)i);
            func_80030A90(m, 0.0f, mem_f32(r + 4) - ex, mem_f32(r + 8) - ey, mem_f32(r + 0xC) - ez);  // into node + 28
        }
        mtx_store(node + 28, m);  // both callees fill all 16 words of node +28 in the original (mtx_mul: 16 stores,
                                  // one path; func_80030A90: mtx_identity first, then all 16 or early return)
        mtx_set_translation(node + 28, mem_f32(r + 4), mem_f32(r + 8), mem_f32(r + 0xC));
        node_tree_update(node);

        // The origin first: node world (+92) x (0, 0, 0) into +0x20 / +0x24 / +0x28.
        f32 world[16];
        mtx_load(node + 92, world);
        {
            f32 x, y, z;
            mtx_mul_point(world, 0.0f, 0.0f, 0.0f, &x, &y, &z);
            mem_wf32(r + 0x20, x);
            mem_wf32(r + 0x24, y);
            mem_wf32(r + 0x28, z);
        }

        // s0: the origin, or after the probe loop the last probe point written (0x8002299C); the loose branch reads it.
        u32 src = r + 0x20;
        // Then the probe points, if still posed (object_fx_draw can end it) and there are any.
        if (mem_s8(r + 3) != -1 && mem_s8(r + 1) != 0) {
            u32 p = 0;
            do {
                // ? the table index is the probe count + p (not the type): count n uses entries n..2n-1.
                const u32 t = (u32)(s32)mem_s8(r + 1) + p;
                const f32 px = (f32)(s32)mem_s8(0x80047BFC + t);  // s8 x offsets
                const f32 pz = (f32)(s32)mem_s8(0x80047C04 + t);  // s8 z offsets (8 bytes on)
                mtx_load(node + 92, world);  // re-read each time, as the original passes node + 92
                f32 x, y, z;
                mtx_mul_point(world, px, 0.0f, pz, &x, &y, &z);
                const u32 out = r + 0x2C + 12 * p;
                mem_wf32(out + 0, x);
                mem_wf32(out + 4, y);
                mem_wf32(out + 8, z);
                src = out;
                p++;
            } while (p < (u32)(s32)mem_s8(r + 1));  // sltu against the sign-extended count
        }

        const s32 holder = mem_s8(r + 2);
        u8 v;
        if (holder >= 0) {
            // 0x800937B4 = A_MODEL_NODES + 17 * 220 + 24: the holder's node 17 (the hand) draw byte.
            v = mem_u8(A_MODEL_NODES + 17 * 220 + 24 + 5500 * (u32)holder);
        } else {
            // The original stores s0's point (origin, or the last probe point) over the eye's stack words (sp 160 / 164 / 168).
            ex = mem_f32(src + 0);
            ey = mem_f32(src + 4);
            ez = mem_f32(src + 8);
            bool four = false;
            if (absf_b(ex) < 224.0f && absf_b(ez) < 224.0f) {
                four = true;
            } else if (90.0 <= (f64)ey) {  // 0x8004AC80
                if (absf_b(ex) < 230.0f && absf_b(ez) < 230.0f)
                    four = true;
            }
            if (four) {
                v = 4;
            } else {
                s16 q = 0;
                if ((f64)(ex + ez) < 0.0)
                    q = 2;
                if ((f64)(ex - ez) < 0.0)
                    q = (s16)(q | 1);
                if (90.0 <= (f64)ey && (s16)point_in_ring_area(ex, ez) != 0)  // 0x8004AC88
                    v = (barrier_side_get(q) != 0) ? 2 : 1;
                else
                    v = (u8)barrier_side_get(q);
            }
        }
        mem_w8(node + 24, v);
    }

    for (u32 i = 0; i < 4; i++) {
        const s32 slot = mem_s8(0x80088FD4 + 2 * i);  // s8, 2 apart: the slot the q node hangs from (-1 none)
        if (slot == -1)
            continue;
        const u32 node = 0x80088FE0 + 220 * i;           // the q nodes (No Mercy's 0x80088278)
        const s32 nix = mem_s8(0x80088FD5 + 2 * i);      // s8: which of the slot's model nodes
        // 0x80092918 = A_MODEL_NODES + 24.
        mem_w8(node + 24, mem_u8(A_MODEL_NODES + 24 + 220 * (u32)nix + 5500 * (u32)slot));
        node_tree_update(node);
    }

    camera_eye_get(&ex, &ey, &ez);
    for (u32 i = 0; i < 4; i++) {
        const s16 slot = (s16)i;
        const u32 node = 0x800894B0 + 220 * (u32)slot;    // the billboard nodes (No Mercy's 0x80088748)
        const u32 shown = 0x80089C71 + 2 * (u32)slot;     // s8, 2 apart: 0 shown, -1 hidden (No Mercy's 0x80088F11)
        const u32 count = 0x80089C70 + 2 * i;             // u8, 2 apart: frames drawn (No Mercy's 0x80088F10)
        // anim_quad_show inlined: shown while the slot plays anim 13050; the node's record flag 0x80 hides it.
        if (anim_slot_anim(slot) == 13050) {
            if (mem_s8(shown) != 0) {
                const u32 rec = mem_u32(node + 20);
                mem_w32(rec, mem_u32(rec) & 0xFFFFFF7Fu);
                mem_w8(shown, 0);
            }
        } else if (mem_s8(shown) != -1) {
            const u32 rec = mem_u32(node + 20);
            mem_w32(rec, mem_u32(rec) | 0x80);
            mem_w8(shown, (u8)-1);
        }
        if (mem_s8(shown) == -1)
            continue;
        // 0x800929F4 = A_MODEL_NODES + 220 + 24: the slot's model node 1 draw byte.
        mem_w8(node + 24, mem_u8(A_MODEL_NODES + 220 + 24 + 5500 * i));
        // node_set_vtx_dl inlined: 4 vertices at 0x80089C30, list 0x80089830 or +0x200 by bit 1 of the count.
        const u32 dl = (((u32)mem_u8(count) << 8) & 0x200) + 0x80089830;
        mem_w8(node + 26, 0);
        mem_w32(node + 12, 0x80089C30);
        node_attach_display(node, 4);
        {
            const u32 rec = mem_u32(node + 20);
            mem_w16(rec + 44, 4);
            mem_w32(rec + 0, 1);  // the whole flags word (clears the hide bit)
            mem_w16(rec + 46, 0);
            mem_w32(rec + 48, 0x80089C30);
            mem_w32(rec + 52, dl);
        }
        // The slot's joint point (A_MODELS + 0xD0 + 2480 slot: x mirrored, y, z).
        const u32 jp = A_MODELS + 0xD0 + 2480 * i;
        f32 m[16];
        func_80030A90(m, 0.0f, -mem_f32(jp + 0) - ex, mem_f32(jp + 4) - ey, mem_f32(jp + 8) - ez);  // into node + 28
        mtx_store(node + 28, m);
        mtx_set_translation(node + 28, -mem_f32(jp + 0), mem_f32(jp + 4), mem_f32(jp + 8));
        node_tree_update(node);
        mem_w8(count, (u8)(mem_u8(count) + 1));
    }
}

// N64 0x80022EF0: a bit stream over `size` bytes at `buf`, at bit 0 of byte 0.
// No Mercy: bitstream_init (0x800266D0). No difference found.
void bitstream_init(BitStream *bs, u32 buf, u8 size) {
    bs->buf = buf;
    bs->size = size;
    bs->byte = 0;
    bs->bit = 0;
}

// N64 0x80022FB8: reads `n` bits least significant first and advances (no bounds check); 0 for n 0. The bytes are
// gathered little-endian with the MIPS shift semantics (amounts mod 32), shifted down by the bit position and masked
// to n bits (~(-1 << n), so n 32 masks to 0).
// No Mercy: bitstream_read (0x80026798). No difference found.
u32 bitstream_read(BitStream *bs, s32 n) {
    u32 acc = 0;
    if (n == 0)
        return acc;
    u32 p = bs->buf + bs->byte;
    const u32 nbytes = ((u32)bs->bit + (u32)n + 7) >> 3;
    for (u32 i = 0; i < nbytes; i++) {
        acc |= (u32)mem_u8(p) << ((i * 8) & 31);
        p++;
    }
    const u32 bit = bs->bit;
    const u32 mask = ~(0xFFFFFFFFu << ((u32)n & 31));
    acc = (acc >> (bit & 31)) & mask;
    bs->bit = (u8)((bit + (u32)n) & 7);
    bs->byte = (u16)(bs->byte + ((bit + (u32)n) >> 3));
    return acc;
}

}  // namespace vpw2
