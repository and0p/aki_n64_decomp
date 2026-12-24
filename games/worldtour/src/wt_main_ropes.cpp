// wt_main_ropes.cpp: see README.md. Decompiled by difference from games/revenge/src/rv_main_ropes.cpp; checked against
// the
// machine code only.
#include "wt_funcs.h"
#include "wt_libultra.h"

namespace wt {

// N64 0x8000FF08: starts a push on one rope record: along (+4); the targets up (+20) and out (+24); the
// displacement jumps straight to half of them (+8 / +12 = target / 2.0f); then over `frames` frames it steps the
// rest of the way (+32 / +36 = (target - displacement) / frames), or not at all when frames is 0. +0 = kind,
// +2 = frames.
// No Mercy: rope_anim_set (0x800220D0). Here: the halves are single-precision divides by 2.0f (not x 0.5 in
// double) and the steps divide by (f32)frames (not multiply by (f32)(1.0 / frames)).
// Revenge: rope_anim_set (0x8000FD34).
void rope_anim_set(u32 rec, s16 kind, s16 frames, f32 along, f32 out, f32 up) {
    mem_wf32(rec + 4, along);
    mem_wf32(rec + 8, up / 2.0f);
    mem_wf32(rec + 20, up);
    mem_wf32(rec + 12, out / 2.0f);
    mem_wf32(rec + 24, out);
    if (frames != 0) {
        f32 n = (f32)(s32)frames;
        mem_wf32(rec + 32, (mem_f32(rec + 20) - mem_f32(rec + 8)) / n);
        mem_wf32(rec + 36, (mem_f32(rec + 24) - mem_f32(rec + 12)) / n);
    } else {
        mem_wf32(rec + 32, 0.0f);
        mem_wf32(rec + 36, 0.0f);
    }
    mem_w16(rec + 0, (u16)kind);
    mem_w16(rec + 2, (u16)frames);
}

// N64 0x8000FFA8: drags every held rope to its holder's grip. For each side 0-3 and rope 0-2 whose holder
// (0x800587E0 + 12 x side + 4 x rope: s16 slot, s16 limb) has slot >= 0 and limb != 0: the grip point is joint
// 0x80032B80[limb]'s pt_a_world (+84 / +88 / +92) with y - 2; limbs with limb & 3 == 3 use the midpoint of limbs
// limb & ~1 and limb & ~2. The point is turned into the side's frame - side 0 (x, z), 1 (z, x), 2 (x, -z),
// 3 (z, -x) - and passed as (along, out) with the height to rope_pull_to(side, rope, 0, 6, ...).
// No Mercy: ropes_follow_limbs (0x80022178). Here: the midpoint is (a + b) / 2.0f in single precision (not x 0.5 in
// double).
void ropes_follow_limbs() {
    for (s32 side = 0; side < 4; side++) {
        for (s32 rope = 0; rope < 3; rope++) {
            u32 h = 0x800587E0u + 12u * (u32)side + 4u * (u32)rope;  // s16[4][3][2]: rope holders (slot, limb)
            s16 slot = mem_s16(h);
            s16 limb = mem_s16(h + 2);
            if (slot < 0 || limb == 0)
                continue;
            u32 jb = A_MODEL_JOINTS + 2852u * (u32)(s32)slot;
            f32 x, y, z;
            if ((limb & 3) == 3) {
                // 0x80032B80: s8[], the joint of each limb
                u32 ja = jb + 124u * (u32)(s32)mem_s8(0x80032B80u + (u32)(s32)(limb & -2));
                u32 jc = jb + 124u * (u32)(s32)mem_s8(0x80032B80u + (u32)(s32)(limb & -3));
                x = mem_f32(ja + 84) + mem_f32(jc + 84);
                y = (mem_f32(ja + 88) - 2.0f) + (mem_f32(jc + 88) - 2.0f);
                z = mem_f32(ja + 92) + mem_f32(jc + 92);
                x = x / 2.0f;
                z = z / 2.0f;
                y = y / 2.0f;
            } else {
                u32 ja = jb + 124u * (u32)(s32)mem_s8(0x80032B80u + (u32)(s32)limb);
                y = mem_f32(ja + 88) - 2.0f;
                x = mem_f32(ja + 84);
                z = mem_f32(ja + 92);
            }
            f32 along, out;
            if (side == ring_side::Right) {
                along = z;
                out = x;
            } else if (side == ring_side::Near) {
                along = x;
                out = -z;
            } else if (side == ring_side::Left) {
                along = z;
                out = -x;
            } else {  // side 0
                along = x;
                out = z;
            }
            rope_pull_to((s16)side, (s16)rope, 0, 6, along, out, y);
        }
    }
}

// N64 0x800103B0: a push on the ropes of side `side` (group g = 0x80032B98[side]; along negated for groups 0-1 and
// clamped to +-180). rope_anim_set(rec, kind, frames, along, out, up) per kind (jump table 0x80033FF8), with the
// records bottom / middle / top at 0x80058600 + 120 x g + 0 / 40 / 80:
//  1: top (6, 0, -10)                                  2: top (12, 0, 10), middle (12, 0, -10)
//  3: bottom (12, 0, 10)                               4: top (10, 0, 15), middle (10, 0, -15)
//  5: middle (10, 0, 15), bottom (10, 0, -15)
//  6: top (12, 60, 0), middle (12, 40, 0), bottom (12, 20, 0)
//  7: top (7, 65, -3), middle (7, 40, -3), bottom (7, 20, 0)
//  8: top, middle, bottom (6, 0, 10)
//  9: top, middle, bottom of g at along -220 and of group (g - 1) & 3 at along +220, each (4, 10, -5)
// 10: all 12 ropes, along 0, (4, 0, 6)
// 11: top, middle, bottom of g reset: kind 0, frames 0, everything 0
// Other kinds do nothing.
// No Mercy: ring_rope_push (0x800225BC). Here: no kind 12 (the jump table has 11 entries); kinds 8-11 set top,
// middle, bottom in that order (No Mercy's loops go bottom first).
void ring_rope_push(s16 kind, s16 side, f32 along) {
    u32 g = mem_u8(0x80032B98u + (u32)(s32)side);  // u8[4]: the side's rope group
    if ((s32)g < 2)
        along = -along;
    if (180.0f < along)
        along = 180.0f;
    if (along < -180.0f)
        along = -180.0f;
    u32 bottom = A_ROPE_STATE + 120u * g;
    u32 middle = bottom + 40;
    u32 top = bottom + 80;
    switch ((u32)((s32)kind - 1)) {
    case 0:  // kind 1
        rope_anim_set(top, kind, 6, along, 0.0f, -10.0f);
        break;
    case 1:  // kind 2
        rope_anim_set(top, kind, 12, along, 0.0f, 10.0f);
        rope_anim_set(middle, kind, 12, along, 0.0f, -10.0f);
        break;
    case 2:  // kind 3
        rope_anim_set(bottom, kind, 12, along, 0.0f, 10.0f);
        break;
    case 3:  // kind 4
        rope_anim_set(top, kind, 10, along, 0.0f, 15.0f);
        rope_anim_set(middle, kind, 10, along, 0.0f, -15.0f);
        break;
    case 4:  // kind 5
        rope_anim_set(middle, kind, 10, along, 0.0f, 15.0f);
        rope_anim_set(bottom, kind, 10, along, 0.0f, -15.0f);
        break;
    case 5:  // kind 6
        rope_anim_set(top, kind, 12, along, 60.0f, 0.0f);
        rope_anim_set(middle, kind, 12, along, 40.0f, 0.0f);
        rope_anim_set(bottom, kind, 12, along, 20.0f, 0.0f);
        break;
    case 6:  // kind 7
        rope_anim_set(top, kind, 7, along, 65.0f, -3.0f);
        rope_anim_set(middle, kind, 7, along, 40.0f, -3.0f);
        rope_anim_set(bottom, kind, 7, along, 20.0f, 0.0f);
        break;
    case 7:  // kind 8
        rope_anim_set(top, kind, 6, along, 0.0f, 10.0f);
        rope_anim_set(middle, kind, 6, along, 0.0f, 10.0f);
        rope_anim_set(bottom, kind, 6, along, 0.0f, 10.0f);
        break;
    case 8: {  // kind 9: the corner
        rope_anim_set(top, kind, 4, -220.0f, 10.0f, -5.0f);
        rope_anim_set(middle, kind, 4, -220.0f, 10.0f, -5.0f);
        rope_anim_set(bottom, kind, 4, -220.0f, 10.0f, -5.0f);
        u32 b2 = A_ROPE_STATE + 120u * (u32)(s32)(s16)((g - 1) & 3);
        rope_anim_set(b2 + 80, kind, 4, 220.0f, 10.0f, -5.0f);
        rope_anim_set(b2 + 40, kind, 4, 220.0f, 10.0f, -5.0f);
        rope_anim_set(b2, kind, 4, 220.0f, 10.0f, -5.0f);
        break;
    }
    case 9:  // kind 10: all four groups
        for (u32 b = A_ROPE_STATE; b != A_ROPE_STATE + 480; b += 120) {
            rope_anim_set(b + 80, kind, 4, 0.0f, 0.0f, 6.0f);
            rope_anim_set(b + 40, kind, 4, 0.0f, 0.0f, 6.0f);
            rope_anim_set(b, kind, 4, 0.0f, 0.0f, 6.0f);
        }
        break;
    case 10:  // kind 11: reset
        rope_anim_set(top, 0, 0, 0.0f, 0.0f, 0.0f);
        rope_anim_set(middle, 0, 0, 0.0f, 0.0f, 0.0f);
        rope_anim_set(bottom, 0, 0, 0.0f, 0.0f, 0.0f);
        break;
    default:
        break;
    }
}

// N64 0x80010B18: builds the ring's ropes. For each side 0-3: ring_rope_push(11, side, 0) resets its group's
// records; node_init(node, 4, 0, 0, 230) on rope node `side` (0x800581F0 + 220 x side, in group order); its matrix
// (+28) = itself x a turn of 90 x side degrees about y; rope_build_side(side); node_tree_update(node); and the
// side's three holders (0x800587E0) are cleared to slot -1, limb 0.
// No Mercy: ropes_build (0x80022B98). Here: no arena argument and no rope style passed to rope_build_side.
void ropes_build() {
    for (s32 side = 0; side < 4; side++) {
        u32 node = 0x800581F0u + 220u * (u32)side;  // ModelNode[4]: the rope nodes
        ring_rope_push(11, (s16)side, 0.0f);
        node_init(node, 4, 0.0f, 0.0f, 230.0f);
        f32 rot[16];
        mtx_rotate_y(rot, (f32)((f64)side * 90.0));  // f64 0x80034028
        f32 local[16];
        for (u32 i = 0; i < 16; i++)
            local[i] = mem_f32(node + 28 + 4 * i);
        mtx_mul_obj(local, rot, local);  // in place on the node's +28 in the original
        for (u32 i = 0; i < 16; i++)
            mem_wf32(node + 28 + 4 * i, local[i]);
        rope_build_side(side);
        node_tree_update(node);
        for (u32 r = 0; r < 3; r++) {
            u32 h = 0x800587E0u + 12u * (u32)side + 4u * r;  // rope holders
            mem_w16(h, 0xFFFF);
            mem_w16(h + 2, 0);
        }
    }
}

// N64 0x80010C6C: per frame: ropes_follow_limbs, then every rope record (0x80058600, 4 groups x 3 ropes) counts its
// timer (+2) down and steps its displacements: up (+8) by its step (+32) and out (+12) by its step (+36). When the
// timer has run out, a moving axis bounces: its target (+20 / +24) becomes -0.6 x itself (out: -0.7 x for kind 7)
// and the step (target - displacement) / 6 (out of kind 7: / 13); a target below 0.1 stops that axis (displacement,
// target and step 0) and, if the other axis's step is 0 too, clears the kind. Then the timer restarts at 6 (kind 7:
// 13, and the kind becomes 6 while the out target is positive). Each group's rope shape is rebuilt (rope_shape).
// No Mercy: ropes_tick (0x80022CEC). Here: the divisions by 6 / 13 are single-precision divides.
void ropes_tick() {
    ropes_follow_limbs();
    for (s32 side = 0; side < 4; side++) {
        u32 rec = A_ROPE_STATE + 120u * (u32)side;
        for (u32 r = 0; r < 3; r++, rec += 40) {
            f32 step = mem_f32(rec + 32);
            mem_w16(rec + 2, (u16)(mem_s16(rec + 2) - 1));
            if (!(step == 0.0f)) {
                mem_wf32(rec + 8, mem_f32(rec + 8) + step);
                if (mem_s16(rec + 2) <= 0) {
                    mem_wf32(rec + 20, (f32)((f64)-mem_f32(rec + 20) * 0.6));  // f64 0x80034040
                    f32 to = mem_f32(rec + 20);
                    if (std::fabs((f64)to) < 0.1) {  // f64 0x80034038
                        f32 other = mem_f32(rec + 36);
                        mem_wf32(rec + 8, 0.0f);
                        mem_wf32(rec + 20, 0.0f);
                        mem_wf32(rec + 32, 0.0f);
                        if (other == 0.0f)
                            mem_w16(rec + 0, 0);
                    } else {
                        mem_wf32(rec + 32, (to - mem_f32(rec + 8)) / 6.0f);
                    }
                }
            }
            step = mem_f32(rec + 36);
            if (!(step == 0.0f)) {
                mem_wf32(rec + 12, mem_f32(rec + 12) + step);
                if (mem_s16(rec + 2) <= 0) {
                    if (mem_s16(rec + 0) == 7)
                        mem_wf32(rec + 24, (f32)((f64)-mem_f32(rec + 24) * 0.7));  // f64 0x80034030
                    else
                        mem_wf32(rec + 24, (f32)((f64)-mem_f32(rec + 24) * 0.6));
                    f32 to = mem_f32(rec + 24);
                    if (std::fabs((f64)to) < 0.1) {
                        f32 other = mem_f32(rec + 32);
                        mem_wf32(rec + 12, 0.0f);
                        mem_wf32(rec + 24, 0.0f);
                        mem_wf32(rec + 36, 0.0f);
                        if (other == 0.0f)
                            mem_w16(rec + 0, 0);
                    } else if (mem_s16(rec + 0) == 7) {
                        mem_wf32(rec + 36, (to - mem_f32(rec + 12)) / 13.0f);
                    } else {
                        mem_wf32(rec + 36, (to - mem_f32(rec + 12)) / 6.0f);
                    }
                }
            }
            if (mem_s16(rec + 2) <= 0) {
                if (mem_s16(rec + 0) == 7) {
                    mem_w16(rec + 2, 13);
                    if (0.0f < mem_f32(rec + 24))
                        mem_w16(rec + 0, 6);
                } else {
                    mem_w16(rec + 2, 6);
                }
            }
        }
        rope_shape(mem_u32(0x800581F0u + 220u * (u32)side + 12), side);  // the rope node's +12 buffer
    }
}

// N64 0x8000CCBC: 1 when |x| < 280 and |z| < 280 (each compared in double), else 0: the point is over the ring
// (the in-ring test of the camera, the limb shadows, node_draw_mode_pick and weapons_draw).
// No Mercy: point_in_ring_area (0x800147DC). Here: no arena or context check.
// Revenge: point_in_ring_area (0x8000CF64).
s32 point_in_ring_area(f32 x, f32 z) {
    const f32 ax = x < 0.0f ? -x : x;  // abs.s
    if ((f64)ax < 280.0) {             // 0x80033FD0 (f64)
        const f32 az = z < 0.0f ? -z : z;
        if ((f64)az < 280.0)
            return 1;
    }
    return 0;
}

// N64 0x8000FD88: builds rope group `side`'s render node (0x800581F0 + 220 side): 1344 bytes of vertices (+12, 84
// of 16 bytes) and a 512-byte display list (+16, rope_dl). Six draw records, one per segment between the seven
// stations: node +20 is cleared and node_attach_display(node, 0) makes a new record, which goes on the draw list;
// record +0 = 1, +44 = 24 vertices, +46 = 0, y (+16) = 180, +48 = vertices + 192 i (consecutive segments share a
// station), x (+12) = -187 + 74 i. Each record is kept in 0x80058560[side][i] (40 bytes a side). Then the vertices
// (rope_vertices_init) and their shape (rope_shape).
// No Mercy: rope_build_side (0x80021F38). No style argument; the display list gets 512 bytes (192 there) and the
// records' y is 180 (200 there).
// Revenge: rope_build_side (0x8000FAF8).
void rope_build_side(s32 side) {
    const u32 node = 0x800581F0u + (u32)(side * 220);  // rope side render nodes (No Mercy's A_ROPE_NODES)
    mem_w32(node + 12, heap_alloc(1344));
    const u32 dl = heap_alloc(512);
    mem_w32(node + 16, dl);
    rope_dl(dl);
    u32 slot_rec = 0x80058560u + (u32)(side * 40);  // segment draw records per side (No Mercy's A_ROPE_RECS)
    u32 off = 0;
    for (s32 x = -187; x != 257; x += 74) {
        mem_w32(node + 20, 0);
        node_attach_display(node, 0);
        draw_list_add_unique(node);
        const u32 rec = mem_u32(node + 20);
        mem_w32(rec + 0, 1);
        mem_w16(rec + 44, 24);
        mem_w16(rec + 46, 0);
        mem_wf32(rec + 16, 180.0f);
        mem_w32(rec + 48, mem_u32(node + 12) + off);
        mem_wf32(rec + 12, (f32)x);
        mem_w32(slot_rec, rec);
        slot_rec += 4;
        off += 192;
    }
    rope_vertices_init(node);
    rope_shape(mem_u32(node + 12), side);
}

// N64 0x80010244: puts a rope where a grip holds it and lets it bounce back from there. The record is
// 0x80058600 + group * 120 + rope * 40, group = the side's rope group (u8 table 0x80032B98[side]). along (negated for
// groups 0-1, clamped to +-180) -> +4; height - the rope's height (A_ROPE_HEIGHTS) -> +8; out - 230 -> +12. With
// frames != 0 the targets are -displacement x the f64 at 0x80033FF0 (+20 / +24) and the steps
// (target - displacement) / (f32)frames (+32 / +36); with frames 0 only the steps are cleared. +0 = kind, +2 = frames.
// No Mercy: rope_pull_to (0x80022448). The steps divide by (f32)frames in f32 instead of multiplying by
// (f32)(1.0 / frames); frames 0 clears only the steps (+32 / +36), not the targets.
void rope_pull_to(s16 side, s16 rope, s16 kind, s16 frames, f32 along, f32 out, f32 height) {
    u32 group = mem_u8(0x80032B98 + (u32)(s32)side);  // u8[4]: rope group per ring side
    f32 up = height - (f32)(s32)mem_u8(A_ROPE_HEIGHTS + (u32)(s32)rope);
    out = out - 230.0f;
    if ((s32)group < 2)
        along = -along;
    if (180.0f < along)
        along = 180.0f;
    if (along < -180.0f)
        along = -180.0f;
    u32 rec = A_ROPE_STATE + group * 120 + (u32)(s32)rope * 40;
    mem_wf32(rec + 4, along);
    mem_wf32(rec + 8, up);
    mem_wf32(rec + 12, out);
    if (frames != 0) {
        f64 k = mem_f64(0x80033FF0);  // rebound factor, 0.6 in the image (as No Mercy's)
        f32 up_to = (f32)((f64)(-up) * k);
        f32 out_to = (f32)((f64)(-out) * k);
        f32 nframes = (f32)(s32)frames;
        mem_wf32(rec + 20, up_to);
        mem_wf32(rec + 24, out_to);
        mem_wf32(rec + 32, (up_to - mem_f32(rec + 8)) / nframes);
        mem_wf32(rec + 36, (out_to - mem_f32(rec + 12)) / nframes);
    } else {
        mem_wf32(rec + 32, 0.0f);
        mem_wf32(rec + 36, 0.0f);
    }
    mem_w16(rec + 0, (u16)kind);
    mem_w16(rec + 2, (u16)frames);
}

// N64 0x80010F2C: frees the four 220-byte rope nodes' buffers (0x800581F0-0x80058560), rope_side_free on each.
// No Mercy: ropes_free (0x800230E4). No difference found (the per-node part is rope_side_free in both games).
void ropes_free() {
    u32 node = 0x800581F0;  // rope nodes, 4 x 220 bytes
    do {
        rope_side_free(node);
        node += 220;
    } while (node != 0x80058560);
}

// N64 0x8000FECC: frees a rope node's two buffers (+12 and +16, heap_free) and clears both words.
// (Group file has no counterpart; wt_main_ropes.cpp notes this is No Mercy's rope_side_free (0x80022098).)
void rope_side_free(u32 node) {
    heap_free(mem_u32(node + 12));
    mem_w32(node + 12, 0);
    heap_free(mem_u32(node + 16));
    mem_w32(node + 16, 0);
}

// N64 0x80010F74: fills the u32 table 0x80058810 (4 words, one per diagonal quadrant; weapons_draw /
// node_draw_mode_pick read it) with 5 or 0: for each quadrant two apron corners (+-280, 0, +-280) are compared by
// view_x_less (is a left of b on screen, by the view-projection matrix at 0x80042C80); 5 when it returns nonzero.
// - Quadrant 0: a = (280, 0, 280), b = (280, 0, -280); 1: a = (-280, 0, 280), b = (280, 0, 280);
//   2: a = (280, 0, -280), b = (-280, 0, -280); 3: a = (-280, 0, -280), b = (-280, 0, 280).
// - a is the stack vector sp+100, b sp+88; their y (0) is set once before the loop.
// Revenge: barrier_update (0x80011334).
void barrier_update() {
    f32 a[3];  // sp+100
    f32 b[3];  // sp+88
    b[1] = 0.0f;
    a[1] = 0.0f;
    u32 table = 0x80058810;  // u32[4]: per-quadrant value for render node byte +0x18
    for (s32 q = 0; q != 4; q++, table += 4) {
        if (q == 0) {
            b[0] = 280.0f;
            b[2] = -280.0f;
            a[0] = 280.0f;
            a[2] = 280.0f;
        } else if (q == 1) {
            b[0] = 280.0f;
            b[2] = 280.0f;
            a[0] = -280.0f;
            a[2] = 280.0f;
        } else if (q == 2) {
            b[0] = -280.0f;
            b[2] = -280.0f;
            a[0] = 280.0f;
            a[2] = -280.0f;
        } else {
            b[0] = -280.0f;
            b[2] = 280.0f;
            a[0] = -280.0f;
            a[2] = -280.0f;
        }
        if (view_x_less(a, b) != 0)
            mem_w32(table, 5);
        else
            mem_w32(table, 0);
    }
}

// N64 0x800020EC with the two points at host pointers (barrier_update's stack vectors). Same code as below.
// Revenge: view_x_less (0x80001CA0).
s32 view_x_less(const f32 *a, const f32 *b) {
    const u32 m = 0x80042C80;  // f32[4][4]: the view-projection matrix
    f32 ax = a[0], ay = a[1], az = a[2];
    f32 m00 = mem_f32(m + 0), m10 = mem_f32(m + 16), m20 = mem_f32(m + 32), m30 = mem_f32(m + 48);
    f32 m02 = mem_f32(m + 8), m12 = mem_f32(m + 24), m22 = mem_f32(m + 40), m32 = mem_f32(m + 56);
    f32 a_x = m30 + ((m00 * ax + m10 * ay) + m20 * az);
    f32 a_z = m32 + ((m02 * ax + m12 * ay) + m22 * az);
    f32 bx = b[0], by = b[1], bz = b[2];
    f32 b_x = m30 + ((m00 * bx + m10 * by) + m20 * bz);
    f32 b_z = m32 + ((m02 * bx + m12 * by) + m22 * bz);
    a_z = a_z + 1000.0f;
    b_z = b_z + 1000.0f;
    f32 qa = a_x / a_z;
    f32 qb = b_x / b_z;
    return (qa < qb) ? 1 : 0;
}

// N64 0x800020EC: 1 when point a projects left of point b (f32[3] in RDRAM) through the view-projection matrix at
// 0x80042C80 (f32[4][4], row-major), else 0: x' = column 0 and z' = column 2 of the transform (row 3 the
// translation), and a's x' / (z' + 1000) is compared with b's.
s32 view_x_less(u32 a, u32 b) {
    const u32 m = 0x80042C80;  // f32[4][4]: the view-projection matrix (also used by scene_depth_sort)
    f32 ax = mem_f32(a + 0), ay = mem_f32(a + 4), az = mem_f32(a + 8);
    f32 m00 = mem_f32(m + 0), m10 = mem_f32(m + 16), m20 = mem_f32(m + 32), m30 = mem_f32(m + 48);
    f32 m02 = mem_f32(m + 8), m12 = mem_f32(m + 24), m22 = mem_f32(m + 40), m32 = mem_f32(m + 56);
    f32 a_x = m30 + ((m00 * ax + m10 * ay) + m20 * az);
    f32 a_z = m32 + ((m02 * ax + m12 * ay) + m22 * az);
    f32 bx = mem_f32(b + 0), by = mem_f32(b + 4), bz = mem_f32(b + 8);
    f32 b_x = m30 + ((m00 * bx + m10 * by) + m20 * bz);
    f32 b_z = m32 + ((m02 * bx + m12 * by) + m22 * bz);
    a_z = a_z + 1000.0f;
    b_z = b_z + 1000.0f;
    f32 qa = a_x / a_z;
    f32 qb = b_x / b_z;
    return (qa < qb) ? 1 : 0;
}

}  // namespace wt
