// Main segment 0x80021F38-0x8002324C: the ring ropes (four side nodes with their vertices and draw records, the
// 12 bounce records, the pushes ring_rope_push applies, the ropes that follow a holding limb, show / hide) and the
// barrier sides' camera test. Static port from the asm and IDA drafts, not yet run against a recording.
//
// A rope bounce record (40 bytes, 0x80084410 + 120 x group + 40 x rope; rope 0 the bottom, 2 the top, heights
// 140 / 175 / 210 from 0x80052888): +0 s16 kind (the push that started it; 0 at rest, 7 the big outward bounce),
// +2 s16 frames to the next half-swing, +4 f32 where along the rope it is pushed (-180..180), +8 f32 vertical
// displacement, +12 f32 outward displacement (from the rope line at 230), +20 / +24 f32 the vertical / outward value
// this half-swing heads for, +32 / +36 f32 the per-frame steps. +16 / +28 are not touched here.
// A group is a render side (node 0x80084000 + 220 x group); the game's side 0-3 maps to group 0x80052884[side]
// (0, 3, 2, 1).
#include "nm_funcs.h"
#include "nm_main_ring.h"
#include "nm_main_ropes.h"
#include "nm_libultra.h"
#include "nm_main_boot.h"
#include "nm_main_scene.h"

