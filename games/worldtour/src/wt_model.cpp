// wt_model.cpp: see README.md. Decompiled by difference from games/revenge/src/rv_model.cpp; checked against the
// machine code only.
#include "wt_funcs.h"
#include "wt_libultra.h"

namespace wt {

// Host helper (no N64 address): reads a 4x4 f32 matrix the game keeps in RDRAM into a host array, so the
// declared host-pointer matrix builders (mtx_mul, mtx_rotate_joint, mtx_set_translation, mtx_rotate_y) can work
// on it.
static void mtx_from_rdram(u32 addr, f32 *m) {
    for (u32 i = 0; i < 16; i++)
        m[i] = mem_f32(addr + 4 * i);
}

// Host helper (no N64 address): writes a host 4x4 f32 matrix back into RDRAM at addr.
static void mtx_to_rdram(u32 addr, const f32 *m) {
    for (u32 i = 0; i < 16; i++)
        mem_wf32(addr + 4 * i, m[i]);
}

// Host helper (no N64 address): mtx_mul (0x80002004) on three matrices that live in RDRAM: out = a x b,
// through host temporaries (mtx_mul writes all 16 elements of out).
static void mtx_mul4_rdram(u32 a, u32 b, u32 out) {
    f32 ma[16], mb[16], mo[16];
    mtx_from_rdram(a, ma);
    mtx_from_rdram(b, mb);
    mtx_mul(ma, mb, mo);
    mtx_to_rdram(out, mo);
}

// N64 0x80002274: walks a render-node tree (RDRAM: +0 parent, +4 first child, +8 next sibling, +0x1C local
// matrix, +0x5C world matrix): a root's world is a copy of its local, any other node's world is local x the
// parent's world; children are walked recursively, siblings in the loop.
// No Mercy: node_tree_update (0x80002268). No difference found (the root's copy is bcopy, mem_copy, here too).
// Revenge: node_tree_update (0x80001DC4).
void node_tree_update(u32 node) {
    while (node != 0) {
        u32 parent = mem_u32(node + 0);
        if (parent == 0)
            mem_copy(node + 0x1C, node + 0x5C, 64);  // bcopy(local, world, 64)
        else
            mtx_mul4_rdram(node + 0x1C, parent + 0x5C, node + 0x5C);
        u32 child = mem_u32(node + 4);
        if (child != 0)
            node_tree_update(child);
        node = mem_u32(node + 8);
    }
}

// N64 0x80008D54: a rotation of `deg` degrees about y into the host matrix m.
// No Mercy: mtx_rotate_y (0x80010FD4). No difference found (same element values; stores in this game's order).
void mtx_rotate_y(f32 *m, f32 deg) {
    f32 rad = deg * 0.01745329238474369f;  // f32 at 0x8002D390: degrees to radians
    f32 sin_a = sinf_n64(rad);
    f32 cos_a = cosf_n64(rad);
    m[0] = cos_a;
    m[2] = -sin_a;
    m[10] = cos_a;
    m[8] = sin_a;
    m[1] = 0.0f;
    m[3] = 0.0f;
    m[4] = 0.0f;
    m[6] = 0.0f;
    m[7] = 0.0f;
    m[9] = 0.0f;
    m[11] = 0.0f;
    m[12] = 0.0f;
    m[13] = 0.0f;
    m[14] = 0.0f;
    m[5] = 1.0f;
    m[15] = 1.0f;
}

// N64 0x80009D00: poses wrestler model `slot` for `frame` of `anim`. `pos` is a host (x, y, z, facing) record:
// the s32 facing (1/4096 turns) follows the Vec3 at +12, as Wrestler.pos / Wrestler.facing do. `look` is the
// N64 address of the head look target (f32 x, y), 0 for none. `mode` is the low byte of the slot's set_anim
// flags.
// No Mercy: model_animate (0x80012130). World Tour has no carried-wrestler y offset, no tilts (the body matrix is
// rotate_y + translation, no mtx_rotate_xyz_b), no mode bit 8 (y is never re-anchored), no hand pose reset; it
// restarts the stream on a change by releasing the ropes and setting stream anim to -1 before re-opening; it does
// not advance the stream on frame count - 2 (model_decode_frame does on every keyframe);
// the per-joint loop skips joint 20 only (No Mercy 20 and 21); stream->frame is written after the decode.
// - yaw = -((facing + 2048) * 360 / 4096), all f32.
// - A new animation: stream frame -1 and frame 0.
// - Frame 0 with the stream not at frame 0: same_anim flag, release all ropes (ropes_release_all), stream anim -1.
// - A different stream anim: open the stream, store the anim; on a stream not marked first, save joint 1's
//   world point A (x, z) as the anchor.
// - A new frame inside the animation: keyframe (even, or the last frame) or the halfway pose (odd); blend from
//   the previous animation (mode bit 2, first 5 frames); aim the head; build the skin matrices.
// - Mode bit 1 with an anchor: pose node 1 under the previous translation, and move *pos so joint 1's world
//   point stays where it was (x and z).
// - Body matrix = stream scale (stream +0x18) x (rotate_y(yaw) + translation (-x, y, z)) into node 0's local,
//   the render tree, the yaw, the world points A / B of joints 1-22 (not 20), the frame's events.
void model_animate(s16 slot, s16 anim, s16 frame, Vec3 *pos, u32 look, s8 mode) {
    // The caller's record: Vec3 at +0, s32 facing at +12 (lw 12(a3)).
    s32 facing = *reinterpret_cast<const s32 *>(pos + 1);
    s16 posed = 0;  // sp+116
    f32 yaw = -((((f32)facing + 2048.0f) * 360.0f) / 4096.0f);  // sp+148
    u32 stream = A_ANIM_STREAM + 140u * (u32)(s32)slot;     // g_anim_stream[slot]
    s32 anchor = 0;
    f32 saved_x = 0.0f, saved_z = 0.0f;  // sp+136 / sp+144 (the original leaves them unset when unused)
    if (anim != mem_s16(stream + 0x14)) {
        mem_w16(stream + 0x16, (u16)-1);  // stream frame
        frame = 0;
    }
    if (frame == 0 && mem_s16(stream + 0x16) != 0) {
        // +1: the restart is of the same animation
        if (anim == mem_s16(stream + 0x14))
            mem_w8(stream + 1, 1);
        else
            mem_w8(stream + 1, 0);
        ropes_release_all(slot);  // releases all 8 limbs' ropes (rope_release 0-7)
        mem_w16(stream + 0x14, (u16)-1);
    }
    u32 joints = A_MODEL_JOINTS + 2852u * (u32)(s32)slot;  // g_model_joints[slot]
    if (anim != mem_s16(stream + 0x14)) {
        anim_stream_open(slot, anim);
        mem_w16(stream + 0x14, (u16)anim);
        if (mem_s8(stream + 0) == 0) {
            // Joint 1's world point A (x, z) under the previous pose.
            saved_x = mem_f32(joints + 124 + 0x54);
            saved_z = mem_f32(joints + 124 + 0x5C);
            anchor = 1;
        }
    }
    if (frame != mem_s16(stream + 0x16)) {
        if (frame < anim_frame_count(anim)) {
            if (frame % 2 == 0 || anim_frame_count(anim) == frame + 1)
                model_decode_frame(slot);
            else
                model_decode_frame_interp(slot, 0);
            if ((mode & 2) && mem_s8(stream + 0) == 0 && frame < 5 && mem_s8(stream + 1) == 0)
                model_blend_prev(slot, frame, mode);
            if (look != 0) {
                u32 head = joints + 5 * 124;  // joint 5's rotation
                mem_wf32(head + 0, (f32)((f64)mem_f32(look + 0) + 180.0));  // f64 at 0x80033FA8
                mem_wf32(head + 8, 180.0f);
                mem_wf32(head + 4, mem_f32(look + 4));
            }
            model_build_skin(slot);
            posed = 1;
        }
        mem_w16(stream + 0x16, (u16)frame);
    }
    if ((mode & 1) && anchor) {
        // Node 1 posed under the previous body translation (joint 0's +0x0C), straight into its parent's world.
        u32 nodes = A_MODEL_NODES + 5060u * (u32)(s32)slot;  // g_model_nodes[slot]
        u32 node1 = nodes + 220;
        f32 body[16];
        // rotate_y writes all 16 elements; the matrix is in RDRAM (node 1's parent +0x5C): built in a host
        // temporary and written back.
        u32 parent_world = mem_u32(node1 + 0) + 0x5C;
        mtx_from_rdram(parent_world, body);
        mtx_rotate_y(body, yaw);
        mtx_to_rdram(parent_world, body);
        u32 parent_world2 = mem_u32(node1 + 0) + 0x5C;
        mtx_from_rdram(parent_world2, body);
        mtx_set_translation(body, mem_f32(joints + 12), mem_f32(joints + 16), mem_f32(joints + 20));
        mtx_to_rdram(parent_world2, body);
        mtx_mul4_rdram(node1 + 0x1C, mem_u32(node1 + 0) + 0x5C, node1 + 0x5C);
        u32 root = joints + 124;  // joint 1
        mtx_mul_point(node1 + 0x5C, mem_f32(root + 0x48), mem_f32(root + 0x4C), mem_f32(root + 0x50), root + 0x54,
                      root + 0x58, root + 0x5C);
        mem_wf32(root + 0x54, -mem_f32(root + 0x54));
        pos->x = pos->x + (saved_x - mem_f32(root + 0x54));
        pos->z = pos->z + (saved_z - mem_f32(root + 0x5C));
    }
    // Joint 0's +0x0C: the drawn translation (x mirrored).
    mem_wf32(joints + 12, -pos->x);
    mem_wf32(joints + 16, pos->y);
    mem_wf32(joints + 20, pos->z);
    u32 nodes = A_MODEL_NODES + 5060u * (u32)(s32)slot;
    f32 body[16];  // sp+152
    mtx_rotate_y(body, yaw);
    mtx_set_translation(body, mem_f32(joints + 12), mem_f32(joints + 16), mem_f32(joints + 20));
    {
        // mtx_mul(stream +0x18 (the scale matrix), body, node 0 local): the scale and the output are in RDRAM.
        f32 scale[16], local[16];
        mtx_from_rdram(stream + 0x18, scale);
        mtx_mul(scale, body, local);
        mtx_to_rdram(nodes + 0x1C, local);
    }
    node_tree_update(nodes);
    mem_wf32(joints + 0x78, yaw);  // joint 0 +0x78: the model yaw
    for (s32 j = 1; j < 23; j++) {
        if (j == 20)
            continue;
        u32 bone = joints + 124u * (u32)j;
        u32 bone_world = nodes + 220u * (u32)j + 0x5C;
        mem_wf32(bone + 0x78, mem_f32(bone + 4) + yaw);
        mtx_mul_point(bone_world, mem_f32(bone + 0x48), mem_f32(bone + 0x4C), mem_f32(bone + 0x50), bone + 0x54,
                      bone + 0x58, bone + 0x5C);
        mem_wf32(bone + 0x54, -mem_f32(bone + 0x54));
        mtx_mul_point(bone_world, mem_f32(bone + 0x60), mem_f32(bone + 0x64), mem_f32(bone + 0x68), bone + 0x6C,
                      bone + 0x70, bone + 0x74);
        mem_wf32(bone + 0x6C, -mem_f32(bone + 0x6C));
    }
    if (posed != 0)
        anim_frame_events(slot, (s16)(frame + 1));
    if (mem_s8(stream + 0) != 0)
        mem_w8(stream + 0, 0);
}

// N64 0x8000A5C4: builds the skin matrices of wrestler model `slot`, walking the joints in g_joint_order
// (parents first).
// No Mercy: model_build_skin (0x80012BE0). World Tour keeps the joint matrices in RDRAM (0x8004AAF0, 64 bytes a
// joint, shared by all slots) and multiplies by a precomputed inverse bind matrix per joint (0x8004B0B0, built
// by models_init) instead of No Mercy's per-part fit (bind offset or the build's scale and offsets); the
// order table has 19 entries walked from its first.
// - A joint with a parent: position = the parent's joint matrix applied to (bind - parent bind, 0).
// - Joint matrix = rotation (mtx_rotate_joint) with the position.
// - Node local = inverse bind x joint matrix.
// - The joint's rot / pos are kept as the previous frame's (+0x18 / +0x24).
void model_build_skin(s16 slot) {
    u32 joints = A_MODEL_JOINTS + 2852u * (u32)(s32)slot;  // g_model_joints[slot]
    u32 nodes = A_MODEL_NODES + 5060u * (u32)(s32)slot;    // g_model_nodes[slot]
    for (u32 order = A_JOINT_ORDER; order != A_JOINT_PARENT; order++) {
        s32 j = mem_s8(order);
        s32 parent = mem_s8(A_JOINT_PARENT + (u32)j);
        u32 bind = A_BIND_XY + 2u * (u32)j;
        u32 bone = joints + 124u * (u32)j;
        if (parent != 0) {
            u32 parent_bind = A_BIND_XY + 2u * (u32)parent;
            s32 dx = mem_s8(bind + 0) - mem_s8(parent_bind + 0);
            s32 dy = mem_s8(bind + 1) - mem_s8(parent_bind + 1);
            mtx_mul_point(0x8004AAF0u + 64u * (u32)parent, (f32)dx, (f32)dy, 0.0f, bone + 12, bone + 16, bone + 20);
        }
        u32 joint_mtx = 0x8004AAF0u + 64u * (u32)j;  // the joint matrices, 64 bytes a joint
        f32 m[16];
        mtx_from_rdram(joint_mtx, m);
        mtx_rotate_joint(m, mem_f32(bone + 0), mem_f32(bone + 4), mem_f32(bone + 8));
        mtx_to_rdram(joint_mtx, m);
        mtx_from_rdram(joint_mtx, m);
        mtx_set_translation(m, mem_f32(bone + 12), mem_f32(bone + 16), mem_f32(bone + 20));
        mtx_to_rdram(joint_mtx, m);
        // 0x8004B0B0: the inverse bind matrices (64 bytes a joint)
        mtx_mul4_rdram(0x8004B0B0u + 64u * (u32)j, joint_mtx, nodes + 220u * (u32)j + 0x1C);
        f32 pos_x = mem_f32(bone + 12), pos_y = mem_f32(bone + 16), pos_z = mem_f32(bone + 20);
        f32 rot_x = mem_f32(bone + 0), rot_y = mem_f32(bone + 4), rot_z = mem_f32(bone + 8);
        mem_wf32(bone + 36, pos_x);
        mem_wf32(bone + 40, pos_y);
        mem_wf32(bone + 44, pos_z);
        mem_wf32(bone + 24, rot_x);
        mem_wf32(bone + 28, rot_y);
        mem_wf32(bone + 32, rot_z);
    }
}

// N64 0x8000ABA0: queues the next 128 bytes of the slot's animation stream, then decodes one keyframe from the
// stream's read pointer (+4) into joints 1-19 (rotation at +0, position at +0x0C), storing the advanced read
// pointer back after each joint.
// No Mercy: model_decode_frame (0x80013234). World Tour calls anim_stream_next(slot) first and reads the
// source from the stream's read pointer (+4), writing it back per joint, where No Mercy reads buf[cur_buf].
void model_decode_frame(s16 slot) {
    anim_stream_next(slot);
    u32 stream = A_ANIM_STREAM + 140u * (u32)(s32)slot;
    u32 bone = A_MODEL_JOINTS + 2852u * (u32)(s32)slot + 124;  // joint 1
    for (s32 j = 1; j < 20; j++, bone += 124) {
        u32 next = anim_decode_joint(mem_u32(stream + 4), bone, bone + 12);
        mem_w32(stream + 4, next);
    }
}

// N64 0x8000AF78: decodes one joint from src: a word with three 10-bit angles (x 360 / 1024 degrees) into rot.
// Bit 31 adds a position into pos: bit 30 clear, absolute (a word of 11 / 11 / 10-bit sign-magnitude units,
// kept at 0x8004B8A0 as the last absolute one); bit 30 set, a delta from that (three sign-magnitude bytes x 0.5).
// Returns the next source byte. src, rot and pos are N64 addresses.
// No Mercy: anim_decode_joint (0x800135D0). No difference in the result; the angle is (n * 360.0) / 1024 as two
// f64 multiplies (No Mercy one multiply by 0.3515625, the same value).
u32 anim_decode_joint(u32 src, u32 rot, u32 pos) {
    u32 rot_word = (u32)mem_u8(src + 0) << 24 | (u32)mem_u8(src + 1) << 16 | (u32)mem_u8(src + 2) << 8 |
                   mem_u8(src + 3);
    src += 4;
    u32 is_delta = rot_word & 0x40000000u;
    // 360.0 is the f64 at 0x80033FB8; 1 / 1024 is the f64 0x3F50000000000000.
    mem_wf32(rot + 0, (f32)(((f64)(f32)(s32)(rot_word & 0x3FF) * 360.0) * 0.0009765625));
    mem_wf32(rot + 4, (f32)(((f64)(f32)(s32)(((s32)rot_word >> 10) & 0x3FF) * 360.0) * 0.0009765625));
    mem_wf32(rot + 8, (f32)(((f64)(f32)(s32)(((s32)rot_word >> 20) & 0x3FF) * 360.0) * 0.0009765625));
    if ((s32)rot_word >= 0)  // bit 31 clear: no position
        return src;
    if (is_delta) {
        u32 bx = mem_u8(src + 0), by = mem_u8(src + 1), bz = mem_u8(src + 2);
        src += 3;
        s32 x = (s32)(bx & 0x7F), y = (s32)(by & 0x7F), z = (s32)(bz & 0x7F);
        if (bx & 0x80)
            x = -x;
        if (by & 0x80)
            y = -y;
        if (bz & 0x80)
            z = -z;
        // 0.5 is the f64 0x3FE0000000000000; the last absolute position is at 0x8004B8A0.
        mem_wf32(pos + 0, (f32)((f64)(f32)x * 0.5) + mem_f32(0x8004B8A0));
        mem_wf32(pos + 4, (f32)((f64)(f32)y * 0.5) + mem_f32(0x8004B8A4));
        mem_wf32(pos + 8, (f32)((f64)(f32)z * 0.5) + mem_f32(0x8004B8A8));
        return src;
    }
    u32 pos_word = (u32)mem_u8(src + 0) << 24 | (u32)mem_u8(src + 1) << 16 | (u32)mem_u8(src + 2) << 8 |
                   mem_u8(src + 3);
    src += 4;
    s32 y_bits = (s32)pos_word >> 11;
    s32 z_bits = y_bits >> 11;
    s32 x = (s32)(pos_word & 0x3FF);
    if (pos_word & 0x400)
        x = -x;
    s32 y = y_bits & 0x3FF;
    if (y_bits & 0x400)
        y = -y;
    s32 z = z_bits & 0x1FF;
    if (z_bits & 0x200)
        z = -z;
    f32 fx = (f32)x, fy = (f32)y, fz = (f32)z;
    mem_wf32(pos + 0, fx);
    mem_wf32(pos + 4, fy);
    mem_wf32(pos + 8, fz);
    mem_wf32(0x8004B8A0, fx);  // the last absolute position
    mem_wf32(0x8004B8A4, fy);
    mem_wf32(0x8004B8A8, fz);
    return src;
}

// N64 0x8000B1B0: fires the animation's 8 (frame, event) byte pairs (file 618 record, bytes 16-31; the record of
// the anim id at stream +2) whose frame is `frame`. By event code:
// - 1-189: sound event code + 256 (when the flag at 0x8004B89C is set).
// - 190-199: sound event = the wrestler's voice sound for call code - 190 (wrestler_voice_sound's value; same flag).
// - 200-219: a rope push of kind table[code - 200] (0x8002D3F0) at joint 1's side of the ring.
// - 220-243: a limb grabbing a rope (rope_attach, kept in 0x8004AAB0 / 0x8004AAD0) or releasing (220 / 230 all
//   hands / feet, 240 and up one limb from table[code - 220]).
// No Mercy: anim_frame_events (0x80013860). No specials or hand shapes (170-199 there): 190-199 are voice calls
// here; no kind 6 / 10 / 12 adjustments of the rope push; the record has no null check. The limb's joint record
// is table 0x8002D408[limb].
void anim_frame_events(s16 slot, s16 frame) {
    u32 stream = A_ANIM_STREAM + 140u * (u32)(s32)slot;
    u32 event = mem_u32(A_ANIM_META) + 32u * (u32)(mem_s16(stream + 2) - 2901);
    u32 joints = A_MODEL_JOINTS + 2852u * (u32)(s32)slot;
    for (s32 i = 0; i != 16; i += 2, event += 2) {
        s32 code = mem_u8(event + 17);
        if (code == 0)
            continue;
        if (frame != (s32)mem_u8(event + 16))
            continue;
        if (code < 190) {
            if (mem_s16(0x8004B89C) != 0)  // s16: animation sounds on
                sfx_play_slot(slot, (s16)(code + 256));
            continue;
        }
        if (code < 200) {
            if (mem_s16(0x8004B89C) != 0) {
                // the voice's sound id (v0, 0x8000B2DC) is the event played
                sfx_play_slot(slot, wrestler_voice_sound(slot, (s16)(code - 190)));
            }
            continue;
        }
        s16 sub = (s16)(code - 200);
        if (sub < 20) {
            s32 kind = mem_s8(0x8002D3F0u + (u32)(s32)sub);  // s8[]: rope push kinds by code - 200
            if (kind <= 0)
                continue;
            f32 wx = mem_f32(joints + 124 + 0x54);  // joint 1's world point A
            f32 wz = mem_f32(joints + 124 + 0x5C);
            s16 side;
            if (wz <= wx)
                side = (-wz <= wx) ? 1 : 2;
            else
                side = (-wz <= wx) ? 0 : 3;
            // 45.0 and 90.0 are the f64 at 0x80033FC8 / 0x80033FC0.
            s32 quarter = (s32)(((f64)-mem_f32(joints + 0x78) + 45.0) / 90.0);
            s16 facing_side = (s16)(quarter + 2);
            s32 side_odd = side & 1;
            if (kind == 9) {
                side = (s16)(facing_side + 1);
            } else if ((facing_side & 1) != side_odd) {
                if (side_odd == 0)
                    side = (0.0f <= wx) ? 1 : 3;
                else
                    side = (0.0f <= wz) ? 0 : 2;
            }
            side = (s16)(side % 4);
            f32 along = (side & 1) ? wz : wx;
            ring_rope_push((s16)kind, side, along);
            continue;
        }
        sub = (s16)(sub - 20);  // code - 220
        if (sub >= 20) {
            rope_release(slot, (s16)mem_s8(0x8002D3F0u + (u32)(s32)sub));
            continue;
        }
        if (sub % 10 == 0) {
            if (sub < 10) {
                rope_release(slot, 1);
                rope_release(slot, 2);
                rope_release(slot, 3);
            } else {
                rope_release(slot, 5);
                rope_release(slot, 6);
                rope_release(slot, 7);
            }
            continue;
        }
        s16 limb, rope;
        if (sub < 10) {
            s32 n = sub - 1;
            limb = (s16)((s16)WT_DIV(n, 3) + 1);
            rope = (s16)(2 - WT_REM(n, 3));
        } else {
            s32 n = sub - 11;
            limb = (s16)((s16)WT_DIV(n, 3) + 5);
            rope = (s16)(2 - WT_REM(n, 3));
        }
        s32 limb_joint = mem_s8(0x8002D408u + (u32)(s32)limb);  // s8[]: joint of each limb
        u32 point = joints + 124u * (u32)limb_joint;
        f32 px = mem_f32(point + 0x54);
        f32 pz = mem_f32(point + 0x5C);
        s16 side;
        if (pz <= px)
            side = (-pz <= px) ? 1 : 2;
        else
            side = (-pz <= px) ? 0 : 3;
        rope_attach(slot, limb, side, rope);
        rope_release(slot, limb);
        mem_w8(0x8004AAB0u + 8u * (u32)(s32)slot + (u32)(s32)limb, (u8)rope);  // the limb's rope
        mem_w8(0x8004AAD0u + 8u * (u32)(s32)slot + (u32)(s32)limb, (u8)side);  // the limb's ring side
    }
}

// N64 0x8000B7CC: lets go of the rope limb `limb` of model `slot` holds, if any (0x8004AAB0[slot][limb], s8,
// -1 none): rope_attach(slot, 0, side, rope) with the side from 0x8004AAD0[slot][limb], then -1.
// No Mercy: rope_release (0x80013E40). No difference found.
void rope_release(s16 slot, s16 limb) {
    u32 limb_rope = 0x8004AAB0u + 8u * (u32)(s32)slot + (u32)(s32)limb;  // s8[4][8]: rope a limb holds
    s32 rope = mem_s8(limb_rope);
    if (rope < 0)
        return;
    s32 side = mem_s8(0x8004AAD0u + 8u * (u32)(s32)slot + (u32)(s32)limb);  // s8[4][8]: its ring side
    rope_attach(slot, 0, (s16)side, (s16)rope);
    mem_w8(limb_rope, 0xFF);
}

// N64 0x800101F0: records who holds rope `rope` (0-2) of ring side `side`: the slot and the limb, as u16s at
// 0x800587E0 + side * 12 + rope * 4.
// No Mercy: rope_attach (0x8002240C). No difference found.
void rope_attach(s16 slot, s16 limb, s16 side, s16 rope) {
    u32 holder = 0x800587E0u + 12u * (u32)(s32)side + 4u * (u32)(s32)rope;  // u16[4][3][2]: rope holders
    mem_w16(holder + 0, (u16)slot);
    mem_w16(holder + 2, (u16)limb);
}

// N64 0x80013950: guMtxXFMF (mtx_mul_point): (x, y, z, 1) x mtx for a row-major f32 matrix at an RDRAM address,
// out = (m0*x + m4*y + m8*z) + m12 and so on for each column, summed in that order. Outputs to host pointers (the
// callers' stack locals, node_tree_light).
// Revenge: mtx_mul_point (0x8001B3EC).
void mtx_mul_point(u32 mtx, f32 x, f32 y, f32 z, f32 *out_x, f32 *out_y, f32 *out_z) {
    f32 sum = mem_f32(mtx + 0) * x;
    f32 term_y = mem_f32(mtx + 16) * y;
    f32 term_z = mem_f32(mtx + 32) * z;
    sum = sum + term_y;
    sum = sum + term_z;
    *out_x = sum + mem_f32(mtx + 48);
    sum = mem_f32(mtx + 4) * x;
    term_y = mem_f32(mtx + 20) * y;
    term_z = mem_f32(mtx + 36) * z;
    sum = sum + term_y;
    sum = sum + term_z;
    *out_y = sum + mem_f32(mtx + 52);
    sum = mem_f32(mtx + 8) * x;
    term_y = mem_f32(mtx + 24) * y;
    term_z = mem_f32(mtx + 40) * z;
    sum = sum + term_y;
    sum = sum + term_z;
    *out_z = sum + mem_f32(mtx + 56);
}

// N64 0x80013950 with the outputs at RDRAM addresses (node and bone records). Same code as above.
void mtx_mul_point(u32 mtx, f32 x, f32 y, f32 z, u32 out_x, u32 out_y, u32 out_z) {
    f32 sum = mem_f32(mtx + 0) * x;
    f32 term_y = mem_f32(mtx + 16) * y;
    f32 term_z = mem_f32(mtx + 32) * z;
    sum = sum + term_y;
    sum = sum + term_z;
    mem_wf32(out_x, sum + mem_f32(mtx + 48));
    sum = mem_f32(mtx + 4) * x;
    term_y = mem_f32(mtx + 20) * y;
    term_z = mem_f32(mtx + 36) * z;
    sum = sum + term_y;
    sum = sum + term_z;
    mem_wf32(out_y, sum + mem_f32(mtx + 52));
    sum = mem_f32(mtx + 8) * x;
    term_y = mem_f32(mtx + 24) * y;
    term_z = mem_f32(mtx + 40) * z;
    sum = sum + term_y;
    sum = sum + term_z;
    mem_wf32(out_z, sum + mem_f32(mtx + 56));
}

// N64 0x80004D24: looks up archive file `id` (1-5498) into the host record out.
// No Mercy: file_lookup (0x80003BD0). File numbers run 1-5498 (No Mercy 1-19458) and the files start at ROM
// 0x00039490; otherwise the same.
// - out[0] / out[1]: its ROM start and end (offset table entries with bit 0 cleared, plus the files' ROM base).
// - out[2]: its unpacked size.
// - out[3]: its packed length (end - start) when bit 0 of the start entry is set (compressed), else 0.
// Revenge: file_lookup (0x800035B4).
void file_lookup(u32 *out, u16 id) {
    // Out of range (0, or 5499 up) the original spins on itself for good (0x80004D44: b 0x80004D44), hanging the
    // game. Callers pass fixed file numbers or ones from the game's own tables; the hang is not reproduced.
    if (id == 0 || id >= 5499)
        WT_UNDECOMPILED("file_lookup: a file number out of range (the original hangs)");
    u16 index = (u16)(id - 1);
    u32 entry = mem_u32(A_FILE_OFFSETS) + 4u * (u32)index;  // g_file_offsets[id - 1]
    u32 start = mem_u32(entry + 0);
    u32 end = mem_u32(entry + 4);
    // The original first stores the raw entries, then the masked ones, then the final values: only the last
    // stores are visible.
    out[0] = (start & ~1u) + 0x00039490u;  // the archive's ROM base
    out[1] = (end & ~1u) + 0x00039490u;
    out[2] = mem_u32(mem_u32(A_FILE_SIZES) + 4u * (u32)index);  // g_file_sizes[id - 1]
    if (start & 1)
        out[3] = out[1] - out[0];
    else
        out[3] = 0;
}

// N64 0x80008D34: writes (x, y, z) into elements 12-14 (the translation row) of the host matrix m.
// No Mercy: mtx_set_translation (0x80010FC4). No difference found.
// Revenge: mtx_set_translation (0x80007E04).
void mtx_set_translation(f32 *m, f32 x, f32 y, f32 z) {
    m[12] = x;
    m[13] = y;
    m[14] = z;
}

// N64 0x8000A42C: starts streaming animation `anim` (an archive file stored raw) into the slot's buffer:
// the ROM pointer skips the file's 4-byte header, the read and write pointers start at the buffer, and the first
// min(128, size - 4) bytes are DMAd in at once.
// No Mercy: anim_stream_open (0x80012A8C). World Tour does the first DMA inline (rom_dma, then advances the ROM
// pointer, the write pointer and the bytes left by the length) where No Mercy calls anim_stream_fetch and
// anim_stream_advance; the anim id goes to stream +2.
// - Stream record (g_anim_stream[slot], 140 bytes): +2 anim id, +4 read pointer, +8 ROM pointer, +0x0C buffer
//   write pointer, +0x10 bytes left.
void anim_stream_open(s16 slot, s16 anim) {
    u32 info[4];  // sp+32: ROM start, ROM end, unpacked size, packed length
    file_lookup(info, (u16)anim);
    u32 stream = A_ANIM_STREAM + 140u * (u32)(s32)slot;  // g_anim_stream[slot]
    mem_w32(stream + 8, info[0] + 4);  // ROM pointer: past the 4-byte header
    u32 buf = mem_u32(A_ANIM_STREAM_BUF + 4u * (u32)(s32)slot);  // g_anim_stream_buf[slot]
    s32 left = (s32)info[2] - 4;
    mem_w32(stream + 0x10, (u32)left);  // bytes left
    s32 len = 128;
    mem_w32(stream + 0x0C, buf);  // write pointer
    mem_w32(stream + 4, buf);     // read pointer
    if (left < 128)
        len = left;
    rom_dma(mem_u32(stream + 8), mem_u32(stream + 0x0C), len);
    mem_w32(stream + 8, mem_u32(stream + 8) + (u32)len);
    mem_w32(stream + 0x0C, mem_u32(stream + 0x0C) + (u32)len);
    mem_w32(stream + 0x10, mem_u32(stream + 0x10) - (u32)len);
    mem_w16(stream + 2, (u16)anim);
}

// N64 0x8000A7F0: the first frames of a new animation (0-4) lean toward the previous pose (the joints' +0x18
// rotation and +0x24 position, saved by model_build_skin) by the frame's weight (f32 table at 0x8002D410).
// No Mercy: model_blend_prev (0x80012F48). No mode bit 8 (the previous pose's y is never re-centred); the joint
// records are in RDRAM; |x| is taken inline (abs.s), not through a call.
// - On frame 0, unless mode bit 4 is set: the previous pose of joints 1-19 is re-centred on joint 1's (x and z).
// - Per joint 1-19: a root joint (no parent) moves its position toward the previous one by the weight.
// - prev_rot = the short-way difference prev_rot - rot (angle_diff_deg); with both x and z beyond 110 degrees,
//   x and z are flipped by 180 (angle_wrap_deg wraps them); rot += prev_rot x weight.
void model_blend_prev(s16 slot, s16 frame, s8 mode) {
    u32 joints = A_MODEL_JOINTS + 2852u * (u32)(s32)slot;  // g_model_joints[slot]
    if (frame == 0 && !(mode & 4)) {
        // Joint 1's previous position x / z, held in registers through the loop (joint 1 itself goes to 0).
        f32 pelvis_x = mem_f32(joints + 124 + 36);
        f32 pelvis_z = mem_f32(joints + 124 + 44);
        for (s32 j = 1; j < 20; j++) {
            u32 bone = joints + 124u * (u32)j;
            mem_wf32(bone + 36, mem_f32(bone + 36) - pelvis_x);
            mem_wf32(bone + 44, mem_f32(bone + 44) - pelvis_z);
        }
    }
    u32 weight_at = 0x8002D410u + 4u * (u32)(s32)frame;  // f32[5]: blend weights by frame (original does not check)
    u32 bone = joints + 124;  // joint 1
    for (u32 parent_at = A_JOINT_PARENT + 1; parent_at != 0x8002D3F0u; parent_at++, bone += 124) {
        if (mem_s8(parent_at) == 0) {
            f32 x = mem_f32(bone + 12);
            mem_wf32(bone + 12, x + (mem_f32(bone + 36) - x) * mem_f32(weight_at));
            f32 y = mem_f32(bone + 16);
            mem_wf32(bone + 16, y + (mem_f32(bone + 40) - y) * mem_f32(weight_at));
            f32 z = mem_f32(bone + 20);
            mem_wf32(bone + 20, z + (mem_f32(bone + 44) - z) * mem_f32(weight_at));
        }
        mem_wf32(bone + 24, angle_diff_deg(mem_f32(bone + 0), mem_f32(bone + 24)));
        mem_wf32(bone + 28, angle_diff_deg(mem_f32(bone + 4), mem_f32(bone + 28)));
        mem_wf32(bone + 32, angle_diff_deg(mem_f32(bone + 8), mem_f32(bone + 32)));
        f32 diff_x = mem_f32(bone + 24);
        // 110.0 is the f64 at 0x80033FB0; 180.0f is lui 0x4334.
        if (110.0 < (f64)std::fabs(diff_x) && 110.0 < (f64)std::fabs(mem_f32(bone + 32))) {
            mem_wf32(bone + 24, angle_wrap_deg(diff_x + 180.0f));
            mem_wf32(bone + 32, angle_wrap_deg(mem_f32(bone + 32) + 180.0f));
        }
        mem_wf32(bone + 0, mem_f32(bone + 0) + mem_f32(bone + 24) * mem_f32(weight_at));
        mem_wf32(bone + 4, mem_f32(bone + 4) + mem_f32(bone + 28) * mem_f32(weight_at));
        mem_wf32(bone + 8, mem_f32(bone + 8) + mem_f32(bone + 32) * mem_f32(weight_at));
    }
}

// N64 0x8000AC80: an in-between frame: moves the stream on, decodes the next keyframe into scratch buffers and
// moves every joint toward it by the phase's weight (angles the short way round, with the Euler flip when x or z
// would turn more than 120 degrees).
// No Mercy: model_decode_frame_interp (0x800132D8). World Tour calls anim_stream_next and decodes from the
// stream's read pointer (+4) without storing it back (No Mercy anim_stream_advance and buf[cur_buf]); the
// targets are RDRAM buffers (positions 0x8004B670, rotations 0x8004B788, 12 bytes a joint) and the joint records
// are in RDRAM; weights are the f32 table at 0x8002D424 by phase % 3; |x| is taken inline.
// - Decode joints 1-19 into the target buffers.
// - In g_joint_order: a root joint moves its position toward the target by the weight.
// - target rot = the short-way difference target - rot (angle_diff_deg); x or z beyond 120: x and z flipped by
//   180 (angle_wrap_deg); rot += target rot x weight.
// Revenge: model_decode_frame_interp (0x8000A3DC).
void model_decode_frame_interp(s16 slot, s16 a1) {
    s16 phase = (s16)(a1 % 3);  // div by the constant 3: no trap
    anim_stream_next(slot);
    u32 src = mem_u32(A_ANIM_STREAM + 140u * (u32)(s32)slot + 4);  // the stream's read pointer
    // 0x8004B67C / 0x8004B794: joint 1's slots of the target position / rotation buffers (19 joints).
    for (u32 pos = 0x8004B67Cu, rot = 0x8004B794u; pos != 0x8004B760u; pos += 12, rot += 12)
        src = anim_decode_joint(src, rot, pos);
    u32 joints = A_MODEL_JOINTS + 2852u * (u32)(s32)slot;  // g_model_joints[slot]
    u32 weight_at = 0x8002D424u + 4u * (u32)(s32)phase;  // f32[3]: in-between weights
    for (u32 order = A_JOINT_ORDER; order != A_JOINT_PARENT; order++) {
        s32 j = mem_s8(order);
        if (mem_s8(A_JOINT_PARENT + (u32)j) == 0) {
            u32 bone_pos = joints + 124u * (u32)j + 12;
            u32 target_pos = 0x8004B670u + 12u * (u32)j;  // f32[20][3]: the decoded positions
            f32 x = mem_f32(bone_pos + 0), y = mem_f32(bone_pos + 4), z = mem_f32(bone_pos + 8);
            mem_wf32(bone_pos + 0, x + (mem_f32(target_pos + 0) - x) * mem_f32(weight_at));
            mem_wf32(bone_pos + 4, y + (mem_f32(target_pos + 4) - y) * mem_f32(weight_at));
            mem_wf32(bone_pos + 8, z + (mem_f32(target_pos + 8) - z) * mem_f32(weight_at));
        }
        u32 bone = joints + 124u * (u32)j;
        u32 target_rot = 0x8004B788u + 12u * (u32)j;  // f32[20][3]: the decoded rotations
        mem_wf32(target_rot + 0, angle_diff_deg(mem_f32(bone + 0), mem_f32(target_rot + 0)));
        mem_wf32(target_rot + 4, angle_diff_deg(mem_f32(bone + 4), mem_f32(target_rot + 4)));
        mem_wf32(target_rot + 8, angle_diff_deg(mem_f32(bone + 8), mem_f32(target_rot + 8)));
        f32 diff_x = mem_f32(target_rot + 0);
        // 120.0 is the f64 0x405E000000000000 (lui into the high half); 180.0f is lui 0x4334.
        if (120.0 < (f64)std::fabs(diff_x) || 120.0 < (f64)std::fabs(mem_f32(target_rot + 8))) {
            mem_wf32(target_rot + 0, angle_wrap_deg(diff_x + 180.0f));
            mem_wf32(target_rot + 8, angle_wrap_deg(mem_f32(target_rot + 8) + 180.0f));
            diff_x = mem_f32(target_rot + 0);
        }
        mem_wf32(bone + 0, mem_f32(bone + 0) + diff_x * mem_f32(weight_at));
        mem_wf32(bone + 4, mem_f32(bone + 4) + mem_f32(target_rot + 4) * mem_f32(weight_at));
        mem_wf32(bone + 8, mem_f32(bone + 8) + mem_f32(target_rot + 8) * mem_f32(weight_at));
    }
}

// N64 0x800110A0: returns word `index % 4` (C remainder: a negative index gives -3..0) of the table at
// 0x80058810, which barrier_update fills with 5 or 0.
// No Mercy: barrier_side_get (0x80023234). It takes index & 3 instead of the signed remainder.
// Revenge: barrier_side_get (0x8001143C).
s32 ring_side_draw_mode(s32 index) {
    s32 r = index % 4;  // andi 3, minus 4 when the index is negative and the low bits are non-zero
    // ? s32[4] at 0x80058810: the original does not check the index; a negative remainder reads before it.
    return mem_s32(0x80058810u + 4u * (u32)r);
}

// N64 0x80013170: the identity with (x, y, z) in row 3 (a translation matrix) at the RDRAM matrix m.
// No Mercy: mtx_translate (0x80038AC0). No difference found (the matrix is in RDRAM here, as declared).
void mtx_translate(u32 m, f32 x, f32 y, f32 z) {
    mtx_identity(m);
    mem_wf32(m + 48, x);
    mem_wf32(m + 52, y);
    mem_wf32(m + 56, z);
}

// N64 0x80013310: the 4x4 identity at the RDRAM matrix m, written row by row.
// No Mercy: mtx_identity (0x80038820). No difference found (the matrix is in RDRAM here, as declared).
void mtx_identity(u32 m) {
    for (u32 row = 0; row < 4; row++)
        for (u32 col = 0; col < 4; col++)
            mem_wf32(m + 16 * row + 4 * col, (row == col) ? 1.0f : 0.0f);
}

// N64 0x80013310 with a host matrix (mtx_scale's). Same code as above.
void mtx_identity(f32 *m) {
    for (u32 row = 0; row < 4; row++)
        for (u32 col = 0; col < 4; col++)
            m[4 * row + col] = (row == col) ? 1.0f : 0.0f;
}

// N64 0x8001C710: a scale matrix (guScaleF): the identity with (x, y, z) on the diagonal, into the host matrix m.
// No Mercy: mtx_scale (0x80038A00). World Tour stores 1.0 into m[15] again after the identity (no effect on the
// result); stores are m[0], m[5], m[15], m[10].
// Revenge: mtx_scale (0x8001BE70).
void mtx_scale(f32 *m, f32 x, f32 y, f32 z) {
    mtx_identity(m);
    m[0] = x;
    m[5] = y;
    m[15] = 1.0f;
    m[10] = z;
}

// N64 0x8000A500: queues the PI DMA of the next piece (at most 128 bytes) of model `slot`'s animation file into its
// stream buffer, if any bytes are left: fills the stream's OSIoMesg (+0x70: pri +0x72, retQueue +0x74 = the
// stream's queue +0x58, dramAddr +0x78, devAddr +0x7C, size +0x80), starts the DMA (OS_READ) on the handle at
// 0x80047BD0 without waiting, then advances the ROM pointer (+8) and buffer pointer (+0xC) and counts the bytes
// left (+0x10) down.
// Revenge: anim_stream_fetch (0x80009990).
void anim_stream_next(s16 slot) {
    u32 stream = A_ANIM_STREAM + 140u * (u32)(s32)slot;  // g_anim_stream[slot]
    s32 left = mem_s32(stream + 16);
    if (left == 0)
        return;
    s32 n = 128;
    if (left < 128)
        n = left;
    mem_w32(stream + 116, stream + 88);           // io.hdr.retQueue
    mem_w8(stream + 114, 0);                      // io.hdr.pri
    mem_w32(stream + 128, (u32)n);                // io.size
    mem_w32(stream + 124, mem_u32(stream + 8));   // io.devAddr = ROM pointer
    mem_w32(stream + 120, mem_u32(stream + 12));  // io.dramAddr = buffer write pointer
    osEPiStartDma(mem_u32(0x80047BD0), stream + 112, 0);  // handle (models_init), OS_READ; result unused
    mem_w32(stream + 8, mem_u32(stream + 8) + (u32)n);
    mem_w32(stream + 12, mem_u32(stream + 12) + (u32)n);
    mem_w32(stream + 16, (u32)(mem_s32(stream + 16) - n));
}

// N64 0x80008BD0: rotation matrix from three Euler angles in degrees (ax, ay, az) into the host matrix m, the
// joint angle convention of the animations. Translation row 0, m[15] 1.
// Revenge: mtx_rotate_joint (0x80007C90).
void mtx_rotate_joint(f32 *m, f32 ax, f32 ay, f32 az) {
    const f32 deg_to_rad = 0.01745329238474369f;  // f32 at 0x8002D390
    f32 rx = ax * deg_to_rad;  // sp+76
    f32 ry = ay * deg_to_rad;  // sp+80
    f32 rz = az * deg_to_rad;  // sp+84
    f32 sin_x = sinf_n64(rx);
    f32 cos_x = cosf_n64(rx);
    f32 sin_y = sinf_n64(ry);
    f32 cos_y = cosf_n64(ry);
    f32 sin_z = sinf_n64(rz);
    f32 cos_z = cosf_n64(rz);
    m[0] = cos_z * cos_y;
    m[3] = 0.0f;
    f32 cz_sy = cos_z * sin_y;
    m[1] = sin_z * cos_x + cz_sy * sin_x;
    m[2] = sin_z * sin_x - cz_sy * cos_x;
    m[4] = (-sin_z) * cos_y;
    m[7] = 0.0f;
    f32 sz_sy = sin_z * sin_y;
    m[5] = cos_z * cos_x - sz_sy * sin_x;
    m[6] = cos_z * sin_x + sz_sy * cos_x;
    m[11] = 0.0f;
    m[8] = sin_y;
    m[12] = 0.0f;
    m[9] = (-cos_y) * sin_x;
    m[13] = 0.0f;
    m[14] = 0.0f;
    m[10] = cos_y * cos_x;
    m[15] = 1.0f;
}

// N64 0x8000B844: lets go of every rope limb (0-7) of model slot `slot`: rope_release for each.
// No Mercy: ropes_release_all (0x80013EB0), a missed pairing. No difference found.
// Revenge: ropes_release_all (0x8000B2B8).
void ropes_release_all(s16 slot) {
    for (s32 limb = 0; limb < 8; limb++)
        rope_release(slot, (s16)limb);
}
}  // namespace wt
