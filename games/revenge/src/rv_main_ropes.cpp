// rv_main_ropes.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_main_ropes.cpp; checked against
// the machine code only.
#include "rv_funcs.h"
#include "rv_libultra.h"

namespace revenge {

// N64 0x8000FDCC: drags every held rope to its holder's grip. For each side 0-3 and rope 0-2 whose holder
// (0x8005A380 + 12 x side + 4 x rope: slot s16 >= 0, limb s16 != 0) is set: the grip point is joint
// 0x80036D10[limb]'s pt_a_world (model block +0x54 / +0x58 / +0x5C) with y - 2; limbs with limb & 3 == 3 use the
// midpoint of limbs limb & ~1 and limb & ~2 (sums in single, x 0.5 in double). The point is turned into the side's
// frame - side 0 (x, z), 1 (z, x), 2 (x, -z), 3 (z, -x) - and passed as (along, out) with the height to
// rope_pull_to(side, rope, 0, 6, ...).
// No Mercy: ropes_follow_limbs (0x80022178). No difference found (Revenge's addresses and record layout).
void ropes_follow_limbs() {
    const f32 two = 2.0f;
    for (s32 side = 0; side < 4; side++) {
        for (s32 rope = 0; rope < 3; rope++) {
            u32 h = 0x8005A380 + 12u * (u32)side + 4u * (u32)rope;  // the rope's holder (No Mercy's 0x800845F0)
            s16 slot = mem_s16(h);
            s16 limb = mem_s16(h + 2);
            if (!(slot >= 0 && limb != 0))
                continue;
            u32 model = A_MODELS + 2852u * (u32)(s32)slot;
            f32 x, z, y;
            if ((limb & 3) == 3) {
                // 0x80036D10: s8[], the joint per limb (No Mercy's 0x80052840)
                u32 ja = model + 124u * (u32)(s32)mem_s8(0x80036D10 + (u32)(s32)(s16)(limb & -2));
                u32 jb = model + 124u * (u32)(s32)mem_s8(0x80036D10 + (u32)(s32)(s16)(limb & -3));
                f32 sx = mem_f32(ja + 0x54) + mem_f32(jb + 0x54);
                f32 sz = mem_f32(ja + 0x5C) + mem_f32(jb + 0x5C);
                x = (f32)((f64)sx * 0.5);  // 0x8003B258
                f32 sy = (mem_f32(ja + 0x58) - two) + (mem_f32(jb + 0x58) - two);
                z = (f32)((f64)sz * 0.5);
                y = (f32)((f64)sy * 0.5);
            } else {
                u32 j = model + 124u * (u32)(s32)mem_s8(0x80036D10 + (u32)(s32)limb);
                f32 wy = mem_f32(j + 0x58);
                x = mem_f32(j + 0x54);
                z = mem_f32(j + 0x5C);
                y = wy - two;
            }
            f32 along, out;
            switch (side) {
            case ring_side::Right: along = z; out = x; break;
            case ring_side::Near: along = x; out = -z; break;
            case ring_side::Left: along = z; out = -x; break;
            default: along = x; out = z; break;  // side 0
            }
            rope_pull_to((s16)side, (s16)rope, 0, 6, along, out, y);
        }
    }
}

// Static helper with no N64 address of its own: ring_rope_push writes every bounce record through this same
// inlined sequence (No Mercy has it as rope_anim_set, 0x800220D0; Revenge has no such function). Rope bounce
// record (40 bytes, 0x8005A1A0 + 120 x group + 40 x rope; rope 0 bottom, 2 top): +0 s16 kind, +2 s16 frames,
// +4 f32 along, +8 / +12 f32 vertical / outward displacement, +20 / +24 their targets, +32 / +36 their steps.
// The displacement starts at half the target (the asm stores the halved constant), and the step is
// (target - displacement) / frames with a single-precision divide (div.s), not No Mercy's multiply by (f32)(1 /
// frames).
static void rope_push_set(u32 rec, s32 kind, s16 frames, f32 along, f32 out, f32 up) {
    f32 fr = (f32)frames;
    mem_wf32(rec + 20, up);                 // vertical target
    mem_wf32(rec + 8, up * 0.5f);           // vertical displacement: half of it (a constant in the asm)
    mem_wf32(rec + 24, out);                // outward target
    mem_wf32(rec + 12, out * 0.5f);         // outward displacement
    f32 up_step = (mem_f32(rec + 20) - mem_f32(rec + 8)) / fr;
    f32 out_step = (mem_f32(rec + 24) - mem_f32(rec + 12)) / fr;
    mem_wf32(rec + 4, along);
    mem_w16(rec + 0, (u16)kind);
    mem_w16(rec + 2, (u16)frames);
    mem_wf32(rec + 32, up_step);
    mem_wf32(rec + 36, out_step);
}

// N64 0x80010200: a push on the ropes of game side `side` (group g = 0x80036D28[side]; along negated for groups 0-1
// and clamped to +-180). Per kind (jump table 0x8003B268), each record gets (frames, out, up) as rope_push_set:
//  1: top (6, 0, -10)                                  2: top (12, 0, 10), middle (12, 0, -10)
//  3: bottom (12, 0, 10)                               4: top (10, 0, 15), middle (10, 0, -15)
//  5: middle (10, 0, 15), bottom (10, 0, -15)
//  6: top (12, 60, 0), middle (12, 40, 0), bottom (12, 20, 0)        - out of the ring
//  7: top (7, 65, -3), middle (7, 40, -3), bottom (7, 20, 0)         - out, with the big rebound (ropes_tick)
//  8: all three (6, 0, 10)
//  9: all three of g at along -220 and of group (g - 1) & 3 at along +220, each (4, 10, -5) (the corner)
// 10: all 12 ropes, along 0, (4, 0, 6)
// 11: all three of g reset: every field 0, kind 0, frames 0
// Other kinds do nothing.
// No Mercy: ring_rope_push (0x800225BC). Kinds 1-11 only (No Mercy's kind 12, the push into the ring, does not
// exist). rope_anim_set is inlined, and the steps are (target - half) / frames in single precision (div.s) where No
// Mercy multiplies by (f32)(1.0 / frames). Values per kind are otherwise the same.
void ring_rope_push(s32 kind, s32 side, f32 along) {
    const u32 A_SIDE_GROUP = 0x80036D28;    // u8[4]: game side -> rope group
    const u32 A_ROPES = 0x8005A1A0;         // 4 groups x 3 bounce records of 40 bytes
    u32 g = mem_u8(A_SIDE_GROUP + (u32)(s32)(s16)side);
    if ((s32)g < 2)
        along = -along;
    if (180.0f < along)
        along = 180.0f;
    if (along < -180.0f)
        along = -180.0f;
    u32 bottom = A_ROPES + 120u * g;
    u32 middle = bottom + 40;
    u32 top = bottom + 80;
    switch ((u32)(s32)(s16)(kind - 1)) {
    case 0:  // kind 1
        rope_push_set(top, kind, 6, along, 0.0f, -10.0f);
        break;
    case 1:  // kind 2
        rope_push_set(top, kind, 12, along, 0.0f, 10.0f);
        rope_push_set(middle, kind, 12, along, 0.0f, -10.0f);
        break;
    case 2:  // kind 3
        rope_push_set(bottom, kind, 12, along, 0.0f, 10.0f);
        break;
    case 3:  // kind 4
        rope_push_set(top, kind, 10, along, 0.0f, 15.0f);
        rope_push_set(middle, kind, 10, along, 0.0f, -15.0f);
        break;
    case 4:  // kind 5
        rope_push_set(middle, kind, 10, along, 0.0f, 15.0f);
        rope_push_set(bottom, kind, 10, along, 0.0f, -15.0f);
        break;
    case 5:  // kind 6: out of the ring
        rope_push_set(top, kind, 12, along, 60.0f, 0.0f);
        rope_push_set(middle, kind, 12, along, 40.0f, 0.0f);
        rope_push_set(bottom, kind, 12, along, 20.0f, 0.0f);
        break;
    case 6:  // kind 7: out, with the big rebound
        rope_push_set(top, kind, 7, along, 65.0f, -3.0f);
        rope_push_set(middle, kind, 7, along, 40.0f, -3.0f);
        rope_push_set(bottom, kind, 7, along, 20.0f, 0.0f);
        break;
    case 7:  // kind 8
        rope_push_set(top, kind, 6, along, 0.0f, 10.0f);
        rope_push_set(middle, kind, 6, along, 0.0f, 10.0f);
        rope_push_set(bottom, kind, 6, along, 0.0f, 10.0f);
        break;
    case 8: {  // kind 9: the corner, this group and the one before it
        rope_push_set(top, kind, 4, -220.0f, 10.0f, -5.0f);
        rope_push_set(middle, kind, 4, -220.0f, 10.0f, -5.0f);
        rope_push_set(bottom, kind, 4, -220.0f, 10.0f, -5.0f);
        u32 b2 = A_ROPES + 120u * ((g - 1) & 3);
        rope_push_set(b2 + 80, kind, 4, 220.0f, 10.0f, -5.0f);
        rope_push_set(b2 + 40, kind, 4, 220.0f, 10.0f, -5.0f);
        rope_push_set(b2, kind, 4, 220.0f, 10.0f, -5.0f);
        break;
    }
    case 9:  // kind 10: every rope, top then middle then bottom per group
        for (u32 gg = 0; gg < 4; gg++) {
            u32 b = A_ROPES + 120u * gg;
            rope_push_set(b + 80, kind, 4, 0.0f, 0.0f, 6.0f);
            rope_push_set(b + 40, kind, 4, 0.0f, 0.0f, 6.0f);
            rope_push_set(b, kind, 4, 0.0f, 0.0f, 6.0f);
        }
        break;
    case 10: {  // kind 11: reset the group's three records (top, middle, bottom)
        u32 recs[3] = {top, middle, bottom};
        for (u32 i = 0; i < 3; i++) {
            u32 rec = recs[i];
            mem_w32(rec + 4, 0);
            mem_w32(rec + 8, 0);
            mem_w32(rec + 12, 0);
            mem_w32(rec + 20, 0);
            mem_w32(rec + 24, 0);
            mem_w32(rec + 32, 0);
            mem_w32(rec + 36, 0);
            mem_w16(rec + 0, 0);
            mem_w16(rec + 2, 0);
        }
        break;
    }
    default:
        break;
    }
}

// N64 0x80010D2C: builds the ring's ropes. For each side 0-3: ring_rope_push(11, side, 0) resets the
// records of rope group 0x80036D28[side] (0, 3, 2, 1, so for 1 and 3 not the group built in the same pass; all four
// are reset by the end); node_init(node, 4, 0, 0, 230) on group `side`'s node 0x80059D90 + 220 x side; the node's local
// matrix (+28) = itself x a turn of 90 x side degrees about y; rope_build_side(side); node_tree_update(node) (No
// Mercy's node_tree_update);
// and the side's three holders (0x8005A380, s16 slot / s16 limb per rope, 12 bytes a side) are cleared to -1, 0.
// No Mercy: ropes_build (0x80022B98). No arena argument and no rope style: rope_build_side takes the side only.
void ropes_build() {
    const u32 A_ROPE_NODES = 0x80059D90;    // 4 render nodes of 220 bytes, one per rope group
    const u32 A_ROPE_HOLDERS = 0x8005A380;  // s16 (slot, limb) per [side][rope]
    for (u32 side = 0; side < 4; side++) {
        u32 node = A_ROPE_NODES + 220u * side;
        ring_rope_push(11, (s32)(s16)side, 0.0f);
        node_init(node, 4, 0.0f, 0.0f, 230.0f);
        f32 rot[16];
        // side converted unsigned (cvt.d.w plus 2^32 when negative), x 90.0 (f64 at 0x8003B2A0), to single.
        mtx_rotate_y(rot, (f32)((f64)side * 90.0));
        // mtx_mul_obj(node + 28, rot, node + 28) in place in RDRAM: copied through a host matrix for the stub.
        f32 local[16];
        for (u32 i = 0; i < 16; i++)
            local[i] = mem_f32(node + 28 + 4 * i);
        mtx_mul_obj(local, rot, local);
        for (u32 i = 0; i < 16; i++)
            mem_wf32(node + 28 + 4 * i, local[i]);
        rope_build_side((s32)side);
        node_tree_update(node);
        for (u32 r = 0; r < 3; r++) {
            u32 h = A_ROPE_HOLDERS + 12u * side + 4u * r;
            mem_w16(h, 0xFFFF);  // no holder slot
            mem_w16(h + 2, 0);   // no limb
        }
    }
}

// N64 0x80010E6C: one frame of the ropes. First ropes_follow_limbs. Then each record of each group: the timer (+2)
// counts down. Vertical: while the step (+32) is nonzero the displacement moves by it; when the timer has run out the
// target flips to -0.6 x itself and the step becomes (target - displacement) / 6, or, once |target| < 0.1, the
// vertical part stops (+8 / +20 / +32 = 0; kind = 0 too if the outward step is 0). Outward (+12 / +24 / +36) the same,
// except kind 7 rebounds by 0.7 over 13 frames; while the timer runs the record is done after the outward move. When
// the timer has run out it restarts at 6 (kind 7: 13, and kind 7 becomes 6 once its outward target is positive).
// After each group, rope_shape lays its vertices out (node +12 of 0x80059D90 + 220 x group).
// No Mercy: ropes_tick (0x80022CEC). No difference found.
void ropes_tick() {
    const u32 A_ROPES = 0x8005A1A0;         // 4 groups x 3 bounce records of 40 bytes
    const u32 A_ROPE_NODES = 0x80059D90;    // 4 render nodes of 220 bytes
    ropes_follow_limbs();
    const f64 rebound = 0.6;                // f64 at 0x8003B2A8
    const f64 rest = 0.1;                   // f64 at 0x8003B2B0
    const f64 sixth = 0.16666666666666666;  // f64 at 0x8003B2B8 (1/6)
    for (u32 g = 0; g < 4; g++) {
        for (u32 r = 0; r < 3; r++) {
            u32 rec = A_ROPES + 120u * g + 40u * r;
            f32 step = mem_f32(rec + 32);
            mem_w16(rec + 2, (u16)(mem_u16(rec + 2) - 1));
            if (step != 0.0f) {
                mem_wf32(rec + 8, mem_f32(rec + 8) + step);
                if (!(mem_s16(rec + 2) > 0)) {
                    f32 to = (f32)((f64)(-mem_f32(rec + 20)) * rebound);
                    mem_wf32(rec + 20, to);
                    if ((f64)absf_b(to) < rest) {
                        f32 out_step = mem_f32(rec + 36);
                        mem_wf32(rec + 8, 0.0f);
                        mem_wf32(rec + 20, 0.0f);
                        mem_wf32(rec + 32, 0.0f);
                        if (out_step == 0.0f)
                            mem_w16(rec + 0, 0);
                    } else {
                        mem_wf32(rec + 32, (f32)((f64)(mem_f32(rec + 20) - mem_f32(rec + 8)) * sixth));
                    }
                }
            }
            step = mem_f32(rec + 36);
            if (step != 0.0f) {
                mem_wf32(rec + 12, mem_f32(rec + 12) + step);
                if (mem_s16(rec + 2) > 0)
                    continue;
                f64 k = mem_s16(rec + 0) != 7 ? rebound : 0.7;  // 0.7: f64 at 0x8003B2C0
                mem_wf32(rec + 24, (f32)((f64)(-mem_f32(rec + 24)) * k));
                if ((f64)absf_b(mem_f32(rec + 24)) < rest) {
                    f32 up_step = mem_f32(rec + 32);
                    mem_w32(rec + 12, 0);
                    mem_w32(rec + 24, 0);
                    mem_w32(rec + 36, 0);
                    if (up_step == 0.0f)
                        mem_w16(rec + 0, 0);
                } else {
                    // 1/13: f64 0.07692307692307693 at 0x8003B2C8
                    f64 m = mem_s16(rec + 0) != 7 ? sixth : 0.07692307692307693;
                    mem_wf32(rec + 36, (f32)((f64)(mem_f32(rec + 24) - mem_f32(rec + 12)) * m));
                }
            }
            if (mem_s16(rec + 2) > 0)
                continue;
            if (mem_s16(rec + 0) != 7) {
                mem_w16(rec + 2, 6);
            } else {
                f32 to = mem_f32(rec + 24);
                mem_w16(rec + 2, 13);
                if (0.0f < to)
                    mem_w16(rec + 0, 6);
            }
        }
        rope_shape(mem_u32(A_ROPE_NODES + 220u * g + 12), (s32)g);
    }
}

// N64 0x8001143C: the word 0x8005A3B0[q & 3] (the barrier side words barrier_update writes).
// No Mercy: barrier_side_get (0x80023234). No difference found.
u32 barrier_side_get(s32 q) {
    return mem_u32(0x8005A3B0 + 4u * ((u32)q & 3));  // u32[4]: barrier side words (No Mercy's A_BARRIER)
}

// N64 0x8000FAF8: builds the render node (0x80059D90 + 220 x side) of rope group `side` (not a ring side: the group
// of ring side s is 0x80036D28[s], which is 0, 3, 2, 1): 1344 bytes of vertices (+12, 84
// of 16 bytes) and a 512-byte display list (+16, rope_dl). Six draw records, one per segment between the seven
// stations: node +20 is cleared and node_attach_display(node, 0) makes a new record, which goes on the draw list;
// record +0 = 1, +44 = 24 vertices, +46 = 0, centre x (+12) = -187 + 74 i, y (+16) = 180, +48 = vertices + 192 i.
// Each record is kept in 0x8005A100[side][i]. Then each vertex gets its station x (+0), a texture s
// ((x + rnd % 8 + 224) << 5, +8), t ((s8)0x80036D20[j] << 5, +10) and colour (0x80036D24[j] three times, alpha 255),
// and rope_shape lays out y and z.
// No Mercy: rope_build_side (0x80021F38). No style argument; the display list is 512 bytes (No Mercy 192); the
// records' y is 180 (No Mercy 200); the vertex set-up is written inline (No Mercy calls rope_vertices_init(node,
// style)).
void rope_build_side(s32 side) {
    const u32 node = 0x80059D90 + 220 * (u32)side;  // the rope nodes, 220 bytes each
    mem_w32(node + 12, heap_alloc(1344));
    const u32 dl = heap_alloc(512);
    mem_w32(node + 16, dl);
    rope_dl(dl);
    u32 slot_rec = 0x8005A100 + 40 * (u32)side;  // u32[6]: the side's segment records
    s32 x = -187;
    u32 off = 0;
    for (s32 i = 0; i < 6; i++) {
        mem_w32(node + 20, 0);
        node_attach_display(node, 0);
        draw_list_add_unique(node);
        const u32 rec = mem_u32(node + 20);
        mem_w32(rec + 0, 1);
        mem_w16(rec + 44, 24);
        mem_w16(rec + 46, 0);
        const u32 verts = mem_u32(node + 12);
        mem_wf32(rec + 12, (f32)x);
        mem_wf32(rec + 16, 180.0f);
        mem_w32(rec + 48, verts + off);
        mem_w32(slot_rec, rec);
        slot_rec += 4;
        x += 74;
        off += 192;
    }
    // The vertices: per station, per rope, per cross-section vertex j.
    u32 v = mem_u32(node + 12);  // s3
    for (s16 k = 0; k < 7; k++) {
        const s32 sx = (s32)k * 74 - 224;  // s5
        for (u32 r = 0; r < 3; r++) {
            for (u32 j = 0; j < 4; j++) {
                mem_w16(v + 0, (u16)sx);
                const s32 rnd = (s32)rng_main();
                const s32 jitter = rnd % 8;  // signed: the bltzl +7 / sra 3 / sll 3 sequence
                mem_w16(v + 8, (u16)((sx + (jitter + 224)) << 5));
                mem_w16(v + 10, (u16)((s32)(s8)mem_u8(0x80036D20 + j) << 5));  // s8[4]: the cross-section t
                const u32 col = 0x80036D24 + j;  // u8[4]: the cross-section shade
                mem_w8(v + 12, mem_u8(col));
                mem_w8(v + 13, mem_u8(col));
                mem_w8(v + 15, 255);
                mem_w8(v + 14, mem_u8(col));
                v += 16;
            }
        }
    }
    rope_shape(mem_u32(node + 12), side);
}

// N64 0x8001009C: puts a rope where a grip holds it and lets it bounce back from there. The record is group
// (u8)0x80036D28[side], rope `rope`, at 0x8005A1A0 + 120 group + 40 rope. along (negated for groups 0-1, clamped to
// +-180) -> +4; height - the rope's height (u8 0x80036D2C[rope]) -> +8; out - 230 -> +12. With frames != 0 the
// targets are -0.6 x those (+20 / +24, in double) and the steps (target - displacement) / frames (+32 / +36); with
// frames 0 targets and steps are cleared. +0 = kind, +2 = frames.
// No Mercy: rope_pull_to (0x80022448). The steps divide by (f32)frames in single precision; No Mercy multiplies by
// (f32)(1.0 / frames) computed in double.
void rope_pull_to(s16 side, s16 rope, s32 kind, s32 frames, f32 along, f32 out, f32 height) {
    const u32 group = mem_u8(0x80036D28 + (u32)(s32)side);  // u8[4]: the rope group of each ring side
    const f32 up = height - (f32)(s32)mem_u8(0x80036D2C + (u32)(s32)rope);  // u8[3]: the rope heights
    out = out - 230.0f;
    if ((s32)group < 2)
        along = -along;
    if (180.0f < along)
        along = 180.0f;
    if (along < -180.0f)
        along = -180.0f;
    const u32 rec = 0x8005A1A0 + 120 * group + 40 * (u32)(s32)rope;  // the rope bounce records
    mem_wf32(rec + 4, along);
    mem_wf32(rec + 8, up);
    mem_wf32(rec + 12, out);
    const s16 n = (s16)frames;
    if (n != 0) {
        mem_wf32(rec + 20, (f32)((f64)(-up) * 0.6));  // 0x8003B260
        const f32 nf = (f32)(s32)n;
        const f32 up_step = (mem_f32(rec + 20) - mem_f32(rec + 8)) / nf;
        mem_wf32(rec + 24, (f32)((f64)(-out) * 0.6));
        const f32 out_step = (mem_f32(rec + 24) - mem_f32(rec + 12)) / nf;
        mem_wf32(rec + 32, up_step);
        mem_wf32(rec + 36, out_step);
    } else {
        mem_w32(rec + 20, 0);
        mem_w32(rec + 24, 0);
        mem_w32(rec + 32, 0);
        mem_w32(rec + 36, 0);
    }
    mem_w16(rec + 0, (u16)kind);
    mem_w16(rec + 2, (u16)frames);
}

// N64 0x80011264: frees the four rope nodes' vertices (+12) and display lists (+16) (nodes 0x80059D90 + 220 i)
// and clears both words.
// No Mercy: ropes_free (0x800230E4). Same loop over the four nodes; No Mercy calls rope_side_free (0x80022098) on
// each, here its body is inlined.
void ropes_free() {
    u32 node = 0x80059D90;  // the rope nodes, 220 bytes each
    for (u32 i = 0; i < 4; i++) {
        heap_free(mem_u32(node + 12));
        mem_w32(node + 12, 0);
        heap_free(mem_u32(node + 16));
        mem_w32(node + 16, 0);
        node += 220;
    }
}

// N64 0x80011334: for each edge of the 280 square, compares its two corner points (+-280, 0, +-280) with
// view_x_less and stores 5 in 0x8005A3B0[side] when it returns nonzero, else 0. `side` is the diagonal quadrant of
// node_draw_mode_pick (0 +x, 1 +z, 2 -z, 3 -x, in drawn coordinates: world x negated), not a ring_side number.
// - side 0: a = (280, 0, 280),   b = (280, 0, -280)
// - side 1: a = (-280, 0, 280),  b = (280, 0, 280)
// - side 2: a = (280, 0, -280),  b = (-280, 0, -280)
// - side 3: a = (-280, 0, -280), b = (-280, 0, 280)
// No Mercy: barrier_update (0x800231A4).
void barrier_update() {
    // view_x_less takes N64 addresses of two f32[3]; the original passes its stack frame (a = sp+16,
    // b = sp+32). The decomp uses host-only RDRAM scratch above the 4 MB the game uses (16 bytes apart, as on the
    // stack); the original never writes these bytes.
    const u32 a = 0x807FFE00;  // sp+16
    const u32 b = 0x807FFE10;  // sp+32
    mem_wf32(b + 4, 0.0f);
    mem_wf32(a + 4, 0.0f);
    for (u32 side = 0; side < 4; side++) {
        u32 out = 0x8005A3B0u + 4 * side;  // s32[4]: per quadrant
        if (side == 1) {
            mem_wf32(b + 0, 280.0f); mem_wf32(b + 8, 280.0f); mem_wf32(a + 0, -280.0f); mem_wf32(a + 8, 280.0f);
        } else if (side == 0) {
            mem_wf32(b + 0, 280.0f); mem_wf32(b + 8, -280.0f); mem_wf32(a + 0, 280.0f); mem_wf32(a + 8, 280.0f);
        } else if (side == 2) {
            mem_wf32(b + 0, -280.0f); mem_wf32(b + 8, -280.0f); mem_wf32(a + 0, 280.0f); mem_wf32(a + 8, -280.0f);
        } else {
            mem_wf32(b + 0, -280.0f); mem_wf32(b + 8, 280.0f); mem_wf32(a + 0, -280.0f); mem_wf32(a + 8, -280.0f);
        }
        if ((s16)view_x_less(a, b) != 0)
            mem_w32(out, 5);
        else
            mem_w32(out, 0);
    }
}

}  // namespace revenge
