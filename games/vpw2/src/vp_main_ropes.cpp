// vp_main_ropes.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_main_ropes.cpp; checked against the
// machine code only.
#include "vp_funcs.h"
#include "vp_libultra.h"

namespace vpw2 {

// N64 0x8001F038: builds rope group `side`'s render node (0x800869F0 + 220 x side): 1344 bytes of vertices (+12, 84
// of 16 bytes) and a 192-byte display list (+16, rope_dl). Six draw records, one per segment between the seven
// stations: node +20 is cleared and node_attach_display(node, 0) makes a new record, which goes on the draw list;
// record +0 = 1, +44 = 24 vertices, +46 = 0, centre x (+12) = -187 + 74 i, y (+16) = 200, +48 = vertices + 192 i.
// Each record is kept in 0x80086D60[side][i] (40 bytes a side). Then the vertices' x / texture coordinates / colours
// (inline here) and their layout (rope_shape).
// No Mercy: rope_build_side (0x80021F38). No style argument: the vertex set-up No Mercy calls as
// rope_vertices_init(node, style) is inlined, and its colour is one grey per cross-section vertex (r = g = b =
// 0x80047B84[j]) instead of No Mercy's per-style r / g / b tables.
// - for station k 0-6 (x = 74 k - 224), rope 0-2, cross-section vertex j 0-3: +0 s16 x; +8 s16 s =
//   (x + rng_main() % 8 + 224) << 5; +10 s16 t = (s8)0x80047B80[j] << 5; +12 / +13 = grey, +15 = 255, +14 = grey.
//   +2 / +4 (y, z) are left for rope_shape.
void rope_build_side(s32 side) {
    const u32 node = 0x800869F0u + 220u * (u32)side;  // the side's rope render node (No Mercy 0x80084000)
    mem_w32(node + 12, heap_alloc(1344));
    const u32 dl = heap_alloc(192);
    mem_w32(node + 16, dl);
    rope_dl(dl);
    u32 slot_rec = 0x80086D60u + 40u * (u32)side;  // u32[4][10]: the side's draw records (No Mercy 0x80084370)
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
        mem_wf32(rec + 12, (f32)x);
        mem_wf32(rec + 16, 200.0f);
        mem_w32(rec + 48, mem_u32(node + 12) + off);
        mem_w32(slot_rec, rec);
        slot_rec += 4;
        x += 74;
        off += 192;
    }
    // The vertices (No Mercy's rope_vertices_init, inlined).
    u32 v = mem_u32(node + 12);
    for (s16 k = 0; k < 7; k++) {
        const s32 sx = (s32)k * 74 - 224;  // the station's x
        for (s32 r = 0; r < 3; r++) {
            for (u32 j = 0; j < 4; j++) {
                mem_w16(v + 0, (u16)sx);
                const s32 rnd = (s32)rng_main();
                mem_w16(v + 8, (u16)((u32)(sx + (rnd % 8 + 224)) << 5));
                mem_w16(v + 10, (u16)((u32)(s32)mem_s8(0x80047B80u + j) << 5));  // s8[4]: t per cross-section vertex
                mem_w8(v + 12, mem_u8(0x80047B84u + j));                         // u8[4]: grey per cross-section vertex
                mem_w8(v + 13, mem_u8(0x80047B84u + j));
                mem_w8(v + 15, 255);
                mem_w8(v + 14, mem_u8(0x80047B84u + j));
                v += 16;
            }
        }
    }
    rope_shape(mem_u32(node + 12), side);
}

