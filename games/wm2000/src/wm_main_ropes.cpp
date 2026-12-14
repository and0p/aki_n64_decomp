// wm_main_ropes.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_main_ropes.cpp; checked against the
// machine code only.
#include "wm_funcs.h"
#include "wm_libultra.h"

namespace wm2000 {

// N64 0x8001E178: builds rope group `side`'s render node (0x8007CEA0 + 220 x side): 1344 bytes of vertices (+12, 84
// of 16 bytes) and a 192-byte display list (+16, rope_dl). Six draw records, one per segment: node +20 is cleared and
// node_attach_display(node, 0) makes a new record, which goes on the draw list; record +0 = 1, +44 = 24 vertices,
// +46 = 0, centre x (+12) = -187 + 74 i, y (+16) = 200, +48 = vertices + 192 i; each record is kept in
// 0x8007D210[side][i]. Then the vertices are filled in here (No Mercy calls rope_vertices_init) and laid out
// (rope_shape).
// No Mercy: rope_build_side (0x80021F38). No style argument; the vertex fill is inline, and in this revision (V1.2)
// it is patched: two jumps (0x8001E2EC -> 0x8003B720, 0x8001E34C -> 0x8003B7F0, V1.0 has plain code there) take the
// vertex colours from per-arena tables at 0x8003A180 / 0x8003A280 / 0x8003A380 instead of 0x80047C34 / 38 / 3C,
// and for some arenas lay a row out as 1 strip of 12 vertices instead of 3 strips of 4.
// - per row r 0-6: x = 74 r - 224; per vertex: +0 s16 x, +8 s16 = (rng % 8 + 224 + x) << 5, +10 s16 =
//   (s8)0x80047C30[i] << 5, +12 / +13 / +14 the colour, +15 = 255.
// - the colour set: c = 0x8003A170[arena] (arena = u8 0x800B1014). c == 26 (patch at 0x8003635C): set 1 for side 0,
//   side 1 rows 0-3 and side 3 rows 3-6, else set 0. c < 8: colours at 4 c + i, 3 strips of 4 vertices; else at
//   12 c - 64 + i, 1 strip of 12.
void rope_build_side(s32 side) {
    u32 node = 0x8007CEA0u + 220u * (u32)side;  // rope render nodes (No Mercy A_ROPE_NODES)
    mem_w32(node + 12, heap_alloc(1344));
    u32 dl = heap_alloc(192);
    mem_w32(node + 16, dl);
    rope_dl(dl);
    u32 slot_rec = 0x8007D210u + 40u * (u32)side;  // u32[4][10]: each group's draw records (No Mercy A_ROPE_RECS)
    s32 x = -187;
    u32 off = 0;
    for (s32 i = 0; i < 6; i++) {
        mem_w32(node + 20, 0);
        node_attach_display(node, 0);
        draw_list_add_unique(node);
        u32 rec = mem_u32(node + 20);
        mem_w32(rec + 0, 1);
        mem_w16(rec + 44, 24);
        mem_w16(rec + 46, 0);
        mem_wf32(rec + 12, (f32)x);
        mem_wf32(rec + 16, 200.0f);
        mem_w32(rec + 48, mem_u32(node + 12) + off);
        mem_w32(slot_rec, rec);
        slot_rec += 4;
        x += 74;
        off += 192;
    }
    // The vertices: 7 rows (stations along the side) of 12.
    u32 vtx = mem_u32(node + 12);
    for (s32 row = 0; (s16)row < 7; row++) {
        s32 vx = 74 * (s32)(s16)row - 224;
        s32 strip = 0;
        s32 four_wide;  // t0 in the patch: 1 for 3 strips of 4 vertices, 0 for 1 strip of 12
        do {
            s32 i = 0;
            s32 limit_ok;
            do {
                mem_w16(vtx + 0, (u16)vx);
                s32 r = (s32)rng_main();
                mem_w16(vtx + 8, (u16)((u32)(r % 8 + 224 + vx) << 5));
                // Patch (0x8003B720): the arena's colour set.
                s32 c = (s32)mem_u8(0x8003A170u + (u32)mem_u8(A_MATCH_ARENA));  // u8 per arena: rope colour set
                if (c == 26) {
                    // Patch (0x8003635C): this arena mixes sets 0 and 1 by side and row.
                    if (side == 0)
                        c = 1;
                    else if (side == 1 && row < 4)
                        c = 1;
                    else if (side == 2)
                        c = 0;
                    else if (side != 3)
                        c = 0;
                    else
                        c = row < 3 ? 0 : 1;
                }
                s32 base;
                if (c < 8) {
                    base = c * 4;
                    four_wide = 1;
                } else {
                    base = c * 4 + (c - 8) * 8;
                    four_wide = 0;
                }
                mem_w16(vtx + 10, (u16)((u32)(s32)mem_s8(0x80047C30u + (u32)i) << 5));  // s8[4]: rope t per vertex
                mem_w8(vtx + 12, mem_u8(0x8003A180u + (u32)i + (u32)base));  // u8[]: rope colour r
                mem_w8(vtx + 13, mem_u8(0x8003A280u + (u32)i + (u32)base));  // u8[]: rope colour g
                mem_w8(vtx + 14, mem_u8(0x8003A380u + (u32)i + (u32)base));  // u8[]: rope colour b
                mem_w8(vtx + 15, 255);
                vtx += 16;
                i++;
                // ? the patch tests base - 248 == 0 (c would be 26, which never reaches here): then 4 vertices.
                if (base - 248 == 0) {
                    four_wide = 1;
                    limit_ok = i < 4;
                } else if (four_wide == 0) {
                    limit_ok = i < 12;
                } else {
                    limit_ok = i < 4;
                }
            } while (limit_ok);
            // Patch (0x8003B7F0): 3 strips of 4, or 1 of 12.
            strip++;
        } while (four_wide != 0 ? strip < 3 : strip < 1);
    }
    rope_shape(mem_u32(node + 12), side);
}

// N64 0x8001E3B8: drags every held rope to its holder's grip. For each game side 0-3 and rope 0-2 whose holder
// (0x8007D490: slot >= 0 and limb != 0) is set: the grip point is joint 0x80047C20[limb]'s world point (model block
// 0x80097544 + 2480 x slot + 124 x joint) with y - 2; limbs 3 and 7 (limb & 3 == 3) use the midpoint of limbs
// limb & ~1 and limb & ~2 (sums in single, x 0.5 in double). The point is turned into the side's frame - side 0
// (x, z), 1 (z, x), 2 (x, -z), 3 (z, -x) - and passed as (along, out) with the height to
// rope_pull_to(side, rope, 0, 6, ...).
// No Mercy: ropes_follow_limbs (0x80022178). No difference found (addresses and the 2480-byte model block only).
void ropes_follow_limbs() {
    const f32 two = 2.0f;
    for (s32 side = 0; side < 4; side++) {
        for (s32 rope = 0; rope < 3; rope++) {
            // s16 (slot, limb) per [side][rope]: who holds the rope (No Mercy A_ROPE_HOLDERS)
            u32 h = 0x8007D490u + 12u * (u32)side + 4u * (u32)rope;
            s16 slot = mem_s16(h);
            s16 limb = mem_s16(h + 2);
            if (!(slot >= 0 && limb != 0))
                continue;
            u32 block = 2480u * (u32)(s32)slot;
            f32 x, z, y;
            if ((limb & 3) == 3) {
                // s8[8] at 0x80047C20: the joint a limb's grip follows (No Mercy A_LIMB_JOINT)
                s32 ja = mem_s8(0x80047C20u + (u32)(s32)(s16)(limb & ~1));
                s32 jb = mem_s8(0x80047C20u + (u32)(s32)(s16)(limb & ~2));
                u32 pa = A_MODEL_JOINTS_1BASED + (u32)(ja * 124) + block;
                u32 pb = A_MODEL_JOINTS_1BASED + (u32)(jb * 124) + block;
                f32 sx = mem_f32(pa) + mem_f32(pb);
                f32 sz = mem_f32(pa + 8) + mem_f32(pb + 8);
                f32 sy = (mem_f32(pa + 4) - two) + (mem_f32(pb + 4) - two);
                x = (f32)((f64)sx * 0.5);
                z = (f32)((f64)sz * 0.5);
                y = (f32)((f64)sy * 0.5);
            } else {
                s32 j = mem_s8(0x80047C20u + (u32)(s32)limb);
                u32 p = A_MODEL_JOINTS_1BASED + (u32)(j * 124) + block;
                y = mem_f32(p + 4) - two;
                x = mem_f32(p);
                z = mem_f32(p + 8);
            }
            f32 along, out;
            if (side == 2) {
                along = x;
                out = -z;
            } else if (side < 3) {
                if (side == 1) {
                    along = z;
                    out = x;
                } else {
                    along = x;
                    out = z;
                }
            } else if (side == 3) {
                along = z;
                out = -x;
            } else {
                along = x;
                out = z;
            }
            rope_pull_to((s16)side, (s16)rope, 0, 6, along, out, y);
        }
    }
}

// N64 0x8001E67C: puts a rope where a grip holds it and lets it bounce back from there. The record is group
// 0x80047C40[side], rope `rope` (0x8007D2B0 + 120 x group + 40 x rope). along (negated for groups 0-1, clamped to
// +-180) -> +4; height - the rope's height (u8 0x80047C44[rope]) -> +8; out - 230 -> +12. With frames != 0 the
// targets are -0.6 x those (+20 / +24, in double) and the steps (target - displacement) x (f32)(1.0 / frames)
// (+32 / +36); with frames 0 targets and steps are cleared. +0 = kind, +2 = frames.
// No Mercy: rope_pull_to (0x80022448). No difference found.
void rope_pull_to(s16 side, s16 rope, s16 kind, s16 frames, f32 along, f32 out, f32 height) {
    u32 group = mem_u8(0x80047C40u + (u32)(s32)side);  // u8[4]: game side -> rope group (No Mercy A_SIDE_GROUP)
    f32 up = height - (f32)(s32)mem_u8(0x80047C44u + (u32)(s32)rope);  // u8[3]: rope heights (A_ROPE_HEIGHT)
    out = out - 230.0f;
    if ((s32)group < 2)
        along = -along;
    if (180.0f < along)
        along = 180.0f;
    if (along < -180.0f)
        along = -180.0f;
    // 4 groups x 3 bounce records of 40 bytes (No Mercy A_ROPES)
    u32 rec = 0x8007D2B0u + 120u * group + 40u * (u32)(s32)rope;
    mem_wf32(rec + 4, along);
    mem_wf32(rec + 8, up);
    mem_wf32(rec + 12, out);
    if (frames != 0) {
        f64 inv = 1.0 / (f64)frames;
        mem_wf32(rec + 20, (f32)((f64)(-up) * 0.6));
        mem_wf32(rec + 24, (f32)((f64)(-out) * 0.6));
        f32 invf = (f32)inv;
        mem_wf32(rec + 32, (mem_f32(rec + 20) - mem_f32(rec + 8)) * invf);
        mem_wf32(rec + 36, (mem_f32(rec + 24) - mem_f32(rec + 12)) * invf);
    } else {
        mem_w32(rec + 20, 0);
        mem_w32(rec + 24, 0);
        mem_w32(rec + 32, 0);
        mem_w32(rec + 36, 0);
    }
    mem_w16(rec + 0, (u16)kind);
    mem_w16(rec + 2, (u16)frames);
}

// N64 0x8001F21C: builds the ring's ropes. For each side 0-3: ring_rope_push(11, side, 0) (No Mercy's ring_rope_push)
// resets its group's records; node_init(node, 4, 0, 0, 230); the node's local matrix (+28) = itself x a turn of
// 90 x side degrees about y; rope_build_side(side); node_tree_update(node); and the side's three holders
// (0x8007D490) are cleared to slot -1, limb 0.
// No Mercy: ropes_build (0x80022B98). No arena argument and no rope style: rope_build_side takes the side only (the
// colours come from the arena inside it).
void ropes_build() {
    for (s32 side = 0; side < 4; side++) {
        u32 node = 0x8007CEA0u + 220u * (u32)side;  // rope render nodes
        ring_rope_push(11, (s16)side, 0.0f);
        node_init(node, 4, 0.0f, 0.0f, 230.0f);
        f32 rot[16];
        mtx_rotate_y(rot, (f32)((f64)side * 90.0));
        // The original multiplies in place on node +28 (RDRAM): copied through a host temporary here.
        f32 local[16];
        for (u32 i = 0; i < 16; i++)
            local[i] = mem_f32(node + 28 + 4 * i);
        mtx_mul_obj(local, rot, local);
        for (u32 i = 0; i < 16; i++)
            mem_wf32(node + 28 + 4 * i, local[i]);
        rope_build_side(side);
        node_tree_update(node);
        for (u32 r = 0; r < 3; r++) {
            u32 h = 0x8007D490u + 12u * (u32)side + 4u * r;  // rope holders (slot, limb)
            mem_w16(h, 0xFFFF);
            mem_w16(h + 2, 0);
        }
    }
}

// N64 0x8001F354: one frame of the ropes. First ropes_follow_limbs. Then each record of each group (0x8007D2B0 +
// 120 x group + 40 x rope): the timer (+2) counts down. Vertical: while the step (+32) is nonzero the displacement
// (+8) moves by it; when the timer has run out the target (+20) flips to -0.6 x itself and the step becomes
// (target - displacement) / 6, or, once |target| < 0.1, the vertical part stops (+8 / +20 / +32 = 0; kind = 0 too if
// the outward step is 0). Outward (+12 / +24 / +36) the same, except kind 7 rebounds by 0.7 over 13 frames. When the
// timer has run out it restarts at 6 (kind 7: 13, and kind 7 becomes 6 once its outward target is positive). After
// each group, rope_shape lays its vertices out.
// No Mercy: ropes_tick (0x80022CEC). No difference found.
void ropes_tick() {
    ropes_follow_limbs();
    for (u32 g = 0; g < 4; g++) {
        for (u32 r = 0; r < 3; r++) {
            u32 rec = 0x8007D2B0u + 120u * g + 40u * r;  // rope bounce record
            f32 step = mem_f32(rec + 32);
            mem_w16(rec + 2, (u16)(mem_u16(rec + 2) - 1));
            if (step != 0.0f) {
                mem_wf32(rec + 8, mem_f32(rec + 8) + step);
                if (!(mem_s16(rec + 2) > 0)) {
                    f32 to = (f32)((f64)(-mem_f32(rec + 20)) * 0.6);
                    mem_wf32(rec + 20, to);
                    if ((f64)absf_b(to) < 0.1) {
                        f32 out_step = mem_f32(rec + 36);
                        mem_wf32(rec + 8, 0.0f);
                        mem_wf32(rec + 20, 0.0f);
                        mem_wf32(rec + 32, 0.0f);
                        if (out_step == 0.0f)
                            mem_w16(rec + 0, 0);
                    } else {
                        mem_wf32(rec + 32, (f32)((f64)(mem_f32(rec + 20) - mem_f32(rec + 8)) * 0.16666666666666666));
                    }
                }
            }
            step = mem_f32(rec + 36);
            if (step != 0.0f) {
                mem_wf32(rec + 12, mem_f32(rec + 12) + step);
                if (mem_s16(rec + 2) > 0)
                    continue;
                f64 k = mem_s16(rec + 0) != 7 ? 0.6 : 0.7;
                mem_wf32(rec + 24, (f32)((f64)(-mem_f32(rec + 24)) * k));
                if ((f64)absf_b(mem_f32(rec + 24)) < 0.1) {
                    f32 up_step = mem_f32(rec + 32);
                    mem_w32(rec + 12, 0);
                    mem_w32(rec + 24, 0);
                    mem_w32(rec + 36, 0);
                    if (up_step == 0.0f)
                        mem_w16(rec + 0, 0);
                } else {
                    f64 m = mem_s16(rec + 0) != 7 ? 0.16666666666666666 : 0.07692307692307693;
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
        rope_shape(mem_u32(0x8007CEA0u + 220u * g + 12), (s32)g);  // the group node's vertices
    }
}

// N64 0x8001F81C: for each barrier side 0-3, 0x8007D4C0[i] = 5 when its end A (0x80047C78 + 12 i) projects left of
// its end B (0x80047C48 + 12 i) through the current view (view_x_less, low 16 bits tested), else 0. The sides are
// the square of corners (+-280, 0, +-280); barrier_side_get reads the result.
// No Mercy: barrier_update (0x800231A4). No difference found.
void barrier_update() {
    for (u32 i = 0; i < 4; i++) {
        // f32[4][3] end A / end B of each side (No Mercy A_BARRIER_A / A_BARRIER_B)
        s32 v = view_x_less(0x80047C78u + 12 * i, 0x80047C48u + 12 * i);
        mem_w32(0x8007D4C0u + 4 * i, (v & 0xFFFF) != 0 ? 5u : 0u);  // u32[4]: barrier side modes
    }
}

// N64 0x8001F8AC: the word 0x8007D4C0[q & 3] barrier_update wrote.
// No Mercy: barrier_side_get (0x80023234). No difference found.
u32 barrier_side_get(s32 q) {
    return mem_u32(0x8007D4C0u + 4u * ((u32)q & 3));
}

// N64 0x8001F74C: frees the four rope nodes' (0x8007CEA0, 220 bytes each) vertex buffer (+12) and display list
// (+16) and clears both words.
// No Mercy: rope_side_free (0x80022098). No argument: loops over the four nodes itself (No Mercy frees one node it
// is given); +12 is cleared before the second free.
void rope_side_free() {
    u32 node = 0x8007CEA0;  // the rope nodes
    for (s32 i = 0; i < 4; i++) {
        heap_free(mem_u32(node + 12));  // heap free
        const u32 dl = mem_u32(node + 16);
        mem_w32(node + 12, 0);
        heap_free(dl);  // heap free
        mem_w32(node + 16, 0);
        node += 220;
    }
}

// N64 0x8001E7F0: starts a rope push on rope group 0x80047C40[side] (u8; records 0x8007D2B0 + 120 x group + 40 x
// rope, rope 0 bottom .. 2 top as rope_pull_to numbers them). `along` is negated for groups 0-1 and clamped to
// +-180. By kind (1-11; others do nothing), the records get (up, up target, out, out target; frames; step factor):
// - 1: rope 2 (-5, -10, 0, 0), 6 frames, 1/6.
// - 2: rope 2 (5, 10, 0, 0) and rope 1 (-5, -10, 0, 0), 12 frames, 1/12.
// - 3: rope 0 (5, 10, 0, 0), 12 frames, 1/12.
// - 4: rope 2 (7.5, 15, 0, 0) and rope 1 (-7.5, -15, 0, 0), 10 frames, 0.1.
// - 5: rope 1 (7.5, 15, 0, 0) and rope 0 (-7.5, -15, 0, 0), 10 frames, 0.1.
// - 6: ropes 2 / 1 / 0 out (30, 60) / (20, 40) / (10, 20), up 0, 12 frames, 1/12.
// - 7: ropes 2 / 1 / 0: (-1.5, -3, 32.5, 65) / (-1.5, -3, 20, 40) / (0, 0, 10, 20), 7 frames, 1/7.
// - 8: all three (5, 10, 0, 0), 6 frames, 1/6.
// - 9: all three of the group, along -220, and of group (group - 1) & 3, along 220: (-2.5, -5, 5, 10), 4 frames,
//   0.25 (`along` itself unused).
// - 10: all twelve records (every group): (3, 6, 0, 0), along 0, 4 frames, 0.25.
// - 11: the group's three records cleared (all but +16 / +28).
void ring_rope_push(s32 kind, s16 side, f32 along) {
    const u32 group = mem_u8(0x80047C40u + (u32)(s32)side);  // u8[4]: game side -> rope group
    if ((s32)group < 2)
        along = -along;
    if (180.0f < along)
        along = 180.0f;
    if (along < -180.0f)
        along = -180.0f;
    const u32 r0 = 0x8007D2B0u + 120u * group;  // rope 0's bounce record
    const u32 r1 = r0 + 40;
    const u32 r2 = r0 + 80;
    const s16 k16 = (s16)kind;  // sh t1
    const f32 k6 = 0.16666667f;   // 0x3E2AAAAB
    const f32 k12 = 0.083333336f; // 0x3DAAAAAB
    const f32 k10 = 0.1f;         // 0x3DCCCCCD
    const f32 k7 = 0.14285715f;   // 0x3E124925
    switch ((u32)(s32)(s16)(kind - 1)) {  // jump table 0x8004AE28
    case 0:
        func_8001E7F0_rec_set(r2, k16, 6, along, -5.0f, 0.0f, -10.0f, 0.0f, k6);
        break;
    case 1:
        func_8001E7F0_rec_set(r2, k16, 12, along, 5.0f, 0.0f, 10.0f, 0.0f, k12);
        func_8001E7F0_rec_set(r1, k16, 12, along, -5.0f, 0.0f, -10.0f, 0.0f, k12);
        break;
    case 2:
        func_8001E7F0_rec_set(r0, k16, 12, along, 5.0f, 0.0f, 10.0f, 0.0f, k12);
        break;
    case 3:
        func_8001E7F0_rec_set(r2, k16, 10, along, 7.5f, 0.0f, 15.0f, 0.0f, k10);
        func_8001E7F0_rec_set(r1, k16, 10, along, -7.5f, 0.0f, -15.0f, 0.0f, k10);
        break;
    case 4:
        func_8001E7F0_rec_set(r1, k16, 10, along, 7.5f, 0.0f, 15.0f, 0.0f, k10);
        func_8001E7F0_rec_set(r0, k16, 10, along, -7.5f, 0.0f, -15.0f, 0.0f, k10);
        break;
    case 5:
        func_8001E7F0_rec_set(r2, k16, 12, along, 0.0f, 30.0f, 0.0f, 60.0f, k12);
        func_8001E7F0_rec_set(r1, k16, 12, along, 0.0f, 20.0f, 0.0f, 40.0f, k12);
        func_8001E7F0_rec_set(r0, k16, 12, along, 0.0f, 10.0f, 0.0f, 20.0f, k12);
        break;
    case 6:
        func_8001E7F0_rec_set(r2, k16, 7, along, -1.5f, 32.5f, -3.0f, 65.0f, k7);
        func_8001E7F0_rec_set(r1, k16, 7, along, -1.5f, 20.0f, -3.0f, 40.0f, k7);
        func_8001E7F0_rec_set(r0, k16, 7, along, 0.0f, 10.0f, 0.0f, 20.0f, k7);
        break;
    case 7:
        func_8001E7F0_rec_set(r2, k16, 6, along, 5.0f, 0.0f, 10.0f, 0.0f, k6);
        func_8001E7F0_rec_set(r1, k16, 6, along, 5.0f, 0.0f, 10.0f, 0.0f, k6);
        func_8001E7F0_rec_set(r0, k16, 6, along, 5.0f, 0.0f, 10.0f, 0.0f, k6);
        break;
    case 8: {
        func_8001E7F0_rec_set(r2, k16, 4, -220.0f, -2.5f, 5.0f, -5.0f, 10.0f, 0.25f);
        func_8001E7F0_rec_set(r1, k16, 4, -220.0f, -2.5f, 5.0f, -5.0f, 10.0f, 0.25f);
        func_8001E7F0_rec_set(r0, k16, 4, -220.0f, -2.5f, 5.0f, -5.0f, 10.0f, 0.25f);
        const u32 q0 = 0x8007D2B0u + 120u * ((group - 1) & 3);  // the group before, wrapping
        func_8001E7F0_rec_set(q0 + 80, k16, 4, 220.0f, -2.5f, 5.0f, -5.0f, 10.0f, 0.25f);
        func_8001E7F0_rec_set(q0 + 40, k16, 4, 220.0f, -2.5f, 5.0f, -5.0f, 10.0f, 0.25f);
        func_8001E7F0_rec_set(q0, k16, 4, 220.0f, -2.5f, 5.0f, -5.0f, 10.0f, 0.25f);
        break;
    }
    case 9:
        for (u32 g = 0; g < 4; g++) {
            const u32 q0 = 0x8007D2B0u + 120u * g;
            // +4 is stored as the zero word (sw zero).
            func_8001E7F0_rec_set(q0 + 80, k16, 4, 0.0f, 3.0f, 0.0f, 6.0f, 0.0f, 0.25f);
            func_8001E7F0_rec_set(q0 + 40, k16, 4, 0.0f, 3.0f, 0.0f, 6.0f, 0.0f, 0.25f);
            func_8001E7F0_rec_set(q0, k16, 4, 0.0f, 3.0f, 0.0f, 6.0f, 0.0f, 0.25f);
        }
        break;
    case 10: {
        const u32 recs[3] = {r2, r1, r0};
        for (u32 i = 0; i < 3; i++) {
            const u32 rec = recs[i];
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

}  // namespace wm2000