namespace nm {

namespace {

enum : u32 {
    A_LIMB_JOINT = 0x80052840,    // s8[8]: the joint a limb's rope grip follows (-1, 18, 10, -1, -1, 15, 8, -1)
    A_SIDE_GROUP = 0x80052884,    // u8[4]: game side -> rope group (0, 3, 2, 1)
    A_ROPE_HEIGHT = 0x80052888,   // u8[3]: rope heights 140, 175, 210 (bottom to top)
    A_BARRIER_B = 0x8005288C,     // f32[4][3]: one end of each barrier side ((280,0,-280), (280,0,280), (-280,0,-280), (-280,0,280))
    A_BARRIER_A = 0x800528BC,     // f32[4][3]: the other end ((280,0,280), (-280,0,280), (280,0,-280), (-280,0,-280))
    A_HALF_A = 0x80055DC0,        // f64 0.5 (rope_anim_set)
    A_ONE_A = 0x80055DC8,         // f64 1.0 (rope_anim_set)
    A_HALF_B = 0x80055DD0,        // f64 0.5 (ropes_follow_limbs)
    A_ONE_B = 0x80055DD8,         // f64 1.0 (rope_pull_to)
    A_REBOUND_B = 0x80055DE0,     // f64 0.6 (rope_pull_to)
    A_QUARTER = 0x80055E18,       // f64 90.0 (ropes_build)
    A_REBOUND = 0x80055E20,       // f64 0.6: each half-swing heads for -0.6 x the last target
    A_REST = 0x80055E28,          // f64 0.1: a target smaller than this stops the rope
    A_SIXTH = 0x80055E30,         // f64 1/6: a half-swing takes 6 frames
    A_REBOUND_BIG = 0x80055E38,   // f64 0.7: kind 7's outward rebound
    A_THIRTEENTH = 0x80055E40,    // f64 1/13: kind 7's outward half-swing takes 13 frames
    A_ROPE_NODES = 0x80084000,    // 4 render nodes of 220 bytes, one per rope group
    A_ROPE_RECS = 0x80084370,     // u32[4][10]: each group's six draw records (6 used of 10)
    A_ROPES = 0x80084410,         // 4 groups x 3 bounce records of 40 bytes (see above)
    A_ROPE_HOLDERS = 0x800845F0,  // s16 (slot, limb) per [side][rope], 12 bytes a side: who holds it (rope_attach)
    A_BARRIER = 0x80084620,       // u32[4]: 5 when the side's far end projects left of its near end, else 0
    A_MODELS = 0x800A1130,        // the wrestlers' 2852-byte model blocks
};
enum { NODE_SIZE = 220, GROUP_SIZE = 120, REC_SIZE = 40 };

// Record fields.
enum : u32 { R_KIND = 0, R_TIMER = 2, R_ALONG = 4, R_UP = 8, R_OUT = 12, R_UP_TO = 20, R_OUT_TO = 24, R_UP_STEP = 32,
             R_OUT_STEP = 36 };

inline u32 rope_rec(u32 group, u32 rope) { return A_ROPES + GROUP_SIZE * group + REC_SIZE * rope; }

// One f32 the asm loads from the model blocks' RAM (0x800A1130 + 2852 x 4). Inside g_models it reads the host
// block, which is authoritative (the RAM image there is only refreshed at sync points): word-swapped fields are
// copied as host floats, raw byte runs (_unk00, _unk18, each joint's _unk30) hold the big-endian RAM bytes and are
// reassembled. Outside the four blocks it reads the RAM image as the original does.
f32 model_f32(u32 a) {
    u32 off = a - A_MODELS;
    if (a < A_MODELS || off + 4 > (u32)sizeof(g_models))
        return mem_f32(a);
    u32 in = off % (u32)sizeof(ModelBlock);
    const u8 *b = (const u8 *)&g_models[off / (u32)sizeof(ModelBlock)] + in;
    bool raw = in < 0x0C || (in >= 0x18 && in < 0x78);
    if (in >= 0x7C) {
        u32 jo = (in - 0x7C) % (u32)sizeof(ModelJoint);
        raw = jo >= 0x30 && jo < 0x48;
    }
    f32 f;
    if (raw) {
        u32 v = ((u32)b[0] << 24) | ((u32)b[1] << 16) | ((u32)b[2] << 8) | (u32)b[3];
        std::memcpy(&f, &v, 4);
    } else {
        std::memcpy(&f, b, 4);
    }
    return f;
}

// The world point a limb's grip follows: the asm loads 0x800A1184 + 2852 x slot + 124 x j with no range check
// (joint j's pt_a_world for j 1-22). The table only gives joints 8, 10, 15 and 18 for the limbs that hold ropes
// (1-3, 5-7); limb 4 (j = -1) would land on the previous block's joint 22 pt_a_world (or before block 0 for slot 0).
Vec3 grip_point(s32 slot, s32 j) {
    if (slot >= 0 && slot < 4 && j >= 1 && j <= 22)
        return g_models[slot].joint[j - 1].pt_a_world;
    u32 a = A_MODELS + 84 + 2852u * (u32)slot + 124u * (u32)j;
    return Vec3{model_f32(a), model_f32(a + 4), model_f32(a + 8)};
}

}  // namespace

// N64 0x80021F38: builds rope group `side`'s render node (0x80084000 + 220 x side): 1344 bytes of vertices (+12, 84
// of 16 bytes) and a 192-byte display list (+16, rope_dl). Six draw records, one per segment between the seven
// stations: node +20 is cleared and node_attach_display(node, 0) makes a new record, which goes on the draw list;
// record +0 = 1, +44 = 24 vertices, +46 = 0, centre x (+12) = -187 + 74 i, y (+16) = 200, +48 = vertices + 192 i
// (consecutive segments share a station). Each record is kept in 0x80084370[side][i]. Then the vertex colours
// (rope_vertices_init with `style`) and their layout (rope_shape).
void rope_build_side(s32 side, s16 style) {
    u32 node = A_ROPE_NODES + NODE_SIZE * (u32)side;
    mem_w32(node + 12, heap_alloc(1344));
    u32 dl = heap_alloc(192);
    mem_w32(node + 16, dl);
    rope_dl(dl);
    u32 slot_rec = A_ROPE_RECS + 40u * (u32)side;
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
    rope_vertices_init(node, style);
    rope_shape(mem_u32(node + 12), side);
}

// N64 0x80022098: frees a rope node's vertices (+12) and display list (+16) and clears both words.
void rope_side_free(u32 node) {
    heap_free(mem_u32(node + 12));
    mem_w32(node + 12, 0);
    heap_free(mem_u32(node + 16));
    mem_w32(node + 16, 0);
}

// N64 0x800220D0: starts a push on one bounce record: along (+4); the targets up (+20) and out (+24); the
// displacement jumps straight to half of them (+8 / +12 = 0.5 x, in double); then over `frames` frames it steps the
// rest of the way (+32 / +36 = (target - displacement) x (f32)(1.0 / frames)), or not at all when frames is 0. +0 =
// kind, +2 = frames.
void rope_anim_set(u32 rec, s16 kind, s16 frames, f32 along, f32 out, f32 up) {
    mem_wf32(rec + R_ALONG, along);
    mem_wf32(rec + R_UP_TO, up);
    mem_wf32(rec + R_OUT_TO, out);
    mem_wf32(rec + R_UP, (f32)((f64)up * mem_f64(A_HALF_A)));
    mem_wf32(rec + R_OUT, (f32)((f64)out * mem_f64(A_HALF_A)));
    if (frames != 0) {
        f32 inv = (f32)(mem_f64(A_ONE_A) / (f64)frames);
        mem_wf32(rec + R_UP_STEP, (mem_f32(rec + R_UP_TO) - mem_f32(rec + R_UP)) * inv);
        mem_wf32(rec + R_OUT_STEP, (mem_f32(rec + R_OUT_TO) - mem_f32(rec + R_OUT)) * inv);
    } else {
        mem_w32(rec + R_UP_STEP, 0);
        mem_w32(rec + R_OUT_STEP, 0);
    }
    mem_w16(rec + R_KIND, (u16)kind);
    mem_w16(rec + R_TIMER, (u16)frames);
}

// N64 0x80022178: drags every held rope to its holder's grip. For each game side 0-3 and rope 0-2 whose holder
// (0x800845F0: slot >= 0 and limb != 0) is set: the grip point is joint 0x80052840[limb]'s pt_a_world with y - 2;
// limbs 3 and 7 (limb & 3 == 3) use the midpoint of limbs limb & ~1 and limb & ~2 (sums in single, x 0.5 in double).
// The point is turned into the side's frame - side 0 (x, z), 1 (z, x), 2 (x, -z), 3 (z, -x) - and passed as
// (along, out) with the height to rope_pull_to(side, rope, 0, 6, ...).
void ropes_follow_limbs() {
    const f32 two = 2.0f;
    for (s32 side = 0; side < 4; side++) {
        for (s32 rope = 0; rope < 3; rope++) {
            u32 h = A_ROPE_HOLDERS + 12u * (u32)side + 4u * (u32)rope;
            s16 slot = mem_s16(h);
            s16 limb = mem_s16(h + 2);
            if (!(slot >= 0 && limb != 0))
                continue;
            f32 x, z, y;
            if ((limb & 3) == 3) {
                Vec3 p = grip_point(slot, mem_s8(A_LIMB_JOINT + (u32)(s32)(s16)(limb & ~1)));
                Vec3 q = grip_point(slot, mem_s8(A_LIMB_JOINT + (u32)(s32)(s16)(limb & ~2)));
                f64 half = mem_f64(A_HALF_B);
                x = (f32)((f64)(p.x + q.x) * half);
                z = (f32)((f64)(p.z + q.z) * half);
                y = (f32)((f64)((p.y - two) + (q.y - two)) * half);
            } else {
                Vec3 p = grip_point(slot, mem_s8(A_LIMB_JOINT + (u32)(s32)limb));
                y = p.y - two;
                x = p.x;
                z = p.z;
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

// N64 0x80022448: puts a rope where a grip holds it and lets it bounce back from there. The record is group
// 0x80052884[side], rope `rope`. along (negated for groups 0-1, clamped to +-180) -> +4; height - the rope's height
// (0x80052888) -> +8; out - 230 -> +12. With frames != 0 the targets are -0.6 x those (+20 / +24, in double) and the
// steps (target - displacement) x (f32)(1.0 / frames); with frames 0 targets and steps are cleared. +0 = kind,
// +2 = frames.
void rope_pull_to(s16 side, s16 rope, s16 kind, s16 frames, f32 along, f32 out, f32 height) {
    u32 group = mem_u8(A_SIDE_GROUP + (u32)(s32)side);
    f32 up = height - (f32)(s32)mem_u8(A_ROPE_HEIGHT + (u32)(s32)rope);
    out = out - 230.0f;
    if ((s32)group < 2)
        along = -along;
    if (180.0f < along)
        along = 180.0f;
    if (along < -180.0f)
        along = -180.0f;
    u32 rec = A_ROPES + GROUP_SIZE * group + REC_SIZE * (u32)(s32)rope;
    mem_wf32(rec + R_ALONG, along);
    mem_wf32(rec + R_UP, up);
    mem_wf32(rec + R_OUT, out);
    if (frames != 0) {
        f64 inv = mem_f64(A_ONE_B) / (f64)frames;
        f64 k = mem_f64(A_REBOUND_B);
        mem_wf32(rec + R_UP_TO, (f32)((f64)(-up) * k));
        mem_wf32(rec + R_OUT_TO, (f32)((f64)(-out) * k));
        f32 invf = (f32)inv;
        mem_wf32(rec + R_UP_STEP, (mem_f32(rec + R_UP_TO) - mem_f32(rec + R_UP)) * invf);
        mem_wf32(rec + R_OUT_STEP, (mem_f32(rec + R_OUT_TO) - mem_f32(rec + R_OUT)) * invf);
    } else {
        mem_w32(rec + R_UP_TO, 0);
        mem_w32(rec + R_OUT_TO, 0);
        mem_w32(rec + R_UP_STEP, 0);
        mem_w32(rec + R_OUT_STEP, 0);
    }
    mem_w16(rec + R_KIND, (u16)kind);
    mem_w16(rec + R_TIMER, (u16)frames);
}

// N64 0x800225BC: a push on the ropes of game side `side` (group g = 0x80052884[side]; along negated for groups 0-1
// and clamped to +-180). rope_anim_set(rec, kind, frames, along, out, up) per kind (jump table 0x80055DE8):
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
// Other kinds do nothing. The anim_frame_events push codes come here (kind from 0x80047F20).
void ring_rope_push(s16 kind, s16 side, f32 along) {
    u32 g = mem_u8(A_SIDE_GROUP + (u32)(s32)side);
    if ((s32)g < 2)
        along = -along;
    if (180.0f < along)
        along = 180.0f;
    if (along < -180.0f)
        along = -180.0f;
    u32 bottom = rope_rec(g, 0), middle = rope_rec(g, 1), top = rope_rec(g, 2);
    switch ((u32)(s32)(s16)(kind - 1)) {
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
        for (u32 r = 0; r < 3; r++)
            rope_anim_set(rope_rec(g, r), kind, 6, along, 0.0f, 10.0f);
        break;
    case 8: {  // kind 9
        for (u32 r = 0; r < 3; r++)
            rope_anim_set(rope_rec(g, r), kind, 4, -220.0f, 10.0f, -5.0f);
        u32 g2 = (g - 1) & 3;
        for (u32 r = 0; r < 3; r++)
            rope_anim_set(rope_rec(g2, r), kind, 4, 220.0f, 10.0f, -5.0f);
        break;
    }
    case 9:  // kind 10
        for (u32 gg = 0; gg < 4; gg++)
            for (u32 r = 0; r < 3; r++)
                rope_anim_set(rope_rec(gg, r), kind, 4, 0.0f, 0.0f, 6.0f);
        break;
    case 10:  // kind 11
        for (u32 r = 0; r < 3; r++)
            rope_anim_set(rope_rec(g, r), 0, 0, 0.0f, 0.0f, 0.0f);
        break;
    case 11:  // kind 12
        rope_anim_set(top, kind, 12, along, -60.0f, 0.0f);
        rope_anim_set(middle, kind, 12, along, -40.0f, 0.0f);
        rope_anim_set(bottom, kind, 12, along, -20.0f, 0.0f);
        break;
    default:
        break;
    }
}

// N64 0x80022B98: builds the ring's ropes. Rope style = arena when (s16)arena < 11, else 0. For each side 0-3:
// ring_rope_push(11, side, 0) resets its group's records; node_init(node, 4, 0, 0, 230); the node's local matrix
// (+28) = itself x a turn of 90 x side degrees about y; rope_build_side(side, style); node_tree_update(node); and the
// side's three holders (0x800845F0) are cleared to slot -1, limb 0.
void ropes_build(s16 arena) {
    s16 style = (s16)(arena & -(s32)(arena < 11));
    for (s32 side = 0; side < 4; side++) {
        u32 node = A_ROPE_NODES + NODE_SIZE * (u32)side;
        ring_rope_push(11, (s16)side, 0.0f);
        node_init(node, 4, 0.0f, 0.0f, 230.0f);
        f32 rot[16];
        mtx_rotate_y(rot, (f32)((f64)side * mem_f64(A_QUARTER)));
        f32 local[16];
        for (u32 i = 0; i < 16; i++)
            local[i] = mem_f32(node + 28 + 4 * i);
        mtx_mul_obj(local, rot, local);  // in place on node +28 in the original
        for (u32 i = 0; i < 16; i++)
            mem_wf32(node + 28 + 4 * i, local[i]);
        rope_build_side(side, style);
        node_tree_update(node);
        for (u32 r = 0; r < 3; r++) {
            u32 h = A_ROPE_HOLDERS + 12u * (u32)side + 4u * r;
            mem_w16(h, 0xFFFF);
            mem_w16(h + 2, 0);
        }
    }
}

// N64 0x80022CEC: one frame of the ropes. First ropes_follow_limbs. Then each record of each group: the timer (+2)
// counts down. Vertical: while the step (+32) is nonzero the displacement moves by it; when the timer has run out the
// target flips to -0.6 x itself and the step becomes (target - displacement) / 6, or, once |target| < 0.1, the
// vertical part stops (+8 / +20 / +32 = 0; kind = 0 too if the outward step is 0). Outward (+12 / +24 / +36) the same,
// except kind 7 rebounds by 0.7 over 13 frames. When the timer has run out it restarts at 6 (kind 7: 13, and kind 7
// becomes 6 once its outward target is positive). After each group, rope_shape lays its vertices out.
void ropes_tick() {
    ropes_follow_limbs();
    const f64 rebound = mem_f64(A_REBOUND), rest = mem_f64(A_REST), sixth = mem_f64(A_SIXTH);
    for (u32 g = 0; g < 4; g++) {
        for (u32 r = 0; r < 3; r++) {
            u32 rec = rope_rec(g, r);
            f32 step = mem_f32(rec + R_UP_STEP);
            mem_w16(rec + R_TIMER, (u16)(mem_u16(rec + R_TIMER) - 1));
            if (step != 0.0f) {
                mem_wf32(rec + R_UP, mem_f32(rec + R_UP) + step);
                if (!(mem_s16(rec + R_TIMER) > 0)) {
                    f32 to = (f32)((f64)(-mem_f32(rec + R_UP_TO)) * rebound);
                    mem_wf32(rec + R_UP_TO, to);
                    if ((f64)absf_b(to) < rest) {
                        f32 out_step = mem_f32(rec + R_OUT_STEP);
                        mem_wf32(rec + R_UP, 0.0f);
                        mem_wf32(rec + R_UP_TO, 0.0f);
                        mem_wf32(rec + R_UP_STEP, 0.0f);
                        if (out_step == 0.0f)
                            mem_w16(rec + R_KIND, 0);
                    } else {
                        mem_wf32(rec + R_UP_STEP,
                                 (f32)((f64)(mem_f32(rec + R_UP_TO) - mem_f32(rec + R_UP)) * sixth));
                    }
                }
            }
            step = mem_f32(rec + R_OUT_STEP);
            if (step != 0.0f) {
                mem_wf32(rec + R_OUT, mem_f32(rec + R_OUT) + step);
                if (mem_s16(rec + R_TIMER) > 0)
                    continue;
                f64 k = mem_s16(rec + R_KIND) != 7 ? rebound : mem_f64(A_REBOUND_BIG);
                mem_wf32(rec + R_OUT_TO, (f32)((f64)(-mem_f32(rec + R_OUT_TO)) * k));
                if ((f64)absf_b(mem_f32(rec + R_OUT_TO)) < rest) {
                    f32 up_step = mem_f32(rec + R_UP_STEP);
                    mem_w32(rec + R_OUT, 0);
                    mem_w32(rec + R_OUT_TO, 0);
                    mem_w32(rec + R_OUT_STEP, 0);
                    if (up_step == 0.0f)
                        mem_w16(rec + R_KIND, 0);
                } else {
                    f64 m = mem_s16(rec + R_KIND) != 7 ? sixth : mem_f64(A_THIRTEENTH);
                    mem_wf32(rec + R_OUT_STEP,
                             (f32)((f64)(mem_f32(rec + R_OUT_TO) - mem_f32(rec + R_OUT)) * m));
                }
            }
            if (mem_s16(rec + R_TIMER) > 0)
                continue;
            if (mem_s16(rec + R_KIND) != 7) {
                mem_w16(rec + R_TIMER, 6);
            } else {
                f32 to = mem_f32(rec + R_OUT_TO);
                mem_w16(rec + R_TIMER, 13);
                if (0.0f < to)
                    mem_w16(rec + R_KIND, 6);
            }
        }
        rope_shape(mem_u32(A_ROPE_NODES + NODE_SIZE * g + 12), (s32)g);
    }
}

// N64 0x800230E4: frees the four rope nodes' buffers (rope_side_free).
void ropes_free() {
    u32 node = A_ROPE_NODES;
    for (s32 i = 0; i < 4; i++) {
        rope_side_free(node);
        node += NODE_SIZE;
    }
}

// N64 0x8002312C: show (nonzero: clear bit 0x80 of each rope node's byte +24) or hide (set it) the ropes.
void ropes_set_visible(s16 show) {
    u32 a = A_ROPE_NODES + 24;
    if (show != 0) {
        for (s32 i = 0; i < 4; i++, a += NODE_SIZE)
            mem_w8(a, (u8)(mem_u8(a) & 0x7F));
    } else {
        for (s32 i = 0; i < 4; i++, a += NODE_SIZE)
            mem_w8(a, (u8)(mem_u8(a) | 0x80));
    }
}

// N64 0x80023190: 1 when the ropes are shown (bit 0x80 of rope node 0's byte +24 clear).
s32 ropes_visible() {
    return (s32)((u32)mem_u8(A_ROPE_NODES + 24) >> 7) ^ 1;
}

// N64 0x800231A4: for each barrier side 0-3, 0x80084620[i] = 5 when its end A (0x800528BC + 12 i) projects left of
// its end B (0x8005288C + 12 i) through the current view (view_x_less, low 16 bits tested), else 0. The sides are
// the square of corners (+-280, 0, +-280); shadow_node_place reads the result through barrier_side_get.
void barrier_update() {
    for (u32 i = 0; i < 4; i++) {
        s32 v = view_x_less(A_BARRIER_A + 12 * i, A_BARRIER_B + 12 * i);
        mem_w32(A_BARRIER + 4 * i, (v & 0xFFFF) != 0 ? 5u : 0u);
    }
}

// N64 0x80023234: the word 0x80084620[q & 3] barrier_update wrote.
u32 barrier_side_get(s32 q) {
    return mem_u32(A_BARRIER + 4u * ((u32)q & 3));
}

}  // namespace nm