// N64 0x8001F274: drags every held rope to its holder's grip. For each game side 0-3 and rope 0-2 whose holder
// (0x80086FE0 + 12 side + 4 rope: s16 slot >= 0 and s16 limb != 0) is set: the grip point is joint
// (s8)0x80047B70[limb]'s pt_a_world (0x8009D674 + 2480 slot + 124 joint) with y - 2; limbs with limb & 3 == 3 use
// the midpoint of limbs limb & ~1 and limb & ~2 (sums in single, x 0.5 in double). The point is turned into the
// side's frame - side 0 (x, z), 1 (z, x), 2 (x, -z), 3 (z, -x) - and passed as (along, out) with the height to
// rope_pull_to(side, rope, 0, 6, ...).
// No Mercy: ropes_follow_limbs (0x80022178). No difference found beyond addresses; the model blocks (2480 bytes
// here) are read from RDRAM directly (no range check in the original; the joint index can be -1).
void ropes_follow_limbs() {
    const f32 two = 2.0f;
    const f64 half = 0.5;  // f64 at 0x8004ABF0
    for (s32 side = 0; side < 4; side++) {
        for (s32 rope = 0; rope < 3; rope++) {
            const u32 h = 0x80086FE0u + 12u * (u32)side + 4u * (u32)rope;  // rope holders (No Mercy 0x800845F0)
            const s16 slot = mem_s16(h);
            const s16 limb = mem_s16(h + 2);
            if (!(slot >= 0 && limb != 0))
                continue;
            const u32 block = 2480u * (u32)(s32)slot;  // the holder's model block offset
            f32 x, z, y;
            if ((limb & 3) == 3) {
                // s8[8] at 0x80047B70: the joint each limb's grip follows.
                const s32 j1 = mem_s8(0x80047B70u + (u32)(s32)(s16)(limb & ~1));
                const s32 j2 = mem_s8(0x80047B70u + (u32)(s32)(s16)(limb & ~2));
                const u32 p = A_MODEL_JOINT_PT_A_WORLD + block + 124u * (u32)j1;
                const u32 q = A_MODEL_JOINT_PT_A_WORLD + block + 124u * (u32)j2;
                x = (f32)((f64)(mem_f32(p + 0) + mem_f32(q + 0)) * half);
                z = (f32)((f64)(mem_f32(p + 8) + mem_f32(q + 8)) * half);
                y = (f32)((f64)((mem_f32(p + 4) - two) + (mem_f32(q + 4) - two)) * half);
            } else {
                const s32 j = mem_s8(0x80047B70u + (u32)(s32)limb);
                const u32 p = A_MODEL_JOINT_PT_A_WORLD + block + 124u * (u32)j;
                y = mem_f32(p + 4) - two;
                x = mem_f32(p + 0);
                z = mem_f32(p + 8);
            }
            f32 along, out;
            switch (side) {
            case 1: along = z; out = x; break;
            case 2: along = x; out = -z; break;
            case 3: along = z; out = -x; break;
            default: along = x; out = z; break;  // side 0
            }
            rope_pull_to((s16)side, (s16)rope, 0, 6, along, out, y);
        }
    }
}

// N64 0x8001F538: puts a rope where a grip holds it and lets it bounce back from there. The record is group
// 0x80047B88[side], rope `rope` (0x80086E00 + 120 group + 40 rope). along (negated for groups 0-1, clamped to
// +-180) -> +4; height - the rope's height (u8 0x80047B8C[rope]) -> +8; out - 230 -> +12. With frames != 0 the
// targets are -0.6 x those (+20 / +24, in double) and the steps (target - displacement) x (f32)(1.0 / frames)
// (+32 / +36); with frames 0 targets and steps are cleared. +0 = kind, +2 = frames.
// No Mercy: rope_pull_to (0x80022448). No difference found.
void rope_pull_to(s16 side, s16 rope, s16 kind, s16 frames, f32 along, f32 out, f32 height) {
    const u32 group = mem_u8(0x80047B88u + (u32)(s32)side);  // u8[4]: game side -> rope group
    const f32 up = height - (f32)(s32)mem_u8(0x80047B8Cu + (u32)(s32)rope);  // u8[3]: rope heights
    out = out - 230.0f;
    if ((s32)group < 2)
        along = -along;
    if (180.0f < along)
        along = 180.0f;
    if (along < -180.0f)
        along = -180.0f;
    const u32 rec = 0x80086E00u + 120u * group + 40u * (u32)(s32)rope;  // rope bounce records (No Mercy 0x80084410)
    mem_wf32(rec + 4, along);
    mem_wf32(rec + 8, up);
    mem_wf32(rec + 12, out);
    if (frames != 0) {
        const f64 inv = 1.0 / (f64)frames;  // f64 1.0 at 0x8004ABF8
        const f64 k = 0.6;                  // f64 at 0x8004AC00
        mem_wf32(rec + 20, (f32)((f64)(-up) * k));
        mem_wf32(rec + 24, (f32)((f64)(-out) * k));
        const f32 invf = (f32)inv;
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

// Static helper (no N64 address here): a rope bounce record, 0x80086E00 + 120 x group + 40 x rope (rope 0 the
// bottom, 2 the top).
static u32 rope_rec(u32 group, u32 rope) { return 0x80086E00u + 120u * group + 40u * rope; }

// Static helper (no N64 address here): No Mercy's rope_anim_set (0x800220D0), which this game's compiler inlined
// into ring_rope_push with its constants folded (the halves, and (f32)(1.0 / frames) as 0x3E2AAAAB, 0x3DAAAAAB,
// 0x3DCCCCCD, 0x3E124925, 0x3E800000). Same stores, same values: along (+4); targets up (+20), out (+24); the
// displacement jumps to half of them (+8 / +12); steps (+32 / +36) = (target - displacement) x (f32)(1.0 / frames),
// 0 when frames is 0; +0 = kind, +2 = frames.
static void rope_anim_set(u32 rec, s16 kind, s16 frames, f32 along, f32 out, f32 up) {
    mem_wf32(rec + 4, along);
    mem_wf32(rec + 20, up);
    mem_wf32(rec + 24, out);
    mem_wf32(rec + 8, (f32)((f64)up * 0.5));
    mem_wf32(rec + 12, (f32)((f64)out * 0.5));
    if (frames != 0) {
        const f32 inv = (f32)(1.0 / (f64)frames);
        mem_wf32(rec + 32, (mem_f32(rec + 20) - mem_f32(rec + 8)) * inv);
        mem_wf32(rec + 36, (mem_f32(rec + 24) - mem_f32(rec + 12)) * inv);
    } else {
        mem_w32(rec + 32, 0);
        mem_w32(rec + 36, 0);
    }
    mem_w16(rec + 0, (u16)kind);
    mem_w16(rec + 2, (u16)frames);
}

// N64 0x8001F6AC: a push on the ropes of game side `side` (group g = u8 0x80047B88[side]; along negated for groups
// 0-1 and clamped to +-180). Per kind (jump table 0x8004AC08) each listed record gets (frames, out, up) as
// rope_anim_set does:
//  1: top (6, 0, -10)                                  2: top (12, 0, 10), middle (12, 0, -10)
//  3: bottom (12, 0, 10)                               4: top (10, 0, 15), middle (10, 0, -15)
//  5: middle (10, 0, 15), bottom (10, 0, -15)
//  6: top (12, 60, 0), middle (12, 40, 0), bottom (12, 20, 0)        - out of the ring
//  7: top (7, 65, -3), middle (7, 40, -3), bottom (7, 20, 0)         - out, with the big rebound (ropes_tick)
//  8: all three (6, 0, 10)
//  9: all three of g at along -220 and of group (g - 1) & 3 at along +220, each (4, 10, -5) (the corner)
// 10: all 12 ropes, along 0, (4, 0, 6)
// 11: all three of g reset: kind 0, frames 0, everything 0
// 12: top (12, -60, 0), middle (12, -40, 0), bottom (12, -20, 0)     - into the ring
// Other kinds do nothing.
// No Mercy: ring_rope_push (0x800225BC). No difference found in behaviour: the same kinds and values; No Mercy calls
// rope_anim_set, this game inlines it (written here through the static rope_anim_set above).
void ring_rope_push(s32 kind, s32 side, f32 along) {
    const u32 g = mem_u8(0x80047B88u + (u32)(s32)(s16)side);  // u8[4]: game side -> rope group
    if ((s32)g < 2)
        along = -along;
    if (180.0f < along)
        along = 180.0f;
    if (along < -180.0f)
        along = -180.0f;
    const s16 k = (s16)kind;  // stored as the record's kind (sh of the raw argument)
    const u32 bottom = rope_rec(g, 0), middle = rope_rec(g, 1), top = rope_rec(g, 2);
    switch ((u32)(s32)(s16)(kind - 1)) {
    case 0:  // kind 1
        rope_anim_set(top, k, 6, along, 0.0f, -10.0f);
        break;
    case 1:  // kind 2
        rope_anim_set(top, k, 12, along, 0.0f, 10.0f);
        rope_anim_set(middle, k, 12, along, 0.0f, -10.0f);
        break;
    case 2:  // kind 3
        rope_anim_set(bottom, k, 12, along, 0.0f, 10.0f);
        break;
    case 3:  // kind 4
        rope_anim_set(top, k, 10, along, 0.0f, 15.0f);
        rope_anim_set(middle, k, 10, along, 0.0f, -15.0f);
        break;
    case 4:  // kind 5
        rope_anim_set(middle, k, 10, along, 0.0f, 15.0f);
        rope_anim_set(bottom, k, 10, along, 0.0f, -15.0f);
        break;
    case 5:  // kind 6
        rope_anim_set(top, k, 12, along, 60.0f, 0.0f);
        rope_anim_set(middle, k, 12, along, 40.0f, 0.0f);
        rope_anim_set(bottom, k, 12, along, 20.0f, 0.0f);
        break;
    case 6:  // kind 7
        rope_anim_set(top, k, 7, along, 65.0f, -3.0f);
        rope_anim_set(middle, k, 7, along, 40.0f, -3.0f);
        rope_anim_set(bottom, k, 7, along, 20.0f, 0.0f);
        break;
    case 7:  // kind 8
        for (u32 r = 0; r < 3; r++)
            rope_anim_set(rope_rec(g, r), k, 6, along, 0.0f, 10.0f);
        break;
    case 8: {  // kind 9: the corner
        for (u32 r = 0; r < 3; r++)
            rope_anim_set(rope_rec(g, r), k, 4, -220.0f, 10.0f, -5.0f);
        const u32 g2 = (g - 1) & 3;
        for (u32 r = 0; r < 3; r++)
            rope_anim_set(rope_rec(g2, r), k, 4, 220.0f, 10.0f, -5.0f);
        break;
    }
    case 9:  // kind 10
        for (u32 gg = 0; gg < 4; gg++)
            for (u32 r = 0; r < 3; r++)
                rope_anim_set(rope_rec(gg, r), k, 4, 0.0f, 0.0f, 6.0f);
        break;
    case 10:  // kind 11: reset (the asm clears +4 .. +36 and kind / frames with zero words)
        for (u32 r = 0; r < 3; r++)
            rope_anim_set(rope_rec(g, r), 0, 0, 0.0f, 0.0f, 0.0f);
        break;
    case 11:  // kind 12
        rope_anim_set(top, k, 12, along, -60.0f, 0.0f);
        rope_anim_set(middle, k, 12, along, -40.0f, 0.0f);
        rope_anim_set(bottom, k, 12, along, -20.0f, 0.0f);
        break;
    default:
        break;
    }
}

// N64 0x8001FFCC: builds the ring's ropes. For each side 0-3: ring_rope_push(11, side, 0) resets its group's
// records; node_init(node, 4, 0, 0, 230); the node's local matrix (+28) = itself x a turn of 90 x side degrees about
// y; rope_build_side(side); node_tree_update(node); and the side's three holders (0x80086FE0) are cleared to slot
// -1, limb 0.
// No Mercy: ropes_build (0x80022B98). No arena argument and no rope style: rope_build_side takes only the side.
void ropes_build() {
    // ? the turn matrix lives at sp+24 in the original; A_STACK stands in for it, as ring_build does.
    const u32 rot = A_STACK + 24;
    for (s32 side = 0; side < 4; side++) {
        const u32 node = 0x800869F0u + 220u * (u32)side;  // the side's rope render node
        ring_rope_push(11, (s32)(s16)side, 0.0f);
        node_init(node, 4, 0.0f, 0.0f, 230.0f);
        mtx_rotate_y(rot, (f32)((f64)side * 90.0));  // f64 90.0 at 0x8004AC38
        f32 turn[16], local[16];
        ram_mtx_load(rot, turn);
        ram_mtx_load(node + 28, local);
        mtx_mul_obj(local, turn, local);  // in place on node +28 in the original; 0x800343C0 builds the product in a stack temporary, so out == a is safe
        ram_mtx_store(node + 28, local);
        rope_build_side(side);
        node_tree_update(node);
        for (u32 r = 0; r < 3; r++) {
            const u32 h = 0x80086FE0u + 12u * (u32)side + 4u * r;  // rope holder (slot, limb)
            mem_w16(h, 0xFFFF);
            mem_w16(h + 2, 0);
        }
    }
}

// N64 0x80020104: one frame of the ropes. First ropes_follow_limbs. Then each record of each group: the timer (+2)
// counts down. Vertical: while the step (+32) is nonzero the displacement moves by it; when the timer has run out the
// target flips to -0.6 x itself and the step becomes (target - displacement) / 6, or, once |target| < 0.1, the
// vertical part stops (+8 / +20 / +32 = 0; kind = 0 too if the outward step is 0). Outward (+12 / +24 / +36) the same,
// except kind 7 rebounds by 0.7 over 13 frames. When the timer has run out it restarts at 6 (kind 7: 13, and kind 7
// becomes 6 once its outward target is positive). After each group, rope_shape lays its vertices out.
// No Mercy: ropes_tick (0x80022CEC). No difference found.
void ropes_tick() {
    ropes_follow_limbs();
    const f64 rebound = 0.6;                   // f64 at 0x8004AC40
    const f64 rest = 0.1;                      // f64 at 0x8004AC48
    const f64 sixth = 0.16666666666666666;     // f64 at 0x8004AC50
    for (u32 g = 0; g < 4; g++) {
        for (u32 r = 0; r < 3; r++) {
            const u32 rec = rope_rec(g, r);
            f32 step = mem_f32(rec + 32);
            mem_w16(rec + 2, (u16)(mem_u16(rec + 2) - 1));
            if (step != 0.0f) {
                mem_wf32(rec + 8, mem_f32(rec + 8) + step);
                if (!(mem_s16(rec + 2) > 0)) {
                    const f32 to = (f32)((f64)(-mem_f32(rec + 20)) * rebound);
                    mem_wf32(rec + 20, to);
                    if ((f64)absf_b(to) < rest) {
                        const f32 out_step = mem_f32(rec + 36);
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
                const f64 k = mem_s16(rec + 0) != 7 ? rebound : 0.7;  // f64 0.7 at 0x8004AC58
                mem_wf32(rec + 24, (f32)((f64)(-mem_f32(rec + 24)) * k));
                if ((f64)absf_b(mem_f32(rec + 24)) < rest) {
                    const f32 up_step = mem_f32(rec + 32);
                    mem_w32(rec + 12, 0);
                    mem_w32(rec + 24, 0);
                    mem_w32(rec + 36, 0);
                    if (up_step == 0.0f)
                        mem_w16(rec + 0, 0);
                } else {
                    // f64 1/13 at 0x8004AC60 for kind 7
                    const f64 m = mem_s16(rec + 0) != 7 ? sixth : 0.07692307692307693;
                    mem_wf32(rec + 36, (f32)((f64)(mem_f32(rec + 24) - mem_f32(rec + 12)) * m));
                }
            }
            if (mem_s16(rec + 2) > 0)
                continue;
            if (mem_s16(rec + 0) != 7) {
                mem_w16(rec + 2, 6);
            } else {
                const f32 to = mem_f32(rec + 24);
                mem_w16(rec + 2, 13);
                if (0.0f < to)
                    mem_w16(rec + 0, 6);
            }
        }
        rope_shape(mem_u32(0x800869F0u + 220u * g + 12), (s32)g);  // the group node's vertices
    }
}

// N64 0x800204FC: frees the four rope nodes' vertex buffers (+12) and display lists (+16) and clears both words.
// No Mercy: ropes_free (0x800230E4), with No Mercy's rope_side_free (0x80022098) inlined into its loop. No
// difference found beyond that (the group's pairing with ropes_free is by the inlined body).
void ropes_free() {
    u32 node = 0x800869F0u;  // rope render node 0
    for (s32 i = 0; i < 4; i++) {
        heap_free(mem_u32(node + 12));
        mem_w32(node + 12, 0);
        heap_free(mem_u32(node + 16));
        mem_w32(node + 16, 0);
        node += 220;
    }
}

// N64 0x800205CC: for each barrier side 0-3, 0x80087010[i] = 5 when view_x_less(0x80047BC0 + 12 i,
// 0x80047B90 + 12 i) is nonzero in its low 16 bits, else 0. barrier_side_get reads the result.
// No Mercy: barrier_update (0x800231A4). No difference found.
void barrier_update() {
    for (u32 i = 0; i < 4; i++) {
        // f32[4][3] at 0x80047BC0 / 0x80047B90: the two ends of each barrier side.
        const s32 v = view_x_less(0x80047BC0u + 12u * i, 0x80047B90u + 12u * i);
        mem_w32(0x80087010u + 4u * i, (v & 0xFFFF) != 0 ? 5u : 0u);  // u32[4]: barrier side results
    }
}

// N64 0x8002065C: the word 0x80087010[q & 3] barrier_update wrote.
// No Mercy: barrier_side_get (0x80023234). No difference found.
u32 barrier_side_get(s32 q) {
    return mem_u32(0x80087010u + 4u * ((u32)q & 3));
}

// N64 0x8001F4FC: records who holds a rope: the s16 pair (slot, limb) at 0x80086FE0 + 12 side + 4 rope.
void rope_attach(s16 slot, s16 limb, s16 side, s16 rope) {
    const u32 h = 0x80086FE0u + 12u * (u32)(s32)side + 4u * (u32)(s32)rope;  // rope holders (No Mercy 0x800845F0)
    mem_w16(h + 0, (u16)slot);
    mem_w16(h + 2, (u16)limb);
}

}  // namespace vpw2
